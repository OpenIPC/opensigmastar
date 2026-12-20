#include <linux/module.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "vif_ioctl.h"

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

#define MI_SYSCALL(request, arg)                                       \
    ({                                                                 \
        MI_S32 _rval;                                                  \
        MI_DEVICE_Context_t _env;                                      \
        MI_DEVICE_WrapperFunction_t _func;                             \
        memset(&_env, 0, sizeof(_env));                                \
        _func = MI_DEVICE_WrapperFunction(request);                    \
        _rval = _func(&_env, arg);                                     \
        if (_env.pstMutex)                                             \
            CamOsMutexUnlock(_env.pstMutex);                           \
        _rval;                                                         \
    })

static MI_VIF_Ioctl_ModuleAttr_t g_stVifModuleinfo;

inline MI_S32 MI_VIF_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t stGroupDevAttr;

    stGroupDevAttr.GroupId = GroupId;
    memcpy(&stGroupDevAttr.stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_CREATE_DEV_GROUP, &stGroupDevAttr);
    if (s32Ret == MI_SUCCESS)
        g_stVifModuleinfo.u16GroupUseCnt++;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_CreateDevGroup);

MI_S32 MI_VIF_CreateDevGroupExt(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GroupExtAttr_t *pstGroupOptionExtAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevExtAttr_t stGroupDevExtAttr;

    stGroupDevExtAttr.GroupId = GroupId;
    memcpy(&stGroupDevExtAttr.stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    memcpy(&stGroupDevExtAttr.stGroupExtAttr, pstGroupOptionExtAttr, sizeof(MI_VIF_GroupExtAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_CREATE_DEV_GROUP_EXT, &stGroupDevExtAttr);
    if (s32Ret == MI_SUCCESS)
        g_stVifModuleinfo.u16GroupUseCnt++;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_CreateDevGroupExt);

inline MI_S32 MI_VIF_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret;
    MI_VIF_DestroyGroup_t stDestroyGroup;

    stDestroyGroup.GroupId = GroupId;
    s32Ret = MI_SYSCALL(MI_VIF_DESTROY_DEV_GROUP, &stDestroyGroup);
    if (s32Ret == MI_SUCCESS)
        g_stVifModuleinfo.u16GroupUseCnt--;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_DestroyDevGroup);

MI_S32 MI_VIF_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t stGetDevGroupAttr;

    memset(&stGetDevGroupAttr.stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    stGetDevGroupAttr.GroupId = GroupId;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_GROUP_ATTR, &stGetDevGroupAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstGroupAttr, &stGetDevGroupAttr.stGroupAttr, sizeof(MI_VIF_GroupAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetDevGroupAttr);

MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_SetDevAttr_t stSetDevAttr;

    stSetDevAttr.u32VifDev = u32VifDev;
    memcpy(&stSetDevAttr.stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_SET_DEV_ATTR, &stSetDevAttr);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetDevAttr);

MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t stGetDevAttr;

    memset(&stGetDevAttr.stDevAttr, 0, sizeof(MI_VIF_DevAttr_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_ATTR, &stGetDevAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstDevAttr, &stGetDevAttr.stDevAttr, sizeof(MI_VIF_DevAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetDevAttr);

MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_EnableDev_t stEnableDev;

    stEnableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_ENABLE_DEV, &stEnableDev);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_EnableDev);

MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t stDisableDev;

    stDisableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_DISABLE_DEV, &stDisableDev);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_DisableDev);

MI_S32 MI_VIF_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t stDev2SnrPad;

    memcpy(&stDev2SnrPad.pstVifDevStatus, pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    stDev2SnrPad.u32Vifdev = u32Vifdev;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_STATUS, &stDev2SnrPad);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstVifDevStatus, &stDev2SnrPad.pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetDevStatus);

MI_S32 MI_VIF_ConfigDevAnadecAttr(MI_VIF_DEV DevId, MI_VIF_Anadec_SrcAttr_t *pstDevAnadecAttr)
{
    return MI_SUCCESS;
}
EXPORT_SYMBOL(MI_VIF_ConfigDevAnadecAttr);

MI_S32 MI_VIF_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t stSetOutputPortAttr;

    stSetOutputPortAttr.u32VifDev = DevId;
    stSetOutputPortAttr.u32PortId = PortId;
    memcpy(&stSetOutputPortAttr.stAttr, pstAttr, sizeof(MI_VIF_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_SET_OUTPUT_PORT_ATTR, &stSetOutputPortAttr);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetOutputPortAttr);

MI_S32 MI_VIF_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t stGetOutputPortAttr;

    memset(&stGetOutputPortAttr.stAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    stGetOutputPortAttr.u32VifDev = DevId;
    stGetOutputPortAttr.u32PortId = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_GET_OUTPUT_PORT_ATTR, &stGetOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstAttr, &stGetOutputPortAttr.stAttr, sizeof(MI_VIF_OutputPortAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetOutputPortAttr);

MI_S32 MI_VIF_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t stEnableChnPort;

    stEnableChnPort.u32VifDev = DevId;
    stEnableChnPort.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_ENABLE_OUTPUT_PORT, &stEnableChnPort);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_EnableOutputPort);

MI_S32 MI_VIF_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t stDisableChnPort;

    stDisableChnPort.u32VifDev = DevId;
    stDisableChnPort.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_DISABLE_OUTPUT_PORT, &stDisableChnPort);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_DisableOutputPort);

MI_S32 MI_VIF_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t stQuery;

    memset(&stQuery.stStat, 0, sizeof(MI_VIF_DevPortStat_t));
    stQuery.u32VifDev = DevId;
    stQuery.u32ChnPort = PortId;
    s32Ret = MI_SYSCALL(MI_VIF_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstStat, &stQuery.stStat, sizeof(MI_VIF_DevPortStat_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_Query);

MI_S32 MI_VIF_CallBackTask_Register(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t stCallBackParam;

    stCallBackParam.u32Vifdev = DevId;
    stCallBackParam.stCallBackParam = pCallBackParam;
    s32Ret = MI_SYSCALL(MI_VIF_CALLBACK_REGISTER, &stCallBackParam);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_CallBackTask_Register);

MI_S32 MI_VIF_CallBackTask_UnRegister(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t stCallBackParam;

    stCallBackParam.u32Vifdev = DevId;
    stCallBackParam.stCallBackParam = pCallBackParam;
    s32Ret = MI_SYSCALL(MI_VIF_CALLBACK_UNREGISTER, &stCallBackParam);

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_CallBackTask_UnRegister);
