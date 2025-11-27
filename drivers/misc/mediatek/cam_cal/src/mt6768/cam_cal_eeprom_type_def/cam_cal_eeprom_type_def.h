/*
 * cam_cal_eeprom_type_def.h
 *
 * define supported eeprom map info.
 *
 * Copyright (c) 2020-2020 Huawei Technologies Co., Ltd.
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

#include "kd_camkit_define.h"

#ifndef __CAM_CAL_EEPROM_TYPE_DEF_H
#define __CAM_CAL_EEPROM_TYPE_DEF_H

#define EEPROM_MAX_BLOCK_INFO 10
#define array_size(x) (sizeof(x)/sizeof((x)[0]))

struct eeprom_block_info {
	unsigned int addr_offset;
	unsigned int data_len;
};

struct cam_cal_eeprom_map {
	unsigned int sensor_id;
	unsigned int map_index;  // map_index same as eeprom_map_idx
};

enum eeprom_i2c_addr_type {
	EEPROM_I2C_BYTE_ADDR = 1,
	EEPROM_I2C_WORD_ADDR,
	EEPROM_I2C_ADDR_MAX,
};

enum eeprom_i2c_data_type {
	EEPROM_I2C_BYTE_DATA = 1,
	EEPROM_I2C_WORD_DATA,
	EEPROM_I2C_DATA_MAX,
};

enum eeprom_i2c_operation {
	EEPROM_I2C_WRITE,
	EEPROM_I2C_READ,
	EEPROM_I2C_POLL,
};

struct eeprom_hw_i2c_reg {
	unsigned int addr;
	enum eeprom_i2c_addr_type addr_type;
	unsigned short data;
	enum eeprom_i2c_data_type data_type;
	enum eeprom_i2c_operation operation;
	unsigned short delay;
};

enum eeprom_hw_config_type {
	EEPROM_HW_ATTACH_CONFIG,
	EEPROM_HW_DETACH_CONFIG,
};

struct eeprom_hw_i2c_reg_setting {
	struct eeprom_hw_i2c_reg *setting;
	unsigned int size;
};

struct eeprom_hw_config {
	unsigned short need_config;
	unsigned int i2c_addr;
	struct eeprom_hw_i2c_reg_setting attach_setting;
	struct eeprom_hw_i2c_reg_setting detach_setting;
};

struct eeprom_map_common {
	unsigned int e2prom_block_num;
	unsigned int e2prom_total_size;
	struct eeprom_block_info e2prom_block_info[EEPROM_MAX_BLOCK_INFO];
	struct eeprom_hw_config config_eeprom;
};

enum
{
    HW_MAIN_EEPROP_MAP = 0,
    HW_SUB_EEPROP_MAP,
    HW_SUB2_EEPROP_MAP,
    HW_MAIN3_EEPROP_MAP,
    HW_MAIN2_EEPROP_MAP,
    HW_EEPROP_MAP_EX1,
    HW_EEPROP_MAP_EX2,
    HW_EEPROP_MAP_EX3,
    HW_EEPROP_MAP_EX4,
    HW_EEPROP_MAP_MAX,
};

static struct eeprom_map_common g_default_eeprom_map_idx[HW_EEPROP_MAP_MAX] = {
	{ // main 23060496 0x00~0x25, 0x0AEE~0x0B17, 0x17E7~0x278D, 0x282D~0x3E0
		.e2prom_block_info[0] = { .addr_offset = 0x00,   .data_len = 16381 },
		.e2prom_block_num = 1,
		.e2prom_total_size = 16381,
	},
	{ // sub:16M
		.e2prom_block_info[0] = { .addr_offset = 0x00,  .data_len = 38   },
		.e2prom_block_info[1] = { .addr_offset = 0x0AF3,.data_len = 1180 },
		.e2prom_block_info[2] = { .addr_offset = 0x0F91,.data_len = 1900 },
		.e2prom_block_num = 3,
		.e2prom_total_size = 3118,
	},
	{ // wide:8M
		.e2prom_block_info[0] = { .addr_offset = 0x00,  .data_len = 39   },
		.e2prom_block_info[1] = { .addr_offset = 0x15EA,.data_len = 2400 },
		.e2prom_block_num = 2,
		.e2prom_total_size = 2439,
	},
	{ // macro:2M
		.e2prom_block_info[0] = { .addr_offset = 0x00,  .data_len = 39   },
		.e2prom_block_info[1] = { .addr_offset = 0x1000,.data_len = 1900 },
		.e2prom_block_num = 2,
		.e2prom_total_size = 1939,
	},
	{ // main:48M 23060483 sony
		.e2prom_block_info[0] = { .addr_offset = 0x00,  .data_len = 38   },
		.e2prom_block_info[1] = { .addr_offset = 0X0b04,.data_len = 5518 },
		.e2prom_block_info[2] = { .addr_offset = 0x20F7,.data_len = 2418 },
		.e2prom_block_num = 3,
		.e2prom_total_size = 7974,
	},
	{ // main:48M 23060483 ov
		.e2prom_block_info[0] = { .addr_offset = 0x00,  .data_len = 39   },
		.e2prom_block_info[1] = { .addr_offset = 0x1798,.data_len = 2510 },
		.e2prom_block_info[2] = { .addr_offset = 0x235c,.data_len = 3856 },
		.e2prom_block_num = 3,
		.e2prom_total_size = 6405,
	},
};

static struct eeprom_map_common g_any_eeprom_map_idx[HW_EEPROP_MAP_MAX] = {
	{ // main 64M 816
		.e2prom_block_info[0] = { .addr_offset = 0x0000,.data_len = 77   },
		.e2prom_block_info[1] = { .addr_offset = 0x0aa2,.data_len = 5354 },
		.e2prom_block_info[2] = { .addr_offset = 0x2e64,.data_len = 4507 },
		.e2prom_block_num = 3,
		.e2prom_total_size = 9938,
	}, { // front 834_new
		.e2prom_block_info[0] = { .addr_offset = 0x0000,.data_len = 4989 },
		.e2prom_block_num = 1,
		.e2prom_total_size = 4989,
	}, { // wide 698
		.e2prom_block_info[0] = { .addr_offset = 0x0000,.data_len = 39   },
		.e2prom_block_info[1] = { .addr_offset = 0x0927,.data_len = 2400 },
		.e2prom_block_num = 2,
		.e2prom_total_size = 2439,
	}, { // macro 844
		.e2prom_block_info[0] = { .addr_offset = 0x0000,.data_len = 38   },
		.e2prom_block_info[1] = { .addr_offset = 0x1000,.data_len = 1895 },
		.e2prom_block_num = 2,
		.e2prom_total_size = 1933,
	},
};

static struct cam_cal_eeprom_map g_eeprom_map_info[] = {
// any main 64M
	{ C816MXW_M090_ANY_SENSOR_ID, HW_MAIN_EEPROP_MAP },
	{ C816MXW_M010_ANY_SENSOR_ID, HW_MAIN_EEPROP_MAP },
// sub 16M
	{ C834JDI_M030_ANY_SENSOR_ID, HW_SUB_EEPROP_MAP },
	{ C834OGI_M060_ANY_SENSOR_ID, HW_SUB_EEPROP_MAP },
// wide 8M
	{ C695UVO_M090_ANY_SENSOR_ID, HW_SUB2_EEPROP_MAP },
	{ C695JWG_M060_ANY_SENSOR_ID, HW_SUB2_EEPROP_MAP },
	{ C695UVY_M030_ANY_SENSOR_ID, HW_SUB2_EEPROP_MAP },
// macro 2M
	{ C843RWP_M060_ANY_SENSOR_ID, HW_MAIN3_EEPROP_MAP },
	{ C843RWP_M0A0_ANY_SENSOR_ID, HW_MAIN3_EEPROP_MAP },
	{ C843YGA_M0C0_ANY_SENSOR_ID, HW_MAIN3_EEPROP_MAP },

};
#endif
