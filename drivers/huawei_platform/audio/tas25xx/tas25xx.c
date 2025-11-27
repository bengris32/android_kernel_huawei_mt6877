/*
** =============================================================================
** Copyright (c) 2016  Texas Instruments Inc.
**
** This program is free software; you can redistribute it and/or modify it under
** the terms of the GNU General Public License as published by the Free Software
** Foundation; version 2.
**
** This program is distributed in the hope that it will be useful, but WITHOUT
** ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
** FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
**
** File:
**     tas25xx.c
**
** Description:
**     misc driver for Texas Instruments TAS25XX High Performance 4W Smart Amplifier
**
** =============================================================================
*/
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/regmap.h>
#include <linux/miscdevice.h>
#include <linux/i2c-dev.h>
#include <linux/uaccess.h>
#include <linux/firmware.h>
#ifdef CONFIG_COMPAT
#include <linux/compat.h>
#endif
#include <linux/of_gpio.h>
#include "tas25xx-dsp.h"
#include "tas25xx-regbin.h"
#include "tas25xx.h"
#include "dsm_audio/dsm_audio.h"
#include "smartpakit.h"
#include "tas25xx-rw.h"
#include "tas25xx-ctl.h"

#define SMARTAMP_MODULE_NAME	("tas25xx")
#define TI_VENDOR_ID		(2)
#define MAX_LENGTH 		(128)

static const char *dts_tag[] = {
	"ti,topleft-channel",
	"ti,topright-channel",
	"ti,bottomleft-channel",
	"ti,bottomright-channel",
	"ti,reset-gpio",
	"ti,i2c-spi-gpio"
};
extern const char *regbin_name;

extern const char *blocktype[5];

static char gSysCmdLog[MaxCmd][256];

void tas25xx_select_tuningprm_cfg(void* pContext, int prm, int cfg_no, int regbin_conf_no);

void tas25xx_select_bypassprm(void* pContext, int regbin_conf_no);

void tas25xx_regdump(struct tas25xx_priv *p_tas25xx);

int tas25xx_load_block_git_show(struct tas25xx_priv* pTAS25XX, struct TBlock* pBlock,
	char *buf, int *length);

static bool tas25xx_volatile(struct device *dev, unsigned int reg)
{
	return true;
}

static bool tas25xx_writeable(struct device *dev, unsigned int reg)
{
	return true;
}

static const struct regmap_config tas25xx_i2c_regmap = {
	.reg_bits = 8,
	.val_bits = 8,
	.writeable_reg = tas25xx_writeable,
	.volatile_reg = tas25xx_volatile,
	.cache_type = REGCACHE_NONE,
	.max_register = 1 * 128,
};

static void tas25xx_gpio_config(int gpioNum, bool stateFlag)
{
       if (stateFlag) {
               gpio_direction_output(gpioNum, 1);
       } else {
               gpio_direction_output(gpioNum, 0);
       }

       return;
}

static int tas25xx_parse_dt(struct device *dev, struct tas25xx_priv *pTAS25XX)
{
	struct device_node *np = dev->of_node;
	int rc = 0, i = 0, ndev = 0;;

	for(i = 0, ndev = 0; i < MaxChn; i++) {
		rc = of_property_read_u32(np, dts_tag[i], &(pTAS25XX->tasdevice[ndev].mnI2CAddr));
		if (rc) {
			dev_err(dev, "Looking up %s property in node %s failed %d\n",
				dts_tag[i], np->full_name, rc);
			continue;
		} else {
			dev_dbg(dev, "%s=0x%02x", dts_tag[i], pTAS25XX->tasdevice[ndev].mnI2CAddr);
			ndev++;
		}
	}
	pTAS25XX->ndev = ndev;
	pTAS25XX->mnResetGpio =
		of_get_named_gpio(np, dts_tag[i], 0);
	if (gpio_is_valid(pTAS25XX->mnResetGpio)) {
		rc = gpio_request(pTAS25XX->mnResetGpio,
					"TAS25XX_4PA_RESET");
		if (rc) {
			dev_err(dev, "%s:%u Failed to request gpio %d\n",
					__func__, __LINE__, pTAS25XX->mnResetGpio);
			pTAS25XX->mnResetGpio = -1;
		}
	} else {
		dev_err(dev, "Looking up %s property in node %s failed %d\n",
			dts_tag[i], np->full_name, pTAS25XX->mnResetGpio);
		pTAS25XX->mnResetGpio = -1;
	}
	i++;
	pTAS25XX->mnI2CSPIGpio =
		of_get_named_gpio(np, dts_tag[i], 0);
	if (gpio_is_valid(pTAS25XX->mnI2CSPIGpio)) {
		rc = gpio_request(pTAS25XX->mnI2CSPIGpio,"I2C_SPI_PIN");
		if(!rc) {
			tas25xx_gpio_config(pTAS25XX->mnI2CSPIGpio, false);
			dev_info(dev, "%s = %d", dts_tag[i], pTAS25XX->mnI2CSPIGpio);
		} else dev_err(dev, "%s:%u Failed to request gpio %d\n",
					__func__, __LINE__,	pTAS25XX->mnI2CSPIGpio);	
	} else {
		dev_err(dev, "Looking up %s property in node %s failed %d\n",
			dts_tag[i], np->full_name, pTAS25XX->mnI2CSPIGpio);
	}
	return rc;
}

static void tiload_route_IO(struct tas25xx_priv *pTAS25XX, unsigned int bLock)
{
	if (bLock)
		pTAS25XX->write(pTAS25XX, pTAS25XX->rwinfo.mnCurrentChannel,
				0xAFFEAFFE, 0xBABEBABE);
	else
		pTAS25XX->write(pTAS25XX, pTAS25XX->rwinfo.mnCurrentChannel,
				0xBABEBABE, 0xAFFEAFFE);
}

static long tas25xx_ioctl(struct file *f, unsigned int cmd, void __user *arg)
{
	struct miscdevice *dev = f->private_data;
	struct tas25xx_priv *pTAS25XX = container_of(dev, struct tas25xx_priv, misc_dev);
	int ret = 0, i = 0;
	unsigned long val = 0;
	/* Misc Lock Hold */
	mutex_lock(&pTAS25XX->file_lock);
	switch(cmd) {
		case TILOAD_IOMAGICNUM_GET:
			dev_info(pTAS25XX->dev,
				"%s, cmd=TILOAD_IOMAGICNUM_GET\n", __func__);
			ret = copy_to_user(arg, &pTAS25XX->magic_num, sizeof(int));
			break;

		case TILOAD_IOMAGICNUM_SET:
			dev_info(pTAS25XX->dev,
				"%s, cmd=TILOAD_IOMAGICNUM_SET\n", __func__);
			ret = copy_from_user(&pTAS25XX->magic_num, arg, sizeof(int));
			tiload_route_IO(pTAS25XX, pTAS25XX->magic_num);
			break;
		case TILOAD_BPR_READ:
			dev_info(pTAS25XX->dev,
				"%s, cmd=TILOAD_BPR_READ\n", __func__);
			break;
		case TILOAD_BPR_WRITE:
			{
				struct BPR bpr;
				ret = copy_from_user(&bpr, arg, sizeof(struct BPR));
				dev_info(pTAS25XX->dev,
					"TILOAD_BPR_WRITE: 0x%02X, 0x%02X, 0x%02X\n\r",
					bpr.nBook, bpr.nPage, bpr.nRegister);
			}
			break;
		case TILOAD_IOCTL_SET_CHL:
			mutex_lock(&pTAS25XX->dev_lock);
			{
				unsigned char addr = 0;
				ret = copy_from_user(&val, arg, sizeof(int));
				addr = (unsigned char)(val>>1);
				dev_info(pTAS25XX->dev,
					"%s, cmd=TILOAD_IOCTL_SET_CHL\n", __func__);

				for(i = 0; i < pTAS25XX->ndev; i++) {
					if(pTAS25XX->tasdevice[i].mnI2CAddr == addr) {
						pTAS25XX->rwinfo.mnCurrentChannel = i;
						pTAS25XX->client->addr = addr;
						dev_info(pTAS25XX->dev,
							"TILOAD_IOCTL_SET_CHL(%d)=0x%x\n", i, addr);
						break;
					}
				}
				if(i == pTAS25XX->ndev) {
					dev_err(pTAS25XX->dev, "TILOAD_IOCTL_SET_CHL: err\n\r");
				}
			}
			mutex_unlock(&pTAS25XX->dev_lock);
			break;
		case TILOAD_IOCTL_SET_CALIBRATION:
			dev_info(pTAS25XX->dev,
				"%s, cmd=TILOAD_IOCTL_SET_CALIBRATION\n", __func__);
			ret = copy_from_user(&val, arg, sizeof(val));
			if (ret == 0) {
				for(i = 0; i < pTAS25XX->ndev; i++)
					pTAS25XX->set_calibration(pTAS25XX, i, val);
			} else {
				dev_err(pTAS25XX->dev,
					"%s:%u: error copy from user cmd=TILOAD_IOCTL_SET_CALIBRATION=0x%08lx\n", 
					__func__, __LINE__, TILOAD_IOCTL_SET_CALIBRATION);
			}
			break;

		case TILOAD_IOC_MAGIC_PA_INIT:
			{
				struct smartpa_info a;
				ret = copy_from_user(&a, arg, sizeof(struct smartpa_info));

				ret = tas25xx_init(pTAS25XX, a.spkvendorid);
				if(ret == 0) {
					a.ndev = (pTAS25XX->ndev < MaxChn)?pTAS25XX->ndev:MaxChn;
					for(i = 0; i < a.ndev; i++) {
						a.i2c_list[i] = pTAS25XX->tasdevice[i].mnI2CAddr;
					}
					ret = copy_to_user(arg, &a, sizeof(struct smartpa_info));
				} else {
					dev_err(pTAS25XX->dev,
						"%s:%u: Init error cmd=TILOAD_IOC_MAGIC_PA_INIT=0x%08lx\n",
						__func__, __LINE__, TILOAD_IOC_MAGIC_PA_INIT);
				}
			}
			break;

		case TILOAD_IOC_MAGIC_SET_DEFAULT_CALIB_PRI:

			break;
		case TILOAD_IOC_MAGIC_POWERON:
			{
				struct smartpa_params param;
				ret = copy_from_user(&param, arg, sizeof(struct smartpa_params));
				if(ret == 0) {
					if(param.mProg == 1) {
						tas25xx_select_bypassprm(pTAS25XX, param.regscene);
					} else {
						tas25xx_select_tuningprm_cfg(pTAS25XX, param.mProg, param.config, param.regscene);
					}
					tas25xx_select_cfg_blk(pTAS25XX, param.regscene, TAS25XX_BIN_BLK_PRE_POWER_UP);
				} else {
					dev_err(pTAS25XX->dev,
						"%s:%u: error copy from user cmd=TILOAD_IOC_MAGIC_POWERON=0x%08lx\n", 
						__func__, __LINE__, TILOAD_IOC_MAGIC_POWERON);
				}
			}
			break;
		case TILOAD_IOC_MAGIC_PA_DEINIT:
			tas25xx_deinit(pTAS25XX);
			break;
		case TILOAD_IOC_MAGIC_POWER_OFF:
			{
				struct smartpa_params param;
				ret = copy_from_user(&param, (struct smartpa_params *)arg, sizeof(struct smartpa_params));
				if(ret == 0) {
					tas25xx_select_cfg_blk(pTAS25XX, param.regscene, TAS25XX_BIN_BLK_POST_SHUTDOWN);
					dev_info(pTAS25XX->dev,
						"%s:%u: cmd=TILOAD_IOC_MAGIC_POWER_OFF=0x%08lx:mProg = %d, config = %d, regscene = %d\n", 
						__func__, __LINE__, TILOAD_IOC_MAGIC_POWER_OFF, param.mProg, param.config, param.regscene);
				} else {
					dev_err(pTAS25XX->dev,
						"%s:%u: error copy from user cmd=TILOAD_IOC_MAGIC_POWER_OFF=0x%08lx\n", 
						__func__, __LINE__, TILOAD_IOC_MAGIC_POWER_OFF);
				}
			}
			break;
		case TILOAD_IOC_REGS_DUMP:
			tas25xx_regdump(pTAS25XX);
			break;
		case I2C_SLAVE:
		case I2C_SLAVE_FORCE:
			mutex_lock(&pTAS25XX->dev_lock);
			//val = (unsigned long)arg;
			ret = copy_from_user(&val, arg, sizeof(int));
			if (ret == 0) {
				for(i = 0; i < pTAS25XX->ndev; i++) {
					if(pTAS25XX->tasdevice[i].mnI2CAddr == val) {
						pTAS25XX->rwinfo.mnCurrentChannel = i;
						pTAS25XX->client->addr = val;
						break;
					}
				}

				if(i == pTAS25XX->ndev) {
					ret = -EINVAL;
					dev_err(pTAS25XX->dev, "%s:%u:val=0x%02lx:Invalid i2c address\n",
						__func__, __LINE__,val);
				}
			} else {
				dev_err(pTAS25XX->dev, "%s:%u:ret=0x%08x:get i2c address err!\n",
					__func__, __LINE__, ret);
			}
			mutex_unlock(&pTAS25XX->dev_lock);
			break;
		default:
			dev_info(pTAS25XX->dev, "%s:COMMAND = 0x%08x Not Imple\n",__func__, cmd);
			break;
	}
	/* Misc Lock Release*/
	mutex_unlock(&pTAS25XX->file_lock);
	return ret;
}

static long tas25xx_unlocked_ioctl(struct file *f,
	unsigned int cmd, unsigned long arg)
{
	return tas25xx_ioctl(f, cmd, (void __user *)arg);
}


#ifdef CONFIG_COMPAT
static long tas25xx_compat_ioctl(struct file *f,
	unsigned int cmd, unsigned long arg)
{
	struct miscdevice *dev = f->private_data;
	struct tas25xx_priv *pTAS25XX = container_of(dev, struct tas25xx_priv, misc_dev);
	unsigned int cmd64;

	switch (cmd) {
		case TILOAD_COMPAT_IOMAGICNUM_GET:
			dev_info(pTAS25XX->dev,
				"%s, TILOAD_COMPAT_IOMAGICNUM_GET=0x%08x\n",
				__func__, cmd);
			cmd64 = TILOAD_IOMAGICNUM_GET;
			break;

		case TILOAD_COMPAT_IOMAGICNUM_SET:
			dev_info(pTAS25XX->dev,
				"%s, TILOAD_COMPAT_IOMAGICNUM_SET=0x%x\n",
				__func__, cmd);
			cmd64 = TILOAD_IOMAGICNUM_SET;
			break;

		case TILOAD_COMPAT_BPR_READ:
			dev_info(pTAS25XX->dev, "%s, TILOAD_COMPAT_BPR_READ=0x%x\n",
				__func__, cmd);
			cmd64 = TILOAD_BPR_READ;
			break;

		case TILOAD_COMPAT_BPR_WRITE:
			dev_info(pTAS25XX->dev, "%s, TILOAD_COMPAT_BPR_WRITE=0x%x\n",
				__func__, cmd);
			cmd64 = TILOAD_BPR_WRITE;
			break;
			
		case TILOAD_IOC_MAGIC_PA_DEINIT_COMPAT:
			cmd64 = TILOAD_IOC_MAGIC_PA_DEINIT;
			break;
		case TILOAD_IOC_MAGIC_PA_INIT_COMPAT:
			cmd64 = TILOAD_IOC_MAGIC_PA_INIT;
			break;
		case TILOAD_IOC_MAGIC_POWER_OFF_COMPAT:
			cmd64 = TILOAD_IOC_MAGIC_POWER_OFF;
			break;
		case TILOAD_IOC_MAGIC_SET_DEFAULT_CALIB_PRI_COMPAT:
			cmd64 = TILOAD_IOC_MAGIC_SET_DEFAULT_CALIB_PRI;
			break;
		case TILOAD_IOC_MAGIC_POWERON_COMPAT:
			cmd64 = TILOAD_IOC_MAGIC_POWERON;
			break;
		case TILOAD_COMPAT_IOCTL_SET_CHL:
			cmd64 = TILOAD_IOCTL_SET_CHL;
			break;
		case TILOAD_COMPAT_IOCTL_SET_CALIBRATION:
			cmd64 = TILOAD_IOCTL_SET_CALIBRATION;
			break;
		case TILOAD_IOC_REGS_DUMP_COMPAT:
			cmd64 = TILOAD_IOC_REGS_DUMP;
			break;
		case I2C_SLAVE:
		case I2C_SLAVE_FORCE:
			cmd64 = cmd;
			break;
		default:
			dev_info(pTAS25XX->dev, "%s:COMMAND = 0x%08x Not Imple\n",__func__, cmd);
			return 0;
		}
	return tas25xx_ioctl(f, cmd64, (void __user *)arg);
}
#endif

static ssize_t tiload_read(struct file *file, char *buf,
			size_t count, loff_t *ppos)
{
	struct miscdevice *dev = file->private_data;
	struct tas25xx_priv *pTAS25XX = container_of(dev, struct tas25xx_priv, misc_dev);
	int ret = 0;
	static char rd_data[MAX_LENGTH + 1];
	unsigned int nCompositeRegister = 0, Value = 0;
	char reg_addr = 0;
	size_t size = 0;

	mutex_lock(&pTAS25XX->file_lock);

	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		size = -EINVAL;
		goto EXIT;
	}

	if (count > MAX_LENGTH) {
		dev_err(pTAS25XX->dev,
			"Max %d bytes can be read\n", MAX_LENGTH);
		size = -EINVAL;
		goto EXIT;
	}

	/* copy register address from user space  */
	size = copy_from_user(&reg_addr, buf, 1);
	if (size != 0) {
		dev_err(pTAS25XX->dev, "read: copy_from_user failure\n");
		size = -EINVAL;
		goto EXIT;
	}

	size = count;

	nCompositeRegister = TAS25XX_REG(pTAS25XX->rwinfo.mBook, pTAS25XX->rwinfo.mPage, reg_addr);

	if (count == 1) {
		ret = pTAS25XX->read(pTAS25XX, pTAS25XX->rwinfo.mnCurrentChannel,
				     nCompositeRegister, &Value);
		if (ret >= 0) {
			rd_data[0] = (char) Value;
		}
	} else if (count > 1) {
		ret = pTAS25XX->bulk_read(pTAS25XX, pTAS25XX->rwinfo.mnCurrentChannel, nCompositeRegister,
					  rd_data, size);
	
		if (ret < 0) {
			dev_err(pTAS25XX->dev,
				"%s, %u, ret=%d, count=%zu error happen!\n",
				__func__, __LINE__, ret, count);
			size = ret;
			goto EXIT;
		}
	}

	if (size != count)
		dev_err(pTAS25XX->dev,
		"read %d registers from the codec\n", (int) size);

	if (copy_to_user(buf, rd_data, size) != 0) {
		dev_err(pTAS25XX->dev, "%s :copy_to_user failed\n", __func__);
		size = -EINVAL;
	}

EXIT:
	mutex_unlock(&pTAS25XX->file_lock);
	return size;
}

static ssize_t tiload_write(struct file *file, const char *buf,
				size_t count, loff_t *ppos)
{
	struct miscdevice *dev = file->private_data;
	struct tas25xx_priv *pTAS25XX = container_of(dev, struct tas25xx_priv, misc_dev);

	static char wr_data[MAX_LENGTH + 1];
	char *pData = wr_data;
	size_t size = 0;
	unsigned int nCompositeRegister = 0;
	unsigned int nRegister = 0;
	int ret = 0;

	mutex_lock(&pTAS25XX->file_lock);

	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		size = -EINVAL;
		goto EXIT;
	}

	if (count > MAX_LENGTH) {
		dev_err(pTAS25XX->dev, "Max %d bytes can be read\n", MAX_LENGTH);
		size = -EINVAL;
		goto EXIT;
	}

	/* copy buffer from user space	*/
	size = copy_from_user(wr_data, buf, count);
	if (size != 0) {
		dev_err(pTAS25XX->dev, "copy_from_user failure %lu bytes\n", size);
		size = -EINVAL;
		goto EXIT;
	}

	nRegister = wr_data[0];
	size = count;
	if ((nRegister == 127) && (pTAS25XX->rwinfo.mPage == 0)) {
		pTAS25XX->rwinfo.mBook = wr_data[1];
		goto EXIT;
	}

	if (nRegister == 0) {
		pTAS25XX->rwinfo.mPage = wr_data[1];
		pData++;
		count--;
	}

	nCompositeRegister = TAS25XX_REG(pTAS25XX->rwinfo.mBook, pTAS25XX->rwinfo.mPage, nRegister);
	if (count == 2) {
		ret = pTAS25XX->write(pTAS25XX, pTAS25XX->rwinfo.mnCurrentChannel,
					nCompositeRegister, pData[1]);
	} else if (count > 2) {
		ret = pTAS25XX->bulk_write(pTAS25XX, pTAS25XX->rwinfo.mnCurrentChannel,
					nCompositeRegister, &pData[1], count - 1);
	}

	if (ret < 0) {
		size = ret;
		dev_err(pTAS25XX->dev,
			"%s, %d, ret=%d, count=%zu, ERROR Happen\n",
			__func__, __LINE__, ret, count);
	}

EXIT:
	mutex_unlock(&pTAS25XX->file_lock);
	return size;
}

static ssize_t dspfwinfo_list_show(struct device *dev,
				   struct device_attribute *attr, char *buf)
{
	struct tas25xx_priv *pTAS25XX = dev_get_drvdata(dev);
	struct TFirmware* pFirmware = NULL;
	struct TProgram* pProgram = NULL;
	struct TConfiguration* pConfiguration = NULL;
	struct tas25xx_dspfw_hdr* pFw_hdr = NULL;
	const int size = PAGE_SIZE;
	int n = 0, i = 0, j = 0;
	mutex_lock(&pTAS25XX->file_lock);

	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		goto EXIT;
	}

	if(pTAS25XX == NULL) {
		if(n + 42 < size) {
			n += scnprintf(buf+n, size -n, "ERROR: Can't find tas25xx_priv handle!\n\r");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
		}
		goto EXIT;
	}
	pFirmware = pTAS25XX->mpFirmware;
	if(pFirmware == NULL) {
		if(n + 42 < size) {
			n += scnprintf(buf+n, size -n, "ERROR: No data in pTAS25XX->mpFirmware!\n\r");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
		}
		goto EXIT;
	}
	pFw_hdr = &(pFirmware->fw_hdr);
	if(pFw_hdr->ndev != pTAS25XX->ndev) {
		if(n + 65 < size) {
			n += scnprintf(buf+n, size -n, "ERROR: device is NOT same between DTS(%u) and DSP(%u) firmware!\n\r",
				pTAS25XX->ndev, pFw_hdr->ndev);
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
		}
		goto EXIT;
	}
	if(n + 320 < size) {
		n += scnprintf(buf+n, size -n, "%s\n%s format\nGenerated by PPC3V0x%X\n",
			pTAS25XX->dsp_binaryname, pFirmware->bKernelFormat==true?"Kernel":"Git",
			pFw_hdr->mnFixedHdr.mnPPCVersion);
	} else {
		scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
		n = PAGE_SIZE;
		goto EXIT;
	}
	if(n + 12 < size) {
		n += scnprintf(buf+n, size -n, "\nndev: %u\n\r", pFw_hdr->ndev);
	} else {
		scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
		n = PAGE_SIZE;
		goto EXIT;
	}
	if(n + 16 < size) {
		n += scnprintf(buf+n, size-n, "mnPrograms: %d\n\r", pFirmware->mnPrograms);
	} else {
		scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
		n = PAGE_SIZE;
		goto EXIT;
	}

	for(i = 0; i < pFirmware->mnPrograms; i++) {
		pProgram = &(pFirmware->mpPrograms[i]);
		if(NULL == pProgram) {
			if(n + 33 < size) {
				n += scnprintf(buf+n, size -n, "ERROR: No data in pProgram[%d]!\n\r", i);
			} else {
				scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
				n = PAGE_SIZE;
			}
			goto EXIT;
		}
		if(n + 21 < size) {
			n += scnprintf(buf+n, size-n, "\tProgramName:\t");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			goto EXIT;
		}
		for (j = 0; j < 64; j++) {
			if(n + 2 < size) {
	        	n += scnprintf(buf+n, size-n, "%c", pProgram->mpName[j]);
			} else {
				scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
				n = PAGE_SIZE;
				goto EXIT;
			}
	    }
		if(n + 3 < size) {
			n += scnprintf(buf+n, size-n,"\n\r");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			goto EXIT;
		}
	}

	if(n + 22 < size) {
		n += scnprintf(buf+n, size-n, "mnConfigurations: %d\n\r", pFirmware->mnConfigurations);
	} else {
		scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
		n = PAGE_SIZE;
		goto EXIT;
	}
	for (i = 0; i < pFirmware->mnConfigurations; i++) {
        if(n + 16 < size) {
			n += scnprintf(buf+n, size-n, "\tnConfig:%d\n\r", i);
		}  else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			goto EXIT;
		}
        pConfiguration = &(pFirmware->mpConfigurations[i]);
		if(NULL == pConfiguration) {
			if(n + 37 < size) {
				n += scnprintf(buf+n, size -n, "ERROR: No data pConfiguration[%d]!\n\r", i);
			} else {
				scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
				n = PAGE_SIZE;
			}
			goto EXIT;
		}
        if(n + 16 < size) {
			n += scnprintf(buf+n, size -n, "\tConfigName:");
        } else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			goto EXIT;
        }
        for (j = 0; j < 64; j++) {
			if(n + 2 < size) {
            	n += scnprintf(buf+n, size -n, "%c", pConfiguration->mpName[j]);
			} else {
				scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
				n = PAGE_SIZE;
				goto EXIT;
			}
        }
		if(n + 19 < size) {
			n += scnprintf(buf+n, size -n, "\tProgram:0x%02x\n\r", pConfiguration->mProgram);
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			goto EXIT;
		}
		if(n + 3 < size) {
			n += scnprintf(buf+n, size-n,"\n\r");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			goto EXIT;
		}
	}
EXIT:
	mutex_unlock(&pTAS25XX->file_lock);
	return n;

}

static ssize_t i2c_address_show(struct device *dev,
				  struct device_attribute *attr, char *buf)
{
	struct tas25xx_priv *p_tas25xx = dev_get_drvdata(dev);
	const int size = 20;
	int n = 0;

	if (buf == NULL) {
		pr_err("%s:buf is NULL\n", __func__);
		return n;
	}

	n += scnprintf(buf, size, "Active SmartPA-0x%02x\n\r", p_tas25xx->client->addr);

	return n;
}

static ssize_t reg_show(struct device *dev,
				   struct device_attribute *attr, char *buf)
{
	struct tas25xx_priv *p_tas25xx = dev_get_drvdata(dev);
	ssize_t len = 0;
	const int size = PAGE_SIZE;
	int data = 0;
	int n_result = 0;

	if (buf == NULL) {
		pr_err("%s:buf is NULL\n", __func__);
		return len;
	}

	if( p_tas25xx != NULL) {
		struct Tsyscmd *pSysCmd = &p_tas25xx->nSysCmd[RegSettingCmd];
		if(pSysCmd->bCmdErr == true) {
			len += scnprintf(buf, pSysCmd->bufLen, gSysCmdLog[RegSettingCmd]);
			goto EXIT;
		}
		//15 bytes
		len += scnprintf(buf+len, size-len, "i2c-addr: 0x%02x\n", p_tas25xx->tasdevice[pSysCmd->mnCurrentChannel].mnI2CAddr);
		//2560 bytes

		n_result = p_tas25xx->read(p_tas25xx, pSysCmd->mnCurrentChannel, TAS25XX_REG(pSysCmd->mnBook, pSysCmd->mnPage, pSysCmd->mnReg), &data);
		if (n_result < 0) {
			len += scnprintf(buf, size - len, "[SmartPA-%d]%s: read register failed\n", __LINE__, __func__);
			goto EXIT;
		}
		//20 bytes
		if(len + 25 <= size) {
			len += scnprintf(buf+len, size-len, "Chn%dB0x%02xP0x%02xR0x%02x:0x%02x\n",
				pSysCmd->mnCurrentChannel, pSysCmd->mnBook, pSysCmd->mnPage, pSysCmd->mnReg, data);
		} else {
			scnprintf(buf + PAGE_SIZE - 100, 100,
				"[SmartPA-%u]%s: mem is not enough: PAGE_SIZE = %lu\n",
				__LINE__, __func__, PAGE_SIZE);
			len = PAGE_SIZE;
		}

	}
EXIT:
	return len;
}

static ssize_t reg_store(struct device *dev, struct device_attribute *attr,
				      const char *buf, size_t count)
{
	struct tas25xx_priv *p_tas25xx = dev_get_drvdata(dev);
	int ret = 0;
	unsigned char kbuf[5];
	char *temp;
	int n_result = 0;
	struct Tsyscmd *pSysCmd = NULL;

	if (buf == NULL) {
		pr_err("%s:buf is NULL\n", __func__);
		return count;
	}

	if( p_tas25xx == NULL)
		return count;
		pSysCmd = &p_tas25xx->nSysCmd[RegSettingCmd];
		pSysCmd->bufLen = snprintf(gSysCmdLog[RegSettingCmd], 256, "command: echo chn 0xBK 0xPG 0xRG 0xXX> NODE\n"
			"chn is channel no. should be 1-digital; BK, PG, RG & XX must be 2-digitl HEX\n"
			"eg: echo 0 0x00 0x00 0x2 0xE1\n\r");

	if (count > 20) {
		temp = kmalloc(count, GFP_KERNEL);
		if (!temp) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegSettingCmd], 15, "No memory!\n");
			return -ENOMEM;
		}
		memcpy(temp, buf, count);
		ret = sscanf(temp, "%hd 0x%hhx 0x%hhx 0x%hhx 0x%hhx", (unsigned short *)&kbuf[0], &kbuf[1],
			&kbuf[2], &kbuf[3], &kbuf[4]);
		if (!ret) {
			pSysCmd->bCmdErr = true;
			kfree(temp);
			return -EFAULT;
		}
		pr_info("[SmartPA-%d]:%s: chn=%d, book=0x%02x page=0x%02x reg=0x%02x val=0x%02x, cnt=%d\n",
				__LINE__, __func__, kbuf[0], kbuf[1], kbuf[2],
				kbuf[3], kbuf[4], (int)count);
		if(kbuf[0] < p_tas25xx->ndev) {
			n_result = p_tas25xx->write(p_tas25xx, kbuf[0], TAS25XX_REG(kbuf[1], kbuf[2], kbuf[3]), kbuf[4]);
			if (n_result < 0){
				pSysCmd->bufLen += snprintf(gSysCmdLog[RegSettingCmd], 256 - pSysCmd->bufLen,
					"[SmartPA-%d]:%s write chn%dB0x%02xP0x%02xR0x%02x failed.\n\r",
					__LINE__, __func__, kbuf[0], kbuf[1], kbuf[2], kbuf[3]);
			} else {
				if(kbuf[3]&0x80) {
					pSysCmd->bCmdErr = true;
					pSysCmd->bufLen += snprintf(gSysCmdLog[RegSettingCmd], 46, "Register NO is larger than 0x7F!\n\r");
				} else {
					pSysCmd->bCmdErr = false;
					pSysCmd->mnCurrentChannel = kbuf[0];
					pSysCmd->mnBook = kbuf[1];
					pSysCmd->mnPage = kbuf[2];
					pSysCmd->mnReg = kbuf[3];
					gSysCmdLog[RegSettingCmd][0] = '\0';
					pSysCmd->bufLen = 0;
				}
			}
		} else {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegSettingCmd], 20, "Channel no err!\n\r");
		}
		kfree(temp);
	} else {
		pSysCmd->bCmdErr = true;
		ret = -1;
		pr_err("[SmartPA-%d]:%s count error.\n",__LINE__, __func__);
	}
	return count;
}

static ssize_t regdump_show(struct device *dev,	struct device_attribute *attr, char *buf)
{
	struct tas25xx_priv *p_tas25xx = dev_get_drvdata(dev);
	ssize_t len = 0;
	if (buf == NULL) {
		pr_err("%s:buf is NULL\n", __func__);
		goto EXIT;
	}
	if( p_tas25xx != NULL) {
		int i;
		const int size = PAGE_SIZE;
		int data = 0;
		int n_result = 0;
		struct Tsyscmd *pSysCmd = &p_tas25xx->nSysCmd[RegDumpCmd];
		if(pSysCmd->bCmdErr == true) {
			len = scnprintf(buf, PAGE_SIZE, gSysCmdLog[RegDumpCmd]);
			goto EXIT;
		}
		//15 bytes
		if(len + 20 <= size) {
		len += scnprintf(buf+len, size-len, "i2c-addr: 0x%02x\n\r",
			p_tas25xx->tasdevice[pSysCmd->mnCurrentChannel].mnI2CAddr);
		} else {
			scnprintf(buf + PAGE_SIZE - 100, 100,
				"[SmartPA-%u]%s: mem is not enough: PAGE_SIZE = %lu\n",
				__LINE__, __func__, PAGE_SIZE);
			len = PAGE_SIZE;
		}

		if(len + 30 <= size) {
			len += scnprintf(buf+len, size-len, "PGID: 0x%02x DeviceID: 0x%02x\n\r",
				p_tas25xx->tasdevice[pSysCmd->mnCurrentChannel].mPGID,
				p_tas25xx->tasdevice[pSysCmd->mnCurrentChannel].mDeviceID);
		} else {
			scnprintf(buf + PAGE_SIZE - 100, 100,
				"[SmartPA-%u]%s: mem is not enough: PAGE_SIZE = %lu\n",
				__LINE__, __func__, PAGE_SIZE);
			len = PAGE_SIZE;
		}
		//2560 bytes
		for (i = 0; i < 128; i++) {
			n_result = p_tas25xx->read(p_tas25xx, pSysCmd->mnCurrentChannel,
				TAS25XX_REG(pSysCmd->mnBook, pSysCmd->mnPage, i), &data);
			if (n_result < 0) {
				len += scnprintf(buf+len, size-len, "[SmartPA-%d]%s: read register failed!\n\r",
					__LINE__, __func__);
				break;
			}
			//20 bytes
			if(len + 20 <= size) {
				len += scnprintf(buf+len, size-len, "Chn%dB0x%02xP0x%02xR0x%02x:0x%02x\n",
					pSysCmd->mnCurrentChannel, pSysCmd->mnBook, pSysCmd->mnPage, i, data);
			} else {
				scnprintf(buf + PAGE_SIZE - 100, 100,
					"[SmartPA-%u]%s: mem is not enough: PAGE_SIZE = %lu\n",
					__LINE__, __func__, PAGE_SIZE);
				len = PAGE_SIZE;
				break;
			}
		}
		if(len + 40 <= size) 
			len += scnprintf(buf+len, size-len, "======caught smartpa reg end ======\n\r");
	}

EXIT:
	return len;
}
static ssize_t regdump_store(struct device *dev, struct device_attribute *attr,
				      const char *buf, size_t count)
{
	struct tas25xx_priv *p_tas25xx = dev_get_drvdata(dev);
	struct Tsyscmd *pSysCmd = NULL;
	int ret = 0;
	unsigned char kbuf[3];
	char *temp;

	if (buf == NULL) {
		pr_err("%s:buf is NULL\n", __func__);
		return count;
	}

	if( p_tas25xx == NULL)
		return count;
	pSysCmd = &p_tas25xx->nSysCmd[RegDumpCmd];
	pSysCmd->bufLen = snprintf(gSysCmdLog[RegDumpCmd], 256, "command: echo chn 0xBK 0xPG > NODE\n"
		"chn is channel no; BK & PG must be 2-digitl HEX\neg: echo 0 0x00 0x00\n\r");

	if (count > 9) {
		temp = kmalloc(count, GFP_KERNEL);
		if (!temp) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegDumpCmd], 20, "No Memory!\n\r");
			goto EXIT;
		}
		memcpy(temp, buf, count);
		ret = sscanf(temp, "%hd 0x%hhx 0x%hhx", (unsigned short *)&kbuf[0], &kbuf[1],&kbuf[2]);
		if (!ret) {
			kfree(temp);
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegDumpCmd], 20, "Command err!\n\r");
			goto EXIT;
		}
		if(kbuf[0] >= p_tas25xx->ndev) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegDumpCmd], 20, "Channel no err!\n\r");
			goto EXIT;
		}

		pSysCmd->bCmdErr = false;
		pSysCmd->mnCurrentChannel = kbuf[0];
		pSysCmd->mnBook = kbuf[1];
		pSysCmd->mnPage = kbuf[2];
		gSysCmdLog[RegDumpCmd][0] = '\0';
		pSysCmd->bufLen = 0;
		kfree(temp);
	} else {
		pSysCmd->bCmdErr = true;
		pSysCmd->bufLen += snprintf(gSysCmdLog[RegDumpCmd], 30, "Input params must be 3!\n\r");
		pr_err("[SmartPA-%d]:%s count error.\n",__LINE__, __func__);
	}
EXIT:
	return count;
}

static ssize_t regbininfo_list_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
  	struct tas25xx_priv *pTAS25XX = dev_get_drvdata(dev);
	struct tas25xx_regbin *regbin = &(pTAS25XX->mtRegbin);
	struct tas25xx_config_info **cfg_info = regbin->cfg_info;
	int n = 0, i = 0;
	
	mutex_lock(&pTAS25XX->file_lock);
	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		goto EXIT;
	}
	if(pTAS25XX == NULL) {
		if(n + 42 < PAGE_SIZE) {
			n += scnprintf(buf+n, PAGE_SIZE -n, "ERROR: Can't find tas25xx_priv handle!\n\r");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
		}
		goto EXIT;
	}

	if(n + 64 < PAGE_SIZE) {
		n += scnprintf(buf+n, PAGE_SIZE -n, "Regbin File Version: 0X%04X\n\r", 
			regbin->fw_hdr.binary_version_num);
	} else {
		scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
		n = PAGE_SIZE;
		goto EXIT;
	}

	for(i = 0; i < regbin->ncfgs; i++) {
		if(n + 16 < PAGE_SIZE) {
			n += scnprintf(buf+n, PAGE_SIZE -n, "conf %d", i);
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
			break;
		}
		if (regbin->fw_hdr.binary_version_num >= 0x105) {
			if(n + 100 < PAGE_SIZE) {
				n += scnprintf(buf+n, PAGE_SIZE-n, ": %s\n\r", cfg_info[i]->mpName);
			} else {
				scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
				n = PAGE_SIZE;
				break;
			}
		} else {
			n += scnprintf(buf+n, PAGE_SIZE-n, "\n\r");
		}
	}
EXIT:
	mutex_unlock(&pTAS25XX->file_lock);
	return n;
}

static ssize_t regcfg_list_store(struct device *dev, struct device_attribute *attr,
				   const char *buf, size_t count)
{
	struct tas25xx_priv *pTAS25XX = dev_get_drvdata(dev);
	struct tas25xx_regbin *regbin = &(pTAS25XX->mtRegbin);
	int ret = 0;
	char *temp = NULL;
	struct Tsyscmd *pSysCmd = NULL;

	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		return count;
	}

	if( pTAS25XX == NULL)
		return count;
		pSysCmd = &pTAS25XX->nSysCmd[RegCfgListCmd];
		pSysCmd->bufLen = snprintf(gSysCmdLog[RegCfgListCmd], 256, "command: echo CG> NODE\n"
		"CG is conf NO, it should be 2-digital decimal\n"
		"eg: echo 01 > NODE\n\r");

	if (count > 0) {
		temp = kmalloc(count, GFP_KERNEL);
		if (!temp) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegCfgListCmd], 15, "No memory!\n");
			return -ENOMEM;
		}
		memcpy(temp, buf, count);
		ret = sscanf(temp, "%hhd", &(pSysCmd->mnBook));
		if (!ret) {
			pSysCmd->bCmdErr = true;
			kfree(temp);
			return -EFAULT;
		}
		pr_info("[SmartPA-%d]:%s:cfg=%2d, cnt=%d\n",  __LINE__, __func__, pSysCmd->mnBook, (int)count);
		if(pSysCmd->mnBook >= (unsigned char)regbin->ncfgs) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[RegCfgListCmd], 30, "Wrong conf NO!\n\r");
		} else {
			pSysCmd->bCmdErr = false;
			gSysCmdLog[RegCfgListCmd][0] = '\0';
			pSysCmd->bufLen = 0;
		}
		kfree(temp);
	} else {
		pSysCmd->bCmdErr = true;
		ret = -1;
		pr_err("[SmartPA-%d]:%s count error.\n",__LINE__, __func__);
	}
	return count;
}

static ssize_t regcfg_list_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct tas25xx_priv *p_tas25xx = dev_get_drvdata(dev);
	ssize_t len = 0;
	int j = 0, k = 0;

	if (buf == NULL) {
		pr_err("%s:buf is NULL\n", __func__);
		goto EXIT;
	}

	if( p_tas25xx != NULL) {
		struct Tsyscmd *pSysCmd = &p_tas25xx->nSysCmd[RegCfgListCmd];
		struct tas25xx_regbin *regbin = &(p_tas25xx->mtRegbin);
		struct tas25xx_config_info **cfg_info = regbin->cfg_info;
		if(pSysCmd->bCmdErr == true || pSysCmd->mnBook >= regbin->ncfgs) {
			len += scnprintf(buf, pSysCmd->bufLen, gSysCmdLog[RegCfgListCmd]);
			goto EXIT;
		}

		len += scnprintf(buf+len, PAGE_SIZE-len, "Conf %02d", pSysCmd->mnBook);
		if (regbin->fw_hdr.binary_version_num >= 0x105) {
			if(len + 100 < PAGE_SIZE) {
				len += scnprintf(buf+len, PAGE_SIZE-len, ": %s\n\r", cfg_info[pSysCmd->mnBook]->mpName);
			} else {
				scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
				len = PAGE_SIZE;
				goto EXIT;
			}
		} else {
			len += scnprintf(buf+len, PAGE_SIZE-len, "\n\r");
		}
		for (j = 0; j < (int)cfg_info[pSysCmd->mnBook]->real_nblocks; j++) {
			unsigned int length = 0, rc = 0;
			len += scnprintf(buf+len, PAGE_SIZE-len, "block type:%s\t device idx = 0x%02x\n",
				blocktype[cfg_info[pSysCmd->mnBook]->blk_data[j]->block_type - 1],
				cfg_info[pSysCmd->mnBook]->blk_data[j]->dev_idx);
			for (k = 0; k < (int)cfg_info[pSysCmd->mnBook]->blk_data[j]->nSublocks; k++) {
				rc = tas25xx_process_block_show(p_tas25xx,
					cfg_info[pSysCmd->mnBook]->blk_data[j]->regdata + length,
					cfg_info[pSysCmd->mnBook]->blk_data[j]->dev_idx,
					cfg_info[pSysCmd->mnBook]->blk_data[j]->block_size - length, buf, &len);
				length += rc;
				if (cfg_info[pSysCmd->mnBook]->blk_data[j]->block_size < length) {
					len += scnprintf(buf+len, PAGE_SIZE-len, "%s:%u:ERROR:%u %u out of memory\n",
						__func__, __LINE__, length,
						cfg_info[pSysCmd->mnBook]->blk_data[j]->block_size);
					break;
				}
			}
			if (length != cfg_info[pSysCmd->mnBook]->blk_data[j]->block_size) {
				len += scnprintf(buf+len, PAGE_SIZE-len, "%s:%u:ERROR: %u %u size is not same\n",
					__func__, __LINE__, length,
					cfg_info[pSysCmd->mnBook]->blk_data[j]->block_size);
			}
		}
	}
EXIT:
	return len;
}

static ssize_t calbininfo_list_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	struct tas25xx_priv *pTAS25XX = dev_get_drvdata(dev);
	struct TData* pImageData;
	struct Tsyscmd *pSysCmd = NULL;
	int n = 0, i = 0, j = 0;
	
	mutex_lock(&pTAS25XX->file_lock);
	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		goto EXIT;
	}
	if(pTAS25XX == NULL) {
		if(n + 42 < PAGE_SIZE) {
			n += scnprintf(buf+n, PAGE_SIZE -n, "ERROR: Can't find tas25xx_priv handle!\n\r");
		} else {
			scnprintf(buf+PAGE_SIZE-100, 100, "\n[SmartPA-%d]:%s Out of memory!\n\r",__LINE__, __func__);
			n = PAGE_SIZE;
		}
		goto EXIT;
	}
	pSysCmd = &pTAS25XX->nSysCmd[CalBinListCmd];
	if(pSysCmd->bCmdErr == true || pSysCmd->mnCurrentChannel >= pTAS25XX->ndev) {
		n += scnprintf(buf, pSysCmd->bufLen, gSysCmdLog[CalBinListCmd]);
		goto EXIT;
	}
	if(pSysCmd->mnCurrentChannel < pTAS25XX->ndev) {
		struct Ttasdevice *pTasdevice = &(pTAS25XX->tasdevice[pSysCmd->mnCurrentChannel]);
		struct TFirmware* pFirmware = NULL;
		n += scnprintf(buf+n, PAGE_SIZE -n, "DEV %d: I2C-addr 0x%02x\n\r",
			pSysCmd->mnCurrentChannel, pTasdevice->mnI2CAddr);
		if(NULL == pTasdevice->mpCalFirmware) {
			n += scnprintf(buf+n, PAGE_SIZE -n, "ERROR: No calibrated data found!\n\r");
			goto EXIT;
		}
		pFirmware = pTasdevice->mpCalFirmware;
		if(0 == pFirmware->mnCalibrations){
			n += scnprintf(buf+n, PAGE_SIZE -n, "ERROR: No config data found!\n\r");
			goto EXIT;
		}
		for (i = 0; i < pFirmware->mnCalibrations; i++) {
			struct TCalibration* pCalibration = &(pFirmware->mpCalibrations[i]);
	        n += scnprintf(buf+n, PAGE_SIZE -n, "\tConfig = %d\n", i);     
	        n += scnprintf(buf+n, PAGE_SIZE -n, "\tConfigName: %s\n", pCalibration->mpName);
	        if (pCalibration->mpDescription)
	            n += scnprintf(buf+n, PAGE_SIZE -n, "\tDescription:%s\n", pCalibration->mpDescription);
	        n += scnprintf(buf+n, PAGE_SIZE -n, "\tProgram:0x%02x\n", pCalibration->mnProgram);
	        n += scnprintf(buf+n, PAGE_SIZE -n, "\tConfiguration:0x%02x\n", pCalibration->mnConfiguration);
	        pImageData = &(pCalibration->mData);
		for (j = 0; j < (int)pImageData->mnBlocks; j++) {
			tas25xx_load_block_git_show(pTAS25XX, &(pImageData->mpBlocks[j]), buf, &n);
	        }
	    }
	}
EXIT:
	mutex_unlock(&pTAS25XX->file_lock);
	return n;
}

static ssize_t calbininfo_list_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t count)
{
	struct tas25xx_priv *pTAS25XX = dev_get_drvdata(dev);
	int ret = 0;
	char *temp = NULL;
	struct Tsyscmd *pSysCmd = NULL;

	if (buf == NULL) {
		dev_err(pTAS25XX->dev, "%s:buf is NULL\n", __func__);
		return count;
	}

	if( pTAS25XX == NULL)
		return count;
		pSysCmd = &pTAS25XX->nSysCmd[CalBinListCmd];
		pSysCmd->bufLen = snprintf(gSysCmdLog[CalBinListCmd], 256, "command: echo dev_no> NODE\n"
		"dev_no is device NO, it should be 1-digital decimal\n"
		"eg: echo 1 > NODE\n\r");

	if (count > 0) {
		temp = kmalloc(count, GFP_KERNEL);
		if (!temp) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[CalBinListCmd], 15, "No memory!\n");
			return -ENOMEM;
		}
		memcpy(temp, buf, count);
		ret = sscanf(temp, "%hd", (unsigned short *)&(pSysCmd->mnCurrentChannel));
		if (!ret) {
			pSysCmd->bCmdErr = true;
			kfree(temp);
			return -EFAULT;
		}
		pr_info("[SmartPA-%d]:%s:dev=%2d, cnt=%d\n",  __LINE__, __func__, 
			pSysCmd->mnCurrentChannel, (int)count);
		if(pSysCmd->mnCurrentChannel >= pTAS25XX->ndev) {
			pSysCmd->bCmdErr = true;
			pSysCmd->bufLen += snprintf(gSysCmdLog[CalBinListCmd], 30, "Wrong device NO!\n\r");
		} else {
			pSysCmd->bCmdErr = false;
			gSysCmdLog[CalBinListCmd][0] = '\0';
			pSysCmd->bufLen = 0;
		}
		kfree(temp);
	} else {
		pSysCmd->bCmdErr = true;
		ret = -1;
		pr_err("[SmartPA-%d]:%s count error.\n",__LINE__, __func__);
	}

	return count;
}

static DEVICE_ATTR(reg, 0664, reg_show, reg_store);
static DEVICE_ATTR(regdump, 0664, regdump_show, regdump_store);
static DEVICE_ATTR(i2caddr, 0664, i2c_address_show, NULL);
static DEVICE_ATTR(dspfwinfo_list, 0664, dspfwinfo_list_show, NULL);
static DEVICE_ATTR(regbininfo_list, 0664, regbininfo_list_show, NULL);
static DEVICE_ATTR(regcfg_list, 0664, regcfg_list_show, regcfg_list_store);
static DEVICE_ATTR(calbininfo_list, 0664, calbininfo_list_show,  calbininfo_list_store);

static const struct file_operations tas25xx_fops = {
	.owner = THIS_MODULE,
	.read = tiload_read,
	.write = tiload_write,
	.unlocked_ioctl = tas25xx_unlocked_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = tas25xx_compat_ioctl,
#endif
};

static struct attribute *sysfs_attrs[] = {
	&dev_attr_reg.attr,
	&dev_attr_regdump.attr,
	&dev_attr_i2caddr.attr,
	&dev_attr_dspfwinfo_list.attr,
	&dev_attr_regbininfo_list.attr,
	&dev_attr_regcfg_list.attr,
	&dev_attr_calbininfo_list.attr,
	NULL
};
//nodes are at /sys/devices/platform/XXXXXXXX.i2cX/i2c-X/
static const struct attribute_group tas25xx_attribute_group = {
	.attrs = sysfs_attrs
};

void tas25xx_regdump(struct tas25xx_priv *p_tas25xx)
{
	if (p_tas25xx == NULL) {
		pr_err("%s:p_tas25xx is NULL\n", __func__);
		return;
	}
	int data = 0;
	int n_result = 0;
	for (int i = 0; i < p_tas25xx->ndev; i++) {
		dev_info(p_tas25xx->dev, "i2c-addr: 0x%02x",
			p_tas25xx->tasdevice[i].mnI2CAddr);
		dev_info(p_tas25xx->dev, "PGID: 0x%02x DeviceID: 0x%02x",
			p_tas25xx->tasdevice[i].mPGID,
			p_tas25xx->tasdevice[i].mDeviceID);

		for (int j = 0; j < 128; j++) {
			n_result = p_tas25xx->read(p_tas25xx, i, TAS25XX_REG(0, 0, j), &data);
			if (n_result < 0) {
				dev_err(p_tas25xx->dev, "[SmartPA-%d]%s: read register failed!\n\r",
					__LINE__, __func__);
				break;
			}
			dev_info(p_tas25xx->dev, "Chn%dB0x%02xP0x%02xR0x%02x:0x%02x\n",
				i, 0, 0, j, data);
		}
		dev_info(p_tas25xx->dev, "======caught smartpa reg end ======");
	}
	return;
}

static int tas25xx_i2c_probe(struct i2c_client *pClient,
	const struct i2c_device_id *pID)
{
	int nResult = 0, i = 0;
	struct smartpa_vendor_info vendor_info;
	struct tas25xx_priv *pTAS25XX = NULL;
	dev_info(&pClient->dev, "%s enter\n", __func__);

	pTAS25XX = devm_kzalloc(&pClient->dev,
			sizeof(struct tas25xx_priv), GFP_KERNEL);
	if (!pTAS25XX) {
		nResult = -ENOMEM;
		goto EXIT;
	}

	if(pClient->dev.of_node)
		nResult = tas25xx_parse_dt(&pClient->dev, pTAS25XX);
 	else {
		dev_err(pTAS25XX->dev, "No DTS info\n");
		goto EXIT;
 	}

	/* reset chip */
	if (pTAS25XX->mnResetGpio != -1) {
		tas25xx_gpio_config(pTAS25XX->mnResetGpio, false);
		mdelay(2);
		tas25xx_gpio_config(pTAS25XX->mnResetGpio, true);
		mdelay(2);
		dev_info(&pClient->dev, "reseted smartpa chip");
	}
	pTAS25XX->regmap = devm_regmap_init_i2c(pClient,
				&tas25xx_i2c_regmap);
	if (IS_ERR(pTAS25XX->regmap)) {
		nResult = PTR_ERR(pTAS25XX->regmap);
		dev_err(&pClient->dev, "Failed to allocate register map: %d\n",
			nResult);
		goto EXIT;
	}

	pTAS25XX->client = pClient;
	pTAS25XX->dev = &pClient->dev;
	i2c_set_clientdata(pClient, pTAS25XX);
	dev_set_drvdata(&pClient->dev, pTAS25XX);

	for(i = 0; i < pTAS25XX->ndev; i++) {
		pTAS25XX->tasdevice[i].mnBkPg.mnBook = -1;
		pTAS25XX->tasdevice[i].mnBkPg.mnPage = -1;
		pTAS25XX->tasdevice[i].mnCurrentProgram = -1;
		pTAS25XX->tasdevice[i].mnCurrentConfiguration = -1;
	}
	mutex_init(&pTAS25XX->dev_lock);
	mutex_init(&pTAS25XX->file_lock);
	pTAS25XX->read = tas25xx_dev_read;
	pTAS25XX->write = tas25xx_dev_write;
	pTAS25XX->bulk_read = tas25xx_dev_bulk_read;
	pTAS25XX->bulk_write = tas25xx_dev_bulk_write;
	pTAS25XX->update_bits = tas25xx_dev_update_bits;
	pTAS25XX->set_calibration = tas25xx_set_calibration;

	for(i = 0; i < pTAS25XX->ndev; i++) {
		nResult = tas25xx_dev_write(pTAS25XX, i,
			TAS25XX_REG_SWRESET,
			TAS25XX_REG_SWRESET_RESET);
		if (nResult < 0) {
			dev_err(&pClient->dev, "%s:%u: chn %d I2c fail, %d\n",
				__func__, __LINE__, i, nResult);
			goto EXIT;
		}
	}
	usleep_range(1000, 1050);
	for(i = 0; i < pTAS25XX->ndev; i++) {
		nResult = tas25xx_dev_read(pTAS25XX, i,
					TAS25XX_REG_REV_PGID, &(pTAS25XX->tasdevice[i].mPGID));
		if (nResult < 0) {
			dev_err(&pClient->dev, "%s:%u: chn %d I2c fail, %d\n",
				__func__, __LINE__, i, nResult);
			goto EXIT;
		}
		nResult = tas25xx_dev_read(pTAS25XX, i,
					TAS25XX_DEVICEID, &(pTAS25XX->tasdevice[i].mDeviceID));
		if (nResult < 0) {
			dev_err(&pClient->dev, "%s:%u: chn %d I2c fail, %d\n",
				__func__, __LINE__, i, nResult);
			goto EXIT;
		} 
	}

	pTAS25XX->misc_dev.minor = MISC_DYNAMIC_MINOR;
	pTAS25XX->misc_dev.name = "tiload_node";
	pTAS25XX->misc_dev.fops = &tas25xx_fops;

	nResult = request_firmware_nowait(THIS_MODULE, FW_ACTION_HOTPLUG,
					  regbin_name, &(pClient->dev),
					  GFP_KERNEL, pTAS25XX,
					  tas25xx_fw_ready);
	if (nResult != 0) {
		dev_err(&pClient->dev,
			"%s: %u: nResult = %d: request tas25xx_fw_ready error!\n",
			__func__, __LINE__, nResult);
	}

	nResult = misc_register(&pTAS25XX->misc_dev);
	if (nResult) {
		dev_err(&pClient->dev, "error creating misc device\n");
		goto EXIT;
	}

	nResult = sysfs_create_group(&pClient->dev.kobj,
				&tas25xx_attribute_group);
	if (nResult < 0) {
		dev_err(&pClient->dev, "Sysfs registration failed\n");
		goto EXIT;
	}

	vendor_info.vendor = TI_VENDOR_ID;
	vendor_info.chip_model = "tas25xx";
	smartpakit_set_info(&vendor_info);

	return nResult;
EXIT:
	tas25xx_gpio_config(pTAS25XX->mnResetGpio, false);
	tas25xx_gpio_config(pTAS25XX->mnI2CSPIGpio, true);
	gpio_free(pTAS25XX->mnResetGpio);
	gpio_free(pTAS25XX->mnI2CSPIGpio);
	devm_kfree(&pClient->dev, pTAS25XX);
	return nResult;
}

static int tas25xx_i2c_remove(struct i2c_client *pClient)
{
	struct tas25xx_priv *pTAS25XX = i2c_get_clientdata(pClient);
	dev_info(&pClient->dev, "%s\n", __func__);
	misc_deregister(&pTAS25XX->misc_dev);
	mutex_destroy(&pTAS25XX->dev_lock);
	mutex_destroy(&pTAS25XX->file_lock);
	tas25xx_config_info_remove(pTAS25XX);
	tas25xx_calbin_remove(pTAS25XX);
	tas25xx_dsp_remove(pTAS25XX);
	if (gpio_is_valid(pTAS25XX->mnResetGpio)) gpio_free(pTAS25XX->mnResetGpio);
	if (gpio_is_valid(pTAS25XX->mnI2CSPIGpio)) 	gpio_free(pTAS25XX->mnI2CSPIGpio);
	return 0;
}

static const struct i2c_device_id tas25xx_i2c_id[] = {
	{SMARTAMP_MODULE_NAME, 0},
	{}
};

MODULE_DEVICE_TABLE(i2c, tas25xx_i2c_id);

#if defined(CONFIG_OF)
static const struct of_device_id tas25xx_of_match[] = {
	{.compatible = "ti,tas25xx"},
	{},
};

MODULE_DEVICE_TABLE(of, tas25xx_of_match);
#endif

static struct i2c_driver tas25xx_i2c_driver = {
	.driver = {
			.name = SMARTAMP_MODULE_NAME,
			.owner = THIS_MODULE,
#if defined(CONFIG_OF)
			.of_match_table = of_match_ptr(tas25xx_of_match),
#endif
		},
	.probe = tas25xx_i2c_probe,
	.remove = tas25xx_i2c_remove,
	.id_table = tas25xx_i2c_id,
};

static int __init tas25xx_mod_init(void)
{
    int ret = 0;
	pr_info("%s:%u: start\n", __func__, __LINE__);
    ret = i2c_add_driver(&tas25xx_i2c_driver);
    return ret;
}

static void __exit tas25xx_mod_exit(void)
{
    i2c_del_driver(&tas25xx_i2c_driver);
}

late_initcall_sync(tas25xx_mod_init);
module_exit(tas25xx_mod_exit);


MODULE_AUTHOR("Texas Instruments Inc.");
MODULE_DESCRIPTION("TAS25XX Misc Smart Amplifier driver");
MODULE_LICENSE("GPL v2");
