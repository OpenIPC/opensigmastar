#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/infinity6e/pub/vif_datatype.h"
#include "../../hal/infinity6e/pub/hal_dma.h"
#include "../inc/drv_vif.h"
#include "../inc/vif_common.h"
#include "../inc/vif_log.h"
#include "../../hal/infinity6e/pub/hal_vif.h"
#include "../pub/drv_isp_vif.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../pub/bufptr.h"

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
    u8 plane_id;
};

struct vif_drv_data
{
    void *vif_callback[3][4];
    void *private_data[3][4];
    void *vif_callback_test[3][3];
    MHal_VIF_IntfMode_e intf_mode[3];
    MHal_VIF_WorkMode_e work_mode[3];
    MHalHDRType_e hdr_mode[3];
    MHal_VIF_RingBufElm_t ring_buf[3] __attribute__((aligned(4)));
    MHalAllocPhyMem_t stMemAlloc;
    MHal_VIF_SyncAttr_t tSyncAttr[3];
    BufPtr_t *pRtHdrHandle;
    union MetaData meta_data[6];
    u8 frame_end_data[3];
    ISRCB_Handle isrcb_handle[3];
    u8 fifofull_isrcb_data[3];
    ISRCB_Handle fifofull_isrcb_handle[3];
    CamOsTcond_t wait_mask_cond[3];
    u8 start_wait_mask_cond[3];
    u8 use_default_dev2snrpad;
    struct dev2snrpad vif_dev2snrpad_map[3];
} __attribute__((aligned(8)));

MHal_VIF_IntfMode_e DrvVif_GetIntfMode(MHal_VIF_DEV u32VifDev);
s32 DrvVif_LineCnt1(VIF_CHANNEL_e ch, u32 linecnt);
s32 DrvVif_DevSetConfig_BT656(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVif_DevSetConfig_Parallel(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr);
s32 DrvVif_DevSetConfig_MIPI(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);

MS_S32 MHal_VIF_Init(void);
MS_S32 MHal_VIF_Deinit(void);
MS_S32 MHal_VIF_Reset(void);
MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc);
MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV u32VifDev);
MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV u32VifDev);
MS_S32 MHal_VIF_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
MS_S32 MHal_VIF_ChnEnable(MHal_VIF_CHN u32VifChn);
MS_S32 MHal_VIF_ChnDisable(MHal_VIF_CHN u32VifChn);
MS_S32 MHal_VIF_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);
MS_S32 MHal_VIF_SubChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_SubChnCfg_t *pstAttr);
MS_S32 MHal_VIF_SubChnEnable(MHal_VIF_CHN u32VifChn);
MS_S32 MHal_VIF_SubChnDisable(MHal_VIF_CHN u32VifChn);
MS_S32 MHal_VIF_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat);
MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo);
MS_S32 MHal_VIF_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MS_U32 *pNumBuf);
MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo);
MS_S32 MHal_VIF_StartMCU(void);
MS_S32 MHal_VIF_StopMCU(void);
MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData);
MS_S32 MHal_VIF_ChnReset(MHal_VIF_CHN u32VifChn, MHal_VIF_ResetType_e eResetType);
MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);
MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);
MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);
MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN u32VifChn, MS_BOOL bMask);
MS_S32 MHal_VIF_GetInputMask(MHal_VIF_CHN u32VifChn, MS_BOOL *bMask);
MS_U64 MHal_Vif_GetSensorFrmCnt64(MS_U32 u32VifChn);

extern struct vif_drv_data vif_drv_ctx;
s32 resetSHMRingByChnID(u32 u32VifChn);
void DrvVif_SetDmaLineCnt(VIF_CHANNEL_e ch, u16 cnt);
s32 DrvVif_ChnSetConfig_BT656(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
s32 DrvVif_ChnSetConfig_Parallel(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
s32 DrvVif_ChnSetConfig_MIPI(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr);
ISRCB_Handle ISRCB_RegisterCallback(ISRCB_ID_e eID, ISRCB_fp fpCB, void *pData);
void DrvVifWdmaDoneCb(void *data);
void DrvVif_ISRCBFifoFullCb(void *data);
void ISRCB_UnRegisterCallback(ISRCB_Handle hHnd);
extern volatile VifRingBufShm_t *SHM_Ring;
s32 DrvVif_setChnFPSBitMask(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_FrameRate_e u32Chnfps, u32 *manualMask);
u32 convertMhalRgbBuffElmtoMCU(volatile VifRingBufElm_mcu *mcu, const MHal_VIF_RingBufElm_t *ptFbInfo, MHalHDRType_e eHDR);
s32 convertMCURgbBuffElmtoMhal(volatile VifRingBufElm_mcu *mcu, MHal_VIF_RingBufElm_t *element, u8 portidx);

static CamOsMutex_t gVIFDevConfLock;

static CamOsMutex_t gVIFDevEnLock;

static CamOsMutex_t gVIFPortLock;

MS_S32 MHal_VIF_Init(void)
{
    ISP_DRV_HANDLE pvVar1;
    u32 nChannel;

    for (nChannel = 0; nChannel < 3; nChannel++)
    {
        pvVar1 = DrvVifIsp_GetHandle();
        DrvVifIsp_DMA_CompressEnable(pvVar1,0);
        pvVar1 = DrvVifIsp_GetHandle();
        DrvVifIsp_DMA_FbcEnable(pvVar1,nChannel,0);
        DrvVif_InputMask(nChannel,1,VifInputMaskClientMI);
        DrvVifIsp_SWReset(DrvVifIsp_GetHandle(), nChannel);
    }
    DrvVifIsp_WDMAReset(DrvVifIsp_GetHandle(), 0);
    DrvVif_SetDefaultIntsMask();
    return 0;
}

MS_S32 MHal_VIF_Deinit(void)
{
    return 0;
}

MS_S32 MHal_VIF_Reset(void)
{
    return DrvVif_Reset();
}

MS_S32 MHal_VIF_DevSetConfig(MHal_VIF_DEV u32VifDev, MHal_VIF_DevCfg_t *pstDevAttr, MHalAllocPhyMem_t *pstAlloc)
{
    return DrvVif_DevSetConfig(u32VifDev, pstDevAttr, pstAlloc);
}

MS_S32 MHal_VIF_DevEnable(MHal_VIF_DEV u32VifDev)
{
    return DrvVif_DevEnable(u32VifDev);
}

MS_S32 MHal_VIF_DevDisable(MHal_VIF_DEV u32VifDev)
{
    return DrvVif_DevDisable(u32VifDev);
}

MS_S32 MHal_VIF_ChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnCfg_t *pstAttr)
{
    return DrvVif_ChnSetConfig(u32VifChn, pstAttr);
}

MS_S32 MHal_VIF_ChnEnable(MHal_VIF_CHN u32VifChn)
{
    return DrvVif_ChnEnable(u32VifChn);
}

MS_S32 MHal_VIF_ChnDisable(MHal_VIF_CHN u32VifChn)
{
    return DrvVif_ChnDisable(u32VifChn);
}

MS_S32 MHal_VIF_ChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat)
{
    return DrvVif_ChnQuery(u32VifChn, pstStat);
}

MS_S32 MHal_VIF_SubChnSetConfig(MHal_VIF_CHN u32VifChn, MHal_VIF_SubChnCfg_t *pstAttr)
{
    return DrvVif_SubChnSetConfig(u32VifChn, pstAttr);
}

MS_S32 MHal_VIF_SubChnEnable(MHal_VIF_CHN u32VifChn)
{
    return DrvVif_SubChnEnable(u32VifChn);
}

MS_S32 MHal_VIF_SubChnDisable(MHal_VIF_CHN u32VifChn)
{
    return DrvVif_SubChnDisable(u32VifChn);
}

MS_S32 MHal_VIF_SubChnQuery(MHal_VIF_CHN u32VifChn, MHal_VIF_ChnStat_t *pstStat)
{
    return DrvVif_SubChnQuery(u32VifChn, pstStat);
}

MS_S32 MHal_VIF_QueueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, const MHal_VIF_RingBufElm_t *ptFbInfo)
{
    return DrvVif_QueueFrameBuffer(u32VifChn, u32ChnPort, ptFbInfo);
}

MS_S32 MHal_VIF_QueryFrames(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MS_U32 *pNumBuf)
{
    return DrvVif_QueryFrames(u32VifChn, u32ChnPort, pNumBuf);
}

MS_S32 MHal_VIF_DequeueFrameBuffer(MHal_VIF_CHN u32VifChn, MHal_VIF_PORT u32ChnPort, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    return DrvVif_DequeueFrameBuffer(u32VifChn, u32ChnPort, ptFbInfo);
}

MS_S32 MHal_VIF_StartMCU(void)
{
    return 0;
}

MS_S32 MHal_VIF_StopMCU(void)
{
    return 0;
}

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, u32 Param, void *pPrivateData)
{
    VIF_CHANNEL_e VStack_1c;

    if (HalVif_ChnID2PhyChn(u32VifChn,&VStack_1c) != 0)
        return -1;
    switch (eEventType)
    {
        case E_VIF_EVENT_FRAME_START:
            DrvVif_RegisterFrameStartCb(VStack_1c,CallBack,Param,pPrivateData);
            break;
        case E_VIF_EVENT_FRAME_END:
            DrvVif_RegisterFrameEndCb(VStack_1c,CallBack,Param,pPrivateData);
            break;
        case E_VIF_EVENT_LINE_COUNT_HIT0:
            DrvVif_RegisterLineCntCb(VStack_1c,CallBack,Param,pPrivateData);
            break;
        case E_VIF_EVENT_FIFO_FULL:
            DrvVif_RegisterFifoFullCb(VStack_1c,CallBack,Param,pPrivateData);
            break;
        default:
            return -1;
    }
    return 0;
}

MS_S32 MHal_VIF_ChnReset(MHal_VIF_CHN u32VifChn, MHal_VIF_ResetType_e eResetType)
{
    MHalHDRType_e eHdrType;
    MHal_VIF_WorkMode_e eWorkMode;
    u32 nVifDev, nPhyChn, nVifDevHdr, nVifChnHdr, nPhyChnHdr;
    u8 nPlane;

    if (HalVif_ChnID2DevID(u32VifChn, &nVifDev) != 0)
        return -1;
    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;
    eHdrType = DrvVif_GetHdrMode(nVifDev);
    eWorkMode = DrvVif_GetWorkMode(nVifDev);
    switch (eResetType)
    {
        case E_VIF_RESET_FIFO:
            DrvVifIsp_SWReset(DrvVifIsp_GetHandle(), nPhyChn);
            if ((eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL) && eWorkMode == E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE)
            {
                if (DrvVif_FindNextDevID(nVifDev, 0, &nVifDevHdr, &nPlane) != 0)
                {
                    VIFLOG(VIF_LOG_LV_ERR, "[%s]DrvVif_FindNextDevID  FAIL line %d\n", __FUNCTION__, 233);
                    return -1;
                }
                if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
                    return -1;
                if (HalVif_ChnID2PhyChn(nVifChnHdr, &nPhyChnHdr) != 0)
                    return -1;
                DrvVifIsp_SWReset(DrvVifIsp_GetHandle(), nPhyChnHdr);
            }
            break;
        case E_VIF_RESET_WDMA:
            DrvVifIsp_WDMAReset(DrvVifIsp_GetHandle(), nPhyChn);
            break;
        default:
            return -1;
    }
    return 0;
}

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack)
{
    extern void *pFuncGetPts;

    pFuncGetPts = pCallBack;

    return 0;
}

MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length)
{
    int iVar3;

    if (u8Length != 3)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] VIFDevMap size not matched %d \n","MHal_VIF_SetVIFDev2SensorPadMux",u8Length );
        return -1;
    }
    for (iVar3 = 0; iVar3 < 3; iVar3++)
    {
        if (pstVIFDevMap[iVar3].eSNRPADId != E_MHAL_SNR_PAD_ID_NA)
            DrvVif_SetDev2SNRPadMap (iVar3,pstVIFDevMap[iVar3].eSNRPADId,pstVIFDevMap[iVar3].u32PlaneID);
    }
    DrvVif_SetUseDefaultPadMap(0);
    return 0;
}

MS_S32 MHal_VIF_GetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length)
{
    int iVar4;
    u8 uStack_14_2;
    u8 uStack_14_3;

    if (u8Length != 3)
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s] VIFDevMap size not matched %d \n","MHal_VIF_GetVIFDev2SensorPadMux",u8Length);
        return -1;
    }
    for (iVar4 = 0; iVar4 < 3; iVar4++)
    {
        DrvVif_GetDev2SNRPadID(iVar4,&uStack_14_2,&uStack_14_3);
        pstVIFDevMap[iVar4].eSNRPADId = uStack_14_2;
        pstVIFDevMap[iVar4].u32PlaneID = uStack_14_3;
    }
    return 0;
}

MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN u32VifChn, MS_BOOL bMask)
{
    MHalHDRType_e eHdrType;
    MHal_VIF_WorkMode_e eWorkMode;
    MS_U8 bCurMask = 0;
    u32 nVifDev, nPhyChn, nVifDevHdr, nVifChnHdr, nPhyChnHdr;
    u8 nPlane;

    if (HalVif_ChnID2DevID(u32VifChn, &nVifDev) != 0)
        return -1;
    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;
    eHdrType = DrvVif_GetHdrMode(nVifDev);
    eWorkMode = DrvVif_GetWorkMode(nVifDev);
    VIFLOG(VIF_LOG_LV_INFO, "[%s] u32VifChn %d, hdr mode %d, work mode %d, bMask %d\n", __FUNCTION__, u32VifChn, eHdrType, eWorkMode, bMask);
    MHal_VIF_GetInputMask(u32VifChn, &bCurMask);
    if (bCurMask == bMask)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] CheckInputMask pass ch %d , mask %d same ae before\n", __FUNCTION__, u32VifChn, bMask);
        return 0;
    }
    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || (eWorkMode == E_MHAL_VIF_WORK_MODE_RAW_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        if (DrvVif_FindNextDevID(nVifDev, 0, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s]DrvVif_FindNextDevID  FAIL line %d\n", __FUNCTION__, 346);
            return -1;
        }
        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;
        if (HalVif_ChnID2PhyChn(nVifChnHdr, &nPhyChnHdr) != 0)
            return -1;
        DrvVif_InputMaskFrameSync(nPhyChnHdr, bMask, VifInputMaskClientMI);
        DrvVif_InputMaskFrameSync(nPhyChn, bMask, VifInputMaskClientMI);
        DrvVif_SetFrameStart_MaskChange();
    }
    else
        DrvVif_InputMask(nPhyChn, bMask, VifInputMaskClientMI);
    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL || (eWorkMode == E_MHAL_VIF_WORK_MODE_RAW_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        if (DrvVif_FindNextDevID(nVifDev, 0, &nVifDevHdr, &nPlane) != 0)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s]DrvVif_FindNextDevID  FAIL line %d\n", __FUNCTION__, 383);
            return -1;
        }
        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;
        if (HalVif_ChnID2PhyChn(nVifChnHdr, &nPhyChnHdr) != 0)
            return -1;
        if (DrvVif_CheckInputMask(nPhyChnHdr, bMask) != 0)
        {
            VIFLOG(VIF_LOG_LV_ERR, "[%s] CheckInputMask FAIL ch %d, mask %d\n", __FUNCTION__, nPhyChnHdr, bMask);
            return -1;
        }
    }
    if (DrvVif_CheckInputMask(nPhyChn, bMask) == 0)
        return 0;
    VIFLOG(VIF_LOG_LV_ERR, "[%s] CheckInputMask FAIL ch %d, mask %d\n", __FUNCTION__, nPhyChn, bMask);
    return -1;
}

MS_S32 MHal_VIF_GetInputMask(MHal_VIF_CHN u32VifChn, MS_BOOL *bMask)
{
    MHalHDRType_e eHdrType;
    MHal_VIF_WorkMode_e eWorkMode;
    u32 nVifDev, nPhyChn, nVifDevHdr, nVifChnHdr, nPhyChnHdr;
    u32 u32Mask;
    u32 u32MaskHdr = 1;
    u8 nPlane;

    if (HalVif_ChnID2DevID(u32VifChn, &nVifDev) != 0)
        return -1;
    if (HalVif_ChnID2PhyChn(u32VifChn, &nPhyChn) != 0)
        return -1;

    eHdrType = DrvVif_GetHdrMode(nVifDev);
    eWorkMode = DrvVif_GetWorkMode(nVifDev);
    u32Mask = HalVif_GetSensorMask(nPhyChn);

    if (eHdrType == E_MHAL_HDR_TYPE_VC || eHdrType == E_MHAL_HDR_TYPE_DOL
        || (eWorkMode == E_MHAL_VIF_WORK_MODE_RAW_REALTIME && eHdrType == E_MHAL_HDR_TYPE_LI))
    {
        if (DrvVif_FindNextDevID(nVifDev, 0, &nVifDevHdr, &nPlane) != 0)
            return -1;
        if (HalVif_DevID2ChnID(nVifDevHdr, &nVifChnHdr) != 0)
            return -1;
        if (HalVif_ChnID2PhyChn(nVifChnHdr, &nPhyChnHdr) != 0)
            return -1;

        u32MaskHdr = HalVif_GetSensorMask(nPhyChnHdr);
    }

    *bMask = u32Mask & u32MaskHdr;
    return 0;
}

MS_U64 MHal_Vif_GetSensorFrmCnt64(MS_U32 u32VifChn)
{
    return DrvVif_GetSensorFrmCnt64(u32VifChn);
}
