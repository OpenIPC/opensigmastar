#include "isp_api_ioctl.h"
#include "mi_print.h"
#include "mi_sys.h"
#include "mi_sys_env.h"
#include "mi_ipu.h"
#include "cus3a_os.h"
#include "mi_isp_cus3a_api.h"
#include "isp_cus3a_if.h"

#define MI_ISP_AI_MAX_CHN      8
#define MI_ISP_AI_MAX_TENSOR   60
#define MI_ISP_AI_CORE_MASK    IPU_DEV_0
#define MI_ISP_AI_VAR_GROUP    0x56474E04
#define MI_ISP_AI_DESC_AIISP   2
#define MI_ISP_AI_DESC_NORMAL  0
#define MI_ISP_AI_DESC_ISO     1

#define DBG_EXIT()                                                          \
    do                                                                      \
    {                                                                       \
        if (_MI_PRINT_GetDebugLevel(&stDeviceAttr) >= MI_DBG_API)           \
        {                                                                   \
            printf(ASCII_COLOR_BLUE "<<<%s[%d] \n", __FUNCTION__, __LINE__); \
            printf("\n");                                                   \
            printf(ASCII_COLOR_END);                                        \
        }                                                                   \
    } while (0)

typedef struct MI_IPU_SubNet_ChannelDesc_s
{
    MI_U32 u32Type;
    MI_U32 u32SubType;
    MI_U32 u32Size;
    void **ppData;
    MI_U32 au32Reserve[4];
} MI_IPU_SubNet_ChannelDesc_t;

MI_S32 MI_IPU_GetChannelDesc(MI_IPU_CHN u32ChnId, MI_IPU_SubNet_ChannelDesc_t *pstDesc);
MI_S32 MI_ISP_UnloadAiBnrModel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32ModelId);

typedef struct MI_ISP_AiModelInfo_s
{
    struct CamOsListHead_t modelList;
    MI_U32                 modelId;
    MI_U32                 modelDesc[3];
    MI_BOOL                onOff;
} MI_ISP_AiModelInfo_t;

static MI_ISP_AiModelInfo_t g_aiModelList[MI_ISP_AI_MAX_CHN];

MI_MODULE_DEFINE()

MI_S32 MI_ISP_CreateDevice(MI_ISP_DEV DevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_S32                s32Ret;
    MI_S32                s32IpuRet;
    MI_ISP_IoctlDevAttr_t stIspCreateDev;
    MI_SYS_RunEnv_e       eRunEnv;
    MI_IPU_DevAttr_t      stDevAttr = {0};

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    stDevAttr.u32CoreMask = MI_ISP_AI_CORE_MASK;
    s32IpuRet             = MI_IPU_CreateDevice(&stDevAttr, NULL, NULL, 0);

    CamOsMemset(&stIspCreateDev, 0, sizeof(stIspCreateDev));
    stIspCreateDev.DevId = DevId;
    CamOsMemcpy(&stIspCreateDev.stDevAttr, pstDevAttr, sizeof(MI_ISP_DevAttr_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CREATE_DEVICE, &stIspCreateDev);
    if (s32Ret != MI_SUCCESS)
        goto DESTROY_IPU;

    if (eRunEnv == E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
        s32Ret = CUS3A_Init(DevId);
    else
        s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_INIT, &DevId);
    if (s32Ret == MI_SUCCESS)
        return MI_SUCCESS;

    MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_DEVICE, &DevId);
DESTROY_IPU:
    if (s32IpuRet == MI_SUCCESS)
        MI_IPU_DestroyDeviceExt(&stDevAttr);

    return s32Ret;
}

MI_S32 MI_ISP_DestoryDevice(MI_ISP_DEV DevId)
{
    MI_S32           s32Ret;
    MI_SYS_RunEnv_e  eRunEnv;
    MI_IPU_DevAttr_t stDevAttr = {0};

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    if (eRunEnv == E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
        CUS3A_Release(DevId);
    else
        MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_RELEASE, &DevId);

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_DEVICE, &DevId);

    stDevAttr.u32CoreMask = MI_ISP_AI_CORE_MASK;
    MI_IPU_DestroyDeviceExt(&stDevAttr);

    return s32Ret;
}

static MI_S32 _MI_ISP_EnableCus3A(MI_U32 DevId, MI_U32 ChnId, MI_BOOL bEnable)
{
    MI_S32                       s32Ret;
    MI_U32                       u32SubChnIdex;
    MI_ISP_IoctlGetAllMhalChnId_t stIspAllMhalChnId;

    CamOsMemset(&stIspAllMhalChnId, 0, sizeof(stIspAllMhalChnId));
    stIspAllMhalChnId.DevId         = DevId;
    stIspAllMhalChnId.ChnId         = ChnId;
    stIspAllMhalChnId.u32MhalChnNum = sizeof(stIspAllMhalChnId.au32MhalChnId) / sizeof(MI_U32);
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_ALL_MHALCHNID, &stIspAllMhalChnId);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (stIspAllMhalChnId.u32MhalChnNum > sizeof(stIspAllMhalChnId.au32MhalChnId) / sizeof(MI_U32))
        stIspAllMhalChnId.u32MhalChnNum = sizeof(stIspAllMhalChnId.au32MhalChnId) / sizeof(MI_U32);

    for (u32SubChnIdex = 0; u32SubChnIdex < stIspAllMhalChnId.u32MhalChnNum; u32SubChnIdex++)
    {
        if (bEnable)
            MI_ISP_EnableUserspace3A(DevId, stIspAllMhalChnId.au32MhalChnId[u32SubChnIdex]);
        else
            MI_ISP_DisableUserspace3A(DevId, stIspAllMhalChnId.au32MhalChnId[u32SubChnIdex]);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_S32                s32Ret;
    MI_ISP_IoctlChnAttr_t stIspCreateChn;
    Cus3AEnable_t         stEnable = {TRUE, TRUE, TRUE};

    CamOsMemset(&stIspCreateChn, 0, sizeof(stIspCreateChn));
    stIspCreateChn.DevId = DevId;
    stIspCreateChn.ChnId = ChnId;
    CamOsMemcpy(&stIspCreateChn.stChAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));

    s32Ret = MI_ISP_CUS3A_Enable(DevId, ChnId, &stEnable);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CREATE_CHANNEL, &stIspCreateChn);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    _MI_ISP_EnableCus3A(0, ChnId, TRUE);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DestroyChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_ISP_IoctlDevChnId_t stDevChnId;

    CamOsMemset(&stDevChnId, 0, sizeof(stDevChnId));
    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    _MI_ISP_EnableCus3A(0, ChnId, FALSE);

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_CHANNEL, &stDevChnId);
}

MI_S32 MI_ISP_SetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    CamOsMemset(&stIspInputCrop, 0, sizeof(stIspInputCrop));
    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    CamOsMemcpy(&stIspInputCrop.stCropInfo, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_INPUT_CROP, &stIspInputCrop);

    return s32Ret;
}

MI_S32 MI_ISP_GetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlInputPortCrop_t stIspInputCrop;

    CamOsMemset(&stIspInputCrop, 0, sizeof(stIspInputCrop));
    stIspInputCrop.DevId = DevId;
    stIspInputCrop.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_INPUT_CROP, &stIspInputCrop);
    CamOsMemcpy(pstCropInfo, &stIspInputCrop.stCropInfo, sizeof(MI_SYS_WindowRect_t));

    return s32Ret;
}

static void _MI_ISP_FixHdrParam(MI_ISP_ChnParam_t *pstChnParam)
{
    if (pstChnParam->eHDRType != E_MI_ISP_HDR_TYPE_OFF && pstChnParam->eHDRType != E_MI_ISP_HDR_TYPE_COMP
        && pstChnParam->eHDRFusionType == E_MI_ISP_HDR_FUSION_TYPE_NONE && pstChnParam->u16HDRExposureMask == 0)
    {
        pstChnParam->eHDRFusionType = E_MI_ISP_HDR_FUSION_TYPE_2TO1;
        pstChnParam->u16HDRExposureMask = 5;
    }
}

MI_S32 MI_ISP_SetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    CamOsMemset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    CamOsMemcpy(&stChnParam.stChnParam, pstChnParam, sizeof(stChnParam.stChnParam));
    _MI_ISP_FixHdrParam(&stChnParam.stChnParam);
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_CHANNEL_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnParam_t stChnParam;

    CamOsMemset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_CHANNEL_PARAM, &stChnParam);
    CamOsMemcpy(pstChnParam, &stChnParam.stChnParam, sizeof(stChnParam.stChnParam));

    return s32Ret;
}

MI_S32 MI_ISP_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId,
                          MI_U32 *pu32SubChnId)
{
    MI_S32 s32Ret;
    MI_ISP_GetSubChnId_t stGetSubChnId;

    CamOsMemset(&stGetSubChnId, 0, sizeof(stGetSubChnId));
    stGetSubChnId.DevId = DevId;
    stGetSubChnId.MainChnId = MainChnId;
    stGetSubChnId.eSensorBindId = eSensorBindId;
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

    CamOsMemset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    stChnParam.SubChnId = SubChnId;
    CamOsMemcpy(&stChnParam.stChnParam, pstChnParam, sizeof(stChnParam.stChnParam));
    _MI_ISP_FixHdrParam(&stChnParam.stChnParam);
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_SUBCHN_PARAM, &stChnParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetSubChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_SUB_CHANNEL SubChnId,
                             MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSubChnParam_t stChnParam;

    CamOsMemset(&stChnParam, 0, sizeof(stChnParam));
    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    stChnParam.SubChnId = SubChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_SUBCHN_PARAM, &stChnParam);
    CamOsMemcpy(pstChnParam, &stChnParam.stChnParam, sizeof(stChnParam.stChnParam));

    return s32Ret;
}

MI_S32 MI_ISP_StartChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    CamOsMemset(&stDevChnId, 0, sizeof(stDevChnId));
    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_START_CHANNEL, &stDevChnId);

    return s32Ret;
}

MI_S32 MI_ISP_StopChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stDevChnId;

    CamOsMemset(&stDevChnId, 0, sizeof(stDevChnId));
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

    CamOsMemset(&stOutputParam, 0, sizeof(stOutputParam));
    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    CamOsMemcpy(&stOutputParam.stOutputParam, pstOutPortParam, sizeof(stOutputParam.stOutputParam));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_OUTPUT_PARAM, &stOutputParam);

    return s32Ret;
}

MI_S32 MI_ISP_GetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId,
                                 MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlSetOutputPortParam_t stOutputParam;

    CamOsMemset(&stOutputParam, 0, sizeof(stOutputParam));
    stOutputParam.stDevChnPortId.DevId = DevId;
    stOutputParam.stDevChnPortId.ChnId = ChnId;
    stOutputParam.stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_OUTPUT_PARAM, &stOutputParam);
    CamOsMemcpy(pstOutPortParam, &stOutputParam.stOutputParam, sizeof(stOutputParam.stOutputParam));

    return s32Ret;
}

MI_S32 MI_ISP_EnableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT PortId)
{
    MI_S32 s32Ret;
    MI_ISP_DevChnPortId_t stDevChnPortId;

    CamOsMemset(&stDevChnPortId, 0, sizeof(stDevChnPortId));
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

    CamOsMemset(&stDevChnPortId, 0, sizeof(stDevChnPortId));
    stDevChnPortId.DevId = DevId;
    stDevChnPortId.ChnId = ChnId;
    stDevChnPortId.PortId = PortId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DISABLE_OUTPUT_PORT, &stDevChnPortId);

    return s32Ret;
}

MI_S32 MI_ISP_SetLdcAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_LdcAttr_t *pstLdcAttr)
{
    MI_ISP_IoctlChnLdcAttr_t stLdcAttr;

    CamOsMemset(&stLdcAttr, 0, sizeof(stLdcAttr));
    stLdcAttr.DevId = DevId;
    stLdcAttr.ChnId = ChnId;
    CamOsMemcpy(&stLdcAttr.stLdcAttr, pstLdcAttr, sizeof(stLdcAttr.stLdcAttr));

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_LDC_ATTR, &stLdcAttr);
}

MI_S32 MI_ISP_Alloc_IQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_S32 s32Ret;
    MI_ISP_AllocIQApiData_t stIQapiData;

    CamOsMemset(&stIQapiData, 0, sizeof(stIQapiData));
    stIQapiData.u32Size = u32Size;
    s32Ret = MI_SYSCALL(0, MI_ISP_ALLOC_IQDATA_BUFF, &stIQapiData);
    *pUserVirAddr = (void *)(MI_VIRT)stIQapiData.p64UserVirAddr;

    return s32Ret;
}

MI_S32 MI_ISP_Free_IQDataBuf(void *pUserBuf)
{
    MI_S32 s32Ret;
    MI_ISP_FreeIQApiData_t astFreeIqApiData[2] = {{(MI_VIRT)pUserBuf}};

    s32Ret = MI_SYSCALL(0, MI_ISP_FREE_IQDATA_BUFF, &astFreeIqApiData);

    return s32Ret;
}

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stSetIQApiData;

    CamOsMemset(&stSetIQApiData, 0, sizeof(stSetIQApiData));
    stSetIQApiData.stIQApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stSetIQApiData.stIQApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stSetIQApiData.stIQApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stSetIQApiData.stIQApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stSetIQApiData.stIQApiDataHeader.u32DevId = pstIspDataHeader->u32DevId;
    stSetIQApiData.stIQApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stSetIQApiData.p64VirData = (MI_VIRT)pVirData;
    s32Ret = MI_SYSCALL(MI_SOC_ID(pstIspDataHeader->u32DevId), MI_ISP_SET_IQAPI_DATA, &stSetIQApiData);

    return s32Ret;
}

MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlIQApiData_t stGetIspApiData;

    CamOsMemset(&stGetIspApiData, 0, sizeof(stGetIspApiData));
    stGetIspApiData.stIQApiDataHeader.u32HeadSize = pstIspDataHeader->u32HeadSize;
    stGetIspApiData.stIQApiDataHeader.u32DataLen = pstIspDataHeader->u32DataLen;
    stGetIspApiData.stIQApiDataHeader.u32CtrlID = pstIspDataHeader->u32CtrlID;
    stGetIspApiData.stIQApiDataHeader.u32Channel = pstIspDataHeader->u32Channel;
    stGetIspApiData.stIQApiDataHeader.u32DevId = pstIspDataHeader->u32DevId;
    stGetIspApiData.stIQApiDataHeader.s32Ret = pstIspDataHeader->s32Ret;
    stGetIspApiData.p64VirData = (MI_VIRT)pVirData;
    s32Ret = MI_SYSCALL(MI_SOC_ID(pstIspDataHeader->u32DevId), MI_ISP_GET_IQAPI_DATA, &stGetIspApiData);

    return s32Ret;
}

MI_S32 MI_ISP_SkipFrame(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret;
    MI_ISP_SkipFrame_t stSkipFrame;

    CamOsMemset(&stSkipFrame, 0, sizeof(stSkipFrame));
    stSkipFrame.DevId = DevId;
    stSkipFrame.ChnId = ChnId;
    stSkipFrame.u32SkipFrameNum = u32FrameNum;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SKIP_FRAME, &stSkipFrame);

    return s32Ret;
}

static MI_S32 _MI_ISP_LoadPortZoomTable(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomTable_t *pZoomTable,
                                        MI_U64 u64TableAddr)
{
    MI_ISP_LoadZoomTable_t stLoadZoomTable;

    CamOsMemset(&stLoadZoomTable, 0, sizeof(stLoadZoomTable));
    stLoadZoomTable.DevId                = DevId;
    stLoadZoomTable.ChnId                = ChnId;
    stLoadZoomTable.u32EntryNum          = pZoomTable->u32EntryNum;
    stLoadZoomTable.reserved             = u64TableAddr;
    stLoadZoomTable.u16SCLOutputPortMask = pZoomTable->u16SCLOutputPortMask;

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_LOAD_PORT_ZOOMTABLE, &stLoadZoomTable);
}

MI_S32 MI_ISP_LoadPortZoomTable(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomTable_t *pZoomTable)
{
    MI_S32          s32Ret;
    MI_SYS_RunEnv_e eRunEnv;
    MI_U32          u32TableSize;
    MI_PHY          phyZoomtable  = 0;
    void *          pVirZoomTable = NULL;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

    if (eRunEnv != E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
        return _MI_ISP_LoadPortZoomTable(DevId, ChnId, pZoomTable, (MI_VIRT)pZoomTable->pVirTableAddr);

    u32TableSize = pZoomTable->u32EntryNum * sizeof(MI_ISP_ZoomEntry_t);
    MI_SYS_MMA_Alloc(0, NULL, u32TableSize, &phyZoomtable);
    if (!phyZoomtable)
    {
        DBG_ERR("alloc zoom table buffer fail size %d \n", u32TableSize);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    MI_SYS_Mmap(phyZoomtable, u32TableSize, &pVirZoomTable, FALSE);
    if (!pVirZoomTable)
    {
        DBG_ERR("Map zoom table buffer fail size %d phyaddr %llx \n", u32TableSize, phyZoomtable);
        MI_SYS_MMA_Free(0, phyZoomtable);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    CamOsMemcpy(pVirZoomTable, pZoomTable->pVirTableAddr, u32TableSize);
    s32Ret = _MI_ISP_LoadPortZoomTable(DevId, ChnId, pZoomTable, phyZoomtable);
    MI_SYS_Munmap(pVirZoomTable, u32TableSize);
    MI_SYS_MMA_Free(0, phyZoomtable);

    return s32Ret;
}

MI_S32 MI_ISP_StartPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t stStartZoomTable;

    CamOsMemset(&stStartZoomTable, 0, sizeof(stStartZoomTable));
    stStartZoomTable.DevId = DevId;
    stStartZoomTable.ChnId = ChnId;
    CamOsMemcpy(&stStartZoomTable.stZoomAttr, pstZoomAttr, sizeof(stStartZoomTable.stZoomAttr));
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_START_PORT_ZOOM, &stStartZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_StopPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevChnId_t stStopZoomTable;

    CamOsMemset(&stStopZoomTable, 0, sizeof(stStopZoomTable));
    stStopZoomTable.DevId = DevId;
    stStopZoomTable.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_STOP_PORT_ZOOM, &stStopZoomTable);

    return s32Ret;
}

MI_S32 MI_ISP_GetPortCurZoomAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_ZoomTableAttr_t stGetPortZoomAttr;

    CamOsMemset(&stGetPortZoomAttr, 0, sizeof(stGetPortZoomAttr));
    stGetPortZoomAttr.DevId = DevId;
    stGetPortZoomAttr.ChnId = ChnId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_CUR_ZOOMATTR, &stGetPortZoomAttr);
    CamOsMemcpy(pstZoomAttr, &stGetPortZoomAttr.stZoomAttr, sizeof(stGetPortZoomAttr.stZoomAttr));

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
    MI_ISP_IoctlOverlap_t stOverlap;

    CamOsMemset(&stOverlap, 0, sizeof(stOverlap));
    stOverlap.DevId    = DevId;
    stOverlap.ChnId    = ChnId;
    stOverlap.eOverlap = eOverlap;

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_CHN_OVERLAP, &stOverlap);
}

MI_S32 MI_ISP_GetChnOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_Overlap_e *peOverlap)
{
    MI_S32                s32Ret;
    MI_ISP_IoctlOverlap_t stOverlap;

    CamOsMemset(&stOverlap, 0, sizeof(stOverlap));
    stOverlap.DevId = DevId;
    stOverlap.ChnId = ChnId;
    s32Ret          = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_CHN_OVERLAP, &stOverlap);
    *peOverlap      = stOverlap.eOverlap;

    return s32Ret;
}

static MI_ISP_AiModelInfo_t *_MI_ISP_AiFindModel(MI_ISP_CHANNEL ChnId, MI_U32 u32ModelId)
{
    MI_ISP_AiModelInfo_t *  pstModelInfo;
    struct CamOsListHead_t *pstPos;

    if (!g_aiModelList[ChnId].modelList.pNext)
        CAM_OS_INIT_LIST_HEAD(&g_aiModelList[ChnId].modelList);

    CAM_OS_LIST_FOR_EACH(pstPos, &g_aiModelList[ChnId].modelList)
    {
        pstModelInfo = CAM_OS_LIST_ENTRY(pstPos, MI_ISP_AiModelInfo_t, modelList);
        if (pstModelInfo->modelId == u32ModelId)
            return pstModelInfo;
    }

    return NULL;
}

MI_S32 MI_ISP_AiIspInit(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    if (ChnId >= MI_ISP_AI_MAX_CHN)
    {
        DBG_ERR("ChnId out-of-range\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    CamOsPrintf("\0017[%s]~~\n", __FUNCTION__);
    CAM_OS_INIT_LIST_HEAD(&g_aiModelList[ChnId].modelList);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_AiIspDeinit(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstNext;

    if (ChnId >= MI_ISP_AI_MAX_CHN)
    {
        DBG_ERR("ChnId out-of-range\n");
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    CamOsPrintf("\0017[%s]~~\n", __FUNCTION__);
    if (!g_aiModelList[ChnId].modelList.pNext)
        return MI_SUCCESS;

    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &g_aiModelList[ChnId].modelList)
    {
        MI_ISP_UnloadAiBnrModel(DevId, ChnId, CAM_OS_LIST_ENTRY(pstPos, MI_ISP_AiModelInfo_t, modelList)->modelId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_SetAiBnrAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AiBnrAttr_t *pstAiBnrAttr)
{
    MI_ISP_AiModelInfo_t *     pstModelInfo;
    MI_ISP_IoctlChnAiBnrAttr_t stIoctlAiBnrAttr = {0};

    stIoctlAiBnrAttr.DevId = DevId;
    stIoctlAiBnrAttr.ChnId = ChnId;
    CamOsMemcpy(&stIoctlAiBnrAttr.stAiAttr.aiBnrAttr, pstAiBnrAttr, sizeof(MI_ISP_AiBnrAttr_t));

    if (pstAiBnrAttr->eAiSourceType == E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.u32ModelId = 0;
    }
    else
    {
        pstModelInfo = ChnId < MI_ISP_AI_MAX_CHN ? _MI_ISP_AiFindModel(ChnId, pstAiBnrAttr->u32ModelId) : NULL;
        if (!pstModelInfo)
        {
            DBG_ERR("model id not match 0x%x\n", pstAiBnrAttr->u32ModelId);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        pstModelInfo->onOff = TRUE;
        memcpy(stIoctlAiBnrAttr.stAiAttr.aiBnrModelParams, pstModelInfo->modelDesc, sizeof(pstModelInfo->modelDesc));
    }

    CamOsPrintf("[%s] dev: %d chn: %d src: %d modelid: 0x%x\n", __FUNCTION__, stIoctlAiBnrAttr.DevId,
                stIoctlAiBnrAttr.ChnId, stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.eAiSourceType,
                stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.u32ModelId);

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIBNR_ATTR, &stIoctlAiBnrAttr);
}

MI_S32 MI_ISP_GetAiBnrAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AiBnrAttr_t *pstAiBnrAttr)
{
    MI_S32                     s32Ret;
    MI_ISP_IoctlChnAiBnrAttr_t stIoctlAiBnrAttr = {0};

    stIoctlAiBnrAttr.DevId = DevId;
    stIoctlAiBnrAttr.ChnId = ChnId;
    s32Ret                 = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_AIBNR_ATTR, &stIoctlAiBnrAttr);
    CamOsMemcpy(pstAiBnrAttr, &stIoctlAiBnrAttr.stAiAttr.aiBnrAttr, sizeof(MI_ISP_AiBnrAttr_t));

    return s32Ret;
}

static MI_S32 _MI_ISP_AiFillTensorDesc(const char *pszFunc, const char *pszCtrlName, const char *pszTypeText,
                                       const char *pszParamText, const MI_IPU_SubNet_InputOutputDesc_t *pstDesc,
                                       mi_isp_InputOutputDescAiisp_t *pstInOut)
{
    const MI_IPU_TensorDesc_t *pstTensor;
    MI_S32                     s32SharedIn  = -1;
    MI_S32                     s32SharedOut = -1;
    MI_U32                     i;

    if (pstDesc->u32InputTensorCount > MI_IPU_MAX_INPUT_TENSOR_CNT
        || pstDesc->u32OutputTensorCount > MI_IPU_MAX_OUTPUT_TENSOR_CNT
        || pstDesc->u32InputTensorCount + pstDesc->u32OutputTensorCount > MI_ISP_AI_MAX_TENSOR)
    {
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstInOut->u32InputTensorCount  = pstDesc->u32InputTensorCount;
    pstInOut->u32OutputTensorCount = pstDesc->u32OutputTensorCount;
    for (i = 0; i < pstDesc->u32InputTensorCount; i++)
    {
        pstTensor                                    = &pstDesc->astMI_InputTensorDescs[i];
        pstInOut->stTensorDescs[i].u32AlignedBufSize = pstTensor->s32AlignedBufSize;
        if (CamOsStrncmp(pstTensor->name, "prev", sizeof("prev")) == 0)
        {
            s32SharedIn = pstTensor->s32SharedBufIdx;
            CamOsPrintf("[%s]input: isshared %d\n", pszFunc, s32SharedIn);
        }
        if (CamOsStrncmp(pstTensor->name, pszCtrlName, strlen(pszCtrlName)) == 0 && pstTensor->u32TensorDim > 0
            && pstTensor->u32TensorDim <= MI_IPU_MAX_TENSOR_DIM)
        {
            pstInOut->u32ctrlParamFormat = pstTensor->eElmFormat;
            pstInOut->u32ctrlParamNum    = pstTensor->u32TensorShape[pstTensor->u32TensorDim - 1];
        }
        CamOsPrintf("[%s]name: %s, size:0x%x, %s type: %d\n", pszFunc, pstTensor->name, pstTensor->s32AlignedBufSize,
                    pszTypeText, pstTensor->eElmFormat);
    }

    for (i = 0; i < pstDesc->u32OutputTensorCount; i++)
    {
        pstTensor = &pstDesc->astMI_OutputTensorDescs[i];
        pstInOut->stTensorDescs[pstDesc->u32InputTensorCount + i].u32AlignedBufSize = pstTensor->s32AlignedBufSize;
        if (CamOsStrncmp(pstTensor->name, "fused", sizeof("fused")) == 0)
        {
            s32SharedOut = pstTensor->s32SharedBufIdx;
            CamOsPrintf("[%s]output: isshared %d\n", pszFunc, s32SharedOut);
        }
        CamOsPrintf("[%s]name: %s, size:0x%x\n", pszFunc, pstTensor->name, pstTensor->s32AlignedBufSize);
    }

    pstInOut->s32IsSharedBuf = s32SharedIn != -1 && s32SharedIn == s32SharedOut;
    CamOsPrintf("[%s]shared buffer: %s\n", pszFunc, pstInOut->s32IsSharedBuf ? "on" : "off");
    CamOsPrintf("[%s]%s format: %d ==> %s\n", pszFunc, pszParamText, pstInOut->u32ctrlParamFormat,
                pstInOut->u32ctrlParamFormat ? "s16" : "u8");
    CamOsPrintf("[%s]%s num: %d\n", pszFunc, pszParamText, pstInOut->u32ctrlParamNum);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_LoadAiBnrModel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AiBnrModelParam_t *pstModelParam,
                             MI_U32 *pu32ModelId)
{
    MI_S32                          s32Ret;
    MI_ISP_AiModelInfo_t *          pstModelInfo;
    struct CamOsListHead_t *        pstPos;
    MI_ISP_IoctlChnAiBnrAttr_t      stIoctlAiBnrAttr = {0};
    MI_ISP_IoctlChnAiBnrExtAttr_t   stIoctlAiExtAttr = {0};
    MI_IPU_DevAttr_t                stDevAttr        = {0};
    MI_IPU_OfflineModelStaticInfo_t stStaticInfo     = {0};
    MI_IPU_CHN                      ipuChnId         = 0;
    MI_IPUChnAttr_t                 stChnAttr        = {0};
    MI_IPU_SubNet_InputOutputDesc_t stDesc           = {0};
    MI_IPU_SubNet_ChannelDesc_t     stChnDesc        = {0};
    MI_U32                          ipuChnDescParam[3] = {0};
    mi_isp_ChannelDescAiisp_t *     pstChnDesc         = &stIoctlAiExtAttr.AiDesc.ChnDesc;
    MI_U32                          u32DescSize;

    stIoctlAiBnrAttr.DevId = DevId;
    stIoctlAiBnrAttr.ChnId = ChnId;
    stIoctlAiExtAttr.DevId = DevId;
    stIoctlAiExtAttr.ChnId = ChnId;

    if (!pstModelParam)
    {
        DBG_ERR("pstModelParam is null\n");
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    CamOsPrintf("[%s]model path %s\n", __FUNCTION__, pstModelParam->u8ModelPath);
    if (pstModelParam->u8ModelPath[0] == '\0')
    {
        DBG_ERR("u8ModelPath is null\n");
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (ChnId >= MI_ISP_AI_MAX_CHN)
    {
        DBG_ERR("ChnId out-of-range\n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    s32Ret = MI_IPU_GetOfflineModeStaticInfo(NULL, (char *)pstModelParam->u8ModelPath, &stStaticInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_GetOfflineModeStaticInfo fail: %#x\n", s32Ret);
        goto EXIT;
    }

    stDevAttr.u32MaxVariableBufSize = stStaticInfo.u32VariableBufferSize;
    stDevAttr.u32CoreMask           = MI_ISP_AI_CORE_MASK;
    stDevAttr.u32VariableGroup      = MI_ISP_AI_VAR_GROUP;
    CamOsPrintf("[%s]coreMask: %d, variableGroup: 0x%x\n", __FUNCTION__, stDevAttr.u32CoreMask,
                stDevAttr.u32VariableGroup);
    s32Ret = MI_IPU_CreateDevice(&stDevAttr, NULL, NULL, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_CreateDevice fail: %#x\n", s32Ret);
        goto EXIT;
    }

    s32Ret = MI_IPU_CreateCHN(&ipuChnId, &stChnAttr, NULL, (char *)pstModelParam->u8ModelPath);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_CreateCHN fail: %#x\n", s32Ret);
        goto DESTROY_DEV;
    }

    s32Ret = MI_IPU_GetInOutTensorDesc(ipuChnId, &stDesc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_GetInOutTensorDesc fail: %#x\n", s32Ret);
        goto DESTROY_CHN;
    }

    stChnDesc.u32Type    = MI_ISP_AI_DESC_AIISP;
    stChnDesc.u32SubType = MI_ISP_AI_DESC_ISO;
    s32Ret               = MI_IPU_GetChannelDesc(ipuChnId, &stChnDesc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("get iso min max fail: %#x\n", s32Ret);
        goto DESTROY_CHN;
    }
    u32DescSize = stChnDesc.u32Size & ~(sizeof(MI_U32) - 1);
    if (u32DescSize > sizeof(ipuChnDescParam))
        u32DescSize = sizeof(ipuChnDescParam);
    if (u32DescSize)
        memcpy(ipuChnDescParam, *stChnDesc.ppData, u32DescSize);
    if (ipuChnDescParam[1] == 0)
        ipuChnDescParam[1] = 0x7FFFFFFF;
    if (ipuChnDescParam[2] == 0)
        ipuChnDescParam[2] = 240;
    CamOsPrintf("[%s] support iso min: %u  iso max: %u ob: %u\n", __FUNCTION__, ipuChnDescParam[0], ipuChnDescParam[1],
                ipuChnDescParam[2]);

    stChnDesc.u32Type    = MI_ISP_AI_DESC_AIISP;
    stChnDesc.u32SubType = MI_ISP_AI_DESC_NORMAL;
    s32Ret               = MI_IPU_GetChannelDesc(ipuChnId, &stChnDesc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_GetChannelDesc fail: %#x\n", s32Ret);
        goto DESTROY_CHN;
    }
    CamOsMemcpy(pstChnDesc, *stChnDesc.ppData, sizeof(mi_isp_ChannelDescAiisp_t));
    CamOsPrintf("[%s]Type: %u, AiBnrType: %u, AiBnrTrainingMethod: %u, AiBnrBindMode: %u\n", __FUNCTION__,
                stChnDesc.u32Type, pstChnDesc->u32AiispType, pstChnDesc->u32AiispTrainingMethod,
                pstChnDesc->u32RingMode);

    *pu32ModelId = (ipuChnId & 0xFF) | (pstChnDesc->u32AiispType << 16)
                   | ((pstChnDesc->u32AiispTrainingMethod & 0xEF) << 8) | ((pstChnDesc->u32RingMode & 1) << 15);
    CamOsPrintf("[%s]model id: 0x%x\n", __FUNCTION__, *pu32ModelId);

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_AIBNR_ATTR, &stIoctlAiBnrAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_ISP_AIBNR_GETATTR fail: %#x\n", s32Ret);
        goto DESTROY_CHN;
    }
    if (stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.eAiSourceType != E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE
        && ((stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.u32ModelId ^ *pu32ModelId) & 0xFFFFFF00))
    {
        DBG_ERR("model type or training method not match...\n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto DESTROY_CHN;
    }

    CamOsPrintf("[%s]dev%d chn%d list: %p\n", __FUNCTION__, DevId, ChnId, &g_aiModelList[ChnId]);
    if (_MI_ISP_AiFindModel(ChnId, *pu32ModelId))
    {
        DBG_ERR("loading the same model repeatedly...\n");
        s32Ret = MI_ERR_ISP_EXIST;
        goto DESTROY_CHN;
    }

    s32Ret = _MI_ISP_AiFillTensorDesc(__FUNCTION__, "ctrl_params", "ctrlparam", "ctrlparams", &stDesc,
                                      &stIoctlAiExtAttr.AiDesc.InOutDesc);
    if (s32Ret != MI_SUCCESS)
        goto DESTROY_CHN;

    pstModelInfo = CamOsMemAlloc(sizeof(MI_ISP_AiModelInfo_t));
    if (!pstModelInfo)
    {
        s32Ret = MI_ERR_ISP_NOMEM;
        goto DESTROY_CHN;
    }

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIBNR_MODEL, &stIoctlAiExtAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstModelInfo);
        goto DESTROY_CHN;
    }

    pstModelInfo->modelId = *pu32ModelId;
    memcpy(pstModelInfo->modelDesc, ipuChnDescParam, sizeof(ipuChnDescParam));
    pstModelInfo->onOff =
        stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.eAiSourceType != E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE && pstModelParam->bUpdate;
    if (pstModelParam->bUpdate)
    {
        CAM_OS_LIST_FOR_EACH(pstPos, &g_aiModelList[ChnId].modelList)
        {
            CAM_OS_LIST_ENTRY(pstPos, MI_ISP_AiModelInfo_t, modelList)->onOff = FALSE;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&pstModelInfo->modelList, &g_aiModelList[ChnId].modelList);

    if (pstModelInfo->onOff)
    {
        stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.u32ModelId = pstModelInfo->modelId;
        memcpy(stIoctlAiBnrAttr.stAiAttr.aiBnrModelParams, pstModelInfo->modelDesc, sizeof(pstModelInfo->modelDesc));
        s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIBNR_ATTR, &stIoctlAiBnrAttr);
    }
    goto EXIT;

DESTROY_CHN:
    MI_IPU_DestroyCHN(ipuChnId);
DESTROY_DEV:
    MI_IPU_DestroyDeviceExt(&stDevAttr);
    return s32Ret;
EXIT:
    DBG_EXIT();
    return s32Ret;
}

MI_S32 MI_ISP_UnloadAiBnrModel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32ModelId)
{
    MI_S32                        s32Ret;
    MI_ISP_AiModelInfo_t *        pstModelInfo;
    MI_ISP_IoctlChnAiBnrAttr_t    stIoctlAiBnrAttr = {0};
    MI_ISP_IoctlChnAiBnrExtAttr_t stIoctlAiExtAttr = {0};
    MI_IPU_DevAttr_t              stDevAttr        = {0};

    stIoctlAiBnrAttr.DevId = DevId;
    stIoctlAiBnrAttr.ChnId = ChnId;
    stIoctlAiExtAttr.DevId = DevId;
    stIoctlAiExtAttr.ChnId = ChnId;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_AIBNR_ATTR, &stIoctlAiBnrAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_ISP_AIBNR_GETATTR fail: %#x\n", s32Ret);
        goto EXIT;
    }
    if (stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.u32ModelId == u32ModelId
        && stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.eAiSourceType != E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        DBG_ERR("MI_ISP_SetAiBnrAttr should be set to SOURCE_NONE before unload... model id 0x%x source: %d\n",
                stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.u32ModelId, stIoctlAiBnrAttr.stAiAttr.aiBnrAttr.eAiSourceType);
        s32Ret = E_MI_ERR_BUSY;
        goto EXIT;
    }

    pstModelInfo = ChnId < MI_ISP_AI_MAX_CHN ? _MI_ISP_AiFindModel(ChnId, u32ModelId) : NULL;
    CamOsPrintf("searching model... target: 0x%x %s\n", u32ModelId, pstModelInfo ? "found" : "not found");
    if (!pstModelInfo)
    {
        DBG_ERR("unload unloaded model id: 0x%x %#x\n", u32ModelId, MI_ERR_ISP_UNEXIST);
        s32Ret = MI_ERR_ISP_UNEXIST;
        goto EXIT;
    }
    CAM_OS_LIST_DEL_INIT(&pstModelInfo->modelList);
    CamOsMemRelease(pstModelInfo);

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIBNR_MODEL, &stIoctlAiExtAttr);
    if (s32Ret != MI_SUCCESS)
        goto EXIT;

    s32Ret = MI_IPU_DestroyCHN(u32ModelId & 0xFF);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("[%s] %d\n", __FUNCTION__, __LINE__);
        DBG_ERR("MI_IPU_DestroyCHN fail: %#x\n", s32Ret);
        goto EXIT;
    }

    stDevAttr.u32CoreMask      = MI_ISP_AI_CORE_MASK;
    stDevAttr.u32VariableGroup = MI_ISP_AI_VAR_GROUP;
    CamOsPrintf("[%s] coreMask: %d, variableGroup: 0x%x\n", __FUNCTION__, stDevAttr.u32CoreMask,
                stDevAttr.u32VariableGroup);
    s32Ret = MI_IPU_DestroyDeviceExt(&stDevAttr);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR("MI_IPU_DestroyDevice fail: %#x\n", s32Ret);

EXIT:
    DBG_EXIT();
    return s32Ret;
}

MI_S32 MI_ISP_SetAiWdrAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AiWdrAttr_t *pstAiWdrAttr)
{
    MI_ISP_IoctlChnAiWdrAttr_t stIoctlAiWdrAttr;

    CamOsMemset(&stIoctlAiWdrAttr, 0, sizeof(stIoctlAiWdrAttr));
    stIoctlAiWdrAttr.DevId = DevId;
    stIoctlAiWdrAttr.ChnId = ChnId;
    CamOsMemcpy(&stIoctlAiWdrAttr.stAiAttr, pstAiWdrAttr, sizeof(MI_ISP_AiWdrAttr_t));
    CamOsPrintf("[%s] dev: %d chn: %d type: %d modelid: 0x%x\n", __FUNCTION__, stIoctlAiWdrAttr.DevId,
                stIoctlAiWdrAttr.ChnId, stIoctlAiWdrAttr.stAiAttr.u32AiWdrType, stIoctlAiWdrAttr.stAiAttr.u32ModelId);

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIWDR_ATTR, &stIoctlAiWdrAttr);
}

MI_S32 MI_ISP_GetAiWdrAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AiWdrAttr_t *pstAiWdrAttr)
{
    MI_S32                     s32Ret;
    MI_ISP_IoctlChnAiWdrAttr_t stIoctlAiWdrAttr;

    CamOsMemset(&stIoctlAiWdrAttr, 0, sizeof(stIoctlAiWdrAttr));
    stIoctlAiWdrAttr.DevId = DevId;
    stIoctlAiWdrAttr.ChnId = ChnId;
    s32Ret                 = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_AIWDR_ATTR, &stIoctlAiWdrAttr);
    CamOsMemcpy(pstAiWdrAttr, &stIoctlAiWdrAttr.stAiAttr, sizeof(MI_ISP_AiWdrAttr_t));

    return s32Ret;
}

MI_S32 MI_ISP_LoadAiWdrModel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_AiWdrModelParam_t *pstModelParam,
                             MI_U32 *pu32ModelId)
{
    MI_S32                          s32Ret;
    MI_ISP_IoctlChnAiWdrExtAttr_t   stIoctlAiExtAttr = {0};
    MI_IPU_DevAttr_t                stDevAttr        = {0};
    MI_IPU_OfflineModelStaticInfo_t stStaticInfo     = {0};
    MI_IPU_CHN                      ipuChnId         = 0;
    MI_IPUChnAttr_t                 stChnAttr        = {0};
    MI_IPU_SubNet_InputOutputDesc_t stDesc           = {0};
    MI_IPU_SubNet_ChannelDesc_t     stChnDesc        = {0};
    mi_isp_ChannelDescAiisp_t *     pstChnDesc       = &stIoctlAiExtAttr.AiDesc.ChnDesc;

    CamOsPrintf("[%s]model path %s\n", __FUNCTION__, pstModelParam->u8ModelPath);
    stIoctlAiExtAttr.DevId = DevId;
    stIoctlAiExtAttr.ChnId = ChnId;
    s32Ret                 = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_AIWDR_MODEL, &stIoctlAiExtAttr);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    if (stIoctlAiExtAttr.bIsLoadModel)
    {
        DBG_WRN("dev%d chn%d. already load model\n", DevId, ChnId);
        return MI_SUCCESS;
    }

    s32Ret = MI_IPU_GetOfflineModeStaticInfo(NULL, (char *)pstModelParam->u8ModelPath, &stStaticInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_GetOfflineModeStaticInfo fail: %#x\n", s32Ret);
        return s32Ret;
    }

    stDevAttr.u32MaxVariableBufSize = stStaticInfo.u32VariableBufferSize;
    stDevAttr.u32CoreMask           = MI_ISP_AI_CORE_MASK;
    stDevAttr.u32VariableGroup      = MI_ISP_AI_VAR_GROUP;
    CamOsPrintf("[%s]coreMask: %d, variableGroup: 0x%x\n", __FUNCTION__, stDevAttr.u32CoreMask,
                stDevAttr.u32VariableGroup);
    s32Ret = MI_IPU_CreateDevice(&stDevAttr, NULL, NULL, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_CreateDevice fail: %#x\n", s32Ret);
        return s32Ret;
    }

    CamOsMemset(&stIoctlAiExtAttr.AiDesc, 0, sizeof(stIoctlAiExtAttr.AiDesc));
    s32Ret = MI_IPU_CreateCHN(&ipuChnId, &stChnAttr, NULL, (char *)pstModelParam->u8ModelPath);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_CreateCHN fail: %#x\n", s32Ret);
        goto DESTROY_DEV;
    }

    s32Ret = MI_IPU_GetInOutTensorDesc(ipuChnId, &stDesc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_GetInOutTensorDesc fail: %#x\n", s32Ret);
        goto DESTROY_CHN;
    }

    stChnDesc.u32Type    = MI_ISP_AI_DESC_AIISP;
    stChnDesc.u32SubType = MI_ISP_AI_DESC_NORMAL;
    s32Ret               = MI_IPU_GetChannelDesc(ipuChnId, &stChnDesc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_GetChannelDesc fail: %#x\n", s32Ret);
        goto DESTROY_CHN;
    }
    CamOsMemcpy(pstChnDesc, *stChnDesc.ppData, sizeof(mi_isp_ChannelDescAiisp_t));
    CamOsPrintf("[%s]Type: %u, AiWdrType: %u, AiWdrTrainingMethod: %u, AiWdrBindMode: %u\n", __FUNCTION__,
                stChnDesc.u32Type, pstChnDesc->u32AiispType, pstChnDesc->u32AiispTrainingMethod,
                pstChnDesc->u32RingMode);

    stIoctlAiExtAttr.u32IpuChnId  = ipuChnId;
    stIoctlAiExtAttr.bIsLoadModel = TRUE;
    s32Ret = _MI_ISP_AiFillTensorDesc(__FUNCTION__, "sma_map", "ctrlparma", "sma_map", &stDesc,
                                      &stIoctlAiExtAttr.AiDesc.InOutDesc);
    if (s32Ret != MI_SUCCESS)
        goto DESTROY_CHN;

    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIWDR_MODEL, &stIoctlAiExtAttr);
    if (s32Ret == MI_SUCCESS)
    {
        if (pu32ModelId != NULL)
            *pu32ModelId = (ipuChnId & 0xFF) | (pstChnDesc->u32AiispType << 16)
                           | ((pstChnDesc->u32AiispTrainingMethod & 0xEF) << 8) | ((pstChnDesc->u32RingMode & 1) << 15);
        return MI_SUCCESS;
    }

DESTROY_CHN:
    MI_IPU_DestroyCHN(ipuChnId);
DESTROY_DEV:
    MI_IPU_DestroyDeviceExt(&stDevAttr);
    return s32Ret;
}

MI_S32 MI_ISP_UnloadAiWdrModel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32ModelId)
{
    MI_S32                        s32Ret;
    MI_ISP_IoctlChnAiWdrExtAttr_t stIoctlAiExtAttr;
    MI_IPU_DevAttr_t              stDevAttr = {0};
    MI_ISP_AiWdrAttr_t            stAiWdrAttr;

    CamOsMemset(&stIoctlAiExtAttr, 0, sizeof(stIoctlAiExtAttr));
    CamOsMemset(&stAiWdrAttr, 0, sizeof(stAiWdrAttr));
    stIoctlAiExtAttr.DevId = DevId;
    stIoctlAiExtAttr.ChnId = ChnId;
    s32Ret                 = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_AIWDR_MODEL, &stIoctlAiExtAttr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("[%s] %d\n", __FUNCTION__, __LINE__);
        goto EXIT;
    }
    if (!stIoctlAiExtAttr.bIsLoadModel)
    {
        DBG_WRN("dev%d chn%d. already unload model\n", DevId, ChnId);
        goto EXIT;
    }

    s32Ret = MI_IPU_DestroyCHN(stIoctlAiExtAttr.u32IpuChnId);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("[%s] %d\n", __FUNCTION__, __LINE__);
        DBG_ERR("MI_IPU_DestroyCHN fail: %#x\n", s32Ret);
        goto EXIT;
    }

    stDevAttr.u32CoreMask      = MI_ISP_AI_CORE_MASK;
    stDevAttr.u32VariableGroup = MI_ISP_AI_VAR_GROUP;
    CamOsPrintf("[%s]coreMask: %d   variableGroup:0x%x\n", __FUNCTION__, stDevAttr.u32CoreMask,
                stDevAttr.u32VariableGroup);
    s32Ret = MI_IPU_DestroyDeviceExt(&stDevAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("MI_IPU_DestroyDevice fail: %#x\n", s32Ret);
        goto EXIT;
    }

    CamOsMemset(&stIoctlAiExtAttr.AiDesc, 0, sizeof(stIoctlAiExtAttr.AiDesc));
    stIoctlAiExtAttr.bIsLoadModel = FALSE;
    s32Ret                        = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_AIWDR_MODEL, &stIoctlAiExtAttr);
    if (s32Ret == MI_SUCCESS)
        s32Ret = MI_ISP_SetAiWdrAttr(DevId, ChnId, &stAiWdrAttr);

EXIT:
    DBG_EXIT();
    return s32Ret;
}
