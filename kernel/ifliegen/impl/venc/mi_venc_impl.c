#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_modparam.h"
#include "mi_venc_file_access.h"
#include "hal_math.h"
#include "venc_macros.h"

extern MI_VENC_CORE_ModRes_t    g_stModRes;
extern MI_VENC_UserRcCallback_t g_stVencUserCb;

#define MI_VENC_MAX_DEV_NUM          10
#define MI_VENC_MAX_CHN_NUM          64
#define MI_VENC_MAX_ROI_NUM          16
#define MI_VENC_MAX_CUSTMAP_NUM      3
#define MI_VENC_MAX_GOP              0xffff
#define MI_VENC_MAX_QP               51
#define MI_VENC_MIN_QP               12
#define MI_VENC_MAX_QFACTOR          100
#define MI_VENC_MIN_QFACTOR          1
#define MI_VENC_DEFAULT_BITRATE      2000000
#define MI_VENC_DEFAULT_JPEG_BITRATE 1000000
#define MI_VENC_DEFAULT_GOP          30
#define MI_VENC_DEFAULT_FPS          30
#define MI_VENC_DEFAULT_STREAM_CNT   6
#define MI_VENC_STAT_TIME_1S_IN_US   997000
#define MI_VENC_STAT_TIME_10S_IN_US  9995000
#define MI_VENC_STAT_TIME_GOP_IN_US  1996000
#define MI_VENC_MAX_BUF_SIZE         0x20000000
#define MI_VENC_MONITOR_TIMEOUT      60
#define MI_VENC_MIN_INIT_PIXEL       (1280 * 720)
#define MI_VENC_MAX_WAIT_EVENT_CNT   500
#define MI_VENC_MAX_ENQUE_WAIT_CNT   100
#define MI_VENC_STOP_TIMEOUT_MS      10000
#define MI_VENC_FRM_LOST_WIN         6
#define MI_VENC_MAX_JPE_ROI_LEVEL    3
#define MI_VENC_MAX_RESOLUTION       3840
#define MI_VENC_MAX_SMARTVC_STRENGTH 16
#define MI_VENC_DEFAULT_SMARTVC_STRENGTH 5
#define MI_VENC_JPE_SUPERFRM_MIN_SIZE    272
#define MI_VENC_UBR_FLAG_LAST        1
#define MI_VENC_UBR_FLAG_CURRENT     2
#define MI_VENC_UBR_FLAG_CHANGED     4

#define MI_VENC_MIN(a, b)         ((a) < (b) ? (a) : (b))
#define MI_VENC_ALIGN32_UP(value) (((value) + 31) & ~31)

#define MI_VENC_IS_UBR(eRcMode)                                                             \
    ((eRcMode) == E_MI_VENC_RC_MODE_H264UBR || (eRcMode) == E_MI_VENC_RC_MODE_H265UBR       \
     || (eRcMode) == E_MI_VENC_RC_MODE_UBR)

#define MI_VENC_MAX_IP_PROP       100
#define MI_VENC_MAX_FRAME_SIZE    0xfffffff
#define MI_VENC_MAX_USER_DATA_LEN 1024
#define MI_VENC_MIN_OUT_PORT_SIZE 64

#define MI_VENC_IS_WRONG_TYPE(eCmd, eMod)                                                                                             \
    (((eCmd) >= E_MI_VENC_H264_CFG_START && (eCmd) < E_MI_VENC_264_IDX_MAX && (eMod) != E_MI_VENC_MODTYPE_H264E)                      \
     || ((eCmd) >= E_MI_VENC_H265_CFG_START && (eCmd) < E_MI_VENC_265_IDX_MAX && (eMod) != E_MI_VENC_MODTYPE_H265E)                   \
     || ((eCmd) >= E_MI_VENC_JPEG_CFG_START && (eCmd) < E_MI_VENC_JPEG_IDX_MAX && (eMod) != E_MI_VENC_MODTYPE_JPEGE)                  \
     || ((eCmd) >= E_MI_VENC_CFG_START && (eCmd) < E_MI_VENC_IDX_MAX && (eMod) != E_MI_VENC_MODTYPE_H264E                             \
         && (eMod) != E_MI_VENC_MODTYPE_H265E)                                                                                        \
     || ((eCmd) < E_MI_VENC_BASE_IDX_MAX && !((eMod) == E_MI_VENC_MODTYPE_H264E || (eMod) == E_MI_VENC_MODTYPE_H265E || (eMod) == E_MI_VENC_MODTYPE_JPEGE)))

static MI_U8 g_u8LuminanceQTable[64] = {
    0x10, 0x0B, 0x0A, 0x10, 0x18, 0x28, 0x33, 0x3D, 0x0C, 0x0C, 0x0E, 0x13, 0x1A, 0x3A, 0x3C, 0x37,
    0x0E, 0x0D, 0x10, 0x18, 0x28, 0x39, 0x45, 0x38, 0x0E, 0x11, 0x16, 0x1D, 0x33, 0x57, 0x50, 0x3E,
    0x12, 0x16, 0x25, 0x38, 0x44, 0x6D, 0x67, 0x4D, 0x18, 0x23, 0x37, 0x40, 0x51, 0x68, 0x71, 0x5C,
    0x31, 0x40, 0x4E, 0x57, 0x67, 0x79, 0x78, 0x65, 0x48, 0x5C, 0x5F, 0x62, 0x70, 0x64, 0x67, 0x63,
};

static MI_U8 g_u8ChrominanceQTable[64] = {
    0x11, 0x12, 0x18, 0x2F, 0x63, 0x63, 0x63, 0x63, 0x12, 0x15, 0x1A, 0x42, 0x63, 0x63, 0x63, 0x63,
    0x18, 0x1A, 0x38, 0x63, 0x63, 0x63, 0x63, 0x63, 0x2F, 0x42, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63,
    0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63,
    0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63,
};

static MI_S32 _MI_VENC_IMPL_SetRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_IMPL_RoiMode_e eMode, void *pParam);
static MI_S32 _MI_VENC_IMPL_SetJpeRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_JpegRoiCfg_t *pstVencRoiCfg);
static MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CropCfg_t *pstCropCfg);
static MI_S32 _MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
static MI_S32 _MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr);
static MI_S32 _MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY phyAddr);
static MI_S32 _MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize);
static MI_S32 _MI_VENC_IMPL_SetMapInfoAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_FrameMapAttr_t *pstMapInfoAttr);
static MI_S32 _MI_VENC_IMPL_ResetMapInfoAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes);

MI_S32 MI_VENC_IMPL_GetDefaultDevMaxResolution(MI_VENC_DEV VeDev, MI_U32 *pu32MaxWidth, MI_U32 *pu32MaxHeight)
{
    *pu32MaxWidth  = 3840;
    *pu32MaxHeight = 3840;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_InitSwGop(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32 u32ReportTimeGop = MI_VENC_STAT_TIME_GOP_IN_US;

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        MI_U32 u32GopSec = (MI_U64)pstChnRes->stCtx.u32Gop * pstChnRes->stCtx.u32SrcFrmRateDen / pstChnRes->stCtx.u32SrcFrmRateNum;

        if (u32GopSec > 0 && u32GopSec <= 6)
        {
            u32ReportTimeGop = u32GopSec * 1000000 - 4000;
        }
    }
    MI_VENC_UTIL_InitSw(&pstChnRes->stFpsGop, 0, u32ReportTimeGop, MI_VENC_CORE_ReportChnFps, pstChnRes);
    return MI_SUCCESS;
}

static MI_VENC_IMPL_Dev_e _MI_VENC_IMPL_MappingModType(MI_VENC_ModType_e eModType)
{
    MI_VENC_IMPL_Dev_e eDevType;

    switch (eModType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eDevType = E_MI_VENC_IMPL_DEV_H264;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eDevType = E_MI_VENC_IMPL_DEV_H265;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eDevType = E_MI_VENC_IMPL_DEV_JPEG;
            break;
        default:
            DBG_ERR(154, "venc type[%u] is not support!!!\n", eModType);
            eDevType = E_MI_VENC_IMPL_DEV_MAX;
            break;
    }
    return eDevType;
}

void MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS)
{
    MI_VENC_DEBUG_UpdateStatTimeInfo(VeDev, VeChn, eOps, u32PipelinelatencyInUS);
}

void MI_VENC_IMPL_Insmod(void)
{
    MI_VENC_MODPARAM_Init();
    MI_VENC_CORE_InitModRes();
    MI_VENC_DRVCFG_DriverProbe();
    MI_VENC_DRVCFG_JpeDriverProbe();
    MI_VENC_DEBUG_InitProcFs();
}

void MI_VENC_IMPL_Rmmod(void)
{
    MI_VENC_DRVCFG_DriverRemove();
    MI_VENC_DRVCFG_JpeDriverRemove();
    MI_VENC_DEBUG_DeinitProcFs();
    CamOsTsemDeinit(&g_stModRes.semLock);
}

void MI_VENC_IMPL_Init(void)
{
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(192, (char *)__FUNCTION__);
    CamOsTsemDown(&g_stModRes.semLock);
    if (g_stModRes.u32InitCnt++)
    {
        MI_VENC_INFO(196, "ms[%lld] Already Initialized:%u\n", MI_VENC_BOOT_TIME_MS(), g_stModRes.u32InitCnt);
    }
    CamOsTsemUp(&g_stModRes.semLock);
}

MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret;

    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (g_stModRes.bCreateDevInChannel[VeDev] && !g_stModRes.bQuit)
    {
        DBG_ERR(216, "Deinit dev fail. Dev%u created in creat channel, use DestroyChn to destroy dev\n", VeDev);
        return MI_ERR_VENC_BUSY;
    }
    s32Ret = MI_VENC_CORE_DeInitDev(VeDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stModRes.bCreateDevInChannel[VeDev] = FALSE;
    }
    return s32Ret;
}

void MI_VENC_IMPL_DeInit(void)
{
    MI_U8   i;
    MI_BOOL bLive = FALSE;

    CamOsTsemDown(&g_stModRes.semLock);
    if (--g_stModRes.u32InitCnt)
    {
        DBG_WRN(232, "have another bin connect MI_VENC not Deinit:%u\n", g_stModRes.u32InitCnt);
    }
    else
    {
        g_stModRes.bQuit = TRUE;
        CamOsTsemUp(&g_stModRes.semLock);
        for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
        {
            while (MI_VENC_IMPL_DeInitDev(i) == MI_ERR_VENC_EXIST)
            {
            }
        }
        CamOsTsemDown(&g_stModRes.semLock);
        g_stModRes.bQuit = FALSE;
        for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
        {
            if (g_stModRes.u8InitDev[i])
            {
                DBG_ERR(243, "dev%u is still in use, the module stays loaded\n", i);
                g_stModRes.bCreateDevInChannel[i] = FALSE;
                bLive                             = TRUE;
            }
        }
        if (bLive && !g_stModRes.bModuleHeld)
        {
            __module_get(THIS_MODULE);
        }
        else if (!bLive && g_stModRes.bModuleHeld)
        {
            module_put(THIS_MODULE);
        }
        g_stModRes.bModuleHeld = bLive;
    }
    CamOsTsemUp(&g_stModRes.semLock);
}

static void _MI_VENC_IMPL_MfeInitVui(MI_VENC_ParamH264Vui_t *pstVui, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsMemset(pstVui, 0, sizeof(*pstVui));
    pstVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag    = 0;
    pstVui->stVuiAspectRatio.u8AspectRatioIdc                = 1;
    pstVui->stVuiAspectRatio.u16SarWidth                     = 1;
    pstVui->stVuiTimeInfo.u8TimingInfoPresentFlag            = 1;
    pstVui->stVuiTimeInfo.u8FixedFrameRateFlag               = 0;
    pstVui->stVuiTimeInfo.u32NumUnitsInTick                  = 0;
    pstVui->stVuiTimeInfo.u32TimeScale                       = 0;
    pstVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag    = 0;
    pstVui->stVuiVideoSignal.u8VideoFormat                   = 5;
    pstVui->stVuiVideoSignal.u8VideoFullRangeFlag            = 1;
    pstVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag  = 0;
    pstVui->stVuiVideoSignal.u8ColourPrimaries               = 1;
    pstVui->stVuiVideoSignal.u8TransferCharacteristics       = 1;
    pstVui->stVuiVideoSignal.u8MatrixCoefficients            = 1;
    pstVui->stVuiAspectRatio.u16SarHeight                    = 1;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
}

static void _MI_VENC_IMPL_MheInitVui(MI_VENC_ParamH265Vui_t *pstVui, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsMemset(pstVui, 0, sizeof(*pstVui));
    pstVui->stVuiTimeInfo.u32TimeScale                      = 0;
    pstVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag   = 0;
    pstVui->stVuiVideoSignal.u8VideoFormat                  = 5;
    pstVui->stVuiVideoSignal.u8VideoFullRangeFlag           = 1;
    pstVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = 0;
    pstVui->stVuiVideoSignal.u8ColourPrimaries              = 1;
    pstVui->stVuiVideoSignal.u8TransferCharacteristics      = 1;
    pstVui->stVuiVideoSignal.u8MatrixCoefficients           = 1;
    pstVui->stVuiTimeInfo.u8TimingInfoPresentFlag           = 1;
    pstVui->stVuiTimeInfo.u32NumUnitsInTick                 = 0;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
}

static void _MI_VENC_IMPL_InitRcAndDeflicker(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        HAL_VENC_COMMON_RcParam_t *pstVencRcParam = &pstChnRes->stVencRcParam;

        {
            HAL_VENC_COMMON_DeflickerSeqParam_t stDeflickerSeqParam;

            CamOsMemset(&stDeflickerSeqParam, 0, sizeof(stDeflickerSeqParam));
            pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, &stDeflickerSeqParam,
                                                                   E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER);
            pstChnRes->stVencDeflicker.bEnable = TRUE;
            pstChnRes->stVencDeflicker.u8Strength0 = 7 - stDeflickerSeqParam.eDeflickerHwLevel;
            pstChnRes->stVencDeflicker.u8Strength1 = stDeflickerSeqParam.u8RcDeflickerLevel;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DEFLICKER;
        }

        pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, pstVencRcParam, E_VENC_HAL_DEFAULT_PARAM_TYPE_RC);
        pstVencRcParam->u32SrcFrmRateDen = 1;
        pstVencRcParam->eRcMode         = E_HAL_RC_MODE_FIXQP;
        pstVencRcParam->u8IQp           = 32;
        pstVencRcParam->u8PQp           = 32;
        pstVencRcParam->u32IntraPeriod  = MI_VENC_DEFAULT_GOP;
        pstVencRcParam->u32SrcFrmRateNum = MI_VENC_DEFAULT_FPS;
        pstVencRcParam->u32BitRate      = MI_VENC_DEFAULT_BITRATE;
        pstChnRes->stCtx.u32Gop           = MI_VENC_DEFAULT_GOP;
        pstChnRes->stCtx.u32TargetBitrate = MI_VENC_DEFAULT_BITRATE;
        pstChnRes->stCtx.u32SrcFrmRateNum = MI_VENC_DEFAULT_FPS;
        pstChnRes->stCtx.u32SrcFrmRateDen = 1;
        if (!pstDevRes->bInitRcParam)
        {
            CamOsMemcpy(&pstDevRes->stDefaultVencRcParam, pstVencRcParam, sizeof(HAL_VENC_COMMON_RcParam_t));
            pstDevRes->bInitRcParam = TRUE;
        }
    }
    else
    {
        HAL_JPE_DEFS_RcParams_t *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

        pstJpeRcParams->s32InitialDelay = 1000;
        pstJpeRcParams->s32BufLevel     = 8;
        pstJpeRcParams->u8QFactor       = 70;
        pstJpeRcParams->u8MaxQFactor    = 90;
        pstJpeRcParams->u8MinQFactor    = 20;
        pstJpeRcParams->s32ChangPos     = 80;
        pstJpeRcParams->eRCMod          = E_JPE_RCMOD_CQP;
        pstJpeRcParams->u32BitRate      = 20000000;
        pstJpeRcParams->u32FrmRateNum   = 0;
        pstJpeRcParams->u32FrmRateDen   = 1;
        CamOsMemcpy(pstJpeRcParams->u8YQTable, g_u8LuminanceQTable, sizeof(g_u8LuminanceQTable));
        CamOsMemcpy(pstJpeRcParams->u8CQTable, g_u8ChrominanceQTable, sizeof(g_u8ChrominanceQTable));
        if (!pstDevRes->bInitRcParam)
        {
            CamOsMemcpy(&pstDevRes->stDefaultJpeRcParams, pstJpeRcParams, sizeof(HAL_JPE_DEFS_RcParams_t));
            pstDevRes->bInitRcParam = TRUE;
        }
    }
}

static MI_S32 _MI_VENC_IMPL_SetRcAttr(MI_VENC_CHN VeChn, MI_VENC_RcAttr_t stRcAttr, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    HAL_VENC_COMMON_RcParam_t  *pstRcParam     = &pstChnRes->stVencRcParam;
    HAL_JPE_DEFS_RcParams_t *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;
    MI_S32          s32Ret         = MI_SUCCESS;

    switch (stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
        {
            MI_VENC_AttrCbr_t *pstCbr = &stRcAttr.stAttrCbr;

            if (pstCbr->u32Gop < 1 || pstCbr->u32Gop > MI_VENC_MAX_GOP || !pstCbr->u32BitRate || !pstCbr->u32SrcFrmRateNum)
            {
                DBG_ERR(433, "Cbr err param, gop:%u, bitrate:%u, fps %u\n", pstCbr->u32Gop, pstCbr->u32BitRate, pstCbr->u32SrcFrmRateNum);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_CBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultVencRcParam, sizeof(HAL_VENC_COMMON_RcParam_t));
            }
            pstRcParam->eRcMode          = E_HAL_RC_MODE_CBR;
            pstRcParam->u32IntraPeriod   = pstCbr->u32Gop;
            pstRcParam->u32SrcFrmRateNum = pstCbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen = pstCbr->u32SrcFrmRateDen > 0 ? pstCbr->u32SrcFrmRateDen : 1;
            pstRcParam->u32BitRate       = pstCbr->u32BitRate;
            pstRcParam->u8HvsqpEnable    = 1;
            pstRcParam->u8IfbcEnable     = 1;
            break;
        }
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
        {
            MI_VENC_AttrVbr_t *pstVbr = &stRcAttr.stAttrVbr;

            if (pstVbr->u32Gop < 1 || pstVbr->u32Gop > MI_VENC_MAX_GOP || !pstVbr->u32MaxBitRate || !pstVbr->u32SrcFrmRateNum
                || pstVbr->u32MaxQp > MI_VENC_MAX_QP || pstVbr->u32MinQp < MI_VENC_MIN_QP || pstVbr->u32MaxQp < pstVbr->u32MinQp)
            {
                DBG_ERR(461, "Vbr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", pstVbr->u32Gop, pstVbr->u32MaxBitRate,
                        pstVbr->u32SrcFrmRateNum, pstVbr->u32MaxQp, pstVbr->u32MinQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_VBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultVencRcParam, sizeof(HAL_VENC_COMMON_RcParam_t));
            }
            pstRcParam->eRcMode          = E_HAL_RC_MODE_VBR;
            pstRcParam->u32IntraPeriod   = pstVbr->u32Gop;
            pstRcParam->u32SrcFrmRateNum = pstVbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen = pstVbr->u32SrcFrmRateDen > 0 ? pstVbr->u32SrcFrmRateDen : 1;
            pstRcParam->u32BitRate       = pstVbr->u32MaxBitRate;
            if (pstRcParam->u8AttrMaxQp != pstVbr->u32MaxQp)
            {
                pstRcParam->u8MaxPQp    = pstVbr->u32MaxQp;
                pstRcParam->u8MaxIQp    = pstVbr->u32MaxQp;
                pstRcParam->u8AttrMaxQp = pstVbr->u32MaxQp;
            }
            if (pstRcParam->u8AttrMinQp != pstVbr->u32MinQp)
            {
                pstRcParam->u8MinPQp    = pstVbr->u32MinQp;
                pstRcParam->u8MinIQp    = pstVbr->u32MinQp;
                pstRcParam->u8AttrMinQp = pstVbr->u32MinQp;
            }
            pstRcParam->u8HvsqpEnable    = 1;
            pstRcParam->u8IfbcEnable     = 1;
            break;
        }
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
        {
            MI_VENC_AttrAvbr_t *pstAvbr = &stRcAttr.stAttrAvbr;

            if (pstAvbr->u32Gop < 1 || pstAvbr->u32Gop > MI_VENC_MAX_GOP || !pstAvbr->u32MaxBitRate || !pstAvbr->u32SrcFrmRateNum
                || pstAvbr->u32MaxQp > MI_VENC_MAX_QP || pstAvbr->u32MinQp < MI_VENC_MIN_QP || pstAvbr->u32MaxQp < pstAvbr->u32MinQp)
            {
                DBG_ERR(501, "Avbr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", pstAvbr->u32Gop, pstAvbr->u32MaxBitRate,
                        pstAvbr->u32SrcFrmRateNum, pstAvbr->u32MaxQp, pstAvbr->u32MinQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_AVBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultVencRcParam, sizeof(HAL_VENC_COMMON_RcParam_t));
            }
            pstRcParam->eRcMode          = E_HAL_RC_MODE_AVBR;
            pstRcParam->u32IntraPeriod   = pstAvbr->u32Gop;
            pstRcParam->u32SrcFrmRateNum = pstAvbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen = pstAvbr->u32SrcFrmRateDen > 0 ? pstAvbr->u32SrcFrmRateDen : 1;
            pstRcParam->u32BitRate       = pstAvbr->u32MaxBitRate;
            if (pstRcParam->u8AttrMaxQp != pstAvbr->u32MaxQp)
            {
                pstRcParam->u8MaxPQp    = pstAvbr->u32MaxQp;
                pstRcParam->u8MaxIQp    = pstAvbr->u32MaxQp;
                pstRcParam->u8AttrMaxQp = pstAvbr->u32MaxQp;
            }
            if (pstRcParam->u8AttrMinQp != pstAvbr->u32MinQp)
            {
                pstRcParam->u8MinPQp    = pstAvbr->u32MinQp;
                pstRcParam->u8MinIQp    = pstAvbr->u32MinQp;
                pstRcParam->u8AttrMinQp = pstAvbr->u32MinQp;
            }
            pstRcParam->u8HvsqpEnable    = 1;
            pstRcParam->u8IfbcEnable     = 1;
            break;
        }
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_UBR:
        {
            MI_VENC_AttrUbr_t *pstUbr = &stRcAttr.stAttrUbr;

            if (pstUbr->u32Gop < 1 || pstUbr->u32Gop > MI_VENC_MAX_GOP || !pstUbr->u32MaxBitRate || !pstUbr->u32SrcFrmRateNum
                || pstUbr->u32MaxQp > MI_VENC_MAX_QP || pstUbr->u32MinQp < MI_VENC_MIN_QP || pstUbr->u32MaxQp < pstUbr->u32MinQp)
            {
                DBG_ERR(539, "id %d Ubr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", VeChn, pstUbr->u32Gop,
                        pstUbr->u32MaxBitRate, pstUbr->u32SrcFrmRateNum, pstUbr->u32MaxQp, pstUbr->u32MinQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstRcParam->eRcMode          = E_HAL_RC_MODE_UBR;
            pstRcParam->u32IntraPeriod   = pstUbr->u32Gop;
            pstRcParam->u32SrcFrmRateNum = pstUbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen = pstUbr->u32SrcFrmRateDen > 0 ? pstUbr->u32SrcFrmRateDen : 1;
            pstRcParam->u32BitRate       = pstUbr->u32MaxBitRate;
            pstRcParam->u8MaxPQp         = pstUbr->u32MaxQp;
            pstRcParam->u8MaxIQp         = pstUbr->u32MaxQp;
            pstRcParam->u8MinPQp         = pstUbr->u32MinQp;
            pstRcParam->u8MinIQp         = pstUbr->u32MinQp;
            if (pstUbr->eUbrMode == E_MI_VENC_UBR_MODE_PIC_BIT_DISABLE)
            {
                pstRcParam->u8HvsqpEnable = 1;
                pstRcParam->u8IfbcEnable  = 1;
                pstRcParam->eUbrMode      = E_VENC_UBR_MODE_PIC_BIT_DISABLE;
            }
            else if (pstUbr->eUbrMode == E_MI_VENC_UBR_MODE_FIXED_BLOCK_QP)
            {
                pstRcParam->u8HvsqpEnable = 0;
                pstRcParam->u8IfbcEnable  = 0;
                pstRcParam->eUbrMode      = E_VENC_UBR_MODE_FIXED_BLOCK_QP;
            }
            else
            {
                pstRcParam->eUbrMode      = E_VENC_UBR_MODE_DEFAULT;
                pstRcParam->u8HvsqpEnable = 1;
                pstRcParam->u8IfbcEnable  = 1;
            }
            break;
        }
        case E_MI_VENC_RC_MODE_CVBR:
        {
            MI_VENC_AttrCvbr_t *pstCvbr = &stRcAttr.stAttrCvbr;

            if (pstCvbr->u32Gop < 1 || pstCvbr->u32Gop > MI_VENC_MAX_GOP || !pstCvbr->u32MaxBitRate
                || pstCvbr->u32MaxBitRate < pstCvbr->u32LongTermMaxBitRate || pstCvbr->u32LongTermMaxBitRate <= pstCvbr->u32LongTermMinBitRate
                || pstCvbr->u32LongTermStatsTime < 1 || pstCvbr->u32LongTermStatsTime > 1440 || pstCvbr->u32ShortTermStatsTime < 1
                || pstCvbr->u32ShortTermStatsTime > 120 || pstCvbr->u32LongTermStatsTime * 60 <= pstCvbr->u32ShortTermStatsTime)
            {
                DBG_ERR(584, "Cvbr invalid parameter, gop:%d, max rate:%d, long max:%d min:%d, stats time long:%d short:%d\n", pstCvbr->u32Gop,
                        pstCvbr->u32MaxBitRate, pstCvbr->u32LongTermMaxBitRate, pstCvbr->u32LongTermMinBitRate, pstCvbr->u32LongTermStatsTime,
                        pstCvbr->u32ShortTermStatsTime);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_CVBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultVencRcParam, sizeof(HAL_VENC_COMMON_RcParam_t));
            }
            pstRcParam->eRcMode               = E_HAL_RC_MODE_CVBR;
            pstRcParam->u32IntraPeriod        = pstCvbr->u32Gop;
            pstRcParam->u32StatTime           = pstCvbr->u32StatTime;
            pstRcParam->u32SrcFrmRateNum      = pstCvbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen      = pstCvbr->u32SrcFrmRateDen > 0 ? pstCvbr->u32SrcFrmRateDen : 1;
            pstRcParam->u32BitRate            = pstCvbr->u32MaxBitRate;
            pstRcParam->u32ShortTermStatsTime = pstCvbr->u32ShortTermStatsTime;
            pstRcParam->u32LongTermStatsTime  = pstCvbr->u32LongTermStatsTime;
            pstRcParam->u32LongTermMaxBitRate = pstCvbr->u32LongTermMaxBitRate;
            pstRcParam->u32LongTermMinBitRate = pstCvbr->u32LongTermMinBitRate;
            break;
        }
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
        {
            MI_VENC_AttrFixQp_t *pstFixQp = &stRcAttr.stAttrFixQp;

            if (pstFixQp->u32Gop < 1 || pstFixQp->u32Gop > MI_VENC_MAX_GOP || !pstFixQp->u32SrcFrmRateNum || pstFixQp->u32IQp > MI_VENC_MAX_QP
                || pstFixQp->u32IQp < MI_VENC_MIN_QP || pstFixQp->u32PQp > MI_VENC_MAX_QP || pstFixQp->u32PQp < MI_VENC_MIN_QP)
            {
                DBG_ERR(617, "fixqp err param, gop:%u, fps %u, Iqp %u Pqp %u\n", pstFixQp->u32Gop, pstFixQp->u32SrcFrmRateNum,
                        pstFixQp->u32IQp, pstFixQp->u32PQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstRcParam->eRcMode          = E_HAL_RC_MODE_FIXQP;
            pstRcParam->u32IntraPeriod   = pstFixQp->u32Gop;
            pstRcParam->u32SrcFrmRateNum = pstFixQp->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen = pstFixQp->u32SrcFrmRateDen > 0 ? pstFixQp->u32SrcFrmRateDen : 1;
            pstRcParam->u8IQp            = pstFixQp->u32IQp;
            pstRcParam->u8PQp            = pstFixQp->u32PQp;
            pstRcParam->u8HvsqpEnable    = 0;
            pstRcParam->u8IfbcEnable     = 0;
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        {
            MI_VENC_AttrMjpegCbr_t *pstCbrQp = &stRcAttr.stAttrMjpegCbr;

            if (pstJpeRcParams->eRCMod != E_JPE_RCMOD_CBR)
            {
                CamOsMemcpy(pstJpeRcParams, &pstChnRes->pstDevRes->stDefaultJpeRcParams, sizeof(HAL_JPE_DEFS_RcParams_t));
            }
            pstJpeRcParams->eRCMod        = E_JPE_RCMOD_CBR;
            pstJpeRcParams->u32FrmRateNum = pstCbrQp->u32SrcFrmRateNum;
            pstJpeRcParams->u32FrmRateDen = pstCbrQp->u32SrcFrmRateDen;
            pstJpeRcParams->u32BitRate    = pstCbrQp->u32BitRate;
            if (!pstCbrQp->u32BitRate)
            {
                DBG_WRN(647, "bitrate %d is invalid, set 1000000 instead\n", pstJpeRcParams->u32BitRate);
                pstJpeRcParams->u32BitRate = MI_VENC_DEFAULT_JPEG_BITRATE;
            }
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGVBR:
        {
            MI_VENC_AttrMjpegVbr_t *pstVbrQp = &stRcAttr.stAttrMjpegVbr;

            if (pstJpeRcParams->eRCMod != E_JPE_RCMOD_VBR)
            {
                CamOsMemcpy(pstJpeRcParams, &pstChnRes->pstDevRes->stDefaultJpeRcParams, sizeof(HAL_JPE_DEFS_RcParams_t));
            }
            pstJpeRcParams->eRCMod        = E_JPE_RCMOD_VBR;
            pstJpeRcParams->u32FrmRateNum = pstVbrQp->u32SrcFrmRateNum;
            pstJpeRcParams->u32FrmRateDen = pstVbrQp->u32SrcFrmRateDen;
            pstJpeRcParams->u32BitRate    = pstVbrQp->u32MaxBitRate;
            if (!pstVbrQp->u32MaxBitRate)
            {
                DBG_WRN(666, "bitrate %d is invalid, set 1000000 instead\n", pstJpeRcParams->u32BitRate);
                pstJpeRcParams->u32BitRate = MI_VENC_DEFAULT_JPEG_BITRATE;
            }
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
        {
            MI_VENC_AttrMjpegFixQp_t *pstFixQp = &stRcAttr.stAttrMjpegFixQp;

            pstJpeRcParams->eRCMod        = E_JPE_RCMOD_CQP;
            pstJpeRcParams->u32FrmRateNum = pstFixQp->u32SrcFrmRateNum;
            pstJpeRcParams->u32FrmRateDen = pstFixQp->u32SrcFrmRateDen;
            if (pstFixQp->u32Qfactor < MI_VENC_MIN_QFACTOR)
            {
                DBG_WRN(681, "qf:%d less than min_qf: %d, set to min_qf\n", pstFixQp->u32Qfactor, MI_VENC_MIN_QFACTOR);
                pstJpeRcParams->u8QFactor = MI_VENC_MIN_QFACTOR;
            }
            else if (pstFixQp->u32Qfactor > MI_VENC_MAX_QFACTOR)
            {
                DBG_WRN(686, "qf:%d more than max_qf: %d, set to max_qf\n", pstFixQp->u32Qfactor, MI_VENC_MAX_QFACTOR);
                pstJpeRcParams->u8QFactor = MI_VENC_MAX_QFACTOR;
            }
            else
            {
                pstJpeRcParams->u8QFactor = pstFixQp->u32Qfactor;
            }
            break;
        }
        default:
            DBG_ERR(697, "unknow rcMode 0x%x\n", stRcAttr.eRcMode);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            break;
    }

    if (stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGCBR || stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGVBR
        || stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGFIXQP)
    {
        pstChnRes->stCtx.u32Gop           = 0;
        pstChnRes->stCtx.u32TargetBitrate = pstJpeRcParams->u32BitRate;
        pstChnRes->stCtx.u32SrcFrmRateNum = pstJpeRcParams->u32FrmRateNum;
        pstChnRes->stCtx.u32SrcFrmRateDen = pstJpeRcParams->u32FrmRateDen;
    }
    else
    {
        pstChnRes->stCtx.u32Gop           = pstRcParam->u32IntraPeriod;
        pstChnRes->stCtx.u32TargetBitrate = pstRcParam->u32BitRate;
        pstChnRes->stCtx.u32SrcFrmRateNum = pstRcParam->u32SrcFrmRateNum;
        pstChnRes->stCtx.u32SrcFrmRateDen = pstRcParam->u32SrcFrmRateDen;
    }
    MI_VENC_CORE_UpdateSmartVCBitrate(pstChnRes);
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_ATTR;
    if (mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        MI_VENC_CORE_CalculateVuiTimingInfo(pstChnRes);
    }
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                 s32Ret;
    MI_S32                 s32DestroyRet;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_Dev_e     eDevType;
    MI_U32                 u32UserFrcNum;
    MI_U32                 u32UserFrcDen;
    MI_U32                 i;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstAttr)
    {
        DBG_ERR(786, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstAttr");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_IMPL_DEV_MAX)
    {
        DBG_ERR(793, "dev%u type:%u error\n", VeDev, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (eDevType == E_MI_VENC_IMPL_DEV_AV1)
    {
        DBG_ERR(798, "dev%u type:%u not support av1\n", VeDev, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = MI_VENC_CORE_CheckChnAttr(VeDev, VeChn, pstAttr);
    if (s32Ret)
    {
        DBG_ERR(805, "dev%u chn%u devtype:%d eType:%d rc mode:%d s32Ret=0x%x err\n", VeDev, VeChn, eDevType, pstAttr->stVeAttr.eType,
                pstAttr->stRcAttr.eRcMode, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (!g_stModRes.u8InitDev[VeDev])
    {
        MI_VENC_InitParam_t stInitParam;

        CamOsMemset(&stInitParam, 0, sizeof(stInitParam));
        MI_VENC_IMPL_GetDefaultDevMaxResolution(VeDev, &stInitParam.u32MaxWidth, &stInitParam.u32MaxHeight);
        DBG_WRN(816,
                "The user does not call MI_VENC_CreateDev to create the device defore using MI_VENC_CreateChn.\nBy default, (%dx%d) is used to as "
                "the maximum encoding width and height of the device%d\n",
                stInitParam.u32MaxWidth, stInitParam.u32MaxHeight, VeDev);
        s32Ret = MI_VENC_IMPL_InitDev(VeDev, &stInitParam);
        if (s32Ret && s32Ret != MI_ERR_VENC_EXIST)
        {
            DBG_ERR(823, "Init dev%u err:0x%x\n", VeDev, s32Ret);
            return s32Ret;
        }
        g_stModRes.bCreateDevInChannel[VeDev] = TRUE;
    }

    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(832, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (pstDevRes->pastChnRes[VeChn])
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_EXIST;
    }

    s32Ret = MI_VENC_CORE_AllocChnResHandle(VeDev, VeChn);
    if (s32Ret)
    {
        if (s32Ret != MI_ERR_VENC_EXIST)
        {
            MI_VENC_CORE_DeinitDevInChannel(VeDev);
        }
        CamOsTsemUp(&g_stModRes.semLock);
        return s32Ret;
    }
    pstChnRes = pstDevRes->pastChnRes[VeChn];

    MI_VENC_CORE_PmTryWake(VeDev);
    pstChnRes->stChnAttr    = *pstAttr;
    pstChnRes->eInputFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    pstChnRes->eDevType     = eDevType;
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H265E:
            pstChnRes->u32BufSize       = pstAttr->stVeAttr.stAttrH265e.u32BufSize;
            pstChnRes->stCtx.bByFrame   = pstAttr->stVeAttr.stAttrH265e.bByFrame;
            pstChnRes->stCtx.pu32W      = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
            pstChnRes->stCtx.pu32H      = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
            pstChnRes->stCtx.pu32MaxW   = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicWidth;
            pstChnRes->stCtx.pu32MaxH   = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicHeight;
            pstChnRes->stH265Dblk.disable_deblocking_filter_idc = 0;
            pstChnRes->stH265Dblk.slice_tc_offset_div2          = 0;
            pstChnRes->stH265Dblk.slice_beta_offset_div2        = 0;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
            _MI_VENC_IMPL_MheInitVui(&pstChnRes->stH265Vui, pstChnRes);
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstChnRes->u32BufSize       = pstAttr->stVeAttr.stAttrJpeg.u32BufSize;
            pstChnRes->stCtx.bByFrame   = pstAttr->stVeAttr.stAttrJpeg.bByFrame;
            pstChnRes->stCtx.pu32W      = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
            pstChnRes->stCtx.pu32H      = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
            pstChnRes->stCtx.pu32MaxW   = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth;
            pstChnRes->stCtx.pu32MaxH   = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight;
            break;
        case E_MI_VENC_MODTYPE_H264E:
        default:
            pstChnRes->u32BufSize       = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
            pstChnRes->stCtx.bByFrame   = pstAttr->stVeAttr.stAttrH264e.bByFrame;
            pstChnRes->stCtx.pu32W      = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
            pstChnRes->stCtx.pu32H      = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
            pstChnRes->stCtx.pu32MaxW   = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicWidth;
            pstChnRes->stCtx.pu32MaxH   = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicHeight;
            pstChnRes->stH264Dblk.disable_deblocking_filter_idc = 0;
            pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2    = 0;
            pstChnRes->stH264Dblk.slice_beta_offset_div2        = 0;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
            _MI_VENC_IMPL_MfeInitVui(&pstChnRes->stH264Vui, pstChnRes);
            break;
    }
    if (pstChnRes->u32BufSize > MI_VENC_MAX_BUF_SIZE)
    {
        pstChnRes->u32BufSize = MI_VENC_MAX_BUF_SIZE;
    }
    pstChnRes->stCtx.u32YuvContentW          = *pstChnRes->stCtx.pu32W;
    pstChnRes->stCtx.u32YuvContentH          = *pstChnRes->stCtx.pu32H;
    pstChnRes->stUserDynamicParam.u32SourceW = *pstChnRes->stCtx.pu32W;
    pstChnRes->stUserDynamicParam.u32SourceH = *pstChnRes->stCtx.pu32H;
    pstChnRes->stCtx.u32EncW                 = *pstChnRes->stCtx.pu32W;
    pstChnRes->stCtx.u32EncH                 = *pstChnRes->stCtx.pu32H;
    pstChnRes->u8JpeIfbcEnable               = (g_stMiVencModParam.u32JpeIfbcChnBitMask >> VeChn) & 1;
    MI_VENC_INFO(921,
                 "ms[%lld] dev%u chn%u u32BufSize:0x%x bByFrame:%u u32PicWidth:%u u32PicHeight:%u u32MaxPicWidth:%u u32MaxPicHeight:%u\n",
                 MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, pstChnRes->u32BufSize, pstChnRes->stCtx.bByFrame, *pstChnRes->stCtx.pu32W,
                 *pstChnRes->stCtx.pu32H, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH);

    s32Ret = MI_VENC_CORE_VerifyFps(pstAttr, &u32UserFrcNum, &u32UserFrcDen);
    if (s32Ret)
    {
        DBG_ERR(930, "dev%u chn%u VerifyFps fail\n", VeDev, VeChn);
        goto FREE_CHN_RES_HANDLE;
    }
    pstChnRes->stChnAttr.stRcAttr = pstAttr->stRcAttr;
    s32Ret = MI_VENC_CORE_ValidateResolution(VeDev, VeChn, &pstChnRes->stChnAttr);
    if (s32Ret)
    {
        DBG_ERR(937, "dev%d chn%d resolution verificaton err\n", VeDev, VeChn);
        goto FREE_CHN_RES_HANDLE;
    }
    if (VeChn >= pstDevRes->u32MaxChnNum)
    {
        DBG_ERR(944, "dev:%d chn id:%d need < max chn num:%d\n", VeDev, VeChn, pstDevRes->u32MaxChnNum);
        s32Ret = MI_ERR_VENC_INVALID_CHNID;
        goto FREE_CHN_RES_HANDLE;
    }
    s32Ret = MI_VENC_DEBUG_AllocChnDbgFsInfoHandle(VeDev, VeChn);
    if (s32Ret)
    {
        goto FREE_CHN_RES_HANDLE;
    }
    s32Ret = pstDevRes->pstHalDevCb->CreateInstance(pstDevRes->hHalDev, &pstChnRes->hInst, pstChnRes->eDevType, VeChn);
    if (s32Ret)
    {
        DBG_ERR(957, "CreateInstance failed for dev%u chn%u, err:0x%x\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto FREE_CHN_DBGFS_INFO;
    }

    _MI_VENC_IMPL_InitRcAndDeflicker(pstChnRes);
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_ATTR | MI_VENC_PARAM_RC_PARAM;
    s32Ret = MI_VENC_CORE_ConfigVeAttr(VeDev, VeChn, &pstChnRes->stChnAttr);
    if (s32Ret)
    {
        DBG_ERR(973, "dev%u chn%u failed to config attr, err:0x%x\n", VeDev, VeChn, s32Ret);
        goto RETURN_DESTORY_MHAL_INSTANCE;
    }
    s32Ret = _MI_VENC_IMPL_SetRcAttr(VeChn, pstChnRes->stChnAttr.stRcAttr, pstChnRes);
    if (s32Ret)
    {
        DBG_ERR(979, "dev%u chn%u failed to config attr, err:0x%x\n", VeDev, VeChn, s32Ret);
        goto RETURN_DESTORY_MHAL_INSTANCE;
    }
    s32Ret = MI_VENC_CORE_ConfigFrcPort(VeDev, VeChn, u32UserFrcNum, u32UserFrcDen, TRUE);
    if (s32Ret)
    {
        DBG_WRN(987, "dev%u chn%u ConfigFrcPort err\n", VeDev, VeChn);
    }
    pstChnRes->u32LastFrcNum = u32UserFrcNum;
    pstChnRes->u32LastFrcDen = u32UserFrcDen;
    if (MI_VENC_IS_UBR(pstChnRes->stChnAttr.stRcAttr.eRcMode))
    {
        MI_VENC_CORE_UpdateUserAttr(&pstChnRes->stChnAttr, &pstChnRes->stUserChnAttr);
        pstChnRes->u32UbrFlag = pstChnRes->u32UbrFlag & MI_VENC_UBR_FLAG_CHANGED ? pstChnRes->u32UbrFlag | MI_VENC_UBR_FLAG_CURRENT
                                                                                 : (pstChnRes->u32UbrFlag >> 1) | MI_VENC_UBR_FLAG_CURRENT;
        pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CHANGED;
    }
    if (!pstChnRes->stCtx.bByFrame
        && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E))
    {
        s32Ret = MI_VENC_CORE_EnableSliceIrq(VeDev, VeChn);
        if (s32Ret)
        {
            goto RETURN_DESTORY_MHAL_INSTANCE;
        }
    }

    pstChnRes->u32UpdateAttrCnt     = 1;
    pstChnRes->u64SeqNum            = 0;
    pstChnRes->bAllocBuffer         = TRUE;
    pstChnRes->u8ParamKeepCnt       = 0;
    pstChnRes->u32ExceptionFlag     = 0;
    pstChnRes->hRingPoolHandle      = 0;
    CamOsMemset(&pstChnRes->stUserData, 0, sizeof(pstChnRes->stUserData));
    CamOsMemset(&pstChnRes->stVatUserData, 0, sizeof(pstChnRes->stVatUserData));
    pstChnRes->u32MaxStrmCnt        = MI_VENC_DEFAULT_STREAM_CNT;
    pstChnRes->u32NextPoolMaxStrmCnt = MI_VENC_DEFAULT_STREAM_CNT;
    pstChnRes->u32MaxStrmCntPreload = -1;
    CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);
    CamOsMemset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    MI_VENC_UTIL_InitSw(&pstChnRes->stFps1s, 0, MI_VENC_STAT_TIME_1S_IN_US, MI_VENC_CORE_ReportChnFps, pstChnRes);
    MI_VENC_UTIL_InitSw(&pstChnRes->stFps10s, 0, MI_VENC_STAT_TIME_10S_IN_US, MI_VENC_CORE_ReportChnFps, pstChnRes);
    _MI_VENC_IMPL_InitSwGop(pstChnRes);
    MI_VENC_DEBUG_InitBufferFullRecordList(VeDev, VeChn);
    pstChnRes->u8MaxTaskCnt    = MI_VENC_MIN(pstDevRes->u8MaxTaskCnt, pstDevRes->stExtraCaps.u8MaxCountPerChn);
    pstChnRes->pstTaskInfoPool = CamOsMemAlloc(sizeof(MI_VENC_CORE_TaskInfo_t) * pstDevRes->stExtraCaps.u8MaxCountPerChn);
    if (!pstChnRes->pstTaskInfoPool)
    {
        DBG_ERR(1034, "dev%u chn%u alloc mem fail!\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOMEM;
        goto RETURN_DESTORY_MHAL_INSTANCE;
    }
    CamOsMemset(pstChnRes->pstTaskInfoPool, 0, sizeof(MI_VENC_CORE_TaskInfo_t) * pstDevRes->stExtraCaps.u8MaxCountPerChn);
    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_task_info);
    CamOsAtomicSet(&pstChnRes->stAtomTaskCnt, 0);
    CamOsAtomicSet(&pstChnRes->stAtomPreTaskCnt, 0);
    CamOsMemset(&pstChnRes->stMapInfo, 0, sizeof(pstChnRes->stMapInfo));
    pstChnRes->stMapInfo.s8LastEnqedBufIdx   = -1;
    pstChnRes->stMapInfo.s8LockBufIdxByUsr   = -1;
    pstChnRes->stMapInfo.s8BufIdxForUsr      = -1;
    pstChnRes->stMapInfo.s32LockBufProccessPid = -1;
    g_miSysInternalApis.mi_sys_SetMaxEnqueueTasks(pstDevRes->hMiDev, 0, VeChn, pstChnRes->u8MaxTaskCnt);
    for (i = 0; i < 2; i++)
    {
        pstChnRes->eLastCheckInTaskStatus[i]           = E_MI_SYS_TASK_DONE;
        pstChnRes->u32LastCheckInTaskStatusSeqNumber[i] = -1;
        pstChnRes->eLastDequeInTaskStatus[i]           = E_MI_SYS_TASK_DONE;
        pstChnRes->u32LastDequeInTaskStatusSeqNumber[i] = -1;
    }
    MI_VENC_DEBUG_InitStatTimeInfo(VeDev, VeChn);
    MI_VENC_DEBUG_InitFlowStatTimeIntvl(VeDev, VeChn);
    pstChnRes->bCreate = TRUE;
    MI_VENC_CORE_PmTrySleep(VeDev);
    pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt++;
    CamOsTsemUp(&g_stModRes.semLock);
    return s32Ret;

RETURN_DESTORY_MHAL_INSTANCE:
    s32DestroyRet = pstDevRes->pstHalDevCb->DestroyInstance(pstChnRes->hInst);
    if (s32DestroyRet)
    {
        DBG_ERR(1077, "Unable to destroy instance err:0x%x\n", s32DestroyRet);
    }
FREE_CHN_DBGFS_INFO:
    MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(VeDev, VeChn);
FREE_CHN_RES_HANDLE:
    MI_VENC_CORE_FreeChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DeinitDevInChannel(VeDev);
    MI_VENC_CORE_PmTrySleep(VeDev);
    CamOsTsemUp(&g_stModRes.semLock);
    DBG_ERR(1088, "[NG] Create Encode dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;

    MI_VENC_INFO(1096, "ms[%lld] dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(1098, "dev%d is invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1099, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (!g_stModRes.u8InitDev[VeDev])
    {
        DBG_ERR(1103, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(1110, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (!pstDevRes->pastChnRes[VeChn])
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt++;
    CamOsTsemUp(&g_stModRes.semLock);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32BuffState, MI_BOOL bIgnoreHeld);

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t    *pstChnRes;
    MI_VENC_CORE_ChnRes_t    *pstNextChnRes;
    MI_VENC_CORE_ChnRes_t    *pstPrevChnRes;
    MI_U32                    u32TryCnt = 0;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_BOOL                   bNeedStartChannel = FALSE;
    MI_S32                    s32RefCnt;
    MI_VENC_CORE_DevRes_t    *pstDevRes;
    MI_SYS_BindType_e         eBindType;
    MI_U8                     u8SclChnId;

    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(1141, "dev%d is invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1142, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(1147, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (!pstDevRes->pastChnRes[VeChn])
    {
        DBG_ERR(1155, "chn%u is released.\n", VeChn);
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_UNEXIST;
    }
    if (!pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt)
    {
        DBG_ERR(1163, "dev%u is not created.\n", VeDev);
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt--;
    if (pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt)
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_EXIST;
    }
    CamOsTsemUp(&g_stModRes.semLock);

    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1180, "dev%u chn%u pstChnRes:%p is not created\n", VeDev, VeChn, pstChnRes);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstChnRes->bStart == TRUE)
    {
        do
        {
            s32Ret = _MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, NULL, TRUE);
            if (s32Ret == MI_ERR_VENC_BUSY)
            {
                CamOsMsSleep(10);
            }
            else
            {
                break;
            }
        } while (u32TryCnt++ < 100);
        if (s32Ret)
        {
            DBG_ERR(1202, "dev%u chn%u stop err:0x%x\n", VeDev, VeChn, s32Ret);
            pstChnRes->u8ChnInitCnt++;
            return s32Ret;
        }
        bNeedStartChannel = TRUE;
    }

    MI_VENC_CORE_PmTryWake(VeDev);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    s32RefCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (s32RefCnt)
    {
        DBG_WRN(1215, "dev%u chn%u destory with unrelease stream%d\n", VeDev, VeChn, s32RefCnt);
    }
    if (pstChnRes->stMapInfo.s8LockBufIdxByUsr != -1)
    {
        DBG_WRN(1219, "dev%u chn%u destory without release map info, UsrIdx=%d LockPid=%d\n", VeDev, VeChn, pstChnRes->stMapInfo.s8LockBufIdxByUsr,
                pstChnRes->stMapInfo.s32LockBufProccessPid);
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(1224, "%s null ptr\n", "pstHalDevCb");
        pstChnRes->u8ChnInitCnt++;
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        MI_VENC_CORE_PmTrySleep(VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }

    pstNextChnRes = pstChnRes->pstNextChnRes;
    if (pstNextChnRes)
    {
        CamOsMutexLock(&pstNextChnRes->stMutexLock);
        pstChnRes->pstNextChnRes     = NULL;
        pstNextChnRes->pstPrevChnRes = NULL;
        if (pstHalDevCb->SetBindNextInst2)
        {
            MI_VENC_DRVCFG_SetBindNextInst_t stSetBindNextInst;

            stSetBindNextInst.phNextInst = pstNextChnRes->hInst;
            if (pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RING;
                CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumInternalHwRingBind);
            }
            if (pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstNextChnRes->pstDevRes->hMiDev, pstNextChnRes->u32ChnId, pstNextChnRes->stRealtimeOutputYuvBuf[0].u64phyAddress);
                CamOsMemset(pstNextChnRes->stRealtimeOutputYuvBuf, 0, sizeof(pstNextChnRes->stRealtimeOutputYuvBuf));
                stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RELTIME;
                CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumInternalRealtimeBind);
            }
            pstHalDevCb->SetBindNextInst2(pstChnRes->hInst, FALSE, &stSetBindNextInst);
        }
        MI_VENC_CORE_ReleaseBindCount(pstNextChnRes->pstDevRes, pstNextChnRes->eBindType, FALSE, 0);
        pstNextChnRes->bBind     = FALSE;
        pstNextChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        CamOsMutexUnlock(&pstNextChnRes->stMutexLock);
        DBG_WRN(1260, "dev%u chn%u need unbind next dev%u chn%u before destroy, please call MI_SYS_UnBindChnPort first!\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstNextChnRes->pstDevRes->u32DevId, pstNextChnRes->u32ChnId);
    }
    pstPrevChnRes = pstChnRes->pstPrevChnRes;
    if (pstPrevChnRes)
    {
        CamOsMutexLock(&pstPrevChnRes->stMutexLock);
        pstChnRes->pstPrevChnRes     = NULL;
        pstPrevChnRes->pstNextChnRes = NULL;
        if (pstHalDevCb->SetBindNextInst2)
        {
            MI_VENC_DRVCFG_SetBindNextInst_t stSetBindNextInst;

            stSetBindNextInst.phNextInst = pstChnRes->hInst;
            if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RING;
                CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumInternalHwRingBind);
            }
            if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->stRealtimeOutputYuvBuf[0].u64phyAddress);
                CamOsMemset(pstChnRes->stRealtimeOutputYuvBuf, 0, sizeof(pstChnRes->stRealtimeOutputYuvBuf));
                stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RELTIME;
                CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumInternalRealtimeBind);
            }
            pstHalDevCb->SetBindNextInst2(pstPrevChnRes->hInst, FALSE, &stSetBindNextInst);
        }
        MI_VENC_CORE_ReleaseBindCount(pstChnRes->pstDevRes, pstChnRes->eBindType, FALSE, 0);
        pstChnRes->bBind     = FALSE;
        pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        CamOsMutexUnlock(&pstPrevChnRes->stMutexLock);
        DBG_WRN(1300, "dev%u chn%u need unbind prev dev%u chn%u before destroy, please call MI_SYS_UnBindChnPort first!\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstPrevChnRes->pstDevRes->u32DevId, pstPrevChnRes->u32ChnId);
    }
    MI_VENC_DEV_UNLOCK(pstDevRes);

    if (pstChnRes->u32UbrFlag & MI_VENC_UBR_FLAG_CURRENT)
    {
        if (g_stVencUserCb.OnVencUserRcDeinit)
        {
            g_stVencUserCb.OnVencUserRcDeinit(VeDev, VeChn);
        }
    }

    s32Ret = pstChnRes->pstDevRes->pstHalDevCb->DestroyInstance(pstChnRes->hInst);
    if (s32Ret)
    {
        DBG_ERR(1317, "Unable to destroy dev%u chn%u instance err:0x%x\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto RETURN_UNLOCK_CHN;
    }

    eBindType  = pstChnRes->eBindType;
    u8SclChnId = pstChnRes->u8SclChnId;
    if (pstChnRes->stUserData.pu8Data)
    {
        CamOsMemRelease(pstChnRes->stUserData.pu8Data);
    }
    if (pstChnRes->stVatUserData.pu8Data)
    {
        CamOsMemRelease(pstChnRes->stVatUserData.pu8Data);
    }
    _MI_VENC_IMPL_ResetMapInfoAttr(VeDev, VeChn, pstChnRes);
    MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(VeDev, VeChn);
    MI_VENC_CORE_FreeCustMap(VeDev, VeChn);
    CamOsMemRelease(pstChnRes->pstTaskInfoPool);
    MI_VENC_CORE_FreeChnMemory(VeDev, VeChn);
    MI_VENC_CORE_FreeRingPool(VeDev, VeChn);
    MI_VENC_CORE_ResetChnRes(VeDev, VeChn);
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_LOCK(pstDevRes);
    MI_VENC_CORE_ReleaseBindCount(pstDevRes, eBindType, TRUE, u8SclChnId);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_CORE_FreeChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DeinitDevInChannel(VeDev);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return MI_SUCCESS;

RETURN_UNLOCK_CHN:
    pstChnRes->u8ChnInitCnt++;
    if (bNeedStartChannel == TRUE && !pstChnRes->bOwnerExit)
    {
        MI_VENC_RecvPicParam_t stRecvPicParam;

        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        stRecvPicParam.s32RecvPicNum = 0;
        MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &stRecvPicParam);
        CamOsMutexLock(&pstChnRes->stMutexLock);
    }
    DBG_ERR(1366, "Unable to stop dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(1380, "dev%d is invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1381, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1386, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(1394, "dev%u chn%u is started, please stop firstly\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto RETURN_UNLOCK_CHN;
    }
    MI_VENC_CORE_ClearRingPoolRecords(VeDev, VeChn, FALSE);

RETURN_UNLOCK_CHN:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_RecvPicParam_t stRecvPicParam;

    stRecvPicParam.s32RecvPicNum = 0;
    s32Ret                       = MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &stRecvPicParam);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32                    s32Ret = MI_SUCCESS, i;
    MI_VENC_CORE_ChnRes_t    *pstChnRes;
    MI_BOOL                   bAllocTruely = FALSE;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstRecvParam)
    {
        DBG_ERR(1430, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstRecvParam");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstRecvParam->s32RecvPicNum < 0)
    {
        DBG_ERR(1434, "dev%u chn%u s32RecvPicNum %d is illegal.\n", VeDev, VeChn, pstRecvParam->s32RecvPicNum);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1441, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_CORE_PmTryWake(VeDev);
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(1448, "%s null ptr\n", "pstHalDevCb");
        MI_VENC_CORE_PmTrySleep(VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_START);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START);

    {
        if (CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomDevPreTaskCnt))
        {
            MI_U32 u32EnqueTimeOutCnt = MI_VENC_MAX_ENQUE_WAIT_CNT;

            do
            {
                CamOsMsSleep(10);
                u32EnqueTimeOutCnt--;
            } while (u32EnqueTimeOutCnt && CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomDevPreTaskCnt));
            if (!u32EnqueTimeOutCnt)
            {
                DBG_ERR(1467, "dev%u chn%u wait %u chns enque timeout\n", VeDev, VeChn, CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomDevPreTaskCnt));
            }
        }
    }

    MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstChnRes->bStart == TRUE)
    {
        if (pstChnRes->u32ReceiveFrameCnt)
        {
            DBG_WRN(1479, "dev%u chn%u still need receive %d frame.\n", VeDev, VeChn, pstChnRes->u32ReceiveFrameCnt);
        }
        else if (pstRecvParam->s32RecvPicNum)
        {
            pstChnRes->u32ReceiveFrameCnt  = pstRecvParam->s32RecvPicNum;
            pstChnRes->bUseReceiveFrameCnt = TRUE;
        }
        else
        {
            pstChnRes->bUseReceiveFrameCnt = FALSE;
            DBG_WRN(1489, "dev%u chn%u is already started.\n", VeDev, VeChn);
        }
        if (pstChnRes->bPortsOff)
        {
            s32Ret = MI_VENC_CORE_EnableChannel(VeDev, VeChn);
        }
        goto RETURN_UNLOCK;
    }

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->bBigReset == TRUE)
    {
        MI_U32 u32ResetTimeOutCnt = MI_VENC_MAX_WAIT_EVENT_CNT;

        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        do
        {
            u32ResetTimeOutCnt--;
            CamOsMsSleep(10);
        } while (u32ResetTimeOutCnt && pstChnRes->pstDevRes->bBigReset == TRUE);
        MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
        CamOsMutexLock(&pstChnRes->stMutexLock);
        if (!u32ResetTimeOutCnt)
        {
            DBG_ERR(1513, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
        }
    }

    if (pstChnRes->bAllocBuffer == TRUE)
    {
        CamOsMemset(&pstChnRes->stVencInternalBuf, 0, sizeof(pstChnRes->stVencInternalBuf));
        if (mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstHalDevCb->SetRecRefRing)
        {
            pstHalDevCb->SetRecRefRing(pstChnRes->hInst, g_stMiVencModParam.use_ring_ref);
        }
        s32Ret = MI_VENC_CORE_AllocChnMemory(VeDev, VeChn, pstChnRes);
        if (s32Ret)
        {
            DBG_ERR(1531, "dev%u chn%u alloc internal err:0x%x\n", VeDev, VeChn, s32Ret);
            goto RETURN_UNLOCK;
        }
        pstChnRes->pstDevRes->bBspRingEnable = pstChnRes->pstDevRes->stExtraCaps.bBspRingSupport ? TRUE : FALSE;
        s32Ret = MI_VENC_CORE_CreateRingPool(VeDev, VeChn);
        if (s32Ret)
        {
            DBG_ERR(1549, "dev%u chn%u CreateRingPool err:0x%x\n", VeDev, VeChn, s32Ret);
            goto RETURN_FREE_RING_POOL;
        }
        s32Ret = MI_VENC_CORE_ConfigInstance(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, &pstChnRes->stChnAttr);
        if (s32Ret)
        {
            DBG_ERR(1557, "dev%u chn%u ConfigInstance err:0x%x\n", VeDev, VeChn, s32Ret);
            goto RETURN_FREE_RING_POOL;
        }
        if (MI_VENC_IS_UBR(pstChnRes->stChnAttr.stRcAttr.eRcMode))
        {
            MI_VENC_CORE_ExecUserRcFunc(VeDev, VeChn, pstChnRes);
        }
        pstChnRes->bAllocBuffer = FALSE;
        bAllocTruely            = TRUE;
    }

    for (i = 0; i < pstChnRes->u8MaxTaskCnt; i++)
    {
        pstChnRes->stVencInternalBuf.pstMiTaskInfo[i] = &pstChnRes->pstTaskInfoPool[i];
    }
    if (mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_U8                  u8GroupBindCnt = 0;
        MI_VENC_CORE_ChnRes_t *pstBindChnRes  = pstChnRes;

        while (pstBindChnRes)
        {
            u8GroupBindCnt++;
            pstBindChnRes = pstBindChnRes->pstNextChnRes;
        }
        pstChnRes->u8BindChnCnt = u8GroupBindCnt;
    }

    pstChnRes->bStart = TRUE;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM;
    s32Ret = MI_VENC_CORE_SetDynamicAttr(VeDev, VeChn, TRUE);
    if (s32Ret)
    {
        DBG_ERR(1604, "dev%u chn%u STREAM_ON err:0x%x\n", VeDev, VeChn, s32Ret);
        pstChnRes->bStart = FALSE;
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_STREAM;
        if (bAllocTruely)
        {
            goto RETURN_FREE_RING_POOL;
        }
        goto RETURN_UNLOCK;
    }
    pstChnRes->bStreamOn = TRUE;
    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        s32Ret = MI_VENC_CORE_EnableChannel(VeDev, VeChn);
    }
    if (!pstChnRes->bBind)
    {
        pstChnRes->bBind     = TRUE;
        pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        MI_VENC_CORE_SetInputPortBufExtConf(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_SYS_BIND_TYPE_FRAME_BASE);
    }
    pstChnRes->bStart              = TRUE;
    pstChnRes->bUseReceiveFrameCnt = !!pstRecvParam->s32RecvPicNum;
    pstChnRes->u32ReceiveFrameCnt  = pstRecvParam->s32RecvPicNum;
    pstChnRes->stInputBufInfo.u32YBufSize = 0;
    pstChnRes->bSeqIdxDropEnable          = FALSE;
    CamOsTimerInit(&pstChnRes->monitor_timer);
    CamOsTimerAdd(&pstChnRes->monitor_timer, MI_VENC_MONITOR_TIMEOUT, pstChnRes->pstDevRes, MI_VENC_CORE_WorkerThreadTimeoutMonitor);
    MI_VENC_INFO(1641, "ms[%lld] ports enable dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
    goto RETURN_UNLOCK;

RETURN_FREE_RING_POOL:
    MI_VENC_CORE_FreeChnMemory(VeDev, VeChn);
    MI_VENC_CORE_FreeRingPool(VeDev, VeChn);
    pstChnRes->bAllocBuffer = TRUE;
RETURN_UNLOCK:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                           E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                           E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_STOP);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32BuffState, MI_BOOL bIgnoreHeld)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t    *pstChnRes;
    MI_U32                    u32CheckTime = 0;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_S32                    u32RefCnt;

    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(1682, "dev%d is invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1683, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate || !pstChnRes->pstDevRes)
    {
        DBG_WRN(1688, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    if (!pstChnRes->bStart)
    {
        return MI_SUCCESS;
    }

    MI_VENC_CORE_PmTryWake(VeDev);
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(1700, "%s null ptr\n", "pstHalDevCb");
        MI_VENC_CORE_PmTrySleep(VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_STOP);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP_TO_STOP);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP);

    if (pstChnRes->pstDumpOutFd)
    {
        MI_VENC_FILE_AccessCloseFile(pstChnRes->pstDumpOutFd);
        pstChnRes->pstDumpOutFd = NULL;
    }
    if (pstChnRes->pstDevRes->hMiDev)
    {
        mi_sys_ChnBufInfo_t stChnBufInfo;

        MI_VENC_CORE_DisableChannel(VeDev, VeChn);
        if (mi_venc_impl_IsH26xDevice(VeDev))
        {
            MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
            if (pstHalDevCb->SetHskMode && !pstChnRes->pstDevRes->u64SclRingChnBitmap)
            {
                pstHalDevCb->SetHskMode(VeDev, 0);
            }
            MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        }

    WAIT_PROCESS_INPUT:
        do
        {
            s32Ret = g_miSysInternalApis.mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
            if (s32Ret)
            {
                DBG_ERR(1736, "dev%u chn%u get ChnBufInfo err:0x%x\n", VeDev, VeChn, s32Ret);
                MI_VENC_CORE_PmTrySleep(VeDev);
                return s32Ret;
            }
            u32RefCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
            if ((bIgnoreHeld || u32RefCnt <= 0) && !stChnBufInfo.au16InputPortBufPendingCnt[0] && !CamOsAtomicRead(&pstChnRes->stAtomTaskCnt)
                && !CamOsAtomicRead(&pstChnRes->stAtomPreTaskCnt) && !CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomDevPreTaskCnt))
            {
                break;
            }
            if (!g_stModRes.bQuit)
            {
                if (pu32BuffState)
                {
                    *pu32BuffState = ((u32RefCnt & 0xff) << 16) | (MI_U16)(stChnBufInfo.au16InputPortBufPendingCnt[0] << 8)
                                      | (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) & 0xff);
                }
                MI_VENC_CORE_PmTrySleep(VeDev);
                return MI_ERR_VENC_BUSY;
            }
            u32CheckTime += 100;
            CamOsMsSleep(100);
            if (u32CheckTime >= 2000)
            {
                DBG_WRN(1764, "Dev%u Chn%d stop failed, BufPendingCnt:%u StreamCnt:%u WorkingTask:%u, WaitEnqueTask:%u\n", VeDev, VeChn,
                        stChnBufInfo.au16InputPortBufPendingCnt[0], CamOsAtomicRead(&pstChnRes->StreamRefCnt),
                        CamOsAtomicRead(&pstChnRes->stAtomTaskCnt), CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomDevPreTaskCnt));
                break;
            }
        } while (u32CheckTime < 1000);
    }

    MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI)
    {
        s32Ret = MI_VENC_CORE_SetJpeRoiCfg(pstChnRes);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI;
    }
    if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
    {
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        if (u32CheckTime >= MI_VENC_STOP_TIMEOUT_MS)
        {
            DBG_ERR(1787, "dev%u chn%u tasks still running, WorkingTask:%u\n", VeDev, VeChn, CamOsAtomicRead(&pstChnRes->stAtomTaskCnt));
            MI_VENC_CORE_PmTrySleep(VeDev);
            return MI_ERR_VENC_NOTREADY;
        }
        goto WAIT_PROCESS_INPUT;
    }
    if (pstChnRes->pstDevRes && (pstChnRes->pstDevRes->bBigReset == TRUE || pstChnRes->pstDevRes->bSmallReset == TRUE))
    {
        MI_U32 u32ResetTimeOutCnt = MI_VENC_MAX_WAIT_EVENT_CNT;

        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        do
        {
            u32ResetTimeOutCnt--;
            CamOsMsSleep(10);
        } while (u32ResetTimeOutCnt && (pstChnRes->pstDevRes->bBigReset == TRUE || pstChnRes->pstDevRes->bSmallReset == TRUE));
        MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
        CamOsMutexLock(&pstChnRes->stMutexLock);
        if (!u32ResetTimeOutCnt)
        {
            DBG_ERR(1812, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
        }
    }

    if (pstHalDevCb->StreamOff)
    {
        s32Ret = pstHalDevCb->StreamOff(pstChnRes->hInst);
    }
    if (s32Ret)
    {
        DBG_ERR(1824, "dev%u chn%u stream off err:0x%x\n", VeDev, VeChn, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto RETURN_UNLOCK;
    }
    pstChnRes->bStreamOn = FALSE;
    MI_VENC_INFO(1831, "ms[%lld] ports disabled dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
    pstChnRes->bStart              = FALSE;
    pstChnRes->bUseReceiveFrameCnt = FALSE;
    pstChnRes->u32ReceiveFrameCnt  = 0;
    pstChnRes->pstDevRes->u64VencIfcRingChnBitmap &= ~(1ULL << VeChn);
    pstChnRes->u8BindChnCnt = 0;
    CamOsTimerDeleteSync(&pstChnRes->monitor_timer);
    CamOsTimerDeinit(&pstChnRes->monitor_timer);

RETURN_UNLOCK:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
    if (pstChnRes->bStart == TRUE)
    {
        MI_VENC_CORE_EnableChannel(VeDev, VeChn);
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_STOP);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32BuffState)
{
    return _MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, pu32BuffState, FALSE);
}

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    mi_sys_ChnBufInfo_t    stChnBufInfo;
    MI_U32                 u321stRingBufUnreadCount = 0;
    MI_U32                 u32CurRingBufUnreadCount = 0;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstStat)
    {
        DBG_ERR(1870, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStat");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1875, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_QUERY_TO_QUERY);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_QUERY);

    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (!pstChnRes->hRingPoolHandle)
    {
        DBG_ERR(1887, "dev%u chn%u ring pool handle is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto RETURN_UNLOCK_CHN;
    }
    s32Ret = g_miSysInternalApis.mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
    if (s32Ret)
    {
        DBG_ERR(1895, "dev%u chn%u unable to get ChnBufInfo\n", VeDev, VeChn);
        goto RETURN_UNLOCK_CHN;
    }
    if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                  &u321stRingBufUnreadCount);
    }
    if (pstChnRes->hRingPoolHandle)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                  &u32CurRingBufUnreadCount);
    }
    pstStat->u32LeftStreamFrames = u321stRingBufUnreadCount + u32CurRingBufUnreadCount;
    pstStat->u32LeftPics         = stChnBufInfo.au16InputPortBufPendingCnt[0];
    if (u321stRingBufUnreadCount)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetHeadRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                     &pstStat->u32CurPacks);
    }
    else if (u32CurRingBufUnreadCount)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetHeadRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                     &pstStat->u32CurPacks);
    }
    else
    {
        pstStat->u32CurPacks = 0;
    }
    if (pstChnRes->bRequestIdrInstant == TRUE)
    {
        pstStat->u32CurPacks = 0;
    }
    pstStat->u32LeftRecvPics       = 0;
    pstStat->u32LeftEncPics        = 0;
    if (!pstStat->u32LeftStreamFrames)
    {
        pstChnRes->u32LeftStreamBytes = 0;
    }
    pstStat->u32LeftStreamBytes    = pstChnRes->u32LeftStreamBytes;
    pstStat->u32LeftStreamMillisec = (MI_U64)pstStat->u32LeftStreamFrames * pstChnRes->stCtx.u32SrcFrmRateDen * 1000 / pstChnRes->stCtx.u32SrcFrmRateNum;
    pstStat->u32FrmRateNum         = pstChnRes->stStat1s.u16Fps * 0x10001 + pstChnRes->stStat1s.u16FpsFrac * 0x10001 / 100;
    pstStat->u32FrmRateDen         = 0x10001;
    pstStat->u32BitRate            = pstChnRes->stStat1s.u32Kbps;
    pstChnRes->u32QueryCnt++;

RETURN_UNLOCK_CHN:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_QUERY);
    return s32Ret;
}

static void _MI_VENC_IMPL_CheckValidQp(char *ps8MaxQpType, char *ps8MinQpType, uint32 *pu32MaxQpValue, uint32 *pu32MinQpValue)
{
    if (*pu32MaxQpValue < MI_VENC_MIN_QP || *pu32MaxQpValue > MI_VENC_MAX_QP)
    {
        DBG_WRN(1965, "%s:%u outof boundray, modified to %u\n", ps8MaxQpType, *pu32MaxQpValue, MI_VENC_MAX_QP);
        *pu32MaxQpValue = MI_VENC_MAX_QP;
    }
    if (*pu32MinQpValue < MI_VENC_MIN_QP || *pu32MinQpValue > MI_VENC_MAX_QP)
    {
        DBG_WRN(1970, "%s:%u boundray, modified to %u\n", ps8MinQpType, *pu32MinQpValue, MI_VENC_MIN_QP);
        *pu32MinQpValue = MI_VENC_MIN_QP;
    }
}

static MI_S32 _MI_VENC_IMPL_SetParamRcAdvance(MI_VENC_CORE_ChnRes_t *pstChnRes, void *pstParams)
{
    MI_VENC_RcParam_t *pstRcParam     = pstParams;
    MI_S32             s32Ret         = MI_SUCCESS;
    HAL_VENC_COMMON_RcParam_t     *pstHalRcParam  = &pstChnRes->stVencRcParam;
    HAL_JPE_DEFS_RcParams_t    *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

    switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
        {
            MI_VENC_ParamCbr_t *pstParamCbr = &pstRcParam->stParamCbr;

            _MI_VENC_IMPL_CheckValidQp("maxQp", "minQp", &pstParamCbr->u32MaxQp, &pstParamCbr->u32MinQp);
            _MI_VENC_IMPL_CheckValidQp("maxIQp", "minIQp", &pstParamCbr->u32MaxIQp, &pstParamCbr->u32MinIQp);
            if (pstParamCbr->u32MaxQp < pstParamCbr->u32MinQp || pstParamCbr->u32MaxIQp < pstParamCbr->u32MinIQp
                || pstParamCbr->u32MaxIPProp > MI_VENC_MAX_IP_PROP || pstParamCbr->u32MaxISize > MI_VENC_MAX_FRAME_SIZE
                || pstParamCbr->u32MaxPSize > MI_VENC_MAX_FRAME_SIZE)
            {
                DBG_ERR(2002, "Cbr err advance param, maxQp %u minQp %u maxIQp %u minIQp %u, maxIPProp %u maxISize %u minISize %u\n",
                        pstParamCbr->u32MaxQp, pstParamCbr->u32MinQp, pstParamCbr->u32MaxIQp, pstParamCbr->u32MinIQp, pstParamCbr->u32MaxIPProp,
                        pstParamCbr->u32MaxISize, pstParamCbr->u32MaxPSize);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            pstHalRcParam->u8MaxPQp     = pstParamCbr->u32MaxQp;
            pstHalRcParam->u8MinPQp     = pstParamCbr->u32MinQp;
            pstHalRcParam->s8IQPDelta   = pstParamCbr->s32IPQPDelta;
            pstHalRcParam->u8MaxIQp     = pstParamCbr->u32MaxIQp;
            pstHalRcParam->u8MinIQp     = pstParamCbr->u32MinIQp;
            pstHalRcParam->u16MaxIPProp = pstParamCbr->u32MaxIPProp;
            pstHalRcParam->u32MaxISize  = pstParamCbr->u32MaxISize;
            pstHalRcParam->u32MaxPSize  = pstParamCbr->u32MaxPSize;
            break;
        }
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
        {
            MI_VENC_ParamVbr_t *pstParamVbr = &pstRcParam->stParamVBR;

            _MI_VENC_IMPL_CheckValidQp("maxIQp", "minIQp", &pstParamVbr->u32MaxIQp, &pstParamVbr->u32MinIQp);
            _MI_VENC_IMPL_CheckValidQp("maxQp", "minQp", &pstParamVbr->u32MaxQp, &pstParamVbr->u32MinQp);
            if (pstParamVbr->u32MaxIQp < pstParamVbr->u32MinIQp || pstParamVbr->u32MaxQp < pstParamVbr->u32MinQp
                || pstParamVbr->u32MaxIPProp > MI_VENC_MAX_IP_PROP || pstParamVbr->u32MaxISize > MI_VENC_MAX_FRAME_SIZE
                || pstParamVbr->u32MaxPSize > MI_VENC_MAX_FRAME_SIZE || pstParamVbr->s32ChangePos < 50 || pstParamVbr->s32ChangePos > 100)
            {
                DBG_ERR(2033, "Vbr err advance param, maxIQP %u, MinIQP %u, changPos %u, u32MaxIPProp %u, maxISize %u, MaxPSize %u\n",
                        pstParamVbr->u32MaxIQp, pstParamVbr->u32MinIQp, pstParamVbr->s32ChangePos, pstParamVbr->u32MaxIPProp,
                        pstParamVbr->u32MaxISize, pstParamVbr->u32MaxPSize);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            pstHalRcParam->u8MaxPQp     = pstParamVbr->u32MaxQp;
            pstHalRcParam->u8MinPQp     = pstParamVbr->u32MinQp;
            pstHalRcParam->s8IQPDelta   = pstParamVbr->s32IPQPDelta;
            pstHalRcParam->u8ChangePos  = pstParamVbr->s32ChangePos;
            pstHalRcParam->u8MaxIQp     = pstParamVbr->u32MaxIQp;
            pstHalRcParam->u8MinIQp     = pstParamVbr->u32MinIQp;
            pstHalRcParam->u16MaxIPProp = pstParamVbr->u32MaxIPProp;
            pstHalRcParam->u32MaxISize  = pstParamVbr->u32MaxISize;
            pstHalRcParam->u32MaxPSize  = pstParamVbr->u32MaxPSize;
            break;
        }
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
        {
            MI_VENC_ParamAvbr_t *pstParamAvbr = &pstRcParam->stParamAvbr;

            _MI_VENC_IMPL_CheckValidQp("maxIQp", "minIQp", &pstParamAvbr->u32MaxIQp, &pstParamAvbr->u32MinIQp);
            _MI_VENC_IMPL_CheckValidQp("maxQp", "minQp", &pstParamAvbr->u32MaxQp, &pstParamAvbr->u32MinQp);
            if (pstParamAvbr->u32MaxIQp < pstParamAvbr->u32MinIQp || pstParamAvbr->u32MaxQp < pstParamAvbr->u32MinQp
                || pstParamAvbr->u32MaxIPProp > MI_VENC_MAX_IP_PROP || pstParamAvbr->u32MaxISize > MI_VENC_MAX_FRAME_SIZE
                || pstParamAvbr->u32MaxPSize > MI_VENC_MAX_FRAME_SIZE || pstParamAvbr->s32ChangePos < 50 || pstParamAvbr->s32ChangePos > 100
                || pstParamAvbr->u32MinStillPercent < 5 || pstParamAvbr->u32MinStillPercent > 100 || pstParamAvbr->u32MotionSensitivity < 20
                || pstParamAvbr->u32MotionSensitivity > 100)
            {
                DBG_ERR(2069,
                        "Avbr err advance param, MaxIQP %u, MinIQP %u, changPos %u, u32MaxIPProp %u, u32MaxISize %u, u32MaxPSize %u, "
                        "u32MinStillPercent %u, u32MotionSensitivity %u\n",
                        pstParamAvbr->u32MaxIQp, pstParamAvbr->u32MinIQp, pstParamAvbr->s32ChangePos, pstParamAvbr->u32MaxIPProp,
                        pstParamAvbr->u32MaxISize, pstParamAvbr->u32MaxPSize, pstParamAvbr->u32MinStillPercent, pstParamAvbr->u32MotionSensitivity);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            pstHalRcParam->u8MaxPQp            = pstParamAvbr->u32MaxQp;
            pstHalRcParam->u8MinPQp            = pstParamAvbr->u32MinQp;
            pstHalRcParam->s8IQPDelta          = pstParamAvbr->s32IPQPDelta;
            pstHalRcParam->u8ChangePos         = pstParamAvbr->s32ChangePos;
            pstHalRcParam->u8MaxIQp            = pstParamAvbr->u32MaxIQp;
            pstHalRcParam->u8MinIQp            = pstParamAvbr->u32MinIQp;
            pstHalRcParam->u16MaxIPProp        = pstParamAvbr->u32MaxIPProp;
            pstHalRcParam->u32MaxISize         = pstParamAvbr->u32MaxISize;
            pstHalRcParam->u32MaxPSize         = pstParamAvbr->u32MaxPSize;
            pstHalRcParam->u8MinStillPercent   = pstParamAvbr->u32MinStillPercent;
            pstHalRcParam->u8MaxStillQp        = pstParamAvbr->u32MaxStillQp;
            pstHalRcParam->u8MotionSensitivity = pstParamAvbr->u32MotionSensitivity;
            break;
        }
        case E_MI_VENC_RC_MODE_CVBR:
        {
            MI_VENC_ParamCvbr_t *pstParamCvbr = &pstRcParam->stParamCvbr;

            _MI_VENC_IMPL_CheckValidQp("maxIQp", "minIQp", &pstParamCvbr->u32MaxIQp, &pstParamCvbr->u32MinIQp);
            _MI_VENC_IMPL_CheckValidQp("maxQp", "minQp", &pstParamCvbr->u32MaxQp, &pstParamCvbr->u32MinQp);
            if (pstParamCvbr->u32MaxQp < pstParamCvbr->u32MinQp || pstParamCvbr->u32MaxIQp < pstParamCvbr->u32MinIQp
                || pstParamCvbr->u32MaxIPProp > MI_VENC_MAX_IP_PROP || pstParamCvbr->u32MaxISize > MI_VENC_MAX_FRAME_SIZE
                || pstParamCvbr->u32MaxPSize > MI_VENC_MAX_FRAME_SIZE)
            {
                DBG_ERR(2102, "[%s_%d] Avbr err advance param, maxIQP %u, MinIQP %u, u32MaxIPProp %u, maxISize %u, MaxPSize %u\n", __FUNCTION__,
                        2102, pstParamCvbr->u32MaxIQp, pstParamCvbr->u32MinIQp, pstParamCvbr->u32MaxIPProp, pstParamCvbr->u32MaxISize,
                        pstParamCvbr->u32MaxPSize);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            pstHalRcParam->s8IQPDelta   = pstParamCvbr->s32IPQPDelta;
            pstHalRcParam->u8MaxIQp     = pstParamCvbr->u32MaxIQp;
            pstHalRcParam->u8MinIQp     = pstParamCvbr->u32MinIQp;
            pstHalRcParam->u16MaxIPProp = pstParamCvbr->u32MaxIPProp;
            pstHalRcParam->u32MaxISize  = pstParamCvbr->u32MaxISize;
            pstHalRcParam->u32MaxPSize  = pstParamCvbr->u32MaxPSize;
            pstHalRcParam->u8MaxPQp     = pstParamCvbr->u32MaxQp;
            pstHalRcParam->u8MinPQp     = pstParamCvbr->u32MinQp;
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        {
            MI_VENC_ParamMjpegCbr_t *pstParamMjpegCbr = &pstRcParam->stParamMjpegCbr;

            pstJpeRcParams->u8MaxQFactor = pstParamMjpegCbr->u32MaxQfactor;
            if (pstParamMjpegCbr->u32MaxQfactor < MI_VENC_MIN_QFACTOR || pstParamMjpegCbr->u32MaxQfactor > MI_VENC_MAX_QFACTOR
                || pstParamMjpegCbr->u32MaxQfactor < pstJpeRcParams->u8MinQFactor)
            {
                DBG_WRN(2127, "maxqp %u is invalid, set %d instead\n", pstParamMjpegCbr->u32MaxQfactor, MI_VENC_MAX_QFACTOR);
                pstJpeRcParams->u8MaxQFactor = MI_VENC_MAX_QFACTOR;
            }
            pstJpeRcParams->u8MinQFactor = pstParamMjpegCbr->u32MinQfactor;
            if (pstParamMjpegCbr->u32MinQfactor < MI_VENC_MIN_QFACTOR || pstParamMjpegCbr->u32MinQfactor > MI_VENC_MAX_QFACTOR
                || pstJpeRcParams->u8MinQFactor > pstJpeRcParams->u8MaxQFactor)
            {
                DBG_WRN(2134, "minqp %d is invalid, set %d instead\n", pstParamMjpegCbr->u32MinQfactor, MI_VENC_MIN_QFACTOR);
                pstJpeRcParams->u8MinQFactor = MI_VENC_MIN_QFACTOR;
            }
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGVBR:
        {
            MI_VENC_ParamMjpegVbr_t *pstParamMjpegVbr = &pstRcParam->stParamMjpegVbr;

            pstJpeRcParams->u8MaxQFactor = pstParamMjpegVbr->u32MaxQfactor;
            if (pstParamMjpegVbr->u32MaxQfactor < MI_VENC_MIN_QFACTOR || pstParamMjpegVbr->u32MaxQfactor > MI_VENC_MAX_QFACTOR
                || pstParamMjpegVbr->u32MaxQfactor < pstJpeRcParams->u8MinQFactor)
            {
                DBG_WRN(2147, "maxqp %u is invalid, set %d instead\n", pstParamMjpegVbr->u32MaxQfactor, MI_VENC_MAX_QFACTOR);
                pstJpeRcParams->u8MaxQFactor = MI_VENC_MAX_QFACTOR;
            }
            pstJpeRcParams->u8MinQFactor = pstParamMjpegVbr->u32MinQfactor;
            if (pstParamMjpegVbr->u32MinQfactor < MI_VENC_MIN_QFACTOR || pstParamMjpegVbr->u32MinQfactor > MI_VENC_MAX_QFACTOR
                || pstParamMjpegVbr->u32MinQfactor > pstJpeRcParams->u8MaxQFactor)
            {
                DBG_WRN(2154, "minqp %d is invalid, set %d instead\n", pstParamMjpegVbr->u32MinQfactor, MI_VENC_MIN_QFACTOR);
                pstJpeRcParams->u8MinQFactor = MI_VENC_MIN_QFACTOR;
            }
            pstJpeRcParams->s32ChangPos = pstParamMjpegVbr->s32ChangePos;
            if (pstParamMjpegVbr->s32ChangePos < 1 || pstParamMjpegVbr->s32ChangePos > 99)
            {
                DBG_WRN(2160, "chang pos %d is invalid, set 80 instead\n", pstJpeRcParams->s32ChangPos);
                pstJpeRcParams->s32ChangPos = 80;
            }
            break;
        }
        default:
            DBG_ERR(2167, "unknow rcMode 0x%x\n", pstChnRes->stChnAttr.stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_PARAM;
    return s32Ret;
}

static void _MI_VENC_IMPL_SetParamIntraRefresh(MI_VENC_CORE_ChnRes_t *pstChnRes, void *pstParams)
{
    MI_VENC_IntraRefresh_t *pstIntraRefresh         = pstParams;
    int32                   s32IntraRefreshSeqEn    = !!pstIntraRefresh->bEnable;
    uint32                  u32RefreshLineNum       = 0;
    uint8                   u8IntraRefreshPosFactor = 0;
    const uint8             u8HwCommonUint          = 2;
    uint8                   u8IntraRefreshMb        = 0;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        u32RefreshLineNum       = (pstIntraRefresh->u32RefreshLineNum + u8HwCommonUint - 1) / u8HwCommonUint;
        u8IntraRefreshMb        = 32;
        u8IntraRefreshPosFactor = 1;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        u32RefreshLineNum       = (pstIntraRefresh->u32RefreshLineNum + u8HwCommonUint - 1) / u8HwCommonUint;
        u8IntraRefreshMb        = 64;
        u8IntraRefreshPosFactor = 2;
    }
    if (pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn != s32IntraRefreshSeqEn
        || pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum != u32RefreshLineNum)
    {
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn     = s32IntraRefreshSeqEn;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum   = u32RefreshLineNum;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshMb        = u8IntraRefreshMb;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPosFactor = u8IntraRefreshPosFactor;
        if (!pstChnRes->stUserDynamicParam.bSetRes)
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_INTRA_REFRESH;
        }
    }
}

static void _MI_VENC_IMPL_SetParamH264Dbk(MI_VENC_CORE_ChnRes_t *pstChnRes, void *pstParams)
{
    MI_VENC_ParamH264Dblk_t *pstDblkParam       = pstParams;
    int32                    s32AlphaOffsetDiv2 = pstDblkParam->slice_alpha_c0_offset_div2;
    int32                    s32BetaOffsetDiv2  = pstDblkParam->slice_beta_offset_div2;

    if (s32AlphaOffsetDiv2 < -6 || s32AlphaOffsetDiv2 > 6)
    {
        s32AlphaOffsetDiv2 = HAL_MATH_IntClip3(-6, 6, s32AlphaOffsetDiv2);
        DBG_WRN(2239, "alpha offset:%d,out of[-6,6],set %d\n", pstDblkParam->slice_alpha_c0_offset_div2, s32AlphaOffsetDiv2);
    }
    if (s32BetaOffsetDiv2 < -6 || s32BetaOffsetDiv2 > 6)
    {
        s32BetaOffsetDiv2 = HAL_MATH_IntClip3(-6, 6, s32BetaOffsetDiv2);
        DBG_WRN(2245, "beta offset: %d,out of[-6,6],set %d\n", pstDblkParam->slice_beta_offset_div2, s32BetaOffsetDiv2);
    }
    if (pstDblkParam->disable_deblocking_filter_idc != pstChnRes->stH264Dblk.disable_deblocking_filter_idc
        || pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 != s32AlphaOffsetDiv2
        || pstChnRes->stH264Dblk.slice_beta_offset_div2 != s32BetaOffsetDiv2)
    {
        pstChnRes->stH264Dblk.disable_deblocking_filter_idc = pstDblkParam->disable_deblocking_filter_idc;
        pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2    = s32AlphaOffsetDiv2;
        pstChnRes->stH264Dblk.slice_beta_offset_div2        = s32BetaOffsetDiv2;
        pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
    }
}

static MI_S32 _MI_VENC_IMPL_SetParamH265Dbk(MI_VENC_CORE_ChnRes_t *pstChnRes, void *pstParams)
{
    MI_VENC_ParamH265Dblk_t *pstDblkParam       = pstParams;
    int32                    s32AlphaOffsetDiv2 = pstDblkParam->slice_tc_offset_div2;
    int32                    s32BetaOffsetDiv2  = pstDblkParam->slice_beta_offset_div2;

    if (s32AlphaOffsetDiv2 < -6 || s32AlphaOffsetDiv2 > 6)
    {
        s32AlphaOffsetDiv2 = HAL_MATH_IntClip3(-6, 6, s32AlphaOffsetDiv2);
        DBG_WRN(2271, "tc offset: %d, out of[-6,6],set to %d\n", pstDblkParam->slice_tc_offset_div2, s32AlphaOffsetDiv2);
    }
    if (s32BetaOffsetDiv2 < -6 || s32BetaOffsetDiv2 > 6)
    {
        s32BetaOffsetDiv2 = HAL_MATH_IntClip3(-6, 6, s32BetaOffsetDiv2);
        DBG_WRN(2276, "beta offset: %d, out of[-6,6],set to %d\n", pstDblkParam->slice_beta_offset_div2, s32BetaOffsetDiv2);
    }
    if (pstDblkParam->disable_deblocking_filter_idc > 2)
    {
        DBG_ERR(2283, "deblocking idc param invalid %d\n", pstDblkParam->disable_deblocking_filter_idc);
        return MI_SUCCESS;
    }
    if (pstDblkParam->disable_deblocking_filter_idc != pstChnRes->stH265Dblk.disable_deblocking_filter_idc
        || pstChnRes->stH265Dblk.slice_tc_offset_div2 != s32AlphaOffsetDiv2
        || pstChnRes->stH265Dblk.slice_beta_offset_div2 != s32BetaOffsetDiv2)
    {
        pstChnRes->stH265Dblk.disable_deblocking_filter_idc = pstDblkParam->disable_deblocking_filter_idc;
        pstChnRes->stH265Dblk.slice_tc_offset_div2          = s32AlphaOffsetDiv2;
        pstChnRes->stH265Dblk.slice_beta_offset_div2        = s32BetaOffsetDiv2;
        pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstParams)
    {
        DBG_ERR(2348, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstParams");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if ((eType == E_MI_VENC_BASE_POOL_DATA && !pstChnRes) || (eType != E_MI_VENC_BASE_POOL_DATA && (!pstChnRes || !pstChnRes->bCreate)))
    {
        DBG_WRN(2354, "dev%u chn%u eType0x%X is not created.\n", VeDev, VeChn, eType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (MI_VENC_IS_WRONG_TYPE(eType, pstChnRes->stChnAttr.stVeAttr.eType))
    {
        DBG_ERR(2386, "dev%u chn%u eType0x%x wrong type:%u\n", VeDev, VeChn, eType, pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsMutexLock(&pstChnRes->stMutexLock);
    switch (eType)
    {
        case E_MI_VENC_BASE_MAX_STREAM_CNT:
        {
            MI_U32 *pu32MaxStrmCnt = pstParams;

            if (!*pu32MaxStrmCnt)
            {
                DBG_ERR(2398, "Max stream cnt need > 0\n");
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstChnRes->htmpRingPoolHandle && pstChnRes->u32GetStreamCnt && !pstChnRes->b2PoolExistandSwitchedto2nd)
            {
                pstChnRes->u32NextPoolMaxStrmCnt = *pu32MaxStrmCnt;
            }
            else
            {
                pstChnRes->u32MaxStrmCnt = *pu32MaxStrmCnt;
            }
            break;
        }
        case E_MI_VENC_BASE_POOL_DATA:
        {
            if (pstChnRes->pstPollFile)
            {
                MI_SYS_POLL_ReleasePollFd(&pstChnRes->pstPollFile);
                pstChnRes->pstPollFile = NULL;
            }
            break;
        }
        case E_MI_VENC_BASE_RC_PRIORITY:
        {
            MI_VENC_RcPriority_e *peRcPriority = pstParams;

            if (*peRcPriority != E_MI_VENC_RC_PRIORITY_BITRATE_FIRST && *peRcPriority != E_MI_VENC_RC_PRIORITY_FRAMEBITS_FIRST)
            {
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (!pstChnRes->stCtx.u32TargetBitrate)
            {
                DBG_WRN(2442, "Set RC priority under Fixed QP!\n");
            }
            pstChnRes->eRcPriority = *peRcPriority;
            break;
        }
        case E_MI_VENC_BASE_RC:
        {
            s32Ret = _MI_VENC_IMPL_SetParamRcAdvance(pstChnRes, pstParams);
            break;
        }
        case E_MI_VENC_BASE_CROP:
        {
            MI_VENC_CropCfg_t *pstCropCfg = pstParams;

            s32Ret = _MI_VENC_IMPL_SetCrop(VeDev, VeChn, pstChnRes, pstCropCfg);
            break;
        }
        case E_MI_VENC_BASE_USER_DATA:
        {
            MI_VENC_IMPL_UserData_t *pstUserData = pstParams;

            if (pstUserData->u32Len < 1 || pstUserData->u32Len > MI_VENC_MAX_USER_DATA_LEN)
            {
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (!pstChnRes->stUserData.pu8Data)
            {
                pstChnRes->stUserData.pu8Data = CamOsMemAlloc(MI_VENC_MAX_USER_DATA_LEN);
                if (!pstChnRes->stUserData.pu8Data)
                {
                    s32Ret = MI_ERR_VENC_NOBUF;
                    DBG_ERR(2472, "dev%u chn%u kmalloc fail\n", VeDev, VeChn);
                    break;
                }
            }
            if (CamOsCopyFromUpperLayer(pstChnRes->stUserData.pu8Data, pstUserData->pu8Data, pstUserData->u32Len))
            {
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstChnRes->stUserData.u32Len = pstUserData->u32Len;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_USER_DATA;
            break;
        }
        case E_MI_VENC_REQUEST_IDR:
        {
            MI_BOOL *pbInstant = pstParams;

            if (!pstChnRes->bStart)
            {
                s32Ret = MI_ERR_VENC_CHN_NOT_STARTED;
                DBG_ERR(2490, "dev%u chn%u not start\n", VeDev, VeChn);
                break;
            }
            pstChnRes->bRequestIdr = TRUE;
            if (*pbInstant && !pstChnRes->stCtx.bByFrame)
            {
                DBG_WRN(2498, "dev%u chn%u not support bInstant=TRUE when bByFrame is False RequestIdr still OK\n", VeDev, VeChn);
                break;
            }
            pstChnRes->bRequestIdrInstant = *pbInstant;
            if (pstChnRes->bRequestIdrInstant)
            {
                MI_VENC_CORE_ModifyAllUnreadRecordDrop(VeDev, VeChn);
                MI_VENC_CORE_ClearRingPoolRecords(VeDev, VeChn, TRUE);
            }
            break;
        }
        case E_MI_VENC_REFERENCE_TYPE:
        {
            MI_VENC_ParamRef_t *pstRefParam = pstParams;

            if (pstRefParam->bEnablePred != pstChnRes->stRefParam.bEnablePred || pstRefParam->u32Base != pstChnRes->stRefParam.u32Base
                || pstRefParam->u32Enhance != pstChnRes->stRefParam.u32Enhance)
            {
                pstChnRes->stRefParam = *pstRefParam;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_REF_PARAM | MI_VENC_PARAM_STREAM;
            }
            break;
        }
        case E_MI_VENC_BASE_FRAME_LOST_STRATEGY:
        {
            MI_VENC_ParamFrameLost_t *pstFrmLostParam = pstParams;
            int                       i;
            MI_U32                    u32MaxBytes;

            if (pstFrmLostParam->eFrmLostMode != E_MI_VENC_FRMLOST_NORMAL && pstFrmLostParam->eFrmLostMode != E_MI_VENC_FRMLOST_PSKIP)
            {
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            if (pstFrmLostParam->eFrmLostMode == E_MI_VENC_FRMLOST_NORMAL)
            {
                DBG_WRN(2542, "unsupport frmlost_nomal,modify to frmlost_pskip\n");
                pstFrmLostParam->eFrmLostMode = E_MI_VENC_FRMLOST_PSKIP;
            }
            pstChnRes->stFrameLost = *pstFrmLostParam;
            CamOsMemset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
            pstChnRes->stFLCtx.u32PFrmThr   = -1;
            pstChnRes->stFLCtx.u8FrmLostWin = MI_VENC_FRM_LOST_WIN;
            u32MaxBytes                     = 0xffffffff / (pstChnRes->stFLCtx.u8FrmLostWin * 2);
            for (i = 0; i < pstChnRes->stFLCtx.u8FrmLostWin; i++)
            {
                pstChnRes->stFLCtx.u32FrmBytes[i] = u32MaxBytes;
                pstChnRes->stFLCtx.u32WindowBytes += u32MaxBytes;
            }
            break;
        }
        case E_MI_VENC_BASE_SUPER_FRAME_CFG:
        {
            MI_VENC_SuperFrameCfg_t *pstSuperFrmParam = pstParams;

            s32Ret = _MI_VENC_IMPL_SetSuperFrameCfg(VeDev, VeChn, pstChnRes, pstSuperFrmParam);
            break;
        }
        case E_MI_VENC_SET_OUTPUT_PORT_PARAM:
        {
            MI_VENC_OutPortParam_t *pstOutPortParam = pstParams;

            if (pstChnRes->bOutPortEn == TRUE || pstOutPortParam->u32Width > pstChnRes->stUserDynamicParam.u32SourceW
                || pstOutPortParam->u32Height > pstChnRes->stUserDynamicParam.u32SourceH || pstOutPortParam->u32Width < MI_VENC_MIN_OUT_PORT_SIZE
                || pstOutPortParam->u32Height < MI_VENC_MIN_OUT_PORT_SIZE)
            {
                DBG_ERR(2576, "scdn en %d wxh %dx%d err, ctx wxh %dx%d\n", pstChnRes->bOutPortEn, pstOutPortParam->u32Width,
                        pstOutPortParam->u32Height, pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstChnRes->stOutPortParam = *pstOutPortParam;
            break;
        }
        case E_MI_VENC_ENABLE_OUTPUT_PORT:
        {
            if (pstChnRes->stOutPortParam.u32Width < MI_VENC_MIN_OUT_PORT_SIZE || pstChnRes->stOutPortParam.u32Height < MI_VENC_MIN_OUT_PORT_SIZE
                || pstChnRes->pstNextChnRes)
            {
                DBG_ERR(2592, "enable yuv port fail type %d wxh %dx%d, next chn 0x%px\n", pstChnRes->stChnAttr.stVeAttr.eType,
                        pstChnRes->stOutPortParam.u32Width, pstChnRes->stOutPortParam.u32Height, pstChnRes->pstNextChnRes);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstChnRes->bOutPortEn = TRUE;
            break;
        }
        case E_MI_VENC_DISABLE_OUTPUT_PORT:
        {
            pstChnRes->bOutPortEn = FALSE;
            break;
        }
        case E_MI_VENC_INTRA_REFRESH:
        {
            _MI_VENC_IMPL_SetParamIntraRefresh(pstChnRes, pstParams);
            break;
        }
        case E_MI_VENC_ROI_AREA:
        {
            s32Ret = _MI_VENC_IMPL_SetRoiCfgParam(VeDev, VeChn, pstChnRes, E_MI_VENC_IMPL_ROI_MODE_ROIAREA, pstParams);
            break;
        }
        case E_MI_VENC_ROI_QPMAP:
        {
            s32Ret = _MI_VENC_IMPL_SetRoiCfgParam(VeDev, VeChn, pstChnRes, E_MI_VENC_IMPL_ROI_MODE_QPMAP, pstParams);
            break;
        }
        case E_MI_VENC_ROI_BG_FPS:
        {
            s32Ret = _MI_VENC_IMPL_SetRoiCfgParam(VeDev, VeChn, pstChnRes, E_MI_VENC_IMPL_ROI_MODE_BGFPS, pstParams);
            break;
        }
        case E_MI_VENC_GET_AVALIABLE_CUSTMAP:
        {
            MI_PHY *pPhyAddr = pstParams;

            s32Ret = _MI_VENC_IMPL_GetAvailableCustomMap(pstChnRes, pPhyAddr);
            break;
        }
        case E_MI_VENC_APPLY_CUSTMAP:
        {
            MI_PHY *pPhyAddr = pstParams;

            s32Ret = _MI_VENC_IMPL_ApplyCustomMap(VeDev, VeChn, pstChnRes, *pPhyAddr);
            break;
        }
        case E_MI_VENC_ALLOC_CUSTMAP:
        {
            MI_VENC_IMPL_AllocCustMaps_t *pstCustomMaps = pstParams;

            s32Ret = _MI_VENC_IMPL_AllocCustomMaps(VeDev, VeChn, pstChnRes, (MI_PHY *)pstCustomMaps->phyAddr, pstCustomMaps->pu32MaxSize);
            break;
        }
        case E_MI_VENC_JPE_ROI_AREA:
        {
            MI_VENC_JpegRoiCfg_t *pstRoiCfg = pstParams;

            s32Ret = _MI_VENC_IMPL_SetJpeRoiCfgParam(VeDev, VeChn, pstChnRes, pstRoiCfg);
            break;
        }
        case E_MI_VENC_JPEG_RC:
        {
            MI_VENC_ParamJpeg_t *pstJpegParam   = pstParams;
            HAL_JPE_DEFS_RcParams_t      *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

            if (pstJpeRcParams->eRCMod == E_JPE_RCMOD_CQP)
            {
                if (pstJpegParam->u32Qfactor > MI_VENC_MAX_QFACTOR)
                {
                    DBG_ERR(2662, "Qf need [%d,%d], set qfactor 75 as default\n", MI_VENC_MIN_QFACTOR, MI_VENC_MAX_QFACTOR);
                    pstJpeRcParams->u8QFactor = 75;
                }
                else
                {
                    pstJpeRcParams->u8QFactor = pstJpegParam->u32Qfactor;
                }
            }
            CamOsMemcpy(pstJpeRcParams->u8YQTable, pstJpegParam->au8YQt, sizeof(pstJpeRcParams->u8YQTable));
            CamOsMemcpy(pstJpeRcParams->u8CQTable, pstJpegParam->au8CbCrQt, sizeof(pstJpeRcParams->u8CQTable));
            pstChnRes->u32SetParam |= MI_VENC_PARAM_JPEG_PARAM;
            break;
        }
        case E_MI_VENC_264_TRANS:
        {
            MI_VENC_ParamH264Trans_t *pstH264Trans = pstParams;

            if (pstH264Trans->s32ChromaQpIndexOffset < -12 || pstH264Trans->s32ChromaQpIndexOffset > 12)
            {
                DBG_ERR(2679, "ChromaQpIndexOffset:%d out of[-12, 12]\n", pstH264Trans->s32ChromaQpIndexOffset);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            if (pstChnRes->stH264Trans.s32ChromaQpIndexOffset != pstH264Trans->s32ChromaQpIndexOffset)
            {
                pstChnRes->stH264Trans = *pstH264Trans;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_TRANS;
            }
            break;
        }
        case E_MI_VENC_265_TRANS:
        {
            MI_VENC_ParamH265Trans_t *pstH265Trans = pstParams;

            if (pstH265Trans->s32ChromaQpIndexOffset < -12 || pstH265Trans->s32ChromaQpIndexOffset > 12)
            {
                DBG_ERR(2696, "CbQpOffset:%d CrQpOffset:%d Range [-12, 12]\n", pstH265Trans->s32ChromaQpIndexOffset,
                        pstH265Trans->s32ChromaQpIndexOffset);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            if (pstChnRes->stH265Trans.s32ChromaQpIndexOffset != pstH265Trans->s32ChromaQpIndexOffset)
            {
                pstChnRes->stH265Trans = *pstH265Trans;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_H265_TRANS;
            }
            break;
        }
        case E_MI_VENC_264_DBLK:
        {
            _MI_VENC_IMPL_SetParamH264Dbk(pstChnRes, pstParams);
            break;
        }
        case E_MI_VENC_265_DBLK:
        {
            s32Ret = _MI_VENC_IMPL_SetParamH265Dbk(pstChnRes, pstParams);
            break;
        }
        case E_MI_VENC_264_VUI:
        {
            MI_VENC_ParamH264Vui_t *pstH264Vui = pstParams;

            pstChnRes->stH264Vui = *pstH264Vui;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
            break;
        }
        case E_MI_VENC_265_VUI:
        {
            MI_VENC_ParamH265Vui_t *pstH265Vui = pstParams;

            pstChnRes->stH265Vui = *pstH265Vui;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
            break;
        }
        case E_MI_VENC_264_I_SPLIT_CTL:
        {
            MI_VENC_ParamH264SliceSplit_t *pstSliceSplit = pstParams;

            pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable     = pstSliceSplit->bSplitEnable;
            pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
            pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable  = !pstChnRes->stCtx.bByFrame;
            pstChnRes->bSetSlice                                       = TRUE;
            if (!pstSliceSplit->u32SliceRowCount)
            {
                pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = E_MI_ONE_SLICE;
            }
            else
            {
                pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = pstSliceSplit->bSplitEnable ? E_MI_MULTI_SLICE : E_MI_ONE_SLICE;
            }
            if (!pstChnRes->stUserDynamicParam.bSetRes)
            {
                pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;
            }
            break;
        }
        case E_MI_VENC_265_I_SPLIT_CTL:
        {
            MI_VENC_ParamH265SliceSplit_t *pstSliceSplit = pstParams;

            pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable     = pstSliceSplit->bSplitEnable;
            pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
            pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable  = !pstChnRes->stCtx.bByFrame;
            pstChnRes->bSetSlice                                       = TRUE;
            if (!pstSliceSplit->u32SliceRowCount)
            {
                pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = E_MI_ONE_SLICE;
            }
            else
            {
                pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = pstSliceSplit->bSplitEnable ? E_MI_MULTI_SLICE : E_MI_ONE_SLICE;
            }
            if (!pstChnRes->stUserDynamicParam.bSetRes)
            {
                pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;
            }
            break;
        }
        case E_MI_VENC_DEFLICKER:
        {
            MI_VENC_DeBreathCfg_t stVencDeflicker = *(MI_VENC_DeBreathCfg_t *)pstParams;

            if (pstChnRes->stVencDeflicker.bEnable != stVencDeflicker.bEnable && pstChnRes->bStart)
            {
                DBG_ERR(2830, "Please set debreath enable before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx for dev%u chn%u. set en %u\n", VeDev,
                        VeChn, stVencDeflicker.bEnable);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            if (stVencDeflicker.u8Strength0 > 7 || stVencDeflicker.u8Strength1 > 15)
            {
                DBG_ERR(2839, "chn%d deflicker param invalid. En:%dstrength=%d,%d\n", VeChn, stVencDeflicker.bEnable, stVencDeflicker.u8Strength0,
                        stVencDeflicker.u8Strength1);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            pstChnRes->stVencDeflicker = *(MI_VENC_DeBreathCfg_t *)pstParams;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DEFLICKER;
            break;
        }
        case E_MI_VENC_SMART_VIDEO_CODING:
        {
            MI_VENC_SmartVideoCoding_t *pstSmartVC = pstParams;

            s32Ret = _MI_VENC_IMPL_SetRoiCfgParam(VeDev, VeChn, pstChnRes, E_MI_VENC_IMPL_ROI_MODE_SMARTVC, pstSmartVC);
            break;
        }
        case E_MI_VENC_MAP_INFO_ATTR:
        {
            MI_VENC_FrameMapAttr_t *pstMapInfoAttr = pstParams;

            s32Ret = _MI_VENC_IMPL_SetMapInfoAttr(VeDev, VeChn, pstChnRes, pstMapInfoAttr);
            break;
        }
        default:
            s32Ret = MI_ERR_VENC_UNDEFINED;
            break;
    }
    if (s32Ret)
    {
        DBG_ERR(2868, "dev%u chn%u set param(0x%x) err:0x%x.\n", VeDev, VeChn, eType, s32Ret);
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetParamRcAdvance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcMode_e eRcMode, MI_VENC_RcParam_t *pstRcParam)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes      = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    HAL_VENC_COMMON_RcParam_t         *pstHalRcParam  = &pstChnRes->stVencRcParam;
    HAL_JPE_DEFS_RcParams_t        *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

    if (!pstChnRes)
    {
        DBG_ERR(2882, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstHalRcParam)
    {
        DBG_ERR(2883, "%s null ptr\n", "pstHalRcParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstJpeRcParams)
    {
        DBG_ERR(2884, "%s null ptr\n", "pstJpeRcParams");
        return MI_ERR_VENC_NULL_PTR;
    }

    switch (eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
        {
            MI_VENC_ParamCbr_t *pstParamCbr = &pstRcParam->stParamCbr;

            pstParamCbr->u32MaxQp     = pstHalRcParam->u8MaxPQp;
            pstParamCbr->u32MinQp     = pstHalRcParam->u8MinPQp;
            pstParamCbr->s32IPQPDelta = pstHalRcParam->s8IQPDelta;
            pstParamCbr->u32MaxIQp    = pstHalRcParam->u8MaxIQp;
            pstParamCbr->u32MinIQp    = pstHalRcParam->u8MinIQp;
            pstParamCbr->u32MaxIPProp = pstHalRcParam->u16MaxIPProp;
            pstParamCbr->u32MaxISize  = pstHalRcParam->u32MaxISize;
            pstParamCbr->u32MaxPSize  = pstHalRcParam->u32MaxPSize;
            break;
        }
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
        {
            MI_VENC_ParamVbr_t *pstParamVbr = &pstRcParam->stParamVBR;

            pstParamVbr->u32MaxQp     = pstHalRcParam->u8MaxPQp;
            pstParamVbr->u32MinQp     = pstHalRcParam->u8MinPQp;
            pstParamVbr->s32IPQPDelta = pstHalRcParam->s8IQPDelta;
            pstParamVbr->s32ChangePos = pstHalRcParam->u8ChangePos;
            pstParamVbr->u32MaxIQp    = pstHalRcParam->u8MaxIQp;
            pstParamVbr->u32MinIQp    = pstHalRcParam->u8MinIQp;
            pstParamVbr->u32MaxIPProp = pstHalRcParam->u16MaxIPProp;
            pstParamVbr->u32MaxISize  = pstHalRcParam->u32MaxISize;
            pstParamVbr->u32MaxPSize  = pstHalRcParam->u32MaxPSize;
            break;
        }
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
        {
            MI_VENC_ParamAvbr_t *pstParamAvbr = &pstRcParam->stParamAvbr;

            pstParamAvbr->u32MaxQp             = pstHalRcParam->u8MaxPQp;
            pstParamAvbr->u32MinQp             = pstHalRcParam->u8MinPQp;
            pstParamAvbr->s32IPQPDelta         = pstHalRcParam->s8IQPDelta;
            pstParamAvbr->s32ChangePos         = pstHalRcParam->u8ChangePos;
            pstParamAvbr->u32MaxIQp            = pstHalRcParam->u8MaxIQp;
            pstParamAvbr->u32MinIQp            = pstHalRcParam->u8MinIQp;
            pstParamAvbr->u32MaxIPProp         = pstHalRcParam->u16MaxIPProp;
            pstParamAvbr->u32MaxISize          = pstHalRcParam->u32MaxISize;
            pstParamAvbr->u32MaxPSize          = pstHalRcParam->u32MaxPSize;
            pstParamAvbr->u32MinStillPercent   = pstHalRcParam->u8MinStillPercent;
            pstParamAvbr->u32MaxStillQp        = pstHalRcParam->u8MaxStillQp;
            pstParamAvbr->u32MotionSensitivity = pstHalRcParam->u8MotionSensitivity;
            break;
        }
        case E_MI_VENC_RC_MODE_CVBR:
        {
            MI_VENC_ParamCvbr_t *pstParamCvbr = &pstRcParam->stParamCvbr;

            pstParamCvbr->s32IPQPDelta = pstHalRcParam->s8IQPDelta;
            pstParamCvbr->u32MaxIQp    = pstHalRcParam->u8MaxIQp;
            pstParamCvbr->u32MinIQp    = pstHalRcParam->u8MinIQp;
            pstParamCvbr->u32MaxIPProp = pstHalRcParam->u16MaxIPProp;
            pstParamCvbr->u32MaxISize  = pstHalRcParam->u32MaxISize;
            pstParamCvbr->u32MaxPSize  = pstHalRcParam->u32MaxPSize;
            pstParamCvbr->u32MaxQp     = pstHalRcParam->u8MaxPQp;
            pstParamCvbr->u32MinQp     = pstHalRcParam->u8MinPQp;
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        {
            MI_VENC_ParamMjpegCbr_t *pstRc = &pstRcParam->stParamMjpegCbr;

            pstRc->u32MaxQfactor = pstJpeRcParams->u8MaxQFactor;
            pstRc->u32MinQfactor = pstJpeRcParams->u8MinQFactor;
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGVBR:
        {
            MI_VENC_ParamMjpegVbr_t *pstRc = &pstRcParam->stParamMjpegVbr;

            pstRc->u32MaxQfactor = pstJpeRcParams->u8MaxQFactor;
            pstRc->u32MinQfactor = pstJpeRcParams->u8MinQFactor;
            pstRc->s32ChangePos  = pstJpeRcParams->s32ChangPos;
            break;
        }
        default:
            DBG_ERR(2970, "unknown rc mode %d\n", eRcMode);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate, MI_S32 s32Fd)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pPrivate)
    {
        DBG_ERR(2983, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pPrivate");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2988, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    s32Ret = MI_SYS_POLL_GetPoll(&pstChnRes->pstPollFile, MI_VENC_CORE_PollFdState, MI_VENC_CORE_ReleaseFd, pstChnRes, s32Fd);
    if (!s32Ret)
    {
        *pPrivate = pstChnRes->pstPollFile;
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstParams)
    {
        DBG_ERR(3008, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstParams");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3014, "dev%u chn%u eType0x%x is not created.\n", VeDev, VeChn, eType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (MI_VENC_IS_WRONG_TYPE(eType, pstChnRes->stChnAttr.stVeAttr.eType))
    {
        DBG_ERR(3046, "dev%u chn%u eType0x%x wrong type:%u\n", VeDev, VeChn, eType, pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsMutexLock(&pstChnRes->stMutexLock);
    switch (eType)
    {
        case E_MI_VENC_BASE_MAX_STREAM_CNT:
        {
            MI_U32 *pu32MaxStrmCnt = pstParams;

            *pu32MaxStrmCnt = pstChnRes->u32MaxStrmCnt;
            break;
        }
        case E_MI_VENC_BASE_RING_POOL_HANDLE:
        {
            MI_SYS_RINGPOOL_HANDLE *pHandle               = pstParams;
            MI_U32                  u32RingBufUnreadCount = 0;

            *pHandle = pstChnRes->hRingPoolHandle;
            if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
            {
                g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                      &u32RingBufUnreadCount);
                if (u32RingBufUnreadCount)
                {
                    *pHandle = pstChnRes->htmpRingPoolHandle;
                }
            }
            if (!*pHandle)
            {
                s32Ret = MI_ERR_VENC_NULL_PTR;
            }
            break;
        }
        case E_MI_VENC_BASE_RC_PRIORITY:
        {
            MI_VENC_RcPriority_e *peRcPriority = pstParams;

            *peRcPriority = pstChnRes->eRcPriority;
            break;
        }
        case E_MI_VENC_BASE_CROP:
        {
            MI_VENC_CropCfg_t *pstCropCfg = pstParams;

            *pstCropCfg = pstChnRes->stUserDynamicParam.stUserCrop;
            break;
        }
        case E_MI_VENC_REFERENCE_TYPE:
        {
            MI_VENC_ParamRef_t *pstRefParam = pstParams;

            *pstRefParam = pstChnRes->stRefParam;
            break;
        }
        case E_MI_VENC_BASE_FRAME_LOST_STRATEGY:
        {
            MI_VENC_ParamFrameLost_t *pstFrmLostParam = pstParams;

            *pstFrmLostParam = pstChnRes->stFrameLost;
            break;
        }
        case E_MI_VENC_BASE_SUPER_FRAME_CFG:
        {
            MI_VENC_SuperFrameCfg_t *pstSuperFrmParam = pstParams;

            *pstSuperFrmParam = pstChnRes->stSuperFrame;
            break;
        }
        case E_MI_VENC_BASE_RC:
        {
            MI_VENC_RcParam_t *pstRcParam = pstParams;

            s32Ret = MI_VENC_IMPL_GetParamRcAdvance(VeDev, VeChn, pstChnRes->stChnAttr.stRcAttr.eRcMode, pstRcParam);
            if (s32Ret)
            {
                DBG_ERR(3119, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_UNDEFINED;
            }
            break;
        }
        case E_MI_VENC_BASE_CHN_ATTR:
        {
            MI_VENC_ChnAttr_t *pstAttr = pstParams;

            *pstAttr = pstChnRes->stChnAttr;
            switch (pstAttr->stVeAttr.eType)
            {
                case E_MI_VENC_MODTYPE_H264E:
                    pstAttr->stVeAttr.stAttrH264e.u32PicHeight = pstChnRes->stUserDynamicParam.u32SourceH;
                    pstAttr->stVeAttr.stAttrH264e.u32PicWidth  = pstChnRes->stUserDynamicParam.u32SourceW;
                    break;
                case E_MI_VENC_MODTYPE_H265E:
                    pstAttr->stVeAttr.stAttrH265e.u32PicHeight = pstChnRes->stUserDynamicParam.u32SourceH;
                    pstAttr->stVeAttr.stAttrH265e.u32PicWidth  = pstChnRes->stUserDynamicParam.u32SourceW;
                    break;
                case E_MI_VENC_MODTYPE_JPEGE:
                    pstAttr->stVeAttr.stAttrJpeg.u32PicHeight = pstChnRes->stUserDynamicParam.u32SourceH;
                    pstAttr->stVeAttr.stAttrJpeg.u32PicWidth  = pstChnRes->stUserDynamicParam.u32SourceW;
                    break;
                default:
                    break;
            }
            break;
        }
        case E_MI_VENC_GET_OUTPUT_PORT_PARAM:
        {
            MI_VENC_OutPortParam_t *pstOutPortParam = pstParams;

            *pstOutPortParam = pstChnRes->stOutPortParam;
            break;
        }
        case E_MI_VENC_INTRA_REFRESH:
        {
            MI_VENC_IntraRefresh_t *pstIntraRefresh = pstParams;

            pstIntraRefresh->bEnable           = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn;
            pstIntraRefresh->u32RefreshLineNum = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum * 2;
            pstIntraRefresh->u32ReqIQp         = 0;
            break;
        }
        case E_MI_VENC_ROI_AREA:
        {
            MI_VENC_RoiCfg_t *pstRoiCfg = pstParams;
            MI_U32            u32Index  = pstRoiCfg->u32Index;

            MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

            if (u32Index >= MI_VENC_MAX_ROI_NUM)
            {
                DBG_ERR(3181, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, u32Index);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstRoiCfg->bEnable          = pstVencRoiAres->astRoiCfg[u32Index].bEnable;
            pstRoiCfg->s32Qp            = pstVencRoiAres->astRoiCfg[u32Index].s32Qp;
            pstRoiCfg->bAbsQp           = pstVencRoiAres->astRoiCfg[u32Index].bAbsQp;
            pstRoiCfg->stRect.u32Height = pstVencRoiAres->astRoiCfg[u32Index].stRect.u32Height;
            pstRoiCfg->stRect.u32Width  = pstVencRoiAres->astRoiCfg[u32Index].stRect.u32Width;
            pstRoiCfg->stRect.u32Left   = pstVencRoiAres->astRoiCfg[u32Index].stRect.u32Left;
            pstRoiCfg->stRect.u32Top    = pstVencRoiAres->astRoiCfg[u32Index].stRect.u32Top;
            break;
        }
        case E_MI_VENC_JPE_ROI_AREA:
        {
            MI_VENC_JpegRoiCfg_t      *pstRoiCfg      = pstParams;
            MI_U32                     u32Index       = pstRoiCfg->u32Index;
            MI_VENC_CORE_JpeRoiAres_t *pstJpeRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stJpeRoiAres;

            if (u32Index >= MI_VENC_MAX_ROI_NUM)
            {
                DBG_ERR(3204, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, u32Index);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstRoiCfg->bEnable          = pstJpeRoiAres->astRoiCfg[u32Index].bEnable;
            pstRoiCfg->u8Level          = pstJpeRoiAres->astRoiCfg[u32Index].u8Level;
            pstRoiCfg->stRect.u32Height = pstJpeRoiAres->astRoiCfg[u32Index].stRect.u32Height;
            pstRoiCfg->stRect.u32Width  = pstJpeRoiAres->astRoiCfg[u32Index].stRect.u32Width;
            pstRoiCfg->stRect.u32Left   = pstJpeRoiAres->astRoiCfg[u32Index].stRect.u32Left;
            pstRoiCfg->stRect.u32Top    = pstJpeRoiAres->astRoiCfg[u32Index].stRect.u32Top;
            break;
        }
        case E_MI_VENC_ROI_BG_FPS:
        {
            MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = pstParams;

            pstRoiBgFrmRate->s32SrcFrmRate = pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres.stRoiBgFrmRate.s32SrcFrmRate;
            pstRoiBgFrmRate->s32DstFrmRate = pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres.stRoiBgFrmRate.s32DstFrmRate;
            break;
        }
        case E_MI_VENC_JPEG_RC:
        {
            HAL_JPE_DEFS_RcParams_t      *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;
            MI_VENC_ParamJpeg_t *pstJpegParam   = pstParams;

            pstJpegParam->u32McuPerEcs = 0;
            if (pstJpeRcParams->eRCMod == E_JPE_RCMOD_CQP)
            {
                pstJpegParam->u32Qfactor = pstJpeRcParams->u8QFactor;
            }
            else if (pstJpeRcParams->eRCMod == E_JPE_RCMOD_CBR)
            {
                pstJpegParam->u32Qfactor = pstJpeRcParams->u8QFactor ? pstJpeRcParams->u8QFactor : 70;
            }
            else if (pstJpeRcParams->eRCMod == E_JPE_RCMOD_VBR)
            {
                pstJpegParam->u32Qfactor = pstJpeRcParams->u8QFactor ? pstJpeRcParams->u8QFactor : 70;
            }
            else
            {
                DBG_ERR(3248, "dev%u chn%u mhal eRcMode%d err\n", VeDev, VeChn, pstJpeRcParams->eRCMod);
                s32Ret = MI_ERR_VENC_UNDEFINED;
                break;
            }
            CamOsMemcpy(pstJpegParam->au8YQt, pstJpeRcParams->u8YQTable, sizeof(pstJpeRcParams->u8YQTable));
            CamOsMemcpy(pstJpegParam->au8CbCrQt, pstJpeRcParams->u8CQTable, sizeof(pstJpeRcParams->u8CQTable));
            break;
        }
        case E_MI_VENC_264_TRANS:
        {
            MI_VENC_ParamH264Trans_t *pstH264Trans = pstParams;

            *pstH264Trans                  = pstChnRes->stH264Trans;
            pstH264Trans->u32IntraTransMode = 0;
            pstH264Trans->u32InterTransMode = 0;
            break;
        }
        case E_MI_VENC_265_TRANS:
        {
            MI_VENC_ParamH265Trans_t *pstH265Trans = pstParams;

            *pstH265Trans                  = pstChnRes->stH265Trans;
            pstH265Trans->u32IntraTransMode = 0;
            pstH265Trans->u32InterTransMode = 0;
            break;
        }
        case E_MI_VENC_264_DBLK:
        {
            MI_VENC_ParamH264Dblk_t *pstH264Dblk = pstParams;

            *pstH264Dblk = pstChnRes->stH264Dblk;
            break;
        }
        case E_MI_VENC_265_DBLK:
        {
            MI_VENC_ParamH265Dblk_t *pstH265Dblk = pstParams;

            *pstH265Dblk = pstChnRes->stH265Dblk;
            break;
        }
        case E_MI_VENC_264_VUI:
        {
            MI_VENC_ParamH264Vui_t *pstVui = pstParams;

            *pstVui = pstChnRes->stH264Vui;
            break;
        }
        case E_MI_VENC_265_VUI:
        {
            MI_VENC_ParamH265Vui_t *pstVui = pstParams;

            *pstVui = pstChnRes->stH265Vui;
            break;
        }
        case E_MI_VENC_I_SPLIT_CTL:
        case E_MI_VENC_264_I_SPLIT_CTL:
        case E_MI_VENC_265_I_SPLIT_CTL:
        {
            if (eType == E_MI_VENC_264_I_SPLIT_CTL)
            {
                MI_VENC_ParamH264SliceSplit_t *pstSliceSplit = pstParams;

                pstSliceSplit->bSplitEnable     = pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable;
                pstSliceSplit->u32SliceRowCount = pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount;
                pstChnRes->stCtx.bByFrame       = !pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable;
            }
            else if (eType == E_MI_VENC_265_I_SPLIT_CTL)
            {
                MI_VENC_ParamH265SliceSplit_t *pstSliceSplit = pstParams;

                pstSliceSplit->bSplitEnable     = pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable;
                pstSliceSplit->u32SliceRowCount = pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount;
                pstChnRes->stCtx.bByFrame       = !pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable;
            }
            break;
        }
        case E_MI_VENC_DEFLICKER:
        {
            MI_VENC_DeBreathCfg_t *pstVencDeflicker = pstParams;

            *pstVencDeflicker = pstChnRes->stVencDeflicker;
            break;
        }
        case E_MI_VENC_SMART_VIDEO_CODING:
        {
            MI_VENC_SmartVideoCoding_t *pstSmartVC = pstParams;

            CamOsMemcpy(pstSmartVC, &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres.stSmartVC[0], sizeof(MI_VENC_SmartVideoCoding_t));
            break;
        }
        case E_MI_VENC_MAP_INFO_ATTR:
        {
            MI_VENC_FrameMapAttr_t *pstMapInfoAttr = pstParams;

            *pstMapInfoAttr = pstChnRes->stMapInfo.stMapInfoAttr;
            break;
        }
        default:
            s32Ret = MI_ERR_VENC_UNDEFINED;
            break;
    }
    if (s32Ret)
    {
        DBG_ERR(3368, "dev%u chn%u get param(0x%x) err:0x%x.\n", VeDev, VeChn, eType, s32Ret);
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_Attr_t         stTmpAttr;
    MI_VENC_RcAttr_t       stRcAttr;
    MI_U32                 u32OriWidth;
    MI_U32                 u32OriHeight;
    MI_U32                 u32NewWidth  = 0;
    MI_U32                 u32NewHeight = 0;
    MI_U32                 u32UserFrcNum;
    MI_U32                 u32UserFrcDen;
    MI_U8                  u8SetVeAttr = 0;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstAttr)
    {
        DBG_ERR(3387, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstAttr");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3395, "dev%u chn%u eType:%u is not created.\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsMutexLock(&pstChnRes->stMutexLock);
    s32Ret = MI_VENC_CORE_CheckChnAttr(VeDev, VeChn, pstAttr);
    if (s32Ret)
    {
        DBG_ERR(3400, "dev%u chn%u eType:%u eRcMode:%u not match\n", VeDev, VeChn, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
        goto RETURN_UNLOCK_CHN;
    }
    s32Ret = MI_VENC_CORE_ValidateResolution(VeDev, VeChn, pstAttr);
    if (s32Ret)
    {
        DBG_ERR(3404, "dev%u chn%u invalid video resolution\n", VeDev, VeChn);
        goto RETURN_UNLOCK_CHN;
    }
    u32OriWidth  = *pstChnRes->stCtx.pu32W;
    u32OriHeight = *pstChnRes->stCtx.pu32H;
    stTmpAttr    = pstAttr->stVeAttr;
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            stTmpAttr.stAttrH264e.u32Profile   = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
            u32NewWidth                        = stTmpAttr.stAttrH264e.u32PicWidth;
            u32NewHeight                       = stTmpAttr.stAttrH264e.u32PicHeight;
            stTmpAttr.stAttrH264e.u32PicWidth  = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
            stTmpAttr.stAttrH264e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32NewWidth                        = stTmpAttr.stAttrH265e.u32PicWidth;
            u32NewHeight                       = stTmpAttr.stAttrH265e.u32PicHeight;
            stTmpAttr.stAttrH265e.u32PicWidth  = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
            stTmpAttr.stAttrH265e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            u32NewWidth                       = stTmpAttr.stAttrJpeg.u32PicWidth;
            u32NewHeight                      = stTmpAttr.stAttrJpeg.u32PicHeight;
            stTmpAttr.stAttrJpeg.u32PicWidth  = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
            stTmpAttr.stAttrJpeg.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
            break;
        default:
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            goto RETURN_UNLOCK_CHN;
    }
    if (CamOsMemcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
    {
        DBG_ERR(3445, "dev%u chn%u stVeAttr allows only PicWidth/PicHeight/Profile change\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto RETURN_UNLOCK_CHN;
    }
    if (pstChnRes->stUserDynamicParam.u32SourceW != u32NewWidth || pstChnRes->stUserDynamicParam.u32SourceH != u32NewHeight)
    {
        if ((pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            || (pstChnRes->pstPrevChnRes && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
        {
            DBG_ERR(3456, "dev%u chn%u only allows change resolution after unbind, (%ux%u)->(%ux%u)\n", VeDev, VeChn,
                    pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH, u32NewWidth, u32NewHeight);
            s32Ret = MI_ERR_VENC_NOT_PERM;
            goto RETURN_UNLOCK_CHN;
        }
        u8SetVeAttr = 1;
    }
    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        && pstAttr->stVeAttr.stAttrH264e.u32Profile != pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_PROFILE;
    }

    s32Ret = MI_VENC_CORE_VerifyFps(pstAttr, &u32UserFrcNum, &u32UserFrcDen);
    if (s32Ret)
    {
        DBG_ERR(3521, "dev%u chn%u VerifyFps failed\n", VeDev, VeChn);
        goto RETURN_UNLOCK_CHN;
    }
    stRcAttr = pstAttr->stRcAttr;
    if (CamOsMemcmp(&stRcAttr, &pstChnRes->stChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t)))
    {
        s32Ret = _MI_VENC_IMPL_SetRcAttr(VeChn, stRcAttr, pstChnRes);
        if (s32Ret)
        {
            DBG_ERR(3478, "dev%u chn%u unable to set rc attr\n", VeDev, VeChn);
            goto RETURN_UNLOCK_CHN;
        }
        _MI_VENC_IMPL_InitSwGop(pstChnRes);
    }

    if ((pstChnRes->u32SetParam & MI_VENC_PARAM_RC_ATTR) || u8SetVeAttr)
    {
        if (MI_VENC_IS_UBR(stRcAttr.eRcMode))
        {
            MI_VENC_UserRcChnAttr_t stUserAttr;

            CamOsMemset(&stUserAttr, 0, sizeof(stUserAttr));
            s32Ret = MI_VENC_CORE_UpdateUserAttr(pstAttr, &stUserAttr);
            if (s32Ret)
            {
                DBG_ERR(3496, "dev%u chn %u unsupport ubr modtype %d\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
                goto RETURN_UNLOCK_CHN;
            }
            if (CamOsMemcmp(&stUserAttr, &pstChnRes->stUserChnAttr, sizeof(stUserAttr)))
            {
                pstChnRes->stUserChnAttr = stUserAttr;
                pstChnRes->u32UbrFlag = pstChnRes->u32UbrFlag & MI_VENC_UBR_FLAG_CHANGED ? pstChnRes->u32UbrFlag | MI_VENC_UBR_FLAG_CURRENT
                                                                                         : (pstChnRes->u32UbrFlag >> 1) | MI_VENC_UBR_FLAG_CURRENT;
                pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CHANGED;
            }
        }
        else
        {
            pstChnRes->u32UbrFlag = pstChnRes->u32UbrFlag & MI_VENC_UBR_FLAG_CHANGED ? pstChnRes->u32UbrFlag & ~MI_VENC_UBR_FLAG_CURRENT
                                                                                     : pstChnRes->u32UbrFlag >> 1;
            pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CHANGED;
        }
    }
    if (MI_VENC_IS_UBR(pstChnRes->stChnAttr.stRcAttr.eRcMode))
    {
        MI_VENC_CORE_ExecUserRcFunc(VeDev, VeChn, pstChnRes);
    }

    if (mi_venc_impl_IsH26xDevice(VeDev) && (pstChnRes->u32SetParam & MI_VENC_PARAM_RC_ATTR))
    {
        s32Ret = MI_VENC_CORE_ConfigFrcPort(VeDev, VeChn, u32UserFrcNum, u32UserFrcDen, FALSE);
        if (s32Ret)
        {
            DBG_WRN(3532, "dev%u chn%u ConfigFrcPort failed\n", VeDev, VeChn);
        }
        MI_VENC_INFO(3534, "ms[%lld] dev%u chn%u frame rate: (%u,%u)->(%u,%u)\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, pstChnRes->u32LastFrcNum,
                     pstChnRes->u32LastFrcDen, u32UserFrcNum, u32UserFrcDen);
        pstChnRes->u32LastFrcNum = u32UserFrcNum;
        pstChnRes->u32LastFrcDen = u32UserFrcDen;
    }

    pstChnRes->stChnAttr = *pstAttr;
    if (u8SetVeAttr)
    {
        pstChnRes->stUserDynamicParam.bSetRes    = TRUE;
        *pstChnRes->stCtx.pu32W                  = u32OriWidth;
        *pstChnRes->stCtx.pu32H                  = u32OriHeight;
        pstChnRes->stUserDynamicParam.u32SourceW = u32NewWidth;
        pstChnRes->stUserDynamicParam.u32SourceH = u32NewHeight;
        MI_VENC_CORE_ClearAttrIfResChange(VeDev, VeChn, FALSE);
        if (!mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
        {
            pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI;
        }
        pstChnRes->u32SetParam &= ~(MI_VENC_PARAM_CROP | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_SPLIT);
    }
    pstChnRes->u32UpdateAttrCnt++;

RETURN_UNLOCK_CHN:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstStream)
    {
        DBG_ERR(3587, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStream");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3595, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_GET_STREAM);

    CamOsMutexLock(&pstChnRes->stMutexLock);
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstStream->stH264Info.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstStream->stH265Info.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstStream->stJpegInfo.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_MAX:
            break;
        default:
            DBG_ERR(3623, "dev%u chn%u unknown module type %d\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_CONFIG;
            goto RETURN_UNLOCK_CHN;
    }
    CamOsAtomicIncReturn(&pstChnRes->StreamRefCnt);
    pstChnRes->u32GetStreamCnt++;

RETURN_UNLOCK_CHN:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_GET_STREAM);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32                 refCnt;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstStream)
    {
        DBG_ERR(3653, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStream");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3660, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    CamOsMutexLock(&pstChnRes->stMutexLock);
    refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (!refCnt)
    {
        DBG_WRN(3674, "dev%u chn%u pstRingPoolInfo->refCnt:%d\n", VeDev, VeChn, refCnt);
        s32Ret = MI_ERR_VENC_NOBUF;
        goto RETURN_UNLOCK_CHN;
    }
    CamOsAtomicDecReturn(&pstChnRes->StreamRefCnt);
    MI_VENC_CORE_PeekFreeTempRingPool(pstChnRes);
    pstChnRes->u32RlsStreamCnt++;

RETURN_UNLOCK_CHN:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_RELEASE_STREAM);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetNormalRoi(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32                      s32Ret         = MI_SUCCESS;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

    if (pstVencRoiCfg->u32Index >= MI_VENC_MAX_ROI_NUM)
    {
        DBG_ERR(3705, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, pstVencRoiCfg->u32Index);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstVencRoiCfg->bEnable)
    {
        MI_VENC_IMPL_Dev_e eDevType     = pstChnRes->eDevType;
        MI_U32             u32PicWidth  = pstChnRes->stCtx.u32EncW;
        MI_U32             u32PicHeight = pstChnRes->stCtx.u32EncH;

        if (pstVencRoiAres->u8CustomerQpMapEn || pstVencRoiAres->u8CustomerModeMapEn || pstVencRoiAres->u8SmartVcEn)
        {
            DBG_ERR(3719, "dev%u chn%u conflict with QpMap:%d ModeQp:%d SmartVC:%d\n", VeDev, VeChn, pstVencRoiAres->u8CustomerQpMapEn,
                    pstVencRoiAres->u8CustomerModeMapEn, pstVencRoiAres->u8SmartVcEn);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstVencRoiCfg->stRect.u32Left > u32PicWidth || pstVencRoiCfg->stRect.u32Top > u32PicHeight
            || pstVencRoiCfg->stRect.u32Width > u32PicWidth - pstVencRoiCfg->stRect.u32Left
            || pstVencRoiCfg->stRect.u32Height > u32PicHeight - pstVencRoiCfg->stRect.u32Top || !pstVencRoiCfg->stRect.u32Width || !pstVencRoiCfg->stRect.u32Height)
        {
            DBG_ERR(3730, "dev%u chn%u ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", VeDev, VeChn,
                    pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height, u32PicWidth,
                    u32PicHeight);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            if ((pstVencRoiCfg->stRect.u32Left | pstVencRoiCfg->stRect.u32Top | pstVencRoiCfg->stRect.u32Width | pstVencRoiCfg->stRect.u32Height) & 0xf)
            {
                DBG_ERR(3741, "dev%u chn%u all members in H.264 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 16-aligned\n", VeDev, VeChn,
                        pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            if ((pstVencRoiCfg->stRect.u32Left | pstVencRoiCfg->stRect.u32Top | pstVencRoiCfg->stRect.u32Width | pstVencRoiCfg->stRect.u32Height) & 0x1f)
            {
                DBG_ERR(3753, "dev%u chn%u all members in H.265 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 32-aligned\n", VeDev, VeChn,
                        pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else
        {
            DBG_ERR(3762, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
        }

        if (!pstVencRoiCfg->bAbsQp)
        {
            if (pstVencRoiCfg->s32Qp > pstChnRes->pstDevRes->astSWSpec[eDevType].s32RelativeQpMax || pstVencRoiCfg->s32Qp < pstChnRes->pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
            {
                DBG_ERR(3771, "the relative qp must be in the range of [%d, %d]\n", pstChnRes->pstDevRes->astSWSpec[eDevType].s32RelativeQpMin,
                        pstChnRes->pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else if (pstVencRoiCfg->s32Qp > MI_VENC_MAX_QP || pstVencRoiCfg->s32Qp < MI_VENC_MIN_QP)
        {
            DBG_ERR(3779, "the abs qp must be in the range of [%d, %d]\n", MI_VENC_MIN_QP, MI_VENC_MAX_QP);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstVencRoiAres->u32RoiEnBitFlag
            && pstVencRoiAres->u8AbsRoi != pstVencRoiCfg->bAbsQp)
        {
            DBG_ERR(3784, "cur mb absqp error %d %d %d\n", pstVencRoiAres->u32RoiEnBitFlag,
                    pstVencRoiAres->u8AbsRoi, pstVencRoiCfg->bAbsQp);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        pstVencRoiAres->u32RoiEnBitFlag |= 1 << pstVencRoiCfg->u32Index;
    }
    else
    {
        pstVencRoiAres->u32RoiEnBitFlag &= ~(1 << pstVencRoiCfg->u32Index);
    }
    pstVencRoiAres->u8AbsRoi                           = pstVencRoiCfg->bAbsQp;
    pstVencRoiAres->astRoiCfg[pstVencRoiCfg->u32Index] = *pstVencRoiCfg;
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetSmartVCRoi(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_SmartVideoCoding_t *pstSmartVC)
{
    MI_S32                      s32Ret         = MI_SUCCESS;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;
    MI_S8                       s8LoopIdx;
    MI_U8                       u8OriSmartVcEn = pstVencRoiAres->u8SmartVcEn;
    MI_U8                       u8NewSmartVcEn;

    if (pstSmartVC->bEnable)
    {
        MI_U8           i;
        MI_VENC_Rect_t *pstRect;
        MI_U32          u32PicWidth  = pstChnRes->stCtx.u32EncW;
        MI_U32          u32PicHeight = pstChnRes->stCtx.u32EncH;

        if (pstVencRoiAres->u32RoiEnBitFlag || pstVencRoiAres->u8CustomerQpMapEn || pstVencRoiAres->u8CustomerModeMapEn)
        {
            DBG_ERR(3829, "dev%u chn%u conflict with Roi:%x QpMap:%d ModeMap:%d\n", VeDev, VeChn, pstVencRoiAres->u32RoiEnBitFlag,
                    pstVencRoiAres->u8CustomerQpMapEn, pstVencRoiAres->u8CustomerModeMapEn);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (!pstSmartVC->u32RectCount || pstSmartVC->u32RectCount > VENC_MAX_SMART_VIDEO_CODING_AREA_NUM
            || pstSmartVC->u8StrengthI > MI_VENC_MAX_SMARTVC_STRENGTH || pstSmartVC->u8StrengthP > MI_VENC_MAX_SMARTVC_STRENGTH)
        {
            DBG_ERR(3839, "dev%u chn%u RectCnt:%d, I/P Strength:%d/%d\n", VeDev, VeChn, pstSmartVC->u32RectCount, pstSmartVC->u8StrengthI,
                    pstSmartVC->u8StrengthP);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (!pstSmartVC->u8StrengthI)
        {
            pstSmartVC->u8StrengthI = MI_VENC_DEFAULT_SMARTVC_STRENGTH;
        }
        if (!pstSmartVC->u8StrengthP)
        {
            pstSmartVC->u8StrengthP = MI_VENC_DEFAULT_SMARTVC_STRENGTH;
        }
        for (i = 0; i < pstSmartVC->u32RectCount; i++)
        {
            pstRect = &pstSmartVC->stRect[i];
            if (pstRect->u32Left > u32PicWidth || pstRect->u32Top > u32PicHeight
                || pstRect->u32Width > u32PicWidth - pstRect->u32Left || !pstRect->u32Width || pstRect->u32Height > u32PicHeight - pstRect->u32Top
                || !pstRect->u32Height)
            {
                DBG_ERR(3862, "dev%u chn%u SmartVC(x:%u, y:%u, w:%u, h:%u) out range of pic resolution(%ux%u)\n", VeDev, VeChn, pstRect->u32Left,
                        pstRect->u32Top, pstRect->u32Width, pstRect->u32Height, u32PicWidth, u32PicHeight);
                break;
            }
        }
        if (i != pstSmartVC->u32RectCount)
        {
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    u8NewSmartVcEn              = pstSmartVC->bEnable;
    pstVencRoiAres->u8SmartVcEn = u8NewSmartVcEn;
    if (u8NewSmartVcEn)
    {
        for (s8LoopIdx = 1; s8LoopIdx >= 0; s8LoopIdx--)
        {
            CamOsMemcpy(&pstVencRoiAres->stSmartVC[s8LoopIdx + 1], &pstVencRoiAres->stSmartVC[s8LoopIdx], sizeof(MI_VENC_SmartVideoCoding_t));
        }
        CamOsMemcpy(&pstVencRoiAres->stSmartVC[0], pstSmartVC, sizeof(MI_VENC_SmartVideoCoding_t));
    }
    else
    {
        CamOsMemset(pstVencRoiAres->stSmartVC, 0, sizeof(pstVencRoiAres->stSmartVC));
    }
    if (pstVencRoiAres->u8SmartVcEn != u8OriSmartVcEn)
    {
        MI_VENC_CORE_UpdateSmartVCBitrate(pstChnRes);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetCustomerMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_AdvCustRcAttr_t *pstAdvCusrRcAttr)
{
    MI_S32                      s32Ret         = MI_SUCCESS;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

    if ((pstAdvCusrRcAttr->bEnableQPMap || pstAdvCusrRcAttr->bEnableModeMap) && (pstVencRoiAres->u32RoiEnBitFlag || pstVencRoiAres->u8SmartVcEn))
    {
        DBG_ERR(3916, "dev%u chn%u conflict with Roi:%x smartVc:%d\n", VeDev, VeChn, pstVencRoiAres->u32RoiEnBitFlag, pstVencRoiAres->u8SmartVcEn);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstVencRoiAres->u8CustomerQpMapEn   = pstAdvCusrRcAttr->bEnableQPMap;
    pstVencRoiAres->u8CustomerModeMapEn = pstAdvCusrRcAttr->bEnableModeMap;
    pstVencRoiAres->stAdvCustRcAttr     = *pstAdvCusrRcAttr;
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetBgFps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32                      s32Ret         = MI_SUCCESS;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

    if (pstRoiBgFrmRate->s32SrcFrmRate < pstRoiBgFrmRate->s32DstFrmRate)
    {
        DBG_ERR(3942, "Frame rate Invalid Src:%d Dest:%d\n", pstRoiBgFrmRate->s32SrcFrmRate, pstRoiBgFrmRate->s32DstFrmRate);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (!pstVencRoiAres->u32RoiEnBitFlag || pstVencRoiAres->u8CustomerQpMapEn || pstVencRoiAres->u8CustomerModeMapEn || pstVencRoiAres->u8SmartVcEn)
    {
        DBG_ERR(3950, "custmap is on, off it before set bgfps, or roi not enable\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstVencRoiAres->stRoiBgFrmRate.s32SrcFrmRate = pstRoiBgFrmRate->s32SrcFrmRate;
    pstVencRoiAres->stRoiBgFrmRate.s32DstFrmRate = pstRoiBgFrmRate->s32DstFrmRate;
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetMapInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_MapInfoBuf_t *pstMapInfoBuf, MI_PHY *pPhyAddrBase,
                               MI_U32 *pu32PhyAddrSize, MI_S32 s32Pid)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstChnRes)
    {
        DBG_ERR(3969, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstChnRes");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (!pstChnRes->stMapInfo.bEnableBitMap)
    {
        DBG_ERR(3975, "dev%u chn%u MapAttr should be enabled\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOT_CONFIG;
    }
    else if (pstChnRes->stMapInfo.s8LockBufIdxByUsr != -1)
    {
        DBG_ERR(3982, "dev%u chn%u MapInf had been got, Lock/Cur Pid=%d/%d\n", VeDev, VeChn, pstChnRes->stMapInfo.s32LockBufProccessPid, s32Pid);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    else if (pstChnRes->stMapInfo.s8BufIdxForUsr != -1)
    {
        pstChnRes->stMapInfo.s8LockBufIdxByUsr     = pstChnRes->stMapInfo.s8BufIdxForUsr;
        pstChnRes->stMapInfo.s8BufIdxForUsr        = -1;
        pstChnRes->stMapInfo.s32LockBufProccessPid = s32Pid;
        *pstMapInfoBuf                             = pstChnRes->stMapInfo.stBufArr[pstChnRes->stMapInfo.s8LockBufIdxByUsr];
        *pPhyAddrBase                              = pstChnRes->stMapInfo.PhyAddrBase;
        *pu32PhyAddrSize                           = pstChnRes->stMapInfo.u32PhyAddrSize;
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseMapInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_MapInfoBuf_t *pstMapInfoBuf, MI_S32 s32Pid)
{
    MI_S32                  s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t  *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_MapInfo_t *pstMapInfo;
    MI_U8                   i;

    if ((!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev)) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstChnRes)
    {
        DBG_ERR(4014, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstChnRes");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstMapInfo = &pstChnRes->stMapInfo;
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstMapInfo->s8LockBufIdxByUsr != -1 && pstMapInfo->s32LockBufProccessPid == s32Pid)
    {
        pstMapInfo->s8LockBufIdxByUsr     = -1;
        pstMapInfo->s32LockBufProccessPid = -1;
    }
    else
    {
        DBG_ERR(4038, "dev%u chn%u release failed, LastEnqIdx=%d LockIdx=%d UsrIdx=%d Lock/Cur Pid=%d/%d\n", VeDev, VeChn,
                pstMapInfo->s8LastEnqedBufIdx, pstMapInfo->s8LockBufIdxByUsr, pstMapInfo->s8BufIdxForUsr, pstMapInfo->s32LockBufProccessPid, s32Pid);
        if (pstMapInfo->s8LockBufIdxByUsr != -1)
        {
            for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
            {
                DBG_ERR(4045, "dev%u chn%u BitMap[%d]:%d pa=%llx, lock pa=%llx\n", VeDev, VeChn, i, pstMapInfo->bEnableBitMap & (1 << i),
                        pstMapInfoBuf->phyAddr[i], pstMapInfo->stBufArr[pstMapInfo->s8LockBufIdxByUsr].phyAddr[i]);
            }
        }
        s32Ret = MI_ERR_VENC_NOTREADY;
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_IMPL_RoiMode_e eMode, void *pParam)
{
    MI_S32                      s32Ret         = MI_SUCCESS;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;
    MI_U8                       u8OriMapEn     = pstVencRoiAres->u8QpMapEn || pstVencRoiAres->u8ModeMapEn;
    MI_U8                       u8NewMapEn;

    if (eMode == E_MI_VENC_IMPL_ROI_MODE_ROIAREA)
    {
        s32Ret = _MI_VENC_IMPL_SetNormalRoi(VeDev, VeChn, pstChnRes, pParam);
    }
    else if (eMode == E_MI_VENC_IMPL_ROI_MODE_SMARTVC)
    {
        s32Ret = _MI_VENC_IMPL_SetSmartVCRoi(VeDev, VeChn, pstChnRes, pParam);
    }
    else if (eMode == E_MI_VENC_IMPL_ROI_MODE_QPMAP)
    {
        s32Ret = _MI_VENC_IMPL_SetCustomerMap(VeDev, VeChn, pstChnRes, pParam);
    }
    else if (eMode == E_MI_VENC_IMPL_ROI_MODE_BGFPS)
    {
        s32Ret = _MI_VENC_IMPL_SetBgFps(VeDev, VeChn, pstChnRes, pParam);
    }
    else
    {
        DBG_ERR(4087, "dev%u chn%u eMode:%d\n", VeDev, VeChn, eMode);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (s32Ret)
    {
        DBG_ERR(4094, "dev%u chn%u set eMode:%d failed\n", VeDev, VeChn, eMode);
        return s32Ret;
    }

    pstVencRoiAres->u8QpMapEn   = pstVencRoiAres->u32RoiEnBitFlag || pstVencRoiAres->u8SmartVcEn || pstVencRoiAres->u8CustomerQpMapEn;
    pstVencRoiAres->u8ModeMapEn = pstVencRoiAres->u8CustomerModeMapEn
                                  || (pstVencRoiAres->stRoiBgFrmRate.s32SrcFrmRate && pstVencRoiAres->stRoiBgFrmRate.s32DstFrmRate);
    u8NewMapEn                  = pstVencRoiAres->u8QpMapEn || pstVencRoiAres->u8ModeMapEn;
    if (!u8OriMapEn && u8NewMapEn)
    {
        s32Ret = MI_VENC_CORE_AllocCustMap(VeDev, VeChn, pstChnRes, FALSE);
    }
    if (s32Ret)
    {
        pstVencRoiAres->u32RoiEnBitFlag     = 0;
        pstVencRoiAres->u8SmartVcEn         = FALSE;
        pstVencRoiAres->u8CustomerQpMapEn   = FALSE;
        pstVencRoiAres->u8CustomerModeMapEn = FALSE;
        pstVencRoiAres->u8QpMapEn           = FALSE;
        pstVencRoiAres->u8ModeMapEn         = FALSE;
        MI_VENC_CORE_UpdateSmartVCBitrate(pstChnRes);
        return s32Ret;
    }
    if (!pstChnRes->stUserDynamicParam.bSetRes)
    {
        CamOsMemcpy(&pstChnRes->stRoiAresCfg, &pstChnRes->stUserDynamicParam.stUserRoi, sizeof(MI_VENC_CORE_RoiAres_t));
        pstChnRes->u8BufReset = TRUE;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_SetJpeRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_JpegRoiCfg_t *pstVencRoiCfg)
{
    MI_S32                 s32Ret   = MI_SUCCESS;
    MI_VENC_JpegRoiCfg_t  *pstMiRoi = pstVencRoiCfg;
    MI_U32                 u32PicWidth;
    MI_U32                 u32PicHeight;
    MI_U8                  u8WAlign  = 16;
    MI_U8                  u8HAlign;
    MI_VENC_IMPL_Dev_e     eDevType  = pstChnRes->eDevType;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if (pstMiRoi->u32Index >= MI_VENC_MAX_ROI_NUM)
    {
        DBG_ERR(4141, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, pstMiRoi->u32Index);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto RETURN_UNLOCK_CHN;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes || eDevType != E_MI_VENC_IMPL_DEV_JPEG)
    {
        DBG_ERR(4149, "dev%u chn%u dev is NULL or type error %d\n", VeDev, VeChn, eDevType);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto RETURN_UNLOCK_CHN;
    }
    if (pstMiRoi->u8Level > MI_VENC_MAX_JPE_ROI_LEVEL)
    {
        DBG_ERR(4159, "dev%u chn%u wrong roi level:%u\n", VeDev, VeChn, pstMiRoi->u8Level);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto RETURN_UNLOCK_CHN;
    }
    if (!pstMiRoi->bEnable)
    {
        pstChnRes->stUserDynamicParam.stUserRoi.stJpeRoiAres.u32RoiIndexNumberEnableFlag &= ~(1 << pstMiRoi->u32Index);
        pstChnRes->stUserDynamicParam.stUserRoi.stJpeRoiAres.astRoiCfg[pstMiRoi->u32Index].bEnable = FALSE;
    }
    else
    {
        u32PicWidth  = pstChnRes->stCtx.u32EncW;
        u32PicHeight = pstChnRes->stCtx.u32EncH;
        if (pstMiRoi->stRect.u32Left > u32PicWidth || pstMiRoi->stRect.u32Top > u32PicHeight
            || pstMiRoi->stRect.u32Width > u32PicWidth - pstMiRoi->stRect.u32Left
            || pstMiRoi->stRect.u32Height > u32PicHeight - pstMiRoi->stRect.u32Top || !pstMiRoi->stRect.u32Width || !pstMiRoi->stRect.u32Height)
        {
            DBG_ERR(4178, "dev%u chn%u ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", VeDev, VeChn,
                    pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height, u32PicWidth,
                    u32PicHeight);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        u8HAlign = (pstChnRes->eInputFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 && pstChnRes->eInputFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21) ? 8 : 16;
        if ((pstMiRoi->stRect.u32Top & (u8HAlign - 1)) && (pstMiRoi->stRect.u32Left & (u8WAlign - 1)) && (pstMiRoi->stRect.u32Width & (u8WAlign - 1))
            && (pstMiRoi->stRect.u32Height & (u8HAlign - 1)))
        {
            DBG_ERR(4194, "dev%u chn%u all members in Jpe ROI Rect(x:%u, y:%u, w:%u, h:%u) must be align\n", VeDev, VeChn, pstMiRoi->stRect.u32Left,
                    pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        CamOsMemcpy(pstChnRes->stUserDynamicParam.stUserRoi.stJpeRoiAres.astRoiCfg + pstMiRoi->u32Index, pstMiRoi, sizeof(MI_VENC_JpegRoiCfg_t));
    }
    pstChnRes->stUserDynamicParam.stUserRoi.stJpeRoiAres.u32RoiIndexNumberTobeSetFlag |= 1 << pstMiRoi->u32Index;
    if (!pstChnRes->stUserDynamicParam.bSetRes)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI;
    }

RETURN_UNLOCK_CHN:
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_Rect_t         stRect;
    MI_VENC_CORE_DevRes_t *pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_IMPL_Dev_e     eDevType;
    MI_BOOL                bEnable = pstCropCfg->bEnable;

    if (!pstDevRes)
    {
        DBG_ERR(4226, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto RETURN_UNLOCK_CHN;
    }
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        DBG_ERR(4233, "dev%u don't support crop in such bind type:%u\n", VeDev, pstChnRes->eBindType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto RETURN_UNLOCK_CHN;
    }
    if (pstChnRes->pstPrevChnRes || pstChnRes->pstNextChnRes || pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(4241, "dev%u chn%u don't support crop when bind next chn or ifc modeprechn:0x%px, nextchn:0x%px, compressmode:%u\n", VeDev, VeChn,
                pstChnRes->pstPrevChnRes, pstChnRes->pstNextChnRes, pstChnRes->eInputCompressMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto RETURN_UNLOCK_CHN;
    }

    if (bEnable)
    {
        eDevType = pstChnRes->eDevType;
        stRect   = pstCropCfg->stRect;
        if (!pstDevRes->stAlign.u32AlignCropX || !pstDevRes->stAlign.u32AlignCropY)
        {
            DBG_ERR(4254, "The crop of this dev%u chn%u is not set\n", VeDev, VeChn);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            goto RETURN_UNLOCK_CHN;
        }
        if (stRect.u32Width & (pstDevRes->stAlign.u32AlignW - 1))
        {
            DBG_ERR(4261, "dev%u chn%u u32Width:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Width, pstDevRes->stAlign.u32AlignW);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        if (stRect.u32Height & (pstDevRes->stAlign.u32AlignH - 1))
        {
            DBG_ERR(4269, "dev%u chn%u u32Height:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Height, pstDevRes->stAlign.u32AlignH);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        if (stRect.u32Left & (pstDevRes->stAlign.u32AlignCropX - 1))
        {
            DBG_ERR(4277, "dev%u chn%u u32Left:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Left, pstDevRes->stAlign.u32AlignCropX);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        if (stRect.u32Top & (pstDevRes->stAlign.u32AlignCropY - 1))
        {
            DBG_ERR(4285, "dev%u chn%u u32Top:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Top, pstDevRes->stAlign.u32AlignCropY);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        if (stRect.u32Width < pstDevRes->astSpec[eDevType].u32MinWidth
            || stRect.u32Width > pstChnRes->stUserDynamicParam.u32SourceW
            || stRect.u32Left > pstChnRes->stUserDynamicParam.u32SourceW - stRect.u32Width)
        {
            DBG_ERR(4294, "dev%u chn%u set crop param illegal.u32Width:%d u32Left:%d u32MinWidth:%d PicWidth:%d\n", VeDev, VeChn, stRect.u32Width,
                    stRect.u32Left, pstDevRes->astSpec[eDevType].u32MinWidth, pstChnRes->stUserDynamicParam.u32SourceW);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        if (stRect.u32Height < pstDevRes->astSpec[eDevType].u32MinHeight
            || stRect.u32Height > pstChnRes->stUserDynamicParam.u32SourceH
            || stRect.u32Top > pstChnRes->stUserDynamicParam.u32SourceH - stRect.u32Height)
        {
            DBG_ERR(4304, "dev%u chn%u set crop param illegal.u32Height:%d u32Top:%d u32MinHeight:%d PicHeight:%d\n", VeDev, VeChn,
                    stRect.u32Height, stRect.u32Top, pstDevRes->astSpec[eDevType].u32MinHeight, pstChnRes->stUserDynamicParam.u32SourceH);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE
            && stRect.u32Top + MI_VENC_ALIGN32_UP(stRect.u32Height) > MI_VENC_ALIGN32_UP(pstChnRes->stUserDynamicParam.u32SourceH))
        {
            DBG_ERR(4315, "Crop Y:%u + H:%u(32 align:%u) over than pic_height:%d(32 align:%d)\n", stRect.u32Top, stRect.u32Height,
                    MI_VENC_ALIGN32_UP(stRect.u32Height), pstChnRes->stUserDynamicParam.u32SourceH,
                    MI_VENC_ALIGN32_UP(pstChnRes->stUserDynamicParam.u32SourceH));
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
    }
    else
    {
        CamOsMemset(&stRect, 0, sizeof(stRect));
    }

    if (stRect.u32Width != pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width
        || stRect.u32Height != pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height)
    {
        MI_VENC_CORE_ClearAttrIfResChange(VeDev, VeChn, FALSE);
    }
    pstChnRes->stUserDynamicParam.stUserCrop.bEnable = bEnable;
    pstChnRes->stUserDynamicParam.stUserCrop.stRect  = stRect;
    if (!pstChnRes->stUserDynamicParam.bSetRes)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_CROP | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_SPLIT | MI_VENC_PARAM_STREAM;
        if (mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
        {
            CamOsMemcpy(&pstChnRes->stRoiAresCfg, &pstChnRes->stUserDynamicParam.stUserRoi, sizeof(MI_VENC_CORE_RoiAres_t));
            pstChnRes->u8BufReset = TRUE;
        }
        else
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI;
        }
    }

RETURN_UNLOCK_CHN:
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes,
                                             MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_FrameCfg_t    stFrameCfg;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(4381, "%s null ptr\n", "pstHalDevCb");
        s32Ret = MI_ERR_VENC_NULL_PTR;
        goto RETURN_UNLOCK_CHN;
    }
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX
        || (pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE
            && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
                || (g_stMiVencModParam.use_ring_ref && mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))))
        || !pstChnRes->stCtx.bByFrame)
    {
        DBG_ERR(4393, "dev%u super frame not support bind :%u Refring:%d  mode:%u\n", VeDev, pstChnRes->eBindType, g_stMiVencModParam.use_ring_ref,
                pstSuperFrmParam->eSuperFrmMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto RETURN_UNLOCK_CHN;
    }
    if (pstSuperFrmParam->eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE && !pstSuperFrmParam->u32SuperIFrmBitsThr
        && !pstSuperFrmParam->u32SuperPFrmBitsThr)
    {
        DBG_ERR(4402, "dev%u illegal Thr: %u %u\n", VeDev, pstSuperFrmParam->u32SuperIFrmBitsThr, pstSuperFrmParam->u32SuperPFrmBitsThr);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto RETURN_UNLOCK_CHN;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->u8MaxTaskCnt > 1
        && pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        DBG_WRN(4411, "dev%u chn %u jpeg q2 not support reencode\n", VeDev, VeChn);
    }
    else
    {
        pstChnRes->stSuperFrame = *pstSuperFrmParam;
    }

    CamOsMemset(&stFrameCfg, 0, sizeof(stFrameCfg));
    if (mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        stFrameCfg.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
        stFrameCfg.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_DISCARD)
    {
        if (pstChnRes->stSuperFrame.u32SuperIFrmBitsThr < MI_VENC_JPE_SUPERFRM_MIN_SIZE * 8)
        {
            DBG_ERR(4429, "dev%u chn%u super frame threshold less than %u bytes\n", VeDev, VeChn, MI_VENC_JPE_SUPERFRM_MIN_SIZE);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto RETURN_UNLOCK_CHN;
        }
        stFrameCfg.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr - MI_VENC_JPE_SUPERFRM_MIN_SIZE * 8;
    }
    if (pstHalDevCb->SetFrameConfig)
    {
        s32Ret = pstHalDevCb->SetFrameConfig(pstChnRes->hInst, &stFrameCfg);
        if (s32Ret)
        {
            s32Ret = MI_ERR_VENC_UNDEFINED;
        }
    }

RETURN_UNLOCK_CHN:
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 i;

    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (pstChnRes->stCustMap[i].phyAddr && pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE)
        {
            *pPhyAddr                      = pstChnRes->stCustMap[i].phyAddr;
            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE;
            return s32Ret;
        }
    }
    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (pstChnRes->stCustMap[i].phyAddr && pstChnRes->stCustMap[i].eState != E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE)
        {
            *pPhyAddr                      = pstChnRes->stCustMap[i].phyAddr;
            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE;
            return s32Ret;
        }
    }
    return MI_ERR_VENC_NOBUF;
}

static MI_S32 _MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 i;

    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (phyAddr && phyAddr == pstChnRes->stCustMap[i].phyAddr && pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE)
        {
            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET;
            pstChnRes->u8BufReset          = TRUE;
            return s32Ret;
        }
    }
    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        DBG_ERR(4491, "dev%u chn%u apply addr invalid:%llx, cust map (%d):%llx\n", VeDev, VeChn, phyAddr, i, pstChnRes->stCustMap[i].phyAddr);
    }
    return MI_ERR_VENC_ILLEGAL_PARAM;
}

static MI_S32 _MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize)
{
    MI_S32                      s32Ret;
    MI_U32                      u32CustMapIndex;
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

    if (!pPhyAddr)
    {
        DBG_ERR(4507, "%s null ptr\n", "pPhyAddr");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pu32MaxSize)
    {
        DBG_ERR(4508, "%s null ptr\n", "pu32MaxSize");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstVencRoiAres->u32RoiEnBitFlag || pstVencRoiAres->u8SmartVcEn)
    {
        DBG_ERR(4514, "dev%u chn%u conflict with Roi:%x, SmartVC:%d\n", VeDev, VeChn, pstVencRoiAres->u32RoiEnBitFlag, pstVencRoiAres->u8SmartVcEn);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto RETURN_UNLOCK_CHN;
    }
    s32Ret = MI_VENC_CORE_AllocCustMap(VeDev, VeChn, pstChnRes, TRUE);
    if (s32Ret)
    {
        goto RETURN_UNLOCK_CHN;
    }
    for (u32CustMapIndex = 0; u32CustMapIndex < MI_VENC_MAX_CUSTMAP_NUM; u32CustMapIndex++)
    {
        pPhyAddr[u32CustMapIndex] = pstChnRes->stCustMap[u32CustMapIndex].phyAddr;
    }
    *pu32MaxSize = pstChnRes->stCustMap[0].u32Size;

RETURN_UNLOCK_CHN:
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetMapInfoAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_FrameMapAttr_t *pstMapInfoAttr)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_PHY phyAddr       = 0;
    MI_U8  i             = 0;
    MI_U8  bEnableBitMap = 0;

    if (pstChnRes->stMapInfo.s8LockBufIdxByUsr != -1)
    {
        DBG_ERR(4551, "dev%u chn%u MapInf had been got, retry after release\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    else
    {
    for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
    {
        if (pstMapInfoAttr->abEnableMap[i])
        {
            bEnableBitMap |= 1 << i;
        }
    }
    if (bEnableBitMap && !pstChnRes->stMapInfo.PhyAddrBase)
    {
        s32Ret = MI_VENC_CORE_AllocAndSplitMapInfoBuf(pstChnRes, &phyAddr);
    }
    if (!s32Ret)
    {
        pstChnRes->stMapInfo.bEnableBitMap = bEnableBitMap;
    pstChnRes->stMapInfo.stMapInfoAttr = *pstMapInfoAttr;
    }
    }
    if (s32Ret && phyAddr)
    {
        g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, phyAddr);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_ResetMapInfoAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                  s32Ret     = MI_SUCCESS;
    MI_VENC_CORE_MapInfo_t *pstMapInfo = &pstChnRes->stMapInfo;

    if (pstMapInfo->PhyAddrBase)
    {
        g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstMapInfo->PhyAddrBase);
    }
    CamOsMemset(pstMapInfo, 0, sizeof(MI_VENC_CORE_MapInfo_t));
    pstMapInfo->s8LastEnqedBufIdx     = -1;
    pstMapInfo->s8LockBufIdxByUsr     = -1;
    pstMapInfo->s8BufIdxForUsr        = -1;
    pstMapInfo->s32LockBufProccessPid = -1;
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_Buffer_t *pstRecordInfo, MI_U8 bPreLoadPoolIdle)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t  *pstChnRes;
    mi_sys_RingPoolRecord_t stRingPoolRecord;
    MI_SYS_RINGPOOL_HANDLE  pstRingPoolHandle = NULL;

    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(4627, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    CamOsMemset(&stRingPoolRecord, 0, sizeof(stRingPoolRecord));
    if ((!pstChnRes->b2PoolExistandSwitchedto2nd || !(pstRingPoolHandle = pstChnRes->htmpRingPoolHandle) || g_miSysInternalApis.mi_sys_RingPoolGetHeadRecordUnrelease(pstRingPoolHandle, VeChn, &stRingPoolRecord, FALSE, 0))
        && (!(pstRingPoolHandle = pstChnRes->hRingPoolHandle) || g_miSysInternalApis.mi_sys_RingPoolGetHeadRecordUnrelease(pstRingPoolHandle, VeChn, &stRingPoolRecord, FALSE, 0)))
    {
        DBG_WRN(4647, "dev%u chn%u no record need release.\n", VeDev, VeChn);
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        return MI_SUCCESS;
    }
    if (pstRecordInfo && (stRingPoolRecord.PA != pstRecordInfo->u64phyAddress || stRingPoolRecord.u32Length != pstRecordInfo->u32Size))
    {
        MI_VENC_KMSG_WRN(4655, "ms[%lld] dev%u chn%u release mismatch user:addr:0x%llx size:0x%x internal addr:0x%llx size:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                VeDev, VeChn, pstRecordInfo->u64phyAddress, pstRecordInfo->u32Size, stRingPoolRecord.PA, stRingPoolRecord.u32Length);
    }
    if (pstChnRes->bPreLoadPoolIdle != TRUE)
    {
        pstChnRes->bPreLoadPoolIdle = bPreLoadPoolIdle;
    }
    if (pstChnRes->pstDevRes->bBspRingEnable)
    {
        MI_VENC_CORE_ReleaseBspRingBuffer(VeDev, VeChn, &stRingPoolRecord);
    }
    g_miSysInternalApis.mi_sys_RingPoolReleaseHeadRecord(pstRingPoolHandle, pstChnRes->u32ChnId, FALSE);
    if (!g_miSysInternalApis.mi_sys_RingPoolGetHeadRecordUnrelease(pstRingPoolHandle, VeChn, &stRingPoolRecord, FALSE, 0)
        && stRingPoolRecord.eRecordStatus == E_MI_SYS_RECORDSTATUS_DROP)
    {
        MI_VENC_CORE_ClearRingPoolRecords(VeDev, VeChn, TRUE);
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_U32                 u32DevSpecMaxWidth;
    MI_U32                 u32DevSpecMaxPixel;
    MI_U64                 u64InitPixel;

    if (!pstInitParam)
    {
        DBG_ERR(4692, "%s null ptr\n", "pstInitParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(4696, "dev%d is invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (g_stModRes.u8InitDev[VeDev])
    {
        DBG_WRN(4702, "dev%d has already init\n", VeDev);
        g_stModRes.u8InitDev[VeDev]++;
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_EXIST;
    }

    pstDevRes = MI_VENC_CORE_AllocDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(4711, "dev%d pstDevRes is NULL\n", VeDev);
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMemset(pstDevRes, 0, sizeof(MI_VENC_CORE_DevRes_t));
    MI_VENC_IMPL_GetDefaultDevMaxResolution(VeDev, &pstDevRes->u32DevMaxWidth, &pstDevRes->u32DevMaxHeight);
    u32DevSpecMaxWidth = MI_VENC_MAX_RESOLUTION;
    u32DevSpecMaxPixel = MI_VENC_MAX_RESOLUTION * MI_VENC_MAX_RESOLUTION;
    u64InitPixel       = (MI_U64)pstInitParam->u32MaxWidth * pstInitParam->u32MaxHeight;
    if (u64InitPixel < MI_VENC_MIN_INIT_PIXEL || pstInitParam->u32MaxWidth > u32DevSpecMaxWidth
        || u64InitPixel > u32DevSpecMaxPixel)
    {
        DBG_WRN(4732, "dev%d init W/H Invalid(%dx%d) min:(1280x720) max(%dx%d) use default(%dx%d)\n", VeDev, pstInitParam->u32MaxWidth,
                pstInitParam->u32MaxHeight, u32DevSpecMaxWidth, u32DevSpecMaxPixel / u32DevSpecMaxWidth, pstDevRes->u32DevMaxWidth,
                pstDevRes->u32DevMaxHeight);
    }
    else
    {
        pstDevRes->u32DevMaxWidth  = pstInitParam->u32MaxWidth;
        pstDevRes->u32DevMaxHeight = pstInitParam->u32MaxHeight;
    }
    s32Ret = MI_VENC_CORE_CreateDevice(VeDev);
    if (s32Ret)
    {
        MI_VENC_CORE_DestroyDevice(VeDev);
    }
    else
    {
        g_stModRes.u8InitDev[VeDev]++;
    }
    CamOsTsemUp(&g_stModRes.semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetParamScalinglist(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist)
{
    MI_VENC_CORE_ChnRes_t     *pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    MI_S32                     s32Ret      = MI_SUCCESS;

    if (!pstHalDevCb)
    {
        DBG_ERR(4786, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstHalDevCb->SetParamScalinglist)
    {
        s32Ret = pstHalDevCb->SetParamScalinglist(pstChnRes->hInst, pstImplScalinglist);
        if (s32Ret)
        {
            s32Ret = MI_ERR_VENC_UNDEFINED;
        }
    }
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetParamDumpBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_DumpBuffer_t *pstDumpBuffer)
{
    MI_VENC_CORE_ChnRes_t     *pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    MI_S32                     s32Ret      = MI_SUCCESS;

    if (!pstHalDevCb)
    {
        DBG_ERR(4825, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstHalDevCb->SetParamDumpBuffer)
    {
        s32Ret = pstHalDevCb->SetParamDumpBuffer(pstChnRes->hInst, pstDumpBuffer);
        if (s32Ret)
        {
            s32Ret = MI_ERR_VENC_UNDEFINED;
        }
    }
    return s32Ret;
}
