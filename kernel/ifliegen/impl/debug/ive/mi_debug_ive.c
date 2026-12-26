#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_ive.h"
#include "mi_debug_util.h"
#include "mi_ive_datatype.h"
#include "mi_ive_debug.h"
#include "mi_ive_debug_interspace.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

MI_IVE_DEBUG_ModDbgParam_t **g_ppstIveModDbgParam;

static MI_IVE_DEBUG_Op_e _MI_IVE_DEBUG_IocOp2DebugOp(DRV_IVE_IOC_OP_TYPE_e eIocOp)
{
    if (eIocOp <= E_DRV_IVE_IOC_OP_TYPE_NCC)
    {
        return (MI_IVE_DEBUG_Op_e)eIocOp;
    }
    if (eIocOp >= E_DRV_IVE_IOC_OP_TYPE_LBP && eIocOp <= E_DRV_IVE_IOC_OP_TYPE_ADP_THRESH)
    {
        return MI_IVE_DEBUG_OP_LBP + (eIocOp - E_DRV_IVE_IOC_OP_TYPE_LBP);
    }
    if (eIocOp >= E_DRV_IVE_IOC_OP_TYPE_MATRIX_TRANSFORM && eIocOp <= E_DRV_IVE_IOC_OP_TYPE_RESIZE)
    {
        return MI_IVE_DEBUG_OP_MATRIX_TRANSFORM + (eIocOp - E_DRV_IVE_IOC_OP_TYPE_MATRIX_TRANSFORM);
    }
    if (eIocOp >= E_DRV_IVE_IOC_OP_TYPE_MAU && eIocOp <= E_DRV_IVE_IOC_OP_TYPE_DMA)
    {
        return MI_IVE_DEBUG_OP_MAU + (eIocOp - E_DRV_IVE_IOC_OP_TYPE_MAU);
    }
    if (eIocOp == E_DRV_IVE_IOC_OP_TYPE_BGBLUR)
    {
        return MI_IVE_DEBUG_OP_BGBLUR;
    }
    return MI_IVE_DEBUG_OP_MAX;
}

static void _MI_IVE_DEBUG_Op2Str(mi_sys_DebugHandle_t handle, MI_IVE_DEBUG_Op_e eOp)
{
    static const char *const apcOp[MI_IVE_DEBUG_OP_MAX] = {
        "filter", "csc", "filter_csc", "sobel", "mag_ang", "stat_flt", "bernsen", "dilate", "erode", "thr", "thr_s16", "thr_u16",
        "and", "or", "xor", "add", "sub", "16_to_8", "map", "hist", "integ", "sad", "ncc", "lbp", "bat", "adp_thr", "mat_trans",
        "dot", "alp_bld", "ccl", "gmm", "resize", "normgrad", "acc", "equ_hist", "canny", "canny_hys", "line_flt_h", "line_flt_v",
        "noise_rm_h", "noise_rm_v", "lk", "shift_detect", "bgb", "mau", "opf", "fast", "dma", "median_flt",
    };

    handle.OnPrintOut(handle, "%13s", eOp < MI_IVE_DEBUG_OP_MAX ? apcOp[eOp] : "na");
}

static void _MI_IVE_DEBUG_PrintfSignedMask(mi_sys_DebugHandle_t handle, const MI_U8 *pu8Mask)
{
    int i;

    handle.OnPrintOut(handle, "%48s%6s\n", "", "mask:");
    for (i = 0; i < 5; i++, pu8Mask += 5)
    {
        handle.OnPrintOut(handle, "%54s%4d%4d%4d%4d%4d\n", "", (MI_S8)pu8Mask[0], (MI_S8)pu8Mask[1], (MI_S8)pu8Mask[2], (MI_S8)pu8Mask[3], (MI_S8)pu8Mask[4]);
    }
}

static void _MI_IVE_DEBUG_PrintfMask(mi_sys_DebugHandle_t handle, const MI_U8 *pu8Mask)
{
    int i;

    handle.OnPrintOut(handle, "%5s\n", "mask:");
    for (i = 0; i < 5; i++, pu8Mask += 5)
    {
        handle.OnPrintOut(handle, "%54s%4d%4d%4d%4d%4d\n", "", pu8Mask[0], pu8Mask[1], pu8Mask[2], pu8Mask[3], pu8Mask[4]);
    }
}

static void _MI_IVE_DEBUG_PrintfCsc(mi_sys_DebugHandle_t handle, const DRV_IVE_IOC_COEFF_CSC *pstCsc)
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

static void _MI_IVE_DEBUG_PrintfConfigInfo(mi_sys_DebugHandle_t handle, MI_U8 u8Idx, DRV_IVE_IOC_CONFIG *pstConfig)
{
    int i;

    handle.OnPrintOut(handle, "%3d", u8Idx);
    _MI_IVE_DEBUG_Op2Str(handle, _MI_IVE_DEBUG_IocOp2DebugOp(pstConfig->op_type));
    handle.OnPrintOut(handle, "%4d%5d%5d%4d%5d%5d%4d ", pstConfig->eTaskPriority, pstConfig->input.width, pstConfig->input.height, pstConfig->input.format, pstConfig->output.width, pstConfig->output.height, pstConfig->output.format);
    switch (pstConfig->op_type)
    {
        case E_DRV_IVE_IOC_OP_TYPE_FILTER:
            handle.OnPrintOut(handle, "shift=%d\n", pstConfig->coeff_filter.shift);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_filter.mask);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_CSC:
            handle.OnPrintOut(handle, "%6s\n", "coeff:");
            _MI_IVE_DEBUG_PrintfCsc(handle, &pstConfig->coeff_csc);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_FILTER_AND_CSC:
            handle.OnPrintOut(handle, "shift=%d\n", pstConfig->coeff_filter_csc.filter.shift);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_filter_csc.filter.mask);
            handle.OnPrintOut(handle, "%48s%6s\n", "", "coeff:");
            _MI_IVE_DEBUG_PrintfCsc(handle, &pstConfig->coeff_filter_csc.csc);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_SOBEL:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_sobel.mode);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_sobel.mask);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_MAG_AND_ANG:
            handle.OnPrintOut(handle, "mode=%d thr=%d\n", pstConfig->coeff_mag_and_ang.mode, pstConfig->coeff_mag_and_ang.thresh);
            _MI_IVE_DEBUG_PrintfSignedMask(handle, pstConfig->coeff_mag_and_ang.mask);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_ORD_STA_FILTER:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_ord_stat_filter.mode);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_BERNSEN:
            handle.OnPrintOut(handle, "mode=%d thr=%d\n", pstConfig->coeff_bernsen.mode, pstConfig->coeff_bernsen.thresh);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_DILATE:
            _MI_IVE_DEBUG_PrintfMask(handle, pstConfig->coeff_dilate.mask);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_ERODE:
            _MI_IVE_DEBUG_PrintfMask(handle, pstConfig->coeff_erode.mask);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_THRESH:
        case E_DRV_IVE_IOC_OP_TYPE_THRESH_S16:
        case E_DRV_IVE_IOC_OP_TYPE_THRESH_U16:
            handle.OnPrintOut(handle, "mode=%d low=%d high=%d min=%d mid=%d max=%d\n", pstConfig->coeff_thresh.mode, pstConfig->coeff_thresh.low, pstConfig->coeff_thresh.high, pstConfig->coeff_thresh.min, pstConfig->coeff_thresh.mid, pstConfig->coeff_thresh.max);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_AND:
        case E_DRV_IVE_IOC_OP_TYPE_OR:
        case E_DRV_IVE_IOC_OP_TYPE_XOR:
        case E_DRV_IVE_IOC_OP_TYPE_MAP:
        case E_DRV_IVE_IOC_OP_TYPE_HISTOGRAM:
        case E_DRV_IVE_IOC_OP_TYPE_NCC:
        case E_DRV_IVE_IOC_OP_TYPE_ALPHA_BLENDING:
            handle.OnPrintOut(handle, "na\n");
            break;
        case E_DRV_IVE_IOC_OP_TYPE_ADD:
            handle.OnPrintOut(handle, "mode=%d weight x=%d weight y=%d\n", pstConfig->coeff_add.mode, pstConfig->coeff_add.weight_x, pstConfig->coeff_add.weight_y);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_SUB:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_sub.mode);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_16BIT_TO_8BIT:
            handle.OnPrintOut(handle, "mode=%d deno=%d nume=%d bias=%d\n", pstConfig->coeff_16to8.mode, pstConfig->coeff_16to8.denominator, pstConfig->coeff_16to8.numerator, pstConfig->coeff_16to8.bias);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_INTEGRAL:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_integral.mode);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_SAD:
            handle.OnPrintOut(handle, "block=%d mode=%d thr=%d min=%d max=%d\n", pstConfig->coeff_sad.block_mode, pstConfig->coeff_sad.out_mode, pstConfig->coeff_sad.thresh, pstConfig->coeff_sad.min, pstConfig->coeff_sad.max);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_LBP:
            handle.OnPrintOut(handle, "mode=%d chn=%d thr=%d\n", pstConfig->coeff_lbp.mode, pstConfig->coeff_lbp.chlmode, pstConfig->coeff_lbp.thresh);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_BAT:
            handle.OnPrintOut(handle, "h time=%d v time=%d\n", pstConfig->coeff_bat.h_times, pstConfig->coeff_bat.v_times);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_ADP_THRESH:
            handle.OnPrintOut(handle, "rate=%d mask x=%d mask y=%d off=%d thr=%d\n", pstConfig->coeff_adp_thresh.u8RateThr, pstConfig->coeff_adp_thresh.u8HalfMaskx, pstConfig->coeff_adp_thresh.u8HalfMasky, pstConfig->coeff_adp_thresh.s8Offset, pstConfig->coeff_adp_thresh.u8ValueThr);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_MATRIX_TRANSFORM:
            handle.OnPrintOut(handle, "chn=%d mode=%d\n", pstConfig->coeff_matrix_transform.chl_mode, pstConfig->coeff_matrix_transform.ctrl_mode);
            handle.OnPrintOut(handle, "%48s%7s\n", "", "coeff:");
            for (i = 0; i < 9; i += 3)
            {
                handle.OnPrintOut(handle, "%54s%11d%11d%11d\n", "", pstConfig->coeff_matrix_transform.s32MatrixArray[i], pstConfig->coeff_matrix_transform.s32MatrixArray[i + 1], pstConfig->coeff_matrix_transform.s32MatrixArray[i + 2]);
            }
            break;
        case E_DRV_IVE_IOC_OP_TYPE_IMAGE_DOT:
            handle.OnPrintOut(handle, "mode=%d\n", pstConfig->coeff_image_dot.mode);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_CCL:
            handle.OnPrintOut(handle, "mode=%d thr=%d step=%d\n", pstConfig->coeff_ccl.eCclMode, pstConfig->coeff_ccl.u16InitAreaThr, pstConfig->coeff_ccl.u16Step);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_GMM:
            handle.OnPrintOut(handle, "mode=%d rst=%d model num=%d learn rate=%d ratio=%d max var=%llu min var=%llu var thr=%llu\n", pstConfig->coeff_gmm.eFrameMode, pstConfig->coeff_gmm.bRestartLearning, pstConfig->coeff_gmm.u8ModelNum, pstConfig->coeff_gmm.u16LearnRate, pstConfig->coeff_gmm.u16BgRatio, pstConfig->coeff_gmm.u64MaxVariance, pstConfig->coeff_gmm.u64MinVariance, pstConfig->coeff_gmm.u64VarianceThr);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_RESIZE:
            handle.OnPrintOut(handle, "fmt=%d mode=%d\n", pstConfig->coeff_resize.eResizeFmt, pstConfig->coeff_resize.eResizeMode);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_BGBLUR:
            handle.OnPrintOut(handle, "mode=%d mask val=%d alp val=%d mask w/h=%d/%d rep w/h=%d/%d\n", pstConfig->coeff_bgblur.eBgBlurMode, pstConfig->coeff_bgblur.u8MaskThr, pstConfig->coeff_bgblur.u8AlphaBlendingVal, pstConfig->coeff_bgblur.stSrcYMask.width, pstConfig->coeff_bgblur.stSrcYMask.height, pstConfig->coeff_bgblur.stSrcRepBg.width, pstConfig->coeff_bgblur.stSrcRepBg.height);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_MAU:
            handle.OnPrintOut(handle, "mode=%d, out=%d, fp32tofp16=%d\n", pstConfig->coeff_mau.eMode, pstConfig->coeff_mau.eOutMode,
                              pstConfig->coeff_mau.bInFp32ToFp16);
            handle.OnPrintOut(handle, "%48s left mat r/c/fmt=%d/%d/%d, right mat c/fmt=%d/%d\n", "", pstConfig->coeff_mau.stInMat[0].height,
                              pstConfig->coeff_mau.stInMat[0].width, pstConfig->coeff_mau.stInMat[0].format,
                              pstConfig->coeff_mau.stInMat[1].width, pstConfig->coeff_mau.stInMat[1].format);
            handle.OnPrintOut(handle, "%48s left idx mat c=%d, right idx mat c=%d\n", "", pstConfig->coeff_mau.stInIdxMat[0].width,
                              pstConfig->coeff_mau.stInIdxMat[1].width);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_OPF:
            handle.OnPrintOut(handle, "num=%d, thr=%d, cnt=%d, eps=%d, pyr=%d, init=%d, out=%d\n", pstConfig->coeff_opf.u16CornerNum,
                              pstConfig->coeff_opf.u8MinEigThr, pstConfig->coeff_opf.u8IterCount, pstConfig->coeff_opf.u8Epsilon,
                              pstConfig->coeff_opf.u8PyramidLv, pstConfig->coeff_opf.bUseInitFlow, pstConfig->coeff_opf.eOutMode);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_FAST:
            handle.OnPrintOut(handle, "mode=%d, out=%d, num=%d, thr=%d\n", pstConfig->coeff_fast.eMode, pstConfig->coeff_fast.eOutMode,
                              pstConfig->coeff_fast.u16MaxSortCornerNum, pstConfig->coeff_fast.u8FastThr);
            break;
        case E_DRV_IVE_IOC_OP_TYPE_DMA:
            handle.OnPrintOut(handle, "mode=%d, wintval=%d, len=%d, val=%d, copy tail=%d, copy stride=%d\n",
                              pstConfig->coeff_dma.ePaddingMode, pstConfig->coeff_dma.u8WidthIntval, pstConfig->coeff_dma.u8CopyLen,
                              pstConfig->coeff_dma.u8AlignVal, pstConfig->coeff_dma.bCopyFromTail, pstConfig->output.stride[0]);
            break;
        default:
            handle.OnPrintOut(handle, "na, unknown op type=%d\n", pstConfig->op_type);
            break;
    }
}

static void _MI_IVE_DEBUG_PrintfRequestListInfo(mi_sys_DebugHandle_t handle, void *pDevData)
{
    MI_U8 au8TaskCnt[4];
    MI_S8 s8State;
    MI_U8 i;

    if (!*g_ppstIveModDbgParam || !(*g_ppstIveModDbgParam)->pstIveProcfsOps || !(*g_ppstIveModDbgParam)->pstIveProcfsOps->mi_ive_debug_GetRequestListStatus)
    {
        return;
    }
    handle.OnPrintOut(handle, "------------------------------MI_IVE Reqeust List Info--------------------------------\n");
    handle.OnPrintOut(handle, "%3s%13s%13s%13s%12s%11s\n", "No.", "1stTaskState", "ReadyTaskCnt", "DoingTaskCnt", "DoneTaskCnt", "InQTaskCnt");
    for (i = 0; i < (*g_ppstIveModDbgParam)->u8RequestListNum; i++)
    {
        s8State = -1;
        CamOsMemset(au8TaskCnt, 0, sizeof(au8TaskCnt));
        (*g_ppstIveModDbgParam)->pstIveProcfsOps->mi_ive_debug_GetRequestListStatus(i, pDevData, &s8State, au8TaskCnt);
        handle.OnPrintOut(handle, "%3d%13d%13d%13d%12d%11d\n", i, s8State, au8TaskCnt[0], au8TaskCnt[1], au8TaskCnt[2], au8TaskCnt[3]);
    }
}

static void _MI_IVE_DEBUG_PrintfChnsUsrInfo(mi_sys_DebugHandle_t handle, void *pDevData)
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

static MI_S32 _MI_IVE_DEBUG_OnDumpChannelAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    if (!g_ppstIveModDbgParam)
    {
        DBG_ERR(627, "%s is null pointer\n", "g_ppstIveModDbgParam");
        return MI_ERR_SYS_NULL_PTR;
    }
    if (!*g_ppstIveModDbgParam)
    {
        DBG_ERR(628, "%s is null pointer\n", "*g_ppstIveModDbgParam");
        return MI_ERR_SYS_NULL_PTR;
    }
    _MI_IVE_DEBUG_PrintfChnsUsrInfo(handle, pUsrData);
    return MI_SUCCESS;
}

static void _MI_IVE_DEBUG_PrintfTimeoutInfo(mi_sys_DebugHandle_t handle, void *pDevData)
{
    MI_U32 u32Total;
    MI_U8 u8Last;
    MI_U8 i;

    if (!*g_ppstIveModDbgParam || (*g_ppstIveModDbgParam)->u32TimeoutCnt == 0)
    {
        return;
    }
    u32Total = (*g_ppstIveModDbgParam)->u32TimeoutCnt;
    u8Last = u32Total - 1;
    handle.OnPrintOut(handle, "---------------------------------MI_IVE Timeout Info----------------------------------\n");
    handle.OnPrintOut(handle, "%3s%13s%4s%5s%5s%4s%5s%5s%4s%9s\n", "No.", "Op", "Pri", "inW", "inH", "Fmt", "OutW", "OutH", "Fmt", "OpConfig");
    for (i = 0; i < (u32Total < 8 ? u32Total : 8); i++)
    {
        _MI_IVE_DEBUG_PrintfConfigInfo(handle, i, &(*g_ppstIveModDbgParam)->stTimeoutCfg[(u8Last - i) & 7]);
    }
}

static void _MI_IVE_DEBUG_PrintfDevInfo(mi_sys_DebugHandle_t handle)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstParam = *g_ppstIveModDbgParam;

    handle.OnPrintOut(handle, "----------------------------------MI_IVE Dev Info-------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%10s%7s%11s%11s%11s%15s%12s%11s%11s\n", "DevState", "ClkRate", "IrqNum", "TaskCnt", "FireCnt", "IsrDoneCnt",
                      "IsrBackPresCnt", "IsrOtherCnt", "ResetCnt", "WorkCnt");
    handle.OnPrintOut(handle, "%9d%10u%7u%11u%11u%11u%15u%12u%11u%11d\n", CamOsAtomicRead(pstParam->pstDevState), *pstParam->pu32ClkRate,
                      *pstParam->pu32IrqNum, pstParam->stDbgStat.u32TaskCnt, pstParam->stDbgStat.u32FireCnt,
                      pstParam->stDbgStat.u32IsrCnt[0], pstParam->stDbgStat.u32IsrCnt[1], pstParam->stDbgStat.u32IsrCnt[2],
                      pstParam->stDbgStat.u32ResetCnt, CamOsAtomicRead(&pstParam->stDbgStat.stWorkCnt));
}

static MI_S32 _MI_IVE_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    if (!g_ppstIveModDbgParam)
    {
        DBG_ERR(611, "%s is null pointer\n", "g_ppstIveModDbgParam");
        return MI_ERR_SYS_NULL_PTR;
    }
    if (!*g_ppstIveModDbgParam)
    {
        DBG_ERR(612, "%s is null pointer\n", "*g_ppstIveModDbgParam");
        return MI_ERR_SYS_NULL_PTR;
    }
    _MI_IVE_DEBUG_PrintfDevInfo(handle);
    _MI_IVE_DEBUG_PrintfRequestListInfo(handle, pUsrData);
    _MI_IVE_DEBUG_PrintfTimeoutInfo(handle, pUsrData);
    return MI_SUCCESS;
}

static const mi_sys_ModuleDevProcfsOps_t g_stIveOps = {
    .OnDumpDevAttr     = _MI_IVE_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr = _MI_IVE_DEBUG_OnDumpChannelAttr,
};

void MI_DEBUG_Ive_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_IVE, "ive", &g_stIveOps, (void ***)&g_ppstIveModDbgParam);
}

void MI_DEBUG_Ive_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_IVE);
    CamOsPrintf(KERN_NOTICE "mi ive debug deinit success\n");
}
