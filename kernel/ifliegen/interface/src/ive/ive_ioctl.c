#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_ive_internal.h"
#include "mi_ive_datatype.h"
#include "ive_ioctl.h"
#include "mi_ive_impl.h"
#include "mi_module_define.h"

#define MI_IVE_RES_KEY_DEV 0
#define MI_IVE_RES_KEY_CHN 2

#define MI_IVE_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

static CamOsRwsem_t mi_iveApiCallRwsem;

static MI_S32 _MI_IVE_IOCTL_Create(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_CreateData_t *arg = (MI_IVE_CreateData_t *)ptr;
    MI_S32               s32Ret;

    AUTO_LOCK(env, mi_iveApiCallRwsem);

    s32Ret = MI_IVE_IMPL_Create(arg->hHandle, &arg->pDebugMemUsrVa);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_IVE;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_IVE_RES_KEY(MI_IVE_RES_KEY_CHN, arg->hHandle);
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_IVE_IOCTL_Destroy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_HANDLE *          phHandle = (MI_IVE_HANDLE *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_iveApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_IVE;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_IVE_RES_KEY(MI_IVE_RES_KEY_CHN, *phHandle);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_IVE_IMPL_Destroy(*phHandle);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_IVE_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_GetPollData_t *arg   = (MI_IVE_GetPollData_t *)ptr;
    void *                pPrivate = NULL;
    MI_S32                s32Ret;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    s32Ret               = MI_IVE_IMPL_GetPollData(arg->hHandle, &pPrivate, arg->s32Fd);
    arg->pPrivateData = pPrivate;
    return s32Ret;
}

static MI_S32 _MI_IVE_IOCTL_Reset(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Reset(*(MI_IVE_HANDLE *)ptr);
}

static MI_S32 _MI_IVE_IOCTL_Poll(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Poll(*(MI_IVE_HANDLE *)ptr);
}

static MI_S32 _MI_IVE_IOCTL_DumpDbgReg(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_DumpDbgReg(*(MI_IVE_HANDLE *)ptr);
}

static MI_S32 _MI_IVE_IOCTL_Filter(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpFiilter_t *arg = (MI_IVE_WpFiilter_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Filter(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stFltCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Csc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpCsc_t *arg = (MI_IVE_WpCsc_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_CSC(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stCscCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_FilterAndCSC(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpFilterAndCsc_t *arg = (MI_IVE_WpFilterAndCsc_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_FilterAndCSC(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stFltCscCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Sobel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpSobel_t *arg = (MI_IVE_WpSobel_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Sobel(arg->hHandle, &arg->stSrc, &arg->stDstH, &arg->stDstV, &arg->stSobelCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_MagAndAng(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpMagAndAng_t *arg = (MI_IVE_WpMagAndAng_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_MagAndAng(arg->hHandle, &arg->stSrc, &arg->stDstMag, &arg->stDstAng, &arg->stMagAndAngCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Dilate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpDilate_t *arg = (MI_IVE_WpDilate_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Dilate(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stDilateCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Erode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpErode_t *arg = (MI_IVE_WpErode_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Erode(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stErodeCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Thresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpThresh_t *arg = (MI_IVE_WpThresh_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Thresh(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stThrCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_And(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpAnd_t *arg = (MI_IVE_WpAnd_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_And(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Sub(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpSub_t *arg = (MI_IVE_WpSub_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Sub(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, &arg->stSubCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Or(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpOr_t *arg = (MI_IVE_WpOr_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Or(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Integ(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpInteg_t *arg = (MI_IVE_WpInteg_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Integ(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stIntegCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Hist(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpHist_t *arg = (MI_IVE_WpHist_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Hist(arg->hHandle, &arg->stSrc, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_ThreshS16(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpThreshS16_t *arg = (MI_IVE_WpThreshS16_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_ThreshS16(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stThrS16Ctrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_ThreshU16(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpThreshU16_t *arg = (MI_IVE_WpThreshU16_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_ThreshU16(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stThrU16Ctrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_16BitTo8Bit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp16BitTo8Bit_t *arg = (MI_IVE_Wp16BitTo8Bit_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_16To8Bit(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->st16BitTo8BitCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_OrdStatFilter(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpOrdStatFilter_t *arg = (MI_IVE_WpOrdStatFilter_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_OrdStatFilter(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stOrdStatFltCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Map(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpMap_t *arg = (MI_IVE_WpMap_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Map(arg->hHandle, &arg->stSrc, &arg->stMap, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Add(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpAdd_t *arg = (MI_IVE_WpAdd_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Add(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, &arg->stAddCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Xor(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpXor_t *arg = (MI_IVE_WpXor_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Xor(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Ncc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpNcc_t *arg = (MI_IVE_WpNcc_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Ncc(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Ccl(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpCcl_t *arg = (MI_IVE_WpCcl_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Ccl(arg->hHandle, &arg->stSrcDst, &arg->stCclCtrl, arg->u64PhyMidMem, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Gmm(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpGmm_t *arg = (MI_IVE_WpGmm_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Gmm(arg->hHandle, &arg->stSrc, &arg->stFg, &arg->stBg, &arg->stModel, &arg->stGmmCtrl, arg->bRestartLearning, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Lbp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpLbp_t *arg = (MI_IVE_WpLbp_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Lbp(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, &arg->stLbpCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Sad(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpSad_t *arg = (MI_IVE_WpSad_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Sad(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stSad, &arg->stThr, &arg->stSadCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Resize(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpResize_t *arg = (MI_IVE_WpResize_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Resize(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stResizeCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Bernsen(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpBernsen_t *arg = (MI_IVE_WpBernsen_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Bernsen(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stBernsenCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_AdpThresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpAdpThresh_t *arg = (MI_IVE_WpAdpThresh_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_AdpThresh(arg->hHandle, &arg->stSrc, &arg->stInteg, &arg->stDst, &arg->stAdpThrCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Bat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpBat_t *arg = (MI_IVE_WpBat_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Bat(arg->hHandle, &arg->stSrc, &arg->stDstH, &arg->stDstV, &arg->stCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_MatrixTransform(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpMatrixTransform_t *arg = (MI_IVE_WpMatrixTransform_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_MatrixTransform(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stSrc3, &arg->stDst1, &arg->stDst2, &arg->stDst3, &arg->stMatrTranfCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_ImageDot(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpImageDot_t *arg = (MI_IVE_WpImageDot_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_ImageDot(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_AlphaBlending(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpAlphaBlending_t *arg = (MI_IVE_WpAlphaBlending_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_AlphaBlending(arg->hHandle, &arg->stSrc1, &arg->stSrc2, &arg->stAlpha, &arg->stDst, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_BgBlur(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpBgblur_t *arg = (MI_IVE_WpBgblur_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Bgblur(arg->hHandle, &arg->stSrcYMask, &arg->stSrcUvMask, &arg->stSrcOri, &arg->stSrcRepBg, &arg->stDst, &arg->stCtrl, arg->u64PhyMidMem, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Mau(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpMAU_t *arg = (MI_IVE_WpMAU_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_MAU(arg->hHandle, &arg->stLeftMat, &arg->stRightMat, &arg->stLeftIdxMat, &arg->stRightIdxMat, &arg->stDst, &arg->stSortMat, &arg->stSortIdxMat, &arg->stCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Opf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpLkOPFPyr_t *arg = (MI_IVE_WpLkOPFPyr_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_OPF(arg->hHandle, arg->stPrePyrImg, arg->stCurPyrImg, &arg->stCornerDataPre, &arg->stCornerDataCur, &arg->stStatus, &arg->stErr, &arg->stCtrl, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Fast(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpFAST_t *arg = (MI_IVE_WpFAST_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_FAST(arg->hHandle, &arg->stSrc, &arg->stCornerData, &arg->stScore, &arg->stCtrl, arg->u64PhyMidMem, arg->ePriority);
}

static MI_S32 _MI_IVE_IOCTL_Dma(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_WpDMA_t *arg = (MI_IVE_WpDMA_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_DMA(arg->hHandle, &arg->stSrc, &arg->stDst, &arg->stCtrl, arg->ePriority);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {_MI_IVE_IOCTL_Create, sizeof(MI_IVE_CreateData_t)},
    {_MI_IVE_IOCTL_Destroy, sizeof(MI_IVE_HANDLE)},
    {_MI_IVE_IOCTL_GetPollData, sizeof(MI_IVE_GetPollData_t)},
    {_MI_IVE_IOCTL_Reset, sizeof(MI_IVE_HANDLE)},
    {_MI_IVE_IOCTL_Poll, sizeof(MI_IVE_HANDLE)},
    {_MI_IVE_IOCTL_DumpDbgReg, sizeof(MI_IVE_HANDLE)},
    {_MI_IVE_IOCTL_Filter, sizeof(MI_IVE_WpFiilter_t)},
    {_MI_IVE_IOCTL_Csc, sizeof(MI_IVE_WpCsc_t)},
    {_MI_IVE_IOCTL_FilterAndCSC, sizeof(MI_IVE_WpFilterAndCsc_t)},
    {_MI_IVE_IOCTL_Sobel, sizeof(MI_IVE_WpSobel_t)},
    {_MI_IVE_IOCTL_MagAndAng, sizeof(MI_IVE_WpMagAndAng_t)},
    {_MI_IVE_IOCTL_Dilate, sizeof(MI_IVE_WpDilate_t)},
    {_MI_IVE_IOCTL_Erode, sizeof(MI_IVE_WpErode_t)},
    {_MI_IVE_IOCTL_Thresh, sizeof(MI_IVE_WpThresh_t)},
    {_MI_IVE_IOCTL_And, sizeof(MI_IVE_WpAnd_t)},
    {_MI_IVE_IOCTL_Sub, sizeof(MI_IVE_WpSub_t)},
    {_MI_IVE_IOCTL_Or, sizeof(MI_IVE_WpOr_t)},
    {_MI_IVE_IOCTL_Integ, sizeof(MI_IVE_WpInteg_t)},
    {_MI_IVE_IOCTL_Hist, sizeof(MI_IVE_WpHist_t)},
    {_MI_IVE_IOCTL_ThreshS16, sizeof(MI_IVE_WpThreshS16_t)},
    {_MI_IVE_IOCTL_ThreshU16, sizeof(MI_IVE_WpThreshU16_t)},
    {_MI_IVE_IOCTL_16BitTo8Bit, sizeof(MI_IVE_Wp16BitTo8Bit_t)},
    {_MI_IVE_IOCTL_OrdStatFilter, sizeof(MI_IVE_WpOrdStatFilter_t)},
    {_MI_IVE_IOCTL_Map, sizeof(MI_IVE_WpMap_t)},
    {_MI_IVE_IOCTL_Add, sizeof(MI_IVE_WpAdd_t)},
    {_MI_IVE_IOCTL_Xor, sizeof(MI_IVE_WpXor_t)},
    {_MI_IVE_IOCTL_Ncc, sizeof(MI_IVE_WpNcc_t)},
    {_MI_IVE_IOCTL_Ccl, sizeof(MI_IVE_WpCcl_t)},
    {_MI_IVE_IOCTL_Gmm, sizeof(MI_IVE_WpGmm_t)},
    {_MI_IVE_IOCTL_Lbp, sizeof(MI_IVE_WpLbp_t)},
    {_MI_IVE_IOCTL_Sad, sizeof(MI_IVE_WpSad_t)},
    {_MI_IVE_IOCTL_Resize, sizeof(MI_IVE_WpResize_t)},
    {_MI_IVE_IOCTL_Bernsen, sizeof(MI_IVE_WpBernsen_t)},
    {_MI_IVE_IOCTL_AdpThresh, sizeof(MI_IVE_WpAdpThresh_t)},
    {_MI_IVE_IOCTL_Bat, sizeof(MI_IVE_WpBat_t)},
    {_MI_IVE_IOCTL_MatrixTransform, sizeof(MI_IVE_WpMatrixTransform_t)},
    {_MI_IVE_IOCTL_ImageDot, sizeof(MI_IVE_WpImageDot_t)},
    {_MI_IVE_IOCTL_AlphaBlending, sizeof(MI_IVE_WpAlphaBlending_t)},
    {_MI_IVE_IOCTL_BgBlur, sizeof(MI_IVE_WpBgblur_t)},
    {_MI_IVE_IOCTL_Mau, sizeof(MI_IVE_WpMAU_t)},
    {_MI_IVE_IOCTL_Opf, sizeof(MI_IVE_WpLkOPFPyr_t)},
    {_MI_IVE_IOCTL_Fast, sizeof(MI_IVE_WpFAST_t)},
    {_MI_IVE_IOCTL_Dma, sizeof(MI_IVE_WpDMA_t)},
};

static MI_S32 _MI_IVE_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_U8 hHandle;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_IVE)
    {
        return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1 && (MI_U32)pstResInfo->u64Key == MI_IVE_RES_KEY_CHN)
    {
        hHandle = pstResInfo->u64Key >> 32;
        if (MI_IVE_IMPL_ForceDestroy(hHandle) != MI_SUCCESS)
        {
            CamOsPrintf("\0015[MI_IVE] chn%u ForceDestroy fail\n", hHandle);
        }
        else
        {
            CamOsPrintf("\0015[MI_IVE] DestroyChn: %d\n", hHandle);
        }
    }

    MI_COMMON_PROCESS_DelResource(pstResInfo);
    CamOsPrintf("\0015[MI_IVE] Free Resource Process\n");
    return MI_SUCCESS;
}

static void _MI_IVE_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init %s\n", name, MI_MODULE_VERSION_STRING);
    MI_IVE_IMPL_Insmod();
}

static void _MI_IVE_IOCTL_Rmmod(const char *name)
{
    CamOsPrintf("module [%s] deinit %s\n", name, MI_MODULE_VERSION_STRING);
    MI_IVE_IMPL_Rmmod();
}

static int _MI_IVE_IOCTL_Resume(void)
{
    return MI_IVE_IMPL_Resume();
}

static int _MI_IVE_IOCTL_Suspend(void)
{
    return MI_IVE_IMPL_Suspend();
}

static void _MI_IVE_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    stResInfo.eModuleId     = E_MI_MODULE_ID_IVE;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_IVE_RES_KEY_DEV;
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_PROCESS_AddResource(&stResInfo);
}

static void _MI_IVE_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_IVE, client->pid, _MI_IVE_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(ive, E_MI_MODULE_ID_IVE, mi_iveApiCallRwsem, g_ioctlTable, _MI_IVE_IOCTL_ProcessInit, _MI_IVE_IOCTL_ProcessExit,
                       _MI_IVE_IOCTL_Insmod, _MI_IVE_IOCTL_Rmmod, _MI_IVE_IOCTL_Resume, _MI_IVE_IOCTL_Suspend, NULL, NULL);
