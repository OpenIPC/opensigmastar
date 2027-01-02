#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vif_datatype.h"
#include "../../hal/infinity6b0/pub/vif_datatype.h"
#include "../inc/drv_vif.h"
#include "../inc/vif_log.h"
#include "../pub/drv_isp_vif.h"
#include "../../hal/infinity6b0/pub/hal_vif.h"
#include "cam_os_wrapper.h"
#include "../../hal/infinity6b0/pub/hal_dma.h"
#include "../inc/vif_common.h"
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
MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, unsigned int Param, void *pPrivateData);
MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack);
MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length);
MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN u32VifChn, MS_BOOL bMask);
MS_S32 MHal_VIF_GetInputMask(MHal_VIF_CHN u32VifChn, MS_BOOL *bMask);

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

    nChannel = 0;
    while( true )
    {
        pvVar1 = DrvVifIsp_GetHandle();
        DrvVifIsp_DMA_CompressEnable(pvVar1,0);
        pvVar1 = DrvVifIsp_GetHandle();
        DrvVifIsp_DMA_FbcEnable(pvVar1,nChannel,0);
        DrvVif_InputMask(nChannel,1,VifInputMaskClientMI);
        if (nChannel != 0) break;
        nChannel = 1;
    }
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

MS_S32 MHal_VIF_RegisterEventCallback(MHal_VIF_CHN u32VifChn, MHal_VIF_EventType_e eEventType, MHal_VIF_EventCallback_fp CallBack, unsigned int Param, void *pPrivateData)
{
    int iVar1;
    VIF_CHANNEL_e local_1c;
    MHal_VIF_EventCallback_fp p_Stack_18;

    local_1c = eEventType;
    p_Stack_18 = CallBack;
    iVar1 = HalVif_ChnID2PhyChn(u32VifChn,&local_1c);
    if (iVar1 == 0)
    {
        if (eEventType == E_VIF_EVENT_FRAME_END)
        {
            DrvVif_RegisterFrameEndCb(local_1c,CallBack,Param,pPrivateData);
            return 0;
        }
        if (eEventType == E_VIF_EVENT_FRAME_START)
        {
            DrvVif_RegisterFrameStartCb(local_1c,CallBack,Param,pPrivateData);
            return 0;
        }
        if (eEventType == E_VIF_EVENT_LINE_COUNT_HIT0)
        {
            DrvVif_RegisterLineCntCb(local_1c,CallBack,Param,pPrivateData);
            return 0;
        }
    }
    return -1;
}

MS_S32 MHal_VIF_RegisterGetPtsCallback(MHal_VIF_GetPts_fp pCallBack)
{
    extern void *pFuncGetPts;

    pFuncGetPts = pCallBack;

    return 0;
}

MS_S32 MHal_VIF_SetVIFDev2SensorPadMux(MHal_VIFDev2SnrPadMuxConf_t *pstVIFDevMap, MS_U8 u8Length)
{
    u32 uVar1;
    int iVar2;

    if (u8Length != 4)
    {
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] VIFDevMap size not matched %d \n",__FUNCTION__, (u32)u8Length);
        }
        return -1;
    }
    iVar2 = 0;
    do
    {
        if (pstVIFDevMap[iVar2].eSNRPADId != E_MHAL_SNR_PAD_ID_NA)
        {
            DrvVif_SetDev2SNRPadMap ((u8)iVar2,(u8)pstVIFDevMap[iVar2].eSNRPADId, (u8)pstVIFDevMap[iVar2].u32PlaneID);
        }
        iVar2 = iVar2 + 1;
    } while (iVar2 != 4);
    DrvVif_SetUseDefaultPadMap(0);
    return 0;
}

MS_S32 MHal_VIF_InputMask(MHal_VIF_CHN u32VifChn, MS_BOOL bMask)
{
    int iVar1;
    MHalHDRType_e MVar2;
    MHal_VIF_WorkMode_e MVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    MS_U8 nPlane;
    MS_U32 nDevID;
    u32 nPhyChn;
    MS_U32 nDevID_hdr;
    MS_U32 nChnID_hdr;
    MS_U32 nPhyChn_hdr;

    uVar5 = (u32)bMask;
    iVar1 = HalVif_ChnID2DevID(u32VifChn,&nDevID);
    if (iVar1 != 0)
    {
        return -1;
    }
    iVar1 = HalVif_ChnID2PhyChn(u32VifChn,&nPhyChn);
    if (iVar1 != 0)
    {
        return -1;
    }
    MVar2 = DrvVif_GetHdrMode(nDevID);
    MVar3 = DrvVif_GetWorkMode(nDevID);
    uVar4 = VIFLogGetEn();
    if ((int)(uVar4 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] u32VifChn %d, hdr mode %d, work mode %d, bMask %d\n",__FUNCTION__, u32VifChn,MVar2,MVar3,uVar5);
    }
    if ((MVar2 - E_MHAL_HDR_TYPE_VC < 2) || ((MVar3 == E_MHAL_VIF_WORK_MODE_RAW_REALTIME && (MVar2 == E_MHAL_HDR_TYPE_LI))))
    {
        iVar1 = DrvVif_FindNextDevID(nDevID,0,&nDevID_hdr,&nPlane);
        if (iVar1 == 0)
        {
            iVar1 = HalVif_DevID2ChnID(nDevID_hdr,&nChnID_hdr);
            if (iVar1 != 0)
            {
                return -1;
            }
            iVar1 = HalVif_ChnID2PhyChn(nChnID_hdr,&nPhyChn_hdr);
            if (iVar1 != 0)
            {
                return -1;
            }
            DrvVif_InputMaskFrameSync(nPhyChn_hdr,uVar5,VifInputMaskClientMI);
            DrvVif_InputMaskFrameSync(nPhyChn,uVar5,VifInputMaskClientMI);
            DrvVif_TriggerMaskChange();
            if (1 < MVar2 - E_MHAL_HDR_TYPE_VC) goto LAB_00045fa4;
            goto LAB_00045f88;
        }
        uVar5 = VIFLogGetEn();
        if (-1 < (int)(uVar5 << 0x1e))
        {
            return -1;
        }
        uVar6 = 0x104;
LAB_00045fbe:
        CamOsPrintf("[%s]DrvVif_FindNextDevID  FAIL line %d\n",__FUNCTION__,uVar6);
    }
    else
    {
        DrvVif_InputMask(nPhyChn,uVar5,VifInputMaskClientMI);
LAB_00045fa4:
        if ((MVar3 == E_MHAL_VIF_WORK_MODE_RAW_REALTIME) && (MVar2 == E_MHAL_HDR_TYPE_LI))
        {
LAB_00045f88:
            iVar1 = DrvVif_FindNextDevID(nDevID,0,&nDevID_hdr,&nPlane);
            if (iVar1 != 0)
            {
                uVar5 = VIFLogGetEn();
                if (-1 < (int)(uVar5 << 0x1e))
                {
                    return -1;
                }
                uVar6 = 0x129;
                goto LAB_00045fbe;
            }
            iVar1 = HalVif_DevID2ChnID(nDevID_hdr,&nChnID_hdr);
            if (iVar1 != 0)
            {
                return -1;
            }
            iVar1 = HalVif_ChnID2PhyChn(nChnID_hdr,&nPhyChn_hdr);
            if (iVar1 != 0)
            {
                return -1;
            }
            iVar1 = DrvVif_CheckInputMask(nPhyChn_hdr,uVar5);
            if (iVar1 == 0) goto LAB_00045ff2;
            uVar4 = VIFLogGetEn();
            nPhyChn = nPhyChn_hdr;
        }
        else
        {
LAB_00045ff2:
            iVar1 = DrvVif_CheckInputMask(nPhyChn,uVar5);
            if (iVar1 == 0)
            {
                return 0;
            }
            uVar4 = VIFLogGetEn();
        }
        if ((int)(uVar4 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] CheckInputMask FAIL ch %d, mask %d\n",__FUNCTION__,nPhyChn,uVar5);
        }
    }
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

