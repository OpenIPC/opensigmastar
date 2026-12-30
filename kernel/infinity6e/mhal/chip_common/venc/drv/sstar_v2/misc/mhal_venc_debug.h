#ifndef _CHIP_COMMON_VENC_DRV_SSTAR_V2_MISC_MHAL_VENC_DEBUG_H_
#define _CHIP_COMMON_VENC_DRV_SSTAR_V2_MISC_MHAL_VENC_DEBUG_H_

#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../vpuapi/vpuapi.h"

extern char dumpTime[200];

void HandleEncoderError(EncHandle handle, uint32 encPicCnt, EncOutputInfo *outputInfo);

void codec3_log(long unsigned int coreIdx, int cmd, int step);

void ChekcAndPrintDebugInfo(VpuHandle handle, uint32 isEnc, RetType result);

#endif
