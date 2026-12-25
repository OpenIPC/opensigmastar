#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "../../include/internal/kernel/mi_print.h"
#include "../../include/common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../impl/common/hal_common/mhal_common.h"
#include "../../../impl/sys/hal_common/mhal_cmdq.h"
#include "../../include/sys/mi_sys_internal_rel.h"
#include "../../include/sys/mi_sys_internal.h"
#include "../../../impl/vif/hal/chip/ifado/hal_vif_datatype.h"
#include "../../../impl/vif/drv/pub/drv_vif_datatype.h"
#include "../../../impl/vif/mi/mi_vif_impl_datatype.h"
#include "vif_ioctl.h"
#include "../../../impl/vif/mi/mi_vif_impl.h"
#include "../../include/internal/kernel/mi_module_ioctl.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_vif

#define MI_VIF_RES_KEY_INIT  0
#define MI_VIF_RES_KEY_GROUP 6
#define MI_VIF_DEV_PER_GROUP 4
#define MI_VIF_CUST_DATA_MAX 4096

#define MI_VIF_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define DBG_API_ENTRY(line, fmt, args...) \
    MI_SYS_Proc_Print(3, 8, "", "\x1b[1;36m", fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_Proc_FuncName(), line, ##args)

int drv_vif_module_insmod(void);
int drv_vif_module_rmmod(void);
int MI_VIF_IMPL_ResumeEarly(void);
int MI_VIF_IMPL_SuspendLate(void);

static CamOsRwsem_t mi_vifApiCallRwsem;

MI_S32 MI_VIF_IOCTL_CreateDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_GroupDevAttr_t *pstParam   = ptr;
    MI_VIF_GROUP GroupId              = pstParam->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr  = &pstParam->stGroupAttr;
    MI_S32 s32Ret;
    MI_COMMON_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_CreateDevGroup(GroupId, pstGroupAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, GroupId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_DestroyDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_DestroyGroup_t *pstParam = ptr;
    MI_VIF_GROUP GroupId            = pstParam->GroupId;
    MI_S32 s32Ret;
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, GroupId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VIF_IMPL_DestroyDevGroup(GroupId, TRUE);
        if (s32Ret != MI_SUCCESS)
            MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_GroupDevAttr_t *pstParam  = ptr;
    MI_VIF_GROUP GroupId             = pstParam->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr = &pstParam->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_GetDevGroupAttr(GroupId, pstGroupAttr);
}

MI_S32 MI_VIF_IOCTL_SetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_GroupDevAttr_t *pstParam  = ptr;
    MI_VIF_GROUP GroupId             = pstParam->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr = &pstParam->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_SetDevGroupAttr(GroupId, pstGroupAttr);
}

static MI_S32 MI_VIF_IOCTL_SetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_SetDevAttr_t *pstParam = ptr;
    MI_VIF_DEV DevId              = pstParam->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr  = &pstParam->stDevAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_SetDevAttr(DevId, pstDevAttr);
}

static MI_S32 MI_VIF_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_GetDevAttr_t *pstParam = ptr;
    MI_VIF_DEV DevId              = pstParam->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr  = &pstParam->stDevAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_GetDevAttr(DevId, pstDevAttr);
}

static MI_S32 MI_VIF_IOCTL_EnableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_EnableDev_t *pstParam = ptr;
    MI_VIF_DEV DevId             = pstParam->u32VifDev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_EnableDev(DevId);
}

static MI_S32 MI_VIF_IOCTL_DisableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_DisableDev_t *pstParam = ptr;
    MI_VIF_DEV DevId              = pstParam->u32VifDev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_DisableDev(DevId);
}

static MI_S32 MI_VIF_IOCTL_GetDevStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_GetDevStatus_t *pstParam = ptr;
    MI_VIF_DEV DevId                = pstParam->u32Vifdev;
    MI_VIF_DevStatus_t *pstStatus   = &pstParam->pstVifDevStatus;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_GetDevStatus(DevId, pstStatus);
}

static MI_S32 MI_VIF_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_IoctlOutputPortAttr_t *pstParam = ptr;
    MI_VIF_DEV DevId                       = pstParam->u32VifDev;
    MI_VIF_PORT PortId                     = pstParam->u32PortId;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_SetOutputPortAttr(DevId, PortId, &pstParam->stAttr);
}

static MI_S32 MI_VIF_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_IoctlOutputPortAttr_t *pstParam = ptr;
    MI_VIF_DEV DevId                       = pstParam->u32VifDev;
    MI_VIF_PORT PortId                     = pstParam->u32PortId;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_GetOutputPortAttr(DevId, PortId, &pstParam->stAttr);
}

static MI_S32 MI_VIF_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_DevPort_t *pstParam = ptr;
    MI_VIF_DEV DevId           = pstParam->u32VifDev;
    MI_VIF_PORT PortId         = pstParam->u32ChnPort;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_VIF, MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, DevId / MI_VIF_DEV_PER_GROUP),
                                          env->pstClient->pid);
    if (s32Ret != MI_SUCCESS && s32Ret != 0xFF04)
    {
        DBG_ERR(217, "dev %d port %d not support handle other process port resource\n", DevId, PortId);
        return s32Ret;
    }
    return MI_VIF_IMPL_EnableOutputPort(DevId, PortId);
}

static MI_S32 MI_VIF_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_DevPort_t *pstParam = ptr;
    MI_VIF_DEV DevId           = pstParam->u32VifDev;
    MI_VIF_PORT PortId         = pstParam->u32ChnPort;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_VIF, MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, DevId / MI_VIF_DEV_PER_GROUP),
                                          env->pstClient->pid);
    if (s32Ret != MI_SUCCESS && s32Ret != 0xFF04)
    {
        DBG_ERR(242, "dev %d port %d not support handle other process port resource\n", DevId, PortId);
        return s32Ret;
    }
    return MI_VIF_IMPL_DisableOutputPort(DevId, PortId);
}

static MI_S32 MI_VIF_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_Query_t *pstParam = ptr;
    MI_VIF_DEV DevId         = pstParam->u32VifDev;
    MI_VIF_PORT PortId       = pstParam->u32ChnPort;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    return MI_VIF_IMPL_Query(DevId, PortId, &pstParam->stStat);
}

static MI_S32 MI_VIF_IOCTL_CustFunction(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_CustFunc_t *pstParam = ptr;
    MI_VIF_DEV DevId            = pstParam->u32VifDev;
    MI_VIF_CustCmd_e eCmdId     = pstParam->eCmdId;
    MI_U32 u32DataSize          = pstParam->u32DataSize;
    void *pCustData             = pstParam->pCustData;
    void *pDriverData;
    MI_S32 s32Ret;

    if (eCmdId != 1)
        AUTO_LOCK(env, mi_vifApiCallRwsem);

    if (eCmdId == E_MI_VIF_CUSTCMD_FRAMEEND_NOTIFY && env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VIF_NOT_SUPPORT;

    if (!pCustData || !u32DataSize || u32DataSize > MI_VIF_CUST_DATA_MAX)
    {
        DBG_ERR(283, "Dev %u pDriverData malloc fail ", DevId);
        return MI_ERR_VIF_INVALID_PARA;
    }
    pDriverData = CamOsMemAlloc(u32DataSize);
    if (!pDriverData)
    {
        DBG_ERR(292, "Dev %u pDriverData malloc fail ", DevId);
        return MI_ERR_VIF_NOMEM;
    }
    CamOsMemset(pDriverData, 0, u32DataSize);
    if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        CamOsMemcpy(pDriverData, pCustData, u32DataSize);
    }
    else if (CamOsCopyFromUpperLayer(pDriverData, pCustData, u32DataSize))
    {
        DBG_ERR(306, "dev %u copy_from_user fail\n", DevId);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    s32Ret = MI_VIF_IMPL_CustFunction(DevId, eCmdId, u32DataSize, pDriverData);
EXIT:
    CamOsMemRelease(pDriverData);
    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_InternalCallBackParamCfg_t *pstParam = ptr;
    MI_VIF_DEV DevId                            = pstParam->u32Vifdev;
    MI_VIF_IMPL_InternalCallBackParam_t stInternalParam;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VIF_NOT_SUPPORT;
    CamOsMemset(&stInternalParam, 0, sizeof(stInternalParam));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    DBG_API_ENTRY(355, "MI_VIF_IOCTL_CallBackTask_Register u32VifDev=%d\n", DevId);
    CamOsMemcpy(&stInternalParam, pstParam->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    return MI_VIF_IMPL_CallBackTaskRegister(DevId, &stInternalParam);
}

MI_S32 MI_VIF_IOCTL_CallBackTaskUnRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VIF_InternalCallBackParamCfg_t *pstParam = ptr;
    MI_VIF_DEV DevId                            = pstParam->u32Vifdev;
    MI_VIF_IMPL_InternalCallBackParam_t stInternalParam;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_VIF_NOT_SUPPORT;
    CamOsMemset(&stInternalParam, 0, sizeof(stInternalParam));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    CamOsMemcpy(&stInternalParam, pstParam->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    return MI_VIF_IMPL_CallBackTaskUnRegister(DevId, &stInternalParam);
}

static MI_S32 MI_VIF_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VIF)
        return -1;

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VIF_RES_KEY_GROUP)
            MI_VIF_IMPL_DestroyDevGroup((MI_U32)(pstResInfo->u64Key >> 32), TRUE);
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VIF_RES_KEY_INIT)
            MI_VIF_IMPL_DeInit();
    }
    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_VIF_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VIF_IMPL_Init();

    stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_VIF_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_VIF, client->pid, MI_VIF_IOCTL_FreeResource);
}

static void MI_VIF_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
    drv_vif_module_insmod();
    MI_VIF_IMPL_Insmod();
}

static void MI_VIF_IOCTL_Rmmod(const char *name)
{
    drv_vif_module_rmmod();
    MI_VIF_IMPL_Rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_VIF_IOCTL_CreateDevGroup, sizeof(MI_VIF_GroupDevAttr_t)},
    {MI_VIF_IOCTL_DestroyDevGroup, sizeof(MI_VIF_DestroyGroup_t)},
    {MI_VIF_IOCTL_GetDevGroupAttr, sizeof(MI_VIF_GroupDevAttr_t)},
    {MI_VIF_IOCTL_SetDevGroupAttr, sizeof(MI_VIF_GroupDevAttr_t)},
    {MI_VIF_IOCTL_SetDevAttr, sizeof(MI_VIF_SetDevAttr_t)},
    {MI_VIF_IOCTL_GetDevAttr, sizeof(MI_VIF_GetDevAttr_t)},
    {MI_VIF_IOCTL_EnableDev, sizeof(MI_VIF_EnableDev_t)},
    {MI_VIF_IOCTL_DisableDev, sizeof(MI_VIF_DisableDev_t)},
    {MI_VIF_IOCTL_GetDevStatus, sizeof(MI_VIF_GetDevStatus_t)},
    {MI_VIF_IOCTL_SetOutputPortAttr, sizeof(MI_VIF_IoctlOutputPortAttr_t)},
    {MI_VIF_IOCTL_GetOutputPortAttr, sizeof(MI_VIF_IoctlOutputPortAttr_t)},
    {MI_VIF_IOCTL_EnableOutputPort, sizeof(MI_VIF_DevPort_t)},
    {MI_VIF_IOCTL_DisableOutputPort, sizeof(MI_VIF_DevPort_t)},
    {MI_VIF_IOCTL_Query, sizeof(MI_VIF_Query_t)},
    {MI_VIF_IOCTL_CustFunction, sizeof(MI_VIF_CustFunc_t)},
    {MI_VIF_IOCTL_CallBackTaskRegister, sizeof(MI_VIF_InternalCallBackParamCfg_t)},
    {MI_VIF_IOCTL_CallBackTaskUnRegister, sizeof(MI_VIF_InternalCallBackParamCfg_t)},
};

MI_MODULE_IOCTL_DEFINE(vif, E_MI_MODULE_ID_VIF, mi_vifApiCallRwsem, g_ioctlTable, MI_VIF_IOCTL_ProcessInit, MI_VIF_IOCTL_ProcessExit,
                       MI_VIF_IOCTL_Insmod, MI_VIF_IOCTL_Rmmod, NULL, NULL, MI_VIF_IMPL_ResumeEarly, MI_VIF_IMPL_SuspendLate);
