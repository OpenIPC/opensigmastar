#define MI_MODULE_NAME "isp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "isp_ioctl.h"
#include "mi_syscall.h"
#include "mi_sys_share.h"
#include "mi_isp_cus3a_api.h"
#include "isp_cus3a_if.h"
#ifdef CHIP_IFORD
#include "isp_cmd.h"
#define MI_ISP_IoctlGetAllMhalChnId_t MI_ISP_IoctlAllMhalChnId_t
#define MI_ISP_SHARE_TABLE            MI_SYS_ShareUncached
#else
#include "isp_rtos_3a.h"
#define MI_ISP_SHARE_TABLE MI_SYS_ShareData
#endif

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
#define MI_ISP_GET_ALL_MHALCHNID   _IOWR('i', 35, MI_ISP_IoctlGetAllMhalChnId_t)
#define MI_ISP_SET_LDC_ATTR        _IOW('i', 36, MI_ISP_IoctlChnLdcAttr_t)

#ifndef CHIP_IFORD
/*
 * Commands of a driver that runs on an RTOS beside Linux, with exposure, white
 * balance and focus on its side. mi.ko on Linux alone has no handlers for them.
 */
#define MI_ISP_CUS3A_INIT          _IOW('i', 37, MI_ISP_DEV)
#define MI_ISP_CUS3A_RELEASE       _IOW('i', 38, MI_ISP_DEV)
#define MI_ISP_CUS3A_ENABLE_AE     _IOW('i', 39, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_ENABLE_AWB    _IOW('i', 40, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_ENABLE_AF     _IOW('i', 41, MI_ISP_IoctlCus3AChEn_t)
#define MI_ISP_CUS3A_COND_ENABLE   _IOWR('i', 42, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_CUS3A_COND_WAIT     _IOWR('i', 43, MI_ISP_IoctlCus3ACondWait_t)
#define MI_ISP_CUS3A_COND_ARM      _IOWR('i', 44, MI_ISP_IoctlCus3ACondWait_t)

#define MI_ISP_CUS3A_ALGO_NUM  3
#define MI_ISP_CUS3A_WAIT_TIME 1000

typedef struct MI_ISP_IoctlCus3AChEn_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_BOOL        bEn;
} MI_ISP_IoctlCus3AChEn_t;

typedef struct MI_ISP_IoctlCus3ACondWait_s
{
    MI_ISP_DEV     DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32         u32AlgoType;
    MI_U8          bEnable;
    MI_U32         u32TimeWait;
} MI_ISP_IoctlCus3ACondWait_t;
#endif

MI_MODULE_DEFINE()

#ifndef CHIP_IFORD
MI_S32 _MI_ISP_DisableRtos3A(MI_U32 DevId, MI_U32 ChnId)
{
    MI_ISP_IoctlCus3AChEn_t stEnable = {DevId, ChnId, FALSE};

    MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_ENABLE_AE, &stEnable);
    MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_ENABLE_AWB, &stEnable);

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_ENABLE_AF, &stEnable);
}

/* Switch the three algorithms on and wait until each has run once. */
MI_S32 _MI_ISP_EnableRtos3A(MI_U32 DevId, MI_U32 ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;
    MI_ISP_IoctlCus3AChEn_t stEnable = {DevId, ChnId, TRUE};
    MI_ISP_IoctlCus3ACondWait_t stWait = {DevId, ChnId, 0, FALSE, MI_ISP_CUS3A_WAIT_TIME};

    MI_SYSCALL(0, MI_ISP_CUS3A_ENABLE_AE, &stEnable);
    MI_SYSCALL(0, MI_ISP_CUS3A_ENABLE_AWB, &stEnable);
    MI_SYSCALL(0, MI_ISP_CUS3A_ENABLE_AF, &stEnable);
    for (i = 0; i < MI_ISP_CUS3A_ALGO_NUM; i++)
    {
        stWait.u32AlgoType = i;
        MI_SYSCALL(0, MI_ISP_CUS3A_COND_ENABLE, &stWait);
    }
    stWait.bEnable = TRUE;
    for (i = 0; i < MI_ISP_CUS3A_ALGO_NUM; i++)
    {
        stWait.u32AlgoType = i;
        MI_SYSCALL(0, MI_ISP_CUS3A_COND_ARM, &stWait);
    }
    for (i = 0; i < MI_ISP_CUS3A_ALGO_NUM; i++)
    {
        stWait.u32AlgoType = i;
        s32Ret = MI_SYSCALL(0, MI_ISP_CUS3A_COND_WAIT, &stWait);
        if (s32Ret < 0)
            printf("[%s][Dev%d][Ch%d] algorithm %u did not run\n", __FUNCTION__, DevId, ChnId, i);
    }

    return s32Ret;
}
#endif

MI_S32 MI_ISP_CreateDevice(MI_ISP_DEV DevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlDevAttr_t stIspCreateDev;

#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

#endif
    stIspCreateDev.DevId = DevId;
    stIspCreateDev.stDevAttr = *pstDevAttr;
#ifdef CHIP_IFORD
    MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CREATE_DEVICE, &stIspCreateDev);
    s32Ret = eRunEnv != E_MI_SYS_RUN_ON_LINUX_USER_SIDE ? MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_INIT, &DevId)
                                                         : CUS3A_Init(DevId);
#else
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CREATE_DEVICE, &stIspCreateDev);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = MI_SYS_IsBesideRtos() ? MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_INIT, &DevId) : CUS3A_Init(DevId);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_DEVICE, &DevId);
    }
#endif

    return s32Ret;
}

MI_S32 MI_ISP_DestoryDevice(MI_ISP_DEV DevId)
{
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;
    if (eRunEnv != E_MI_SYS_RUN_ON_LINUX_USER_SIDE)
#else
    if (MI_SYS_IsBesideRtos())
#endif
        MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_CUS3A_RELEASE, &DevId);
    else
        CUS3A_Release(DevId);

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_DEVICE, &DevId);
}

static MI_S32 _MI_ISP_EnableCus3A(MI_U32 DevId, MI_U32 ChnId, MI_BOOL bEnable)
{
    MI_S32 s32Ret;
    MI_U32 u32SubChnIdex;
    MI_ISP_IoctlGetAllMhalChnId_t stIspAllMhalChnId;

    memset(&stIspAllMhalChnId, 0, sizeof(MI_ISP_IoctlGetAllMhalChnId_t));
    stIspAllMhalChnId.DevId = DevId;
    stIspAllMhalChnId.ChnId = ChnId;
    stIspAllMhalChnId.u32MhalChnNum = sizeof(stIspAllMhalChnId.au32MhalChnId) / sizeof(MI_U32);
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_GET_ALL_MHALCHNID, &stIspAllMhalChnId);
    if (s32Ret == MI_SUCCESS)
    {
        for (u32SubChnIdex = 0; u32SubChnIdex < stIspAllMhalChnId.u32MhalChnNum; u32SubChnIdex++)
        {
            if (bEnable)
                MI_ISP_EnableUserspace3A(DevId, stIspAllMhalChnId.au32MhalChnId[u32SubChnIdex]);
            else
                MI_ISP_DisableUserspace3A(DevId, stIspAllMhalChnId.au32MhalChnId[u32SubChnIdex]);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IoctlChnAttr_t stIspCreateChn;
    Cus3AEnable_t stEnable = {1, 1, 1};

    s32Ret = MI_ISP_CUS3A_Enable(DevId, ChnId, &stEnable);
    if (s32Ret != MI_SUCCESS)
    {
#ifdef CHIP_IFORD
        return MI_VPE_INITIAL_ERROR_CODE;
#endif
        return s32Ret;
    }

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
    MI_ISP_IoctlDevChnId_t stDevChnId;

    stDevChnId.DevId = DevId;
    stDevChnId.ChnId = ChnId;
    _MI_ISP_EnableCus3A(0, ChnId, FALSE);

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_DESTROY_CHANNEL, &stDevChnId);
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

    stChnParam.DevId = DevId;
    stChnParam.ChnId = ChnId;
    memcpy(&stChnParam.stChnParam, pstChnParam, sizeof(stChnParam.stChnParam));
    _MI_ISP_FixHdrParam(&stChnParam.stChnParam);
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
    _MI_ISP_FixHdrParam(&stChnParam.stChnParam);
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

MI_S32 MI_ISP_SetLdcAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_LdcAttr_t *pstLdcAttr)
{
    MI_ISP_IoctlChnLdcAttr_t stLdcAttr;

    stLdcAttr.DevId = DevId;
    stLdcAttr.ChnId = ChnId;
    memcpy(&stLdcAttr.stLdcAttr, pstLdcAttr, sizeof(stLdcAttr.stLdcAttr));

    return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_SET_LDC_ATTR, &stLdcAttr);
}

MI_S32 MI_ISP_Alloc_IQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_S32 s32Ret;
    MI_ISP_AllocIQApiData_t stIQapiData;

    stIQapiData.u32Size = u32Size;
    stIQapiData.p64UserVirAddr = 0;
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
    MI_SYS_Share_t stShare;

#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_BUSY;

#endif
    stLoadZoomTable.DevId = DevId;
    stLoadZoomTable.ChnId = ChnId;
    stLoadZoomTable.u32EntryNum = pZoomTable->u32EntryNum;
    stLoadZoomTable.reserved = (MI_VIRT)pZoomTable->pVirTableAddr;
#ifdef CHIP_IFORD
    if (eRunEnv != E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
#else
    if (!pZoomTable->pVirTableAddr || !pZoomTable->u32EntryNum || !MI_SYS_IsBesideRtos())
#endif
        return MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_LOAD_PORT_ZOOMTABLE, &stLoadZoomTable);

    if (MI_ISP_SHARE_TABLE(&stShare, pZoomTable->pVirTableAddr, pZoomTable->u32EntryNum * sizeof(MI_ISP_ZoomEntry_t))
#ifdef CHIP_IFORD
        != MI_SUCCESS)
#else
        != E_MI_SYS_SHARE_OK)
#endif
        return MI_ERR_ISP_NOT_SUPPORT;
    stLoadZoomTable.reserved = stShare.phyAddr;
    s32Ret = MI_SYSCALL(MI_SOC_ID(DevId), MI_ISP_LOAD_PORT_ZOOMTABLE, &stLoadZoomTable);
    MI_SYS_UnshareData(&stShare);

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
