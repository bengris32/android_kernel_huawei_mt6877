#include <linux/regmap.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>
#include <linux/firmware.h>

#include "tas25xx-dsp.h"
#include "tas25xx-regbin.h"
#include "tas25xx.h"

extern const char *regbin_name;

const char *blocktype[5] = {
	"COEFF",
	"POST_POWER_UP",
	"PRE_SHUTDOWN",
	"PRE_POWER_UP",
	"POST_SHUTDOWN"
};

int tas25xx_process_block(void *pContext, unsigned char *data,
	unsigned char dev_idx, int sublocksize)
{
	struct tas25xx_priv *p_tas25xx = (struct tas25xx_priv *)pContext;
	unsigned char subblk_typ = data[1];
	int subblk_offset = 2;
	int chn = 0, chnend = 0;
	int rc = 0;
	/*Bit7:Bit6 in dev_idx are used for dspfw*/
	int blktyp = dev_idx & 0xC0, idx = dev_idx & 0x3F;
	bool bError = false;

	if(idx) {
		chn = idx - 1;
		chnend = idx;
	} else {
		chn = 0;
		chnend = p_tas25xx->ndev;
	}

	for(;chn < chnend;chn++) {
		if(p_tas25xx->tasdevice[chn].bLoading==false) {
			continue;
		}
		bError = false;
		subblk_offset = 2;
		switch (subblk_typ) {
			case TAS25XX_CMD_SING_W: {
		/*
		 *		dev_idx		: one byte
		 *		subblk_type	: one byte
		 *		payload_len	: two bytes
		 *		{
		 *			book	: one byte
		 *			page	: one byte
		 *			reg		: one byte
		 *			val		: one byte
		 *		}[payload_len/4]
		 */
				int i = 0;
				unsigned short len = SMS_HTONS(data[2], data[3]);

				subblk_offset += 2;
				if (subblk_offset + 4 * len > sublocksize) {
					pr_err("Out of memory %s: %u\n", __func__, __LINE__);
					bError = true;
					break;
				}

				for (i = 0; i < len; i++) {
					rc = p_tas25xx->write(p_tas25xx, chn,
						TAS25XX_REG(data[subblk_offset],
							data[subblk_offset + 1],
							data[subblk_offset + 2]),
						data[subblk_offset + 3]);
					if(rc < 0) {
						bError = true;
						pr_err("%s: %u single write error\n", __func__, __LINE__);
					}
					subblk_offset += 4;
				}
			}
			break;
			case TAS25XX_CMD_BURST: {
		/*
		 *		dev_idx		: one byte
		 *		subblk_type : one byte
		 *		payload_len	: two bytes
		 *		book		: one byte
		 *		page		: one byte
		 *		reg		: one byte
		 *		reserve		: one byte
		 *		payload		: payload_len bytes
		 */
				unsigned short len = SMS_HTONS(data[2], data[3]);

				subblk_offset += 2;
				if (subblk_offset + 4 + len > sublocksize) {
					pr_err("Out of memory %s: %u\n", __func__, __LINE__);
					bError = true;
					break;
				}
				if (len % 4) {
					pr_err("Burst len is wrong %s: %u\n", __func__,
						__LINE__);
					break;
				}

				rc = p_tas25xx->bulk_write(p_tas25xx, chn,
					TAS25XX_REG(
						data[subblk_offset],
						data[subblk_offset + 1],
						data[subblk_offset + 2]),
					&(data[subblk_offset + 4]), len);
				if(rc < 0) {
					bError = true;
					pr_err("%s: %u bulk_write error\n", __func__, __LINE__);
				}
				subblk_offset += (len + 4);
			}
			break;
			case TAS25XX_CMD_DELAY: {
		/*
		 *		dev_idx		: one byte
		 *		subblk_type : one byte
		 *		delay_time	: two bytes
		 */
				unsigned short delay_time = 0;

				if (subblk_offset + 2 > sublocksize) {
					pr_err("Out of memory %s: %u\n", __func__, __LINE__);
					bError = true;
					break;
				}
				delay_time = SMS_HTONS(data[2], data[3]);
				usleep_range(delay_time*1000, delay_time*1000);
				subblk_offset += 2;
			}
			break;
			case TAS25XX_CMD_FIELD_W:
		/*
		 *		dev_idx		: one byte
		 *		subblk_type : one byte
		 *		reserve		: one byte
		 *		mask		: one byte
		 *		book		: one byte
		 *		page		: one byte
		 *		reg		: one byte
		 *		reserve		: one byte
		 *		payload		: payload_len bytes
		 */
			if (subblk_offset + 6 > sublocksize) {
				pr_err("Out of memory %s: %u\n", __func__, __LINE__);
				bError = true;
				break;
			}
			rc = p_tas25xx->update_bits(p_tas25xx, chn,
				TAS25XX_REG(data[subblk_offset + 2], data[subblk_offset + 3],
				data[subblk_offset + 4]),
				data[subblk_offset + 1], data[subblk_offset + 5]);
			if(rc < 0) {
				bError = true;
				pr_err("%s: %u update_bits error\n", __func__, __LINE__);
			}
			subblk_offset += 6;
			break;
			default:
			break;
		};
		if(bError == true && blktyp != 0) {
			if(blktyp == 0x80){
				p_tas25xx->tasdevice[chn].mnCurrentProgram = -1;
				p_tas25xx->tasdevice[chn].mnCurrentConfiguration = -1;
			} else {
				p_tas25xx->tasdevice[chn].mnCurrentConfiguration = -1;
			}
		}
	}
	return subblk_offset;
}

int tas25xx_process_block_show(void *pContext, unsigned char *data,
	unsigned char dev_idx, int sublocksize, char *buf, ssize_t *length)
{
	struct tas25xx_priv *p_tas25xx = (struct tas25xx_priv *)pContext;
	unsigned char subblk_typ = data[1];
	int subblk_offset = 2;
	int chn = 0, chnend = 0;

	if(dev_idx) {
		chn = dev_idx - 1;
		chnend = dev_idx;
	} else {
		chn = 0;
		chnend = p_tas25xx->ndev;
	}

	for(;chn < chnend;chn++) {
		subblk_offset = 2;
		switch (subblk_typ) {
			case TAS25XX_CMD_SING_W: {
		/*
		 *		dev_idx 	: one byte
		 *		subblk_type : one byte
		 *		payload_len : two bytes
		 *		{
		 *			book	: one byte
		 *			page	: one byte
		 *			reg 	: one byte
		 *			val 	: one byte
		 *		}[payload_len/4]
		 */
				int i = 0;
				unsigned short len = SMS_HTONS(data[2], data[3]);

				subblk_offset += 2;
				*length += scnprintf(buf+*length, PAGE_SIZE-*length, "\t\tSINGLE BYTE:\n");
				if (subblk_offset + 4 * len > sublocksize) {
					*length += scnprintf(buf+*length, PAGE_SIZE-*length, "Out of memory %s: %u\n", 
						__func__, __LINE__);
					break;
				}

				for (i = 0; i < len; i++) {
					*length += scnprintf(buf+*length, PAGE_SIZE-*length,
						"\t\t\tBOOK0x%02x PAGE0x%02x REG0x%02x VALUE = 0x%02x\n",
		                data[subblk_offset], data[subblk_offset + 1],
		                data[subblk_offset + 2], data[subblk_offset + 3]);
					subblk_offset += 4;
				}
			}
			break;
			case TAS25XX_CMD_BURST: {
		/*
		 *		dev_idx 	: one byte
		 *		subblk_type : one byte
		 *		payload_len : two bytes
		 *		book		: one byte
		 *		page		: one byte
		 *		reg 	: one byte
		 *		reserve 	: one byte
		 *		payload 	: payload_len bytes
		 */		
		 		int i = 0;
				unsigned short len = SMS_HTONS(data[2], data[3]);
				unsigned char reg = 0;
				subblk_offset += 2;
				*length += scnprintf(buf+*length, PAGE_SIZE-*length, "\t\tBURST:\n");
				if (subblk_offset + 4 + len > sublocksize) {
					*length += scnprintf(buf+*length, PAGE_SIZE-*length, 
						"Out of memory %s: %u\n", __func__, __LINE__);
					break;
				}
				if (len % 4) {
					*length += scnprintf(buf+*length, PAGE_SIZE-*length,
						"Burst len is wrong %s: %u\n", __func__, __LINE__);
					break;
				}
				reg = data[subblk_offset + 2];
				*length += scnprintf(buf+*length, PAGE_SIZE-*length,"\t\t\tBOOK0x%02x PAGE0x%02x\n", 
					data[subblk_offset], data[subblk_offset + 1]);
		        subblk_offset += 4;
		        for (i = 0; i < len / 4; i++) {
		            *length += scnprintf(buf+*length, PAGE_SIZE-*length,
		                "\t\t\tREG0x%02x = 0x%02x REG0x%02x = 0x%02x REG0x%02x = 0x%02x REG0x%02x = 0x%02x\n",
		                reg + i*4, data[subblk_offset + 0],
		                reg + i*4+1, data[subblk_offset + 1],
		                reg + i * 4 + 2, data[subblk_offset + 2],
		                reg + i * 4 + 3, data[subblk_offset + 3]);
		            subblk_offset += 4;
		        }
			}
			break;
			case TAS25XX_CMD_DELAY: {
		/*
		 *		dev_idx 	: one byte
		 *		subblk_type : one byte
		 *		delay_time	: two bytes
		 */
				unsigned short delay_time = 0;

				if (subblk_offset + 2 > sublocksize) {
					*length += scnprintf(buf+*length, PAGE_SIZE-*length,
						"Out of memory %s: %u\n", __func__, __LINE__);
					break;
				}
				delay_time = SMS_HTONS(data[2], data[3]);
				*length += scnprintf(buf+*length, PAGE_SIZE-*length,
					"\t\tDELAY = %ums\n", delay_time);
				subblk_offset += 2;
			}
			break;
			case TAS25XX_CMD_FIELD_W:
		/*
		 *		dev_idx 	: one byte
		 *		subblk_type : one byte
		 *		reserve 	: one byte
		 *		mask		: one byte
		 *		book		: one byte
		 *		page		: one byte
		 *		reg 	: one byte
		 *		reserve 	: one byte
		 *		payload 	: payload_len bytes
		 */
			if (subblk_offset + 6 > sublocksize) {
				*length += scnprintf(buf+*length, PAGE_SIZE-*length,
					"Out of memory %s: %u\n", __func__, __LINE__);
				break;
			}
			*length += scnprintf(buf+*length, PAGE_SIZE-*length,"\t\tFIELD:\n");
			*length += scnprintf(buf+*length, PAGE_SIZE-*length,
				"\t\t\tBOOK0x%02x PAGE0x%02x REG0x%02x MASK0x%02x VALUE = 0x%02x\n",
	            data[subblk_offset + 2], data[subblk_offset + 3],
	            data[subblk_offset + 4], data[subblk_offset + 1], 
	            data[subblk_offset + 5]);

			subblk_offset += 6;
			break;
			default:
			break;
		};
	}
	return subblk_offset;
}


void tas25xx_select_cfg_blk(void *pContext, int conf_no,
	unsigned char block_type)
{
	struct tas25xx_priv *p_tas25xx = (struct tas25xx_priv *) pContext;
	struct tas25xx_regbin *regbin = &(p_tas25xx->mtRegbin);
	struct tas25xx_config_info **cfg_info = regbin->cfg_info;
	int j = 0, k = 0, chn = 0, chnend = 0, nResult = 0;
	unsigned int regValue = 0;

	if (conf_no > regbin->ncfgs || conf_no < 0 || NULL == cfg_info) {
		pr_err("conf_no should be in range from 0 to %u\n",
			regbin->ncfgs);
		goto EXIT;
	}
	for (j = 0; j < (int)cfg_info[conf_no]->real_nblocks; j++) {
		unsigned int length = 0, rc = 0;

		if (block_type > 5 || block_type < 2) {
			pr_err("ERROR!!!block_type should be in range from 2 to 5\n");
			goto EXIT;
		}
		if (block_type != cfg_info[conf_no]->blk_data[j]->block_type)
			continue;
		for (k = 0; k < (int)cfg_info[conf_no]->blk_data[j]->nSublocks; k++) {
			if(cfg_info[conf_no]->blk_data[j]->dev_idx) {
				chn = cfg_info[conf_no]->blk_data[j]->dev_idx - 1;
				chnend = cfg_info[conf_no]->blk_data[j]->dev_idx;
			} else {
				chn = 0;
				chnend = p_tas25xx->ndev;
			}
			for(;chn < chnend;chn++) {
				p_tas25xx->tasdevice[chn].bLoading = true;
			}
			rc = tas25xx_process_block(p_tas25xx,
				cfg_info[conf_no]->blk_data[j]->regdata + length,
				cfg_info[conf_no]->blk_data[j]->dev_idx,
				cfg_info[conf_no]->blk_data[j]->block_size - length);
			length += rc;
			if (cfg_info[conf_no]->blk_data[j]->block_size < length) {
				pr_err("%s:%u:ERROR:%u %u out of memory\n",
					__func__, __LINE__,
					length,
					cfg_info[conf_no]->blk_data[j]->block_size);
				break;
			}
		}
		if (length != cfg_info[conf_no]->blk_data[j]->block_size) {
			pr_err("%s:%u:ERROR: %u %u size is not same\n",
				__func__, __LINE__, length,
				cfg_info[conf_no]->blk_data[j]->block_size);
		}
	}
	//check whether device power on
	for(j = 0; j < p_tas25xx->ndev; j++) {
		if(TAS25XX_BIN_BLK_PRE_POWER_UP == block_type) {
			if(cfg_info[conf_no]->active_dev & (1 << j)) {
				nResult = p_tas25xx->read(p_tas25xx, j, TAS25XX_REG_INT_STATUS,
					&regValue);
				if(0 == nResult) {
					regValue &= TAS25XX_REG_INT_STATUS_DAC_CLASSD_ISNS_VSNS_STATUS_MASK;
					if(regValue != TAS25XX_REG_INT_STATUS_DAC_CLASSD_ISNS_VSNS_STATUS_POWERUP) {
						pr_err("%s:%u:ERROR: DEV %d power on failed, TAS25XX_REG_INT_STATUS_DAC_CLASSD_ISNS_VSNS_STATUS = 0x%04x\n",
							__func__, __LINE__, j, regValue);
					} else break;
				} else {
					pr_err("%s:%u:ERROR: TAS25XX_REG_INT_STATUS read in DEV %d failed\n",
						__func__, __LINE__, j);
					break;
				}
		
			}
		}
	}
EXIT:
	return;
}

static struct tas25xx_config_info *tas25xx_add_config(
	void *pContext, unsigned char *config_data, unsigned int config_size)
{
	struct tas25xx_priv *p_tas25xx = (struct tas25xx_priv *)pContext;
	struct tas25xx_config_info *cfg_info = NULL;
	int config_offset = 0, i = 0;

	cfg_info = kzalloc(
			sizeof(struct tas25xx_config_info), GFP_KERNEL);
	if (!cfg_info) {
		pr_err("%s:%u:Memory alloc failed!\n", __func__, __LINE__);
		goto EXIT;
	}
	
	if (p_tas25xx->mtRegbin.fw_hdr.binary_version_num >= 0x105) {
        if (config_offset + 64 > (int)config_size) {
            pr_err("%s:%u:Out of memory\n", __func__, __LINE__);
            goto EXIT;
        }
        memcpy(cfg_info->mpName, &config_data[config_offset], 64);
        config_offset += 64;
    }
	
	if (config_offset + 4 > (int)config_size) {
		pr_err("%s:%u:Out of memory\n", __func__, __LINE__);
		goto EXIT;
	}
	cfg_info->nblocks =
		SMS_HTONL(config_data[config_offset],
		config_data[config_offset+1],
	config_data[config_offset+2], config_data[config_offset+3]);
	config_offset +=  4;
	cfg_info->blk_data = kcalloc(
		cfg_info->nblocks, sizeof(struct tas25xx_block_data *),
		GFP_KERNEL);
	if (!cfg_info->blk_data) {
		pr_err("%s:%u:Memory alloc failed!\n", __func__, __LINE__);
		goto EXIT;
	}
	cfg_info->real_nblocks = 0;
	for (i = 0; i < (int)cfg_info->nblocks; i++) {
		if (config_offset + 12 > config_size) {
			pr_err("%s:%u:Out of memory: i = %d nblocks = %u!\n",
				__func__, __LINE__, i, cfg_info->nblocks);
			break;
		}
		cfg_info->blk_data[i] = kzalloc(
			sizeof(struct tas25xx_block_data), GFP_KERNEL);
		if (!cfg_info->blk_data[i]) {
			pr_err("%s:%u:Memory alloc failed!\n",
				__func__, __LINE__);
			break;
		}
		cfg_info->blk_data[i]->dev_idx = config_data[config_offset];
		config_offset++;
		cfg_info->blk_data[i]->block_type = config_data[config_offset];
		config_offset++;
		if(cfg_info->blk_data[i]->block_type == TAS25XX_BIN_BLK_PRE_POWER_UP) {
			if(0 == cfg_info->blk_data[i]->dev_idx) {
				cfg_info->active_dev = (1 << p_tas25xx->ndev) - 1;
			} else {
				cfg_info->active_dev |= (1 << (cfg_info->blk_data[i]->dev_idx - 1));
			}
		}
		cfg_info->blk_data[i]->yram_checksum =
			SMS_HTONS(config_data[config_offset],
			config_data[config_offset+1]);
		config_offset += 2;
		cfg_info->blk_data[i]->block_size =
			SMS_HTONL(config_data[config_offset],
			config_data[config_offset + 1],
			config_data[config_offset + 2],
		config_data[config_offset + 3]);
		config_offset += 4;
		cfg_info->blk_data[i]->nSublocks =
			SMS_HTONL(config_data[config_offset],
			config_data[config_offset + 1],
			config_data[config_offset + 2],
		config_data[config_offset + 3]);
		config_offset += 4;
		cfg_info->blk_data[i]->regdata = kzalloc(
			cfg_info->blk_data[i]->block_size, GFP_KERNEL);
		if (!cfg_info->blk_data[i]->regdata) {
			pr_err("%s:%u:Memory alloc failed!\n",
				__func__, __LINE__);
			goto EXIT;
		}
		if (config_offset + cfg_info->blk_data[i]->block_size > config_size) {
			pr_err("%s:%u:Out of memory: i = %d nblocks = %u!\n",
				__func__, __LINE__, i, cfg_info->nblocks);
			break;
		}
		memcpy(cfg_info->blk_data[i]->regdata,
			&config_data[config_offset],
		cfg_info->blk_data[i]->block_size);
		config_offset += cfg_info->blk_data[i]->block_size;
		cfg_info->real_nblocks += 1;
	}
EXIT:
	return cfg_info;
}
void tas25xx_fw_ready(const struct firmware *pFW, void *pContext)
{
	struct tas25xx_priv *p_tas25xx = (struct tas25xx_priv *) pContext;
	struct tas25xx_regbin *regbin = &(p_tas25xx->mtRegbin);
	struct tas25xx_regbin_hdr *fw_hdr = &(regbin->fw_hdr);
	struct tas25xx_config_info **cfg_info = NULL;
	unsigned char *buf = NULL;
	int offset = 0, i = 0;
	unsigned int total_config_sz = 0;
	int ret = 0;

	mutex_lock(&p_tas25xx->file_lock);

	if (unlikely(!pFW) || unlikely(!pFW->data)) {
		pr_info("Failed to read %s, no side-effect on driver running\n",
			regbin_name);
		ret = -1;
		goto EXIT;
	}
	buf = (unsigned char *)pFW->data;

	pr_info("%s: start\n", __func__);
	fw_hdr->img_sz = SMS_HTONL(buf[offset], buf[offset + 1],
		buf[offset + 2], buf[offset + 3]);
	offset += 4;
	if (fw_hdr->img_sz != pFW->size) {
		pr_err("File size not match, %d %u", (int)pFW->size,
			fw_hdr->img_sz);
		ret = -1;
		goto EXIT;
	}

	fw_hdr->checksum = SMS_HTONL(buf[offset], buf[offset + 1],
					buf[offset + 2], buf[offset + 3]);
	offset += 4;
	fw_hdr->binary_version_num = SMS_HTONL(buf[offset], buf[offset + 1],
					buf[offset + 2], buf[offset + 3]);
	if(fw_hdr->binary_version_num < 0x103) {
		pr_err("File version 0x%04x is too low", fw_hdr->binary_version_num);
		ret = -1;
		goto EXIT;
	}
	offset += 4;
	fw_hdr->drv_fw_version = SMS_HTONL(buf[offset], buf[offset + 1],
					buf[offset + 2], buf[offset + 3]);
	offset += 4;
	fw_hdr->timestamp = SMS_HTONL(buf[offset], buf[offset + 1],
					buf[offset + 2], buf[offset + 3]);
	offset += 4;
	fw_hdr->plat_type = buf[offset];
	offset += 1;
	fw_hdr->dev_family = buf[offset];
	offset += 1;
	fw_hdr->reserve = buf[offset];
	offset += 1;
	fw_hdr->ndev = buf[offset];
	offset += 1;
	if(fw_hdr->ndev != p_tas25xx->ndev) {
		pr_err("%s:%u:ndev(%u) in regbin dismatch ndev(%u) in DTS\n",
			__func__, __LINE__, fw_hdr->ndev, p_tas25xx->ndev);
		ret = -1;
		goto EXIT;
	}
	if (offset + TAS25XX_DEVICE_SUM > fw_hdr->img_sz) {
		pr_err("%s:%u:Out of Memory!\n", __func__, __LINE__);
		ret = -1;
		goto EXIT;
	}

	for (i = 0; i < TAS25XX_DEVICE_SUM; i++, offset++) {
		fw_hdr->devs[i] = buf[offset];
		pr_info("devs[%d] = %u\n", i, fw_hdr->devs[i]);
	}
	fw_hdr->nconfig = SMS_HTONL(buf[offset], buf[offset + 1],
				buf[offset + 2], buf[offset + 3]);
	offset += 4;
	pr_info("nconfig = %u\n", fw_hdr->nconfig);
	for (i = 0; i < TAS25XX_CONFIG_SUM; i++) {
		fw_hdr->config_size[i] = SMS_HTONL(buf[offset], buf[offset + 1],
					buf[offset + 2], buf[offset + 3]);
		offset += 4;
		total_config_sz += fw_hdr->config_size[i];

	}
	if (fw_hdr->img_sz - total_config_sz != (unsigned int)offset) {
		pr_err("Bin file error!\n");
		ret = -1;
		goto EXIT;
	}
	cfg_info = kcalloc(
		fw_hdr->nconfig, sizeof(struct tas25xx_config_info *),
		GFP_KERNEL);
	if (!cfg_info) {
		ret = -1;
		pr_err("%s:%u:Memory alloc failed!\n", __func__, __LINE__);
		goto EXIT;
	}
	regbin->cfg_info = cfg_info;
	regbin->ncfgs = 0;
	for (i = 0; i < (int)fw_hdr->nconfig; i++) {
		cfg_info[i] = tas25xx_add_config(pContext, &buf[offset],
				fw_hdr->config_size[i]);
		if (!cfg_info[i]) {
			ret = -1;
			pr_err("%s:%u:Memory alloc failed!\n",
				__func__, __LINE__);
			break;
		}
		offset += (int)fw_hdr->config_size[i];
		regbin->ncfgs += 1;
	}

EXIT:
	mutex_unlock(&p_tas25xx->file_lock);
	pr_info("%s: Firmware init complete\n", __func__);
	return;
}

void tas25xx_config_info_remove(void *pContext)
{
	struct tas25xx_priv *p_tas25xx = (struct tas25xx_priv *) pContext;
	struct tas25xx_regbin *regbin = &(p_tas25xx->mtRegbin);
	struct tas25xx_config_info **cfg_info = regbin->cfg_info;
	int i = 0, j = 0;

	if (cfg_info) {
		for (i = 0; i < regbin->ncfgs; i++) {
			if (cfg_info[i]) {
				for (j = 0; j < (int)cfg_info[i]->real_nblocks; j++) {
					if (cfg_info[i]->blk_data[j]->regdata)
						kfree(cfg_info[i]->blk_data[j]->regdata);
					if (cfg_info[i]->blk_data[j])
						kfree(cfg_info[i]->blk_data[j]);
				}
				if (cfg_info[i]->blk_data)
					kfree(cfg_info[i]->blk_data);
				kfree(cfg_info[i]);
			}
		}
		kfree(cfg_info);
	}
}

