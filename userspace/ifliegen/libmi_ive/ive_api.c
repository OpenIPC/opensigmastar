#include <stddef.h>

#include "ive_api.h"
#include "mve_extra.h"

#define BEGIN(op, image, check)                                                     \
    struct ive_call call;                                                           \
    MI_S32          ret = ive_check_handle(hHandle);                                \
                                                                                    \
    if (!ret)                                                                       \
        ret = (check);                                                              \
    if (!ret)                                                                       \
        ret = ive_begin(&call, hHandle, MI_IVE_DEBUG_OP_##op, image);               \
    if (ret)                                                                        \
        return ret

#define ARRAY_SIZE(array)  ((int)(sizeof(array) / sizeof((array)[0])))
#define IMAGES(images...)  ((MI_IVE_Image_t *const[]){images}), ARRAY_SIZE(((MI_IVE_Image_t *const[]){images}))

static const MI_IVE_Image_t no_image;

static MI_S32 sync_images(MI_IVE_Image_t *const images[], int count, int for_hw)
{
    MI_S32 ret = MI_SUCCESS;
    int    i;

    for (i = 0; i < count && !ret; i++)
    {
        if (images[i])
            ret = ive_sync(images[i], for_hw);
    }
    return ret;
}

static MI_S32 finish(struct ive_call *call, MI_S32 ret, int by_hw, MI_IVE_Image_t *const outputs[], int count)
{
    int i;

    for (i = 0; i < count && !ret; i++)
        ive_set_owner(outputs[i], by_hw);
    return ive_end(call, ret);
}

#define FINISH(ret, by_hw, images...) finish(&call, ret, by_hw, IMAGES(images))

#define RUN_CPU(inputs, function, args...)                   \
    do                                                       \
    {                                                        \
        ret = sync_images(inputs, 0);                        \
        if (!ret)                                            \
            ret = ive_cpu_result(function(call.mve, ##args)); \
    } while (0)

#define RUN_HW(images, request, wrapper)                                    \
    do                                                                      \
    {                                                                       \
        ive_use_hw(&call);                                                  \
        ret = sync_images(images, 1);                                       \
        if (!ret)                                                           \
            ret = ive_hw_result(&call, MI_SYSCALL(0, request, wrapper));    \
    } while (0)

static int all_fit_hw(MI_IVE_Image_t *const images[], int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (images[i] && !ive_fits_hw(images[i]))
            return 0;
    }
    return 1;
}

MI_S32 MI_IVE_Filter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_FilterCtrl_t *pstFltCtrl, MI_BOOL bInstant)
{
    BEGIN(FILTER, pstSrc, ive_check_filter(pstSrc, pstDst, pstFltCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Filter, pstSrc, pstDst, pstFltCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Csc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                  MI_IVE_CscCtrl_t *pstCscCtrl, MI_BOOL bInstant)
{
    BEGIN(CSC, pstSrc, ive_check_csc(pstSrc, pstDst, pstCscCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_CSC, pstSrc, pstDst, pstCscCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_FilterAndCsc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl, MI_BOOL bInstant)
{
    BEGIN(FILTER_AND_CSC, pstSrc, ive_check_filter_and_csc(pstSrc, pstDst, pstFltCscCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_FilterAndCSC, pstSrc, pstDst, pstFltCscCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Sobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                    MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t unused = no_image;

    BEGIN(SOBEL, pstSrc, ive_check_sobel(pstSrc, pstDstH, pstDstV, pstSobelCtrl));

    if (pstSobelCtrl->eOutCtrl == E_MI_IVE_SOBEL_OUT_CTRL_VER)
        pstDstH = &unused;
    if (pstSobelCtrl->eOutCtrl == E_MI_IVE_SOBEL_OUT_CTRL_HOR)
        pstDstV = &unused;
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Sobel, pstSrc, pstDstH, pstDstV, pstSobelCtrl, TRUE);
    return FINISH(ret, 0, pstDstH, pstDstV);
}

MI_S32 MI_IVE_MagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag,
                        MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl, MI_BOOL bInstant)
{
    BEGIN(MAG_AND_ANG, pstSrc, ive_check_mag_and_ang(pstSrc, pstDstMag, pstDstAng, pstMagAndAngCtrl));

    if (pstMagAndAngCtrl->eOutCtrl != E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
        pstDstAng = NULL;
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_MagAndAng, pstSrc, pstDstMag, pstDstAng, pstMagAndAngCtrl, TRUE);
    return FINISH(ret, 0, pstDstMag, pstDstAng);
}

MI_S32 MI_IVE_Dilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_DilateCtrl_t *pstDilateCtrl, MI_BOOL bInstant)
{
    BEGIN(DILATE, pstSrc, ive_check_dilate(pstSrc, pstDst, pstDilateCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Dilate, pstSrc, pstDst, pstDilateCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Erode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                    MI_IVE_ErodeCtrl_t *pstErodeCtrl, MI_BOOL bInstant)
{
    BEGIN(ERODE, pstSrc, ive_check_erode(pstSrc, pstDst, pstErodeCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Erode, pstSrc, pstDst, pstErodeCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Thresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_ThreshCtrl_t *pstThrCtrl, MI_BOOL bInstant)
{
    BEGIN(THRESH, pstSrc, ive_check_thresh(pstSrc, pstDst, pstThrCtrl));

    if (all_fit_hw(IMAGES(pstSrc, pstDst)))
    {
        MI_IVE_WpThresh_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc, *pstDst, *pstThrCtrl};

        RUN_HW(IMAGES(pstSrc, pstDst), IVE_CMD_THRESH, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Thresh, pstSrc, pstDst, pstThrCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(AND, pstSrc1, ive_check_logic(pstSrc1, pstSrc2, pstDst));

    if (all_fit_hw(IMAGES(pstSrc1, pstSrc2, pstDst)))
    {
        MI_IVE_WpAnd_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc1, *pstSrc2, *pstDst};

        RUN_HW(IMAGES(pstSrc1, pstSrc2, pstDst), IVE_CMD_AND, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_And, pstSrc1, pstSrc2, pstDst, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl, MI_BOOL bInstant)
{
    BEGIN(SUB, pstSrc1, ive_check_sub(pstSrc1, pstSrc2, pstDst, pstSubCtrl));

    if (all_fit_hw(IMAGES(pstSrc1, pstSrc2, pstDst)))
    {
        MI_IVE_WpSub_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc1, *pstSrc2, *pstDst, *pstSubCtrl};

        RUN_HW(IMAGES(pstSrc1, pstSrc2, pstDst), IVE_CMD_SUB, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Sub, pstSrc1, pstSrc2, pstDst, pstSubCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                 MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(OR, pstSrc1, ive_check_logic(pstSrc1, pstSrc2, pstDst));

    if (all_fit_hw(IMAGES(pstSrc1, pstSrc2, pstDst)))
    {
        MI_IVE_WpOr_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc1, *pstSrc2, *pstDst};

        RUN_HW(IMAGES(pstSrc1, pstSrc2, pstDst), IVE_CMD_OR, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Or, pstSrc1, pstSrc2, pstDst, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Integ(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                    MI_IVE_IntegCtrl_t *pstIntegCtrl, MI_BOOL bInstant)
{
    BEGIN(INTEGRAL, pstSrc, ive_check_integ(pstSrc, pstDst, pstIntegCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Integ, pstSrc, pstDst, pstIntegCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Hist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(HISTOGRAM, pstSrc, ive_check_hist(pstSrc, pstDst));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Hist, pstSrc, pstDst, TRUE);
    return ive_end(&call, ret);
}

MI_S32 MI_IVE_ThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                        MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl, MI_BOOL bInstant)
{
    BEGIN(THRESH_S16, pstSrc, ive_check_thresh_s16(pstSrc, pstDst, pstThrS16Ctrl));

    if (all_fit_hw(IMAGES(pstSrc, pstDst)))
    {
        MI_IVE_WpThreshS16_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc, *pstDst, *pstThrS16Ctrl};

        RUN_HW(IMAGES(pstSrc, pstDst), IVE_CMD_THRESH_S16, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Thresh_S16, pstSrc, pstDst, pstThrS16Ctrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                        MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl, MI_BOOL bInstant)
{
    BEGIN(THRESH_U16, pstSrc, ive_check_thresh_u16(pstSrc, pstDst, pstThrU16Ctrl));

    if (all_fit_hw(IMAGES(pstSrc, pstDst)))
    {
        MI_IVE_WpThreshU16_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc, *pstDst, *pstThrU16Ctrl};

        RUN_HW(IMAGES(pstSrc, pstDst), IVE_CMD_THRESH_U16, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Thresh_U16, pstSrc, pstDst, pstThrU16Ctrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_16BitTo8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl, MI_BOOL bInstant)
{
    BEGIN(16BIT_TO_8BIT, pstSrc, ive_check_16bit_to_8bit(pstSrc, pstDst, pst16BitTo8BitCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_16BitTo8Bit, pstSrc, pstDst, pst16BitTo8BitCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_OrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl, MI_BOOL bInstant)
{
    BEGIN(ORD_STA_FILTER, pstSrc, ive_check_ord_stat_filter(pstSrc, pstDst, pstOrdStatFltCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_OrdStatFilter, pstSrc, pstDst, pstOrdStatFltCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_MedianFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_MedianFilterCtrl_t *pstCtrl)
{
    BEGIN(MEDIAN_FILTER, pstSrc, ive_check_median_filter(pstSrc, pstDst, pstCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Median_Filter, pstSrc, pstDst, pstCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Map(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(MAP, pstSrc, ive_check_map(pstSrc, pstMap, pstDst));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Map, pstSrc, pstMap->pu8VirAddr, pstDst, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_EqualizeHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    BEGIN(EQUALIZE_HIST, pstSrc, ive_check_equalize_hist(pstSrc, pstDst, pstEqualizeHistCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_EqualizeHist, pstSrc, pstDst, pstEqualizeHistCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Add(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl, MI_BOOL bInstant)
{
    BEGIN(ADD, pstSrc1, ive_check_add(pstSrc1, pstSrc2, pstDst, pstAddCtrl));

    if (all_fit_hw(IMAGES(pstSrc1, pstSrc2, pstDst)))
    {
        MI_IVE_WpAdd_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc1, *pstSrc2, *pstDst, *pstAddCtrl};

        RUN_HW(IMAGES(pstSrc1, pstSrc2, pstDst), IVE_CMD_ADD, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Add, pstSrc1, pstSrc2, pstDst, pstAddCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_AddEx(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                    MI_IVE_DstImage_t *pstDst, MI_IVE_AddExCtrl_t *pstAddExCtrl, MI_BOOL bInstant)
{
    MI_IVE_AddCtrl_t ctrl;

    BEGIN(ADD, pstSrc1, ive_check_add_ex(pstSrc1, pstSrc2, pstDst, pstAddExCtrl));

    ctrl.eMode  = MVE_ADD_MODE_CONDITION;
    ctrl.u0q16X = pstAddExCtrl->u0q16X;
    ctrl.u0q16Y = pstAddExCtrl->u0q16Y;
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Add, pstSrc1, pstSrc2, pstDst, &ctrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(XOR, pstSrc1, ive_check_logic(pstSrc1, pstSrc2, pstDst));

    if (all_fit_hw(IMAGES(pstSrc1, pstSrc2, pstDst)))
    {
        MI_IVE_WpXor_t wrapper = {hHandle, E_MI_IVE_TASK_PRIORITY_DEFAULT, *pstSrc1, *pstSrc2, *pstDst};

        RUN_HW(IMAGES(pstSrc1, pstSrc2, pstDst), IVE_CMD_XOR, &wrapper);
        return FINISH(ret, 1, pstDst);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Xor, pstSrc1, pstSrc2, pstDst, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Ncc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_NccDstMem_t sums = {0};

    BEGIN(NCC, pstSrc1, ive_check_ncc(pstSrc1, pstSrc2, pstDst));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_NCC, pstSrc1, pstSrc2, &sums, TRUE);
    if (!ret)
        memcpy(pstDst->pu8VirAddr, &sums, offsetof(MI_IVE_NccDstMem_t, au8Reserved));
    return ive_end(&call, ret);
}

MI_S32 MI_IVE_Ccl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_DstMemInfo_t *pstBlob,
                  MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant)
{
    MI_IVE_CcBlob_t blob;

    BEGIN(CCL, pstSrcDst, ive_check_ccl(pstSrcDst, pstBlob, pstCclCtrl));

    ive_use_cpu(&call, 0);
    memcpy(&blob, pstBlob->pu8VirAddr, sizeof(blob));
    RUN_CPU(IMAGES(pstSrcDst), MI_MVE_CCL, pstSrcDst, &blob, pstCclCtrl, TRUE);
    memcpy(pstBlob->pu8VirAddr, &blob, sizeof(blob));
    return FINISH(ret, 0, pstSrcDst);
}

MI_S32 MI_IVE_Gmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg, MI_IVE_DstImage_t *pstBg,
                  MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl, MI_BOOL bInstant)
{
    MI_IVE_GmmCtrl_t ctrl;

    BEGIN(GMM, pstSrc, ive_check_gmm(pstSrc, pstFg, pstBg, pstModel, pstGmmCtrl));

    ctrl = *pstGmmCtrl;
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_GMM, pstSrc, pstFg, pstBg, pstModel, &ctrl, TRUE);
    return FINISH(ret, 0, pstFg, pstBg);
}

MI_S32 MI_IVE_CannyHysEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                           MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl,
                           MI_BOOL bInstant)
{
    BEGIN(CANNY_HYS_EDGE, pstSrc, ive_check_canny_hys_edge(pstSrc, pstEdge, pstStack, pstCannyHysEdgeCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_CannyHysEdge, pstSrc, pstEdge, pstStack, pstCannyHysEdgeCtrl, TRUE);
    return FINISH(ret, 0, pstEdge);
}

MI_S32 MI_IVE_CannyEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack, MI_BOOL bInstant)
{
    BEGIN(CANNY_EDGE, pstEdge, ive_check_canny_edge(pstEdge, pstStack));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstEdge), MI_MVE_CannyEdge, pstEdge, pstStack, TRUE);
    return FINISH(ret, 0, pstEdge);
}

MI_S32 MI_IVE_Lbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t unused = no_image;

    BEGIN(LBP, pstSrc1, ive_check_lbp(pstSrc1, pstSrc2, pstDst, pstLbpCtrl));

    if (pstLbpCtrl->chMode != E_MI_IVE_LBP_CHAL_MODE_U8C2)
        pstSrc2 = &unused;
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_LBP, pstSrc1, pstSrc2, pstDst, pstLbpCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_NormGrad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                       MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV, MI_IVE_NormGradCtrl_t *pstNormGradCtrl,
                       MI_BOOL bInstant)
{
    MI_IVE_Image_t           unused = no_image;
    MI_IVE_NormGradOutCtrl_e out;

    BEGIN(NORMGRAD, pstSrc, ive_check_norm_grad(pstSrc, pstDstH, pstDstV, pstDstHV, pstNormGradCtrl));

    out = pstNormGradCtrl->eOutCtrl;
    if (out == E_MI_IVE_NORM_GRAD_OUT_CTRL_VER)
        pstDstH = &unused;
    if (out == E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR)
        pstDstV = &unused;
    if (out != E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE)
        pstDstHV = &unused;
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_NormGrad, pstSrc, pstDstH, pstDstV, pstDstHV, pstNormGradCtrl, TRUE);
    return FINISH(ret, 0, pstDstH, pstDstV, pstDstHV);
}

MI_S32 MI_IVE_LkOpticalFlow(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                            MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                            MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant)
{
    BEGIN(LK_OPTICAL_FLOW, pstSrcPre,
          ive_check_lk_optical_flow(pstSrcPre, pstSrcCur, pstPoint, pstMv, pstLkOptiFlowCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrcPre, pstSrcCur), MI_MVE_LKOpticalFlow, pstSrcPre, pstSrcCur, pstPoint, pstMv, pstLkOptiFlowCtrl,
            TRUE);
    return ive_end(&call, ret);
}

MI_S32 MI_IVE_Sad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t unused = no_image;

    BEGIN(SAD, pstSrc1, ive_check_sad(pstSrc1, pstSrc2, pstSad, pstThr, pstSadCtrl));

    if (pstSadCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH)
        pstSad = NULL;
    if (pstSadCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD || pstSadCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)
        pstThr = NULL;
    if (all_fit_hw(IMAGES(pstSrc1, pstSrc2)) && (!pstSad || ive_output_fits_hw(pstSad))
        && (!pstThr || ive_output_fits_hw(pstThr)))
    {
        MI_IVE_WpSad_t wrapper = {.hHandle   = hHandle,
                                  .ePriority = E_MI_IVE_TASK_PRIORITY_DEFAULT,
                                  .stSrc1    = *pstSrc1,
                                  .stSrc2    = *pstSrc2,
                                  .stSad     = pstSad ? *pstSad : unused,
                                  .stThr     = pstThr ? *pstThr : unused,
                                  .stSadCtrl = *pstSadCtrl};

        RUN_HW(IMAGES(pstSrc1, pstSrc2, pstSad, pstThr), IVE_CMD_SAD, &wrapper);
        return FINISH(ret, 1, pstSad, pstThr);
    }

    ive_use_cpu(&call, 1);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_SAD, pstSrc1, pstSrc2, pstSad ? pstSad : &unused,
            pstThr ? pstThr : &unused, pstSadCtrl, TRUE);
    return FINISH(ret, 0, pstSad, pstThr);
}

MI_S32 MI_IVE_Resize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MVE_IVE_ResizeCtrl_t *pstResizeCtrl, MI_BOOL bInstant)
{
    BEGIN(RESIZE, pstSrc, ive_check_resize(pstSrc, pstDst, pstResizeCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Resize, pstSrc, pstDst, pstResizeCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Bernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                      MVE_IVE_BernsenCtrl_t *pstBernsenCtrl, MI_BOOL bInstant)
{
    BEGIN(BERNSEN, pstSrc, ive_check_bernsen(pstSrc, pstDst, pstBernsenCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_Bernsen, pstSrc, pstDst, pstBernsenCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_AdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg,
                        MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl, MI_BOOL bInstant)
{
    BEGIN(ADP_THRESH, pstSrc, ive_check_adp_thresh(pstSrc, pstInteg, pstDst, pstAdpThrCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc, pstInteg), MI_MVE_AdpThresh, pstSrc, pstInteg, pstDst, pstAdpThrCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_LineFilterHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterHorCtrl_t *pstLineFilterHorCtrl, MI_BOOL bInstant)
{
    BEGIN(LINE_FILTER_HOR, pstSrcDst, ive_check_line_filter_hor(pstSrcDst, pstLineFilterHorCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrcDst), MI_MVE_LineFilterHor, pstSrcDst, pstLineFilterHorCtrl, TRUE);
    return FINISH(ret, 0, pstSrcDst);
}

MI_S32 MI_IVE_LineFilterVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterVerCtrl_t *pstLineFilterVerCtrl, MI_BOOL bInstant)
{
    BEGIN(LINE_FILTER_VER, pstSrcDst, ive_check_line_filter_ver(pstSrcDst, pstLineFilterVerCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrcDst), MI_MVE_LineFilterVer, pstSrcDst, pstLineFilterVerCtrl, TRUE);
    return FINISH(ret, 0, pstSrcDst);
}

MI_S32 MI_IVE_NoiseRemoveHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveHorCtrl_t *pstNoiseRemoveHorCtrl, MI_BOOL bInstant)
{
    BEGIN(NOISE_REMOVE_HOR, pstSrcDst, ive_check_noise_remove_hor(pstSrcDst, pstNoiseRemoveHorCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrcDst), MI_MVE_NoiseRemoveHor, pstSrcDst, pstNoiseRemoveHorCtrl, TRUE);
    return FINISH(ret, 0, pstSrcDst);
}

MI_S32 MI_IVE_NoiseRemoveVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveVerCtrl_t *pstNoiseRemoveVerCtrl, MI_BOOL bInstant)
{
    BEGIN(NOISE_REMOVE_VER, pstSrcDst, ive_check_noise_remove_ver(pstSrcDst, pstNoiseRemoveVerCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrcDst), MI_MVE_NoiseRemoveVer, pstSrcDst, pstNoiseRemoveVerCtrl, TRUE);
    return FINISH(ret, 0, pstSrcDst);
}

MI_S32 MI_IVE_Acc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1,
                  MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstAccCtrl, MI_BOOL bInstant)
{
    BEGIN(ACC, pstSrc0, ive_check_acc(pstSrc0, pstSrc1, pstDst, pstAccCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc0, pstSrc1), MI_MVE_Acc, pstSrc0, pstSrc1, pstDst, pstAccCtrl, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_BAT(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH,
                  MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_BOOL bInstant)
{
    BEGIN(BAT, pstSrc, ive_check_bat(pstSrc, pstDstH, pstDstV, pstCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc), MI_MVE_BAT, pstSrc, pstDstH, pstDstV, pstCtrl, TRUE);
    return ive_end(&call, ret);
}

MI_S32 MI_IVE_Matrix_Transform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                               MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2,
                               MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstMatrTranfCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t *src[]  = {pstSrc1, pstSrc2, pstSrc3};
    MI_IVE_Image_t *dst[]  = {pstDst1, pstDst2, pstDst3};
    MI_IVE_Image_t  unused = no_image;
    int             i;

    BEGIN(MATRIX_TRANSFORM, pstSrc1, ive_check_matrix_transform(src, dst, pstMatrTranfCtrl));

    for (i = pstMatrTranfCtrl->enMode - E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1 + 1; i < ARRAY_SIZE(src); i++)
    {
        src[i] = &unused;
        dst[i] = &unused;
    }
    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(src[0], src[1], src[2]), MI_MVE_Matrix_Transform, src[0], src[1], src[2], dst[0], dst[1], dst[2],
            pstMatrTranfCtrl, TRUE);
    return FINISH(ret, 0, dst[0], dst[1], dst[2]);
}

MI_S32 MI_IVE_Image_Dot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                        MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(IMAGE_DOT, pstSrc1, ive_check_image_dot(pstSrc1, pstSrc2, pstDst));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Image_Dot, pstSrc1, pstSrc2, pstDst, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_AlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                            MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    BEGIN(ALPHA_BLENDING, pstSrc1, ive_check_alpha_blending(pstSrc1, pstSrc2, pstAlpha, pstDst));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2, pstAlpha), MI_MVE_AlphaBlending, pstSrc1, pstSrc2, pstAlpha, pstDst, TRUE);
    return FINISH(ret, 0, pstDst);
}

MI_S32 MI_IVE_Shift_Detector(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                             MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY, MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl,
                             MI_BOOL bInstant)
{
    BEGIN(SHIFT_DETECTOR, pstSrc1, ive_check_shift_detector(pstSrc1, pstSrc2, pstDstX, pstDstY, pstCtrl));

    ive_use_cpu(&call, 0);
    RUN_CPU(IMAGES(pstSrc1, pstSrc2), MI_MVE_Shift_Detector, pstSrc1, pstSrc2, pstDstX, pstDstY, pstCtrl, TRUE);
    return FINISH(ret, 0, pstDstX, pstDstY);
}

static MI_S32 not_supported(MI_IVE_HANDLE handle, const char *name)
{
    MI_S32 ret = ive_check_handle(handle);

    if (ret)
        return ret;
    DBG_ERR("%s is not supported by this chip\n", name);
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_BGBlur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                     MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_BgBlurCtrl_t *pstCtrl)
{
    return not_supported(hHandle, "BGBlur");
}

MI_S32 MI_IVE_MAU(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstLeftMat, MI_IVE_SrcImage_t *pstRightMat,
                  MI_IVE_SrcImage_t *pstLeftIdxMat, MI_IVE_SrcImage_t *pstRightIdxMat, MI_IVE_DstImage_t *pstDst,
                  MI_IVE_DstImage_t *pstSortMat, MI_IVE_DstImage_t *pstSortIdxMat, MI_IVE_MAUCtrl_t *pstCtrl)
{
    return not_supported(hHandle, "MAU");
}

MI_S32 MI_IVE_LkOpticalFlowPyr(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                               MI_IVE_SrcMemInfo_t *pstCornerDataPre, MI_IVE_MemInfo_t *pstCornerDataCur,
                               MI_IVE_DstMemInfo_t *pstStatus, MI_IVE_DstMemInfo_t *pstErr,
                               MI_IVE_LkOPFPyrCtrl_t *pstCtrl)
{
    return not_supported(hHandle, "LkOpticalFlowPyr");
}

MI_S32 MI_IVE_FAST(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_MemInfo_t *pstCornerData,
                   MI_IVE_MemInfo_t *pstScore, MI_IVE_FASTCtrl_t *pstCtrl)
{
    return not_supported(hHandle, "FAST");
}

MI_S32 MI_IVE_DMA(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DMACtrl_t *pstCtrl)
{
    return not_supported(hHandle, "DMA");
}
