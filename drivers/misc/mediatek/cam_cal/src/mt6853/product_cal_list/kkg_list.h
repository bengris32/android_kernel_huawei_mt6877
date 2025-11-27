/*
 * kkg_list.h
 *
 * Copyright (c) 2021-2021 Honor Technologies Co., Ltd.
 *
 * kkg_list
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

#ifndef _KKG_LIST_H_
#define _KKG_LIST_H_

// main total: 9938(0x26D2)
static struct eeprom_hw_i2c_reg kkg_main_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 77,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0xAA2, EEPROM_I2C_WORD_ADDR, 5354,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0x2E64, EEPROM_I2C_WORD_ADDR, 4507,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map kkg_main_eeprom_map_table = {
	.map = kkg_main_eeprom_map,
	.map_size = ARRAY_SIZE(kkg_main_eeprom_map),
};

// front
static struct eeprom_hw_i2c_reg kkg_front_eeprom_map[] = {
	{ 0x00, EEPROM_I2C_WORD_ADDR, 39,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
	{ 0x15ea, EEPROM_I2C_WORD_ADDR, 2400,
		EEPROM_I2C_BYTE_DATA, EEPROM_I2C_READ, 0x00 },
};

static struct eeprom_hw_map kkg_front_eeprom_map_table = {
	.map = kkg_front_eeprom_map,
	.map_size = ARRAY_SIZE(kkg_front_eeprom_map),
};

struct stCAM_CAL_LIST_STRUCT kkg_camCalList[] = {
	{ // main
		.sensorID = C816MXW_M090_KKG_SENSOR_ID,
		.slaveID = 0xA0,
		.maxEepromSize = 0x26D2,
		.eeprom_hw_map = &kkg_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C816MXW_M010_KKG_SENSOR_ID ,
		.slaveID = 0xA0,
		.maxEepromSize = 0x26D2,
		.eeprom_hw_map = &kkg_main_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, { // front
		.sensorID = C835UVO_M030_KKG_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &kkg_front_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	}, {
		.sensorID = C835UVY_M100_KKG_SENSOR_ID,
		.slaveID = 0xA0,
		.eeprom_hw_map = &kkg_front_eeprom_map_table,
		.getCamCalData = eeprom_hw_get_data,
	},
	// ADD before this line
	{ 0, 0, 0, 0 } // end of list
};

#endif // _KKG_LIST_H_
