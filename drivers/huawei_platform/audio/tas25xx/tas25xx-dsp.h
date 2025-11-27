#ifndef __TAS25XX_DSP_H__
#define __TAS25XX_DSP_H__

#define MAIN_ALL_DEVICES			(0x0d)
#define MAIN_DEVICE_A				(0x01)
#define MAIN_DEVICE_B				(0x08)
#define MAIN_DEVICE_C				(0x10)
#define MAIN_DEVICE_D				(0x14)
#define COEFF_DEVICE_A				(0x03)
#define COEFF_DEVICE_B				(0x0a)
#define COEFF_DEVICE_C				(0x11)
#define COEFF_DEVICE_D				(0x15)
#define PRE_DEVICE_A				(0x04)
#define PRE_DEVICE_B				(0x0b)
#define PRE_DEVICE_C				(0x12)
#define PRE_DEVICE_D				(0x16)
#define TAS25XX_CAL_BIN   ("/mnt/vendor/nvcfg/audio/ti/tas25xx_cal%02x.bin")

enum channel {
    TopLeftChn = 0x00,
    TopRightChn = 0x01,
    BottomLeftChn = 0x02,
    BottomRightChn = 0x03,
    MaxChn
};

enum tas25xx_dsp_dev_idx {
    TAS25XX_DSP_TAS_2555 = 0,
    TAS25XX_DSP_TAS_2555_STEREO,
    TAS25XX_DSP_TAS_2557_MONO,
    TAS25XX_DSP_TAS_2557_DUAL_MONO,
    TAS25XX_DSP_TAS_2559,
    TAS25XX_DSP_TAS_25XX,
    TAS25XX_DSP_TAS_25XX_DUAL_MONO = 7,
    TAS25XX_DSP_TAS_25XX_QUAD,
    TAS25XX_DSP_TAS_MAX_DEVICE
};

struct tas25xx_fw_fixed_hdr {
    unsigned int mnMagicNumber;
    unsigned int mnFWSize;
    unsigned int mnChecksum;
    unsigned int mnPPCVersion;
    unsigned int mnFWVersion;
    unsigned int mnDriverVersion;
    unsigned int mnTimeStamp;
    char mpDDCName[64];
};

struct tas25xx_dspfw_hdr {
    struct tas25xx_fw_fixed_hdr mnFixedHdr;
    unsigned int mnBinFileDocVer;
    char* mpDescription;
    unsigned short mnDeviceFamily;
    unsigned short mnDevice;
    unsigned char ndev;
};

struct TBlock {
    unsigned int mnType;
    unsigned char mbPChkSumPresent;
    unsigned char mnPChkSum;
    unsigned char mbYChkSumPresent;
    unsigned char mnYChkSum;
    unsigned int mnCommands;
	unsigned int blk_size;
	unsigned int nSublocks;
    unsigned char* mpData;
};

struct TData {
    char mpName[64];
    char* mpDescription;
    unsigned int mnBlocks;
    struct TBlock* mpBlocks;
};
struct TProgram {
	unsigned int prog_size;
    char mpName[64];
    char* mpDescription;
    unsigned char mnAppMode;
    unsigned char mnPDMI2SMode;
    unsigned char mnISnsPD;
    unsigned char mnVSnsPD;
    unsigned char mnPowerLDG;
    struct TData mData;
};

struct TConfiguration {
	unsigned int cfg_size;
    char mpName[64];
    char* mpDescription;
    unsigned char mnDevice_orientation;
    unsigned char mnDevices;
    unsigned int mProgram;
    unsigned int mnSamplingRate;
    unsigned short mnPLLSrc;
    unsigned int mnPLLSrcRate;
    unsigned int mnFsRate;
    struct TData mData;
};

struct TCalibration {
	char mpName[64];
	char *mpDescription;
	unsigned int mnProgram;
	unsigned int mnConfiguration;
	struct TData mData;
};

struct TFirmware {
    struct tas25xx_dspfw_hdr fw_hdr;
	unsigned int prog_start_offset;
    unsigned short mnPrograms;
    struct TProgram* mpPrograms;
	unsigned int cfg_start_offset;
    unsigned short mnConfigurations;
    struct TConfiguration* mpConfigurations;
	unsigned short mnCalibrations;
	struct TCalibration *mpCalibrations;
	bool bKernelFormat;
};

int tas25xx_dspfw_ready(const void *pVoid, void *pContext);
void tas25xx_dsp_remove(void *pContext);
void tas25xx_calbin_remove(void *pContext);
int tas25xx_set_calibration(void *pContext, enum channel i, int nCalibration);
int tas25xx_load_calibration(void *pTAS25XX, char *pFileName, int i);
#endif

