#ifndef _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_CODEC_MODULE_H_
#define _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_CODEC_MODULE_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../pub/mhal_vcodec.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"

struct MhalCodecDev_t *codec_irq_handler(int irq, MHAL_VCODEC_Status_t *pstStatus, codec_status_e *penStatus);

int codec_isr_process(int irq, void *priv);

int codec_dev_resume(void);

int codec_dev_reset(MhalCodecDev *mdev, CodecResetType_e eResetType);

#endif
