#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_platform.h"
#include "inc/mi_venc_modparam.h"
#include "inc/venc_util.h"
#include "hal_common/hal/common/inc/hal_math.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc
MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

extern MI_VENC_CORE_ModRes_t g_stModRes;

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

#define MI_VENC_MAX_DEV_NUM          10
#define MI_VENC_MAX_CHN_NUM          8
#define MI_VENC_STOP_TIMEOUT_MS      10000
#define MI_VENC_MAX_ROI_NUM          16
#define MI_VENC_MAX_CUSTMAP_NUM      3
#define MI_VENC_MAX_GOP              0xffff
#define MI_VENC_MAX_QP               48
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
#define MI_VENC_MONITOR_TIMEOUT      60
#define MI_VENC_CUSTMAP_DEFAULT_QP   0x20
#define MI_VENC_MIN_INIT_PIXEL       (1280 * 720)
#define MI_VENC_MAX_WAIT_EVENT_CNT   500
#define MI_VENC_UBR_FLAG_LAST        1
#define MI_VENC_UBR_FLAG_CURRENT     2
#define MI_VENC_UBR_FLAG_CHANGED     4

#define MI_VENC_MIN(a, b)         ((a) < (b) ? (a) : (b))
#define MI_VENC_ALIGN32_UP(value) (((value) + 31) & ~31)

#define MI_VENC_IS_UBR(eRcMode)                                                             \
    ((eRcMode) == E_MI_VENC_RC_MODE_H264UBR || (eRcMode) == E_MI_VENC_RC_MODE_H265UBR       \
     || (eRcMode) == E_MI_VENC_RC_MODE_UBR)

#define MI_VENC_DEV_LOCK(pstDevRes)                  \
    do                                               \
    {                                                \
        if (pstDevRes)                               \
        {                                            \
            CamOsMutexLock(&(pstDevRes)->semLock);   \
        }                                            \
    } while (0)

#define MI_VENC_DEV_UNLOCK(pstDevRes)                \
    do                                               \
    {                                                \
        if (pstDevRes)                               \
        {                                            \
            CamOsMutexUnlock(&(pstDevRes)->semLock); \
        }                                            \
    } while (0)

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
     || ((eCmd) < E_MI_VENC_BASE_IDX_MAX && (eMod) != E_MI_VENC_MODTYPE_H264E && (eMod) != E_MI_VENC_MODTYPE_H265E                    \
         && (eMod) != E_MI_VENC_MODTYPE_JPEGE))

#define MI_VENC_UBR_FLAG_SAVE(u32Flag)              \
    do                                              \
    {                                               \
        if (!((u32Flag) & MI_VENC_UBR_FLAG_CHANGED)) \
        {                                           \
            (u32Flag) >>= 1;                        \
        }                                           \
    } while (0)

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

static MI_S32 _MI_VENC_IMPL_SetRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_RoiCfg_t *pstVencRoiCfg);
static MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CropCfg_t *pstCropCfg);
static MI_S32 _MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
static MI_S32 _MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr);
static MI_S32 _MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY phyAddr);
static MI_S32 _MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize);

MI_S32 MI_VENC_IMPL_GetDefaultDevMaxResolution(MI_VENC_DEV VeDev, MI_U32 *pu32MaxWidth, MI_U32 *pu32MaxHeight)
{
    if (MI_VENC_CORE_IsH26xDevice(VeDev))
    {
        *pu32MaxWidth  = 2560;
        *pu32MaxHeight = 2560;
    }
    else
    {
        *pu32MaxWidth  = 2688;
        *pu32MaxHeight = 2688;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_InitSwGop(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32 u32ReportTimeGop = MI_VENC_STAT_TIME_GOP_IN_US;

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        MI_U32 u32GopSec = pstChnRes->stCtx.u32Gop * pstChnRes->stCtx.u32SrcFrmRateDen / pstChnRes->stCtx.u32SrcFrmRateNum;

        if (u32GopSec > 0 && u32GopSec <= 6)
        {
            u32ReportTimeGop = u32GopSec * 1000000 - 4000;
        }
    }
    mi_venc_InitSw(&pstChnRes->stFpsGop, 0, u32ReportTimeGop, MI_VENC_CORE_ReportChnFps, pstChnRes);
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
            DBG_ERR(150, "venc type[%u] is not support!!!\n", eModType);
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
    MI_VENC_DRVCFG_JPE_DriverProbe();
    MI_VENC_Debug_InitProcFs();
}

void MI_VENC_IMPL_Rmmod(void)
{
    MI_VENC_DRVCFG_DriverRemove();
    MI_VENC_DRVCFG_JPE_DriverRemove();
    MI_VENC_Debug_DeinitProcFs();
    CamOsTsemDeinit(&g_stModRes.semLock);
}

void MI_VENC_IMPL_Init(void)
{
    mi_sys_ChipIdx_e eChipIdx;

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(190, (char *)__FUNCTION__);
    CamOsTsemDown(&g_stModRes.semLock);
    if (g_stModRes.u32InitCnt++)
    {
        MI_VENC_INFO(194, "ms[%lld] Already Initialized:%u\n", MI_VENC_BOOT_TIME_MS(), g_stModRes.u32InitCnt);
    }
    else
    {
        eChipIdx = mi_sys_GetPlatFormIdx();
        if (!MI_VENC_CORE_FoundChipIdx(eChipIdx))
        {
            DBG_ERR(203, "This platform is not support, %d\n", eChipIdx);
        }
        else
        {
            MI_VENC_PLATFORM_SetChipIdx(eChipIdx);
        }
    }
    CamOsTsemUp(&g_stModRes.semLock);
}

MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret;

    if (!MI_VENC_CORE_IsChipDevice(VeDev))
    {
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (g_stModRes.bCreateDevInChannel[VeDev] && !g_stModRes.bQuit)
    {
        DBG_ERR(220, "Deinit dev fail. Dev%u created in creat channel, use DestroyChn to destroy dev\n", VeDev);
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
        DBG_WRN(236, "have another bin connect MI_VENC not Deinit:%u\n", g_stModRes.u32InitCnt);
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
                DBG_ERR(262, "dev%u is still in use, the module stays loaded\n", i);
                g_stModRes.bCreateDevInChannel[i] = FALSE;
                bLive = TRUE;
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
        CamOsPrintf("\0015[MI_VENC] DeInit\n");
    }
    CamOsTsemUp(&g_stModRes.semLock);
}

static void MI_VENC_IMPL_Mfe_InitVui(MI_VENC_ParamH264Vui_t *pstVui, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsMemset(pstVui, 0, sizeof(*pstVui));
    pstVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag    = 0;
    pstVui->stVuiAspectRatio.u8AspectRatioIdc                = 1;
    pstVui->stVuiAspectRatio.u16SarHeight                    = 1;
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
    pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
}

static void MI_VENC_IMPL_Mhe_InitVui(MI_VENC_ParamH265Vui_t *pstVui, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsMemset(pstVui, 0, sizeof(*pstVui));
    pstVui->stVuiTimeInfo.u8TimingInfoPresentFlag           = 1;
    pstVui->stVuiTimeInfo.u32NumUnitsInTick                 = 0;
    pstVui->stVuiTimeInfo.u32TimeScale                      = 0;
    pstVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag   = 0;
    pstVui->stVuiVideoSignal.u8VideoFormat                  = 5;
    pstVui->stVuiVideoSignal.u8VideoFullRangeFlag           = 1;
    pstVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = 0;
    pstVui->stVuiVideoSignal.u8ColourPrimaries              = 1;
    pstVui->stVuiVideoSignal.u8TransferCharacteristics      = 1;
    pstVui->stVuiVideoSignal.u8MatrixCoefficients           = 1;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
}

static void _MI_VENC_IMPL_InitRcAndDeflicker(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        ST_HalRcParam *pstVencRcParam = &pstChnRes->stVencRcParam;

        {
            ST_HalDeflickerSeqParam stDeflickerSeqParam;

            CamOsMemset(&stDeflickerSeqParam, 0, sizeof(stDeflickerSeqParam));
            pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, &stDeflickerSeqParam,
                                                                   E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER);
            pstChnRes->stVencDeflicker.bEnable = TRUE;
            if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_FIXQP)
            {
                stDeflickerSeqParam.eDeflickerHwLevel = 5;
            }
            pstChnRes->stVencDeflicker.u8Strength0 = 7 - stDeflickerSeqParam.eDeflickerHwLevel;
            pstChnRes->stVencDeflicker.u8Strength1 = stDeflickerSeqParam.u8RcDeflickerLevel;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DEFLICKER;
        }

        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            {
                ST_HalDblkParam stDblkParam;

                CamOsMemset(&stDblkParam, 0, sizeof(stDblkParam));
                pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, &stDblkParam,
                                                                       E_VENC_HAL_DEFAULT_PARAM_TYPE_DBLK);
                pstChnRes->stH265Dblk.disable_deblocking_filter_idc = stDblkParam.u8DisableDblk;
                pstChnRes->stH265Dblk.slice_tc_offset_div2          = stDblkParam.s8AlphaOffsetDiv2;
                pstChnRes->stH265Dblk.slice_beta_offset_div2        = stDblkParam.s8BetaOffsetDiv2;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
            }
            {
                ST_HalTransParam stTransParam;

                CamOsMemset(&stTransParam, 0, sizeof(stTransParam));
                pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, &stTransParam,
                                                                       E_VENC_HAL_DEFAULT_PARAM_TYPE_TRANS);
                pstChnRes->stH265Trans.s32ChromaQpIndexOffset = stTransParam.s8CbQpOffset;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_H265_TRANS;
            }
        }
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            {
                ST_HalDblkParam stDblkParam;

                CamOsMemset(&stDblkParam, 0, sizeof(stDblkParam));
                pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, &stDblkParam,
                                                                       E_VENC_HAL_DEFAULT_PARAM_TYPE_DBLK);
                pstChnRes->stH264Dblk.disable_deblocking_filter_idc = stDblkParam.u8DblkFilterIdc;
                pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2    = stDblkParam.s8AlphaOffsetDiv2;
                pstChnRes->stH264Dblk.slice_beta_offset_div2        = stDblkParam.s8BetaOffsetDiv2;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
            }
            {
                ST_HalTransParam stTransParam;

                CamOsMemset(&stTransParam, 0, sizeof(stTransParam));
                pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, &stTransParam,
                                                                       E_VENC_HAL_DEFAULT_PARAM_TYPE_TRANS);
                pstChnRes->stH264Trans.s32ChromaQpIndexOffset = stTransParam.s8ChromaQpOffset;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_TRANS;
            }
        }

        pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams(pstChnRes->hInst, pstVencRcParam, E_VENC_HAL_DEFAULT_PARAM_TYPE_RC);
        pstVencRcParam->eRcMode         = E_HAL_RC_MODE_FIXQP;
        pstVencRcParam->u32IntraPeriod  = MI_VENC_DEFAULT_GOP;
        pstVencRcParam->u32SrcFrmRateNum = MI_VENC_DEFAULT_FPS;
        pstVencRcParam->u32SrcFrmRateDen = 1;
        pstVencRcParam->u8IQp           = 32;
        pstVencRcParam->u8PQp           = 32;
        pstVencRcParam->u32BitRate      = MI_VENC_DEFAULT_BITRATE;
        pstChnRes->stCtx.u32Gop           = MI_VENC_DEFAULT_GOP;
        pstChnRes->stCtx.u32TargetBitrate = MI_VENC_DEFAULT_BITRATE;
        pstChnRes->stCtx.u32SrcFrmRateNum = MI_VENC_DEFAULT_FPS;
        pstChnRes->stCtx.u32SrcFrmRateDen = 1;
        if (!pstDevRes->bSetDefaultRc)
        {
            CamOsMemcpy(&pstDevRes->stDefaultRc, pstVencRcParam, sizeof(ST_HalRcParam));
            pstDevRes->bSetDefaultRc = TRUE;
        }
    }
    else
    {
        ST_JpeRcParams *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

        pstJpeRcParams->eRCMod          = JPE_RCMOD_CQP;
        pstJpeRcParams->u32BitRate      = 20000000;
        pstJpeRcParams->u32FrmRateNum   = 0;
        pstJpeRcParams->u32FrmRateDen   = 1;
        pstJpeRcParams->s32InitialDelay = 1000;
        pstJpeRcParams->s32BufLevel     = 8;
        pstJpeRcParams->u8QFactor       = 70;
        pstJpeRcParams->u8MaxQFactor    = 90;
        pstJpeRcParams->u8MinQFactor    = 20;
        pstJpeRcParams->s32ChangPos     = 80;
        CamOsMemcpy(pstJpeRcParams->u8YQTable, g_u8LuminanceQTable, sizeof(g_u8LuminanceQTable));
        CamOsMemcpy(pstJpeRcParams->u8CQTable, g_u8ChrominanceQTable, sizeof(g_u8ChrominanceQTable));
        if (!pstDevRes->bSetDefaultRc)
        {
            CamOsMemcpy(&pstDevRes->stDefaultRc, pstJpeRcParams, sizeof(ST_JpeRcParams));
            pstDevRes->bSetDefaultRc = TRUE;
        }
    }
}

static MI_S32 _MI_VENC_IMPL_SetRcAttr(MI_VENC_CHN VeChn, MI_VENC_RcAttr_t stRcAttr, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    ST_HalRcParam  *pstRcParam     = &pstChnRes->stVencRcParam;
    ST_JpeRcParams *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;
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
                DBG_ERR(420, "Cbr err param, gop:%u, bitrate:%u, fps %u\n", pstCbr->u32Gop, pstCbr->u32BitRate, pstCbr->u32SrcFrmRateNum);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_CBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultRc, sizeof(ST_HalRcParam));
            }
            pstRcParam->eRcMode          = E_HAL_RC_MODE_CBR;
            pstRcParam->u32IntraPeriod   = pstCbr->u32Gop;
            pstRcParam->u32SrcFrmRateNum = pstCbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen = pstCbr->u32SrcFrmRateDen > 0 ? pstCbr->u32SrcFrmRateDen : 1;
            pstRcParam->u32BitRate       = pstCbr->u32BitRate;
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
                DBG_ERR(445, "Vbr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", pstVbr->u32Gop, pstVbr->u32MaxBitRate,
                        pstVbr->u32SrcFrmRateNum, pstVbr->u32MaxQp, pstVbr->u32MinQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_VBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultRc, sizeof(ST_HalRcParam));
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
                DBG_ERR(483, "Avbr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", pstAvbr->u32Gop, pstAvbr->u32MaxBitRate,
                        pstAvbr->u32SrcFrmRateNum, pstAvbr->u32MaxQp, pstAvbr->u32MinQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_AVBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultRc, sizeof(ST_HalRcParam));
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
                DBG_ERR(519, "id %d Ubr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", VeChn, pstUbr->u32Gop,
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
                pstRcParam->u8IfbcEnable  = 0;
            }
            else if (pstUbr->eUbrMode == E_MI_VENC_UBR_MODE_FIXED_BLOCK_QP)
            {
                pstRcParam->u8HvsqpEnable = 0;
                pstRcParam->u8IfbcEnable  = 0;
            }
            else
            {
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
                DBG_ERR(559, "Cvbr invalid parameter, gop:%d, max rate:%d, long max:%d min:%d, stats time long:%d short:%d\n", pstCvbr->u32Gop,
                        pstCvbr->u32MaxBitRate, pstCvbr->u32LongTermMaxBitRate, pstCvbr->u32LongTermMinBitRate, pstCvbr->u32LongTermStatsTime,
                        pstCvbr->u32ShortTermStatsTime);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstRcParam->eRcMode != E_HAL_RC_MODE_CVBR)
            {
                CamOsMemcpy(pstRcParam, &pstChnRes->pstDevRes->stDefaultRc, sizeof(ST_HalRcParam));
            }
            pstRcParam->eRcMode               = E_HAL_RC_MODE_CVBR;
            pstRcParam->u32IntraPeriod        = pstCvbr->u32Gop;
            pstRcParam->u32StatTime           = pstCvbr->u32StatTime;
            pstRcParam->u32SrcFrmRateNum      = pstCvbr->u32SrcFrmRateNum;
            pstRcParam->u32SrcFrmRateDen      = pstCvbr->u32SrcFrmRateDen;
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
                DBG_ERR(590, "fixqp err param, gop:%u, fps %u, Iqp %u Pqp %u\n", pstFixQp->u32Gop, pstFixQp->u32SrcFrmRateNum,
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
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        {
            MI_VENC_AttrMjpegCbr_t *pstCbrQp = &stRcAttr.stAttrMjpegCbr;

            if (pstJpeRcParams->eRCMod != JPE_RCMOD_CBR)
            {
                CamOsMemcpy(pstJpeRcParams, &pstChnRes->pstDevRes->stDefaultRc, sizeof(ST_JpeRcParams));
            }
            pstJpeRcParams->eRCMod        = JPE_RCMOD_CBR;
            pstJpeRcParams->u32BitRate    = pstCbrQp->u32BitRate;
            pstJpeRcParams->u32FrmRateNum = pstCbrQp->u32SrcFrmRateNum;
            pstJpeRcParams->u32FrmRateDen = pstCbrQp->u32SrcFrmRateDen;
            if (!pstCbrQp->u32BitRate)
            {
                DBG_WRN(618, "bitrate %d is invalid, set 1000000 instead\n", pstJpeRcParams->u32BitRate);
                pstJpeRcParams->u32BitRate = MI_VENC_DEFAULT_JPEG_BITRATE;
            }
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGVBR:
        {
            MI_VENC_AttrMjpegVbr_t *pstVbrQp = &stRcAttr.stAttrMjpegVbr;

            if (pstJpeRcParams->eRCMod != JPE_RCMOD_VBR)
            {
                CamOsMemcpy(pstJpeRcParams, &pstChnRes->pstDevRes->stDefaultRc, sizeof(ST_JpeRcParams));
            }
            pstJpeRcParams->eRCMod        = JPE_RCMOD_VBR;
            pstJpeRcParams->u32BitRate    = pstVbrQp->u32MaxBitRate;
            pstJpeRcParams->u32FrmRateNum = pstVbrQp->u32SrcFrmRateNum;
            pstJpeRcParams->u32FrmRateDen = pstVbrQp->u32SrcFrmRateDen;
            if (!pstVbrQp->u32MaxBitRate)
            {
                DBG_WRN(637, "bitrate %d is invalid, set 1000000 instead\n", pstJpeRcParams->u32BitRate);
                pstJpeRcParams->u32BitRate = MI_VENC_DEFAULT_JPEG_BITRATE;
            }
            break;
        }
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
        {
            MI_VENC_AttrMjpegFixQp_t *pstFixQp = &stRcAttr.stAttrMjpegFixQp;

            pstJpeRcParams->eRCMod        = JPE_RCMOD_CQP;
            pstJpeRcParams->u32FrmRateNum = pstFixQp->u32SrcFrmRateNum;
            pstJpeRcParams->u32FrmRateDen = pstFixQp->u32SrcFrmRateDen;
            if (pstFixQp->u32Qfactor < MI_VENC_MIN_QFACTOR)
            {
                DBG_WRN(652, "qf:%d less than min_qf: %d, set to min_qf\n", pstFixQp->u32Qfactor, MI_VENC_MIN_QFACTOR);
                pstJpeRcParams->u8QFactor = MI_VENC_MIN_QFACTOR;
            }
            else if (pstFixQp->u32Qfactor > MI_VENC_MAX_QFACTOR)
            {
                DBG_WRN(657, "qf:%d more than max_qf: %d, set to max_qf\n", pstFixQp->u32Qfactor, MI_VENC_MAX_QFACTOR);
                pstJpeRcParams->u8QFactor = MI_VENC_MAX_QFACTOR;
            }
            else
            {
                pstJpeRcParams->u8QFactor = pstFixQp->u32Qfactor;
            }
            break;
        }
        default:
            DBG_ERR(668, "unknow rcMode 0x%x\n", stRcAttr.eRcMode);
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
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_ATTR;
    if (MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        _MI_VENC_CORE_CalculateVuiTimingInfo(pstChnRes);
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

    if (!MI_VENC_CORE_IsChipDevice(VeDev) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstAttr)
    {
        DBG_ERR(753, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstAttr");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    eDevType = _MI_VENC_IMPL_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType >= E_MI_VENC_IMPL_DEV_MAX)
    {
        DBG_ERR(760, "dev%u type:%u error\n", VeDev, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (eDevType == E_MI_VENC_IMPL_DEV_AV1)
    {
        DBG_ERR(765, "dev%u type:%u not support av1\n", VeDev, eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    s32Ret = MI_VENC_CORE_CheckChnAttr(VeDev, VeChn, pstAttr);
    if (s32Ret)
    {
        DBG_ERR(772, "dev%u chn%u devtype:%d eType:%d rc mode:%d s32Ret=0x%x err\n", VeDev, VeChn, eDevType, pstAttr->stVeAttr.eType,
                pstAttr->stRcAttr.eRcMode, s32Ret);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (!g_stModRes.u8InitDev[VeDev])
    {
        MI_VENC_InitParam_t stInitParam;

        CamOsMemset(&stInitParam, 0, sizeof(stInitParam));
        MI_VENC_IMPL_GetDefaultDevMaxResolution(VeDev, &stInitParam.u32MaxWidth, &stInitParam.u32MaxHeight);
        DBG_WRN(782,
                "The user does not call MI_VENC_CreateDev to create the device defore using MI_VENC_CreateChn.\nBy default, (%dx%d) is used to "
                "as the maximum encoding width and height of the device%d\n",
                stInitParam.u32MaxWidth, stInitParam.u32MaxHeight, VeDev);
        s32Ret = MI_VENC_IMPL_InitDev(VeDev, &stInitParam);
        if (s32Ret && s32Ret != MI_ERR_VENC_EXIST)
        {
            DBG_ERR(789, "Init dev%u err:0x%x\n", VeDev, s32Ret);
            return s32Ret;
        }
        g_stModRes.bCreateDevInChannel[VeDev] = TRUE;
    }

    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(798, "dev%u is not created.\n", VeDev);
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
    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    pstChnRes->eInputFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    pstChnRes->eDevType     = eDevType;
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_JPEGE:
            pstChnRes->u32BufSize       = pstAttr->stVeAttr.stAttrJpeg.u32BufSize;
            pstChnRes->stCtx.bByFrame   = pstAttr->stVeAttr.stAttrJpeg.bByFrame;
            pstChnRes->stCtx.pu32W      = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
            pstChnRes->stCtx.pu32H      = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
            pstChnRes->stCtx.pu32MaxW   = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth;
            pstChnRes->stCtx.pu32MaxH   = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstChnRes->u32BufSize       = pstAttr->stVeAttr.stAttrH265e.u32BufSize;
            pstChnRes->stCtx.bByFrame   = pstAttr->stVeAttr.stAttrH265e.bByFrame;
            pstChnRes->stCtx.pu32W      = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
            pstChnRes->stCtx.pu32H      = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
            pstChnRes->stCtx.pu32MaxW   = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicWidth;
            pstChnRes->stCtx.pu32MaxH   = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicHeight;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
            MI_VENC_IMPL_Mhe_InitVui(&pstChnRes->stH265Vui, pstChnRes);
            break;
        case E_MI_VENC_MODTYPE_H264E:
        default:
            pstChnRes->u32BufSize       = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
            pstChnRes->stCtx.bByFrame   = pstAttr->stVeAttr.stAttrH264e.bByFrame;
            pstChnRes->stCtx.pu32W      = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
            pstChnRes->stCtx.pu32H      = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
            pstChnRes->stCtx.pu32MaxW   = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicWidth;
            pstChnRes->stCtx.pu32MaxH   = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicHeight;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DBLK;
            MI_VENC_IMPL_Mfe_InitVui(&pstChnRes->stH264Vui, pstChnRes);
            break;
    }
    pstChnRes->stCtx.u32YuvContentW          = *pstChnRes->stCtx.pu32W;
    pstChnRes->stCtx.u32YuvContentH          = *pstChnRes->stCtx.pu32H;
    pstChnRes->stUserDynamicParam.u32SourceW = *pstChnRes->stCtx.pu32W;
    pstChnRes->stUserDynamicParam.u32SourceH = *pstChnRes->stCtx.pu32H;
    pstChnRes->stCtx.u32EncW                 = *pstChnRes->stCtx.pu32W;
    pstChnRes->stCtx.u32EncH                 = *pstChnRes->stCtx.pu32H;
    MI_VENC_INFO(870,
                 "ms[%lld] dev%u chn%u u32BufSize:0x%x bByFrame:%u u32PicWidth:%u u32PicHeight:%u u32MaxPicWidth:%u u32MaxPicHeight:%u\n",
                 MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, pstChnRes->u32BufSize, pstChnRes->stCtx.bByFrame, *pstChnRes->stCtx.pu32W,
                 *pstChnRes->stCtx.pu32H, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH);

    s32Ret = MI_VENC_CORE_VerifyFps(pstAttr, &u32UserFrcNum, &u32UserFrcDen);
    if (s32Ret)
    {
        DBG_ERR(879, "dev%u chn%u VerifyFps fail\n", VeDev, VeChn);
        goto FREE_CHN_RES;
    }
    s32Ret = MI_VENC_CORE_ValidateResolution(VeDev, VeChn, &pstChnRes->stChnAttr);
    if (s32Ret)
    {
        DBG_ERR(886, "dev%d chn%d resolution verificaton err\n", VeDev, VeChn);
        goto FREE_CHN_RES;
    }
    if (VeChn >= pstDevRes->u32MaxChnNum)
    {
        DBG_ERR(892, "dev:%d chn id:%d need < max chn num:%d\n", VeDev, VeChn, pstDevRes->u32MaxChnNum);
        s32Ret = MI_ERR_VENC_INVALID_CHNID;
        goto FREE_CHN_RES;
    }
    s32Ret = MI_VENC_DEBUG_AllocChnDbgFsInfoHandle(VeDev, VeChn);
    if (s32Ret)
    {
        goto FREE_CHN_RES;
    }
    s32Ret = pstDevRes->pstHalDevCb->CreateInstance(pstDevRes->hHalDev, &pstChnRes->hInst, pstChnRes->eDevType, VeChn);
    if (s32Ret)
    {
        DBG_ERR(905, "CreateInstance failed for dev%u chn%u\n", VeDev, VeChn);
        goto FREE_CHN_RES;
    }

    _MI_VENC_IMPL_InitRcAndDeflicker(pstChnRes);
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_ATTR | MI_VENC_PARAM_RC_PARAM;
    s32Ret = MI_VENC_CORE_ConfigVeAttr(VeDev, VeChn, &pstChnRes->stChnAttr);
    if (s32Ret)
    {
        DBG_ERR(918, "dev%u chn%u failed to config attr, err:0x%x\n", VeDev, VeChn, s32Ret);
        goto DESTROY_INSTANCE;
    }
    s32Ret = _MI_VENC_IMPL_SetRcAttr(VeChn, pstChnRes->stChnAttr.stRcAttr, pstChnRes);
    if (s32Ret)
    {
        DBG_ERR(924, "dev%u chn%u failed to config attr, err:0x%x\n", VeDev, VeChn, s32Ret);
        goto DESTROY_INSTANCE;
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        s32Ret = MI_VENC_CORE_ConfigFrcPort(VeDev, VeChn, u32UserFrcNum, u32UserFrcDen);
        if (s32Ret)
        {
            DBG_ERR(933, "dev%u chn%u ConfigFrcPort err\n", VeDev, VeChn);
            goto DESTROY_INSTANCE;
        }
        pstChnRes->u32LastFrcNum = u32UserFrcNum;
        pstChnRes->u32LastFrcDen = u32UserFrcDen;
    }
    if (MI_VENC_IS_UBR(pstChnRes->stChnAttr.stRcAttr.eRcMode))
    {
        MI_VENC_CORE_UpdateUserAttr(&pstChnRes->stChnAttr, &pstChnRes->stUserChnAttr);
        MI_VENC_UBR_FLAG_SAVE(pstChnRes->u32UbrFlag);
        pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CURRENT;
        pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CHANGED;
    }
    if (!pstChnRes->stCtx.bByFrame
        && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E))
    {
        s32Ret = MI_VENC_CORE_EnableSliceIrq(VeDev, VeChn);
        if (s32Ret)
        {
            goto DESTROY_INSTANCE;
        }
    }
    pstChnRes->pstTaskInfoPool = CamOsMemAlloc(sizeof(MI_VENC_CORE_TaskInfo_t) * pstDevRes->stExtraCaps.u8MaxCountPerChn);
    if (!pstChnRes->pstTaskInfoPool)
    {
        s32Ret = MI_ERR_VENC_NOMEM;
        goto DESTROY_INSTANCE;
    }

    pstChnRes->u32UpdateAttrCnt     = 1;
    pstChnRes->u64SeqNum            = 0;
    pstChnRes->bAllocBuffer         = TRUE;
    pstChnRes->u8ParamKeepCnt       = 0;
    pstChnRes->u32ExceptionFlag     = 0;
    pstChnRes->u32RingBufTotalCount = 0;
    pstChnRes->u32RingBufUnreadCount = 0;
    pstChnRes->hRingPoolHandle      = 0;
    CamOsMemset(&pstChnRes->stUserData, 0, sizeof(pstChnRes->stUserData));
    CamOsMemset(&pstChnRes->stVatUserData, 0, sizeof(pstChnRes->stVatUserData));
    pstChnRes->u32MaxStrmCnt        = MI_VENC_DEFAULT_STREAM_CNT;
    pstChnRes->u32NextPoolMaxStrmCnt = MI_VENC_DEFAULT_STREAM_CNT;
    pstChnRes->u32MaxStrmCntPreload = -1;
    CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);
    CamOsMemset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    mi_venc_InitSw(&pstChnRes->stFps1s, 0, MI_VENC_STAT_TIME_1S_IN_US, MI_VENC_CORE_ReportChnFps, pstChnRes);
    mi_venc_InitSw(&pstChnRes->stFps10s, 0, MI_VENC_STAT_TIME_10S_IN_US, MI_VENC_CORE_ReportChnFps, pstChnRes);
    _MI_VENC_InitSwGop(pstChnRes);
    MI_VENC_DEBUG_InitBufferFullRecordList(VeDev, VeChn);
    pstChnRes->u8MaxTaskCnt    = MI_VENC_MIN(pstDevRes->stExtraCaps.u8MaxCountPerChn, pstDevRes->u8MaxTaskCnt);
    CamOsMemset(pstChnRes->pstTaskInfoPool, 0, sizeof(MI_VENC_CORE_TaskInfo_t) * pstDevRes->stExtraCaps.u8MaxCountPerChn);
    MI_VENC_CORE_EncodeSmoothWindowInit(VeDev, VeChn);
    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_task_info);
    MI_VENC_CORE_InitDropTaskInfo(pstChnRes);
    CamOsSpinInit(&pstChnRes->spinlock_of_bsp_ring_list);
    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_entry_jpe_drop_record);
    CamOsMutexInit(&pstChnRes->stJpeRecordMutex);
    CamOsAtomicSet(&pstChnRes->stAtomTaskCnt, 0);
    MI_VENC_DEBUG_InitStatTimeInfo(VeDev, VeChn);
    MI_VENC_DEBUG_InitFlowStatTimeIntvl(VeDev, VeChn);
    pstChnRes->bCreate = TRUE;
    MI_VENC_CORE_PmTrySleep(VeDev);
    pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt++;
    CamOsTsemUp(&g_stModRes.semLock);
    return s32Ret;

DESTROY_INSTANCE:
    s32DestroyRet = pstDevRes->pstHalDevCb->DestroyInstance(pstChnRes->hInst);
    if (s32DestroyRet)
    {
        DBG_ERR(1009, "Unable to destroy instance err:0x%x\n", s32DestroyRet);
    }
FREE_CHN_RES:
    MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(VeDev, VeChn);
    MI_VENC_CORE_FreeChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DeinitDevInChannel(VeDev);
    MI_VENC_CORE_PmTrySleep(VeDev);
    CamOsTsemUp(&g_stModRes.semLock);
    DBG_ERR(1019, "[NG] Create Encode dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    return MI_ERR_VENC_NOTREADY;
}

MI_S32 MI_VENC_IMPL_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if (!MI_VENC_CORE_IsChipDevice(VeDev) || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_INFO(1027, "ms[%lld] dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
    if (!g_stModRes.u8InitDev[VeDev])
    {
        DBG_ERR(1031, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(1038, "dev%u is not created.\n", VeDev);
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

static MI_S32 _MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32PendingCnt, MI_BOOL bIgnoreHeld);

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

    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(1075, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (!pstDevRes->pastChnRes[VeChn])
    {
        DBG_ERR(1082, "chn%u is released.\n", VeChn);
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_UNEXIST;
    }
    if (!pstDevRes->pastChnRes[VeChn]->u8ChnInitCnt)
    {
        DBG_ERR(1090, "dev%u is not created.\n", VeDev);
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
        DBG_WRN(1107, "dev%u chn%u pstChnRes:%p is not created\n", VeDev, VeChn, pstChnRes);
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
            DBG_ERR(1129, "dev%u chn%u stop err:0x%x\n", VeDev, VeChn, s32Ret);
            pstChnRes->u8ChnInitCnt++;
            return s32Ret;
        }
        bNeedStartChannel = TRUE;
    }

    CamOsMutexLock(&pstChnRes->semLock);
    MI_VENC_CORE_PmTryWake(VeDev);
    s32RefCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (s32RefCnt)
    {
        DBG_WRN(1142, "dev%u chn%u destory with unrelease stream%d\n", VeDev, VeChn, s32RefCnt);
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(1146, "%s null ptr\n", "pstHalDevCb");
        pstChnRes->u8ChnInitCnt++;
        CamOsMutexUnlock(&pstChnRes->semLock);
        MI_VENC_CORE_PmTrySleep(VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }

    pstNextChnRes = pstChnRes->pstNextChnRes;
    if (pstNextChnRes)
    {
        CamOsMutexLock(&pstNextChnRes->semLock);
        pstChnRes->pstNextChnRes     = NULL;
        pstNextChnRes->pstPrevChnRes = NULL;
        if (pstHalDevCb->SetBindNextInst)
        {
            pstHalDevCb->SetBindNextInst(pstChnRes->hInst, FALSE, pstNextChnRes->hInst);
        }
        CamOsMutexUnlock(&pstNextChnRes->semLock);
        DBG_WRN(1159, "dev%u chn%u need unbind next dev%u chn%u before destroy, please call MI_SYS_UnBindChnPort first!\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstNextChnRes->pstDevRes->u32DevId, pstNextChnRes->u32ChnId);
    }
    pstPrevChnRes = pstChnRes->pstPrevChnRes;
    if (pstPrevChnRes)
    {
        CamOsMutexLock(&pstPrevChnRes->semLock);
        pstChnRes->pstPrevChnRes     = NULL;
        pstPrevChnRes->pstNextChnRes = NULL;
        if (pstHalDevCb->SetBindNextInst)
        {
            pstHalDevCb->SetBindNextInst(pstPrevChnRes->hInst, FALSE, pstChnRes->hInst);
        }
        CamOsMutexUnlock(&pstPrevChnRes->semLock);
        DBG_WRN(1174, "dev%u chn%u need unbind prev dev%u chn%u before destroy, please call MI_SYS_UnBindChnPort first!\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstPrevChnRes->pstDevRes->u32DevId, pstPrevChnRes->u32ChnId);
    }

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
        DBG_ERR(1190, "Unable to destroy dev%u chn%u instance err:0x%x\n", VeDev, VeChn, s32Ret);
        goto EXIT;
    }

    if (pstChnRes->stUserData.pu8Data)
    {
        CamOsMemRelease(pstChnRes->stUserData.pu8Data);
    }
    if (pstChnRes->stVatUserData.pu8Data)
    {
        CamOsMemRelease(pstChnRes->stVatUserData.pu8Data);
    }
    MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(VeDev, VeChn);
    MI_VENC_CORE_FreeCustMap(VeDev, VeChn);
    MI_VENC_CORE_EncodeTimeDeinit(VeDev, VeChn);
    CamOsMemRelease(pstChnRes->pstTaskInfoPool);
    MI_VENC_CORE_FreeChnMemory(VeDev, VeChn);
    MI_VENC_CORE_FreeRingPool(VeDev, VeChn);
    MI_VENC_CORE_ReleaseJpeDropRecord(pstChnRes);
    CamOsSpinDeinit(&pstChnRes->spinlock_of_bsp_ring_list);
    CAM_OS_LIST_DEL(&pstChnRes->list_entry_jpe_drop_record);
    CamOsMutexDestroy(&pstChnRes->stJpeRecordMutex);
    MI_VENC_CORE_ResetChnRes(VeDev, VeChn);
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_CORE_FreeChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DeinitDevInChannel(VeDev);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return MI_SUCCESS;

EXIT:
    pstChnRes->u8ChnInitCnt++;
    if (bNeedStartChannel && !pstChnRes->bOwnerExit)
    {
        MI_VENC_RecvPicParam_t stRecvPicParam;

        CamOsMutexUnlock(&pstChnRes->semLock);
        stRecvPicParam.s32RecvPicNum = 0;
        MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &stRecvPicParam);
        CamOsMutexLock(&pstChnRes->semLock);
    }
    DBG_ERR(1238, "Unable to stop dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return MI_ERR_VENC_CHN_NOT_STOPPED;
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(1252, "dev%d invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1253, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1258, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(1266, "dev%u chn%u is started, please stop firstly\n", VeDev, VeChn);
        CamOsMutexUnlock(&pstChnRes->semLock);
        return MI_ERR_VENC_UNDEFINED;
    }
    MI_VENC_CORE_ReleaseRingPoolRecords(VeDev, VeChn);
    if (pstChnRes->htmpRingPoolHandle)
    {
        MI_SYS_RingPool_Record_t stRingPoolRecord;

        while (!g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, &stRingPoolRecord,
                                                                           TRUE, 0))
        {
            g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE);
        }
        if (pstChnRes->b2PoolExistandSwitchedto2nd)
        {
            CamOsTsemDown(&pstChnRes->stPollSemlock);
            s32Ret                                 = MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->htmpRingPoolHandle);
            pstChnRes->b2PoolExistandSwitchedto2nd = FALSE;
            CamOsTsemUp(&pstChnRes->stPollSemlock);
        }
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_RecvPicParam_t stRecvPicParam;

    stRecvPicParam.s32RecvPicNum = 0;
    return MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &stRecvPicParam);
}

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t    *pstChnRes;
    MI_BOOL                   bAllocTruely = FALSE;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstRecvParam)
    {
        DBG_ERR(1326, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstRecvParam");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstRecvParam->s32RecvPicNum < 0)
    {
        DBG_ERR(1330, "dev%u chn%u s32RecvPicNum %d is illegal.\n", VeDev, VeChn, pstRecvParam->s32RecvPicNum);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1337, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_CORE_PmTryWake(VeDev);
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(1344, "%s null ptr\n", "pstHalDevCb");
        MI_VENC_CORE_PmTrySleep(VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_START);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START);

    MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->bStart == TRUE)
    {
        if (pstChnRes->u32ReceiveFrameCnt)
        {
            DBG_WRN(1359, "dev%u chn%u still need receive %d frame.\n", VeDev, VeChn, pstChnRes->u32ReceiveFrameCnt);
        }
        else if (pstRecvParam->s32RecvPicNum)
        {
            pstChnRes->u32ReceiveFrameCnt  = pstRecvParam->s32RecvPicNum;
            pstChnRes->bUseReceiveFrameCnt = TRUE;
        }
        else
        {
            pstChnRes->bUseReceiveFrameCnt = FALSE;
            DBG_WRN(1369, "dev%u chn%u is already started.\n", VeDev, VeChn);
        }
        if (pstChnRes->bPortsOff)
        {
            s32Ret = MI_VENC_CORE_EnableChannel(VeDev, VeChn);
            if (s32Ret == MI_SUCCESS && pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes)
            {
                pstChnRes->pstDevRes->u64SclRingChnBitmap |= 1ULL << pstChnRes->u8SclChnId;
            }
        }
        goto EXIT;
    }

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->bProcessTimeout == TRUE)
    {
        MI_U32 u32WaitCnt = MI_VENC_MAX_WAIT_EVENT_CNT;

        CamOsMutexUnlock(&pstChnRes->semLock);
        MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        do
        {
            u32WaitCnt--;
            CamOsMsSleep(10);
        } while (u32WaitCnt && pstChnRes->pstDevRes->bProcessTimeout == TRUE);
        MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
        CamOsMutexLock(&pstChnRes->semLock);
        if (!u32WaitCnt)
        {
            DBG_ERR(1393, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
        }
    }

    if (pstChnRes->bAllocBuffer == TRUE)
    {
        if (MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstHalDevCb->SetRecRefRing)
        {
            pstHalDevCb->SetRecRefRing(pstChnRes->hInst, g_stMiVencModParam.use_ring_ref);
        }
        s32Ret = MI_VENC_CORE_AllocChnMemory(VeDev, VeChn, pstChnRes);
        if (s32Ret)
        {
            DBG_ERR(1410, "dev%u chn%u alloc internal err:0x%x\n", VeDev, VeChn, s32Ret);
            goto EXIT;
        }
        pstChnRes->pstDevRes->bBspRingEnable = MI_VENC_CORE_IsJpegDevice(VeDev) && pstChnRes->pstDevRes->stExtraCaps.bBspRingSupport;
        s32Ret = MI_VENC_CORE_CreateRingPool(VeDev, VeChn);
        if (s32Ret)
        {
            DBG_ERR(1428, "dev%u chn%u CreateRingPool err:0x%x\n", VeDev, VeChn, s32Ret);
            goto FREE_MEMORY;
        }
        s32Ret = MI_VENC_CORE_ConfigInstance(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, &pstChnRes->stChnAttr);
        if (s32Ret)
        {
            DBG_ERR(1435, "dev%u chn%u ConfigInstance err:0x%x\n", VeDev, VeChn, s32Ret);
            goto FREE_MEMORY;
        }
        if (MI_VENC_IS_UBR(pstChnRes->stChnAttr.stRcAttr.eRcMode))
        {
            MI_VENC_CORE_ExecUserRcFunc(VeDev, VeChn, pstChnRes);
        }
        pstChnRes->bAllocBuffer = FALSE;
        bAllocTruely            = TRUE;
    }

    pstChnRes->bStart = TRUE;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM;
    s32Ret = MI_VENC_CORE_SetDynamicAttr(VeDev, VeChn);
    if (s32Ret)
    {
        DBG_ERR(1461, "dev%u chn%u STREAM_ON err:0x%x\n", VeDev, VeChn, s32Ret);
        pstChnRes->bStart = FALSE;
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_STREAM;
        if (bAllocTruely)
        {
            goto FREE_MEMORY;
        }
        goto EXIT;
    }
    pstChnRes->bStreamOn = TRUE;
    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        MI_VENC_CORE_EnableChannel(VeDev, VeChn);
    }
    if (!pstChnRes->bBind)
    {
        pstChnRes->bBind     = TRUE;
        pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        MI_VENC_CORE_SetInputPortBufExtConf(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_SYS_BIND_TYPE_FRAME_BASE);
    }
    if (pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes)
    {
        pstChnRes->pstDevRes->u64SclRingChnBitmap |= 1ULL << pstChnRes->u8SclChnId;
    }
    pstChnRes->bStart              = TRUE;
    pstChnRes->bUseReceiveFrameCnt = !!pstRecvParam->s32RecvPicNum;
    pstChnRes->u32ReceiveFrameCnt  = pstRecvParam->s32RecvPicNum;
    CamOsTimerInit(&pstChnRes->monitor_timer);
    CamOsTimerAdd(&pstChnRes->monitor_timer, MI_VENC_MONITOR_TIMEOUT, pstChnRes->pstDevRes, MI_VENC_CORE_WorkerThreadTimeoutMonitor);
    MI_VENC_INFO(1500, "ms[%lld] ports enable dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
    goto EXIT;

FREE_MEMORY:
    MI_VENC_CORE_FreeChnMemory(VeDev, VeChn);
    MI_VENC_CORE_FreeRingPool(VeDev, VeChn);
    pstChnRes->bAllocBuffer = TRUE;
EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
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

static MI_S32 _MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32PendingCnt, MI_BOOL bIgnoreHeld)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t    *pstChnRes;
    MI_U32                    u32CheckTime = 0;
    MI_S32                    refCnt;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_S32                    i;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(1536, "dev%d invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1537, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1542, "dev%u chn%u is not created.\n", VeDev, VeChn);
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
        DBG_ERR(1554, "%s null ptr\n", "pstHalDevCb");
        MI_VENC_CORE_PmTrySleep(VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_STOP);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP_TO_STOP);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP);

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        mi_sys_ChnBufInfo_t stChnBufInfo;

        MI_VENC_CORE_DisableChannel(VeDev, VeChn);
        if (MI_VENC_CORE_IsH26xDevice(VeDev))
        {
            MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
            if (pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes)
            {
                pstChnRes->pstDevRes->u64SclRingChnBitmap &= ~(1ULL << pstChnRes->u8SclChnId);
            }
            if (pstHalDevCb->SetHskMode && !pstChnRes->pstDevRes->u64SclRingChnBitmap)
            {
                pstHalDevCb->SetHskMode(VeDev, 0);
            }
            MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        }

    RECHECK:
        do
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
            if (s32Ret)
            {
                DBG_ERR(1588, "dev%u chn%u get ChnBufInfo err:0x%x\n", VeDev, VeChn, s32Ret);
                MI_VENC_CORE_PmTrySleep(VeDev);
                return MI_ERR_VENC_NOTREADY;
            }
            refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
            if ((bIgnoreHeld || refCnt <= 0) && !stChnBufInfo.au16InputPortBufPendingCnt[0] && !CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
            {
                break;
            }
            if (!g_stModRes.bQuit)
            {
                if (pu32PendingCnt)
                {
                    *pu32PendingCnt = ((refCnt & 0xff) << 16) | (MI_U16)(stChnBufInfo.au16InputPortBufPendingCnt[0] << 8)
                                      | (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) & 0xff);
                }
                MI_VENC_CORE_PmTrySleep(VeDev);
                return MI_ERR_VENC_BUSY;
            }
            u32CheckTime += 100;
            CamOsMsSleep(100);
            if (u32CheckTime >= 2000)
            {
                DBG_WRN(1614, "Dev%u Chn%d stop failed, BufPendingCnt:%u StreamCnt:%u WorkingTask:%u\n", VeDev, VeChn,
                        stChnBufInfo.au16InputPortBufPendingCnt[0], CamOsAtomicRead(&pstChnRes->StreamRefCnt),
                        CamOsAtomicRead(&pstChnRes->stAtomTaskCnt));
                break;
            }
        } while (u32CheckTime < 1000);
    }

    MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI_AREA)
    {
        for (i = 0; i < MI_VENC_MAX_ROI_NUM; i++)
        {
            s32Ret = MI_VENC_CORE_SetRoiCfg(pstChnRes, i);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI_AREA;
    }
    if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
    {
        CamOsMutexUnlock(&pstChnRes->semLock);
        MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        if (u32CheckTime >= MI_VENC_STOP_TIMEOUT_MS)
        {
            MI_VENC_CORE_PmTrySleep(VeDev);
            return MI_ERR_VENC_NOTREADY;
        }
        goto RECHECK;
    }
    if (pstChnRes->pstDevRes && (pstChnRes->pstDevRes->bProcessTimeout == TRUE || pstChnRes->pstDevRes->bWaitSmallReset == TRUE))
    {
        MI_U32 u32WaitCnt = MI_VENC_MAX_WAIT_EVENT_CNT;

        CamOsMutexUnlock(&pstChnRes->semLock);
        MI_VENC_DEV_UNLOCK(pstChnRes->pstDevRes);
        do
        {
            u32WaitCnt--;
            CamOsMsSleep(10);
        } while (u32WaitCnt && (pstChnRes->pstDevRes->bProcessTimeout == TRUE || pstChnRes->pstDevRes->bWaitSmallReset == TRUE));
        MI_VENC_DEV_LOCK(pstChnRes->pstDevRes);
        CamOsMutexLock(&pstChnRes->semLock);
        if (!u32WaitCnt)
        {
            DBG_ERR(1664, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
        }
    }

    if (pstHalDevCb->StreamOff)
    {
        s32Ret = pstHalDevCb->StreamOff(pstChnRes->hInst);
    }
    if (s32Ret)
    {
        DBG_ERR(1676, "dev%u chn%u stream off err:0x%x\n", VeDev, VeChn, s32Ret);
    }
    else
    {
        pstChnRes->bStreamOn = FALSE;
        MI_VENC_INFO(1682, "ms[%lld] ports disabled dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
        pstChnRes->bStart              = FALSE;
        pstChnRes->bUseReceiveFrameCnt = FALSE;
        pstChnRes->u32ReceiveFrameCnt  = 0;
        pstChnRes->pstDevRes->u64VencIfcRingChnBitmap &= ~(1ULL << VeChn);
        CamOsTimerDeleteSync(&pstChnRes->monitor_timer);
        CamOsTimerDeinit(&pstChnRes->monitor_timer);
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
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

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32PendingCnt)
{
    return _MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, pu32PendingCnt, FALSE);
}

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    mi_sys_ChnBufInfo_t    stChnBufInfo;
    MI_U32                 u321stRingBufUnreadCount = 0;
    MI_U32                 u32CurRingBufUnreadCount = 0;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstStat)
    {
        DBG_ERR(1719, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStat");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(1724, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_QUERY_TO_QUERY);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_QUERY);

    CamOsMutexLock(&pstChnRes->semLock);
    if (!pstChnRes->hRingPoolHandle)
    {
        DBG_ERR(1736, "dev%u chn%u ring pool handle is NULL\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto EXIT;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
    if (s32Ret)
    {
        DBG_ERR(1744, "dev%u chn%u unable to get ChnBufInfo\n", VeDev, VeChn);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto EXIT;
    }
    if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                  &u321stRingBufUnreadCount);
    }
    if (pstChnRes->hRingPoolHandle)
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                  &u32CurRingBufUnreadCount);
    }
    pstStat->u32LeftStreamFrames = u321stRingBufUnreadCount + u32CurRingBufUnreadCount;
    pstStat->u32LeftPics         = stChnBufInfo.au16InputPortBufPendingCnt[0];
    if (u321stRingBufUnreadCount)
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                     &pstStat->u32CurPacks);
    }
    else if (u32CurRingBufUnreadCount)
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                     &pstStat->u32CurPacks);
    }
    else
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
    pstStat->u32LeftStreamMillisec = pstStat->u32LeftStreamFrames * pstChnRes->stCtx.u32SrcFrmRateDen * 1000 / pstChnRes->stCtx.u32SrcFrmRateNum;
    pstStat->u32FrmRateNum         = pstChnRes->stStat1s.u16Fps * 0x10001 + pstChnRes->stStat1s.u16FpsFrac * 0x10001 / 100;
    pstStat->u32FrmRateDen         = 0x10001;
    pstStat->u32BitRate            = pstChnRes->stStat1s.u32Kbps;
    pstChnRes->u32QueryCnt++;

EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_QUERY);
    return s32Ret;
}

static void _MI_VENC_IMPL_CheckValidQp(char *ps8MaxQpType, char *ps8MinQpType, uint32 *pu32MaxQpValue, uint32 *pu32MinQpValue)
{
    if (*pu32MaxQpValue < MI_VENC_MIN_QP || *pu32MaxQpValue > MI_VENC_MAX_QP)
    {
        DBG_WRN(1817, "%s:%u outof boundray, modified to %u\n", ps8MaxQpType, *pu32MaxQpValue, MI_VENC_MAX_QP);
        *pu32MaxQpValue = MI_VENC_MAX_QP;
    }
    if (*pu32MinQpValue < MI_VENC_MIN_QP || *pu32MinQpValue > MI_VENC_MAX_QP)
    {
        DBG_WRN(1822, "%s:%u boundray, modified to %u\n", ps8MinQpType, *pu32MinQpValue, MI_VENC_MIN_QP);
        *pu32MinQpValue = MI_VENC_MIN_QP;
    }
}

MI_S32 _MI_VENC_IMPL_SetParamRcAdvance(MI_VENC_CORE_ChnRes_t *pstChnRes, void *pstParams)
{
    MI_VENC_RcParam_t *pstRcParam     = pstParams;
    MI_S32             s32Ret         = MI_SUCCESS;
    ST_HalRcParam     *pstHalRcParam  = &pstChnRes->stVencRcParam;
    ST_JpeRcParams    *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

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
                DBG_ERR(1847, "Cbr err advance param, maxQp %u minQp %u maxIQp %u minIQp %u, maxIPProp %u maxISize %u minISize %u\n",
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
                DBG_ERR(1875, "Vbr err advance param, maxIQP %u, MinIQP %u, changPos %u, u32MaxIPProp %u, maxISize %u, MaxPSize %u\n",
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
                DBG_ERR(1906,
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
                DBG_ERR(1936, "[%s_%d] Avbr err advance param, maxIQP %u, MinIQP %u, u32MaxIPProp %u, maxISize %u, MaxPSize %u\n", __FUNCTION__,
                        1936, pstParamCvbr->u32MaxIQp, pstParamCvbr->u32MinIQp, pstParamCvbr->u32MaxIPProp, pstParamCvbr->u32MaxISize,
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
                DBG_WRN(1959, "maxqp %u is invalid, set %d instead\n", pstParamMjpegCbr->u32MaxQfactor, MI_VENC_MAX_QFACTOR);
                pstJpeRcParams->u8MaxQFactor = MI_VENC_MAX_QFACTOR;
            }
            pstJpeRcParams->u8MinQFactor = pstParamMjpegCbr->u32MinQfactor;
            if (pstParamMjpegCbr->u32MinQfactor < MI_VENC_MIN_QFACTOR || pstParamMjpegCbr->u32MinQfactor > MI_VENC_MAX_QFACTOR
                || pstJpeRcParams->u8MinQFactor > pstJpeRcParams->u8MaxQFactor)
            {
                DBG_WRN(1966, "minqp %d is invalid, set %d instead\n", pstParamMjpegCbr->u32MinQfactor, MI_VENC_MIN_QFACTOR);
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
                DBG_WRN(1979, "maxqp %u is invalid, set %d instead\n", pstParamMjpegVbr->u32MaxQfactor, MI_VENC_MAX_QFACTOR);
                pstJpeRcParams->u8MaxQFactor = MI_VENC_MAX_QFACTOR;
            }
            pstJpeRcParams->u8MinQFactor = pstParamMjpegVbr->u32MinQfactor;
            if (pstParamMjpegVbr->u32MinQfactor < MI_VENC_MIN_QFACTOR || pstParamMjpegVbr->u32MinQfactor > MI_VENC_MAX_QFACTOR
                || pstParamMjpegVbr->u32MinQfactor > pstJpeRcParams->u8MaxQFactor)
            {
                DBG_WRN(1986, "minqp %d is invalid, set %d instead\n", pstParamMjpegVbr->u32MinQfactor, MI_VENC_MIN_QFACTOR);
                pstJpeRcParams->u8MinQFactor = MI_VENC_MIN_QFACTOR;
            }
            pstJpeRcParams->s32ChangPos = pstParamMjpegVbr->s32ChangePos;
            if (pstParamMjpegVbr->s32ChangePos < 1 || pstParamMjpegVbr->s32ChangePos > 99)
            {
                DBG_WRN(1992, "chang pos %d is invalid, set 80 instead\n", pstJpeRcParams->s32ChangPos);
                pstJpeRcParams->s32ChangPos = 80;
            }
            break;
        }
        default:
            DBG_ERR(1999, "unknow rcMode 0x%x\n", pstChnRes->stChnAttr.stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_PARAM;
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstParams)
    {
        DBG_ERR(2016, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstParams");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || (eType != E_MI_VENC_BASE_POOL_DATA && !pstChnRes->bCreate))
    {
        DBG_WRN(2022, "dev%u chn%u eType0x%X is not created.\n", VeDev, VeChn, eType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (MI_VENC_IS_WRONG_TYPE(eType, pstChnRes->stChnAttr.stVeAttr.eType))
    {
        DBG_ERR(2037, "dev%u chn%u eType0x%x wrong type:%u\n", VeDev, VeChn, eType, pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsMutexLock(&pstChnRes->semLock);
    switch (eType)
    {
        case E_MI_VENC_BASE_MAX_STREAM_CNT:
        {
            MI_U32 *pu32MaxStrmCnt = pstParams;

            if (!*pu32MaxStrmCnt)
            {
                DBG_ERR(2049, "Max stream cnt need > 0\n");
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (pstChnRes->htmpRingPoolHandle && pstChnRes->u32GetStreamCnt && !pstChnRes->b2PoolSwitchto2nd)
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
                MI_COMMON_ReleasePollFd(&pstChnRes->pstPollFile);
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
                DBG_WRN(2087, "Set RC priority under Fixed QP!\n");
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
                    DBG_ERR(2117, "dev%u chn%u kmalloc fail\n", VeDev, VeChn);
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
                DBG_ERR(2135, "dev%u chn%u not start\n", VeDev, VeChn);
                break;
            }
            pstChnRes->bRequestIdr        = TRUE;
            pstChnRes->bRequestIdrInstant = *pbInstant;
            if (pstChnRes->bRequestIdrInstant)
            {
                MI_VENC_CORE_ReleaseRingPoolRecords(VeDev, VeChn);
            }
            break;
        }
        case E_MI_VENC_REFERENCE_TYPE:
        {
            MI_VENC_ParamRef_t *pstRefParam = pstParams;

            pstChnRes->stRefParam = *pstRefParam;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_REF_PARAM | MI_VENC_PARAM_STREAM;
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
            pstChnRes->stFrameLost = *pstFrmLostParam;
            CamOsMemset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
            pstChnRes->stFLCtx.u32IFrmThr = -1;
            pstChnRes->stFLCtx.u32PFrmThr = -1;
            u32MaxBytes                   = 0xffffffff / (g_stMiVencModParam.frm_lost_win * 2);
            for (i = 0; i < g_stMiVencModParam.frm_lost_win; i++)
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
                DBG_ERR(2193, "scdn en %d wxh %dx%d err, ctx wxh %dx%d\n", pstChnRes->bOutPortEn, pstOutPortParam->u32Width,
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
                DBG_ERR(2207, "enable yuv port fail type %d wxh %dx%d, next chn 0x%px\n", pstChnRes->stChnAttr.stVeAttr.eType,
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
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPosFactor = u8IntraRefreshPosFactor;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshMb        = u8IntraRefreshMb;
                if (!pstChnRes->stUserDynamicParam.bSetRes)
                {
                    pstChnRes->u32SetParam |= MI_VENC_PARAM_INTRA_REFRESH;
                }
            }
            break;
        }
        case E_MI_VENC_ROI_AREA:
        {
            MI_VENC_RoiCfg_t *pstRoiCfg = pstParams;

            s32Ret = _MI_VENC_IMPL_SetRoiCfgParam(VeDev, VeChn, pstChnRes, pstRoiCfg);
            break;
        }
        case E_MI_VENC_ROI_QPMAP:
        {
            MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr = pstParams;

            if (pstChnRes->stAdvCustRcAttr.bEnableQPMap != pstAdvCustRcAttr->bEnableQPMap
                || pstChnRes->stAdvCustRcAttr.bEnableModeMap != pstAdvCustRcAttr->bEnableModeMap)
            {
                if (pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag)
                {
                    DBG_ERR(2285, "roi enable, cannot set qpmap\n");
                    s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                    break;
                }
                pstChnRes->stAdvCustRcAttr = *pstAdvCustRcAttr;
                pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI_QPMAP;
            }
            break;
        }
        case E_MI_VENC_ROI_BG_FPS:
        {
            MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = pstParams;

            if (!pstRoiBgFrmRate->s32DstFrmRate || !pstRoiBgFrmRate->s32SrcFrmRate
                || pstRoiBgFrmRate->s32SrcFrmRate < pstRoiBgFrmRate->s32DstFrmRate)
            {
                DBG_ERR(2300, "Frame rate Invalid Src:%d Dest:%d\n", pstRoiBgFrmRate->s32SrcFrmRate, pstRoiBgFrmRate->s32DstFrmRate);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            if (!pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag || pstChnRes->stAdvCustRcAttr.bEnableQPMap
                || pstChnRes->stAdvCustRcAttr.bEnableModeMap)
            {
                DBG_ERR(2306, "custmap is on, off it before set bgfps, or roi not enable\n");
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstChnRes->stRoiBgFrmRate.s32SrcFrmRate = pstRoiBgFrmRate->s32SrcFrmRate;
            pstChnRes->stRoiBgFrmRate.s32DstFrmRate = pstRoiBgFrmRate->s32DstFrmRate;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI_BG_FPS;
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
        case E_MI_VENC_JPEG_RC:
        {
            MI_VENC_ParamJpeg_t *pstJpegParam   = pstParams;
            ST_JpeRcParams      *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

            if (pstJpeRcParams->eRCMod == JPE_RCMOD_CQP)
            {
                if (pstJpegParam->u32Qfactor > MI_VENC_MAX_QFACTOR)
                {
                    DBG_ERR(2343, "Qf need [%d,%d], set qfactor 75 as default\n", MI_VENC_MIN_QFACTOR, MI_VENC_MAX_QFACTOR);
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
                DBG_ERR(2360, "ChromaQpIndexOffset:%d out of[-12, 12]\n", pstH264Trans->s32ChromaQpIndexOffset);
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
                DBG_ERR(2377, "CbQpOffset:%d CrQpOffset:%d Range [-12, 12]\n", pstH265Trans->s32ChromaQpIndexOffset,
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
            MI_VENC_ParamH264Dblk_t *pstDblkParam       = pstParams;
            int32                    s32AlphaOffsetDiv2 = pstDblkParam->slice_alpha_c0_offset_div2;
            int32                    s32BetaOffsetDiv2  = pstDblkParam->slice_beta_offset_div2;

            if (s32AlphaOffsetDiv2 < -6 || s32AlphaOffsetDiv2 > 6)
            {
                s32AlphaOffsetDiv2 = HalVcodecMathIntClip3(-6, 6, s32AlphaOffsetDiv2);
                DBG_WRN(2399, "alpha offset:%d,out of[-6,6],set %d\n", pstDblkParam->slice_alpha_c0_offset_div2, s32AlphaOffsetDiv2);
            }
            if (s32BetaOffsetDiv2 < -6 || s32BetaOffsetDiv2 > 6)
            {
                s32BetaOffsetDiv2 = HalVcodecMathIntClip3(-6, 6, s32BetaOffsetDiv2);
                DBG_WRN(2404, "beta offset: %d,out of[-6,6],set %d\n", pstDblkParam->slice_beta_offset_div2, s32BetaOffsetDiv2);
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
            break;
        }
        case E_MI_VENC_265_DBLK:
        {
            MI_VENC_ParamH265Dblk_t *pstDblkParam       = pstParams;
            int32                    s32AlphaOffsetDiv2 = pstDblkParam->slice_tc_offset_div2;
            int32                    s32BetaOffsetDiv2  = pstDblkParam->slice_beta_offset_div2;

            if (s32AlphaOffsetDiv2 < -6 || s32AlphaOffsetDiv2 > 6)
            {
                s32AlphaOffsetDiv2 = HalVcodecMathIntClip3(-6, 6, s32AlphaOffsetDiv2);
                DBG_WRN(2430, "tc offset: %d, out of[-6,6],set to %d\n", pstDblkParam->slice_tc_offset_div2, s32AlphaOffsetDiv2);
            }
            if (s32BetaOffsetDiv2 < -6 || s32BetaOffsetDiv2 > 6)
            {
                s32BetaOffsetDiv2 = HalVcodecMathIntClip3(-6, 6, s32BetaOffsetDiv2);
                DBG_WRN(2435, "beta offset: %d, out of[-6,6],set to %d\n", pstDblkParam->slice_beta_offset_div2, s32BetaOffsetDiv2);
            }
            if (pstDblkParam->disable_deblocking_filter_idc > 2)
            {
                DBG_ERR(2440, "deblocking idc param invalid %d\n", pstDblkParam->disable_deblocking_filter_idc);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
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
            pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode =
                pstSliceSplit->u32SliceRowCount && pstSliceSplit->bSplitEnable ? E_MI_MULTI_SLICE : E_MI_ONE_SLICE;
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
            pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode =
                pstSliceSplit->u32SliceRowCount && pstSliceSplit->bSplitEnable ? E_MI_MULTI_SLICE : E_MI_ONE_SLICE;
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
                DBG_ERR(2604, "Please set debreath enable before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx for dev%u chn%u. set en %u\n", VeDev,
                        VeChn, stVencDeflicker.bEnable);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            if (stVencDeflicker.u8Strength0 > 7 || stVencDeflicker.u8Strength1 > 15)
            {
                DBG_ERR(2611, "chn%d deflicker param invalid. En:%dstrength=%d,%d\n", VeChn, stVencDeflicker.bEnable, stVencDeflicker.u8Strength0,
                        stVencDeflicker.u8Strength1);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
            }
            pstChnRes->stVencDeflicker = stVencDeflicker;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_DEFLICKER;
            break;
        }
        default:
            s32Ret = MI_ERR_VENC_UNDEFINED;
            break;
    }
    if (s32Ret)
    {
        DBG_ERR(2625, "dev%u chn%u set param(0x%x) err:0x%x.\n", VeDev, VeChn, eType, s32Ret);
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetParamRcAdvance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcMode_e eRcMode, MI_VENC_RcParam_t *pstRcParam)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes      = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    ST_HalRcParam         *pstHalRcParam  = &pstChnRes->stVencRcParam;
    ST_JpeRcParams        *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

    if (!pstChnRes)
    {
        DBG_ERR(2639, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstHalRcParam)
    {
        DBG_ERR(2640, "%s null ptr\n", "pstHalRcParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstJpeRcParams)
    {
        DBG_ERR(2641, "%s null ptr\n", "pstJpeRcParams");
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
            DBG_ERR(2727, "unknown rc mode %d\n", eRcMode);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate, MI_S32 s32Fd)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pPrivate)
    {
        DBG_ERR(2739, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pPrivate");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2744, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    s32Ret = MI_COMMON_GetPoll(&pstChnRes->pstPollFile, MI_VENC_CORE_PollFdState, MI_VENC_CORE_ReleaseFd, pstChnRes, s32Fd);
    if (!s32Ret)
    {
        *pPrivate = pstChnRes->pstPollFile;
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstParams)
    {
        DBG_ERR(2763, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstParams");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2769, "dev%u chn%u eType0x%x is not created.\n", VeDev, VeChn, eType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (MI_VENC_IS_WRONG_TYPE(eType, pstChnRes->stChnAttr.stVeAttr.eType))
    {
        DBG_ERR(2783, "dev%u chn%u eType0x%x wrong type:%u\n", VeDev, VeChn, eType, pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    CamOsMutexLock(&pstChnRes->semLock);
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
            MI_HANDLE *pHandle = pstParams;

            if (pstChnRes->b2PoolExistandSwitchedto2nd)
            {
                *pHandle = (MI_HANDLE)(unsigned long)pstChnRes->htmpRingPoolHandle;
            }
            else
            {
                *pHandle = (MI_HANDLE)(unsigned long)pstChnRes->hRingPoolHandle;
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
                DBG_ERR(2852, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_UNDEFINED;
            }
            break;
        }
        case E_MI_VENC_BASE_CHN_ATTR:
        {
            MI_VENC_ChnAttr_t *pstAttr = pstParams;

            memcpy(pstAttr, &pstChnRes->stChnAttr, sizeof(MI_VENC_ChnAttr_t));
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

            if (u32Index >= MI_VENC_MAX_ROI_NUM)
            {
                DBG_ERR(2909, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, u32Index);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                break;
            }
            pstRoiCfg->bEnable          = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].bEnable;
            pstRoiCfg->s32Qp            = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].s32Qp;
            pstRoiCfg->bAbsQp           = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].bAbsQp;
            pstRoiCfg->stRect.u32Height = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].stRect.u32Height;
            pstRoiCfg->stRect.u32Width  = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].stRect.u32Width;
            pstRoiCfg->stRect.u32Left   = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].stRect.u32Left;
            pstRoiCfg->stRect.u32Top    = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32Index].stRect.u32Top;
            break;
        }
        case E_MI_VENC_ROI_BG_FPS:
        {
            MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = pstParams;

            pstRoiBgFrmRate->s32SrcFrmRate = pstChnRes->stRoiBgFrmRate.s32SrcFrmRate;
            pstRoiBgFrmRate->s32DstFrmRate = pstChnRes->stRoiBgFrmRate.s32DstFrmRate;
            break;
        }
        case E_MI_VENC_JPEG_RC:
        {
            ST_JpeRcParams      *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;
            MI_VENC_ParamJpeg_t *pstJpegParam   = pstParams;

            pstJpegParam->u32McuPerEcs = 0;
            if (pstJpeRcParams->eRCMod == JPE_RCMOD_CQP)
            {
                pstJpegParam->u32Qfactor = pstJpeRcParams->u8QFactor;
            }
            else if (pstJpeRcParams->eRCMod == JPE_RCMOD_CBR || pstJpeRcParams->eRCMod == JPE_RCMOD_VBR)
            {
                pstJpegParam->u32Qfactor = pstJpeRcParams->u8QFactor ? pstJpeRcParams->u8QFactor : 70;
            }
            else
            {
                DBG_ERR(2951, "dev%u chn%u mhal eRcMode%d err\n", VeDev, VeChn, pstJpeRcParams->eRCMod);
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
        default:
            s32Ret = MI_ERR_VENC_UNDEFINED;
            break;
    }
    if (s32Ret)
    {
        DBG_ERR(3064, "dev%u chn%u get param(0x%x) err:0x%x.\n", VeDev, VeChn, eType, s32Ret);
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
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

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstAttr)
    {
        DBG_ERR(3084, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstAttr");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3092, "dev%u chn%u eType:%u is not created.\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsMutexLock(&pstChnRes->semLock);
    s32Ret = MI_VENC_CORE_CheckChnAttr(VeDev, VeChn, pstAttr);
    if (s32Ret)
    {
        goto EXIT;
    }
    s32Ret = MI_VENC_CORE_ValidateResolution(VeDev, VeChn, pstAttr);
    if (s32Ret)
    {
        DBG_ERR(3101, "dev%u chn%u invalid video resolution\n", VeDev, VeChn);
        goto EXIT;
    }
    u32OriWidth  = *pstChnRes->stCtx.pu32W;
    u32OriHeight = *pstChnRes->stCtx.pu32H;
    stTmpAttr    = pstAttr->stVeAttr;
    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        && stTmpAttr.stAttrH264e.u32Profile != pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_PROFILE;
        stTmpAttr.stAttrH264e.u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
    }
    if (CamOsMemcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
    {
        switch (pstAttr->stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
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
                goto EXIT;
        }
        if (CamOsMemcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
        {
            DBG_ERR(3157, "dev%u chn%u stVeAttr allows only PicWidth/PicHeight/Profile change\n", VeDev, VeChn);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto EXIT;
        }
        u8SetVeAttr = 1;
    }

    stRcAttr = pstAttr->stRcAttr;
    if (CamOsMemcmp(&stRcAttr, &pstChnRes->stChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t)))
    {
        s32Ret = _MI_VENC_IMPL_SetRcAttr(VeChn, stRcAttr, pstChnRes);
        if (s32Ret)
        {
            DBG_ERR(3171, "dev%u chn%u unable to set rc attr\n", VeDev, VeChn);
            goto EXIT;
        }
        _MI_VENC_InitSwGop(pstChnRes);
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
                DBG_ERR(3189, "dev%u chn %u unsupport ubr modtype %d\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
                goto EXIT;
            }
            if (CamOsMemcmp(&stUserAttr, &pstChnRes->stUserChnAttr, sizeof(stUserAttr)))
            {
                pstChnRes->stUserChnAttr = stUserAttr;
                MI_VENC_UBR_FLAG_SAVE(pstChnRes->u32UbrFlag);
                pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CURRENT;
                pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CHANGED;
            }
        }
        else
        {
            MI_VENC_UBR_FLAG_SAVE(pstChnRes->u32UbrFlag);
            pstChnRes->u32UbrFlag &= ~MI_VENC_UBR_FLAG_CURRENT;
            pstChnRes->u32UbrFlag |= MI_VENC_UBR_FLAG_CHANGED;
        }
    }
    if (MI_VENC_IS_UBR(pstChnRes->stChnAttr.stRcAttr.eRcMode))
    {
        MI_VENC_CORE_ExecUserRcFunc(VeDev, VeChn, pstChnRes);
    }

    s32Ret = MI_VENC_CORE_VerifyFps(pstAttr, &u32UserFrcNum, &u32UserFrcDen);
    if (s32Ret)
    {
        DBG_ERR(3214, "dev%u chn%u VerifyFps failed\n", VeDev, VeChn);
        goto EXIT;
    }
    if (MI_VENC_CORE_IsH26xDevice(VeDev) && (pstChnRes->u32SetParam & MI_VENC_PARAM_RC_ATTR)
        && pstChnRes->u32LastFrcNum * u32UserFrcDen != u32UserFrcNum * pstChnRes->u32LastFrcDen)
    {
        s32Ret = MI_VENC_CORE_ConfigFrcPort(VeDev, VeChn, u32UserFrcNum, u32UserFrcDen);
        if (s32Ret)
        {
            DBG_ERR(3225, "dev%u chn%u ConfigFrcPort failed\n", VeDev, VeChn);
            goto EXIT;
        }
        MI_VENC_INFO(3228, "ms[%lld] dev%u chn%u frame rate: (%u,%u)->(%u,%u)\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, pstChnRes->u32LastFrcNum,
                     pstChnRes->u32LastFrcDen, u32UserFrcNum, u32UserFrcDen);
        pstChnRes->u32LastFrcNum = u32UserFrcNum;
        pstChnRes->u32LastFrcDen = u32UserFrcDen;
    }

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    if (u8SetVeAttr)
    {
        pstChnRes->stUserDynamicParam.bSetRes    = TRUE;
        *pstChnRes->stCtx.pu32W                  = u32OriWidth;
        *pstChnRes->stCtx.pu32H                  = u32OriHeight;
        pstChnRes->stCtx.u32EncW                 = *pstChnRes->stCtx.pu32W;
        pstChnRes->stCtx.u32EncH                 = *pstChnRes->stCtx.pu32H;
        pstChnRes->stUserDynamicParam.u32SourceW = u32NewWidth;
        pstChnRes->stUserDynamicParam.u32SourceH = u32NewHeight;
        MI_VENC_CORE_ClearUserAttrIfResChange(VeDev, VeChn);
        pstChnRes->u32SetParam &= ~(MI_VENC_PARAM_CROP | MI_VENC_PARAM_ROI_AREA | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_SPLIT);
    }
    pstChnRes->u32UpdateAttrCnt++;

EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstStream)
    {
        DBG_ERR(3278, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStream");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3286, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_GET_STREAM);

    CamOsMutexLock(&pstChnRes->semLock);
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
            DBG_ERR(3314, "dev%u chn%u unknown module type %d\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_CONFIG;
            goto EXIT;
    }
    CamOsAtomicIncReturn(&pstChnRes->StreamRefCnt);
    pstChnRes->u32GetStreamCnt++;

EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_GET_STREAM);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32                 refCnt;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !pstStream)
    {
        DBG_ERR(3343, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStream");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3350, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    CamOsMutexLock(&pstChnRes->semLock);
    refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (!refCnt)
    {
        DBG_WRN(3364, "dev%u chn%u pstRingPoolInfo->refCnt:%d\n", VeDev, VeChn, refCnt);
        s32Ret = MI_ERR_VENC_NOBUF;
        goto EXIT;
    }
    CamOsAtomicDecReturn(&pstChnRes->StreamRefCnt);
    g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum(
        pstChnRes->b2PoolExistandSwitchedto2nd ? pstChnRes->htmpRingPoolHandle : pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
        &pstChnRes->u32RingBufTotalCount);
    if (!pstChnRes->u32RingBufTotalCount && pstChnRes->htmpRingPoolHandle && pstChnRes->b2PoolExistandSwitchedto2nd && !pstChnRes->ref_cnt)
    {
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret                                 = MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->htmpRingPoolHandle);
        pstChnRes->b2PoolExistandSwitchedto2nd = FALSE;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }
    pstChnRes->u32RlsStreamCnt++;

EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_RELEASE_STREAM);
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_SetRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32                          s32Ret;
    MI_VENC_RoiCfg_t               *pstMiRoi      = pstVencRoiCfg;
    MI_PHY                          phyAddr       = 0;
    char                            szBufName[32] = {0};
    MI_U32                          u32PicWidth;
    MI_U32                          u32PicHeight;
    void                           *pVirAddr;
    MI_VENC_CORE_CustomerMapInfo_t  stCustomerMapInfo;
    MI_VENC_IMPL_Dev_e              eDevType;
    MI_VENC_CORE_DevRes_t          *pstDevRes;

    if (pstMiRoi->u32Index >= MI_VENC_MAX_ROI_NUM)
    {
        DBG_ERR(3423, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, pstMiRoi->u32Index);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(3431, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        return MI_ERR_VENC_NOTREADY;
    }

    if (pstMiRoi->bEnable)
    {
        if (pstChnRes->stAdvCustRcAttr.bEnableQPMap || pstChnRes->stAdvCustRcAttr.bEnableModeMap)
        {
            DBG_ERR(3443, "dev%u chn%u type[%d] already set custom map, not support roi\n", VeDev, VeChn, pstChnRes->eDevType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        u32PicWidth  = pstChnRes->stCtx.u32EncW;
        u32PicHeight = pstChnRes->stCtx.u32EncH;
        if (pstMiRoi->stRect.u32Left > u32PicWidth || pstMiRoi->stRect.u32Top > u32PicHeight
            || pstMiRoi->stRect.u32Width > u32PicWidth - pstMiRoi->stRect.u32Left
            || pstMiRoi->stRect.u32Height > u32PicHeight - pstMiRoi->stRect.u32Top || !pstMiRoi->stRect.u32Width || !pstMiRoi->stRect.u32Height)
        {
            DBG_ERR(3452, "dev%u chn%u ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", VeDev, VeChn,
                    pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height, u32PicWidth,
                    u32PicHeight);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            if ((pstMiRoi->stRect.u32Left | pstMiRoi->stRect.u32Top | pstMiRoi->stRect.u32Width | pstMiRoi->stRect.u32Height) & 0xf)
            {
                DBG_ERR(3464, "dev%u chn%u all members in H.264 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 16-aligned\n", VeDev, VeChn,
                        pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            if ((pstMiRoi->stRect.u32Left | pstMiRoi->stRect.u32Top | pstMiRoi->stRect.u32Width | pstMiRoi->stRect.u32Height) & 0x1f)
            {
                DBG_ERR(3476, "dev%u chn%u all members in H.265 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 32-aligned\n", VeDev, VeChn,
                        pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else
        {
            DBG_ERR(3485, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
        }

        eDevType = pstChnRes->eDevType;
        if (!pstMiRoi->bAbsQp)
        {
            if (pstMiRoi->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax || pstMiRoi->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
            {
                DBG_ERR(3493, "the relative qp must be in the range of [%d, %d]\n", pstDevRes->astSWSpec[eDevType].s32RelativeQpMin,
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else if (pstMiRoi->s32Qp > MI_VENC_MAX_QP || pstMiRoi->s32Qp < MI_VENC_MIN_QP)
        {
            DBG_ERR(3501, "the abs qp must be in the range of [%d, %d]\n", MI_VENC_MIN_QP, MI_VENC_MAX_QP);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag
            && pstChnRes->stUserDynamicParam.stUserRoi.u8AbsRoi != pstMiRoi->bAbsQp)
        {
            DBG_ERR(3507, "cur mb absqp error %d %d %d\n", pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag,
                    pstChnRes->stUserDynamicParam.stUserRoi.u8AbsRoi, pstMiRoi->bAbsQp);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }

    if (!pstChnRes->stCustMap[0].phyAddr)
    {
        CamOsMemset(&stCustomerMapInfo, 0, sizeof(stCustomerMapInfo));
        stCustomerMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32MaxW;
        stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32MaxH;
        MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustomerMapInfo);
        if (!stCustomerMapInfo.u32CustmapSize)
        {
            DBG_ERR(3537, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, 0);
        s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                                                      stCustomerMapInfo.u32CustmapSize, &phyAddr, FALSE);
        if (s32Ret)
        {
            DBG_ERR(3554, "dev%u chn%u AllocChnHeap err:0x%x\n", VeDev, VeChn, s32Ret);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        pVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(phyAddr, stCustomerMapInfo.u32CustmapSize, FALSE);
        if (!pVirAddr)
        {
            g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, VeChn, phyAddr);
            return MI_ERR_VENC_NOMEM;
        }
        pstChnRes->stCustMap[0].phyAddr  = phyAddr;
        pstChnRes->stCustMap[0].pVirAddr = pVirAddr;
        pstChnRes->stCustMap[0].eState   = E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET;
        CamOsMemset(pstChnRes->stCustMap[0].pVirAddr, MI_VENC_CUSTMAP_DEFAULT_QP, stCustomerMapInfo.u32CustmapSize);
        pstChnRes->u32SetParam |= MI_VENC_PARAM_CUST_MAP;
    }
    if (pstMiRoi->bEnable)
    {
        pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag |= 1 << pstMiRoi->u32Index;
    }
    else
    {
        pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag &= ~(1 << pstMiRoi->u32Index);
    }
    pstChnRes->stUserDynamicParam.stUserRoi.u8AbsRoi                      = pstMiRoi->bAbsQp;
    pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[pstMiRoi->u32Index] = *pstMiRoi;
    pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberTobeSetFlag |= 1 << pstMiRoi->u32Index;
    if (!pstChnRes->stUserDynamicParam.bSetRes)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI_AREA;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_VENC_Rect_t         stRect;
    MI_VENC_CORE_DevRes_t *pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_IMPL_Dev_e     eDevType;
    MI_BOOL                bEnable = pstCropCfg->bEnable;

    if (!pstDevRes)
    {
        DBG_ERR(3577, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        return MI_ERR_VENC_NOTREADY;
    }
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        DBG_ERR(3584, "dev%u don't support crop in such bind type:%u\n", VeDev, pstChnRes->eBindType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->pstPrevChnRes || pstChnRes->pstNextChnRes || pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(3592, "dev%u chn%u don't support crop when bind next chn or ifc modeprechn:0x%px, nextchn:0x%px, compressmode:%u\n", VeDev, VeChn,
                pstChnRes->pstPrevChnRes, pstChnRes->pstNextChnRes, pstChnRes->eInputCompressMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (bEnable)
    {
        eDevType = pstChnRes->eDevType;
        stRect   = pstCropCfg->stRect;
        if (!pstDevRes->stAlign.u32AlignCropX || !pstDevRes->stAlign.u32AlignCropY)
        {
            DBG_ERR(3605, "The crop of this dev%u chn%u is not set\n", VeDev, VeChn);
            return MI_ERR_VENC_NOT_SUPPORT;
        }
        if (stRect.u32Width & (pstDevRes->stAlign.u32AlignW - 1))
        {
            DBG_ERR(3612, "dev%u chn%u u32Width:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Width, pstDevRes->stAlign.u32AlignW);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Height & (pstDevRes->stAlign.u32AlignH - 1))
        {
            DBG_ERR(3620, "dev%u chn%u u32Height:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Height, pstDevRes->stAlign.u32AlignH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Left & (pstDevRes->stAlign.u32AlignCropX - 1))
        {
            DBG_ERR(3628, "dev%u chn%u u32Left:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Left, pstDevRes->stAlign.u32AlignCropX);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Top & (pstDevRes->stAlign.u32AlignCropY - 1))
        {
            DBG_ERR(3636, "dev%u chn%u u32Top:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Top, pstDevRes->stAlign.u32AlignCropY);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Width < pstDevRes->astSpec[eDevType].u32MinWidth
            || stRect.u32Width > pstChnRes->stUserDynamicParam.u32SourceW
            || stRect.u32Left > pstChnRes->stUserDynamicParam.u32SourceW - stRect.u32Width)
        {
            DBG_ERR(3645, "dev%u chn%u set crop param illegal.u32Width:%d u32Left:%d u32MinWidth:%d PicWidth:%d\n", VeDev, VeChn, stRect.u32Width,
                    stRect.u32Left, pstDevRes->astSpec[eDevType].u32MinWidth, pstChnRes->stUserDynamicParam.u32SourceW);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Height < pstDevRes->astSpec[eDevType].u32MinHeight
            || stRect.u32Height > pstChnRes->stUserDynamicParam.u32SourceH
            || stRect.u32Top > pstChnRes->stUserDynamicParam.u32SourceH - stRect.u32Height)
        {
            DBG_ERR(3654, "dev%u chn%u set crop param illegal.u32Height:%d u32Top:%d u32MinHeight:%d PicHeight:%d\n", VeDev, VeChn,
                    stRect.u32Height, stRect.u32Top, pstDevRes->astSpec[eDevType].u32MinHeight, pstChnRes->stUserDynamicParam.u32SourceH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE
            && stRect.u32Top + MI_VENC_ALIGN32_UP(stRect.u32Height) > MI_VENC_ALIGN32_UP(pstChnRes->stUserDynamicParam.u32SourceH))
        {
            DBG_ERR(3664, "Crop Y:%u + H:%u(32 align:%u) over than pic_height:%d(32 align:%d)\n", stRect.u32Top, stRect.u32Height,
                    MI_VENC_ALIGN32_UP(stRect.u32Height), pstChnRes->stUserDynamicParam.u32SourceH,
                    MI_VENC_ALIGN32_UP(pstChnRes->stUserDynamicParam.u32SourceH));
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else
    {
        CamOsMemset(&stRect, 0, sizeof(stRect));
    }

    if (stRect.u32Width != pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width
        || stRect.u32Height != pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height)
    {
        MI_VENC_CORE_ClearUserAttrIfResChange(VeDev, VeChn);
    }
    pstChnRes->stUserDynamicParam.stUserCrop.bEnable = bEnable;
    pstChnRes->stUserDynamicParam.stUserCrop.stRect  = stRect;
    if (!pstChnRes->stUserDynamicParam.bSetRes)
    {
        if (bEnable)
        {
            pstChnRes->stCtx.u32EncW = stRect.u32Width;
            pstChnRes->stCtx.u32EncH = stRect.u32Height;
        }
        else
        {
            pstChnRes->stCtx.u32EncW = *pstChnRes->stCtx.pu32W;
            pstChnRes->stCtx.u32EncH = *pstChnRes->stCtx.pu32H;
        }
        pstChnRes->u32SetParam |=
            MI_VENC_PARAM_CROP | MI_VENC_PARAM_ROI_AREA | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_SPLIT | MI_VENC_PARAM_STREAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes,
                                             MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_FrameCfg_t    stFrameCfg;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(3729, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX
        || ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
             || (g_stMiVencModParam.use_ring_ref && MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId)))
            && pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE))
    {
        DBG_ERR(3735, "dev%u super frame not support bind :%u Refring:%d  mode:%u\n", VeDev, pstChnRes->eBindType, g_stMiVencModParam.use_ring_ref,
                pstSuperFrmParam->eSuperFrmMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstSuperFrmParam->eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE && !pstSuperFrmParam->u32SuperIFrmBitsThr
        && !pstSuperFrmParam->u32SuperPFrmBitsThr)
    {
        DBG_ERR(3743, "dev%u illegal Thr: %u %u\n", VeDev, pstSuperFrmParam->u32SuperIFrmBitsThr, pstSuperFrmParam->u32SuperPFrmBitsThr);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->u8MaxTaskCnt > 1
        && pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        DBG_WRN(3751, "dev%u chn %u jpeg q2 not support reencode\n", VeDev, VeChn);
    }
    else
    {
        pstChnRes->stSuperFrame = *pstSuperFrmParam;
    }

    CamOsMemset(&stFrameCfg, 0, sizeof(stFrameCfg));
    if (MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        stFrameCfg.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
        stFrameCfg.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
    }
    if (pstHalDevCb->SetFrameConfig)
    {
        s32Ret = pstHalDevCb->SetFrameConfig(pstChnRes->hInst, &stFrameCfg);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr)
{
    MI_S32 i;

    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE)
        {
            *pPhyAddr                      = pstChnRes->stCustMap[i].phyAddr;
            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE;
            return MI_SUCCESS;
        }
    }
    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (pstChnRes->stCustMap[i].eState != E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE)
        {
            *pPhyAddr                      = pstChnRes->stCustMap[i].phyAddr;
            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE;
            return MI_SUCCESS;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY phyAddr)
{
    MI_S32 i;

    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (phyAddr == pstChnRes->stCustMap[i].phyAddr && pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE)
        {
            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_CUST_MAP;
            return MI_SUCCESS;
        }
    }
    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        DBG_ERR(3813, "dev%u chn%u apply addr invalid:%llx, cust map (%d):%llx\n", VeDev, VeChn, phyAddr, i, pstChnRes->stCustMap[i].phyAddr);
    }
    return MI_ERR_VENC_ILLEGAL_PARAM;
}

static MI_S32 _MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr,
                                            MI_U32 *pu32MaxSize)
{
    MI_S32                         s32Ret;
    MI_VENC_CORE_CustomerMapInfo_t stCustomerMapInfo;
    MI_U32                         u32CustMapIndex;
    void                          *pVirAddr;
    MI_PHY                         phyAddr       = 0;
    char                           szBufName[32] = {0};

    if (!pPhyAddr)
    {
        DBG_ERR(3828, "%s null ptr\n", "pPhyAddr");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pu32MaxSize)
    {
        DBG_ERR(3829, "%s null ptr\n", "pu32MaxSize");
        return MI_ERR_VENC_NULL_PTR;
    }

    CamOsMemset(&stCustomerMapInfo, 0, sizeof(stCustomerMapInfo));
    stCustomerMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32MaxW;
    stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32MaxH;
    MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustomerMapInfo);
    if (!stCustomerMapInfo.u32CustmapSize)
    {
        DBG_ERR(3838, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag)
    {
        DBG_ERR(3844, "dev%u chn%u type[%d] already set roi, not support custom map\n", VeDev, VeChn, pstChnRes->eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    for (u32CustMapIndex = 0; u32CustMapIndex < MI_VENC_MAX_CUSTMAP_NUM; u32CustMapIndex++)
    {
        if (!pstChnRes->stCustMap[u32CustMapIndex].phyAddr)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, u32CustMapIndex);
            s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                                                          stCustomerMapInfo.u32CustmapSize, &phyAddr, FALSE);
            if (s32Ret)
            {
                DBG_ERR(3868, "dev%u chn%u mi_sys_MMA_Alloc err:0x%x\n", VeDev, VeChn, s32Ret);
                return MI_ERR_VENC_NOT_CONFIG;
            }
            pVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(phyAddr, stCustomerMapInfo.u32CustmapSize, FALSE);
            if (!pVirAddr)
            {
                g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, VeChn, phyAddr);
                return MI_ERR_VENC_NOMEM;
            }
            pstChnRes->stCustMap[u32CustMapIndex].phyAddr  = phyAddr;
            pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = pVirAddr;
            pstChnRes->stCustMap[u32CustMapIndex].eState   = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
            pPhyAddr[u32CustMapIndex]                      = phyAddr;
            CamOsMemset(pstChnRes->stCustMap[u32CustMapIndex].pVirAddr, MI_VENC_CUSTMAP_DEFAULT_QP, stCustomerMapInfo.u32CustmapSize);
        }
        else
        {
            pPhyAddr[u32CustMapIndex] = pstChnRes->stCustMap[u32CustMapIndex].phyAddr;
        }
    }
    *pu32MaxSize = stCustomerMapInfo.u32CustmapSize;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_ReleaseFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE hHandle)
{
    MI_VENC_CORE_ChnRes_t   *pstChnRes;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !(MI_SYS_RINGPOOL_HANDLE)(MI_VIRT)hHandle)
    {
        DBG_ERR(3893, "dev%u chn%u %s invalid\n", VeDev, VeChn, "(MI_SYS_RINGPOOL_HANDLE)(MI_VIRT)hHandle");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3898, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    if (hHandle != (MI_HANDLE)(MI_VIRT)pstChnRes->hRingPoolHandle && hHandle != (MI_HANDLE)(MI_VIRT)pstChnRes->htmpRingPoolHandle)
    {
        CamOsMutexUnlock(&pstChnRes->semLock);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->pstDevRes->bBspRingEnable)
    {
        CamOsMemset(&stRingPoolRecord, 0, sizeof(stRingPoolRecord));
        g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordUnrelease((MI_SYS_RINGPOOL_HANDLE)(MI_VIRT)hHandle, VeChn, &stRingPoolRecord, FALSE, 0);
        MI_VENC_CORE_ReleaseBspRingBuffer(VeDev, VeChn, &stRingPoolRecord);
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return MI_SUCCESS;
}

MI_BOOL MI_VENC_IMPL_IsRingPoolHandle(MI_HANDLE hHandle)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32DevId;
    MI_U32                 u32ChnId;

    if (!hHandle)
    {
        return FALSE;
    }
    for (u32DevId = 0; u32DevId < MI_VENC_MAX_DEV_NUM; u32DevId++)
    {
        for (u32ChnId = 0; g_stModRes.pastDevRes[u32DevId] && u32ChnId < MI_VENC_MAX_CHN_NUM; u32ChnId++)
        {
            pstChnRes = g_stModRes.pastDevRes[u32DevId]->pastChnRes[u32ChnId];
            if (pstChnRes && pstChnRes->bCreate
                && (hHandle == (MI_HANDLE)(MI_VIRT)pstChnRes->hRingPoolHandle || hHandle == (MI_HANDLE)(MI_VIRT)pstChnRes->htmpRingPoolHandle))
            {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void MI_VENC_IMPL_StreamTaken(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Length)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM || !g_stModRes.pastDevRes[VeDev])
    {
        return;
    }
    pstChnRes = g_stModRes.pastDevRes[VeDev]->pastChnRes[VeChn];
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    pstChnRes->u32LeftStreamBytes -= MI_VENC_MIN(u32Length, pstChnRes->u32LeftStreamBytes);
    CamOsMutexUnlock(&pstChnRes->semLock);
}

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_U64                 u64InitPixel;
    MI_S32                 s32Ret;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_U32                 u32DevSpecMaxWidth;
    MI_U32                 u32DevSpecMaxPixel;

    if (!pstInitParam)
    {
        DBG_ERR(3924, "%s null ptr\n", "pstInitParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (MI_VENC_PLATFORM_GetChipIdx() >= E_MI_SYS_CHIP_IDX_MAX)
    {
        DBG_WRN(3930, "unknow chip:%d\n", MI_VENC_PLATFORM_GetChipIdx());
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (!MI_VENC_CORE_IsChipDevice(VeDev))
    {
        return MI_ERR_VENC_INVALID_DEVID;
    }

    CamOsTsemDown(&g_stModRes.semLock);
    if (g_stModRes.u8InitDev[VeDev])
    {
        DBG_WRN(3938, "dev%d has already init\n", VeDev);
        g_stModRes.u8InitDev[VeDev]++;
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_EXIST;
    }

    pstDevRes = MI_VENC_CORE_AllocDevResHandle(VeDev);
    if (!pstDevRes)
    {
        CamOsTsemUp(&g_stModRes.semLock);
        return MI_ERR_VENC_NOMEM;
    }
    CamOsMemset(pstDevRes, 0, sizeof(MI_VENC_CORE_DevRes_t));
    MI_VENC_IMPL_GetDefaultDevMaxResolution(VeDev, &pstDevRes->u32DevMaxWidth, &pstDevRes->u32DevMaxHeight);
    if (MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        u32DevSpecMaxWidth = 2688;
        u32DevSpecMaxPixel = 2688 * 2688;
    }
    else
    {
        u32DevSpecMaxWidth = 2560;
        u32DevSpecMaxPixel = 2560 * 2560;
    }
    u64InitPixel = (MI_U64)pstInitParam->u32MaxWidth * pstInitParam->u32MaxHeight;
    if (u64InitPixel < MI_VENC_MIN_INIT_PIXEL || pstInitParam->u32MaxWidth > u32DevSpecMaxWidth || u64InitPixel > u32DevSpecMaxPixel)
    {
        DBG_WRN(3962, "dev%d init W/H Invalid(%dx%d) min:(1280x720) max(%dx%d) use default(%dx%d)\n", VeDev, pstInitParam->u32MaxWidth,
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

MI_S32 MI_VENC_IMPL_SetParamScalinglist(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_Scalinglist_t *pstScalinglist)
{
    MI_VENC_CORE_ChnRes_t *     pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(3995, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstHalDevCb->SetParamScalinglist)
    {
        return pstHalDevCb->SetParamScalinglist(pstChnRes->hInst, pstScalinglist);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetParamDumpBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_DumpBuffer_t *pstDumpBuffer)
{
    MI_VENC_CORE_ChnRes_t *     pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(4017, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstHalDevCb->SetParamDumpBuffer)
    {
        return pstHalDevCb->SetParamDumpBuffer(pstChnRes->hInst, pstDumpBuffer);
    }
    return MI_SUCCESS;
}
