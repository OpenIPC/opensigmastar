#ifndef _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_
#define _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../hal/mercury6/pub/vif_datatype.h"
#include "../pub/mhal_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "../pub/bufptr.h"

s32 DrvVif_SensorReset(u32 nSNRPadID, u32 ePOL);

s32 DrvVif_SensorPdwn(u32 nSNRPadID, u32 ePOL);

s32 DrvVif_FindNextDevID(u32 nVifDev, u32 *outDevID, u8 *outPlaneID);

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
    u32 nPixelFormat;
    u32 nDataPrec;
    u32 size;
    u64 nPTS;
    u32 nMiPriv;
    u64 nFrameID;
    u8 nStatus;
    u8 eFieldType;
    u8 tag;
    u8 u8DropFlag;
} __attribute__((packed)) VifRingBufElm_mcu;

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
    u32 nStartFrame;
    u8 nField2Combine[8];
    VifRingBufElm_mcu data[8];
    u8 nDoubleCheckFenceID[8];
    u16 RESERVED;
} __attribute__((packed, aligned(4))) VifRingBufShm_t;

typedef struct
{
    u32 u32FrameIntervalNs;
    u32 u32RisingCnt;
    u32 u32FallingCnt;
    u32 u32LineCntHit0;
    u32 u32LineCntHit1;
    u32 u32TotalPixCnt;
} VifIntInfo_t;

typedef enum
{
    VifInputMaskClientMI = 0,
    VifInputMaskClientSensorIF = 1,
} VifInputMaskClient_e;

s32 DrvVif_SetMclk(u32 nSNRPadID, u8 nOnOff, u32 nMclk);

s32 DrvVif_QueryMCLK(u32 nSNRPadID, u32 nMclk);

s32 DrvVif_GroupSetConfig_BT656(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);

s32 DrvVif_GroupSetConfig_BT1120(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);

s32 DrvVif_GroupSetConfig_Parallel(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);

s32 DrvVif_GroupSetConfig_MIPI(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);

s32 DrvVif_GroupEnable(u32 group);

s32 DrvVif_GroupDisable(u32 group);

s32 DrvVif_DevSetConfig_BT656(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

s32 DrvVif_DevSetConfig_Parallel(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

s32 DrvVif_DevSetConfig_MIPI(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

s32 DrvVif_DevEnable(u32 nVifDev);

s32 DrvVif_DevDisable(MHal_VIF_CHN nVifDev);

s32 DrvVif_PipeSetConfig(u32 nVifDev, u32 nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);

s32 DrvVif_PortSetConfig_BT656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);

s32 DrvVif_PortSetConfig_Parallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);

s32 DrvVif_PortSetConfig_MIPI(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);

s32 DrvVif_GetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe);

s32 DrvVif_GetPhyChnByPipe(u32 u32VifPipe, u32 *u32PhyChn);

s32 DrvVif_GetPhyChnStatus(MHal_VIF_PHY u32PhyChn);

s32 DrvVif_SetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, u32 Enbale);

s32 DrvVif_GetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort);

s32 DrvVif_PortStatQuery(u32 nVifPipe, u32 nVifPort, MHal_VIF_PortStat_t *pstStat);

s32 DrvVif_SetSkipStartFrame(u32 nVifDev, u32 enable);

s32 DrvVif_GetSkipStartFrame(u32 nVifDev);

s32 DrvVif_GetStreamMask(u32 nVifDev);

s32 DrvVif_QueueFrameBuffer(u32 nVifDev, u32 nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

s32 DrvVif_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, u32 *pNumBuf);

s32 DrvVif_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);

s32 DrvVif_SetMclk_Ext(u32 nVifGroup, MHal_VIF_MclkSource_e nMclk);

s32 initialSHMRing(VifRingBufShm_t **ringbuf);

s32 DrvVifSetChnBaseAddr(void);

s32 DrvVif_CLK(void);

void DrvVif_SharedInputMaskInit(void);

void DrvVif_SharedInputMaskRelease(void);

s32 DrvVif_InputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

s32 DrvVif_GetInputMask(u32 ch);

u8 DrvVif_TriggerMaskChange(u32 ch);

u8 DrvVif_ClearMaskChange(u32 ch);

u8 DrvVif_CheckMaskChange(u32 ch);

s32 DrvVif_CheckMaskStatus(u32 nPhyChn);

s32 DrvVif_CheckInputMask(u32 nPhyChn, u32 bMask);

void DrvVif_DoVifFrameStartCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifLineCntCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifFrameEndCb(VIF_CHANNEL_e ch);

BufPtr_t *DrvVifGetRtHdrBufHandle(void);

void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

s32 DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

void DrvVif_RegisterFifoFullCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);

void DrvVif_CtxInit(void);

void DrvVif_Dev2SNRPadCtxInit(void);

void DrvVif_CtxDeInit(void);

s32 DrvVif_SetDefaultIntsMask(void);

s32 DrvVif_SetDefaultPipeConfig(void);

s32 DrvVif_InputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

s32 DrvVif_LineCnt1(VIF_CHANNEL_e ch, u32 linecnt);

u8 DrvVif_SetDev2SNRPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId);

u32 DrvVif_GetDev2SNRPadID(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);

s32 DrvVif_Dev2ChnID(u8 u8DevID, u8 *u8ChnID);

u64 DrvVif_GetSensorFrmCnt64(u32 nVifChn);

u8 DrvVif_SetUseDefaultPadMap(u8 u8UseDefault);

void DrvVif_SetMetaDataCnt(u32 nPhyChn, u64 counter);

int DrvVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);

int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts);

void DrvVif_SetIntfMode(u32 nVifGroup, MHal_VIF_IntfMode_e mode);

MHal_VIF_IntfMode_e DrvVif_GetIntfMode(u32 nVifGroup);

void DrvVif_SetMultiplexMode(u32 nVifGroup, MHal_VIF_MultiplexMode_e mode);

void DrvVif_SetHdrMode(u32 nVifGroup, MHalHDRType_e mode);

MHalHDRType_e DrvVif_GetHdrMode(u32 nVifGroup);

void DrvVif_SetWorkMode(u32 nVifDev, MHal_VIF_WorkMode_e mode);

MHal_VIF_WorkMode_e DrvVif_GetWorkMode(u32 nVifDev);

s32 DrvVif_GetISR_MIPI_HDR(u32 u32VifChn);

s32 DrvVif_EnableInterrupt(VIF_CHANNEL_e ch, unsigned char en);

u32 DrvVif_ChnID2DevID(u32 nChnID);

u32 DrvVif_ChnID2PhyChn(u32 nChnID);

u32 DrvVif_GetDevIDBySNRPadID(u32 nSNRPadID);

s32 DrvVif_SNRPad2GroupID(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);

s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara);

u8 DrvVif_IsUseDefaultPadMap(void);

int DrvVif_GetSensorInputFmt(VIF_CHANNEL_e ch);

int DrvVif_GetWdmaInputFmt(int wdma_id);

s32 DrvVif_GetVifChnByPipe(MHal_VIF_PIPE u32VifPipe, MHal_VIF_CHN *u32VifChn);

s32 DrvVif_Dev2GroupID(u8 u8DevID, u8 *u8GroupID);

s32 DrvVif_Group2DevID(u8 u8GroupID, u8 *u8DevID);

void DrvVif_ResetTotalFrameCount(void);

u32 DrvVif_GetTotalFrameCount(VIF_CHANNEL_e ch);

#endif
