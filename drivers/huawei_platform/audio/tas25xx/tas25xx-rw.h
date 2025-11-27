#ifndef __TAS25XX_RW_H__
#define __TAS25XX_RW_H__
int tas25xx_dev_read(struct tas25xx_priv *p_tas25xx,
	enum channel chn,
	unsigned int reg, unsigned int *pValue);

int tas25xx_dev_write(struct tas25xx_priv *p_tas25xx, enum channel chn,
	unsigned int reg, unsigned int value);

int tas25xx_dev_bulk_write(struct tas25xx_priv *p_tas25xx,
	enum channel chn,
	unsigned int reg, unsigned char *p_data, unsigned int n_length);

int tas25xx_dev_bulk_read(struct tas25xx_priv *p_tas25xx,
	enum channel chn, unsigned int reg, unsigned char *p_data, unsigned int n_length);

int tas25xx_dev_update_bits(struct tas25xx_priv *p_tas25xx,
	enum channel chn,
	unsigned int reg, unsigned int mask, unsigned int value);

#endif

