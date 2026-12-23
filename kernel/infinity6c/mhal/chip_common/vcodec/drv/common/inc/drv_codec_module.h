#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_CODEC_MODULE_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_CODEC_MODULE_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"

int DrvVcodecIsrProcess(int s32Irq, void *pPriv);

int DrvVcodecDevResume(uint32 u32InternalCodec3DevId);

int DrvVcodecDevReset(MhalCodecDev *pstMhalCodecDev, CodecResetType_e eResetType);

void DrvVcodecResetMiu(int s32ResetClientIdNum);

#endif
