#include <linux/firmware.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>

#include "tas25xx-regbin.h"
#include "tas25xx-dsp.h"
#include "tas25xx.h"

#define TAS25XX_MAXPROGRAM_NUM_KERNEL			(5)
#define TAS25XX_MAXCONFIG_NUM_KERNEL_MULTIPLE_AMPS	(64)
#define TAS25XX_MAXCONFIG_NUM_KERNEL            	(10)
#define MAIN_ALL_DEVICES_348				(0x01)
#define MAIN_DEVICE_A_348				(0x02)
#define MAIN_DEVICE_B_348				(0x03)
#define MAIN_DEVICE_C_348				(0x04)
#define MAIN_DEVICE_D_348				(0x05)
#define COEFF_DEVICE_A_348				(0x12)
#define COEFF_DEVICE_B_348				(0x13)
#define COEFF_DEVICE_C_348				(0x14)
#define COEFF_DEVICE_D_348				(0x15)
#define PRE_DEVICE_A_348				(0x22)
#define PRE_DEVICE_B_348				(0x23)
#define PRE_DEVICE_C_348				(0x24)
#define PRE_DEVICE_D_348				(0x25)

extern const char deviceNumber[TAS25XX_DSP_TAS_MAX_DEVICE];

static int fw_parse_block_data_kernel(struct TFirmware* pFirmware,
    struct TBlock* pBlock, const struct firmware* pFW, int offset)
{
    const unsigned char* pData = pFW->data;

    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mnType = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
    offset += 4;

    if (offset + 1 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mbPChkSumPresent = pData[offset];
    offset++;

    if (offset + 1 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mnPChkSum = pData[offset];
    offset++;

    if (offset + 1 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mbYChkSumPresent = pData[offset];
    offset++;

    if (offset + 1 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mnYChkSum = pData[offset];
    offset++;

    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->blk_size = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
    offset += 4;

    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->nSublocks = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
    offset += 4;

    pBlock->mpData = (unsigned char*)kzalloc(pBlock->blk_size, GFP_KERNEL);
    if (NULL == pBlock->mpData) {
        pr_err("%s:%u:mpData memory error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    memcpy(pBlock->mpData, &pData[offset], pBlock->blk_size);
    offset += pBlock->blk_size;
EXIT:
    return offset;
}

static int fw_parse_data_kernel(struct TFirmware* pFirmware,
    struct TData* pImageData, const struct firmware* pFW, int offset)
{
    const unsigned char* pData = pFW->data;
    unsigned int nBlock;

    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pImageData->mnBlocks = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
    offset += 4;

    pImageData->mpBlocks =
        (struct TBlock*)kcalloc(pImageData->mnBlocks, sizeof(struct TBlock), GFP_KERNEL);
    if (NULL == pImageData->mpBlocks) {
        pr_err("%s:%u:FW memory failed!\n", __func__, __LINE__);
        goto EXIT;
    }

    for (nBlock = 0; nBlock < pImageData->mnBlocks; nBlock++) {
        offset = fw_parse_block_data_kernel(pFirmware,
            &(pImageData->mpBlocks[nBlock]), pFW, offset);
        if (offset < 0) {
            offset = -1;
            goto EXIT;
        }
    }
EXIT:
    return offset;
}

int fw_parse_program_data_kernel(struct TFirmware* pFirmware, const struct firmware* pFW, int offset)
{
    struct TProgram* pProgram;
    const unsigned char* buf = pFW->data;
    unsigned int  nProgram = 0;

    for (nProgram = 0; nProgram < pFirmware->mnPrograms; nProgram++) {
        pProgram = &(pFirmware->mpPrograms[nProgram]);
        if (offset + 64 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        memcpy(pProgram->mpName, &buf[offset], 64);
        offset += 64;

        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mnAppMode = buf[offset];
        offset++;

        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mnPDMI2SMode = buf[offset];
        offset++;
        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mnISnsPD = buf[offset];
        offset++;
        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mnVSnsPD = buf[offset];
        offset++;
        offset += 3; //skip 3-byte reserved
        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mnPowerLDG = buf[offset];
        offset++;

        offset = fw_parse_data_kernel(pFirmware, &(pProgram->mData), pFW, offset);
        if (offset < 0) goto EXIT;
    }
EXIT:
    return offset;
}

int fw_parse_configuration_data_kernel(struct TFirmware* pFirmware, const struct firmware* pFW, int offset)
{
    const unsigned char* pData = pFW->data;

    unsigned int nConfiguration;
    struct TConfiguration* pConfiguration;

    for (nConfiguration = 0; nConfiguration < pFirmware->mnConfigurations; nConfiguration++) {
        pConfiguration = &(pFirmware->mpConfigurations[nConfiguration]);
        if (offset + 64 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        memcpy(pConfiguration->mpName, &pData[offset], 64);
        offset += 64;

        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnDevice_orientation = pData[offset];
        offset++;
        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnDevices = pData[offset + 1];
        offset += 1;

        if (offset + 2 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mProgram = SMS_HTONS(pData[offset], pData[offset + 1]);
        offset += 2;

        if (offset + 4 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnSamplingRate = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
        offset += 4;

        if (offset + 2 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnPLLSrc = SMS_HTONS(pData[offset], pData[offset + 1]);
        offset += 2;

        if (offset + 2 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnFsRate = SMS_HTONS(pData[offset], pData[offset + 1]);
        offset += 2;
        if (offset + 4 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnPLLSrcRate = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
        offset += 4;
        offset = fw_parse_data_kernel(pFirmware, &(pConfiguration->mData), pFW, offset);
        if (offset < 0) goto EXIT;
    }
EXIT:
    return offset;
}

int fw_parse_variable_header_kernel(struct tas25xx_priv* pTAS25XX,
	const struct firmware* pFW, int offset)
{
	struct TFirmware* pFirmware = pTAS25XX->mpFirmware;
	struct tas25xx_dspfw_hdr *pFw_hdr = &(pFirmware->fw_hdr);
	const unsigned char* buf = pFW->data;
	struct TProgram* pProgram;
	struct TConfiguration* pConfiguration;
	unsigned int  nProgram = 0, nConfiguration = 0;
	unsigned short maxConf = TAS25XX_MAXCONFIG_NUM_KERNEL;

	if (offset + 2 > pFW->size) {
		pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}
	pFw_hdr->mnDeviceFamily = SMS_HTONS(buf[offset], buf[offset + 1]);
	if (pFw_hdr->mnDeviceFamily != 0) {
		pr_err("ERROR:%s:%u:not TAS device\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}
	offset += 2;
	if (offset + 2 > pFW->size) {
		pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}
	pFw_hdr->mnDevice = SMS_HTONS(buf[offset], buf[offset + 1]);
	if (pFw_hdr->mnDevice >= TAS25XX_DSP_TAS_MAX_DEVICE || pFw_hdr->mnDevice == 6) {
		pr_err("ERROR:%s:%u:not support device %d\n", __func__, __LINE__, pFw_hdr->mnDevice);
		offset = -1;
		goto EXIT;
	}
	offset += 2;
	pFw_hdr->ndev = deviceNumber[pFw_hdr->mnDevice];

	if(pFw_hdr->ndev != pTAS25XX->ndev) {
		pr_err("%s:%u:ndev(%u) in dspbin dismatch ndev(%u) in DTS\n",
			__func__, __LINE__, pFw_hdr->ndev, pTAS25XX->ndev);
		offset = -1;
		goto EXIT;
	}

	if (offset + 4 > pFW->size) {
		pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}
	pFirmware->mnPrograms = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
	offset += 4;

	if (pFirmware->mnPrograms == 0 || pFirmware->mnPrograms > TAS25XX_MAXPROGRAM_NUM_KERNEL) {
		pr_err("%s:%u:mnPrograms is invalid\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}

	if (offset + 4 * TAS25XX_MAXPROGRAM_NUM_KERNEL > pFW->size) {
		pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}

	pFirmware->mpPrograms =
		(struct TProgram*)kcalloc(pFirmware->mnPrograms,
		sizeof(struct TProgram), GFP_KERNEL);
	if (NULL == pFirmware->mpPrograms) {
		pr_err("%s:%u:mpPrograms memory failed!\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}

	for (nProgram = 0; nProgram < pFirmware->mnPrograms; nProgram++) {
		pProgram = &(pFirmware->mpPrograms[nProgram]);
		pProgram->prog_size = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
		pFirmware->cfg_start_offset += pProgram->prog_size;
		offset += 4;
	}
	offset += (4 * (5 - nProgram));

	if (offset + 4 > pFW->size) {
		pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}
	pFirmware->mnConfigurations = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
	offset += 4;
	maxConf = (pFw_hdr->ndev >= 4) ? TAS25XX_MAXCONFIG_NUM_KERNEL_MULTIPLE_AMPS : TAS25XX_MAXCONFIG_NUM_KERNEL;
	if (pFirmware->mnConfigurations == 0 || pFirmware->mnConfigurations > maxConf) {
		pr_err("%s:%u:mnConfigurations is invalid\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}

	if (offset + 4 * maxConf > pFW->size) {
		pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}

	pFirmware->mpConfigurations =
		(struct TConfiguration*)kcalloc(pFirmware->mnConfigurations,
		sizeof(struct TConfiguration), GFP_KERNEL);
	if (NULL == pFirmware->mpConfigurations) {
		pr_err("%s:%u:mpPrograms memory failed!\n", __func__, __LINE__);
		offset = -1;
		goto EXIT;
	}

	for (nConfiguration = 0; nConfiguration < pFirmware->mnPrograms; nConfiguration++) {
		pConfiguration = &(pFirmware->mpConfigurations[nConfiguration]);
		pConfiguration->cfg_size = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
		offset += 4;
	}

	offset += (4 * (maxConf - nConfiguration));
	pFirmware->prog_start_offset = offset;
	pFirmware->cfg_start_offset += offset;
EXIT:
	return offset;
}

int tas25xx_load_block_kernel(struct tas25xx_priv* pTAS25XX, struct TBlock* pBlock)
{
	int nResult = 0;

	unsigned char* pData = pBlock->mpData;
	unsigned int i = 0, length = 0;
	const unsigned int blk_size = pBlock->blk_size;
	unsigned char dev_idx = 0;
	struct tas25xx_dspfw_hdr* pFw_hdr = &(pTAS25XX->mpFirmware->fw_hdr);
    struct tas25xx_fw_fixed_hdr* pFw_fixed_hdr = &(pFw_hdr->mnFixedHdr);

	if(pFw_fixed_hdr->mnPPCVersion >= 0x34800){
		switch(pBlock->mnType) {
			case MAIN_ALL_DEVICES_348:
				dev_idx = 0|0x80;
				break;
			case MAIN_DEVICE_A_348:
				dev_idx = 1|0x80;
				break;
			case COEFF_DEVICE_A_348:
			case PRE_DEVICE_A_348:
				dev_idx = 1|0xC0;
				break;
			case MAIN_DEVICE_B_348:
				dev_idx = 2|0x80;
				break;
			case COEFF_DEVICE_B_348:
			case PRE_DEVICE_B_348:
				dev_idx = 2|0xC0;
				break;
			case MAIN_DEVICE_C_348:
				dev_idx = 3|0x80;
				break;
			case COEFF_DEVICE_C_348:
			case PRE_DEVICE_C_348:
				dev_idx = 3|0xC0;
				break;
			case MAIN_DEVICE_D_348:
				dev_idx = 4|0x80;
				break;
			case COEFF_DEVICE_D_348:
			case PRE_DEVICE_D_348:
				dev_idx = 4|0xC0;
				break;
			default:
				dev_info(pTAS25XX->dev, "%s:%u:TAS25XX load block: Other Type = 0x%02x\n",
					__func__, __LINE__, pBlock->mnType);
				break;
		}
	} else {
		switch(pBlock->mnType) {
			case MAIN_ALL_DEVICES:
				dev_idx = 0|0x80;
				break;
			case MAIN_DEVICE_A:
				dev_idx = 1|0x80;
				break;
			case COEFF_DEVICE_A:
			case PRE_DEVICE_A:
				dev_idx = 1|0xC0;
				break;
			case MAIN_DEVICE_B:
				dev_idx = 2|0x80;
				break;
			case COEFF_DEVICE_B:
			case PRE_DEVICE_B:
				dev_idx = 2|0xC0;
				break;
			case MAIN_DEVICE_C:
				dev_idx = 3|0x80;
				break;
			case COEFF_DEVICE_C:
			case PRE_DEVICE_C:
				dev_idx = 3|0xC0;
				break;
			case MAIN_DEVICE_D:
				dev_idx = 4|0x80;
				break;
			case COEFF_DEVICE_D:
			case PRE_DEVICE_D:
				dev_idx = 4|0xC0;
				break;
			default:
				dev_info(pTAS25XX->dev, "%s:%u:TAS25XX load block: Other Type = 0x%02x\n",
					__func__, __LINE__, pBlock->mnType);
				break;
		}
	}

	for (i = 0; i < pBlock->nSublocks; i++) {
		int rc = tas25xx_process_block(pTAS25XX, pData + length,
			dev_idx, blk_size - length);
		if(rc < 0) {
			dev_err(pTAS25XX->dev, "%s:%u:ERROR:%u %u sublock write error\n",
				__func__, __LINE__, length, blk_size);
			break;
		}
		length += (unsigned int)rc;
		if (blk_size < length) {
			dev_err(pTAS25XX->dev, "%s:%u:ERROR:%u %u out of memory\n",
				__func__, __LINE__, length, blk_size);
			break;
		}
	}

	return nResult;
}
