#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_ive_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../ive/hal_common/drv_ive_st.h"
#include "../ive/mi_ive_debug.h"
#include "debug/mi_ive_debug_interspace.h"
#include "hal_debug.h"

#define IVE_TIMEOUT_REC_NUM 8U

static void _MI_IVE_DEBUG_Op2Str(MI_SYS_DEBUG_HANDLE_t handle, MI_IVE_DEBUG_Op_e eOp);
static void _MI_IVE_DEBUG_PrintfConfigInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8Idx, ive_ioc_config *pstConfig);

MI_IVE_DEBUG_ModDbgParam_t **g_ppstIveModDbgParam;

static __always_inline void _MI_IVE_DEBUG_PrintfSignedMask(MI_SYS_DEBUG_HANDLE_t handle, const MI_U8 *pu8Mask)
{
    int i;

    handle.OnPrintOut(handle, "%48s%6s\n", "", "mask:");
    for (i = 0; i < 5; i++, pu8Mask += 5)
    {
        handle.OnPrintOut(handle, "%54s%4d%4d%4d%4d%4d\n", "", (MI_S8)pu8Mask[0], (MI_S8)pu8Mask[1], (MI_S8)pu8Mask[2], (MI_S8)pu8Mask[3], (MI_S8)pu8Mask[4]);
    }
}

static __always_inline void _MI_IVE_DEBUG_PrintfMask(MI_SYS_DEBUG_HANDLE_t handle, const MI_U8 *pu8Mask)
{
    int i;

    handle.OnPrintOut(handle, "%5s\n", "mask:");
    for (i = 0; i < 5; i++, pu8Mask += 5)
    {
        handle.OnPrintOut(handle, "%54s%4d%4d%4d%4d%4d\n", "", pu8Mask[0], pu8Mask[1], pu8Mask[2], pu8Mask[3], pu8Mask[4]);
    }
}

static __always_inline void _MI_IVE_DEBUG_PrintfCsc(MI_SYS_DEBUG_HANDLE_t handle, const ive_ioc_coeff_csc *pstCsc)
{
    int i;

    for (i = 0; i < 9; i += 3)
    {
        handle.OnPrintOut(handle, "%54s%4x%4x%4x\n", "", pstCsc->coeff[i], pstCsc->coeff[i + 1], pstCsc->coeff[i + 2]);
    }
    handle.OnPrintOut(handle, "%48s%8s%4x%4x%4x\n", "", "offset:", pstCsc->offset[0], pstCsc->offset[1], pstCsc->offset[2]);
    handle.OnPrintOut(handle, "%48s%7s\n", "", "clamp:");
    for (i = 0; i < 3; i++)
    {
        handle.OnPrintOut(handle, "%54s%3d%4d\n", "", pstCsc->clamp[i].clamp_low, pstCsc->clamp[i].clamp_high);
    }
}

static void _MI_IVE_DEBUG_PrintfRequestListInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pDevData)
{
    MI_IVE_DEBUG_ProcfsOps_t *pstProcfsOps;
    u8 u8Val;

    if (((*g_ppstIveModDbgParam != NULL) && (pstProcfsOps = (*g_ppstIveModDbgParam)->pstIveProcfsOps, pstProcfsOps != NULL) ) && (pstProcfsOps->mi_ive_debug_GetRequestListStatus))
    {
        handle.OnPrintOut(handle, "------------------------------MI_IVE Reqeust List Info--------------------------------\n" );
        handle.OnPrintOut(handle, "%3s%13s%13s%13s%12s%11s\n", "No.", "1stTaskState", "ReadyTaskCnt", "DoingTaskCnt", "DoneTaskCnt", "InQTaskCnt");
        for (u8Val = 0; u8Val < (u32)(*g_ppstIveModDbgParam)->u8RequestListNum; u8Val++ )
        {
            MI_S8 s81stTaskState = -1;
            MI_U8 au8TaskCnt[4]  = {0};

            (*g_ppstIveModDbgParam)->pstIveProcfsOps->mi_ive_debug_GetRequestListStatus(u8Val, pDevData, &s81stTaskState, au8TaskCnt);
            handle.OnPrintOut(handle, "%3d%13d%13d%13d%12d%11d\n", u8Val, s81stTaskState, au8TaskCnt[0], au8TaskCnt[1], au8TaskCnt[2], au8TaskCnt[3]);
        }
    }
}

static void _MI_IVE_DEBUG_PrintfChnsUsrInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_IVE_UserDebugInfo_t *pstInfo;
    MI_BOOL bTitle = TRUE;
    MI_BOOL bFirst;
    int s32Chn;
    int i;

    for (s32Chn = 0; s32Chn < 256; s32Chn++)
    {
        CamOsMutexLock(&(*g_ppstIveModDbgParam)->stChnMutex[s32Chn]);
        pstInfo = (*g_ppstIveModDbgParam)->pDebugMemKnlVa[s32Chn];
        if (pstInfo)
        {
            if (bTitle)
            {
                handle.OnPrintOut(handle, "-----------------------------------MI_IVE Chns Info-----------------------------------\n");
                handle.OnPrintOut(handle, "%6s%13s%9s%10s%13s%12s%12s%12s%16s\n", "ChnId", "CurOp", "CurWidth", "CurHeight", "OpHistroy", "LastApiCost", "HwCallTimes", "SwCallTimes", "HwSwitchSwTimes");
                bTitle = FALSE;
            }
            handle.OnPrintOut(handle, "%6d", s32Chn);
            _MI_IVE_DEBUG_Op2Str(handle, pstInfo->eCurOp);
            handle.OnPrintOut(handle, "%9d%10d", pstInfo->u16CurWidth, pstInfo->u16CurHeight);
            bFirst = TRUE;
            for (i = 0; i < 8; i++)
            {
                if (pstInfo->u32HwCallTimes[i] == 0 && pstInfo->u32SwCallTimes[i] == 0)
                {
                    continue;
                }
                if (!bFirst)
                {
                    handle.OnPrintOut(handle, "%38s", "");
                }
                _MI_IVE_DEBUG_Op2Str(handle, pstInfo->u8RecordOpArr[i]);
                handle.OnPrintOut(handle, "%10uus%12u%12u%16u\n", pstInfo->u32ApiTimeCostNs[i] / 1000, pstInfo->u32HwCallTimes[i], pstInfo->u32SwCallTimes[i], pstInfo->u32HwSwitchSwTimes[i]);
                bFirst = FALSE;
            }
        }
        CamOsMutexUnlock(&(*g_ppstIveModDbgParam)->stChnMutex[s32Chn]);
    }
}

static MI_S32 _MI_IVE_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    if (g_ppstIveModDbgParam == NULL)
    {
        DBG_ERR(627, "%s is null pointer\n", "g_ppstIveModDbgParam");
    }
    else
    {
        if (*g_ppstIveModDbgParam != NULL)
        {
            _MI_IVE_DEBUG_PrintfChnsUsrInfo(handle);
            return 0;
        }
        DBG_ERR(628, "%s is null pointer\n", "*g_ppstIveModDbgParam");
    }
    return MI_IVE_ERR_NULL_PTR;
}

static void _MI_IVE_DEBUG_PrintfTimeoutInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_U32 u32TimeoutCnt;
    MI_U8 u8StartRecIdx;
    MI_U8 u8RecordNum;
    MI_U8 i;

    if (!*g_ppstIveModDbgParam || (*g_ppstIveModDbgParam)->u32TimeoutCnt == 0)
    {
        return;
    }
    u32TimeoutCnt = (*g_ppstIveModDbgParam)->u32TimeoutCnt;
    u8StartRecIdx = u32TimeoutCnt - 1;
    u8RecordNum = u32TimeoutCnt < IVE_TIMEOUT_REC_NUM ? u32TimeoutCnt : IVE_TIMEOUT_REC_NUM;
    handle.OnPrintOut(handle, "---------------------------------MI_IVE Timeout Info----------------------------------\n");
    handle.OnPrintOut(handle, "%3s%13s%4s%5s%5s%4s%5s%5s%4s%9s\n", "No.", "Op", "Pri", "inW", "inH", "Fmt", "OutW", "OutH", "Fmt", "OpConfig");
    for (i = 0; i < u8RecordNum; i++)
    {
        _MI_IVE_DEBUG_PrintfConfigInfo(handle, i, &(*g_ppstIveModDbgParam)->stTimeoutCfg[(u8StartRecIdx - i) % IVE_TIMEOUT_REC_NUM]);
    }
}

static void _MI_IVE_DEBUG_PrintfDevInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    char *pcVal;
    MI_IVE_DEBUG_ModDbgParam_t *pVal;

    pVal = *g_ppstIveModDbgParam;
    if (pVal != (MI_IVE_DEBUG_ModDbgParam_t *)0)
    {
        handle.OnPrintOut(handle, "----------------------------------MI_IVE Dev Info-------------------------------------\n");
        handle.OnPrintOut(handle, "%9s%10s%7s%11s%11s%11s%15s%12s%11s\n", "DevState", "ClkRate", "IrqNum", "TaskCnt", "FireCnt", "IsrDoneCnt", "IsrBackPresCnt", "IsrOtherCnt", "ResetCnt");
        pcVal = (char *)CamOsAtomicRead((*g_ppstIveModDbgParam)->pstDevState);
        handle.OnPrintOut(handle, "%9d%10u%7u%11u%11u%11u%15u%12u%11u\n", pcVal, *(*g_ppstIveModDbgParam)->pu32ClkRate, *(*g_ppstIveModDbgParam)->pu32IrqNum, (pVal->stDbgStat).u32TaskCnt, (pVal->stDbgStat).u32FireCnt, (pVal->stDbgStat).u32IsrCnt[0], (pVal->stDbgStat).u32IsrCnt[1], (pVal->stDbgStat).u32IsrCnt[2], (pVal->stDbgStat).u32ResetCnt);
    }
}

static MI_S32 _MI_IVE_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    if (g_ppstIveModDbgParam == NULL)
    {
        DBG_ERR(611, "%s is null pointer\n", "g_ppstIveModDbgParam");
    }
    else
    {
        if (*g_ppstIveModDbgParam != NULL)
        {
            _MI_IVE_DEBUG_PrintfDevInfo(handle);
            _MI_IVE_DEBUG_PrintfRequestListInfo(handle,pUsrData);
            _MI_IVE_DEBUG_PrintfTimeoutInfo(handle);
            return 0;
        }
        DBG_ERR(612, "%s is null pointer\n", "*g_ppstIveModDbgParam");
    }
    return MI_IVE_ERR_NULL_PTR;
}

void MI_DEBUG_Ive_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Res;
    char *szFmt;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(645, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, 0x20);
    pRegFunc->OnDumpInputPortAttr = NULL;
    pRegFunc->OnDumpOutPortAttr = NULL;
    pRegFunc->OnDumpDevAttr = _MI_IVE_DEBUG_OnDumpDevAttr;
    pRegFunc->OnExecCmd = NULL;
    pRegFunc->OnDbgHalInit = NULL;
    pRegFunc->OnDbgHalDeInit = NULL;
    pRegFunc->OnDumpChannelAttr = _MI_IVE_DEBUG_OnDumpChannelAttr;
    s32Res = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_IVE, pRegFunc, (void ***)&g_ppstIveModDbgParam);
    if (s32Res == 0)
    {
        CamOsMemRelease(pRegFunc);
        szFmt = KERN_NOTICE "mi ive debug init success\n";
    }
    else
    {
        CamOsMemRelease(pRegFunc);
        szFmt = "ive debug register fail\n";
    }
    CamOsPrintf(szFmt);
}

void MI_DEBUG_Ive_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_IVE);
    CamOsPrintf(KERN_NOTICE "mi ive debug deinit success\n");
}

static MI_IVE_DEBUG_Op_e _MI_IVE_DEBUG_IocOp2DebugOp(IVE_IOC_OP_TYPE eIocOp)
{
    if (eIocOp <= IVE_IOC_OP_TYPE_NCC)
    {
        return (MI_IVE_DEBUG_Op_e)eIocOp;
    }
    if (eIocOp >= IVE_IOC_OP_TYPE_LBP && eIocOp <= IVE_IOC_OP_TYPE_ADP_THRESH)
    {
        return MI_IVE_DEBUG_OP_LBP + (eIocOp - IVE_IOC_OP_TYPE_LBP);
    }
    if (eIocOp >= IVE_IOC_OP_TYPE_MATRIX_TRANSFORM && eIocOp <= IVE_IOC_OP_TYPE_RESIZE)
    {
        return MI_IVE_DEBUG_OP_MATRIX_TRANSFORM + (eIocOp - IVE_IOC_OP_TYPE_MATRIX_TRANSFORM);
    }
    if (eIocOp == IVE_IOC_OP_TYPE_BGBLUR)
    {
        return MI_IVE_DEBUG_OP_BGBLUR;
    }
    return MI_IVE_DEBUG_OP_MAX;
}

static void _MI_IVE_DEBUG_Op2Str(MI_SYS_DEBUG_HANDLE_t handle, MI_IVE_DEBUG_Op_e eOp)
{
    static const char *const apcOp[MI_IVE_DEBUG_OP_MAX] = {
        "filter", "csc", "filter_csc", "sobel", "mag_ang", "stat_flt", "bernsen", "dilate", "erode", "thr", "thr_s16", "thr_u16",
        "and", "or", "xor", "add", "sub", "16_to_8", "map", "hist", "integ", "sad", "ncc", "lbp", "bat", "adp_thr", "mat_trans",
        "dot", "alp_bld", "ccl", "gmm", "resize", "normgrad", "acc", "equ_hist", "canny", "canny_hys", "line_flt_h", "line_flt_v",
        "noise_rm_h", "noise_rm_v", "lk", "shift_detect", "bgb", "median_flt",
    };

    handle.OnPrintOut(handle, "%13s", eOp < MI_IVE_DEBUG_OP_MAX ? apcOp[eOp] : "na");
}

static void _MI_IVE_DEBUG_PrintfConfigInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8Idx, ive_ioc_config *pstConfig)
{
    int i;

    handle.OnPrintOut(handle, "%3d", u8Idx);
    _MI_IVE_DEBUG_Op2Str(handle, _MI_IVE_DEBUG_IocOp2DebugOp(pstConfig->op_type));
    handle.OnPrintOut(handle, "%4d%5d%5d%4d%5d%5d%4d ", pstConfig->eTaskPriority, pstConfig->input.width, pstConfig->input.height,
                      pstConfig->input.format, pstConfig->output.width, pstConfig->output.height, pstConfig->output.format);
    switch (pstConfig->op_type)
    {
        case IVE_IOC_OP_TYPE_FILTER:
            handle.OnPrintOut(handle, "shift=%d\n", pstConfig->coeff_filter.shift);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_filter.mask);
            break;
        case IVE_IOC_OP_TYPE_CSC:
            handle.OnPrintOut(handle, "%6s\n", "coeff:");
            _MI_IVE_DEBUG_PrintfCsc(handle, &pstConfig->coeff_csc);
            break;
        case IVE_IOC_OP_TYPE_FILTER_AND_CSC:
            handle.OnPrintOut(handle, "shift=%d\n", pstConfig->coeff_filter_csc.filter.shift);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_filter_csc.filter.mask);
            handle.OnPrintOut(handle, "%48s%6s\n", "", "coeff:");
            _MI_IVE_DEBUG_PrintfCsc(handle, &pstConfig->coeff_filter_csc.csc);
            break;
        case IVE_IOC_OP_TYPE_SOBEL:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_sobel.mode);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_sobel.mask);
            break;
        case IVE_IOC_OP_TYPE_MAG_AND_ANG:
            handle.OnPrintOut(handle, "mode=%d thr=%d\n", pstConfig->coeff_mag_and_ang.mode, pstConfig->coeff_mag_and_ang.thresh);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_mag_and_ang.mask);
            break;
        case IVE_IOC_OP_TYPE_ORD_STA_FILTER:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_ord_stat_filter.mode);
            break;
        case IVE_IOC_OP_TYPE_BERNSEN:
            handle.OnPrintOut(handle, "mode=%d thr=%d\n", pstConfig->coeff_bernsen.mode, pstConfig->coeff_bernsen.thresh);
            break;
        case IVE_IOC_OP_TYPE_DILATE:
            _MI_IVE_DEBUG_PrintfMask(handle, pstConfig->coeff_dilate.mask);
            break;
        case IVE_IOC_OP_TYPE_ERODE:
            _MI_IVE_DEBUG_PrintfMask(handle, pstConfig->coeff_erode.mask);
            break;
        case IVE_IOC_OP_TYPE_THRESH:
        case IVE_IOC_OP_TYPE_THRESH_S16:
        case IVE_IOC_OP_TYPE_THRESH_U16:
            handle.OnPrintOut(handle, "mode=%d low=%d high=%d min=%d mid=%d max=%d\n", pstConfig->coeff_thresh.mode, pstConfig->coeff_thresh.low,
                              pstConfig->coeff_thresh.high, pstConfig->coeff_thresh.min, pstConfig->coeff_thresh.mid, pstConfig->coeff_thresh.max);
            break;
        case IVE_IOC_OP_TYPE_AND:
        case IVE_IOC_OP_TYPE_OR:
        case IVE_IOC_OP_TYPE_XOR:
        case IVE_IOC_OP_TYPE_MAP:
        case IVE_IOC_OP_TYPE_HISTOGRAM:
        case IVE_IOC_OP_TYPE_NCC:
        case IVE_IOC_OP_TYPE_ALPHA_BLENDING:
            handle.OnPrintOut(handle, "na\n");
            break;
        case IVE_IOC_OP_TYPE_ADD:
            handle.OnPrintOut(handle, "mode=%d weight x=%d weight y=%d\n", pstConfig->coeff_add.mode, pstConfig->coeff_add.weight_x,
                              pstConfig->coeff_add.weight_y);
            break;
        case IVE_IOC_OP_TYPE_SUB:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_sub.mode);
            break;
        case IVE_IOC_OP_TYPE_16BIT_TO_8BIT:
            handle.OnPrintOut(handle, "mode=%d deno=%d nume=%d bias=%d\n", pstConfig->coeff_16to8.mode, pstConfig->coeff_16to8.denominator,
                              pstConfig->coeff_16to8.numerator, pstConfig->coeff_16to8.bias);
            break;
        case IVE_IOC_OP_TYPE_INTEGRAL:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_integral.mode);
            break;
        case IVE_IOC_OP_TYPE_SAD:
            handle.OnPrintOut(handle, "block=%d mode=%d thr=%d min=%d max=%d\n", pstConfig->coeff_sad.block_mode, pstConfig->coeff_sad.out_mode,
                              pstConfig->coeff_sad.thresh, pstConfig->coeff_sad.min, pstConfig->coeff_sad.max);
            break;
        case IVE_IOC_OP_TYPE_LBP:
            handle.OnPrintOut(handle, "mode=%d chn=%d thr=%d\n", pstConfig->coeff_lbp.mode, pstConfig->coeff_lbp.chlmode,
                              pstConfig->coeff_lbp.thresh);
            break;
        case IVE_IOC_OP_TYPE_BAT:
            handle.OnPrintOut(handle, "h time=%d v time=%d\n", pstConfig->coeff_bat.h_times, pstConfig->coeff_bat.v_times);
            break;
        case IVE_IOC_OP_TYPE_ADP_THRESH:
            handle.OnPrintOut(handle, "rate=%d mask x=%d mask y=%d off=%d thr=%d\n", pstConfig->coeff_adp_thresh.u8RateThr,
                              pstConfig->coeff_adp_thresh.u8HalfMaskx, pstConfig->coeff_adp_thresh.u8HalfMasky, pstConfig->coeff_adp_thresh.s8Offset,
                              pstConfig->coeff_adp_thresh.u8ValueThr);
            break;
        case IVE_IOC_OP_TYPE_MATRIX_TRANSFORM:
            handle.OnPrintOut(handle, "chn=%d mode=%d\n", pstConfig->coeff_matrix_transform.chl_mode, pstConfig->coeff_matrix_transform.ctrl_mode);
            handle.OnPrintOut(handle, "%48s%7s\n", "", "coeff:");
            for (i = 0; i < 9; i += 3)
            {
                handle.OnPrintOut(handle, "%54s%11d%11d%11d\n", "", pstConfig->coeff_matrix_transform.s32MatrixArray[i],
                                  pstConfig->coeff_matrix_transform.s32MatrixArray[i + 1], pstConfig->coeff_matrix_transform.s32MatrixArray[i + 2]);
            }
            break;
        case IVE_IOC_OP_TYPE_IMAGE_DOT:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_image_dot.mode);
            break;
        case IVE_IOC_OP_TYPE_CCL:
            handle.OnPrintOut(handle, "mode=%d thr=%d step=%d\n", pstConfig->coeff_ccl.eCclMode, pstConfig->coeff_ccl.u16InitAreaThr,
                              pstConfig->coeff_ccl.u16Step);
            break;
        case IVE_IOC_OP_TYPE_GMM:
            handle.OnPrintOut(handle, "mode=%d rst=%d model num=%d learn rate=%d ratio=%d max var=%llu min var=%llu var thr=%llu\n",
                              pstConfig->coeff_gmm.eFrameMode, pstConfig->coeff_gmm.bRestartLearning, pstConfig->coeff_gmm.u8ModelNum,
                              pstConfig->coeff_gmm.u16LearnRate, pstConfig->coeff_gmm.u16BgRatio, pstConfig->coeff_gmm.u64MaxVariance,
                              pstConfig->coeff_gmm.u64MinVariance, pstConfig->coeff_gmm.u64VarianceThr);
            break;
        case IVE_IOC_OP_TYPE_RESIZE:
            handle.OnPrintOut(handle, "fmt=%d mode=%d\n", pstConfig->coeff_resize.eResizeFmt, pstConfig->coeff_resize.eResizeMode);
            break;
        case IVE_IOC_OP_TYPE_BGBLUR:
            handle.OnPrintOut(handle, "mode=%d mask val=%d alp val=%d mask w/h=%d/%d rep w/h=%d/%d\n", pstConfig->coeff_bgblur.eBgBlurMode,
                              pstConfig->coeff_bgblur.u8MaskThr, pstConfig->coeff_bgblur.u8AlphaBlendingVal, pstConfig->coeff_bgblur.stSrcYMask.width,
                              pstConfig->coeff_bgblur.stSrcYMask.height, pstConfig->coeff_bgblur.stSrcRepBg.width,
                              pstConfig->coeff_bgblur.stSrcRepBg.height);
            handle.OnPrintOut(handle, "%48s down w/h=%d/%d sat lv=%d mosaic size=%d, fill size=%d lut=%d\n", "", pstConfig->coeff_bgblur.u16DownWidth, pstConfig->coeff_bgblur.u16DownHeight,
                              pstConfig->coeff_bgblur.u8SaturationLv, pstConfig->coeff_bgblur.u8MosaicSize, pstConfig->coeff_bgblur.u16FgFillSize, pstConfig->coeff_bgblur.eLutEn);
            break;
        default:
            handle.OnPrintOut(handle, "na, unknown op type=%d\n", pstConfig->op_type);
            break;
    }
}
