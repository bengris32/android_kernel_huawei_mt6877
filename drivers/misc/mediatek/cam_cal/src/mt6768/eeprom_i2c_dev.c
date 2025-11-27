/*
 * Copyright (C) 2018 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */
#include "eeprom_i2c_dev.h"
#include <linux/string.h>
#include <linux/kernel.h>

extern const char *g_product_name;

static enum EEPROM_I2C_DEV_IDX gi2c_dev_sel[IMGSENSOR_SENSOR_IDX_MAX_NUM] = {
	I2C_DEV_IDX_1, /* main */
	I2C_DEV_IDX_2, /* sub */
	I2C_DEV_IDX_3, /* main2 */
	I2C_DEV_IDX_1, /* sub2 */
	I2C_DEV_IDX_3, /* main3 */
};

static enum EEPROM_I2C_DEV_IDX g_any_i2c_dev_sel[IMGSENSOR_SENSOR_IDX_MAX_NUM] = {
	I2C_DEV_IDX_1, /* main */
	I2C_DEV_IDX_2, /* sub */
	I2C_DEV_IDX_2, /* main2 */
	I2C_DEV_IDX_2, /* sub2 */
	I2C_DEV_IDX_1, /* main3 */
};

const product_i2c_dev_sel g_i2c_dev_sel[] = {
	{ "Frl", &gi2c_dev_sel[0] }, /* for default */
	{ "Andy", &g_any_i2c_dev_sel[0] },
};

enum EEPROM_I2C_DEV_IDX get_i2c_dev_sel(enum IMGSENSOR_SENSOR_IDX idx)
{
	unsigned int size;
	unsigned int i;

	if (idx >= IMGSENSOR_SENSOR_IDX_MAX_NUM ||
		idx < IMGSENSOR_SENSOR_IDX_MIN_NUM) {
		pr_err("get_i2c_dev_sel idx %d invalid, set I2C_DEV_IDX_1 default\n", idx);
		return I2C_DEV_IDX_1;
	}

	if (!g_product_name) {
		pr_err("get product fail, set %s as default\n",
			g_i2c_dev_sel[0].product_name);
		return g_i2c_dev_sel[0].i2c_dev_sel[idx];
	}

	size = sizeof(g_i2c_dev_sel) / sizeof(g_i2c_dev_sel[0]);
	for (i = 0; i < size; ++i) {
		if (!strcmp(g_product_name, g_i2c_dev_sel[i].product_name))
			return g_i2c_dev_sel[i].i2c_dev_sel[idx];
	}

	pr_info("product not match, set %s as default\n",
		g_i2c_dev_sel[0].product_name);
	return g_i2c_dev_sel[0].i2c_dev_sel[idx]; /* index 0 as default */
}

int gi2c_dev_timing[I2C_DEV_IDX_MAX] = {
	100, /* dev1, 100k */
	100, /* dev2, 100k */
	100, /* dev3, 100k */
};

