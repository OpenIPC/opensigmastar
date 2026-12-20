#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_divp version: project_commit.aa6e4b0 sdk_commit.33b0b04 build_time.20201124143518
#define MI_MODULE_NAME "divp"
#define MI_SYSCALL_IOCTL_FMT_INT

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_divp_datatype.h"
#include "divp_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_ChnAttrParams_t stCreateChn;

    memset(&stCreateChn, 0, sizeof(stCreateChn));

    stCreateChn.DivpChn = DivpChn;
    memcpy(&stCreateChn.stChnAttr, pstAttr, sizeof(MI_DIVP_ChnAttr_t));

    s32Ret = MI_SYSCALL(MI_DIVP_CREATE_CHN, &stCreateChn);
    return s32Ret;
}

MI_S32 MI_DIVP_DestroyChn(MI_DIVP_CHN DivpChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    s32Ret = MI_SYSCALL(MI_DIVP_DESTROY_CHN, &DivpChn);
    return s32Ret;
}

MI_S32 MI_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_ChnAttrParams_t stSetChnAttr;

    memset(&stSetChnAttr, 0, sizeof(stSetChnAttr));
    stSetChnAttr.DivpChn = DivpChn;
    memcpy(&stSetChnAttr.stChnAttr, pstAttr, sizeof(MI_DIVP_ChnAttr_t));

    s32Ret = MI_SYSCALL(MI_DIVP_SET_CHN_ATTR, &stSetChnAttr);
    return s32Ret;
}

MI_S32 MI_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_ChnAttrParams_t stGetChnStat;

    memset(&stGetChnStat, 0, sizeof(stGetChnStat));
    stGetChnStat.DivpChn = DivpChn;

    s32Ret = MI_SYSCALL(MI_DIVP_GET_CHN_ATTR, &stGetChnStat);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetChnStat.stChnAttr, sizeof(MI_DIVP_ChnAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_DIVP_StartChn(MI_DIVP_CHN DivpChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    s32Ret = MI_SYSCALL(MI_DIVP_START_CHN, &DivpChn);
    return s32Ret;
}

MI_S32 MI_DIVP_StopChn(MI_DIVP_CHN DivpChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    s32Ret = MI_SYSCALL(MI_DIVP_STOP_CHN, &DivpChn);
    return s32Ret;
}

MI_S32 MI_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_OutputPortAttrParams_t stSetOutputPortAttr;

    memset(&stSetOutputPortAttr, 0, sizeof(stSetOutputPortAttr));
    stSetOutputPortAttr.DivpChn = DivpChn;

    memcpy(&stSetOutputPortAttr.stOutputPortAttr, pstOutputPortAttr, sizeof(MI_DIVP_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_DIVP_SET_OUTPUT_PORT_ATTR, &stSetOutputPortAttr);
    return s32Ret;
}

MI_S32 MI_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_OutputPortAttrParams_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(stGetOutputPortAttr));
    stGetOutputPortAttr.DivpChn = DivpChn;

    s32Ret = MI_SYSCALL(MI_DIVP_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr, sizeof(MI_DIVP_OutputPortAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_DIVP_RefreshChn(MI_DIVP_CHN DivpChn)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    s32Ret = MI_SYSCALL(MI_DIVP_REFRESH_CHN, &DivpChn);
    return s32Ret;
}

MI_S32 MI_DIVP_StretchBuf(MI_DIVP_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_DIVP_DirectBuf_t *pstDstBuf)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_DirectBufParams_t stDirectBufParams;

    if (NULL == pstSrcBuf || NULL == pstDstBuf)
        return s32Ret;

    memset(&stDirectBufParams, 0, sizeof(stDirectBufParams));
    memcpy(&stDirectBufParams.stSrcBuf, pstSrcBuf, sizeof(MI_DIVP_DirectBuf_t));
    memcpy(&stDirectBufParams.stDstBuf, pstDstBuf, sizeof(MI_DIVP_DirectBuf_t));
    if (pstSrcCrop)
        memcpy(&stDirectBufParams.stSrcCrop, pstSrcCrop, sizeof(MI_SYS_WindowRect_t));

    stDirectBufParams.eFilterType = E_MI_DIVP_FILTER_TYPE_AUTO;

    s32Ret = MI_SYSCALL(MI_DIVP_STRETCH_BUF, &stDirectBufParams);
    return s32Ret;
}

MI_S32 MI_DIVP_StretchBufEx(MI_DIVP_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_DIVP_DirectBuf_t *pstDstBuf, MI_DIVP_FilterType_e eFilterType)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DIVP_DirectBufParams_t stDirectBlitExParams;

    if (NULL == pstSrcBuf || NULL == pstDstBuf)
        return s32Ret;

    memset(&stDirectBlitExParams, 0, sizeof(stDirectBlitExParams));
    memcpy(&stDirectBlitExParams.stSrcBuf, pstSrcBuf, sizeof(MI_DIVP_DirectBuf_t));
    memcpy(&stDirectBlitExParams.stDstBuf, pstDstBuf, sizeof(MI_DIVP_DirectBuf_t));
    if (pstSrcCrop)
        memcpy(&stDirectBlitExParams.stSrcCrop, pstSrcCrop, sizeof(MI_SYS_WindowRect_t));

    stDirectBlitExParams.eFilterType = eFilterType;

    s32Ret = MI_SYSCALL(MI_DIVP_STRETCH_BUF, &stDirectBlitExParams);
    return s32Ret;
}

MI_S32 MI_DIVP_InitDev(MI_DIVP_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_DIVP_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
