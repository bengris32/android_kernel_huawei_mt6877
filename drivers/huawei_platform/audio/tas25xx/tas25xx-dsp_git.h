#ifndef __TAS25XX_DSP_GIT_H__
#define __TAS25XX_DSP_GIT_H__
int fw_parse_variable_header_git(struct tas25xx_priv* pTAS25XX,
    const struct firmware* pFW, int offset);
int fw_parse_variable_header_cal(struct TFirmware* pCalFirmware,
	const struct firmware* pFW, int offset);
int tas25xx_load_block_git_show(struct tas25xx_priv* pTAS25XX, struct TBlock* pBlock,
	char *buf, ssize_t *length);
#endif