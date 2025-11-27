/*
 * gina_cal_list.h
 *
 * Copyright (c) 2021-2021 Honor Technologies Co., Ltd.
 *
 * gina_cal_list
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

#ifndef _GINA_CAL_LIST_H_
#define _GINA_CAL_LIST_H_

/* total: 9938 */
static struct eeprom_hw_i2c_reg gina_main_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 77,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0x0aa2, EEPROM_I2C_WORD_ADDR, 5354,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0x2e64, EEPROM_I2C_WORD_ADDR, 4507,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map gina_main_eeprom_map_table = {
	.map = gina_main_eeprom_map,
	.map_size = ARRAY_SIZE(gina_main_eeprom_map),
};

/* total: 4989 */
static struct eeprom_hw_i2c_reg gina_front_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 4989,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map gina_front_eeprom_map_table = {
	.map = gina_front_eeprom_map,
	.map_size = ARRAY_SIZE(gina_front_eeprom_map),
};

// total: 1933(0x078d)
static struct eeprom_hw_i2c_reg gina_wide_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 38,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0x1000, EEPROM_I2C_WORD_ADDR, 1895,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map gina_wide_eeprom_map_table = {
	.map = gina_wide_eeprom_map,
	.map_size = ARRAY_SIZE(gina_wide_eeprom_map),
};

// total: 1933(0x078d)
static struct eeprom_hw_i2c_reg gina_micro_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 38,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0x1000, EEPROM_I2C_WORD_ADDR, 1895,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map gina_micro_eeprom_map_table = {
	.map = gina_micro_eeprom_map,
	.map_size = ARRAY_SIZE(gina_micro_eeprom_map),
};

struct stCAM_CAL_LIST_STRUCT gina_camCalList[] = {
	{ /* main */
		.sensorID = C816FDU_M010_GINA_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &gina_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C816FDU_M090_GINA_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &gina_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C816OUO_M010_GINA_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &gina_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, { /* front */
		.sensorID = C834JDI_M030_GINA_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &gina_front_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C834OGI_M060_GINA_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &gina_front_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, { /* wide */
		.sensorID = C646TBQ_M050_GINA_SENSOR_ID,
		.slaveID = 0xA4,
		.eeprom_hw_map = &gina_wide_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C646KEH_M030_GINA_SENSOR_ID,
		.slaveID = 0xA4,
		.eeprom_hw_map = &gina_wide_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, { /* macro */
		.sensorID = C873RWP_M100_GINA_SENSOR_ID,
		.slaveID = 0xAC,
		.eeprom_hw_map = &gina_micro_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C873URA_M120_GINA_SENSOR_ID,
		.slaveID = 0xAC,
		.eeprom_hw_map = &gina_micro_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C873RWP_M060_GINA_SENSOR_ID,
		.slaveID = 0xAC,
		.eeprom_hw_map = &gina_micro_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	},
	/* ADD before this line */
	{ 0, 0, 0, 0 } /* end of list */
};

#endif /* _JLH_CAL_LIST_H_ */
