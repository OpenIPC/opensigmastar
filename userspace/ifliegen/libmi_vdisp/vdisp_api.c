#define MI_MODULE_NAME "vdisp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdisp_datatype.h"
#include "vdisp_ioctl.h"
#include "mi_syscall.h"

#define MI_ERR_VDISP_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_VDISP, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

#define MI_VDISP_INIT                 _IO('i', 0)
#define MI_VDISP_EXIT                 _IO('i', 1)
#define MI_VDISP_OPEN_DEVICE          _IOW('i', 2, MI_VDISP_DEV)
#define MI_VDISP_CLOSE_DEVICE         _IOW('i', 3, MI_VDISP_DEV)
#define MI_VDISP_SET_OUTPUT_PORT_ATTR _IOW('i', 4, MI_VDISP_SetOutputPortAttr_t)
#define MI_VDISP_GET_OUTPUT_PORT_ATTR _IOWR('i', 5, MI_VDISP_GetOutputPortAttr_t)
#define MI_VDISP_SET_INPUT_CHN_ATTR   _IOW('i', 6, MI_VDISP_SetInputChnAttr_t)
#define MI_VDISP_GET_INPUT_CHN_ATTR   _IOWR('i', 7, MI_VDISP_GetInputChnAttr_t)
#define MI_VDISP_ENABLE_INPUT_CHN     _IOW('i', 8, MI_VDISP_EnableInputChn_t)
#define MI_VDISP_DISABLE_INPUT_CHN    _IOW('i', 9, MI_VDISP_DisableInputChn_t)
#define MI_VDISP_START_DEV            _IOW('i', 10, MI_VDISP_DEV)
#define MI_VDISP_STOP_DEV             _IOW('i', 11, MI_VDISP_DEV)
#define MI_VDISP_RESUME_INPUT_CHN     _IOW('i', 12, MI_VDISP_EnableInputChn_t)
#define MI_VDISP_PAUSE_INPUT_CHN      _IOW('i', 13, MI_VDISP_DisableInputChn_t)
#define MI_VDISP_MOVE_TO_TOP          _IOW('i', 14, MI_VDISP_TopWindow_t)

MI_MODULE_DEFINE()

MI_S32 MI_VDISP_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_VDISP_INIT);

    return s32Ret;
}

MI_S32 MI_VDISP_Exit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_VOID(MI_VDISP_EXIT);

    return s32Ret;
}

MI_S32 MI_VDISP_OpenDevice(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_OPEN_DEVICE, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_CloseDevice(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_CLOSE_DEVICE, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDISP_SetOutputPortAttr_t stSetOutputPortAttr;

    if (pstOutputPortAttr == NULL)
    {
        return MI_ERR_VDISP_NULL_PTR;
    }

    stSetOutputPortAttr.DevId = DevId;
    stSetOutputPortAttr.PortId = PortId;
    stSetOutputPortAttr.stOutputPortAttr = *pstOutputPortAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_SET_OUTPUT_PORT_ATTR, &stSetOutputPortAttr);

    return s32Ret;
}

MI_S32 MI_VDISP_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDISP_GetOutputPortAttr_t stGetOutputPortAttr;

    if (pstOutputPortAttr == NULL)
    {
        return MI_ERR_VDISP_NULL_PTR;
    }

    memset(&stGetOutputPortAttr, 0, sizeof(MI_VDISP_GetOutputPortAttr_t));

    stGetOutputPortAttr.DevId = DevId;
    stGetOutputPortAttr.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutputPortAttr, &stGetOutputPortAttr.stOutputPortAttr, sizeof(stGetOutputPortAttr.stOutputPortAttr));
    }

    return s32Ret;
}

MI_S32 MI_VDISP_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDISP_SetInputChnAttr_t stSetInputChnAttr;

    if (pstInputChnAttr == NULL)
    {
        return MI_ERR_VDISP_NULL_PTR;
    }

    stSetInputChnAttr.DevId = DevId;
    stSetInputChnAttr.ChnId = ChnId;
    stSetInputChnAttr.stInputChnAttr = *pstInputChnAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_SET_INPUT_CHN_ATTR, &stSetInputChnAttr);

    return s32Ret;
}

MI_S32 MI_VDISP_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDISP_GetInputChnAttr_t stGetInputChnAttr;

    if (pstInputChnAttr == NULL)
    {
        return MI_ERR_VDISP_NULL_PTR;
    }

    memset(&stGetInputChnAttr, 0, sizeof(MI_VDISP_GetInputChnAttr_t));

    stGetInputChnAttr.DevId = DevId;
    stGetInputChnAttr.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_GET_INPUT_CHN_ATTR, &stGetInputChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstInputChnAttr, &stGetInputChnAttr.stInputChnAttr, sizeof(stGetInputChnAttr.stInputChnAttr));
    }

    return s32Ret;
}

MI_S32 MI_VDISP_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDISP_EnableInputChn_t pstEnableInputChn;

    pstEnableInputChn.DevId = DevId;
    pstEnableInputChn.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_ENABLE_INPUT_CHN, &pstEnableInputChn);

    return s32Ret;
}

MI_S32 MI_VDISP_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDISP_DisableInputChn_t pstDisableInputChn;

    pstDisableInputChn.DevId = DevId;
    pstDisableInputChn.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_DISABLE_INPUT_CHN, &pstDisableInputChn);

    return s32Ret;
}

MI_S32 MI_VDISP_StartDev(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_START_DEV, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_StopDev(MI_VDISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_STOP_DEV, &DevId);

    return s32Ret;
}

MI_S32 MI_VDISP_ResumeInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_EnableInputChn_t stEnableInputChn;

    stEnableInputChn.DevId = DevId;
    stEnableInputChn.ChnId = ChnId;

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_RESUME_INPUT_CHN, &stEnableInputChn);
}

MI_S32 MI_VDISP_PauseInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_DisableInputChn_t stDisableInputChn;

    stDisableInputChn.DevId = DevId;
    stDisableInputChn.ChnId = ChnId;

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_PAUSE_INPUT_CHN, &stDisableInputChn);
}

MI_S32 MI_VDISP_MoveToTop(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_TopWindow_t stTopWindow;

    stTopWindow.devId = DevId;
    stTopWindow.chnId = ChnId;

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_VDISP_MOVE_TO_TOP, &stTopWindow);
}

MI_S32 MI_VDISP_InitDev(MI_VDISP_InitParam_t *pstInitParam)
{
    return MI_SUCCESS;
}

MI_S32 MI_VDISP_DeInitDev(void)
{
    return MI_SUCCESS;
}
