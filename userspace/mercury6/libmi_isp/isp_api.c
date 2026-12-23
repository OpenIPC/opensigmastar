#include <stdio.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "isp_ioctl.h"

MI_MODULE_DEFINE(isp)

#define MI_SYSCALL(request, arg) MI_SYSCALL_DEFINE(isp, request, arg)
#define MI_SYSCALL_CLOSE() MI_SYSCALL_CLOSE_DEFINE(isp)

static MI_ISP_IoctlModuleInfo_t g_stIspModuleInfo;

MI_S32 MI_ISP_CreateDevice(MI_ISP_DEV DevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevAttr_t stIspCreateDev;

    stIspCreateDev.DevId = DevId;
    memcpy(&stIspCreateDev.stDevAttr, pstDevAttr, sizeof(MI_ISP_DevAttr_t));
    s32Ret = MI_SYSCALL(MI_ISP_CREATE_DEVICE, &stIspCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stIspModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_ISP_DestoryDevice(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_ISP_DESTROY_DEVICE, &DevId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stIspModuleInfo.u16DevUseCnt--;
    }

    if (g_stIspModuleInfo.u16DevUseCnt == 0)
    {
        s32Ret = MI_SYSCALL_CLOSE();
    }

    return s32Ret;
}

MI_S32 MI_ISP_EnableUserspace3A(MI_U32 DevId, MI_U32 Channel);
MI_S32 MI_ISP_DisableUserspace3A(MI_U32 DevId, MI_U32 Channel);
void _MI_ISP_SetSync3AGroup(MI_U32 Dev, MI_U32 u32FirstChn, MI_U32 u32ChnNum, MI_U32 u32Sync3AType);
MI_S32 MI_ISP_GetAllSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_U32 *pu32SubChnNum, MI_U32 *pau32SubChnId);

MI_S32 MI_ISP_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnAttr_t stIspCreateChn;
    MI_U32 au32SubChnId[32];
    MI_U32 u32SubChnNum = 32;

    stIspCreateChn.DevId = DevId;
    stIspCreateChn.ChnId = ChnId;
    memcpy(&stIspCreateChn.stChAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_ISP_CREATE_CHANNEL, &stIspCreateChn);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MI_ISP_EnableUserspace3A(DevId, ChnId & ~MI_ISP_SPLIT_CHN_MASK);

    if (MI_ISP_GetAllSubChnId(DevId, ChnId & ~MI_ISP_SPLIT_CHN_MASK, &u32SubChnNum, au32SubChnId) == MI_SUCCESS)
        _MI_ISP_SetSync3AGroup(DevId, au32SubChnId[0], u32SubChnNum, pstChAttr->u32Sync3AType);

    return s32Ret;
}

MI_S32 MI_ISP_DestroyChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;

    _MI_ISP_SetSync3AGroup(DevId, ChnId, 0, E_MI_ISP_SYNC3A_NONE);
    MI_ISP_DisableUserspace3A(DevId, ChnId);

    s32Ret = MI_SYSCALL(MI_ISP_DESTROY_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_SetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    memcpy(&stIspInputCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_ISP_SET_INPUT_CROP, &stIspInputCrop);

    return s32Ret;
}

MI_S32 MI_ISP_GetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    memset(&stIspInputCrop, 0, sizeof(stIspInputCrop));
    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_GET_INPUT_CROP, &stIspInputCrop);
    memcpy(pstCropInfo, &stIspInputCrop.stCropInfo, sizeof(MI_SYS_WindowRect_t));

    return s32Ret;
}

MI_S32 MI_ISP_SetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    memcpy(&stChnParam.stChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
    s32Ret = MI_SYSCALL(MI_ISP_SET_CHANNEL_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    memset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_GET_CHANNEL_PARAM, &stChnParam);
    memcpy(pstChnParam, &stChnParam.stChnParam, sizeof(MI_ISP_ChnParam_t));

    return s32Ret;
}

MI_S32 MI_ISP_StartChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_START_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_StopChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_STOP_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_SetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t stOutputParam;

    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    memcpy(&stOutputParam.stOutputParam, pstOutPortParam, sizeof(MI_ISP_OutPortParam_t));
    s32Ret = MI_SYSCALL(MI_ISP_SET_OUTPUT_PARAM, &stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t stOutputParam;

    memset(&stOutputParam, 0, sizeof(stOutputParam));
    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_ISP_GET_OUTPUT_PARAM, &stOutputParam);
    memcpy(pstOutPortParam, &stOutputParam.stOutputParam, sizeof(MI_ISP_OutPortParam_t));

    return s32Ret;
}

MI_S32 MI_ISP_EnableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_ISP_ENABLE_OUTPUT_PORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_ISP_DisableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_ISP_DISABLE_OUTPUT_PORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_ISP_Alloc_IQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_S32 s32Ret;
    MI_ISP_AllocIQApiData_t stIQapiData;

    stIQapiData.u32Size = u32Size;
    stIQapiData.pUserVirAddr = NULL;
    s32Ret = MI_SYSCALL(MI_ISP_ALLOC_IQDATA_BUFF, &stIQapiData);
    *pUserVirAddr = stIQapiData.pUserVirAddr;

    return s32Ret;
}

MI_S32 MI_ISP_Free_IQDataBuf(void *pUserBuf)
{
    MI_S32 s32Ret;
    MI_ISP_FreeIQApiData_t stFreeIqApiData;

    stFreeIqApiData.pUserVirAddr = pUserBuf;
    s32Ret = MI_SYSCALL(MI_ISP_FREE_IQDATA_BUFF, &stFreeIqApiData);

    return s32Ret;
}

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stSetIQApiData;

    memcpy(&stSetIQApiData.stIQApiDataHeader, pstIspDataHeader, sizeof(MI_ISP_IQApiHeader_t));
    stSetIQApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_ISP_SET_IQAPI_DATA, &stSetIQApiData);

    return s32Ret;
}

MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stGetIspApiData;

    memcpy(&stGetIspApiData.stIQApiDataHeader, pstIspDataHeader, sizeof(MI_ISP_IQApiHeader_t));
    stGetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_ISP_GET_IQAPI_DATA, &stGetIspApiData);

    return s32Ret;
}

MI_S32 MI_ISP_CallBackTask_Register(MI_ISP_DEV DevId, MI_ISP_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret = MI_ERR_ISP_BUSY;

    printf("[%s] kernel mode support\n", __FUNCTION__);

    return s32Ret;
}

MI_S32 MI_ISP_CallBackTask_Unregister(MI_ISP_DEV DevId, MI_ISP_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret = MI_ERR_ISP_BUSY;

    printf("[%s] kernel mode support\n", __FUNCTION__);

    return s32Ret;
}

MI_S32 MI_ISP_SkipFrame(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret;
    MI_ISP_SkipFrame_t stSkipFrame;

    stSkipFrame.DevId = DevId;
    stSkipFrame.ChnId = ChnId;
    stSkipFrame.u32SkipFrameNum = u32FrameNum;
    s32Ret = MI_SYSCALL(MI_ISP_SKIP_FRAME, &stSkipFrame);

    return s32Ret;
}

MI_S32 MI_ISP_LoadPortZoomTable(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomTable_t *pZoomTable)
{
    MI_S32 s32Ret;
    MI_ISP_LoadZoomTable_t stLoadZoomTable;

    stLoadZoomTable.DevId = DevId;
    stLoadZoomTable.ChnId = ChnId;
    stLoadZoomTable.u32EntryNum = pZoomTable->u32EntryNum;
    stLoadZoomTable.pVirTableAddr = pZoomTable->pVirTableAddr;
    s32Ret = MI_SYSCALL(MI_ISP_LOAD_PORT_ZOOMTABLE, &stLoadZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_StartPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t stStartZoomTable;

    stStartZoomTable.DevId = DevId;
    stStartZoomTable.ChnId = ChnId;
    memcpy(&stStartZoomTable.stZoomAttr, pstZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    s32Ret = MI_SYSCALL(MI_ISP_START_PORT_ZOOM, &stStartZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_StopPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stStopZoomTable;

    stStopZoomTable.DevId = DevId;
    stStopZoomTable.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_STOP_PORT_ZOOM, &stStopZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_GetPortCurZoomAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t stGetPortZoomAttr;

    stGetPortZoomAttr.DevId = DevId;
    stGetPortZoomAttr.ChnId = ChnId;
    stGetPortZoomAttr.stZoomAttr.u32FromEntryIndex = 0;
    s32Ret = MI_SYSCALL(MI_ISP_GET_CUR_ZOOMATTR, &stGetPortZoomAttr);
    memcpy(pstZoomAttr, &stGetPortZoomAttr.stZoomAttr, sizeof(MI_ISP_ZoomAttr_t));

    return s32Ret;
}

MI_S32 MI_ISP_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSubChnId_t stSubChnId;

    stSubChnId.DevId = DevId;
    stSubChnId.ChnId = MainChnId;
    stSubChnId.u32SensorBindId = eSensorBindId;
    stSubChnId.u32SubChnId = 0;
    s32Ret = MI_SYSCALL(MI_ISP_GET_SUBCHNID, &stSubChnId);
    if (s32Ret == MI_SUCCESS)
        *pu32SubChnId = stSubChnId.u32SubChnId;

    return s32Ret;
}

MI_S32 MI_ISP_GetAllSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_U32 *pu32SubChnNum, MI_U32 *pau32SubChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlAllSubChnId_t stAllSubChnId;

    memset(&stAllSubChnId, 0, sizeof(stAllSubChnId));
    stAllSubChnId.DevId = DevId;
    stAllSubChnId.ChnId = MainChnId;
    stAllSubChnId.u32SubChnNum = (*pu32SubChnNum > 32) ? 32 : *pu32SubChnNum;
    s32Ret = MI_SYSCALL(MI_ISP_GET_ALL_SUBCHNID, &stAllSubChnId);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32SubChnNum = stAllSubChnId.u32SubChnNum;
        memcpy(pau32SubChnId, stAllSubChnId.au32SubChnId, stAllSubChnId.u32SubChnNum * sizeof(MI_U32));
    }

    return s32Ret;
}

MI_S32 MI_ISP_SetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e eOverlap)
{
    MI_ISP_IoctlOverlapAttr_t stOverlapAttr;

    stOverlapAttr.DevId = DevId;
    stOverlapAttr.ChnId = ChnId;
    stOverlapAttr.eOverlap = eOverlap;

    return MI_SYSCALL(MI_ISP_SET_OVERLAP_ATTR, &stOverlapAttr);
}

MI_S32 MI_ISP_GetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e *peOverlap)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlOverlapAttr_t stOverlapAttr;

    stOverlapAttr.DevId = DevId;
    stOverlapAttr.ChnId = ChnId;
    stOverlapAttr.eOverlap = E_MI_ISP_OVERLAP_NONE;
    s32Ret = MI_SYSCALL(MI_ISP_GET_OVERLAP_ATTR, &stOverlapAttr);
    *peOverlap = (MI_ISP_Overlap_e)stOverlapAttr.eOverlap;

    return s32Ret;
}
