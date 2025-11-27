/*
 * audio_cust_info.c
 *
 * audio priv driver
 *
 * Copyright (c) Honor Device Co., Ltd. 2021-2021. All rights reserved.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#include "audio_cust_info.h"
#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/sysfs.h>
#include <linux/kobject.h>
#include <linux/string.h>
#include <linux/of.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/version.h>
#include <linux/regulator/consumer.h>
#include <linux/pinctrl/consumer.h>
#include <huawei_platform/audio/audio_cust/audio_cust_interface.h>
#ifdef CONFIG_SND_SOC_AW87XXX
#include "../aw87xxx/aw87xxx.h"
#endif

static const char *g_simplepa_type_names[SIMPLEPA_TYPE_MAX + 1] = {
	"aw873xx",
	"tpa2025xx",
	"aw87xxx",
	""
};
static bool g_is_i2c_simplepa;
static struct audio_cust_info g_audio_info_priv;

static struct audio_cust_info *get_audio_info_priv(void)
{
	return &g_audio_info_priv;
}

static int kcontrol_value_get(struct snd_kcontrol *kcontrol,
	struct snd_ctl_elem_value *ucontrol, int value)
{
	if (kcontrol == NULL || ucontrol == NULL) {
		pr_err("%s: input pointer is null", __func__);
		return -EINVAL;
	}

	ucontrol->value.integer.value[0] = value;
	return 0;
}

static int kcontrol_value_set(struct snd_kcontrol *kcontrol,
	struct snd_ctl_elem_value *ucontrol, int *value)
{
	if (kcontrol == NULL || ucontrol == NULL || value == NULL) {
		pr_err("%s: input pointer is null", __func__);
		return -EINVAL;
	}

	*value = ucontrol->value.integer.value[0];
	return 0;
}

int audio_cust_simplepa_mode_get(struct snd_kcontrol *kcontrol,
	struct snd_ctl_elem_value *ucontrol)
{
	struct audio_cust_info *priv = get_audio_info_priv();

	return kcontrol_value_get(kcontrol, ucontrol, priv->simplepa_mode);
}
EXPORT_SYMBOL_GPL(audio_cust_simplepa_mode_get);

static void set_i2c_simplepa_mode(void)
{
	int ret = 0;
	struct audio_cust_info *priv = get_audio_info_priv();

	if (priv->simplepa_type == SIMPLEPA_AW87XXX) {
#ifdef CONFIG_SND_SOC_AW87XXX
		ret = aw87xxx_audio_scene_load((uint8_t)priv->simplepa_mode, (int32_t)0);
#endif
	}
	pr_info("%s type %d, mode %d, ret %d", __func__,
		priv->simplepa_type, priv->simplepa_mode, ret);
}

static void set_gpio_simplepa_mode(bool enable)
{
	int i;
	int mode;
	struct audio_cust_info *priv = get_audio_info_priv();

	if (!gpio_is_valid(priv->simplepa_gpio)) {
		pr_err("%s invalid gpio %d", __func__, priv->simplepa_gpio);
		return;
	}

	if (enable) {
		mode = (priv->simplepa_type == SIMPLEPA_TPA2025XX) ?
			SIMPLE_PA_DEFAULT_MODE : priv->simplepa_mode;
		for (i = 0; i < mode; i++) {
			gpio_set_value(priv->simplepa_gpio, GPIO_PULL_DOWN);
			udelay(2);
			gpio_set_value(priv->simplepa_gpio, GPIO_PULL_UP);
			udelay(2);
		}
	} else {
		gpio_set_value(priv->simplepa_gpio, GPIO_PULL_DOWN);
	}
	msleep(50); // AW87318 recommended delay 50ms,avoid pop
}

int audio_cust_simplepa_mode_set(struct snd_kcontrol *kcontrol,
	struct snd_ctl_elem_value *ucontrol)
{
	int ret;
	bool enable = false;
	struct audio_cust_info *priv = get_audio_info_priv();

	ret = kcontrol_value_set(kcontrol, ucontrol, &(priv->simplepa_mode));
	pr_info("%s pa mode %d, ret %d", __func__, priv->simplepa_mode, ret);

	if (g_is_i2c_simplepa) {
		set_i2c_simplepa_mode();
		return 0;
	}
	enable = (priv->simplepa_mode == 0) ? false : true;
	set_gpio_simplepa_mode(enable);
	return 0;
}
EXPORT_SYMBOL_GPL(audio_cust_simplepa_mode_set);

static enum simplepa_type get_i2c_simplepa_type(void)
{
	struct audio_cust_info *priv = get_audio_info_priv();

	if (g_is_i2c_simplepa)
		return priv->simplepa_type;
	return SIMPLEPA_TYPE_MAX;
}

void audio_cust_set_i2c_simplepa_info(char *vendor_info)
{
	struct audio_cust_info *priv = get_audio_info_priv();

	if (!vendor_info) {
		pr_err("%s invalid vendor info", __func__);
		return;
	}

	pr_info("%s pa vendor %s", __func__, vendor_info);
	if (strcmp(vendor_info, "aw87xxx") == 0) {
		g_is_i2c_simplepa = true;
		priv->simplepa_type = SIMPLEPA_AW87XXX;
		return;
	}
	priv->simplepa_type = SIMPLEPA_TYPE_MAX;
	pr_err("%s unkown vendor info", __func__);
}
EXPORT_SYMBOL_GPL(audio_cust_set_i2c_simplepa_info);

static int gpio_simplepa_vendor_init(struct platform_device *pdev, int gpio)
{
	int ret;
	struct pinctrl_state *pin_state = NULL;
	struct pinctrl *pinctrl = NULL;
	struct audio_cust_info *priv = get_audio_info_priv();

	pr_info("%s enter", __func__);
	if (!gpio_is_valid(gpio))
		return -EINVAL;

	pinctrl = devm_pinctrl_get(&pdev->dev);
	if (pinctrl == NULL) {
		pr_err("%s get pinctrl fail", __func__);
		return -EFAULT;
	}
	pin_state = pinctrl_lookup_state(pinctrl, "aud_pa_pin_default");
	if (IS_ERR(pin_state)) {
		pr_err("%s pinctrl_lookup_state fail %d",
			__func__, PTR_ERR(pin_state));
		return -EFAULT;
	}
	pinctrl_select_state(pinctrl, pin_state);

	ret = gpio_direction_input(gpio);
	if (ret != 0) {
		pr_err("%s: set gpio to input status fail %d", __func__, ret);
		return ret;
	}
	msleep(1);
	if (gpio_get_value(gpio) == 0)
		priv->simplepa_type = SIMPLEPA_AW873XX;
	else
		priv->simplepa_type = SIMPLEPA_TPA2025XX;

	pr_info("%s exit, pa vendor %d", __func__, priv->simplepa_type);
	return 0;
}

static void gpio_simplepa_type_init(struct platform_device *pdev)
{
	int ret;
	int use_simple_pa;
	int simple_pa_gpio;
	struct device_node *np = pdev->dev.of_node;
	struct audio_cust_info *priv = get_audio_info_priv();

	if (np == NULL)
		return;

	ret = of_property_read_u32(np, "use_simple_pa",
			(u32 *)&use_simple_pa);
	if ((ret != 0) || (use_simple_pa == 0)) {
		pr_info("%s not use simple pa", __func__);
		goto err_out;
	}

	simple_pa_gpio = of_get_named_gpio(np, "simple_pa_gpio", 0);
	if (!gpio_is_valid(simple_pa_gpio)) {
		pr_info("%s of_get_named_gpio fail %d", __func__,
			simple_pa_gpio);
		ret = of_property_read_u32(np, "simple_pa_gpio",
			(u32 *)&simple_pa_gpio);
		if (ret != 0) {
			simple_pa_gpio = INVALID_GPIO;
			pr_err("%s get gpio fail", __func__);
			goto err_out;
		}
	}

	if (!gpio_is_valid(simple_pa_gpio)) {
		pr_err("%s invalid gpio %d", __func__, simple_pa_gpio);
		goto err_out;
	}

	if (gpio_request(simple_pa_gpio, "simple_pa_enale") != 0) {
		pr_err("%s request gpio %d fail", __func__, simple_pa_gpio);
		goto err_out;
	}

	if (gpio_simplepa_vendor_init(pdev, simple_pa_gpio) != 0) {
		gpio_free(simple_pa_gpio);
		goto err_out;
	}
	gpio_direction_output(simple_pa_gpio, GPIO_DIR_OUT);
	gpio_set_value(simple_pa_gpio, GPIO_PULL_DOWN);
	priv->simplepa_gpio = simple_pa_gpio;
	return;
err_out:
	priv->simplepa_type = SIMPLEPA_TYPE_MAX;
}

static void simplepa_type_init(struct platform_device *pdev)
{
	if (g_is_i2c_simplepa &&
		get_i2c_simplepa_type() != SIMPLEPA_TYPE_MAX) {
		pr_info("%s i2c simplepa has been registered", __func__);
		return;
	}

	gpio_simplepa_type_init(pdev);
}

static void audio_info_priv_init(struct audio_cust_info *priv)
{
	priv->simplepa_mode = SIMPLE_PA_DEFAULT_MODE;
	priv->simplepa_gpio = INVALID_GPIO;
}

static ssize_t simplepa_type_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct audio_cust_info *priv = get_audio_info_priv();

	UNUSED(dev);
	UNUSED(attr);
	if (buf == NULL) {
		pr_err("%s buf is null", __func__);
		return 0;
	}

	return scnprintf(buf, PAGE_SIZE, "%s",
			g_simplepa_type_names[priv->simplepa_type]);
}

static DEVICE_ATTR(simplepa_type, 0660, simplepa_type_show, NULL);
static struct attribute *audio_attrs[] = {
	&dev_attr_simplepa_type.attr,
	NULL,
};

static struct attribute_group audio_group = {
	.attrs = audio_attrs,
};

static int audio_info_probe(struct platform_device *pdev)
{
	struct audio_cust_info *priv = get_audio_info_priv();

	if (pdev == NULL || pdev->dev.of_node == NULL) {
		pr_err("%s prop failed, input is NULL", __func__);
		return -EINVAL;
	}

	pr_info("%s enter", __func__);
	audio_info_priv_init(priv);
	simplepa_type_init(pdev);
	if (sysfs_create_group(&(pdev->dev.kobj), &audio_group) < 0) {
		pr_err("%s failed to register sysfs", __func__);
		return -ENOENT;
	}
	pr_info("%s exit", __func__);
	return 0;
}

static const struct of_device_id audio_info_match_table[] = {
	{ .compatible = "mtk,audio_cust_info", },
	{ },
};

static struct platform_driver audio_info_driver = {
	.driver = {
		.name = "audio_cust_info",
		.owner = THIS_MODULE,
		.of_match_table = audio_info_match_table,
	},

	.probe = audio_info_probe,
	.remove = NULL,
};

static int __init audio_info_init(void)
{
	return platform_driver_register(&audio_info_driver);
}

static void __exit audio_info_exit(void)
{
	platform_driver_unregister(&audio_info_driver);
}

late_initcall(audio_info_init);
module_exit(audio_info_exit);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Honor audio driver");
MODULE_AUTHOR("Honor Device Co., Ltd.");
