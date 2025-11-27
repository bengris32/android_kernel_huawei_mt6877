/**
 * Copyright (c) 2019-2021. All rights reserved.
 * Description: Core Defination For Foursemi Device .
 * Author: Fourier Semiconductor Inc.
 * Create: 2021-02-20 File created.
 */

#define FS19XX_USE_SMARTPAKIT
#define FS19XX_MTK_PLATFORM
#define pr_fmt(fmt) "%s: " fmt "\n", __func__
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of_gpio.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/firmware.h>
#include <linux/debugfs.h>
#include <linux/version.h>
#include <linux/miscdevice.h>
#include <linux/ioctl.h>
#include <linux/input.h>
#include <linux/uaccess.h>
#include <linux/export.h>
#include <linux/interrupt.h>
#include <linux/i2c-dev.h>
#ifdef FS19XX_MTK_PLATFORM
//#include <../../../../../../../kernel-4.14/sound/soc/mediatek/common/mtk-sp-spk-amp.h>
#include <mtk-sp-spk-amp.h>
#endif
#ifdef FS19XX_USE_SMARTPAKIT
#include "smartpakit.h"
#include "dsm_audio/dsm_audio.h"
// #include <huawei_platform/charger/huawei_charger.h>
#endif
#ifdef CONFIG_OF
#include <linux/of.h>
#endif

#define FS19XX_I2C_NAME  "fs19xx"
#define FS19XX_VENDOR_ID (7)
#define FS19XX_DEV_MAX   (4)
#define FSM_PAYLOAD_SIZE (48)

#define FS19XX_ADDR_MIN  0x34
#define FS19XX_ADDR_MAX  0x37
#define FS19XX_REG_ID    0x03
#define FS18DH_DEV_ID    0x05
#define FS18XM_DEV_ID    0x06
#define FS18HF_DEV_ID    0x0B
#define FS19NH_DEV_ID    0x17

#define FS19XX_AFE_HEADER_LEN  (5)
#define FS19XX_I2C_RETRY       (5)
#define HIGH8(val)             (((val) >> 8) & 0xFF)
#define LOW8(val)              ((val) & 0xFF)

#define FS19XX_IOC_MAGIC                (0x7C)
#define FS19XX_IOC_SEND_APR            _IOWR(FS19XX_IOC_MAGIC, 11, void *)
#define FS19XX_IOC_GET_PARAM_NAME      _IOR(FS19XX_IOC_MAGIC, 14, void *)
#define FS19XX_IOC_SET_PARAM_NAME      _IOW(FS19XX_IOC_MAGIC, 15, void *)
#ifdef CONFIG_COMPAT
#define FS19XX_IOC_SEND_APR32   _IOWR(FS19XX_IOC_MAGIC, 11, compat_uptr_t)
#define FS19XX_IOC_GET_PARAM_NAME32    _IOR(FS19XX_IOC_MAGIC, 14, compat_uptr_t)
#define FS19XX_IOC_SET_PARAM_NAME32    _IOW(FS19XX_IOC_MAGIC, 15, compat_uptr_t)
#endif

static char g_box_id[64];

struct fs19xx_dev {
    struct miscdevice fs19xx_misc;
    struct i2c_client *client;
    struct device *dev;
    uint8_t i2c_addr;
    int rst_gpio;
    int rst_gpio2;
};
typedef struct fs19xx_dev fs19xx_dev_t;


static DEFINE_MUTEX(fs19xx_mutex);
static bool g_fs19xx_inited = false;

void fs19xx_mutex_lock(void)
{
    mutex_lock(&fs19xx_mutex);
}

void fs19xx_mutex_unlock(void)
{
    mutex_unlock(&fs19xx_mutex);
}

void fs19xx_delay_ms(uint32_t delay_ms)
{
    if (delay_ms == 0) {
        return;
    }
    usleep_range(delay_ms * 1000, delay_ms * 1000 + 1);
}

static ssize_t fs19xx_misc_read(struct file *filp, char __user *buf,
        size_t count, loff_t *offset)
{
    int retries = FS19XX_I2C_RETRY;
    fs19xx_dev_t *fs19xx_dev;
    struct miscdevice *dev;
    uint8_t *tmp_data;
    int ret;

    if (filp == NULL || count <= 0) {
        pr_err("bad parameters");
        return -EINVAL;
    }
    dev = filp->private_data;
    if (dev == NULL) {
        pr_err("misc device is null!");
        return -EINVAL;
    }
    fs19xx_dev = container_of(dev, fs19xx_dev_t, fs19xx_misc);
    if (fs19xx_dev == NULL || fs19xx_dev->client == NULL) {
        pr_err("fs19xx_dev is NULL");
        return -EINVAL;
    }
    tmp_data = kmalloc(count, GFP_KERNEL);
    if (tmp_data == NULL) {
        return -ENOMEM;
    }

    do {
        fs19xx_mutex_lock();
        ret = i2c_master_recv(fs19xx_dev->client, tmp_data, count);
        fs19xx_mutex_unlock();
        ret = (ret == count) ? 0 : -ret;
        if (ret) {
            mdelay(5);
        }
    } while(ret && (--retries > 0));

    if (ret) {
        pr_err("reading %zu bytes fail:%d", count, ret);
    } else {
        ret = copy_to_user(buf, tmp_data, count);
        if (ret) {
            pr_err("copy to userspace fail:%d", ret);
        }
    }
    if (tmp_data) {
        kfree(tmp_data);
        tmp_data = NULL;
    }

    return ret;
}

static ssize_t fs19xx_misc_write(struct file *filp, const char __user *buf,
        size_t count, loff_t *offset)
{
    int retries = FS19XX_I2C_RETRY;
    fs19xx_dev_t *fs19xx_dev;
    struct miscdevice *dev;
    char *tmp_data;
    int ret;

    if (filp == NULL || count <= 0) {
        pr_err("bad parameters");
        return -EINVAL;
    }
    dev = filp->private_data;
    if (dev == NULL) {
        pr_err("misc device is null!");
        return -EINVAL;
    }
    fs19xx_dev = container_of(dev, fs19xx_dev_t, fs19xx_misc);
    if (fs19xx_dev == NULL || fs19xx_dev->client == NULL) {
        pr_err("fs19xx_dev is NULL");
        return -EINVAL;
    }
    tmp_data = kmalloc(count, GFP_KERNEL);
    if (tmp_data == NULL) {
        return -ENOMEM;
    }
	ret = copy_from_user(tmp_data, buf, count);
    if (ret) {
        pr_err("failed to copy from user space");
        kfree(tmp_data);
        tmp_data = NULL;
        return ret;
    }

    do {
        fs19xx_mutex_lock();
        ret = i2c_master_send(fs19xx_dev->client, tmp_data, count);
        fs19xx_mutex_unlock();
        ret = (ret == count) ? 0 : -ret;
        if (ret) {
            mdelay(5);
        }
    } while(ret && (--retries > 0));
    if (ret)
        pr_err("writing %zu bytes fail:%d", count, ret);
    
    if (tmp_data) {
        kfree(tmp_data);
        tmp_data = NULL;
    }

    return ret;
}

int fs19xx_i2c_reg_read(struct i2c_client *i2c, uint8_t reg, uint16_t *pVal)
{
    uint8_t retries = FS19XX_I2C_RETRY;
    uint8_t buffer[2] = {0};
    struct i2c_msg msgs[2];
    int ret;

    if (i2c == NULL || pVal == NULL)
        return -EINVAL;

    // write register address.
    msgs[0].addr = i2c->addr;
    msgs[0].flags = 0;
    msgs[0].len = 1;
    msgs[0].buf = &reg;
    // read register buffer.
    msgs[1].addr = i2c->addr;
    msgs[1].flags = I2C_M_RD;
    msgs[1].len = 2;
    msgs[1].buf = &buffer[0];

    do {
        fs19xx_mutex_lock();
        ret = i2c_transfer(i2c->adapter, &msgs[0], ARRAY_SIZE(msgs));
        fs19xx_mutex_unlock();
        if (ret != ARRAY_SIZE(msgs))
            mdelay(5);
    } while ((ret != ARRAY_SIZE(msgs)) && (--retries > 0));

    if (ret != ARRAY_SIZE(msgs)) {
        pr_err("read %02X-%02X:%d", i2c->addr, reg, ret);
        return -EIO;
    }

    *pVal = ((buffer[0] << 8) | buffer[1]);

    return 0;
}

#ifdef FS19XX_UNUSED_CODE
static int fs19xx_i2c_msg_write(struct i2c_client *i2c, uint8_t *buff, uint8_t len)
{
    uint8_t retries = FS19XX_I2C_RETRY;
    int ret;

    struct i2c_msg msgs[] = {
        {
        .addr = i2c->addr,
        .flags = 0,
        .len = len + 1,
        .buf = buff,
        },
    };

    if (!buff)
        return -EINVAL;

    do {
        fs19xx_mutex_lock();
        ret = i2c_transfer(i2c->adapter, msgs, ARRAY_SIZE(msgs));
        fs19xx_mutex_unlock();
        if (ret != ARRAY_SIZE(msgs))
            mdelay(5);
    } while ((ret != ARRAY_SIZE(msgs)) && (--retries > 0));

    if (ret != ARRAY_SIZE(msgs)) {
        pr_err("write transfer error:%d.", ret);
        return -EIO;
    }

    return ret;
}
#endif

static int fs19xx_misc_open(struct inode *inode, struct file *filp)
{
    return 0;
}

/* fs19xx_misc_send_apr:
 * argv uint32_t *buf:
 * [0]: buf_size, [1]: cmd_size, [2]: module_id,
 * [3]: param_id, [4]: op_set, [...]: data
 */
int fs19xx_misc_send_apr(void __user *buf)
{
    uint32_t header[FS19XX_AFE_HEADER_LEN];
    uint32_t *buffer;
    int buf_size;
    int rcv_size;
    int ret;
    int i;

    if (buf == NULL) {
        pr_err("bad parameter");
        return -EINVAL;
    }
    buf_size = FS19XX_AFE_HEADER_LEN * sizeof(uint32_t);
    ret = copy_from_user(header, (void *)buf, buf_size);
    if (ret) {
        pr_err("copy from user fail! buf:0x%pK", buf);
        return ret;
    }
    buf_size = header[0];
    if (buf_size <= 0) {
        pr_err("invalid buffer size:%d", buf_size);
        return -EINVAL;
    }
    buffer = (uint32_t *)kzalloc(buf_size, GFP_KERNEL);
    if (header[4]) { /* op_set: 1: send, 0: recv */
        ret = copy_from_user((void *)buffer, (void *)buf, buf_size);
        if (ret) {
            pr_err("copy from user fail:%d", ret);
            goto exit;
        }
        buf_size = buf_size - FS19XX_AFE_HEADER_LEN * sizeof(uint32_t);
#ifdef FS19XX_MTK_PLATFORM
        pr_err("buf size to be send:%d", buf_size);
        if (buf_size > FSM_PAYLOAD_SIZE)
            buf_size = FSM_PAYLOAD_SIZE;
        for (i = 0; i < (buf_size / sizeof(int)); i++) {
            pr_err("send buf[%d] = 0x%08x", i, buffer[i+5]);
        }
        ret = mtk_spk_send_ipi_buf_to_dsp(
                (void *)&buffer[FS19XX_AFE_HEADER_LEN], buf_size);
        if (ret) {
            pr_err("send buf fail:%d", ret);
            goto exit;
        }
        pr_err("send buf success");
#endif
    } else {
        buf_size = buf_size - FS19XX_AFE_HEADER_LEN * sizeof(uint32_t);
#ifdef FS19XX_MTK_PLATFORM
        pr_err("buf_size = %d", buf_size);
        ret = mtk_spk_recv_ipi_buf_from_dsp(
                (int8_t *)&buffer[FS19XX_AFE_HEADER_LEN], buf_size, &rcv_size);
        pr_err("rcv_size = %d", rcv_size);
        if (rcv_size > FSM_PAYLOAD_SIZE || rcv_size < 0)
            rcv_size = FSM_PAYLOAD_SIZE;
        for (i = 0; i < rcv_size / sizeof(int); i++) {
            pr_err("recv buf[%d] = 0x%08x", i, buffer[i]);
        }
        if (ret) {
            pr_err("rcv buf fail:%d", ret);
            goto exit;
        }
#endif
        buf_size = rcv_size + FS19XX_AFE_HEADER_LEN * sizeof(uint32_t);
        buffer[0] = buf_size;
        ret = copy_to_user((void __user *)buf, (void *)buffer, buf_size);
        if (ret) {
            pr_err("copy to user fail:%d", ret);
            goto exit;
        }
        pr_err("recv buf success");
    }
exit:
    kfree(buffer);

    return ret;
}

int fs19xx_set_param_name(void __user *param_name)
{
    int ret;
    int boxid_len = 64;

    memset(g_box_id, 0, boxid_len);
    ret = copy_from_user(g_box_id,(char *)param_name, boxid_len);
    if(ret < 0){
        pr_err("fs19xx_set_param_name fail");
    }
    pr_info("fs19xx set box id:%s", g_box_id);

    return ret;
}

int fs19xx_get_param_name(void __user *param_name)
{
    int ret;

    ret = copy_to_user(param_name, g_box_id, strlen(g_box_id) + 1);
    if(ret < 0){
        pr_err("fs19xx_get_param_name fail");
    }

    return ret;
}

static long fs19xx_misc_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    fs19xx_dev_t *fs19xx_dev;
    struct miscdevice *dev;
    int ret = 0;

    if (filp == NULL || filp->private_data == NULL) {
        pr_err("bad parameters");
        return -EINVAL;
    }
    dev = filp->private_data;
    fs19xx_mutex_lock();
    fs19xx_dev = container_of(dev, fs19xx_dev_t, fs19xx_misc);
    if (fs19xx_dev == NULL) {
        pr_err("fs19xx_dev is NULL");
        fs19xx_mutex_unlock();
        return -EINVAL;
    }
    switch (cmd) {
    case I2C_SLAVE:
    case I2C_SLAVE_FORCE:
        if (arg >= FS19XX_ADDR_MIN && arg <= FS19XX_ADDR_MAX) {
            fs19xx_dev->client->addr = arg;
        } else {
            pr_err("invalid slave:%x", arg);
            ret = -ENODEV;
        }
        break;
    case FS19XX_IOC_SEND_APR:
        ret = fs19xx_misc_send_apr((void __user *)arg);
        if (ret) {
            pr_err("send apr fail:%d", ret);
        }
        break;
   case FS19XX_IOC_GET_PARAM_NAME:
       ret = fs19xx_get_param_name((void __user *)arg);
       if (ret < 0) {
            pr_err("fs19xx_get_param_namer fail:%d", ret);
       }
       break;
   case FS19XX_IOC_SET_PARAM_NAME:
       ret = fs19xx_set_param_name((void __user *)arg);
       if (ret < 0) {
            pr_err("fs19xx_set_param_namer fail:%d", ret);
       }
        break;
    default:
        pr_err("bad ioctl cmd:%u", cmd);
        ret = -EINVAL;
    }
    fs19xx_mutex_unlock();

    return ret;
}

#if defined(CONFIG_COMPAT)
static long fs19xx_misc_compat_ioctl(struct file *filp, unsigned int cmd,
        unsigned long arg)
{
    switch (cmd) {
    case FS19XX_IOC_SEND_APR32:
        cmd = FS19XX_IOC_SEND_APR;
        break;
   case FS19XX_IOC_GET_PARAM_NAME32:
       cmd = FS19XX_IOC_GET_PARAM_NAME;
       break;
   case FS19XX_IOC_SET_PARAM_NAME32:
       cmd = FS19XX_IOC_SET_PARAM_NAME;
       break;
    default:
        break;
    }
    return fs19xx_misc_ioctl(filp, cmd, (unsigned long)compat_ptr(arg));
}
#endif

static const struct file_operations fs19xx_file_ops =
{
    .owner    = THIS_MODULE,
    .open     = fs19xx_misc_open,
    .unlocked_ioctl = fs19xx_misc_ioctl,
#if defined(CONFIG_COMPAT)
    .compat_ioctl = fs19xx_misc_compat_ioctl,
#endif
    .llseek   = no_llseek,
    .read     = fs19xx_misc_read,
    .write    = fs19xx_misc_write,
};

static int fs19xx_ext_reset(fs19xx_dev_t *fs19xx_dev)
{
    if (fs19xx_dev == NULL) {
        return -EINVAL;
    }
    if (gpio_is_valid(fs19xx_dev->rst_gpio)) {
        pr_info("reset pin1");
        gpio_set_value(fs19xx_dev->rst_gpio, 0); // low
        fs19xx_delay_ms(10); // mdelay 10ms
        gpio_set_value(fs19xx_dev->rst_gpio, 1); // high
        fs19xx_delay_ms(1); // mdelay 1ms
    }
    if (gpio_is_valid(fs19xx_dev->rst_gpio2)) {
        pr_info("reset pin2");
        gpio_set_value(fs19xx_dev->rst_gpio2, 0); // low
        fs19xx_delay_ms(10); // mdelay 10ms
        gpio_set_value(fs19xx_dev->rst_gpio2, 1); // high
        fs19xx_delay_ms(1); // mdelay 1ms
    }
    return 0;
}

#ifdef CONFIG_OF
static int fs19xx_parse_dts(struct i2c_client *i2c, fs19xx_dev_t *fs19xx_dev)
{
    struct device_node *np = i2c->dev.of_node;
    int ret;

    if (fs19xx_dev == NULL || np == NULL) {
        return -EINVAL;
    }

    fs19xx_dev->rst_gpio = of_get_named_gpio(np, "fsm,rst-gpio", 0);
    if (gpio_is_valid(fs19xx_dev->rst_gpio)) {
        ret = devm_gpio_request_one(&i2c->dev, fs19xx_dev->rst_gpio,
            GPIOF_OUT_INIT_LOW, "FS19XX_RST");
        if (ret) {
            pr_err("request gpio fail:%d", ret);
            return ret;
        }
    }
    fs19xx_dev->rst_gpio2 = of_get_named_gpio(np, "fsm,rst-gpio2", 0);
    if (gpio_is_valid(fs19xx_dev->rst_gpio2)) {
        ret = devm_gpio_request_one(&i2c->dev, fs19xx_dev->rst_gpio2,
            GPIOF_OUT_INIT_LOW, "FS19XX_RST2");
        if (ret) {
            pr_err("request gpio fail:%d", ret);
            return ret;
        }
    }
    pr_info("fs19xx rst_gpio:%d, rst_gpio2:%d", fs19xx_dev->rst_gpio, fs19xx_dev->rst_gpio2);

    return 0;
}

static struct of_device_id fs19xx_match_tbl[] = {
    { .compatible = "foursemi,fs16xx" },
    { .compatible = "foursemi,fs18xx" },
    { .compatible = "foursemi,fs19xx" },
    { .compatible = "foursemi,fs1894" },
    { },
};
MODULE_DEVICE_TABLE(of, fs19xx_match_tbl);
#endif

static int fs19xx_i2c_probe(struct i2c_client *i2c, const struct i2c_device_id *id)
{
#ifdef FS19XX_USE_SMARTPAKIT
    struct smartpa_vendor_info vendor_info;
#endif
    fs19xx_dev_t *fs19xx_dev = NULL;
    uint16_t dev_id;
    int addr, ret;
    int ndev = 0;

    pr_debug("enter");
    if (g_fs19xx_inited) {
        return -EINVAL;
    }
    if (!i2c_check_functionality(i2c->adapter, I2C_FUNC_I2C)) {
        pr_err("check_functionality failed");
        return -EIO;
    }

    fs19xx_dev = devm_kzalloc(&i2c->dev, sizeof(fs19xx_dev_t), GFP_KERNEL);
    if (fs19xx_dev == NULL) {
        return -ENOMEM;
    }
#ifdef CONFIG_OF
    ret = fs19xx_parse_dts(i2c, fs19xx_dev);
    if (ret) {
        dev_err(&i2c->dev, "parse DTS node fail:%d", ret);
    }
#endif
    fs19xx_ext_reset(fs19xx_dev);
    for (addr = FS19XX_ADDR_MIN; addr < FS19XX_ADDR_MAX; addr++) {
        i2c->addr = addr;
        ret = fs19xx_i2c_reg_read(i2c, FS19XX_REG_ID, &dev_id);
        if (ret) {
            continue;
        }
        pr_info("DEV_ID[%02X-%02X]:%04X", addr, FS19XX_REG_ID, dev_id);
        if (HIGH8(dev_id) == FS19NH_DEV_ID) {
            ndev++;
        }
    }
    if (ndev == 0) {
        pr_err("not found device!");
        return -EINVAL;
    } else {
        pr_info("found %d devices", ndev);
    }
#ifdef FS19XX_USE_SMARTPAKIT
    vendor_info.vendor = FS19XX_VENDOR_ID;
    vendor_info.chip_model = "fs19xx";
    smartpakit_set_info(&vendor_info);
#endif

    fs19xx_dev->client = i2c;
    fs19xx_dev->dev = &i2c->dev;
    fs19xx_dev->i2c_addr = i2c->addr;
    fs19xx_dev->fs19xx_misc.minor = MISC_DYNAMIC_MINOR;
    fs19xx_dev->fs19xx_misc.name = FS19XX_I2C_NAME;
    fs19xx_dev->fs19xx_misc.fops = &fs19xx_file_ops;
    i2c_set_clientdata(i2c, fs19xx_dev);
    ret = misc_register(&fs19xx_dev->fs19xx_misc);
    if (ret) {
        pr_err("misc register fail:%d", ret);
    }
    g_fs19xx_inited = true;
    pr_info("probe completed");

    return ret;
}

static int fs19xx_i2c_remove(struct i2c_client *i2c)
{
    fs19xx_dev_t *fs19xx_dev = i2c_get_clientdata(i2c);

    pr_debug("enter");
    if (fs19xx_dev) {
        misc_deregister(&fs19xx_dev->fs19xx_misc);
        devm_kfree(&i2c->dev, fs19xx_dev);
    }
    mutex_destroy(&fs19xx_mutex);

    return 0;
}

static void fs19xx_i2c_shutdown(struct i2c_client *i2c)
{
    pr_info("i2c shutdown");
}

static const struct i2c_device_id fs19xx_i2c_id[] = {
    { FS19XX_I2C_NAME, 0 },
    { }
};
MODULE_DEVICE_TABLE(i2c, fs19xx_i2c_id);

static struct i2c_driver fs19xx_i2c_driver = {
    .driver = {
        .name  = FS19XX_I2C_NAME,
        .owner = THIS_MODULE,
#ifdef CONFIG_OF
        .of_match_table = of_match_ptr(fs19xx_match_tbl),
#endif
    },
    .probe =    fs19xx_i2c_probe,
    .remove =   fs19xx_i2c_remove,
    .shutdown = fs19xx_i2c_shutdown,
    .id_table = fs19xx_i2c_id,
};

static int __init fs19xx_i2c_init(void)
{
    int ret = 0;
    ret = i2c_add_driver(&fs19xx_i2c_driver);
    if (ret) {
        pr_err("add driver fail, delete");
        i2c_del_driver(&fs19xx_i2c_driver);
    }
    return ret;
}

static void __exit fs19xx_i2c_exit(void)
{
    i2c_del_driver(&fs19xx_i2c_driver);
}

//module_init(fs19xx_i2c_init);
late_initcall_sync(fs19xx_i2c_init);
module_exit(fs19xx_i2c_exit);

MODULE_AUTHOR("FourSemi SW <support@foursemi.com>");
MODULE_DESCRIPTION("FourSemi Smart PA i2c driver");
MODULE_LICENSE("GPL");
