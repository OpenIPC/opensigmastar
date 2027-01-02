#define MI_MODULE_NAME "vdisp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp.h"
#include "mi_syscall.h"
#include "vdisp_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_VDISP_Init(void)
{
    MI_S32 s32Ret = MI_SYSCALL_VOID(MI_VDISP_INIT);

    return s32Ret;
}

MI_S32 MI_VDISP_Exit(void)
{
    MI_S32 s32Ret = MI_SYSCALL_VOID(MI_VDISP_EXIT);

    return s32Ret;
}

MI_S32 MI_VDISP_OpenDevice(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SYSCALL(MI_VDISP_OPEN_DEVICE, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_CloseDevice(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SYSCALL(MI_VDISP_CLOSE_DEVICE, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret;
    MI_VDISP_SetOutputPortAttr_t stSetOutputPortAttr;

    memset(&stSetOutputPortAttr, 0, sizeof(MI_VDISP_SetOutputPortAttr_t));
    stSetOutputPortAttr.DevId = DevId;
    stSetOutputPortAttr.PortId = PortId;
    stSetOutputPortAttr.stOutputPortAttr = *pstOutputPortAttr;
    s32Ret = MI_SYSCALL(MI_VDISP_SET_OUTPUT_PORT_ATTR, &stSetOutputPortAttr);
    return s32Ret;
}

MI_S32 MI_VDISP_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret;
    MI_VDISP_GetOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr, 0, sizeof(MI_VDISP_GetOutputPortAttr_t));
    stGetOutputPortAttr.DevId = DevId;
    stGetOutputPortAttr.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_VDISP_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr, sizeof(MI_VDISP_OutputPortAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VDISP_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    MI_S32 s32Ret;
    MI_VDISP_SetInputChnAttr_t stSetInputChnAttr;

    memset(&stSetInputChnAttr, 0, sizeof(MI_VDISP_SetInputChnAttr_t));
    stSetInputChnAttr.DevId = DevId;
    stSetInputChnAttr.ChnId = ChnId;
    stSetInputChnAttr.stInputChnAttr = *pstInputChnAttr;
    s32Ret = MI_SYSCALL(MI_VDISP_SET_INPUT_CHANNEL_ATTR, &stSetInputChnAttr);
    return s32Ret;
}

MI_S32 MI_VDISP_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    MI_S32 s32Ret;
    MI_VDISP_GetInputChnAttr_t stGetInputChnAttr;

    memset(&stGetInputChnAttr, 0, sizeof(MI_VDISP_GetInputChnAttr_t));
    stGetInputChnAttr.DevId = DevId;
    stGetInputChnAttr.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_VDISP_GET_INPUT_CHANNEL_ATTR, &stGetInputChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstInputChnAttr, &stGetInputChnAttr.stInputChnAttr, sizeof(MI_VDISP_InputChnAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VDISP_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_S32 s32Ret;
    MI_VDISP_EnableInputChn_t pstEnableInputChn;

    memset(&pstEnableInputChn, 0, sizeof(MI_VDISP_EnableInputChn_t));
    pstEnableInputChn.DevId = DevId;
    pstEnableInputChn.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_VDISP_ENABLE_INPUT_CHANNEL, &pstEnableInputChn);
    return s32Ret;
}

MI_S32 MI_VDISP_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_S32 s32Ret;
    MI_VDISP_DisableInputChn_t pstDisableInputChn;

    memset(&pstDisableInputChn, 0, sizeof(MI_VDISP_DisableInputChn_t));
    pstDisableInputChn.DevId = DevId;
    pstDisableInputChn.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_VDISP_DISABLE_INPUT_CHANNEL, &pstDisableInputChn);
    return s32Ret;
}

MI_S32 MI_VDISP_StartDev(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SYSCALL(MI_VDISP_START_DEV, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_StopDev(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SYSCALL(MI_VDISP_STOP_DEV, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_InitDev(MI_VDISP_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    s32Ret = MI_SYSCALL_VOID(MI_VDISP_INIT);
    return s32Ret;
}

MI_S32 MI_VDISP_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_VDISP_EXIT);
    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
