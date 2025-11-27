#ifndef __TAS25XX_DSP_KERNEL_H__
#define __TAS25XX_DSP_KERNEL_H__

int fw_parse_variable_header_kernel(struct tas25xx_priv* pTAS25XX,
    const struct firmware* pFW, int offset);
int fw_parse_program_data_kernel(struct TFirmware* pFirmware,
    const struct firmware* pFW, int offset);
int fw_parse_configuration_data_kernel(struct TFirmware* pFirmware,
    const struct firmware* pFW, int offset);
int tas25xx_load_block_kernel(struct tas25xx_priv* pTAS25XX, struct TBlock* pBlock);
#endif