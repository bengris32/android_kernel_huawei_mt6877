/*
 * camkit_driver_interface.h
 *
 * Copyright (c) 2020-2020 Huawei Technologies Co., Ltd.
 *
 * camkit sensor interface layer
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

#ifndef CAMKIT_SENSOR_INTERFACE_H
#define CAMKIT_SENSOR_INTERFACE_H

#include "camkit_driver_types.h"

int32 hwsensor_set_log_mask(const uint32 mask);

int32 hwsensor_power(struct camkit_sensor *sensor,
	enum camkit_power_status pwr_status);
uint32 hwsensor_match_id(const uint32 sensor_idx, uint32 *match_id);
char *hwsensor_get_sensor_name(const uint32 sensor_idx);

int32 hwsensor_open(const uint32 sensor_idx);
int32 hwsensor_close(const uint32 sensor_idx);
uint32 hwsensor_get_sensor_info(const uint32 sensor_idx,
	struct camkit_sensor_info_t *sensor_info);
uint32 hwsensor_control(const uint32 sensor_idx,
	const uint32 scenario_id);

// feature control
uint32 hwsensor_get_gain_range(const uint32 sensor_idx,
	uint32 *min_gain, uint32 *max_gain);
uint32 hwsensor_get_gain_info(const uint32 sensor_idx,
	uint32 *min_iso, uint32 *gain_step, uint32 *gain_type);
uint32 hwsensor_get_min_shutter(const uint32 sensor_idx,
	uint32 *min_shutter);
uint32 hwsensor_get_period(const uint32 sensor_idx,
	uint16 *line_length, uint16 *frame_length);
uint32 hwsensor_get_pclk(const uint32 sensor_idx, uint32 *pclk);
uint32 hwsensor_get_checksum(const uint32 sensor_idx, uint32 *checksum);
uint32 hwsensor_get_scenario_pclk(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *pclk);
uint32 hwsensor_get_scenario_period(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *period);
uint32 hwsensor_set_shutter(const uint32 sensor_idx,
	const uint32 shutter);
uint32 hwsensor_set_gain(const uint32 sensor_idx,
	const uint16 gain);
uint32 hwsensor_set_awb_gain(const uint32 sensor_idx,
	struct sensor_awb_gain *set_sensor_awb);
uint32 hwsensor_set_video_mode(const uint32 sensor_idx,
	const uint16 framerate);
uint32 hwsensor_set_auto_flicker(const uint32 sensor_idx,
	const uint8 enable, const uint16 framerate);
uint32 hwsensor_set_current_fps(const uint32 sensor_idx,
	const uint16 framerate);
uint32 hwsensor_streaming_control(const uint32 sensor_idx, uint8 enable);
uint32 hwsensor_get_crop_info(const uint32 sensor_idx,
	const uint32 scenario_id, struct camkit_sensor_output_info_t *win_info);
uint32 hwsensor_get_pdaf_info(const uint32 sensor_idx,
	const uint32 scenario_id, struct camkit_sensor_pdaf_info_t *pdaf_info);
uint32 hwsensor_set_test_pattern(const uint32 sensor_idx, uint8 enable);
uint32 hwsensor_dump_reg(const uint32 sensor_idx);
uint32 hwsensor_get_mipi_pixel_rate(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *mipi_pixel_rate);
uint32 hwsensor_get_mipi_trail_val(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *mipi_trail_val);
uint32 hwsensor_get_mipi_mask_val(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *mipi_mask_val);
uint32 hwsensor_get_awb_req_by_scenario(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *need_set_awb_gain);
uint32 hwsensor_get_sensor_pixel_rate(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *pixel_rate);
uint32 hwsensor_set_pdaf_mode(const uint32 sensor_idx,
	const uint16 pdaf_mode);
uint32 hwsensor_set_pdaf_setting(const uint32 sensor_idx,
	uint16 *setting, const uint32 reg_num);
uint32 hwsensor_get_pdaf_regs_data(const uint32 sensor_idx,
	uint16 *reg_pairs, const uint32 reg_num);
uint32 hwsensor_get_vc_info(const uint32 sensor_idx,
	const uint32 scenario_id, struct camkit_sensor_vc_info_t *vc_info);
uint32 hwsensor_get_binning_ratio(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *ratio);
uint32 hwsensor_set_shutter_frame_length(const uint32 sensor_idx,
	uint32 shutter, uint32 frame_length);
uint32 hwsensor_get_default_framerate(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *framerate);
uint32 hwsensor_get_pdaf_capacity(const uint32 sensor_idx,
	const uint32 scenario_id, uint32 *pdaf_support, uint32 para_len);
uint32 hwsensor_set_scenario_framerate(const uint32 sensor_idx,
	const uint32 scenario_id, const uint32 framerate);
void hwsensor_save_sensor_probe_info(uint32 sensor_idx);
uint32 hwsensor_get_mclk_drv_current(const uint32 sensor_idx, uint32 *mclk_current);
uint32 hwsensor_get_cam_tcpm_ctrl(const uint32 sensor_idx, uint32 *cam_tcpm_ctrl);
uint32 hwsensor_get_gain_table_size(const uint32 sensor_idx, uint32 *gain_table_size);
uint32 hwsensor_get_gain_table(const uint32 sensor_idx, uint32 *gain_table_info, uint32 buf_sz);
uint32 hwsensor_get_seamless_scenarios(const uint32 sensor_idx,
	camkit_scenario_type src_scenario_id, uint32_t *scenarios);
uint32 hwsensor_set_seamless_switch(const uint32 sensor_idx,
	enum camkit_scenario_type dst_scenario_id, uint32 *ae_ctrl);
uint32 hwsensor_get_stagger_hdr_capacity_by_scenario(const uint32 sensor_idx,
	camkit_scenario_type scenario_id, uint32_t *mode);
uint32 hwsensor_get_vc_info2(const uint32 sensor_idx,
	camkit_scenario_type scenario_id, struct camkit_sensor_vc_info2_t * vc_info2);
uint32 hwsensor_get_stagger_target_scenarios(const uint32 sensor_idx,
	camkit_scenario_type src_scenario_id, camkit_hdr_mode_t hdr_type, uint32_t *scenarios);
uint32 hwsensor_get_frame_ctrl_info_by_scenario(const uint32 sensor_idx,
	camkit_scenario_type src_scenario_id, uint32_t *vts_offset);
uint32 hwsensor_get_stagger_max_expo(const uint32 sensor_idx,
	camkit_scenario_type scenario_id, camkit_vc_feature_t vc_feature, uint32 *max_expo);
uint32 hwsensor_set_hdr_shutter(const uint32 sensor_idx,
	const uint32 l_shutter, const uint32 m_shutter);
uint32 hwsensor_set_hdr_gain(const uint32 sensor_idx,
	const uint16 l_gain, const uint16 m_gain);
uint32 hwsensor_extend_frame_length(const uint32 sensor_idx,
	const uint32 ns);
#endif // CAMKIT_SENSOR_INTERFACE_H

