#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_WAVE_WAVE5_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_WAVE_WAVE5_H_

#include "../../../../hal/common/inc/mhve_def.h"
#include "../vpuapi.h"
#include "../vpuapifunc.h"

uint32 DrvVcodecWave5VpuIsInit(uint32 u32CoreIdx);

RetType DrvVcodecWave5VpuEncGiveCommand(CodecInst *pstInst, CodecCommand eCmd, void *pParam);

RetType DrvVcodecWave5VpuInit(uint32 u32CoreIdx, void *pFirmware, uint32 u32Size);

RetType DrvVcodecWave5VpuReset(uint32 u32CoreIdx, ModeOfSWReset eResetMode);

RetType DrvVcodecWave5VpuEncUpdateBS(CodecInst *pstInst, uint32 u32UpdateNewBsbuf);

RetType DrvVcodecWave5VpuEncGetRdWrPtr(CodecInst *pstInst, PhyAddr *pu64RdPtr, PhyAddr *pu64WrPtr, uint8 bGetFromDumpReg);

RetType DrvVcodecWave5VpuBuildUpEncParam(CodecInst *pstInst, EncOpenInfo *pstEncOpenInfo);

RetType DrvVcodecWave5VpuEncInitSeq(CodecInst *pstInst);

RetType DrvVcodecWave5VpuEncGetSeqInfo(CodecInst *pstInst, EncInitInfo *pstEncInitInfo);

RetType DrvVcodecWave5VpuEncRegisterFramebuffer(CodecInst *pstInst, FrameBuffer_t *parrstFrameBuff, TiledMapType eMapType, uint32 u32Count);

RetType DrvVcodecWave5VpuEncode(CodecInst *pstInst, EncParam *pstEncParam);

RetType DrvVcodecWave5VpuEncGetResult(CodecInst *pstInst, EncOutputInfo *pstEncOutputInfo);

RetType DrvVcodecWave5VpuEncFiniSeq(CodecInst *pstInst);

RetType DrvVcodecWave5VpuEncParaChange(EncHandle pstEncHandle, EncOpenInfo *pstEncOpenInfo);

#endif
