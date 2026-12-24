#define MI_MODULE_NAME "vdec"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdec_datatype.h"
#include "vdec_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define VDEC_MAX_CHN_NUM 33

typedef struct MI_VDEC_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
} MI_VDEC_IoctlModuleInfo_t;

static MI_VDEC_IoctlModuleInfo_t _stVdecModuleInfo;

MI_MODULE_DEFINE()

#define _MI_WRAPPER_DEVICE_Open(bGetPid) _MI_WRAPPER_DEVICE_Open(TRUE)

MI_S32 MI_VDEC_CreateDev(MI_VDEC_DEV VdecDev, MI_VDEC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_InitDev_t stInitDev;

    memcpy(&stInitDev.stInitParam, pstInitParam, sizeof(stInitDev.stInitParam));

    s32Ret = MI_SYSCALL(0, MI_VDEC_INIT_DEV, &stInitDev);
    if (MI_SUCCESS == s32Ret)
    {
        _stVdecModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_DestroyDev(MI_VDEC_DEV VdecDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Value = 0;

    s32Ret = MI_SYSCALL(0, MI_VDEC_DEINIT_DEV, &u16Value);
    if (MI_SUCCESS == s32Ret)
    {
        _stVdecModuleInfo.u16DevUseCnt--;
    }

    if (0 == _stVdecModuleInfo.u16DevUseCnt)
    {
        MI_S32 s32CloseRet = MI_SYSCALL_CLOSE();

        if (s32Ret == MI_SUCCESS)
            s32Ret = s32CloseRet;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_CreateChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_CreateChn_t stCreateChn;

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    stCreateChn.VdecChn = VdecChn;
    memcpy(&stCreateChn.stChnAttr, pstChnAttr, sizeof(stCreateChn.stChnAttr));

    s32Ret = MI_SYSCALL(0, MI_VDEC_CREATE_CHN, &stCreateChn);

    return s32Ret;
}

MI_S32 MI_VDEC_DestroyChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_DESTROY_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_GetChnAttr(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_CreateChn_t stCreateChn;

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    stCreateChn.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_CHN_ATTR, &stCreateChn);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnAttr, &stCreateChn.stChnAttr, sizeof(stCreateChn.stChnAttr));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_StartChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_START_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_StopChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_STOP_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_GetChnStat(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnStat_t *pstChnStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetChnStat_t stGetChnStat;

    memset(&stGetChnStat, 0, sizeof(stGetChnStat));
    stGetChnStat.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_CHN_STAT, &stGetChnStat);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnStat, &stGetChnStat.stChnStat, sizeof(stGetChnStat.stChnStat));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_FlushChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_FLUSH_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_ResetChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_RESET_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_SetChnParam(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetChnParam_t stGetChnParam;

    memset(&stGetChnParam, 0, sizeof(stGetChnParam));
    stGetChnParam.VdecChn = VdecChn;
    memcpy(&stGetChnParam.stChnParam, pstChnParam, sizeof(stGetChnParam.stChnParam));

    s32Ret = MI_SYSCALL(0, MI_VDEC_SET_CHN_PARAM, &stGetChnParam);

    return s32Ret;
}

MI_S32 MI_VDEC_GetChnParam(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetChnParam_t stGetChnParam;

    memset(&stGetChnParam, 0, sizeof(stGetChnParam));
    stGetChnParam.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_CHN_PARAM, &stGetChnParam);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstChnParam, &stGetChnParam.stChnParam, sizeof(stGetChnParam.stChnParam));
    }

    return s32Ret;
}

static inline MI_S32 _MI_VDEC_SendStream(MI_VDEC_CHN VdecChn, MI_VDEC_VideoStream_t *pstVideoStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_ChnVideoStream_t stChnVideoStrm;

    if (NULL == pstVideoStream->pu8Addr)
    {
        DBG_ERR("VdecChn %d video stream data is null.\n", VdecChn);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }

    memset(&stChnVideoStrm, 0, sizeof(stChnVideoStrm));
    stChnVideoStrm.VdecChn = VdecChn;
    memcpy(&stChnVideoStrm.stVideoStream, pstVideoStream, sizeof(stChnVideoStrm.stVideoStream));
    stChnVideoStrm.s32MilliSec = s32MilliSec;

    s32Ret = MI_SYSCALL(0, MI_VDEC_SEND_STREAM, &stChnVideoStrm);

    return s32Ret;
}

MI_S32 MI_VDEC_SendStream(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_VideoStream_t *pstVideoStream,
                         MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_ERR_VDEC_FAILED;

    if (NULL == pstVideoStream)
    {
        return s32Ret;
    }

    if (0 == pstVideoStream->u32Len)
    {
        return s32Ret;
    }

    s32Ret = _MI_VDEC_SendStream(VdecChn, pstVideoStream, s32MilliSec);

    return s32Ret;
}

MI_S32 MI_VDEC_PauseChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_PAUSE_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_RefreshChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_REFRESH_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_ResumeChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_RESUME_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_StepChn(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_VDEC_STEP_CHN, &VdecChn);

    return s32Ret;
}

MI_S32 MI_VDEC_GetUserData(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_UserData_t *pstUserData,
                           MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    static MI_VDEC_GetUserData_t astGetUserData[VDEC_MAX_CHN_NUM];
    MI_VDEC_GetUserData_t *pstGetUserData;

    if (VdecChn < 0 || VdecChn >= VDEC_MAX_CHN_NUM)
    {
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    pstGetUserData = &astGetUserData[VdecChn];
    memset(pstGetUserData, 0, sizeof(*pstGetUserData));
    pstGetUserData->VdecChn     = VdecChn;
    pstGetUserData->u16DataLen  = sizeof(pstGetUserData->au8UserData);
    pstGetUserData->s32MilliSec = s32MilliSec;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_USER_DATA, pstGetUserData);
    if ((MI_SUCCESS == s32Ret) && (pstGetUserData->u16DataLen > 0))
    {
        pstUserData->pu8Addr = pstGetUserData->au8UserData;
        pstUserData->u32Len  = pstGetUserData->u16DataLen;
        pstUserData->bValid  = pstGetUserData->bValid;
    }
    else
    {
        pstUserData->pu8Addr = NULL;
        pstUserData->bValid  = FALSE;
        pstUserData->u32Len  = 0;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_ReleaseUserData(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_UserData_t *pstUserData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_SetDisplayMode(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_DisplayMode_e eDisplayMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDisplayMode_t stGetDisplayMode;

    memset(&stGetDisplayMode, 0, sizeof(stGetDisplayMode));
    stGetDisplayMode.VdecChn = VdecChn;
    stGetDisplayMode.eDisplayMode = eDisplayMode;

    s32Ret = MI_SYSCALL(0, MI_VDEC_SET_DISPLAY_MODE, &stGetDisplayMode);

    return s32Ret;
}

MI_S32 MI_VDEC_GetDisplayMode(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_DisplayMode_e *peDisplayMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDisplayMode_t stGetDisplayMode;

    memset(&stGetDisplayMode, 0, sizeof(stGetDisplayMode));
    stGetDisplayMode.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_DISPLAY_MODE, &stGetDisplayMode);
    if (MI_SUCCESS == s32Ret)
    {
        *peDisplayMode = stGetDisplayMode.eDisplayMode;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetOutputPortAttr(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(stGetOutputPortAttr));
    stGetOutputPortAttr.VdecChn = VdecChn;
    memcpy(&stGetOutputPortAttr.stOutputPortAttr, pstOutputPortAttr, sizeof(stGetOutputPortAttr.stOutputPortAttr));

    s32Ret = MI_SYSCALL(0, MI_VDEC_SET_OUTPUTPORT_ATTR, &stGetOutputPortAttr);

    return s32Ret;
}

MI_S32 MI_VDEC_GetOutputPortAttr(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(stGetOutputPortAttr));
    stGetOutputPortAttr.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_OUTPUTPORT_ATTR, &stGetOutputPortAttr);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr, sizeof(stGetOutputPortAttr.stOutputPortAttr));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetOutputPortLayoutMode(MI_VDEC_DEV VdecDev, MI_VDEC_OutbufLayoutMode_e eBufTileMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutbufLayoutMode_t stGetBufTileMode;

    memset(&stGetBufTileMode, 0, sizeof(stGetBufTileMode));
    stGetBufTileMode.eBufTileMode = eBufTileMode;

    s32Ret = MI_SYSCALL(0, MI_VDEC_SET_OUTBUF_LAYOUT_MODE, &stGetBufTileMode);

    return s32Ret;
}

MI_S32 MI_VDEC_GetOutputPortLayoutMode(MI_VDEC_DEV VdecDev, MI_VDEC_OutbufLayoutMode_e *peBufTileMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetOutbufLayoutMode_t stGetBufTileMode;

    memset(&stGetBufTileMode, 0, sizeof(stGetBufTileMode));

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_OUTBUF_LAYOUT_MODE, &stGetBufTileMode);
    if (MI_SUCCESS == s32Ret)
    {
        *peBufTileMode = stGetBufTileMode.eBufTileMode;
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetDestCrop(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDestCrop_t stGetDestCrop;

    memset(&stGetDestCrop, 0, sizeof(stGetDestCrop));
    stGetDestCrop.VdecChn = VdecChn;
    memcpy(&stGetDestCrop.stCropCfg, pstCropCfg, sizeof(stGetDestCrop.stCropCfg));

    s32Ret = MI_SYSCALL(0, MI_VDEC_SET_DEST_CROP, &stGetDestCrop);

    return s32Ret;
}

MI_S32 MI_VDEC_GetDestCrop(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn, MI_VDEC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_GetDestCrop_t stGetDestCrop;

    memset(&stGetDestCrop, 0, sizeof(stGetDestCrop));
    stGetDestCrop.VdecChn = VdecChn;

    s32Ret = MI_SYSCALL(0, MI_VDEC_GET_DEST_CROP, &stGetDestCrop);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstCropCfg, &stGetDestCrop.stCropCfg, sizeof(stGetDestCrop.stCropCfg));
    }

    return s32Ret;
}

MI_S32 MI_VDEC_SetChnErrHandlePolicy(MI_VDEC_DEV VdecDev, MI_VDEC_CHN VdecChn,
                                     MI_VDEC_ErrHandlePolicy_t *pstErrHandlePolicy)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_SetChnErrHandlePolicy_t stErrHandlePolicy;

    memset(&stErrHandlePolicy, 0, sizeof(stErrHandlePolicy));
    stErrHandlePolicy.VdecChn = VdecChn;
    stErrHandlePolicy.stErrHandlePolicy.bUseCusPolicy           = pstErrHandlePolicy->bUseCusPolicy;
    stErrHandlePolicy.stErrHandlePolicy.u8ErrMBPercentThreshold = pstErrHandlePolicy->u8ErrMBPercentThreshold;

    s32Ret = MI_SYSCALL(0, MI_VDEC_SET_CHN_ERR_HANDLEPOLICY, &stErrHandlePolicy);

    return s32Ret;
}
