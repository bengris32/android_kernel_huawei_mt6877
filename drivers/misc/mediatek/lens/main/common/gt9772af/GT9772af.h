#ifndef GT9772AF_H
#define GT9772AF_H

#define GT9772_STATUS_REG    0x05
#define GT9772_VCM_CFG_REG    0x06
#define GT9772_VCM_IC_INFO_REG    0x00
#define GT9772_VCM_IC_INFO_DEFAULT    0xFE
#define GT9772_BUSY_STATE_MASK    0x01
#define AF_REINIT_ESD_CHECK    10
#define GT9772_STATUS_DELAY    2000

struct af_i2c_reg {
	unsigned short addr;
	unsigned short data;
	unsigned short delay;
};

struct af_move_reg {
	unsigned short data;
	unsigned short delay;
};

#endif