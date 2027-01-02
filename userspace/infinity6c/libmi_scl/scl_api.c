#define MI_MODULE_NAME "scl"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "scl_ioctl.h"
#include "mi_syscall.h"

#define MI_SCL_CREATE_DEVICE        _IOW('i', 0, MI_SCL_IoctlDevAttr_t)
#define MI_SCL_DESTROY_DEVICE       _IOW('i', 1, MI_SCL_DEV)
#define MI_SCL_CREATE_CHANNEL       _IOW('i', 2, MI_SCL_IoctlChnAttr_t)
#define MI_SCL_DESTROY_CHANNEL      _IOW('i', 3, MI_SCL_IoctlDevChnId_t)
#define MI_SCL_SET_INPUTPORT_CROP   _IOW('i', 4, MI_SCL_IoctlInputPortCrop_t)
#define MI_SCL_GET_INPUTPORT_CROP   _IOWR('i', 5, MI_SCL_IoctlInputPortCrop_t)
#define MI_SCL_SET_CHN_PARAM        _IOW('i', 6, MI_SCL_IoctlChnParam_t)
#define MI_SCL_GET_CHN_PARAM        _IOWR('i', 7, MI_SCL_IoctlChnParam_t)
#define MI_SCL_START_CHANNEL        _IOW('i', 8, MI_SCL_IoctlDevChnId_t)
#define MI_SCL_STOP_CHANNEL         _IOW('i', 9, MI_SCL_IoctlDevChnId_t)
#define MI_SCL_SET_OUTPUTPORT_PARAM _IOW('i', 10, MI_SCL_IoctlSetOutputPortParam_t)
#define MI_SCL_GET_OUTPUTPORT_PARAM _IOWR('i', 11, MI_SCL_IoctlSetOutputPortParam_t)
#define MI_SCL_ENABLE_OUTPUTPORT    _IOW('i', 12, MI_SCL_DevChnPortId_t)
#define MI_SCL_DISABLE_OUTPUTPORT   _IOW('i', 13, MI_SCL_DevChnPortId_t)
#define MI_SCL_STRETCH_BUF          _IOW('i', 14, MI_SCL_StretchBuff_t)
#define MI_SCL_STRETCH_BUF_OSD      _IOW('i', 15, MI_SCL_StretchBuffOsd_t)

#ifdef CHIP_IFADO
#define SCL_CHECK_PTR(cond)             \
    do                                  \
    {                                   \
        if (!(cond))                    \
            return MI_ERR_SCL_NULL_PTR; \
    } while (0)
#else
#define SCL_CHECK_PTR(cond)

typedef struct MI_SCL_StretchBuffOsd_s
{
    MI_SCL_DirectBuf_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcCrop;
    MI_SCL_DirectBuf_t stDstBuf;
    MI_SCL_DirectOsdBuf_t stDstOsdBuf;
    MI_SCL_FilterType_e eFilterType;
} MI_SCL_StretchBuffOsd_t;
#endif

typedef struct MI_SCL_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
} MI_SCL_IoctlModuleInfo_t;

MI_MODULE_DEFINE()

static MI_SCL_IoctlModuleInfo_t g_stSclModuleInfo;

MI_S32 MI_SCL_CreateDevice(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevAttr_t stCreateDev;

    SCL_CHECK_PTR(pstSclDevAttr);

    stCreateDev.DevId = DevId;
    stCreateDev.stDevAttr = *pstSclDevAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_CREATE_DEVICE, &stCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stSclModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_DESTROY_DEVICE, &DevId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stSclModuleInfo.u16DevUseCnt--;
    }

    if (g_stSclModuleInfo.u16DevUseCnt == 0)
    {
        MI_S32 s32CloseRet = MI_SYSCALL_CLOSE();

#ifndef CHIP_IFORD
        if (s32Ret == MI_SUCCESS)
#endif
            s32Ret = s32CloseRet;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CreateChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlChnAttr_t stCreateChn;

    SCL_CHECK_PTR(pstChnAttr);

    stCreateChn.DevId = DevId;
    stCreateChn.ChnId = ChnId;
    stCreateChn.stChAttr = *pstChnAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_CREATE_CHANNEL, &stCreateChn);

    return s32Ret;
}

MI_S32 MI_SCL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_DESTROY_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_SCL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlChnParam_t stChnParam;

    SCL_CHECK_PTR(pstChnParam);

    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    memcpy(&stChnParam.stChnParam, pstChnParam, sizeof(stChnParam.stChnParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_SET_CHN_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_SCL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlChnParam_t stChnParam;

    SCL_CHECK_PTR(pstChnParam);

    memset(&stChnParam, 0, sizeof(MI_SCL_IoctlChnParam_t));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_GET_CHN_PARAM, &stChnParam);
    *pstChnParam = stChnParam.stChnParam;

    return s32Ret;
}

MI_S32 MI_SCL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlInputPortCrop_t stInputCrop;

    SCL_CHECK_PTR(pstCropInfo);

    stInputCrop.DevId = DevId;
    stInputCrop.ChnId = ChnId;
    stInputCrop.stCropInfo = *pstCropInfo;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_SET_INPUTPORT_CROP, &stInputCrop);

    return s32Ret;
}

MI_S32 MI_SCL_GetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlInputPortCrop_t stInputCrop;

    SCL_CHECK_PTR(pstCropInfo);

    memset(&stInputCrop, 0, sizeof(MI_SCL_IoctlInputPortCrop_t));
    stInputCrop.DevId = DevId;
    stInputCrop.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_GET_INPUTPORT_CROP, &stInputCrop);
    *pstCropInfo = stInputCrop.stCropInfo;

    return s32Ret;
}

MI_S32 MI_SCL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_START_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_SCL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_STOP_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_SCL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId,
                                 MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlSetOutputPortParam_t stOutputParam;

    SCL_CHECK_PTR(pstOutPortParam);

    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    memcpy(&stOutputParam.stOutputParam, pstOutPortParam, sizeof(stOutputParam.stOutputParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_SET_OUTPUTPORT_PARAM, &stOutputParam);

    return s32Ret;
}

MI_S32 MI_SCL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId,
                                 MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_SCL_IoctlSetOutputPortParam_t stOutputParam;

    SCL_CHECK_PTR(pstOutPortParam);

    memset(&stOutputParam, 0, sizeof(MI_SCL_IoctlSetOutputPortParam_t));
    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_GET_OUTPUTPORT_PARAM, &stOutputParam);
    memcpy(pstOutPortParam, &stOutputParam.stOutputParam, sizeof(stOutputParam.stOutputParam));

    return s32Ret;
}

MI_S32 MI_SCL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret;
    MI_SCL_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_ENABLE_OUTPUTPORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_SCL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret;
    MI_SCL_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_SCL_DISABLE_OUTPUTPORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_SCL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                         MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret;
    MI_SCL_StretchBuff_t stSclStretchBuff;

    SCL_CHECK_PTR(pstSrcBuf && pstSrcCrop && pstDstBuf);

    memset(&stSclStretchBuff, 0, sizeof(MI_SCL_StretchBuff_t));
    memcpy(&stSclStretchBuff.stSrcBuf, pstSrcBuf, sizeof(stSclStretchBuff.stSrcBuf));
    memcpy(&stSclStretchBuff.stSrcCrop, pstSrcCrop, sizeof(stSclStretchBuff.stSrcCrop));
    memcpy(&stSclStretchBuff.stDstBuf, pstDstBuf, sizeof(stSclStretchBuff.stDstBuf));
    stSclStretchBuff.eFilterType = eFilterType;
    s32Ret = MI_SYSCALL(0, MI_SCL_STRETCH_BUF, &stSclStretchBuff);

    return s32Ret;
}

MI_S32 MI_SCL_StretchBufOsd(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                            MI_SCL_DirectOsdBuf_t *pstDstOsdBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret;
    MI_SCL_StretchBuffOsd_t stSclStretchBuffOsd;

    SCL_CHECK_PTR(pstSrcBuf && pstSrcCrop && pstDstBuf && pstDstOsdBuf);

    memcpy(&stSclStretchBuffOsd.stSrcBuf, pstSrcBuf, sizeof(stSclStretchBuffOsd.stSrcBuf));
    memcpy(&stSclStretchBuffOsd.stSrcCrop, pstSrcCrop, sizeof(stSclStretchBuffOsd.stSrcCrop));
    memcpy(&stSclStretchBuffOsd.stDstBuf, pstDstBuf, sizeof(stSclStretchBuffOsd.stDstBuf));
    memcpy(&stSclStretchBuffOsd.stDstOsdBuf, pstDstOsdBuf, sizeof(stSclStretchBuffOsd.stDstOsdBuf));
    stSclStretchBuffOsd.eFilterType = eFilterType;
    s32Ret = MI_SYSCALL(0, MI_SCL_STRETCH_BUF_OSD, &stSclStretchBuffOsd);

    return s32Ret;
}
