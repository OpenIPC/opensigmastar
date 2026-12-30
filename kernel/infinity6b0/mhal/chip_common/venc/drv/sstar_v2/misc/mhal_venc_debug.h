#ifndef _MHAL_CHIP_COMMON_VENC_DRV_SSTAR_V2_MISC_MHAL_VENC_DEBUG_H_
#define _MHAL_CHIP_COMMON_VENC_DRV_SSTAR_V2_MISC_MHAL_VENC_DEBUG_H_

#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vpuapi/vpuapi.h"

void HandleEncoderError(EncHandle handle, uint32 encPicCnt, EncOutputInfo *outputInfo);

void codec3_log(long unsigned int coreIdx, int cmd, int step);

void ChekcAndPrintDebugInfo(VpuHandle handle, uint32 isEnc, RetType result);

#endif
