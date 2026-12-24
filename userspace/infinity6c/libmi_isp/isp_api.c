#define MI_MODULE_NAME "isp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "isp_ioctl.h"
#include "mi_syscall.h"
#include "mi_isp_cus3a_api.h"

#define MI_ISP_CREATE_DEVICE       _IOW('i', 0, MI_ISP_IoctlDevAttr_t)
#define MI_ISP_DESTROY_DEVICE      _IOW('i', 1, MI_ISP_DEV)
#define MI_ISP_CREATE_CHANNEL      _IOW('i', 2, MI_ISP_IoctlChnAttr_t)
#define MI_ISP_DESTROY_CHANNEL     _IOW('i', 3, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_SET_INPUT_CROP      _IOW('i', 4, MI_ISP_IoctlInputPortCrop_t)
#define MI_ISP_GET_INPUT_CROP      _IOWR('i', 5, MI_ISP_IoctlInputPortCrop_t)
#define MI_ISP_SET_CHANNEL_PARAM   _IOW('i', 6, MI_ISP_IoctlChnParam_t)
#define MI_ISP_GET_CHANNEL_PARAM   _IOWR('i', 7, MI_ISP_IoctlChnParam_t)
#define MI_ISP_GET_SUBCHNID        _IOWR('i', 8, MI_ISP_GetSubChnId_t)
#define MI_ISP_START_CHANNEL       _IOW('i', 9, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_STOP_CHANNEL        _IOW('i', 10, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_SET_OUTPUT_PARAM    _IOW('i', 11, MI_ISP_IoctlSetOutputPortParam_t)
#define MI_ISP_GET_OUTPUT_PARAM    _IOWR('i', 12, MI_ISP_IoctlSetOutputPortParam_t)
#define MI_ISP_ENABLE_OUTPUT_PORT  _IOW('i', 13, MI_ISP_DevChnPortId_t)
#define MI_ISP_DISABLE_OUTPUT_PORT _IOW('i', 14, MI_ISP_DevChnPortId_t)
#define MI_ISP_ALLOC_IQDATA_BUFF   _IOWR('i', 15, MI_ISP_AllocIQApiData_t)
#define MI_ISP_FREE_IQDATA_BUFF    _IOW('i', 16, MI_ISP_AllocIQApiData_t)
#define MI_ISP_SET_IQAPI_DATA      _IOW('i', 17, MI_ISP_IoctlIQApiData_t)
#define MI_ISP_GET_IQAPI_DATA      _IOW('i', 18, MI_ISP_IoctlIQApiData_t)
#define MI_ISP_SKIP_FRAME          _IOW('i', 21, MI_ISP_SkipFrame_t)
#define MI_ISP_LOAD_PORT_ZOOMTABLE _IOW('i', 22, MI_ISP_LoadZoomTable_t)
#define MI_ISP_START_PORT_ZOOM     _IOW('i', 23, MI_ISP_ZoomTableAttr_t)
#define MI_ISP_STOP_PORT_ZOOM      _IOW('i', 24, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_GET_CUR_ZOOMATTR    _IOWR('i', 25, MI_ISP_ZoomTableAttr_t)
#define MI_ISP_SET_SUBCHN_PARAM    _IOW('i', 30, MI_ISP_IoctlSubChnParam_t)
#define MI_ISP_GET_SUBCHN_PARAM    _IOWR('i', 31, MI_ISP_IoctlSubChnParam_t)
#define MI_ISP_GET_ALL_SUBCHNID    _IOWR('i', 35, MI_ISP_IoctlGetAllSubChnId_t)

typedef struct MI_ISP_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
} MI_ISP_IoctlModuleInfo_t;

typedef struct MI_ISP_IoctlGetAllSubDevId_s
{
    MI_ISP_DEV DevId;
    MI_U32 u32MultiDevNum;
    MI_U32 au32SubDevId[5];
} MI_ISP_IoctlGetAllSubDevId_t;

MI_MODULE_DEFINE()

static MI_ISP_IoctlModuleInfo_t g_stIspModuleInfo;

MI_S32 MI_ISP_CreateDevice(MI_ISP_DEV DevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevAttr_t stIspCreateDev;

    stIspCreateDev.DevId = DevId;
    stIspCreateDev.stDevAttr = *pstDevAttr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CREATE_DEVICE, &stIspCreateDev);
    if (s32Ret == MI_SUCCESS)
    {
        g_stIspModuleInfo.u16DevUseCnt++;
    }

    return s32Ret;
}

MI_S32 MI_ISP_DestoryDevice(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_DEVICE, &DevId);
    if (s32Ret == MI_SUCCESS)
    {
        g_stIspModuleInfo.u16DevUseCnt--;
    }

    if (g_stIspModuleInfo.u16DevUseCnt == 0)
    {
        MI_S32 s32CloseRet = MI_SYSCALL_CLOSE();

        if (s32Ret == MI_SUCCESS)
            s32Ret = s32CloseRet;
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_EnableCus3A(MI_U32 DevId, MI_U32 ChnId, MI_BOOL bEnable)
{
    MI_S32 s32Ret;
    MI_U32 u32SubChnIdex;
    MI_ISP_IoctlGetAllSubChnId_t stIspAllSubChnId;

    memset(&stIspAllSubChnId, 0, sizeof(MI_ISP_IoctlGetAllSubChnId_t));
    stIspAllSubChnId.DevId = DevId;
    stIspAllSubChnId.ChnId = ChnId;
    stIspAllSubChnId.u32SubChnNum = 8;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_ALL_SUBCHNID, &stIspAllSubChnId);
    if (s32Ret == MI_SUCCESS)
    {
        for (u32SubChnIdex = 0; u32SubChnIdex < stIspAllSubChnId.u32SubChnNum; u32SubChnIdex++)
        {
            if (bEnable)
                MI_ISP_EnableUserspace3A(DevId, stIspAllSubChnId.au32SubChnId[u32SubChnIdex]);
            else
                MI_ISP_DisableUserspace3A(DevId, stIspAllSubChnId.au32SubChnId[u32SubChnIdex]);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnAttr_t stIspCreateChn;

    stIspCreateChn.DevId = DevId;
    stIspCreateChn.ChnId = ChnId;
    memcpy(&stIspCreateChn.stChAttr, pstChAttr, sizeof(stIspCreateChn.stChAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CREATE_CHANNEL, &stIspCreateChn);
    if (s32Ret == MI_SUCCESS)
        _MI_ISP_EnableCus3A(0, ChnId, TRUE);

    return s32Ret;
}

MI_S32 MI_ISP_DestroyChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;
    MI_ISP_IoctlGetAllSubDevId_t stIspAllSubDevId;

    memset(&stIspAllSubDevId, 0, sizeof(stIspAllSubDevId));
    stIspAllSubDevId.DevId = DevId;
    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;

    _MI_ISP_EnableCus3A(0, ChnId, FALSE);
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_SetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    memcpy(&stIspInputCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_INPUT_CROP, &stIspInputCrop);

    return s32Ret;
}

MI_S32 MI_ISP_GetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    memset(&stIspInputCrop, 0, sizeof(stIspInputCrop));
    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_INPUT_CROP, &stIspInputCrop);
    memcpy(pstCropInfo, &stIspInputCrop.stCropInfo, sizeof(MI_SYS_WindowRect_t));

    return s32Ret;
}

MI_S32 MI_ISP_SetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    memcpy(&stChnParam.stChnParam, pstChnParam, sizeof(stChnParam.stChnParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_CHANNEL_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    memset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_CHANNEL_PARAM, &stChnParam);
    memcpy(pstChnParam, &stChnParam.stChnParam, sizeof(stChnParam.stChnParam));

    return s32Ret;
}

MI_S32 MI_ISP_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId,
                          MI_U32 *pu32SubChnId)
{
    MI_S32 s32Ret;
    MI_ISP_GetSubChnId_t stGetSubChnId;

    stGetSubChnId.DevId = DevId;
    stGetSubChnId.MainChnId = MainChnId;
    stGetSubChnId.eSensorBindId = eSensorBindId;
    stGetSubChnId.u32SubChnId = 0;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_SUBCHNID, &stGetSubChnId);
    if (s32Ret == MI_SUCCESS)
        *pu32SubChnId = stGetSubChnId.u32SubChnId;

    return s32Ret;
}

MI_S32 MI_ISP_SetSubChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_SUB_CHANNEL SubChnId,
                             MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSubChnParam_t stChnParam;

    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    stChnParam.SubChnId = SubChnId;
    memcpy(&stChnParam.stChnParam, pstChnParam, sizeof(stChnParam.stChnParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_SUBCHN_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetSubChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_SUB_CHANNEL SubChnId,
                             MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSubChnParam_t stChnParam;

    memset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    stChnParam.SubChnId = SubChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_SUBCHN_PARAM, &stChnParam);
    memcpy(pstChnParam, &stChnParam.stChnParam, sizeof(stChnParam.stChnParam));

    return s32Ret;
}

MI_S32 MI_ISP_StartChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_START_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_StopChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_STOP_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_SetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId,
                                 MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t stOutputParam;

    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    memcpy(&stOutputParam.stOutputParam, pstOutPortParam, sizeof(stOutputParam.stOutputParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_OUTPUT_PARAM, &stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId,
                                 MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t stOutputParam;

    memset(&stOutputParam, 0, sizeof(stOutputParam));
    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_OUTPUT_PARAM, &stOutputParam);
    memcpy(pstOutPortParam, &stOutputParam.stOutputParam, sizeof(stOutputParam.stOutputParam));

    return s32Ret;
}

MI_S32 MI_ISP_EnableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_ENABLE_OUTPUT_PORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_ISP_DisableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t stDevChnPortId;

    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DISABLE_OUTPUT_PORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_ISP_Alloc_IQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_S32 s32Ret;
    MI_ISP_AllocIQApiData_t stIQapiData;

    stIQapiData.u32Size = u32Size;
    stIQapiData.pUserVirAddr = NULL;
    s32Ret = MI_SYSCALL(0, MI_ISP_ALLOC_IQDATA_BUFF, &stIQapiData);
    *pUserVirAddr = stIQapiData.pUserVirAddr;

    return s32Ret;
}

MI_S32 MI_ISP_Free_IQDataBuf(void *pUserBuf)
{
    MI_S32 s32Ret;
    MI_ISP_FreeIQApiData_t astFreeIqApiData[2] = {{pUserBuf}};

    s32Ret = MI_SYSCALL(0, MI_ISP_FREE_IQDATA_BUFF, &astFreeIqApiData);

    return s32Ret;
}

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stSetIQApiData;

    stSetIQApiData.stIQApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stSetIQApiData.stIQApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stSetIQApiData.stIQApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stSetIQApiData.stIQApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stSetIQApiData.stIQApiDataHeader.u32DevId = pstIspDataHeader->u32DevId;
    stSetIQApiData.stIQApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stSetIQApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_SOC_ID(pstIspDataHeader->u32DevId), MI_ISP_SET_IQAPI_DATA, &stSetIQApiData);

    return s32Ret;
}

MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stGetIspApiData;

    stGetIspApiData.stIQApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stGetIspApiData.stIQApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stGetIspApiData.stIQApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stGetIspApiData.stIQApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stGetIspApiData.stIQApiDataHeader.u32DevId = pstIspDataHeader->u32DevId;
    stGetIspApiData.stIQApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stGetIspApiData.pVirData = pVirData;
    s32Ret = MI_SYSCALL(MI_SOC_ID(pstIspDataHeader->u32DevId), MI_ISP_GET_IQAPI_DATA, &stGetIspApiData);

    return s32Ret;
}

MI_S32 MI_ISP_SkipFrame(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret;
    MI_ISP_SkipFrame_t stSkipFrame;

    stSkipFrame.DevId = DevId;
    stSkipFrame.ChnId = ChnId;
    stSkipFrame.u32SkipFrameNum = u32FrameNum;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SKIP_FRAME, &stSkipFrame);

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
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_LOAD_PORT_ZOOMTABLE, &stLoadZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_StartPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t stStartZoomTable;

    stStartZoomTable.DevId = DevId;
    stStartZoomTable.ChnId = ChnId;
    memcpy(&stStartZoomTable.stZoomAttr, pstZoomAttr, sizeof(stStartZoomTable.stZoomAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_START_PORT_ZOOM, &stStartZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_StopPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stStopZoomTable;

    stStopZoomTable.DevId = DevId;
    stStopZoomTable.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_STOP_PORT_ZOOM, &stStopZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_GetPortCurZoomAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t stGetPortZoomAttr;

    stGetPortZoomAttr.DevId = DevId;
    stGetPortZoomAttr.ChnId = ChnId;
    stGetPortZoomAttr.stZoomAttr.u32FromEntryIndex = 0;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_CUR_ZOOMATTR, &stGetPortZoomAttr);
    memcpy(pstZoomAttr, &stGetPortZoomAttr.stZoomAttr, sizeof(stGetPortZoomAttr.stZoomAttr));

    return s32Ret;
}

MI_S32 MI_ISP_SetCustSegAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_CustSegAttr_t *pstCustSegAttr)
{
    return MI_ERR_ISP_BUSY;
}

MI_S32 MI_ISP_GetCustSegAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_CustSegAttr_t *pstCustSegAttr)
{
    return MI_ERR_ISP_BUSY;
}

MI_S32 MI_ISP_GetCustSegBuf(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_BUF_HANDLE *pBufHandle,
                            MI_SYS_BufInfo_t *pstInputBufInfo, MI_SYS_BufInfo_t *pstOutputBufInfo, MI_S32 s32MilliSec)
{
    return MI_ERR_ISP_BUSY;
}

MI_S32 MI_ISP_PutCustSegBuf(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_BUF_HANDLE bufHandle)
{
    return MI_ERR_ISP_BUSY;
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

MI_S32 MI_ISP_SetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e eOverlap)
{
    return MI_ERR_ISP_BUSY;
}

MI_S32 MI_ISP_GetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e *peOverlap)
{
    return MI_ERR_ISP_BUSY;
}
