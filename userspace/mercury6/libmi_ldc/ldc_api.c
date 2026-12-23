#define MI_MODULE_NAME "ldc"

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_print.h"
#include "ldc_ioctl.h"

MI_MODULE_DEFINE(ldc)

static MI_LDC_IoctlModuleInfo_t g_stLdcModuleInfo;

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId, MI_LDC_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateDevice_t stCreateDev;

    stCreateDev.devId = devId;
    s32Ret = MI_SYSCALL(MI_LDC_CREATE_DEVICE, &stCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stLdcModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_LDC_DESTROY_DEVICE, &devId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stLdcModuleInfo.u16DevUseCnt--;
    }

    if (g_stLdcModuleInfo.u16DevUseCnt == 0)
    {
        s32Ret = MI_SYSCALL_CLOSE();
    }

    return s32Ret;
}

MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateChannel_t stLdcChnAttr;

    stLdcChnAttr.devId = devId;
    stLdcChnAttr.chnId = chnId;
    memcpy(&stLdcChnAttr.stChnnAttr, pstChnAttr, sizeof(MI_LDC_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_LDC_CREATE_CHANNEL, &stLdcChnAttr);

    return s32Ret;
}

MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_DestroyChannel_t stDestroyChn;

    memset(&stDestroyChn, 0, sizeof(MI_LDC_DestroyChannel_t));
    DBG_INFO(251, "%s Function In\n", __func__);
    stDestroyChn.devId = devId;
    stDestroyChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_DESTROY_CHANNEL, &stDestroyChn);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(259, "Dev %d Chn%d failed\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    DBG_INFO(263, "%s Function Exit\n", __func__);
    return MI_SUCCESS;
}

MI_S32 MI_LDC_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret;
    MI_LDC_SetOutputPortAttr_t stLdcSetOutputAttr;

    stLdcSetOutputAttr.devId = devId;
    stLdcSetOutputAttr.chnId = chnId;
    stLdcSetOutputAttr.stSetOutputAttr = *pstOutputAttr;
    s32Ret = MI_SYSCALL(MI_LDC_SET_OUTPUT_PORT_ATTR, &stLdcSetOutputAttr);

    return s32Ret;
}

MI_S32 MI_LDC_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret;
    MI_LDC_GetOutputPortAttr_t stLdcGetOutputAttr;

    memset(&stLdcGetOutputAttr, 0, sizeof(MI_LDC_GetOutputPortAttr_t));
    stLdcGetOutputAttr.devId = devId;
    stLdcGetOutputAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_GET_OUTPUT_PORT_ATTR, &stLdcGetOutputAttr);
    if (s32Ret == MI_SUCCESS)
    {
        *pstOutputAttr = stLdcGetOutputAttr.stGetOutputAttr;
    }

    return s32Ret;
}

MI_S32 MI_LDC_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_StartChannel_t stStarChn;

    stStarChn.devId = devId;
    stStarChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_START_CHANNEL, &stStarChn);

    return s32Ret;
}

MI_S32 MI_LDC_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_StopChannel_t stStopChn;

    stStopChn.devId = devId;
    stStopChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_STOP_CHANNEL, &stStopChn);

    return s32Ret;
}

MI_S32 MI_LDC_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_LDC_SetChnParam_t stSetChnParam;

    stSetChnParam.devId = devId;
    stSetChnParam.chnId = chnId;
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_LDC_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_LDC_SET_CHN_PARAM, &stSetChnParam);

    return s32Ret;
}

MI_S32 MI_LDC_GetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_LDC_GetChnAttr_t stGetChnAttr;

    memset(&stGetChnAttr, 0, sizeof(MI_LDC_GetChnAttr_t));
    stGetChnAttr.devId = devId;
    stGetChnAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_GET_CHN_ATTR, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnParam->bUseProjection3x3Matrix = stGetChnAttr.stChnAttr.bUseProjection3x3Matrix;
        memcpy(pstChnParam->as32Projection3x3Matrix, stGetChnAttr.stChnAttr.as32Projection3x3Matrix,
               sizeof(pstChnParam->as32Projection3x3Matrix));
        pstChnParam->u16FocalLength = stGetChnAttr.stChnAttr.u16FocalLength;
    }

    return s32Ret;
}

MI_S32 MI_LDC_CreateChannelV2(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttrV2_t *pstChnAttr)
{
    MI_LDC_CreateChannelV2_t stLdcChnAttr;

    stLdcChnAttr.devId = devId;
    stLdcChnAttr.chnId = chnId;
    memcpy(&stLdcChnAttr.stChnnAttr, pstChnAttr, sizeof(MI_LDC_ChnAttrV2_t));

    return MI_SYSCALL(MI_LDC_CREATE_CHANNEL_V2, &stLdcChnAttr);
}

MI_S32 MI_LDC_SetChnParamV2(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParamV2_t *pstChnParam)
{
    MI_LDC_SetChnParamV2_t stSetChnParam;

    stSetChnParam.devId = devId;
    stSetChnParam.chnId = chnId;
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(MI_LDC_ChnParamV2_t));

    return MI_SYSCALL(MI_LDC_SET_CHN_PARAM_V2, &stSetChnParam);
}

MI_S32 MI_LDC_GetChnParamV2(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParamV2_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_LDC_GetChnAttrV2_t stGetChnAttr;

    memset(&stGetChnAttr, 0, sizeof(MI_LDC_GetChnAttrV2_t));
    stGetChnAttr.devId = devId;
    stGetChnAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_GET_CHN_ATTR_V2, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnParam->bBypass = stGetChnAttr.stChnAttr.bBypass;
        pstChnParam->bUseProjection3x3Matrix = stGetChnAttr.stChnAttr.bUseProjection3x3Matrix;
        memcpy(pstChnParam->as32Projection3x3Matrix, stGetChnAttr.stChnAttr.as32Projection3x3Matrix,
               sizeof(pstChnParam->as32Projection3x3Matrix));
        pstChnParam->u32FocalLengthX = stGetChnAttr.stChnAttr.u32FocalLengthX;
        pstChnParam->u32FocalLengthY = stGetChnAttr.stChnAttr.u32FocalLengthY;
    }

    return s32Ret;
}

MI_S32 MI_LDC_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask)
{
    MI_S32 s32Ret;
    MI_LDC_DoLutDirectTask_t stDoLutDirectTask;

    stDoLutDirectTask.devId = devId;
    stDoLutDirectTask.chnId = chnId;
    memcpy(&stDoLutDirectTask.stLutTask, pstLutTask, sizeof(MI_LDC_LutTaskAttr_t));
    s32Ret = MI_SYSCALL(MI_LDC_DO_LUT_DIRECT_TASK, &stDoLutDirectTask);

    return s32Ret;
}
