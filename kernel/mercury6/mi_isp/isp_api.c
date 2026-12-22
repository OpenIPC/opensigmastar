#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "isp_ioctl.h"

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

#define MI_SYSCALL(request, arg)                                              \
    ({                                                                        \
        MI_S32 _rval;                                                         \
        MI_DEVICE_Context_t _env;                                             \
        MI_DEVICE_WrapperFunction_t _func;                                    \
        memset(&_env, 0, sizeof(_env));                                       \
        _func = MI_DEVICE_WrapperFunction(request);                           \
        _rval = _func(&_env, arg);                                            \
        if (_env.pstMutex)                                                    \
            CamOsMutexUnlock(_env.pstMutex);                                  \
        _rval;                                                                \
    })

static MI_ISP_IoctlModuleInfo_t g_stIspModuleInfo;

inline MI_S32 MI_ISP_CreateDevice(MI_ISP_DEV DevId, MI_ISP_DevAttr_t *pstDevAttr)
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
EXPORT_SYMBOL(MI_ISP_CreateDevice);

inline MI_S32 MI_ISP_DestoryDevice(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_ISP_DESTROY_DEVICE, &DevId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stIspModuleInfo.u16DevUseCnt--;
    }

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_DestoryDevice);

MI_S32 MI_ISP_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnAttr_t stIspCreateChn;

    stIspCreateChn.DevId = DevId;
    stIspCreateChn.ChnId = ChnId;
    memcpy(&stIspCreateChn.stChAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_ISP_CREATE_CHANNEL, &stIspCreateChn);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_CreateChannel);

MI_S32 MI_ISP_DestroyChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_DESTROY_CHANNEL, &stDevChnId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_DestroyChannel);

MI_S32 MI_ISP_SetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    stIspInputCrop.stCropInfo = *pstCropInfo;
    s32Ret = MI_SYSCALL(MI_ISP_SET_INPUT_CROP, &stIspInputCrop);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_SetInputPortCrop);

MI_S32 MI_ISP_GetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    memset(&stIspInputCrop, 0, sizeof(stIspInputCrop));
    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_GET_INPUT_CROP, &stIspInputCrop);
    *pstCropInfo = stIspInputCrop.stCropInfo;

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_GetInputPortCrop);

MI_S32 MI_ISP_SetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    memcpy(&stChnParam.stChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_SET_CHANNEL_PARAM, &stChnParam);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_SetChnParam);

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
EXPORT_SYMBOL(MI_ISP_GetChnParam);

MI_S32 MI_ISP_StartChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_START_CHANNEL, &stDevChnId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_StartChannel);

MI_S32 MI_ISP_StopChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_STOP_CHANNEL, &stDevChnId);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_StopChannel);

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
EXPORT_SYMBOL(MI_ISP_SetOutputPortParam);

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
EXPORT_SYMBOL(MI_ISP_GetOutputPortParam);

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
EXPORT_SYMBOL(MI_ISP_EnableOutputPort);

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
EXPORT_SYMBOL(MI_ISP_DisableOutputPort);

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
EXPORT_SYMBOL(MI_ISP_Alloc_IQDataBuf);

MI_S32 MI_ISP_Free_IQDataBuf(void *pUserBuf)
{
    MI_S32 s32Ret;
    MI_ISP_FreeIQApiData_t stFreeIqApiData;

    stFreeIqApiData.pUserVirAddr = pUserBuf;
    s32Ret = MI_SYSCALL(MI_ISP_FREE_IQDATA_BUFF, &stFreeIqApiData);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_Free_IQDataBuf);

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stSetIQApiData;

    memcpy(&stSetIQApiData.stIQApiDataHeader, pstIspDataHeader, sizeof(MI_ISP_IQApiHeader_t));
    stSetIQApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_ISP_SET_IQAPI_DATA, &stSetIQApiData);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_SetIQApiData);

MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stGetIspApiData;

    memcpy(&stGetIspApiData.stIQApiDataHeader, pstIspDataHeader, sizeof(MI_ISP_IQApiHeader_t));
    stGetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_ISP_GET_IQAPI_DATA, &stGetIspApiData);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_GetIQApiData);

MI_S32 MI_ISP_CallBackTask_Register(MI_ISP_DEV DevId, MI_ISP_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret;
    MI_ISP_CallBackRegister_t stCBRegister;

    memset(&stCBRegister, 0, sizeof(stCBRegister));
    stCBRegister.DevId = DevId;
    memcpy(&stCBRegister.stCBParam, pstCallBackParam, sizeof(MI_ISP_CallBackParam_t));
    s32Ret = MI_SYSCALL(MI_ISP_CALLBACK_REGISTER, &stCBRegister);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_CallBackTask_Register);

MI_S32 MI_ISP_CallBackTask_Unregister(MI_ISP_DEV DevId, MI_ISP_CallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret;
    MI_ISP_CallBackRegister_t stCBRegister;

    memset(&stCBRegister, 0, sizeof(stCBRegister));
    stCBRegister.DevId = DevId;
    memcpy(&stCBRegister.stCBParam, pstCallBackParam, sizeof(MI_ISP_CallBackParam_t));
    s32Ret = MI_SYSCALL(MI_ISP_CALLBACK_UNREGISTER, &stCBRegister);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_CallBackTask_Unregister);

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
EXPORT_SYMBOL(MI_ISP_SkipFrame);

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
EXPORT_SYMBOL(MI_ISP_LoadPortZoomTable);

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
EXPORT_SYMBOL(MI_ISP_StartPortZoom);

MI_S32 MI_ISP_StopPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stStopZoomTable;

    stStopZoomTable.DevId = DevId;
    stStopZoomTable.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_ISP_STOP_PORT_ZOOM, &stStopZoomTable);

    return s32Ret;
}
EXPORT_SYMBOL(MI_ISP_StopPortZoom);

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
EXPORT_SYMBOL(MI_ISP_GetPortCurZoomAttr);

inline MI_S32 MI_ISP_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId)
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
EXPORT_SYMBOL(MI_ISP_GetSubChnId);

inline MI_S32 MI_ISP_GetAllSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_U32 *pu32SubChnNum, MI_U32 *pau32SubChnId)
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
EXPORT_SYMBOL(MI_ISP_GetAllSubChnId);

inline MI_S32 MI_ISP_SetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e eOverlap)
{
    MI_ISP_IoctlOverlapAttr_t stOverlapAttr;

    stOverlapAttr.DevId = DevId;
    stOverlapAttr.ChnId = ChnId;
    stOverlapAttr.eOverlap = eOverlap;

    return MI_SYSCALL(MI_ISP_SET_OVERLAP_ATTR, &stOverlapAttr);
}
EXPORT_SYMBOL(MI_ISP_SetChnOverlapAttr);

inline MI_S32 MI_ISP_GetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e *peOverlap)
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
EXPORT_SYMBOL(MI_ISP_GetChnOverlapAttr);
