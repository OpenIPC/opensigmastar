#ifndef _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_
#define _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../hal/infinity6e/pub/vif_datatype.h"
#include "../pub/mhal_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "int-ll64.h"

s32 DrvVif_SensorReset(u32 nSNRPadID, u32 ePOL);

s32 DrvVif_SensorPdwn(u32 nSNRPadID, u32 ePOL);

MHalHDRType_e DrvVif_GetHdrMode(MHal_VIF_DEV u32VifDev);

MHal_VIF_WorkMode_e DrvVif_GetWorkMode(MHal_VIF_DEV u32VifDev);

s32 DrvVif_FindNextDevID(u32 nDevID, u32 skip, u32 *outDevID, u8 *outPlaneID);

typedef struct
{
    u64 count64;
    u32 prev_count;
} VifnPTs;

typedef struct
{
    u32 nPhyBufAddrY_H;
    u32 nPhyBufAddrY_L;
    u32 nPhyBufAddrC_H;
    u32 nPhyBufAddrC_L;
    u16 PitchY;
    u16 PitchC;
    u16 nCropX;
    u16 nCropY;
    u16 nCropW;
    u16 nCropH;
    u16 nHeightY;
    u16 nHeightC;
    u32 size;
    u64 nPTS;
    u32 nMiPriv;
    u64 nFrameID;
    u8 nStatus;
    u8 eFieldType;
    u8 tag;
    u8 u8DropFlag;
} __attribute__((packed, aligned(4))) VifRingBufElm_mcu;

typedef struct
{
    u8 nEnable;
    u8 nReadIdx;
    u8 nWriteIdx;
    u8 pre_nReadIdx;
    u32 nFPS_bitMap;
    u32 nFrameStartCnt;
    u32 nFrameDoneCnt;
    u32 nFrameDoneSubCnt;
    u32 nDropFrameCnt;
    u32 eFieldIdErr;
    u64 nSensorCnt;
    VifRingBufElm_mcu data[8] __attribute__((aligned(1)));
} __attribute__((packed, aligned(4))) VifRingBufShm_t;

typedef struct
{
    u32 u32FrameIntervalNs;
    u32 u32RisingCnt;
    u32 u32FallingCnt;
    u32 u32LineCntHit0;
    u32 u32LineCntHit1;
} VifIntInfo_t;

typedef enum
{
    VifInputMaskClientMI = 0,
    VifInputMaskClientSensorIF = 1,
} VifInputMaskClient_e;

s32 DrvVif_SetMclk(u32 nSNRPadID, u8 nOnOff, u32 nMclk);

s32 DrvVif_QueryMCLK(u32 nSNRPadID, u32 nMclk);

s32 DrvVif_Reset(void);

s32 DrvVif_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);

s32 DrvVif_DevEnable(MHal_VIF_DEV u32VifDev);

s32 DrvVif_DevDisable(MHal_VIF_DEV u32VifDev);

s32 DrvVif_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);

s32 DrvVif_ChnEnable(MHal_VIF_CHN u32VifChn);

s32 DrvVif_ChnDisable(MHal_VIF_CHN u32VifChn);

s32 DrvVif_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);

s32 DrvVif_SubChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_SubChnCfg_t *pstAttr);

s32 DrvVif_SubChnEnable(MHal_VIF_CHN u32VifChn);

s32 DrvVif_SubChnDisable(MHal_VIF_CHN u32VifChn);

s32 DrvVif_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);

s32 DrvVif_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

s32 DrvVif_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, u32 *pNumBuf);

s32 DrvVif_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);

s32 initialSHMRing(VifRingBufShm_t **ringbuf);

s32 DrvVifSetChnBaseAddr(void);

s32 DrvVif_CLK(void);

void DrvVif_SharedInputMaskInit(void);

void DrvVif_SharedInputMaskRelease(void);

s32 DrvVif_InputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

s32 DrvVif_GetInputMask(u32 ch);

s32 DrvVif_CheckInputMask(u32 nPhyChn, u32 bMask);

u8 DrvVif_SetFrameStart_MaskChange(void);

u8 DrvVif_CheckFrameStart_MaskChange(void);
u8 DrvVif_ClearFrameStart_MaskChange(void);
u8 DrvVif_ClearLineCntHit_MaskChange(void);

u8 DrvVif_SetLineCntHit_MaskChange(void);

u8 DrvVif_CheckLineCntHit_MaskChange(void);

void DrvVif_DoDmaLineCntCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifFrameStartCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifLineCntCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifFrameEndCb(VIF_CHANNEL_e ch);

void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

s32 DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

void DrvVif_RegisterFifoFullCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

void DrvVif_CtxInit(void);

void DrvVif_Dev2SNRPadCtxInit(void);

void DrvVif_CtxDeInit(void);

s32 DrvVif_SetDefaultIntsMask(void);

s32 DrvVif_InputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

u8 DrvVif_SetDev2SNRPadMap(u8 u8DevID, u8 u8SNRPadID, u8 u8PlaneID);

u32 DrvVif_GetDev2SNRPadID(u8 u8DevID, u8 *u8SNRPadID, u8 *u8PlaneID);

s32 DrvVif_Dev2ChnID(u8 u8DevID, u8 *u8ChnID);

u64 DrvVif_GetSensorFrmCnt64(u32 u32VifChn);

u8 DrvVif_SetUseDefaultPadMap(u8 u8UseDefault);

void DrvVif_SetMetaDataCnt(u32 nPhyChn, u64 counter);

s32 DrvVif_SetSelectSource(u32 SensorID, u32 u32DevID);

int DrvVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);

int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts);

#endif
