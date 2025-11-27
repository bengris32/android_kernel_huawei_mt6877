/*
 * audio_cust_interface.h
 *
 * audio custom interface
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

#ifndef _AUDIO_CUST_INTERFACE_H
#define _AUDIO_CUST_INTERFACE_H

#include <sound/soc.h>

int audio_cust_simplepa_mode_get(struct snd_kcontrol *kcontrol,
	struct snd_ctl_elem_value *ucontrol);
int audio_cust_simplepa_mode_set(struct snd_kcontrol *kcontrol,
	struct snd_ctl_elem_value *ucontrol);
void audio_cust_set_i2c_simplepa_info(char *vendor_info);

#endif // _AUDIO_CUST_INTERFACE_H

