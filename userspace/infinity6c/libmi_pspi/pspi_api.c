#define MI_MODULE_NAME "pspi"

#include "mi_common_datatype.h"
#include "mi_pspi_datatype.h"
#include "pspi_ioctl.h"
#include "mi_syscall.h"

#define MI_PSPI_TRANSFER        _IOW('i', 0, MI_PSPI_TRANSFER_t)
#define MI_PSPI_CREATE_DEVICE   _IOW('i', 1, MI_PSPI_CREATE_DEVICE_t)
#define MI_PSPI_DESTROY_DEVICE  _IOW('i', 2, MI_PSPI_DESTROY_DEVICE_t)
#define MI_PSPI_SET_DEV_ATTR    _IOW('i', 3, MI_PSPI_CONFIG_PARAM_t)
#define MI_PSPI_ENABLE          _IOW('i', 4, MI_PSPI_ENABLE_DISABLE)
#define MI_PSPI_DISABLE         _IOW('i', 5, MI_PSPI_ENABLE_DISABLE)
#define MI_PSPI_SET_OUTPUT_ATTR _IOW('i', 6, MI_PSPI_OutputAttr_t)

MI_MODULE_DEFINE()

MI_S32 MI_PSPI_CreateDevice(MI_PSPI_DEV stPspiDev, MI_PSPI_Param_t *stSpiParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_CREATE_DEVICE_t stInitData;

    if (stSpiParam == NULL)
    {
        return MI_ERR_PSPI_NULL_PTR;
    }

    stInitData.stPspiDev = stPspiDev;
    memcpy(&stInitData.stSpiParam, stSpiParam, sizeof(stInitData.stSpiParam));
    s32Ret = MI_SYSCALL(MI_PSPI_CREATE_DEVICE, &stInitData);

    return s32Ret;
}

MI_S32 MI_PSPI_DestroyDevice(MI_PSPI_DEV stPspiDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_DESTROY_DEVICE_t stDeInitData;

    stDeInitData.stPspiDev = stPspiDev;
    s32Ret = MI_SYSCALL(MI_PSPI_DESTROY_DEVICE, &stDeInitData);

    return s32Ret;
}

MI_S32 MI_PSPI_Transfer(MI_PSPI_DEV stPspiDev, MI_PSPI_Msg_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_TRANSFER_t stParam;

    if (pstParam == NULL)
    {
        return MI_ERR_PSPI_NULL_PTR;
    }

    stParam.stPspiDev = stPspiDev;
    memcpy(&stParam.pspi_msg, pstParam, sizeof(stParam.pspi_msg));
    s32Ret = MI_SYSCALL(MI_PSPI_TRANSFER, &stParam);

    return s32Ret;
}

MI_S32 MI_PSPI_SetDevAttr(MI_PSPI_DEV stPspiDev, MI_PSPI_Param_t *stSpiParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_CONFIG_PARAM_t stConfig;

    if (stSpiParam == NULL)
    {
        return MI_ERR_PSPI_NULL_PTR;
    }

    stConfig.stPspiDev = stPspiDev;
    memcpy(&stConfig.stSpiParam, stSpiParam, sizeof(stConfig.stSpiParam));
    s32Ret = MI_SYSCALL(MI_PSPI_SET_DEV_ATTR, &stConfig);

    return s32Ret;
}

MI_S32 MI_PSPI_Enable(MI_PSPI_DEV stPspiDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_ENABLE_DISABLE enable;

    enable.stPspiDev = stPspiDev;
    s32Ret = MI_SYSCALL(MI_PSPI_ENABLE, &enable);

    return s32Ret;
}

MI_S32 MI_PSPI_Disable(MI_PSPI_DEV stPspiDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_ENABLE_DISABLE disable;

    disable.stPspiDev = stPspiDev;
    s32Ret = MI_SYSCALL(MI_PSPI_DISABLE, &disable);

    return s32Ret;
}

MI_S32 MI_PSPI_SetOutputAttr(MI_PSPI_OutputAttr_t *stOutputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_PSPI_OutputAttr_t stAttr;

    if (stOutputAttr == NULL)
    {
        return MI_ERR_PSPI_NULL_PTR;
    }

    memcpy(&stAttr, stOutputAttr, sizeof(stAttr));
    s32Ret = MI_SYSCALL(MI_PSPI_SET_OUTPUT_ATTR, &stAttr);

    return s32Ret;
}
