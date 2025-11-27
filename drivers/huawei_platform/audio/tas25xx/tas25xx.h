#ifndef __TAS25XX_H__
#define __TAS25XX_H__

#define TAS25XX_I2C_RETRY_COUNT	(20)
#define ERROR_I2C_SUSPEND		(-1)
#define ERROR_I2C_FAILED		(-2)

#define	TIAUDIO_CMD_REG_WITE	(1)
#define	TIAUDIO_CMD_REG_READ	(2)

/* Book Control Register (available in page0 of each book) */
#define TAS25XX_BOOKCTL_PAGE	(0)
#define TAS25XX_BOOKCTL_REG     (127)
#define TAS25XX_BOOK_ID(reg)			(reg / (256 * 128))
#define TAS25XX_PAGE_ID(reg)			((reg % (256 * 128)) / 128)
#define TAS25XX_PAGE_REG(reg)			((reg % (256 * 128)) % 128)
#define TAS25XX_REG(book, page, reg)  (((book * 256 * 128) + \
					(page * 128)) + reg)

    /* Software Reset */
#define TAS25XX_REG_SWRESET  TAS25XX_REG(0x0, 0X0, 0x01)
#define TAS25XX_REG_SWRESET_RESET  (0x1 << 0)

	/* Power Control */
#define TAS25XX_REG_POWERCONTROL  TAS25XX_REG(0x0, 0x0, 0x02)
#define TAS25XX_REG_POWERCONTROL_PWRON  (0)

    /* Revision and PG ID */
#define TAS25XX_REG_REV_PGID  TAS25XX_REG(0x0, 0x0, 0x7D)

#define TAS25XX_REG_INT_STATUS  TAS25XX_REG(0x0, 0X0, 0x78)
#define TAS25XX_REG_INT_STATUS_DAC_CLASSD_ISNS_VSNS_STATUS_MASK		(0xF)
#define TAS25XX_REG_INT_STATUS_DAC_CLASSD_ISNS_VSNS_STATUS_POWERUP	(0xF)

    /* I2C Checksum */
#define TAS25XX_I2CChecksum  TAS25XX_REG(0x0, 0x0, 0x7E)

#define TAS25XX_REG_MISC_DSP  TAS25XX_REG(0x0, 0X1, 0x02)
#define TAS25XX_REG_MISC_DSP_ROM_MODE_MASK  			(0xf << 1)
/* DSP MODE */
#define TAS25XX_REG_MISC_DSP_ROM_MODE_RAM_MODE 			(0x0 << 1)
/* BYPASS */
#define TAS25XX_REG_MISC_DSP_ROM_MODE_ROM_MODE 			(0x1 << 1)

#define TAS25XX_DEVICEID  TAS25XX_REG(0x0, 0xFD, 0x7C)

#define TAS25XX_CMD_SING_W	(0x1)
#define TAS25XX_CMD_BURST	(0x2)
#define TAS25XX_CMD_DELAY	(0x3)

struct smartpa_params {
        int mProg;
        int config;
        int regscene;
};

struct smartpa_info {
	unsigned char spkvendorid;
	unsigned char ndev;
	unsigned char i2c_list[MaxChn];
};

enum syscmds {
    RegSettingCmd = 0,
    RegDumpCmd    = 1,
    RegCfgListCmd = 2,
    CalBinListCmd = 3,
    MaxCmd
};

#define TILOAD_IOC_MAGIC   						(0xE0)
#define TILOAD_IOMAGICNUM_GET		_IOR(TILOAD_IOC_MAGIC, 1, int)
#define TILOAD_IOMAGICNUM_SET		_IOW(TILOAD_IOC_MAGIC, 2, int)
#define TILOAD_BPR_READ			_IOR(TILOAD_IOC_MAGIC, 3, struct BPR)
#define TILOAD_BPR_WRITE		_IOW(TILOAD_IOC_MAGIC, 4, struct BPR)
#define TILOAD_IOCTL_SET_CHL		_IOW(TILOAD_IOC_MAGIC, 5, int)
#define TILOAD_IOCTL_SET_CALIBRATION	_IOW(TILOAD_IOC_MAGIC, 7, int)
#define TILOAD_IOC_MAGIC_PA_DEINIT         _IOWR(TILOAD_IOC_MAGIC, 13,	\
							void *)
#define TILOAD_IOC_MAGIC_PA_INIT			         _IOWR(TILOAD_IOC_MAGIC, 14,	\
								struct smartpa_info)
#define TILOAD_IOC_MAGIC_SET_DEFAULT_CALIB_PRI          _IOWR(TILOAD_IOC_MAGIC, 15,	\
										void *)
#define TILOAD_IOC_MAGIC_POWERON          _IOWR(TILOAD_IOC_MAGIC, 16, struct smartpa_params)
#define TILOAD_IOC_MAGIC_POWER_OFF	 _IOWR(TILOAD_IOC_MAGIC, 23, struct smartpa_params)
#define TILOAD_IOC_REGS_DUMP             _IO(TILOAD_IOC_MAGIC, 24) /* dump regs */

#ifdef CONFIG_COMPAT
#define TILOAD_COMPAT_IOMAGICNUM_GET	_IOR(TILOAD_IOC_MAGIC, 1, compat_int_t)
#define TILOAD_COMPAT_IOMAGICNUM_SET	_IOW(TILOAD_IOC_MAGIC, 2, compat_int_t)
#define TILOAD_COMPAT_BPR_READ		_IOR(TILOAD_IOC_MAGIC, 3, struct BPR)
#define TILOAD_COMPAT_BPR_WRITE		_IOW(TILOAD_IOC_MAGIC, 4, struct BPR)
#define TILOAD_COMPAT_IOCTL_SET_CHL	_IOW(TILOAD_IOC_MAGIC, 5, compat_int_t)
#define TILOAD_COMPAT_IOCTL_SET_CONFIG	_IOW(TILOAD_IOC_MAGIC, 6, compat_int_t)
#define TILOAD_COMPAT_IOCTL_SET_CALIBRATION	_IOW(TILOAD_IOC_MAGIC, 7, compat_int_t)
#define TILOAD_IOC_MAGIC_PA_DEINIT_COMPAT          _IOWR(TILOAD_IOC_MAGIC, 13,	\
							compat_uptr_t)
#define TILOAD_IOC_MAGIC_PA_INIT_COMPAT         _IOWR(TILOAD_IOC_MAGIC, 14,	struct smartpa_info)
#define TILOAD_IOC_MAGIC_SET_DEFAULT_CALIB_PRI_COMPAT          _IOWR(TILOAD_IOC_MAGIC, 15,	\
									compat_uptr_t)
#define TILOAD_IOC_MAGIC_POWERON_COMPAT          _IOWR(TILOAD_IOC_MAGIC, 16, struct smartpa_params)
#define TILOAD_IOC_MAGIC_POWER_OFF_COMPAT		_IOWR(TILOAD_IOC_MAGIC, 23, struct smartpa_params)
#define TILOAD_IOC_REGS_DUMP_COMPAT             _IO(TILOAD_IOC_MAGIC, 24) /* dump regs */
#endif

#define SMS_HTONS(a, b)  ((((a)&0x00FF)<<8) | \
				((b)&0x00FF))
#define SMS_HTONL(a, b, c, d) ((((a)&0x000000FF)<<24) |\
					(((b)&0x000000FF)<<16) | \
					(((c)&0x000000FF)<<8) | \
					((d)&0x000000FF))

/* typedefs required for the included header files */
struct BPR {
	unsigned char nBook;
	unsigned char nPage;
	unsigned char nRegister;
};

struct Tbookpage {
	unsigned char mnBook;
	unsigned char mnPage;
};

struct Ttasdevice {
	unsigned int mnI2CAddr;
	unsigned int mnErrCode;
	int mPGID;
	int mDeviceID;
	short mnCurrentProgram;
	short mnCurrentConfiguration;
	bool bLoading;
	bool bLoaderr;
	struct Tbookpage mnBkPg;
	struct TFirmware *mpCalFirmware;
};

struct Trwinfo {
	int mnDBGCmd;
	int mnCurrentReg;
	enum channel mnCurrentChannel;
	char mPage;
	char mBook;
};

struct Tsyscmd {
	bool bCmdErr;
	unsigned char mnBook;
	unsigned char mnPage;
	unsigned char mnReg;
	unsigned char mnValue;
	unsigned short bufLen;
	enum channel mnCurrentChannel;
};

struct tas25xx_priv {
	struct device *dev;
	struct i2c_client *client;
	struct miscdevice misc_dev;
	struct regmap *regmap;
	struct mutex dev_lock;
	struct mutex file_lock;
	struct Ttasdevice tasdevice[MaxChn];
	struct Trwinfo rwinfo;
	struct Tsyscmd nSysCmd[MaxCmd];
	struct TFirmware* mpFirmware;
	struct tas25xx_regbin mtRegbin;
	int (*read)(struct tas25xx_priv *pTAS25xx, enum channel chn,
		unsigned int reg, unsigned int *pValue);
	int (*write)(struct tas25xx_priv *pTAS25xx, enum channel chn,
		unsigned int reg, unsigned int Value);
	int (*bulk_read)(struct tas25xx_priv *pTAS25xx, enum channel chn,
		unsigned int reg, unsigned char *pData, unsigned int len);
	int (*bulk_write)(struct tas25xx_priv *pTAS25xx, enum channel chn,
		unsigned int reg, unsigned char *pData, unsigned int len);
	int (*update_bits)(struct tas25xx_priv *pTAS25xx, enum channel chn,
		unsigned int reg, unsigned int mask, unsigned int value);
	int (*set_calibration)(void *pTAS25xx, enum channel chl, int calibration);
	int (*fw_parse_variable_header)(struct tas25xx_priv* pTAS25xx,
        const struct firmware* pFW, int offset);
    int (*fw_parse_program_data)(struct TFirmware* pFirmware,
        const struct firmware* pFW, int offset);
    int (*fw_parse_configuration_data)(struct TFirmware* pFirmware,
        const struct firmware* pFW, int offset);
    int (*tas25xx_load_block)(struct tas25xx_priv* pTAS25xx, 
		struct TBlock* pBlock);
	int fw_state;
	unsigned int magic_num;
	int mnResetGpio;
	int mnI2CSPIGpio;
	unsigned char ndev;
	unsigned char dsp_binaryname[256];
	bool i2c_suspend;
};
#endif

