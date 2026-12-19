#ifndef _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_WAVE_WAVE5_H_
#define _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_WAVE_WAVE5_H_

#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../product.h"
#include "../vpuapi.h"
#include "../vpuapifunc.h"
#include <linux/types.h>

uint32 Wave5VpuIsInit(uint32 coreIdx);

int32 Wave5VpuIsBusy(uint32 coreIdx);

RetType Wave5VpuEncGiveCommand(CodecInst *pInstance, CodecCommand cmd, void *param);

RetType Wave5VpuGetVersion(uint32 coreIdx, uint32 *versionInfo, uint32 *revision);

RetType Wave5VpuInit(uint32 coreIdx, void *firmware, uint32 size);

RetType Wave5VpuSleepWake(uint32 coreIdx, int iSleepWake, const ushort *code, uint32 size, uint32 reset);

RetType Wave5VpuReset(uint32 coreIdx, ModeOfSWReset resetMode);

RetType Wave5VpuBuildUpDecParam(CodecInst *instance, DecOpenInfo *param);

RetType Wave5VpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, uint32 eos, uint32 explictEnd);

RetType Wave5VpuDecRegisterFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count);

RetType Wave5UpdateLinearInfo(CodecInst *instance, DecParam *option);

RetType Wave5VpuDecGetVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo);

RetType Wave5VpuDecUpdateVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo);

RetType Wave5VpuDecFlush(CodecInst *instance, FramebufferIndex *framebufferIndexes, uint32 size);

RetType Wave5VpuReInit(uint32 coreIdx, void *firmware, uint32 size);

RetType Wave5VpuDecInitSeq(CodecInst *instance);

RetType Wave5VpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info);

RetType Wave5VpuDecode(CodecInst *instance, DecParam *option);

RetType Wave5VpuDecGetResult(CodecInst *instance, DecOutputInfo *result);

RetType Wave5VpuDecFiniSeq(CodecInst *instance);

RetType Wave5DecClrDispFlag(CodecInst *instance, uint32 index);

RetType Wave5DecSetDispFlag(CodecInst *instance, uint32 index);

int32 Wave5VpuWaitInterrupt(CodecInst *instance, int32 timeout, uint32 pending);

RetType Wave5VpuClearInterrupt(uint32 coreIdx, uint32 flags);

RetType Wave5VpuDecGetRdPtr(CodecInst *instance, PhyAddr *rdPtr);

RetType Wave5VpuDecSetRdPtr(CodecInst *instance, PhyAddr rdPtr);

RetType Wave5VpuGetBwReport(CodecInst *instance, VPUBWData *bwMon);

RetType Wave5VpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info);

RetType Wave5VpuEncUpdateBS(CodecInst *instance, uint32 updateNewBsbuf);

RetType Wave5VpuEncGetRdWrPtr(CodecInst *instance, PhyAddr *rdPtr, PhyAddr *wrPtr);

RetType Wave5VpuBuildUpEncParam(void *pmhalHandle, CodecInst *instance, EncOpenInfo *param);

RetType Wave5VpuEncInitSeq(CodecInst *instance);

RetType Wave5VpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info);

RetType Wave5VpuEncRegisterFramebuffer(void *pMhalHanle, CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count);

RetType Wave5VpuEncode(CodecInst *instance, EncParam *option);

RetType Wave5VpuEncGetResult(CodecInst *instance, EncOutputInfo *result);

RetType Wave5VpuEncGetHeader(EncHandle instance, EncHeaderParam *encHeaderParam);

RetType Wave5VpuEncFiniSeq(CodecInst *instance);

RetType Wave5VpuEncParaChange(EncHandle instance, EncOpenInfo *pOpenParam);

RetType CheckEncCommonParamValid(EncOpenInfo *pOpenInfo);

RetType CheckEncRcParamValid(EncOpenInfo *pOpenInfo);

RetType CheckEncCustomGopParamValid(EncOpenInfo *pOpenInfo);

RetType Wave5VpuGetSrcBufFlag(CodecInst *instance, uint32 *flag);

RetType Wave5VpuFlush(int32 coreIdx);

RetType Wave5VpuQueryStatus(int32 coreIdx);

#endif
