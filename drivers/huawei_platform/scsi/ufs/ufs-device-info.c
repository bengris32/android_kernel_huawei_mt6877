/*
 * ufs-device-info.c
 *
 * vendor specific ioctl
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
#include "ufs-device-info.h"
#define UFS_STORAGE 1073741824UL //(1024L*1024L*1024L)
#define UFS_SECTOR_SIZE 512

int ufs_read_device_size(struct ufs_hba *hba)
{
    int size;
    int err;
    uint8_t desc_buf[QUERY_DESC_GEOMETRY_MAX_SIZE];
    u64 sector_size;

    err =
        ufshcd_read_geometry_desc(hba, desc_buf, QUERY_DESC_GEOMETRY_MAX_SIZE);
    if (err) {
        dev_err(hba->dev, "%s: Failed getting geometry info\n", __func__);
        return EINVAL;
    }
    sector_size =
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 0] << 56 |
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 1] << 48 |
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 2] << 40 |
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 3] << 32 |
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 4] << 24 |
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 5] << 16 |
        (u64)desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 6] << 8 |
        desc_buf[GEOMETRY_DESC_TOTAL_DEVICE_CAPACITY + 7] << 0;
    INIT_INFO("HONOR-DEBUG:    UFS-sector-size:%lld\n", sector_size);
    sector_size *= UFS_SECTOR_SIZE;
    if (sector_size<(unsigned long long)(((unsigned long long)0xFFFFFFFF&UFS_STORAGE)<<5))
    {
        size = 32;
    }
    else if (sector_size<(unsigned long long)(((unsigned long long)0xFFFFFFFF&UFS_STORAGE)<<6))
    {
        size = 64;
    }
    else if (sector_size<(unsigned long long)(((unsigned long long)0xFFFFFFFF&UFS_STORAGE)<<7))
    {
        size = 128;
    }
    else if (sector_size<(unsigned long long)(((unsigned long long)0xFFFFFFFF&UFS_STORAGE)<<8))
    {
        size = 256;
    }
    else if (sector_size<(unsigned long long)(((unsigned long long)0xFFFFFFFF&UFS_STORAGE)<<9))
    {
        size = 512;
    }
    else
    {
        size = 0x0FFF;
    }
    return size;
}
#endif