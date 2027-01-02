#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/infinity6b0/pub/vif_datatype.h"
#include "../pub/bufptr.h"
#include "../inc/drv_vif.h"
#include "../../hal/infinity6b0/pub/hal_vif_reg.h"
#include "../../hal/infinity6b0/pub/hal_dma.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/infinity6b0/pub/hal_isp_vif.h"
#include "../pub/drv_isp_vif.h"
#include "../inc/vif_log.h"
#include "../inc/vif_common.h"
#include "../../hal/infinity6b0/pub/hal_vif.h"
#include "../../hal/infinity6b0/pub/hal_rawdma.h"

union MetaData
{
    long long unsigned int val;
    struct
    {
        long long unsigned int counter : 48;
        long long unsigned int reserved : 8;
        long long unsigned int channel : 8;
    };
};

struct dev2snrpad
{
    u8 snr_pad;
    u8 plane_id;
};

typedef enum
{
    _CUS_BAYER_RG = 0,
    _CUS_BAYER_GR = 1,
    _CUS_BAYER_BG = 2,
    _CUS_BAYER_GB = 3,
} _CUS_SEN_BAYER;

struct vif_drv_data
{
    void *vif_callback[2][3];
    void *private_data[2][3];
    void *vif_callback_test[2][3];
    MHal_VIF_IntfMode_e intf_mode[4];
    MHal_VIF_WorkMode_e work_mode[4];
    MHalHDRType_e hdr_mode[4];
    MHal_VIF_RingBufElm_t ring_buf[2];
    MHalAllocPhyMem_t stMemAlloc;
    MHal_VIF_SyncAttr_t tSyncAttr[4];
    BufPtr_t *pRtHdrHandle;
    union MetaData meta_data[4];
    unsigned char frame_end_data[2];
    ISRCB_Handle isrcb_handle[2];
    CamOsTcond_t wait_mask_cond[2];
    unsigned char start_wait_mask_cond[2];
    unsigned char use_default_dev2snrpad;
    struct dev2snrpad vif_dev2snrpad_map[4];
};

static unsigned int gSwVifMask[2];

extern u32 IPCRamPhys;
extern void DrvVifWdmaDoneCb(void *pData);

volatile VifRingBufShm_t *SHM_Ring;
const char *MCU_state_tlb[3] = {"STOP", "START", "POLLING"};
VifnPTs vif_npts[4];
const unsigned int FpsBitMaskArray[6] = {0xFFFFFFFF, 0x55555555, 0x11111111, 0x1010101, 0x77777777};

void DrvVif_CtxInit(void);
void DrvVif_Dev2SNRPadCtxInit(void);
void DrvVif_CtxDeInit(void);
void DrvVif_SetMetaDataCnt(unsigned int nPhyChn, long long unsigned int counter);
long long unsigned int DrvVif_GetSensorFrmCnt64(unsigned int u32VifChn);
unsigned char DrvVif_SetUseDefaultPadMap(unsigned char u8UseDefault);
unsigned char DrvVif_IsUseDefaultPadMap(void);
unsigned char DrvVif_SetDev2SNRPadMap(unsigned char u8DevID, unsigned char u8SNRPadID, unsigned char u8PlaneID);
unsigned int DrvVif_GetDev2SNRPadID(unsigned char u8DevID, unsigned char *u8SNRPadID, unsigned char *u8PlaneID);
unsigned int DrvVif_ChnID2DevID(unsigned int nChnID);
int DrvVif_SNRPad2DevID(unsigned char u8SNRPadID, unsigned char *u8DevID, unsigned char *u8PlaneID);
int DrvVif_Dev2ChnID(unsigned char u8DevID, unsigned char *u8ChnID);
unsigned char DrvVif_GetStartWaitCond(unsigned int nPhyChn, unsigned int nID);
void DrvVif_SetStartWaitCond(unsigned int nPhyChn, unsigned int nID, unsigned char nVal);
CamOsTcond_t *DrvVif_GetWaitCond(unsigned int nPhyChn, unsigned int nID);
void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData);
inline void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData);
void DrvVif_RegisterLineCntCbTest(VIF_CHANNEL_e ch, void *CallBack);
int DrvVif_GetFillingRingBufElm(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);
void DrvVif_DoVifLineCntCb(VIF_CHANNEL_e ch);
void DrvVif_DoVifFrameStartCb(VIF_CHANNEL_e ch);
void DrvVif_DoVifFrameEndCb(VIF_CHANNEL_e ch);
MHalPixelFormat_e _DrvVif_BppBayerIDtoFormat(VIF_SENSOR_FORMAT_e eFmt, _CUS_SEN_BAYER eBayerID);
void DrvVif_DoDmaLineCntCb(VIF_CHANNEL_e ch);
int DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData);
inline void DrvVif_SetIntfMode(MHal_VIF_DEV u32VifDev, MHal_VIF_IntfMode_e mode);
inline MHal_VIF_IntfMode_e DrvVif_GetIntfMode(MHal_VIF_DEV u32VifDev);
inline void DrvVif_SetWorkMode(MHal_VIF_DEV u32VifDev, MHal_VIF_WorkMode_e mode);
inline MHal_VIF_WorkMode_e DrvVif_GetWorkMode(MHal_VIF_DEV u32VifDev);
inline void DrvVif_SetHdrMode(MHal_VIF_DEV u32VifDev, MHalHDRType_e mode);
inline MHalHDRType_e DrvVif_GetHdrMode(MHal_VIF_DEV u32VifDev);
void DrvVif_SetMemAllocator(MHalAllocPhyMem_t *pstAlloc);
inline MHalAllocPhyMem_t *DrvVif_GetMemAllocator(void);
int initialSHMRing(VifRingBufShm_t **ringbuf);
int unInitialSHMRing(void);
int resetSHMRingByChnID(unsigned int u32VifChn);
long long unsigned int GetTimerCnt64(unsigned int npts, unsigned char portidx);
unsigned int GetTimerCnt32(unsigned int npts, unsigned char portidx);
unsigned int convertMhalBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo);
unsigned int convertMhalRgbBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo, MHalHDRType_e eHDR);
unsigned int convertMCUBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, unsigned char portidx);
int convertMCURgbBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, unsigned char portidx);
unsigned int convertFPSMaskToMCU(unsigned int mask);
void DrvVifFreeRtHdrBuf(struct BufPtr_t *pBuf);
BufPtr_t *DrvVifGetRtHdrBufHandle(void);
int DrvVif_DevSetConfig_BT656(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr);
inline int DrvVif_DevSetConfig_Parallel(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr);
int DrvVif_SensorReset(unsigned int nSNRPadID, unsigned int ePOL);
int DrvVif_SensorPdwn(unsigned int nSNRPadID, unsigned int ePOL);
int DrvVif_SetMclk(unsigned int nSNRPadID, unsigned char nOnOff, unsigned int nMclk);
int DrvVif_QueryMCLK(unsigned int nSNRPadID, unsigned int nMclk);
int DrvVif_FindNextDevID(unsigned int nDevID, unsigned int skip, unsigned int *outDevID, unsigned char *outPlaneID);
int DrvVif_DevSetConfig_MIPI(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);
int DrvVif_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);
int DrvVif_DevEnable(MHal_VIF_DEV u32VifDev);
int DrvVif_DevDisable(MHal_VIF_DEV u32VifDev);
int DrvVif_ChnSetConfig_BT656(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
int DrvVif_ChnSetConfig_Parallel(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
int DrvVif_ChnSetConfig_MIPI(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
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
int DrvVif_setChnFPSBitMask(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_FrameRate_e u32Chnfps, unsigned int *manualMask);
int DrvVif_setARMControlStatus(short unsigned int status);
int DrvVif_getMCUStatus(short unsigned int *status);
unsigned int DrvVif_changeMCUStatus(short unsigned int status);
unsigned int DrvVif_stopMCU(void);
unsigned int DrvVif_startMCU(void);
unsigned int DrvVif_pollingMCU(void);
unsigned int DrvVif_pauseMCU(void);
int DrvVif_CLK(void);
int DrvVif_PatGenCfg(VIF_CHANNEL_e ch, VifPatGenCfg_t *PatGenCfg);
int DrvVif_LineCnt0(VIF_CHANNEL_e ch, unsigned int linecnt);
inline int DrvVif_LineCnt1(VIF_CHANNEL_e ch, unsigned int linecnt);
int DrvVif_LineCountCfg(VIF_CHANNEL_e ch, unsigned int linecnt0, unsigned int linecnt1);
int DrvVif_ChannelEnable(VIF_CHANNEL_e ch, unsigned char ben);
int DrvVif_SetDefaultIntsMask(void);
int DrvVifSetChnBaseAddr(void);
int DrvVifSetDmaBaseAddr(void);
int DrvVif_MCULoadBin(void);
int DrvVif_DmaEnable(VIF_CHANNEL_e ch, unsigned char en);
int DrvVif_RawStore(VIF_CHANNEL_e ch, unsigned int uMiuBase, unsigned int ImgW, unsigned int ImgH);
int DrvVif_ContinueRawStore(VIF_CHANNEL_e ch, unsigned int uMiuBase, unsigned int ImgW, unsigned int ImgH, unsigned char bEn);
void DrvVif_SharedInputMaskInit(void);
void DrvVif_SharedInputMaskRelease(void);
static int DrvVif_SharedInputMaskCtrl(VIF_CHANNEL_e ch, unsigned int OnOff, VifInputMaskClient_e eClient);
int DrvVif_InputMask(unsigned int ch, unsigned int OnOff, VifInputMaskClient_e eClient);
int DrvVif_InputMaskFrameSync(unsigned int ch, unsigned int OnOff, VifInputMaskClient_e eClient);
int DrvVif_GetInputMask(unsigned int ch);
unsigned char DrvVif_TriggerMaskChange(void);
unsigned char DrvVif_ClearMaskChange(void);
unsigned char DrvVif_CheckMaskChange(void);
int DrvVif_CheckInputMask(unsigned int nPhyChn, unsigned int bMask);
int DrvVif_Reset(void);
int DrvVif_EnableInterrupt(VIF_CHANNEL_e ch, unsigned char en);
void DrvVif_SetDmaLineCntInt(VIF_CHANNEL_e ch, unsigned char en);
void DrvVif_SetDmaLineCnt(VIF_CHANNEL_e ch, short unsigned int cnt);
void DrvVif_SetVifFrameStartInt(short unsigned int ch_bitmask, unsigned char en);
int DrvVif_SetIOPad(unsigned int nSNRPadID, unsigned int eBusType, unsigned int nPara);
int DrvVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);
int DrvVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pHalInfo);

static unsigned char gTriggerMaskChange;

struct vif_drv_data vif_drv_ctx;

CamOsMutex_t mculock;

static VifRingBufShm_t gstRingBuf[4];
static unsigned char gVifInputMaskBitmap[2];
static CamOsMutex_t gShareMaskLock;

void DrvVif_CtxInit(void)
{
    vif_drv_ctx.intf_mode[0] = E_MHAL_VIF_MODE_MAX;
    vif_drv_ctx.work_mode[0] = E_MHAL_VIF_WORK_MODE_MAX;
    vif_drv_ctx.start_wait_mask_cond[0] = 0;
    CamOsTcondInit(vif_drv_ctx.wait_mask_cond);
    vif_drv_ctx.start_wait_mask_cond[1] = 0;
    CamOsTcondInit(vif_drv_ctx.wait_mask_cond + 1);
    *(u32 *)&vif_drv_ctx.meta_data[0].val = 0;
    *(u32 *)((char *)&vif_drv_ctx.meta_data[0].val + 4) = 0;
    *(u32 *)&vif_drv_ctx.meta_data[1].val = 0;
    *(u32 *)((char *)&vif_drv_ctx.meta_data[1].val + 4) = 0;
    *(u32 *)&vif_drv_ctx.meta_data[2].val = 0;
    *(u32 *)((char *)&vif_drv_ctx.meta_data[2].val + 4) = 0;
    *(u32 *)&vif_drv_ctx.meta_data[3].val = 0;
    *(u32 *)((char *)&vif_drv_ctx.meta_data[3].val + 4) = 0;
    __memzero(&vif_drv_ctx,0x18);
    __memzero(vif_drv_ctx.private_data,0x18);
    __memzero(gSwVifMask,8);
}

void DrvVif_Dev2SNRPadCtxInit(void)
{
    vif_drv_ctx.vif_dev2snrpad_map[0].snr_pad = 0;
    vif_drv_ctx.vif_dev2snrpad_map[1].snr_pad = 0;
    vif_drv_ctx.vif_dev2snrpad_map[0].plane_id = 0xff;
    vif_drv_ctx.vif_dev2snrpad_map[1].plane_id = 0xff;
    vif_drv_ctx.vif_dev2snrpad_map[2].snr_pad = 1;
    vif_drv_ctx.vif_dev2snrpad_map[2].plane_id = 0xff;
    vif_drv_ctx.use_default_dev2snrpad = 1;
}

void DrvVif_CtxDeInit(void)
{
    vif_drv_ctx.start_wait_mask_cond[0] = 0;
    CamOsTcondDeinit(vif_drv_ctx.wait_mask_cond);
    vif_drv_ctx.start_wait_mask_cond[1] = 0;
    CamOsTcondDeinit(vif_drv_ctx.wait_mask_cond + 1);
}

void DrvVif_SetMetaDataCnt(unsigned int nPhyChn, long long unsigned int counter)
{
    u8 local_14[4];

    if (HalVif_PhyChn2ChnID(nPhyChn,(u32 *)local_14) == 0)
    {
        *(int *)(vif_drv_ctx.meta_data + nPhyChn) = (int)counter;
        *(short *)((int)vif_drv_ctx.meta_data + nPhyChn * 8 + 4) = (short)(counter >> 0x20);
        *(u8 *)((int)vif_drv_ctx.meta_data + nPhyChn * 8 + 7) = local_14[0];
    }
}

long long unsigned int DrvVif_GetSensorFrmCnt64(unsigned int u32VifChn)
{
    u32 uVar2;
    u32 uVar3;
    u32 local_c;

    if (HalVif_ChnID2PhyChn(u32VifChn,&local_c) == 0)
    {
        uVar2 = *(u32 *)(vif_drv_ctx.meta_data + local_c);
        uVar3 = (u32)*(u16 *)((int)vif_drv_ctx.meta_data + local_c * 8 + 4);
    }
    else
    {
        VIFLOG(VIF_LOG_LV_ERR, "VifChn over range.\n");
        uVar2 = 0xffffffff;
        uVar3 = 0xffffffff;
    }
    return (((u64)(uVar3) << 32) | (uVar2));
}

unsigned char DrvVif_SetUseDefaultPadMap(unsigned char u8UseDefault)
{
    vif_drv_ctx.use_default_dev2snrpad = u8UseDefault;
    return 0;
}

unsigned char DrvVif_IsUseDefaultPadMap(void)
{
    return vif_drv_ctx.use_default_dev2snrpad;
}

unsigned char DrvVif_SetDev2SNRPadMap(unsigned char u8DevID, unsigned char u8SNRPadID, unsigned char u8PlaneID)
{
    if (VIFLogGetEn() & 8)
    {
        CamOsPrintf("[%s] VIFDevMap Dev[%d] = SensorPad[%d], plane %d\n", __FUNCTION__, u8DevID, u8SNRPadID, u8PlaneID);
    }
    if (u8DevID >= 4)
        return 0xfe;

    vif_drv_ctx.vif_dev2snrpad_map[u8DevID].snr_pad = u8SNRPadID;
    vif_drv_ctx.vif_dev2snrpad_map[u8DevID].plane_id = u8PlaneID;
    return 0;
}

unsigned int DrvVif_GetDev2SNRPadID(unsigned char u8DevID, unsigned char *u8SNRPadID, unsigned char *u8PlaneID)
{
    u8 uVar1;
    u32 uVar2;

    uVar2 = (u32)u8DevID;
    if (uVar2 < 4)
    {
        uVar1 = vif_drv_ctx.vif_dev2snrpad_map[uVar2].snr_pad;
        *u8SNRPadID = uVar1;
        if (uVar1 != 0xff)
        {
            *u8PlaneID = vif_drv_ctx.vif_dev2snrpad_map[uVar2].plane_id;
            return 0;
        }
        *u8PlaneID = 0xff;
    }
    return 0xfffffffe;
}

unsigned int DrvVif_ChnID2DevID(unsigned int nChnID)
{
    u32 nDevID;

    if (HalVif_ChnID2DevID(nChnID, &nDevID) != 0)
        return 0;
    return nDevID;
}

int DrvVif_SNRPad2DevID(unsigned char u8SNRPadID, unsigned char *u8DevID, unsigned char *u8PlaneID)
{
    int iVar1;

    iVar1 = 0;
    do
    {
        if (vif_drv_ctx.vif_dev2snrpad_map[iVar1].snr_pad == u8SNRPadID)
        {
            *u8DevID = (u8)iVar1;
            if (u8PlaneID != NULL)
            {
                *u8PlaneID = vif_drv_ctx.vif_dev2snrpad_map[iVar1].plane_id;
            }
            return 0;
        }
        iVar1 = iVar1 + 1;
    } while (iVar1 != 4);
    *u8DevID = 0xff;
    if (u8PlaneID != NULL)
    {
        *u8PlaneID = 0xff;
    }
    return -1;
}

int DrvVif_Dev2ChnID(unsigned char u8DevID, unsigned char *u8ChnID)
{
    u32 nChnID;

    if (HalVif_DevID2ChnID(u8DevID, &nChnID) != 0)
        return -1;
    *u8ChnID = nChnID;
    return 0;
}

unsigned char DrvVif_GetStartWaitCond(unsigned int nPhyChn, unsigned int nID)
{
    if (nID == 0)
    {
        return vif_drv_ctx.start_wait_mask_cond[nPhyChn];
    }
    return 0;
}

void DrvVif_SetStartWaitCond(unsigned int nPhyChn, unsigned int nID, unsigned char nVal)
{
    if (nID == 0)
    {
        vif_drv_ctx.start_wait_mask_cond[nPhyChn] = nVal;
    }
}

CamOsTcond_t *DrvVif_GetWaitCond(unsigned int nPhyChn, unsigned int nID)
{
    if (nID == 0)
        return &vif_drv_ctx.wait_mask_cond[nPhyChn];

    return NULL;
}

void DrvVif_RegisterFrameStartCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData)
{
    vif_drv_ctx.vif_callback[ch][E_VIF_EVENT_FRAME_START] = CallBack;
    vif_drv_ctx.private_data[ch][E_VIF_EVENT_FRAME_START] = pPrivateData;
}

inline void DrvVif_RegisterLineCntCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData)
{
    vif_drv_ctx.vif_callback[ch][1] = CallBack;
    vif_drv_ctx.private_data[ch][1] = pPrivateData;
}

void DrvVif_RegisterLineCntCbTest(VIF_CHANNEL_e ch, void *CallBack)
{
    vif_drv_ctx.vif_callback_test[ch][1] = CallBack;
}

int DrvVif_GetFillingRingBufElm(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u32 mcu_chn = u32VifChn + (u32ChnPort > 0 ? 2 : 0);
    u8 p_ridx = SHM_Ring[mcu_chn].nReadIdx;

    if (SHM_Ring[mcu_chn].data[p_ridx].nStatus != E_VIF_BUF_FILLING)
        return -1;
    convertMCUBuffElmtoMhal(&SHM_Ring[mcu_chn].data[p_ridx], ptFbInfo, mcu_chn);
    return 0;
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

void DrvVif_DoDmaLineCntCb(VIF_CHANNEL_e ch)
{
    MHal_VIF_EventCallback_fp cb = vif_drv_ctx.vif_callback[ch][1];
    void *private_data = vif_drv_ctx.private_data[ch][1];
    MHal_VIF_RingBufElm_t *buf = &vif_drv_ctx.ring_buf[ch];
    void (*cb_test)(void);

    if (cb)
    {
        if (DrvVif_GetFillingRingBufElm(ch, 0, buf) != 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "Get filling RingBufElm fail \n");
            buf = NULL;
        }
        else
        {
            vif_drv_ctx.meta_data[ch].channel = ch;
            vif_drv_ctx.meta_data[ch].counter++;
            vif_drv_ctx.ring_buf[ch].u64MetaInfo = vif_drv_ctx.meta_data[ch].val;
        }
        cb(ch, E_VIF_EVENT_LINE_COUNT_HIT0, buf, private_data);
    }
    cb_test = vif_drv_ctx.vif_callback_test[ch][1];
    if (cb_test)
        cb_test();
}

int DrvVif_RegisterFrameEndCb(VIF_CHANNEL_e ch, void *CallBack, unsigned int param, void *pPrivateData)
{
    s32 ret = 0;

    vif_drv_ctx.vif_callback[ch][2] = CallBack;
    vif_drv_ctx.private_data[ch][2] = pPrivateData;
    return ret;
}

inline void DrvVif_SetIntfMode(MHal_VIF_DEV u32VifDev, MHal_VIF_IntfMode_e mode)
{
    vif_drv_ctx.intf_mode[u32VifDev] = mode;
}

inline MHal_VIF_IntfMode_e DrvVif_GetIntfMode(MHal_VIF_DEV u32VifDev)
{
    return vif_drv_ctx.intf_mode[u32VifDev];
}

inline void DrvVif_SetWorkMode(MHal_VIF_DEV u32VifDev, MHal_VIF_WorkMode_e mode)
{
    vif_drv_ctx.work_mode[u32VifDev] = mode;
}

inline MHal_VIF_WorkMode_e DrvVif_GetWorkMode(MHal_VIF_DEV u32VifDev)
{
    return vif_drv_ctx.work_mode[u32VifDev];
}

inline void DrvVif_SetHdrMode(MHal_VIF_DEV u32VifDev, MHalHDRType_e mode)
{
    vif_drv_ctx.hdr_mode[u32VifDev] = mode;
}

inline MHalHDRType_e DrvVif_GetHdrMode(MHal_VIF_DEV u32VifDev)
{
    return vif_drv_ctx.hdr_mode[u32VifDev];
}

void DrvVif_SetMemAllocator(MHalAllocPhyMem_t *pstAlloc)
{
    if (!pstAlloc)
    {
        memset(&vif_drv_ctx.stMemAlloc, 0, sizeof(MHalAllocPhyMem_t));
    }
    else
        vif_drv_ctx.stMemAlloc = *pstAlloc;
}

inline MHalAllocPhyMem_t *DrvVif_GetMemAllocator(void)
{
    return &vif_drv_ctx.stMemAlloc;
}

int initialSHMRing(VifRingBufShm_t **ringbuf)
{
    u32 uVar2;
    int iVar3;
    int iVar5;

    SHM_Ring = gstRingBuf;
    uVar2 = VIFLogGetEn();
    if ((int)(uVar2 << 0x1c) < 0)
    {
        CamOsPrintf("==========!!!!!!!!!!!=============Ptr = %p, sizeof framebuf = %d  size of ringbuf = %d\n" ,SHM_Ring,0x3c,0x204);
    }
    if (SHM_Ring != NULL)
    {
        *ringbuf = SHM_Ring;
        __memzero(SHM_Ring,0x810);
        __memzero(vif_npts,0x40);
        for (iVar5 = 0; iVar5 < 4; iVar5++)
        {
            SHM_Ring[iVar5].nReadIdx = 0;
            SHM_Ring[iVar5].nWriteIdx = 0;
            SHM_Ring[iVar5].nFrameStartCnt = 0;
            SHM_Ring[iVar5].nFrameDoneCnt = 0;
            SHM_Ring[iVar5].nFrameDoneSubCnt = 0;
            SHM_Ring[iVar5].nDropFrameCnt = 0;
            SHM_Ring[iVar5].nFPS_bitMap = 0xffffffff;
            for (iVar3 = 0; iVar3 < 8; iVar3++)
                SHM_Ring[iVar5].data[iVar3].nStatus = E_VIF_BUF_INVALID;
        }
        CamOsMutexInit(&mculock);
        return 0;
    }
    return -1;
}

int unInitialSHMRing(void)
{
    __memzero(SHM_Ring,0x810);
    __memzero(vif_npts,0x40);
    SHM_Ring = NULL;
    CamOsMutexDestroy(&mculock);
    return 0;
}

int resetSHMRingByChnID(unsigned int u32VifChn)
{
    VifRingBufShm_t *pVVar1;
    u32 local_c;

    if (HalVif_ChnID2PhyChn(u32VifChn,&local_c) == 0)
    {
        SHM_Ring[local_c].nReadIdx = 0;
        SHM_Ring[local_c].nWriteIdx = 0;
        SHM_Ring[local_c].pre_nReadIdx = 0;
        pVVar1 = SHM_Ring;
        SHM_Ring[local_c].nFrameStartCnt = 0;
        pVVar1[local_c].nFrameDoneCnt = 0;
        pVVar1[local_c].nFrameDoneSubCnt = 0;
        pVVar1[local_c].nDropFrameCnt = 0;
        pVVar1[local_c].nFPS_bitMap = 0xffffffff;
        pVVar1[local_c].data[0].nStatus = 3;
        pVVar1[local_c].data[1].nStatus = 3;
        pVVar1[local_c].data[2].nStatus = 3;
        pVVar1[local_c].data[3].nStatus = 3;
        pVVar1[local_c].data[4].nStatus = 3;
        pVVar1[local_c].data[5].nStatus = 3;
        pVVar1[local_c].data[6].nStatus = 3;
        pVVar1[local_c].data[7].nStatus = 3;
        return 0;
    }
    return -1;
}

long long unsigned int GetTimerCnt64(unsigned int npts, unsigned char portidx)
{
    u32 count;

    count = (npts < vif_npts[portidx].prev_count) ? (0xFFFFFFFF - vif_npts[portidx].prev_count) + npts : npts - vif_npts[portidx].prev_count;
    vif_npts[portidx].prev_count = npts;
    vif_npts[portidx].count64 += count;
    return vif_npts[portidx].count64;
}

unsigned int GetTimerCnt32(unsigned int npts, unsigned char portidx)
{
    u64 val;
    u64 r;

    val = GetTimerCnt64(npts, portidx);
    return CamOsMathDivU64(val, 12, &r);
}

unsigned int convertMhalBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo)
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

unsigned int convertMhalRgbBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo, MHalHDRType_e eHDR)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;

    mcu->nPhyBufAddrY_H = *(u32 *)((int)ptFbInfo->u64PhyAddr + 4);
    mcu->nPhyBufAddrY_L = ptFbInfo->u64PhyAddr[0];
    mcu->nPhyBufAddrC_H = 0;
    mcu->nPhyBufAddrC_L = 0;
    mcu->PitchY = (u16)((ptFbInfo->u32Stride[0] << 0xc) >> 0x10);
    mcu->PitchC = 0;
    mcu->nCropX = ptFbInfo->nCropX;
    mcu->nCropY = ptFbInfo->nCropY;
    mcu->nCropW = ptFbInfo->nCropW;
    mcu->nCropH = ptFbInfo->nCropH;
    mcu->nHeightY = mcu->nCropH;
    mcu->nHeightC = 0;
    uVar2 = *(u32 *)((int)&ptFbInfo->nPTS + 4);
    *(int *)&mcu->nPTS = (int)ptFbInfo->nPTS;
    *(u32 *)((int)&mcu->nPTS + 4) = uVar2;
    mcu->nMiPriv = ptFbInfo->nMiPriv;
    mcu->nStatus = (s8)ptFbInfo->nStatus;
    mcu->tag = 0;
    if (eHDR - E_MHAL_HDR_TYPE_VC < 2)
    {
        unsigned long long u64Buf2PhysAddr = ptFbInfo->u64PhyAddr[0] + ptFbInfo->u32Stride[0] * ptFbInfo->nCropH;

        mcu->nPhyBufAddrC_H = (u32)(u64Buf2PhysAddr >> 32);
        mcu->nPhyBufAddrC_L = (u32)u64Buf2PhysAddr;
        mcu->tag = mcu->tag | 0x80;
    }
    return 0;
}

unsigned int convertMCUBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, unsigned char portidx)
{
    u64 tmp;

    tmp = mcu->nPhyBufAddrY_H;
    element->u64PhyAddr[0] = (tmp << 32) | (mcu->nPhyBufAddrY_L << 5);
    tmp = mcu->nPhyBufAddrC_H;
    element->u64PhyAddr[1] = (tmp << 32) | (mcu->nPhyBufAddrC_L << 5);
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

int convertMCURgbBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, unsigned char portidx)
{
    unsigned int nVifChn;
    unsigned int nPhyChn = portidx;

    if (nPhyChn >= 2)
        nPhyChn -= 2;
    if (HalVif_PhyChn2ChnID(nPhyChn, &nVifChn))
        return -1;
    element->u64PhyAddr[0] = mcu->nPhyBufAddrY_L;
    element->u64PhyAddr[1] = 0;
    element->u32Stride[0]  = mcu->PitchY << 4;
    element->u32Stride[1]  = 0;
    element->nCropX        = mcu->nCropX;
    element->nCropY        = mcu->nCropY;
    element->nCropW        = mcu->nCropW;
    element->nCropH        = mcu->nCropH;
    element->nMiPriv       = mcu->nMiPriv;
    element->nStatus       = mcu->nStatus;
    element->nPTS          = mcu->nPTS;
    element->eFieldType    = E_MHAL_FIELDTYPE_NONE;
    element->u64MetaInfo   = mcu->nFrameID + ((unsigned long long)nVifChn << 56);
    return 0;
}

unsigned int convertFPSMaskToMCU(unsigned int mask)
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
    vif_drv_ctx.stMemAlloc.free(pBuf->pBuf);
}

BufPtr_t *DrvVifGetRtHdrBufHandle(void)
{
    return vif_drv_ctx.pRtHdrHandle;
}

int DrvVif_DevSetConfig_BT656(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    u32 nGroup;
    MHal_VIF_WorkMode_e MVar2;
    MHal_VIF_DevCfg_t *pMVar3;

    pMVar3 = pstDevAttr;
    if (VIFLogGetEn() & 0x8)
    {
        MVar2 = pstDevAttr->eWorkMode;
        CamOsPrintf("[%s] group %d eIntfMode %d eWorkMode %d\n", __FUNCTION__, u32VifDev, pstDevAttr->eIntfMode, MVar2);
    }
    if (u32VifDev == 0)
    {
        if (pstDevAttr->eWorkMode != E_MHAL_VIF_WORK_MODE_1MULTIPLEX)
        {
            if (pstDevAttr->eWorkMode != E_MHAL_VIF_WORK_MODE_2MULTIPLEX)
                return 0;
            if (pstDevAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
            {
                HalVif_BT656SE2MX(0);
                return 0;
            }
            if (pstDevAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
            {
                HalVif_BT656DE2MX(0);
                return 0;
            }
        }
        else if (pstDevAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
        {
            nGroup = 0;
            HalVif_BT656SE1MX(nGroup);
            return 0;
        }
    }
    else
    {
        if (u32VifDev != 2)
            return 0;
        if (pstDevAttr->eWorkMode != E_MHAL_VIF_WORK_MODE_1MULTIPLEX)
            return 0;
        if (pstDevAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_SINGLE_UP)
        {
            nGroup = 1;
            HalVif_BT656SE1MX(nGroup);
            return 0;
        }
        if (pstDevAttr->eClkEdge == E_MHAL_VIF_CLK_EDGE_DOUBLE)
            return 0;
    }
    VIFLOG(VIF_LOG_LV_INFO, "[%s] dev %d VIF clk edge not support %d\n",__FUNCTION__,u32VifDev, pstDevAttr->eClkEdge);
    return 0;
}

inline int DrvVif_DevSetConfig_Parallel(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr)
{
    return 0;
}

int DrvVif_SensorReset(unsigned int nSNRPadID, unsigned int ePOL)
{
    u32 nChn;

    if (HalVif_GetChnBySNRPadID(nSNRPadID, &nChn) != 0)
        return -1;
    HalVif_SensorReset(nChn, !ePOL);
    return 0;
}

int DrvVif_SensorPdwn(unsigned int nSNRPadID, unsigned int ePOL)
{
    u32 nChn;

    if (HalVif_GetChnBySNRPadID(nSNRPadID, &nChn) != 0)
        return -1;
    HalVif_SensorPowerDown(nChn, !ePOL);
    return 0;
}

int DrvVif_SetMclk(unsigned int nSNRPadID, unsigned char nOnOff, unsigned int nMclk)
{
    if (!nOnOff)
        nMclk = 0;
    HalVif_SetMCLK(nSNRPadID, !nOnOff, nMclk);
    return 0;
}

int DrvVif_QueryMCLK(unsigned int nSNRPadID, unsigned int nMclk)
{
    return HalVif_QueryMCLK(nSNRPadID, nMclk);
}

int DrvVif_FindNextDevID(unsigned int nDevID, unsigned int skip, unsigned int *outDevID, unsigned char *outPlaneID)
{
    u32 uVar1;
    int iVar2;
    u32 uStack_1c;

    if (nDevID < 4)
    {
        uStack_1c = skip;
        DrvVif_GetDev2SNRPadID ((u8)nDevID,(u8 *)((int)&uStack_1c + 1),(u8 *)((int)&uStack_1c + 3));
        if (*(u8 *)((char *)&uStack_1c + 1) == 0xff)
        {
            uVar1 = VIFLogGetEn();
            if ((int)(uVar1 << 0x1c) < 0)
            {
                CamOsPrintf("[%s] No Sensor mapping to this device ID %d\n",__FUNCTION__,nDevID);
            }
        }
        else
        {
            uVar1 = 0;
            do
            {
                if (uVar1 != nDevID)
                {
                    DrvVif_GetDev2SNRPadID ((u8)uVar1,(u8 *)((int)&uStack_1c + 2),(u8 *)((int)&uStack_1c + 3));
                    if (*(u8 *)((char *)&uStack_1c + 2) == *(u8 *)((char *)&uStack_1c + 1))
                    {
                        *outDevID = uVar1;
                        *outPlaneID = *(u8 *)((char *)&uStack_1c + 3);
                        if (skip == 0)
                        {
                            return 0;
                        }
                        skip = skip - 1;
                    }
                }
                uVar1 = uVar1 + 1;
            } while (uVar1 != 4);
        }
        iVar2 = -1;
    }
    else
    {
        iVar2 = -2;
    }
    return iVar2;
}

int DrvVif_DevSetConfig_MIPI(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc)
{
    s32 ret = 0;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] DevID %d eIntfMode %d eWorkMode %d eHDRMode %d\n", __FUNCTION__, u32VifDev, pstDevAttr->eIntfMode,
           pstDevAttr->eWorkMode, pstDevAttr->eHDRMode);

    switch (pstDevAttr->eHDRMode)
    {
        case E_MHAL_HDR_TYPE_OFF:
        case E_MHAL_HDR_TYPE_EMBEDDED:
            break;
        case E_MHAL_HDR_TYPE_VC:
        case E_MHAL_HDR_TYPE_DOL:
        case E_MHAL_HDR_TYPE_LI:
            if (u32VifDev == 0)
                DrvVif_SetMemAllocator(pstAlloc);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid interface mode for mipi sensor.");
            ret = -1;
            break;
    }
    return ret;
}

int DrvVif_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    MHal_VIF_Polar_e MVar4;
    MHal_VIF_SyncAttr_t *pMVar5;
    MHal_VIF_Polar_e *pMVar6;
    MHal_VIF_SyncAttr_t *pMVar7;
    int iVar8;
    u8 nextPlaneID;
    u32 nextDevID;

    nextDevID = (u32)pstDevAttr;
    switch(pstDevAttr->eIntfMode)
    {
        case E_MHAL_VIF_MODE_BT656:
        case E_MHAL_VIF_MODE_BT1120_STANDARD:
        case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
        iVar8 = DrvVif_DevSetConfig_BT656(u32VifDev,pstDevAttr);
        vif_drv_ctx.intf_mode[u32VifDev] = pstDevAttr->eIntfMode;
        vif_drv_ctx.work_mode[u32VifDev] = pstDevAttr->eWorkMode;
        break;
        case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
        vif_drv_ctx.intf_mode[u32VifDev] = E_MHAL_VIF_MODE_DIGITAL_CAMERA;
        vif_drv_ctx.work_mode[u32VifDev] = pstDevAttr->eWorkMode;
        pMVar7 = vif_drv_ctx.tSyncAttr + u32VifDev;
        pMVar5 = &pstDevAttr->tSyncAttr;
        do
        {
            pMVar6 = &pMVar5->ePclkPolarity;
            MVar4 = pMVar5->eHsyncPolarity;
            pMVar7->eVsyncPolarity = pMVar5->eVsyncPolarity;
            pMVar7->eHsyncPolarity = MVar4;
            pMVar7 = (MHal_VIF_SyncAttr_t *)&pMVar7->ePclkPolarity;
            pMVar5 = (MHal_VIF_SyncAttr_t *)pMVar6;
        } while ((MHal_VIF_DevCfg_t *)pMVar6 != pstDevAttr + 1);
        iVar8 = 0;
        break;
        case E_MHAL_VIF_MODE_MIPI:
        iVar8 = DrvVif_DevSetConfig_MIPI(u32VifDev,pstDevAttr,pstAlloc);
        vif_drv_ctx.intf_mode[u32VifDev] = pstDevAttr->eIntfMode;
        vif_drv_ctx.work_mode[u32VifDev] = pstDevAttr->eWorkMode;
        vif_drv_ctx.hdr_mode[u32VifDev] = pstDevAttr->eHDRMode;
        break;
        default:
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
        {
            CamOsPrintf("Invaild device interface mode\n");
        }
        iVar8 = -1;
    }
    if ((pstDevAttr->eHDRMode - E_MHAL_HDR_TYPE_VC < 2) || (pstDevAttr->eHDRMode == E_MHAL_HDR_TYPE_LI))
    {
        uVar1 = 0;
        do
        {
            iVar2 = DrvVif_FindNextDevID(u32VifDev,uVar1,&nextDevID,&nextPlaneID);
            if (iVar2 != 0)
            {
                return iVar8;
            }
            uVar3 = VIFLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                CamOsPrintf("[%s] Device ID %d also mapping to Same Sensor ID with Plane ID %d\n", __FUNCTION__,nextDevID,nextPlaneID);
            }
            uVar1 = uVar1 + 1;
            vif_drv_ctx.intf_mode[nextDevID] = pstDevAttr->eIntfMode;
            vif_drv_ctx.work_mode[nextDevID] = pstDevAttr->eWorkMode;
            vif_drv_ctx.hdr_mode[nextDevID] = pstDevAttr->eHDRMode;
        } while (uVar1 != 4);
    }
    return iVar8;
}

int DrvVif_DevEnable(MHal_VIF_DEV u32VifDev)
{
    s32 sVar2;

    if (vif_drv_ctx.intf_mode[u32VifDev] < E_MHAL_VIF_MODE_MAX)
    {
        sVar2 = 0;
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]Invaild device interface mode\n");
        sVar2 = -1;
    }
    return sVar2;
}

int DrvVif_DevDisable(MHal_VIF_DEV u32VifDev)
{
    return 0;
}

int DrvVif_ChnSetConfig_BT656(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    int iVar4;
    ISP_DRV_HANDLE pvVar5;
    ISP_DATAPRECISION in_prec;
    VIF_CHANNEL_e local_1c;

    uVar3 = VIFLogGetEn();
    if ((int)(uVar3 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] u32VifChn %d \n",__FUNCTION__,u32VifChn);
    }
    iVar4 = HalVif_ChnID2PhyChn(u32VifChn,&local_1c);
    if (iVar4 != 0)
    {
        return -1;
    }
    uVar1 = (pstAttr->stCapRect).u16Width;
    uVar2 = (pstAttr->stCapRect).u16Height;
    HalVif_SensorSWReset(local_1c,VIF_ENABLE);
    HalVif_IFStatusReset(local_1c,VIF_DISABLE);
    HalVif_HDRen(local_1c,VIF_DISABLE);
    HalVif_HDRSelect(local_1c,VIF_HDR_VC0);
    HalVif_SelectSource(local_1c,VIF_CH_SRC_BT656);
    HalVif_BT656InputSelect(local_1c,0);
    HalVif_SensorFormatLeftSht(local_1c,VIF_DISABLE);
    HalVif_SensorBitSwap(local_1c,VIF_DISABLE);
    HalVif_SensorHsyncPolarityBt656(local_1c,VIF_SENSOR_POLARITY_LOW_ACTIVE);
    HalVif_SensorVsyncPolarityBt656(local_1c,VIF_SENSOR_POLARITY_LOW_ACTIVE);
    HalVif_SensorFormat(local_1c,VIF_SENSOR_FORMAT_16BIT);
    HalVif_SensorRgbIn(local_1c,VIF_SENSOR_INPUT_FORMAT_YUV422);
    HalVif_SensorHsDly(local_1c,VIF_SENSOR_HS_FALLING_EDGE);
    HalVif_SensorFormatExtMode(local_1c,VIF_SENSOR_BIT_MODE_1);
    HalVif_BT656ChannelDetectEnable(local_1c,VIF_ENABLE);
    HalVif_BT656VSDelay(local_1c,VIF_BT656_VSYNC_DELAY_BT656);
    HalVif_BT656HorizontalCropSize(local_1c,0xffff);
    HalVif_Crop(local_1c,(u32)(pstAttr->stCapRect).u16X,(u32)(pstAttr->stCapRect).u16Y, (u32)(pstAttr->stCapRect).u16Width,(u32)(pstAttr->stCapRect).u16Height);
    HalVif_CropEnable(local_1c,VIF_ENABLE);
    if (pstAttr->u32DmaFbcEnable == 0)
    {
        switch(pstAttr->eDataPrec)
        {
            case E_MHAL_DATA_PRECISION_8BPP:
            pvVar5 = DrvVifIsp_GetHandle();
            in_prec = ISP_DATAPRECISION_8;
            break;
            case E_MHAL_DATA_PRECISION_10BPP:
            pvVar5 = DrvVifIsp_GetHandle();
            in_prec = ISP_DATAPRECISION_10;
            break;
            case E_MHAL_DATA_PRECISION_12BPP:
            pvVar5 = DrvVifIsp_GetHandle();
            in_prec = ISP_DATAPRECISION_12;
            break;
            default:
            uVar3 = VIFLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                CamOsPrintf("Sensor data precision error %d\n",pstAttr->eDataPrec);
            }
            goto LAB_00048694;
            case E_MHAL_DATA_PRECISION_16BPP:
            pvVar5 = DrvVifIsp_GetHandle();
            in_prec = ISP_DATAPRECISION_16;
        }
    }
    else
    {
        pvVar5 = DrvVifIsp_GetHandle();
        DrvVifIsp_DMA_CompressEnable(pvVar5,1);
        pvVar5 = DrvVifIsp_GetHandle();
        DrvVifIsp_DMA_FbcEnable(pvVar5,local_1c,1);
        pvVar5 = DrvVifIsp_GetHandle();
        in_prec = ISP_DATAPRECISION_FBC_12;
    }
    DrvVifIsp_WDMAConfig(pvVar5,local_1c,(u32)uVar1,(u32)uVar2,in_prec,0);
LAB_00048694:
    DrvVif_setChnFPSBitMask(u32VifChn,0,pstAttr->eFrameRate,NULL);
    return 0;
}

int DrvVif_ChnSetConfig_Parallel(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr)
{
    u32 uVar2;
    ISP_DRV_HANDLE pvVar3;
    MHal_VIF_WorkMode_e MVar4;
    VIF_SENSOR_FORMAT_e format;
    ISP_DATAPRECISION in_prec;
    u32 height;
    u32 crop_start;
    u32 crop_start_00;
    u8 bStack_32;
    u8 nPlane;
    u32 local_30;
    VIF_CHANNEL_e local_2c;

    if (HalVif_ChnID2DevID(u32VifChn,&local_30) == 0 && HalVif_ChnID2PhyChn(u32VifChn,&local_2c) == 0)
    {
        MVar4 = vif_drv_ctx.work_mode[local_30];
        VIFLOG(VIF_LOG_LV_INFO, "[%s] phy chn=%d, W=%d, H=%d\n",__FUNCTION__,local_2c, (pstAttr->stCapRect).u16Width,(pstAttr->stCapRect).u16Height);
    
        uVar2 = (pstAttr->stCapRect).u16Width;
        height = (pstAttr->stCapRect).u16Height;
        crop_start_00 = (pstAttr->stCapRect).u16X;
        crop_start = (pstAttr->stCapRect).u16Y;
        switch (pstAttr->eDataPrec)
        {
            case E_MHAL_DATA_PRECISION_8BPP:
            format = VIF_SENSOR_FORMAT_8BIT;
            break;
        case E_MHAL_DATA_PRECISION_10BPP:
            format = VIF_SENSOR_FORMAT_10BIT;
            break;
            case E_MHAL_DATA_PRECISION_12BPP:
                format = VIF_SENSOR_FORMAT_12BIT;
                break;
            case E_MHAL_DATA_PRECISION_16BPP:
                format = VIF_SENSOR_FORMAT_16BIT;
                break;
            default:
                VIFLOG(VIF_LOG_LV_ERR, "Sensor data precision error %d\n",pstAttr->eDataPrec);
                return -1;
        }
        HalVif_HDRen(local_2c,VIF_DISABLE);
        HalVif_HDRSelect(local_2c,VIF_HDR_VC0);
        HalVif_SensorFormat(local_2c,format);
        HalVif_SensorRgbIn(local_2c,VIF_SENSOR_INPUT_FORMAT_RGB);
        HalVif_SensorFormatExtMode(local_2c,VIF_SENSOR_BIT_MODE_0);
        HalVif_SensorHsyncPolarity(local_2c,vif_drv_ctx.tSyncAttr[local_30].eHsyncPolarity);
        HalVif_SensorVsyncPolarity(local_2c,vif_drv_ctx.tSyncAttr[local_30].eVsyncPolarity);
        HalVif_PixCropStart(local_2c,crop_start_00);
        HalVif_PixCropEnd(local_2c,(uVar2 + crop_start_00) - 1);
        HalVif_LineCropStart(local_2c,crop_start);
        HalVif_LineCropEnd(local_2c,(height + crop_start) - 1);
        HalVif_CropEnable(local_2c,VIF_ENABLE);
        DrvVif_GetDev2SNRPadID(local_30,&bStack_32,&nPlane);
        HalVif_SelectSource(local_2c,bStack_32 + VIF_CH_SRC_PARALLEL_SENSOR_0);
        HalVif_ParallelPclkSrc(bStack_32,local_2c);
        if (MVar4 != E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
            return 0;
        if (pstAttr->u32DmaFbcEnable != 0)
        {
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_DMA_CompressEnable(pvVar3,1);
            pvVar3 = DrvVifIsp_GetHandle();
            DrvVifIsp_DMA_FbcEnable(pvVar3,local_2c,1);
            pvVar3 = DrvVifIsp_GetHandle();
            in_prec = ISP_DATAPRECISION_FBC_12;
        }
        else
        {
            switch (pstAttr->eDataPrec)
            {
                case E_MHAL_DATA_PRECISION_8BPP:
                    pvVar3 = DrvVifIsp_GetHandle();
                    in_prec = ISP_DATAPRECISION_8;
                    break;
                case E_MHAL_DATA_PRECISION_10BPP:
                    pvVar3 = DrvVifIsp_GetHandle();
                    in_prec = ISP_DATAPRECISION_10;
                    break;
                case E_MHAL_DATA_PRECISION_12BPP:
                    pvVar3 = DrvVifIsp_GetHandle();
                    in_prec = ISP_DATAPRECISION_12;
                    break;
                case E_MHAL_DATA_PRECISION_16BPP:
                    pvVar3 = DrvVifIsp_GetHandle();
                    in_prec = ISP_DATAPRECISION_16;
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "Sensor data precision error %d\n",pstAttr->eDataPrec);
                    DrvVif_setChnFPSBitMask(u32VifChn,0,pstAttr->eFrameRate,NULL);
                    return 0;
            }
        }
        DrvVifIsp_WDMAConfig(pvVar3,local_2c,uVar2,height,in_prec,0);
        DrvVif_setChnFPSBitMask(u32VifChn,0,pstAttr->eFrameRate,NULL);
        return 0;
    }
    return -1;
}

int DrvVif_ChnSetConfig_MIPI(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr)
{
    s32 sVar1;
    u32 uVar2;
    char *pcVar3;
    ISP_DRV_HANDLE pvVar4;
    VIF_HDR_SOURCE_e src;
    char *pcVar5;
    MHal_VIF_WorkMode_e MVar6;
    MHalHDRType_e MVar7;
    u32 uVar8;
    ISP_DATAPRECISION IVar9;
    u32 width;
    VIF_SENSOR_INPUT_FORMAT_e format;
    u32 uVar10;
    VIF_SENSOR_INPUT_FORMAT_e format_00;
    u32 crop_end;
    u32 crop_start;
    u8 bStack_3e;
    u8 local_3d;
    u32 local_3c;
    VIF_CHANNEL_e local_38;
    u32 uStack_34;
    u32 uStack_30;
    VIF_CHANNEL_e aVStack_2c[2];

    sVar1 = HalVif_ChnID2DevID(u32VifChn,&local_3c);
    if (sVar1 != 0)
        return -1;
    sVar1 = HalVif_ChnID2PhyChn(u32VifChn,&local_38);
    if (sVar1 != 0)
        return -1;
    MVar6 = vif_drv_ctx.work_mode[local_3c];
    MVar7 = vif_drv_ctx.hdr_mode[local_3c];
    DrvVif_GetDev2SNRPadID((u8)local_3c,&bStack_3e,&local_3d);
    VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_ChnSetConfig_MIPI] nDevID %d, work %d, chn %d hdr_mode:%d,nPlane:%x\n", local_3c,MVar6,u32VifChn,MVar7,local_3d);
    VIFLOG(VIF_LOG_LV_INFO, "[%s]phy chn=%d, W=%d, H=%d\n",__FUNCTION__,local_38, (pstAttr->stCapRect).u16Width,(pstAttr->stCapRect).u16Height);

    width = (u32)(pstAttr->stCapRect).u16Width;
    uVar2 = (u32)(pstAttr->stCapRect).u16Height;
    crop_start = (u32)(pstAttr->stCapRect).u16X;
    uVar10 = (u32)(pstAttr->stCapRect).u16Y;
    switch (pstAttr->eDataPrec)
    {
        case 0:
            format = 0;
            break;
        case 1:
            format = 1;
            break;
        case 2:
            format = 3;
            break;
        case 3:
            HalVif_SensorFormatLeftSht(local_38,VIF_ENABLE);
        case 4:
            format = 2;
            break;
        default:
            uVar2 = VIFLogGetEn();
            if (!(uVar2 & 0x2))
                return -1;
            pcVar5 = (char *)pstAttr->eDataPrec;
            pcVar3 = "Sensor data precision error %d\n";
            goto LAB_00051b1e;
    }
    if (local_3d == 0xff)
    {
        HalVif_HDRen(local_38,VIF_DISABLE);
        src = VIF_HDR_VC0;
    }
    else
    {
        HalVif_HDRen(local_38,VIF_ENABLE);
        src = (VIF_HDR_SOURCE_e)local_3d;
    }
    HalVif_HDRSelect(local_38,src);
    format_00 = (pstAttr->ePixFormat != E_MHAL_PIXEL_FRAME_YUV422_YUYV) ? VIF_SENSOR_INPUT_FORMAT_RGB : VIF_SENSOR_INPUT_FORMAT_YUV422;
    HalVif_SensorFormat(local_38,format);
    HalVif_SensorRgbIn(local_38,format_00);
    crop_end = (width + crop_start) - 1;
    HalVif_PixCropStart(local_38,crop_start);
    HalVif_PixCropEnd(local_38,crop_end);
    HalVif_LineCropStart(local_38,uVar10);
    uVar8 = (uVar2 + uVar10) - 1;
    HalVif_LineCropEnd(local_38,uVar8);
    HalVif_CropEnable(local_38,VIF_ENABLE);
    HalVif_SelectSource(local_38,(u32)bStack_3e);
    HalVif_SetPclkSource(local_38,(u32)bStack_3e,0,0);
    if (MVar7 - E_MHAL_HDR_TYPE_VC < 2)
    {
        sVar1 = DrvVif_FindNextDevID(local_3c,0,&uStack_34,&local_3d);
        if (sVar1 == 0)
        {
            sVar1 = HalVif_DevID2ChnID(uStack_34,&uStack_30);
            if (sVar1 != 0)
                return -1;
            sVar1 = HalVif_ChnID2PhyChn(uStack_30,aVStack_2c);
            if (sVar1 != 0)
                return -1;
            HalVif_SensorFormat(aVStack_2c[0],format);
            HalVif_SensorRgbIn(aVStack_2c[0],format);
            HalVif_PixCropStart(aVStack_2c[0],crop_start);
            HalVif_PixCropEnd(aVStack_2c[0],crop_end);
            HalVif_LineCropStart(aVStack_2c[0],uVar10);
            HalVif_LineCropEnd(aVStack_2c[0],uVar8);
            HalVif_CropEnable(aVStack_2c[0],VIF_ENABLE);
            HalVif_SelectSource(aVStack_2c[0],(u32)bStack_3e);
            HalVif_SetPclkSource(aVStack_2c[0],(u32)bStack_3e,0,0);
            HalVif_HDRen(aVStack_2c[0],VIF_ENABLE);
            HalVif_HDRSelect(aVStack_2c[0],(u32)local_3d);
            goto LAB_00051bc6;
        }
    }
    else
    {
        if (MVar7 == E_MHAL_HDR_TYPE_LI)
        {
            if (MVar6 == E_MHAL_VIF_WORK_MODE_RAW_REALTIME)
            {
                sVar1 = DrvVif_FindNextDevID(local_3c,0,&uStack_34,&local_3d);
                if (sVar1 == 0)
                {
                    sVar1 = HalVif_DevID2ChnID(uStack_34,&uStack_30);
                    if (sVar1 != 0)
                        return -1;
                    sVar1 = HalVif_ChnID2PhyChn(uStack_30,aVStack_2c);
                    if (sVar1 != 0)
                        return -1;
                    HalVif_SensorFormat(aVStack_2c[0],format);
                    HalVif_SensorRgbIn(aVStack_2c[0],format);
                    HalVif_PixCropStart(aVStack_2c[0],crop_start);
                    HalVif_PixCropEnd(aVStack_2c[0],crop_end);
                    HalVif_LineCropStart(aVStack_2c[0],uVar10);
                    uVar8 = uVar2 + uVar2 + uVar10;
                    HalVif_LineCropEnd(local_38,uVar8 - 1);
                    HalVif_LineCropEnd(aVStack_2c[0],uVar8 - 1);
                    HalVif_CropEnable(aVStack_2c[0],VIF_ENABLE);
                    HalVif_SelectSource(aVStack_2c[0],(u32)bStack_3e);
                    HalVif_SetPclkSource(aVStack_2c[0],(u32)bStack_3e,0,0);
                    HalVif_HDRen(local_38,VIF_DISABLE);
                    HalVif_HDRSelect(local_38,VIF_HDR_VC0);
                    HalVif_HDRen(aVStack_2c[0],VIF_DISABLE);
                    HalVif_HDRSelect(aVStack_2c[0],VIF_HDR_VC0);
                    HalVif_LiCh(local_38,VIF_DISABLE);
                    HalVif_LiModeEn(local_38,VIF_ENABLE);
                    HalVif_LiSt(local_38,uVar10);
                    HalVif_LiEnd(local_38,uVar8);
                    HalVif_LiCh(aVStack_2c[0],VIF_ENABLE);
                    HalVif_LiModeEn(aVStack_2c[0],VIF_ENABLE);
                    HalVif_LiSt(aVStack_2c[0],uVar10);
                    HalVif_LiEnd(aVStack_2c[0],uVar8);
                    return 0;
                }
                goto LAB_00051af2;
            }
            if (MVar6 != E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
                return 0;
            HalVif_HDRen(local_38,VIF_DISABLE);
            HalVif_HDRSelect(local_38,VIF_HDR_VC0);
        }
        else
        {
        LAB_00051bc6:
            if (MVar6 != E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
                return 0;
        }
        if (pstAttr->u32DmaFbcEnable != 0)
        {
            pvVar4 = DrvVifIsp_GetHandle();
            DrvVifIsp_DMA_CompressEnable(pvVar4,1);
            pvVar4 = DrvVifIsp_GetHandle();
            DrvVifIsp_DMA_FbcEnable(pvVar4,local_38,1);
            pvVar4 = DrvVifIsp_GetHandle();
            IVar9 = ISP_DATAPRECISION_FBC_12;
            goto LAB_00051bf6;
        }
        switch (pstAttr->eDataPrec)
        {
            case E_MHAL_DATA_PRECISION_8BPP:
                pvVar4 = DrvVifIsp_GetHandle();
                IVar9 = ISP_DATAPRECISION_8;
                break;
            case E_MHAL_DATA_PRECISION_10BPP:
                pvVar4 = DrvVifIsp_GetHandle();
                IVar9 = ISP_DATAPRECISION_10;
                break;
            case E_MHAL_DATA_PRECISION_12BPP:
                pvVar4 = DrvVifIsp_GetHandle();
                IVar9 = ISP_DATAPRECISION_12;
                break;
            case E_MHAL_DATA_PRECISION_14BPP:
            case E_MHAL_DATA_PRECISION_16BPP:
                pvVar4 = DrvVifIsp_GetHandle();
                IVar9 = ISP_DATAPRECISION_16;
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "Sensor data precision error %d\n",pstAttr->eDataPrec);
                goto LAB_00051c02;
        }
    LAB_00051bf6:
        DrvVifIsp_WDMAConfig(pvVar4,local_38,width,uVar2,IVar9,0);
    LAB_00051c02:
        DrvVif_setChnFPSBitMask(u32VifChn,0,pstAttr->eFrameRate,NULL);
        if (1 < MVar7 - E_MHAL_HDR_TYPE_VC)
            return 0;
        sVar1 = DrvVif_FindNextDevID(local_3c,0,&uStack_34,&local_3d);
        if (sVar1 == 0)
        {
            sVar1 = HalVif_DevID2ChnID(uStack_34,aVStack_2c);
            if (sVar1 != 0)
                return -1;
            sVar1 = HalVif_ChnID2PhyChn(aVStack_2c[0],&uStack_30);
            if (sVar1 != 0)
                return -1;
            if (pstAttr->u32DmaFbcEnable == 0)
            {
                switch (pstAttr->eDataPrec)
                {
                    case E_MHAL_DATA_PRECISION_8BPP:
                        pvVar4 = DrvVifIsp_GetHandle();
                        IVar9 = ISP_DATAPRECISION_8;
                        break;
                    case E_MHAL_DATA_PRECISION_10BPP:
                        pvVar4 = DrvVifIsp_GetHandle();
                        IVar9 = ISP_DATAPRECISION_10;
                        break;
                    case E_MHAL_DATA_PRECISION_12BPP:
                        pvVar4 = DrvVifIsp_GetHandle();
                        IVar9 = ISP_DATAPRECISION_12;
                        break;
                    case E_MHAL_DATA_PRECISION_14BPP:
                    case E_MHAL_DATA_PRECISION_16BPP:
                        pvVar4 = DrvVifIsp_GetHandle();
                        IVar9 = ISP_DATAPRECISION_16;
                        break;
                    default:
                        VIFLOG(VIF_LOG_LV_INFO, "Sensor data precision error %d\n",pstAttr->eDataPrec);
                        goto LAB_00051c7a;
                }
            }
            else
            {
                pvVar4 = DrvVifIsp_GetHandle();
                DrvVifIsp_DMA_CompressEnable(pvVar4,1);
                pvVar4 = DrvVifIsp_GetHandle();
                DrvVifIsp_DMA_FbcEnable(pvVar4,uStack_30,1);
                pvVar4 = DrvVifIsp_GetHandle();
                IVar9 = ISP_DATAPRECISION_FBC_12;
            }
            DrvVifIsp_WDMAConfig(pvVar4,uStack_30,width,uVar2,IVar9,0);
        LAB_00051c7a:
            DrvVif_setChnFPSBitMask(aVStack_2c[0],0,pstAttr->eFrameRate,NULL);
            return 0;
        }
    }
LAB_00051af2:
    uVar2 = VIFLogGetEn();
    if (uVar2 & 0x8)
    {
        pcVar5 = __FUNCTION__;
        pcVar3 = "[%s] No next hdr device\n";
    LAB_00051b1e:
        CamOsPrintf(pcVar3,pcVar5);
    }
    return -1;
}

int DrvVif_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr)
{
    int iVar1;
    u32 uVar2;
    MHal_VIF_IntfMode_e a2;
    MHal_VIF_WorkMode_e MVar3;
    u32 nDevID;
    u32 nPhyChn;

    nDevID = u32VifChn;
    nPhyChn = (u32)pstAttr;
    iVar1 = HalVif_ChnID2DevID(u32VifChn,&nDevID);
    if ((iVar1 == 0) && (iVar1 = HalVif_ChnID2PhyChn(u32VifChn,&nPhyChn), iVar1 == 0))
    {
        a2 = vif_drv_ctx.intf_mode[nDevID];
        MVar3 = vif_drv_ctx.work_mode[nDevID];
        uVar2 = VIFLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
        {
            CamOsPrintf("[%s] eIntfMode %d, u32VifChn %d",__FUNCTION__,a2,u32VifChn);
        }
        if (MVar3 == E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
        {
            resetSHMRingByChnID(u32VifChn);
        }
        if (pstAttr->OnFrameLineCount != NULL)
        {
            DrvVif_SetDmaLineCnt(u32VifChn,(u16)pstAttr->u32FrameModeLineCount);
            HalVif_Vif2IspLineCnt1(u32VifChn,pstAttr->u32FrameModeLineCount);
            vif_drv_ctx.vif_callback[u32VifChn][1] = pstAttr->OnFrameLineCount;
            vif_drv_ctx.private_data[u32VifChn][1] = NULL;
        }
        uVar2 = (u32)(pstAttr->stCapRect).u16Height;
        iVar1 = ((int)(uVar2 * 5) / (int)(1000));
        HalVif_Vif2IspLineCnt0(nPhyChn,uVar2 - iVar1);
        switch(a2)
        {
            case E_MHAL_VIF_MODE_BT656:
            case E_MHAL_VIF_MODE_BT1120_STANDARD:
            case E_MHAL_VIF_MODE_BT1120_INTERLEAVED:
            iVar1 = DrvVif_ChnSetConfig_BT656(u32VifChn,pstAttr);
            break;
            case E_MHAL_VIF_MODE_DIGITAL_CAMERA:
            iVar1 = DrvVif_ChnSetConfig_Parallel(u32VifChn,pstAttr);
            break;
            case E_MHAL_VIF_MODE_MIPI:
            iVar1 = DrvVif_ChnSetConfig_MIPI(u32VifChn,pstAttr);
            break;
            default:
            uVar2 = VIFLogGetEn();
            if ((int)(uVar2 << 0x1c) < 0)
            {
                CamOsPrintf("Invaild device interface mode\n");
            }
            goto LAB_000492c0;
        }
    }
    else
    {
LAB_000492c0:
        iVar1 = -1;
    }
    return iVar1;
}

int DrvVif_ChnEnable(MHal_VIF_CHN u32VifChn)
{
    int ret;
    unsigned int nDevID;
    MHal_VIF_IntfMode_e eIntfMode;
    MHal_VIF_WorkMode_e eWorkMode;
    MHalHDRType_e hdr_mode;
    unsigned int nPhyChn;

    ret = HalVif_ChnID2DevID(u32VifChn, &nDevID);
    if (ret)
        return -1;
    ret = HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn);
    if (ret)
        return -1;
    eIntfMode = vif_drv_ctx.intf_mode[nDevID];
    eWorkMode = vif_drv_ctx.work_mode[nDevID];
    hdr_mode  = vif_drv_ctx.hdr_mode[nDevID];
    VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_ChnEnable] nDevID %d, intf %d, work %d, chn %d, hdr %d\n", nDevID, eIntfMode, eWorkMode, u32VifChn, hdr_mode);
    switch (eIntfMode)
    {
        case 0:
        case 2:
        case 3:
            vif_drv_ctx.frame_end_data[nPhyChn] = nPhyChn;
            vif_drv_ctx.isrcb_handle[nPhyChn] = ISRCB_RegisterCallback(nPhyChn, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[nPhyChn]);
            if (vif_drv_ctx.isrcb_handle[nPhyChn] == NULL)
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] ISRCB no callback available!\n", __FUNCTION__);
                return -1;
            }
            DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), nPhyChn);
            HalVif_SensorChannelEnable(nPhyChn, VIF_ENABLE);
            break;
        case 1:
        case 4:
            HalVif_IrqUnMask(nPhyChn, 0x20);
            if (eWorkMode == E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
            {
                vif_drv_ctx.frame_end_data[nPhyChn] = nPhyChn;
                vif_drv_ctx.isrcb_handle[nPhyChn] = ISRCB_RegisterCallback(nPhyChn, DrvVifWdmaDoneCb, &vif_drv_ctx.frame_end_data[nPhyChn]);
                if (vif_drv_ctx.isrcb_handle[nPhyChn] == NULL)
                {
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] ISRCB no callback available!\n", __FUNCTION__);
                    return -1;
                }
                DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), nPhyChn);
                if (hdr_mode == E_MHAL_HDR_TYPE_VC || hdr_mode == E_MHAL_HDR_TYPE_DOL)
                {
                    unsigned int nDevID_hdr;
                    unsigned int nChnID_hdr;
                    unsigned int nPhyChn_hdr;
                    unsigned char nPlane;

                    ret = DrvVif_FindNextDevID(nDevID, 0, &nDevID_hdr, &nPlane);
                    if (ret)
                        return -1;
                    ret = HalVif_DevID2ChnID(nDevID_hdr, &nChnID_hdr);
                    if (ret)
                        return -1;
                    ret = HalVif_ChnID2PhyChn(nChnID_hdr, &nPhyChn_hdr);
                    if (ret)
                        return -1;
                    DrvVifIsp_WDMAAuto(DrvVifIsp_GetHandle(), nPhyChn_hdr);
                }
            }
            HalVif_SensorChannelEnable(nPhyChn, VIF_ENABLE);
            HalVif_SensorSWReset(nPhyChn, VIF_ENABLE);
            if (hdr_mode == E_MHAL_HDR_TYPE_VC || hdr_mode == E_MHAL_HDR_TYPE_DOL || (eWorkMode == E_MHAL_VIF_WORK_MODE_RAW_REALTIME && hdr_mode == E_MHAL_HDR_TYPE_LI))
            {
                unsigned int nDevID_hdr;
                unsigned int nChnID_hdr;
                unsigned int nPhyChn_hdr;
                unsigned char nPlane;

                ret = DrvVif_FindNextDevID(nDevID, 0, &nDevID_hdr, &nPlane);
                if (ret)
                {
                    VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]  dose not find next dev\n");
                    return -1;
                }
                ret = HalVif_DevID2ChnID(nDevID_hdr, &nChnID_hdr);
                if (ret)
                    return -1;
                ret = HalVif_ChnID2PhyChn(nChnID_hdr, &nPhyChn_hdr);
                if (ret)
                    return -1;
                HalVif_SensorChannelEnable(nPhyChn_hdr, VIF_ENABLE);
                HalVif_SensorSWReset(nPhyChn_hdr, VIF_ENABLE);
            }
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[DrvVif_DevEnable]Invaild device interface mode\n");
            return -1;
    }
    return 0;
}

int DrvVif_ChnDisable(MHal_VIF_CHN u32VifChn)
{
    u32 uVar1;
    int iVar2;
    ISP_DRV_HANDLE pvVar3;
    MHal_VIF_WorkMode_e MVar4;
    MHalHDRType_e MVar5;
    u8 nPlane;
    u32 nDevID;
    VIF_CHANNEL_e local_28;
    u32 local_24;
    u32 local_20;
    VIF_CHANNEL_e local_1c;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("%s , ch=%d",__FUNCTION__,u32VifChn);
    }
    iVar2 = HalVif_ChnID2DevID(u32VifChn,&nDevID);
    if ((iVar2 == 0) && (iVar2 = HalVif_ChnID2PhyChn(u32VifChn,&local_28), iVar2 == 0))
    {
        MVar4 = vif_drv_ctx.work_mode[nDevID];
        MVar5 = vif_drv_ctx.hdr_mode[nDevID];
        if (vif_drv_ctx.intf_mode[nDevID] < E_MHAL_VIF_MODE_MAX)
        {
            uVar1 = 1 << (vif_drv_ctx.intf_mode[nDevID] & 0xff);
            if ((uVar1 & 0x12) != 0)
            {
                HalVif_IrqMask(local_28,0x20);
                uVar1 = MVar5 - E_MHAL_HDR_TYPE_VC;
                if (MVar4 == E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
                {
                    pvVar3 = DrvVifIsp_GetHandle();
                    DrvVifIsp_PreviewRAWStoreModeDisable(pvVar3,local_28);
                    ISRCB_UnRegisterCallback(vif_drv_ctx.isrcb_handle[local_28]);
                    if (uVar1 < 2)
                    {
                        iVar2 = DrvVif_FindNextDevID(nDevID,0,&local_24,&nPlane);
                        if (iVar2 != 0)
                        {
                            return -1;
                        }
                        iVar2 = HalVif_DevID2ChnID(local_24,&local_20);
                        if (iVar2 != 0)
                        {
                            return -1;
                        }
                        iVar2 = HalVif_ChnID2PhyChn(local_20,&local_1c);
                        if (iVar2 != 0)
                        {
                            return -1;
                        }
                        pvVar3 = DrvVifIsp_GetHandle();
                        DrvVifIsp_PreviewRAWStoreModeDisable(pvVar3,local_1c);
                    }
                }
                HalVif_SensorChannelEnable(local_28,VIF_DISABLE);
                HalVif_SensorSWReset(local_28,VIF_DISABLE);
                if (1 < uVar1)
                {
                    if (MVar4 != E_MHAL_VIF_WORK_MODE_RAW_REALTIME)
                    {
                        return 0;
                    }
                    if (MVar5 != E_MHAL_HDR_TYPE_LI)
                    {
                        return 0;
                    }
                }
                iVar2 = DrvVif_FindNextDevID(nDevID,0,&local_24,&nPlane);
                if (iVar2 != 0)
                {
                    return -1;
                }
                iVar2 = HalVif_DevID2ChnID(local_24,&local_20);
                if (iVar2 != 0)
                {
                    return -1;
                }
                iVar2 = HalVif_ChnID2PhyChn(local_20,&local_1c);
                if (iVar2 != 0)
                {
                    return -1;
                }
                HalVif_SensorChannelEnable(local_1c,VIF_DISABLE);
                HalVif_SensorSWReset(local_1c,VIF_DISABLE);
                return 0;
            }
            if ((uVar1 & 0xd) != 0)
            {
                pvVar3 = DrvVifIsp_GetHandle();
                DrvVifIsp_PreviewRAWStoreModeDisable(pvVar3,local_28);
                ISRCB_UnRegisterCallback(vif_drv_ctx.isrcb_handle[local_28]);
                HalVif_SensorChannelEnable(local_28,VIF_DISABLE);
                return 0;
            }
        }
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
        {
            CamOsPrintf("[DrvVif_DevEnable]Invaild device interface mode\n");
        }
    }
    return -1;
}

int DrvVif_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat)
{
    volatile VifRingBufShm_t *pVVar1;
    int iVar2;
    ISP_DRV_HANDLE pvVar3;
    u32 uVar4;
    int iVar5;
    u8 *puVar6;
    VIF_CHANNEL_e local_2c;
    WdmaInfo_t WdmaInfo;
    VifInfo_t VifInfo;

    iVar2 = HalVif_ChnID2PhyChn(u32VifChn,&local_2c);
    pVVar1 = SHM_Ring;
    if (iVar2 == 0)
    {
        puVar6 = (u8 *)((int)&pstStat->nSubOutputHeight + 3);
        pstStat->nReadIdx = SHM_Ring[local_2c].nReadIdx;
        pstStat->nWriteIdx = pVVar1[local_2c].nWriteIdx;
        pstStat->nDequeueIdx = pVVar1[local_2c].pre_nReadIdx;
        pstStat->nDropFrameCnt = pVVar1[local_2c].nDropFrameCnt;
        pstStat->nFrameDoneCnt = pVVar1[local_2c].nFrameDoneCnt;
        uVar4 = pVVar1[local_2c].nFrameStartCnt;
        pstStat->u32VbFail = 0;
        pstStat->nFrameStartCnt = uVar4;
        pvVar3 = DrvVifIsp_GetHandle();
        DrvVifIsp_GetDmaInfo(pvVar3,local_2c,&WdmaInfo);
        pstStat->nOutputWidth = WdmaInfo.uWidth;
        pstStat->nOutputHeight = WdmaInfo.uHeight;
        pvVar3 = DrvVifIsp_GetHandle();
        DrvVifIsp_GetSubDmaInfo(pvVar3,local_2c,&WdmaInfo);
        pstStat->nSubOutputWidth = WdmaInfo.uWidth;
        pstStat->nSubOutputHeight = WdmaInfo.uHeight;
        HalVif_GetVifInfo(local_2c,&VifInfo);
        pVVar1 = SHM_Ring;
        pstStat->nReceiveWidth = VifInfo.uReceiveWidth;
        pstStat->nReceiveHeight = VifInfo.uReceiveHeight;
        iVar2 = 0;
        do
        {
            iVar5 = iVar2 + 1;
            puVar6 = puVar6 + 1;
            *puVar6 = pVVar1[local_2c].data[iVar2].nStatus;
            iVar2 = iVar5;
        } while (iVar5 != 8);
        iVar2 = 0;
    }
    else
    {
        iVar2 = -1;
    }
    return iVar2;
}

int DrvVif_SubChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_SubChnCfg_t *pstAttr)
{
    DrvVif_setChnFPSBitMask(u32VifChn,1,pstAttr->eFrameRate,NULL);
    return 0;
}

int DrvVif_SubChnEnable(MHal_VIF_CHN u32VifChn)
{
    u32 local_c;

    if (HalVif_ChnID2PhyChn(u32VifChn,&local_c) != 0)
        return -1;
    HalDma_TriggerSub(local_c,WDMA_TRIG_CONTINUE);
    return 0;
}

int DrvVif_SubChnDisable(MHal_VIF_CHN u32VifChn)
{
    u32 local_c;

    if (HalVif_ChnID2PhyChn(u32VifChn,&local_c) != 0)
        return -1;
    HalDma_TriggerSub(local_c,WDMA_TRIG_STOP);
    return 0;
}

int DrvVif_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat)
{
    return 0;
}

int DrvVif_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u8 bVar1;
    u8 uVar5;
    int iVar7;
    u32 local_30;
    u32 local_2c;

    if (HalVif_ChnID2DevID(u32VifChn,&local_30) == 0 && HalVif_ChnID2PhyChn(u32VifChn,&local_2c) == 0)
    {
        iVar7 = (u32ChnPort >= 1) ? 2 : 0;
        iVar7 = iVar7 + local_2c;
        bVar1 = SHM_Ring[iVar7].nWriteIdx;
        VIFLOG(VIF_LOG_LV_INFO, "%s Ch=%d, Port=%d, BufY=0x%X, BufC=0x%X\n", __FUNCTION__, u32VifChn, u32ChnPort, (int)ptFbInfo->u64PhyAddr[0], (int)ptFbInfo->u64PhyAddr[1]);
        VIFLOG(VIF_LOG_LV_INFO, "Stride0=0x%X, Stride1=0x%X\n",ptFbInfo->u32Stride[0],ptFbInfo->u32Stride[1]);
        VIFLOG(VIF_LOG_LV_INFO, "eDataPrec=%d ePixelFormat%d\n",ptFbInfo->eDataPrec,ptFbInfo->ePixelFormat);
        SHM_Ring[iVar7].nEnable = 1;
        if (SHM_Ring[iVar7].nEnable == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "Channel[%d] Is not ready to enqueue!!\n",u32VifChn);
        }
        else
        {
            if (SHM_Ring[iVar7].data[((u32)bVar1)].nStatus == 3)
            {
                convertMhalRgbBuffElmtoMCU (SHM_Ring[iVar7].data + ((u32)bVar1),ptFbInfo,vif_drv_ctx.hdr_mode[local_30]);
                uVar5 = 0;
                SHM_Ring[iVar7].data[((u32)bVar1)].nStatus = 0;
                if (((u32)bVar1) != 7)
                    uVar5 = SHM_Ring[iVar7].nWriteIdx + 1;
                SHM_Ring[iVar7].nWriteIdx = uVar5;
                return 0;
            }
            VIFLOG(VIF_LOG_LV_INFO, "Ring buffer full!! Waiting for dequeue!! , ch=%d, id=%d\n",iVar7,((u32)bVar1));
        }
        return -1;
    }
    return -1;
}

int DrvVif_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, unsigned int *pNumBuf)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 local_1c;
    u32 *puStack_18;

    local_1c = u32ChnPort;
    puStack_18 = pNumBuf;
    iVar1 = HalVif_ChnID2PhyChn(u32VifChn,&local_1c);
    if (iVar1 == 0)
    {
        if (u32ChnPort < 1)
        {
            iVar1 = 0;
        }
        else
        {
            iVar1 = 2;
        }
        uVar2 = (u32)SHM_Ring[local_1c + iVar1].pre_nReadIdx;
        uVar3 = 0;
        do
        {
            if (SHM_Ring[local_1c + iVar1].data[uVar2].nStatus != 2) break;
            uVar3 = uVar3 + 1;
            uVar2 = uVar2 + 1 & 7;
        } while (uVar3 != 8);
        *pNumBuf = uVar3;
        iVar1 = 0;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

int DrvVif_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    u32 nDevID;
    u32 nPhyChn;
    u32 mcu_chn;
    u8 p_ridx;

    if (HalVif_ChnID2DevID(u32VifChn, &nDevID) != 0)
        return -1;
    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;

    mcu_chn = nPhyChn + (u32ChnPort > 0 ? 2 : 0);
    p_ridx = SHM_Ring[mcu_chn].pre_nReadIdx;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Channel[%d] Port[%d] Dequeue frame!\n", __FUNCTION__, u32VifChn, u32ChnPort);
    convertMCURgbBuffElmtoMhal(&SHM_Ring[mcu_chn].data[p_ridx], ptFbInfo, mcu_chn);
    SHM_Ring[mcu_chn].data[p_ridx].nStatus = E_VIF_BUF_INVALID;
    SHM_Ring[mcu_chn].pre_nReadIdx = (SHM_Ring[mcu_chn].pre_nReadIdx == 7) ? 0 : SHM_Ring[mcu_chn].pre_nReadIdx + 1;
    return 0;
}

int DrvVif_setChnFPSBitMask(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_FrameRate_e u32Chnfps, unsigned int *manualMask)
{
    VifRingBufShm_t *pVVar1;
    int iVar2;
    u32 uVar3;
    u32 local_1c;

    local_1c = u32ChnPort;
    iVar2 = HalVif_ChnID2PhyChn(u32VifChn,&local_1c);
    if (iVar2 != 0)
    {
        return -1;
    }
    if (u32ChnPort < 1)
    {
        iVar2 = 0;
    }
    else
    {
        iVar2 = 2;
    }
    iVar2 = iVar2 + local_1c;
    if (u32Chnfps < E_MHAL_VIF_FRAMERATE_MANUAL)
    {
        uVar3 = FpsBitMaskArray[u32Chnfps];
    }
    else
    {
        if (u32Chnfps != E_MHAL_VIF_FRAMERATE_MANUAL)
        {
            SHM_Ring[iVar2].nFPS_bitMap = 0xffffffff;
            uVar3 = VIFLogGetEn();
            if (-1 < (int)(uVar3 << 0x1c))
            {
                return 0;
            }
            CamOsPrintf("MHal_VIF_FrameRate out of range!!\n");
            return 0;
        }
        if (manualMask != NULL)
        {
            uVar3 = VIFLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                CamOsPrintf("FPS manual mask is 0x%x!!\n",*manualMask);
            }
            pVVar1 = SHM_Ring;
            uVar3 = convertFPSMaskToMCU(*manualMask);
            pVVar1[iVar2].nFPS_bitMap = uVar3;
            return 0;
        }
        uVar3 = VIFLogGetEn();
        if ((int)(uVar3 << 0x1c) < 0)
        {
            CamOsPrintf("FPS manual mask is NULL!!\n");
        }
        uVar3 = 0xffffffff;
    }
    SHM_Ring[iVar2].nFPS_bitMap = uVar3;
    return 0;
}

int DrvVif_setARMControlStatus(short unsigned int status)
{
    void *MAILBOX = (void *)HalVifGetHandle(VIF_HANDLE_MAILBOX);

    *(volatile u16 *)(MAILBOX + (0x6E << 2)) = status;
    CamOsMsSleep(20);
    return 0;
}

int DrvVif_getMCUStatus(short unsigned int *status)
{
    void *MAILBOX = (void *)HalVifGetHandle(VIF_HANDLE_MAILBOX);

    *status = *(volatile u16 *)(MAILBOX + (0x6F << 2));
    CamOsMsSleep(1000);
    return 0;
}

unsigned int DrvVif_changeMCUStatus(short unsigned int status)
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

unsigned int DrvVif_stopMCU(void)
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

unsigned int DrvVif_startMCU(void)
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

unsigned int DrvVif_pollingMCU(void)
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

unsigned int DrvVif_pauseMCU(void)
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

int DrvVif_CLK(void)
{
    return 0;
}

int DrvVif_PatGenCfg(VIF_CHANNEL_e ch, VifPatGenCfg_t *PatGenCfg)
{
    return 0;
}

int DrvVif_LineCnt0(VIF_CHANNEL_e ch, unsigned int linecnt)
{
    HalVif_Vif2IspLineCnt0(ch, linecnt);
    return 0;
}

inline int DrvVif_LineCnt1(VIF_CHANNEL_e ch, unsigned int linecnt)
{
    HalVif_Vif2IspLineCnt1(ch, linecnt);
    return 0;
}

int DrvVif_LineCountCfg(VIF_CHANNEL_e ch, unsigned int linecnt0, unsigned int linecnt1)
{
    HalVif_Vif2IspLineCnt0(ch, linecnt0);
    HalVif_Vif2IspLineCnt1(ch, linecnt1);
    return 0;
}

int DrvVif_ChannelEnable(VIF_CHANNEL_e ch, unsigned char ben)
{
    if (ben)
        HalVif_SensorChannelEnable(ch, VIF_ENABLE);
    else
        HalVif_SensorChannelEnable(ch, VIF_DISABLE);

    return 0;
}

int DrvVif_SetDefaultIntsMask(void)
{
    HalVif_IrqMask(VIF_CHANNEL_0,ulgvif_def_mask[0]);
    HalVif_IrqUnMask(VIF_CHANNEL_0,~ulgvif_def_mask[0]);
    HalVif_IrqMask(VIF_CHANNEL_1,ulgvif_def_mask[1]);
    HalVif_IrqUnMask(VIF_CHANNEL_1,~ulgvif_def_mask[1]);
    return 0;
}

int DrvVifSetChnBaseAddr(void)
{
    int iVar1;

    iVar1 = HalVifSetChnBaseAddr(VIF_CHANNEL_0);
    if (iVar1 == 0)
    {
        iVar1 = HalVifSetChnBaseAddr(VIF_CHANNEL_1);
        return iVar1;
    }
    return iVar1;
}

int DrvVifSetDmaBaseAddr(void)
{
    HalDmaSetBaseAddr();
    return 0;
}

int DrvVif_MCULoadBin(void)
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
    *(volatile u16 *)(MCU8051 + (0x03 << 2)) = 0xFBFF;
    *(volatile u16 *)(MCU8051 + (0x0C << 2)) = 0x0001;
    *(volatile u16 *)(MCU8051 + (0x00 << 2)) = 0x0000;
    *(volatile u16 *)(MCU8051 + (0x01 << 2)) = 0x0000;
    *(volatile u16 *)(MCU8051 + (0x02 << 2)) = 0x0000;
    CamOsMsSleep(500);
    *(volatile u16 *)(PMSLEEP + (0x29 << 2)) = 0x9003;
    return 0;
}

int DrvVif_DmaEnable(VIF_CHANNEL_e ch, unsigned char en)
{
    HalRawDma_GlobalEnable();
    HalRawDma_GroupReset(ch >> 2);
    HalRawDma_GroupEnable(ch >> 2);
    return 0;
}

int DrvVif_RawStore(VIF_CHANNEL_e ch, unsigned int uMiuBase, unsigned int ImgW, unsigned int ImgH)
{
    WdmaCropParam_t tCrop;

    tCrop.uX = 0;
    tCrop.uY = 0;
    tCrop.uW = ImgW;
    tCrop.uH = ImgH;
    VIFLOG(VIF_LOG_LV_INFO, "CH=%d, DMA Base = 0x%X\n",ch,uMiuBase);
    HalRawDma_Config(ch,&tCrop,uMiuBase);
    HalRawDma_Trigger(ch,WDMA_TRIG_SINGLE);
    return 0;
}

int DrvVif_ContinueRawStore(VIF_CHANNEL_e ch, unsigned int uMiuBase, unsigned int ImgW, unsigned int ImgH, unsigned char bEn)
{
    WdmaTrigMode_e eMode;
    WdmaCropParam_t tCrop;

    tCrop.uX = 0;
    tCrop.uY = 0;
    tCrop.uW = ImgW;
    tCrop.uH = ImgH;
    if (bEn != 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "CH=%d, DMA Base = 0x%X\n",ch,uMiuBase);
        HalRawDma_Config(ch,&tCrop,uMiuBase);
        eMode = WDMA_TRIG_CONTINUE;
    }
    else
        eMode = WDMA_TRIG_STOP;
    HalRawDma_Trigger(ch,eMode);
    return 0;
}

void DrvVif_SharedInputMaskInit(void)
{
    CamOsMutexInit(&gShareMaskLock);
    memset(gVifInputMaskBitmap, 0, sizeof(gVifInputMaskBitmap));
}

void DrvVif_SharedInputMaskRelease(void)
{
    CamOsMutexDestroy(&gShareMaskLock);
}

static int DrvVif_SharedInputMaskCtrl(VIF_CHANNEL_e ch, unsigned int OnOff, VifInputMaskClient_e eClient)
{
    u8 bVar1;

    bVar1 = (u8)(1 << (eClient & 0xff));
    if (OnOff == 0)
    {
        bVar1 = gVifInputMaskBitmap[ch] & ~bVar1;
    }
    else
    {
        bVar1 = gVifInputMaskBitmap[ch] | bVar1;
    }
    gVifInputMaskBitmap[ch] = bVar1;
    return (u8)(bVar1 | bVar1 >> 1) & 1;
}

int DrvVif_InputMask(unsigned int ch, unsigned int OnOff, VifInputMaskClient_e eClient)
{
    VIF_ONOFF_e VVar1;

    CamOsMutexLock(&gShareMaskLock);
    VVar1 = DrvVif_SharedInputMaskCtrl(ch,OnOff,eClient);
    VVar1 = HalVif_SensorMask(ch,VVar1);
    CamOsMutexUnlock(&gShareMaskLock);
    return VVar1;
}

int DrvVif_InputMaskFrameSync(unsigned int ch, unsigned int OnOff, VifInputMaskClient_e eClient)
{
    u32 uVar1;

    CamOsMutexLock(&gShareMaskLock);
    uVar1 = DrvVif_SharedInputMaskCtrl(ch,OnOff,eClient);
    gSwVifMask[ch] = uVar1;
    CamOsMutexUnlock(&gShareMaskLock);
    return 0;
}

int DrvVif_GetInputMask(unsigned int ch)
{
    return gSwVifMask[ch];
}

unsigned char DrvVif_TriggerMaskChange(void)
{
    gTriggerMaskChange = 1;
    return 1;
}

unsigned char DrvVif_ClearMaskChange(void)
{
    gTriggerMaskChange = 0;
    return 0;
}

unsigned char DrvVif_CheckMaskChange(void)
{
    return gTriggerMaskChange;
}

int DrvVif_CheckInputMask(unsigned int nPhyChn, unsigned int bMask)
{
    u32 uVar1;
    int iVar2;

    iVar2 = 2000;
    do
    {
        uVar1 = HalVif_GetSensorMask(nPhyChn);
        if (bMask == uVar1)
        {
            return 0;
        }
        CamOsUsSleep(500);
        iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
    return -1;
}

int DrvVif_Reset(void)
{
    return 1;
}

int DrvVif_EnableInterrupt(VIF_CHANNEL_e ch, unsigned char en)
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

void DrvVif_SetDmaLineCntInt(VIF_CHANNEL_e ch, unsigned char en)
{
    if (en)
    {
        HalDma_LineCntIrqMask(ch, 1, 1);
        HalDma_LineCntIrqClr(ch, 1);
        HalDma_LineCntIrqMask(ch, 1, 0);
    }
    else
    {
        HalDma_LineCntIrqMask(ch, 1, 1);
    }
}

void DrvVif_SetDmaLineCnt(VIF_CHANNEL_e ch, short unsigned int cnt)
{
    HalDma_SetDmaLineCnt(ch,cnt,0,0,0);
}

void DrvVif_SetVifFrameStartInt(short unsigned int ch_bitmask, unsigned char en)
{
    if (en)
    {
        HalVif_FrameStartIrqMask(ch_bitmask, 1);
        HalVif_FrameStartIrqClr(ch_bitmask);
    }
    HalVif_FrameStartIrqMask(ch_bitmask, en ? 0 : 1);
}

int DrvVif_SetIOPad(unsigned int nSNRPadID, unsigned int eBusType, unsigned int nPara)
{
    u32 uVar1;
    int iVar2;

    if (nSNRPadID != 0)
    {
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
        {
            CamOsPrintf("[%s] VIF group number %d not support\n",__FUNCTION__,nSNRPadID);
        }
        return -2;
    }
    HalVifSetAllPadIn(0,0);
    iVar2 = HalVif_SetIOPad(0,eBusType,nPara);
    return iVar2;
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
