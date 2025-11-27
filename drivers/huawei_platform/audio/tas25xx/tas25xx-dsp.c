#include <linux/regmap.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/string.h>
#include <linux/crc8.h>
#include <linux/slab.h>
#include <linux/firmware.h>
#include <linux/uaccess.h>
#include <linux/fcntl.h>
#include <linux/fs.h>

#include "tas25xx-dsp.h"
#include "tas25xx-regbin.h"
#include "tas25xx.h"
#include "tas25xx-dsp_git.h"
#include "tas25xx-dsp_kernel.h"

extern const char *dsp_fw;

#define ERROR_PRAM_CRCCHK			(0x0000000)
#define ERROR_YRAM_CRCCHK			(0x0000001)
#define BINFILEDOCVER    			(0)
#define DRVFWVER            		(1)
#define	PPC_DRIVER_CRCCHK			(0x00000200)

#define TAS25XX_SA_COEFF_SWAP_REG	TAS25XX_REG(0, 0x35, 0x2c)
#define TAS25XX_YRAM_BOOK1			(140)
#define TAS25XX_YRAM1_PAGE			(42)
#define TAS25XX_YRAM1_START_REG		(88)

#define TAS25XX_YRAM2_START_PAGE	(43)
#define TAS25XX_YRAM2_END_PAGE		(49)
#define TAS25XX_YRAM2_START_REG		(8)
#define TAS25XX_YRAM2_END_REG		(127)

#define TAS25XX_YRAM3_PAGE			(50)
#define TAS25XX_YRAM3_START_REG		(8)
#define TAS25XX_YRAM3_END_REG		(27)

/* should not include B0_P53_R44-R47 */
#define TAS25XX_YRAM_BOOK2			(0)
#define TAS25XX_YRAM4_START_PAGE	(50)
#define TAS25XX_YRAM4_END_PAGE		(60)

#define TAS25XX_YRAM5_PAGE			(61)
#define TAS25XX_YRAM5_START_REG		(8)
#define TAS25XX_YRAM5_END_REG		(27)

struct TYCRC {
	unsigned char mnOffset;
	unsigned char mnLen;
};

const unsigned int BinFileformatVerInfo[][2] = {
    {0x100, 0x100},
    {0x110, 0x200},
    {0x200, 0x300},
    {0x210, 0x310},
    {0x230, 0x320},
    {0x300, 0x400}
};

const char* devicefamily[1] = {
    "TAS Devices" };

const char* devicelist[TAS25XX_DSP_TAS_MAX_DEVICE] = {
    "TAS2555",
    "TAS2555 Stereo",
    "TAS2557 Mono",
    "TAS2557 Dual Mono",
    "TAS2559",
    "TAS25XX",
    NULL,
    "TAS25XX Dual Mono",
    "TAS25XX Quad"
};

static inline void tas25xx_clear_Calfirmware(struct TFirmware *mpCalFirmware)
{
    int i = 0;
	unsigned int nBlock = 0;

	if(mpCalFirmware->mpCalibrations) {
		 struct TCalibration* pCalibration;
		 for (i = 0; i < mpCalFirmware->mnCalibrations; i++) {
			 pCalibration = &(mpCalFirmware->mpCalibrations[i]);
			 if (pCalibration) {
				 struct TData* pImageData = &(pCalibration->mData);
				 if (pImageData->mpBlocks) {
					 struct TBlock* pBlock;
					 for(nBlock = 0; nBlock < pImageData->mnBlocks; nBlock++){
						 pBlock = &(pImageData->mpBlocks[nBlock]);
						 if(pBlock) {
							 if(pBlock->mpData) kfree(pBlock->mpData);
						 }
					 }
					 kfree(pImageData->mpBlocks);
				 }
				 if (pCalibration->mpDescription) kfree(pCalibration->mpDescription);
			 }
		 }
		 kfree(mpCalFirmware->mpCalibrations);
	 }
	kfree(mpCalFirmware);
}

static int fw_parse_block_data(struct TFirmware* pFirmware,
    struct TBlock* pBlock, const struct firmware* pFW, int offset)
{
    unsigned char* pData = (unsigned char*)pFW->data;
    int n;

    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mnType = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
    offset += 4;

    if (pFirmware->fw_hdr.mnFixedHdr.mnDriverVersion >= PPC_DRIVER_CRCCHK) {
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
    }
    else {
        pBlock->mbPChkSumPresent = 0;
        pBlock->mbYChkSumPresent = 0;
    }
	if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pBlock->mnCommands = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
    offset += 4;

    n = pBlock->mnCommands * 4;
	if (offset + n > pFW->size) {
        pr_err("%s:%u:File Size(%lu) error offset = %d n = %d\n", __func__, __LINE__, pFW->size, offset, n);
        offset = -1;
        goto EXIT;
    }
    pBlock->mpData = kmemdup(&pData[offset], n, GFP_KERNEL);
    if (NULL == pBlock->mpData) {
        pr_err("%s:%u:mpData memory error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
	offset += n;
EXIT:
    return offset;
}

static int fw_parse_data(struct TFirmware* pFirmware,
    struct TData* pImageData, const struct firmware* pFW, int offset)
{
    const unsigned char* pData = (unsigned char*)pFW->data;
    int n = 0;
    unsigned int nBlock;

    if (offset + 64 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        n = -1;
        goto EXIT;
    }
    memcpy(pImageData->mpName, &pData[offset], 64);
    offset += 64;
    n = strlen((char *)&pData[offset]);
    n++;
    if (offset + n > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pImageData->mpDescription = kmemdup(pData, n, GFP_KERNEL);
    if (NULL == pImageData->mpDescription) {
        pr_err("%s:%u:FW memory failed!\n", __func__, __LINE__);
        goto EXIT;
    }
    offset += n;

    if (offset + 2 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pImageData->mnBlocks = SMS_HTONS(pData[offset], pData[offset+1]);
    offset += 2;

    pImageData->mpBlocks =
        (struct TBlock*)kcalloc(pImageData->mnBlocks, sizeof(struct TBlock), GFP_KERNEL);
    if(NULL == pImageData->mpBlocks) {
        pr_err("%s:%u:FW memory failed!\n", __func__, __LINE__);
        goto EXIT;
    }
    for (nBlock = 0; nBlock < pImageData->mnBlocks; nBlock++) {
        offset = fw_parse_block_data(pFirmware,
            &(pImageData->mpBlocks[nBlock]), pFW, offset);
		if(offset < 0) {
			offset = -1;
			goto EXIT;
		}
    } 
EXIT:
    return offset;
}

static int fw_parse_calibration_data(struct TFirmware *pFirmware,
	const struct firmware* pFW, int offset)
{
	unsigned char *pData = (unsigned char*)pFW->data;
	unsigned int n = 0;
	unsigned int nCalibration = 0;
	struct TCalibration *pCalibration = NULL;

	if (offset + 2 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
	pFirmware->mnCalibrations = SMS_HTONS(pData[offset], pData[offset + 1]);;
	offset += 2;

	if (pFirmware->mnCalibrations != 1) {
		pr_err("%s:%u:only support one calibraiton(%d)!\n",
			__func__, __LINE__, pFirmware->mnCalibrations);
		goto EXIT;
	}

	pFirmware->mpCalibrations =
		kcalloc(pFirmware->mnCalibrations, sizeof(struct TCalibration), GFP_KERNEL);
	if (NULL == pFirmware->mpCalibrations) {
        pr_err("%s:%u:mpCalibrations memory failed!\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
	for (nCalibration = 0; nCalibration < pFirmware->mnCalibrations;
		nCalibration++) {
		if (offset + 64 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
		pCalibration = &(pFirmware->mpCalibrations[nCalibration]);
		memcpy(pCalibration->mpName, &pData[offset], 64);
		offset += 64;

		n = strlen((char*)&pData[offset]);
		n++;
        if (offset + n > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
		pCalibration->mpDescription = kmemdup(&pData[offset], n, GFP_KERNEL);
		if(NULL == pCalibration->mpDescription) {
            pr_err("%s:%u:mpPrograms memory failed!\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
		offset += n;

		if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error, offset = %d\n", __func__, __LINE__, offset);
            offset = -1;
            goto EXIT;
        }
		pCalibration->mnProgram = pData[offset];
		offset++;

		if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error, offset = %d\n", __func__, __LINE__, offset);
            offset = -1;
            goto EXIT;
        }
		pCalibration->mnConfiguration = pData[offset];
		offset++;

		offset = fw_parse_data(pFirmware, &(pCalibration->mData), pFW, offset);
		if(offset < 0) goto EXIT;
	}
EXIT:
    return offset;
}

static int fw_parse_program_data(struct TFirmware* pFirmware, const struct firmware* pFW, int offset)
{
    struct TProgram* pProgram;
    unsigned char* buf = (unsigned char*)pFW->data;
    int nProgram = 0;

    if (offset + 2 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFirmware->mnPrograms = SMS_HTONS(buf[offset], buf[offset + 1]);
    offset += 2;

    if (pFirmware->mnPrograms == 0) {
        pr_info("%s:%u:mnPrograms is null\n", __func__, __LINE__);
        //Do not offset = -1; for calbin
        goto EXIT;
    }

    pFirmware->mpPrograms =
        (struct TProgram*)kcalloc(pFirmware->mnPrograms, sizeof(struct TProgram), GFP_KERNEL);
    if (NULL == pFirmware->mpPrograms) {
        pr_err("%s:%u:mpPrograms memory failed!\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    for (nProgram = 0; nProgram < pFirmware->mnPrograms; nProgram++) {
        int n = 0;
        pProgram = &(pFirmware->mpPrograms[nProgram]);
        if (offset + 64 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        memcpy(pProgram->mpName, &buf[offset], 64);
        offset += 64;

        n = strlen((char*)&buf[offset]);
        n++;
        if (offset + n > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mpDescription = kmemdup(&buf[offset], n, GFP_KERNEL);
        if(NULL == pProgram->mpDescription) {
            pr_err("%s:%u:mpPrograms memory failed!\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }

        offset += n;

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
        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pProgram->mnPowerLDG = buf[offset];
        offset++;

        offset = fw_parse_data(pFirmware, &(pProgram->mData), pFW, offset);
		if(offset < 0) goto EXIT;
    }
EXIT:
    return offset;
}

static int fw_parse_configuration_data(struct TFirmware* pFirmware, const struct firmware* pFW, int offset)
{
    unsigned char* pData = (unsigned char*)pFW->data;
    int n;
    unsigned int nConfiguration;
    struct TConfiguration* pConfiguration;

    if (offset + 2 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFirmware->mnConfigurations = SMS_HTONS(pData[offset],pData[offset+1]);
    offset += 2;

    if (pFirmware->mnConfigurations == 0) {
        pr_info("%s:%u:mnConfigurations is zero!\n", __func__, __LINE__);
        goto EXIT;
    }
    pFirmware->mpConfigurations =
        (struct TConfiguration*)kcalloc(pFirmware->mnConfigurations,
        	sizeof(struct TConfiguration), GFP_KERNEL);

    for (nConfiguration = 0; nConfiguration < pFirmware->mnConfigurations; nConfiguration++) {
        pConfiguration = &(pFirmware->mpConfigurations[nConfiguration]);
        if (offset + 64 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        memcpy(pConfiguration->mpName, &pData[offset], 64);
        offset += 64;

        n = strlen((char*)&pData[offset]);
        n++;
        if (offset + n > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mpDescription = kmemdup(&pData[offset], n, GFP_KERNEL);

        if (NULL == pConfiguration->mpDescription) {
            pr_err("%s:%u:FW memory failed!\n", __func__, __LINE__);
            goto EXIT;
        }
		offset += n;
        if (offset + 2 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnDevice_orientation = pData[offset];

        pConfiguration->mnDevices = pData[offset + 1];
        offset += 2;

        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mProgram = pData[offset];
        offset++;

        if (offset + 4 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnSamplingRate = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);
        offset += 4;

        if (offset + 1 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnPLLSrc = pData[offset];
        offset++;

        if (offset + 4 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnPLLSrcRate = SMS_HTONL(pData[offset], pData[offset + 1], pData[offset + 2], pData[offset + 3]);;
        offset += 4;

        if (offset + 2 > pFW->size) {
            pr_err("%s:%u:File Size error\n", __func__, __LINE__);
            offset = -1;
            goto EXIT;
        }
        pConfiguration->mnFsRate = SMS_HTONS(pData[offset], pData[offset + 1]);
        offset += 2;

        offset = fw_parse_data(pFirmware, &(pConfiguration->mData), pFW, offset);
        if (offset < 0) goto EXIT;
    }
EXIT:
    return offset;
}

static int fw_parse_header(struct TFirmware* pFirmware,
    const struct firmware* pFW, int offset)
{
	struct tas25xx_dspfw_hdr *pFw_hdr = &(pFirmware->fw_hdr);
    struct tas25xx_fw_fixed_hdr* pFw_fixed_hdr = &(pFw_hdr->mnFixedHdr);
    const unsigned char* buf = (unsigned char*)pFW->data;
    int i = 0;
    unsigned char pMagicNumber[] = { 0x35, 0x35, 0x35, 0x32 };

    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
		offset = -EINVAL;
        goto EXIT;
    }
	if (memcmp(&buf[offset], pMagicNumber, 4)) {
		pr_err("Firmware: Magic number doesn't match");
		offset = -EINVAL;
		goto EXIT;
	}
    pFw_fixed_hdr->mnMagicNumber = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFw_fixed_hdr->mnFWSize = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    if (pFw_fixed_hdr->mnFWSize != pFW->size) {
        pr_err("File size not match, %ld %d", pFW->size, pFw_fixed_hdr->mnFWSize);
        offset = -1;
        goto EXIT;
    }
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFw_fixed_hdr->mnChecksum = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFw_fixed_hdr->mnPPCVersion = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFw_fixed_hdr->mnFWVersion = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    pFw_fixed_hdr->mnDriverVersion = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 4 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    for (i = 0; i < sizeof(BinFileformatVerInfo) / sizeof(BinFileformatVerInfo[0]); i++) {
        if (BinFileformatVerInfo[i][DRVFWVER] == pFw_fixed_hdr->mnDriverVersion) {
            pFw_hdr->mnBinFileDocVer = BinFileformatVerInfo[i][BINFILEDOCVER];
            break;
        }
    }
    pFw_fixed_hdr->mnTimeStamp = SMS_HTONL(buf[offset], buf[offset + 1], buf[offset + 2], buf[offset + 3]);
    offset += 4;
    if (offset + 64 > pFW->size) {
        pr_err("%s:%u:File Size error\n", __func__, __LINE__);
        offset = -1;
        goto EXIT;
    }
    memcpy(pFw_fixed_hdr->mpDDCName, &buf[offset], 64);
    offset += 64;

 EXIT:
    return offset;
}

static const unsigned char crc8_lookup_table[CRC8_TABLE_SIZE] = {
	0x00, 0x4D, 0x9A, 0xD7, 0x79, 0x34, 0xE3, 0xAE, 0xF2, 0xBF, 0x68, 0x25, 0x8B, 0xC6, 0x11, 0x5C,
	0xA9, 0xE4, 0x33, 0x7E, 0xD0, 0x9D, 0x4A, 0x07, 0x5B, 0x16, 0xC1, 0x8C, 0x22, 0x6F, 0xB8, 0xF5,
	0x1F, 0x52, 0x85, 0xC8, 0x66, 0x2B, 0xFC, 0xB1, 0xED, 0xA0, 0x77, 0x3A, 0x94, 0xD9, 0x0E, 0x43,
	0xB6, 0xFB, 0x2C, 0x61, 0xCF, 0x82, 0x55, 0x18, 0x44, 0x09, 0xDE, 0x93, 0x3D, 0x70, 0xA7, 0xEA,
	0x3E, 0x73, 0xA4, 0xE9, 0x47, 0x0A, 0xDD, 0x90, 0xCC, 0x81, 0x56, 0x1B, 0xB5, 0xF8, 0x2F, 0x62,
	0x97, 0xDA, 0x0D, 0x40, 0xEE, 0xA3, 0x74, 0x39, 0x65, 0x28, 0xFF, 0xB2, 0x1C, 0x51, 0x86, 0xCB,
	0x21, 0x6C, 0xBB, 0xF6, 0x58, 0x15, 0xC2, 0x8F, 0xD3, 0x9E, 0x49, 0x04, 0xAA, 0xE7, 0x30, 0x7D,
	0x88, 0xC5, 0x12, 0x5F, 0xF1, 0xBC, 0x6B, 0x26, 0x7A, 0x37, 0xE0, 0xAD, 0x03, 0x4E, 0x99, 0xD4,
	0x7C, 0x31, 0xE6, 0xAB, 0x05, 0x48, 0x9F, 0xD2, 0x8E, 0xC3, 0x14, 0x59, 0xF7, 0xBA, 0x6D, 0x20,
	0xD5, 0x98, 0x4F, 0x02, 0xAC, 0xE1, 0x36, 0x7B, 0x27, 0x6A, 0xBD, 0xF0, 0x5E, 0x13, 0xC4, 0x89,
	0x63, 0x2E, 0xF9, 0xB4, 0x1A, 0x57, 0x80, 0xCD, 0x91, 0xDC, 0x0B, 0x46, 0xE8, 0xA5, 0x72, 0x3F,
	0xCA, 0x87, 0x50, 0x1D, 0xB3, 0xFE, 0x29, 0x64, 0x38, 0x75, 0xA2, 0xEF, 0x41, 0x0C, 0xDB, 0x96,
	0x42, 0x0F, 0xD8, 0x95, 0x3B, 0x76, 0xA1, 0xEC, 0xB0, 0xFD, 0x2A, 0x67, 0xC9, 0x84, 0x53, 0x1E,
	0xEB, 0xA6, 0x71, 0x3C, 0x92, 0xDF, 0x08, 0x45, 0x19, 0x54, 0x83, 0xCE, 0x60, 0x2D, 0xFA, 0xB7,
	0x5D, 0x10, 0xC7, 0x8A, 0x24, 0x69, 0xBE, 0xF3, 0xAF, 0xE2, 0x35, 0x78, 0xD6, 0x9B, 0x4C, 0x01,
	0xF4, 0xB9, 0x6E, 0x23, 0x8D, 0xC0, 0x17, 0x5A, 0x06, 0x4B, 0x9C, 0xD1, 0x7F, 0x32, 0xE5, 0xA8
};

static int isInPageYRAM(struct tas25xx_priv *pTAS25XX, struct TYCRC *pCRCData,
	unsigned char nBook, unsigned char nPage,
	unsigned char nReg, unsigned char len)
{
	int nResult = 0;

	if (nBook == TAS25XX_YRAM_BOOK1) {
		if (nPage == TAS25XX_YRAM1_PAGE) {
			if (nReg >= TAS25XX_YRAM1_START_REG) {
				pCRCData->mnOffset = nReg;
				pCRCData->mnLen = len;
				nResult = 1;
			} else if ((nReg + len) > TAS25XX_YRAM1_START_REG) {
				pCRCData->mnOffset = TAS25XX_YRAM1_START_REG;
				pCRCData->mnLen =
				len - (TAS25XX_YRAM1_START_REG - nReg);
				nResult = 1;
			} else
				nResult = 0;
		} else if (nPage == TAS25XX_YRAM3_PAGE) {
			if (nReg > TAS25XX_YRAM3_END_REG) {
				nResult = 0;
			} else if (nReg >= TAS25XX_YRAM3_START_REG) {
				if ((nReg + len) > TAS25XX_YRAM3_END_REG) {
					pCRCData->mnOffset = nReg;
					pCRCData->mnLen =
					TAS25XX_YRAM3_END_REG - nReg + 1;
					nResult = 1;
				} else {
					pCRCData->mnOffset = nReg;
					pCRCData->mnLen = len;
					nResult = 1;
				}
			} else {
				if ((nReg + (len - 1)) < TAS25XX_YRAM3_START_REG)
					nResult = 0;
				else {
					pCRCData->mnOffset =
					TAS25XX_YRAM3_START_REG;
					pCRCData->mnLen =
					len - (TAS25XX_YRAM3_START_REG - nReg);
					nResult = 1;
				}
			}
		}
	} else if (nBook == TAS25XX_YRAM_BOOK2) {
		if (nPage == TAS25XX_YRAM5_PAGE) {
			if (nReg > TAS25XX_YRAM5_END_REG) {
				nResult = 0;
			} else if (nReg >= TAS25XX_YRAM5_START_REG) {
				if ((nReg + len) > TAS25XX_YRAM5_END_REG) {
					pCRCData->mnOffset = nReg;
					pCRCData->mnLen =
					TAS25XX_YRAM5_END_REG - nReg + 1;
					nResult = 1;
				} else {
					pCRCData->mnOffset = nReg;
					pCRCData->mnLen = len;
					nResult = 1;
				}
			} else {
				if ((nReg + (len - 1)) < TAS25XX_YRAM5_START_REG)
					nResult = 0;
				else {
					pCRCData->mnOffset =
					TAS25XX_YRAM5_START_REG;
					pCRCData->mnLen =
					len - (TAS25XX_YRAM5_START_REG - nReg);
					nResult = 1;
				}
			}
		}
	} else
		nResult = 0;

	return nResult;
}

static int isInBlockYRAM(struct tas25xx_priv *pTAS25XX, struct TYCRC *pCRCData,
	unsigned char nBook, unsigned char nPage,
	unsigned char nReg, unsigned char len)
{
	int nResult = 0;

	if (nBook == TAS25XX_YRAM_BOOK1) {
		if (nPage < TAS25XX_YRAM2_START_PAGE)
			nResult = 0;
		else if (nPage <= TAS25XX_YRAM2_END_PAGE) {
			if (nReg > TAS25XX_YRAM2_END_REG)
				nResult = 0;
			else if (nReg >= TAS25XX_YRAM2_START_REG) {
				pCRCData->mnOffset = nReg;
				pCRCData->mnLen = len;
				nResult = 1;
			} else {
				if ((nReg + (len - 1)) < TAS25XX_YRAM2_START_REG)
					nResult = 0;
				else {
					pCRCData->mnOffset =
					TAS25XX_YRAM2_START_REG;
					pCRCData->mnLen =
					nReg + len - TAS25XX_YRAM2_START_REG;
					nResult = 1;
				}
			}
		} else
			nResult = 0;
	} else if (nBook == TAS25XX_YRAM_BOOK2) {
		if (nPage < TAS25XX_YRAM4_START_PAGE)
			nResult = 0;
		else if (nPage <= TAS25XX_YRAM4_END_PAGE) {
			if (nReg > TAS25XX_YRAM2_END_REG)
				nResult = 0;
			else if (nReg >= TAS25XX_YRAM2_START_REG) {
				pCRCData->mnOffset = nReg;
				pCRCData->mnLen = len;
				nResult = 1;
			} else {
				if ((nReg + (len - 1))
					< TAS25XX_YRAM2_START_REG)
					nResult = 0;
				else {
					pCRCData->mnOffset =
					TAS25XX_YRAM2_START_REG;
					pCRCData->mnLen =
					nReg + len - TAS25XX_YRAM2_START_REG;
					nResult = 1;
				}
			}
		} else
			nResult = 0;
	} else
		nResult = 0;

	return nResult;
}


static int isYRAM(struct tas25xx_priv *pTAS25XX, struct TYCRC *pCRCData,
	unsigned char nBook, unsigned char nPage,
	unsigned char nReg, unsigned char len)
{
	int nResult = 0;

	nResult = isInPageYRAM(pTAS25XX, pCRCData, nBook, nPage, nReg, len);

	if (nResult == 0)
		nResult = isInBlockYRAM(pTAS25XX, pCRCData, nBook,
				nPage, nReg, len);

	return nResult;
}

/*
 * crc8 - calculate a crc8 over the given input data.
 *
 * table: crc table used for calculation.
 * pdata: pointer to data buffer.
 * nbytes: number of bytes in data buffer.
 * crc:	previous returned crc8 value.
 */
static u8 ti_crc8(const u8 table[CRC8_TABLE_SIZE], u8 *pdata,
			size_t nbytes, u8 crc)
{
	/* loop over the buffer data */
	while (nbytes-- > 0)
		crc = table[(crc ^ *(pdata += 1)) & 0xff];

	return crc;
}

static int doSingleRegCheckSum(struct tas25xx_priv *pTAS25XX, enum channel chl,
		unsigned char nBook, unsigned char nPage,
		unsigned char nReg, unsigned char nValue)
{
	int nResult = 0;
	struct TYCRC sCRCData;
	unsigned int nData1 = 0;

	if ((nBook == TAS25XX_BOOK_ID(TAS25XX_SA_COEFF_SWAP_REG))
		&& (nPage == TAS25XX_PAGE_ID(TAS25XX_SA_COEFF_SWAP_REG))
		&& (nReg >= TAS25XX_PAGE_REG(TAS25XX_SA_COEFF_SWAP_REG))
		&& (nReg <= (TAS25XX_PAGE_REG(TAS25XX_SA_COEFF_SWAP_REG) + 4))) {
		/* DSP swap command, pass */
		nResult = 0;
		goto end;
	}

	nResult = isYRAM(pTAS25XX, &sCRCData, nBook, nPage, nReg, 1);
	if (nResult == 1) {
		nResult = pTAS25XX->read(pTAS25XX, chl,
				TAS25XX_REG(nBook, nPage, nReg), &nData1);
		if (nResult < 0)	goto end;

		if (nData1 != nValue) {
			dev_err(pTAS25XX->dev,
				"error2 (line %d),B[0x%x]P[0x%x]R[0x%x] W[0x%x], R[0x%x]\n",
				__LINE__, nBook, nPage, nReg, nValue, nData1);
			nResult = -EAGAIN;
			pTAS25XX->tasdevice[chl].mnErrCode |= ERROR_YRAM_CRCCHK;
			goto end;
		}

		if (nData1 != nValue) {
			dev_err(pTAS25XX->dev,
				"error2 (line %d),B[0x%x]P[0x%x]R[0x%x] W[0x%x], R[0x%x]\n",
				__LINE__, nBook, nPage, nReg, nValue, nData1);
			nResult = -EAGAIN;
			goto end;
		}

		nResult = ti_crc8(crc8_lookup_table, &nValue, 1, 0);
	}

end:

	return nResult;
}

static int doMultiRegCheckSum(struct tas25xx_priv *pTAS25XX, enum channel chn,
		unsigned char nBook, unsigned char nPage,
		unsigned char nReg, unsigned int len)
{
	int nResult = 0, i = 0;
	unsigned char nCRCChkSum = 0;
	unsigned char nBuf1[128] = {0};
	struct TYCRC TCRCData;

	if ((nReg + len-1) > 127) {
		nResult = -EINVAL;
		dev_err(pTAS25XX->dev, "firmware error\n");
		goto end;
	}

	if ((nBook == TAS25XX_BOOK_ID(TAS25XX_SA_COEFF_SWAP_REG))
		&& (nPage == TAS25XX_PAGE_ID(TAS25XX_SA_COEFF_SWAP_REG))
		&& (nReg == TAS25XX_PAGE_REG(TAS25XX_SA_COEFF_SWAP_REG))
		&& (len == 4)) {
		/* DSP swap command, pass */
		nResult = 0;
		goto end;
	}

	nResult = isYRAM(pTAS25XX, &TCRCData, nBook, nPage, nReg, len);
	dev_info(pTAS25XX->dev,
		"isYRAM: nBook 0x%x, nPage 0x%x, nReg 0x%x\n",
		nBook, nPage, nReg);
	dev_info(pTAS25XX->dev,
		"isYRAM: TCRCData.mnLen 0x%x, len 0x%x, nResult %d\n",
		TCRCData.mnLen, len, nResult);
	dev_info(pTAS25XX->dev, "TCRCData.mnOffset %x\n", TCRCData.mnOffset);
	if (nResult == 1) {
		if (len == 1) {
			dev_err(pTAS25XX->dev, "firmware error\n");
			nResult = -EINVAL;
			goto end;
		} else {
			nResult = pTAS25XX->bulk_read(pTAS25XX, chn,
				TAS25XX_REG(nBook, nPage, TCRCData.mnOffset),
				nBuf1, TCRCData.mnLen);
			if (nResult < 0)
				goto end;

			for (i = 0; i < TCRCData.mnLen; i++) {
				if ((nBook == TAS25XX_BOOK_ID(TAS25XX_SA_COEFF_SWAP_REG))
					&& (nPage == TAS25XX_PAGE_ID(TAS25XX_SA_COEFF_SWAP_REG))
					&& ((i + TCRCData.mnOffset)
					>= TAS25XX_PAGE_REG(TAS25XX_SA_COEFF_SWAP_REG))
					&& ((i + TCRCData.mnOffset)
					<= (TAS25XX_PAGE_REG(TAS25XX_SA_COEFF_SWAP_REG) + 4))) {
					/* DSP swap command, bypass */
					continue;
				} else
					nCRCChkSum +=
					ti_crc8(crc8_lookup_table, &nBuf1[i],
						1, 0);
			}

			nResult = nCRCChkSum;
		}
	}

end:

	return nResult;
}

static int tas25xx_load_block(struct tas25xx_priv *pTAS25XX,
				struct TBlock *pBlock)
{
	int nResult = 0;
	unsigned int nCommand = 0;
	unsigned char nBook = 0;
	unsigned char nPage = 0;
	unsigned char nOffset = 0;
	unsigned char nData = 0;
	unsigned int nLength = 0;
	unsigned int nSleep = 0;
	unsigned char nCRCChkSum = 0;
	unsigned int nValue = 0;
	int nRetry = 6;
	unsigned char *pData = pBlock->mpData;
	int chn = 0, chnend = 0;

	dev_info(pTAS25XX->dev, "TAS25XX load block: Type =  0x%02x, commands = %d\n",
		pBlock->mnType, pBlock->mnCommands);
	switch(pBlock->mnType) {
		case MAIN_ALL_DEVICES:
			chn = 0;
			chnend = pTAS25XX->ndev;
			break;
		case MAIN_DEVICE_A:
		case COEFF_DEVICE_A:
		case PRE_DEVICE_A:
			chn = 0;
			chnend = 1;
			break;
		case MAIN_DEVICE_B:
		case COEFF_DEVICE_B:
		case PRE_DEVICE_B:
			chn = 1;
			chnend = 2;
			break;
		case MAIN_DEVICE_C:
		case COEFF_DEVICE_C:
		case PRE_DEVICE_C:
			chn = 2;
			chnend = 3;
			break;
		case MAIN_DEVICE_D:
		case COEFF_DEVICE_D:
		case PRE_DEVICE_D:
			chn = 3;
			chnend = 4;
			break;
		default:
			dev_info(pTAS25XX->dev, "TAS25XX load block: Other Type = 0x%02x\n",
				pBlock->mnType);
			break;
	}
	for(; chn < chnend; chn++) {
		if(pTAS25XX->tasdevice[chn].bLoading==false)
		    continue;
start:
		if (pBlock->mbPChkSumPresent) {
			nResult = pTAS25XX->write(pTAS25XX, chn, TAS25XX_I2CChecksum, 0);
			if (nResult < 0)
				goto end;
		}

		if (pBlock->mbYChkSumPresent)
			nCRCChkSum = 0;

		nCommand = 0;

		while (nCommand < pBlock->mnCommands) {
			pData = pBlock->mpData + nCommand * 4;

			nBook = pData[0];
			nPage = pData[1];
			nOffset = pData[2];
			nData = pData[3];

			nCommand++;

			if (nOffset <= 0x7F) {
				nResult = pTAS25XX->write(pTAS25XX, chn,
					TAS25XX_REG(nBook, nPage, nOffset), nData);
				if (nResult < 0)
					goto end;
				if (pBlock->mbYChkSumPresent) {
					nResult = doSingleRegCheckSum(pTAS25XX,
						chn, nBook, nPage, nOffset, nData);
					if (nResult < 0)
						goto check;
					nCRCChkSum += (unsigned char)nResult;
				}
			} else if (nOffset == 0x81) {
				nSleep = (nBook << 8) + nPage;
				msleep(nSleep);
			} else if (nOffset == 0x85) {
				pData += 4;
				nLength = (nBook << 8) + nPage;
				nBook = pData[0];
				nPage = pData[1];
				nOffset = pData[2];
				if (nLength > 1) {
					nResult = pTAS25XX->bulk_write(pTAS25XX,
							chn, TAS25XX_REG(nBook, nPage,
							nOffset), pData + 3, nLength);
					if (nResult < 0)
						goto end;
					if (pBlock->mbYChkSumPresent) {
						nResult = doMultiRegCheckSum(pTAS25XX,
							chn, nBook, nPage, nOffset,
							nLength);
						if (nResult < 0)
							goto check;
						nCRCChkSum += (unsigned char)nResult;
					}
				} else {
					nResult = pTAS25XX->write(pTAS25XX, chn,
						TAS25XX_REG(nBook, nPage, nOffset),
						pData[3]);
					if (nResult < 0)
						goto end;
					if (pBlock->mbYChkSumPresent) {
						nResult = doSingleRegCheckSum(pTAS25XX,
						chn, nBook, nPage, nOffset, pData[3]);
						if (nResult < 0)
							goto check;
						nCRCChkSum += (unsigned char)nResult;
					}
				}

				nCommand++;

				if (nLength >= 2)
					nCommand += ((nLength - 2) / 4) + 1;
			}
		}
		if (pBlock->mbPChkSumPresent) {
			nResult = pTAS25XX->read(pTAS25XX, chn,
				TAS25XX_I2CChecksum, &nValue);
			if (nResult < 0) {
				dev_err(pTAS25XX->dev, "%s:%u;Channel %d\n", __func__, __LINE__, chn);
				goto check;;
			}
			if ((nValue&0xff) != pBlock->mnPChkSum) {
				dev_err(pTAS25XX->dev,
					"Block PChkSum Channel %d Error: FW = 0x%x, Reg = 0x%x\n",
					chn, pBlock->mnPChkSum, (nValue&0xff));
				nResult = -EAGAIN;
				pTAS25XX->tasdevice[chn].mnErrCode |= ERROR_PRAM_CRCCHK;
				goto check;
			}
			nResult = 0;
			pTAS25XX->tasdevice[chn].mnErrCode &= ~ERROR_PRAM_CRCCHK;
			dev_info(pTAS25XX->dev, "Block[0x%02x] PChkSum match\n", pBlock->mnType);
		}

		if (pBlock->mbYChkSumPresent) {
			//TBD, open it when FW ready
			dev_err(pTAS25XX->dev,
					"Block YChkSum: FW = 0x%x, YCRC = 0x%x\n",
					pBlock->mnYChkSum, nCRCChkSum);

			pTAS25XX->tasdevice[chn].mnErrCode &= ~ERROR_YRAM_CRCCHK;
			nResult = 0;
			dev_info(pTAS25XX->dev,
				"Block[0x%x] YChkSum match\n", pBlock->mnType);
		}

		check:
		if (nResult == -EAGAIN) {
			nRetry--;
			if (nRetry > 0) 
				goto start;
			else {
				//pTAS25XX->tasdevice[chn].bLoading = false;
				if((MAIN_ALL_DEVICES == pBlock->mnType) 
					|| (MAIN_DEVICE_A == pBlock->mnType)
					|| (MAIN_DEVICE_B == pBlock->mnType)
					|| (MAIN_DEVICE_C == pBlock->mnType)
					|| (MAIN_DEVICE_D == pBlock->mnType)) {
					pTAS25XX->tasdevice[chn].mnCurrentProgram = -1;
				} else {
					pTAS25XX->tasdevice[chn].mnCurrentConfiguration = -1;
				}
				nRetry = 6;
			}
		}
	}
end:
	if (nResult < 0) {
		dev_err(pTAS25XX->dev, "Block (%d) load error\n",
				pBlock->mnType);
	}
	return nResult;
}


static int tas25xx_load_data(struct tas25xx_priv *pTAS25XX, struct TData *pData)
{
	int nResult = 0;
	unsigned int nBlock = 0;
	struct TBlock *pBlock = NULL;

	for (nBlock = 0; nBlock < pData->mnBlocks; nBlock++) {
		pBlock = &(pData->mpBlocks[nBlock]);
		nResult = pTAS25XX->tas25xx_load_block(pTAS25XX, pBlock);
		if (nResult < 0)
			break;
	}

	return nResult;
}

static int tas25xx_load_calibrated_data(struct tas25xx_priv *pTAS25XX, struct TData *pData)
{
	int nResult = 0;
	unsigned int nBlock = 0;
	struct TBlock *pBlock = NULL;

	for (nBlock = 0; nBlock < pData->mnBlocks; nBlock++) {
		pBlock = &(pData->mpBlocks[nBlock]);
		nResult = tas25xx_load_block(pTAS25XX, pBlock);
		if (nResult < 0)
			break;
	}

	return nResult;
}

int tas25xx_load_calibration(void *pContext, char *pFileName, int i)
{
	int ret = 0, nSize = 0, offset = 0;
	loff_t pos = 0;
	struct file *filp = NULL;
	mm_segment_t fs;
	struct firmware FW;
	char *data = NULL;
	struct tas25xx_priv *pTAS25XX = (struct tas25xx_priv *)pContext;
	struct Ttasdevice *pTasdev = &(pTAS25XX->tasdevice[i]);
	struct TFirmware *mpCalFirmware = NULL;

	fs = get_fs();
	set_fs(KERNEL_DS);

	filp = filp_open(pFileName, O_RDONLY, 664);

	if (!IS_ERR_OR_NULL(filp)) {
		FW.size = i_size_read(file_inode(filp));
		dev_info(pTAS25XX->dev,
			"%s:%u: file = %s, file size %ld\n",
			__func__, __LINE__, pFileName, FW.size);
		data = (unsigned char *)kmalloc(FW.size, GFP_KERNEL);
		if(NULL == data) {
			dev_err(pTAS25XX->dev, "%s:%u:malloc error\n", __func__, __LINE__);
			goto EXIT;
		}
		nSize = (int)kernel_read(filp, data, FW.size, &pos);
		dev_info(pTAS25XX->dev, "read filed nSize = %d\n", nSize);
		filp_close(filp, NULL);
	} else {
		dev_err(pTAS25XX->dev,
			"%s:%u: cannot open calibration file: %s\n",
			__func__, __LINE__, pFileName);
	}

	if (!nSize) {
		dev_err(pTAS25XX->dev,
			"%s:%u: file read error: size = %d\n",
			__func__, __LINE__, nSize);
		goto EXIT;
	}

	mpCalFirmware = pTasdev->mpCalFirmware = (struct TFirmware*)kcalloc(1,
		sizeof(struct TFirmware), GFP_KERNEL);
	if (NULL == pTasdev->mpCalFirmware) {
		pr_err("%s:%u:FW memory failed!\n", __func__, __LINE__);
		ret = -1;
		goto EXIT;
	}
	FW.data = data;
	offset = fw_parse_header(mpCalFirmware, &FW, offset);
	if (offset == -1) {
		pr_err("%s:%u:EXIT!\n", __func__, __LINE__);
        goto EXIT;
    }
	offset = fw_parse_variable_header_cal(mpCalFirmware, &FW, offset);
	if (offset == -1) {
		pr_err("%s:%u:EXIT!\n", __func__, __LINE__);
        goto EXIT;
    }
	offset = fw_parse_program_data(mpCalFirmware, &FW, offset);
	if (offset == -1) {
		pr_err("%s:%u:EXIT!\n", __func__, __LINE__);
        goto EXIT;
    }
	offset = fw_parse_configuration_data(mpCalFirmware, &FW, offset);
	if (offset == -1) {
		pr_err("%s:%u:EXIT!\n", __func__, __LINE__);
        goto EXIT;
    }
	offset = fw_parse_calibration_data(mpCalFirmware, &FW, offset);
	if (offset == -1) {
		pr_err("%s:%u:EXIT!\n", __func__, __LINE__);
        goto EXIT;
    }

EXIT:
	set_fs(fs);
	if(data != NULL) {
		kfree(data);
	}
	return ret;
}

int tas25xx_dspfw_ready(const void *pVoid, void *pContext)
{
	struct tas25xx_priv* pTAS25XX = (struct tas25xx_priv*) pContext;
	const struct firmware *pFW = (const struct firmware *)pVoid;
	struct TFirmware* pFirmware = NULL;
	struct tas25xx_fw_fixed_hdr* pFw_fixed_hdr = NULL;
	int offset = 0, ret = 0;

	if (!pFW || !pFW->data) {
		pr_err("%s:%u:Failed to read firmware %s\n", __func__, __LINE__, pTAS25XX->dsp_binaryname);
		ret = -1;
		goto EXIT;
	}

	pTAS25XX->mpFirmware = (struct TFirmware*)kcalloc(1,
		sizeof(struct TFirmware), GFP_KERNEL);
	if (NULL == pTAS25XX->mpFirmware) {
		pr_err("%s:%u:FW memory failed!\n", __func__, __LINE__);
		ret = -1;
		goto EXIT;
	}
	pFirmware = pTAS25XX->mpFirmware;

	offset = fw_parse_header(pFirmware, pFW, offset);

    if (offset == -1) {
        goto EXIT;
    }
    pFw_fixed_hdr = &(pFirmware->fw_hdr.mnFixedHdr);
    switch (pFw_fixed_hdr->mnDriverVersion) {
        case 0x301:
        case 0x302:
        case 0x502:
            pTAS25XX->fw_parse_variable_header = fw_parse_variable_header_kernel;
            pTAS25XX->fw_parse_program_data = fw_parse_program_data_kernel;
            pTAS25XX->fw_parse_configuration_data = fw_parse_configuration_data_kernel;
            pTAS25XX->tas25xx_load_block = tas25xx_load_block_kernel;
            pFirmware->bKernelFormat = true;
	    pr_info("%s:%u:Kernel bin file!\n", __func__, __LINE__);
            break;
        case 0x202:
        case 0x400:
            pTAS25XX->fw_parse_variable_header = fw_parse_variable_header_git;
            pTAS25XX->fw_parse_program_data = fw_parse_program_data;
            pTAS25XX->fw_parse_configuration_data = fw_parse_configuration_data;
            pTAS25XX->tas25xx_load_block = tas25xx_load_block;
            pFirmware->bKernelFormat = false;
	    pr_info("%s:%u:Git bin file!\n", __func__, __LINE__);
            break;
        default:
            pr_err("%s:%u:DriverVersion must be 0x230 or above 0x230:0x%02x\n",
                __func__, __LINE__, pFw_fixed_hdr->mnDriverVersion);
            ret = -1;
            break;
    }
    offset = pTAS25XX->fw_parse_variable_header(pTAS25XX, pFW, offset);
    if (offset == -1) {
        goto EXIT;
    }

	offset = pTAS25XX->fw_parse_program_data(pFirmware, pFW, offset);
	if (offset < 0) {
		ret = -1;
		goto EXIT;
	}
	offset = pTAS25XX->fw_parse_configuration_data(pFirmware, pFW, offset);
	if (offset < 0) {
		ret = -1;
	}
EXIT:
	return ret;
}

void tas25xx_calbin_remove(void *pContext)
{
	struct tas25xx_priv *pTAS25XX = (struct tas25xx_priv *) pContext;
	struct Ttasdevice *pTasdev = NULL;
	int i = 0;

	if (pTAS25XX) {
		for(i = 0; i < pTAS25XX->ndev; i++) {
			pTasdev = &(pTAS25XX->tasdevice[i]);
			if(pTasdev->mpCalFirmware) {
				tas25xx_clear_Calfirmware(pTasdev->mpCalFirmware);
				pTasdev->mpCalFirmware = NULL;
			}
		}
	}
}

void tas25xx_dsp_remove(void *pContext)
{
	struct tas25xx_priv *pTAS25XX = (struct tas25xx_priv *) pContext;
	int i = 0;

	if (pTAS25XX) {
		 if (pTAS25XX->mpFirmware) {
			 struct TFirmware* pFirmware = pTAS25XX->mpFirmware;
			 if (pFirmware->mpPrograms) {
				 struct TProgram* pProgram;
				 for (i = 0; i < pFirmware->mnPrograms; i++) {
					 pProgram = &(pFirmware->mpPrograms[i]);
					 if (pProgram) {
						 struct TData* pImageData = &(pProgram->mData);
						 if (pImageData->mpBlocks) {
							 struct TBlock* pBlock;
							 unsigned int nBlock;
							 for(nBlock = 0; nBlock < pImageData->mnBlocks; nBlock++){
								 pBlock = &(pImageData->mpBlocks[nBlock]);
								 if(pBlock) {
									 if(pBlock->mpData) kfree(pBlock->mpData);
								 }
							 }
							 kfree(pImageData->mpBlocks);
						 }
						 if (pProgram->mpDescription) kfree(pProgram->mpDescription);
					 }
				 }
				 kfree(pFirmware->mpPrograms);
			 }

			 if (pFirmware->mpConfigurations) {
				 struct TConfiguration* pConfig;
				 for (i = 0; i < pFirmware->mnConfigurations; i++) {
					 pConfig = &(pFirmware->mpConfigurations[i]);
					 if (pConfig) {
						 struct TData* pImageData = &(pConfig->mData);
						 if (pImageData->mpBlocks) {
							 struct TBlock* pBlock;
							 unsigned int nBlock;
							 for(nBlock = 0; nBlock < pImageData->mnBlocks; nBlock++){
								 pBlock = &(pImageData->mpBlocks[nBlock]);
								 if(pBlock) {
									 if(pBlock->mpData) kfree(pBlock->mpData);
								 }
							 }
							 kfree(pImageData->mpBlocks);
						 }
						 if (pConfig->mpDescription) kfree(pConfig->mpDescription);
					 }
				 }
				 kfree(pFirmware->mpConfigurations);
			 }
			 if (pFirmware->fw_hdr.mpDescription) kfree(pFirmware->fw_hdr.mpDescription);
			 kfree(pFirmware);
			 pTAS25XX->mpFirmware = NULL;
		 }
	 }
}

void tas25xx_select_tuningprm_cfg(void* pContext, int prm_no, int cfg_no, int regbin_conf_no)
{
    struct tas25xx_priv* pTAS25XX = (struct tas25xx_priv*) pContext;
    struct tas25xx_regbin *regbin = &(pTAS25XX->mtRegbin);
    struct tas25xx_config_info **cfg_info = regbin->cfg_info;
    struct TFirmware* pFirmware = pTAS25XX->mpFirmware;
    struct TConfiguration* pConfigurations = NULL;
    struct TProgram* pProgram = NULL;
    int i = 0, status = 0, nResult = 0;

    if (pFirmware == NULL) {
        pr_err("%s:%u firmware is NULL\n", __func__, __LINE__);
        return;
    }

    if (cfg_no >= pFirmware->mnConfigurations) {
        pr_err("%s:%u:cfg(%d) is not in range of Programs %u\n",
            __func__, __LINE__, cfg_no, pFirmware->mnConfigurations);
        goto EXIT;
    }

    if (prm_no >= pFirmware->mnPrograms || prm_no == 1) {
        pr_err("%s:%u:prm(%d) is not in range of Programs %u\n",
            __func__, __LINE__, prm_no, pFirmware->mnPrograms);
        goto EXIT;
    }

	if (regbin_conf_no > regbin->ncfgs || regbin_conf_no < 0 || NULL == cfg_info) {
		pr_err("conf_no should be in range from 0 to %u\n",
			regbin->ncfgs - 1);
		goto EXIT;
	}
	pConfigurations = &(pFirmware->mpConfigurations[cfg_no]);
	for(i = 0; i < pTAS25XX->ndev; i++) {
		if(cfg_info[regbin_conf_no]->active_dev & (1 << i)) {
			nResult = pTAS25XX->update_bits(pTAS25XX, i,
				TAS25XX_REG_MISC_DSP, TAS25XX_REG_MISC_DSP_ROM_MODE_MASK,
				TAS25XX_REG_MISC_DSP_ROM_MODE_RAM_MODE);
			if (nResult < 0) {
				pr_err("%s:%u: chn %d enable dsp fail, %d\n",
					__func__, __LINE__, i, nResult);
				pTAS25XX->tasdevice[i].bLoading = false;
				pTAS25XX->tasdevice[i].bLoaderr = true;
				continue;
			}
			if(pTAS25XX->tasdevice[i].mnCurrentProgram != prm_no) {
				pTAS25XX->tasdevice[i].mnCurrentConfiguration = -1;
				pTAS25XX->tasdevice[i].bLoading = true;
				status = 1;
			}			
		} else {
			pTAS25XX->tasdevice[i].bLoading = false;
		}
		pTAS25XX->tasdevice[i].bLoaderr = false;
	}
	//struct TBlock* pBlocks;
	if (status) {
		pProgram = &(pFirmware->mpPrograms[prm_no]);
		tas25xx_load_data(pTAS25XX, &(pProgram->mData));
		for(i = 0; i < pTAS25XX->ndev; i++) {
			struct TFirmware *pCalFirmware = pTAS25XX->tasdevice[i].mpCalFirmware;
			if(pCalFirmware) {
				struct TCalibration *pCalibration = pCalFirmware->mpCalibrations;
				if(pCalibration)
					tas25xx_load_data(pTAS25XX, &(pCalibration->mData));
			}
			if(pTAS25XX->tasdevice[i].bLoaderr == true) {
				continue;
			} else if(pTAS25XX->tasdevice[i].bLoaderr == false
				&& pTAS25XX->tasdevice[i].bLoading == true) {
				pTAS25XX->tasdevice[i].mnCurrentProgram = prm_no;
			}
		}
		for(i = 0; i < pTAS25XX->ndev; i++) {
			if(pTAS25XX->tasdevice[i].bLoaderr == true) {
				status |= 1 << (i<<2);
			}
		}
		pr_info("%s:%u: DSP mode: load status is %08x\n",
			__func__, __LINE__, status);
	}
	status = 0;
	for(i = 0; i < pTAS25XX->ndev; i++) {
		if(pTAS25XX->tasdevice[i].mnCurrentConfiguration != cfg_no
			&& (cfg_info[regbin_conf_no]->active_dev & (1 << i))) {
			status = 1;
			pTAS25XX->tasdevice[i].bLoading = true;
		} else {
		       	pTAS25XX->tasdevice[i].bLoading = false;
		}
		pTAS25XX->tasdevice[i].bLoaderr = false;
	}
    //struct TBlock* pBlocks;

	if (status) {
		tas25xx_load_data(pTAS25XX, &(pConfigurations->mData));
		for(i = 0; i < pTAS25XX->ndev; i++) {
			if(pTAS25XX->tasdevice[i].bLoaderr == true) {
				continue;
			} else if(pTAS25XX->tasdevice[i].bLoaderr == false
				&& pTAS25XX->tasdevice[i].bLoading == true) {
				pTAS25XX->tasdevice[i].mnCurrentConfiguration = cfg_no;
			}
		}
	}
EXIT:
    return;
}

void tas25xx_select_bypassprm(void* pContext, int regbin_conf_no)
{
	struct tas25xx_priv* pTAS25XX = (struct tas25xx_priv*) pContext;
	struct tas25xx_regbin *regbin = &(pTAS25XX->mtRegbin);
	struct tas25xx_config_info **cfg_info = regbin->cfg_info;
	int i = 0, status = 0, nResult = 0;

	if (regbin_conf_no > regbin->ncfgs || regbin_conf_no < 0 || NULL == cfg_info) {
		pr_err("conf_no should be in range from 0 to %u\n",
			regbin->ncfgs - 1);
		goto EXIT;
	} else {
		pr_info("%s:%u:regbin_profile_conf_id = %d\n", __func__, __LINE__,
			regbin_conf_no);
	}

	pr_info("%s:%u:regbin_profile_conf_id = %d\n", __func__, __LINE__,
			cfg_info[regbin_conf_no]->active_dev);

	for(i = 0; i < pTAS25XX->ndev; i++) {
		if(cfg_info[regbin_conf_no]->active_dev & (1 << i)) {
			nResult = pTAS25XX->update_bits(pTAS25XX, i,
				TAS25XX_REG_MISC_DSP, TAS25XX_REG_MISC_DSP_ROM_MODE_MASK,
				TAS25XX_REG_MISC_DSP_ROM_MODE_ROM_MODE);
			if (nResult < 0) {
				pr_err("%s:%u: chn %d set bypass fail, %d\n",
					__func__, __LINE__, i, nResult);
				status |= 1 << (i<<2);
				continue;
			} 
		} 
	}

	pr_info("%s:%u: Bypass mode: load status is %08x\n",
		__func__, __LINE__, status);
EXIT:
	return;
}

int tas25xx_set_calibration(void *pContext,
				enum channel i, int nCalibration)
{
	struct tas25xx_priv* pTAS25XX = (struct tas25xx_priv*) pContext;
	int nResult = 0;
	struct Ttasdevice *pTasdev = &(pTAS25XX->tasdevice[i]);
	struct TFirmware *pCalFirmware = pTasdev->mpCalFirmware;
	char pHint[256];

	dev_info(pTAS25XX->dev, "%s start \n", __func__);
	if ((!pTAS25XX->mpFirmware->mpPrograms)
		|| (!pTAS25XX->mpFirmware->mpConfigurations)) {
		dev_err(pTAS25XX->dev, "%s, Firmware not loaded\n\r", __func__);
		nResult = 0;
		goto EXIT;
	}
	if(nCalibration == 0xFF) {
		if(pCalFirmware) {
			tas25xx_clear_Calfirmware(pCalFirmware);
			pCalFirmware = NULL;
		}

		scnprintf(pHint, 256, TAS25XX_CAL_BIN, pTAS25XX->tasdevice[i].mnI2CAddr);
		nResult = tas25xx_load_calibration(pTAS25XX,pHint,i);
		if(nResult!=0) {
			dev_err(pTAS25XX->dev, "%s:%u: load %s error, no-side effect for playback\n",
				__func__, __LINE__, pHint);
			nResult = 0;
		}
	}
	pTasdev->bLoading = true;
	pTasdev->bLoaderr = false;

	if(pCalFirmware) {
		struct TCalibration *pCalibration = pCalFirmware->mpCalibrations;
		if(pCalibration)
			tas25xx_load_calibrated_data(pTAS25XX, &(pCalibration->mData));
	} else {
		dev_err(pTAS25XX->dev, "%s:%u: No calibrated data for device %d\n", __func__, __LINE__, i);
	}
EXIT:
	return nResult;
}
