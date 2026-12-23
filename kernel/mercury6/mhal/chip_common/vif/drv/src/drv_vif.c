#include "cam_os_wrapper.h"
#include "../inc/vif_common.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/mercury6/pub/vif_datatype.h"
#include "../pub/bufptr.h"
#include "../inc/drv_vif.h"
#include "../../hal/mercury6/pub/hal_vif_reg.h"
#include "../../hal/mercury6/pub/hal_ispscl_vif.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/mercury6/pub/hal_isp_vif.h"
#include "../pub/drv_isp_vif.h"
#include "../inc/vif_log.h"
#include "../../hal/mercury6/pub/hal_vif.h"

static u32 gSwVifMask[16];
static u32 gTriggerMaskChange[16];

extern u32 IPCRamPhys;
extern void DrvVifWdmaDoneCb(void *pData);

typedef enum
{
    _CUS_BAYER_RG = 0,
    _CUS_BAYER_GR = 1,
    _CUS_BAYER_BG = 2,
    _CUS_BAYER_GB = 3,
} _CUS_SEN_BAYER;

volatile VifRingBufShm_t *SHM_Ring;
const char *MCU_state_tlb[3] = {"STOP", "START", "POLLING"};
VifnPTs vif_npts[16];
const u32 FpsBitMaskArray[6] = {0xFFFFFFFF, 0x55555555, 0x11111111, 0x01010101, 0x77777777, 0x00000000};

union MetaData
{
    u64 val;
    struct
    {
        u64 counter : 48;
        u64 reserved : 8;
        u64 channel : 8;
    };
};

struct dev2snrpad
{
    u8 snr_pad;
    u8 plane_id[4];
};

struct vif_drv_data
{
    void *vif_callback[16][4];
    void *private_data[16][4];
    MHal_VIF_IntfMode_e intf_mode[4];
    MHal_VIF_WorkMode_e work_mode[16];
    MHal_VIF_MultiplexMode_e multiplex_mode[4];
    MHalHDRType_e hdr_mode[4];
    MHal_VIF_RingBufElm_t ring_buf[16];
    MHalAllocPhyMem_t stMemAlloc;
    MHal_VIF_SyncAttr_t tSyncAttr[16];
    BufPtr_t *pRtHdrHandle;
    union MetaData meta_data[16];
    u8 frame_end_data[16];
    ISRCB_Handle isrcb_handle[16];
    u8 fifofull_isrcb_data[16];
    ISRCB_Handle fifofull_isrcb_handle[16];
    u8 use_default_dev2snrpad;
    struct dev2snrpad vif_dev2snrpad_map[4];
    u32 VifChnStatus[16];
    u32 Pipe2VCMux[8];
    u32 Pipe2PortStatus[8][2];
    u32 Vif_Min_Height[4];
    u32 Vif_SkipStartFrame[16];
    u32 Vif_StreamMask[16];
    u32 VifMIPIChnStatus[16];
    VIFChnParam_t stVIFChnInfo[16];
    MHal_VIF_WorkMode_e port_work_mode[8][2];
    u32 nTotalFrameCount[16];
};


void DrvVif_CtxInit(void);
void DrvVif_Dev2SNRPadCtxInit(void);
void DrvVif_CtxDeInit(void);
void DrvVif_SetMetaDataCnt(u32 nPhyChn, u64 counter);
u64 DrvVif_GetSensorFrmCnt64(u32 nVifChn);
u8 DrvVif_SetUseDefaultPadMap(u8 u8UseDefault);
u8 DrvVif_IsUseDefaultPadMap(void);
u8 DrvVif_SetDev2SNRPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId);
u32 DrvVif_GetDev2SNRPadID(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);
u32 DrvVif_ChnID2DevID(u32 nChnID);
u32 DrvVif_ChnID2PhyChn(u32 nChnID);
u32 DrvVif_GetDevIDBySNRPadID(u32 nSNRPadID);
s32 DrvVif_SNRPad2GroupID(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);
s32 DrvVif_Dev2GroupID(u8 u8DevID, u8 *u8GroupID);
s32 DrvVif_Group2DevID(u8 u8GroupID, u8 *u8DevID);
s32 DrvVif_Dev2ChnID(u8 u8DevID, u8 *u8ChnID);
void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);
void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);
void DrvVif_RegisterFifoFullCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);
s32 DrvVif_GetFillingRingBufElm(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);
void DrvVif_DoVifLineCntCb(VIF_CHANNEL_e ch);
void DrvVif_DoVifFrameStartCb(VIF_CHANNEL_e ch);
void DrvVif_DoVifFrameEndCb(VIF_CHANNEL_e ch);
void DrvVif_DoVifFifoFullEventCb(void *pData);
void DrvVif_ResetTotalFrameCount(void);
u32 DrvVif_GetTotalFrameCount(VIF_CHANNEL_e ch);
MHalPixelFormat_e _DrvVif_BppBayerIDtoFormat(VIF_SENSOR_FORMAT_e eFmt, _CUS_SEN_BAYER eBayerID);
s32 DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData);
void DrvVif_SetIntfMode(u32 nVifGroup, MHal_VIF_IntfMode_e mode);
inline MHal_VIF_IntfMode_e DrvVif_GetIntfMode(u32 nVifGroup);
void DrvVif_SetWorkMode(u32 nVifDev, MHal_VIF_WorkMode_e mode);
inline MHal_VIF_WorkMode_e DrvVif_GetWorkMode(u32 nVifDev);
void DrvVif_SetMultiplexMode(u32 nVifGroup, MHal_VIF_MultiplexMode_e mode);
inline MHal_VIF_MultiplexMode_e DrvVif_GetMultiplexMode(u32 nVifGroup);
inline u32 DrvVif_SetPortWorkMode(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, MHal_VIF_WorkMode_e mode);
MHal_VIF_WorkMode_e DrvVif_GetPortWorkMode(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort);
void DrvVif_SetHdrMode(u32 nVifGroup, MHalHDRType_e mode);
inline MHalHDRType_e DrvVif_GetHdrMode(u32 nVifGroup);
inline void DrvVif_SetMemAllocator(MHalAllocPhyMem_t *pstAlloc);
MHalAllocPhyMem_t *DrvVif_GetMemAllocator(void);
s32 initialSHMRing(VifRingBufShm_t **ringbuf);
s32 unInitialSHMRing(void);
s32 resetSHMRingByChnID(u32 u32VifChn);
u64 GetTimerCnt64(u32 npts, u8 portidx);
u32 GetTimerCnt32(u32 npts, u8 portidx);
u32 convertMhalBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo);
u32 convertMhalRgbBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo, MHalHDRType_e eHDR);
u32 convertMCUBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, u8 portidx);
s32 convertMCURgbBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, u8 portidx);
u32 convertFPSMaskToMCU(u32 mask);
void DrvVifFreeRtHdrBuf(struct BufPtr_t *pBuf);
BufPtr_t *DrvVifGetRtHdrBufHandle(void);
s32 DrvVif_GroupSetConfig_BT1120(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);
s32 DrvVif_GroupSetConfig_BT656(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);
s32 DrvVif_GroupSetConfig_Parallel(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr);
s32 DrvVif_SensorReset(u32 nSNRPadID, u32 ePOL);
s32 DrvVif_SensorPdwn(u32 nSNRPadID, u32 ePOL);
s32 DrvVif_SetMclk(u32 nSNRPadID, u8 nOnOff, u32 nMclk);
s32 DrvVif_QueryMCLK(u32 nSNRPadID, u32 nMclk);
s32 DrvVif_SetMclk_Ext(u32 nVifGroup, MHal_VIF_MclkSource_e nMclk);
s32 DrvVif_FindNextDevID(u32 nVifDev, u32 *outDevID, u8 *outPlaneID);
s32 DrvVif_GroupSetConfig_MIPI(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc);
s32 DrvVif_GroupEnable(u32 group);
inline s32 DrvVif_SetChnImageInfo(u32 nVifChn, u32 width, u32 height);
inline s32 DrvVif_GetChnImageInfo(u32 nVifChn, u32 *width, u32 *height);
s32 DrvVif_GroupDisable(u32 group);
s32 DrvVif_DevSetConfig_BT656(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVif_DevSetConfig_Parallel(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVif_DevSetConfig_MIPI(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVif_DevEnable(u32 nVifDev);
s32 DrvVif_DevDisable(MHal_VIF_CHN nVifDev);
s32 DrvVif_PortStatQuery(u32 nVifPipe, u32 nVifPort, MHal_VIF_PortStat_t *pstStat);
s32 DrvVif_PipeSetConfig(u32 nVifDev, u32 nVifPipe, MHal_VIF_PipeCfg_t *pstPipe);
inline s32 DrvVif_GetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe);
inline s32 DrvVif_SetPhyChn2Pipe(u32 u32PhyChn, u32 u32VifPipe);
inline s32 DrvVif_GetPhyChnByPipe(u32 u32VifPipe, u32 *u32PhyChn);
s32 DrvVif_GetVifChnByPipe(MHal_VIF_PIPE u32VifPipe, MHal_VIF_CHN *u32VifChn);
inline s32 DrvVif_SetPhyChnStatus(MHal_VIF_PHY u32PhyChn, u32 Enbale);
s32 DrvVif_GetPhyChnStatus(MHal_VIF_PHY u32PhyChn);
inline s32 DrvVif_SetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, u32 Enbale);
inline s32 DrvVif_GetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort);
s32 DrvVif_SetSkipStartFrame(u32 nVifDev, u32 enable);
s32 DrvVif_GetSkipStartFrame(u32 nVifDev);
inline s32 DrvVif_SetStreamMask(u32 nVifDev, u32 mask);
s32 DrvVif_GetStreamMask(u32 nVifDev);
s32 DrvVif_PortDisable_BT656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVif_PortSetConfig_BT656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVif_PortDisable_Parallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVif_PortSetConfig_Parallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
inline void DrvVif_SetISR_MIPI_HDR(u32 u32VifChn, u8 enable);
s32 DrvVif_GetISR_MIPI_HDR(u32 u32VifChn);
s32 DrvVif_PortDisable_MIPI(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVif_PortSetConfig_MIPI(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort);
s32 DrvVif_QueueFrameBuffer(u32 nVifDev, u32 nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo);
s32 DrvVif_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, u32 *pNumBuf);
s32 DrvVif_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);
s32 DrvVif_setChnFPSBitMask(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_FrameRate_e u32Chnfps, u32 *manualMask);
s32 DrvVif_setARMControlStatus(u16 status);
s32 DrvVif_getMCUStatus(u16 *status);
u32 DrvVif_changeMCUStatus(u16 status);
u32 DrvVif_stopMCU(void);
u32 DrvVif_startMCU(void);
u32 DrvVif_pollingMCU(void);
u32 DrvVif_pauseMCU(void);
s32 DrvVif_CLK(void);
s32 DrvVif_PatGenCfg(VIF_CHANNEL_e ch, VifPatGenCfg_t *PatGenCfg);
s32 DrvVif_LineCnt0(VIF_CHANNEL_e ch, u32 linecnt);
s32 DrvVif_LineCnt1(VIF_CHANNEL_e ch, u32 linecnt);
s32 DrvVif_LineCountCfg(VIF_CHANNEL_e ch, u32 linecnt0, u32 linecnt1);
s32 DrvVif_ChannelEnable(VIF_CHANNEL_e ch, u8 ben);
s32 DrvVif_SetDefaultIntsMask(void);
s32 DrvVif_SetDefaultPipeConfig(void);
s32 DrvVifSetChnBaseAddr(void);
s32 DrvVif_MCULoadBin(void);
void DrvVif_SharedInputMaskInit(void);
void DrvVif_SharedInputMaskRelease(void);
static s32 DrvVif_SharedInputMaskCtrl(VIF_CHANNEL_e ch, u32 OnOff, VifInputMaskClient_e eClient);
s32 DrvVif_InputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);
s32 DrvVif_InputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient);
s32 DrvVif_GetInputMask(u32 ch);
u8 DrvVif_TriggerMaskChange(u32 ch);
u8 DrvVif_ClearMaskChange(u32 ch);
u8 DrvVif_CheckMaskChange(u32 ch);
s32 DrvVif_CheckMaskStatus(u32 nPhyChn);
s32 DrvVif_CheckInputMask(u32 nPhyChn, u32 bMask);
s32 DrvVif_Reset(void);
s32 DrvVif_EnableInterrupt(VIF_CHANNEL_e ch, unsigned char en);
void DrvVif_SetVifFrameStartInt(u16 ch_bitmask, u8 en);
inline s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara);
int DrvVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);
int DrvVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pHalInfo);
int DrvVif_GetSensorInputFmt(VIF_CHANNEL_e ch);
int DrvVif_GetWdmaInputFmt(int wdma_id);

struct vif_drv_data vif_drv_ctx;

CamOsMutex_t mculock;

void DrvVif_CtxInit(void)
{
    u32 i, j;

    for (i = 0; i < 4; i++)
    {
        vif_drv_ctx.intf_mode[i] = E_MHAL_VIF_MODE_MAX;
    }

    for (i = 0; i < 16; i++)
    {
        vif_drv_ctx.work_mode[i] = E_MHAL_VIF_WORK_MODE_MAX;
        vif_drv_ctx.VifChnStatus[i] = 0;
        vif_drv_ctx.stVIFChnInfo[i].uCrop_W = 0;
        vif_drv_ctx.stVIFChnInfo[i].uCrop_H = 0;
        vif_drv_ctx.Vif_SkipStartFrame[i] = 0;
        vif_drv_ctx.Vif_StreamMask[i] = 1;
        vif_drv_ctx.VifMIPIChnStatus[i] = 0;
        vif_drv_ctx.nTotalFrameCount[i] = 0;
    }

    for (i = 0; i < 16; i++)
    {
        vif_drv_ctx.meta_data[i].val = 0;
    }

    for (i = 0; i < 8; i++)
    {
        vif_drv_ctx.Pipe2VCMux[i] = 0xFF;
        for (j = 0; j < 2; j++)
        {
            vif_drv_ctx.Pipe2PortStatus[i][j] = 0;
            vif_drv_ctx.port_work_mode[i][j] = E_MHAL_VIF_WORK_MODE_MAX;
        }
    }

    for (i = 0; i < 4; i++)
    {
        vif_drv_ctx.Vif_Min_Height[i] = 2160;
    }

    memset(vif_drv_ctx.vif_callback, 0, sizeof(vif_drv_ctx.vif_callback));
    memset(vif_drv_ctx.private_data, 0, sizeof(vif_drv_ctx.private_data));
    memset(gSwVifMask, 0, sizeof(gSwVifMask));
}

void DrvVif_Dev2SNRPadCtxInit(void)
{
    u32 i, j;

    for (i = 0; i < 4; i++)
    {
        vif_drv_ctx.vif_dev2snrpad_map[i].snr_pad = 0xFF;
        for (j = 0; j < 4; j++)
        {
            vif_drv_ctx.vif_dev2snrpad_map[i].plane_id[j] = 0xFF;
        }
    }
}

void DrvVif_CtxDeInit(void)
{
}

void DrvVif_SetMetaDataCnt(u32 nPhyChn, u64 counter)
{
    u32 nChnID;
    u32 nPhyChn_r;
    u32 nPipe;

    if (nPhyChn >= 8)
        nPipe = nPhyChn - 8;
    else
        nPipe = nPhyChn;

    DrvVif_GetPhyChnByPipe(nPipe, &nPhyChn_r);
    if (HalVif_PhyChn2ChnID(nPhyChn_r, &nChnID) == 0)
    {
        vif_drv_ctx.meta_data[nPhyChn].counter = counter;
        vif_drv_ctx.meta_data[nPhyChn].channel = nChnID;
    }
}

u64 DrvVif_GetSensorFrmCnt64(u32 nVifChn)
{
    if (nVifChn == 0xFFFFFFFF)
        return 0;
    return vif_drv_ctx.meta_data[nVifChn % 16].counter;
}

u8 DrvVif_SetUseDefaultPadMap(u8 u8UseDefault)
{
    vif_drv_ctx.use_default_dev2snrpad = u8UseDefault;
    return 0;
}

u8 DrvVif_IsUseDefaultPadMap(void)
{
    return vif_drv_ctx.use_default_dev2snrpad;
}

u8 DrvVif_SetDev2SNRPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId)
{
    u32 nVifSubDev = nVifDev % 4;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Group[%d] Dev[%d]= SensorPad[%d], plane %d\n", __FUNCTION__, nVifGroup, nVifDev, nSnrPad, nPlaneId);
    vif_drv_ctx.vif_dev2snrpad_map[nVifGroup].snr_pad = nSnrPad;
    vif_drv_ctx.vif_dev2snrpad_map[nVifGroup].plane_id[nVifSubDev] = nPlaneId;
    return 0;
}

u32 DrvVif_GetDev2SNRPadID(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId)
{
    u32 ret = 0;
    u32 nVifSubDev = nVifDev % 4;

    *nSnrPad = vif_drv_ctx.vif_dev2snrpad_map[nVifGroup].snr_pad;
    if (vif_drv_ctx.vif_dev2snrpad_map[nVifGroup].snr_pad == 0xFF)
    {
        *nPlaneId = 0xFF;
        ret = -2;
    }
    else
    {
        *nPlaneId = vif_drv_ctx.vif_dev2snrpad_map[nVifGroup].plane_id[nVifSubDev];
    }
    return ret;
}

u32 DrvVif_ChnID2DevID(u32 nChnID)
{
    u32 nDevID;

    if (HalVif_ChnID2DevID(nChnID, &nDevID) != 0)
        return 0;
    return nDevID;
}

u32 DrvVif_ChnID2PhyChn(u32 nChnID)
{
    u32 nPhyChn;

    if (HalVif_ChnID2PhyChn(nChnID, &nPhyChn) != 0)
        return 0;
    return nPhyChn;
}

u32 DrvVif_GetDevIDBySNRPadID(u32 nSNRPadID)
{
    u32 nDevID;

    if (HalVif_GetDevIDBySNRPadID(nSNRPadID, &nDevID) != 0)
        return 0xFF;
    return nDevID;
}

s32 DrvVif_SNRPad2GroupID(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID)
{
    u32 ret = -1;
    u32 nGroupID;

    for (nGroupID = 0; nGroupID < 4; nGroupID++)
    {
        if (vif_drv_ctx.vif_dev2snrpad_map[nGroupID].snr_pad == u8SNRPadID)
        {
            *u8GroupID = nGroupID;
            if (u8PlaneID)
                *u8PlaneID = vif_drv_ctx.vif_dev2snrpad_map[nGroupID].plane_id[0];
            return 0;
        }
    }

    *u8GroupID = 0xFF;
    if (u8PlaneID)
        *u8PlaneID = 0xFF;
    return ret;
}

s32 DrvVif_Dev2GroupID(u8 u8DevID, u8 *u8GroupID)
{
    u32 nGroupID;

    if (HalVif_DevID2GroupID(u8DevID, &nGroupID) != 0)
        return -1;
    *u8GroupID = nGroupID;
    return 0;
}

s32 DrvVif_Group2DevID(u8 u8GroupID, u8 *u8DevID)
{
    u32 nDevID;

    if (HalVif_GroupID2DevID(u8GroupID, &nDevID) != 0)
        return -1;
    *u8DevID = nDevID;
    return 0;
}

s32 DrvVif_Dev2ChnID(u8 u8DevID, u8 *u8ChnID)
{
    u32 nChnID;

    if (HalVif_DevID2ChnID(u8DevID, &nChnID) != 0)
        return -1;
    *u8ChnID = nChnID;
    return 0;
}

void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData)
{
    vif_drv_ctx.vif_callback[ch][E_VIF_EVENT_FRAME_START] = CallBack;
    vif_drv_ctx.private_data[ch][E_VIF_EVENT_FRAME_START] = pPrivateData;
}

void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData)
{
    vif_drv_ctx.vif_callback[ch][1] = CallBack;
    vif_drv_ctx.private_data[ch][1] = pPrivateData;
}

void DrvVif_RegisterFifoFullCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData)
{
    vif_drv_ctx.vif_callback[ch][3] = CallBack;
    vif_drv_ctx.private_data[ch][3] = pPrivateData;
}

s32 DrvVif_GetFillingRingBufElm(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u32 mcu_chn = u32VifChn + (u32ChnPort ? 8 : 0);
    u8 p_ridx = SHM_Ring[mcu_chn].nReadIdx;

    if (SHM_Ring[mcu_chn].data[p_ridx].nStatus == E_VIF_BUF_FILLING)
    {
        convertMCUBuffElmtoMhal(&SHM_Ring[mcu_chn].data[p_ridx], ptFbInfo, mcu_chn);
        return 0;
    }
    return -1;
}

void DrvVif_DoVifLineCntCb(VIF_CHANNEL_e ch)
{
    MHal_VIF_EventCallback_fp cb = vif_drv_ctx.vif_callback[ch][1];
    void *private_data = vif_drv_ctx.private_data[ch][1];
    MHal_VIF_RingBufElm_t *buf = NULL;

    if (cb)
        cb(ch, E_VIF_EVENT_LINE_COUNT_HIT1, buf, private_data);
}

void DrvVif_DoVifFrameStartCb(VIF_CHANNEL_e ch)
{
    MHal_VIF_EventCallback_fp cb = vif_drv_ctx.vif_callback[ch][0];
    void *private_data = vif_drv_ctx.private_data[ch][0];
    MHal_VIF_RingBufElm_t *buf = NULL;

    if (cb)
        cb(ch, E_VIF_EVENT_FRAME_START, buf, private_data);
}

void DrvVif_DoVifFrameEndCb(VIF_CHANNEL_e ch)
{
    MHal_VIF_EventCallback_fp cb = vif_drv_ctx.vif_callback[ch][2];
    void *private_data = vif_drv_ctx.private_data[ch][2];
    MHal_VIF_RingBufElm_t *buf = &vif_drv_ctx.ring_buf[ch];

    if (cb)
        cb(ch, E_VIF_EVENT_FRAME_END, buf, private_data);
    vif_drv_ctx.nTotalFrameCount[ch]++;
}

void DrvVif_DoVifFifoFullEventCb(void *pData)
{
    u32 FifoID = (u32)pData;
    u32 nEvent = E_VIF_EVENT_FIFO_FULL;
    MHal_VIF_EventCallback_fp cb = vif_drv_ctx.vif_callback[FifoID][3];
    void *private_data = vif_drv_ctx.private_data[FifoID][3];

    if (cb)
    {
        CamOsPrintf("DrvVif_DoVifFifoFullEventCb Fifo=%d\n", FifoID);
        cb(FifoID, nEvent, NULL, private_data);
    }
}

void DrvVif_ResetTotalFrameCount(void)
{
    u32 ch;

    for (ch = 0; ch < 16; ch++)
        vif_drv_ctx.nTotalFrameCount[ch] = 0;
}

u32 DrvVif_GetTotalFrameCount(VIF_CHANNEL_e ch)
{
    return vif_drv_ctx.nTotalFrameCount[ch];
}

MHalPixelFormat_e _DrvVif_BppBayerIDtoFormat(VIF_SENSOR_FORMAT_e eFmt, _CUS_SEN_BAYER eBayerID)
{
    MHalPixelFormat_e eRet;

    switch (eFmt)
    {
        case VIF_SENSOR_FORMAT_8BIT:
            eRet = E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_RG;
            break;
        case VIF_SENSOR_FORMAT_10BIT:
            eRet = E_MHAL_PIXEL_FRAME_RGB_BAYER_10BPP_GR;
            break;
        case VIF_SENSOR_FORMAT_16BIT:
            eRet = E_MHAL_PIXEL_FRAME_RGB_BAYER_16BPP_BG;
            break;
        case VIF_SENSOR_FORMAT_12BIT:
            eRet = E_MHAL_PIXEL_FRAME_RGB_BAYER_12BPP_GB;
            break;
        default:
            eRet = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            break;
    }
    return eRet;
}

s32 DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, u32 param, void *pPrivateData)
{
    s32 ret = 0;

    vif_drv_ctx.vif_callback[ch][2] = CallBack;
    vif_drv_ctx.private_data[ch][2] = pPrivateData;
    return ret;
}

void DrvVif_SetIntfMode(u32 nVifGroup, MHal_VIF_IntfMode_e mode)
{
    vif_drv_ctx.intf_mode[nVifGroup] = mode;
}

inline MHal_VIF_IntfMode_e DrvVif_GetIntfMode(u32 nVifGroup)
{
    return vif_drv_ctx.intf_mode[nVifGroup];
}

void DrvVif_SetWorkMode(u32 nVifDev, MHal_VIF_WorkMode_e mode)
{
    vif_drv_ctx.work_mode[nVifDev] = mode;
}

inline MHal_VIF_WorkMode_e DrvVif_GetWorkMode(u32 nVifDev)
{
    return vif_drv_ctx.work_mode[nVifDev];
}

void DrvVif_SetMultiplexMode(u32 nVifGroup, MHal_VIF_MultiplexMode_e mode)
{
    vif_drv_ctx.multiplex_mode[nVifGroup] = mode;
}

inline MHal_VIF_MultiplexMode_e DrvVif_GetMultiplexMode(u32 nVifGroup)
{
    return vif_drv_ctx.multiplex_mode[nVifGroup];
}

inline u32 DrvVif_SetPortWorkMode(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, MHal_VIF_WorkMode_e mode)
{
    if (mode == E_MHAL_VIF_WORK_MODE_REALTIME && (u32VifPipe > 2 || u32VifPort != 0))
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] UnSupport Realtime mode \n", __FUNCTION__);
        return -1;
    }
    vif_drv_ctx.port_work_mode[u32VifPipe][u32VifPort] = mode;
    return 0;
}

MHal_VIF_WorkMode_e DrvVif_GetPortWorkMode(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort)
{
    return vif_drv_ctx.port_work_mode[u32VifPipe][u32VifPort];
}

void DrvVif_SetHdrMode(u32 nVifGroup, MHalHDRType_e mode)
{
    vif_drv_ctx.hdr_mode[nVifGroup] = mode;
}

inline MHalHDRType_e DrvVif_GetHdrMode(u32 nVifGroup)
{
    return vif_drv_ctx.hdr_mode[nVifGroup];
}

inline void DrvVif_SetMemAllocator(MHalAllocPhyMem_t *pstAlloc)
{
    if (pstAlloc)
        vif_drv_ctx.stMemAlloc = *pstAlloc;
    else
        memset(&vif_drv_ctx.stMemAlloc, 0, sizeof(MHalAllocPhyMem_t));
}

MHalAllocPhyMem_t *DrvVif_GetMemAllocator(void)
{
    return &vif_drv_ctx.stMemAlloc;
}

static VifRingBufShm_t gstRingBuf[16];

s32 initialSHMRing(VifRingBufShm_t **ringbuf)
{
    u32 idx;
    u32 sub_idx;

    SHM_Ring = gstRingBuf;
    VIFLOG(VIF_LOG_LV_INFO, "==========!!!!!!!!!!!=============Ptr = %p, sizeof framebuf = %d  size of ringbuf = %d\n", SHM_Ring, sizeof(VifRingBufElm_mcu), sizeof(VifRingBufShm_t));

    if (!SHM_Ring)
        return -1;

    *ringbuf = (VifRingBufShm_t *)SHM_Ring;
    memset((void *)SHM_Ring, 0, sizeof(VifRingBufShm_t) * 16);
    memset(vif_npts, 0, sizeof(vif_npts));

    for (idx = 0; idx < 16; idx++)
    {
        SHM_Ring[idx].nReadIdx = 0;
        SHM_Ring[idx].nWriteIdx = 0;
        SHM_Ring[idx].nFrameStartCnt = 0;
        SHM_Ring[idx].nFrameDoneCnt = 0;
        SHM_Ring[idx].nFrameDoneSubCnt = 0;
        SHM_Ring[idx].nDropFrameCnt = 0;
        SHM_Ring[idx].nFPS_bitMap = 0xFFFFFFFF;
        for (sub_idx = 0; sub_idx < 8; sub_idx++)
            SHM_Ring[idx].data[sub_idx].nStatus = E_VIF_BUF_INVALID;
    }

    CamOsMutexInit(&mculock);
    return 0;
}

s32 unInitialSHMRing(void)
{
    memset((void *)SHM_Ring, 0, sizeof(VifRingBufShm_t) * 16);
    memset(vif_npts, 0, sizeof(vif_npts));
    SHM_Ring = NULL;
    CamOsMutexDestroy(&mculock);
    return 0;
}

s32 resetSHMRingByChnID(u32 u32VifChn)
{
    u32 idx;
    u32 sub_idx;

    if (HalVif_ChnID2PhyChn(u32VifChn, &idx) != 0)
        return -1;

    SHM_Ring[idx].nStartFrame = 0;
    SHM_Ring[idx].nReadIdx = 0;
    SHM_Ring[idx].nWriteIdx = 0;
    SHM_Ring[idx].pre_nReadIdx = 0;
    SHM_Ring[idx].nFrameStartCnt = 0;
    SHM_Ring[idx].nFrameDoneCnt = 0;
    SHM_Ring[idx].nFrameDoneSubCnt = 0;
    SHM_Ring[idx].nDropFrameCnt = 0;
    SHM_Ring[idx].nFPS_bitMap = 0xFFFFFFFF;
    for (sub_idx = 0; sub_idx < 8; sub_idx++)
    {
        SHM_Ring[idx].data[sub_idx].nStatus = E_VIF_BUF_INVALID;
        SHM_Ring[idx].nField2Combine[sub_idx] = 0;
    }
    return 0;
}

u64 GetTimerCnt64(u32 npts, u8 portidx)
{
    u32 count;

    if (npts < vif_npts[portidx].prev_count)
        count = (0xFFFFFFFF - vif_npts[portidx].prev_count) + npts;
    else
        count = npts - vif_npts[portidx].prev_count;

    vif_npts[portidx].prev_count = npts;
    vif_npts[portidx].count64 += count;
    return vif_npts[portidx].count64;
}

u32 GetTimerCnt32(u32 npts, u8 portidx)
{
    u64 val;
    u64 r;

    val = GetTimerCnt64(npts, portidx);
    return CamOsMathDivU64(val, 12, &r);
}

u32 convertMhalBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo)
{
    mcu->nPhyBufAddrY_H = ptFbInfo->u64PhyAddr[0] >> 32;
    mcu->nPhyBufAddrY_L = (u32)ptFbInfo->u64PhyAddr[0] >> 5;
    mcu->nPhyBufAddrC_H = ptFbInfo->u64PhyAddr[1] >> 32;
    mcu->nPhyBufAddrC_L = (u32)ptFbInfo->u64PhyAddr[1] >> 5;
    mcu->PitchY = (ptFbInfo->u32Stride[0] + 31) >> 5;
    mcu->PitchC = (ptFbInfo->u32Stride[1] + 31) >> 5;
    mcu->nCropX = ptFbInfo->nCropX;
    mcu->nCropY = ptFbInfo->nCropY;
    mcu->nCropW = ptFbInfo->nCropW - 1;
    mcu->nCropH = (ptFbInfo->nCropH - 1) | 0x8000;
    mcu->nHeightY = mcu->nCropH;
    mcu->nHeightC = ((ptFbInfo->nCropH >> 1) - 1) | 0x8000;
    mcu->nPTS = ptFbInfo->nPTS;
    mcu->nMiPriv = ptFbInfo->nMiPriv;
    mcu->nStatus = ptFbInfo->nStatus;
    mcu->tag = 0;
    return 0;
}

u32 convertMhalRgbBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo, MHalHDRType_e eHDR)
{
    mcu->nPhyBufAddrY_H = ptFbInfo->u64PhyAddr[0] >> 32;
    mcu->nPhyBufAddrY_L = (u32)ptFbInfo->u64PhyAddr[0];
    mcu->nPhyBufAddrC_H = 0;
    mcu->nPhyBufAddrC_L = 0;
    mcu->PitchY = ptFbInfo->u32Stride[0] >> 4;
    mcu->PitchC = 0;
    mcu->nCropX = ptFbInfo->nCropX;
    mcu->nCropY = ptFbInfo->nCropY;
    mcu->nCropW = ptFbInfo->nCropW;
    mcu->nCropH = ptFbInfo->nCropH;
    mcu->nPixelFormat = ptFbInfo->ePixelFormat;
    mcu->nDataPrec = ptFbInfo->eDataPrec;
    mcu->nHeightY = mcu->nCropH;
    mcu->nHeightC = 0;
    mcu->nPTS = ptFbInfo->nPTS;
    mcu->nMiPriv = ptFbInfo->nMiPriv;
    mcu->nStatus = ptFbInfo->nStatus;
    mcu->tag = 0;

    if (ptFbInfo->eFieldType == E_MHAL_FIELDTYPE_BOTH)
    {
        mcu->PitchY = mcu->PitchY << 1;
        mcu->nPhyBufAddrC_H = (ptFbInfo->u64PhyAddr[0] + ptFbInfo->u32Stride[0]) >> 32;
        mcu->nPhyBufAddrC_L = (u32)(ptFbInfo->u64PhyAddr[0] + ptFbInfo->u32Stride[0]);
        mcu->tag |= 0x40;
    }

    if (eHDR == E_MHAL_HDR_TYPE_VC || eHDR == E_MHAL_HDR_TYPE_DOL)
    {
        mcu->nPhyBufAddrC_H = (ptFbInfo->u64PhyAddr[0] + ptFbInfo->u32Stride[0] * ptFbInfo->nCropH) >> 32;
        mcu->nPhyBufAddrC_L = (u32)(ptFbInfo->u64PhyAddr[0] + ptFbInfo->u32Stride[0] * ptFbInfo->nCropH);
        mcu->tag |= 0x80;
    }
    return 0;
}

u32 convertMCUBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, u8 portidx)
{
    u64 tmp;

    tmp = mcu->nPhyBufAddrY_H;
    element->u64PhyAddr[0] = (tmp << 32) | (u32)(mcu->nPhyBufAddrY_L << 5);
    tmp = mcu->nPhyBufAddrC_H;
    element->u64PhyAddr[1] = (tmp << 32) | (u32)(mcu->nPhyBufAddrC_L << 5);
    element->u32Stride[0] = mcu->PitchY << 5;
    element->u32Stride[1] = mcu->PitchC << 5;
    element->nCropX = mcu->nCropX;
    element->nCropY = mcu->nCropY;
    element->nCropW = mcu->nCropW + 1;
    element->nCropH = (mcu->nCropH + 1) & 0x7FFF;
    element->nMiPriv = mcu->nMiPriv;
    element->nStatus = mcu->nStatus;
    element->nPTS = mcu->nPTS;
    element->eFieldType = (mcu->eFieldType & 0x4) ? E_MHAL_FIELDTYPE_BOTTOM : E_MHAL_FIELDTYPE_TOP;
    return 0;
}

s32 convertMCURgbBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, u8 portidx)
{
    u64 u64VifChn;
    u32 nPhyChn;

    if (portidx >= 8)
        nPhyChn = portidx - 8;
    else
        nPhyChn = portidx;

    if (HalVif_PhyChn2ChnID(nPhyChn, (u32 *)&u64VifChn) != 0)
        return -1;

    element->u64PhyAddr[0] = mcu->nPhyBufAddrY_L;
    element->u64PhyAddr[1] = 0;
    element->u32Stride[0] = mcu->PitchY << 4;
    element->u32Stride[1] = 0;
    element->nCropX = mcu->nCropX;
    element->nCropY = mcu->nCropY;
    element->nCropW = mcu->nCropW;
    element->nCropH = mcu->nCropH;
    element->eDataPrec = mcu->nDataPrec;
    element->ePixelFormat = mcu->nPixelFormat;
    element->nMiPriv = mcu->nMiPriv;
    element->nStatus = mcu->nStatus;
    element->nPTS = mcu->nPTS;
    element->eFieldType = E_MHAL_FIELDTYPE_NONE;
    element->u64MetaInfo = mcu->nFrameID + ((u64)portidx << 56);
    element->u32DropFrame = mcu->u8DropFlag;
    return 0;
}

u32 convertFPSMaskToMCU(u32 mask)
{
    u32 res;
    u8 *off = (u8 *)&mask;
    u8 *r_off = (u8 *)&res;

    r_off[0] = off[3];
    r_off[1] = off[2];
    r_off[2] = off[1];
    r_off[3] = off[0];
    return res;
}

void DrvVifFreeRtHdrBuf(struct BufPtr_t *pBuf)
{
}

BufPtr_t *DrvVifGetRtHdrBufHandle(void)
{
    return vif_drv_ctx.pRtHdrHandle;
}

s32 DrvVif_GroupSetConfig_BT1120(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr)
{
    u32 nSNRPADID;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d eIntfMode %d eMultiplexMode %d\n", __FUNCTION__, group, pstGroupAttr->eIntfMode, pstGroupAttr->eMultiplexMode);

    HalVif_ITU_SetPadEnable(group, VIF_ENABLE);
    HalVif_ITU_TDMConfig(group, pstGroupAttr->eMultiplexMode, pstGroupAttr->eClkEdge);
    HalVif_ITU_TDMEnable(group, VIF_ENABLE);
    HalVif_GetSNRPadIDByGroupID(group, &nSNRPADID);
    DrvVif_SetIOPad(nSNRPADID, 4, HalVifGetVifSnrPadMode(11));

    switch (pstGroupAttr->eMultiplexMode)
    {
        case E_MHAL_VIF_MULTIPLEX_MODE_1CH:
            if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
                HalVif_BT656SE1MX(group);
            else if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
                HalVif_BT656DE1MX(group);
            else
                VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d VIF clk edge not support %d\n", __FUNCTION__, group, pstGroupAttr->eClkEdge);
            break;
        case E_MHAL_VIF_MULTIPLEX_MODE_2CH:
            HalVif_FIFOVCEnable(group, 1);
            if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
                HalVif_BT656SE2MX(group);
            else if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
                HalVif_BT656DE2MX(group);
            else
                VIFLOG(VIF_LOG_LV_INFO, "[%s] dev %d VIF clk edge not support %d\n", __FUNCTION__, group, pstGroupAttr->eClkEdge);
            break;
        case E_MHAL_VIF_MULTIPLEX_MODE_4CH:
            HalVif_FIFOVCEnable(group, 1);
            if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
                HalVif_BT656SE4MX(group);
            else if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
                HalVif_BT656DE4MX(group);
            else
                VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d VIF clk edge not support %d\n", __FUNCTION__, group, pstGroupAttr->eClkEdge);
            break;
        default:
            VIFLOG(VIF_LOG_LV_ERR, "[%s] BT656 not support eMultiplexMode %d\n", __FUNCTION__, pstGroupAttr->eMultiplexMode);
            break;
    }

    HalVif_IFStatusReset(group * 4, VIF_DISABLE);
    HalVif_SelectSource(group * 4, VIF_CH_SRC_BT1120);
    HalVif_SensorRgbIn(group * 4, VIF_SENSOR_INPUT_FORMAT_YUV422);
    return 0;
}

s32 DrvVif_GroupSetConfig_BT656(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr)
{
    u32 nSNRPADID;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d eIntfMode %d eMultiplexMode %d\n", __FUNCTION__, group, pstGroupAttr->eIntfMode, pstGroupAttr->eMultiplexMode);

    HalVif_ITU_SetPadEnable(group, VIF_ENABLE);
    HalVif_ITU_TDMConfig(group, pstGroupAttr->eMultiplexMode, pstGroupAttr->eClkEdge);
    HalVif_ITU_TDMEnable(group, VIF_ENABLE);
    HalVif_GetSNRPadIDByGroupID(group, &nSNRPADID);
    DrvVif_SetIOPad(nSNRPADID, 3, HalVifGetVifSnrPadMode(9));

    switch (pstGroupAttr->eMultiplexMode)
    {
        case E_MHAL_VIF_MULTIPLEX_MODE_1CH:
            if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
                HalVif_BT656SE1MX(group);
            else if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
                HalVif_BT656DE1MX(group);
            else
                VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d VIF clk edge not support %d\n", __FUNCTION__, group, pstGroupAttr->eClkEdge);
            break;
        case E_MHAL_VIF_MULTIPLEX_MODE_2CH:
            HalVif_FIFOVCEnable(group, 1);
            if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
                HalVif_BT656SE2MX(group);
            else if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
                HalVif_BT656DE2MX(group);
            else
                VIFLOG(VIF_LOG_LV_INFO, "[%s] dev %d VIF clk edge not support %d\n", __FUNCTION__, group, pstGroupAttr->eClkEdge);
            break;
        case E_MHAL_VIF_MULTIPLEX_MODE_4CH:
            HalVif_FIFOVCEnable(group, 1);
            if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
                HalVif_BT656SE4MX(group);
            else if (pstGroupAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
                HalVif_BT656DE4MX(group);
            else
                VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d VIF clk edge not support %d\n", __FUNCTION__, group, pstGroupAttr->eClkEdge);
            break;
        default:
            VIFLOG(VIF_LOG_LV_ERR, "[%s] BT656 not support eMultiplexMode %d\n", __FUNCTION__, pstGroupAttr->eMultiplexMode);
            break;
    }

    HalVif_IFStatusReset(group * 4, VIF_DISABLE);
    HalVif_SelectSource(group * 4, VIF_CH_SRC_BT656);
    HalVif_BT656InputSelect(group * 4, 0);
    HalVif_SensorBitSwap(group * 4, VIF_DISABLE);
    HalVif_SensorHsyncPolarityBt656(group * 4, VIF_SENSOR_POLARITY_LOW_ACTIVE);
    HalVif_SensorVsyncPolarityBt656(group * 4, VIF_SENSOR_POLARITY_LOW_ACTIVE);
    HalVif_SensorRgbIn(group * 4, VIF_SENSOR_INPUT_FORMAT_YUV422);
    HalVif_SensorHsDly(group * 4, VIF_SENSOR_HS_FALLING_EDGE);
    HalVif_BT656ChannelDetectEnable(group * 4, VIF_ENABLE);
    HalVif_BT656VSDelay(group * 4, VIF_BT656_VSYNC_DELAY_BT656);
    HalVif_BT656HorizontalCropSize(group * 4, 0xFFFF);
    return 0;
}

s32 DrvVif_GroupSetConfig_Parallel(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr)
{
    HalVif_FIFOVCEnable(group, 0);
    return 0;
}

s32 DrvVif_SensorReset(u32 nSNRPadID, u32 ePOL)
{
    u32 nChn;

    if (HalVif_GetChnBySNRPadID(nSNRPadID, &nChn) != 0)
        return -1;
    HalVif_SensorReset(nChn, !ePOL);
    return 0;
}

s32 DrvVif_SensorPdwn(u32 nSNRPadID, u32 ePOL)
{
    u32 nChn;

    if (HalVif_GetChnBySNRPadID(nSNRPadID, &nChn) != 0)
        return -1;
    HalVif_SensorPowerDown(nChn, !ePOL);
    return 0;
}

s32 DrvVif_SetMclk(u32 nSNRPadID, u8 nOnOff, u32 nMclk)
{
    if (!nOnOff)
        nMclk = 0;
    HalVif_SetMCLK(nSNRPadID, !nOnOff, nMclk);
    return 0;
}

s32 DrvVif_QueryMCLK(u32 nSNRPadID, u32 nMclk)
{
    return HalVif_QueryMCLK(nSNRPadID, nMclk);
}

s32 DrvVif_SetMclk_Ext(u32 nVifGroup, MHal_VIF_MclkSource_e nMclk)
{
    if (nMclk < E_MHAL_MCLK_MAX)
    {
        VIFLOG(VIF_LOG_LV_INFO, "un-implement!\n");
    }
    else
    {
        VIFLOG(VIF_LOG_LV_ERR, "[VIF] Invalid MCLK Setting for channel for BT656");
    }
    return 0;
}

s32 DrvVif_FindNextDevID(u32 nVifDev, u32 *outDevID, u8 *outPlaneID)
{
    u32 nVifGroup;

    HalVif_DevID2GroupID(nVifDev, &nVifGroup);
    *outDevID = nVifDev % 4;
    if (*outDevID == 3)
    {
        *outDevID = 0xFF;
        *outPlaneID = 0xFF;
        return -2;
    }
    *outPlaneID = vif_drv_ctx.vif_dev2snrpad_map[nVifGroup].plane_id[*outDevID + 1];
    *outDevID = nVifDev + 1;
    return 0;
}

s32 DrvVif_GroupSetConfig_MIPI(u32 group, MHal_VIF_GroupCfg_t *pstGroupAttr, MHalAllocPhyMem_t *pstAlloc)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] group %d eIntfMode %d eMultiplexMode %d eHDRMode %d\n", __FUNCTION__, group, pstGroupAttr->eIntfMode, pstGroupAttr->eMultiplexMode, pstGroupAttr->eHDRMode);

    HalVif_FIFOVCEnable(group, 1);

    switch (pstGroupAttr->eHDRMode)
    {
        case E_MHAL_HDR_TYPE_OFF:
        case E_MHAL_HDR_TYPE_EMBEDDED:
            break;
        case E_MHAL_HDR_TYPE_VC:
        case E_MHAL_HDR_TYPE_DOL:
        case E_MHAL_HDR_TYPE_LI:
            if (group == 0)
                DrvVif_SetMemAllocator(pstAlloc);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid interface mode for mipi sensor.");
            return -1;
    }
    return 0;
}

static void DrvVif_RegisterGroupFifoFull(u32 group)
{
    if (!vif_drv_ctx.fifofull_isrcb_handle[group])
        vif_drv_ctx.fifofull_isrcb_handle[group] = ISRCB_RegisterCallback(eISRCB_ID_ISP_P0_FIFO_FULL + group, DrvVif_DoVifFifoFullEventCb, (void *)group);
}

static void DrvVif_UnRegisterGroupFifoFull(u32 group)
{
    if (vif_drv_ctx.fifofull_isrcb_handle[group])
        ISRCB_UnRegisterCallback(vif_drv_ctx.fifofull_isrcb_handle[group]);
    vif_drv_ctx.fifofull_isrcb_handle[group] = NULL;
}

s32 DrvVif_GroupEnable(u32 group)
{
    u32 ret = 0;
    MHal_VIF_IntfMode_e eIntfMode = DrvVif_GetIntfMode(group);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] VIFGroup %d, intf %d, chn %d\n", __FUNCTION__, group, eIntfMode);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            HalVif_SensorSWReset(group * 4, VIF_ENABLE);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]Invaild device interface mode\n");
            return -1;
    }
    return ret;
}

inline s32 DrvVif_SetChnImageInfo(u32 nVifChn, u32 width, u32 height)
{
    vif_drv_ctx.stVIFChnInfo[nVifChn].uCrop_W = width;
    vif_drv_ctx.stVIFChnInfo[nVifChn].uCrop_H = height;
    return 0;
}

inline s32 DrvVif_GetChnImageInfo(u32 nVifChn, u32 *width, u32 *height)
{
    *width = vif_drv_ctx.stVIFChnInfo[nVifChn].uCrop_W;
    *height = vif_drv_ctx.stVIFChnInfo[nVifChn].uCrop_H;
    return 0;
}

s32 DrvVif_GroupDisable(u32 group)
{
    u32 ret = 0;
    MHal_VIF_IntfMode_e eIntfMode = DrvVif_GetIntfMode(group);
    MHalHDRType_e eHdrType = DrvVif_GetHdrMode(group);
    u32 i;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] VIFGroup %d, intf %d, chn %d, hdr %d\n", __FUNCTION__, group, eIntfMode, eHdrType);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            HalVif_SensorChannelEnable(group * 4, VIF_DISABLE);
            HalVif_SensorSWReset(group * 4, VIF_DISABLE);
            for (i = group * 4; i <= group * 4 + 3; i++)
                DrvVif_SetChnImageInfo(i, 0, 0);
            vif_drv_ctx.Vif_Min_Height[group] = 2160;
            DrvVif_UnRegisterGroupFifoFull(group);
            CamOsPrintf("[%s] BT656/1120 Unregister FIFO FULL %d callback\n", __FUNCTION__, group);
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
            DrvVif_UnRegisterGroupFifoFull(group);
            CamOsPrintf("[%s] Unregister FIFO FULL %d callback\n", __FUNCTION__, group);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]Invaild device interface mode\n");
            ret = -1;
            break;
    }

    HalVif_FIFOVCEnable(group, 0);
    return ret;
}

s32 DrvVif_DevSetConfig_BT656(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    u32 nVifChn;
    u32 i;
    u32 nInput_W;
    u32 nInput_H;
    u32 nLine_cnt_h;
    u32 nLine_cnt_ch;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] nVifDev %d \n", __FUNCTION__, nVifDev);

    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    DrvVif_SetChnImageInfo(nVifChn, pstDevAttr->stCapRect.u16Width, pstDevAttr->stCapRect.u16Height);
    HalVif_FrameMask(nVifChn, VIF_FRAMERATE_FULL);

    for (i = (nVifChn / 4) * 4; i < (nVifChn / 4) * 4 + 4; i++)
    {
        DrvVif_GetChnImageInfo(i, &nInput_W, &nInput_H);
        if (nInput_H != 0 && nInput_H < vif_drv_ctx.Vif_Min_Height[nVifChn / 4])
            vif_drv_ctx.Vif_Min_Height[nVifChn / 4] = nInput_H;
    }

    nLine_cnt_h = vif_drv_ctx.Vif_Min_Height[nVifChn / 4];
    if (nLine_cnt_h >= 720)
        nLine_cnt_ch = 500;
    else if (nLine_cnt_h >= 480)
        nLine_cnt_ch = 400;
    else
        nLine_cnt_ch = 300;

    for (i = (nVifChn / 4) * 4; i < (nVifChn / 4) * 4 + 4; i++)
    {
        HalVif_SensorFormatGroup(i, VIF_SENSOR_PIXEL_SHIFT_OFF, VIF_SENSOR_BIT_MODE_1, VIF_SENSOR_FORMAT_16BIT);
        HalVif_Vif2IspLineCnt0(i, nLine_cnt_h - (nLine_cnt_h * nLine_cnt_ch) / 1000);
    }

    switch (pstDevAttr->ePixFormat)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            HalVif_ITU_TDM_UVSwap(nVifChn, 0);
            HalVif_ITU_TDM_YCOutSwap(nVifChn, 1);
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            HalVif_ITU_TDM_UVSwap(nVifChn, 0);
            HalVif_ITU_TDM_YCOutSwap(nVifChn, 0);
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            HalVif_ITU_TDM_UVSwap(nVifChn, 1);
            HalVif_ITU_TDM_YCOutSwap(nVifChn, 1);
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            HalVif_ITU_TDM_UVSwap(nVifChn, 1);
            HalVif_ITU_TDM_YCOutSwap(nVifChn, 0);
            break;
        default:
            break;
    }

    HalVif_FrameMask(nVifChn, pstDevAttr->eFrameRate);
    return 0;
}

s32 DrvVif_DevSetConfig_Parallel(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    u32 nVifChn;
    WdmaCropParam_t stCrop;
    VIF_SENSOR_FORMAT_e PixDepth;
    u8 nThisSensor;
    u8 nPlane;
    u32 nVifGroup = 0;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;
    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] nVifDev=%d, W=%d, H=%d\n", __FUNCTION__, nVifDev, pstDevAttr->stCapRect.u16Width, pstDevAttr->stCapRect.u16Height);

    stCrop.uX = pstDevAttr->stCapRect.u16X;
    stCrop.uY = pstDevAttr->stCapRect.u16Y;
    stCrop.uW = pstDevAttr->stCapRect.u16Width;
    stCrop.uH = pstDevAttr->stCapRect.u16Height;

    switch (pstDevAttr->eDataPrec)
    {
        case E_MHAL_DATA_PRECISION_8BPP:
            PixDepth = VIF_SENSOR_FORMAT_8BIT;
            break;
        case E_MHAL_DATA_PRECISION_10BPP:
            PixDepth = VIF_SENSOR_FORMAT_10BIT;
            break;
        case E_MHAL_DATA_PRECISION_12BPP:
            PixDepth = VIF_SENSOR_FORMAT_12BIT;
            break;
        case E_MHAL_DATA_PRECISION_16BPP:
            PixDepth = VIF_SENSOR_FORMAT_16BIT;
            break;
        default:
            VIFLOG(VIF_LOG_LV_ERR, "Sensor data precision error %d\n", pstDevAttr->eDataPrec);
            return -1;
    }

    DrvVif_GetDev2SNRPadID(nVifGroup, nVifDev, &nThisSensor, &nPlane);
    HalVif_ParallelPclkSrc(nThisSensor, nVifChn);
    HalVif_HDRen(nVifChn, VIF_DISABLE);
    HalVif_HDRSelect(nVifChn, VIF_HDR_VC0);
    HalVif_SensorRgbIn(nVifChn, VIF_SENSOR_INPUT_FORMAT_RGB);
    HalVif_FrameMask(nVifChn, VIF_FRAMERATE_FULL);
    HalVif_SensorFormatGroup(nVifChn, VIF_SENSOR_PIXEL_SHIFT_OFF, VIF_SENSOR_BIT_MODE_0, PixDepth);
    HalVif_SensorHsyncPolarity(nVifChn, vif_drv_ctx.tSyncAttr[nVifDev].eHsyncPolarity);
    HalVif_SensorVsyncPolarity(nVifChn, vif_drv_ctx.tSyncAttr[nVifDev].eVsyncPolarity);
    HalVif_Crop(nVifChn, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
    HalVif_CropEnable(nVifChn, VIF_ENABLE);
    HalVif_SelectSource(nVifChn, VIF_CH_SRC_PARALLEL_SENSOR_0);
    HalVif_Vif2IspLineCnt0(nVifChn, pstDevAttr->stCapRect.u16Height - (pstDevAttr->stCapRect.u16Height * 100) / 1000);
    return 0;
}

s32 DrvVif_DevSetConfig_MIPI(u32 nVifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    WdmaCropParam_t stCrop;
    VIF_SENSOR_FORMAT_e PixDepth;
    MHalHDRType_e eHdrType;
    VIF_SENSOR_INPUT_FORMAT_e ImputFormat;
    VIF_SENSOR_PIXEL_BIT_SHIFT_e ePixelBitShift;
    u8 nThisSensor;
    u8 nPlane;
    u32 nVifChn;
    u32 nVifGroup = 0;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;
    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    eHdrType = DrvVif_GetHdrMode(nVifGroup);
    DrvVif_GetDev2SNRPadID(nVifGroup, nVifDev, &nThisSensor, &nPlane);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] nDevID %d, chn %d hdr_mode:%d,nPlane:%x\n", __FUNCTION__, nVifDev, nVifChn, eHdrType, nPlane);
    VIFLOG(VIF_LOG_LV_INFO, "[%s] phy chn=%d, W=%d, H=%d\n", __FUNCTION__, nVifChn, pstDevAttr->stCapRect.u16Width, pstDevAttr->stCapRect.u16Height);

    stCrop.uX = pstDevAttr->stCapRect.u16X;
    stCrop.uY = pstDevAttr->stCapRect.u16Y;
    stCrop.uW = pstDevAttr->stCapRect.u16Width;
    stCrop.uH = pstDevAttr->stCapRect.u16Height;
    DrvVif_SetChnImageInfo(nVifChn, stCrop.uW, stCrop.uH);

    HalVif_SetPclkSource(nVifChn, nThisSensor, 0, 0);

    switch (pstDevAttr->eDataPrec)
    {
        case E_MHAL_DATA_PRECISION_8BPP:
            PixDepth = VIF_SENSOR_FORMAT_8BIT;
            ePixelBitShift = VIF_SENSOR_PIXEL_SHIFT_OFF;
            break;
        case E_MHAL_DATA_PRECISION_10BPP:
            PixDepth = VIF_SENSOR_FORMAT_10BIT;
            ePixelBitShift = VIF_SENSOR_PIXEL_SHIFT_OFF;
            break;
        case E_MHAL_DATA_PRECISION_12BPP:
            PixDepth = VIF_SENSOR_FORMAT_12BIT;
            ePixelBitShift = VIF_SENSOR_PIXEL_SHIFT_OFF;
            break;
        case E_MHAL_DATA_PRECISION_14BPP:
            PixDepth = VIF_SENSOR_FORMAT_16BIT;
            ePixelBitShift = VIF_SENSOR_PIXEL_SHIFT_2BIT;
            break;
        case E_MHAL_DATA_PRECISION_16BPP:
            PixDepth = VIF_SENSOR_FORMAT_16BIT;
            ePixelBitShift = VIF_SENSOR_PIXEL_SHIFT_OFF;
            break;
        default:
            VIFLOG(VIF_LOG_LV_ERR, "Sensor data precision error %d\n", pstDevAttr->eDataPrec);
            return -1;
    }

    switch (pstDevAttr->ePixFormat)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            ImputFormat = VIF_SENSOR_INPUT_FORMAT_YUV422;
            break;
        default:
            ImputFormat = VIF_SENSOR_INPUT_FORMAT_RGB;
            break;
    }

    HalVif_FrameMask(nVifChn, VIF_FRAMERATE_FULL);
    HalVif_SensorFormatGroup(nVifChn, ePixelBitShift, VIF_SENSOR_BIT_MODE_0, PixDepth);
    HalVif_SensorRgbIn(nVifChn, ImputFormat);
    HalVif_Crop(nVifChn, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
    HalVif_CropEnable(nVifChn, VIF_ENABLE);
    HalVif_SelectSource(nVifChn, VIF_CH_SRC_MIPI_0);
    HalVif_Vif2IspLineCnt0(nVifChn, pstDevAttr->stCapRect.u16Height - (pstDevAttr->stCapRect.u16Height * 300) / 1000);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL)
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;

        if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s] No next hdr device\n", __FUNCTION__);
            return -1;
        }
        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;

        HalVif_FrameMask(nVifChnHdr, VIF_FRAMERATE_FULL);
        HalVif_SensorFormatGroup(nVifChnHdr, ePixelBitShift, VIF_SENSOR_BIT_MODE_0, PixDepth);
        HalVif_SensorRgbIn(nVifChnHdr, PixDepth);
        HalVif_Crop(nVifChnHdr, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
        HalVif_CropEnable(nVifChnHdr, VIF_ENABLE);
        HalVif_HDRen(nVifChnHdr, VIF_ENABLE);
        HalVif_HDRSelect(nVifChnHdr, nPlane);
        HalVif_Vif2IspLineCnt0(nVifChnHdr, pstDevAttr->stCapRect.u16Height - (pstDevAttr->stCapRect.u16Height * 300) / 1000);
    }
    else if (eHdrType == E_MHAL_HDR_TYPE_LI)
    {
        u32 nVifDevHdr;
        u32 nVifChnHdr;

        if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s] No next hdr device\n", __FUNCTION__);
            return -1;
        }
        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;

        HalVif_SensorRgbIn(nVifChnHdr, PixDepth);
        HalVif_SensorFormatGroup(nVifChnHdr, ePixelBitShift, VIF_SENSOR_BIT_MODE_0, PixDepth);
        stCrop.uH = stCrop.uH * 2;
        HalVif_Crop(nVifChn, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
        HalVif_Crop(nVifChnHdr, stCrop.uX, stCrop.uY, stCrop.uW, stCrop.uH);
        HalVif_CropEnable(nVifChnHdr, VIF_ENABLE);
        HalVif_SelectSource(nVifChnHdr, nThisSensor);
        HalVif_SetPclkSource(nVifChnHdr, nThisSensor, 0, 0);
        HalVif_Vif2IspLineCnt0(nVifChnHdr, pstDevAttr->stCapRect.u16Height - (pstDevAttr->stCapRect.u16Height * 300) / 1000);
        HalVif_HDRen(nVifChn, VIF_DISABLE);
        HalVif_HDRSelect(nVifChn, VIF_HDR_VC0);
        HalVif_HDRen(nVifChnHdr, VIF_DISABLE);
        HalVif_HDRSelect(nVifChnHdr, VIF_HDR_VC0);
        HalVif_LiCh(nVifChn, VIF_DISABLE);
        HalVif_LiModeEn(nVifChn, VIF_ENABLE);
        HalVif_LiSt(nVifChn, stCrop.uY);
        HalVif_LiEnd(nVifChn, stCrop.uY + stCrop.uH);
        HalVif_LiCh(nVifChnHdr, VIF_ENABLE);
        HalVif_LiModeEn(nVifChnHdr, VIF_ENABLE);
        HalVif_LiSt(nVifChnHdr, stCrop.uY);
        HalVif_LiEnd(nVifChnHdr, stCrop.uY + stCrop.uH);
    }
    return 0;
}

s32 DrvVif_DevEnable(u32 nVifDev)
{
    s32 ret = 0;
    MHal_VIF_IntfMode_e eIntfMode;
    MHalHDRType_e eHdrType;
    u32 nVifChn;
    u32 nVifGroup;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;
    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    eIntfMode = DrvVif_GetIntfMode(nVifGroup);
    eHdrType = DrvVif_GetHdrMode(nVifGroup);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] nDevID %d, intf %d, chn %d, hdr %d\n", __FUNCTION__, nVifDev, eIntfMode, nVifChn, eHdrType);

    DrvVif_SetPhyChnStatus(nVifChn, 1);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
            HalVif_SensorSWReset(nVifChn, VIF_ENABLE);
            if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || eHdrType == E_MHAL_HDR_TYPE_LI)
            {
                u32 nVifDevHdr;
                u32 nVifChnHdr;
                u8 nPlane;

                if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
                {
                    VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]  dose not find next dev\n");
                    return -1;
                }
                if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
                    return -1;
                HalVif_SensorSWReset(nVifChnHdr, VIF_ENABLE);
                DrvVif_SetPhyChnStatus(nVifChnHdr, 1);
            }
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]Invaild device interface mode\n");
            return -1;
    }
    return ret;
}

s32 DrvVif_DevDisable(MHal_VIF_CHN nVifDev)
{
    s32 ret = 0;
    MHal_VIF_IntfMode_e eIntfMode;
    MHal_VIF_WorkMode_e eWorkMode;
    MHalHDRType_e eHdrType;
    u32 nVifChn;
    u32 nVifGroup;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;
    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    eIntfMode = DrvVif_GetIntfMode(nVifGroup);
    eWorkMode = DrvVif_GetWorkMode(nVifDev);
    eHdrType = DrvVif_GetHdrMode(nVifGroup);

    DrvVif_SetPhyChnStatus(nVifChn, 0);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
            if (eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE && (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL))
            {
                u32 nVifDevHdr;
                u32 nVifChnHdr;
                u8 nPlane;

                if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
                    return -1;
                if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
                    return -1;
                DrvVif_SetPhyChnStatus(nVifChnHdr, 0);
            }

            HalVif_SensorChannelEnable(nVifChn, VIF_DISABLE);
            HalVif_SensorSWReset(nVifChn, VIF_DISABLE);

            if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || (eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
            {
                u32 nVifDevHdr;
                u32 nVifChnHdr;
                u8 nPlane;

                if (DrvVif_FindNextDevID(nVifDev, &nVifDevHdr, &nPlane) != 0)
                    return -1;
                if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
                    return -1;
                DrvVif_SetPhyChnStatus(nVifChnHdr, 0);
                HalVif_SensorChannelEnable(nVifChnHdr, VIF_DISABLE);
                HalVif_SensorSWReset(nVifChnHdr, VIF_DISABLE);
            }
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]Invaild device interface mode\n");
            return -1;
    }
    return ret;
}

s32 DrvVif_PortStatQuery(u32 nVifPipe, u32 nVifPort, MHal_VIF_PortStat_t *pstStat)
{
    u32 i;
    u32 nVifChn;
    u32 nVifDev;
    u32 nVifGroup;
    MHal_VIF_MultiplexMode_e eMultiplexMode;
    MHal_VIF_IntfMode_e eIntfMode;
    u32 mcu_chn;
    WdmaInfo_t WdmaInfo;
    VifInfo_t VifInfo;

    DrvVif_GetPhyChnByPipe(nVifPipe, &nVifChn);
    if (HalVif_ChnID2DevID(nVifChn, &nVifDev) != 0)
        return -1;
    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;

    mcu_chn = nVifPipe + (nVifPort ? 8 : 0);
    eMultiplexMode = DrvVif_GetMultiplexMode(nVifGroup);
    eIntfMode = DrvVif_GetIntfMode(nVifGroup);

    pstStat->nReadIdx = SHM_Ring[mcu_chn].nReadIdx;
    pstStat->nWriteIdx = SHM_Ring[mcu_chn].nWriteIdx;
    pstStat->nDequeueIdx = SHM_Ring[mcu_chn].pre_nReadIdx;
    pstStat->nDropFrameCnt = SHM_Ring[mcu_chn].nDropFrameCnt;
    pstStat->nFrameDoneCnt = SHM_Ring[mcu_chn].nFrameDoneCnt;
    pstStat->nFrameStartCnt = SHM_Ring[mcu_chn].nFrameStartCnt;
    pstStat->u32VbFail = 0;

    DrvVifIsp_GetDmaInfo(DrvVifIsp_GetHandle(), nVifPipe, &WdmaInfo);
    pstStat->nOutputWidth = WdmaInfo.uWidth;
    pstStat->nOutputHeight = WdmaInfo.uHeight;
    DrvVifIsp_GetSubDmaInfo(DrvVifIsp_GetHandle(), nVifPipe, &WdmaInfo);
    pstStat->nSubOutputWidth = WdmaInfo.uWidth;
    pstStat->nSubOutputHeight = WdmaInfo.uHeight;

    HalVif_GetVifInfo(nVifChn, &VifInfo);

    switch (eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            switch (eMultiplexMode)
            {
                case E_MHAL_VIF_MULTIPLEX_MODE_1CH:
                    pstStat->nReceiveWidth = VifInfo.uReceiveWidth;
                    break;
                case E_MHAL_VIF_MULTIPLEX_MODE_2CH:
                    pstStat->nReceiveWidth = VifInfo.uReceiveWidth / 2;
                    break;
                case E_MHAL_VIF_MULTIPLEX_MODE_4CH:
                    pstStat->nReceiveWidth = VifInfo.uReceiveWidth / 4;
                    break;
                default:
                    break;
            }
            break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        case E_MHAL_VIF_MODE_MIPI:
            pstStat->nReceiveWidth = VifInfo.uReceiveWidth;
            break;
        default:
            break;
    }
    pstStat->nReceiveHeight = VifInfo.uReceiveHeight;

    for (i = 0; i < 8; i++)
        pstStat->eStatus[i] = SHM_Ring[mcu_chn].data[i].nStatus;

    return 0;
}

s32 DrvVif_PipeSetConfig(u32 nVifDev, u32 nVifPipe, MHal_VIF_PipeCfg_t *pstPipe)
{
    u32 nVifChn;
    u32 nHDN_YcSwap;
    u32 nVifGroup;

    if (!HalVif_CheckOTPPipeCapability(nVifPipe))
    {
        VIFLOG(VIF_LOG_LV_ERR, "VifPipe over range.\n");
        return -1;
    }
    if (nVifDev >= 16)
    {
        VIFLOG(VIF_LOG_LV_ERR, "VifDev over range. (max %d)\n", 16);
        return -1;
    }
    if (nVifPipe >= 8)
    {
        VIFLOG(VIF_LOG_LV_ERR, "VifPipe over range. (max %d)\n", 8);
        return -1;
    }
    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;
    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] VifDev=%d, VifChn=%d, VifPipe=%d, enable=%d, HDN_EN=%d\n", __FUNCTION__, nVifDev, nVifChn, nVifPipe, pstPipe->u32PipeEnable, pstPipe->u32H_DNSample_EN);

    if (pstPipe->u32PipeEnable == 1)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] VifDev=%d, VifChn=%d, VifPipe=%d, enable=%d, HDN_EN=%d\n", __FUNCTION__, nVifDev, nVifChn, nVifPipe, pstPipe->u32PipeEnable, pstPipe->u32H_DNSample_EN);
        DrvVif_SetPhyChn2Pipe(nVifChn, nVifPipe);
        HalVif_VCMux2PipeSelectMask(nVifChn, nVifPipe, pstPipe->u32PipeEnable);
        if (HalVif_ITU_TDM_GetYCOutSwap(nVifChn) && pstPipe->u32H_DNSample_EN)
            nHDN_YcSwap = 1;
        else
            nHDN_YcSwap = 0;
        if (HalVifIspscl_Yuv2B_H_DN(nVifPipe, pstPipe->u32H_DNSample_EN, nHDN_YcSwap))
            return -1;
    }
    else if (pstPipe->u32PipeEnable == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] VifDev=%d, VifChn=%d, VifPipe=%d, enable=%d\n", __FUNCTION__, nVifDev, nVifChn, nVifPipe, pstPipe->u32PipeEnable);
        DrvVif_SetPhyChn2Pipe(0xFF, nVifPipe);
        HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_3, nVifPipe, pstPipe->u32PipeEnable);
        if (HalVifIspscl_Yuv2B_H_DN(nVifPipe, 0, 0))
            return -1;
    }
    return 0;
}

inline s32 DrvVif_GetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe)
{
    u32 ulloop;

    if (u32PhyChn >= 16)
    {
        VIFLOG(VIF_LOG_LV_ERR, "PhyChn over range. (max %d)\n", 16);
        return -1;
    }

    for (ulloop = 0; ulloop < 8; ulloop++)
    {
        if (vif_drv_ctx.Pipe2VCMux[ulloop] == u32PhyChn)
        {
            *u32VifPipe = ulloop;
            return 0;
        }
    }

    VIFLOG(VIF_LOG_LV_INFO, "NOT Set PhyChn to Pipe.\n");
    *u32VifPipe = 0xFF;
    return -1;
}

inline s32 DrvVif_SetPhyChn2Pipe(u32 u32PhyChn, u32 u32VifPipe)
{
    vif_drv_ctx.Pipe2VCMux[u32VifPipe] = u32PhyChn;
    return 0;
}

inline s32 DrvVif_GetPhyChnByPipe(u32 u32VifPipe, u32 *u32PhyChn)
{
    *u32PhyChn = vif_drv_ctx.Pipe2VCMux[u32VifPipe];
    return 0;
}

s32 DrvVif_GetVifChnByPipe(MHal_VIF_PIPE u32VifPipe, MHal_VIF_CHN *u32VifChn)
{
    u32 u32PhyChn;

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32PhyChn);
    HalVif_PhyChn2ChnID(u32PhyChn, u32VifChn);
    return 0;
}

inline s32 DrvVif_SetPhyChnStatus(MHal_VIF_PHY u32PhyChn, u32 Enbale)
{
    vif_drv_ctx.VifChnStatus[u32PhyChn] = Enbale;
    return 0;
}

s32 DrvVif_GetPhyChnStatus(MHal_VIF_PHY u32PhyChn)
{
    return vif_drv_ctx.VifChnStatus[u32PhyChn];
}

inline s32 DrvVif_SetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort, u32 Enbale)
{
    vif_drv_ctx.Pipe2PortStatus[u32VifPipe][u32VifPort] = Enbale;
    return 0;
}

inline s32 DrvVif_GetPipe2PortStatus(MHal_VIF_PIPE u32VifPipe, MHal_VIF_PORT u32VifPort)
{
    return vif_drv_ctx.Pipe2PortStatus[u32VifPipe][u32VifPort];
}

s32 DrvVif_SetSkipStartFrame(u32 nVifDev, u32 enable)
{
    vif_drv_ctx.Vif_SkipStartFrame[nVifDev] = enable;
    return 0;
}

s32 DrvVif_GetSkipStartFrame(u32 nVifDev)
{
    return vif_drv_ctx.Vif_SkipStartFrame[nVifDev];
}

inline s32 DrvVif_SetStreamMask(u32 nVifDev, u32 mask)
{
    vif_drv_ctx.Vif_StreamMask[nVifDev] = mask;
    return 0;
}

s32 DrvVif_GetStreamMask(u32 nVifDev)
{
    return vif_drv_ctx.Vif_StreamMask[nVifDev];
}

s32 DrvVif_PortDisable_BT656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    u32 u32VifChn;
    u32 u32VifDev;
    u32 u32Pipe;
    VIF_ISPSCL_CONFIG_t tVIF_IspSclDrvCfg;

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32VifChn);
    if (u32VifChn == 0xFF)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    u32Pipe = u32VifPipe + u32VifPort * 8;
    DrvVif_SetPipe2PortStatus(u32VifPipe, u32VifPort, pstPort->u32Port_EN);

    tVIF_IspSclDrvCfg.nInWidth = 0;
    tVIF_IspSclDrvCfg.nInHeight = 0;
    tVIF_IspSclDrvCfg.tInCropWin.x_start = 0;
    tVIF_IspSclDrvCfg.tInCropWin.y_start = 0;
    tVIF_IspSclDrvCfg.tInCropWin.width = 0;
    tVIF_IspSclDrvCfg.tInCropWin.height = 0;
    tVIF_IspSclDrvCfg.nOutWidth = 0;
    tVIF_IspSclDrvCfg.nOutHeight = 0;
    tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
    tVIF_IspSclDrvCfg.bYC_Swap = 0;
    tVIF_IspSclDrvCfg.bUV_Swap = 0;
    HalVifIspscl_YUV2B_Config(u32Pipe, &tVIF_IspSclDrvCfg);
    HalVifIspscl_YUV2B_Enable(u32Pipe, 0);

    DrvVif_SetPortWorkMode(u32VifPipe, u32VifPort, E_MHAL_VIF_WORK_MODE_MAX);
    DrvVifIsp_WDMAAutoDisable(DrvVifIsp_GetHandle(), u32Pipe);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32Pipe, 0);
        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32Pipe, 0);
        DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), u32Pipe);
        DrvVifIsp_WDMASetFrameIndexMode(DrvVifIsp_GetHandle(), u32Pipe, WDMA_STRIDE_0);
        ISRCB_UnRegisterCallback(vif_drv_ctx.isrcb_handle[u32Pipe]);
        if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) == 0 && u32VifDev % 4 == 0)
            DrvVif_UnRegisterGroupFifoFull(u32VifDev / 4);
    }
    else if ((pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_UYVY
              || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
             && u32VifPipe == 2)
    {
        HalVifIspscl_YUV_RealTimePipe_Settle(0, 0, 0);
    }

    if ((u32VifPort == 0 && DrvVif_GetPipe2PortStatus(u32VifPipe, 1) == 0)
        || (u32VifPort == 1 && DrvVif_GetPipe2PortStatus(u32VifPipe, 0) == 0))
    {
        HalVif_ITU_TDM_IrqMask(u32VifChn, 0x3);
        HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);
    }
    return 0;
}

s32 DrvVif_PortSetConfig_BT656(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    u32 u32ISRCB_ID;
    u32 u32ImaW;
    u32 u32ImaH;
    u32 u32CropW;
    u32 u32CropH;
    u32 u32VifOutW;
    u32 u32VifOutH;
    u32 u32VifChn;
    u32 u32VifDev;
    HalVifInfo_t pHalInfo;
    VIF_ISPSCL_CONFIG_t tVIF_IspSclDrvCfg;

    if (!HalVif_CheckOTPPortCapability(u32VifPort))
    {
        VIFLOG(VIF_LOG_LV_ERR, "[VIF] Over Spec and unspport vif port1\n");
        return -1;
    }

    if (pstPort->u32Port_EN == 0)
    {
        DrvVif_PortDisable_BT656(u32VifPipe, u32VifPort, pstPort);
        return 0;
    }

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32VifChn);
    if (u32VifChn == 0xFF)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) != 0)
        return -1;

    if (DrvVif_SetPortWorkMode(u32VifPipe, u32VifPort, pstPort->eWorkMode) == -1)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] pipe %d port %d, unsupport workmode \n", __FUNCTION__, u32VifPipe, u32VifPort, pstPort->eWorkMode);
        return -1;
    }

    HalVif_GetInfo(u32VifChn, &pHalInfo);
    DrvVif_GetChnImageInfo(u32VifChn, &u32ImaW, &u32ImaH);
    u32CropW = u32ImaW;
    u32CropH = u32ImaH;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Chn%d, Pipe%d, Port%d, W%d, H%d\n", __FUNCTION__, u32VifChn, u32VifPipe, u32VifPort, u32CropW, u32CropH);

    resetSHMRingByChnID(u32VifPipe + u32VifPort * 8);

    if (u32VifPort == 0)
    {
        if (pHalInfo.nInputFmt == VIF_SENSOR_INPUT_FORMAT_YUV422)
        {
            if (pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_UYVY
                || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] YUV IN YUV OUT (%d)\n", __FUNCTION__, pHalInfo.nInputFmt);

                if (HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe))
                {
                    u32CropW = u32CropW / 2;
                    VIFLOG(VIF_LOG_LV_INFO, "H_DN ENABLE (W %d)\n", u32CropW);
                }

                tVIF_IspSclDrvCfg.nInWidth = u32CropW;
                tVIF_IspSclDrvCfg.nInHeight = u32CropH;
                tVIF_IspSclDrvCfg.tInCropWin.x_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.y_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.width = 0;
                tVIF_IspSclDrvCfg.tInCropWin.height = 0;
                tVIF_IspSclDrvCfg.nOutWidth = 0;
                tVIF_IspSclDrvCfg.nOutHeight = 0;
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                tVIF_IspSclDrvCfg.bYC_Swap = 0;
                tVIF_IspSclDrvCfg.bUV_Swap = 0;

                if (HalVifIspscl_YUV2B_Config(u32VifPipe, &tVIF_IspSclDrvCfg))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Config Fail\n", __FUNCTION__);
                    return -1;
                }
                if (HalVifIspscl_YUV2B_Enable(u32VifPipe, 0))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Disable Fail\n", __FUNCTION__);
                    return -1;
                }

                if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
                {
                    if (pstPort->u32DmaFbcEnable)
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 1);
                        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
                    }
                    else
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 0);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_16, 0);
                        if (pstPort->u32FieldCombine_En)
                            DrvVifIsp_WDMASetFrameIndexMode(DrvVifIsp_GetHandle(), u32VifPipe, WDMA_EX_FIELD_INFO);
                    }
                    DrvVif_setChnFPSBitMask(u32VifChn, 0, pstPort->eFrameRate, NULL);
                }
                else
                {
                    DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), u32VifPipe);
                    if (u32VifPipe == 2)
                        HalVifIspscl_YUV_RealTimePipe_Settle(u32CropW, u32CropH, 1);
                }
            }
            else if (pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_RG || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_GR
                     || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_BG || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_GB)
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] YUV IN Bayer OUT (%d)\n", __FUNCTION__, pstPort->eOutPixFormat);

                switch (pstPort->eOutPixFormat)
                {
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                        break;
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GR;
                        break;
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_BG;
                        break;
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GB;
                        break;
                    default:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                        VIFLOG(VIF_LOG_LV_INFO, "Set Sensor BayerID default %d\n", tVIF_IspSclDrvCfg.eBayerId);
                        break;
                }

                if (HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe))
                {
                    u32CropW = u32CropW / 2;
                    VIFLOG(VIF_LOG_LV_INFO, "H_DN ENABLE (W %d)\n", u32CropW);
                }

                tVIF_IspSclDrvCfg.nInWidth = u32CropW;
                tVIF_IspSclDrvCfg.nInHeight = u32CropH;
                tVIF_IspSclDrvCfg.tInCropWin.x_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.y_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.width = 0;
                tVIF_IspSclDrvCfg.tInCropWin.height = 0;
                tVIF_IspSclDrvCfg.nOutWidth = 0;
                tVIF_IspSclDrvCfg.nOutHeight = 0;
                tVIF_IspSclDrvCfg.bYC_Swap = (HalVif_ITU_TDM_GetYCOutSwap(u32VifChn) && !HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe)) ? 1 : 0;
                tVIF_IspSclDrvCfg.bUV_Swap = 0;

                if (HalVifIspscl_YUV2B_Config(u32VifPipe, &tVIF_IspSclDrvCfg))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Config Fail\n", __FUNCTION__);
                    return -1;
                }
                if (HalVifIspscl_YUV2B_Enable(u32VifPipe, 1))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Enable Fail\n", __FUNCTION__);
                    return -1;
                }

                if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
                {
                    if (pstPort->u32DmaFbcEnable)
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 1);
                        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
                    }
                    else
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 0);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_12, 0);
                        if (pstPort->u32FieldCombine_En)
                            VIFLOG(VIF_LOG_LV_ERR, "[%s] Unsupport Field combine mode\n", __FUNCTION__);
                    }
                    DrvVif_setChnFPSBitMask(u32VifChn, 0, pstPort->eFrameRate, NULL);
                    HalVifIspscl_YUV2B_SetRunningMode(u32VifPipe, eVIF_IspSclFrameMode);
                }
                else
                {
                    HalVifIspscl_YUV2B_SetRunningMode(u32VifPipe, eVIF_IspSclRealtimeMode);
                }
            }
        }
        else if (pHalInfo.nInputFmt == VIF_SENSOR_INPUT_FORMAT_RGB)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] BT656 Unsupport RGB sensor format in\n", __FUNCTION__);
        }

        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            HalVif_GetPipePort2ISRCBID(u32VifPipe, 0, &u32ISRCB_ID);
            vif_drv_ctx.frame_end_data[u32VifPipe] = u32VifPipe;
            vif_drv_ctx.isrcb_handle[u32VifPipe] = ISRCB_RegisterCallback(u32ISRCB_ID, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[u32VifPipe]);
            VIFLOG(VIF_LOG_LV_INFO, "[DBG] Port %d Register ISRCB_ID %d\n", 0, u32ISRCB_ID);
            if (!vif_drv_ctx.isrcb_handle[u32VifPipe])
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] ISRCB no callback available!\n", __FUNCTION__);
                return -1;
            }
            if (u32VifDev % 4 == 0)
                DrvVif_RegisterGroupFifoFull(u32VifDev / 4);
            DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), u32VifPipe);
        }

        if (DrvVif_GetPipe2PortStatus(u32VifPipe, 1) == 0)
        {
            HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);
            HalVif_ITU_TDM_IrqUnMask(u32VifChn, 0x3);
            HalVif_SensorChannelEnable(u32VifChn, VIF_ENABLE);
        }
    }
    else if (u32VifPort == 1)
    {
        if (pHalInfo.nInputFmt == VIF_SENSOR_INPUT_FORMAT_RGB)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] Port 1 only support YUV422 Input\n", __FUNCTION__);
            return -1;
        }
        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] Port 1 only support Frame mode\n", __FUNCTION__);
            return -1;
        }

        VIFLOG(VIF_LOG_LV_INFO, "[%s] Port 1 YUV IN Bayer OUT (%d)\n", __FUNCTION__, pstPort->eOutPixFormat);

        switch (pstPort->eOutPixFormat)
        {
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                break;
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GR;
                break;
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_BG;
                break;
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GB;
                break;
            default:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GB;
                VIFLOG(VIF_LOG_LV_INFO, "Sensor BayerID default %d\n", tVIF_IspSclDrvCfg.eBayerId);
                break;
        }

        if (HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe))
        {
            u32CropW = u32CropW / 2;
            VIFLOG(VIF_LOG_LV_INFO, "H_DN ENABLE (W %d)\n", u32CropW);
        }

        u32VifOutW = pstPort->u32OutputWidth;
        u32VifOutH = pstPort->u32OutputHeight;
        tVIF_IspSclDrvCfg.nInWidth = u32CropW;
        tVIF_IspSclDrvCfg.nInHeight = u32CropH;
        tVIF_IspSclDrvCfg.tInCropWin.x_start = pstPort->stInputCropWind.u16X;
        tVIF_IspSclDrvCfg.tInCropWin.y_start = pstPort->stInputCropWind.u16Y;
        tVIF_IspSclDrvCfg.tInCropWin.width = pstPort->stInputCropWind.u16Width;
        tVIF_IspSclDrvCfg.tInCropWin.height = pstPort->stInputCropWind.u16Height;
        tVIF_IspSclDrvCfg.nOutWidth = u32VifOutW;
        tVIF_IspSclDrvCfg.nOutHeight = u32VifOutH;
        tVIF_IspSclDrvCfg.bYC_Swap = (HalVif_ITU_TDM_GetYCOutSwap(u32VifChn) && !HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe)) ? 1 : 0;
        tVIF_IspSclDrvCfg.bUV_Swap = 0;

        if (HalVifIspscl_YUV2B_Config(u32VifPipe + 8, &tVIF_IspSclDrvCfg))
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Config Fail\n", __FUNCTION__);
            return -1;
        }
        if (HalVifIspscl_YUV2B_Enable(u32VifPipe + 8, 1))
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Enable Fail\n", __FUNCTION__);
            return -1;
        }

        if (pstPort->u32DmaFbcEnable)
        {
            DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
            DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe + 8, 1);
            DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe + 8, u32VifOutW);
            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe + 8, u32VifOutW, u32VifOutH, ISP_DATAPRECISION_FBC_12, 0);
        }
        else
        {
            DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
            DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe + 8, 0);
            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe + 8, u32VifOutW, u32VifOutH, ISP_DATAPRECISION_12, 0);
        }
        DrvVif_setChnFPSBitMask(u32VifChn, 1, pstPort->eFrameRate, NULL);

        HalVif_GetPipePort2ISRCBID(u32VifPipe, 1, &u32ISRCB_ID);
        vif_drv_ctx.frame_end_data[u32VifPipe + 8] = u32VifPipe + 8;
        vif_drv_ctx.isrcb_handle[u32VifPipe + 8] = ISRCB_RegisterCallback(u32ISRCB_ID, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[u32VifPipe + 8]);
        VIFLOG(VIF_LOG_LV_INFO, "[DBG] Port %d Register ISRCB_ID %d\n", 1, u32ISRCB_ID);
        if (!vif_drv_ctx.isrcb_handle[u32VifPipe + 8])
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] ISRCB no callback available!\n", __FUNCTION__);
            return -1;
        }
        DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), u32VifPipe + 8);

        if (DrvVif_GetPipe2PortStatus(u32VifPipe, 0) == 0)
        {
            HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);
            HalVif_ITU_TDM_IrqUnMask(u32VifChn, 0x3);
            HalVif_SensorChannelEnable(u32VifChn, VIF_ENABLE);
        }
    }
    return 0;
}

s32 DrvVif_PortDisable_Parallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    u32 u32VifChn;
    u32 u32VifDev;
    u32 channel;

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32VifChn);
    if (u32VifChn == 0xFF)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    channel = u32VifPipe + u32VifPort * 8;
    DrvVif_SetPipe2PortStatus(u32VifPipe, u32VifPort, 0);
    DrvVif_SetPortWorkMode(u32VifPipe, u32VifPort, E_MHAL_VIF_WORK_MODE_MAX);
    DrvVifIsp_WDMAAutoDisable(DrvVifIsp_GetHandle(), channel);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), channel, 0);
        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), channel, 0);
        DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), u32VifPipe);
        ISRCB_UnRegisterCallback(vif_drv_ctx.isrcb_handle[u32VifPipe]);
        if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) == 0 && u32VifDev % 4 == 0)
            DrvVif_UnRegisterGroupFifoFull(u32VifDev / 4);
    }

    HalVif_ITU_TDM_IrqMask(u32VifChn, 0x3);
    HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);
    return 0;
}

s32 DrvVif_PortSetConfig_Parallel(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    u8 u8PixelFmt;
    u32 u32ISRCB_ID;
    u32 u32CropW;
    u32 u32CropH;
    u32 u32VifChn;
    u32 u32VifDev;
    HalVifInfo_t pHalInfo;

    if (!HalVif_CheckOTPPortCapability(u32VifPort))
    {
        VIFLOG(VIF_LOG_LV_ERR, "[VIF] Over Spec and unspport vif port1\n");
        return -1;
    }

    if (u32VifPort == 1)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Parallel sensor Unsupport VifPort%d\n", __FUNCTION__, 1);
        return -1;
    }

    if (pstPort->u32Port_EN == 0)
    {
        DrvVif_PortDisable_Parallel(u32VifPipe, u32VifPort, pstPort);
        return 0;
    }

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32VifChn);
    if (u32VifChn == 0xFF)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) != 0)
        return -1;

    DrvVif_SetPortWorkMode(u32VifPipe, u32VifPort, pstPort->eWorkMode);
    HalVif_GetInfo(u32VifChn, &pHalInfo);
    u8PixelFmt = pHalInfo.nPixelFmt;
    u32CropW = pHalInfo.nCropW;
    u32CropH = pHalInfo.nCropH;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Chn%d, Pipe%d, Portd%, PixelFmt%d, W%d, H%d\n", __FUNCTION__, u32VifChn, u32VifPipe, u32VifPort, u8PixelFmt, u32CropW, u32CropH);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        resetSHMRingByChnID(u32VifPipe);

        if (pstPort->u32DmaFbcEnable)
        {
            DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
            DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 1);
            DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW);
            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
        }
        else
        {
            DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
            DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 0);
            switch (u8PixelFmt)
            {
                case VIF_SENSOR_FORMAT_8BIT:
                    DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_8, 0);
                    break;
                case VIF_SENSOR_FORMAT_10BIT:
                    DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_10, 0);
                    break;
                case VIF_SENSOR_FORMAT_16BIT:
                    DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_16, 0);
                    break;
                case VIF_SENSOR_FORMAT_12BIT:
                    DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_12, 0);
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "Sensor data precision error %d\n", u8PixelFmt);
                    break;
            }
        }

        HalVif_GetPipePort2ISRCBID(u32VifPipe, 0, &u32ISRCB_ID);
        vif_drv_ctx.frame_end_data[u32VifPipe] = u32VifPipe;
        vif_drv_ctx.isrcb_handle[u32VifPipe] = ISRCB_RegisterCallback(u32ISRCB_ID, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[u32VifPipe]);
        VIFLOG(VIF_LOG_LV_INFO, "[DBG] Port %d Register ISRCB_ID %d\n", 0, u32ISRCB_ID);
        if (!vif_drv_ctx.isrcb_handle[u32VifPipe])
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s] ISRCB no callback available!\n", __FUNCTION__);
            return -1;
        }
        if (u32VifDev % 4 == 0)
            DrvVif_RegisterGroupFifoFull(u32VifDev / 4);
        DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), u32VifPipe);
        DrvVif_setChnFPSBitMask(u32VifChn, 0, pstPort->eFrameRate, NULL);
    }

    HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);
    HalVif_ITU_TDM_IrqUnMask(u32VifChn, 0x3);
    HalVif_SensorChannelEnable(u32VifChn, VIF_ENABLE);
    return 0;
}

inline void DrvVif_SetISR_MIPI_HDR(u32 u32VifChn, u8 enable)
{
    vif_drv_ctx.VifMIPIChnStatus[u32VifChn] = enable;
}

s32 DrvVif_GetISR_MIPI_HDR(u32 u32VifChn)
{
    return vif_drv_ctx.VifMIPIChnStatus[u32VifChn];
}

s32 DrvVif_PortDisable_MIPI(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    MHalHDRType_e hdr_mode;
    u32 u32VifChn;
    u32 u32VifChnHdr;
    u32 u32VifDev;
    u32 u32VifDevHdr;
    u32 u32CropW;
    u32 channel;
    u8 nPlane;
    HalVifInfo_t pHalInfo;
    VIF_ISPSCL_CONFIG_t tVIF_IspSclDrvCfg;

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32VifChn);
    if (u32VifChn == 0xFF)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) != 0)
        return -1;

    hdr_mode = DrvVif_GetHdrMode(u32VifDev / 4);
    VIFLOG(VIF_LOG_LV_ERR, KERN_DEBUG "[MIPI_Port_Ds] Chn%d, Pipe%d, Port%d, Hdr_Mod%d\n", u32VifChn, u32VifPipe, u32VifPort, hdr_mode);

    channel = u32VifPipe + u32VifPort * 8;
    DrvVif_SetPipe2PortStatus(u32VifPipe, u32VifPort, pstPort->u32Port_EN);
    HalVif_GetInfo(u32VifChn, &pHalInfo);
    u32CropW = pHalInfo.nCropW;

    tVIF_IspSclDrvCfg.nInWidth = 0;
    tVIF_IspSclDrvCfg.nInHeight = 0;
    tVIF_IspSclDrvCfg.tInCropWin.x_start = 0;
    tVIF_IspSclDrvCfg.tInCropWin.y_start = 0;
    tVIF_IspSclDrvCfg.tInCropWin.width = 0;
    tVIF_IspSclDrvCfg.tInCropWin.height = 0;
    tVIF_IspSclDrvCfg.nOutWidth = 0;
    tVIF_IspSclDrvCfg.nOutHeight = 0;
    tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
    tVIF_IspSclDrvCfg.bYC_Swap = 0;
    tVIF_IspSclDrvCfg.bUV_Swap = 0;
    HalVifIspscl_YUV2B_Config(channel, &tVIF_IspSclDrvCfg);
    HalVifIspscl_YUV2B_Enable(channel, 0);

    DrvVif_SetPortWorkMode(u32VifPipe, u32VifPort, E_MHAL_VIF_WORK_MODE_MAX);
    DrvVifIsp_WDMAAutoDisable(DrvVifIsp_GetHandle(), channel);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), channel, 0);
        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), channel, 0);
        DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), channel);
        ISRCB_UnRegisterCallback(vif_drv_ctx.isrcb_handle[channel]);
        if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) == 0 && u32VifDev % 4 == 0)
            DrvVif_UnRegisterGroupFifoFull(u32VifDev / 4);
    }
    else if ((pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_UYVY
              || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
             && u32VifPipe == 2)
    {
        HalVifIspscl_YUV_RealTimePipe_Settle(0, 0, 0);
    }

    HalVif_ITU_TDM_IrqMask(u32VifChn, 0x3);
    HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);

    if (hdr_mode == E_MHAL_HDR_TYPE_OFF)
        return 0;

    if (DrvVif_FindNextDevID(u32VifDev, &u32VifDevHdr, &nPlane) != 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] No next hdr device\n", __FUNCTION__);
        return -1;
    }
    if (HalVif_DevID2ChnID(u32VifDevHdr, &u32VifChnHdr) != 0)
        return -1;

    DrvVif_SetISR_MIPI_HDR(u32VifChn, 0);
    DrvVif_SetISR_MIPI_HDR(u32VifChnHdr, 0);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        DrvVif_SetPipe2PortStatus(u32VifPipe + 1, u32VifPort, pstPort->u32Port_EN);
        HalVifIspscl_YUV2B_Config(u32VifPipe + 1, &tVIF_IspSclDrvCfg);
        HalVifIspscl_YUV2B_Enable(u32VifPipe + 1, 0);
        DrvVif_SetPortWorkMode(u32VifPipe + 1, u32VifPort, E_MHAL_VIF_WORK_MODE_MAX);
        DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), u32VifPipe + 1);
        ISRCB_UnRegisterCallback(vif_drv_ctx.isrcb_handle[u32VifPipe + 1]);
    }
    else if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
    {
        DrvVifIsp_WDMAReset(DrvVifIsp_GetHandle(), u32VifPipe);
    }

    HalVif_ITU_TDM_IrqMask(u32VifChnHdr, 0x3);
    HalVif_ITU_TDM_IrqClr(u32VifChnHdr, 0xF);

    if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
    {
        HalVif_FIFOMUXSelect(0, 0, 0);
        HalVif_FIFOMUXSelect(4, 1, 0);
        DrvVif_SetPhyChn2Pipe(0xFF, u32VifPipe + 1);
    }
    else if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
    {
        if (u32CropW >= 2560)
        {
            HalVif_FIFOMUXSelect(0, 0, 0);
            HalVif_FIFOMUXSelect(4, 1, 0);
            HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_3, u32VifPipe, VIF_DISABLE);
            DrvVif_SetPhyChn2Pipe(0xFF, u32VifPipe + 1);
        }
        else
        {
            DrvVif_SetPhyChn2Pipe(0xFF, u32VifPipe + 1);
        }
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "Invaild HDR eWorkMode\n");
        return 0;
    }

    HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_3, u32VifPipe + 1, VIF_DISABLE);
    return 0;
}

s32 DrvVif_PortSetConfig_MIPI(u32 u32VifPipe, u32 u32VifPort, MHal_VIF_PortCfg_t *pstPort)
{
    MHalHDRType_e hdr_mode;
    u8 u8PixelFmt;
    u8 nPlane;
    u32 u32ISRCB_ID;
    u32 u32CropW;
    u32 u32CropH;
    u32 u32VifOutW;
    u32 u32VifOutH;
    u32 u32VifChn;
    u32 u32VifChnHdr;
    u32 u32VifDev;
    u32 u32VifDevHdr;
    HalVifInfo_t pHalInfo;
    VIF_ISPSCL_CONFIG_t tVIF_IspSclDrvCfg;

    if (!HalVif_CheckOTPPortCapability(u32VifPort))
    {
        VIFLOG(VIF_LOG_LV_ERR, "[VIF] Over Spec and unspport vif port1\n");
        return -1;
    }

    if (pstPort->u32Port_EN == 0)
    {
        DrvVif_PortDisable_MIPI(u32VifPipe, u32VifPort, pstPort);
        return 0;
    }

    DrvVif_GetPhyChnByPipe(u32VifPipe, &u32VifChn);
    if (u32VifChn == 0xFF)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] Please confirm set vif pipe config first\n", __FUNCTION__);
        return -1;
    }

    if (HalVif_ChnID2DevID(u32VifChn, &u32VifDev) != 0)
        return -1;

    if (DrvVif_SetPortWorkMode(u32VifPipe, u32VifPort, pstPort->eWorkMode) == -1)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] pipe %d port %d, unsupport workmode \n", __FUNCTION__, u32VifPipe, u32VifPort, pstPort->eWorkMode);
        return -1;
    }

    hdr_mode = DrvVif_GetHdrMode(u32VifDev / 4);
    HalVif_GetInfo(u32VifChn, &pHalInfo);
    u8PixelFmt = pHalInfo.nPixelFmt;

    VIFLOG(VIF_LOG_LV_ERR, KERN_DEBUG "[MIPI_Port_En] Chn%d, Pipe%d, Port%d, Hdr_Mod%d, PixelFmt%d, W%d, H%d \n", u32VifChn, u32VifPipe, u32VifPort, hdr_mode, u8PixelFmt, pHalInfo.nCropW, pHalInfo.nCropH);

    resetSHMRingByChnID(u32VifPipe + u32VifPort * 8);

    if (hdr_mode != E_MHAL_HDR_TYPE_OFF)
    {
        if (DrvVif_FindNextDevID(u32VifDev, &u32VifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s] No next hdr device\n", __FUNCTION__);
            return -1;
        }
        if (HalVif_DevID2ChnID(u32VifDevHdr, &u32VifChnHdr) != 0)
            return -1;

        DrvVif_SetISR_MIPI_HDR(u32VifChn, 1);
        DrvVif_SetISR_MIPI_HDR(u32VifChnHdr, 1);
        VIFLOG(VIF_LOG_LV_ERR, "[%s] DevID %d, VifChnHdr %d Hdr_Mod:%d, Plane:%x\n", __FUNCTION__, u32VifDev, u32VifChnHdr, hdr_mode, nPlane);
        DrvVif_SetPipe2PortStatus(u32VifPipe + 1, u32VifPort, pstPort->u32Port_EN);

        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
        {
            VIFLOG(VIF_LOG_LV_INFO, "[%s] hdr Realtime nVifChn %d, nVifPipe %d\n", __FUNCTION__, u32VifChn, u32VifPipe);
            HalVif_FIFOMUXSelect(u32VifChnHdr, 0, 0);
            HalVif_FIFOMUXSelect(u32VifChn, 1, 0);
            HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_4, 1, VIF_ENABLE);
            DrvVif_SetPhyChn2Pipe(u32VifChnHdr, u32VifPipe + 1);
            HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_1, 0, VIF_ENABLE);
        }
        else if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            if (u32VifPipe == 7)
            {
                VIFLOG(VIF_LOG_LV_INFO, " HDR Frame mode allocate pipe error\n");
                return -1;
            }
            VIFLOG(VIF_LOG_LV_INFO, "[%s] hdr Frame mode nVifChn %d, nVifPipe %d\n", __FUNCTION__, u32VifChn, u32VifPipe);
            if (pHalInfo.nCropW < 2560)
            {
                HalVif_VCMux2PipeSelectMask(u32VifChn, u32VifPipe + 1, VIF_ENABLE);
                DrvVif_SetPhyChn2Pipe(u32VifChnHdr, u32VifPipe + 1);
                HalVif_VCMux2PipeSelectMask(u32VifChnHdr, u32VifPipe, VIF_ENABLE);
            }
            else
            {
                if (u32VifChn != VIF_CHANNEL_0)
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] hdr Frame mode Chn%d, unsupport over 8M resolution\n", __FUNCTION__, u32VifChn);
                    return -1;
                }
                HalVif_FIFOMUXSelect(0, 0, 0);
                HalVif_FIFOMUXSelect(u32VifChnHdr, 1, 0);
                HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_0, u32VifPipe + 1, VIF_ENABLE);
                HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_5, u32VifPipe, VIF_ENABLE);
                DrvVif_SetPhyChn2Pipe(u32VifChnHdr, u32VifPipe + 1);
            }
        }
        else
        {
            VIFLOG(VIF_LOG_LV_INFO, "Invaild HDR eWorkMode\n");
        }
    }

    if (u32VifPort == 0)
    {
        u32CropW = pHalInfo.nCropW;
        u32CropH = pHalInfo.nCropH;

        if (pHalInfo.nInputFmt == VIF_SENSOR_INPUT_FORMAT_YUV422)
        {
            if (pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YUYV || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_UYVY
                || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_YUV422_VYUY)
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] YUV IN YUV OUT (%d)\n", __FUNCTION__, pHalInfo.nInputFmt);

                if (HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe))
                {
                    u32CropW = pHalInfo.nCropW / 2;
                    VIFLOG(VIF_LOG_LV_INFO, "H_DN ENABLE (W %d)\n", u32CropW);
                }

                tVIF_IspSclDrvCfg.nInWidth = u32CropW;
                tVIF_IspSclDrvCfg.nInHeight = u32CropH;
                tVIF_IspSclDrvCfg.tInCropWin.x_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.y_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.width = 0;
                tVIF_IspSclDrvCfg.tInCropWin.height = 0;
                tVIF_IspSclDrvCfg.nOutWidth = 0;
                tVIF_IspSclDrvCfg.nOutHeight = 0;
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                tVIF_IspSclDrvCfg.bYC_Swap = 0;
                tVIF_IspSclDrvCfg.bUV_Swap = 0;

                if (HalVifIspscl_YUV2B_Config(u32VifPipe, &tVIF_IspSclDrvCfg))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Config Fail\n", __FUNCTION__);
                    return -1;
                }
                if (HalVifIspscl_YUV2B_Enable(u32VifPipe, 0))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Disable Fail\n", __FUNCTION__);
                    return -1;
                }

                if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
                {
                    if (pstPort->u32DmaFbcEnable)
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 1);
                        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
                    }
                    else
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 0);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_16, 0);
                    }
                    DrvVif_setChnFPSBitMask(u32VifChn, 0, pstPort->eFrameRate, NULL);
                }
                else
                {
                    DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), u32VifPipe);
                    if (u32VifPipe == 2)
                        HalVifIspscl_YUV_RealTimePipe_Settle(u32CropW, u32CropH, 1);
                }
            }
            else if (pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_RG || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_GR
                     || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_BG || pstPort->eOutPixFormat == E_MHAL_PIXEL_FRAME_RGB_BAYER_GB)
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] YUV IN Bayer OUT (%d)\n", __FUNCTION__, pstPort->eOutPixFormat);

                switch (pstPort->eOutPixFormat)
                {
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                        break;
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GR;
                        break;
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_BG;
                        break;
                    case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GB;
                        break;
                    default:
                        tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                        VIFLOG(VIF_LOG_LV_INFO, "Set Sensor BayerID default %d\n", tVIF_IspSclDrvCfg.eBayerId);
                        break;
                }

                if (HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe))
                {
                    u32CropW = pHalInfo.nCropW / 2;
                    VIFLOG(VIF_LOG_LV_INFO, "H_DN ENABLE (W %d)\n", u32CropW);
                }

                tVIF_IspSclDrvCfg.nInWidth = u32CropW;
                tVIF_IspSclDrvCfg.nInHeight = u32CropH;
                tVIF_IspSclDrvCfg.tInCropWin.x_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.y_start = 0;
                tVIF_IspSclDrvCfg.tInCropWin.width = 0;
                tVIF_IspSclDrvCfg.tInCropWin.height = 0;
                tVIF_IspSclDrvCfg.nOutWidth = 0;
                tVIF_IspSclDrvCfg.nOutHeight = 0;
                tVIF_IspSclDrvCfg.bYC_Swap = 0;
                tVIF_IspSclDrvCfg.bUV_Swap = 0;

                if (HalVifIspscl_YUV2B_Config(u32VifPipe, &tVIF_IspSclDrvCfg))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Config Fail\n", __FUNCTION__);
                    return -1;
                }
                if (HalVifIspscl_YUV2B_Enable(u32VifPipe, 1))
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Enable Fail\n", __FUNCTION__);
                    return -1;
                }

                if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
                {
                    if (pstPort->u32DmaFbcEnable)
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 1);
                        DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
                    }
                    else
                    {
                        DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
                        DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 0);
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_12, 0);
                    }
                    DrvVif_setChnFPSBitMask(u32VifChn, 0, pstPort->eFrameRate, NULL);
                    HalVifIspscl_YUV2B_SetRunningMode(u32VifPipe, eVIF_IspSclFrameMode);
                }
                else
                {
                    HalVifIspscl_YUV2B_SetRunningMode(u32VifPipe, eVIF_IspSclRealtimeMode);
                }
            }
            else
            {
                VIFLOG(VIF_LOG_LV_ERR, KERN_DEBUG "[ERROR] [%d] %d Get unidentify output format (%d)\n", 3174, u32VifPipe, pstPort->eOutPixFormat);
            }
        }
        else if (pHalInfo.nInputFmt == VIF_SENSOR_INPUT_FORMAT_RGB)
        {
            if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
            {
                VIFLOG(VIF_LOG_LV_INFO, "PIPE%d port 0 Frame mode\n", u32VifPipe);
                if (pstPort->u32DmaFbcEnable)
                {
                    DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
                    DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 1);
                    DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW);
                    DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
                }
                else
                {
                    DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
                    DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), u32VifPipe, 0);
                    switch (u8PixelFmt)
                    {
                        case VIF_SENSOR_FORMAT_8BIT:
                            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_8, 0);
                            break;
                        case VIF_SENSOR_FORMAT_10BIT:
                            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_10, 0);
                            break;
                        case VIF_SENSOR_FORMAT_16BIT:
                            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_16, 0);
                            break;
                        case VIF_SENSOR_FORMAT_12BIT:
                            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), u32VifPipe, u32CropW, u32CropH, ISP_DATAPRECISION_12, 0);
                            break;
                        default:
                            VIFLOG(VIF_LOG_LV_INFO, "Sensor data precision error %d\n", u8PixelFmt);
                            break;
                    }
                }
                DrvVif_setChnFPSBitMask(u32VifChn, 0, pstPort->eFrameRate, NULL);
            }
        }
        else
        {
            VIFLOG(VIF_LOG_LV_ERR, KERN_DEBUG "[ERROR] [%d] %d Get unidentify input format (%d)\n", 3213, u32VifPipe, pHalInfo.nInputFmt);
        }

        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            HalVif_GetPipePort2ISRCBID(u32VifPipe, 0, &u32ISRCB_ID);
            vif_drv_ctx.frame_end_data[u32VifPipe] = u32VifPipe;
            vif_drv_ctx.isrcb_handle[u32VifPipe] = ISRCB_RegisterCallback(u32ISRCB_ID, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[u32VifPipe]);
            VIFLOG(VIF_LOG_LV_INFO, "[DBG] Port %d Register ISRCB_ID %d\n", 0, u32ISRCB_ID);
            if (!vif_drv_ctx.isrcb_handle[u32VifPipe])
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] ISRCB no callback available!\n", __FUNCTION__);
                return -1;
            }
            if (u32VifDev % 4 == 0)
                DrvVif_RegisterGroupFifoFull(u32VifDev / 4);
            DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), u32VifPipe);
        }

        if (hdr_mode != E_MHAL_HDR_TYPE_OFF && pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
        {
            u32 channel = u32VifPipe + 1;

            if (pstPort->u32DmaFbcEnable)
            {
                DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
                DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), channel, 1);
                DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), channel, u32CropW);
                DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32CropW, u32CropH, ISP_DATAPRECISION_FBC_12, 0);
            }
            else
            {
                DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
                DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), channel, 0);
                switch (u8PixelFmt)
                {
                    case VIF_SENSOR_FORMAT_8BIT:
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32CropW, u32CropH, ISP_DATAPRECISION_8, 0);
                        break;
                    case VIF_SENSOR_FORMAT_10BIT:
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32CropW, u32CropH, ISP_DATAPRECISION_10, 0);
                        break;
                    case VIF_SENSOR_FORMAT_16BIT:
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32CropW, u32CropH, ISP_DATAPRECISION_16, 0);
                        break;
                    case VIF_SENSOR_FORMAT_12BIT:
                        DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32CropW, u32CropH, ISP_DATAPRECISION_12, 0);
                        break;
                    default:
                        VIFLOG(VIF_LOG_LV_INFO, "Sensor data precision error %d\n", u8PixelFmt);
                        break;
                }
            }
            DrvVif_setChnFPSBitMask(u32VifChn + 1, 0, pstPort->eFrameRate, NULL);

            HalVif_GetPipePort2ISRCBID(channel, 0, &u32ISRCB_ID);
            vif_drv_ctx.frame_end_data[u32VifPipe + 1] = channel;
            vif_drv_ctx.isrcb_handle[u32VifPipe + 1] = ISRCB_RegisterCallback(u32ISRCB_ID, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[u32VifPipe + 1]);
            VIFLOG(VIF_LOG_LV_INFO, "[DBG] Port %d Register ISRCB_ID %d\n", 0, u32ISRCB_ID);
            if (!vif_drv_ctx.isrcb_handle[u32VifPipe + 1])
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] ISRCB no callback available!\n", __FUNCTION__);
                return -1;
            }
            DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), channel);
        }
    }
    else if (u32VifPort == 1)
    {
        u32 channel;

        if (pHalInfo.nInputFmt == VIF_SENSOR_INPUT_FORMAT_RGB)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s %d] Port 1 only support YUV422 Input\n", __FUNCTION__, 3278);
            return -1;
        }
        if (pstPort->eWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s %d] Port 1 only support Frame mode\n", __FUNCTION__, 3283);
            return -1;
        }

        VIFLOG(VIF_LOG_LV_INFO, "[%s] Port 1 YUV IN Bayer OUT (%d)\n", __FUNCTION__, pstPort->eOutPixFormat);

        switch (pstPort->eOutPixFormat)
        {
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_RG;
                break;
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GR;
                break;
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_BG;
                break;
            case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GB;
                break;
            default:
                tVIF_IspSclDrvCfg.eBayerId = eYUV2BayerID_GB;
                VIFLOG(VIF_LOG_LV_INFO, "Sensor BayerID default %d\n", tVIF_IspSclDrvCfg.eBayerId);
                break;
        }

        u32CropW = pHalInfo.nCropW;
        u32CropH = pHalInfo.nCropH;
        if (HalVifIspscl_Yuv2B_H_DN_Status(u32VifPipe))
        {
            u32CropW = u32CropW / 2;
            VIFLOG(VIF_LOG_LV_INFO, "H_DN ENABLE (W %d)\n", u32CropW);
        }

        channel = u32VifPipe + 8;
        u32VifOutW = pstPort->u32OutputWidth;
        u32VifOutH = pstPort->u32OutputHeight;
        tVIF_IspSclDrvCfg.nInWidth = u32CropW;
        tVIF_IspSclDrvCfg.nInHeight = u32CropH;
        tVIF_IspSclDrvCfg.tInCropWin.x_start = pstPort->stInputCropWind.u16X;
        tVIF_IspSclDrvCfg.tInCropWin.y_start = pstPort->stInputCropWind.u16Y;
        tVIF_IspSclDrvCfg.tInCropWin.width = pstPort->stInputCropWind.u16Width;
        tVIF_IspSclDrvCfg.tInCropWin.height = pstPort->stInputCropWind.u16Height;
        tVIF_IspSclDrvCfg.nOutWidth = u32VifOutW;
        tVIF_IspSclDrvCfg.nOutHeight = u32VifOutH;
        tVIF_IspSclDrvCfg.bYC_Swap = 0;
        tVIF_IspSclDrvCfg.bUV_Swap = 0;

        if (HalVifIspscl_YUV2B_Config(channel, &tVIF_IspSclDrvCfg))
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Config Fail\n", __FUNCTION__);
            return -1;
        }
        if (HalVifIspscl_YUV2B_Enable(channel, 1))
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] YUV2B Enable Fail\n", __FUNCTION__);
            return -1;
        }

        if (pstPort->u32DmaFbcEnable)
        {
            DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 1);
            DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), channel, 1);
            DrvVifIsp_DMA_FbcConfig(DrvVifIsp_GetHandle(), channel, u32VifOutW);
            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32VifOutW, u32VifOutH, ISP_DATAPRECISION_FBC_12, 0);
        }
        else
        {
            DrvVifIsp_DMA_CompressEnable(DrvVifIsp_GetHandle(), 0);
            DrvVifIsp_DMA_FbcEnable(DrvVifIsp_GetHandle(), channel, 0);
            DrvVifIsp_WDMAConfig(DrvVifIsp_GetHandle(), channel, u32VifOutW, u32VifOutH, ISP_DATAPRECISION_12, 0);
        }
        DrvVif_setChnFPSBitMask(u32VifChn, 1, pstPort->eFrameRate, NULL);

        HalVif_GetPipePort2ISRCBID(u32VifPipe, 1, &u32ISRCB_ID);
        vif_drv_ctx.frame_end_data[u32VifPipe + 8] = channel;
        vif_drv_ctx.isrcb_handle[u32VifPipe + 8] = ISRCB_RegisterCallback(u32ISRCB_ID, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[u32VifPipe + 8]);
        VIFLOG(VIF_LOG_LV_INFO, "[DBG] Port %d Register ISRCB_ID %d\n", 1, u32ISRCB_ID);
        if (!vif_drv_ctx.isrcb_handle[u32VifPipe + 8])
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] ISRCB no callback available!\n", __FUNCTION__);
            return -1;
        }
        DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), channel);
    }

    HalVif_ITU_TDM_IrqClr(u32VifChn, 0xF);
    HalVif_ITU_TDM_IrqUnMask(u32VifChn, 0x3);
    HalVif_SensorChannelEnable(u32VifChn, VIF_ENABLE);
    if (hdr_mode != E_MHAL_HDR_TYPE_OFF)
    {
        HalVif_ITU_TDM_IrqClr(u32VifChn + 1, 0xF);
        HalVif_ITU_TDM_IrqUnMask(u32VifChn + 1, 0x3);
        HalVif_SensorChannelEnable(u32VifChn + 1, VIF_ENABLE);
    }
    return 0;
}

s32 DrvVif_QueueFrameBuffer(u32 nVifDev, u32 nVifPort, const MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u32 mcu_chn;
    u16 w_idx;
    u8 p_ridx;
    u8 i;
    MHalHDRType_e eHdrType;
    u32 nVifGroup;
    u32 nVifChn;
    u32 nPipe;

    if (HalVif_DevID2GroupID(nVifDev, &nVifGroup) != 0)
        return -1;
    if (HalVif_DevID2ChnID(nVifDev, &nVifChn) != 0)
        return -1;

    eHdrType = DrvVif_GetHdrMode(nVifGroup);
    if (DrvVif_GetPipeByPhyChn(nVifChn, &nPipe) != 0)
        return -1;
    mcu_chn = nPipe + (nVifPort ? 8 : 0);
    w_idx = SHM_Ring[mcu_chn].nWriteIdx;

    VIF_PIPE_LOG(mcu_chn, VIF_LOG_LV_ERR, KERN_DEBUG "QF%d,w%d\n", mcu_chn, w_idx);

    SHM_Ring[mcu_chn].nEnable = 1;
    if (SHM_Ring[mcu_chn].nEnable == 0)
    {
        VIFLOG(VIF_LOG_LV_ERR, "%s Channel[%d] mcu_chn[%d] Is not ready to enqueue!!\n", __FUNCTION__, nVifChn, mcu_chn);
        return -1;
    }

    if (SHM_Ring[mcu_chn].data[w_idx].nStatus != E_VIF_BUF_INVALID)
    {
        VIFLOG(VIF_LOG_LV_ERR, "%s Ring buffer full!! Waiting for dequeue!! mcu_chn[%d], id[%d], status[%d]\n", __FUNCTION__, mcu_chn, w_idx, SHM_Ring[mcu_chn].data[w_idx].nStatus);
        return -1;
    }

    convertMhalRgbBuffElmtoMCU(&SHM_Ring[mcu_chn].data[w_idx], ptFbInfo, eHdrType);
    SHM_Ring[mcu_chn].data[w_idx].nStatus = E_VIF_BUF_EMPTY;
    if (w_idx == 7)
        SHM_Ring[mcu_chn].nWriteIdx = 0;
    else
        SHM_Ring[mcu_chn].nWriteIdx++;

    p_ridx = SHM_Ring[mcu_chn].pre_nReadIdx;
    for (i = 0; i < 8; i++)
    {
        u8 tmp_p_ridx = (p_ridx + i) % 8;

        if (SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus != E_VIF_BUF_SKIP)
            break;
        SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus = E_VIF_BUF_INVALID;
        SHM_Ring[mcu_chn].pre_nReadIdx = (SHM_Ring[mcu_chn].pre_nReadIdx + 1) % 8;
    }
    return 0;
}

s32 DrvVif_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, u32 *pNumBuf)
{
    u32 mcu_chn;
    u8 p_ridx;
    u32 nPhyChn;
    u32 readyNum;
    u32 nPipe;
    u8 i;

    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;

    if (DrvVif_GetPipeByPhyChn(nPhyChn, &nPipe) != 0)
        return -1;
    mcu_chn = nPipe + (u32ChnPort ? 8 : 0);

    p_ridx = SHM_Ring[mcu_chn].pre_nReadIdx;
    for (i = 0; i < 8; i++)
    {
        u8 tmp_p_ridx = (p_ridx + i) % 8;

        if (SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus != E_VIF_BUF_SKIP)
            break;
        SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus = E_VIF_BUF_INVALID;
        SHM_Ring[mcu_chn].pre_nReadIdx = (SHM_Ring[mcu_chn].pre_nReadIdx + 1) % 8;
    }

    readyNum = 0;
    for (i = 0; i < 8; i++)
    {
        u8 tmp_p_ridx = (SHM_Ring[mcu_chn].pre_nReadIdx + i) % 8;

        if (SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus != E_VIF_BUF_READY)
            break;
        readyNum++;
    }
    *pNumBuf = readyNum;

    VIFLOG(VIF_LOG_LV_INFO, "mcu_ch[%d] ready frame %d \n", mcu_chn, *pNumBuf);
    return 0;
}

s32 DrvVif_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u32 mcu_chn;
    u8 p_ridx;
    u8 i;
    u32 nDevID;
    u32 nPhyChn;
    u32 nPipe;

    if (HalVif_ChnID2DevID(u32VifChn, &nDevID) != 0)
        return -1;
    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;

    if (DrvVif_GetPipeByPhyChn(nPhyChn, &nPipe) != 0)
        return -1;
    mcu_chn = nPipe + (u32ChnPort ? 8 : 0);

    p_ridx = SHM_Ring[mcu_chn].pre_nReadIdx;
    for (i = 0; i < 8; i++)
    {
        u8 tmp_p_ridx = (p_ridx + i) % 8;

        if (SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus == E_VIF_BUF_SKIP)
        {
            SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus = E_VIF_BUF_INVALID;
            if (SHM_Ring[mcu_chn].pre_nReadIdx == 7)
                SHM_Ring[mcu_chn].pre_nReadIdx = 0;
            else
                SHM_Ring[mcu_chn].pre_nReadIdx++;
        }
        else if (SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus == E_VIF_BUF_READY)
        {
            convertMCURgbBuffElmtoMhal(&SHM_Ring[mcu_chn].data[tmp_p_ridx], ptFbInfo, mcu_chn);
            SHM_Ring[mcu_chn].data[tmp_p_ridx].nStatus = E_VIF_BUF_INVALID;
            if (SHM_Ring[mcu_chn].pre_nReadIdx == 7)
                SHM_Ring[mcu_chn].pre_nReadIdx = 0;
            else
                SHM_Ring[mcu_chn].pre_nReadIdx++;
            return 0;
        }
    }

    p_ridx = SHM_Ring[mcu_chn].pre_nReadIdx;
    convertMCURgbBuffElmtoMhal(&SHM_Ring[mcu_chn].data[p_ridx], ptFbInfo, mcu_chn);
    SHM_Ring[mcu_chn].data[p_ridx].nStatus = E_VIF_BUF_INVALID;
    if (SHM_Ring[mcu_chn].pre_nReadIdx == 7)
        SHM_Ring[mcu_chn].pre_nReadIdx = 0;
    else
        SHM_Ring[mcu_chn].pre_nReadIdx++;
    return 0;
}

s32 DrvVif_setChnFPSBitMask(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_FrameRate_e u32Chnfps, u32 *manualMask)
{
    u32 mcu_chn;
    u32 nPhyChn;
    u32 nPipe;

    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;
    if (DrvVif_GetPipeByPhyChn(nPhyChn, &nPipe) != 0)
        return -1;

    mcu_chn = nPipe + (u32ChnPort ? 8 : 0);

    switch (u32Chnfps)
    {
        case E_MHAL_VIF_FRAMERATE_FULL:
        case E_MHAL_VIF_FRAMERATE_HALF:
        case E_MHAL_VIF_FRAMERATE_QUARTER:
        case E_MHAL_VIF_FRAMERATE_OCTANT:
        case E_MHAL_VIF_FRAMERATE_THREE_QUARTERS:
            SHM_Ring[mcu_chn].nFPS_bitMap = FpsBitMaskArray[u32Chnfps];
            break;
        case E_MHAL_VIF_FRAMERATE_MANUAL:
            if (manualMask)
            {
                VIFLOG(VIF_LOG_LV_INFO, "FPS manual mask is 0x%x!!\n", *manualMask);
                SHM_Ring[mcu_chn].nFPS_bitMap = convertFPSMaskToMCU(*manualMask);
            }
            else
            {
                VIFLOG(VIF_LOG_LV_INFO, "FPS manual mask is NULL!!\n");
                SHM_Ring[mcu_chn].nFPS_bitMap = 0xFFFFFFFF;
            }
            break;
        default:
            SHM_Ring[mcu_chn].nFPS_bitMap = 0xFFFFFFFF;
            VIFLOG(VIF_LOG_LV_INFO, "MHal_VIF_FrameRate out of range!!\n");
            break;
    }
    return 0;
}

s32 DrvVif_setARMControlStatus(u16 status)
{
    void *MAILBOX = (void *)HalVifGetHandle(VIF_HANDLE_MAILBOX);

    *(volatile u16 *)(MAILBOX + (0x6E << 2)) = status;
    CamOsMsSleep(20);
    return 0;
}

s32 DrvVif_getMCUStatus(u16 *status)
{
    void *MAILBOX = (void *)HalVifGetHandle(VIF_HANDLE_MAILBOX);

    *status = *(volatile u16 *)(MAILBOX + (0x6F << 2));
    CamOsMsSleep(1000);
    return 0;
}

u32 DrvVif_changeMCUStatus(u16 status)
{
    u16 m_st = 0xFFFF;
    u16 wait_count;

    if (status > 2)
    {
        VIFLOG(VIF_LOG_LV_INFO, "Setting status out of bound!!\n");
        return -1;
    }

    DrvVif_setARMControlStatus(status);
    DrvVif_getMCUStatus(&m_st);
    for (wait_count = 0; wait_count < 11; wait_count++)
    {
        if (m_st == status)
        {
            VIFLOG(VIF_LOG_LV_INFO, "MCU %s id done(%x)\n", MCU_state_tlb[status], m_st);
            return 0;
        }
        VIFLOG(VIF_LOG_LV_INFO, "Waititg for MCU %s done~~~....(%x)\n", MCU_state_tlb[status], m_st);
        DrvVif_getMCUStatus(&m_st);
    }
    return -1;
}

u32 DrvVif_stopMCU(void)
{
    CamOsMutexLock(&mculock);
    if (DrvVif_changeMCUStatus(0) != 0)
    {
        CamOsMutexUnlock(&mculock);
        return -1;
    }
    CamOsMutexUnlock(&mculock);
    return 0;
}

u32 DrvVif_startMCU(void)
{
    CamOsMutexLock(&mculock);
    if (DrvVif_changeMCUStatus(1) != 0)
    {
        CamOsMutexUnlock(&mculock);
        return -1;
    }
    CamOsMutexUnlock(&mculock);
    return 0;
}

u32 DrvVif_pollingMCU(void)
{
    u16 m_st = 0xFF;

    DrvVif_getMCUStatus(&m_st);
    if (m_st == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "Invalid operation from stop state to polling!!\n");
        return -1;
    }

    CamOsMutexLock(&mculock);
    if (DrvVif_changeMCUStatus(2) != 0)
    {
        CamOsMutexUnlock(&mculock);
        return -1;
    }
    CamOsMutexUnlock(&mculock);
    return 0;
}

u32 DrvVif_pauseMCU(void)
{
    CamOsMutexLock(&mculock);
    if (DrvVif_changeMCUStatus(1) != 0)
    {
        CamOsMutexUnlock(&mculock);
        return -1;
    }
    CamOsMutexUnlock(&mculock);
    return 0;
}

s32 DrvVif_CLK(void)
{
    return 0;
}

s32 DrvVif_PatGenCfg(VIF_CHANNEL_e ch, VifPatGenCfg_t *PatGenCfg)
{
    return 0;
}

s32 DrvVif_LineCnt0(VIF_CHANNEL_e ch, u32 linecnt)
{
    HalVif_Vif2IspLineCnt0(ch, linecnt);
    return 0;
}

s32 DrvVif_LineCnt1(VIF_CHANNEL_e ch, u32 linecnt)
{
    HalVif_Vif2IspLineCnt1(ch, linecnt);
    return 0;
}

s32 DrvVif_LineCountCfg(VIF_CHANNEL_e ch, u32 linecnt0, u32 linecnt1)
{
    HalVif_Vif2IspLineCnt0(ch, linecnt0);
    HalVif_Vif2IspLineCnt1(ch, linecnt1);
    return 0;
}

s32 DrvVif_ChannelEnable(VIF_CHANNEL_e ch, u8 ben)
{
    HalVif_SensorChannelEnable(ch, ben ? VIF_ENABLE : VIF_DISABLE);
    return 0;
}

s32 DrvVif_SetDefaultIntsMask(void)
{
    u32 ulloop;

    for (ulloop = 0; ulloop < VIF_CHANNEL_NUM; ulloop++)
    {
        HalVif_ITU_TDM_IrqMask(ulloop, ulg_itu_tdm_vif_def_mask[ulloop]);
        HalVif_ITU_TDM_IrqUnMask(ulloop, ~ulg_itu_tdm_vif_def_mask[ulloop]);
    }
    return 0;
}

s32 DrvVif_SetDefaultPipeConfig(void)
{
    u32 u32VifPipe;

    for (u32VifPipe = 0; u32VifPipe < 8; u32VifPipe++)
    {
        HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_3, u32VifPipe, VIF_DISABLE);
        vif_drv_ctx.Pipe2VCMux[u32VifPipe] = 0xFF;
    }
    return 0;
}

s32 DrvVifSetChnBaseAddr(void)
{
    s32 ret = 0;
    u32 i;

    for (i = 0; i < VIF_CHANNEL_NUM; i++)
    {
        ret = HalVifSetChnBaseAddr(i);
        if (ret != 0)
            return ret;
    }
    return ret;
}

s32 DrvVif_MCULoadBin(void)
{
    void *BDMA = (void *)HalVifGetHandle(VIF_HANDLE_BDMA);
    void *MCU8051 = (void *)HalVifGetHandle(VIF_HANDLE_MCU8051);
    void *PMSLEEP = (void *)HalVifGetHandle(VIF_HANDLE_PMSLEEP);

    *(volatile u16 *)(BDMA + (0x02 << 2)) = 0x0630;
    *(volatile u16 *)(BDMA + (0x04 << 2)) = IPCRamPhys & 0xFFFF;
    *(volatile u16 *)(BDMA + (0x06 << 2)) = 0x0000;
    *(volatile u16 *)(BDMA + (0x07 << 2)) = 0x0000;
    *(volatile u16 *)(BDMA + (0x05 << 2)) = (IPCRamPhys >> 16) & 0x1FFF;
    *(volatile u16 *)(BDMA + (0x09 << 2)) = 0x0000;
    *(volatile u16 *)(BDMA + (0x08 << 2)) = 0x8000;
    *(volatile u16 *)(BDMA + (0x03 << 2)) = 0x0000;
    CamOsMsSleep(20);
    *(volatile u16 *)(BDMA + (0x00 << 2)) = 0x0001;
    CamOsMsSleep(500);
    *(volatile u16 *)(BDMA + (0x01 << 2)) = 0x0008;

    *(volatile u16 *)(MCU8051 + (0x0C << 2)) = 0x0001;
    *(volatile u16 *)(MCU8051 + (0x03 << 2)) = 0xFBFF;
    *(volatile u16 *)(MCU8051 + (0x00 << 2)) = 0x0000;
    *(volatile u16 *)(MCU8051 + (0x01 << 2)) = 0x0000;
    *(volatile u16 *)(MCU8051 + (0x02 << 2)) = 0x0000;
    CamOsMsSleep(500);

    *(volatile u16 *)(PMSLEEP + (0x29 << 2)) = 0x9003;
    return 0;
}

static u8 gVifInputMaskBitmap[16];
static CamOsMutex_t gShareMaskLock;

void DrvVif_SharedInputMaskInit(void)
{
    CamOsMutexInit(&gShareMaskLock);
    memset(gVifInputMaskBitmap, 0, sizeof(gVifInputMaskBitmap));
}

void DrvVif_SharedInputMaskRelease(void)
{
    CamOsMutexDestroy(&gShareMaskLock);
}

static s32 DrvVif_SharedInputMaskCtrl(VIF_CHANNEL_e ch, u32 OnOff, VifInputMaskClient_e eClient)
{
    int n;
    u32 nFinalVal = 0;

    if (OnOff)
        gVifInputMaskBitmap[ch] |= (1 << eClient);
    else
        gVifInputMaskBitmap[ch] &= ~(1 << eClient);

    for (n = 0; n < 16; n++)
        nFinalVal |= (gVifInputMaskBitmap[ch] >> n) & 0x1;

    return nFinalVal;
}

s32 DrvVif_InputMask(u32 ch, u32 OnOff, VifInputMaskClient_e eClient)
{
    s32 ret;

    DrvVif_SetStreamMask(ch, OnOff);
    CamOsMutexLock(&gShareMaskLock);
    ret = HalVif_SensorMask(ch, DrvVif_SharedInputMaskCtrl(ch, OnOff, eClient));
    gSwVifMask[ch] = DrvVif_SharedInputMaskCtrl(ch, OnOff, eClient);
    CamOsMutexUnlock(&gShareMaskLock);
    return ret;
}

s32 DrvVif_InputMaskFrameSync(u32 ch, u32 OnOff, VifInputMaskClient_e eClient)
{
    DrvVif_SetStreamMask(ch, OnOff);
    CamOsMutexLock(&gShareMaskLock);
    gSwVifMask[ch] = DrvVif_SharedInputMaskCtrl(ch, OnOff, eClient);
    CamOsMutexUnlock(&gShareMaskLock);
    return 0;
}

s32 DrvVif_GetInputMask(u32 ch)
{
    return gSwVifMask[ch];
}

u8 DrvVif_TriggerMaskChange(u32 ch)
{
    gTriggerMaskChange[ch] = 1;
    return 1;
}

u8 DrvVif_ClearMaskChange(u32 ch)
{
    gTriggerMaskChange[ch] = 0;
    return 0;
}

u8 DrvVif_CheckMaskChange(u32 ch)
{
    return gTriggerMaskChange[ch];
}

s32 DrvVif_CheckMaskStatus(u32 nPhyChn)
{
    return HalVif_GetSensorMask(nPhyChn);
}

s32 DrvVif_CheckInputMask(u32 nPhyChn, u32 bMask)
{
    u32 i;

    for (i = 0; i < 2000; i++)
    {
        if (HalVif_GetSensorMask(nPhyChn) == bMask)
            return 0;
        CamOsUsSleep(500);
    }
    return -1;
}

s32 DrvVif_Reset(void)
{
    return 1;
}

s32 DrvVif_EnableInterrupt(VIF_CHANNEL_e ch, unsigned char en)
{
    if (en)
    {
        HalVif_IrqMask(ch, 0xFF);
        HalVif_IrqClr1(ch, 0xFF);
        HalVif_IrqUnMask(ch, 0xFF);
    }
    else
    {
        HalVif_IrqMask(ch, 0xFF);
    }
    return 1;
}

void DrvVif_SetVifFrameStartInt(u16 ch_bitmask, u8 en)
{
    if (en)
    {
        HalVif_FrameStartIrqMask(ch_bitmask, 1);
        HalVif_FrameStartIrqClr(ch_bitmask);
    }
    HalVif_FrameStartIrqMask(ch_bitmask, en ? 0 : 1);
}

inline s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    if (nSNRPadID >= 4)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF group number %d not support\n", __FUNCTION__, nSNRPadID);
        return -2;
    }
    HalVifSetAllPadIn(nSNRPadID, 0);
    return HalVif_SetIOPad(nSNRPadID, eBusType, nPara);
}

int DrvVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;

    return CamOsSnprintf(str, nStrLen, "INTF_MODE = %d\n", DrvVif_GetIntfMode(ch % 2));
}

int DrvVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pHalInfo)
{
    return HalVif_GetInfo(ch, pHalInfo);
}

int DrvVif_GetSensorInputFmt(VIF_CHANNEL_e ch)
{
    HalVifInfo_t pHalInfo;

    HalVif_GetInfo(ch, &pHalInfo);
    return pHalInfo.nInputFmt;
}

int DrvVif_GetWdmaInputFmt(int wdma_id)
{
    u32 nPipe;
    u32 nPhyChn;
    u32 nVifChn;
    HalVifInfo_t pHalInfo;

    if (wdma_id >= 8)
        nPipe = wdma_id - 8;
    else
        nPipe = wdma_id;

    DrvVif_GetPhyChnByPipe(nPipe, &nPhyChn);
    if (HalVif_PhyChn2ChnID(nPhyChn, &nVifChn) != 0)
        return -1;

    HalVif_GetInfo(nVifChn, &pHalInfo);
    return pHalInfo.nInputFmt;
}
