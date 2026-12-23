#ifndef _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../../hal/infinity6c/pub/vif_datatype.h"
#include "../pub/mhal_vif_datatype.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

int DrvVifSetIoPad(u32 nSNRPadID, VifBusType_e eBusType, u32 nPara);

s32 DrvVifSensorReset(u32 nSNRPadID, u32 eBusType, u32 ePOL);

s32 DrvVifSensorPdwn(u32 nSNRPadID, u32 eBusType, u32 ePOL);

s32 DrvVifFindNextDevId(u32 nVifDev, u32 *outDevID, u8 *outPlaneID);

typedef struct
{
    u64 count64;
    u32 prev_count;
} VifnPts_t;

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
    E_VIF_INPUT_MASK_CLIENT_MI = 0,
    E_VIF_INPUT_MASK_CLIENT_SENSORIF = 1,
} VifInputMaskClient_e;

typedef struct
{
    void *pEventCb[11];
    void *pEventData[11];
} VifEventCallBack_t;

typedef struct
{
    void *pEventCb[5];
    void *pEventData[5];
} VifFrameEventCallBack_t;

union MetaData
{
    u64 val;
    struct
    {
        u64 counter : 48;
        u64 channel : 8;
        u64 reserved : 8;
    };
};

struct DrvVifDev2SnrPad_s
{
    u8 snr_pad;
    u8 plane_id[4];
};

struct DrvVifDrvData_s
{
    VifEventCallBack_t stVifEventCb[12];
    VifFrameEventCallBack_t stVifFrameEventCb[4][1];
    MHal_VIF_IntfMode_e intf_mode[3];
    MHal_VIF_WorkMode_e work_mode[12];
    MHal_VIF_MultiplexMode_e multiplex_mode[3];
    MHalHDRType_e aeHdrMode[3];
    MHal_VIF_SyncAttr_t tSyncAttr[12];
    union MetaData meta_data[4];
    u8 wdma_done_data[12];
    ISPSCL_ISRCB_Handle wdma_done_isrcb_handle[12][3];
    u8 frame_end_data[12];
    ISPSCL_ISRCB_Handle isrcb_handle[12][3];
    u8 fifofull_isrcb_data[12];
    ISPSCL_ISRCB_Handle fifofull_isrcb_handle[12];
    struct DrvVifDev2SnrPad_s astDrvVifDev2SnrPadMap[3];
    u8 VifChnStatus[12];
    u8 Pipe2VCMux[4];
    u8 FifoMux2VifConnectStatus[4];
    u8 IspChnRemap[12];
    u8 Pipe2PortStatus[4][1];
    u16 Vif_Min_Height[3];
    u8 Vif_SkipStartFrame[12];
    u8 Vif_StreamMask[12];
    volatile u8 FifoFullDropFlag[12];
    volatile u8 WdmaResetDoneFlag[12];
    u32 u32HdrPipe[4];
    u32 VifMIPIChnStatus[12];
    VIFChnParam_t stVIFChnInfo[12];
    u8 Bt656MappingDev[3];
    u8 u8VifPatternMode[3];
    MHalFrameScanMode_e eFrameScanMode[3];
};

typedef struct DrvVifDrvData_s DrvVifContext_t;

s32 DrvVifSetMclk(u32 nSNRPadID, u32 eBusType, u8 nOnOff, u32 nMclk);

s32 DrvVifGetChnImageInfo(u32 nVifChn, u32 *width, u32 *height);

s32 DrvVifGroupSetConfigBt656(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);

s32 DrvVifGroupSetConfigBt1120(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);

s32 DrvVifGroupSetConfigParallel(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);

s32 DrvVifGroupSetConfigMipi(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);

s32 DrvVifGroupEnable(u32 group);

s32 DrvVifGroupDisable(u32 group);

s32 DrvVifDevSetConfigBt656(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

s32 DrvVifDevSetConfigParallel(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

s32 DrvVifDevSetConfigMipi(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);

s32 DrvVifDevEnable(u32 nVifDev);

s32 DrvVifDevDisable(MHal_VIF_CHN nVifDev);

s32 DrvVifPipeSetConfig(u32 nVifDev, u32 nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);

s32 DrvVifPortSetConfigBt656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);

s32 DrvVifPortSetConfigParallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);

s32 DrvVifPortSetConfigMipi(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);

s32 DrvVifGetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe);

s32 DrvVifGetPhyChnByPipe(u32 u32VifPipe, u32 *u32PhyChn);

u8 DrvVifGetPhyChnStatus(MHal_VIF_PHY u32PhyChn);

s32 DrvVifSetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, u32 Enbale);

u8 DrvVifGetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort);

s32 DrvVifPortStatQuery(u32 nVifPipe, u32 nVifPort, MHal_VIF_PortStat_t *pstStat);

s32 DrvVifSetSkipStartFrame(u32 nVifDev, u32 enable);

u8 DrvVifGetSkipStartFrame(u32 nVifDev);

u8 DrvVifGetStreamMask(u32 nVifDev);

u32 DrvVifGetHdrPipe(u32 u32VifPipe);

s32 DrvVifSetChnBaseAddr(void);

void DrvVifSharedInputMaskInit(void);

void DrvVifSharedInputMaskRelease(void);

s32 DrvVifInputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

s32 DrvVifGetInputMask(u32 ch);

u8 DrvVifTriggerMaskChange(u32 ch);

u8 DrvVifClearMaskChange(u32 ch);

u8 DrvVifCheckMaskChange(u32 ch);

s32 DrvVifCheckMaskStatus(u32 nPhyChn);

s32 DrvVifCheckInputMask(u32 nPhyChn, u32 bMask);

s32 DrvVifRegisterEventCb(u32 nVifDev, VifEventCbType_e eEvent, void *CallBack, u32 nParam, void *pPrivateData);

s32 DrvVifRegisterFrameEventCb(u32 u32PipeId, u32 u32PortId, VifFrameEventCbType_e eEvent, void *CallBack, u32 nParam, void *pPrivateData);

void DrvVifRunEventCb(u32 nVifDev, VifEventCbType_e eEvent);

void DrvVifRunFrameEventCb(u32 u32VifPipe, u32 u32PortId, VifFrameEventCbType_e eEvent);

void DrvVifCtxInit(void);

void DrvVifDev2SnrPadCtxInit(void);

s32 DrvVifSetDefaultIntsMask(void);

s32 DrvVifSetDefaultFifoConfig(void);

s32 DrvVifSetDefaultPipeConfig(void);

s32 DrvVifInputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);

s32 DrvVifLineCnt1(VifChannel_e ch, u32 linecnt);

u32 DrvVifGetDev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);

s32 DrvVifDev2ChnId(u8 u8DevID, u8 *u8ChnID);

u64 DrvVifGetSensorFrmCnt64(u32 u32Pipe);

void DrvVifSetMetaDataCnt(u32 u32Pipe, u64 u64Counter);

int DrvVifShowInfo(VifChannel_e ch, char *sBuf, unsigned int nStrLen);

int DrvVifGetInfo(VifChannel_e ch, HalVifInfo_t *pHalInfo);

int DrvVifIntGet(VifChannel_e ch, VifIntInfo_t *pInts);

void DrvVifSetIntfMode(u32 nVifGroup, MHal_VIF_IntfMode_e mode);

MHal_VIF_IntfMode_e DrvVifGetIntfMode(u32 nVifGroup);

void DrvVifSetMultiplexMode(u32 nVifGroup, MHal_VIF_MultiplexMode_e mode);

void DrvVifSetHdrMode(u32 nVifGroup, MHalHDRType_e mode);

MHalHDRType_e DrvVifGetHdrMode(u32 nVifGroup);

void DrvVifSetWorkMode(u32 nVifDev, MHal_VIF_WorkMode_e mode);

MHal_VIF_WorkMode_e DrvVifGetWorkMode(u32 nVifDev);

s32 DrvVifGetIsrMipiHdr(u32 u32VifChn);

DrvVifContext_t *DrvVifGetCtx(void);

u32 DrvVif_DevSelectAFifo(int nVifDev, int FifoID, bool IsMerged);

u32 DrvVif_DevGetAFifoID(u32 nVifDev);

u32 DrvVif_GetAFifoMergeStatus(u32 AFifoID, MHal_VIF_FIFO_Info_t *FifoInfo);

s32 DrvVifPatGenCfg(u32 u32Group, VifPatGenCfg_t *ptPatGenCfg, VifOnOff_e eOnOff);

s32 DrvVifDataGenEnable(u32 u32Group, VifOnOff_e Enable);

void DrvVifSetFifoFullDrop(u32 u32VifDev, u8 u8Value);

u8 DrvVifGetFifoFullDrop(u32 u32VifDev);

void DrvVifSetWdmaResetDone(u32 u32VifDev, u8 u8Value);

u8 DrvVifGetWdmaResetDone(u32 u32VifDev);

int DrvVifSetExternalConfig(int u32SnrPad, int eHwClass, MHal_ExternalConfig_u *puExtCfg);

u32 DrvVif_GetRealTimePipeSourceInfo(u32 nVifPipe);

#endif
