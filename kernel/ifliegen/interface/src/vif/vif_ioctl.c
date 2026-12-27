#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_process.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "drv_vif_datatype.h"
#include "drv_vif_utils.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "vif_ioctl.h"
#include "vif_macros.h"

#define MI_VIF_RES_KEY_INIT  0
#define MI_VIF_RES_KEY_GROUP 6

#define MI_VIF_RES_KEY(type, val)   (((MI_U64)(val) << 32) | (type))
#define MI_VIF_RES_KEY_TYPE(key)    ((MI_U32)(key))
#define MI_VIF_RES_KEY_VALUE(key)   ((MI_U32)((key) >> 32))

#define MI_VIF_CHECK_READY()              \
    do                                    \
    {                                     \
        if (!gp_stVifModRes)              \
        {                                 \
            return MI_ERR_VIF_SYS_NOTREADY; \
        }                                 \
    } while (0)

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

static CamOsRwsem_t mi_vifApiCallRwsem;

MI_S32 MI_VIF_IOCTL_CreateDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret          = MI_SUCCESS;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP           u32VifGroup     = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t    *pstGroupAttr    = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_CreateDevGroup(u32VifGroup, pstGroupAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
        MI_S32                           s32Owner;

        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, u32VifGroup);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        s32Owner                = MI_COMMON_PROCESS_FindResourcePidByKey(E_MI_MODULE_ID_VIF, stResInfo.u64Key);
        if (!s32Owner || s32Owner == stResInfo.s32Pid)
        {
            s32Ret = MI_COMMON_PROCESS_AddResource(&stResInfo);
            if (s32Ret)
            {
                MI_VIF_IMPL_DestroyDevGroup(u32VifGroup, TRUE);
                s32Ret = MI_ERR_VIF_NOMEM;
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_DestroyDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                           s32Ret          = MI_SUCCESS;
    MI_VIF_DestroyGroup_t           *pstGroupDevAttr = (MI_VIF_DestroyGroup_t *)ptr;
    MI_VIF_GROUP                     u32VifGroup     = pstGroupDevAttr->GroupId;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, u32VifGroup);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VIF_IMPL_DestroyDevGroup(u32VifGroup, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    else if (MI_COMMON_PROCESS_FindResourcePidByKey(E_MI_MODULE_ID_VIF, stResInfo.u64Key))
    {
        s32Ret = MI_ERR_VIF_NOT_PERM;
    }

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret          = MI_SUCCESS;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP           u32VifGroup     = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t    *pstGroupAttr    = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_GetDevGroupAttr(u32VifGroup, pstGroupAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_SetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret          = MI_SUCCESS;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP           u32VifGroup     = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t    *pstGroupAttr    = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_SetDevGroupAttr(u32VifGroup, pstGroupAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_SetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret        = MI_SUCCESS;
    MI_VIF_SetDevAttr_t *pstSetDevAttr = (MI_VIF_SetDevAttr_t *)ptr;
    MI_VIF_DEV           u32VifDev     = pstSetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t    *pstDevAttr    = &pstSetDevAttr->stDevAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_SetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret        = MI_SUCCESS;
    MI_VIF_GetDevAttr_t *pstGetDevAttr = (MI_VIF_GetDevAttr_t *)ptr;
    MI_VIF_DEV           u32VifDev     = pstGetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t    *pstDevAttr    = &pstGetDevAttr->stDevAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_GetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_EnableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret       = MI_SUCCESS;
    MI_VIF_EnableDev_t *pstEnableDev = (MI_VIF_EnableDev_t *)ptr;
    MI_VIF_DEV          u32VifDev    = pstEnableDev->u32VifDev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_EnableDev(u32VifDev);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_DisableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret        = MI_SUCCESS;
    MI_VIF_DisableDev_t *pstDisableDev = (MI_VIF_DisableDev_t *)ptr;
    MI_VIF_DEV           u32VifDev     = pstDisableDev->u32VifDev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_DisableDev(u32VifDev);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret           = MI_SUCCESS;
    MI_VIF_GetDevStatus_t *pstDev2SnrPadMux = (MI_VIF_GetDevStatus_t *)ptr;
    MI_VIF_DevStatus_t    *pstVifDevStatus  = &pstDev2SnrPadMux->pstVifDevStatus;
    MI_U32                 u32Vifdev        = pstDev2SnrPadMux->u32Vifdev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_GetDevStatus(u32Vifdev, pstVifDevStatus);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                        s32Ret            = MI_SUCCESS;
    MI_VIF_IoctlOutputPortAttr_t *pstSetChnPortAttr = (MI_VIF_IoctlOutputPortAttr_t *)ptr;
    MI_VIF_DEV                    u32VifDev         = pstSetChnPortAttr->u32VifDev;
    MI_VIF_PORT                   u32ChnPort        = pstSetChnPortAttr->u32PortId;
    MI_VIF_OutputPortAttr_t      *pstAttr           = &pstSetChnPortAttr->stAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_SetOutputPortAttr(u32VifDev, u32ChnPort, pstAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                        s32Ret            = MI_SUCCESS;
    MI_VIF_IoctlOutputPortAttr_t *pstGetChnPortAttr = (MI_VIF_IoctlOutputPortAttr_t *)ptr;
    MI_VIF_DEV                    u32VifDev         = pstGetChnPortAttr->u32VifDev;
    MI_VIF_PORT                   u32ChnPort        = pstGetChnPortAttr->u32PortId;
    MI_VIF_OutputPortAttr_t      *pstAttr           = &pstGetChnPortAttr->stAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_GetOutputPortAttr(u32VifDev, u32ChnPort, pstAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32            s32Ret           = MI_SUCCESS;
    MI_VIF_DevPort_t *pstEnableChnPort = (MI_VIF_DevPort_t *)ptr;
    MI_VIF_DEV        u32VifDev        = pstEnableChnPort->u32VifDev;
    MI_VIF_PORT       u32ChnPort       = pstEnableChnPort->u32ChnPort;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32ChnPort);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32            s32Ret            = MI_SUCCESS;
    MI_VIF_DevPort_t *pstDisableChnPort = (MI_VIF_DevPort_t *)ptr;
    MI_VIF_DEV        u32VifDev         = pstDisableChnPort->u32VifDev;
    MI_VIF_PORT       u32ChnPort        = pstDisableChnPort->u32ChnPort;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32ChnPort);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_VIF_Query_t       *pstQuery   = (MI_VIF_Query_t *)ptr;
    MI_VIF_DEV            u32VifDev  = pstQuery->u32VifDev;
    MI_VIF_PORT           u32ChnPort = pstQuery->u32ChnPort;
    MI_VIF_DevPortStat_t *pstStat    = &pstQuery->stStat;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    MI_VIF_CHECK_READY();
    s32Ret = MI_VIF_IMPL_Query(u32VifDev, u32ChnPort, pstStat);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CustFunction(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32             s32Ret      = MI_SUCCESS;
    MI_VIF_CustFunc_t *pstCustFunc = (MI_VIF_CustFunc_t *)ptr;
    MI_VIF_DEV         u32VifDev   = pstCustFunc->u32VifDev;
    MI_VIF_CustCmd_e   eCmdId      = pstCustFunc->eCmdId;
    MI_U32             u32DataSize = pstCustFunc->u32DataSize;
    void              *pCustData   = pstCustFunc->pCustData;
    void              *pDriverData = NULL;

    if (eCmdId != E_MI_VIF_CUSTCMD_SETIRSTATUS)
    {
        AUTO_LOCK(env, mi_vifApiCallRwsem);
    }
    if (eCmdId != E_MI_VIF_CUSTCMD_FRAMEEND_NOTIFY)
    {
        MI_VIF_CHECK_READY();
    }

    if (eCmdId == E_MI_VIF_CUSTCMD_FRAMEEND_NOTIFY && env->eFrom != E_MI_COMMON_CALL_FROM_API)
    {
        DBG_ERR(258, "Dev %u only a kernel module can set a callback\n", u32VifDev);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (!pCustData || !u32DataSize)
    {
        DBG_ERR(258, "Dev %u pDriverData malloc fail ", u32VifDev);
        return MI_ERR_VIF_INVALID_PARA;
    }

    pDriverData = CamOsMemAlloc(u32DataSize);
    if (!pDriverData)
    {
        DBG_ERR(267, "Dev %u pDriverData malloc fail ", u32VifDev);
        return MI_ERR_VIF_NOMEM;
    }
    CamOsMemset(pDriverData, 0, u32DataSize);

    if (env->eFrom == E_MI_COMMON_CALL_FROM_API)
    {
        CamOsMemcpy(pDriverData, pCustData, u32DataSize);
    }
    else
    {
        if (CamOsCopyFromUpperLayer(pDriverData, pCustData, u32DataSize))
        {
            DBG_ERR(281, "dev %u copy_from_user fail\n", u32VifDev);
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    }

    s32Ret = MI_VIF_IMPL_CustFunction(u32VifDev, eCmdId, u32DataSize, pDriverData);

EXIT:
    CamOsMemRelease(pDriverData);
    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                              s32Ret                = MI_SUCCESS;
    MI_VIF_InternalCallBackParamCfg_t  *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_DEV                          u32VifDev             = pstInternalCBParamcfg->u32Vifdev;
    MI_VIF_IMPL_InternalCallBackParam_t pstInternalCBParam;

    if (env->eFrom != E_MI_COMMON_CALL_FROM_API)
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    CamOsMemset(&pstInternalCBParam, 0, sizeof(MI_VIF_IMPL_InternalCallBackParam_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    DBG_ENTER(331, "MI_VIF_IOCTL_CallBackTask_Register u32VifDev=%d\n", u32VifDev);
    CamOsMemcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTaskRegister(u32VifDev, &pstInternalCBParam);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskUnRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                              s32Ret                = MI_SUCCESS;
    MI_VIF_InternalCallBackParamCfg_t  *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_DEV                          u32Vifdev             = pstInternalCBParamcfg->u32Vifdev;
    MI_VIF_IMPL_InternalCallBackParam_t pstInternalCBParam;

    if (env->eFrom != E_MI_COMMON_CALL_FROM_API)
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    CamOsMemset(&pstInternalCBParam, 0, sizeof(MI_VIF_IMPL_InternalCallBackParam_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    CamOsMemcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTaskUnRegister(u32Vifdev, &pstInternalCBParam);

    return s32Ret;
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

static void _MI_VIF_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
    DRV_VIF_ModuleInsmod();
    MI_VIF_IMPL_Insmod();
}

static void _MI_VIF_IOCTL_Rmmod(const char *name)
{
    MI_VIF_IMPL_Rmmod();
    DRV_VIF_ModuleRmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_S32 _MI_VIF_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VIF)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        MI_U32 u32KeyType = MI_VIF_RES_KEY_TYPE(pstResInfo->u64Key);

        if (u32KeyType == MI_VIF_RES_KEY_GROUP)
        {
            MI_VIF_GROUP u32VifGroup = MI_VIF_RES_KEY_VALUE(pstResInfo->u64Key);

            MI_VIF_IMPL_DestroyDevGroup(u32VifGroup, TRUE);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        MI_U32 u32KeyType = MI_VIF_RES_KEY_TYPE(pstResInfo->u64Key);

        if (u32KeyType == MI_VIF_RES_KEY_INIT)
        {
            MI_VIF_IMPL_DeInit();
        }
    }
    MI_COMMON_PROCESS_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void _MI_VIF_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    CamOsPrintf(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    if (MI_VIF_IMPL_Init())
    {
        DBG_ERR(408, "client %d, vif init fail\n", client->pid);
        return;
    }
    stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    if (MI_COMMON_PROCESS_AddResource(&stResInfo))
    {
        MI_VIF_IMPL_DeInit();
    }
}

static void _MI_VIF_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_VIF, client->pid, _MI_VIF_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(vif, E_MI_MODULE_ID_VIF, mi_vifApiCallRwsem, g_ioctlTable, _MI_VIF_IOCTL_ProcessInit, _MI_VIF_IOCTL_ProcessExit,
                       _MI_VIF_IOCTL_Insmod, _MI_VIF_IOCTL_Rmmod, NULL, NULL, MI_VIF_IMPL_ResumeEarly, MI_VIF_IMPL_SuspendLate);
