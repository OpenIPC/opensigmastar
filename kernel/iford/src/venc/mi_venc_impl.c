#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_platform.h"
#include "inc/mi_venc_modparam.h"
#include "inc/venc_util.h"
#include "hal_common/hal/common/inc/hal_math.h"
#include "mi_venc_log.h"

static void _MI_VENC_IMPL_InitRcAndDeflicker(MI_VENC_CORE_ChnRes_t *pstChnRes);
static MI_S32 _MI_VENC_IMPL_SetRcAttr(MI_VENC_CHN VeChn, MI_VENC_RcAttr_t stRcAttr, MI_VENC_CORE_ChnRes_t *pstChnRes);

extern MI_VENC_CORE_ModRes_t g_stModRes;

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

#define MI_VENC_MAX_DEV_NUM          10
#define MI_VENC_MAX_CHN_NUM          64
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

static u8 g_u8LuminanceQTable[64] = {
    16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22,
    29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103,
    121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99
};

static u8 g_u8ChrominanceQTable[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99
};

static MI_S32 _MI_VENC_IMPL_SetRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_RoiCfg_t *pstVencRoiCfg);
static MI_S32 _MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CropCfg_t *pstCropCfg);
static MI_S32 _MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
static MI_S32 _MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr);
static MI_S32 _MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY phyAddr);
static MI_S32 _MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize);

MI_S32 MI_VENC_IMPL_GetDefaultDevMaxResolution(MI_VENC_DEV VeDev, MI_U32 *pu32MaxWidth, MI_U32 *pu32MaxHeight)
{
    *pu32MaxWidth = 0xf00;
    *pu32MaxHeight = 0x870;
    return 0;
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
    MI_S32 MVar1;

    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(222, "dev%d invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    MVar1 = MI_VENC_CORE_DeInitDev(VeDev);
    return MVar1;
}

void MI_VENC_IMPL_DeInit(void)
{
    MI_U8 i;

    CamOsTsemDown(&g_stModRes.semLock);
    if (--g_stModRes.u32InitCnt)
    {
        DBG_WRN(0xe7, "have another bin connect MI_VENC not Deinit:%u\n", g_stModRes.u32InitCnt);
        CamOsTsemUp(&g_stModRes.semLock);
    }
    else
    {
        g_stModRes.bQuit = TRUE;
        /* destroying a channel that is left takes the lock again */
        CamOsTsemUp(&g_stModRes.semLock);
        for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
        {
            MI_VENC_IMPL_DeInitDev(i);
        }
        g_stModRes.bQuit = FALSE;
    }
}

static void MI_VENC_IMPL_Mfe_InitVui(MI_VENC_ParamH264Vui_t *pstVui, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsMemset(pstVui,0,0x1c);
    pstVui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = 0;
    pstVui->stVuiAspectRatio.u8AspectRatioIdc = 1;
    pstVui->stVuiTimeInfo.u32NumUnitsInTick = 0;
    pstVui->stVuiTimeInfo.u32TimeScale = 0;
    pstVui->stVuiAspectRatio.u16SarWidth = 1;
    pstVui->stVuiAspectRatio.u16SarHeight = 1;
    pstVui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = 0;
    pstVui->stVuiVideoSignal.u8VideoFormat = 5;
    pstVui->stVuiVideoSignal.u8VideoFullRangeFlag = 1;
    pstVui->stVuiVideoSignal.u8ColourDescriptionPresentFlag = 0;
    pstVui->stVuiVideoSignal.u8ColourPrimaries = 1;
    pstVui->stVuiVideoSignal.u8TransferCharacteristics = 1;
    pstVui->stVuiVideoSignal.u8MatrixCoefficients = 1;
    pstVui->stVuiTimeInfo.u8TimingInfoPresentFlag = 1;
    pstVui->stVuiTimeInfo.u8FixedFrameRateFlag = 0;
    pstChnRes->u32SetParam = pstChnRes->u32SetParam | 0x40;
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
    MI_BOOL MVar1;
    MHAL_VENC_INST_HANDLE pvVar2;
    ST_HalDeflickerSeqParam stDeflickerSeqParam;

    MVar1 = MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId);
    if (MVar1 == 0)
    {
        pstChnRes->stJpeUserParams.stJpeRcParams.s32InitialDelay = 1000;
        pstChnRes->stJpeUserParams.stJpeRcParams.s32BufLevel = 8;
        pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor = 'F';
        pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor = 'Z';
        pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor = 20;
        pstChnRes->stJpeUserParams.stJpeRcParams.s32ChangPos = 0x50;
        pstChnRes->stJpeUserParams.stJpeRcParams.eRCMod = JPE_RCMOD_CQP;
        pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate = 20000000;
        pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum = 0;
        pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen = 1;
        CamOsMemcpy(pstChnRes->stJpeUserParams.stJpeRcParams.u8YQTable,g_u8LuminanceQTable,0x40);
        CamOsMemcpy(pstChnRes->stJpeUserParams.stJpeRcParams.u8CQTable,g_u8ChrominanceQTable,0x40);
    }
    else
    {
        CamOsMemset(&stDeflickerSeqParam,0,0xc);
        (*pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams) (pstChnRes->hInst,&stDeflickerSeqParam,E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER);
        pstChnRes->stVencDeflicker.bEnable = 1;
        pstChnRes->stVencDeflicker.u8Strength0 = '\a' - (u8)stDeflickerSeqParam.eDeflickerHwLevel;
        pvVar2 = pstChnRes->hInst;
        pstChnRes->stVencDeflicker.u8Strength1 = stDeflickerSeqParam.u8RcDeflickerLevel;
        pstChnRes->u32SetParam = pstChnRes->u32SetParam | 0x80000;
        (*pstChnRes->pstDevRes->pstHalDevCb->GetHalDefaultParams) (pvVar2,&pstChnRes->stVencRcParam,E_VENC_HAL_DEFAULT_PARAM_TYPE_RC);
        pstChnRes->stVencRcParam.u8IQp = ' ';
        pstChnRes->stVencRcParam.u8PQp = ' ';
        pstChnRes->stVencRcParam.u32SrcFrmRateNum = 0x1e;
        pstChnRes->stVencRcParam.u32SrcFrmRateDen = 1;
        pstChnRes->stVencRcParam.eRcMode = E_HAL_RC_MODE_FIXQP;
        pstChnRes->stVencRcParam.u32IntraPeriod = 0x1e;
        pstChnRes->stVencRcParam.u32BitRate = 2000000;
        pstChnRes->stCtx.u32Gop = 0x1e;
        pstChnRes->stCtx.u32TargetBitrate = 2000000;
        pstChnRes->stCtx.u32SrcFrmRateNum = 0x1e;
        pstChnRes->stCtx.u32SrcFrmRateDen = 1;
    }
}

static MI_S32 _MI_VENC_IMPL_SetRcAttr(MI_VENC_CHN VeChn, MI_VENC_RcAttr_t stRcAttr, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    uint8 uVar1;
    uint8 uVar2;
    MI_BOOL MVar3;
    E_HAL_RC_MODE EVar6;
    u32 uVar7;
    uint32 uVar8;
    u32 v4;
    u8 *puVar9;
    u32 v5;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;

    if (pstChnRes->bBlockRcParam != 0)
    {
        CamOsPrintf("[%s %d]blocked set rc attr\n", __FUNCTION__, 0x157);
        return 0;
    }
    uVar7 = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 8);
    v4 = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 12);
    v5 = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 16);
    uVar10 = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 20);
    uVar11 = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 24);
    uVar12 = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 28);
    uVar1 = *(u8 *)((char *)&stRcAttr.stAttrH264Cbr + 20);
    uVar2 = *(u8 *)((char *)&stRcAttr.stAttrH264Cbr + 24);
    switch (stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
            if (((stRcAttr.stAttrH264Cbr.u32Gop - 1 < 0xffff) && (v5 != 0)) && (uVar7 != 0))
            {
                pstChnRes->stVencRcParam.eRcMode = E_HAL_RC_MODE_CBR;
                pstChnRes->stVencRcParam.u32IntraPeriod = stRcAttr.stAttrH264Cbr.u32Gop;
                if (v4 == 0)
                    v4 = 1;
                pstChnRes->stVencRcParam.u32SrcFrmRateNum = uVar7;
                pstChnRes->stVencRcParam.u32SrcFrmRateDen = v4;
                pstChnRes->stVencRcParam.u32BitRate = v5;
            LAB_60003226:
                pstChnRes->stVencRcParam.u8HvsqpEnable = 1;
                pstChnRes->stVencRcParam.u8IfbcEnable = 1;
                goto LAB_6000322e;
            }
            DBG_ERR(356, "Cbr err param, gop:%u, bitrate:%u, fps %u\n", stRcAttr.stAttrH264Cbr.u32Gop, v5, uVar7);
            break;
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
            if (((stRcAttr.stAttrH264Cbr.u32Gop - 1 < 0xffff) && (v5 != 0)) && (((uVar7 != 0 && (((u32)uVar10 < 0x31 && (0xb < (u32)uVar11)))) && ((u32)uVar11 <= (u32)uVar10))))
            {
                EVar6 = E_HAL_RC_MODE_VBR;
            LAB_600032c8:
                pstChnRes->stVencRcParam.eRcMode = EVar6;
                pstChnRes->stVencRcParam.u32IntraPeriod = stRcAttr.stAttrH264Cbr.u32Gop;
                pstChnRes->stVencRcParam.u32SrcFrmRateNum = uVar7;
                if (v4 == 0)
                    v4 = 1;
                pstChnRes->stVencRcParam.u32SrcFrmRateDen = v4;
                pstChnRes->stVencRcParam.u32BitRate = v5;
                if ((u32)pstChnRes->stVencRcParam.u8AttrMaxQp != uVar10)
                {
                    pstChnRes->stVencRcParam.u8MaxPQp = uVar1;
                    pstChnRes->stVencRcParam.u8MaxIQp = uVar1;
                    pstChnRes->stVencRcParam.u8AttrMaxQp = uVar1;
                }
                if ((u32)pstChnRes->stVencRcParam.u8AttrMinQp != uVar11)
                {
                    pstChnRes->stVencRcParam.u8MinPQp = uVar2;
                    pstChnRes->stVencRcParam.u8MinIQp = uVar2;
                    pstChnRes->stVencRcParam.u8AttrMinQp = uVar2;
                }
                goto LAB_60003226;
            }
            DBG_ERR(380, "Vbr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", stRcAttr.stAttrH264Cbr.u32Gop, v5, uVar7, uVar10, uVar11);
            goto LAB_p1;
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
            if ((((stRcAttr.stAttrH264Cbr.u32Gop - 1 < 0xffff) && (stRcAttr.stAttrH264Cbr.u32StatTime != 0)) && (v4 - 0xc < 0x25)) && (v5 - 0xc < 0x25))
            {
                pstChnRes->stVencRcParam.u32SrcFrmRateNum = stRcAttr.stAttrH264Cbr.u32StatTime;
                pstChnRes->stVencRcParam.u8PQp = *(u8 *)((char *)&stRcAttr.stAttrH264Cbr + 16);
                if (uVar7 == 0)
                    uVar7 = 1;
                pstChnRes->stVencRcParam.eRcMode = E_HAL_RC_MODE_FIXQP;
                pstChnRes->stVencRcParam.u32IntraPeriod = stRcAttr.stAttrH264Cbr.u32Gop;
                pstChnRes->stVencRcParam.u32SrcFrmRateDen = uVar7;
                pstChnRes->stVencRcParam.u8IQp = *(u8 *)((char *)&stRcAttr.stAttrH264Cbr + 12);
            LAB_600033e8:
                puVar9 = NULL;
                pstChnRes->stVencRcParam.u8HvsqpEnable = 0;
                pstChnRes->stVencRcParam.u8IfbcEnable = 0;
                goto LAB_60003230;
            }
            DBG_ERR(515, "fixqp err param, gop:%u, fps %u, Iqp %u Pqp %u\n", stRcAttr.stAttrH264Cbr.u32Gop, stRcAttr.stAttrH264Cbr.u32StatTime, v4, v5);
            break;
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
            if ((((stRcAttr.stAttrH264Cbr.u32Gop - 1 < 0xffff) && (v5 != 0)) && ((uVar7 != 0 && (((u32)uVar10 < 0x31 && (0xb < (u32)uVar11)))))) && ((u32)uVar11 <= (u32)uVar10))
            {
                EVar6 = E_HAL_RC_MODE_AVBR;
                goto LAB_600032c8;
            }
            DBG_ERR(416, "Avbr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", stRcAttr.stAttrH264Cbr.u32Gop, v5, uVar7, uVar10, uVar11);
        LAB_p1:
            break;
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_UBR:
            if (((stRcAttr.stAttrH264Cbr.u32Gop - 1 < 0xffff) && (v5 != 0)) && ((uVar7 != 0 && ((((u32)uVar10 < 0x31 && (0xb < (u32)uVar11)) && ((u32)uVar11 <= (u32)uVar10))))))
            {
                if (v4 == 0)
                    v4 = 1;
                pstChnRes->stVencRcParam.u32BitRate = v5;
                puVar9 = NULL;
                pstChnRes->stVencRcParam.eRcMode = E_HAL_RC_MODE_UBR;
                pstChnRes->stVencRcParam.u32IntraPeriod = stRcAttr.stAttrH264Cbr.u32Gop;
                pstChnRes->stVencRcParam.u32SrcFrmRateNum = uVar7;
                pstChnRes->stVencRcParam.u32SrcFrmRateDen = v4;
                pstChnRes->stVencRcParam.u8MaxPQp = uVar1;
                pstChnRes->stVencRcParam.u8MaxIQp = uVar1;
                pstChnRes->stVencRcParam.u8MinPQp = uVar2;
                pstChnRes->stVencRcParam.u8MinIQp = uVar2;
                if (uVar12 == 1)
                {
                    pstChnRes->stVencRcParam.u8HvsqpEnable = 1;
                    pstChnRes->stVencRcParam.u8IfbcEnable = 0;
                    goto LAB_60003230;
                }
                if (uVar12 == 2)
                    goto LAB_600033e8;
                goto LAB_60003226;
            }
            DBG_ERR(450, "id %d Ubr err param, gop:%u, bitrate:%u, fps %u, maxqp %u minqp %u\n", VeChn, stRcAttr.stAttrH264Cbr.u32Gop, v5, uVar7, uVar10, uVar11);
        LAB_p2:
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum = stRcAttr.stAttrH264Cbr.u32StatTime;
            pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen = uVar7;
            pstChnRes->stJpeUserParams.stJpeRcParams.eRCMod = JPE_RCMOD_CBR;
            pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate = stRcAttr.stAttrH264Cbr.u32Gop;
            if (stRcAttr.stAttrH264Cbr.u32Gop == 0)
            {
                uVar8 = pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate;
                DBG_WRN(541, "bitrate %d is invalid, set 1000000 instead\n", pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate);
            LAB_p3:
                pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate = 1000000;
            }
            goto LAB_6000322e;
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum = stRcAttr.stAttrH264Cbr.u32StatTime;
            pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen = uVar7;
            pstChnRes->stJpeUserParams.stJpeRcParams.eRCMod = JPE_RCMOD_VBR;
            pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate = stRcAttr.stAttrH264Cbr.u32Gop;
            if (stRcAttr.stAttrH264Cbr.u32Gop == 0)
            {
                uVar8 = pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate;
                DBG_WRN(556, "bitrate %d is invalid, set 1000000 instead\n", pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate);
                goto LAB_p3;
            }
            goto LAB_6000322e;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            puVar9 = NULL;
            pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum = stRcAttr.stAttrH264Cbr.u32Gop ;
            pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen = stRcAttr.stAttrH264Cbr.u32StatTime;
            pstChnRes->stJpeUserParams.stJpeRcParams.eRCMod = JPE_RCMOD_CQP;
            if (uVar7 != 0)
            {
                if ((u32)uVar7 < 100)
                {
                    pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor = *(u8 *)((char *)&stRcAttr.stAttrH264Cbr + 8);
                }
                else
                {
                    DBG_WRN(576, "qf:%d more than max_qf: %d, set to max_qf\n", uVar7, 99);
                    pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor = 'c';
                }
                goto LAB_60003230;
            }
            DBG_WRN(571, "qf:%d less than min_qf: %d, set to min_qf\n", 0, 1);
            pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor = 1;
            goto LAB_6000322e;
        default:
            DBG_ERR(587, "unknow rcMode 0x%x\n", stRcAttr.eRcMode);
            break;
        case E_MI_VENC_RC_MODE_CVBR:
            if ((((0xfffe < stRcAttr.stAttrH264Cbr.u32Gop - 1U) || (v5 == 0)) || ((u32)v5 < (u32)uVar12)) || ((((u32)uVar12 <= (u32)*(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 32) || (0x59f < uVar11 - 1U)) || ((0x77 < uVar10 - 1 || ((u32)(uVar11 * 0x3c) < (u32)uVar10 || uVar11 * 0x3c - uVar10 == 0) )))))
            {
                DBG_ERR(489, "Cvbr invalid parameter, gop:%d, max rate:%d, long max:%d min:%d, stats time long:%d short:%d\n", stRcAttr.stAttrH264Cbr.u32Gop, v5, uVar12, *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 32), uVar11, uVar10);
                goto LAB_p2;
            }
            pstChnRes->stVencRcParam.u32StatTime = stRcAttr.stAttrH264Cbr.u32StatTime;
            pstChnRes->stVencRcParam.eRcMode = E_HAL_RC_MODE_CVBR;
            pstChnRes->stVencRcParam.u32IntraPeriod = stRcAttr.stAttrH264Cbr.u32Gop;
            pstChnRes->stVencRcParam.u32SrcFrmRateNum = uVar7;
            pstChnRes->stVencRcParam.u32SrcFrmRateDen = v4;
            pstChnRes->stVencRcParam.u32BitRate = v5;
            pstChnRes->stVencRcParam.u32ShortTermStatsTime = uVar10;
            pstChnRes->stVencRcParam.u32LongTermStatsTime = uVar11;
            pstChnRes->stVencRcParam.u32LongTermMaxBitRate = uVar12;
            pstChnRes->stVencRcParam.u32LongTermMinBitRate = *(u32 *)((char *)&stRcAttr.stAttrH264Cbr + 32);
        LAB_6000322e:
            puVar9 = NULL;
            goto LAB_60003230;
    }
    puVar9 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
LAB_60003230:
    if (stRcAttr.eRcMode - E_MI_VENC_RC_MODE_MJPEGCBR < 3)
    {
        pstChnRes->stCtx.u32Gop = 0;
        pstChnRes->stCtx.u32TargetBitrate = pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate;
        pstChnRes->stCtx.u32SrcFrmRateNum = pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum;
        uVar8 = pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen;
    }
    else
    {
        pstChnRes->stCtx.u32Gop = pstChnRes->stVencRcParam.u32IntraPeriod;
        pstChnRes->stCtx.u32TargetBitrate = pstChnRes->stVencRcParam.u32BitRate;
        pstChnRes->stCtx.u32SrcFrmRateNum = pstChnRes->stVencRcParam.u32SrcFrmRateNum;
        uVar8 = pstChnRes->stVencRcParam.u32SrcFrmRateDen;
    }
    pstChnRes->stCtx.u32SrcFrmRateDen = uVar8;
    pstChnRes->u32SetParam = pstChnRes->u32SetParam | 0x1000;
    MVar3 = MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId);
    if (MVar3 != 0)
        _MI_VENC_CORE_CalculateVuiTimingInfo(pstChnRes);
    return (MI_S32)puVar9;
}

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_BOOL MVar1;
    char *pcVar2;
    MI_VENC_IMPL_Dev_e v4;
    void *pvVar3;
    u32 uVar4;
    MI_VENC_CORE_DevRes_t *pMVar5;
    MI_VENC_ModType_e MVar6;
    MI_VENC_CORE_TaskInfo_t *p0;

    __typeof__(((struct MI_VENC_Attr_s *)0)->stAttrH264e) *paVar7;
    MI_U32 *pMVar8;
    u8 bVar9;
    MI_U32 *pMVar10;
    MI_U32 MVar11;
    MI_U32 v9;
    MI_U32 v8;
    MI_U32 v7;
    u32 v6;
    MI_U32 v5;
    int v1;
    MI_VENC_RcMode_e MVar12;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    u8 *v3;
    MI_VENC_ChnAttr_t *pstAttr_00;
    u32 uVar13;
    u32 v4_00;
    MI_U32 u32UserFrcNum;
    MI_U32 u32UserFrcDen;
    MI_VENC_InitParam_t stInitParam;
    if ((((u32)VeDev < 10) && ((u32)VeChn < 0x40)) && (pstAttr != NULL))
    {
        v4 = _MI_VENC_IMPL_MappingModType(pstAttr->stVeAttr.eType);
        if (v4 < E_MI_VENC_IMPL_DEV_MAX)
        {
            if (v4 != E_MI_VENC_IMPL_DEV_AV1)
            {
                uVar4 = MI_VENC_CORE_CheckChnAttr(VeDev,VeChn,pstAttr);
                if (uVar4 != 0)
                {
                    DBG_ERR(692, "dev%u chn%u devtype:%d eType:%d rc mode:%d s32Ret=0x%x err\n", VeDev, VeChn, v4, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode, uVar4);
                    goto LAB_600079c8;
                }
                if (g_stModRes.u8InitDev[VeDev] == 0)
                {
                    CamOsMemset(&stInitParam,0,sizeof(stInitParam));
                    MI_VENC_IMPL_GetDefaultDevMaxResolution(VeDev,&stInitParam.u32MaxWidth,&stInitParam.u32MaxHeight);
                    DBG_WRN(702, "The user does not call MI_VENC_CreateDev to create the device defore using MI_VENC_CreateChn.\nBy default, (%dx%d) is used to as the maximum encoding width and height of the device%d\n", stInitParam.u32MaxWidth, stInitParam.u32MaxHeight, VeDev);
                    v3 = (u8 *)MI_VENC_IMPL_InitDev(VeDev,&stInitParam);
                    if ((v3 != NULL) && (v3 != (u8 *)MI_ERR_VENC_EXIST))
                    {
                        DBG_ERR(709, "Init dev%u err:0x%x\n", VeDev, (u32)v3);
                        goto LAB_600079ca;
                    }
                    g_stModRes.bCreateDevInChannel[VeDev] = 1;
                }
                pMVar5 = MI_VENC_CORE_GetDevResHandle(VeDev);
                if (pMVar5 == NULL)
                {
                    v3 = (u8 *)MI_ERR_VENC_UNEXIST;
                    DBG_ERR(718, "dev%u is not created.\n", VeDev);
                    goto LAB_600079ca;
                }
                CamOsTsemDown(&g_stModRes.semLock);
                if (pMVar5->pastChnRes[VeChn] != NULL)
                {
                    CamOsTsemUp(&g_stModRes.semLock);
                    v3 = (u8 *)MI_ERR_VENC_EXIST;
                    goto LAB_600079ca;
                }
                v3 = (u8 *)MI_VENC_CORE_AllocChnResHandle(VeDev,VeChn);
                if (v3 != NULL)
                {
                    if (v3 != (u8 *)MI_ERR_VENC_EXIST)
                        MI_VENC_CORE_DeinitDevInChannel(VeDev);
                LAB_60007b72:
                    CamOsTsemUp(&g_stModRes.semLock);
                    goto LAB_600079ca;
                }
                pstChnRes = pMVar5->pastChnRes[VeChn];
                MI_VENC_CORE_PmTryWake(VeDev);
                pstAttr_00 = &pstChnRes->stChnAttr;
                memcpy(pstAttr_00,pstAttr,0x50);
                pstChnRes->eInputFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                pstChnRes->eDevType = v4;
                pMVar8 = (MI_U32 *)((int)&pstChnRes->stChnAttr.stVeAttr.stAttrH264e + 0x14);
                MVar6 = pstAttr->stVeAttr.eType;
                paVar7 = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e;
                pMVar10 = (MI_U32 *)((int)&pstChnRes->stChnAttr.stVeAttr.stAttrH264e + 4);
                if (MVar6 == E_MI_VENC_MODTYPE_H265E)
                {
                    pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
                    MVar1 = pstAttr->stVeAttr.stAttrH264e.bByFrame;
                    pstChnRes->stCtx.pu32MaxH = pMVar10;
                    uVar4 = pstChnRes->u32SetParam;
                    pstChnRes->stCtx.bByFrame = MVar1;
                    pstChnRes->stCtx.pu32W = pMVar8;
                    pstChnRes->stCtx.pu32MaxW = (MI_U32 *)paVar7;
                    pstChnRes->stH264Dblk.disable_deblocking_filter_idc = 0;
                    pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 = 0;
                    pstChnRes->stCtx.pu32H = (MI_U32 *)((int)&pstChnRes->stChnAttr.stVeAttr.stAttrH264e + 0x18);
                    pstChnRes->stH264Dblk.slice_beta_offset_div2 = 0;
                    pstChnRes->u32SetParam = uVar4 | 0x800;
                    MI_VENC_IMPL_Mhe_InitVui(&pstChnRes->stH265Vui,pstChnRes);
                }
                else if (MVar6 == E_MI_VENC_MODTYPE_JPEGE)
                {
                    pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
                    MVar1 = pstAttr->stVeAttr.stAttrJpeg.bByFrame;
                    pstChnRes->stCtx.pu32H = pMVar8;
                    pstChnRes->stCtx.pu32MaxW = (MI_U32 *)paVar7;
                    pstChnRes->stCtx.bByFrame = MVar1;
                    pstChnRes->stCtx.pu32MaxH = pMVar10;
                    pstChnRes->stCtx.pu32W = (MI_U32 *)((int)&pstChnRes->stChnAttr.stVeAttr.stAttrH264e + 0x10);
                }
                else
                {
                    pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
                    MVar1 = pstAttr->stVeAttr.stAttrH264e.bByFrame;
                    pstChnRes->stCtx.pu32MaxH = pMVar10;
                    uVar4 = pstChnRes->u32SetParam;
                    pstChnRes->stCtx.bByFrame = MVar1;
                    pstChnRes->stCtx.pu32W = pMVar8;
                    pstChnRes->stCtx.pu32MaxW = (MI_U32 *)paVar7;
                    pstChnRes->stH264Dblk.disable_deblocking_filter_idc = 0;
                    pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 = 0;
                    pstChnRes->stCtx.pu32H = (MI_U32 *)((int)&pstChnRes->stChnAttr.stVeAttr.stAttrH264e + 0x18);
                    pstChnRes->stH264Dblk.slice_beta_offset_div2 = 0;
                    pstChnRes->u32SetParam = uVar4 | 0x800;
                    MI_VENC_IMPL_Mfe_InitVui(&pstChnRes->stH264Vui,pstChnRes);
                }
                pMVar8 = pstChnRes->stCtx.pu32W;
                pstChnRes->stCtx.u32YuvContentW = *pMVar8;
                pMVar10 = pstChnRes->stCtx.pu32H;
                pstChnRes->stCtx.u32YuvContentH = *pMVar10;
                pstChnRes->stUserDynamicParam.u32SourceW = *pMVar8;
                pstChnRes->stUserDynamicParam.u32SourceH = *pMVar10;
                pstChnRes->stCtx.u32EncW = *pMVar8;
                pstChnRes->stCtx.u32EncH = *pMVar10;
                _MI_VENC_IMPL_InitRcAndDeflicker(pstChnRes);
                pstChnRes->u32SetParam = pstChnRes->u32SetParam | 0x3000;
                MVar11 = *pstChnRes->stCtx.pu32MaxH;
                v9 = *pstChnRes->stCtx.pu32MaxW;
                v8 = *pstChnRes->stCtx.pu32H;
                v7 = *pstChnRes->stCtx.pu32W;
                v6 = (u32)pstChnRes->stCtx.bByFrame;
                v5 = pstChnRes->u32BufSize;
                uVar4 = VeDev;
                v4_00 = VeChn;
                MI_VENC_INFO(800, "ms[%lld] dev%u chn%u u32BufSize:0x%x bByFrame:%u u32PicWidth:%u u32PicHeight:%u u32MaxPicWidth:%u u32MaxPicHeight:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, VeDev, v4_00, v5, v6, v7, v8, v9, MVar11);
                uVar4 = MI_VENC_CORE_VerifyFps(pstAttr,&u32UserFrcNum,&u32UserFrcDen);
                MVar11 = VeChn;
                if (uVar4 == 0)
                {
                    uVar4 = MI_VENC_CORE_ValidateResolution(VeDev,VeChn,pstAttr_00);
                    if (uVar4 != 0)
                    {
                        pvVar3 = MI_SYS_Proc_FuncName();
                        uVar13 = 0x330;
                        pcVar2 = "dev%d chn%d resolution verificaton err\n";
                        MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev%d chn%d resolution verificaton err\n", IS_PRINT_MATCH_venc, __FILE__, pvVar3, uVar13, VeDev, MVar11);
                        goto LAB_p1;
                    }
                    if (pMVar5->u32MaxChnNum == 0)
                    {
                        pvVar3 = MI_SYS_Proc_FuncName();
                        uVar13 = 0x336;
                        pcVar2 = "dev:%d already has too much %d channel\n";
                        MVar11 = pMVar5->u32MaxChnNum;
                        MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev:%d already has too much %d channel\n", IS_PRINT_MATCH_venc, __FILE__, pvVar3, uVar13, VeDev, MVar11);
                        goto LAB_p1;
                    }
                    uVar4 = MI_VENC_DEBUG_AllocChnDbgFsInfoHandle(VeDev,VeChn);
                    if (uVar4 == 0)
                    {
                        uVar4 = (*pMVar5->pstHalDevCb->CreateInstance) (pMVar5->hHalDev,&pstChnRes->hInst,pstChnRes->eDevType,VeChn);
                        if (uVar4 != 0)
                        {
                            pvVar3 = MI_SYS_Proc_FuncName();
                            uVar13 = 0x343;
                            pcVar2 = "CreateInstance failed for dev%u chn%u\n";
                            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "CreateInstance failed for dev%u chn%u\n", IS_PRINT_MATCH_venc, __FILE__, pvVar3, uVar13, VeDev, MVar11);
                            goto LAB_p1;
                        }
                        uVar4 = MI_VENC_CORE_ConfigVeAttr(VeDev,VeChn,pstAttr_00);
                        if (uVar4 == 0)
                        {
                            uVar4 = _MI_VENC_IMPL_SetRcAttr(VeChn,pstChnRes->stChnAttr.stRcAttr,pstChnRes);
                            if (uVar4 == 0)
                            {
                                MVar1 = MI_VENC_CORE_IsH26xDevice(pMVar5->u32DevId);
                                v3 = NULL;
                                if (MVar1 != 0)
                                {
                                    v3 = (u8 *) MI_VENC_CORE_ConfigFrcPort(VeDev,VeChn,u32UserFrcNum,u32UserFrcDen);
                                    if (v3 != NULL)
                                        DBG_ERR(859, "dev%u chn%u ConfigFrcPort err\n", VeDev, VeChn);
                                    pstChnRes->u32LastFrcNum = u32UserFrcNum;
                                    pstChnRes->u32LastFrcDen = u32UserFrcDen;
                                }
                                MVar12 = pstChnRes->stChnAttr.stRcAttr.eRcMode;
                                if (((MVar12 & ~E_MI_VENC_RC_MODE_MJPEGFIXQP) == E_MI_VENC_RC_MODE_H264UBR) || (MVar12 == E_MI_VENC_RC_MODE_UBR))
                                {
                                    MI_VENC_CORE_UpdateUserAttr(pstAttr_00,&pstChnRes->stUserChnAttr);
                                    uVar4 = pstChnRes->u32UbrFlag;
                                    if (-1 < (int)(uVar4 << 0x1d))
                                        uVar4 = uVar4 >> 1;
                                    pstChnRes->u32UbrFlag = uVar4 | 6;
                                }
                                if ((pstChnRes->stCtx.bByFrame == 0) && (pstChnRes->stChnAttr.stVeAttr.eType - E_MI_VENC_MODTYPE_H264E < 2))
                                    v3 = (u8 *)MI_VENC_CORE_EnableSliceIrq(VeDev,VeChn);
                                pstChnRes->u32UpdateAttrCnt = 1;
                                pstChnRes->u64SeqNum = 0;
                                pstChnRes->bAllocBuffer = 1;
                                pstChnRes->u8ParamKeepCnt = 0;
                                pstChnRes->u32ExceptionFlag = 0;
                                pstChnRes->u32RingBufTotalCount = 0;
                                pstChnRes->u32RingBufUnreadCount = 0;
                                pstChnRes->hRingPoolHandle = (MI_SYS_RINGPOOL_HANDLE)0x0;
                                CamOsMemset(&pstChnRes->stUserData,0,8);
                                CamOsMemset(&pstChnRes->stVatUserData,0,8);
                                pstChnRes->u32NextPoolMaxStrmCnt = 6;
                                pstChnRes->u32MaxStrmCnt = 6;
                                pstChnRes->u32MaxStrmCntPreload = 0xffffffff;
                                CamOsAtomicSet(&pstChnRes->StreamRefCnt,0);
                                CamOsMemset(&pstChnRes->stFLCtx,0,0xa8);
                                mi_venc_InitSw(&pstChnRes->stFps1s,0,0xf3688,MI_VENC_CORE_ReportChnFps,pstChnRes);
                                mi_venc_InitSw(&pstChnRes->stFps10s,0,0x9882f8,MI_VENC_CORE_ReportChnFps,pstChnRes);
                                _MI_VENC_InitSwGop(pstChnRes);
                                MI_VENC_DEBUG_InitBufferFullRecordList(VeDev,VeChn);
                                bVar9 = pMVar5->stExtraCaps.u8MaxCountPerChn;
                                if (pMVar5->u8MaxTaskCnt <= bVar9)
                                    bVar9 = pMVar5->u8MaxTaskCnt;
                                pstChnRes->u8MaxTaskCnt = bVar9;
                                p0 = CamOsMemAlloc((u32)pMVar5->stExtraCaps.u8MaxCountPerChn * 200);
                                pstChnRes->pstTaskInfoPool = p0;
                                CamOsMemset(p0,0,(u32)pMVar5->stExtraCaps.u8MaxCountPerChn * 200);
                                MI_VENC_CORE_EncodeSmoothWindowInit(VeDev,VeChn);
                                CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_task_info);
                                CamOsSpinInit(&pstChnRes->spinlock_of_bsp_ring_list);
                                CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_entry_jpe_drop_record);
                                CamOsMutexInit(&pstChnRes->stJpeRecordMutex);
                                CamOsAtomicSet(&pstChnRes->stAtomTaskCnt,0);
                                MI_VENC_DEBUG_InitStatTimeInfo(VeDev,VeChn);
                                MI_VENC_DEBUG_InitFlowStatTimeIntvl(VeDev,VeChn);
                                pstChnRes->bCreate = 1;
                                MI_VENC_CORE_PmTrySleep(VeDev);
                                pMVar5->pastChnRes[VeChn]->u8ChnInitCnt = pMVar5->pastChnRes[VeChn]->u8ChnInitCnt + 1;
                                goto LAB_60007b72;
                            }
                            else
                            {
                                pcVar2 = MI_SYS_Proc_FuncName();
                                v1 = 0x352;
                                MI_SYS_Proc_Print(1,1,"","\x1b[1;31m","dev%u chn%u failed to config attr, err:0x%x\n", IS_PRINT_MATCH_venc, __FILE__ ,pcVar2,v1,VeDev,VeChn,uVar4);
                            }
                        }
                        else
                        {
                            pcVar2 = MI_SYS_Proc_FuncName();
                            v1 = 0x34c;
                            MI_SYS_Proc_Print(1,1,"","\x1b[1;31m","dev%u chn%u failed to config attr, err:0x%x\n", IS_PRINT_MATCH_venc, __FILE__ ,pcVar2,v1,VeDev,VeChn,uVar4);
                        }
                        uVar4 = (*pMVar5->pstHalDevCb->DestroyInstance)(pstChnRes->hInst);
                        if (uVar4 != 0)
                            DBG_ERR(935, "Unable to destroy instance err:0x%x\n", uVar4);
                    }
                }
                else
                {
                    pvVar3 = MI_SYS_Proc_FuncName();
                    uVar13 = 0x329;
                    pcVar2 = "dev%u chn%u VerifyFps fail\n";
                    MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev%u chn%u VerifyFps fail\n", IS_PRINT_MATCH_venc, __FILE__, pvVar3, uVar13, VeDev, MVar11);
                LAB_p1: ;
                }
                MI_VENC_CORE_FreeChnResHandle(VeDev,VeChn);
                MI_VENC_CORE_DeinitDevInChannel(VeDev);
                MI_VENC_CORE_PmTrySleep(VeDev);
                CamOsTsemUp(&g_stModRes.semLock);
                v3 = (u8 *)MI_ERR_VENC_NOTREADY;
                DBG_ERR(945, "[NG] Create Encode dev%u chn%u err:0x%x\n", VeDev, VeChn, uVar4);
                goto LAB_600079ca;
            }
            else
            {
                pvVar3 = MI_SYS_Proc_FuncName();
                uVar13 = 0x2ad;
                pcVar2 = "dev%u type:%u not support av1\n";
                MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev%u type:%u not support av1\n", IS_PRINT_MATCH_venc, __FILE__, pvVar3, uVar13, VeDev, v4);
            }
        }
        else
        {
            pvVar3 = MI_SYS_Proc_FuncName();
            uVar13 = 0x2a8;
            pcVar2 = "dev%u type:%u error\n";
            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev%u type:%u error\n", IS_PRINT_MATCH_venc, __FILE__, pvVar3, uVar13, VeDev, v4);
        }
    }
    else
        DBG_ERR(673, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstAttr");
LAB_600079c8:
    v3 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
LAB_600079ca:
    return (MI_S32)v3;
}

MI_S32 MI_VENC_IMPL_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;

    MI_VENC_INFO(0x3b9, "ms[%lld] dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM || (MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(0x3bd, "dev%d chn%d invalid\n", VeDev, VeChn);
        return (MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM ? MI_ERR_VENC_INVALID_DEVID : MI_ERR_VENC_INVALID_CHNID;
    }
    if (!g_stModRes.u8InitDev[VeDev])
    {
        DBG_ERR(0x3bd, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(0x3c4, "dev%u is not created.\n", VeDev);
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

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_BOOL bVar1;
    MI_VENC_CORE_DevRes_t *pMVar2;
    MI_S32 MVar4;
    MS_S32 MVar5;
    MI_U8 *pMVar6;
    MI_VENC_CORE_ChnRes_t *pMVar7;
    struct MI_VENC_CORE_ChnRes_s *pMVar8;
    int iVar9;
    CamOsTsem_t *p0;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar10;
    MI_VENC_RecvPicParam_t stRecvPicParam;

    pMVar2 = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (pMVar2 == NULL)
    {
        DBG_ERR(1001, "dev%u is not created.\n", VeDev);
    }
    else
    {
        CamOsTsemDown(&g_stModRes.semLock);
        pMVar7 = pMVar2->pastChnRes[VeChn];
        if (pMVar7 == NULL)
        {
            DBG_ERR(1008, "chn%u is released.\n", VeChn);
        }
        else
        {
            if (pMVar7->u8ChnInitCnt != 0)
            {
                /* the last user keeps its count until the channel is gone, so that a failed call can be repeated */
                if (pMVar7->u8ChnInitCnt > 1)
                {
                    pMVar7->u8ChnInitCnt--;
                    CamOsTsemUp(&g_stModRes.semLock);
                    return MI_ERR_VENC_EXIST;
                }
                CamOsTsemUp(&g_stModRes.semLock);
                pMVar7 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
                if ((pMVar7 == NULL) || (pMVar7->bCreate == 0))
                {
                    DBG_WRN(1033, "dev%u chn%u pstChnRes:%p is not created\n", VeDev, VeChn, pMVar7);
                    return MI_ERR_VENC_UNEXIST;
                }
                bVar1 = 0;
                if (pMVar7->bStart != 1)
                {
                LAB_600051d8:
                    p0 = &pMVar7->semLock;
                    CamOsTsemDown(p0);
                    MI_VENC_CORE_PmTryWake(VeDev);
                    iVar9 = CamOsAtomicRead(&pMVar7->StreamRefCnt);
                    if (iVar9 != 0)
                        DBG_WRN(1068, "dev%u chn%u destory with unrelease stream%d\n", VeDev, VeChn, iVar9);
                    pMVar10 = pMVar7->pstDevRes->pstHalDevCb;
                    if (pMVar10 == NULL)
                    {
                        DBG_ERR(1072, "%s null ptr\n", "pstHalDevCb");
                        return MI_ERR_VENC_NULL_PTR;
                    }
                    pMVar8 = pMVar7->pstNextChnRes;
                    if (pMVar8 != NULL)
                    {
                        CamOsTsemDown(&pMVar8->semLock);
                        pMVar7->pstNextChnRes = NULL;
                        pMVar8->pstPrevChnRes = NULL;
                        if (pMVar10->SetBindNextInst != NULL)
                            (*pMVar10->SetBindNextInst)(pMVar7->hInst,0,pMVar8->hInst);
                        CamOsTsemUp(&pMVar8->semLock);
                        DBG_WRN(1085, "dev%u chn%u need unbind next dev%u chn%u before destroy, please call MI_SYS_UnBindChnPort first!\n", pMVar7->pstDevRes->u32DevId, pMVar7->u32ChnId, pMVar8->pstDevRes->u32DevId, pMVar8->u32ChnId);
                    }
                    pMVar8 = pMVar7->pstPrevChnRes;
                    if (pMVar8 != NULL)
                    {
                        CamOsTsemDown(&pMVar8->semLock);
                        pMVar7->pstPrevChnRes = NULL;
                        pMVar8->pstNextChnRes = NULL;
                        if (pMVar10->SetBindNextInst != NULL)
                            (*pMVar10->SetBindNextInst)(pMVar8->hInst,0,pMVar7->hInst);
                        CamOsTsemUp(&pMVar8->semLock);
                        DBG_WRN(1100, "dev%u chn%u need unbind prev dev%u chn%u before destroy, please call MI_SYS_UnBindChnPort first!\n", pMVar7->pstDevRes->u32DevId, pMVar7->u32ChnId, pMVar8->pstDevRes->u32DevId, pMVar8->u32ChnId);
                    }
                    if (((int)(pMVar7->u32UbrFlag << 0x1e) < 0) && (g_stVencUserCb.OnVencUserRcDeinit != NULL))
                        (*g_stVencUserCb.OnVencUserRcDeinit)(VeDev,VeChn);
                    MVar5 = (*pMVar7->pstDevRes->pstHalDevCb->DestroyInstance)(pMVar7->hInst);
                    if (MVar5 == 0)
                    {
                        if (pMVar7->pstDebugProcSet != NULL)
                            CamOsMemRelease(pMVar7->pstDebugProcSet);
                        pMVar6 = pMVar7->stUserData.pu8Data;
                        if (pMVar6 != NULL)
                            CamOsMemRelease(pMVar6);
                        pMVar6 = pMVar7->stVatUserData.pu8Data;
                        if (pMVar6 != NULL)
                            CamOsMemRelease(pMVar6);
                        MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(VeDev,VeChn);
                        MI_VENC_CORE_FreeCustMap(VeDev,VeChn);
                        MI_VENC_CORE_EncodeTimeDeinit(VeDev,VeChn);
                        CamOsMemRelease(pMVar7->pstTaskInfoPool);
                        MI_VENC_CORE_FreeChnMemory(VeDev,VeChn);
                        MI_VENC_CORE_FreeRingPool(VeDev,VeChn);
                        MI_VENC_CORE_ReleaseJpeDropRecord(pMVar7);
                        CamOsSpinDeinit(&pMVar7->spinlock_of_bsp_ring_list);
                        CAM_OS_LIST_DEL(&pMVar7->list_entry_jpe_drop_record);
                        CamOsMutexDestroy(&pMVar7->stJpeRecordMutex);
                        MI_VENC_CORE_ResetChnRes(VeDev,VeChn);
                        CamOsTsemUp(p0);
                        MI_VENC_CORE_FreeChnResHandle(VeDev,VeChn);
                        MI_VENC_CORE_DeinitDevInChannel(VeDev);
                        MI_VENC_CORE_PmTrySleep(VeDev);
                        return 0;
                    }
                    DBG_ERR(1116, "Unable to destroy dev%u chn%u instance err:0x%x\n", VeDev, VeChn, MVar5);
                    if (bVar1)
                    {
                        CamOsTsemUp(p0);
                        stRecvPicParam.s32RecvPicNum = 0;
                        MI_VENC_IMPL_StartRecvPicEx(VeDev,VeChn,&stRecvPicParam);
                        CamOsTsemDown(p0);
                    }
                    DBG_ERR(1169, "Unable to stop dev%u chn%u err:0x%x\n", VeDev, VeChn, MVar5);
                    CamOsTsemUp(p0);
                    MI_VENC_CORE_PmTrySleep(VeDev);
                    return MI_ERR_VENC_CHN_NOT_STOPPED;
                }
                iVar9 = 0x65;
                do
                {
                    MVar4 = MI_VENC_IMPL_StopRecvPic(VeDev,VeChn);
                    if (MVar4 != MI_ERR_VENC_BUSY)
                    {
                        if (MVar4 == 0)
                        {
                            bVar1 = 1;
                            goto LAB_600051d8;
                        }
                        break;
                    }
                    CamOsMsSleepInterruptible(10);
                    iVar9 = iVar9 + -1;
                } while (iVar9 != 0);
                DBG_ERR(1055, "dev%u chn%u stop err:0x%x\n", VeDev, VeChn, MVar4);
                return MVar4;
            }
            VeChn = VeDev;
            DBG_ERR(1016, "dev%u is not created.\n", VeChn);
        }
        CamOsTsemUp(&g_stModRes.semLock);
    }
    return MI_ERR_VENC_UNEXIST;
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S16 MVar1;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    MI_SYS_RINGPOOL_HANDLE pvVar4;
    MI_S32 MVar5;
    u32 v2;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if ((u32)VeDev < 10)
    {
        if ((u32)VeChn < 0x40)
        {
            pMVar3 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
            if ((pMVar3 == NULL) || (pMVar3->bCreate == 0))
            {
                v2 = MI_ERR_VENC_UNEXIST;
                DBG_WRN(1189, "dev%u chn%u is not created.\n", VeDev, VeChn);
            }
            else
            {
                CamOsTsemDown(&pMVar3->semLock);
                if (pMVar3->bStart == 0)
                {
                    MI_VENC_CORE_ReleaseRingPoolRecords(VeDev,VeChn);
                    pvVar4 = pMVar3->htmpRingPoolHandle;
                    if (pvVar4 == (MI_SYS_RINGPOOL_HANDLE)0x0)
                    {
                        v2 = 0;
                    }
                    else
                    {
                        MVar1 = (MI_S16)pMVar3->u32ChnId;
                        while (MVar5 = g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordTimeout (pvVar4,MVar1,&stRingPoolRecord,1,0), MVar5 == 0)
                        {
                            g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord (pMVar3->htmpRingPoolHandle,(MI_S16)pMVar3->u32ChnId,0);
                            MVar1 = (MI_S16)pMVar3->u32ChnId;
                            pvVar4 = pMVar3->htmpRingPoolHandle;
                        }
                        v2 = 0;
                        if (pMVar3->b2PoolExistandSwitchedto2nd != 0)
                        {
                            v2 = g_mi_sys_internal_apis.mi_sys_RingPool_Destroy (pMVar3->pstDevRes->hMiDev,(MI_S16)pMVar3->u32ChnId, pMVar3->htmpRingPoolHandle);
                            if (v2 != 0)
                                DBG_ERR(1221, "mi_sys_RingPool_Destroy error %x\n", v2);
                            pMVar3->htmpRingPoolHandle = (MI_SYS_RINGPOOL_HANDLE)0x0;
                            pMVar3->b2PoolExistandSwitchedto2nd = 0;
                        }
                    }
                }
                else
                {
                    v2 = MI_ERR_VENC_UNDEFINED;
                    DBG_ERR(1197, "dev%u chn%u is started, please stop firstly\n", VeDev, VeChn);
                }
                CamOsTsemUp(&pMVar3->semLock);
            }
        }
        else
        {
            v2 = MI_ERR_VENC_INVALID_CHNID;
            DBG_ERR(1184, "chn%u invalid\n", VeChn);
        }
    }
    else
    {
        v2 = MI_ERR_VENC_INVALID_DEVID;
        DBG_ERR(1183, "dev%d invalid\n", VeDev);
    }
    return v2;
}

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_RecvPicParam_t stRecvPicParam;

    stRecvPicParam.s32RecvPicNum = 0;
    return MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &stRecvPicParam);
}

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_BOOL bVar1;
    MI_BOOL MVar2;
    void *pvVar3;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    int iVar4;
    MI_VENC_RcMode_e MVar7;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar8;
    u32 uVar9;
    CamOsTsem_t *p0;
    u64 uVar10;
    u64 uVar11;

    if (((9 < (u32)VeDev) || (0x3f < (u32)VeChn)) || (pstRecvParam == NULL) )
    {
        DBG_ERR(1257, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstRecvParam");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstRecvParam->s32RecvPicNum < 0)
    {
        DBG_ERR(1261, "dev%u chn%u s32RecvPicNum %d is illegal.\n", VeDev, VeChn, (char *)pstRecvParam->s32RecvPicNum);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((pstChnRes == NULL) || (pstChnRes->bCreate == 0))
    {
        DBG_WRN(1268, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_CORE_PmTryWake(VeDev);
    pMVar8 = pstChnRes->pstDevRes->pstHalDevCb;
    if (pMVar8 == NULL)
    {
        DBG_ERR(1275, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_START_TO_START);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_START);
    if (pstChnRes->pstDevRes != NULL)
        CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
    p0 = &pstChnRes->semLock;
    CamOsTsemDown(p0);
    if (pstChnRes->bStart == 1)
    {
        if (pstChnRes->u32ReceiveFrameCnt == 0)
        {
            if (pstRecvParam->s32RecvPicNum == 0)
            {
                pstChnRes->bUseReceiveFrameCnt = 0;
                DBG_WRN(1300, "dev%u chn%u is already started.\n", VeDev, VeChn);
                uVar9 = 0;
                goto LAB_6000471e;
            }
            pstChnRes->u32ReceiveFrameCnt = pstRecvParam->s32RecvPicNum;
            pstChnRes->bUseReceiveFrameCnt = 1;
        }
        else
            DBG_WRN(1290, "dev%u chn%u still need receive %d frame.\n", VeDev, VeChn, pstChnRes->u32ReceiveFrameCnt);
        uVar9 = 0;
        goto LAB_6000471e;
    }
    if ((pstChnRes->pstDevRes != NULL) && (MVar2 = MI_VENC_CORE_IsMiTimeout(pstChnRes->pstDevRes->u32DevId), MVar2 != 0))
    {
        CamOsTsemUp(p0);
        if (pstChnRes->pstDevRes != NULL)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
        uVar10 = CamOsGetTimeInMs();
        pvVar3 = _CamOsConditionTokenAlloc(&pstChnRes->pstDevRes->MiTimeoutWaitqueue);
        uVar9 = 10000;
        do
        {
            if ((pstChnRes->pstDevRes->bWaitBigReset == 0) || (iVar4 = _CamOsConditionTokenTimedWait(pvVar3,uVar9), iVar4 != 0))
                break;
            uVar11 = CamOsGetTimeInMs();
            uVar9 = ((int)uVar10 + 10000) - (int)uVar11;
        } while (uVar9 < 0x2711);
        _CamOsConditionTokenFree(&pstChnRes->pstDevRes->MiTimeoutWaitqueue,pvVar3);
        if (pstChnRes->pstDevRes != NULL)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(p0);
        MVar2 = MI_VENC_CORE_IsMiTimeout(pstChnRes->pstDevRes->u32DevId);
        if (MVar2 != 0)
            DBG_ERR(1319, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
    }
    if (pstChnRes->bAllocBuffer == 1)
    {
        MVar2 = MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId);
        if ((MVar2 != 0) && (pMVar8->SetRecRefRing != NULL) )
            (*pMVar8->SetRecRefRing)(pstChnRes->hInst,(MI_BOOL)g_stMiVencModParam.use_ring_ref);
        uVar9 = MI_VENC_CORE_AllocChnMemory(VeDev,VeChn,pstChnRes);
        if (uVar9 != 0)
        {
            DBG_ERR(1336, "dev%u chn%u alloc internal err:0x%x\n", VeDev, VeChn, uVar9);
            goto LAB_6000471e;
        }
        MVar2 = MI_VENC_CORE_IsJpegDevice(VeDev);
        if ((MVar2 == 0) || (pstChnRes->pstDevRes->stExtraCaps.bBspRingSupport == 0))
        {
            MVar2 = 0;
        }
        else
            MVar2 = 1;
        pstChnRes->pstDevRes->bBspRingEnable = MVar2;
        uVar9 = MI_VENC_CORE_CreateRingPool(VeDev,VeChn);
        if (uVar9 == 0)
        {
            uVar9 = MI_VENC_CORE_ConfigInstance(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId,&pstChnRes->stChnAttr);
            if (uVar9 == 0)
            {
                MVar7 = pstChnRes->stChnAttr.stRcAttr.eRcMode;
                if (((MVar7 & ~E_MI_VENC_RC_MODE_MJPEGFIXQP) == E_MI_VENC_RC_MODE_H264UBR) || (MVar7 == E_MI_VENC_RC_MODE_UBR))
                    MI_VENC_CORE_ExecUserRcFunc(VeDev,VeChn,pstChnRes);
                pstChnRes->bAllocBuffer = 0;
                bVar1 = 1;
                goto LAB_600049d0;
            }
            DBG_ERR(1361, "dev%u chn%u ConfigInstance err:0x%x\n", VeDev, VeChn, uVar9);
        }
        else
        {
            DBG_ERR(1354, "dev%u chn%u CreateRingPool err:0x%x\n", VeDev, VeChn, uVar9);
        }
    }
    else
    {
        bVar1 = 0;
    LAB_600049d0:
        pstChnRes->bStart = 1;
        pstChnRes->u32SetParam = pstChnRes->u32SetParam | 1;
        uVar9 = MI_VENC_CORE_SetDynamicAttr(VeDev,VeChn);
        if (uVar9 == 0)
        {
            pstChnRes->bStreamOn = 1;
            if ((pstChnRes->pstDevRes != NULL) && (pstChnRes->pstDevRes->hMiDev != (MI_SYS_DRV_HANDLE)0x0))
                MI_VENC_CORE_EnableChannel(VeDev,VeChn);
            if (pstChnRes->bBind == 0)
            {
                pstChnRes->bBind = 1;
                pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                MI_VENC_CORE_SetInputPortBufExtConf(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId,E_MI_SYS_BIND_TYPE_FRAME_BASE) ;
            }
            pstChnRes->bStart = 1;
            pstChnRes->bUseReceiveFrameCnt = pstRecvParam->s32RecvPicNum != 0;
            pstChnRes->u32ReceiveFrameCnt = pstRecvParam->s32RecvPicNum;
            CamOsTimerInit(&pstChnRes->monitor_timer);
            CamOsTimerAdd(&pstChnRes->monitor_timer,0x3c,pstChnRes->pstDevRes, MI_VENC_CORE_WorkerThreadTimeoutMonitor);
            MI_VENC_INFO(1422, "ms[%lld] ports enable dev%u chn%u\n", mi_sys_get_boot_time_in_ns() / 1000000, VeDev, VeChn);
            goto LAB_6000471e;
        }
        DBG_ERR(1387, "dev%u chn%u STREAM_ON err:0x%x\n", VeDev, VeChn, uVar9);
        pstChnRes->bStart = 0;
        pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffffe;
        if (!bVar1)
            goto LAB_6000471e;
    }
    MI_VENC_CORE_FreeChnMemory(VeDev,VeChn);
    MI_VENC_CORE_FreeRingPool(VeDev,VeChn);
LAB_6000471e:
    CamOsTsemUp(p0);
    if (pstChnRes->pstDevRes != NULL)
        CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId,E_MI_VENC_FLOW_ID_START);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId,E_MI_VENC_FLOW_ID_START_TO_STOP);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return uVar9;
}

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    mi_sys_ChnBufInfo_t stChnBufInfo;
    MI_U32 u32WaitMs = 0;
    MI_U32 u32Remain;
    MI_U32 u32Index;
    MI_S32 s32Ret;
    u64 u64StartMs;
    void *pToken;

    if ((u32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(1458, "dev%d invalid\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((u32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(1459, "chn%u invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (pstChnRes == NULL || !pstChnRes->bCreate)
    {
        DBG_WRN(1464, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    if (!pstChnRes->bStart)
        return MI_SUCCESS;
    MI_VENC_CORE_PmTryWake(VeDev);
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (pstHalDevCb == NULL)
    {
        DBG_ERR(1476, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_START_TO_STOP);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP_TO_STOP);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev, VeChn, E_MI_VENC_FLOW_ID_STOP);
    if (pstChnRes->pstDevRes == NULL || pstChnRes->pstDevRes->hMiDev == NULL)
        goto input_empty;
    MI_VENC_CORE_DisableChannel(VeDev, VeChn);
    if (MI_VENC_CORE_IsH26xDevice(VeDev) && pstHalDevCb->SetHskMode && pstChnRes->pstDevRes->u64SclRingChnBitmap == 0)
        pstHalDevCb->SetHskMode(VeDev, 0);
    while (1)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, (MI_U16)VeChn, 0, &stChnBufInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1504, "dev%u chn%u get ChnBufInfo err:0x%x\n", VeDev, VeChn, s32Ret);
            MI_VENC_CORE_PmTrySleep(VeDev);
            return MI_ERR_VENC_NOTREADY;
        }
        MI_VENC_INFO(1509, "ms[%lld] au16InputPortBufPendingCnt[%u] StreamRefCnt:%u stAtomTaskCnt:%u bQuit:%u\n", MI_VENC_BOOT_TIME_MS(),
                     stChnBufInfo.au16InputPortBufPendingCnt[0], CamOsAtomicRead(&pstChnRes->StreamRefCnt), CamOsAtomicRead(&pstChnRes->stAtomTaskCnt), g_stModRes.bQuit);
        if (CamOsAtomicRead(&pstChnRes->StreamRefCnt) > 0 || stChnBufInfo.au16InputPortBufPendingCnt[0] || CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
        {
            if (!g_stModRes.bQuit)
            {
                MI_VENC_CORE_PmTrySleep(VeDev);
                return MI_ERR_VENC_BUSY;
            }
            u32WaitMs += 100;
            CamOsMsSleepInterruptible(100);
            if (u32WaitMs < 1000)
                continue;
            MI_VENC_INFO(1531, "ms[%lld] au16InputPortBufPendingCnt[%u] StreamRefCnt:%u stAtomTaskCnt:%u\n", MI_VENC_BOOT_TIME_MS(),
                         stChnBufInfo.au16InputPortBufPendingCnt[0], CamOsAtomicRead(&pstChnRes->StreamRefCnt), CamOsAtomicRead(&pstChnRes->stAtomTaskCnt));
        }
    input_empty:
        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);
        s32Ret = MI_SUCCESS;
        if (pstChnRes->u32SetParam & 0x80)
        {
            for (u32Index = 0; u32Index < 16; u32Index++)
                s32Ret = MI_VENC_CORE_SetRoiCfg(pstChnRes, u32Index);
            pstChnRes->u32SetParam &= ~0x80;
        }
        if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) == 0)
            break;
        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
    }
    if (pstChnRes->pstDevRes && MI_VENC_CORE_IsMiTimeout(pstChnRes->pstDevRes->u32DevId))
    {
        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
        u64StartMs = CamOsGetTimeInMs();
        pToken = _CamOsConditionTokenAlloc(&pstChnRes->pstDevRes->MiTimeoutWaitqueue);
        u32Remain = 10000;
        while (pstChnRes->pstDevRes->bWaitBigReset && _CamOsConditionTokenTimedWait(pToken, u32Remain) == 0)
        {
            u32Remain = (u32)u64StartMs + 10000 - (u32)CamOsGetTimeInMs();
            if (u32Remain > 10000)
                break;
        }
        _CamOsConditionTokenFree(&pstChnRes->pstDevRes->MiTimeoutWaitqueue, pToken);
        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);
        if (MI_VENC_CORE_IsMiTimeout(pstChnRes->pstDevRes->u32DevId))
            DBG_ERR(1578, "dev%u chn%u wait event timeout\n", VeDev, VeChn);
    }
    if (pstHalDevCb->StreamOff)
        s32Ret = pstHalDevCb->StreamOff(pstChnRes->hInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1590, "dev%u chn%u stream off err:0x%x\n", VeDev, VeChn, s32Ret);
    }
    else
    {
        pstChnRes->bStreamOn = FALSE;
        MI_VENC_INFO(1596, "ms[%lld] ports disabled dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn);
        pstChnRes->bStart = FALSE;
        pstChnRes->bUseReceiveFrameCnt = FALSE;
        pstChnRes->u32ReceiveFrameCnt = 0;
        pstChnRes->pstDevRes->u64VencIfcRingChnBitmap &= ~(1 << VeChn);
        CamOsTimerDeleteSync(&pstChnRes->monitor_timer);
        CamOsTimerDeinit(&pstChnRes->monitor_timer);
    }
    CamOsTsemUp(&pstChnRes->semLock);
    if (pstChnRes->pstDevRes)
        CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
    if (pstChnRes->bStart == TRUE)
        MI_VENC_CORE_EnableChannel(VeDev, VeChn);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_STOP);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_CORE_PmTrySleep(VeDev);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S16 MVar1;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    MI_SYS_RINGPOOL_HANDLE pvVar5;
    u32 uVar6;
    MI_S32 MVar7;
    MI_U32 u321stRingBufUnreadCount;
    MI_U32 u32CurRingBufUnreadCount;
    mi_sys_ChnBufInfo_t stChnBufInfo;

    u321stRingBufUnreadCount = 0;
    u32CurRingBufUnreadCount = 0;
    if (((9 < (u32)VeDev) || (0x3f < (u32)VeChn)) || (pstStat == NULL))
    {
        DBG_ERR(1633, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStat");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pMVar3 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((pMVar3 == NULL) || (pMVar3->bCreate == 0))
    {
        DBG_WRN(1638, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_QUERY_TO_QUERY);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_QUERY);
    CamOsTsemDown(&pMVar3->semLock);
    if (pMVar3->hRingPoolHandle == (MI_SYS_RINGPOOL_HANDLE)0x0)
    {
        DBG_ERR(1650, "dev%u chn%u ring pool handle is NULL\n", VeDev, VeChn);
    }
    else
    {
        MVar7 = g_mi_sys_internal_apis.mi_sys_GetChnBufInfo (pMVar3->pstDevRes->hMiDev,(MI_U16)VeChn,0,&stChnBufInfo);
        if (MVar7 == 0)
        {
            if ((pMVar3->b2PoolExistandSwitchedto2nd != 0) && (pMVar3->htmpRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0))
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum (pMVar3->htmpRingPoolHandle,(MI_S16)pMVar3->u32ChnId,0, &u321stRingBufUnreadCount);
            if (pMVar3->hRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0)
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum (pMVar3->hRingPoolHandle,(MI_S16)pMVar3->u32ChnId,0,&u32CurRingBufUnreadCount);
            pstStat->u32LeftStreamFrames = u321stRingBufUnreadCount + u32CurRingBufUnreadCount;
            pstStat->u32LeftPics = (u32)stChnBufInfo.au16InputPortBufPendingCnt[0];
            if (u321stRingBufUnreadCount == 0)
            {
                if (u32CurRingBufUnreadCount != 0)
                {
                    MVar1 = (MI_S16)pMVar3->u32ChnId;
                    pvVar5 = pMVar3->hRingPoolHandle;
                    goto LAB_6000566a;
                }
                pstStat->u32CurPacks = 0;
            }
            else
            {
                MVar1 = (MI_S16)pMVar3->u32ChnId;
                pvVar5 = pMVar3->htmpRingPoolHandle;
            LAB_6000566a:
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetHeadRecordTotalNum (pvVar5,MVar1,0,&pstStat->u32CurPacks);
            }
            pstStat->u32LeftRecvPics = 0;
            pstStat->u32LeftEncPics = 0;
            pstStat->u32LeftStreamBytes = pMVar3->u32LeftStreamBytes;
            uVar6 = ((u32)(pstStat->u32LeftStreamFrames * pMVar3->stCtx.u32SrcFrmRateDen * 1000) / (u32)(pMVar3->stCtx.u32SrcFrmRateNum));
            pstStat->u32LeftStreamMillisec = uVar6;
            pstStat->u32FrmRateNum = (int)((u32)pMVar3->stStat1s.u16FpsFrac * 0x10001) / 100 + (u32)pMVar3->stStat1s.u16Fps * 0x10001;
            pstStat->u32FrmRateDen = 0x10001;
            pstStat->u32BitRate = pMVar3->stStat1s.u32Kbps;
            pMVar3->u32QueryCnt = pMVar3->u32QueryCnt + 1;
            MVar7 = 0;
            goto LAB_600055d6;
        }
        DBG_ERR(1658, "dev%u chn%u unable to get ChnBufInfo\n", VeDev, VeChn);
    }
    MVar7 = MI_ERR_VENC_NOTREADY;
LAB_600055d6:
    CamOsTsemUp(&pMVar3->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pMVar3->pstDevRes->u32DevId,pMVar3->u32ChnId,E_MI_VENC_FLOW_ID_QUERY);
    return MVar7;
}

static void _MI_VENC_IMPL_CheckValidQp(char *ps8MaxQpType, char *ps8MinQpType, uint32 *pu32MaxQpValue, uint32 *pu32MinQpValue)
{
    if (*pu32MaxQpValue < MI_VENC_MIN_QP || *pu32MaxQpValue > MI_VENC_MAX_QP)
    {
        DBG_WRN(0x6c3, "%s:%u outof boundray, modified to %u\n", ps8MaxQpType, *pu32MaxQpValue, MI_VENC_MAX_QP);
        *pu32MaxQpValue = MI_VENC_MAX_QP;
    }
    if (*pu32MinQpValue < MI_VENC_MIN_QP || *pu32MinQpValue > MI_VENC_MAX_QP)
    {
        DBG_WRN(0x6c8, "%s:%u boundray, modified to %u\n", ps8MinQpType, *pu32MinQpValue, MI_VENC_MIN_QP);
        *pu32MinQpValue = MI_VENC_MIN_QP;
    }
}

MI_S32 _MI_VENC_IMPL_SetParamRcAdvance(MI_VENC_CORE_ChnRes_t *pstChnRes, void *pstParams)
{
    u8 bVar1;
    u32 uVar4;
    uint32 uVar5;
    char *p4;
    int iVar11;
    MI_VENC_RcParam_t *pstRcParam = pstParams;

    if (pstChnRes->bBlockRcParam != 0)
    {
        CamOsPrintf("[%s %d]blocked set rc advance\n", __FUNCTION__, 0x6d5);
        return 0;
    }
    switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
            _MI_VENC_IMPL_CheckValidQp("maxQp","minQp",(uint32 *)&pstRcParam->stParamCbr, &pstRcParam->stParamCbr.u32MinQp);
            _MI_VENC_IMPL_CheckValidQp("maxIQp","minIQp",&pstRcParam->stParamCbr.u32MaxIQp, &pstRcParam->stParamCbr.u32MinIQp);
            uVar4 = pstRcParam->stParamCbr.u32MaxQp;
            if (((uVar4 < pstRcParam->stParamCbr.u32MinQp) || (pstRcParam->stParamCbr.u32MaxIQp < pstRcParam->stParamCbr.u32MinIQp)) || ((100 < pstRcParam->stParamCbr.u32MaxIPProp || ((0xfffffff < pstRcParam->stParamCbr.u32MaxISize || (0xfffffff < pstRcParam->stParamCbr.u32MaxPSize))))))
            {
                p4 = "Cbr err advance param, maxQp %u minQp %u maxIQp %u minIQp %u, maxIPProp %u maxISize %u minISize %u\n" ;
                DBG_ERR(1765, p4, (char *)pstRcParam->stParamCbr.u32MaxQp, pstRcParam->stParamCbr.u32MinQp, pstRcParam->stParamCbr.u32MaxIQp, pstRcParam->stParamCbr.u32MinIQp, pstRcParam->stParamCbr.u32MaxIPProp, pstRcParam->stParamCbr.u32MaxISize, pstRcParam->stParamCbr.u32MaxPSize);
                goto LAB_600058d0;
            }
            pstChnRes->stVencRcParam.u8MaxPQp = (uint8)uVar4;
            pstChnRes->stVencRcParam.u8MinPQp = (uint8)pstRcParam->stParamCbr.u32MinQp;
            pstChnRes->stVencRcParam.s8IQPDelta = (int8)pstRcParam->stParamCbr.s32IPQPDelta;
            pstChnRes->stVencRcParam.u8MaxIQp = (uint8)pstRcParam->stParamCbr.u32MaxIQp;
            pstChnRes->stVencRcParam.u8MinIQp = (uint8)pstRcParam->stParamCbr.u32MinIQp;
            pstChnRes->stVencRcParam.u16MaxIPProp = (uint16)pstRcParam->stParamCbr.u32MaxIPProp;
            pstChnRes->stVencRcParam.u32MaxISize = pstRcParam->stParamCbr.u32MaxISize;
            uVar5 = pstRcParam->stParamCbr.u32MaxPSize;
            goto LAB_60005836;
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
            _MI_VENC_IMPL_CheckValidQp("maxIQp","minIQp",&pstRcParam->stParamCbr.u32MinIQp, &pstRcParam->stParamCbr.u32MaxIPProp);
            _MI_VENC_IMPL_CheckValidQp("maxQp","minQp",(uint32 *)&pstRcParam->stParamCbr, &pstRcParam->stParamCbr.u32MinQp);
            if (((((pstRcParam->stParamCbr.u32MinIQp < pstRcParam->stParamCbr.u32MaxIPProp ) || (uVar4 = pstRcParam->stParamCbr.u32MaxQp, uVar4 < pstRcParam->stParamCbr.u32MinQp)) || (100 < pstRcParam->stParamCbr.u32MaxISize)) || ((0xfffffff < pstRcParam->stParamCbr.u32MaxPSize || (0xfffffff < pstRcParam->stParamVBR.u32MaxPSize)))) || (0x32 < pstRcParam->stParamCbr.u32MaxIQp - 0x32U))
            {
                DBG_ERR(1793, "Vbr err advance param, maxIQP %u, MinIQP %u, changPos %u, u32MaxIPProp %u, maxISize %u, MaxPSize %u\n", pstRcParam->stParamCbr.u32MinIQp, pstRcParam->stParamCbr.u32MaxIPProp, pstRcParam->stParamCbr.u32MaxIQp, pstRcParam->stParamCbr.u32MaxISize, pstRcParam->stParamCbr.u32MaxPSize, pstRcParam->stParamVBR.u32MaxPSize);
                goto LAB_600058d0;
            }
            pstChnRes->stVencRcParam.u8MaxPQp = (uint8)uVar4;
            pstChnRes->stVencRcParam.u8MinPQp = (uint8)pstRcParam->stParamCbr.u32MinQp;
            pstChnRes->stVencRcParam.s8IQPDelta = (int8)pstRcParam->stParamCbr.s32IPQPDelta;
            pstChnRes->stVencRcParam.u8ChangePos = (uint8)pstRcParam->stParamCbr.u32MaxIQp;
            pstChnRes->stVencRcParam.u8MaxIQp = (uint8)pstRcParam->stParamCbr.u32MinIQp;
            pstChnRes->stVencRcParam.u8MinIQp = (uint8)pstRcParam->stParamCbr.u32MaxIPProp;
            pstChnRes->stVencRcParam.u16MaxIPProp = (uint16)pstRcParam->stParamCbr.u32MaxISize;
            pstChnRes->stVencRcParam.u32MaxISize = pstRcParam->stParamCbr.u32MaxPSize;
            uVar5 = pstRcParam->stParamVBR.u32MaxPSize;
        LAB_60005836:
            pstChnRes->stVencRcParam.u32MaxPSize = uVar5;
            break;
        default:
            DBG_ERR(1917, "unknow rcMode 0x%x\n", pstChnRes->stChnAttr.stRcAttr.eRcMode);
            goto LAB_600058d0;
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
            _MI_VENC_IMPL_CheckValidQp("maxIQp","minIQp",&pstRcParam->stParamCbr.u32MinIQp, &pstRcParam->stParamCbr.u32MaxIPProp);
            _MI_VENC_IMPL_CheckValidQp("maxQp","minQp",(uint32 *)&pstRcParam->stParamCbr, &pstRcParam->stParamCbr.u32MinQp);
            if ((((pstRcParam->stParamCbr.u32MinIQp < pstRcParam->stParamCbr.u32MaxIPProp) || (uVar4 = pstRcParam->stParamCbr.u32MaxQp, uVar4 < pstRcParam->stParamCbr.u32MinQp)) || (100 < pstRcParam->stParamCbr.u32MaxISize)) || (((0xfffffff < pstRcParam->stParamCbr.u32MaxPSize || (0xfffffff < pstRcParam->stParamVBR.u32MaxPSize)) || ((0x32 < pstRcParam->stParamCbr.u32MaxIQp - 0x32 || ((0x5f < pstRcParam->stParamAvbr.u32MinStillPercent - 5 || (0x50 < pstRcParam->stParamAvbr.u32MotionSensitivity - 0x14U))))))))
            {
                DBG_ERR(1824, "Avbr err advance param, MaxIQP %u, MinIQP %u, changPos %u, u32MaxIPProp %u, u32MaxISize %u, u32MaxPSize %u, u32MinStillPercent %u, u32MotionSensitivity %u\n", pstRcParam->stParamCbr.u32MinIQp, pstRcParam->stParamCbr.u32MaxIPProp, pstRcParam->stParamCbr.u32MaxIQp, pstRcParam->stParamCbr.u32MaxISize, pstRcParam->stParamCbr.u32MaxPSize, pstRcParam->stParamVBR.u32MaxPSize, pstRcParam->stParamAvbr.u32MinStillPercent, pstRcParam->stParamAvbr.u32MotionSensitivity);
                goto LAB_600058d0;
            }
            pstChnRes->stVencRcParam.u8MaxPQp = (uint8)uVar4;
            pstChnRes->stVencRcParam.u8MinPQp = (uint8)pstRcParam->stParamCbr.u32MinQp;
            pstChnRes->stVencRcParam.s8IQPDelta = (int8)pstRcParam->stParamCbr.s32IPQPDelta;
            pstChnRes->stVencRcParam.u8ChangePos = (uint8)pstRcParam->stParamCbr.u32MaxIQp;
            pstChnRes->stVencRcParam.u8MaxIQp = (uint8)pstRcParam->stParamCbr.u32MinIQp;
            pstChnRes->stVencRcParam.u8MinIQp = (uint8)pstRcParam->stParamCbr.u32MaxIPProp;
            pstChnRes->stVencRcParam.u16MaxIPProp = (uint16)pstRcParam->stParamCbr.u32MaxISize;
            pstChnRes->stVencRcParam.u32MaxISize = pstRcParam->stParamCbr.u32MaxPSize;
            pstChnRes->stVencRcParam.u32MaxPSize = pstRcParam->stParamVBR.u32MaxPSize;
            pstChnRes->stVencRcParam.u8MinStillPercent = (uint8)pstRcParam->stParamAvbr.u32MinStillPercent;
            pstChnRes->stVencRcParam.u8MaxStillQp = (uint8)pstRcParam->stParamAvbr.u32MaxStillQp;
            pstChnRes->stVencRcParam.u8MotionSensitivity = (uint8)pstRcParam->stParamAvbr.u32MotionSensitivity;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor = (uint8)pstRcParam->stParamCbr.u32MaxQp;
            uVar4 = pstRcParam->stParamCbr.u32MaxQp;
            if ((0x62 < uVar4 - 1U) || (uVar4 < pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor))
            {
                DBG_WRN(1877, "maxqp %u is invalid, set %d instead\n", pstRcParam->stParamCbr.u32MaxQp, 99);
                pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor = 'c';
            }
            bVar1 = *(u8 *)((int)&pstRcParam->stParamCbr + 4);
            pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor = bVar1;
            if ((0x62 < pstRcParam->stParamCbr.u32MinQp - 1U) || (pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor < bVar1))
            {
                DBG_WRN(1884, "minqp %d is invalid, set %d instead\n", pstRcParam->stParamCbr.u32MinQp, 1);
                pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor = 1;
            }
            break;
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor = (uint8)pstRcParam->stParamCbr.u32MaxQp;
            uVar4 = pstRcParam->stParamCbr.u32MaxQp;
            if ((0x62 < uVar4 - 1U) || (uVar4 < pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor))
            {
                DBG_WRN(1897, "maxqp %u is invalid, set %d instead\n", pstRcParam->stParamCbr.u32MaxQp, 99);
                pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor = 'c';
            }
            pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor = (uint8)pstRcParam->stParamCbr.u32MinQp;
            uVar4 = pstRcParam->stParamCbr.u32MinQp;
            if ((0x62 < uVar4 - 1U) || (pstChnRes->stJpeUserParams.stJpeRcParams.u8MaxQFactor < uVar4))
            {
                DBG_WRN(1904, "minqp %d is invalid, set %d instead\n", pstRcParam->stParamCbr.u32MinQp, 1);
                pstChnRes->stJpeUserParams.stJpeRcParams.u8MinQFactor = 1;
            }
            iVar11 = pstRcParam->stParamCbr.s32IPQPDelta;
            pstChnRes->stJpeUserParams.stJpeRcParams.s32ChangPos = iVar11;
            if (0x62 < iVar11 - 1U)
            {
                DBG_WRN(1910, "chang pos %d is invalid, set 80 instead\n", pstChnRes->stJpeUserParams.stJpeRcParams.s32ChangPos);
                pstChnRes->stJpeUserParams.stJpeRcParams.s32ChangPos = 0x50;
            }
            break;
        case E_MI_VENC_RC_MODE_CVBR:
            _MI_VENC_IMPL_CheckValidQp("maxIQp","minIQp",&pstRcParam->stParamCbr.u32MaxIQp, &pstRcParam->stParamCbr.u32MinIQp);
            _MI_VENC_IMPL_CheckValidQp("maxQp","minQp",(uint32 *)&pstRcParam->stParamCbr, &pstRcParam->stParamCbr.u32MinQp);
            if ((((pstRcParam->stParamCbr.u32MinQp <= pstRcParam->stParamCbr.u32MaxQp) && (pstRcParam->stParamCbr.u32MinIQp <= pstRcParam->stParamCbr.u32MaxIQp)) && (pstRcParam->stParamCbr.u32MaxIPProp < 0x65)) && ((pstRcParam->stParamCbr.u32MaxISize < 0x10000000 && (pstRcParam->stParamCbr.u32MaxPSize < 0x10000000))))
            {
                pstChnRes->stVencRcParam.s8IQPDelta = (int8)pstRcParam->stParamCbr.s32IPQPDelta;
                pstChnRes->stVencRcParam.u8MaxIQp = (uint8)pstRcParam->stParamCbr.u32MaxIQp;
                pstChnRes->stVencRcParam.u8MinIQp = (uint8)pstRcParam->stParamCbr.u32MinIQp;
                pstChnRes->stVencRcParam.u16MaxIPProp = (uint16)pstRcParam->stParamCbr.u32MaxIPProp ;
                pstChnRes->stVencRcParam.u32MaxISize = pstRcParam->stParamCbr.u32MaxISize;
                pstChnRes->stVencRcParam.u32MaxPSize = pstRcParam->stParamCbr.u32MaxPSize;
                pstChnRes->stVencRcParam.u8MaxPQp = (uint8)pstRcParam->stParamCbr.u32MaxQp;
                pstChnRes->stVencRcParam.u8MinPQp = (uint8)pstRcParam->stParamCbr.u32MinQp;
                break;
            }
            else
            {
                p4 = "[%s_%d] Avbr err advance param, maxIQP %u, MinIQP %u, u32MaxIPProp %u, maxISize %u, MaxPSize %u\n" ;
                DBG_ERR(1854, p4, "_MI_VENC_IMPL_SetParamRcAdvance", 0x73e, pstRcParam->stParamCbr.u32MaxIQp, pstRcParam->stParamCbr.u32MinIQp, pstRcParam->stParamCbr.u32MaxIPProp, pstRcParam->stParamCbr.u32MaxISize, pstRcParam->stParamCbr.u32MaxPSize);
            }
        LAB_600058d0:
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes->u32SetParam = pstChnRes->u32SetParam | 0x2000;
    return 0;
}

MI_S32 MI_VENC_IMPL_SetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams)
{
    u16 uVar1;
    MI_BOOL MVar2;
    u8 bVar3;
    MI_PHY phyAddr;
    MI_U8 MVar4;
    MI_U8 MVar5;
    MI_U8 MVar6;
    MI_U8 MVar7;
    u8 uVar8;
    u8 uVar9;
    u8 uVar10;
    uint8 uVar11;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U8 *pMVar13;
    MI_U32 *pMVar15;
    uint8 uVar16;
    MI_VENC_FrameLostMode_e MVar17;
    uint32 uVar18;
    MI_S32 MVar19;
    u32 uVar20;
    MI_VENC_ModType_e MVar21;
    u32 uVar22;
    MI_U32 MVar23;
    MI_U32 MVar24;
    int iVar25;
    uint32 uVar26;
    u32 uVar27;
    MI_VENC_SLICE_MODE_e MVar28;
    u32 v4;
    u8 *v5;
    int iVar29;
    MI_BOOL bVar30;
    MI_BOOL bVar31;
    u32 uVar32;
    MI_VENC_ParamJpeg_t *pstJpegParam = pstParams;

    if (((9 < (u32)VeDev) || (0x3f < (u32)VeChn)) || (pstJpegParam == NULL))
    {
        DBG_ERR(1934, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstParams");
        goto LAB_60005ce6;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if (eType == E_MI_VENC_BASE_POOL_DATA)
    {
        if (pstChnRes == NULL)
        {
        LAB_60005cf8:
            DBG_WRN(1940, "dev%u chn%u eType0x%X is not created.\n", VeDev, VeChn, eType);
            return MI_ERR_VENC_UNEXIST;
        }
    LAB_60005da6:
        if (eType - E_MI_VENC_JPEG_CFG_START < 5)
        {
            bVar30 = pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE;
            goto LAB_60005d84;
        }
    LAB_60005db4:
        if (eType - E_MI_VENC_CFG_START < 0x12)
        {
            MVar21 = pstChnRes->stChnAttr.stVeAttr.eType;
            bVar31 = MVar21 != E_MI_VENC_MODTYPE_H264E;
            bVar30 = MVar21 == E_MI_VENC_MODTYPE_H265E;
        LAB_60005dc2:
            if (bVar31 && !bVar30)
                goto LAB_60005d46;
        }
        else if (eType < E_MI_VENC_BASE_IDX_MAX)
        {
            uVar22 = pstChnRes->stChnAttr.stVeAttr.eType - E_MI_VENC_MODTYPE_H264E;
            bVar31 = 1 < uVar22;
            bVar30 = uVar22 == 2;
            goto LAB_60005dc2;
        }
    }
    else
    {
        if ((pstChnRes == NULL) || (pstChnRes->bCreate == 0))
            goto LAB_60005cf8;
        if (eType - E_MI_VENC_H264_CFG_START < 7)
        {
            if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E)
                goto LAB_60005d46;
            goto LAB_60005db4;
        }
        if (4 < eType - E_MI_VENC_H265_CFG_START)
            goto LAB_60005da6;
        bVar30 = pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E;
    LAB_60005d84:
        if (!bVar30)
        {
        LAB_60005d46:
            DBG_ERR(1955, "dev%u chn%u eType0x%x wrong type:%u\n", VeDev, VeChn, eType, pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
        }
    }
    CamOsTsemDown(&pstChnRes->semLock);
    if (E_MI_VENC_DISABLE_OUTPUT_PORT < eType)
    {
        if (E_MI_VENC_264_I_SPLIT_CTL < eType)
        {
            switch (eType)
            {
                case E_MI_VENC_265_VUI:
                code_r0x60006634:
                    uVar32 = *(u32 *)pstJpegParam->au8YQt;
                    uVar20 = *(u32 *)(pstJpegParam->au8YQt + 4);
                    uVar27 = *(u32 *)(pstJpegParam->au8YQt + 8);
                    *(MI_U32 *)&pstChnRes->stH264Vui = pstJpegParam->u32Qfactor;
                    *(u32 *)((int)&pstChnRes->stH264Vui + 4) = uVar32;
                    *(u32 *)((int)&pstChnRes->stH264Vui + 8) = uVar20;
                    *(u32 *)((int)&pstChnRes->stH264Vui + 0xc) = uVar27;
                    uVar32 = *(u32 *)(pstJpegParam->au8YQt + 0x10);
                    uVar20 = *(u32 *)(pstJpegParam->au8YQt + 0x14);
                    *(u32 *)((int)&pstChnRes->stH264Vui + 0x10) = *(u32 *)(pstJpegParam->au8YQt + 0xc) ;
                    *(u32 *)((int)&pstChnRes->stH264Vui + 0x14) = uVar32;
                    *(u32 *)((int)&pstChnRes->stH264Vui + 0x18) = uVar20;
                    MVar23 = pstChnRes->u32SetParam | 0x40;
                    goto LAB_6000608e;
                case E_MI_VENC_265_DBLK:
                    iVar29 = *(int *)pstJpegParam->au8YQt;
                    iVar25 = *(int *)(pstJpegParam->au8YQt + 4);
                    if (0xc < iVar29 + 6U)
                    {
                        iVar29 = HalVcodecMathIntClip3(-6,6,iVar29);
                        DBG_WRN(2348, "tc offset: %d, out of[-6,6],set to %d\n", *(int *)pstJpegParam->au8YQt, iVar29);
                    }
                    if (0xc < iVar25 + 6U)
                    {
                        iVar25 = HalVcodecMathIntClip3(-6,6,iVar25);
                        DBG_WRN(2353, "beta offset: %d, out of[-6,6],set to %d\n", *(int *)(pstJpegParam->au8YQt + 4), iVar25);
                    }
                    uVar22 = pstJpegParam->u32Qfactor;
                    if (2 < uVar22)
                    {
                        MVar23 = pstJpegParam->u32Qfactor;
                        DBG_ERR(2358, "deblocking idc param invalid %d\n", pstJpegParam->u32Qfactor);
                        goto LAB_60006454;
                    }
                    if (((uVar22 != pstChnRes->stH264Dblk.disable_deblocking_filter_idc) || (pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 != iVar29)) || (pstChnRes->stH264Dblk.slice_beta_offset_div2 != iVar25))
                    {
                        pstChnRes->stH264Dblk.disable_deblocking_filter_idc = uVar22;
                        pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 = iVar29;
                        pstChnRes->stH264Dblk.slice_beta_offset_div2 = iVar25;
                        goto LAB_6000651e;
                    }
                    break;
                case E_MI_VENC_265_TRANS:
                    if (0x18 < *(int *)(pstJpegParam->au8YQt + 4) + 0xcU)
                    {
                        DBG_ERR(2295, "CbQpOffset:%d CrQpOffset:%d Range [-12, 12]\n", *(int *)(pstJpegParam->au8YQt + 4), *(int *)(pstJpegParam->au8YQt + 4));
                        goto LAB_60006454;
                    }
                    if (*(int *)(pstJpegParam->au8YQt + 4) != pstChnRes->stH264Trans.s32ChromaQpIndexOffset)
                    {
                        MVar23 = *(MI_U32 *)pstJpegParam->au8YQt;
                        MVar19 = *(MI_S32 *)(pstJpegParam->au8YQt + 4);
                        pstChnRes->stH264Trans.u32IntraTransMode = pstJpegParam->u32Qfactor;
                        pstChnRes->stH264Trans.u32InterTransMode = MVar23;
                        pstChnRes->stH264Trans.s32ChromaQpIndexOffset = MVar19;
                        MVar23 = pstChnRes->u32SetParam | 0x20000;
                        goto LAB_6000608e;
                    }
                    break;
                case E_MI_VENC_265_I_SPLIT_CTL:
                code_r0x6000664c:
                    pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable = (MI_BOOL)pstJpegParam->u32Qfactor;
                    pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount = *(MI_U32 *)pstJpegParam->au8YQt;
                    pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable = pstChnRes->stCtx.bByFrame == 0;
                    pstChnRes->bSetSlice = 1;
                    MVar28 = E_MI_ONE_SLICE;
                    if ((*(int *)pstJpegParam->au8YQt != 0) && (MVar28 = E_MI_ONE_SLICE, (s8)pstJpegParam->u32Qfactor != 0))
                        MVar28 = E_MI_MULTI_SLICE;
                    MVar2 = pstChnRes->stUserDynamicParam.bSetRes;
                    pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = MVar28;
                    if (MVar2 == 0)
                    {
                        MVar23 = pstChnRes->u32SetParam | 0x40000;
                        goto LAB_6000608e;
                    }
                    break;
                default:
                    goto LAB_60005da2;
            }
            goto LAB_60005f48;
        }
        if (E_MI_VENC_H264_CFG_START < eType)
        {
            switch (eType)
            {
                case E_MI_VENC_264_VUI:
                    goto code_r0x60006634;
                case E_MI_VENC_264_DBLK:
                    iVar29 = *(int *)pstJpegParam->au8YQt;
                    iVar25 = *(int *)(pstJpegParam->au8YQt + 4);
                    if (0xc < iVar29 + 6U)
                    {
                        iVar29 = HalVcodecMathIntClip3(-6,6,iVar29);
                        DBG_WRN(2317, "alpha offset:%d,out of[-6,6],set %d\n", *(int *)pstJpegParam->au8YQt, iVar29);
                    }
                    if (0xc < iVar25 + 6U)
                    {
                        iVar25 = HalVcodecMathIntClip3(-6,6,iVar25);
                        DBG_WRN(2322, "beta offset: %d,out of[-6,6],set %d\n", *(int *)(pstJpegParam->au8YQt + 4), iVar25);
                    }
                    if (((pstJpegParam->u32Qfactor != pstChnRes->stH264Dblk.disable_deblocking_filter_idc) || (pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 != iVar29)) || (pstChnRes->stH264Dblk.slice_beta_offset_div2 != iVar25))
                    {
                        pstChnRes->stH264Dblk.disable_deblocking_filter_idc = pstJpegParam->u32Qfactor;
                        pstChnRes->stH264Dblk.slice_alpha_c0_offset_div2 = iVar29;
                        pstChnRes->stH264Dblk.slice_beta_offset_div2 = iVar25;
                    LAB_6000651e:
                        MVar23 = pstChnRes->u32SetParam | 0x800;
                        goto LAB_6000608e;
                    }
                    break;
                default:
                    goto LAB_60005da2;
                case E_MI_VENC_264_TRANS:
                    if (0x18 < *(int *)(pstJpegParam->au8YQt + 4) + 0xcU)
                    {
                        MVar23 = pstChnRes->stH264Trans.s32ChromaQpIndexOffset;
                        DBG_ERR(2278, "ChromaQpIndexOffset:%d out of[-12, 12]\n", pstChnRes->stH264Trans.s32ChromaQpIndexOffset);
                        goto LAB_60006454;
                    }
                    if (*(int *)(pstJpegParam->au8YQt + 4) != pstChnRes->stH264Trans.s32ChromaQpIndexOffset)
                    {
                        MVar23 = *(MI_U32 *)pstJpegParam->au8YQt;
                        MVar19 = *(MI_S32 *)(pstJpegParam->au8YQt + 4);
                        pstChnRes->stH264Trans.u32IntraTransMode = pstJpegParam->u32Qfactor;
                        pstChnRes->stH264Trans.u32InterTransMode = MVar23;
                        pstChnRes->stH264Trans.s32ChromaQpIndexOffset = MVar19;
                        MVar23 = pstChnRes->u32SetParam | 0x10000;
                        goto LAB_6000608e;
                    }
                    break;
                case E_MI_VENC_264_I_SPLIT_CTL:
                    goto code_r0x6000664c;
            }
            goto LAB_60005f48;
        }
        if (eType == E_MI_VENC_JPEG_RC)
        {
            if (pstChnRes->stJpeUserParams.stJpeRcParams.eRCMod == JPE_RCMOD_CQP)
            {
                if (99 < pstJpegParam->u32Qfactor)
                {
                    DBG_ERR(2261, "Qf need [%d,%d], set qfactor 75 as default\n", 1, 99);
                    pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor = 'K';
                }
                pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor = (uint8)pstJpegParam->u32Qfactor;
            }
            CamOsMemcpy(pstChnRes->stJpeUserParams.stJpeRcParams.u8YQTable,pstJpegParam->au8YQt,0x40);
            CamOsMemcpy(pstChnRes->stJpeUserParams.stJpeRcParams.u8CQTable,pstJpegParam->au8CbCrQt,0x40);
            MVar23 = pstChnRes->u32SetParam | 0x4000;
            goto LAB_6000608e;
        }
    LAB_60005da2:
        v5 = (u8 *)MI_ERR_VENC_UNDEFINED;
        goto LAB_6000604c;
    }
    if (eType < E_MI_VENC_REQUEST_IDR)
    {
        switch (eType)
        {
            case E_MI_VENC_BASE_MAX_STREAM_CNT:
                MVar23 = pstJpegParam->u32Qfactor;
                if (MVar23 == 0)
                {
                    DBG_ERR(1967, "Max stream cnt need > 0\n");
                LAB_60005ce6:
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
                if (((pstChnRes->htmpRingPoolHandle == (MI_SYS_RINGPOOL_HANDLE)0x0) || (pstChnRes->u32GetStreamCnt == 0)) || (pstChnRes->b2PoolSwitchto2nd != 0))
                {
                    pstChnRes->u32MaxStrmCnt = MVar23;
                }
                else
                    pstChnRes->u32NextPoolMaxStrmCnt = MVar23;
                break;
            case E_MI_VENC_BASE_POOL_DATA:
                if (pstChnRes->pstPollFile != NULL)
                {
                    MI_COMMON_ReleasePollFd(&pstChnRes->pstPollFile);
                    pstChnRes->pstPollFile = NULL;
                }
                break;
            default:
                goto LAB_60005da2;
            case E_MI_VENC_BASE_RC_PRIORITY:
                if (1 < pstJpegParam->u32Qfactor - 1U)
                    goto LAB_600061b6;
                if (pstChnRes->stCtx.u32TargetBitrate == 0)
                    DBG_WRN(2005, "Set RC priority under Fixed QP!\n");
                pstChnRes->eRcPriority = pstJpegParam->u32Qfactor;
                break;
            case E_MI_VENC_BASE_RC:
                v5 = (u8 *)_MI_VENC_IMPL_SetParamRcAdvance(pstChnRes,(MI_VENC_RcParam_t *)pstJpegParam);
                goto LAB_60005ff0;
            case E_MI_VENC_BASE_CROP:
                v5 = (u8 *)_MI_VENC_IMPL_SetCrop(VeDev,VeChn,pstChnRes,(MI_VENC_CropCfg_t *)pstJpegParam) ;
                goto LAB_60005ff0;
            case E_MI_VENC_BASE_FRAME_LOST_STRATEGY:
                if (1 < *(u32 *)(pstJpegParam->au8YQt + 4))
                    goto LAB_60006454;
                MVar23 = *(MI_U32 *)pstJpegParam->au8YQt;
                MVar17 = *(MI_VENC_FrameLostMode_e *)(pstJpegParam->au8YQt + 4);
                MVar24 = *(MI_U32 *)(pstJpegParam->au8YQt + 8);
                *(MI_U32 *)&pstChnRes->stFrameLost = pstJpegParam->u32Qfactor;
                pstChnRes->stFrameLost.u32FrmLostBpsThr = MVar23;
                pstChnRes->stFrameLost.eFrmLostMode = MVar17;
                pstChnRes->stFrameLost.u32EncFrmGaps = MVar24;
                CamOsMemset(&pstChnRes->stFLCtx,0,0xa8);
                pstChnRes->stFLCtx.u32PFrmThr = 0xffffffff;
                pstChnRes->stFLCtx.u32IFrmThr = 0xffffffff;
                iVar29 = g_stMiVencModParam.frm_lost_win;
                uVar22 = ((u32)(0xffffffff) / (u32)(g_stMiVencModParam.frm_lost_win << 1));
                pMVar15 = pstChnRes->stFLCtx.u32FrmBytes;
                for (iVar25 = 0; iVar25 < iVar29; iVar25 = iVar25 + 1)
                {
                    *pMVar15 = uVar22;
                    pstChnRes->stFLCtx.u32WindowBytes = pstChnRes->stFLCtx.u32WindowBytes + uVar22;
                    pMVar15 = pMVar15 + 1;
                }
                break;
            case E_MI_VENC_BASE_SUPER_FRAME_CFG:
                v5 = (u8 *) _MI_VENC_IMPL_SetSuperFrameCfg (VeDev,VeChn,pstChnRes,(MI_VENC_SuperFrameCfg_t *)pstJpegParam);
                goto LAB_60005ff0;
            case E_MI_VENC_BASE_USER_DATA:
                if (*(int *)pstJpegParam->au8YQt - 1U < 0x400)
                {
                    if (pstChnRes->stUserData.pu8Data == NULL)
                    {
                        pMVar13 = CamOsMemAlloc(0x400);
                        pstChnRes->stUserData.pu8Data = pMVar13;
                        if (pMVar13 == NULL)
                        {
                            v5 = (u8 *)MI_ERR_VENC_NOBUF;
                            DBG_ERR(2035, "dev%u chn%u kmalloc fail\n", VeDev, VeChn);
                            goto LAB_6000604c;
                        }
                    }
                    CamOsCopyFromUpperLayer(pstChnRes->stUserData.pu8Data,(void *)pstJpegParam->u32Qfactor, *(u32 *)pstJpegParam->au8YQt);
                    pstChnRes->stUserData.u32Len = *(MI_U32 *)pstJpegParam->au8YQt;
                    MVar23 = pstChnRes->u32SetParam | 0x100000;
                    goto LAB_6000608e;
                }
            LAB_600061b6:
                v5 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
                goto LAB_6000604c;
        }
        goto LAB_60005f48;
    }
    switch (eType)
    {
        case E_MI_VENC_REQUEST_IDR:
            if (pstChnRes->bStart != 0)
            {
                pstChnRes->bRequestIdr = 1;
                MVar2 = (MI_BOOL)pstJpegParam->u32Qfactor;
                pstChnRes->bRequestIdrInstant = MVar2;
                if (MVar2 != 0)
                    MI_VENC_CORE_ReleaseRingPoolRecords(VeDev,VeChn);
                break;
            }
            v5 = (u8 *)MI_ERR_VENC_CHN_NOT_STARTED;
            DBG_ERR(2053, "dev%u chn%u not start\n", VeDev, VeChn);
            goto LAB_6000604c;
        case E_MI_VENC_REFERENCE_TYPE:
            MVar23 = *(MI_U32 *)pstJpegParam->au8YQt;
            MVar4 = pstJpegParam->au8YQt[4];
            MVar5 = pstJpegParam->au8YQt[5];
            MVar6 = pstJpegParam->au8YQt[6];
            MVar7 = pstJpegParam->au8YQt[7];
            pstChnRes->stRefParam.u32Base = pstJpegParam->u32Qfactor;
            pstChnRes->stRefParam.u32Enhance = MVar23;
            pstChnRes->stRefParam.bEnablePred = MVar4;
            *((u8 *)&(pstChnRes->stRefParam) + 0x9) = MVar5;
            *((u8 *)&(pstChnRes->stRefParam) + 0xa) = MVar6;
            *((u8 *)&(pstChnRes->stRefParam) + 0xb) = MVar7;
            MVar23 = pstChnRes->u32SetParam | 0x11;
            goto LAB_6000608e;
        case E_MI_VENC_INTRA_REFRESH:
            MVar21 = pstChnRes->stChnAttr.stVeAttr.eType;
            bVar30 = (s8)pstJpegParam->u32Qfactor != 0;
            if (MVar21 == E_MI_VENC_MODTYPE_H264E)
            {
                uVar16 = ' ';
                uVar11 = 1;
                uVar26 = (*(int *)pstJpegParam->au8YQt + 1U) >> 1;
            }
            else
            {
                if (MVar21 == E_MI_VENC_MODTYPE_H265E)
                {
                    uVar18 = 0x40;
                    uVar11 = 2;
                    uVar26 = (*(int *)pstJpegParam->au8YQt + 1U) >> 1;
                }
                else
                {
                    uVar26 = 0;
                    uVar11 = 0;
                    uVar18 = uVar26;
                }
                uVar16 = (uint8)uVar18;
            }
            if (((MI_BOOL)pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn != bVar30) || (pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum != uVar26))
            {
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPosFactor = uVar11;
                MVar2 = pstChnRes->stUserDynamicParam.bSetRes;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn = bVar30;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum = uVar26;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshMb = uVar16;
                if (MVar2 == 0)
                {
                    MVar23 = pstChnRes->u32SetParam | 0x8000;
                    goto LAB_6000608e;
                }
            }
            break;
        case E_MI_VENC_ROI_AREA:
            v5 = (u8 *) _MI_VENC_IMPL_SetRoiCfgParam(VeDev,VeChn,pstChnRes,(MI_VENC_RoiCfg_t *)pstJpegParam);
            goto LAB_60005ff0;
        case E_MI_VENC_ROI_QPMAP:
            if ((pstChnRes->stAdvCustRcAttr.bEnableQPMap != (MI_BOOL)pstJpegParam->u32Qfactor) || (pstChnRes->stAdvCustRcAttr.bEnableModeMap != *(MI_BOOL *)((int)&pstJpegParam->u32Qfactor + 2) ))
            {
                if (pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag != 0)
                {
                    DBG_ERR(2203, "roi enable, cannot set qpmap\n");
                    goto LAB_600061b6;
                }
                uVar8 = *(u8 *)((int)&pstJpegParam->u32Qfactor + 1);
                uVar9 = *(u8 *)((int)&pstJpegParam->u32Qfactor + 2);
                uVar10 = *(u8 *)((int)&pstJpegParam->u32Qfactor + 3);
                uVar22 = pstChnRes->u32SetParam;
                pstChnRes->stAdvCustRcAttr.bEnableQPMap = *(u8 *)&pstJpegParam->u32Qfactor;
                pstChnRes->stAdvCustRcAttr.bAbsQP = uVar8;
                pstChnRes->stAdvCustRcAttr.bEnableModeMap = uVar9;
                pstChnRes->stAdvCustRcAttr.bEnabelHistoStaticInfo = uVar10;
                MVar23 = uVar22 | 0x100;
                goto LAB_6000608e;
            }
            break;
        case E_MI_VENC_ROI_BG_FPS:
            if (((*(int *)pstJpegParam->au8YQt == 0) || (MVar23 = pstJpegParam->u32Qfactor, MVar23 == 0)) || ((int)MVar23 < *(int *)pstJpegParam->au8YQt))
            {
                DBG_ERR(2218, "Frame rate Invalid Src:%d Dest:%d\n", pstJpegParam->u32Qfactor, *(int *)pstJpegParam->au8YQt);
                goto LAB_600061b6;
            }
            if ((pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag == 0) || (pstChnRes->stAdvCustRcAttr.bEnableQPMap != 0 || pstChnRes->stAdvCustRcAttr.bEnableModeMap != 0))
            {
                DBG_ERR(2224, "custmap is on, off it before set bgfps, or roi not enable\n");
                goto LAB_600061b6;
            }
            pstChnRes->stRoiBgFrmRate.s32SrcFrmRate = MVar23;
            pstChnRes->stRoiBgFrmRate.s32DstFrmRate = *(MI_S32 *)pstJpegParam->au8YQt;
            MVar23 = pstChnRes->u32SetParam | 0x400;
        LAB_6000608e:
            pstChnRes->u32SetParam = MVar23;
            break;
        case E_MI_VENC_GET_AVALIABLE_CUSTMAP:
            v5 = (u8 *)_MI_VENC_IMPL_GetAvailableCustomMap(pstChnRes,(MI_PHY *)pstJpegParam);
            goto LAB_60005ff0;
        case E_MI_VENC_APPLY_CUSTMAP:
            *(u32 *)&phyAddr = pstJpegParam->u32Qfactor;
            *(u8 *)((char *)&phyAddr + 4) = pstJpegParam->au8YQt[0];
            *(u8 *)((char *)&phyAddr + 5) = pstJpegParam->au8YQt[1];
            *(u8 *)((char *)&phyAddr + 6) = pstJpegParam->au8YQt[2];
            *(u8 *)((char *)&phyAddr + 7) = pstJpegParam->au8YQt[3];
            v5 = (u8 *)_MI_VENC_IMPL_ApplyCustomMap(VeDev,VeChn,pstChnRes,phyAddr);
            goto LAB_60005ff0;
        case E_MI_VENC_ALLOC_CUSTMAP:
            v5 = (u8 *) _MI_VENC_IMPL_AllocCustomMaps (VeDev,VeChn,pstChnRes,*(MI_PHY **)pstJpegParam->au8YQt, (MI_U32 *)pstJpegParam->u32Qfactor);
        LAB_60005ff0:
            if (v5 != NULL)
            {
            LAB_6000604c:
                DBG_ERR(2543, "dev%u chn%u set param(0x%x) err:0x%x.\n", VeDev, VeChn, eType, (u32)v5);
                goto LAB_60005f4a;
            }
            break;
        case E_MI_VENC_DEFLICKER:
            uVar22 = (u32)(u8)pstJpegParam->u32Qfactor;
            if ((pstChnRes->stVencDeflicker.bEnable == uVar22) || (pstChnRes->bStart == 0))
            {
                v4 = (u32)*(u8 *)((int)&pstJpegParam->u32Qfactor + 1);
                bVar3 = *(u8 *)((int)&pstJpegParam->u32Qfactor + 2);
                if ((v4 < 8) && (bVar3 < 0x10))
                {
                    uVar1 = (u16)pstJpegParam->u32Qfactor;
                    pstChnRes->stVencDeflicker.u8Strength1 = bVar3;
                    pstChnRes->stVencDeflicker.bEnable = (s8)uVar1;
                    pstChnRes->stVencDeflicker.u8Strength0 = (s8)((u16)uVar1 >> 8);
                    MVar23 = pstChnRes->u32SetParam | 0x80000;
                    goto LAB_6000608e;
                }
                DBG_ERR(2529, "chn%d deflicker param invalid. En:%dstrength=%d,%d\n", VeChn, uVar22, v4, (u32)bVar3);
            }
            else
                DBG_ERR(2522, "Please set debreath enable before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx for dev%u chn%u. set en %u\n", VeDev, VeChn, uVar22);
        LAB_60006454:
            v5 = (u8 *)MI_ERR_VENC_NOT_SUPPORT;
            goto LAB_6000604c;
        case E_MI_VENC_SET_OUTPUT_PORT_PARAM:
            if ((((pstChnRes->bOutPortEn == 1) || (pstChnRes->stUserDynamicParam.u32SourceW < pstJpegParam->u32Qfactor)) || (pstChnRes->stUserDynamicParam.u32SourceH < *(u32 *)pstJpegParam->au8YQt)) || ((pstJpegParam->u32Qfactor < 0x40 || (*(u32 *)pstJpegParam->au8YQt < 0x40))))
            {
                DBG_ERR(2111, "scdn en %d wxh %dx%d err, ctx wxh %dx%d\n", (u32)pstChnRes->bOutPortEn, pstJpegParam->u32Qfactor, *(int *)pstJpegParam->au8YQt, pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
                goto LAB_600061b6;
            }
            MVar23 = *(MI_U32 *)pstJpegParam->au8YQt;
            pstChnRes->stOutPortParam.u32Width = pstJpegParam->u32Qfactor;
            pstChnRes->stOutPortParam.u32Height = MVar23;
            break;
        default:
            goto LAB_60005da2;
        case E_MI_VENC_ENABLE_OUTPUT_PORT:
            if (((pstChnRes->stOutPortParam.u32Width < 0x40) || (pstChnRes->stOutPortParam.u32Height < 0x40)) || (pstChnRes->pstNextChnRes != NULL))
            {
                DBG_ERR(2125, "enable yuv port fail type %d wxh %dx%d, next chn 0x%px\n", pstChnRes->stChnAttr.stVeAttr.eType, pstChnRes->stOutPortParam.u32Width, pstChnRes->stOutPortParam.u32Height, pstChnRes->pstNextChnRes);
                goto LAB_600061b6;
            }
            pstChnRes->bOutPortEn = 1;
            break;
        case E_MI_VENC_DISABLE_OUTPUT_PORT:
            pstChnRes->bOutPortEn = 0;
    }
LAB_60005f48:
    v5 = NULL;
LAB_60005f4a:
    CamOsTsemUp(&pstChnRes->semLock);
    return (MI_S32)v5;
}

MI_S32 MI_VENC_IMPL_GetParamRcAdvance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcMode_e eRcMode, MI_VENC_RcParam_t *pstRcParam)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes      = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    ST_HalRcParam         *pstHalRcParam  = &pstChnRes->stVencRcParam;
    ST_JpeRcParams        *pstJpeRcParams = &pstChnRes->stJpeUserParams.stJpeRcParams;

    if (!pstChnRes)
    {
        DBG_ERR(0x9fd, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstHalRcParam)
    {
        DBG_ERR(0x9fe, "%s null ptr\n", "pstHalRcParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstJpeRcParams)
    {
        DBG_ERR(0x9ff, "%s null ptr\n", "pstJpeRcParams");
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
            pstParamCbr->u32MinQp     = pstHalRcParam->u8MinIQp;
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
            DBG_ERR(0xa55, "unknown rc mode %d\n", eRcMode);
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
        DBG_ERR(2657, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pPrivate");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2662, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);
    s32Ret = MI_COMMON_GetPoll(&pstChnRes->pstPollFile, MI_VENC_CORE_PollFdState, MI_VENC_CORE_ReleaseFd, pstChnRes, s32Fd);
    if (!s32Ret)
    {
        *pPrivate = pstChnRes->pstPollFile;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams)
{
    MI_U8 MVar1;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    void *pvVar4;
    MI_SYS_RINGPOOL_HANDLE pvVar5;
    MI_S32 MVar6;
    MI_VENC_FrameLostMode_e MVar7;
    u32 uVar8;
    MI_VENC_ModType_e MVar9;
    u32 uVar10;
    E_JPE_RCMOD EVar11;
    MI_U32 MVar12;
    MI_U32 MVar13;
    MI_VENC_RcPriority_e MVar14;
    MI_U32 MVar15;
    uint32 uVar16;
    u32 uVar17;
    u8 *v5;

    __typeof__(((struct MI_VENC_CORE_ChnRes_s *)0)->stH264Dblk) *paVar18;
    MI_VENC_ParamFrameLost_t *pMVar19;
    MI_BOOL bVar20;
    MI_BOOL bVar21;
    u32 uVar22;
    MI_VENC_ParamJpeg_t *pstJpegParam = pstParams;
    if (((9 < (u32)VeDev) || (0x3f < (u32)VeChn)) || (pstJpegParam == NULL))
    {
        DBG_ERR(2681, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstParams");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pMVar3 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((pMVar3 == NULL) || (pMVar3->bCreate == 0))
    {
        DBG_WRN(2687, "dev%u chn%u eType0x%x is not created.\n", VeDev, VeChn, eType);
        return (MI_S32)(u8 *)MI_ERR_VENC_UNEXIST;
    }
    if (eType - E_MI_VENC_H264_CFG_START < 7)
    {
        if (pMVar3->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E)
            goto LAB_60006aa6;
    LAB_60006b42:
        if (eType - E_MI_VENC_CFG_START < 0x12)
        {
            MVar9 = pMVar3->stChnAttr.stVeAttr.eType;
            bVar21 = MVar9 != E_MI_VENC_MODTYPE_H264E;
            bVar20 = MVar9 == E_MI_VENC_MODTYPE_H265E;
        }
        else
        {
            if (E_MI_VENC_BASE_USER_DATA < eType)
                goto LAB_60006ae6;
            uVar10 = pMVar3->stChnAttr.stVeAttr.eType - E_MI_VENC_MODTYPE_H264E;
            bVar21 = 1 < uVar10;
            bVar20 = uVar10 == 2;
        }
        if (bVar21 && !bVar20)
        {
        LAB_60006aa6:
            DBG_ERR(2701, "dev%u chn%u eType0x%x wrong type:%u\n", VeDev, VeChn, eType, pMVar3->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
        }
    }
    else
    {
        if (eType - E_MI_VENC_H265_CFG_START < 5)
        {
            bVar20 = pMVar3->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E;
        }
        else
        {
            if (4 < eType - E_MI_VENC_JPEG_CFG_START)
                goto LAB_60006b42;
            bVar20 = pMVar3->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE;
        }
        if (!bVar20)
            goto LAB_60006aa6;
    }
LAB_60006ae6:
    CamOsTsemDown(&pMVar3->semLock);
    if (E_MI_VENC_I_SPLIT_CTL < eType)
    {
        if (eType < E_MI_VENC_264_PROFILE)
        {
            if (eType < E_MI_VENC_264_VUI)
            {
                if (eType == E_MI_VENC_JPEG_RC)
                {
                    pstJpegParam->u32McuPerEcs = 0;
                    EVar11 = pMVar3->stJpeUserParams.stJpeRcParams.eRCMod;
                    if (EVar11 == JPE_RCMOD_CQP)
                    {
                        MVar12 = (MI_U32)pMVar3->stJpeUserParams.stJpeRcParams.u8QFactor;
                    }
                    else
                    {
                        if ((EVar11 != JPE_RCMOD_CBR) && (EVar11 != JPE_RCMOD_VBR))
                        {
                            pvVar4 = MI_SYS_Proc_FuncName();
                            EVar11 = pMVar3->stJpeUserParams.stJpeRcParams.eRCMod;
                            uVar22 = 0xb35;
                            MVar12 = VeDev;
                            MVar15 = VeChn;
                            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev%u chn%u mhal eRcMode%d err\n", IS_PRINT_MATCH_venc, __FILE__, pvVar4, uVar22, VeDev, VeChn, pMVar3->stJpeUserParams.stJpeRcParams.eRCMod);
                            goto LAB_60006b04;
                        }
                        MVar12 = (MI_U32)pMVar3->stJpeUserParams.stJpeRcParams.u8QFactor;
                        if (MVar12 == 0)
                            MVar12 = 0x46;
                    }
                    pstJpegParam->u32Qfactor = MVar12;
                    CamOsMemcpy(pstJpegParam->au8YQt,pMVar3->stJpeUserParams.stJpeRcParams.u8YQTable,0x40);
                    CamOsMemcpy(pstJpegParam->au8CbCrQt,pMVar3->stJpeUserParams.stJpeRcParams.u8CQTable,0x40);
                    goto LAB_60006c7e;
                }
            }
            else
            {
                switch (eType)
                {
                    case E_MI_VENC_264_VUI:
                        goto code_r0x60006e64;
                    case E_MI_VENC_264_DBLK:
                        goto code_r0x60006e5e;
                    case E_MI_VENC_264_TRANS:
                        goto code_r0x60006e4a;
                    case E_MI_VENC_264_I_SPLIT_CTL:
                        goto code_r0x60006e6e;
                    default:
                        break;
                }
            }
        }
        else
        {
            switch (eType)
            {
                case E_MI_VENC_265_VUI:
                code_r0x60006e64:
                    uVar22 = *(u32 *)((int)&pMVar3->stH264Vui + 4);
                    uVar8 = *(u32 *)((int)&pMVar3->stH264Vui + 8);
                    uVar17 = *(u32 *)((int)&pMVar3->stH264Vui + 0xc);
                    paVar18 = (__typeof__(((struct MI_VENC_CORE_ChnRes_s *)0)->stH264Dblk) *) &pMVar3->stH264Vui.stVuiTimeInfo.u32TimeScale;
                    pstJpegParam->u32Qfactor = *(MI_U32 *)&pMVar3->stH264Vui;
                    *(u32 *)pstJpegParam->au8YQt = uVar22;
                    *(u32 *)(pstJpegParam->au8YQt + 4) = uVar8;
                    *(u32 *)(pstJpegParam->au8YQt + 8) = uVar17;
                    pstJpegParam = (MI_VENC_ParamJpeg_t *)(pstJpegParam->au8YQt + 0xc);
                    goto LAB_60006ca2;
                case E_MI_VENC_265_DBLK:
                code_r0x60006e5e:
                    paVar18 = &pMVar3->stH264Dblk;
                    goto LAB_60006ca2;
                case E_MI_VENC_265_TRANS:
                code_r0x60006e4a:
                    MVar12 = pMVar3->stH264Trans.u32InterTransMode;
                    MVar6 = pMVar3->stH264Trans.s32ChromaQpIndexOffset;
                    v5 = NULL;
                    pstJpegParam->u32Qfactor = pMVar3->stH264Trans.u32IntraTransMode;
                    *(MI_U32 *)pstJpegParam->au8YQt = MVar12;
                    *(MI_S32 *)(pstJpegParam->au8YQt + 4) = MVar6;
                    pstJpegParam->u32Qfactor = 0;
                    pstJpegParam->au8YQt[0] = 0;
                    pstJpegParam->au8YQt[1] = 0;
                    pstJpegParam->au8YQt[2] = 0;
                    pstJpegParam->au8YQt[3] = 0;
                    goto LAB_60006c80;
                case E_MI_VENC_265_I_SPLIT_CTL:
                code_r0x60006e6e:
                    if (eType != E_MI_VENC_264_I_SPLIT_CTL)
                        goto LAB_60006e92;
                LAB_60006e76:
                    *(MI_BOOL *)&pstJpegParam->u32Qfactor = pMVar3->stUserDynamicParam.stUserSplit.bSplitEnable;
                    *(MI_U32 *)pstJpegParam->au8YQt = pMVar3->stUserDynamicParam.stUserSplit.u32SliceRowCount;
                    pMVar3->stCtx.bByFrame = pMVar3->stUserDynamicParam.stUserSplit.bSliceIrqEnable == 0;
                    goto LAB_60006c7e;
                default:
                    break;
            }
        }
        goto LAB_60006b04;
    }
    if (E_MI_VENC_REQUEST_IDR < eType)
    {
        switch (eType)
        {
            case E_MI_VENC_REFERENCE_TYPE:
                paVar18 = (__typeof__(((struct MI_VENC_CORE_ChnRes_s *)0)->stH264Dblk) *)&pMVar3->stRefParam;
            LAB_60006ca2:
                MVar12 = paVar18->slice_alpha_c0_offset_div2;
                MVar6 = paVar18->slice_beta_offset_div2;
                pstJpegParam->u32Qfactor = paVar18->disable_deblocking_filter_idc;
                *(MI_U32 *)pstJpegParam->au8YQt = MVar12;
                *(MI_S32 *)(pstJpegParam->au8YQt + 4) = MVar6;
                break;
            case E_MI_VENC_INTRA_REFRESH:
                *(uint8 *)&pstJpegParam->u32Qfactor = pMVar3->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn;
                uVar16 = pMVar3->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum;
                v5 = NULL;
                pstJpegParam->au8YQt[4] = 0;
                pstJpegParam->au8YQt[5] = 0;
                pstJpegParam->au8YQt[6] = 0;
                pstJpegParam->au8YQt[7] = 0;
                *(uint32 *)pstJpegParam->au8YQt = uVar16 << 1;
                goto LAB_60006c80;
            case E_MI_VENC_ROI_AREA:
                uVar10 = pstJpegParam->u32Qfactor;
                if (0xf < uVar10)
                {
                    v5 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
                    DBG_ERR(2827, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, uVar10);
                    goto LAB_60006b06;
                }
                pstJpegParam->au8YQt[0] = (MI_U8)*(uint32 *) ((int)((__typeof__(((struct MI_VENC_CORE_ChnRes_s *)0)->stCtx) *)(&pMVar3->stFLCtx + 1) + 2) + (uVar10 * 7 + 4) * 4);
                *(MI_S32 *)(pstJpegParam->au8YQt + 4) = pMVar3->stUserDynamicParam.stUserRoi.astRoiCfg[uVar10].s32Qp;
                pstJpegParam->au8YQt[1] = pMVar3->stUserDynamicParam.stUserRoi.astRoiCfg[uVar10].bAbsQp;
                *(MI_U32 *)(pstJpegParam->au8YQt + 0x14) = pMVar3->stUserDynamicParam.stUserRoi.astRoiCfg[uVar10].stRect.u32Height;
                *(MI_U32 *)(pstJpegParam->au8YQt + 0x10) = pMVar3->stUserDynamicParam.stUserRoi.astRoiCfg[uVar10].stRect.u32Width;
                *(MI_U32 *)(pstJpegParam->au8YQt + 8) = pMVar3->stUserDynamicParam.stUserRoi.astRoiCfg[uVar10].stRect.u32Left;
                *(MI_U32 *)(pstJpegParam->au8YQt + 0xc) = pMVar3->stUserDynamicParam.stUserRoi.astRoiCfg[uVar10].stRect.u32Top;
                break;
            default:
                goto LAB_60006b04;
            case E_MI_VENC_ROI_BG_FPS:
                pstJpegParam->u32Qfactor = pMVar3->stRoiBgFrmRate.s32SrcFrmRate;
                *(MI_S32 *)pstJpegParam->au8YQt = pMVar3->stRoiBgFrmRate.s32DstFrmRate;
                break;
            case E_MI_VENC_DEFLICKER:
                MVar1 = pMVar3->stVencDeflicker.u8Strength1;
                *(u16 *)&pstJpegParam->u32Qfactor = *(u16 *)&pMVar3->stVencDeflicker;
                *(MI_U8 *)((int)&pstJpegParam->u32Qfactor + 2) = MVar1;
                break;
            case E_MI_VENC_GET_OUTPUT_PORT_PARAM:
                MVar12 = pMVar3->stOutPortParam.u32Height;
                pstJpegParam->u32Qfactor = pMVar3->stOutPortParam.u32Width;
                *(MI_U32 *)pstJpegParam->au8YQt = MVar12;
                break;
            case E_MI_VENC_I_SPLIT_CTL:
            LAB_60006e92:
                if (eType == E_MI_VENC_265_I_SPLIT_CTL)
                    goto LAB_60006e76;
        }
        goto LAB_60006c7e;
    }
    switch (eType)
    {
        case E_MI_VENC_BASE_MAX_STREAM_CNT:
            MVar14 = pMVar3->u32MaxStrmCnt;
            goto LAB_60006c66;
        default:
        LAB_60006b04:
            v5 = (u8 *)MI_ERR_VENC_UNDEFINED;
        LAB_60006b06:
            DBG_ERR(2982, "dev%u chn%u get param(0x%x) err:0x%x.\n", VeDev, VeChn, eType, (u32)v5);
            goto LAB_60006c80;
        case E_MI_VENC_BASE_RING_POOL_HANDLE:
            if (pMVar3->b2PoolExistandSwitchedto2nd == 0)
            {
                pvVar5 = pMVar3->hRingPoolHandle;
            }
            else
                pvVar5 = pMVar3->htmpRingPoolHandle;
            pstJpegParam->u32Qfactor = (MI_U32)pvVar5;
            pstJpegParam->au8YQt[0] = 0;
            pstJpegParam->au8YQt[1] = 0;
            pstJpegParam->au8YQt[2] = 0;
            pstJpegParam->au8YQt[3] = 0;
            if (pvVar5 == (MI_SYS_RINGPOOL_HANDLE)0x0)
            {
                v5 = (u8 *)MI_ERR_VENC_NULL_PTR;
                goto LAB_60006b06;
            }
            break;
        case E_MI_VENC_BASE_RC_PRIORITY:
            MVar14 = pMVar3->eRcPriority;
            goto LAB_60006c66;
        case E_MI_VENC_BASE_RC:
            EVar11 = MI_VENC_IMPL_GetParamRcAdvance(VeDev,VeChn,pMVar3->stChnAttr.stRcAttr.eRcMode, (MI_VENC_RcParam_t *)pstJpegParam);
            if (EVar11 != JPE_RCMOD_CQP)
            {
                pvVar4 = MI_SYS_Proc_FuncName();
                MVar15 = pMVar3->u32ChnId;
                MVar12 = pMVar3->pstDevRes->u32DevId;
                uVar22 = 0xad2;
                MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "dev%u chn%u set param err:0x%x\n", IS_PRINT_MATCH_venc, __FILE__, pvVar4, uVar22, pMVar3->pstDevRes->u32DevId, pMVar3->u32ChnId, EVar11);
                goto LAB_60006b04;
            }
            break;
        case E_MI_VENC_BASE_CROP:
            MVar12 = pMVar3->stUserDynamicParam.stUserCrop.stRect.u32Left;
            MVar15 = pMVar3->stUserDynamicParam.stUserCrop.stRect.u32Top;
            MVar13 = pMVar3->stUserDynamicParam.stUserCrop.stRect.u32Width;
            pstJpegParam->u32Qfactor = *(MI_U32 *)&pMVar3->stUserDynamicParam.stUserCrop;
            *(MI_U32 *)pstJpegParam->au8YQt = MVar12;
            *(MI_U32 *)(pstJpegParam->au8YQt + 4) = MVar15;
            *(MI_U32 *)(pstJpegParam->au8YQt + 8) = MVar13;
            pstJpegParam = (MI_VENC_ParamJpeg_t *)(pstJpegParam->au8YQt + 0xc);
            MVar14 = pMVar3->stUserDynamicParam.stUserCrop.stRect.u32Height;
        LAB_60006c66:
            pstJpegParam->u32Qfactor = MVar14;
            break;
        case E_MI_VENC_BASE_CHN_ATTR:
            memcpy(pstJpegParam,&pMVar3->stChnAttr,0x50);
            MVar12 = pstJpegParam->u32Qfactor;
            if (MVar12 == 3)
            {
            LAB_60006d5e:
                *(MI_U32 *)(pstJpegParam->au8YQt + 0x18) = pMVar3->stUserDynamicParam.u32SourceH;
                *(MI_U32 *)(pstJpegParam->au8YQt + 0x14) = pMVar3->stUserDynamicParam.u32SourceW;
            }
            else if (MVar12 == 4)
            {
                *(MI_U32 *)(pstJpegParam->au8YQt + 0x14) = pMVar3->stUserDynamicParam.u32SourceH;
                *(MI_U32 *)(pstJpegParam->au8YQt + 0x10) = pMVar3->stUserDynamicParam.u32SourceW;
            }
            else if (MVar12 == 2)
                goto LAB_60006d5e;
            break;
        case E_MI_VENC_BASE_FRAME_LOST_STRATEGY:
            pMVar19 = &pMVar3->stFrameLost;
            goto LAB_60006cb0;
        case E_MI_VENC_BASE_SUPER_FRAME_CFG:
            pMVar19 = (MI_VENC_ParamFrameLost_t *)&pMVar3->stSuperFrame;
        LAB_60006cb0:
            MVar12 = pMVar19->u32FrmLostBpsThr;
            MVar7 = pMVar19->eFrmLostMode;
            MVar15 = pMVar19->u32EncFrmGaps;
            pstJpegParam->u32Qfactor = *(MI_U32 *)pMVar19;
            *(MI_U32 *)pstJpegParam->au8YQt = MVar12;
            *(MI_VENC_FrameLostMode_e *)(pstJpegParam->au8YQt + 4) = MVar7;
            *(MI_U32 *)(pstJpegParam->au8YQt + 8) = MVar15;
    }
LAB_60006c7e:
    v5 = NULL;
LAB_60006c80:
    CamOsTsemUp(&pMVar3->semLock);
    return (MI_S32)v5;
}

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_VENC_RcAttr_t stRcAttr_00;
    MI_BOOL bVar1;
    MI_BOOL MVar2;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    u8 *puVar4;
    int iVar6;
    u8 *puVar7;
    MI_U32 MVar8;
    MI_U32 MVar9;
    MI_U32 MVar10;
    MI_VENC_ModType_e MVar11;
    u32 uVar12;
    MI_VENC_RcMode_e MVar13;
    MI_U32 local_b8;
    MI_U32 local_b4;
    MI_U32 u32UserFrcNum;
    MI_U32 u32UserFrcDen;
    MI_VENC_UserRcChnAttr_t stUserChnAttr;
    MI_VENC_Attr_t stTmpAttr;
    MI_VENC_RcAttr_t stRcAttr;

    if (((9 < (u32)VeDev) || (0x3f < (u32)VeChn)) || (pstAttr == NULL))
    {
        DBG_ERR(3002, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstAttr");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((pstChnRes == NULL) || (pstChnRes->bCreate == 0))
    {
        DBG_WRN(3010, "dev%u chn%u eType:%u is not created.\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);
    puVar4 = (u8 *)MI_VENC_CORE_ValidateResolution(VeDev,VeChn,pstAttr);
    if (puVar4 == NULL)
    {
        MVar8 = *pstChnRes->stCtx.pu32W;
        MVar9 = *pstChnRes->stCtx.pu32H;
        stTmpAttr.eType = pstAttr->stVeAttr.eType;
        stTmpAttr.stAttrH264e.u32MaxPicWidth = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
        stTmpAttr.stAttrH264e.u32MaxPicHeight = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
        stTmpAttr.stAttrH264e.u32BufSize = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
        stTmpAttr.stAttrH264e.u32Profile = pstAttr->stVeAttr.stAttrH264e.u32Profile;
        stTmpAttr.stAttrJpeg.u32PicWidth = pstAttr->stVeAttr.stAttrJpeg.u32PicWidth;
        stTmpAttr.stAttrH264e.u32PicWidth = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
        stTmpAttr.stAttrH264e.u32PicHeight = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
        stTmpAttr.stAttrH264e.u32BFrameNum = pstAttr->stVeAttr.stAttrH264e.u32BFrameNum;
        stTmpAttr.stAttrH264e.u32RefNum = pstAttr->stVeAttr.stAttrH264e.u32RefNum;
        if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            MVar10 = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
            if (stTmpAttr.stAttrH264e.u32Profile != MVar10)
            {
                pstChnRes->u32SetParam = pstChnRes->u32SetParam | 4;
                stTmpAttr.stAttrH264e.u32Profile = MVar10;
            }
        }
        iVar6 = CamOsMemcmp(&stTmpAttr,&pstChnRes->stChnAttr,0x28);
        if (iVar6 == 0)
        {
            bVar1 = 0;
            local_b8 = 0;
            local_b4 = 0;
        }
        else
        {
            MVar11 = pstAttr->stVeAttr.eType;
            if (MVar11 == E_MI_VENC_MODTYPE_H265E)
            {
            LAB_6000701e:
                local_b8 = stTmpAttr.stAttrH264e.u32PicWidth;
                local_b4 = stTmpAttr.stAttrH264e.u32PicHeight;
                stTmpAttr.stAttrH264e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
                stTmpAttr.stAttrH264e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
            }
            else
            {
                if (MVar11 != E_MI_VENC_MODTYPE_JPEGE)
                {
                    if (MVar11 != E_MI_VENC_MODTYPE_H264E)
                    {
                        puVar4 = (u8 *)MI_ERR_VENC_NOT_SUPPORT;
                        goto LAB_60007016;
                    }
                    goto LAB_6000701e;
                }
                local_b8 = stTmpAttr.stAttrJpeg.u32PicWidth;
                local_b4 = stTmpAttr.stAttrH264e.u32PicWidth;
                stTmpAttr.stAttrJpeg.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
                stTmpAttr.stAttrH264e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
            }
            iVar6 = CamOsMemcmp(&stTmpAttr,&pstChnRes->stChnAttr,0x28);
            if (iVar6 != 0)
            {
                DBG_ERR(3075, "dev%u chn%u stVeAttr allows only PicWidth/PicHeight/Profile change\n", VeDev, VeChn);
                puVar4 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
                goto LAB_60007016;
            }
            bVar1 = 1;
        }
        stRcAttr.eRcMode = pstAttr->stRcAttr.eRcMode;
        stRcAttr.stAttrH264Cbr.u32Gop = pstAttr->stRcAttr.stAttrH264Cbr.u32Gop;
        stRcAttr.stAttrH264Cbr.u32StatTime = pstAttr->stRcAttr.stAttrH264Cbr.u32StatTime;
        stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum = pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum;
        stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen = pstAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
        stRcAttr.stAttrH264Cbr.u32BitRate = pstAttr->stRcAttr.stAttrH264Cbr.u32BitRate ;
        stRcAttr.stAttrH264Cbr.u32FluctuateLevel = pstAttr->stRcAttr.stAttrH264Cbr.u32FluctuateLevel;
        stRcAttr.stAttrH264Vbr.u32MinQp = pstAttr->stRcAttr.stAttrH264Vbr.u32MinQp;
        stRcAttr.stAttrH264Ubr.eUbrMode = pstAttr->stRcAttr.stAttrH264Ubr.eUbrMode;
        stRcAttr.stAttrCvbr.u32LongTermMinBitRate = pstAttr->stRcAttr.stAttrCvbr.u32LongTermMinBitRate;
        iVar6 = CamOsMemcmp(&stRcAttr,&pstChnRes->stChnAttr.stRcAttr,0x28);
        if (iVar6 != 0)
        {
            stRcAttr_00.stAttrH264Cbr.u32Gop = stRcAttr.stAttrH264Cbr.u32Gop;
            stRcAttr_00.eRcMode = stRcAttr.eRcMode;
            stRcAttr_00.stAttrH264Cbr.u32StatTime = stRcAttr.stAttrH264Cbr.u32StatTime;
            stRcAttr_00.stAttrH264Cbr.u32SrcFrmRateDen = stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
            stRcAttr_00.stAttrH264Cbr.u32SrcFrmRateNum = stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum;
            stRcAttr_00.stAttrH264Cbr.u32BitRate = stRcAttr.stAttrH264Cbr.u32BitRate;
            stRcAttr_00.stAttrH264Cbr.u32FluctuateLevel = stRcAttr.stAttrH264Cbr.u32FluctuateLevel;
            stRcAttr_00.stAttrH264Vbr.u32MinQp = stRcAttr.stAttrH264Vbr.u32MinQp;
            stRcAttr_00.stAttrH264Ubr.eUbrMode = stRcAttr.stAttrH264Ubr.eUbrMode;
            stRcAttr_00.stAttrCvbr.u32LongTermMinBitRate = stRcAttr.stAttrCvbr.u32LongTermMinBitRate;
            puVar4 = (u8 *)_MI_VENC_IMPL_SetRcAttr(VeChn,stRcAttr_00,pstChnRes);
            if (puVar4 != NULL)
            {
                DBG_ERR(3089, "dev%u chn%u unable to set rc attr\n", VeDev, VeChn);
                goto LAB_60007016;
            }
            _MI_VENC_InitSwGop(pstChnRes);
        }
        if (((int)(pstChnRes->u32SetParam << 0x13) < 0) || (bVar1))
        {
            if (((stRcAttr.eRcMode & ~E_MI_VENC_RC_MODE_MJPEGFIXQP) == E_MI_VENC_RC_MODE_H264UBR) || (stRcAttr.eRcMode == E_MI_VENC_RC_MODE_UBR))
            {
                CamOsMemset(&stUserChnAttr,0,sizeof(stUserChnAttr));
                puVar4 = (u8 *) MI_VENC_CORE_UpdateUserAttr(pstAttr,&stUserChnAttr);
                if (puVar4 != NULL)
                {
                    DBG_ERR(3107, "dev%u chn %u unsupport ubr modtype %d\n", VeDev, VeChn, pstAttr->stVeAttr.eType);
                    goto LAB_60007016;
                }
                iVar6 = CamOsMemcmp(&stUserChnAttr,&pstChnRes->stUserChnAttr,sizeof(stUserChnAttr));
                if (iVar6 == 0)
                    goto LAB_600071e0;
                pstChnRes->stUserChnAttr = stUserChnAttr;
                uVar12 = pstChnRes->u32UbrFlag;
                if (-1 < (int)(uVar12 << 0x1d))
                    uVar12 = uVar12 >> 1;
                uVar12 = uVar12 | 2;
            }
            else
            {
                uVar12 = pstChnRes->u32UbrFlag;
                if ((int)(uVar12 << 0x1d) < 0)
                {
                    uVar12 = uVar12 & 0xfffffffd;
                }
                else
                    uVar12 = uVar12 >> 1;
            }
            pstChnRes->u32UbrFlag = uVar12 | 4;
        }
    LAB_600071e0:
        MVar13 = pstChnRes->stChnAttr.stRcAttr.eRcMode;
        if (((MVar13 & ~E_MI_VENC_RC_MODE_MJPEGFIXQP) == E_MI_VENC_RC_MODE_H264UBR) || (MVar13 == E_MI_VENC_RC_MODE_UBR))
            MI_VENC_CORE_ExecUserRcFunc(VeDev,VeChn,pstChnRes);
        puVar4 = (u8 *)MI_VENC_CORE_VerifyFps(pstAttr,&u32UserFrcNum,&u32UserFrcDen);
        if (puVar4 == NULL)
        {
            MVar2 = MI_VENC_CORE_IsH26xDevice(VeDev);
            if (((MVar2 != 0) && ((int)(pstChnRes->u32SetParam << 0x13) < 0)) && (pstChnRes->u32LastFrcNum * u32UserFrcDen - u32UserFrcNum * pstChnRes->u32LastFrcDen != 0))
            {
                puVar7 = (u8 *)MI_VENC_CORE_ConfigFrcPort(VeDev,VeChn,u32UserFrcNum,u32UserFrcDen);
                if (puVar7 != NULL)
                {
                    DBG_ERR(3143, "dev%u chn%u ConfigFrcPort failed\n", VeDev, VeChn);
                    puVar4 = puVar7;
                    goto LAB_60007016;
                }
                uVar12 = VeDev;
                MVar10 = u32UserFrcNum;
                MI_VENC_INFO(3146, "ms[%lld] dev%u chn%u frame rate: (%u,%u)->(%u,%u)\n", mi_sys_get_boot_time_in_ns() / 1000000, VeDev, VeChn, pstChnRes->u32LastFrcNum, pstChnRes->u32LastFrcDen, u32UserFrcNum, u32UserFrcDen);
                pstChnRes->u32LastFrcNum = u32UserFrcNum;
                pstChnRes->u32LastFrcDen = u32UserFrcDen;
            }
            memcpy(&pstChnRes->stChnAttr,pstAttr,0x50);
            if (bVar1)
            {
                pstChnRes->stUserDynamicParam.bSetRes = 1;
                *pstChnRes->stCtx.pu32W = MVar8;
                *pstChnRes->stCtx.pu32H = MVar9;
                pstChnRes->stCtx.u32EncW = *pstChnRes->stCtx.pu32W;
                pstChnRes->stCtx.u32EncH = *pstChnRes->stCtx.pu32H;
                pstChnRes->stUserDynamicParam.u32SourceW = local_b8;
                pstChnRes->stUserDynamicParam.u32SourceH = local_b4;
                MI_VENC_CORE_ClearUserAttrIfResChange(VeDev,VeChn);
                pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffb7f5f;
            }
            pstChnRes->u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt + 1;
            goto LAB_60007016;
        }
        DBG_ERR(3132, "dev%u chn%u VerifyFps failed\n", VeDev, VeChn);
    }
    else
    {
        DBG_ERR(3019, "dev%u chn%u invalid video resolution\n", VeDev, VeChn);
    }
LAB_60007016:
    CamOsTsemUp(&pstChnRes->semLock);
    return (MI_S32)puVar4;
}

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_VENC_CORE_ChnRes_t *pMVar2;
    u8 *puVar3;

    if (((9 < (u32)VeDev) || (0x3f < (u32)VeChn)) || (pstStream == NULL))
    {
        DBG_ERR(3196, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStream");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((pMVar2 == NULL) || (pMVar2->bCreate == 0))
    {
        DBG_WRN(3204, "dev%u chn%u is not created.\n", VeDev, VeChn);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_GET_STREAM);
    CamOsTsemDown(&pMVar2->semLock);
    switch (pMVar2->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstStream->stH264Info.u32UpdateAttrCnt = pMVar2->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstStream->stH264Info.eRefSliceType = pMVar2->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstStream->stH264Info.u32PSkipMbNum = pMVar2->u32UpdateAttrCnt;
            break;
        default:
            puVar3 = (u8 *)MI_ERR_VENC_NOT_CONFIG;
            DBG_ERR(3232, "dev%u chn%u unknown module type %d\n", VeDev, VeChn, pMVar2->stChnAttr.stVeAttr.eType);
            goto LAB_600074a4;
        case E_MI_VENC_MODTYPE_MAX:
            break;
    }
    puVar3 = NULL;
    CamOsAtomicIncReturn(&pMVar2->StreamRefCnt);
    pMVar2->u32LeftStreamBytes = pMVar2->u32LeftStreamBytes - pstStream->u32PackCount;
    pMVar2->u32GetStreamCnt = pMVar2->u32GetStreamCnt + 1;
LAB_600074a4:
    CamOsTsemUp(&pMVar2->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pMVar2->pstDevRes->u32DevId,pMVar2->u32ChnId,E_MI_VENC_FLOW_ID_GET_STREAM);
    return (MI_S32)puVar3;
}

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_VENC_CORE_ChnRes_t *pMVar2;
    int iVar3;
    MI_SYS_RINGPOOL_HANDLE pvVar4;
    u8 *v2;

    if ((((u32)VeDev < 10) && ((u32)VeChn < 0x40)) && (pstStream != NULL))
    {
        pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
        if ((pMVar2 == NULL) || (pMVar2->bCreate == 0))
        {
            v2 = (u8 *)MI_ERR_VENC_UNEXIST;
            DBG_WRN(3268, "dev%u chn%u is not created.\n", VeDev, VeChn);
        }
        else
        {
            MI_VENC_DEBUG_EndRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
            MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM);
            MI_VENC_DEBUG_StartRecordStatTimeIntvl(VeDev,VeChn,E_MI_VENC_FLOW_ID_RELEASE_STREAM);
            CamOsTsemDown(&pMVar2->semLock);
            iVar3 = CamOsAtomicRead(&pMVar2->StreamRefCnt);
            if (iVar3 == 0)
            {
                v2 = (u8 *)MI_ERR_VENC_NOBUF;
                DBG_WRN(3282, "dev%u chn%u pstRingPoolInfo->refCnt:%d\n", VeDev, VeChn, 0);
            }
            else
            {
                CamOsAtomicDecReturn(&pMVar2->StreamRefCnt);
                if (pMVar2->b2PoolExistandSwitchedto2nd == 0)
                {
                    pvVar4 = pMVar2->hRingPoolHandle;
                }
                else
                    pvVar4 = pMVar2->htmpRingPoolHandle;
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum (pvVar4,(MI_S16)pMVar2->u32ChnId,0,&pMVar2->u32RingBufTotalCount);
                if ((pMVar2->u32RingBufTotalCount == 0) && (pMVar2->htmpRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0))
                {
                    if (pMVar2->b2PoolExistandSwitchedto2nd == 0)
                    {
                        v2 = NULL;
                    }
                    else
                    {
                        v2 = NULL;
                        if (pMVar2->ref_cnt == 0)
                        {
                            v2 = (u8 *) g_mi_sys_internal_apis.mi_sys_RingPool_Destroy (pMVar2->pstDevRes->hMiDev,(MI_S16)pMVar2->u32ChnId, pMVar2->htmpRingPoolHandle);
                            if (v2 != NULL)
                                DBG_ERR(3306, "mi_sys_RingPool_Destroy error %x\n", (u32)v2);
                            CamOsTsemDown(&pMVar2->stPollSemlock);
                            pMVar2->b2PoolExistandSwitchedto2nd = 0;
                            pMVar2->htmpRingPoolHandle = (MI_SYS_RINGPOOL_HANDLE)0x0;
                            CamOsTsemUp(&pMVar2->stPollSemlock);
                        }
                    }
                }
                else
                    v2 = NULL;
                pMVar2->u32RlsStreamCnt = pMVar2->u32RlsStreamCnt + 1;
            }
            CamOsTsemUp(&pMVar2->semLock);
            MI_VENC_DEBUG_EndRecordStatTimeIntvl(pMVar2->pstDevRes->u32DevId,pMVar2->u32ChnId,E_MI_VENC_FLOW_ID_RELEASE_STREAM);
        }
    }
    else
    {
        v2 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
        DBG_ERR(3261, "dev%u chn%u %s invalid\n", VeDev, VeChn, "pstStream");
    }
    return (MI_S32)v2;
}

static MI_S32 _MI_VENC_IMPL_SetRoiCfgParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32                          s32Ret;
    MI_VENC_RoiCfg_t               *pstMiRoi      = pstVencRoiCfg;
    MI_PHY                          phyAddr       = 0;
    char                            szBufName[32] = {0};
    MI_U32                          u32PicWidth;
    MI_U32                          u32PicHeight;
    MI_VENC_CORE_CustomerMapInfo_t  stCustomerMapInfo;
    MI_VENC_IMPL_Dev_e              eDevType;
    MI_VENC_CORE_DevRes_t          *pstDevRes;

    if (pstMiRoi->u32Index >= MI_VENC_MAX_ROI_NUM)
    {
        DBG_ERR(0xd0d, "dev%u chn%u wrong index:%u\n", VeDev, VeChn, pstMiRoi->u32Index);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(0xd15, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        return MI_ERR_VENC_NOTREADY;
    }

    if (pstMiRoi->bEnable)
    {
        if (pstChnRes->stAdvCustRcAttr.bEnableQPMap || pstChnRes->stAdvCustRcAttr.bEnableModeMap)
        {
            DBG_ERR(0xd21, "dev%u chn%u type[%d] already set custom map, not support roi\n", VeDev, VeChn, pstChnRes->eDevType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        u32PicWidth  = pstChnRes->stCtx.u32EncW;
        u32PicHeight = pstChnRes->stCtx.u32EncH;
        if (pstMiRoi->stRect.u32Left > u32PicWidth || pstMiRoi->stRect.u32Top > u32PicHeight
            || pstMiRoi->stRect.u32Left + pstMiRoi->stRect.u32Width > u32PicWidth
            || pstMiRoi->stRect.u32Top + pstMiRoi->stRect.u32Height > u32PicHeight || !pstMiRoi->stRect.u32Width || !pstMiRoi->stRect.u32Height)
        {
            DBG_ERR(0xd2a, "dev%u chn%u ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n", VeDev, VeChn,
                    pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height, u32PicWidth,
                    u32PicHeight);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            if ((pstMiRoi->stRect.u32Top & 0xf) && (pstMiRoi->stRect.u32Left & 0xf) && (pstMiRoi->stRect.u32Width & 0xf)
                && (pstMiRoi->stRect.u32Height & 0xf))
            {
                DBG_ERR(0xd36, "dev%u chn%u all members in H.264 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 16-aligned\n", VeDev, VeChn,
                        pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            if ((pstMiRoi->stRect.u32Top & 0x1f) && (pstMiRoi->stRect.u32Left & 0x1f) && (pstMiRoi->stRect.u32Width & 0x1f)
                && (pstMiRoi->stRect.u32Height & 0x1f))
            {
                DBG_ERR(0xd42, "dev%u chn%u all members in H.265 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 32-aligned\n", VeDev, VeChn,
                        pstMiRoi->stRect.u32Left, pstMiRoi->stRect.u32Top, pstMiRoi->stRect.u32Width, pstMiRoi->stRect.u32Height);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else
        {
            DBG_ERR(0xd4b, "dev%u chn%u unsupported type:%u\n", VeDev, VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
        }

        eDevType = pstChnRes->eDevType;
        if (!pstMiRoi->bAbsQp)
        {
            if (pstMiRoi->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax || pstMiRoi->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
            {
                DBG_ERR(0xd53, "the relative qp must be in the range of [%d, %d]\n", pstDevRes->astSWSpec[eDevType].s32RelativeQpMin,
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        else if (pstMiRoi->s32Qp > MI_VENC_MAX_QP || pstMiRoi->s32Qp < MI_VENC_MIN_QP)
        {
            DBG_ERR(0xd5b, "the abs qp must be in the range of [%d, %d]\n", MI_VENC_MIN_QP, MI_VENC_MAX_QP);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag
            && pstChnRes->stUserDynamicParam.stUserRoi.u8AbsRoi != pstMiRoi->bAbsQp)
        {
            DBG_ERR(0xd61, "cur mb absqp error %d %d %d\n", pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag,
                    pstChnRes->stUserDynamicParam.stUserRoi.u8AbsRoi, pstMiRoi->bAbsQp);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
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

    if (!pstChnRes->stCustMap[0].phyAddr)
    {
        CamOsMemset(&stCustomerMapInfo, 0, sizeof(stCustomerMapInfo));
        stCustomerMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32MaxW;
        stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32MaxH;
        MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustomerMapInfo);
        if (!stCustomerMapInfo.u32CustmapSize)
        {
            DBG_ERR(0xd7f, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, 0);
        s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                                                      stCustomerMapInfo.u32CustmapSize, &phyAddr, FALSE);
        if (s32Ret)
        {
            DBG_ERR(3472, "dev%u chn%u AllocChnHeap err:0x%x\n", VeDev, VeChn, s32Ret);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        pstChnRes->stCustMap[0].phyAddr  = phyAddr;
        pstChnRes->stCustMap[0].pVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(phyAddr, stCustomerMapInfo.u32CustmapSize, FALSE);
        pstChnRes->stCustMap[0].eState   = E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET;
        CamOsMemset(pstChnRes->stCustMap[0].pVirAddr, MI_VENC_CUSTMAP_DEFAULT_QP, stCustomerMapInfo.u32CustmapSize);
        pstChnRes->u32SetParam |= MI_VENC_PARAM_CUST_MAP;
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
        DBG_ERR(0xda7, "dev%u chn%u dev is NULL\n", VeDev, VeChn);
        return MI_ERR_VENC_NOTREADY;
    }
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        DBG_ERR(0xdae, "dev%u don't support crop in such bind type:%u\n", VeDev, pstChnRes->eBindType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->pstPrevChnRes || pstChnRes->pstNextChnRes || pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(0xdb6, "dev%u chn%u don't support crop when bind next chn or ifc modeprechn:0x%px, nextchn:0x%px, compressmode:%u\n", VeDev, VeChn,
                pstChnRes->pstPrevChnRes, pstChnRes->pstNextChnRes, pstChnRes->eInputCompressMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (bEnable)
    {
        eDevType = pstChnRes->eDevType;
        stRect   = pstCropCfg->stRect;
        if (!pstDevRes->stAlign.u32AlignCropX || !pstDevRes->stAlign.u32AlignCropY)
        {
            DBG_ERR(0xdc3, "The crop of this dev%u chn%u is not set\n", VeDev, VeChn);
            return MI_ERR_VENC_NOT_SUPPORT;
        }
        if (stRect.u32Width & (pstDevRes->stAlign.u32AlignW - 1))
        {
            DBG_ERR(0xdca, "dev%u chn%u u32Width:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Width, pstDevRes->stAlign.u32AlignW);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Height & (pstDevRes->stAlign.u32AlignH - 1))
        {
            DBG_ERR(0xdd2, "dev%u chn%u u32Height:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Height, pstDevRes->stAlign.u32AlignH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Left & (pstDevRes->stAlign.u32AlignCropX - 1))
        {
            DBG_ERR(0xdda, "dev%u chn%u u32Left:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Left, pstDevRes->stAlign.u32AlignCropX);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Top & (pstDevRes->stAlign.u32AlignCropY - 1))
        {
            DBG_ERR(0xde2, "dev%u chn%u u32Top:%u should be a multiple of %d.\n", VeDev, VeChn, stRect.u32Top, pstDevRes->stAlign.u32AlignCropY);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Width < pstDevRes->astSpec[eDevType].u32MinWidth
            || stRect.u32Width + stRect.u32Left > pstChnRes->stUserDynamicParam.u32SourceW)
        {
            DBG_ERR(0xdeb, "dev%u chn%u set crop param illegal.u32Width:%d u32Left:%d u32MinWidth:%d PicWidth:%d\n", VeDev, VeChn, stRect.u32Width,
                    stRect.u32Left, pstDevRes->astSpec[eDevType].u32MinWidth, pstChnRes->stUserDynamicParam.u32SourceW);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (stRect.u32Height < pstDevRes->astSpec[eDevType].u32MinHeight
            || stRect.u32Height + stRect.u32Top > pstChnRes->stUserDynamicParam.u32SourceH)
        {
            DBG_ERR(0xdf4, "dev%u chn%u set crop param illegal.u32Height:%d u32Top:%d u32MinHeight:%d PicHeight:%d\n", VeDev, VeChn,
                    stRect.u32Height, stRect.u32Top, pstDevRes->astSpec[eDevType].u32MinHeight, pstChnRes->stUserDynamicParam.u32SourceH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE
            && stRect.u32Top + MI_VENC_ALIGN32_UP(stRect.u32Height) > MI_VENC_ALIGN32_UP(pstChnRes->stUserDynamicParam.u32SourceH))
        {
            DBG_ERR(0xdfe, "Crop Y:%u + H:%u(32 align:%u) over than pic_height:%d(32 align:%d)\n", stRect.u32Top, stRect.u32Height,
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
        DBG_ERR(0xe3f, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX
        || ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
             || (g_stMiVencModParam.use_ring_ref && MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId)))
            && pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE))
    {
        DBG_ERR(0xe45, "dev%u super frame not support bind :%u Refring:%d  mode:%u\n", VeDev, pstChnRes->eBindType, g_stMiVencModParam.use_ring_ref,
                pstSuperFrmParam->eSuperFrmMode);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstSuperFrmParam->eSuperFrmMode != E_MI_VENC_SUPERFRM_NONE && !pstSuperFrmParam->u32SuperIFrmBitsThr
        && !pstSuperFrmParam->u32SuperPFrmBitsThr)
    {
        DBG_ERR(0xe4d, "dev%u illegal Thr: %u %u\n", VeDev, pstSuperFrmParam->u32SuperIFrmBitsThr, pstSuperFrmParam->u32SuperPFrmBitsThr);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->u8MaxTaskCnt > 1
        && pstSuperFrmParam->eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        DBG_WRN(0xe55, "dev%u chn %u jpeg q2 not support reencode\n", VeDev, VeChn);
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
        DBG_ERR(0xe93, "dev%u chn%u apply addr invalid:%llx, cust map (%d):%llx\n", VeDev, VeChn, phyAddr, i, pstChnRes->stCustMap[i].phyAddr);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize)
{
    void *pvVar2;
    u32 v4;
    int iVar3;
    int iVar4;
    int iVar6;
    MI_VENC_CORE_CustMap_t *pMVar7;
    MI_PHY *local_68;
    MI_PHY phyAddr;
    MI_VENC_CORE_CustomerMapInfo_t stCustomerMapInfo;
    char szBufName[32];

    phyAddr = 0;
    szBufName[0] = 0;
    szBufName[1] = 0;
    szBufName[2] = 0;
    szBufName[3] = 0;
    memset(szBufName + 4,0,0x1c);
    if (pPhyAddr == NULL)
    {
        DBG_ERR(3746, "%s null ptr\n", "pPhyAddr");
    }
    else
    {
        if (pu32MaxSize != NULL)
        {
            CamOsMemset(&stCustomerMapInfo,0,0xc);
            stCustomerMapInfo.u32PicWidth = *pstChnRes->stCtx.pu32MaxW;
            stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32MaxH;
            MI_VENC_CORE_GetCustomMapSize(pstChnRes,&stCustomerMapInfo);
            if (stCustomerMapInfo.u32CustmapSize == 0)
            {
                DBG_ERR(3756, "dev%u chn%u type[%d] Get cust map size error\n", VeDev, VeChn, pstChnRes->eDevType);
            }
            else
            {
                if (pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag == 0)
                {
                    pMVar7 = pstChnRes->stCustMap;
                    iVar4 = 0;
                    local_68 = pPhyAddr;
                    do
                    {
                        iVar3 = (int)pMVar7->phyAddr;
                        iVar6 = *(int *)((int)&pMVar7->phyAddr + 4);
                        if (iVar3 == 0 && iVar6 == 0)
                        {
                            CamOsSnprintf(szBufName,0x20,"venc-map-%d-%d",pstChnRes->u32ChnId,iVar4);
                            v4 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc (pstChnRes->pstDevRes->hMiDev,(MI_S16)VeChn,NULL, (MI_U8 *)szBufName,stCustomerMapInfo.u32CustmapSize,&phyAddr,0);
                            if (v4 != 0)
                            {
                                DBG_ERR(3786, "dev%u chn%u mi_sys_MMA_Alloc err:0x%x\n", VeDev, VeChn, v4);
                                return MI_ERR_VENC_NOT_CONFIG;
                            }
                            *(int *)&pMVar7->phyAddr = (int)phyAddr;
                            *(int *)((int)&pMVar7->phyAddr + 4) = *(u32 *)((char *)&phyAddr + 4);
                            pvVar2 = g_mi_sys_internal_apis.mi_sys_Vmap (phyAddr, stCustomerMapInfo.u32CustmapSize,0);
                            pMVar7->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                            pMVar7->pVirAddr = pvVar2;
                            *(int *)local_68 = (int)phyAddr;
                            *(int *)((int)local_68 + 4) = *(u32 *)((char *)&phyAddr + 4);
                            CamOsMemset(pMVar7->pVirAddr,0x20,stCustomerMapInfo.u32CustmapSize);
                        }
                        else
                        {
                            *(int *)local_68 = iVar3;
                            *(int *)((int)local_68 + 4) = iVar6;
                        }
                        iVar4 = iVar4 + 1;
                        pMVar7 = pMVar7 + 1;
                        local_68 = local_68 + 1;
                    } while (iVar4 != 3);
                    *pu32MaxSize = stCustomerMapInfo.u32CustmapSize;
                    return 0;
                }
                DBG_ERR(3762, "dev%u chn%u type[%d] already set roi, not support custom map\n", VeDev, VeChn, pstChnRes->eDevType);
            }
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        DBG_ERR(3747, "%s null ptr\n", "pu32MaxSize");
    }
    return MI_ERR_VENC_NULL_PTR;
}

MI_S32 MI_VENC_IMPL_ReleaseFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE hHandle)
{
    u8 *puVar2;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    if ((((u32)VeDev < 10) && ((u32)VeChn < 0x40)) && ((MI_SYS_RINGPOOL_HANDLE)(unsigned long)hHandle != (MI_SYS_RINGPOOL_HANDLE)0x0))
    {
        pMVar3 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
        if ((pMVar3 == NULL) || (pMVar3->bCreate == 0))
        {
            DBG_WRN(3816, "dev%u chn%u is not created.\n", VeDev, VeChn);
            puVar2 = (u8 *)MI_ERR_VENC_UNEXIST;
        }
        else
        {
            CamOsTsemDown(&pMVar3->semLock);
            if (pMVar3->pstDevRes->bBspRingEnable != 0)
            {
                CamOsMemset(&stRingPoolRecord,0,0x58);
                g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordUnrelease ((MI_SYS_RINGPOOL_HANDLE)(unsigned long)hHandle,(MI_S16)VeChn,&stRingPoolRecord,0,0);
                MI_VENC_CORE_ReleaseBspRingBuffer(VeDev,VeChn,&stRingPoolRecord);
            }
            CamOsTsemUp(&pMVar3->semLock);
            puVar2 = NULL;
        }
    }
    else
    {
        DBG_ERR(3811, "dev%u chn%u %s invalid\n", VeDev, VeChn, "(MI_SYS_RINGPOOL_HANDLE)(MI_VIRT)hHandle");
        puVar2 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return (MI_S32)puVar2;
}

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    mi_sys_ChipIdx_e mVar2;
    MI_VENC_CORE_DevRes_t *p0;
    u32 uVar3;
    u8 *puVar4;

    if (pstInitParam == NULL)
    {
        puVar4 = (u8 *)MI_ERR_VENC_NULL_PTR;
        DBG_ERR(3842, "%s null ptr\n", "pstInitParam");
    }
    else if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        puVar4 = (u8 *)MI_ERR_VENC_INVALID_DEVID;
        DBG_ERR(3842, "dev%d invalid\n", VeDev);
    }
    else
    {
        mVar2 = MI_VENC_PLATFORM_GetChipIdx();
        if (mVar2 < E_MI_SYS_CHIP_IDX_MAX)
        {
            CamOsTsemDown(&g_stModRes.semLock);
            if (g_stModRes.u8InitDev[VeDev] == 0)
            {
                p0 = MI_VENC_CORE_AllocDevResHandle(VeDev);
                CamOsMemset(p0,0,1000);
                MI_VENC_IMPL_GetDefaultDevMaxResolution(VeDev,&p0->u32DevMaxWidth,&p0->u32DevMaxHeight);
                uVar3 = pstInitParam->u32MaxWidth;
                if ((uVar3 * pstInitParam->u32MaxHeight - 0xe1000 < 0xd2f001) && (uVar3 < 0xf01))
                {
                    p0->u32DevMaxWidth = uVar3;
                    p0->u32DevMaxHeight = pstInitParam->u32MaxHeight;
                }
                else
                    DBG_WRN(3880, "dev%d init W/H Invalid(%dx%d) min:(1280x720) max(%dx%d) use default(%dx%d)\n", VeDev, pstInitParam->u32MaxWidth, pstInitParam->u32MaxHeight, 0xf00, 0xf00, p0->u32DevMaxWidth, p0->u32DevMaxHeight);
                puVar4 = (u8 *)MI_VENC_CORE_CreateDevice(VeDev);
                if (puVar4 == NULL)
                {
                    g_stModRes.u8InitDev[VeDev] = g_stModRes.u8InitDev[VeDev] + 1;
                }
                else
                    MI_VENC_CORE_DestroyDevice(VeDev);
                CamOsTsemUp(&g_stModRes.semLock);
            }
            else
            {
                DBG_WRN(3856, "dev%d has already init\n", VeDev);
                puVar4 = (u8 *)MI_ERR_VENC_EXIST;
                g_stModRes.u8InitDev[VeDev] = g_stModRes.u8InitDev[VeDev] + 1;
                CamOsTsemUp(&g_stModRes.semLock);
            }
        }
        else
        {
            puVar4 = (u8 *)MI_ERR_VENC_NOT_SUPPORT;
            DBG_WRN(3848, "unknow chip:%d\n", MI_VENC_PLATFORM_GetChipIdx());
        }
    }
    return (MI_S32)puVar4;
}

MI_S32 MI_VENC_IMPL_SetParamPenalty(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_Penalty_t *pstImplPenalty)
{
    MI_VENC_CORE_ChnRes_t *pMVar1;
    MI_S32 MVar3;
    MS_S32 MVar4;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar5;
    MS_S32 (*UNRECOVERED_JUMPTABLE)(void *, MHAL_VENC_IMPL_Penalty_t *);

    pMVar1 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    pMVar5 = pMVar1->pstDevRes->pstHalDevCb;
    if (pMVar5 == NULL)
    {
        DBG_ERR(3913, "%s null ptr\n", "pstHalDevCb");
        MVar3 = -0x5ffddffa;
    }
    else
    {
        UNRECOVERED_JUMPTABLE = pMVar5->SetParamPenalty;
        if (UNRECOVERED_JUMPTABLE != NULL)
        {
            MVar4 = (*UNRECOVERED_JUMPTABLE)(pMVar1->hInst,pstImplPenalty);
            return MVar4;
        }
        MVar3 = 0;
    }
    return MVar3;
}

MI_S32 MI_VENC_IMPL_SetParamScalinglist(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_Scalinglist_t *pstScalinglist)
{
    MI_VENC_CORE_ChnRes_t *     pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(0xf59, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstHalDevCb->SetParamScalinglist)
    {
        return pstHalDevCb->SetParamScalinglist(pstChnRes->hInst, pstScalinglist);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetParamDefloat(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 u8DefloatLevel)
{
    MI_VENC_CORE_ChnRes_t *pMVar1;
    MI_S32 MVar3;
    MS_S32 MVar4;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar5;
    MS_S32 (*UNRECOVERED_JUMPTABLE)(void *, MS_U8);

    pMVar1 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    pMVar5 = pMVar1->pstDevRes->pstHalDevCb;
    if (pMVar5 == NULL)
    {
        DBG_ERR(3944, "%s null ptr\n", "pstHalDevCb");
        MVar3 = -0x5ffddffa;
    }
    else
    {
        UNRECOVERED_JUMPTABLE = pMVar5->SetParamDefloat;
        if (UNRECOVERED_JUMPTABLE != NULL)
        {
            MVar4 = (*UNRECOVERED_JUMPTABLE)(pMVar1->hInst,u8DefloatLevel);
            return MVar4;
        }
        MVar3 = 0;
    }
    return MVar3;
}

MI_S32 MI_VENC_IMPL_SetParamDumpBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_DumpBuffer_t *pstDumpBuffer)
{
    MI_VENC_CORE_ChnRes_t *     pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(0xf7e, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstHalDevCb->SetParamDumpBuffer)
    {
        return pstHalDevCb->SetParamDumpBuffer(pstChnRes->hInst, pstDumpBuffer);
    }
    return MI_SUCCESS;
}
