#define MI_MODULE_NAME "sensor"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sensor_datatype.h"
#include "sensor_ioctl.h"
#include "mi_syscall.h"

#define MI_SENSOR_ENABLE              _IOW('i', 0, MI_SENSOR_Enable_t)
#define MI_SENSOR_DISABLE             _IOW('i', 1, MI_SENSOR_Disable_t)
#define MI_SENSOR_GET_PAD_INFO        _IOWR('i', 2, MI_SENSOR_GetPadInfo_t)
#define MI_SENSOR_GET_PLANE_INFO      _IOWR('i', 3, MI_SENSOR_GetPlaneInfo_t)
#define MI_SENSOR_GET_FPS             _IOWR('i', 4, MI_SENSOR_GetFps_t)
#define MI_SENSOR_SET_FPS             _IOW('i', 5, MI_SENSOR_SetFps_t)
#define MI_SENSOR_GET_ANADEC_SRC_ATTR _IOWR('i', 6, MI_SENSOR_AnadecSrcAttr_t)
#define MI_SENSOR_SET_ANADEC_SRC_ATTR _IOWR('i', 7, MI_SENSOR_AnadecSrcAttr_t)
#define MI_SENSOR_QUERY_RES_COUNT     _IOWR('i', 8, MI_SENSOR_QueryResCount_t)
#define MI_SENSOR_GET_RES             _IOWR('i', 9, MI_SENSOR_GetRes_t)
#define MI_SENSOR_GET_CUR_RES         _IOWR('i', 10, MI_SENSOR_GetCurRes_t)
#define MI_SENSOR_SET_RES             _IOW('i', 11, MI_SENSOR_SetRes_t)
#define MI_SENSOR_SET_ORIEN           _IOW('i', 12, MI_SENSOR_SetOrien_t)
#define MI_SENSOR_GET_ORIEN           _IOWR('i', 13, MI_SENSOR_GetOrien_t)
#define MI_SENSOR_SET_PLANE_MODE      _IOW('i', 14, MI_SENSOR_SetPlaneMode_t)
#define MI_SENSOR_GET_PLANE_MODE      _IOWR('i', 15, MI_SENSOR_GetPlaneMode_t)
#define MI_SENSOR_CUST_FUNC           _IOWR('i', 16, MI_SENSOR_CustFunc_t)

MI_MODULE_DEFINE()

MI_S32 MI_SNR_Enable(MI_SNR_PADID ePADId)
{
    MI_S32 s32Ret;
    MI_SENSOR_Enable_t stSnrEnable;

    stSnrEnable.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_ENABLE, &stSnrEnable);

    return s32Ret;
}

MI_S32 MI_SNR_Disable(MI_SNR_PADID ePADId)
{
    MI_S32 s32Ret;
    MI_SENSOR_Disable_t stSnrDisable;

    stSnrDisable.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_DISABLE, &stSnrDisable);

    return s32Ret;
}

MI_S32 MI_SNR_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPadInfo_t stSnrGetPadInfo;

    memcpy(&stSnrGetPadInfo.stPadInfo, pstPadInfo, sizeof(stSnrGetPadInfo.stPadInfo));
    stSnrGetPadInfo.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_PAD_INFO, &stSnrGetPadInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPadInfo, &stSnrGetPadInfo.stPadInfo, sizeof(stSnrGetPadInfo.stPadInfo));
    }

    return s32Ret;
}

MI_S32 MI_SNR_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPlaneInfo_t stSnrGetPlaneInfo;

    stSnrGetPlaneInfo.eSnrPadId = ePADId;
    stSnrGetPlaneInfo.u32PlaneId = u32PlaneID;
    stSnrGetPlaneInfo.stPlaneInfo = *pstPlaneInfo;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_PLANE_INFO, &stSnrGetPlaneInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPlaneInfo, &stSnrGetPlaneInfo.stPlaneInfo, sizeof(stSnrGetPlaneInfo.stPlaneInfo));
    }

    return s32Ret;
}

MI_S32 MI_SNR_GetFps(MI_SNR_PADID ePADId, MI_U32 *pFps)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetFps_t stSnrGetFps;

    stSnrGetFps.eSnrPadId = ePADId;
    stSnrGetFps.u32Fps = *pFps;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_FPS, &stSnrGetFps);
    if (s32Ret == MI_SUCCESS)
    {
        *pFps = stSnrGetFps.u32Fps;
    }

    return s32Ret;
}

MI_S32 MI_SNR_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetFps_t stSnrSetFps;

    stSnrSetFps.eSnrPadId = ePADId;
    stSnrSetFps.u32Fps = u32Fps;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_SET_FPS, &stSnrSetFps);

    return s32Ret;
}

MI_S32 MI_SNR_GetAnadecSrcAttr(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MI_S32 s32Ret;
    MI_SENSOR_AnadecSrcAttr_t stSnrGeAnadecSrcType;

    memcpy(&stSnrGeAnadecSrcType.stSrcType, pstSrcAttr, sizeof(stSnrGeAnadecSrcType.stSrcType));
    stSnrGeAnadecSrcType.eSnrPadId = ePADId;
    stSnrGeAnadecSrcType.u32PlaneId = u32PlaneID;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_ANADEC_SRC_ATTR, &stSnrGeAnadecSrcType);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstSrcAttr, &stSnrGeAnadecSrcType.stSrcType, sizeof(stSnrGeAnadecSrcType.stSrcType));
    }

    return s32Ret;
}

MI_S32 MI_SNR_SetAnadecSrcAttr(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MI_S32 s32Ret;
    MI_SENSOR_AnadecSrcAttr_t stSnrGeAnadecSrcType;

    memcpy(&stSnrGeAnadecSrcType.stSrcType, pstSrcAttr, sizeof(stSnrGeAnadecSrcType.stSrcType));
    stSnrGeAnadecSrcType.eSnrPadId = ePADId;
    stSnrGeAnadecSrcType.u32PlaneId = u32PlaneID;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_SET_ANADEC_SRC_ATTR, &stSnrGeAnadecSrcType);

    return s32Ret;
}

MI_S32 MI_SNR_QueryResCount(MI_SNR_PADID ePADId, MI_U32 *pu32ResCount)
{
    MI_S32 s32Ret;
    MI_SENSOR_QueryResCount_t stSnrQureyResCnt;

    stSnrQureyResCnt.eSnrPadId = ePADId;
    stSnrQureyResCnt.u32ResCount = *pu32ResCount;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_QUERY_RES_COUNT, &stSnrQureyResCnt);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32ResCount = stSnrQureyResCnt.u32ResCount;
    }

    return s32Ret;
}

MI_S32 MI_SNR_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetRes_t stSnrGetRes;

    memset(&stSnrGetRes, 0, sizeof(MI_SENSOR_GetRes_t));
    stSnrGetRes.eSnrPadId = ePADId;
    stSnrGetRes.u8ResIndex = u8ResIdx;
    memcpy(&stSnrGetRes.stSnrRes, pstRes, sizeof(stSnrGetRes.stSnrRes));
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_RES, &stSnrGetRes);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRes, &stSnrGetRes.stSnrRes, sizeof(stSnrGetRes.stSnrRes));
    }

    return s32Ret;
}

MI_S32 MI_SNR_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetCurRes_t stSnrGetCurRes;

    memset(&stSnrGetCurRes, 0, sizeof(MI_SENSOR_GetCurRes_t));
    stSnrGetCurRes.eSnrPadId = ePADId;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_CUR_RES, &stSnrGetCurRes);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstCurRes, &stSnrGetCurRes.stSnrRes, sizeof(stSnrGetCurRes.stSnrRes));
        memcpy(pu8CurResIdx, &stSnrGetCurRes.u8ResIndex, sizeof(stSnrGetCurRes.u8ResIndex));
    }

    return s32Ret;
}

MI_S32 MI_SNR_SetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetRes_t stSnrSetRes;

    memset(&stSnrSetRes, 0, sizeof(MI_SENSOR_SetRes_t));
    stSnrSetRes.eSnrPadId = ePADId;
    stSnrSetRes.u8ResIndex = u8ResIdx;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_SET_RES, &stSnrSetRes);

    return s32Ret;
}

MI_S32 MI_SNR_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetOrien_t stSnrSetOrien;

    memset(&stSnrSetOrien, 0, sizeof(MI_SENSOR_SetOrien_t));
    stSnrSetOrien.eSnrPadId = ePADId;
    stSnrSetOrien.bMirror = bMirror;
    stSnrSetOrien.bFlip = bFlip;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_SET_ORIEN, &stSnrSetOrien);

    return s32Ret;
}

MI_S32 MI_SNR_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *bMirror, MI_BOOL *bFlip)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetOrien_t stSnrGetOrien;

    memset(&stSnrGetOrien, 0, sizeof(MI_SENSOR_GetOrien_t));
    stSnrGetOrien.eSnrPadId = ePADId;
    stSnrGetOrien.bFlip = *bFlip;
    stSnrGetOrien.bMirror = *bMirror;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_ORIEN, &stSnrGetOrien);
    if (s32Ret == MI_SUCCESS)
    {
        *bFlip = stSnrGetOrien.bFlip;
        *bMirror = stSnrGetOrien.bMirror;
    }

    return s32Ret;
}

MI_S32 MI_SNR_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetPlaneMode_t stSnrSetPlaneMode;

    memset(&stSnrSetPlaneMode, 0, sizeof(MI_SENSOR_SetPlaneMode_t));
    stSnrSetPlaneMode.eSnrPadId = ePADId;
    stSnrSetPlaneMode.bEnable = bEnable;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_SET_PLANE_MODE, &stSnrSetPlaneMode);

    return s32Ret;
}

MI_S32 MI_SNR_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPlaneMode_t stSnrGetPlaneMode;

    memset(&stSnrGetPlaneMode, 0, sizeof(MI_SENSOR_GetPlaneMode_t));
    stSnrGetPlaneMode.eSnrPadId = ePADId;
    stSnrGetPlaneMode.bEnable = *pbEnable;
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_GET_PLANE_MODE, &stSnrGetPlaneMode);
    if (s32Ret == MI_SUCCESS)
    {
        *pbEnable = stSnrGetPlaneMode.bEnable;
    }

    return s32Ret;
}

#ifdef CHIP_IFADO
#include "mi_sys_share.h"
#endif

MI_S32 MI_SNR_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
    MI_S32 s32Ret;
    MI_SENSOR_CustFunc_t stSnrCustFunc;
#ifdef CHIP_IFORD
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_SNR_BUSY;
#endif

    stSnrCustFunc.eSnrPadId = ePADId;
    stSnrCustFunc.u32CmdId = u32CmdId;
    stSnrCustFunc.u32DataSize = u32DataSize;
    stSnrCustFunc.pCustData = pCustData;
    stSnrCustFunc.eDir = eDir;
#ifdef CHIP_IFORD
    if (MI_SYS_ENV_NEEDS_SHARE(eRunEnv))
    {
        MI_SYS_Share_t stShare;

        if (MI_SYS_ShareData(&stShare, pCustData, u32DataSize) != MI_SUCCESS)
            return MI_ERR_SNR_NOMEM;
        stSnrCustFunc.pCustData = (void *)(MI_VIRT)stShare.phyAddr;
        s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_CUST_FUNC, &stSnrCustFunc);
        if (stShare.phyAddr && eDir == E_MI_SNR_CUSTDATA_TO_USER)
            memcpy(pCustData, stShare.pVirAddr, u32DataSize);
        MI_SYS_UnshareData(&stShare);

        return s32Ret;
    }
#elif defined(CHIP_IFADO)
    if (pCustData && u32DataSize && MI_SYS_IsBesideRtos())
    {
        MI_SYS_Share_t stShare;

        if (MI_SYS_ShareData(&stShare, pCustData, u32DataSize) != E_MI_SYS_SHARE_OK)
            return MI_ERR_SNR_NOMEM;
        stSnrCustFunc.pCustData = (void *)(MI_VIRT)stShare.phyAddr;
        s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_CUST_FUNC, &stSnrCustFunc);
        if (eDir == E_MI_SNR_CUSTDATA_TO_USER)
        {
            MI_SYS_FlushInvCache(stShare.pVirAddr, stShare.u32Size);
            memcpy(pCustData, stShare.pVirAddr, u32DataSize);
        }
        MI_SYS_UnshareData(&stShare);

        return s32Ret;
    }
#endif
    s32Ret = MI_SYSCALL(MI_SOC_ID(ePADId), MI_SENSOR_CUST_FUNC, &stSnrCustFunc);

    return s32Ret;
}

MI_S32 MI_SNR_InitDev(MI_SNR_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _MI_WRAPPER_DEVICE_Open(TRUE);
    if (stDeviceAttr.midev_fd < 0)
    {
        s32Ret = E_MI_ERR_FAILED;
    }

    return s32Ret;
}

MI_S32 MI_SNR_DeInitDev(void)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
