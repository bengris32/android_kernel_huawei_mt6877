/*
 * krj2_list.h
 *
 * Copyright (c) 2021-2021 Honor Technologies Co., Ltd.
 *
 * krj2_list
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

#ifndef _KRJ2_LIST_H_
#define _KRJ2_LIST_H_

// total: 9684(0x25D4)
static struct eeprom_hw_i2c_reg krj2_main_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 4498,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map krj2_main_eeprom_map_table = {
	.map = krj2_main_eeprom_map,
	.map_size = ARRAY_SIZE(krj2_main_eeprom_map),
};


// total: 4439(0x1157)
static struct eeprom_hw_i2c_reg krj2_front_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 2431,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map krj2_front_eeprom_map_table = {
	.map = krj2_front_eeprom_map,
	.map_size = ARRAY_SIZE(krj2_front_eeprom_map),
};


// total: 1939(0x0793)
static struct eeprom_hw_i2c_reg krj2_micro_eeprom_map_698[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 39,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0xfa0, EEPROM_I2C_WORD_ADDR, 1900,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map krj2_micro_eeprom_map_table_698 = {
	.map = krj2_micro_eeprom_map_698,
	.map_size = ARRAY_SIZE(krj2_micro_eeprom_map_698),
};

struct stCAM_CAL_LIST_STRUCT krj2_camCalList[] = {
	{ // main-13m
		.sensorID = C9906UAI_KRJ2_SENSOR_ID,
		.slaveID = 0xA0,
		.maxEepromSize = 0x1192,
		.eeprom_hw_map = &krj2_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	},{ // main-13m
		.sensorID = C9906XBA_KRJ2_SENSOR_ID,
		.slaveID = 0xA2,
		.maxEepromSize = 0x1192,
		.eeprom_hw_map = &krj2_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	},{ // front
		.sensorID = C9907HRJ_KRJ2_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &krj2_front_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	},{ // front
		.sensorID = C9907UVO_KRJ2_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &krj2_front_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	},
	// ADD before this line
	{ 0, 0, 0, 0 } // end of list
};

#endif // _KRJ2_LIST_H_
