/*
 * ufs-device-info.h
 *
 * data struct and macro for vendor specififor vendor specific
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifdef CONFIG_HONOR_UFS_VENDOR_MODE
#ifndef LINUX_UFS_DEVICE_INFO
#define LINUX_UFS_DEVICE_INFO

#include "ufshcd.h"

#define QUERY_DESC_GEOMETRY_MAX_SIZE 0x44

int ufs_read_device_size(struct ufs_hba *hba);

#endif
#endif