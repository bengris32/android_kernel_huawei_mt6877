/*
 * audio_cust_info.h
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

#ifndef _AUDIO_CUST_INFO_H
#define _AUDIO_CUST_INFO_H


#ifndef UNUSED
#define UNUSED(x) ((void)(x))
#endif

#define SIMPLE_PA_DEFAULT_MODE 1

#define INVALID_GPIO   (-1)
#define GPIO_PULL_UP    1
#define GPIO_PULL_DOWN  0
#define GPIO_DIR_OUT    1

enum simplepa_type {
	SIMPLEPA_AW873XX,
	SIMPLEPA_TPA2025XX,
	SIMPLEPA_AW87XXX,
	SIMPLEPA_TYPE_MAX
};

struct audio_cust_info {
	enum simplepa_type simplepa_type;
	int simplepa_mode;
	int simplepa_gpio;
};

#endif // _AUDIO_CUST_INFO_H

