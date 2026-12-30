#ifndef _CHIP_COMMON_VENC_DRV_SSTAR_V2_VPUAPI_PRODUCT_H_
#define _CHIP_COMMON_VENC_DRV_SSTAR_V2_VPUAPI_PRODUCT_H_

#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include <linux/types.h>

struct _tag_FramebufferIndex
{
    int16 tiledIndex;
    int16 linearIndex;
};

typedef struct _tag_FramebufferIndex FramebufferIndex;

extern VpuAttr g_VpuCoreAttributes[1];

uint32 ProductVpuScan(uint32 coreIdx);

int32 ProductVpuGetId(uint32 coreIdx);

RetType ProductVpuGetVersion(uint32 coreIdx, uint32 *versionInfo, uint32 *revision);

RetType ProductVpuGetProductInfo(uint32 coreIdx, VpuAttr *attr);

RetType ProductVpuInit(uint32 coreIdx, void *firmware, uint32 size);

uint32 ProductVpuIsInit(uint32 coreIdx);

int32 ProductVpuWaitInterrupt(CodecInst *instance, int32 timeout);

RetType ProductVpuReset(uint32 coreIdx, ModeOfSWReset resetMode);

RetType ProductVpuSleepWake(uint32 coreIdx, int iSleepWake, const ushort *code, uint32 size);

RetType ProductVpuClearInterrupt(uint32 coreIdx, uint32 flags);

RetType ProductVpuDecBuildUpOpenParam(CodecInst *pCodec, DecOpenInfo *param);

RetType ProductCheckDecOpenParam(DecOpenInfo *param);

RetType ProductVpuDecInitSeq(CodecInst *instance);

RetType ProductVpuDecFiniSeq(CodecInst *instance);

RetType ProductVpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, int32 size);

RetType ProductVpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info);

RetType ProductVpuDecCheckCapability(CodecInst *instance);

RetType ProductVpuDecode(CodecInst *instance, DecParam *option);

RetType ProductVpuDecGetResult(CodecInst *instance, DecOutputInfo *result);

RetType ProductVpuDecFlush(CodecInst *instance, FramebufferIndex *retIndexes, uint32 size);

RetType ProductVpuAllocateFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, int32 num, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrInterleave, uint32 nv21, int32 endian, vpuBuffer_t *vb, int32 gdiIndex, FramebufferAllocType fbType);

RetType ProductVpuRegisterFramebuffer(void *pMhalHanle, CodecInst *instance);

RetType ProductVpuDecUpdateFrameBuffer(CodecInst *instance, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, uint32 mvColIndex, uint32 picWidth, uint32 picHeight);

int32 ProductCalculateFrameBufSize(CodecInst *inst, int32 productId, int32 stride, int32 height, TiledMapType mapType, FormatFrmBuffer format, uint32 interleave, DramCfg *pDramCfg);

RetType ProductClrDispFlag(CodecInst *instance, uint32 index);

RetType ProductSetDispFlag(CodecInst *instance, uint32 index);

PhyAddr ProductVpuDecGetRdPtr(CodecInst *instance);

RetType ProductVpuGetBandwidth(CodecInst *instance, VPUBWData *data);

RetType ProductVpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info);

RetType ProductVpuEncUpdateBitstreamBuffer(CodecInst *instance, int32 size);

RetType ProductVpuEncGetRdWrPtr(CodecInst *instance, PhyAddr *rdPtr, PhyAddr *wrPtr);

RetType ProductVpuEncBuildUpOpenParam(void *pmhalHandle, CodecInst *pCodec, EncOpenInfo *param);

RetType ProductVpuEncFiniSeq(CodecInst *instance);

RetType ProductCheckEncOpenParam(EncOpenInfo *pOpenInfo);

RetType ProductVpuEncSetup(CodecInst *instance);

RetType ProductVpuEncode(CodecInst *instance, EncParam *param);

RetType ProductVpuEncGetResult(CodecInst *instance, EncOutputInfo *result);

RetType ProductVpuEncGiveCommand(CodecInst *instance, CodecCommand cmd, void *param);

RetType ProductVpuEncInitSeq(CodecInst *instance);

RetType ProductVpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info);

RetType ProductVpuGetSrcBufFlag(CodecInst *instance, uint32 *flag);

#endif
