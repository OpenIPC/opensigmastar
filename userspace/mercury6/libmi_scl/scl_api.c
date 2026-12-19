#define MI_MODULE_NAME "scl"

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "scl_ioctl.h"

MI_MODULE_DEFINE(scl)

static MI_SCL_IoctlModuleInfo_t g_stSclModuleInfo;

MI_S32 MI_SCL_CreateDevice(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevAttr_t stCreateDev;

    stCreateDev.DevId = DevId;
    stCreateDev.stDevAttr = *pstSclDevAttr;
    s32Ret = MI_SYSCALL(MI_SCL_CREATE_DEVICE, &stCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stSclModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_SCL_DESTROY_DEVICE, &DevId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stSclModuleInfo.u16DevUseCnt--;
    }

    if (g_stSclModuleInfo.u16DevUseCnt == 0)
    {
        s32Ret = MI_SYSCALL_CLOSE();
    }

    return s32Ret;
}

MI_S32 MI_SCL_CreateChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlChnAttr_t stCreateChn;

    stCreateChn.DevId = DevId;
    stCreateChn.ChnId = ChnId;
    stCreateChn.stChAttr = *pstChnAttr;
    s32Ret = MI_SYSCALL(MI_SCL_CREATE_CHANNEL, &stCreateChn);

    return s32Ret;
}

MI_S32 MI_SCL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SCL_DESTROY_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_SCL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlChnParam_t stChnParam;

    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    stChnParam.stChnParam = *pstChnParam;
    s32Ret = MI_SYSCALL(MI_SCL_SET_CHN_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_SCL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlChnParam_t stChnParam;

    memset(&stChnParam, 0, sizeof(MI_SCL_IoctlChnParam_t));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SCL_GET_CHN_PARAM, &stChnParam);
    *pstChnParam = stChnParam.stChnParam;

    return s32Ret;
}

MI_S32 MI_SCL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlInputPortCrop_t stInputCrop;

    stInputCrop.DevId = DevId;
    stInputCrop.ChnId = ChnId;
    stInputCrop.stCropInfo = *pstCropInfo;
    s32Ret = MI_SYSCALL(MI_SCL_SET_INPUTPORT_CROP, &stInputCrop);

    return s32Ret;
}

MI_S32 MI_SCL_GetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlInputPortCrop_t stInputCrop;

    memset(&stInputCrop, 0, sizeof(MI_SCL_IoctlInputPortCrop_t));
    stInputCrop.DevId = DevId;
    stInputCrop.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SCL_GET_INPUTPORT_CROP, &stInputCrop);
    *pstCropInfo = stInputCrop.stCropInfo;

    return s32Ret;
}

MI_S32 MI_SCL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SCL_START_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_SCL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SCL_STOP_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_SCL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId,
                                 MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlSetOutputPortParam_t stOutputParam;

    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    stOutputParam.stOutputParam = *pstOutPortParam;
    s32Ret = MI_SYSCALL(MI_SCL_SET_OUTPUTPORT_PARAM, &stOutputParam);

    return s32Ret;
}

MI_S32 MI_SCL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId,
                                 MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlSetOutputPortParam_t stOutputParam;

    memset(&stOutputParam, 0, sizeof(MI_SCL_IoctlSetOutputPortParam_t));
    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SCL_GET_OUTPUTPORT_PARAM, &stOutputParam);
    *pstOutPortParam = stOutputParam.stOutputParam;

    return s32Ret;
}

MI_S32 MI_SCL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret;
    MI_SCL_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SCL_ENABLE_OUTPUTPORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_SCL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret;
    MI_SCL_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SCL_DISABLE_OUTPUTPORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_SCL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                         MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret;
    MI_SCL_StretchBuff_t stSclStretchBuff;

    memset(&stSclStretchBuff, 0, sizeof(MI_SCL_StretchBuff_t));
    stSclStretchBuff.stSrcBuf = *pstSrcBuf;
    stSclStretchBuff.stSrcCrop = *pstSrcCrop;
    stSclStretchBuff.stDstBuf = *pstDstBuf;
    stSclStretchBuff.eFilterType = eFilterType;
    s32Ret = MI_SYSCALL(MI_SCL_STRETCH_BUF, &stSclStretchBuff);

    return s32Ret;
}
