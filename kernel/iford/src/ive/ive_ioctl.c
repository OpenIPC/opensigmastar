#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_process.h"
#include "mi_ive_datatype.h"
#include "ive_ioctl.h"
#include "mi_ive_impl.h"
#include "internal/kernel/mi_module_ioctl.h"

#define MI_IVE_RES_KEY_DEV 0
#define MI_IVE_RES_KEY_CHN 2

#define MI_IVE_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

static CamOsRwsem_t mi_iveApiCallRwsem;

static MI_S32 MI_IVE_IOCTL_Create(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_CreateData_t *pstArg = (MI_IVE_CreateData_t *)ptr;
    MI_S32               s32Ret;

    AUTO_LOCK(env, mi_iveApiCallRwsem);

    s32Ret = MI_IVE_IMPL_Create(pstArg->hHandle, &pstArg->pDebugMemUsrVa);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.eModuleId     = E_MI_MODULE_ID_IVE;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.u64Key        = MI_IVE_RES_KEY(MI_IVE_RES_KEY_CHN, pstArg->hHandle);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_IVE_IOCTL_Destroy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_HANDLE *          phHandle = (MI_IVE_HANDLE *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_iveApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_IVE;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_IVE_RES_KEY(MI_IVE_RES_KEY_CHN, *phHandle);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_IVE_IMPL_Destroy(*phHandle);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_IVE_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_GetPollData_t *pstArg   = (MI_IVE_GetPollData_t *)ptr;
    void *                pPrivate = NULL;
    MI_S32                s32Ret;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    s32Ret               = MI_IVE_IMPL_GetPollData(pstArg->hHandle, &pPrivate, pstArg->s32Fd);
    pstArg->pPrivateData = pPrivate;
    return s32Ret;
}

static MI_S32 MI_IVE_IOCTL_Reset(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Reset(*(MI_IVE_HANDLE *)ptr);
}

static MI_S32 MI_IVE_IOCTL_Poll(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Poll(*(MI_IVE_HANDLE *)ptr);
}

static MI_S32 MI_IVE_IOCTL_Filter(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Fiilter_t *pstArg = (MI_IVE_Wp_Fiilter_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Filter(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stFltCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Csc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Csc_t *pstArg = (MI_IVE_Wp_Csc_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_CSC(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stCscCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_FilterAndCSC(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_FilterAndCsc_t *pstArg = (MI_IVE_Wp_FilterAndCsc_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_FilterAndCSC(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stFltCscCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Sobel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Sobel_t *pstArg = (MI_IVE_Wp_Sobel_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Sobel(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDstH, &pstArg->stDstV, &pstArg->stSobelCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_MagAndAng(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_MagAndAng_t *pstArg = (MI_IVE_Wp_MagAndAng_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_MagAndAng(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDstMag, &pstArg->stDstAng, &pstArg->stMagAndAngCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Dilate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Dilate_t *pstArg = (MI_IVE_Wp_Dilate_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Dilate(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stDilateCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Erode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Erode_t *pstArg = (MI_IVE_Wp_Erode_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Erode(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stErodeCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Thresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Thresh_t *pstArg = (MI_IVE_Wp_Thresh_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Thresh(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stThrCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_And(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_And_t *pstArg = (MI_IVE_Wp_And_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_And(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Sub(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Sub_t *pstArg = (MI_IVE_Wp_Sub_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Sub(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, &pstArg->stSubCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Or(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Or_t *pstArg = (MI_IVE_Wp_Or_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Or(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Integ(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Integ_t *pstArg = (MI_IVE_Wp_Integ_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Integ(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stIntegCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Hist(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Hist_t *pstArg = (MI_IVE_Wp_Hist_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Hist(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_ThreshS16(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_ThreshS16_t *pstArg = (MI_IVE_Wp_ThreshS16_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_ThreshS16(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stThrS16Ctrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_ThreshU16(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_ThreshU16_t *pstArg = (MI_IVE_Wp_ThreshU16_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_ThreshU16(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stThrU16Ctrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_16BitTo8Bit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_16BitTo8Bit_t *pstArg = (MI_IVE_Wp_16BitTo8Bit_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_16To8Bit(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->st16BitTo8BitCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_OrdStatFilter(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_OrdStatFilter_t *pstArg = (MI_IVE_Wp_OrdStatFilter_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_OrdStatFilter(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stOrdStatFltCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Map(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Map_t *pstArg = (MI_IVE_Wp_Map_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Map(pstArg->hHandle, &pstArg->stSrc, &pstArg->stMap, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Add(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Add_t *pstArg = (MI_IVE_Wp_Add_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Add(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, &pstArg->stAddCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Xor(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Xor_t *pstArg = (MI_IVE_Wp_Xor_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Xor(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Ncc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Ncc_t *pstArg = (MI_IVE_Wp_Ncc_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Ncc(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Ccl(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Ccl_t *pstArg = (MI_IVE_Wp_Ccl_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Ccl(pstArg->hHandle, &pstArg->stSrcDst, &pstArg->stCclCtrl, pstArg->u64PhyMidMem, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Gmm(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Gmm_t *pstArg = (MI_IVE_Wp_Gmm_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Gmm(pstArg->hHandle, &pstArg->stSrc, &pstArg->stFg, &pstArg->stBg, &pstArg->stModel, &pstArg->stGmmCtrl, pstArg->bRestartLearning, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Lbp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Lbp_t *pstArg = (MI_IVE_Wp_Lbp_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Lbp(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, &pstArg->stLbpCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Sad(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Sad_t *pstArg = (MI_IVE_Wp_Sad_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Sad(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stSad, &pstArg->stThr, &pstArg->stSadCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Resize(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Resize_t *pstArg = (MI_IVE_Wp_Resize_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Resize(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stResizeCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Bernsen(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Bernsen_t *pstArg = (MI_IVE_Wp_Bernsen_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Bernsen(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDst, &pstArg->stBernsenCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_AdpThresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_AdpThresh_t *pstArg = (MI_IVE_Wp_AdpThresh_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_AdpThresh(pstArg->hHandle, &pstArg->stSrc, &pstArg->stInteg, &pstArg->stDst, &pstArg->stAdpThrCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_Bat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Bat_t *pstArg = (MI_IVE_Wp_Bat_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Bat(pstArg->hHandle, &pstArg->stSrc, &pstArg->stDstH, &pstArg->stDstV, &pstArg->stCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_MatrixTransform(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_MatrixTransform_t *pstArg = (MI_IVE_Wp_MatrixTransform_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_MatrixTransform(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stSrc3, &pstArg->stDst1, &pstArg->stDst2, &pstArg->stDst3, &pstArg->stMatrTranfCtrl, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_ImageDot(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_ImageDot_t *pstArg = (MI_IVE_Wp_ImageDot_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_ImageDot(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_AlphaBlending(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_AlphaBlending_t *pstArg = (MI_IVE_Wp_AlphaBlending_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_AlphaBlending(pstArg->hHandle, &pstArg->stSrc1, &pstArg->stSrc2, &pstArg->stAlpha, &pstArg->stDst, pstArg->ePriority);
}

static MI_S32 MI_IVE_IOCTL_BGBlur(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_IVE_Wp_Bgblur_t *pstArg = (MI_IVE_Wp_Bgblur_t *)ptr;

    AUTO_LOCK(env, mi_iveApiCallRwsem);
    return MI_IVE_IMPL_Bgblur(pstArg->hHandle, &pstArg->stSrcYMask, &pstArg->stSrcUvMask, &pstArg->stSrcOri, &pstArg->stSrcRepBg, &pstArg->stDst, &pstArg->stCtrl, pstArg->u64PhyMidMem, pstArg->ePriority);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[38] = {
    {.ioctl_func = MI_IVE_IOCTL_Create, .u32IoctlSize = 8},
    {.ioctl_func = MI_IVE_IOCTL_Destroy, .u32IoctlSize = 4},
    {.ioctl_func = MI_IVE_IOCTL_GetPollData, .u32IoctlSize = 12},
    {.ioctl_func = MI_IVE_IOCTL_Reset, .u32IoctlSize = 4},
    {.ioctl_func = MI_IVE_IOCTL_Poll, .u32IoctlSize = 4},
    {.ioctl_func = MI_IVE_IOCTL_Filter, .u32IoctlSize = 152},
    {.ioctl_func = MI_IVE_IOCTL_Csc, .u32IoctlSize = 128},
    {.ioctl_func = MI_IVE_IOCTL_FilterAndCSC, .u32IoctlSize = 152},
    {.ioctl_func = MI_IVE_IOCTL_Sobel, .u32IoctlSize = 208},
    {.ioctl_func = MI_IVE_IOCTL_MagAndAng, .u32IoctlSize = 208},
    {.ioctl_func = MI_IVE_IOCTL_Dilate, .u32IoctlSize = 152},
    {.ioctl_func = MI_IVE_IOCTL_Erode, .u32IoctlSize = 152},
    {.ioctl_func = MI_IVE_IOCTL_Thresh, .u32IoctlSize = 136},
    {.ioctl_func = MI_IVE_IOCTL_And, .u32IoctlSize = 176},
    {.ioctl_func = MI_IVE_IOCTL_Sub, .u32IoctlSize = 184},
    {.ioctl_func = MI_IVE_IOCTL_Or, .u32IoctlSize = 176},
    {.ioctl_func = MI_IVE_IOCTL_Integ, .u32IoctlSize = 128},
    {.ioctl_func = MI_IVE_IOCTL_Hist, .u32IoctlSize = 80},
    {.ioctl_func = MI_IVE_IOCTL_ThreshS16, .u32IoctlSize = 136},
    {.ioctl_func = MI_IVE_IOCTL_ThreshU16, .u32IoctlSize = 136},
    {.ioctl_func = MI_IVE_IOCTL_16BitTo8Bit, .u32IoctlSize = 128},
    {.ioctl_func = MI_IVE_IOCTL_OrdStatFilter, .u32IoctlSize = 128},
    {.ioctl_func = MI_IVE_IOCTL_Map, .u32IoctlSize = 136},
    {.ioctl_func = MI_IVE_IOCTL_Add, .u32IoctlSize = 184},
    {.ioctl_func = MI_IVE_IOCTL_Xor, .u32IoctlSize = 176},
    {.ioctl_func = MI_IVE_IOCTL_Ncc, .u32IoctlSize = 136},
    {.ioctl_func = MI_IVE_IOCTL_Ccl, .u32IoctlSize = 88},
    {.ioctl_func = MI_IVE_IOCTL_Gmm, .u32IoctlSize = 224},
    {.ioctl_func = MI_IVE_IOCTL_Lbp, .u32IoctlSize = 192},
    {.ioctl_func = MI_IVE_IOCTL_Sad, .u32IoctlSize = 248},
    {.ioctl_func = MI_IVE_IOCTL_Resize, .u32IoctlSize = 128},
    {.ioctl_func = MI_IVE_IOCTL_Bernsen, .u32IoctlSize = 128},
    {.ioctl_func = MI_IVE_IOCTL_AdpThresh, .u32IoctlSize = 184},
    {.ioctl_func = MI_IVE_IOCTL_Bat, .u32IoctlSize = 104},
    {.ioctl_func = MI_IVE_IOCTL_MatrixTransform, .u32IoctlSize = 392},
    {.ioctl_func = MI_IVE_IOCTL_ImageDot, .u32IoctlSize = 176},
    {.ioctl_func = MI_IVE_IOCTL_AlphaBlending, .u32IoctlSize = 232},
    {.ioctl_func = MI_IVE_IOCTL_BGBlur, .u32IoctlSize = 312},
};

static MI_S32 MI_IVE_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_S32 MVar1;
    char *p0;
    u32 hHandle;

    if (pstResInfo->eModuleId == E_MI_MODULE_ID_IVE)
    {
        if ((pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1) && ((int)pstResInfo->u64Key == 2))
        {
            hHandle = *(u32 *)((int)&pstResInfo->u64Key + 4) & 0xff;
            MVar1 = MI_IVE_IMPL_ForceDestroy(hHandle);
            if (MVar1 == 0)
            {
                p0 = "\0015[MI_IVE] DestroyChn: %d\n";
            }
            else
                p0 = "\0015[MI_IVE] chn%u ForceDestroy fail\n";
            CamOsPrintf(p0,hHandle);
        }
        MI_COMMON_DelResource(pstResInfo);
        CamOsPrintf("\0015[MI_IVE] Free Resource Process\n");
        MVar1 = 0;
    }
    else
        MVar1 = MI_IVE_ERR_ILLEGAL_PARAM;
    return MVar1;
}

static void MI_IVE_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init %s\n",name,"2024-09-24_16-42-44");
    MI_IVE_IMPL_Insmod();
}

static void MI_IVE_IOCTL_Rmmod(const char *name)
{
    CamOsPrintf("module [%s] deinit %s\n",name,"2024-09-24_16-42-44");
    MI_IVE_IMPL_Rmmod();
}

static int MI_IVE_IOCTL_Resume(void)
{
    return MI_IVE_IMPL_Resume();
}

static int MI_IVE_IOCTL_Suspend(void)
{
    return MI_IVE_IMPL_Suspend();
}

static void MI_IVE_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    stResInfo.eModuleId     = E_MI_MODULE_ID_IVE;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_IVE_RES_KEY_DEV;
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_IVE_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_IVE, client->pid, MI_IVE_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(ive, E_MI_MODULE_ID_IVE, mi_iveApiCallRwsem, g_ioctlTable, MI_IVE_IOCTL_ProcessInit, MI_IVE_IOCTL_ProcessExit,
                       MI_IVE_IOCTL_Insmod, MI_IVE_IOCTL_Rmmod, MI_IVE_IOCTL_Resume, MI_IVE_IOCTL_Suspend, NULL, NULL);
