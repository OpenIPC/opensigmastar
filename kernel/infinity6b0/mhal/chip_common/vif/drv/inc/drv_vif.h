#ifndef _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../hal/infinity6b0/pub/vif_datatype.h"
#include "../pub/mhal_vif_datatype.h"

int DrvVif_SensorReset(unsigned int nSNRPadID, unsigned int ePOL);

int DrvVif_SensorPdwn(unsigned int nSNRPadID, unsigned int ePOL);

MHalHDRType_e DrvVif_GetHdrMode(MHal_VIF_DEV u32VifDev);

MHal_VIF_WorkMode_e DrvVif_GetWorkMode(MHal_VIF_DEV u32VifDev);

int DrvVif_FindNextDevID(unsigned int nDevID, unsigned int skip, unsigned int *outDevID, unsigned char *outPlaneID);

typedef struct
{
    long long unsigned int count64;
    unsigned int prev_count;
} VifnPTs;

typedef struct
{
    unsigned int nPhyBufAddrY_H;
    unsigned int nPhyBufAddrY_L;
    unsigned int nPhyBufAddrC_H;
    unsigned int nPhyBufAddrC_L;
    short unsigned int PitchY;
    short unsigned int PitchC;
    short unsigned int nCropX;
    short unsigned int nCropY;
    short unsigned int nCropW;
    short unsigned int nCropH;
    short unsigned int nHeightY;
    short unsigned int nHeightC;
    unsigned int size;
    long long unsigned int nPTS;
    unsigned int nMiPriv;
    long long unsigned int nFrameID;
    unsigned char nStatus;
    unsigned char eFieldType;
    unsigned char tag;
    unsigned char Padding[1];
} __attribute__((packed, aligned(4))) VifRingBufElm_mcu;

typedef struct
{
    unsigned char nEnable;
    unsigned char nReadIdx;
    unsigned char nWriteIdx;
    unsigned char pre_nReadIdx;
    unsigned int nFPS_bitMap;
    unsigned int nFrameStartCnt;
    unsigned int nFrameDoneCnt;
    unsigned int nFrameDoneSubCnt;
    unsigned int nDropFrameCnt;
    unsigned int eFieldIdErr;
    long long unsigned int nSensorCnt;
    VifRingBufElm_mcu data[8];
} __attribute__((packed, aligned(4))) VifRingBufShm_t;

typedef struct
{
    unsigned int u32FrameIntervalNs;
    unsigned int u32RisingCnt;
    unsigned int u32FallingCnt;
    unsigned int u32LineCntHit0;
    unsigned int u32LineCntHit1;
} VifIntInfo_t;

typedef enum
{
    VifInputMaskClientMI = 0,
    VifInputMaskClientSensorIF = 1,
} VifInputMaskClient_e;

int DrvVif_SetMclk(unsigned int nSNRPadID, unsigned char nOnOff, unsigned int nMclk);

int DrvVif_QueryMCLK(unsigned int nSNRPadID, unsigned int nMclk);

int DrvVif_Reset(void);

int DrvVif_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);

int DrvVif_DevEnable(MHal_VIF_DEV u32VifDev);

int DrvVif_DevDisable(MHal_VIF_DEV u32VifDev);

int DrvVif_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);

int DrvVif_ChnEnable(MHal_VIF_CHN u32VifChn);

int DrvVif_ChnDisable(MHal_VIF_CHN u32VifChn);

int DrvVif_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);

int DrvVif_SubChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_SubChnCfg_t *pstAttr);

int DrvVif_SubChnEnable(MHal_VIF_CHN u32VifChn);

int DrvVif_SubChnDisable(MHal_VIF_CHN u32VifChn);

int DrvVif_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);

int DrvVif_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo);

int DrvVif_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, unsigned int *pNumBuf);

int DrvVif_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);

int initialSHMRing(VifRingBufShm_t **ringbuf);

int DrvVifSetChnBaseAddr(void);

int DrvVif_CLK(void);

void DrvVif_SharedInputMaskInit(void);

void DrvVif_SharedInputMaskRelease(void);

int DrvVif_InputMaskFrameSync(unsigned int ch, unsigned int OnOff, VifInputMaskClient_e eClient);

int DrvVif_GetInputMask(unsigned int ch);

unsigned char DrvVif_TriggerMaskChange(void);

unsigned char DrvVif_ClearMaskChange(void);

unsigned char DrvVif_CheckMaskChange(void);

int DrvVif_CheckInputMask(unsigned int nPhyChn, unsigned int bMask);

void DrvVif_DoDmaLineCntCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifFrameStartCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifLineCntCb(VIF_CHANNEL_e ch);

void DrvVif_DoVifFrameEndCb(VIF_CHANNEL_e ch);

void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData);

void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData);

int DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData);

void DrvVif_CtxInit(void);

void DrvVif_Dev2SNRPadCtxInit(void);

void DrvVif_CtxDeInit(void);

int DrvVif_SetDefaultIntsMask(void);

int DrvVif_InputMask(unsigned int ch, unsigned int OnOff, VifInputMaskClient_e eClient);

unsigned char DrvVif_SetDev2SNRPadMap(unsigned char u8DevID, unsigned char u8SNRPadID, unsigned char u8PlaneID);

unsigned char DrvVif_SetUseDefaultPadMap(unsigned char u8UseDefault);

void DrvVif_SetMetaDataCnt(unsigned int nPhyChn, long long unsigned int counter);

int DrvVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);

int DrvVif_IntGet(VIF_CHANNEL_e ch, VifIntInfo_t *pInts);

#endif
