#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "isp_ioctl.h"
#include "mi_isp_impl_datatype.h"
#include "mi_isp_impl.h"
#include "internal/kernel/mi_module_ioctl.h"
#include "mi_isp_log.h"

#define MI_ISP_RES_KEY_INIT 0
#define MI_ISP_RES_KEY_DEV  1
#define MI_ISP_RES_KEY_CHN  2
#define MI_ISP_RES_KEY_USER 3 /* asked for a channel that another process created, nothing to destroy */

#define MI_ISP_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

static CamOsRwsem_t mi_ispApiCallRwsem;

static MI_BOOL _MI_ISP_IOCTL_HasChn(MI_U32 u32Type, MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_S32 s32Pid)
{
    return MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_ISP, MI_ISP_RES_KEY(u32Type, (MI_U32)((devId << 8) | chnId)), s32Pid) == MI_SUCCESS;
}

MI_S32 MI_ISP_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret       = MI_SUCCESS;
    MI_ISP_IoctlDevAttr_t *pstCreateDev = (MI_ISP_IoctlDevAttr_t *)ptr;
    MI_ISP_DEV             devId        = pstCreateDev->DevId;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_CreateDevice(devId, &pstCreateDev->stDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_DEV, devId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_DEV               devId  = *(MI_ISP_DEV *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_ispApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_DEV, devId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_ISP_IMPL_DestoryDevice(devId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret       = MI_SUCCESS;
    MI_ISP_IoctlChnAttr_t *pstCreateChn = (MI_ISP_IoctlChnAttr_t *)ptr;
    MI_BOOL                bExist;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    bExist = pstCreateChn->DevId < CAM_OS_ARRAY_SIZE(g_stIspModRes.stDevRes)
             && pstCreateChn->ChnId < CAM_OS_ARRAY_SIZE(g_stIspModRes.stDevRes[0].pstChnRes)
             && g_stIspModRes.stDevRes[pstCreateChn->DevId].pstChnRes[pstCreateChn->ChnId]
             && g_stIspModRes.stDevRes[pstCreateChn->DevId].pstChnRes[pstCreateChn->ChnId]->bCreate == TRUE;
    s32Ret = MI_ISP_IMPL_CreateChannel(pstCreateChn->DevId, pstCreateChn->ChnId, &pstCreateChn->stChAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;
        MI_U32 u32KeyVal = 0;

        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        u32KeyVal               = (pstCreateChn->DevId << 8) | pstCreateChn->ChnId;
        stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_USER, u32KeyVal);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        while (!bExist && _MI_ISP_IOCTL_HasChn(MI_ISP_RES_KEY_USER, pstCreateChn->DevId, pstCreateChn->ChnId, stResInfo.s32Pid))
            MI_COMMON_DelResource(&stResInfo);
        if (!bExist || _MI_ISP_IOCTL_HasChn(MI_ISP_RES_KEY_CHN, pstCreateChn->DevId, pstCreateChn->ChnId, stResInfo.s32Pid))
            stResInfo.u64Key    = MI_ISP_RES_KEY(MI_ISP_RES_KEY_CHN, u32KeyVal);
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret    = MI_SUCCESS;
    MI_ISP_IoctlDevChnId_t *pstDevChn = (MI_ISP_IoctlDevChnId_t *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_U32 u32KeyVal = 0;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_ispApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    u32KeyVal               = (pstDevChn->DevId << 8) | pstDevChn->ChnId;
    stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_CHN, u32KeyVal);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    if (!_MI_ISP_IOCTL_HasChn(MI_ISP_RES_KEY_CHN, pstDevChn->DevId, pstDevChn->ChnId, stResInfo.s32Pid)
        && _MI_ISP_IOCTL_HasChn(MI_ISP_RES_KEY_USER, pstDevChn->DevId, pstDevChn->ChnId, stResInfo.s32Pid))
    {
        /* the channel stays with the process that created it */
        stResInfo.u64Key    = MI_ISP_RES_KEY(MI_ISP_RES_KEY_USER, u32KeyVal);
        return MI_COMMON_DelResource(&stResInfo);
    }

    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_ISP_IMPL_DestroyChannel(pstDevChn->DevId, pstDevChn->ChnId, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret          = MI_SUCCESS;
    MI_ISP_IoctlInputPortCrop_t *pstIspInputCrop = (MI_ISP_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetInputPortCrop(pstIspInputCrop->DevId, pstIspInputCrop->ChnId, &pstIspInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret          = MI_SUCCESS;
    MI_ISP_IoctlInputPortCrop_t *pstIspInputCrop = (MI_ISP_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetInputPortCrop(pstIspInputCrop->DevId, pstIspInputCrop->ChnId, &pstIspInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IoctlChnParam_t *pstIspChnParam = (MI_ISP_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetChnParam(pstIspChnParam->DevId, pstIspChnParam->ChnId, &pstIspChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IoctlChnParam_t *pstIspChnParam = (MI_ISP_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetChnParam(pstIspChnParam->DevId, pstIspChnParam->ChnId, &pstIspChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetSubChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret         = MI_SUCCESS;
    MI_ISP_IoctlSubChnParam_t *pstIspChnParam = (MI_ISP_IoctlSubChnParam_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetSubChnParam(pstIspChnParam->DevId, pstIspChnParam->ChnId, pstIspChnParam->SubChnId,
                                        &pstIspChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetSubChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret         = MI_SUCCESS;
    MI_ISP_IoctlSubChnParam_t *pstIspChnParam = (MI_ISP_IoctlSubChnParam_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetSubChnParam(pstIspChnParam->DevId, pstIspChnParam->ChnId, pstIspChnParam->SubChnId,
                                        &pstIspChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IoctlDevChnId_t *pstIspDevChnId = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_StartChannel(pstIspDevChnId->DevId, pstIspDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IoctlDevChnId_t *pstIspDevChnId = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_StopChannel(pstIspDevChnId->DevId, pstIspDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                            s32Ret            = MI_SUCCESS;
    MI_ISP_IoctlSetOutputPortParam_t *pstIspOutputParam = (MI_ISP_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetOutputPortParam(pstIspOutputParam->stDevChnPortId.DevId, pstIspOutputParam->stDevChnPortId.ChnId,
                                            pstIspOutputParam->stDevChnPortId.PortId, &pstIspOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                            s32Ret            = MI_SUCCESS;
    MI_ISP_IoctlSetOutputPortParam_t *pstIspOutputParam = (MI_ISP_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetOutputPortParam(pstIspOutputParam->stDevChnPortId.DevId, pstIspOutputParam->stDevChnPortId.ChnId,
                                            pstIspOutputParam->stDevChnPortId.PortId, &pstIspOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;

    CamOsRwsemDownWrite(&mi_ispApiCallRwsem);
    env->pstRwsem = &mi_ispApiCallRwsem;
    env->bRwsem = 1;
    iVar1 = MI_COMMON_CheckResourceExist(0x21,(((u64)(u32)(*(u32 *)((int)ptr + 4) | *(int *)ptr << 8) << 32) | (u32)(2)),env->pstClient->pid );
    if (iVar1 == 0 || _MI_ISP_IOCTL_HasChn(MI_ISP_RES_KEY_USER,*(MI_ISP_DEV *)ptr,*(MI_ISP_CHANNEL *)((int)ptr + 4),env->pstClient->pid))
    {
        MVar2 = MI_ISP_IMPL_EnableOutputPort(*(MI_ISP_DEV *)ptr,*(MI_ISP_CHANNEL *)((int)ptr + 4), *(MI_ISP_PORT *)((int)ptr + 8));
        return MVar2;
    }
    DBG_ERR(283, "dev %d chn %d port %d not support handle other process port resource\n", *(u32 *)ptr, *(u32 *)((int)ptr + 4), *(u32 *)((int)ptr + 8));
    return iVar1;
}

MI_S32 MI_ISP_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;

    CamOsRwsemDownWrite(&mi_ispApiCallRwsem);
    env->pstRwsem = &mi_ispApiCallRwsem;
    env->bRwsem = 1;
    iVar1 = MI_COMMON_CheckResourceExist(0x21,(((u64)(u32)(*(u32 *)((int)ptr + 4) | *(int *)ptr << 8) << 32) | (u32)(2)),env->pstClient->pid );
    if (iVar1 == 0 || _MI_ISP_IOCTL_HasChn(MI_ISP_RES_KEY_USER,*(MI_ISP_DEV *)ptr,*(MI_ISP_CHANNEL *)((int)ptr + 4),env->pstClient->pid))
    {
        MVar2 = MI_ISP_IMPL_DisableOutputPort(*(MI_ISP_DEV *)ptr,*(MI_ISP_CHANNEL *)((int)ptr + 4), *(MI_ISP_PORT *)((int)ptr + 8));
        return MVar2;
    }
    DBG_ERR(309, "dev %d chn %d port %d not support handle other process port resource\n", *(u32 *)ptr, *(u32 *)((int)ptr + 4), *(u32 *)((int)ptr + 8));
    return iVar1;
}

MI_S32 MI_ISP_IOCTL_SetInsideLdcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_IoctlChnLdcAttr_t *pstIspLdcAttr = (MI_ISP_IoctlChnLdcAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    return MI_ISP_IMPL_SetInsideLdcParam(pstIspLdcAttr->DevId, pstIspLdcAttr->ChnId, pstIspLdcAttr->stLdcAttr);
}

MI_S32 MI_ISP_IOCTL_AllocIQDataBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_AllocIQApiData_t *pstIspDataBuf = (MI_ISP_AllocIQApiData_t *)ptr;
    MI_U32                   u32Size       = pstIspDataBuf->u32Size;
    void *                   pVirAddr      = NULL;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret                      = MI_ISP_IMPL_AllocIQDataBuf(u32Size, &pVirAddr);
    pstIspDataBuf->p64UserVirAddr = (unsigned long)pVirAddr;

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_FreeIQDataBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_FreeIQApiData_t *pstIspFreeData = (MI_ISP_FreeIQApiData_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_FreeIQDataBuf((void *)(unsigned long)pstIspFreeData->p64UserVirAddr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetIQApiData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IoctlIQApiData_t *pstSetIspData = (MI_ISP_IoctlIQApiData_t *)ptr;
    MI_U8 *                  pVirData      = (MI_U8 *)(unsigned long)pstSetIspData->p64VirData;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetIQApiData(&pstSetIspData->stIQApiDataHeader, pVirData);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetIQApiData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IoctlIQApiData_t *pstGetIspData = (MI_ISP_IoctlIQApiData_t *)ptr;
    void *                   pvirData      = (void *)(unsigned long)pstGetIspData->p64VirData;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetIQApiData(&pstGetIspData->stIQApiDataHeader, pvirData);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                              s32Ret           = MI_SUCCESS;
    MI_ISP_CallBackRegister_t *pstCallBackParam = (MI_ISP_CallBackRegister_t *)ptr;
    MI_ISP_IMPL_InternalCallBackParam_t stInternalCBParam;

    CamOsMemset(&stInternalCBParam, 0, sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    AUTO_LOCK(env, mi_ispApiCallRwsem);
    CamOsMemcpy(&stInternalCBParam.stCallBackParam, &pstCallBackParam->stCBParam, sizeof(MI_ISP_CallBackParam_t));
    s32Ret = MI_ISP_IMPL_CallBackTaskRegister(pstCallBackParam->DevId, &stInternalCBParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CallBackTaskUnregister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                              s32Ret           = MI_SUCCESS;
    MI_ISP_CallBackRegister_t *pstCallBackParam = (MI_ISP_CallBackRegister_t *)ptr;
    MI_ISP_IMPL_InternalCallBackParam_t stInternalCBParam;

    CamOsMemset(&stInternalCBParam, 0, sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    AUTO_LOCK(env, mi_ispApiCallRwsem);
    CamOsMemcpy(&stInternalCBParam.stCallBackParam, &pstCallBackParam->stCBParam, sizeof(MI_ISP_CallBackParam_t));
    s32Ret = MI_ISP_IMPL_CallBackTaskUnregister(pstCallBackParam->DevId, &stInternalCBParam);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SkipFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret          = MI_SUCCESS;
    MI_ISP_SkipFrame_t *pstIspSkipFrame = (MI_ISP_SkipFrame_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SkipFrame(pstIspSkipFrame->DevId, pstIspSkipFrame->ChnId, pstIspSkipFrame->u32SkipFrameNum);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_LoadPortZoomTable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret           = MI_SUCCESS;
    MI_ISP_LoadZoomTable_t *pstLoadZoomtable = (MI_ISP_LoadZoomTable_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_LoadPortZoomTable(pstLoadZoomtable->DevId, pstLoadZoomtable->ChnId, pstLoadZoomtable->pVirTableAddr,
                                           pstLoadZoomtable->u32EntryNum);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StartPortZoom(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret           = MI_SUCCESS;
    MI_ISP_ZoomTableAttr_t *pstStartPortZoom = (MI_ISP_ZoomTableAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_StartPortZoom(pstStartPortZoom->DevId, pstStartPortZoom->ChnId, &pstStartPortZoom->stZoomAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_StopPortZoom(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret          = MI_SUCCESS;
    MI_ISP_IoctlDevChnId_t *pstStopPortZoom = (MI_ISP_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_StopPortZoom(pstStopPortZoom->DevId, pstStopPortZoom->ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetPortCurZoomAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_ZoomTableAttr_t *pstGetZoomAttr = (MI_ISP_ZoomTableAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetPortCurZoomAttr(pstGetZoomAttr->DevId, pstGetZoomAttr->ChnId, &pstGetZoomAttr->stZoomAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetAllMhalChnId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                        s32Ret            = MI_SUCCESS;
    MI_ISP_IoctlGetAllMhalChnId_t *pstGetAllMhalChnId = (MI_ISP_IoctlGetAllMhalChnId_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetAllMhalChnId(pstGetAllMhalChnId->DevId, pstGetAllMhalChnId->ChnId, &pstGetAllMhalChnId->u32MhalChnNum,
                                        pstGetAllMhalChnId->au32MhalChnId);

    return s32Ret;
}

static MI_S32 MI_ISP_IOCTL_GetSubChnId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret            = MI_SUCCESS;
    MI_ISP_GetSubChnId_t *pstIspGetSubChnId = (MI_ISP_GetSubChnId_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetSubChnId(pstIspGetSubChnId->DevId, pstIspGetSubChnId->MainChnId, pstIspGetSubChnId->eSensorBindId,
                                     &pstIspGetSubChnId->u32SubChnId);

    return s32Ret;
}

static MI_S32 MI_ISP_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_S32 MVar1;
    MI_COMMON_ProcessLevel_e MVar2;
    u32 uVar3;
    MI_ISP_DEV devId;
    u32 devId_00;
    MI_ModuleId_e MVar4;
    MI_SYS_ChnPort_t stDstChnPort;

    MVar4 = pstResInfo->eModuleId;
    if (MVar4 == E_MI_MODULE_ID_ISP)
    {
        MVar2 = pstResInfo->eProcessLevel;
        if (MVar2 == E_MI_COMMON_RESOURCE_LEVEL_2)
        {
            uVar3 = *(u32 *)((int)&pstResInfo->u64Key + 4);
            if ((int)pstResInfo->u64Key == 2)
            {
                devId_00 = (uVar3 & 0xffff) >> 8;
                CamOsMemset(&stDstChnPort,0,0x10);
                uVar3 = uVar3 & 0xff;
                stDstChnPort.u32PortId = 0;
                stDstChnPort.eModId = MVar4;
                stDstChnPort.u32DevId = devId_00;
                stDstChnPort.u32ChnId = uVar3;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL,&stDstChnPort);
                MI_ISP_IMPL_StopChannel(devId_00,uVar3);
                MI_ISP_IMPL_DestroyChannel(devId_00,uVar3,1);
            }
        }
        else if (MVar2 == E_MI_COMMON_RESOURCE_LEVEL_1)
        {
            devId = *(MI_ISP_DEV *)((int)&pstResInfo->u64Key + 4);
            if ((int)pstResInfo->u64Key == 1)
            {
                MI_ISP_IMPL_ReleaseCus3a(devId);
                MI_ISP_IMPL_DestoryDevice(devId);
            }
        }
        else if ((MVar2 == E_MI_COMMON_RESOURCE_LEVEL_0) && ((int)pstResInfo->u64Key == 0))
            MI_ISP_IMPL_DeInit();
        MI_COMMON_DelResource(pstResInfo);
        MVar1 = 0;
    }
    else
        MVar1 = -1;
    return MVar1;
}

static void MI_ISP_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_ISP_IMPL_Init();

    stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_ISP_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_ISP, client->pid, MI_ISP_IOCTL_FreeResource);
}

static void MI_ISP_IOCTL_Insmod(const char *name)
{
    MI_ISP_IMPL_Insmod();
    CamOsPrintf("module [%s] init\n", name);
}

static void MI_ISP_IOCTL_Rmmod(const char *name)
{
    MI_ISP_IMPL_Rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[45] = {
    {.ioctl_func = MI_ISP_IOCTL_CreateDevice, .u32IoctlSize = 8},
    {.ioctl_func = MI_ISP_IOCTL_DestoryDevice, .u32IoctlSize = 4},
    {.ioctl_func = MI_ISP_IOCTL_CreateChannel, .u32IoctlSize = 88},
    {.ioctl_func = MI_ISP_IOCTL_DestroyChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_ISP_IOCTL_SetInputPortCrop, .u32IoctlSize = 16},
    {.ioctl_func = MI_ISP_IOCTL_GetInputPortCrop, .u32IoctlSize = 16},
    {.ioctl_func = MI_ISP_IOCTL_SetChnParam, .u32IoctlSize = 36},
    {.ioctl_func = MI_ISP_IOCTL_GetChnParam, .u32IoctlSize = 36},
    {.ioctl_func = MI_ISP_IOCTL_GetSubChnId, .u32IoctlSize = 16},
    {.ioctl_func = MI_ISP_IOCTL_StartChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_ISP_IOCTL_StopChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_ISP_IOCTL_SetOutputPortParam, .u32IoctlSize = 32},
    {.ioctl_func = MI_ISP_IOCTL_GetOutputPortParam, .u32IoctlSize = 32},
    {.ioctl_func = MI_ISP_IOCTL_EnableOutputPort, .u32IoctlSize = 12},
    {.ioctl_func = MI_ISP_IOCTL_DisableOutputPort, .u32IoctlSize = 12},
    {.ioctl_func = MI_ISP_IOCTL_AllocIQDataBuf, .u32IoctlSize = 16},
    {.ioctl_func = MI_ISP_IOCTL_FreeIQDataBuf, .u32IoctlSize = 16},
    {.ioctl_func = MI_ISP_IOCTL_SetIQApiData, .u32IoctlSize = 32},
    {.ioctl_func = MI_ISP_IOCTL_GetIQApiData, .u32IoctlSize = 32},
    {.ioctl_func = MI_ISP_IOCTL_CallBackTaskRegister, .u32IoctlSize = 32},
    {.ioctl_func = MI_ISP_IOCTL_CallBackTaskUnregister, .u32IoctlSize = 32},
    {.ioctl_func = MI_ISP_IOCTL_SkipFrame, .u32IoctlSize = 12},
    {.ioctl_func = MI_ISP_IOCTL_LoadPortZoomTable, .u32IoctlSize = 24},
    {.ioctl_func = MI_ISP_IOCTL_StartPortZoom, .u32IoctlSize = 20},
    {.ioctl_func = MI_ISP_IOCTL_StopPortZoom, .u32IoctlSize = 8},
    {.ioctl_func = MI_ISP_IOCTL_GetPortCurZoomAttr, .u32IoctlSize = 20},
    {0},
    {0},
    {0},
    {0},
    {.ioctl_func = MI_ISP_IOCTL_SetSubChnParam, .u32IoctlSize = 40},
    {.ioctl_func = MI_ISP_IOCTL_GetSubChnParam, .u32IoctlSize = 40},
    {0},
    {0},
    {0},
    {.ioctl_func = MI_ISP_IOCTL_GetAllMhalChnId, .u32IoctlSize = 44},
    {.ioctl_func = MI_ISP_IOCTL_SetInsideLdcParam, .u32IoctlSize = 32},
};

MI_MODULE_IOCTL_DEFINE(isp, E_MI_MODULE_ID_ISP, mi_ispApiCallRwsem, g_ioctlTable, MI_ISP_IOCTL_ProcessInit, MI_ISP_IOCTL_ProcessExit,
                       MI_ISP_IOCTL_Insmod, MI_ISP_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
