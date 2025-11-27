#include <linux/miscdevice.h>
#include <linux/firmware.h>

#include "tas25xx-dsp.h"
#include "tas25xx-regbin.h"
#include "tas25xx.h"

const char *regbin_name = "tas25xx_4pa_reg.bin";
const char *dsp_fw = "tas25xx_4PA.bin";
const char *spk_vendor_name[] = {
	"DEFAULT",
	"LC",
	"SW",
	"GK",
	"XW"
};

long tas25xx_init(void *pContext, int spkvendorid)
{
	int ret = 0, i = 0;
	struct tas25xx_priv *pTAS25XX = (struct tas25xx_priv *) pContext;
	const struct firmware *fw_entry = NULL;
	char pHint[256];

	tas25xx_dsp_remove(pTAS25XX);
	tas25xx_calbin_remove(pTAS25XX);
	pTAS25XX->fw_state = TAS25XX_DSP_FW_PENDING;

	spkvendorid = (spkvendorid < sizeof(spk_vendor_name)/sizeof(spk_vendor_name[0]))
					? spkvendorid: 0;
	if (spkvendorid != 0)
		scnprintf(pTAS25XX->dsp_binaryname, 256, "%s_%s", spk_vendor_name[spkvendorid], dsp_fw);
	else
		scnprintf(pTAS25XX->dsp_binaryname, 256, "%s", dsp_fw);
	dev_info(pTAS25XX->dev, "%s:%u: loading %s\n", __func__, __LINE__, pTAS25XX->dsp_binaryname);

	ret = request_firmware(&fw_entry, pTAS25XX->dsp_binaryname, pTAS25XX->dev);
	if(!ret) {
		ret = tas25xx_dspfw_ready(fw_entry, pTAS25XX);
		release_firmware(fw_entry);
		fw_entry = NULL;
	} else {
		pTAS25XX->fw_state = TAS25XX_DSP_FW_FAIL;
		dev_err(pTAS25XX->dev, "%s:%u: load %s error\n", __func__, __LINE__, pTAS25XX->dsp_binaryname);
		goto EXIT;
	}


	pTAS25XX->fw_state = TAS25XX_DSP_FW_ALL_OK;

	for(i = 0; i < pTAS25XX->ndev; i++) {
		scnprintf(pHint, 256, TAS25XX_CAL_BIN, pTAS25XX->tasdevice[i].mnI2CAddr);
		ret = tas25xx_load_calibration(pTAS25XX,pHint,i);
		if(ret!=0) {
			dev_err(pTAS25XX->dev, "%s:%u: load %s error, no-side effect for playback\n",
				__func__, __LINE__, pHint);
			ret = 0;
		}
	}
EXIT:
	return ret;
}

void tas25xx_deinit(void *pContext)
{
	struct tas25xx_priv *pTAS25XX = (struct tas25xx_priv *) pContext;
	tas25xx_config_info_remove(pTAS25XX);
	tas25xx_dsp_remove(pTAS25XX);
	tas25xx_calbin_remove(pTAS25XX);
	pTAS25XX->fw_state = TAS25XX_DSP_FW_PENDING;
}

