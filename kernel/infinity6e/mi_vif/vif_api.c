#include <linux/module.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "vif_ioctl.h"

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

#define MI_SYSCALL(request, arg)                    \
    ({                                              \
        MI_S32 _rval;                               \
        MI_DEVICE_Context_t _env;                   \
        MI_DEVICE_WrapperFunction_t _func;          \
        memset(&_env, 0, sizeof(_env));             \
        _func = MI_DEVICE_WrapperFunction(request); \
        _rval = _func(&_env, arg);                  \
        if (_env.pstMutex)                          \
            mutex_unlock(_env.pstMutex);            \
        _rval;                                      \
    })

MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_SetDevAttr_t stSetDevAttr;

    stSetDevAttr.u32VifDev = u32VifDev;
    stSetDevAttr.stDevAttr = *pstDevAttr;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_SET_DEV_ATTR, &stSetDevAttr);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetDevAttr);

MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t stGetDevAttr;

    memset(&stGetDevAttr, 0, sizeof(MI_VIF_GetDevAttr_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_GET_DEV_ATTR, &stGetDevAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstDevAttr, &stGetDevAttr.stDevAttr, sizeof(MI_VIF_DevAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetDevAttr);

MI_S32 MI_VIF_SetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e eMclk)
{
    MI_S32 s32Ret;
    MI_VIF_DevMclk_t stSetDevAttr;

    stSetDevAttr.u32VifDev = u32VifDev;
    stSetDevAttr.eMclk = eMclk;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_SET_DEV_MCLK, &stSetDevAttr);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetDevMclk);

MI_S32 MI_VIF_GetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e *peMclk)
{
    MI_S32 s32Ret;
    MI_VIF_DevMclk_t stGetDevAttr;

    memset(&stGetDevAttr, 0, sizeof(MI_VIF_DevMclk_t));
    stGetDevAttr.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_GET_DEV_MCLK, &stGetDevAttr);
    if (s32Ret == MI_SUCCESS)
        *peMclk = stGetDevAttr.eMclk;

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetDevMclk);

MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_EnableDev_t stEnableDev;

    stEnableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_ENABLE_DEV, &stEnableDev);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_EnableDev);

MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t stDisableDev;

    stDisableDev.u32VifDev = u32VifDev;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_DISABLE_DEV, &stDisableDev);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_DisableDev);

MI_S32 MI_VIF_SetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_VIF_ChnCfgAttr_t stSetChnPortAttr;

    stSetChnPortAttr.u32VifDev = u32VifDev;
    stSetChnPortAttr.u32VifChn = u32VifChn;
    memcpy(&stSetChnPortAttr.stAttr, pstChnAttr, sizeof(MI_VIF_ChnAttr_t));
    s32Ret = MI_SYSCALL(MI_VIF_CMD_SET_CHN_ATTR, &stSetChnPortAttr);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetChnAttr);

MI_S32 MI_VIF_GetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret;
    MI_VIF_ChnCfgAttr_t stGetChnPortAttr;

    memset(&stGetChnPortAttr, 0, sizeof(MI_VIF_ChnCfgAttr_t));
    stGetChnPortAttr.u32VifDev = u32VifDev;
    stGetChnPortAttr.u32VifChn = u32VifChn;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_GET_CHN_ATTR, &stGetChnPortAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstChnAttr, &stGetChnPortAttr.stAttr, sizeof(MI_VIF_ChnAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetChnAttr);

MI_S32 MI_VIF_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_SetChnPortAttr_t stSetChnPortAttr;

    stSetChnPortAttr.u32VifChn = u32VifChn;
    stSetChnPortAttr.u32ChnPort = u32ChnPort;
    stSetChnPortAttr.stAttr = *pstAttr;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_SET_CHN_PORT_ATTR, &stSetChnPortAttr);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetChnPortAttr);

MI_S32 MI_VIF_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr)
{
    MI_S32 s32Ret;
    MI_VIF_GetChnPortAttr_t stGetChnPortAttr;

    memset(&stGetChnPortAttr.stAttr, 0, sizeof(MI_VIF_ChnPortAttr_t));
    stGetChnPortAttr.u32VifChn = u32VifChn;
    stGetChnPortAttr.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_GET_CHN_PORT_ATTR, &stGetChnPortAttr);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstAttr, &stGetChnPortAttr.stAttr, sizeof(MI_VIF_ChnPortAttr_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetChnPortAttr);

MI_S32 MI_VIF_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_S32 s32Ret;
    MI_VIF_EnableChnPort_t stEnableChnPort;

    stEnableChnPort.u32VifChn = u32VifChn;
    stEnableChnPort.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_ENABLE_CHN_PORT, &stEnableChnPort);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_EnableChnPort);

MI_S32 MI_VIF_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort)
{
    MI_S32 s32Ret;
    MI_VIF_DisableChnPort_t stDisableChnPort;

    stDisableChnPort.u32VifChn = u32VifChn;
    stDisableChnPort.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_DISABLE_CHN_PORT, &stDisableChnPort);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_DisableChnPort);

MI_S32 MI_VIF_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t stQuery;

    memset(&stQuery, 0, sizeof(MI_VIF_Query_t));
    stQuery.u32VifChn = u32VifChn;
    stQuery.u32ChnPort = u32ChnPort;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_QUERY, &stQuery);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstStat, &stQuery.stStat, sizeof(MI_VIF_ChnPortStat_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_Query);

MI_S32 MI_VIF_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length)
{
    MI_S32 s32Ret;
    MI_VIF_Dev2SnrPadMux_t stDev2SnrPad;

    memset(&stDev2SnrPad, 0, sizeof(MI_VIF_Dev2SnrPadMux_t));
    stDev2SnrPad.pstVifDevMap = pstVifDevMap;
    stDev2SnrPad.u8Length = u8Length;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_SET_DEV2_SNR_PAD_MUX, &stDev2SnrPad);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetDev2SnrPadMux);

MI_S32 MI_VIF_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t stDev2SnrPad;

    stDev2SnrPad.u32Vifdev = u32Vifdev;
    memcpy(&stDev2SnrPad.pstVifDevStatus, pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));
    s32Ret = MI_SYSCALL(MI_VIF_CMD_GET_DEV_STATUS, &stDev2SnrPad);
    if (s32Ret == MI_SUCCESS)
        memcpy(pstVifDevStatus, &stDev2SnrPad.pstVifDevStatus, sizeof(MI_VIF_DevStatus_t));

    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_GetDevStatus);

MI_S32 MI_VIF_CallBackTask_Register(MI_VIF_CHN u32VifChn, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t stCallBackParam;

    stCallBackParam.u32VifChn = u32VifChn;
    stCallBackParam.stCallBackParam = pCallBackParam;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_CALL_BACK_TASK_REGISTER, &stCallBackParam);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_CallBackTask_Register);

MI_S32 MI_VIF_CallBackTask_UnRegister(MI_VIF_CHN u32VifChn, MI_VIF_CallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t stCallBackParam;

    stCallBackParam.u32VifChn = u32VifChn;
    stCallBackParam.stCallBackParam = pCallBackParam;
    s32Ret = MI_SYSCALL(MI_VIF_CMD_CALL_BACK_TASK_UN_REGISTER, &stCallBackParam);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_CallBackTask_UnRegister);

MI_S32 MI_VIF_SetChnPortCustInfo(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnCustInfo_t *pstCustInfo)
{
    MI_S32 s32Ret;
    MI_VIF_ChnCustInfocfg_t stSetChnCusInfocfg;

    stSetChnCusInfocfg.u32VifChn = u32VifChn;
    stSetChnCusInfocfg.u32ChnPort = u32ChnPort;
    memcpy(&stSetChnCusInfocfg.pstCustInfo, pstCustInfo, sizeof(MI_VIF_ChnCustInfo_t));
    s32Ret = MI_SYSCALL(MI_VIF_CMD_SET_CHN_PORT_CUST_INFO, &stSetChnCusInfocfg);
    return s32Ret;
}
EXPORT_SYMBOL(MI_VIF_SetChnPortCustInfo);

MI_S32 MI_VIF_InitDev(MI_VIF_InitParam_t *pstInitParam)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DeInitDev(void)
{
    return MI_SUCCESS;
}
