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
#define PFX "CAM_CAL"
#define pr_fmt(fmt) PFX "[%s] " fmt, __func__


#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/of.h>
#include "cam_cal.h"
#include "cam_cal_define.h"
#include "cam_cal_list.h"
#include <linux/dma-mapping.h>
#ifdef CONFIG_COMPAT
/* 64 bit */
#include <linux/fs.h>
#include <linux/compat.h>
#endif
#include "eeprom_i2c_custom_driver.h"

#define EEPROM_I2C_MSG_SIZE_READ 2
#define EEPROM_I2C_MSG_SIZE_WRITE 1

static DEFINE_SPINLOCK(g_spinLock);
static struct i2c_client *g_pstI2CclientG;

/************************************************************
 * I2C read function (Custom)
 * Customer's driver can put on here
 * Below is an example
 ************************************************************/
 #define PAGE_SIZE_ 256
static int iReadRegI2C(u8 *a_pSendData, u16 a_sizeSendData,
		u8 *a_pRecvData, u16 a_sizeRecvData, u16 i2cId)
{
	int  i4RetValue = 0;
	struct i2c_msg msg[EEPROM_I2C_MSG_SIZE_READ];

	spin_lock(&g_spinLock);
	g_pstI2CclientG->addr = (i2cId >> 1);
	spin_unlock(&g_spinLock);

	msg[0].addr = g_pstI2CclientG->addr;
	msg[0].flags = g_pstI2CclientG->flags & I2C_M_TEN;
	msg[0].len = a_sizeSendData;
	msg[0].buf = a_pSendData;

	msg[1].addr = g_pstI2CclientG->addr;
	msg[1].flags = g_pstI2CclientG->flags & I2C_M_TEN;
	msg[1].flags |= I2C_M_RD;
	msg[1].len = a_sizeRecvData;
	msg[1].buf = a_pRecvData;

	i4RetValue = i2c_transfer(g_pstI2CclientG->adapter,
				msg,
				EEPROM_I2C_MSG_SIZE_READ);

	if (i4RetValue != EEPROM_I2C_MSG_SIZE_READ) {
		pr_debug("I2C read failed!!\n");
		return -1;
	}
	return 0;
}

static int custom_read_region(u32 addr, u8 *data, u16 i2c_id, u32 size)
{
	u8 *buff = data;
	u32 size_to_read = size;

	int ret = 0;

	while (size_to_read > 0) {
		u8 page = addr / PAGE_SIZE_;
		u8 offset = addr % PAGE_SIZE_;
		char *Buff = data;

		if (iReadRegI2C(&offset, 1, (u8 *)Buff, 1,
			i2c_id + (page << 1)) < 0) {
			pr_debug("fail addr=0x%x 0x%x, P=%d, offset=0x%x",
				addr, *Buff, page, offset);
			break;
		}
		addr++;
		buff++;
		size_to_read--;
		ret++;
	}
	pr_debug("addr =%x size %d data read = %d\n", addr, size, ret);
	return ret;
}



unsigned int Custom_read_region(struct i2c_client *client, unsigned int addr,
				unsigned char *data, unsigned int size)
{
	g_pstI2CclientG = client;
	if (custom_read_region(addr, data, g_pstI2CclientG->addr, size) == 0)
		return size;
	else
		return 0;
}

static int eeprom_i2c_write_transfer(struct i2c_client *client,
	unsigned char *cmd, unsigned int length)
{
	int rc;
	struct i2c_msg msg;

	msg.addr = client->addr;
	msg.flags = client->flags & I2C_M_TEN;
	msg.len = length;
	msg.buf = cmd;

	rc = i2c_transfer(client->adapter, &msg,
		EEPROM_I2C_MSG_SIZE_WRITE);

	if (rc < 0)
		pr_err("%s, i2c transfer failed, rc = %d\n", __func__, rc);
	return rc;
}

int eeprom_i2c_write(struct i2c_client *client,
	unsigned int addr, unsigned short data,
	enum eeprom_i2c_addr_type addr_type,
	enum eeprom_i2c_data_type data_type)
{
	int rc;
	int len = 0;
	unsigned char send_cmd[EEPROM_I2C_ADDR_MAX + EEPROM_I2C_DATA_MAX] = {0};

	pr_debug("Enter\n");

	if (!client) {
		pr_err("Fatal, Null ptr\n");
		return -EFAULT;
	}

	if ((addr_type != EEPROM_I2C_BYTE_ADDR &&
		addr_type != EEPROM_I2C_WORD_ADDR) ||
		(data_type != EEPROM_I2C_BYTE_DATA &&
		data_type != EEPROM_I2C_WORD_DATA)) {
		pr_err("Invalid addr_type = %d or data_type = %d\n",
			addr_type, data_type);
		return -EFAULT;
	}

	if (addr_type == EEPROM_I2C_BYTE_ADDR) {
		send_cmd[len++] = (u8)addr;
	} else {
		send_cmd[len++] = (u8)(addr >> 8);
		send_cmd[len++] = (u8)(addr & 0xFF);
	}

	if (data_type == EEPROM_I2C_BYTE_DATA) {
		send_cmd[len++] = (u8)data;
	} else {
		send_cmd[len++] = (u8)(data >> 8);
		send_cmd[len++] = (u8)(data & 0xFF);
	}

	rc = eeprom_i2c_write_transfer(client, send_cmd, len);
	if (rc < 0) {
		pr_err("i2c write failed. addr: 0x%x data:0x%x\n",
			addr, data);
		return -EFAULT;
	}
	pr_debug("Exit\n");

	return 0;
}
