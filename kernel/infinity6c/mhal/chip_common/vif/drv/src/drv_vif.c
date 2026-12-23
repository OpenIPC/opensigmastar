#include "cam_os_wrapper.h"
#include "../inc/vif_common.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/infinity6c/pub/vif_datatype.h"
#include "../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../inc/drv_vif.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/infinity6c/pub/hal_isp_vif.h"
#include "../pub/drv_isp_vif.h"
#include "../../hal/infinity6c/pub/hal_vif.h"
#include "../../hal/infinity6c/pub/hal_ispscl_vif.h"

extern bool g_bDualSnrRealMode;
extern VifPadConfig_t g_astVifSnrPadMode[20];
extern u32 g_au32SnrGpioPuse[1];
void DrvVifWdmaDoneCb(void *data, void *pDevId);
void DrvVifWdmaLineCntCb(void *data, void *pDevId);
void DrvVifWdmaFrameStartCb(void *data, void *pDevId);

void DrvVifCtxInit(void);
inline DrvVifContext_t *DrvVifGetCtx(void);
void DrvVifDev2SnrPadCtxInit(void);
void DrvVifSetMetaDataCnt(u32 u32Pipe, u64 u64Counter);
u64 DrvVifGetSensorFrmCnt64(u32 u32Pipe);
u8 DrvVifSetDev2SnrPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId);
u32 DrvVifGetDev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);
u32 DrvVifChnId2DevId(u32 nChnID);
u32 DrvVifGetDevIdBySnrPadId(u32 nSNRPadID);
s32 DrvVifSnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);
s32 DrvVifDev2GroupId(u8 u8DevID, u8 *u8GroupID);
s32 DrvVifGroup2DevId(u8 u8GroupID, u8 *u8DevID);
s32 DrvVifDev2ChnId(u8 u8DevID, u8 *u8ChnID);
void DrvVifISRCBFifoFullCb(void *data, void *pCoreId);
inline void DrvVifSetFifoFullDrop(u32 u32VifDev, u8 u8Value);
inline u8 DrvVifGetFifoFullDrop(u32 u32VifDev);
void DrvVifSetWdmaResetDone(u32 u32VifDev, u8 u8Value);
inline u8 DrvVifGetWdmaResetDone(u32 u32VifDev);
s32 DrvVifRegisterEventCb(u32 nVifDev, VifEventCbType_e eEvent, void *CallBack, u32 nParam, void *pPrivateData);
s32 DrvVifRegisterFrameEventCb(u32 u32PipeId, u32 u32PortId, VifFrameEventCbType_e eEvent, void *CallBack, u32 nParam, void *pPrivateData);
s32 DrvVifUnRegisterFrameEventCb(u32 u32PipeId, u32 u32PortId);
inline void DrvVifSetHdrPipe(u32 u32VifPipe, u32 u32Value);
u32 DrvVifGetHdrPipe(u32 u32VifPipe);
inline void DrvVifRunEventCb(u32 nVifDev, VifEventCbType_e eEvent);
void DrvVifRunFrameEventCb(u32 u32VifPipe, u32 u32PortId, VifFrameEventCbType_e eEvent);
void DrvVifSetIntfMode(u32 nVifGroup, MHal_VIF_IntfMode_e mode);
inline MHal_VIF_IntfMode_e DrvVifGetIntfMode(u32 nVifGroup);
void DrvVifSetWorkMode(u32 nVifDev, MHal_VIF_WorkMode_e mode);
inline MHal_VIF_WorkMode_e DrvVifGetWorkMode(u32 nVifDev);
void DrvVifSetMultiplexMode(u32 nVifGroup, MHal_VIF_MultiplexMode_e mode);
inline MHal_VIF_MultiplexMode_e DrvVifGetMultiplexMode(u32 nVifGroup);
void DrvVifSetHdrMode(u32 nVifGroup, MHalHDRType_e mode);
inline MHalHDRType_e DrvVifGetHdrMode(u32 nVifGroup);
s32 DrvVifGroupSetConfigBt1120(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);
s32 DrvVifGroupSetConfigBt656(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);
s32 DrvVifGroupSetConfigParallel(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);
s32 DrvVifSensorReset(u32 nSNRPadID, u32 eBusType, u32 ePOL);
s32 DrvVifSensorPdwn(u32 nSNRPadID, u32 eBusType, u32 ePOL);
s32 DrvVifSetMclk(u32 nSNRPadID, u32 eBusType, u8 nOnOff, u32 nMclk);
s32 DrvVifQueryMclk(u32 nSNRPadID, u32 nMclk);
s32 DrvVifFindNextDevId(u32 nVifDev, u32 *outDevID, u8 *outPlaneID);
s32 DrvVifGroupSetConfigMipi(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);
s32 DrvVifGroupEnable(u32 group);
inline s32 DrvVifSetChnImageInfo(u32 nVifChn, u32 width, u32 height);
inline s32 DrvVifGetChnImageInfo(u32 nVifChn, u32 *width, u32 *height);
s32 DrvVifGroupDisable(u32 group);
s32 DrvVifDevSetConfigBt656(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVifDevSetConfigParallel(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVifDevSetConfigMipi(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVifDevEnable(u32 nVifDev);
s32 DrvVifDevDisable(MHal_VIF_CHN nVifDev);
s32 DrvVifPortStatQuery(u32 nVifPipe, u32 nVifPort, MHal_VIF_PortStat_t *pstStat);
s32 DrvVifPipeSetConfig(u32 nVifDev, u32 nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);
s32 DrvVifGetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe);
inline s32 DrvVifSetPhyChn2Pipe(u32 u32PhyChn, u32 u32VifPipe);
inline s32 DrvVifGetPhyChnByPipe(u32 u32VifPipe, u32 *u32PhyChn);
s32 DrvVifGetVifChnByPipe(MHal_VIF_PIPE u32VifPipe, MHal_VIF_CHN *u32VifChn);
inline s32 DrvVifSetPhyChnStatus(MHal_VIF_PHY u32PhyChn, u8 u8Enbale);
u8 DrvVifGetPhyChnStatus(MHal_VIF_PHY u32PhyChn);
s32 DrvVifSetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, u32 Enbale);
u8 DrvVifGetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort);
s32 DrvVifSetSkipStartFrame(u32 nVifDev, u32 enable);
u8 DrvVifGetSkipStartFrame(u32 nVifDev);
inline s32 DrvVifSetStreamMask(u32 nVifDev, u32 mask);
u8 DrvVifGetStreamMask(u32 nVifDev);
s32 DrvVifPortDisableBt656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVifPortSetConfigBt656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVifPortDisableParallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVifPortSetConfigParallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
inline void DrvVifSetIsrMipiHdr(u32 u32VifChn, u8 enable);
s32 DrvVifGetIsrMipiHdr(u32 u32VifChn);
s32 DrvVifPortDisableMipi(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVifPortSetConfigMipi(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVifPatGenCfg(u32 u32Group, VifPatGenCfg_t *ptPatGenCfg, VifOnOff_e eOnOff);
s32 DrvVifDataGenEnable(u32 u32Group, VifOnOff_e Enable);
s32 DrvVifLineCnt1(VifChannel_e ch, u32 linecnt);
s32 DrvVifSetDefaultIntsMask(void);
s32 DrvVifSetDefaultFifoConfig(void);
s32 DrvVifSetDefaultPipeConfig(void);
s32 DrvVifSetChnBaseAddr(void);
void DrvVifSharedInputMaskInit(void);
void DrvVifSharedInputMaskRelease(void);
static s32 _DrvVifSharedInputMaskCtrl(VifChannel_e ch, u32 OnOff, VifInputMaskClient_e eClient);
s32 DrvVifInputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);
s32 DrvVifInputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);
s32 DrvVifGetInputMask(u32 ch);
u8 DrvVifTriggerMaskChange(u32 ch);
u8 DrvVifClearMaskChange(u32 ch);
u8 DrvVifCheckMaskChange(u32 ch);
s32 DrvVifCheckMaskStatus(u32 nPhyChn);
s32 DrvVifCheckInputMask(u32 nPhyChn, u32 bMask);
int DrvVifSetIoPad(u32 nSNRPadID, VifBusType_e eBusType, u32 nPara);
int DrvVifShowInfo(VifChannel_e ch, char *sBuf, unsigned int nStrLen);
int DrvVifGetInfo(VifChannel_e ch, HalVifInfo_t *pHalInfo);
int DrvVifGetSensorInputFmt(VifChannel_e ch);
u32 DrvVif_DevSelectAFifo(int nVifDev, int FifoID, bool IsMerged);
u32 DrvVif_DevGetAFifoID(u32 nVifDev);
u32 DrvVif_GetAFifoMergeStatus(u32 AFifoID, MHal_VIF_FIFO_Info_t *FifoInfo);
u32 DrvVif_GetRealTimePipeSourceInfo(u32 nVifPipe);
u32 DrvVifDualSnrRTEnablePwm(bool *PwmOnOff);
u32 DrvVifDualSnrRTGetPad(u32 *SnrPadID0, u32 *SnrPadID1);
u32 DrvVifDualSnrRTGetPwmPin(u32 *PwmPin);
u32 DrvVifDualSnrRTGetPwmSync(bool *IsSyncEn, u32 *Snr0Pol, u32 *Snr1Pol);
u32 DrvVifDualSnrRTConfigPwm(u32 *BaseClock, u32 *HiDuty, u32 *LoDuty);
int DrvVifSetExternalConfig(int u32SnrPad, int eHwClass, MHal_ExternalConfig_u *puExtCfg);

static u32 g_au32SwVifMask[12];

static u32 g_au32TriggerMaskChange[12];

VifnPts_t g_astVifPts[4];

const u32 au32FpsBitMaskArray[] = {0xFFFFFFFF, 0x55555555, 0x11111111, 0x01010101, 0x77777777, 0x00000000};

DrvVifContext_t g_stVifDrvCtx;

int sensorswitch;

void DrvVifCtxInit(void)
{
    u32 i;
    u32 j;

    for (i = 0; i < E_VIF_CHANNEL_NUM; i++)
    {
        g_stVifDrvCtx.VifChnStatus[i] = 0;
        g_stVifDrvCtx.stVIFChnInfo[i].uCrop_W = 0;
        g_stVifDrvCtx.stVIFChnInfo[i].uCrop_H = 0;
        g_stVifDrvCtx.Vif_SkipStartFrame[i] = 0;
        g_stVifDrvCtx.Vif_StreamMask[i] = 1;
        g_stVifDrvCtx.VifMIPIChnStatus[i] = 0;
        g_stVifDrvCtx.FifoFullDropFlag[i] = 0;
        g_stVifDrvCtx.work_mode[i] = E_MHAL_VIF_WORK_MODE_MAX;
    }

    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 1; j++)
        {
            g_stVifDrvCtx.Pipe2PortStatus[i][j] = 0;
        }

        g_stVifDrvCtx.Pipe2VCMux[i] = 0xFF;
        g_stVifDrvCtx.meta_data[i].val = 0;
    }

    for (i = 0; i < 3; i++)
    {
        g_stVifDrvCtx.intf_mode[i] = E_MHAL_VIF_MODE_MAX;
        g_stVifDrvCtx.Vif_Min_Height[i] = 2160;
        g_stVifDrvCtx.Bt656MappingDev[i] = 0xFF;
        g_stVifDrvCtx.u8VifPatternMode[i] = 0;
    }

    for (i = 0; i < E_VIF_CHANNEL_NUM; i++)
    {
        g_stVifDrvCtx.IspChnRemap[i] = 0xFF;
    }

    memset(g_stVifDrvCtx.stVifEventCb, 0, sizeof(g_stVifDrvCtx.stVifEventCb));
    memset(g_stVifDrvCtx.stVifFrameEventCb, 0, sizeof(g_stVifDrvCtx.stVifFrameEventCb));
    memset(g_au32SwVifMask, 0, sizeof(g_au32SwVifMask));
}

inline DrvVifContext_t *DrvVifGetCtx(void)
{
    return &g_stVifDrvCtx;
}

void DrvVifDev2SnrPadCtxInit(void)
{
    u32 i;
    u32 j;

    for (i = 0; i < 3; i++)
    {
        g_stVifDrvCtx.astDrvVifDev2SnrPadMap[i].snr_pad = 0xFF;

        for (j = 0; j < 4; j++)
        {
            g_stVifDrvCtx.astDrvVifDev2SnrPadMap[i].plane_id[j] = 0xFF;
        }
    }
}

void DrvVifSetMetaDataCnt(u32 u32Pipe, u64 u64Counter)
{
    u32 u32ChnId;
    u32 u32PhyChn;

    DrvVifGetPhyChnByPipe(u32Pipe % 4, &u32PhyChn);

    if (HalVifPhyChn2ChnId(u32PhyChn, &u32ChnId) == 0)
    {
        g_stVifDrvCtx.meta_data[u32Pipe].counter = u64Counter;
        g_stVifDrvCtx.meta_data[u32Pipe].channel = u32ChnId;
    }
}

u64 DrvVifGetSensorFrmCnt64(u32 u32Pipe)
{
    if (u32Pipe >= 4)
    {
        return 0;
    }

    return g_stVifDrvCtx.meta_data[u32Pipe].counter;
}
EXPORT_SYMBOL(DrvVifGetSensorFrmCnt64);

u8 DrvVifSetDev2SnrPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId)
{
    g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nVifGroup].snr_pad = nSnrPad;
    g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nVifGroup].plane_id[nVifDev % 4] = nPlaneId;

    return 0;
}
EXPORT_SYMBOL(DrvVifSetDev2SnrPadMap);

u32 DrvVifGetDev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId)
{
    u32 ret = 0;
    u32 nVifSubDev = nVifDev % 4;

    if (g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nVifGroup].snr_pad != 0xFF)
    {
        *nSnrPad = g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nVifGroup].snr_pad;
        *nPlaneId = g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nVifGroup].plane_id[nVifSubDev];
    }
    else
    {
        *nSnrPad = 0xFF;
        *nPlaneId = 0xFF;
        ret = -2;
    }

    return ret;
}
EXPORT_SYMBOL(DrvVifGetDev2SnrPadId);

u32 DrvVifChnId2DevId(u32 nChnID)
{
    u32 nDevID;
    u32 nNewDevID;

    if (sensorswitch == 1)
    {
        nNewDevID = g_stVifDrvCtx.IspChnRemap[nChnID];
        return nNewDevID;
    }

    if (HalVifChnID2DevId(nChnID, &nDevID) != 0)
    {
        return 0;
    }

    return nDevID;
}
EXPORT_SYMBOL(DrvVifChnId2DevId);

u32 DrvVifGetDevIdBySnrPadId(u32 nSNRPadID)
{
    u32 nDevID;

    if (HalVifGetDevIdBySnrPadId(nSNRPadID, &nDevID) != 0)
    {
        return 0xFF;
    }

    return nDevID;
}
EXPORT_SYMBOL(DrvVifGetDevIdBySnrPadId);

s32 DrvVifSnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID)
{
    u32 nGroupID;

    for (nGroupID = 0; nGroupID < 3; nGroupID++)
    {
        if (g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nGroupID].snr_pad == u8SNRPadID)
        {
            *u8GroupID = nGroupID;

            if (u8PlaneID)
            {
                *u8PlaneID = g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nGroupID].plane_id[0];
            }

            return 0;
        }
    }

    *u8GroupID = 0xFF;

    if (u8PlaneID)
    {
        *u8PlaneID = 0xFF;
    }

    return -1;
}
EXPORT_SYMBOL(DrvVifSnrPad2GroupId);

s32 DrvVifDev2GroupId(u8 u8DevID, u8 *u8GroupID)
{
    u32 nGroupID;

    if (HalVifDevId2GroupId(u8DevID, &nGroupID) != 0)
    {
        return -1;
    }

    *u8GroupID = nGroupID;

    return 0;
}
EXPORT_SYMBOL(DrvVifDev2GroupId);

s32 DrvVifGroup2DevId(u8 u8GroupID, u8 *u8DevID)
{
    u32 nDevID;

    if (HalVifGroupId2DevId(u8GroupID, &nDevID) != 0)
    {
        return -1;
    }

    *u8DevID = nDevID;

    return 0;
}
EXPORT_SYMBOL(DrvVifGroup2DevId);

s32 DrvVifDev2ChnId(u8 u8DevID, u8 *u8ChnID)
{
    u32 nChnID;

    if (HalVifDevId2ChnId(u8DevID, &nChnID) != 0)
    {
        return -1;
    }

    *u8ChnID = nChnID;

    return 0;
}
EXPORT_SYMBOL(DrvVifDev2ChnId);

void DrvVifISRCBFifoFullCb(void *data, void *pCoreId)
{
    u32 nVifDev = *(u8 *)data;

    if (DrvVifGetFifoFullDrop(nVifDev))
    {
        if (DrvVifGetWdmaResetDone(nVifDev))
        {
            DrvVifSetFifoFullDrop(nVifDev, 0);
        }
    }
    else
    {
        DrvVifSetFifoFullDrop(nVifDev, 1);
        DrvVifRunEventCb(nVifDev, E_VIF_EVENT_FIFO_FULL_CB);
    }
}

inline void DrvVifSetFifoFullDrop(u32 u32VifDev, u8 u8Value)
{
    g_stVifDrvCtx.FifoFullDropFlag[u32VifDev] = u8Value;
}

inline u8 DrvVifGetFifoFullDrop(u32 u32VifDev)
{
    return g_stVifDrvCtx.FifoFullDropFlag[u32VifDev];
}

void DrvVifSetWdmaResetDone(u32 u32VifDev, u8 u8Value)
{
    g_stVifDrvCtx.WdmaResetDoneFlag[u32VifDev] = u8Value;
}

inline u8 DrvVifGetWdmaResetDone(u32 u32VifDev)
{
    return g_stVifDrvCtx.WdmaResetDoneFlag[u32VifDev];
}

s32 DrvVifRegisterEventCb(u32 nVifDev, VifEventCbType_e eEvent, void *CallBack, u32 nParam, void *pPrivateData)
{
    DrvVifContext_t *pDrvVifCtx = DrvVifGetCtx();

    pDrvVifCtx->stVifEventCb[nVifDev].pEventCb[eEvent] = CallBack;
    pDrvVifCtx->stVifEventCb[nVifDev].pEventData[eEvent] = pPrivateData;

    return 0;
}

s32 DrvVifRegisterFrameEventCb(u32 u32PipeId, u32 u32PortId, VifFrameEventCbType_e eEvent, void *CallBack, u32 nParam, void *pPrivateData)
{
    DrvVifContext_t *pDrvVifCtx = DrvVifGetCtx();

    pDrvVifCtx->stVifFrameEventCb[u32PipeId][u32PortId].pEventCb[eEvent] = CallBack;
    pDrvVifCtx->stVifFrameEventCb[u32PipeId][u32PortId].pEventData[eEvent] = pPrivateData;

    return 0;
}

s32 DrvVifUnRegisterFrameEventCb(u32 u32PipeId, u32 u32PortId)
{
    memset(g_stVifDrvCtx.stVifFrameEventCb[u32PipeId][u32PortId].pEventCb, 0, sizeof(g_stVifDrvCtx.stVifFrameEventCb[u32PipeId][u32PortId].pEventCb));
    memset(g_stVifDrvCtx.stVifFrameEventCb[u32PipeId][u32PortId].pEventData, 0, sizeof(g_stVifDrvCtx.stVifFrameEventCb[u32PipeId][u32PortId].pEventData));

    return 0;
}

inline void DrvVifSetHdrPipe(u32 u32VifPipe, u32 u32Value)
{
    g_stVifDrvCtx.u32HdrPipe[u32VifPipe] = u32Value;
}

u32 DrvVifGetHdrPipe(u32 u32VifPipe)
{
    return g_stVifDrvCtx.u32HdrPipe[u32VifPipe];
}

inline void DrvVifRunEventCb(u32 nVifDev, VifEventCbType_e eEvent)
{
    DrvVifContext_t *pDrvVifCtx = DrvVifGetCtx();
    MHal_VIF_EventCallback_fp fpMhalCb;
    void *pData;

    if (eEvent >= E_VIF_EVENT_CB_NUM || nVifDev >= E_VIF_CHANNEL_NUM)
    {
        return;
    }

    fpMhalCb = pDrvVifCtx->stVifEventCb[nVifDev].pEventCb[eEvent];
    pData = pDrvVifCtx->stVifEventCb[nVifDev].pEventData[eEvent];

    if (fpMhalCb == NULL)
    {
        return;
    }

    switch (eEvent)
    {
        case E_VIF_EVENT_FRAME_START_INT_CB:
            fpMhalCb(nVifDev, E_VIF_EVENT_FRAME_START, NULL, pData);
            break;
        case E_VIF_EVENT_FRAME_END_INT_CB:
            fpMhalCb(nVifDev, E_VIF_EVENT_FRAME_END, NULL, pData);
            break;
        case E_VIF_EVENT_LINE_CNT0_INT_CB:
            fpMhalCb(nVifDev, E_VIF_EVENT_LINE_COUNT_HIT0, NULL, pData);
            break;
        case E_VIF_EVENT_LINE_CNT1_INT_CB:
            fpMhalCb(nVifDev, E_VIF_EVENT_LINE_COUNT_HIT1, NULL, pData);
            break;
        case E_VIF_EVENT_FIFO_FULL_CB:
            fpMhalCb(nVifDev, E_VIF_EVENT_FIFO_FULL, NULL, pData);
            break;
        default:
            break;
    }
}

void DrvVifRunFrameEventCb(u32 u32VifPipe, u32 u32PortId, VifFrameEventCbType_e eEvent)
{
    DrvVifContext_t *pDrvVifCtx = DrvVifGetCtx();
    MHal_VIF_FrameEventCallback_fp fpMhalCb;
    void *pData;

    if (eEvent >= E_VIF_FRAME_EVENT_CB_NUM || u32VifPipe >= 4 || u32PortId >= 1)
    {
        return;
    }

    fpMhalCb = pDrvVifCtx->stVifFrameEventCb[u32VifPipe][u32PortId].pEventCb[eEvent];
    pData = pDrvVifCtx->stVifFrameEventCb[u32VifPipe][u32PortId].pEventData[eEvent];

    if (fpMhalCb == NULL)
    {
        return;
    }

    switch (eEvent)
    {
        case E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE_CB:
            fpMhalCb(u32VifPipe, u32PortId, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE, pData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC_CB:
            fpMhalCb(u32VifPipe, u32PortId, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC, pData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_FRAME_START_CB:
            fpMhalCb(u32VifPipe, u32PortId, E_VIF_FRAME_EVENT_WDMA_FRAME_START, pData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_DONE_CB:
            fpMhalCb(u32VifPipe, u32PortId, E_VIF_FRAME_EVENT_WDMA_DONE, pData);
            break;
        case E_VIF_FRAME_EVENT_WDMA_LINE_CNT_CB:
            fpMhalCb(u32VifPipe, u32PortId, E_VIF_FRAME_EVENT_WDMA_LINE_CNT, pData);
            break;
        default:
            break;
    }
}

void DrvVifSetIntfMode(u32 nVifGroup, MHal_VIF_IntfMode_e mode)
{
    g_stVifDrvCtx.intf_mode[nVifGroup] = mode;
}

inline MHal_VIF_IntfMode_e DrvVifGetIntfMode(u32 nVifGroup)
{
    return g_stVifDrvCtx.intf_mode[nVifGroup];
}

void DrvVifSetWorkMode(u32 nVifDev, MHal_VIF_WorkMode_e mode)
{
    g_stVifDrvCtx.work_mode[nVifDev] = mode;
}

inline MHal_VIF_WorkMode_e DrvVifGetWorkMode(u32 nVifDev)
{
    return g_stVifDrvCtx.work_mode[nVifDev];
}

void DrvVifSetMultiplexMode(u32 nVifGroup, MHal_VIF_MultiplexMode_e mode)
{
    g_stVifDrvCtx.multiplex_mode[nVifGroup] = mode;
}

inline MHal_VIF_MultiplexMode_e DrvVifGetMultiplexMode(u32 nVifGroup)
{
    return g_stVifDrvCtx.multiplex_mode[nVifGroup];
}

void DrvVifSetHdrMode(u32 nVifGroup, MHalHDRType_e mode)
{
    g_stVifDrvCtx.aeHdrMode[nVifGroup] = mode;
}

inline MHalHDRType_e DrvVifGetHdrMode(u32 nVifGroup)
{
    return g_stVifDrvCtx.aeHdrMode[nVifGroup];
}
EXPORT_SYMBOL(DrvVifGetHdrMode);

s32 DrvVifGroupSetConfigBt1120(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr)
{
    return 0;
}

s32 DrvVifGroupSetConfigBt656(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr)
{
    u32 nSNRPADID;
    VifChannel_e ch = group * 4;

    HalVifItuSetPadEnable(group, E_VIF_ENABLE);
    HalVifItuTdmConfig(group, (VifBt656ChannelMode_e)pstGroupAttr->eMultiplexMode, (VifBt656ClkEdge_e)pstGroupAttr->eClkEdge);
    HalVifItuTdmEnable(group, E_VIF_ENABLE);
    HalVifGetSnrPadIdByGroupId(group, &nSNRPADID);
    DrvVifSetIoPad(nSNRPADID, E_VIF_BUS_TYPE_BT656, 0);
    HalVifFifoVcEnable(group, 0);
    HalVifBt656PclkSrc(group);
    HalVifIfStatusReset(ch, E_VIF_DISABLE);
    HalVifSelectSource(ch, E_VIF_CH_SRC_BT656);
    HalVifBt656InputSelect(ch, 0);
    HalVifSensorBitSwap(ch, E_VIF_DISABLE);
    HalVifSensorHsyncPolarityBt656(ch, E_VIF_SENSOR_POLARITY_LOW_ACTIVE);
    HalVifSensorVsyncPolarityBt656(ch, E_VIF_SENSOR_POLARITY_LOW_ACTIVE);
    HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_YUV422);
    HalVifSensorHsDly(ch, E_VIF_SENSOR_HS_FALLING_EDGE);
    HalVifBt656ChannelDetectEnable(ch, E_VIF_ENABLE);
    HalVifBt656VsDelay(ch, E_VIF_BT656_VSYNC_DELAY_BT656);
    HalVifBt656HorizontalCropSize(ch, 0xFFFF);

    return 0;
}

s32 DrvVifGroupSetConfigParallel(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr)
{
    HalVifFifoVcEnable(group, 0);

    return 0;
}

s32 DrvVifSensorReset(u32 nSNRPadID, u32 eBusType, u32 ePOL)
{
    u32 nChn;

    if (HalVifGetChnBySnrPadId(nSNRPadID, &nChn) != 0)
    {
        return -1;
    }

    HalVifSensorReset(nChn, eBusType, ePOL ? E_VIF_DISABLE : E_VIF_ENABLE);

    return 0;
}
EXPORT_SYMBOL(DrvVifSensorReset);

s32 DrvVifSensorPdwn(u32 nSNRPadID, u32 eBusType, u32 ePOL)
{
    u32 nChn;

    if (HalVifGetChnBySnrPadId(nSNRPadID, &nChn) != 0)
    {
        return -1;
    }

    HalVifSensorPowerDown(nChn, eBusType, ePOL ? E_VIF_DISABLE : E_VIF_ENABLE);

    return 0;
}
EXPORT_SYMBOL(DrvVifSensorPdwn);

s32 DrvVifSetMclk(u32 nSNRPadID, u32 eBusType, u8 nOnOff, u32 nMclk)
{
    if (nOnOff)
    {
        HalVifSetMclk(nSNRPadID, eBusType, 0, nMclk);
    }
    else
    {
        HalVifSetMclk(nSNRPadID, eBusType, 1, 0);
    }

    return 0;
}
EXPORT_SYMBOL(DrvVifSetMclk);

s32 DrvVifQueryMclk(u32 nSNRPadID, u32 nMclk)
{
    return HalVifQueryMclk(nSNRPadID, nMclk);
}
EXPORT_SYMBOL(DrvVifQueryMclk);

s32 DrvVifFindNextDevId(u32 nVifDev, u32 *outDevID, u8 *outPlaneID)
{
    u32 nVifGroup;

    HalVifDevId2GroupId(nVifDev, &nVifGroup);
    *outDevID = nVifDev % 4;

    if (*outDevID < 3)
    {
        *outPlaneID = g_stVifDrvCtx.astDrvVifDev2SnrPadMap[nVifGroup].plane_id[*outDevID + 1];
        *outDevID = nVifDev + 1;

        return 0;
    }

    *outDevID = 0xFF;
    *outPlaneID = 0xFF;

    return -2;
}

s32 DrvVifGroupSetConfigMipi(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc)
{
    HalVifFifoVcEnable(group, 1);

    return 0;
}

s32 DrvVifGroupEnable(u32 group)
{
    u32 ret = 0;
    VifChannel_e ch = group * 4;

    switch (DrvVifGetIntfMode(group))
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            HalVifSensorSwReset(ch, E_VIF_ENABLE);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            break;
        default:
            ret = -1;
            break;
    }

    HalVifSensorChannelEnable(ch, E_VIF_ENABLE);

    return ret;
}

inline s32 DrvVifSetChnImageInfo(u32 nVifChn, u32 width, u32 height)
{
    if (nVifChn >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    g_stVifDrvCtx.stVIFChnInfo[nVifChn].uCrop_W = width;
    g_stVifDrvCtx.stVIFChnInfo[nVifChn].uCrop_H = height;

    return 0;
}

inline s32 DrvVifGetChnImageInfo(u32 nVifChn, u32 *width, u32 *height)
{
    *width = g_stVifDrvCtx.stVIFChnInfo[nVifChn].uCrop_W;
    *height = g_stVifDrvCtx.stVIFChnInfo[nVifChn].uCrop_H;

    return 0;
}

s32 DrvVifGroupDisable(u32 group)
{
    MHal_VIF_IntfMode_e eIntfMode;
    VifChannel_e ch = group * 4;
    u32 i;

    if (group >= 3)
    {
        return -1;
    }

    eIntfMode = DrvVifGetIntfMode(group);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            HalVifSensorSwReset(ch, E_VIF_DISABLE);

            for (i = ch; i <= ch + 3; i++)
            {
                g_stVifDrvCtx.stVIFChnInfo[i].uCrop_W = 0;
                g_stVifDrvCtx.stVIFChnInfo[i].uCrop_H = 0;
            }

            g_stVifDrvCtx.Vif_Min_Height[group] = 2160;
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            HalVifSensorChannelEnable(ch, E_VIF_DISABLE);
            HalVifSensorSwReset(ch, E_VIF_DISABLE);
            break;
        default:
            break;
    }

    HalVifSensorChannelEnable(ch, E_VIF_DISABLE);
    HalVifFifoVcEnable(group, 0);

    return 0;
}

s32 DrvVifDevSetConfigBt656(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    u32 nVifChn;
    u32 nVifGroup = 0;
    u32 i;
    u32 u32InputW;
    u32 u32InputH;
    u32 u32LineCntH;
    u32 u32LineCntChn;
    MHal_VIF_IntfMode_e eIntfMode;

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    DrvVifSetChnImageInfo(nVifChn, pstDevAttr->stCapRect.u16Width, pstDevAttr->stCapRect.u16Height);
    HalVifFrameMask(nVifChn, E_VIF_FRAMERATE_FULL);

    for (i = 0; i < 4; i++)
    {
        u32LineCntChn = (nVifChn / 4) * 4 + i;

        if (u32LineCntChn >= E_VIF_CHANNEL_NUM)
        {
            break;
        }

        DrvVifGetChnImageInfo(u32LineCntChn, &u32InputW, &u32InputH);

        if (u32InputH != 0 && u32InputH < g_stVifDrvCtx.Vif_Min_Height[nVifChn / 4])
        {
            g_stVifDrvCtx.Vif_Min_Height[nVifChn / 4] = u32InputH;
        }
    }

    u32InputH = g_stVifDrvCtx.Vif_Min_Height[nVifChn / 4];

    if (u32InputH >= 720)
    {
        u32LineCntH = u32InputH - u32InputH * 500 / 1000;
    }
    else if (u32InputH >= 480)
    {
        u32LineCntH = u32InputH - u32InputH * 400 / 1000;
    }
    else
    {
        u32LineCntH = u32InputH - u32InputH * 300 / 1000;
    }

    for (i = 0; i < 4; i++)
    {
        u32LineCntChn = (nVifChn / 4) * 4 + i;

        if (u32LineCntChn >= E_VIF_CHANNEL_NUM)
        {
            break;
        }

        HalVifSensorFormatGroup(u32LineCntChn, E_VIF_SENSOR_PIXEL_SHIFT_OFF, E_VIF_SENSOR_BIT_MODE_1, E_VIF_SENSOR_FORMAT_16BIT);
        HalVifVif2IspLineCnt0(u32LineCntChn, u32LineCntH);
    }

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    eIntfMode = DrvVifGetIntfMode(nVifGroup);

    if (eIntfMode == E_MHAL_VIF_MODE_BT656)
    {
        switch (pstDevAttr->ePixFormat)
        {
            case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
                HalVifItuTdmUvSwap(nVifChn, 0);
                HalVifItuTdmYcOutSwap(nVifChn, 1);
                break;
            case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
                HalVifItuTdmUvSwap(nVifChn, 1);
                HalVifItuTdmYcOutSwap(nVifChn, 1);
                break;
            case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
                HalVifItuTdmUvSwap(nVifChn, 0);
                HalVifItuTdmYcOutSwap(nVifChn, 0);
                break;
            case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
                HalVifItuTdmUvSwap(nVifChn, 1);
                HalVifItuTdmYcOutSwap(nVifChn, 0);
                break;
            default:
                break;
        }
    }

    HalVifFrameMask(nVifChn, (VifFrameRate_e)pstDevAttr->eFrameRate);

    return 0;
}

s32 DrvVifDevSetConfigParallel(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    WdmaCropParam_t stCrop;
    VifSensorFormat_e ePixDepth;
    u32 nVifChn;
    u32 nVifGroup = 0;
    u8 nThisSensor;
    u8 nPlane;

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    stCrop.uX = pstDevAttr->stCapRect.u16X;
    stCrop.uY = pstDevAttr->stCapRect.u16Y;
    stCrop.uW = pstDevAttr->stCapRect.u16Width;
    stCrop.uH = pstDevAttr->stCapRect.u16Height;

    switch (pstDevAttr->eDataPrec)
    {
        case E_MHAL_DATA_PRECISION_8BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_8BIT;
            break;
        case E_MHAL_DATA_PRECISION_10BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_10BIT;
            break;
        case E_MHAL_DATA_PRECISION_12BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_12BIT;
            break;
        case E_MHAL_DATA_PRECISION_16BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_16BIT;
            break;
        default:
            return -1;
    }

    DrvVifGetDev2SnrPadId(nVifGroup, nVifDev, &nThisSensor, &nPlane);
    HalVifParallelPclkSrc(nThisSensor, nVifChn);
    HalVifSensorRgbIn(nVifChn, E_VIF_SENSOR_INPUT_FORMAT_RGB);
    HalVifFrameMask(nVifChn, E_VIF_FRAMERATE_FULL);
    HalVifSensorFormatGroup(nVifChn, E_VIF_SENSOR_PIXEL_SHIFT_OFF, E_VIF_SENSOR_BIT_MODE_1, ePixDepth);
    HalVifSensorHsyncPolarity(nVifChn, (VifSensorPolarity_e)g_stVifDrvCtx.tSyncAttr[nVifDev].eHsyncPolarity);
    HalVifSensorVsyncPolarity(nVifChn, (VifSensorPolarity_e)g_stVifDrvCtx.tSyncAttr[nVifDev].eVsyncPolarity);
    HalVifCrop(nVifChn, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
    HalVifCropEnable(nVifChn, E_VIF_ENABLE);
    HalVifSelectSource(nVifChn, E_VIF_CH_SRC_PARALLEL_SENSOR_0);
    HalVifVif2IspLineCnt0(nVifChn, pstDevAttr->stCapRect.u16Height - pstDevAttr->stCapRect.u16Height * 100 / 1000);

    return 0;
}

s32 DrvVifDevSetConfigMipi(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    WdmaCropParam_t stCrop;
    VifSensorFormat_e ePixDepth;
    VifSensorPixelBitShift_e ePixShift = E_VIF_SENSOR_PIXEL_SHIFT_OFF;
    VifSensorInputFormat_e eInputFmt;
    MHalHDRType_e eHdrType;
    u32 nVifChn;
    u32 nVifGroup = 0;
    u32 nVifDevHdr;
    u32 nVifChnHdr;
    u8 nThisSensor;
    u8 nPlane;

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    g_stVifDrvCtx.IspChnRemap[nVifDev] = nVifDev;
    eHdrType = DrvVifGetHdrMode(nVifGroup);
    DrvVifGetDev2SnrPadId(nVifGroup, nVifDev, &nThisSensor, &nPlane);
    stCrop.uX = pstDevAttr->stCapRect.u16X;
    stCrop.uY = pstDevAttr->stCapRect.u16Y;
    stCrop.uW = pstDevAttr->stCapRect.u16Width;
    stCrop.uH = pstDevAttr->stCapRect.u16Height;
    DrvVifSetChnImageInfo(nVifChn, stCrop.uW, stCrop.uH);
    HalVifSetPclkSource(nVifChn, (VifPclk_e)(nThisSensor & 0x3), 0, 0);

    switch (pstDevAttr->eDataPrec)
    {
        case E_MHAL_DATA_PRECISION_8BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_8BIT;
            break;
        case E_MHAL_DATA_PRECISION_10BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_10BIT;
            break;
        case E_MHAL_DATA_PRECISION_12BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_12BIT;
            break;
        case E_MHAL_DATA_PRECISION_14BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_16BIT;
            ePixShift = E_VIF_SENSOR_PIXEL_SHIFT_2BIT;
            break;
        case E_MHAL_DATA_PRECISION_16BPP:
            ePixDepth = E_VIF_SENSOR_FORMAT_16BIT;
            break;
        default:
            return -1;
    }

    switch (pstDevAttr->ePixFormat)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_YUV422;
            break;
        default:
            eInputFmt = E_VIF_SENSOR_INPUT_FORMAT_RGB;
            break;
    }

    HalVifFrameMask(nVifChn, E_VIF_FRAMERATE_FULL);
    HalVifSensorFormatGroup(nVifChn, ePixShift, E_VIF_SENSOR_BIT_MODE_0, ePixDepth);
    HalVifSensorRgbIn(nVifChn, eInputFmt);
    HalVifCrop(nVifChn, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
    HalVifCropEnable(nVifChn, E_VIF_ENABLE);
    HalVifSelectSource(nVifChn, E_VIF_CH_SRC_MIPI_0);
    HalVifVif2IspLineCnt0(nVifChn, pstDevAttr->stCapRect.u16Height - pstDevAttr->stCapRect.u16Height * 10 / 1000);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL)
    {
        if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
        {
            return -1;
        }

        HalVifFrameMask(nVifChnHdr, E_VIF_FRAMERATE_FULL);
        HalVifSensorFormatGroup(nVifChnHdr, ePixShift, E_VIF_SENSOR_BIT_MODE_0, ePixDepth);
        HalVifSensorRgbIn(nVifChnHdr, eInputFmt);
        HalVifCrop(nVifChnHdr, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
        HalVifCropEnable(nVifChnHdr, E_VIF_ENABLE);
        HalVifVif2IspLineCnt0(nVifChnHdr, pstDevAttr->stCapRect.u16Height - pstDevAttr->stCapRect.u16Height * 500 / 1000);
    }
    else if (eHdrType == E_MHAL_HDR_TYPE_LI)
    {
        if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
        {
            return -1;
        }

        HalVifSensorRgbIn(nVifChnHdr, eInputFmt);
        HalVifSensorFormatGroup(nVifChnHdr, ePixShift, E_VIF_SENSOR_BIT_MODE_0, ePixDepth);
        HalVifCrop(nVifChn, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
        HalVifCrop(nVifChnHdr, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
        HalVifCropEnable(nVifChnHdr, E_VIF_ENABLE);
        HalVifSelectSource(nVifChnHdr, (VifChannelSource_e)nThisSensor);
        HalVifSetPclkSource(nVifChnHdr, (VifPclk_e)(nThisSensor & 0x3), 0, 0);
        HalVifVif2IspLineCnt0(nVifChnHdr, pstDevAttr->stCapRect.u16Height - pstDevAttr->stCapRect.u16Height * 500 / 1000);
        HalVifLiCh(nVifChn, E_VIF_DISABLE);
        HalVifLiModeEn(nVifChn, E_VIF_ENABLE);
        HalVifLiCh(nVifChnHdr, E_VIF_ENABLE);
        HalVifLiModeEn(nVifChnHdr, E_VIF_ENABLE);
    }

    return 0;
}

s32 DrvVifDevEnable(u32 nVifDev)
{
    MHal_VIF_IntfMode_e eIntfMode;
    MHalHDRType_e eHdrType;
    u32 nVifChn;
    u32 nVifGroup;
    u32 nVifDevHdr;
    u32 nVifChnHdr;
    u8 nPlane;

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    eIntfMode = DrvVifGetIntfMode(nVifGroup);
    eHdrType = DrvVifGetHdrMode(nVifGroup);
    DrvVifSetPhyChnStatus(nVifChn, 1);
    HalVifItuTdmIrqUnMask(nVifChn, 0x3);
    HalVifItuTdmIrqClr(nVifChn, 0xF);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            HalVifSensorSwReset(nVifChn, E_VIF_ENABLE);

            if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || eHdrType == E_MHAL_HDR_TYPE_LI)
            {
                if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
                {
                    return -1;
                }

                if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
                {
                    return -1;
                }

                DrvVifSetPhyChnStatus(nVifChnHdr, 1);
                HalVifItuTdmIrqUnMask(nVifChnHdr, 0x3);
                HalVifItuTdmIrqClr(nVifChnHdr, 0xF);

                if (eHdrType == E_MHAL_HDR_TYPE_VC)
                {
                    HalVifSensorMaskSel(nVifChnHdr, 2);
                }
            }
            break;
        default:
            return -1;
    }

    return 0;
}

s32 DrvVifDevDisable(MHal_VIF_CHN nVifDev)
{
    MHal_VIF_IntfMode_e eIntfMode;
    MHalHDRType_e eHdrType;
    u32 nVifChn;
    u32 nVifGroup;
    u32 nVifDevHdr;
    u32 nVifChnHdr;
    u8 nPlane;
    int i;

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    for (i = 0; i < E_VIF_CHANNEL_NUM; i++)
    {
        if (g_stVifDrvCtx.IspChnRemap[i] == nVifDev)
        {
            g_stVifDrvCtx.IspChnRemap[i] = 0xFF;
            break;
        }
    }

    eIntfMode = DrvVifGetIntfMode(nVifGroup);
    eHdrType = DrvVifGetHdrMode(nVifGroup);
    HalVifItuTdmIrqMask(nVifChn, 0x3);
    HalVifItuTdmIrqClr(nVifChn, 0xF);
    DrvVifSetPhyChnStatus(nVifChn, 0);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
        case E_MHAL_VIF_MODE_LVDS:
            if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || eHdrType == E_MHAL_HDR_TYPE_LI)
            {
                if (DrvVifFindNextDevId(nVifDev, &nVifDevHdr, &nPlane) != 0)
                {
                    return -1;
                }

                if (HalVifDevId2ChnId(nVifDevHdr, &nVifChnHdr) != 0)
                {
                    return -1;
                }

                HalVifItuTdmIrqMask(nVifChnHdr, 0x3);
                HalVifItuTdmIrqClr(nVifChnHdr, 0xF);
                DrvVifSetPhyChnStatus(nVifChnHdr, 0);

                if (eHdrType == E_MHAL_HDR_TYPE_VC)
                {
                    HalVifSensorMaskSel(nVifChnHdr, 0);
                }
            }

            HalVifSensorSwReset(nVifChn, E_VIF_DISABLE);
            break;
        default:
            return -1;
    }

    return 0;
}

s32 DrvVifPortStatQuery(u32 nVifPipe, u32 nVifPort, MHal_VIF_PortStat_t *pstStat)
{
    WdmaInfo_t stWdmaInfo;
    VifInfo_t stVifInfo;
    u32 nVifChn;
    u32 nVifDev;
    u32 nVifGroup;

    if (DrvVifGetPhyChnByPipe(nVifPipe, &nVifChn) != 0)
    {
        return -1;
    }

    if (HalVifChnID2DevId(nVifChn, &nVifDev) != 0)
    {
        return -1;
    }

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    pstStat->u32VbFail = 0;
    DrvVifIspGetWdmaInfo(DrvVifIspGetHandle(), nVifPipe, &stWdmaInfo);
    pstStat->nOutputWidth = stWdmaInfo.uWidth;
    pstStat->nOutputHeight = stWdmaInfo.uHeight;
    DrvVifIspGetSubWdmaInfo(DrvVifIspGetHandle(), nVifPipe, &stWdmaInfo);
    pstStat->nSubOutputWidth = stWdmaInfo.uWidth;
    pstStat->nSubOutputHeight = stWdmaInfo.uHeight;
    HalVifGetVifInfo(nVifChn, &stVifInfo);
    pstStat->nReceiveWidth = stVifInfo.uReceiveWidth;
    pstStat->nReceiveHeight = stVifInfo.uReceiveHeight;

    return 0;
}

s32 DrvVifPipeSetConfig(u32 nVifDev, u32 nVifPipe, MHal_VIF_PipeCfg_t *pstPipe)
{
    MHal_VIF_IntfMode_e eIntfMode;
    u32 nVifGroup;
    u32 nVifChn;
    u32 u32HdnYcSwap;
    uintptr_t nCoreId;

    if (nVifDev >= E_VIF_CHANNEL_NUM || nVifPipe >= 4)
    {
        return -1;
    }

    if (HalVifDevId2GroupId(nVifDev, &nVifGroup) != 0)
    {
        return -1;
    }

    if (HalVifDevId2ChnId(nVifDev, &nVifChn) != 0)
    {
        return -1;
    }

    eIntfMode = DrvVifGetIntfMode(nVifGroup);

    if (pstPipe->u32PipeEnable == 1)
    {
        DrvVifSetPhyChn2Pipe(nVifChn, nVifPipe);

        if (eIntfMode == E_MHAL_VIF_MODE_BT656 || eIntfMode == E_MHAL_VIF_MODE_BT1120_STANDARD)
        {
            if (nVifDev == nVifPipe)
            {
                if (g_stVifDrvCtx.Bt656MappingDev[nVifGroup] == 0xFF)
                {
                    HalVifFifoMuxSelect(E_VIF_CHANNEL_NUM, nVifGroup, 0);
                }

                HalVifVcMux2PipeSelectMask(nVifChn, nVifPipe, pstPipe->u32PipeEnable, E_VIF_AFIFO_TYPE_CH);
                nCoreId = nVifGroup / 3 ? 1 : 0;
                g_stVifDrvCtx.fifofull_isrcb_data[nVifDev] = nVifDev;
                g_stVifDrvCtx.fifofull_isrcb_handle[nVifDev] = ISPSCL_ISRCB_RegisterCallback(
                    nCoreId, eISRCB_ID_ISPSCL_ONECH_FIFO0_FULL + nVifDev, DrvVifISRCBFifoFullCb,
                    &g_stVifDrvCtx.fifofull_isrcb_data[nVifDev], (void *)nCoreId);
            }
            else
            {
                g_stVifDrvCtx.Bt656MappingDev[nVifGroup] = nVifDev;
                HalVifFifoMuxSelect(nVifChn, nVifGroup, 1);
                HalVifVcMux2PipeSelectMask(nVifChn, nVifPipe, pstPipe->u32PipeEnable, E_VIF_AFIFO_TYPE_COMBINED);
                nCoreId = nVifGroup / 3 ? 1 : 0;
                g_stVifDrvCtx.fifofull_isrcb_data[nVifDev] = nVifDev;
                g_stVifDrvCtx.fifofull_isrcb_handle[nVifDev] = ISPSCL_ISRCB_RegisterCallback(
                    nCoreId, eISRCB_ID_ISPSCL_P0_FIFO_FULL + nVifGroup % 3, DrvVifISRCBFifoFullCb,
                    &g_stVifDrvCtx.fifofull_isrcb_data[nVifDev], (void *)nCoreId);
            }
        }
        else if (!g_bDualSnrRealMode)
        {
            HalVifVcMux2PipeSelectMask(nVifChn, nVifPipe, pstPipe->u32PipeEnable, E_VIF_AFIFO_TYPE_COMBINED);
        }

        u32HdnYcSwap = HalVifItuTdmGetYcOutSwap(nVifChn);
        (void)u32HdnYcSwap;
    }
    else
    {
        DrvVifSetPhyChn2Pipe(0xFF, nVifPipe);

        if (eIntfMode == E_MHAL_VIF_MODE_BT656 || eIntfMode == E_MHAL_VIF_MODE_BT1120_STANDARD)
        {
            if (nVifDev != nVifPipe)
            {
                g_stVifDrvCtx.Bt656MappingDev[nVifGroup] = 0xFF;
            }

            ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.fifofull_isrcb_handle[nVifDev]);
        }

        if (!g_bDualSnrRealMode)
        {
            HalVifVcMux2PipeSelectMask(E_VIF_CHANNEL_3, nVifPipe, pstPipe->u32PipeEnable, E_VIF_AFIFO_TYPE_COMBINED);
        }
    }

    return 0;
}

s32 DrvVifGetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe)
{
    u32 i;

    if (u32PhyChn >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    for (i = 0; i < 4; i++)
    {
        if (g_stVifDrvCtx.Pipe2VCMux[i] == u32PhyChn)
        {
            *u32VifPipe = i;
            return 0;
        }
    }

    *u32VifPipe = 0xFF;

    return -1;
}
EXPORT_SYMBOL(DrvVifGetPipeByPhyChn);

inline s32 DrvVifSetPhyChn2Pipe(u32 u32PhyChn, u32 u32VifPipe)
{
    if (u32VifPipe >= 4)
    {
        return -1;
    }

    g_stVifDrvCtx.Pipe2VCMux[u32VifPipe] = u32PhyChn;

    return 0;
}

inline s32 DrvVifGetPhyChnByPipe(u32 u32VifPipe, u32 *u32PhyChn)
{
    if (u32VifPipe >= 4)
    {
        *u32PhyChn = 0xFF;
        return -1;
    }

    *u32PhyChn = g_stVifDrvCtx.Pipe2VCMux[u32VifPipe];

    return 0;
}

s32 DrvVifGetVifChnByPipe(MHal_VIF_PIPE u32VifPipe, MHal_VIF_CHN *u32VifChn)
{
    u32 u32PhyChn = g_stVifDrvCtx.Pipe2VCMux[u32VifPipe];

    HalVifPhyChn2ChnId(u32PhyChn, u32VifChn);

    return 0;
}
EXPORT_SYMBOL(DrvVifGetVifChnByPipe);

inline s32 DrvVifSetPhyChnStatus(MHal_VIF_PHY u32PhyChn, u8 u8Enbale)
{
    g_stVifDrvCtx.VifChnStatus[u32PhyChn] = u8Enbale;

    return 0;
}

u8 DrvVifGetPhyChnStatus(MHal_VIF_PHY u32PhyChn)
{
    return g_stVifDrvCtx.VifChnStatus[u32PhyChn];
}

s32 DrvVifSetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, u32 Enbale)
{
    if (u32VifPort < 1 && u32VifPipe < 4)
    {
        g_stVifDrvCtx.Pipe2PortStatus[u32VifPipe][u32VifPort] = Enbale;
    }

    return 0;
}

u8 DrvVifGetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort)
{
    if (u32VifPort < 1 && u32VifPipe < 4)
    {
        return g_stVifDrvCtx.Pipe2PortStatus[u32VifPipe][u32VifPort];
    }

    return 0;
}

s32 DrvVifSetSkipStartFrame(u32 nVifDev, u32 enable)
{
    g_stVifDrvCtx.Vif_SkipStartFrame[nVifDev] = enable;

    return 0;
}

u8 DrvVifGetSkipStartFrame(u32 nVifDev)
{
    return g_stVifDrvCtx.Vif_SkipStartFrame[nVifDev];
}

inline s32 DrvVifSetStreamMask(u32 nVifDev, u32 mask)
{
    if (nVifDev >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    g_stVifDrvCtx.Vif_StreamMask[nVifDev] = mask;

    return 0;
}

u8 DrvVifGetStreamMask(u32 nVifDev)
{
    return g_stVifDrvCtx.Vif_StreamMask[nVifDev];
}
EXPORT_SYMBOL(DrvVifGetStreamMask);

s32 DrvVifPortDisableBt656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    u32 u32VifChn;
    u32 u32VifDev;
    u32 u32FifoId = 0;

    if (u32VifPipe >= 4)
    {
        return -1;
    }

    DrvVifGetPhyChnByPipe(u32VifPipe, &u32VifChn);

    if (u32VifChn >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    if (HalVifChnID2DevId(u32VifChn, &u32VifDev) != 0)
    {
        return -1;
    }

    HalVifGetAfifoIDByDevID(u32VifChn, &u32FifoId);
    DrvVifSetPipe2PortStatus(u32VifPipe, u32VifPort, pstPort->u32Port_EN);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 0);
        DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), u32VifPipe, 0);
        DrvVifIspWdmaDisable(DrvVifIspGetHandle(), u32VifPipe);
        DrvVifIspWdmaSetFrameIndexMode(DrvVifIspGetHandle(), u32VifPipe, E_VIF_ISP_WDMA_STRIDE_0);
        DrvVifUnRegisterFrameEventCb(u32VifPipe, u32VifPort);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.wdma_done_isrcb_handle[u32VifPipe][0]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[u32VifPipe][1]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[u32VifPipe][2]);

        if (u32VifDev != u32VifPipe)
        {
            HalVifMaskFifoVsync(u32FifoId, E_VIF_DISABLE);
        }
    }
    else if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
    {
        switch (pstPort->eOutPixFormat)
        {
            case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
                HalVifIspsclYuvRealTimePipeSettle(u32VifPipe, 0, 0, 0);
                break;
            default:
                break;
        }
    }

    return 0;
}

s32 DrvVifPortSetConfigBt656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    HalVifInfo_t pHalInfo;
    u32 u32IsrCbId;
    u32 u32VifChn;
    u32 u32VifDev;
    u32 u32FifoId = 0;
    u32 u32CropW;
    u32 u32CropH;
    uintptr_t nCoreId;

    if (!pstPort->u32Port_EN)
    {
        DrvVifPortDisableBt656(u32VifPipe, u32VifPort, pstPort);
        return 0;
    }

    DrvVifGetPhyChnByPipe(u32VifPipe, &u32VifChn);

    if (u32VifChn == 0xFF)
    {
        return -1;
    }

    if (HalVifChnID2DevId(u32VifChn, &u32VifDev) != 0)
    {
        return -1;
    }

    if (HalVifCheckPortWorkMode(u32VifPipe, u32VifPort, pstPort->eWorkMode) == -1)
    {
        return -1;
    }

    if (u32VifPipe >= 12)
    {
        return -1;
    }

    HalVifGetAfifoIDByDevID(u32VifChn, &u32FifoId);
    HalVifGetInfo(u32VifChn, &pHalInfo);

    if (pHalInfo.nInputFmt == E_VIF_SENSOR_INPUT_FORMAT_YUV422)
    {
        switch (pstPort->eOutPixFormat)
        {
            case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
                DrvVifGetChnImageInfo(u32VifChn, &u32CropW, &u32CropH);

                if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
                {
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_16, 0);

                    if (pstPort->u32FieldCombine_En)
                    {
                        DrvVifIspWdmaSetFrameIndexMode(DrvVifIspGetHandle(), u32VifPipe, E_VIF_ISP_WDMA_EX_FIELD_INFO);
                    }

                    nCoreId = u32VifPipe / 4 ? 1 : 0;
                    HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_DONE, &u32IsrCbId);
                    g_stVifDrvCtx.wdma_done_data[u32VifPipe] = u32VifPipe;
                    g_stVifDrvCtx.wdma_done_isrcb_handle[u32VifPipe][0] = ISPSCL_ISRCB_RegisterCallback(
                        nCoreId, u32IsrCbId, DrvVifWdmaDoneCb, &g_stVifDrvCtx.wdma_done_data[u32VifPipe], (void *)nCoreId);
                    g_stVifDrvCtx.frame_end_data[u32VifPipe] = u32VifPipe;
                    DrvVifIsp_WDMASetLineCntHit(DrvVifIspGetHandle(), u32VifPipe, 1);
                    HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_LINECNT0, &u32IsrCbId);
                    g_stVifDrvCtx.isrcb_handle[u32VifPipe][1] = ISPSCL_ISRCB_RegisterCallback(
                        nCoreId, u32IsrCbId, DrvVifWdmaLineCntCb, &g_stVifDrvCtx.frame_end_data[u32VifPipe], (void *)nCoreId);
                    HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_FRAME_START, &u32IsrCbId);
                    g_stVifDrvCtx.isrcb_handle[u32VifPipe][2] = ISPSCL_ISRCB_RegisterCallback(
                        nCoreId, u32IsrCbId, DrvVifWdmaFrameStartCb, &g_stVifDrvCtx.frame_end_data[u32VifPipe], (void *)nCoreId);

                    if (g_stVifDrvCtx.isrcb_handle[u32VifPipe][2] == NULL || g_stVifDrvCtx.isrcb_handle[u32VifPipe][1] == NULL)
                    {
                        return -1;
                    }

                    if (u32VifDev != u32VifPipe)
                    {
                        HalVifMaskFifoVsync(u32FifoId, E_VIF_ENABLE);
                    }
                }
                else
                {
                    DrvVifIspWdmaDisable(DrvVifIspGetHandle(), u32VifPipe);
                    HalVifIspsclYuvRealTimePipeSettle(u32VifPipe, u32CropW, u32CropH, 1);
                }
                break;
            default:
                break;
        }
    }
    else if (pHalInfo.nInputFmt == E_VIF_SENSOR_INPUT_FORMAT_RGB)
    {
        return -1;
    }

    HalVifItuTdmIrqClr(u32VifChn, 0xF);
    HalVifItuTdmIrqUnMask(u32VifChn, 0x3);

    return 0;
}

s32 DrvVifPortDisableParallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    u32 u32VifChn;
    u32 u32VifDev;

    if (u32VifPipe >= 4)
    {
        return -1;
    }

    DrvVifGetPhyChnByPipe(u32VifPipe, &u32VifChn);

    if (u32VifChn >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    if (HalVifChnID2DevId(u32VifChn, &u32VifDev) != 0)
    {
        return -1;
    }

    DrvVifSetPipe2PortStatus(u32VifPipe, u32VifPort, 0);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 0);
        DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), u32VifPipe, 0);
        DrvVifIspWdmaDisable(DrvVifIspGetHandle(), u32VifPipe);
        DrvVifUnRegisterFrameEventCb(u32VifPipe, u32VifPort);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.wdma_done_isrcb_handle[u32VifPipe][0]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[u32VifPipe][1]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[u32VifPipe][2]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev]);
    }

    return 0;
}

s32 DrvVifPortSetConfigParallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    HalVifInfo_t pHalInfo;
    u32 u32IsrCbId;
    u32 u32VifChn;
    u32 u32VifDev;
    uintptr_t nCoreId;

    if (u32VifPort == 1)
    {
        return -1;
    }

    if (!pstPort->u32Port_EN)
    {
        DrvVifPortDisableParallel(u32VifPipe, u32VifPort, pstPort);
        return 0;
    }

    DrvVifGetPhyChnByPipe(u32VifPipe, &u32VifChn);

    if (u32VifChn == 0xFF)
    {
        return -1;
    }

    if (HalVifChnID2DevId(u32VifChn, &u32VifDev) != 0)
    {
        return -1;
    }

    if (u32VifPipe >= 12)
    {
        return -1;
    }

    HalVifGetInfo(u32VifChn, &pHalInfo);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        if (pstPort->ePixelCompressMode == E_MHAL_COMPRESS_MODE_TO_8BIT)
        {
            DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 1);
            DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW);
            DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_FBC_12, 0);
        }
        else
        {
            DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 0);

            switch (pHalInfo.nPixelFmt)
            {
                case E_VIF_SENSOR_FORMAT_8BIT:
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_8, 0);
                    break;
                case E_VIF_SENSOR_FORMAT_10BIT:
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_10, 0);
                    break;
                case E_VIF_SENSOR_FORMAT_16BIT:
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_16, 0);
                    break;
                case E_VIF_SENSOR_FORMAT_12BIT:
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_12, 0);
                    break;
                default:
                    break;
            }
        }

        nCoreId = u32VifPipe / 4 ? 1 : 0;
        HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_DONE, &u32IsrCbId);
        g_stVifDrvCtx.wdma_done_data[u32VifPipe] = u32VifPipe;
        g_stVifDrvCtx.wdma_done_isrcb_handle[u32VifPipe][0] = ISPSCL_ISRCB_RegisterCallback(
            nCoreId, u32IsrCbId, DrvVifWdmaDoneCb, &g_stVifDrvCtx.wdma_done_data[u32VifPipe], (void *)nCoreId);
        g_stVifDrvCtx.frame_end_data[u32VifPipe] = u32VifPipe;
        DrvVifIsp_WDMASetLineCntHit(DrvVifIspGetHandle(), u32VifPipe, 1);
        HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_LINECNT0, &u32IsrCbId);
        g_stVifDrvCtx.isrcb_handle[u32VifPipe][1] = ISPSCL_ISRCB_RegisterCallback(
            nCoreId, u32IsrCbId, DrvVifWdmaLineCntCb, &g_stVifDrvCtx.frame_end_data[u32VifPipe], (void *)nCoreId);
        HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_FRAME_START, &u32IsrCbId);
        g_stVifDrvCtx.isrcb_handle[u32VifPipe][2] = ISPSCL_ISRCB_RegisterCallback(
            nCoreId, u32IsrCbId, DrvVifWdmaFrameStartCb, &g_stVifDrvCtx.frame_end_data[u32VifPipe], (void *)nCoreId);

        if (g_stVifDrvCtx.isrcb_handle[u32VifPipe][2] == NULL || g_stVifDrvCtx.isrcb_handle[u32VifPipe][1] == NULL)
        {
            return -1;
        }

        g_stVifDrvCtx.fifofull_isrcb_data[u32VifDev] = u32VifDev;
        g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev] = ISPSCL_ISRCB_RegisterCallback(
            nCoreId, eISRCB_ID_ISPSCL_P0_FIFO_FULL + (u32VifDev / 4) % 3, DrvVifISRCBFifoFullCb,
            &g_stVifDrvCtx.fifofull_isrcb_data[u32VifDev], (void *)nCoreId);

        if (g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev] == NULL)
        {
            return -1;
        }
    }

    HalVifItuTdmIrqClr(u32VifChn, 0xF);
    HalVifItuTdmIrqUnMask(u32VifChn, 0x3);

    return 0;
}

inline void DrvVifSetIsrMipiHdr(u32 u32VifChn, u8 enable)
{
    g_stVifDrvCtx.VifMIPIChnStatus[u32VifChn] = enable;
}

s32 DrvVifGetIsrMipiHdr(u32 u32VifChn)
{
    return g_stVifDrvCtx.VifMIPIChnStatus[u32VifChn];
}

s32 DrvVifPortDisableMipi(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    HalVifInfo_t pHalInfo;
    MHalHDRType_e eHdrMode;
    u8 nPlane;
    u32 u32VifChn;
    u32 u32VifChnHdr;
    u32 u32VifDev;
    u32 u32VifDevHdr;
    u32 u32FifoId = 0;

    if (u32VifPipe >= 4)
    {
        return -1;
    }

    DrvVifGetPhyChnByPipe(u32VifPipe, &u32VifChn);

    if (u32VifChn >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    if (HalVifChnID2DevId(u32VifChn, &u32VifDev) != 0)
    {
        return -1;
    }

    eHdrMode = DrvVifGetHdrMode(u32VifDev / 4);
    DrvVifSetPipe2PortStatus(u32VifPipe, u32VifPort, pstPort->u32Port_EN);
    HalVifGetAfifoIDByDevID(u32VifChn, &u32FifoId);
    HalVifGetInfo(u32VifChn, &pHalInfo);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 0);
        DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), u32VifPipe, 0);
        DrvVifIspWdmaDisable(DrvVifIspGetHandle(), u32VifPipe);
        DrvVifUnRegisterFrameEventCb(u32VifPipe, u32VifPort);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.wdma_done_isrcb_handle[u32VifPipe][0]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[u32VifPipe][1]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[u32VifPipe][2]);
        ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev]);
        DrvVifIspWdmaWffStart(DrvVifIspGetHandle(), u32VifPipe, (u32VifPipe % 2) * 0x80);
        DrvVifIspWdmaWffSize(DrvVifIspGetHandle(), u32VifPipe, 0x80);
        HalVifMaskFifoVsync(u32FifoId, E_VIF_DISABLE);
    }
    else
    {
        switch (pstPort->eOutPixFormat)
        {
            case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
                HalVifIspsclYuvRealTimePipeSettle(u32VifPipe, 0, 0, 0);
                break;
            default:
                break;
        }
    }

    if (eHdrMode != E_MHAL_HDR_TYPE_OFF)
    {
        if (DrvVifFindNextDevId(u32VifDev, &u32VifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(u32VifDevHdr, &u32VifChnHdr) != 0)
        {
            return -1;
        }

        DrvVifSetIsrMipiHdr(u32VifChn, 0);
        DrvVifSetIsrMipiHdr(u32VifChnHdr, 0);

        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            DrvVifSetPipe2PortStatus(pstPort->u32HdrPipe, u32VifPort, pstPort->u32Port_EN);
            DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), pstPort->u32HdrPipe, 0);
            DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, 0);
            DrvVifIspWdmaDisable(DrvVifIspGetHandle(), pstPort->u32HdrPipe);
            DrvVifUnRegisterFrameEventCb(pstPort->u32HdrPipe, u32VifPort);
            ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.wdma_done_isrcb_handle[pstPort->u32HdrPipe][0]);
            ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[pstPort->u32HdrPipe][1]);
            ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.isrcb_handle[pstPort->u32HdrPipe][2]);
            ISPSCL_ISRCB_UnRegisterCallback(g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev + 1]);
            DrvVifIspWdmaWffStart(DrvVifIspGetHandle(), pstPort->u32HdrPipe, (pstPort->u32HdrPipe % 2) * 0x80);
            DrvVifIspWdmaWffSize(DrvVifIspGetHandle(), pstPort->u32HdrPipe, 0x80);
        }

        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
        {
            HalVifFifoMuxSelect(u32VifChn, u32FifoId, 0);
            HalVifFifoMuxSelect(u32VifChn + 4, u32FifoId + 1, 0);
            DrvVifSetPhyChn2Pipe(0xFF, pstPort->u32HdrPipe);
            HalVifVcMux2PipeSelectMask(E_VIF_CHANNEL_3, pstPort->u32HdrPipe, E_VIF_DISABLE, E_VIF_AFIFO_TYPE_COMBINED);
        }
        else if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            if (pHalInfo.nCropW >= 2560)
            {
                HalVifFifoMuxSelect(u32VifChn, u32FifoId, 0);
                HalVifFifoMuxSelect(u32VifChn + 4, u32FifoId + 1, 0);
                HalVifVcMux2PipeSelectMask(E_VIF_CHANNEL_3, u32VifPipe, E_VIF_DISABLE, E_VIF_AFIFO_TYPE_COMBINED);
                DrvVifSetPhyChn2Pipe(0xFF, pstPort->u32HdrPipe);
                HalVifVcMux2PipeSelectMask(E_VIF_CHANNEL_3, pstPort->u32HdrPipe, E_VIF_DISABLE, E_VIF_AFIFO_TYPE_COMBINED);
                HalVifMaskFifoVsync(u32FifoId + 1, E_VIF_DISABLE);
            }
            else
            {
                DrvVifSetPhyChn2Pipe(0xFF, pstPort->u32HdrPipe);
                HalVifVcMux2PipeSelectMask(E_VIF_CHANNEL_3, pstPort->u32HdrPipe, E_VIF_DISABLE, E_VIF_AFIFO_TYPE_COMBINED);
            }
        }
    }

    return 0;
}

s32 DrvVifPortSetConfigMipi(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    HalVifInfo_t pHalInfo;
    MHalHDRType_e eHdrMode;
    u8 nPlane;
    u32 u32IsrCbId;
    u32 u32VifChn;
    u32 u32VifChnHdr;
    u32 u32VifDev;
    u32 u32VifDevHdr;
    u16 u16WffSize;
    u16 u16WffStart;
    u32 u32FifoId = 0;

    if (!pstPort->u32Port_EN)
    {
        DrvVifPortDisableMipi(u32VifPipe, u32VifPort, pstPort);
        return 0;
    }

    DrvVifGetPhyChnByPipe(u32VifPipe, &u32VifChn);

    if (u32VifChn == 0xFF)
    {
        return -1;
    }

    if (HalVifChnID2DevId(u32VifChn, &u32VifDev) != 0)
    {
        return -1;
    }

    if (HalVifCheckPortWorkMode(u32VifPipe, u32VifPort, pstPort->eWorkMode) == -1)
    {
        return -1;
    }

    if (u32VifPipe >= 4)
    {
        return -1;
    }

    eHdrMode = DrvVifGetHdrMode(u32VifDev / 4);
    DrvVifSetHdrPipe(u32VifPipe, pstPort->u32HdrPipe);
    HalVifGetAfifoIDByDevID(u32VifChn, &u32FifoId);
    HalVifGetInfo(u32VifChn, &pHalInfo);
    u16WffSize = (pHalInfo.nCropW > 2560) ? 0x200 : 0x100;

    if (eHdrMode != E_MHAL_HDR_TYPE_OFF)
    {
        if (DrvVifFindNextDevId(u32VifDev, &u32VifDevHdr, &nPlane) != 0)
        {
            return -1;
        }

        if (HalVifDevId2ChnId(u32VifDevHdr, &u32VifChnHdr) != 0)
        {
            return -1;
        }

        DrvVifSetIsrMipiHdr(u32VifChn, 1);
        DrvVifSetIsrMipiHdr(u32VifChnHdr, 1);
        DrvVifSetPipe2PortStatus(pstPort->u32HdrPipe, u32VifPort, pstPort->u32Port_EN);

        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
        {
            HalVifFifoMuxSelect(u32VifChnHdr, u32FifoId, 0);
            HalVifFifoMuxSelect(u32VifChn, u32FifoId + 1, 0);
            HalVifVcMux2PipeSelectMask(u32VifChnHdr, u32VifPipe, E_VIF_ENABLE, E_VIF_AFIFO_TYPE_COMBINED);
            DrvVifSetPhyChn2Pipe(u32VifChnHdr, pstPort->u32HdrPipe);
            HalVifVcMux2PipeSelectMask(u32VifChn + 4, pstPort->u32HdrPipe, E_VIF_ENABLE, E_VIF_AFIFO_TYPE_COMBINED);
        }
        else if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            if (pHalInfo.nCropW > 2560)
            {
                HalVifFifoMerge(u32FifoId, 0);
                HalVifFifoMuxSelect(u32VifChn, u32FifoId, 0);
                HalVifFifoMuxSelect(u32VifChnHdr, u32FifoId + 1, 0);
                HalVifVcMux2PipeSelectMask(u32VifChn, pstPort->u32HdrPipe, E_VIF_ENABLE, E_VIF_AFIFO_TYPE_COMBINED);
                HalVifVcMux2PipeSelectMask(u32VifChn + 5, u32VifPipe, E_VIF_ENABLE, E_VIF_AFIFO_TYPE_COMBINED);
                DrvVifSetPhyChn2Pipe(u32VifChnHdr, pstPort->u32HdrPipe);
                HalVifMaskFifoVsync(u32FifoId + 1, E_VIF_ENABLE);
            }
            else
            {
                HalVifFifoMerge(u32FifoId, 0);
                HalVifVcMux2PipeSelectMask(u32VifChn, pstPort->u32HdrPipe, E_VIF_ENABLE, E_VIF_AFIFO_TYPE_COMBINED);
                DrvVifSetPhyChn2Pipe(u32VifChnHdr, pstPort->u32HdrPipe);
                HalVifVcMux2PipeSelectMask(u32VifChnHdr, u32VifPipe, E_VIF_ENABLE, E_VIF_AFIFO_TYPE_COMBINED);
            }
        }
    }

    if (pHalInfo.nInputFmt == E_VIF_SENSOR_INPUT_FORMAT_YUV422)
    {
        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            switch (pstPort->ePixelCompressMode)
            {
                case E_MHAL_COMPRESS_MODE_TO_8BIT:
                    DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 1);
                    DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW);
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_FBC_12, 0);
                    break;
                case E_MHAL_COMPRESS_MODE_TO_6BIT:
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_CE, 0);
                    break;
                case E_MHAL_COMPRESS_MODE_SFBC0:
                case E_MHAL_COMPRESS_MODE_NONE:
                    DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 0);
                    DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_16, 0);
                    break;
                default:
                    break;
            }
        }
        else
        {
            DrvVifIspWdmaDisable(DrvVifIspGetHandle(), u32VifPipe);
            HalVifIspsclYuvRealTimePipeSettle(u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, 1);
        }
    }
    else if (pHalInfo.nInputFmt == E_VIF_SENSOR_INPUT_FORMAT_RGB)
    {
        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            if (pstPort->ePixelCompressMode == E_MHAL_COMPRESS_MODE_TO_8BIT)
            {
                DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 1);
                DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW);
                DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_FBC_12, 0);
            }
            else
            {
                DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), u32VifPipe, 0);

                switch (pHalInfo.nPixelFmt)
                {
                    case E_VIF_SENSOR_FORMAT_8BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_8, 0);
                        break;
                    case E_VIF_SENSOR_FORMAT_10BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_10, 0);
                        break;
                    case E_VIF_SENSOR_FORMAT_16BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_16, 0);
                        break;
                    case E_VIF_SENSOR_FORMAT_12BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), u32VifPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_12, 0);
                        break;
                    default:
                        break;
                }
            }
        }
    }

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        HalVifMaskFifoVsync(u32FifoId, E_VIF_ENABLE);
        DrvVifIspWdmaWffAlloc(DrvVifIspGetHandle(), u32VifPipe, u16WffSize, &u16WffStart);
        DrvVifIspWdmaWffStart(DrvVifIspGetHandle(), u32VifPipe, u16WffStart);
        DrvVifIspWdmaWffSize(DrvVifIspGetHandle(), u32VifPipe, u16WffSize);
        HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_DONE, &u32IsrCbId);
        g_stVifDrvCtx.wdma_done_data[u32VifPipe] = u32VifPipe;
        g_stVifDrvCtx.wdma_done_isrcb_handle[u32VifPipe][0] = ISPSCL_ISRCB_RegisterCallback(
            0, u32IsrCbId, DrvVifWdmaDoneCb, &g_stVifDrvCtx.wdma_done_data[u32VifPipe], (void *)0);
        g_stVifDrvCtx.frame_end_data[u32VifPipe] = u32VifPipe;
        DrvVifIsp_WDMASetLineCntHit(DrvVifIspGetHandle(), u32VifPipe, 1);
        HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_LINECNT0, &u32IsrCbId);
        g_stVifDrvCtx.isrcb_handle[u32VifPipe][1] = ISPSCL_ISRCB_RegisterCallback(
            0, u32IsrCbId, DrvVifWdmaLineCntCb, &g_stVifDrvCtx.frame_end_data[u32VifPipe], (void *)0);
        HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_FRAME_START, &u32IsrCbId);
        g_stVifDrvCtx.isrcb_handle[u32VifPipe][2] = ISPSCL_ISRCB_RegisterCallback(
            0, u32IsrCbId, DrvVifWdmaFrameStartCb, &g_stVifDrvCtx.frame_end_data[u32VifPipe], (void *)0);

        if (g_stVifDrvCtx.isrcb_handle[u32VifPipe][2] == NULL || g_stVifDrvCtx.isrcb_handle[u32VifPipe][1] == NULL)
        {
            return -1;
        }

        g_stVifDrvCtx.fifofull_isrcb_data[u32VifDev] = u32VifDev;
        g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev] = ISPSCL_ISRCB_RegisterCallback(
            0, eISRCB_ID_ISPSCL_P0_FIFO_FULL + (u32VifDev / 4) % 3, DrvVifISRCBFifoFullCb,
            &g_stVifDrvCtx.fifofull_isrcb_data[u32VifDev], (void *)0);

        if (g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev] == NULL)
        {
            return -1;
        }

        if (eHdrMode != E_MHAL_HDR_TYPE_OFF && pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            if (DrvVifIspWdmaWffAlloc(DrvVifIspGetHandle(), pstPort->u32HdrPipe, u16WffSize, &u16WffStart) != 0)
            {
                return -1;
            }

            DrvVifIspWdmaWffStart(DrvVifIspGetHandle(), pstPort->u32HdrPipe, u16WffStart);
            DrvVifIspWdmaWffSize(DrvVifIspGetHandle(), pstPort->u32HdrPipe, u16WffSize);

            if (pstPort->ePixelCompressMode == E_MHAL_COMPRESS_MODE_TO_8BIT)
            {
                DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), pstPort->u32HdrPipe, 1);
                DrvVifIspWdmaFbcConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, pHalInfo.nCropW);
                DrvVifIspWdmaConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_FBC_12, 0);
            }
            else
            {
                DrvVifIspWdmaFbcEnable(DrvVifIspGetHandle(), pstPort->u32HdrPipe, 0);

                switch (pHalInfo.nPixelFmt)
                {
                    case E_VIF_SENSOR_FORMAT_8BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_8, 0);
                        break;
                    case E_VIF_SENSOR_FORMAT_10BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_10, 0);
                        break;
                    case E_VIF_SENSOR_FORMAT_16BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_16, 0);
                        break;
                    case E_VIF_SENSOR_FORMAT_12BIT:
                        DrvVifIspWdmaConfig(DrvVifIspGetHandle(), pstPort->u32HdrPipe, pHalInfo.nCropW, pHalInfo.nCropH, ISP_DATAPRECISION_12, 0);
                        break;
                    default:
                        break;
                }
            }

            HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_DONE, &u32IsrCbId);
            g_stVifDrvCtx.wdma_done_data[pstPort->u32HdrPipe] = pstPort->u32HdrPipe;
            g_stVifDrvCtx.wdma_done_isrcb_handle[pstPort->u32HdrPipe][0] = ISPSCL_ISRCB_RegisterCallback(
                0, u32IsrCbId, DrvVifWdmaDoneCb, &g_stVifDrvCtx.wdma_done_data[pstPort->u32HdrPipe], (void *)0);
            g_stVifDrvCtx.frame_end_data[pstPort->u32HdrPipe] = pstPort->u32HdrPipe;
            DrvVifIsp_WDMASetLineCntHit(DrvVifIspGetHandle(), pstPort->u32HdrPipe, 1);
            HalVifGetPipePort2IsrCbId(pstPort->u32HdrPipe, 0, E_VIF_ISR_WDMA_LINECNT0, &u32IsrCbId);
            g_stVifDrvCtx.isrcb_handle[pstPort->u32HdrPipe][1] = ISPSCL_ISRCB_RegisterCallback(
                0, u32IsrCbId, DrvVifWdmaLineCntCb, &g_stVifDrvCtx.frame_end_data[pstPort->u32HdrPipe], (void *)0);
            HalVifGetPipePort2IsrCbId(u32VifPipe, 0, E_VIF_ISR_WDMA_FRAME_START, &u32IsrCbId);
            g_stVifDrvCtx.isrcb_handle[pstPort->u32HdrPipe][2] = ISPSCL_ISRCB_RegisterCallback(
                0, u32IsrCbId, DrvVifWdmaFrameStartCb, &g_stVifDrvCtx.frame_end_data[pstPort->u32HdrPipe], (void *)0);

            if (g_stVifDrvCtx.isrcb_handle[pstPort->u32HdrPipe][2] == NULL || g_stVifDrvCtx.isrcb_handle[pstPort->u32HdrPipe][1] == NULL)
            {
                return -1;
            }

            g_stVifDrvCtx.fifofull_isrcb_data[u32VifDev + 1] = u32VifDev;
            g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev + 1] = ISPSCL_ISRCB_RegisterCallback(
                0, eISRCB_ID_ISPSCL_P0_FIFO_FULL + (u32VifDev / 4 + 1) % 3, DrvVifISRCBFifoFullCb,
                &g_stVifDrvCtx.fifofull_isrcb_data[u32VifDev + 1], (void *)0);

            if (g_stVifDrvCtx.fifofull_isrcb_handle[u32VifDev + 1] == NULL)
            {
                return -1;
            }
        }
    }

    return 0;
}

s32 DrvVifPatGenCfg(u32 u32Group, VifPatGenCfg_t *ptPatGenCfg, VifOnOff_e eOnOff)
{
    MHal_VIF_IntfMode_e eIntfMode = DrvVifGetIntfMode(u32Group);
    VifChannel_e ch = u32Group * 4;
    u32 nVifCh;

    if (eOnOff == E_VIF_ENABLE)
    {
        HalVifPatTgenEn(ch, E_VIF_DISABLE);
        HalVifSelectSource(ch, E_VIF_CH_SRC_PATTERN_GEN);
        HalVifItuTdmEnable(u32Group, E_VIF_DISABLE);
        HalVifPatSensorArray(ch, ptPatGenCfg->eBayerID);
        HalVifPatImgWidthM1(ch, ptPatGenCfg->nWidth - 1);
        HalVifPatImgHeightM1(ch, ptPatGenCfg->nHeight - 1);
        HalVifPatVsLine(ch, 2);
        HalVifPatHsPxl(ch, 2);
        HalVifPatHblank(ch, 0xFF);
        HalVifPatVblank(ch, 0x20);
        HalVifPatBlkWidthM1(ch, 0x1F);
        HalVifPatBlkHeightM1(ch, 0x1F);
        HalVifPatColorInitIdx(ch, 0);
        HalVifPatColorPercent(ch, ptPatGenCfg->nColorPer);
        HalVifPatFrmChgRate(ch, 0);
        HalVifPatFrmChgX(ch, 0);
        HalVifPatFrmChgY(ch, 0);
        HalVifPatTestYcSwap(ch, 0);
        HalVifPatDgen4PMode(ch, 0);
        HalVifSensorRgbIn(ch, ptPatGenCfg->eInputFmt);
        HalVifSensorYc16Bit(ch, E_VIF_SENSOR_YC_16BIT);
        HalVifSensorHsyncPolarityBt656(ch, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
        HalVifSensorVsyncPolarityBt656(ch, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
        HalVifCropEnable(ch, E_VIF_DISABLE);
        HalVifCrop(ch, 0, 0, ptPatGenCfg->nWidth, ptPatGenCfg->nHeight);
        HalVifPatFdEn(ch, ptPatGenCfg->nFieldModeEnable);
        HalVifPatternGenPclkSrc(u32Group);

        if (ptPatGenCfg->eInputFmt == E_VIF_SENSOR_INPUT_FORMAT_YUV422)
        {
            HalVifSensorFormatGroup(ch, E_VIF_SENSOR_PIXEL_SHIFT_OFF, E_VIF_SENSOR_BIT_MODE_1, ptPatGenCfg->eSensorFormat_e);
            HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_YUV422);

            if (ptPatGenCfg->nChn == 2)
            {
                HalVifCropEnable(ch, E_VIF_DISABLE);
                HalVifCropEnable(ch + 1, E_VIF_DISABLE);
                HalVifPatDeRate(ch, 1);
            }
            else if (ptPatGenCfg->nChn == 4)
            {
                for (nVifCh = ch; nVifCh < ch + 4; nVifCh++)
                {
                    HalVifCropEnable(nVifCh, E_VIF_DISABLE);
                }

                HalVifPatDeRate(ch, 3);
            }
            else
            {
                HalVifPatDeRate(ch, 0);
            }

            HalVifItuTdmEnable(u32Group, E_VIF_ENABLE);
        }
        else
        {
            HalVifSensorFormatGroup(ch, E_VIF_SENSOR_PIXEL_SHIFT_OFF, E_VIF_SENSOR_BIT_MODE_1, E_VIF_SENSOR_FORMAT_12BIT);
            HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_RGB);
        }

        HalVifPatTgenEn(ch, E_VIF_ENABLE);
        HalVifPatDgenEn(ch, E_VIF_ENABLE);
        HalVifSensorSwReset(ch, E_VIF_ENABLE);
        HalVifSensorChannelEnable(ch, E_VIF_ENABLE);
    }
    else
    {
        switch (eIntfMode)
        {
            case E_MHAL_VIF_MODE_BT656:
            case E_MHAL_VIF_MODE_BT1120_STANDARD:
            case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
                HalVifSensorHsyncPolarityBt656(ch, E_VIF_SENSOR_POLARITY_LOW_ACTIVE);
                HalVifSensorVsyncPolarityBt656(ch, E_VIF_SENSOR_POLARITY_LOW_ACTIVE);
                HalVifSelectSource(ch, E_VIF_CH_SRC_BT656_BT1120_ITU);
                HalVifItuTdmEnable(u32Group, E_VIF_ENABLE);
                HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_YUV422);
                break;
            case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
                HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                HalVifCropEnable(ch, E_VIF_ENABLE);
                HalVifSensorHsyncPolarity(ch, (VifSensorPolarity_e)g_stVifDrvCtx.tSyncAttr[ch].eHsyncPolarity);
                HalVifSensorVsyncPolarity(ch, (VifSensorPolarity_e)g_stVifDrvCtx.tSyncAttr[ch].eVsyncPolarity);
                HalVifSelectSource(ch, E_VIF_CH_SRC_PARALLEL_SENSOR_0);
                HalVifItuTdmEnable(u32Group, E_VIF_DISABLE);
                break;
            case E_MHAL_VIF_MODE_MIPI:
            case E_MHAL_VIF_MODE_LVDS:
                HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                HalVifCropEnable(ch, E_VIF_ENABLE);
                HalVifSelectSource(ch, E_VIF_CH_SRC_MIPI_0);
                HalVifItuTdmEnable(u32Group, E_VIF_DISABLE);

                if (ptPatGenCfg->eInputFmt == E_VIF_SENSOR_INPUT_FORMAT_YUV422)
                {
                    if (ptPatGenCfg->nChn == 2)
                    {
                        HalVifCropEnable(ch, E_VIF_ENABLE);
                        HalVifCropEnable(ch, E_VIF_ENABLE);
                    }
                    else if (ptPatGenCfg->nChn == 4)
                    {
                        for (nVifCh = ch; nVifCh < ch + 4; nVifCh++)
                        {
                            HalVifCropEnable(ch, E_VIF_ENABLE);
                        }
                    }
                }
                else
                {
                    HalVifSensorRgbIn(ch, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                }
                break;
            default:
                break;
        }

        HalVifSensorYc16Bit(ch, E_VIF_SENSOR_YC_SEPARATE);
        HalVifPatTgenEn(ch, eOnOff);
        HalVifPatDgenEn(ch, eOnOff);
    }

    return 0;
}
EXPORT_SYMBOL(DrvVifPatGenCfg);

s32 DrvVifDataGenEnable(u32 u32Group, VifOnOff_e Enable)
{
    MHal_VIF_IntfMode_e eIntfMode = DrvVifGetIntfMode(u32Group);
    VifChannel_e ch = u32Group * 4;

    HalVifPatDgenEn(ch, Enable);

    if (Enable)
    {
        HalVifSensorYc16Bit(ch, E_VIF_SENSOR_YC_16BIT);

        switch (eIntfMode)
        {
            case E_MHAL_VIF_MODE_BT656:
            case E_MHAL_VIF_MODE_BT1120_STANDARD:
            case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            case E_MHAL_VIF_MODE_MIPI:
            case E_MHAL_VIF_MODE_LVDS:
                HalVifPatDgen4PMode(ch, 1);
                break;
            default:
                HalVifPatDgen4PMode(ch, 0);
                break;
        }
    }
    else
    {
        HalVifSensorYc16Bit(ch, E_VIF_SENSOR_YC_SEPARATE);
        HalVifPatDgen4PMode(ch, 0);
    }

    return 0;
}
EXPORT_SYMBOL(DrvVifDataGenEnable);

s32 DrvVifLineCnt1(VifChannel_e ch, u32 linecnt)
{
    HalVifVif2IspLineCnt1(ch, linecnt);

    return 0;
}

s32 DrvVifSetDefaultIntsMask(void)
{
    u32 ulloop;

    for (ulloop = 0; ulloop < E_VIF_CHANNEL_NUM; ulloop++)
    {
        HalVifItuTdmIrqMask(ulloop, g_au16ItuTdmVifDefMask[ulloop]);
        HalVifItuTdmIrqUnMask(ulloop, ~g_au16ItuTdmVifDefMask[ulloop]);
    }

    return 0;
}

s32 DrvVifSetDefaultFifoConfig(void)
{
    HalVifFifoMerge(0, 0);
    HalVifFifoMerge(2, 1);
    HalVifFifoMuxSelect(0, 0, 0);
    HalVifFifoMuxSelect(4, 1, 0);
    HalVifFifoMuxSelect(8, 2, 0);
    HalVifFifoMuxSelect(12, 3, 0);

    return 0;
}

s32 DrvVifSetDefaultPipeConfig(void)
{
    u32 u32VifPipe;

    for (u32VifPipe = 0; u32VifPipe < 4; u32VifPipe++)
    {
        HalVifVcMux2PipeSelectMask(E_VIF_CHANNEL_3, u32VifPipe, E_VIF_DISABLE, E_VIF_AFIFO_TYPE_COMBINED);
        DrvVifSetPhyChn2Pipe(0xFF, u32VifPipe);
    }

    return 0;
}

s32 DrvVifSetChnBaseAddr(void)
{
    s32 ret = 0;
    u32 i;

    for (i = 0; i < E_VIF_CHANNEL_NUM; i++)
    {
        ret = HalVifSetChnBaseAddr(i);

        if (ret != 0)
        {
            return ret;
        }
    }

    return ret;
}

static u8 g_stVifInputMaskBitmap[12];

static CamOsMutex_t g_stShareMaskLock;

void DrvVifSharedInputMaskInit(void)
{
    CamOsMutexInit(&g_stShareMaskLock);
    memset(g_stVifInputMaskBitmap, 0, sizeof(g_stVifInputMaskBitmap));
}

void DrvVifSharedInputMaskRelease(void)
{
    CamOsMutexDestroy(&g_stShareMaskLock);
}

static s32 _DrvVifSharedInputMaskCtrl(VifChannel_e ch, u32 OnOff, VifInputMaskClient_e eClient)
{
    int n;
    u32 nFinalVal = 0;

    if (OnOff)
    {
        g_stVifInputMaskBitmap[ch] |= (1 << eClient);
    }
    else
    {
        g_stVifInputMaskBitmap[ch] &= ~(1 << eClient);
    }

    for (n = 0; n < E_VIF_CHANNEL_NUM; n++)
    {
        nFinalVal |= (g_stVifInputMaskBitmap[ch] >> n) & 0x1;
    }

    return nFinalVal;
}

s32 DrvVifInputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient)
{
    u32 nFinalVal;
    s32 ret;

    DrvVifSetStreamMask(ch, OnOff);
    CamOsMutexLock(&g_stShareMaskLock);
    nFinalVal = _DrvVifSharedInputMaskCtrl(ch, OnOff, eClient);
    ret = HalVifSensorMask(ch, nFinalVal);
    CamOsMutexUnlock(&g_stShareMaskLock);

    return ret;
}
EXPORT_SYMBOL(DrvVifInputMask);

s32 DrvVifInputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient)
{
    DrvVifSetStreamMask(ch, OnOff);
    CamOsMutexLock(&g_stShareMaskLock);
    g_au32SwVifMask[ch] = _DrvVifSharedInputMaskCtrl(ch, OnOff, eClient);
    CamOsMutexUnlock(&g_stShareMaskLock);

    return 0;
}
EXPORT_SYMBOL(DrvVifInputMaskFrameSync);

s32 DrvVifGetInputMask(u32 ch)
{
    return g_au32SwVifMask[ch];
}

u8 DrvVifTriggerMaskChange(u32 ch)
{
    g_au32TriggerMaskChange[ch] = 1;

    return g_au32TriggerMaskChange[ch];
}
EXPORT_SYMBOL(DrvVifTriggerMaskChange);

u8 DrvVifClearMaskChange(u32 ch)
{
    g_au32TriggerMaskChange[ch] = 0;

    return g_au32TriggerMaskChange[ch];
}

u8 DrvVifCheckMaskChange(u32 ch)
{
    return g_au32TriggerMaskChange[ch];
}

s32 DrvVifCheckMaskStatus(u32 nPhyChn)
{
    return HalVifGetSensorMask(nPhyChn);
}
EXPORT_SYMBOL(DrvVifCheckMaskStatus);

s32 DrvVifCheckInputMask(u32 nPhyChn, u32 bMask)
{
    u32 i;

    for (i = 0; i < 2000; i++)
    {
        if (HalVifGetSensorMask(nPhyChn) == bMask)
        {
            return 0;
        }

        CamOsUsSleep(500);
    }

    return -1;
}
EXPORT_SYMBOL(DrvVifCheckInputMask);

int DrvVifSetIoPad(u32 nSNRPadID, VifBusType_e eBusType, u32 nPara)
{
    if (nSNRPadID >= 3)
    {
        return -2;
    }

    return HalVifSetIoPad(nSNRPadID, eBusType, nPara);
}
EXPORT_SYMBOL(DrvVifSetIoPad);

int DrvVifShowInfo(VifChannel_e ch, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;
    u32 nVifGroup = 2;

    HalVifDevId2GroupId(ch, &nVifGroup);
    str += CamOsSnprintf(str, nStrLen, "INTF_MODE = %d\n", DrvVifGetIntfMode(nVifGroup));

    return str - sBuf;
}

int DrvVifGetInfo(VifChannel_e ch, HalVifInfo_t *pHalInfo)
{
    return HalVifGetInfo(ch, pHalInfo);
}

int DrvVifGetSensorInputFmt(VifChannel_e ch)
{
    HalVifInfo_t pHalInfo;

    HalVifGetInfo(ch, &pHalInfo);

    return pHalInfo.nInputFmt;
}
EXPORT_SYMBOL(DrvVifGetSensorInputFmt);

u32 DrvVif_DevSelectAFifo(int nVifDev, int FifoID, bool IsMerged)
{
    u32 i;
    u32 FifoHdr1 = 0;
    u32 VcHdr1 = 0;
    u32 nLastHdr0VifGroup;
    u32 nLastDevID;
    MHalHDRType_e eHdrType;

    sensorswitch = 1;
    eHdrType = DrvVifGetHdrMode((u32)nVifDev / 4);

    if (IsMerged)
    {
        HalVifFifoMerge(FifoID, 1);
    }
    else
    {
        HalVifFifoMerge(FifoID, 0);
    }

    HalVifFifoMuxSelect(nVifDev, FifoID, 0);
    nLastDevID = g_stVifDrvCtx.FifoMux2VifConnectStatus[FifoID];

    for (i = 0; i < E_VIF_CHANNEL_NUM; i++)
    {
        if (g_stVifDrvCtx.IspChnRemap[i] == nLastDevID)
        {
            g_stVifDrvCtx.IspChnRemap[i] = nVifDev;
        }
    }

    nLastHdr0VifGroup = nLastDevID / 4;
    g_stVifDrvCtx.FifoMux2VifConnectStatus[FifoID] = nVifDev;

    if (eHdrType != E_MHAL_HDR_TYPE_OFF)
    {
        for (i = 0; i < 4; i++)
        {
            if (g_stVifDrvCtx.FifoMux2VifConnectStatus[i] / 4 == nLastHdr0VifGroup && i != FifoID)
            {
                FifoHdr1 = i;
                VcHdr1 = g_stVifDrvCtx.FifoMux2VifConnectStatus[i] % 4;
                break;
            }
        }

        HalVifFifoMuxSelect(nVifDev + VcHdr1, FifoHdr1, 0);
        g_stVifDrvCtx.FifoMux2VifConnectStatus[FifoHdr1] = nVifDev + VcHdr1;
    }

    return 0;
}

u32 DrvVif_DevGetAFifoID(u32 nVifDev)
{
    u32 i;

    for (i = 0; i < 4; i++)
    {
        g_stVifDrvCtx.FifoMux2VifConnectStatus[i] = HalVif_GetFifoVifSel(i);
        CamOsPrintf("Fifo=%d  Connect DevID=%d ", i, g_stVifDrvCtx.FifoMux2VifConnectStatus[i]);
    }

    for (i = 0; i < 4; i++)
    {
        if (g_stVifDrvCtx.FifoMux2VifConnectStatus[i] == nVifDev)
        {
            return i;
        }
    }

    return -1;
}

u32 DrvVif_GetAFifoMergeStatus(u32 AFifoID, MHal_VIF_FIFO_Info_t *FifoInfo)
{
    u32 nStatus = HalVif_DevGetFifoMergeStatus(AFifoID);

    FifoInfo->u32Merged = (nStatus == 0) ? 1 : 0;

    if (nStatus == 1)
    {
        if (AFifoID == E_MHAL_AFIFO_ID_0 || AFifoID == E_MHAL_AFIFO_ID_1)
        {
            FifoInfo->u32FIFO_Size = 2;
        }
        else if (AFifoID == E_MHAL_AFIFO_ID_2 || AFifoID == E_MHAL_AFIFO_ID_3)
        {
            FifoInfo->u32FIFO_Size = 1;
        }
    }
    else if (nStatus == 0)
    {
        if (AFifoID == E_MHAL_AFIFO_ID_0)
        {
            FifoInfo->u32FIFO_Size = 3;
        }
        else if (AFifoID == E_MHAL_AFIFO_ID_2)
        {
            FifoInfo->u32FIFO_Size = 2;
        }
        else if (AFifoID == E_MHAL_AFIFO_ID_1 || AFifoID == E_MHAL_AFIFO_ID_3)
        {
            FifoInfo->u32FIFO_Size = 0;
        }
    }
    else
    {
        return -1;
    }

    return 0;
}

u32 DrvVif_GetRealTimePipeSourceInfo(u32 nVifPipe)
{
    return HalVifGetRealTimePipeSourceInfo(nVifPipe);
}

u32 DrvVifDualSnrRTEnablePwm(bool *PwmOnOff)
{
    *PwmOnOff = HalVifGetDualSnrConfig(E_VIF_DUAL_SNR_RT_PWM_SYNC);

    return 0;
}
EXPORT_SYMBOL(DrvVifDualSnrRTEnablePwm);

u32 DrvVifDualSnrRTGetPad(u32 *SnrPadID0, u32 *SnrPadID1)
{
    HalVifGetDualSnrBind(SnrPadID0, SnrPadID1);

    return 0;
}
EXPORT_SYMBOL(DrvVifDualSnrRTGetPad);

u32 DrvVifDualSnrRTGetPwmPin(u32 *PwmPin)
{
    *PwmPin = HalVifGetDualSnrConfig(E_VIF_DUAL_SNR_RT_PWM_PIN);

    return 0;
}
EXPORT_SYMBOL(DrvVifDualSnrRTGetPwmPin);

u32 DrvVifDualSnrRTGetPwmSync(bool *IsSyncEn, u32 *Snr0Pol, u32 *Snr1Pol)
{
    *IsSyncEn = HalVifGetDualSnrConfig(E_VIF_DUAL_SNR_RT_PWM_SYNC);
    *Snr0Pol = HalVifGetDualSnrConfig(E_VIF_DUAL_SNR_RT_PWM_SR0);
    *Snr1Pol = HalVifGetDualSnrConfig(E_VIF_DUAL_SNR_RT_PWM_SR1);

    return 0;
}
EXPORT_SYMBOL(DrvVifDualSnrRTGetPwmSync);

u32 DrvVifDualSnrRTConfigPwm(u32 *BaseClock, u32 *HiDuty, u32 *LoDuty)
{
    *BaseClock = HalVifGetDualSnrConfig(E_VIF_DUAL_SNR_RT_PWM_CYCLE);
    *HiDuty = 0;
    *LoDuty = 0;

    return 0;
}
EXPORT_SYMBOL(DrvVifDualSnrRTConfigPwm);

int DrvVifSetExternalConfig(int u32SnrPad, int eHwClass, MHal_ExternalConfig_u *puExtCfg)
{
    char BufName[32];
    int i;

    if (eHwClass == 0)
    {
        for (i = 0; i < 20; i++)
        {
            if (strcmp(g_astVifSnrPadMode[i].nPadConfigName, puExtCfg->tExtCfgPadMux.sName) == 0)
            {
                HalVifSetVifSnrPadMode(i, puExtCfg->tExtCfgPadMux.s32Value);
                break;
            }
        }
    }
    else if (eHwClass == 9)
    {
        for (i = 0; i < 1; i++)
        {
            sprintf(BufName, "vif_sr_gpio_puse_%d", i);

            if (strcmp(BufName, puExtCfg->tExtCfgPadMux.sName) == 0)
            {
                g_au32SnrGpioPuse[i] = puExtCfg->tExtCfgPadMux.s32Value;
                break;
            }
        }
    }

    return 0;
}
