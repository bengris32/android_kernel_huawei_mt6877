#ifndef __TAS25XX_REGBIN_H__
#define __TAS25XX_REGBIN_H__

#define TAS25XX_CONFIG_SUM  (64)
#define TAS25XX_DEVICE_SUM  (8)

#define TAS25XX_CMD_SING_W  (0x1)
#define TAS25XX_CMD_BURST  (0x2)
#define TAS25XX_CMD_DELAY  (0x3)
#define TAS25XX_CMD_FIELD_W  (0x4)

enum tas25xx_dsp_fw_state {
	TAS25XX_DSP_FW_NONE = 0,
	TAS25XX_DSP_FW_PENDING,
	TAS25XX_DSP_FW_FAIL,
	TAS25XX_DSP_FW_ALL_OK,
};

enum tas25xx_bin_blk_type {
	TAS25XX_BIN_BLK_COEFF = 1,
	TAS25XX_BIN_BLK_POST_POWER_UP,
	TAS25XX_BIN_BLK_PRE_SHUTDOWN,
	TAS25XX_BIN_BLK_PRE_POWER_UP,
	TAS25XX_BIN_BLK_POST_SHUTDOWN
};

struct tas25xx_regbin_hdr {
	unsigned int img_sz;
	unsigned int checksum;
	unsigned int binary_version_num;
	unsigned int drv_fw_version;
	unsigned int timestamp;
	unsigned char plat_type;
	unsigned char dev_family;
	unsigned char reserve;
	unsigned char ndev;
	unsigned char devs[TAS25XX_DEVICE_SUM];
	unsigned int nconfig;
	unsigned int config_size[TAS25XX_CONFIG_SUM];
};

struct tas25xx_block_data {
	unsigned char dev_idx;
	unsigned char block_type;
	unsigned short yram_checksum;
	unsigned int block_size;
	unsigned int nSublocks;
	unsigned char *regdata;
};

struct tas25xx_config_info {
	char mpName[64];
	unsigned int nblocks;
	unsigned int real_nblocks;
	unsigned char active_dev;
	struct tas25xx_block_data **blk_data;
};

struct tas25xx_regbin {
	struct tas25xx_regbin_hdr fw_hdr;
	int ncfgs;
	struct tas25xx_config_info **cfg_info;
	int profile_cfg_id;
};
void tas25xx_fw_ready(const struct firmware *pFW, void *pContext);
void tas25xx_config_info_remove(void *pContext);
void tas25xx_select_cfg_blk(void *pContext, int conf_no,
	unsigned char block_type);
int tas25xx_process_block(void *pContext, unsigned char *data,
	unsigned char dev_idx, int sublocksize);
int tas25xx_process_block_show(void *pContext, unsigned char *data,
	unsigned char dev_idx, int sublocksize, char *buf, ssize_t *len);
#endif

