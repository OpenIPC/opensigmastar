#define MI_MODULE_NAME "vif"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_vif.h"
#include "mi_syscall.h"
#include "vif_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_SetDevAttr_t stSetDevAttr;

    memset(&stSetDevAttr, 0, sizeof(MI_VIF_SetDevAttr_t));
    stSetDevAttr.u32VifDev = u32VifDev;
    stSetDevAttr.stDevAttr = *pstDevAttr;
    s32Ret = MI_SYSCALL(MI_VIF_SET_DEV_ATTR, &stSetDevAttr);
    return s32Ret;
}

MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_GetDevAttr_t stGetDevAttr;

    memset(&stGetDevAttr, 0, sizeof(MI_VIF_GetDevAttr_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_ATTR, &stGetDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstDevAttr, &stGetDevAttr.stDevAttr, sizeof(MI_VIF_DevAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_SetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e eMclk)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_DevMclk_t stSetDevAttr;

    memset(&stSetDevAttr, 0, sizeof(MI_VIF_DevMclk_t));
    stSetDevAttr.u32VifDev = u32VifDev;
    stSetDevAttr.eMclk = eMclk;
    s32Ret = MI_SYSCALL(MI_VIF_SET_DEV_MCLK, &stSetDevAttr);
    return s32Ret;
}

MI_S32 MI_VIF_GetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e *peMclk)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_DevMclk_t stGetDevAttr;

    memset(&stGetDevAttr, 0, sizeof(MI_VIF_DevMclk_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_MCLK, &stGetDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        *peMclk = stGetDevAttr.eMclk;
    }
    return s32Ret;
}

MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_EnableDev_t stEnableDev;

    stEnableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_ENABLE_DEV, &stEnableDev);
    return s32Ret;
}

MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_DisableDev_t stDisableDev;

    stDisableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_DISABLE_DEV, &stDisableDev);
    return s32Ret;
}

MI_S32 MI_VIF_SetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_ChnCfgAttr_t stSetChnPortAttr;

    memset(&stSetChnPortAttr, 0, sizeof(MI_VIF_ChnCfgAttr_t));
    stSetChnPortAttr.u32VifDev = u32VifDev;
    stSetChnPortAttr.u32VifChn = u32VifChn;
    memcpy(&stSetChnPortAttr.stAttr, pstChnAttr, sizeof(MI_VIF_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_SET_CHN_ATTR, &stSetChnPortAttr);
    return s32Ret;
}

MI_S32 MI_VIF_GetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_ChnCfgAttr_t stGetChnPortAttr;

    memset(&stGetChnPortAttr, 0, sizeof(MI_VIF_ChnCfgAttr_t));
    stGetChnPortAttr.u32VifDev = u32VifDev;
    stGetChnPortAttr.u32VifChn = u32VifChn;
    s32Ret = MI_SYSCALL(MI_VIF_GET_CHN_ATTR, &stGetChnPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnAttr, &stGetChnPortAttr.stAttr, sizeof(MI_VIF_ChnAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_SetChnPortAttr_t stSetChnPortAttr;

    memset(&stSetChnPortAttr, 0, sizeof(MI_VIF_SetChnPortAttr_t));
    stSetChnPortAttr.u32VifChn = u32VifChn;
    stSetChnPortAttr.u32ChnPort = u32ChnPort;
    stSetChnPortAttr.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_VIF_SET_CHN_PORT_ATTR, &stSetChnPortAttr);
    return s32Ret;
}

MI_S32 MI_VIF_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_GetChnPortAttr_t stGetChnPortAttr;

    memset(&stGetChnPortAttr, 0, sizeof(MI_VIF_GetChnPortAttr_t));
    stGetChnPortAttr.u32ChnPort = u32ChnPort;
    stGetChnPortAttr.u32VifChn = u32VifChn;
    s32Ret = MI_SYSCALL(MI_VIF_GET_CHN_PORT_ATTR, &stGetChnPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetChnPortAttr.stAttr, sizeof(MI_VIF_ChnPortAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_EnableChnPort_t stEnableChnPort;

    memset(&stEnableChnPort, 0, sizeof(MI_VIF_EnableChnPort_t));
    stEnableChnPort.u32VifChn = u32VifChn;
    stEnableChnPort.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_ENABLE_CHN_PORT, &stEnableChnPort);
    return s32Ret;
}

MI_S32 MI_VIF_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_DisableChnPort_t stDisableChnPort;

    memset(&stDisableChnPort, 0, sizeof(MI_VIF_DisableChnPort_t));
    stDisableChnPort.u32VifChn = u32VifChn;
    stDisableChnPort.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_DISABLE_CHN_PORT, &stDisableChnPort);
    return s32Ret;
}

MI_S32 MI_VIF_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_Query_t stQuery;

    memset(&stQuery, 0, sizeof(MI_VIF_Query_t));
    stQuery.u32VifChn = u32VifChn;
    stQuery.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStat, &stQuery.stStat, sizeof(MI_VIF_ChnPortStat_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_Dev2SnrPadMux_t stDev2SnrPad;

    memset(&stDev2SnrPad, 0, sizeof(MI_VIF_Dev2SnrPadMux_t));
    stDev2SnrPad.pstVifDevMap = pstVifDevMap;
    stDev2SnrPad.u8Length = u8Length;
    s32Ret = MI_SYSCALL(MI_VIF_SET_DEV2_SNR_PAD_MUX, &stDev2SnrPad);
    return s32Ret;
}

MI_S32 MI_VIF_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_GetDevStatus_t stDev2SnrPad;

    memset(&stDev2SnrPad, 0, sizeof(MI_VIF_GetDevStatus_t));
    stDev2SnrPad.u32Vifdev = u32Vifdev;
    memcpy(&stDev2SnrPad.pstVifDevStatus, pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    s32Ret = MI_SYSCALL(MI_VIF_GET_DEV_STATUS, &stDev2SnrPad);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVifDevStatus, &stDev2SnrPad.pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    }
    return s32Ret;
}

MI_S32 MI_VIF_CallBackTask_Register(MI_VIF_CHN u32VifChn, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsPrintf("MI_VIF_CallBackTask_Register no kernel mode\n");
    return s32Ret;
}

MI_S32 MI_VIF_CallBackTask_UnRegister(MI_VIF_CHN u32VifChn, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsPrintf("MI_VIF_CallBackTask_UnRegister no kernel mode\n");
    return s32Ret;
}

MI_S32 MI_VIF_SetChnPortCustInfo(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnCustInfo_t *pstCustInfo)
{
    MI_S32 s32Ret = MI_ERR_VIF_BUSY;
    MI_VIF_ChnCustInfocfg_t stSetChnCusInfocfg;

    memset(&stSetChnCusInfocfg, 0, 4);
    stSetChnCusInfocfg.u32VifChn = u32VifChn;
    stSetChnCusInfocfg.u32ChnPort = u32ChnPort;
    stSetChnCusInfocfg.pstCustInfo.u32IrBrightness = pstCustInfo->u32IrBrightness;
    s32Ret = MI_SYSCALL(MI_VIF_SET_CHN_PORT_CUST_INFO, &stSetChnCusInfocfg);
    return s32Ret;
}

MI_S32 MI_VIF_InitDev(MI_VIF_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_VIF_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
