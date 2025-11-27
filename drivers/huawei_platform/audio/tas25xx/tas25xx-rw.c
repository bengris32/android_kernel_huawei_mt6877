#include <linux/regmap.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/firmware.h>

#include "tas25xx-dsp.h"
#include"tas25xx-regbin.h"
#include"tas25xx.h"

static int tas25xx_regmap_write(struct tas25xx_priv *p_tas25xx,
	unsigned int reg, unsigned int value)
{
	int nResult = 0;
	int retry_count = TAS25XX_I2C_RETRY_COUNT;

	if (p_tas25xx->i2c_suspend)
		return ERROR_I2C_SUSPEND;

	while (retry_count--) {
		nResult = regmap_write(p_tas25xx->regmap, reg,
			value);
		if (nResult >= 0)
			break;
		msleep(5);
	}
	if (retry_count == -1)
		return ERROR_I2C_FAILED;
	else
		return 0;
}

static int tas25xx_regmap_bulk_write(struct tas25xx_priv *p_tas25xx,
	unsigned int reg, unsigned char *pData, unsigned int nLength)
{
	int nResult = 0;
	int retry_count = TAS25XX_I2C_RETRY_COUNT;

	if (p_tas25xx->i2c_suspend)
		return ERROR_I2C_SUSPEND;

	while (retry_count--) {
		nResult = regmap_bulk_write(p_tas25xx->regmap, reg,
				pData, nLength);
		if (nResult >= 0)
			break;
		msleep(5);
	}
	if (retry_count == -1)
		return ERROR_I2C_FAILED;
	else
		return 0;
}

static int tas25xx_regmap_read(struct tas25xx_priv *p_tas25xx,
	unsigned int reg, unsigned int *value)
{
	int nResult = 0;
	int retry_count = TAS25XX_I2C_RETRY_COUNT;

	if (p_tas25xx->i2c_suspend)
		return ERROR_I2C_SUSPEND;

	while (retry_count--) {
		nResult = regmap_read(p_tas25xx->regmap, reg,
			value);
		if (nResult >= 0)
			break;
		msleep(5);
	}
	if (retry_count == -1)
		return ERROR_I2C_FAILED;
	else
		return 0;
}

static int tas25xx_regmap_bulk_read(struct tas25xx_priv *p_tas25xx,
	unsigned int reg, unsigned char *pData, unsigned int nLength)
{
	int nResult = 0;
	int retry_count = TAS25XX_I2C_RETRY_COUNT;

	if (p_tas25xx->i2c_suspend)
		return ERROR_I2C_SUSPEND;

	while (retry_count--) {
		nResult = regmap_bulk_read(p_tas25xx->regmap, reg,
			pData, nLength);
		if (nResult >= 0)
			break;
		msleep(5);
	}
	if (retry_count == -1)
		return ERROR_I2C_FAILED;
	else
		return 0;
}

static int tas25xx_regmap_update_bits(struct tas25xx_priv *p_tas25xx,
	unsigned int reg, unsigned int mask, unsigned int value)
{
	int nResult = 0;
	int retry_count = TAS25XX_I2C_RETRY_COUNT;

	if (p_tas25xx->i2c_suspend)
		return ERROR_I2C_SUSPEND;

	while (retry_count--) {
		nResult = regmap_update_bits(p_tas25xx->regmap, reg,
			mask, value);
		if (nResult >= 0)
			break;
		msleep(5);
	}
	if (retry_count == -1)
		return ERROR_I2C_FAILED;
	else
		return 0;
}

static int tas25xx_change_book_page(struct tas25xx_priv *p_tas25xx,
	enum channel chn, int book, int page)
{
	int n_result = 0;

	if(chn < p_tas25xx->ndev) {
		p_tas25xx->client->addr = p_tas25xx->tasdevice[chn].mnI2CAddr;
		if (p_tas25xx->tasdevice[chn].mnBkPg.mnBook != book) {
			n_result = tas25xx_regmap_write(p_tas25xx,
				TAS25XX_BOOKCTL_PAGE, 0);
			if (n_result < 0) {
				dev_err(p_tas25xx->dev,	"%s, ERROR, L=%d, E=%d\n", __func__, __LINE__, n_result);
				goto EXIT;
			}
			p_tas25xx->tasdevice[chn].mnBkPg.mnPage = 0;
			n_result = tas25xx_regmap_write(p_tas25xx, TAS25XX_BOOKCTL_REG, book);
			if (n_result < 0) {
				dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, E=%d\n", __func__, __LINE__, n_result);
				goto EXIT;
			}
			p_tas25xx->tasdevice[chn].mnBkPg.mnBook = book;
		}

		if (p_tas25xx->tasdevice[chn].mnBkPg.mnPage != page) {
			n_result = tas25xx_regmap_write(p_tas25xx,
				TAS25XX_BOOKCTL_PAGE, page);
			if (n_result < 0) {
				dev_err(p_tas25xx->dev,
					"%s, ERROR, L=%d, E=%d\n",
					__func__, __LINE__, n_result);
				goto EXIT;
			}
			p_tas25xx->tasdevice[chn].mnBkPg.mnPage = page;
		}
	} else {
		dev_err(p_tas25xx->dev,	"%s, ERROR, L=%d no such channel(%d)\n",
			__func__, __LINE__, chn);
	}

EXIT:
	return n_result;
}

int tas25xx_dev_read(struct tas25xx_priv *p_tas25xx,
	enum channel chn,
	unsigned int reg, unsigned int *pValue)
{
	int n_result = 0;

	mutex_lock(&p_tas25xx->dev_lock);
	if(chn < p_tas25xx->ndev) {
		n_result = tas25xx_change_book_page(p_tas25xx, chn,
			TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg));
		if (n_result < 0)
			goto EXIT;

		p_tas25xx->client->addr = p_tas25xx->tasdevice[chn].mnI2CAddr;

		n_result = tas25xx_regmap_read(p_tas25xx,
			TAS25XX_PAGE_REG(reg), pValue);
		if (n_result < 0)
			dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, E=%d\n",
				__func__, __LINE__, n_result);
		else
			dev_dbg(p_tas25xx->dev,
				"%s: chn:0x%02x:BOOK:PAGE:REG 0x%02x:0x%02x:0x%02x,0x%02x\n", __func__,
				p_tas25xx->client->addr, TAS25XX_BOOK_ID(reg),
				TAS25XX_PAGE_ID(reg),
				TAS25XX_PAGE_REG(reg), *pValue);
	} else {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d no such channel(%d)\n",
			__func__, __LINE__, chn);
	}
EXIT:
	mutex_unlock(&p_tas25xx->dev_lock);
	return n_result;
}

int tas25xx_dev_write(struct tas25xx_priv *p_tas25xx, enum channel chn,
	unsigned int reg, unsigned int value)
{
	int n_result = 0;

	mutex_lock(&p_tas25xx->dev_lock);
	if(chn < p_tas25xx->ndev) {
		n_result = tas25xx_change_book_page(p_tas25xx, chn,
			TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg));
		if (n_result < 0)
			goto EXIT;

		p_tas25xx->client->addr = p_tas25xx->tasdevice[chn].mnI2CAddr;

		n_result = tas25xx_regmap_write(p_tas25xx,
			TAS25XX_PAGE_REG(reg), value);
		if (n_result < 0)
			dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, E=%d\n",
				__func__, __LINE__, n_result);
		else
			dev_dbg(p_tas25xx->dev,
			"%s: chn0x%02x:BOOK:PAGE:REG 0x%02x:0x%02x:0x%02x, VAL: 0x%02x\n",
				__func__, p_tas25xx->client->addr,
				TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg),
				TAS25XX_PAGE_REG(reg), value);
	} else {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d no such channel(%d)\n",
			__func__, __LINE__, chn);
	}
EXIT:
	mutex_unlock(&p_tas25xx->dev_lock);
	return n_result;
}

int tas25xx_dev_bulk_write(struct tas25xx_priv *p_tas25xx,
	enum channel chn,
	unsigned int reg, unsigned char *p_data, unsigned int n_length)
{
	int n_result = 0;

	mutex_lock(&p_tas25xx->dev_lock);
	if (p_data == NULL) {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, p_data is NULL\n",
				__func__, __LINE__);
		goto EXIT;
	}
	if(chn < p_tas25xx->ndev) {
		n_result = tas25xx_change_book_page(p_tas25xx, chn,
			TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg));
		if (n_result < 0)
			goto EXIT;

		p_tas25xx->client->addr = p_tas25xx->tasdevice[chn].mnI2CAddr;
		n_result = tas25xx_regmap_bulk_write(p_tas25xx,
			TAS25XX_PAGE_REG(reg), p_data, n_length);
		if (n_result < 0)
			dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, E=%d\n",
				__func__, __LINE__, n_result);
		else
			dev_dbg(p_tas25xx->dev,
				"%s: chn0x%02x:BOOK:PAGE:REG 0x%02x:0x%02x:0x%02x, len: 0x%02x\n",
				__func__, p_tas25xx->client->addr,
				TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg),
				TAS25XX_PAGE_REG(reg), n_length);
	} else {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d no such channel(%d)\n",
			__func__, __LINE__, chn);
	}
EXIT:
	mutex_unlock(&p_tas25xx->dev_lock);
	return n_result;
}

int tas25xx_dev_bulk_read(struct tas25xx_priv *p_tas25xx,
	enum channel chn, unsigned int reg, unsigned char *p_data, unsigned int n_length)
{
	int n_result = 0;

	mutex_lock(&p_tas25xx->dev_lock);
	if (p_data == NULL) {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, p_data is NULL\n",
				__func__, __LINE__);
		goto EXIT;
	}
	if(chn < p_tas25xx->ndev) {
		n_result = tas25xx_change_book_page(p_tas25xx, chn,
			TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg));
		if (n_result < 0)
			goto EXIT;

		p_tas25xx->client->addr = p_tas25xx->tasdevice[chn].mnI2CAddr;
		n_result = tas25xx_regmap_bulk_read(p_tas25xx,
			TAS25XX_PAGE_REG(reg), p_data, n_length);
		if (n_result < 0)
			dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, E=%d\n",
				__func__, __LINE__, n_result);
		else
			dev_dbg(p_tas25xx->dev,
				"%s: chn0x%02x:BOOK:PAGE:REG 0x%02x:0x%02x:0x%02x, len: 0x%02x\n",
				__func__, p_tas25xx->client->addr,
				TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg),
				TAS25XX_PAGE_REG(reg), n_length);
	} else {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d no such channel(%d)\n",
			__func__, __LINE__, chn);
	}
EXIT:
	mutex_unlock(&p_tas25xx->dev_lock);
	return n_result;
}

int tas25xx_dev_update_bits(struct tas25xx_priv *p_tas25xx,
	enum channel chn,
	unsigned int reg, unsigned int mask, unsigned int value)
{
	int n_result = 0;

	mutex_lock(&p_tas25xx->dev_lock);
	if(chn < p_tas25xx->ndev) {
		n_result = tas25xx_change_book_page(p_tas25xx, chn,
			TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg));
		if (n_result < 0)
			goto EXIT;

		p_tas25xx->client->addr = p_tas25xx->tasdevice[chn].mnI2CAddr;
		n_result = tas25xx_regmap_update_bits(p_tas25xx,
			TAS25XX_PAGE_REG(reg), mask, value);
		if (n_result < 0)
			dev_err(p_tas25xx->dev, "%s, ERROR, L=%d, E=%d\n",
				__func__, __LINE__, n_result);
		else
			dev_dbg(p_tas25xx->dev,
			"%s: chn0x%02x:BOOK:PAGE:REG 0x%02x:0x%02x:0x%02x, mask: 0x%02x, val: 0x%02x\n",
				__func__, p_tas25xx->client->addr,
				TAS25XX_BOOK_ID(reg), TAS25XX_PAGE_ID(reg),
				TAS25XX_PAGE_REG(reg), mask, value);
	} else {
		dev_err(p_tas25xx->dev, "%s, ERROR, L=%d no such channel(%d)\n",
			__func__, __LINE__, chn);
	}
EXIT:
	mutex_unlock(&p_tas25xx->dev_lock);
	return n_result;
}

