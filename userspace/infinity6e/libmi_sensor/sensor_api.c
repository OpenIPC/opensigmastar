#define MI_MODULE_NAME "sensor"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_sensor.h"
#include "mi_syscall.h"
#include "sensor_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_SNR_Enable(MI_SNR_PAD_ID_e ePADId)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_Enable_t stSnrEnable;

    memset(&stSnrEnable, 0, 4);
    stSnrEnable.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SENSOR_ENABLE, &stSnrEnable);
    return s32Ret;
}

MI_S32 MI_SNR_Disable(MI_SNR_PAD_ID_e ePADId)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_Disable_t stSnrDisable;

    memset(&stSnrDisable, 0, 4);
    stSnrDisable.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SENSOR_DISABLE, &stSnrDisable);
    return s32Ret;
}

MI_S32 MI_SNR_GetPadInfo(MI_SNR_PAD_ID_e ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetPadInfo_t stSnrGetPadInfo;

    memset(&stSnrGetPadInfo, 0, sizeof(MI_SNR_GetPadInfo_t));
    stSnrGetPadInfo.eSnrPadId = ePADId;
    memcpy(&stSnrGetPadInfo.stPadInfo, pstPadInfo, sizeof(MI_SNR_PADInfo_t));
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_PAD_INFO, &stSnrGetPadInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPadInfo, &stSnrGetPadInfo.stPadInfo, sizeof(MI_SNR_PADInfo_t));
    }
    return s32Ret;
}

MI_S32 MI_SNR_GetPlaneInfo(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetPlaneInfo_t stSnrGetPlaneInfo;

    memset(&stSnrGetPlaneInfo, 0, sizeof(MI_SNR_GetPlaneInfo_t));
    stSnrGetPlaneInfo.eSnrPadId = ePADId;
    stSnrGetPlaneInfo.u32PlaneId = u32PlaneID;
    memcpy(&stSnrGetPlaneInfo.stPlaneInfo, pstPlaneInfo, sizeof(MI_SNR_PlaneInfo_t));
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_PLANE_INFO, &stSnrGetPlaneInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPlaneInfo, &stSnrGetPlaneInfo.stPlaneInfo, sizeof(MI_SNR_PlaneInfo_t));
    }
    return s32Ret;
}

MI_S32 MI_SNR_GetFps(MI_SNR_PAD_ID_e ePADId, MI_U32 *pFps)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetFps_t stSnrGetFps;

    memset(&stSnrGetFps, 0, sizeof(MI_SNR_GetFps_t));
    stSnrGetFps.eSnrPadId = ePADId;
    stSnrGetFps.u32Fps = *pFps;
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_FPS, &stSnrGetFps);
    if (s32Ret == MI_SUCCESS)
    {
        *pFps = stSnrGetFps.u32Fps;
    }
    return s32Ret;
}

MI_S32 MI_SNR_SetFps(MI_SNR_PAD_ID_e ePADId, MI_U32 u32Fps)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_SetFps_t stSnrSetFps;

    memset(&stSnrSetFps, 0, sizeof(MI_SNR_SetFps_t));
    stSnrSetFps.eSnrPadId = ePADId;
    stSnrSetFps.u32Fps = u32Fps;
    s32Ret = MI_SYSCALL(MI_SENSOR_SET_FPS, &stSnrSetFps);
    return s32Ret;
}

MI_S32 MI_SNR_GetBT656SrcType(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcType_e *psttype)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetBT656SrcType_t stSnrGetBT656SrcType;

    memset(&stSnrGetBT656SrcType, 0, sizeof(MI_SNR_GetBT656SrcType_t));
    stSnrGetBT656SrcType.eSnrPadId = ePADId;
    stSnrGetBT656SrcType.u32PlaneId = u32PlaneID;
    stSnrGetBT656SrcType.stSrcType = *psttype;
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_BT656_SRC_TYPE, &stSnrGetBT656SrcType);
    if (s32Ret == MI_SUCCESS)
    {
        *psttype = stSnrGetBT656SrcType.stSrcType;
    }
    return s32Ret;
}

MI_S32 MI_SNR_QueryResCount(MI_SNR_PAD_ID_e ePADId, MI_U32 *pu32ResCount)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_QueryResCount_t stSnrQureyResCnt;

    memset(&stSnrQureyResCnt, 0, sizeof(MI_SNR_QueryResCount_t));
    stSnrQureyResCnt.eSnrPadId = ePADId;
    stSnrQureyResCnt.u32ResCount = *pu32ResCount;
    s32Ret = MI_SYSCALL(MI_SENSOR_QUERY_RES_COUNT, &stSnrQureyResCnt);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32ResCount = stSnrQureyResCnt.u32ResCount;
    }
    return s32Ret;
}

MI_S32 MI_SNR_GetRes(MI_SNR_PAD_ID_e ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetRes_t stSnrGetRes;

    memset(&stSnrGetRes, 0, sizeof(MI_SNR_GetRes_t));
    stSnrGetRes.eSnrPadId = ePADId;
    stSnrGetRes.u8ResIndex = u8ResIdx;
    memcpy(&stSnrGetRes.stSnrRes, pstRes, sizeof(MI_SNR_Res_t));
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_RES, &stSnrGetRes);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRes, &stSnrGetRes.stSnrRes, sizeof(MI_SNR_Res_t));
    }
    return s32Ret;
}

MI_S32 MI_SNR_GetCurRes(MI_SNR_PAD_ID_e ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetCurRes_t stSnrGetCurRes;

    memset(&stSnrGetCurRes, 0, sizeof(MI_SNR_GetCurRes_t));
    stSnrGetCurRes.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_CUR_RES, &stSnrGetCurRes);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstCurRes, &stSnrGetCurRes.stSnrRes, sizeof(MI_SNR_Res_t));
        *pu8CurResIdx = stSnrGetCurRes.u8ResIndex;
    }
    return s32Ret;
}

MI_S32 MI_SNR_SetRes(MI_SNR_PAD_ID_e ePADId, MI_U8 u8ResIdx)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_SetRes_t stSnrSetRes;

    memset(&stSnrSetRes, 0, sizeof(MI_SNR_SetRes_t));
    stSnrSetRes.eSnrPadId = ePADId;
    stSnrSetRes.u8ResIndex = u8ResIdx;
    s32Ret = MI_SYSCALL(MI_SENSOR_SET_RES, &stSnrSetRes);
    return s32Ret;
}

MI_S32 MI_SNR_SetOrien(MI_SNR_PAD_ID_e ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_SetOrien_t stSnrSetOrien;

    memset(&stSnrSetOrien, 0, sizeof(MI_SNR_SetOrien_t));
    stSnrSetOrien.eSnrPadId = ePADId;
    stSnrSetOrien.bMirror = bMirror;
    stSnrSetOrien.bFlip = bFlip;
    s32Ret = MI_SYSCALL(MI_SENSOR_SET_ORIEN, &stSnrSetOrien);
    return s32Ret;
}

MI_S32 MI_SNR_GetOrien(MI_SNR_PAD_ID_e ePADId, MI_BOOL *bMirror, MI_BOOL *bFlip)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetOrien_t stSnrGetOrien;

    memset(&stSnrGetOrien, 0, sizeof(MI_SNR_GetOrien_t));
    stSnrGetOrien.eSnrPadId = ePADId;
    stSnrGetOrien.bFlip = *bFlip;
    stSnrGetOrien.bMirror = *bMirror;
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_ORIEN, &stSnrGetOrien);
    if (s32Ret == MI_SUCCESS)
    {
        *bFlip = stSnrGetOrien.bFlip;
        *bMirror = stSnrGetOrien.bMirror;
    }
    return s32Ret;
}

MI_S32 MI_SNR_SetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_SetPlaneMode_t stSnrSetPlaneMode;

    memset(&stSnrSetPlaneMode, 0, sizeof(MI_SNR_SetPlaneMode_t));
    stSnrSetPlaneMode.eSnrPadId = ePADId;
    stSnrSetPlaneMode.bEnable = bEnable;
    s32Ret = MI_SYSCALL(MI_SENSOR_SET_PLANE_MODE, &stSnrSetPlaneMode);
    return s32Ret;
}

MI_S32 MI_SNR_GetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_GetPlaneMode_t stSnrGetPlaneMode;

    memset(&stSnrGetPlaneMode, 0, sizeof(MI_SNR_GetPlaneMode_t));
    stSnrGetPlaneMode.eSnrPadId = ePADId;
    stSnrGetPlaneMode.bEnable = *pbEnable;
    s32Ret = MI_SYSCALL(MI_SENSOR_GET_PLANE_MODE, &stSnrGetPlaneMode);
    if (s32Ret == MI_SUCCESS)
    {
        *pbEnable = stSnrGetPlaneMode.bEnable;
    }
    return s32Ret;
}

MI_S32 MI_SNR_CustFunction(MI_SNR_PAD_ID_e ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
    MI_S32 s32Ret = MI_ERR_SNR_BUSY;
    MI_SNR_CustFunc_t stSnrCustFunc;

    memset(&stSnrCustFunc, 0, sizeof(MI_SNR_CustFunc_t));
    stSnrCustFunc.eSnrPadId = ePADId;
    stSnrCustFunc.u32CmdId = u32CmdId;
    stSnrCustFunc.u32DataSize = u32DataSize;
    stSnrCustFunc.eDir = eDir;
    stSnrCustFunc.pCustData = pCustData;
    s32Ret = MI_SYSCALL(MI_SENSOR_CUST_FUNCTION, &stSnrCustFunc);
    return s32Ret;
}

MI_S32 MI_SNR_InitDev(MI_SNR_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_SNR_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
