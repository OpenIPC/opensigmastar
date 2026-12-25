#define MI_MODULE_NAME "ldc"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ldc_datatype.h"
#include "ldc_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define MI_LDC_CREATE_DEVICE        _IOW('i', 0, MI_LDC_CreateDevice_t)
#define MI_LDC_DESTROY_DEVICE       _IOW('i', 1, MI_LDC_DEV)
#define MI_LDC_CREATE_CHANNEL       _IOW('i', 2, MI_LDC_CreateChannel_t)
#define MI_LDC_DESTROY_CHANNEL      _IOW('i', 3, MI_LDC_DestroyChannel_t)
#define MI_LDC_GET_OUTPUT_PORT_ATTR _IOWR('i', 4, MI_LDC_GetOutputPortAttr_t)
#define MI_LDC_SET_OUTPUT_PORT_ATTR _IOW('i', 5, MI_LDC_SetOutputPortAttr_t)
#define MI_LDC_START_CHANNEL        _IOW('i', 6, MI_LDC_StartChannel_t)
#define MI_LDC_STOP_CHANNEL         _IOW('i', 7, MI_LDC_StopChannel_t)
#define MI_LDC_SET_CHN_PARAM        _IOW('i', 8, MI_LDC_SetChnParam_t)
#define MI_LDC_DO_LUT_DIRECT_TASK   _IOW('i', 9, MI_LDC_DoLutDirectTask_t)
#define MI_LDC_ATTACH_TO_CHN       _IOW('i', 11, MI_LDC_AttachChn_t)
#define MI_LDC_DETACH_FROM_CHN     _IOW('i', 12, MI_LDC_DetachChn_t)

typedef struct MI_LDC_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
} MI_LDC_IoctlModuleInfo_t;

MI_MODULE_DEFINE()

static MI_LDC_IoctlModuleInfo_t g_stLdcModuleInfo;

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId, MI_LDC_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateDevice_t stCreateDev;

    stCreateDev.devId = devId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_CREATE_DEVICE, &stCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stLdcModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DESTROY_DEVICE, &devId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stLdcModuleInfo.u16DevUseCnt--;
    }

    if (g_stLdcModuleInfo.u16DevUseCnt == 0)
    {
        MI_S32 s32CloseRet = MI_SYSCALL_CLOSE();

        if (s32Ret == MI_SUCCESS)
            s32Ret = s32CloseRet;
    }

    return s32Ret;
}

MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateChannel_t stLdcChnAttr;

    stLdcChnAttr.devId = devId;
    stLdcChnAttr.chnId = chnId;
    memcpy(&stLdcChnAttr.stChnnAttr, pstChnAttr, sizeof(stLdcChnAttr.stChnnAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_CREATE_CHANNEL, &stLdcChnAttr);

    return s32Ret;
}

MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_DestroyChannel_t stDestroyChn;

    memset(&stDestroyChn, 0, sizeof(MI_LDC_DestroyChannel_t));
    DBG_INFO("%s Function In\n", __func__);
    stDestroyChn.devId = devId;
    stDestroyChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DESTROY_CHANNEL, &stDestroyChn);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("Dev %d Chn%d failed\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    DBG_INFO("%s Function Exit\n", __func__);
    return MI_SUCCESS;
}

MI_S32 MI_LDC_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret;
    MI_LDC_SetOutputPortAttr_t stLdcSetOutputAttr;

    stLdcSetOutputAttr.devId = devId;
    stLdcSetOutputAttr.chnId = chnId;
    memcpy(&stLdcSetOutputAttr.stSetOutputAttr, pstOutputAttr, sizeof(stLdcSetOutputAttr.stSetOutputAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_SET_OUTPUT_PORT_ATTR, &stLdcSetOutputAttr);

    return s32Ret;
}

MI_S32 MI_LDC_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret;
    MI_LDC_GetOutputPortAttr_t stLdcGetOutputAttr;

    memset(&stLdcGetOutputAttr, 0, sizeof(MI_LDC_GetOutputPortAttr_t));
    stLdcGetOutputAttr.devId = devId;
    stLdcGetOutputAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_GET_OUTPUT_PORT_ATTR, &stLdcGetOutputAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutputAttr, &stLdcGetOutputAttr.stGetOutputAttr, sizeof(stLdcGetOutputAttr.stGetOutputAttr));
    }

    return s32Ret;
}

MI_S32 MI_LDC_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_StartChannel_t stStarChn;

    stStarChn.devId = devId;
    stStarChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_START_CHANNEL, &stStarChn);

    return s32Ret;
}

MI_S32 MI_LDC_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret;
    MI_LDC_StopChannel_t stStopChn;

    stStopChn.devId = devId;
    stStopChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_STOP_CHANNEL, &stStopChn);

    return s32Ret;
}

MI_S32 MI_LDC_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_LDC_SetChnParam_t stSetChnParam;

    stSetChnParam.devId = devId;
    stSetChnParam.chnId = chnId;
    memcpy(&stSetChnParam.stChnParam, pstChnParam, sizeof(stSetChnParam.stChnParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_SET_CHN_PARAM, &stSetChnParam);

    return s32Ret;
}

MI_S32 MI_LDC_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask)
{
    MI_S32 s32Ret;
    MI_LDC_DoLutDirectTask_t stDoLutDirectTask;

    stDoLutDirectTask.devId = devId;
    stDoLutDirectTask.chnId = chnId;
    memcpy(&stDoLutDirectTask.stLutTask, pstLutTask, sizeof(stDoLutDirectTask.stLutTask));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DO_LUT_DIRECT_TASK, &stDoLutDirectTask);

    return s32Ret;
}

MI_S32 MI_LDC_AttachToChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_LDC_AttachChn_t stAttachChn;

    stAttachChn.devId = devId;
    stAttachChn.chnId = chnId;
    memcpy(&stAttachChn.stChnPort, pstChnPort, sizeof(stAttachChn.stChnPort));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_ATTACH_TO_CHN, &stAttachChn);

    return s32Ret;
}

MI_S32 MI_LDC_DetachFromChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_LDC_DetachChn_t stDetachChn;

    stDetachChn.devId = devId;
    stDetachChn.chnId = chnId;
    memcpy(&stDetachChn.stChnPort, pstChnPort, sizeof(stDetachChn.stChnPort));
    s32Ret = MI_SYSCALL(MI_SOC_ID(devId), MI_LDC_DETACH_FROM_CHN, &stDetachChn);

    return s32Ret;
}
