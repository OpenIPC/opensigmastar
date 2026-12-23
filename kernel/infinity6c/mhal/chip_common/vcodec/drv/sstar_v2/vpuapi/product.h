#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_PRODUCT_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_PRODUCT_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"

extern VpuAttr g_stVpuCoreAttributes[1];

RetType DrvVcodecProductVpuAllocateFramebuffer(CodecInst *pstInst, FrameBuffer_t *parrstFrameBuff, vpuBuffer_t *pstVpuBuff, int32 s32GdiIndex, FrameBufferAllocInfo *pstFbAllocInfo, FramebufferAllocType eFbType);

RetType DrvVcodecProductVpuRegisterFramebuffer(CodecInst *pstInst);

RetType DrvVcodecProductVpuEncGetRdWrPtr(CodecInst *pstInst, PhyAddr *pu64RdPtr, PhyAddr *pu64WrPtr, uint8 bGetFromDumpreg);

RetType DrvVcodecProductCheckEncOpenParam(EncOpenInfo *pstEncOpenInfo);

#endif
