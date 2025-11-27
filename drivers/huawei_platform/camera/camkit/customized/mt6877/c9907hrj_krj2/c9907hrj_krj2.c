/*
* Copyright (c) 2021-2021 Honor Technologies Co., Ltd. All Rights Reserved.
* Description: c9907hrj krj2 customsized driver,
*    otp read function is samed as it's kernel driver.
* Author: zhangtao zw0016409
* Create: 2021-06-21
*/

#include "camkit_driver_impl.h"
#include "camkit_sensor_i2c.h"
#include <securec.h>
#include <linux/delay.h>

#define RETRY_TIMES 3

/* SENSOR PRIVATE INFO FOR OTP SETTINGS */
#define C9907HRJ_OTP_DEBUG                   0
#define C9907HRJ_MIRROR_FLIP_ENABLE          0
#define DD_WIDTH                             3284
#define DD_HEIGHT                            2464

/* DEBUG */
#if C9907HRJ_OTP_DEBUG
#define C9907HRJ_OTP_START_ADDR              0x0
#endif

#define C9907HRJ_OTP_DATA_LENGTH             128
#define C9907HRJ_OTP_DD_PARAM_LENGTH         160

/* OTP FLAG TYPE */
#define C9907HRJ_OTP_FLAG_EMPTY              0x00
#define C9907HRJ_OTP_FLAG_VALID              0x01
#define C9907HRJ_OTP_FLAG_INVALID            0x02
#define c9907hrj_otp_get_2bit_flag(flag, bit)   ((flag >> bit) & 0x03)

#define C9907HRJ_OTP_ID_SIZE                 9
#define C9907HRJ_OTP_ID_DATA_OFFSET          0x02

/* OTP DPC PARAMETERS */
#define C9907HRJ_OTP_DPC_PAGE_SIZE           10
#define C9907HRJ_OTP_DPC_PAGE_OFFSET         0
#define C9907HRJ_OTP_DPC_FLAG_OFFSET         0x0b
#define C9907HRJ_OTP_DPC_TOTAL_NUMBER_OFFSET 0x0c
#define C9907HRJ_OTP_DPC_ERROR_NUMBER_OFFSET 0x0d

/* DD STRUCTURE */
struct c9907hrj_dd_t {
	uint16 x;
	uint16 y;
	uint16 t;
};

/* OTP STRUCTURE */
struct c9907hrj_otp_t {
	struct c9907hrj_dd_t dd_param[C9907HRJ_OTP_DD_PARAM_LENGTH];
	uint8  otp_id[C9907HRJ_OTP_ID_SIZE];
	uint8  have_read;
	uint8  dd_flag;
	uint8  dd_cnt;
	uint8  reg_flag;
	uint8  reg_num;
	uint8  reg_page[C9907HRJ_OTP_DPC_PAGE_SIZE];
	uint8  reg_addr[C9907HRJ_OTP_DPC_PAGE_SIZE];
	uint8  reg_value[C9907HRJ_OTP_DPC_PAGE_SIZE];
};

struct c9907hrj_otp_t c9907hrj_otp_data;

static uint16 read_cmos_sensor(struct camkit_sensor_ctrl_t *sensor, uint32 addr)
{
	uint16 get_byte = 0;
	int rc = camkit_sensor_i2c_read(sensor, addr, &get_byte, CAMKIT_I2C_BYTE_DATA);
	if (rc != ERR_NONE)
		log_err("read failed, addr: 0x%x\n", addr);

	return get_byte;
}

static void write_cmos_sensor(struct camkit_sensor_ctrl_t *sensor,
	uint32 addr, uint32 para)
{
	int rc = camkit_sensor_i2c_write(sensor, addr, para, CAMKIT_I2C_BYTE_DATA);
	if (rc != ERR_NONE)
		log_err("write failed, addr: 0x%x, 0x%x\n", addr, para);
}

static uint8 c9907hrj_otp_read_byte(struct camkit_sensor_ctrl_t *sensor, uint16 page, uint16 addr)
{
	write_cmos_sensor(sensor, 0xfe, 0x00);
	write_cmos_sensor(sensor, 0xd4, ((page << 2) & 0x3c) + ((addr >> 5) & 0x03));
	write_cmos_sensor(sensor, 0xd5, (addr << 3) & 0xff);
	mdelay(1);
	write_cmos_sensor(sensor, 0xf3, 0x20);
	return read_cmos_sensor(sensor, 0xd7);
}

static void c9907hrj_otp_read_group(struct camkit_sensor_ctrl_t *sensor, uint16 page,
	uint16 addr, uint8 *data, uint16 length)
{
	uint16 i;
	uint16 regf4 = read_cmos_sensor(sensor, 0xf4);

	if ((((addr & 0x1fff) >> 3) + length) > C9907HRJ_OTP_DATA_LENGTH) {
		log_info("out of range, start addr: 0x%.4x, length = %d\n",
			addr & 0x1fff, length);
		return;
	}

	write_cmos_sensor(sensor, 0xd4, ((page << 2) & 0x3c) + ((addr >> 5) & 0x03));
	write_cmos_sensor(sensor, 0xd5, (addr << 3) & 0xff);
	mdelay(1);
	write_cmos_sensor(sensor, 0xf3, 0x20);
	write_cmos_sensor(sensor, 0xf4, regf4 | 0x02);
	write_cmos_sensor(sensor, 0xf3, 0x80);

	for (i = 0; i < length; i++)
		data[i] = read_cmos_sensor(sensor, 0xd7);

	write_cmos_sensor(sensor, 0xf3, 0x00);
	write_cmos_sensor(sensor, 0xf4, regf4 & 0xfd);
}
static void c9907hrj_otp_read_kgroup(struct camkit_sensor_ctrl_t *sensor, uint16 page,
	uint16 addr, uint8 *data, uint16 length)
{
	uint16 i;
	uint8 regf4 = read_cmos_sensor(sensor, 0xf4);

	write_cmos_sensor(sensor, 0xd4, ((page << 2) & 0x3c) + ((addr >> 5) & 0x03));
	write_cmos_sensor(sensor, 0xd5, (addr << 3) & 0xff);
	mdelay(1);
	write_cmos_sensor(sensor, 0xf3, 0x20);
	write_cmos_sensor(sensor, 0xf4, regf4 | 0x02);
	write_cmos_sensor(sensor, 0xf3, 0x80);

	for (i = 0; i < length; i++) {
		if (((addr + i) % 0x80) == 0) {

			write_cmos_sensor(sensor, 0xf3, 0x00);
			write_cmos_sensor(sensor, 0xf4, regf4 & 0xfd);
			write_cmos_sensor(sensor, 0xd4, ((++page << 2) & 0x3c));
			write_cmos_sensor(sensor, 0xd5, 0x00);
			mdelay(1);
			write_cmos_sensor(sensor, 0xf3, 0x20);
			write_cmos_sensor(sensor, 0xf4, regf4 | 0x02);
			write_cmos_sensor(sensor, 0xf3, 0x80);
		}
		data[i] = read_cmos_sensor(sensor, 0xd7);

	}
	write_cmos_sensor(sensor, 0xf3, 0x00);
	write_cmos_sensor(sensor, 0xf4, regf4 & 0xfd);
}

static void c9907hrj_read_dpc(struct camkit_sensor_ctrl_t *sensor)
{
	uint8 dpcflag;
	uint16 i;
	uint8  total_number, cnt = 0;
	uint8  ddtempbuff[4 * 80] = { 0 };

	dpcflag = c9907hrj_otp_read_byte(sensor, C9907HRJ_OTP_DPC_PAGE_OFFSET,
		C9907HRJ_OTP_DPC_FLAG_OFFSET);
	log_info("dpc flag = 0x%x\n", dpcflag);
	switch (c9907hrj_otp_get_2bit_flag(dpcflag, 0)) {
	case C9907HRJ_OTP_FLAG_EMPTY: {
		log_err("dpc info is empty!!\n");
		c9907hrj_otp_data.dd_flag = C9907HRJ_OTP_FLAG_EMPTY;
		break;
	}
	case C9907HRJ_OTP_FLAG_VALID: {
		log_info("dpc info is valid!\n");
		total_number =
			c9907hrj_otp_read_byte(sensor, C9907HRJ_OTP_DPC_PAGE_OFFSET,
			C9907HRJ_OTP_DPC_TOTAL_NUMBER_OFFSET)
			+ c9907hrj_otp_read_byte(sensor, C9907HRJ_OTP_DPC_PAGE_OFFSET,
			C9907HRJ_OTP_DPC_ERROR_NUMBER_OFFSET);
		c9907hrj_otp_data.dd_flag = C9907HRJ_OTP_FLAG_VALID;
		if (total_number > 80) {
			log_err("out of range, total_number: %d\n", total_number);
			break;
		}
		c9907hrj_otp_read_kgroup(sensor, C9907HRJ_OTP_DPC_PAGE_OFFSET,
			0x0e, ddtempbuff, 4 * total_number);
		for (i = 0; i < total_number; i++) {
			if ((ddtempbuff[4 * i + 3] & 0x80) == 0x80) {
				if ((ddtempbuff[4 * i + 3] & 0x03) == 0x03) {
					c9907hrj_otp_data.dd_param[cnt].x =
						(((uint16)ddtempbuff[4 * i + 1] & 0x0f) << 8) +
						ddtempbuff[4 * i];
					c9907hrj_otp_data.dd_param[cnt].y =
						((uint16)ddtempbuff[4 * i + 2] << 4)
						+ ((ddtempbuff[4 * i + 1] & 0xf0) >> 4);
					c9907hrj_otp_data.dd_param[cnt++].t = 2;
					c9907hrj_otp_data.dd_param[cnt].x =
						(((uint16)ddtempbuff[4 * i + 1] & 0x0f) << 8) +
						ddtempbuff[4 * i];
					c9907hrj_otp_data.dd_param[cnt].y =
						((uint16)ddtempbuff[4 * i + 2] << 4)
						+ ((ddtempbuff[4 * i + 1] & 0xf0) >> 4) + 1;
					c9907hrj_otp_data.dd_param[cnt++].t = 2;
				} else {
					c9907hrj_otp_data.dd_param[cnt].x =
						(((uint16)ddtempbuff[4 * i + 1] & 0x0f) << 8) +
						ddtempbuff[4 * i];
					c9907hrj_otp_data.dd_param[cnt].y =
						((uint16)ddtempbuff[4 * i + 2] << 4)
						+ ((ddtempbuff[4 * i + 1] & 0xf0) >> 4);
					c9907hrj_otp_data.dd_param[cnt++].t =
						ddtempbuff[4 * i + 3] & 0x03;
				}
			}
		}
		c9907hrj_otp_data.dd_cnt = cnt;
		log_info("total_num = %d\n", c9907hrj_otp_data.dd_cnt);
		break;
	}
	default:
		c9907hrj_otp_data.dd_flag = C9907HRJ_OTP_FLAG_INVALID;
		break;
	}
}

static void c9907hrj_otp_read_sensor_info(struct camkit_sensor_ctrl_t *sensor)
{
	uint16  temp;
	uint16  i, j;
#if C9907HRJ_OTP_DEBUG
	uint8 debug[C9907HRJ_OTP_DATA_LENGTH] = {0};
#endif

	c9907hrj_read_dpc(sensor);

	/* chip regs */
	c9907hrj_otp_data.reg_flag = c9907hrj_otp_read_byte(sensor, 2, 0x4e);

	if (c9907hrj_otp_data.reg_flag == 1)
		for (i = 0; i < 5; i++) {
			temp = c9907hrj_otp_read_byte(sensor, 2, 0x4f + 5 * i);
			for (j = 0; j < 2; j++)
				if (((temp >> (4 * j + 3)) & 0x01) == 0x01) {
					c9907hrj_otp_data.reg_page[c9907hrj_otp_data.reg_num] =
						(temp >> (4 * j)) & 0x03;
					c9907hrj_otp_data.reg_addr[c9907hrj_otp_data.reg_num] =
						c9907hrj_otp_read_byte(sensor,
						2, 0x50 + 5 * i + 2 * j);
					c9907hrj_otp_data.reg_value[c9907hrj_otp_data.reg_num] =
						c9907hrj_otp_read_byte(sensor,
						2, 0x50 + 5 * i + 2 * j + 1);
					c9907hrj_otp_data.reg_num++;
				}
		}

#if C9907HRJ_OTP_DEBUG
	for (i = 0; i < C9907HRJ_OTP_DPC_PAGE_SIZE; i++) {
		c9907hrj_otp_read_group(sensor, i,C9907HRJ_OTP_START_ADDR,
			debug, C9907HRJ_OTP_DATA_LENGTH);
		for (j = 0; j < C9907HRJ_OTP_DATA_LENGTH; j++)
			log_info("addr = 0x%x, data = 0x%x\n",
				C9907HRJ_OTP_START_ADDR + j * 8, debug[j]);
	}
#endif
}

static void c9907hrj_check_prsel(struct camkit_sensor_ctrl_t *sensor)
{
	uint8 product_level;
	product_level = c9907hrj_otp_read_byte(sensor, 2, 0x68) & 0x07;

	if ((product_level == 0x00) || (product_level == 0x01)) {
		write_cmos_sensor(sensor, 0xfe, 0x00);
		write_cmos_sensor(sensor, 0xd2, 0xcb);
	} else {
		write_cmos_sensor(sensor, 0xfe, 0x00);
		write_cmos_sensor(sensor, 0xd2, 0xc3);
	}
}

static void c9907hrj_otp_update_dd(struct camkit_sensor_ctrl_t *sensor)
{
	uint8 i, j;
	uint8 temp_val0, temp_val1, temp_val2;
	struct c9907hrj_dd_t dd_temp = {0, 0, 0};

	if (c9907hrj_otp_data.dd_flag == C9907HRJ_OTP_FLAG_VALID) {
		log_info("DD auto load start!\n");
#if C9907HRJ_MIRROR_FLIP_ENABLE
			for (i = 0; i < c9907hrj_otp_data.dd_cnt; i++) {
				switch (c9907hrj_otp_data.dd_param[i].t) {
				case 0:
					c9907hrj_otp_data.dd_param[i].x =
						DD_WIDTH - c9907hrj_otp_data.dd_param[i].x + 1;
					break;
				case 1:
					c9907hrj_otp_data.dd_param[i].x =
						DD_WIDTH - c9907hrj_otp_data.dd_param[i].x - 1;
					break;
				default:
					c9907hrj_otp_data.dd_param[i].x =
						DD_WIDTH - c9907hrj_otp_data.dd_param[i].x;
					break;
				}

				c9907hrj_otp_data.dd_param[i].y = DD_HEIGHT -
					c9907hrj_otp_data. dd_param[i].y + 1;
			}
#endif

		for (i = 0; i < c9907hrj_otp_data.dd_cnt - 1; i++) {
			for (j = i + 1; j < c9907hrj_otp_data.dd_cnt; j++) {
				if (c9907hrj_otp_data.dd_param[i].y * DD_WIDTH +
					c9907hrj_otp_data.dd_param[i].x
				 > c9907hrj_otp_data.dd_param[j].y * DD_WIDTH +
					c9907hrj_otp_data.dd_param[j].x) {
					dd_temp.x = c9907hrj_otp_data.dd_param[i].x;
					dd_temp.y = c9907hrj_otp_data.dd_param[i].y;
					dd_temp.t = c9907hrj_otp_data.dd_param[i].t;
					c9907hrj_otp_data.dd_param[i].x =
						c9907hrj_otp_data.dd_param[j].x;
					c9907hrj_otp_data.dd_param[i].y =
						c9907hrj_otp_data.dd_param[j].y;
					c9907hrj_otp_data.dd_param[i].t =
						c9907hrj_otp_data.dd_param[j].t;
					c9907hrj_otp_data.dd_param[j].x = dd_temp.x;
					c9907hrj_otp_data.dd_param[j].y = dd_temp.y;
					c9907hrj_otp_data.dd_param[j].t = dd_temp.t;
				}
			}
		}
		write_cmos_sensor(sensor, 0xfe, 0x01);
		write_cmos_sensor(sensor, 0xbe, 0x00);
		write_cmos_sensor(sensor, 0xa9, 0x01);
		for (i = 0; i < c9907hrj_otp_data.dd_cnt; i++) {
			temp_val0 = c9907hrj_otp_data.dd_param[i].x & 0x00ff;
			temp_val1 = ((c9907hrj_otp_data.dd_param[i].y & 0x000f) << 4)
				+ ((c9907hrj_otp_data.dd_param[i].x & 0x0f00)>>8);
			temp_val2 = (c9907hrj_otp_data.dd_param[i].y & 0x0ff0) >> 4;
			write_cmos_sensor(sensor, 0xaa, i);
			write_cmos_sensor(sensor, 0xac, temp_val0);
			write_cmos_sensor(sensor, 0xac, temp_val1);
			write_cmos_sensor(sensor, 0xac, temp_val2);
			write_cmos_sensor(sensor, 0xac, c9907hrj_otp_data.dd_param[i].t);
			log_info("val0 = 0x%x , val1 = 0x%x , val2 = 0x%x\n",
				temp_val0, temp_val1, temp_val2);
			log_info("x = %d, y = %d\n",
				((temp_val1 & 0x0f) << 8) + temp_val0,
				(temp_val2 << 4) + ((temp_val1 & 0xf0) >> 4));
		}
		write_cmos_sensor(sensor, 0xbe, 0x01);
		write_cmos_sensor(sensor, 0xfe, 0x00);
	}
}

static void c9907hrj_update_chipversion(struct camkit_sensor_ctrl_t *sensor)
{
	uint8 i;

	log_info("reg_num = %d\n", c9907hrj_otp_data.reg_num);

	if (c9907hrj_otp_data.reg_flag)
		for (i = 0; i < c9907hrj_otp_data.reg_num; i++) {
			write_cmos_sensor(sensor, 0xfe, c9907hrj_otp_data.reg_page[i]);
			write_cmos_sensor(sensor, c9907hrj_otp_data.reg_addr[i],
				c9907hrj_otp_data.reg_value[i]);
			log_info("P%d:0x%x -> 0x%x\n",
			c9907hrj_otp_data.reg_page[i], c9907hrj_otp_data.reg_addr[i],
				c9907hrj_otp_data.reg_value[i]);
		}
}

static void c9907hrj_otp_update(struct camkit_sensor_ctrl_t *sensor)
{
	c9907hrj_otp_update_dd(sensor);
	c9907hrj_check_prsel(sensor);
	c9907hrj_update_chipversion(sensor);
}

static struct camkit_i2c_reg enable_otp[] = {
	{ 0xf2, 0x01, 0x00 },
	{ 0xf4, 0x88, 0x00 },
	{ 0xf5, 0x19, 0x00 },
	{ 0xf6, 0x44, 0x00 },
	{ 0xf8, 0x63, 0x00 },
	{ 0xfa, 0x45, 0x00 },
	{ 0xf9, 0x00, 0x00 },
	{ 0xf7, 0x97, 0x00 },
	{ 0xfc, 0x00, 0x00 },
	{ 0xfc, 0x00, 0x00 },
	{ 0xfc, 0xea, 0x00 },
	{ 0xfc, 0xee, 0x00 },
};

static struct camkit_i2c_reg disable_otp[] = {
	{ 0xf2, 0x00, 0x00 },
	{ 0xf4, 0x80, 0x00 },
	{ 0xf5, 0x19, 0x00 },
	{ 0xf6, 0x44, 0x00 },
	{ 0xf8, 0x63, 0x00 },
	{ 0xfa, 0x45, 0x00 },
	{ 0xf9, 0x00, 0x00 },
	{ 0xf7, 0x95, 0x00 },
	{ 0xfc, 0x00, 0x00 },
	{ 0xfc, 0x00, 0x00 },
	{ 0xfc, 0xea, 0x00 },
	{ 0xfc, 0xee, 0x00 },
};

static void c9907hrj_otp_identify(struct camkit_sensor_ctrl_t *sensor)
{
	int32 rc;
	log_info("c9907hrj_otp_identify");
	if (c9907hrj_otp_data.have_read)
		return;

	/* Enable otp read */
	rc = camkit_sensor_write_table(sensor, enable_otp,
		camkit_array_size(enable_otp), CAMKIT_I2C_BYTE_DATA);
	if (rc != ERR_NONE) {
		log_info("enable otp read failed\n");
		return;
	}

	/* read otp group id */
	c9907hrj_otp_read_group(sensor, 0, C9907HRJ_OTP_ID_DATA_OFFSET,
		c9907hrj_otp_data.otp_id,
		C9907HRJ_OTP_ID_SIZE);

	c9907hrj_otp_read_sensor_info(sensor);

	/* Disable otp read */
	rc = camkit_sensor_write_table(sensor, disable_otp,
		camkit_array_size(disable_otp), CAMKIT_I2C_BYTE_DATA);
	if (rc != ERR_NONE) {
		log_err("disable otp read failed\n");
		return;
	}
	c9907hrj_otp_data.have_read = 1;
}

static void c9907hrj_otp_function(struct camkit_sensor_ctrl_t *sensor)
{
	uint8 i, flag = 0;
	uint8 otp_id[C9907HRJ_OTP_ID_SIZE] = {0};

	write_cmos_sensor(sensor, 0xfc, 0x00);
	write_cmos_sensor(sensor, 0xf7, 0x97);
	write_cmos_sensor(sensor, 0xfc, 0x00);
	write_cmos_sensor(sensor, 0xfc, 0x00);
	write_cmos_sensor(sensor, 0xfc, 0xee);
	write_cmos_sensor(sensor, 0xf2, 0x01);
	write_cmos_sensor(sensor, 0xf4, 0x88);

	c9907hrj_otp_read_group(sensor, 0, C9907HRJ_OTP_ID_DATA_OFFSET,
		otp_id, C9907HRJ_OTP_ID_SIZE);
	for (i = 0; i < C9907HRJ_OTP_ID_SIZE; i++)
		if (otp_id[i] != c9907hrj_otp_data.otp_id[i]) {
			flag = 1;
			break;
		}

	if (flag == 1) {
		log_err("otp id mismatch, read again");
		(void)memset_s(&c9907hrj_otp_data, sizeof(struct c9907hrj_otp_t),
			0, sizeof(c9907hrj_otp_data));
		for (i = 0; i < C9907HRJ_OTP_ID_SIZE; i++)
			c9907hrj_otp_data.otp_id[i] = otp_id[i];
		c9907hrj_otp_read_sensor_info(sensor);
	}

	c9907hrj_otp_update(sensor);

	write_cmos_sensor(sensor, 0xf2, 0x00);
	write_cmos_sensor(sensor, 0xf4, 0x80);
	write_cmos_sensor(sensor, 0xfc, 0x00);
	write_cmos_sensor(sensor, 0xf7, 0x95);
	write_cmos_sensor(sensor, 0xfc, 0x00);
	write_cmos_sensor(sensor, 0xfc, 0x00);
	write_cmos_sensor(sensor, 0xfc, 0xee);
}

static uint32 c9907hrj_krj2_open(struct camkit_sensor *sensor)
{
	uint32 rc;
	struct camkit_params *kit_params = NULL;
	struct camkit_sensor_params *sensor_params = NULL;
	log_info("Enter");
	if (!sensor) {
		log_err("Invalid ptr\n");
		return ERR_IO;
	}
	kit_params = sensor->kit_params;
	return_err_if_null(kit_params);
	sensor_params = kit_params->sensor_params;
	return_err_if_null(sensor_params);

	rc = camkit_open(sensor);
	if (rc != ERR_NONE) {
		log_err("Camkit open failed\n");
		return rc;
	}

	c9907hrj_otp_function(&sensor_params->sensor_ctrl);
	log_info("EXIT");

	return ERR_NONE;
}

static uint32 match_sensor_id(struct camkit_params *params)
{
	int32 rc;
	uint8 i = 0;
	uint8 retry = RETRY_TIMES;
	uint8 size;
	uint16 sensor_id = 0;
	struct camkit_sensor_params *sensor_params = params->sensor_params;
	struct camkit_module_params *module_params = params->module_params;
	struct camkit_sensor_info_t *sensor_info = &sensor_params->sensor_info;
	uint16 expect_id = sensor_info->sensor_id;
	enum camkit_i2c_data_type data_type = sensor_info->sensor_id_dt;

	spin_lock(&camkit_lock);
	/* init i2c config */
	sensor_params->sensor_ctrl.i2c_speed = sensor_info->i2c_speed;
	sensor_params->sensor_ctrl.addr_type = sensor_info->addr_type;
	spin_unlock(&camkit_lock);

	size = camkit_array_size(sensor_info->i2c_addr_table);
	log_info("sensor i2c addr num = %u", size);

	while ((i < size) && (sensor_info->i2c_addr_table[i] != 0xff)) {
		spin_lock(&camkit_lock);
		sensor_params->sensor_ctrl.i2c_write_id =
			sensor_info->i2c_addr_table[i];
		spin_unlock(&camkit_lock);
		do {
			log_info("to match sensor: %s", module_params->sensor_name);

			if (!data_type)
				rc = camkit_sensor_i2c_read(&sensor_params->sensor_ctrl,
					sensor_info->sensor_id_reg,
					&sensor_id, CAMKIT_I2C_WORD_DATA);
			else
				rc = camkit_sensor_i2c_read(&sensor_params->sensor_ctrl,
					sensor_info->sensor_id_reg,
					&sensor_id, data_type);
			if (rc == ERR_NONE && sensor_id == expect_id) {
				log_info("sensor id: 0x%x matched", sensor_id);
				return ERR_NONE;
			}
			retry--;
		} while (retry > 0);
		i++;
		retry = RETRY_TIMES;
	}

	log_info("sensor id mismatch, expect:0x%x, real:0x%x",
		expect_id, sensor_id);

	return ERR_IO;
}

static uint32 match_module_id(struct camkit_module_params *params)
{
	int32 rc;
	uint16 module_code = 0;
	uint16 expect_code = params->module_code;
	uint8 i2c_addr = params->eeprom_i2c_addr;
	uint16 module_addr = params->module_code_addr;
	uint16 lens_addr = params->lens_type_addr;
	uint16 expect_lens = params->lens_type;
	uint16 lens_type = 0;
	uint8 retry = RETRY_TIMES;

	if (params->skip_module_id) {
		log_info("not to match module code");
		return ERR_NONE;
	}

	do {
		rc = camkit_i2c_read(i2c_addr, module_addr, params->addr_type,
			&module_code, params->data_type);
		if (rc == ERR_NONE && module_code == expect_code) {
			log_info("module code: 0x%x matched", module_code);
				if (params->lens_type_addr) {
				rc = camkit_i2c_read(i2c_addr, lens_addr, params->addr_type,
					&lens_type, params->data_type);
				if (rc == ERR_NONE && lens_type == expect_lens) {
					log_info("lens type: 0x%x matched", lens_type);
					return ERR_NONE;
				}
			} else {
				return ERR_NONE;
			}
		}
		retry--;
	} while (retry > 0);

	log_info("module code, expect:0x%x, real:0x%x",
		expect_code, module_code);
	log_info("lens type, expect:0x%x, real:0x%x",
		expect_lens, lens_type);

	return ERR_IO;
}

uint32 c9907hrj_krj2_match_id(struct camkit_sensor *sensor,
	uint32 *match_id)
{
	uint32 rc;
	struct camkit_params *kit_params = NULL;
	struct camkit_sensor_params *sensor_params = NULL;
	log_info("c9907hrj_krj2_match_id");
	return_err_if_null(sensor);
	kit_params = sensor->kit_params;

	return_err_if_null(kit_params);
	return_err_if_null(kit_params->sensor_params);
	return_err_if_null(kit_params->module_params);

	rc = match_sensor_id(kit_params);
	if (rc != ERR_NONE) {
		*match_id = 0xFFFFFFFF;
		return rc;
	}

	rc = match_module_id(kit_params->module_params);
	if (rc != ERR_NONE) {
		*match_id = 0xFFFFFFFF;
		return rc;
	}

	sensor_params = kit_params->sensor_params;
	c9907hrj_otp_identify(&sensor_params->sensor_ctrl); /* read otp */

	*match_id = kit_params->module_params->match_id;
	log_info("match id ok, sensor id: 0x%x, module: 0x%x, match id: 0x%x",
		kit_params->sensor_params->sensor_info.sensor_id,
		kit_params->module_params->module_code,
		kit_params->module_params->match_id);

	return ERR_NONE;
}

static struct sensor_kit_ops c9907hrj_krj2_ops = {
	.sensor_open = c9907hrj_krj2_open,
	.sensor_close = camkit_close,
	.match_id = c9907hrj_krj2_match_id,
	.sensor_init = camkit_sensor_init,
	.get_sensor_info = camkit_get_sensor_info,
	.control = camkit_control,
	.get_scenario_pclk = camkit_get_scenario_pclk,
	.get_scenario_period = camkit_get_scenario_period,
	.set_test_pattern = camkit_set_test_pattern,
	.dump_reg = camkit_dump_reg,
	.set_auto_flicker = camkit_set_auto_flicker,
	.get_default_framerate = camkit_get_default_framerate,
	.get_crop_info = camkit_get_crop_info,
	.streaming_control = camkit_streaming_control,
	.get_mipi_pixel_rate = camkit_get_mipi_pixel_rate,
	.get_mipi_trail_val = camkit_get_mipi_trail_val,
	.get_sensor_pixel_rate = camkit_get_sensor_pixel_rate,
	.get_pdaf_capacity = camkit_get_pdaf_capacity,
	.get_binning_ratio = camkit_get_binning_ratio,
	.get_pdaf_info = camkit_get_pdaf_info,
	.get_vc_info = camkit_get_vc_info,
	.get_pdaf_regs_data = camkit_get_pdaf_regs_data,
	.set_pdaf_setting = camkit_set_pdaf_setting,
	.set_video_mode = camkit_set_video_mode,
	.set_shutter = camkit_set_shutter,
	.set_gain = camkit_set_gain,
	.set_dummy = camkit_set_dummy,
	.set_max_framerate = camkit_set_max_framerate,
	.set_scenario_framerate = camkit_set_scenario_framerate,
	.set_shutter_frame_length = camkit_set_shutter_frame_length,
	.set_current_fps = camkit_set_current_fps,
	.set_pdaf_mode = camkit_set_pdaf_mode,
};

uint32 get_c9907hrj_krj2_ops(struct sensor_kit_ops **ops)
{
	log_info("get c9907hrj_krj2 operators OK");
	if (ops != NULL) {
		*ops = &c9907hrj_krj2_ops;
	} else {
		log_err("get c9907hrj_krj2_ops operators fail");
		return ERR_INVAL;
	}
	(void)memset_s(&c9907hrj_otp_data, sizeof(struct c9907hrj_otp_t),
		0, sizeof(c9907hrj_otp_data));
	log_info("get c9907hrj_krj2 operators OK");
	return ERR_NONE;
}

register_customized_driver(
	c9907hrj_krj2,
	CAMKIT_SENSOR_IDX_SUB,
	C9907HRJ_KRJ2_SENSOR_ID,
	get_c9907hrj_krj2_ops);
