#include "isp_macros.h"
#include "isp_ioctl.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_isp

#define MI_ISP_RES_KEY_INIT 0
#define MI_ISP_RES_KEY_DEV  1
#define MI_ISP_RES_KEY_CHN  2

#define MI_ISP_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

CamOsRwsem_t mi_ispApiCallRwsem;

MI_S32 MI_ISP_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret       = MI_SUCCESS;
    MI_ISP_IoctlDevAttr_t *pstCreateDev = (MI_ISP_IoctlDevAttr_t *)ptr;
    MI_ISP_DEV             devId        = pstCreateDev->DevId;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_CreateDevice(devId, &pstCreateDev->stDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_DEV, devId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_DEV               devId  = *(MI_ISP_DEV *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_ispApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_DEV, devId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_ISP_IMPL_DestoryDevice(devId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret       = MI_SUCCESS;
    MI_ISP_IoctlChnAttr_t *pstCreateChn = (MI_ISP_IoctlChnAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_CreateChannel(pstCreateChn->DevId, pstCreateChn->ChnId, &pstCreateChn->stChAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
        MI_U32 u32KeyVal = 0;

        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        u32KeyVal               = (pstCreateChn->DevId << 8) | pstCreateChn->ChnId;
        stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_CHN, u32KeyVal);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret    = MI_SUCCESS;
    MI_ISP_IoctlDevChnId_t *pstDevChn = (MI_ISP_IoctlDevChnId_t *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_U32 u32KeyVal = 0;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_ispApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    u32KeyVal               = (pstDevChn->DevId << 8) | pstDevChn->ChnId;
    stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_CHN, u32KeyVal);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_ISP_IMPL_DestroyChannel(pstDevChn->DevId, pstDevChn->ChnId, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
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
    MI_ISP_DevChnPortId_t *pstParam = (MI_ISP_DevChnPortId_t *)ptr;
    MI_S32                 s32Ret;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_ISP, MI_ISP_RES_KEY(MI_ISP_RES_KEY_CHN, (pstParam->DevId << 8) | pstParam->ChnId),
                                          env->pstClient->pid);
    if (s32Ret != MI_SUCCESS && s32Ret != 0xff04)
    {
        DBG_ERR(284, "dev %d chn %d port %d not support handle other process port resource\n", pstParam->DevId, pstParam->ChnId, pstParam->PortId);
        return s32Ret;
    }
    return MI_ISP_IMPL_EnableOutputPort(pstParam->DevId, pstParam->ChnId, pstParam->PortId);
}

MI_S32 MI_ISP_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_DevChnPortId_t *pstParam = (MI_ISP_DevChnPortId_t *)ptr;
    MI_S32                 s32Ret;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_ISP, MI_ISP_RES_KEY(MI_ISP_RES_KEY_CHN, (pstParam->DevId << 8) | pstParam->ChnId),
                                          env->pstClient->pid);
    if (s32Ret != MI_SUCCESS && s32Ret != 0xff04)
    {
        DBG_ERR(309, "dev %d chn %d port %d not support handle other process port resource\n", pstParam->DevId, pstParam->ChnId, pstParam->PortId);
        return s32Ret;
    }
    return MI_ISP_IMPL_DisableOutputPort(pstParam->DevId, pstParam->ChnId, pstParam->PortId);
}

MI_S32 MI_ISP_IOCTL_SetInsideLdcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_ISP_IoctlChnLdcAttr_t *pstIspLdcAttr = (MI_ISP_IoctlChnLdcAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    return MI_ISP_IMPL_SetInsideLdcParam(pstIspLdcAttr->DevId, pstIspLdcAttr->ChnId, pstIspLdcAttr->stLdcAttr);
}

MI_S32 MI_ISP_IOCTL_SetAiBnrAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiBnrAttr_t *pstAiBnrAttr = (MI_ISP_IoctlChnAiBnrAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetAiBnrAttr(pstAiBnrAttr->DevId, pstAiBnrAttr->ChnId, pstAiBnrAttr->stAiAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetAiBnrAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiBnrAttr_t *pstAiBnrAttr = (MI_ISP_IoctlChnAiBnrAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetAiBnrAttr(pstAiBnrAttr->DevId, pstAiBnrAttr->ChnId, &pstAiBnrAttr->stAiAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetAiBnrExtAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiBnrExtAttr_t *pstAiBnrExtAttr = (MI_ISP_IoctlChnAiBnrExtAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetAiBnrExtAttr(pstAiBnrExtAttr->DevId, pstAiBnrExtAttr->ChnId, pstAiBnrExtAttr->AiDesc);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetAiBnrExtAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiBnrExtAttr_t *pstAiBnrExtAttr = (MI_ISP_IoctlChnAiBnrExtAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetAiBnrExtAttr(pstAiBnrExtAttr->DevId, pstAiBnrExtAttr->ChnId, &pstAiBnrExtAttr->AiDesc);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetAiWdrAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiWdrAttr_t *pstAiWdrAttr = (MI_ISP_IoctlChnAiWdrAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetAiWdrAttr(pstAiWdrAttr->DevId, pstAiWdrAttr->ChnId, pstAiWdrAttr->stAiAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetAiWdrAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiWdrAttr_t *pstAiWdrAttr = (MI_ISP_IoctlChnAiWdrAttr_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetAiWdrAttr(pstAiWdrAttr->DevId, pstAiWdrAttr->ChnId, &pstAiWdrAttr->stAiAttr);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetAiWdrExtAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiWdrExtAttr_t *pstAiWdrExtAttr = (MI_ISP_IoctlChnAiWdrExtAttr_t *)ptr;
    MI_ISP_IMPL_AiWdrinfo_t aiWdrInfo = {0};

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    aiWdrInfo.u32IpuChnId  = pstAiWdrExtAttr->u32IpuChnId;
    aiWdrInfo.bIsLoadModel = pstAiWdrExtAttr->bIsLoadModel;
    s32Ret = MI_ISP_IMPL_SetAiWdrExtAttr(pstAiWdrExtAttr->DevId, pstAiWdrExtAttr->ChnId, pstAiWdrExtAttr->AiDesc, aiWdrInfo);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_GetAiWdrExtAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlChnAiWdrExtAttr_t *pstAiWdrExtAttr = (MI_ISP_IoctlChnAiWdrExtAttr_t *)ptr;
    MI_ISP_IMPL_AiWdrinfo_t aiWdrInfo = {0};

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetAiWdrExtAttr(pstAiWdrExtAttr->DevId, pstAiWdrExtAttr->ChnId, &pstAiWdrExtAttr->AiDesc, &aiWdrInfo);
    pstAiWdrExtAttr->u32IpuChnId  = aiWdrInfo.u32IpuChnId;
    pstAiWdrExtAttr->bIsLoadModel = aiWdrInfo.bIsLoadModel;

    return s32Ret;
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

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_ISP_NOT_SUPPORT;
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

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
        return MI_ERR_ISP_NOT_SUPPORT;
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
                                           pstLoadZoomtable->u32EntryNum, pstLoadZoomtable->u16SCLOutputPortMask);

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

MI_S32 MI_ISP_IOCTL_GetOverlapAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlOverlap_t *pstOverlap = (MI_ISP_IoctlOverlap_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetOverlapAttr(pstOverlap->DevId, pstOverlap->ChnId, &pstOverlap->eOverlap);

    return s32Ret;
}

MI_S32 MI_ISP_IOCTL_SetOverlapAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IoctlOverlap_t *pstOverlap = (MI_ISP_IoctlOverlap_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_SetOverlapAttr(pstOverlap->DevId, pstOverlap->ChnId, pstOverlap->eOverlap);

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

MI_S32 MI_ISP_IOCTL_GetSubChnId(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret            = MI_SUCCESS;
    MI_ISP_GetSubChnId_t *pstIspGetSubChnId = (MI_ISP_GetSubChnId_t *)ptr;

    AUTO_LOCK(env, mi_ispApiCallRwsem);
    s32Ret = MI_ISP_IMPL_GetSubChnId(pstIspGetSubChnId->DevId, pstIspGetSubChnId->MainChnId, pstIspGetSubChnId->eSensorBindId,
                                     &pstIspGetSubChnId->u32SubChnId);

    return s32Ret;
}

static MI_S32 _MI_ISP_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_ISP)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_ISP_RES_KEY_CHN)
        {
            MI_ISP_DEV devId = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
            MI_ISP_CHANNEL chnId = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;

            MI_ISP_IMPL_StopChannel(devId, chnId);
            MI_ISP_IMPL_DestroyChannel(devId, chnId, TRUE);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_ISP_RES_KEY_DEV)
        {
            MI_ISP_DEV devId = (MI_U32)(pstResInfo->u64Key >> 32);

            MI_ISP_IMPL_ReleaseCus3a(devId);
            MI_ISP_IMPL_DestoryDevice(devId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_ISP_RES_KEY_INIT)
        {
            MI_ISP_IMPL_DeInit();
        }
    }

    MI_COMMON_PROCESS_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void _MI_ISP_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    if (MI_ISP_IMPL_Init() != MI_SUCCESS)
    {
        CamOsPrintf("module [%s] process init fail\n", client->pstDevice->name);
        return;
    }

    stResInfo.eModuleId     = E_MI_MODULE_ID_ISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_ISP_RES_KEY(MI_ISP_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_PROCESS_AddResource(&stResInfo);
}

static void _MI_ISP_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_ISP, client->pid, _MI_ISP_IOCTL_FreeResource);
}

static void _MI_ISP_IOCTL_Insmod(char *name)
{
    if (MI_ISP_IMPL_Insmod() != MI_SUCCESS)
    {
        CamOsPrintf("module [%s] init fail\n", name);
        return;
    }
    CamOsPrintf("module [%s] init\n", name);
}

static void _MI_ISP_IOCTL_Rmmod(char *name)
{
    MI_ISP_IMPL_Rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[53] = {
    [0] = {MI_ISP_IOCTL_CreateDevice, sizeof(MI_ISP_IoctlDevAttr_t)},
    [1] = {MI_ISP_IOCTL_DestoryDevice, sizeof(MI_ISP_DEV)},
    [2] = {MI_ISP_IOCTL_CreateChannel, sizeof(MI_ISP_IoctlChnAttr_t)},
    [3] = {MI_ISP_IOCTL_DestroyChannel, sizeof(MI_ISP_IoctlDevChnId_t)},
    [4] = {MI_ISP_IOCTL_SetInputPortCrop, sizeof(MI_ISP_IoctlInputPortCrop_t)},
    [5] = {MI_ISP_IOCTL_GetInputPortCrop, sizeof(MI_ISP_IoctlInputPortCrop_t)},
    [6] = {MI_ISP_IOCTL_SetChnParam, sizeof(MI_ISP_IoctlChnParam_t)},
    [7] = {MI_ISP_IOCTL_GetChnParam, sizeof(MI_ISP_IoctlChnParam_t)},
    [8] = {MI_ISP_IOCTL_GetSubChnId, sizeof(MI_ISP_GetSubChnId_t)},
    [9] = {MI_ISP_IOCTL_StartChannel, sizeof(MI_ISP_IoctlDevChnId_t)},
    [10] = {MI_ISP_IOCTL_StopChannel, sizeof(MI_ISP_IoctlDevChnId_t)},
    [11] = {MI_ISP_IOCTL_SetOutputPortParam, sizeof(MI_ISP_IoctlSetOutputPortParam_t)},
    [12] = {MI_ISP_IOCTL_GetOutputPortParam, sizeof(MI_ISP_IoctlSetOutputPortParam_t)},
    [13] = {MI_ISP_IOCTL_EnableOutputPort, sizeof(MI_ISP_DevChnPortId_t)},
    [14] = {MI_ISP_IOCTL_DisableOutputPort, sizeof(MI_ISP_DevChnPortId_t)},
    [15] = {MI_ISP_IOCTL_AllocIQDataBuf, sizeof(MI_ISP_AllocIQApiData_t)},
    [16] = {MI_ISP_IOCTL_FreeIQDataBuf, sizeof(MI_ISP_AllocIQApiData_t)},
    [17] = {MI_ISP_IOCTL_SetIQApiData, sizeof(MI_ISP_IoctlIQApiData_t)},
    [18] = {MI_ISP_IOCTL_GetIQApiData, sizeof(MI_ISP_IoctlIQApiData_t)},
    [19] = {MI_ISP_IOCTL_CallBackTaskRegister, sizeof(MI_ISP_CallBackRegister_t)},
    [20] = {MI_ISP_IOCTL_CallBackTaskUnregister, sizeof(MI_ISP_CallBackRegister_t)},
    [21] = {MI_ISP_IOCTL_SkipFrame, sizeof(MI_ISP_SkipFrame_t)},
    [22] = {MI_ISP_IOCTL_LoadPortZoomTable, sizeof(MI_ISP_LoadZoomTable_t)},
    [23] = {MI_ISP_IOCTL_StartPortZoom, sizeof(MI_ISP_ZoomTableAttr_t)},
    [24] = {MI_ISP_IOCTL_StopPortZoom, sizeof(MI_ISP_IoctlDevChnId_t)},
    [25] = {MI_ISP_IOCTL_GetPortCurZoomAttr, sizeof(MI_ISP_ZoomTableAttr_t)},
    [30] = {MI_ISP_IOCTL_SetSubChnParam, sizeof(MI_ISP_IoctlSubChnParam_t)},
    [31] = {MI_ISP_IOCTL_GetSubChnParam, sizeof(MI_ISP_IoctlSubChnParam_t)},
    [33] = {MI_ISP_IOCTL_SetOverlapAttr, sizeof(MI_ISP_IoctlOverlap_t)},
    [34] = {MI_ISP_IOCTL_GetOverlapAttr, sizeof(MI_ISP_IoctlOverlap_t)},
    [35] = {MI_ISP_IOCTL_GetAllMhalChnId, sizeof(MI_ISP_IoctlGetAllMhalChnId_t)},
    [36] = {MI_ISP_IOCTL_SetInsideLdcParam, sizeof(MI_ISP_IoctlChnLdcAttr_t)},
    [45] = {MI_ISP_IOCTL_SetAiBnrAttr, sizeof(MI_ISP_IoctlChnAiBnrAttr_t)},
    [46] = {MI_ISP_IOCTL_GetAiBnrAttr, sizeof(MI_ISP_IoctlChnAiBnrAttr_t)},
    [47] = {MI_ISP_IOCTL_SetAiBnrExtAttr, sizeof(MI_ISP_IoctlChnAiBnrExtAttr_t)},
    [48] = {MI_ISP_IOCTL_GetAiBnrExtAttr, sizeof(MI_ISP_IoctlChnAiBnrExtAttr_t)},
    [49] = {MI_ISP_IOCTL_SetAiWdrAttr, sizeof(MI_ISP_IoctlChnAiWdrAttr_t)},
    [50] = {MI_ISP_IOCTL_GetAiWdrAttr, sizeof(MI_ISP_IoctlChnAiWdrAttr_t)},
    [51] = {MI_ISP_IOCTL_SetAiWdrExtAttr, sizeof(MI_ISP_IoctlChnAiWdrExtAttr_t)},
    [52] = {MI_ISP_IOCTL_GetAiWdrExtAttr, sizeof(MI_ISP_IoctlChnAiWdrExtAttr_t)},
};

MI_MODULE_IOCTL_DEFINE(isp, E_MI_MODULE_ID_ISP, mi_ispApiCallRwsem, g_ioctlTable, _MI_ISP_IOCTL_ProcessInit, _MI_ISP_IOCTL_ProcessExit,
                       _MI_ISP_IOCTL_Insmod, _MI_ISP_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
