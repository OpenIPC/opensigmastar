#define MI_MODULE_NAME "ldc"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "ldc_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_CreateDevice_t stCreateDev;

    memset(&stCreateDev, 0, 4);
    stCreateDev.devId = devId;
    s32Ret = MI_SYSCALL(MI_LDC_CREATE_DEVICE, &stCreateDev);
    return s32Ret;
}

MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;

    s32Ret = MI_SYSCALL(MI_LDC_DESTROY_DEVICE, &devId);
    return s32Ret;
}

MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_CreateChannel_t stLdcChnAttr;

    memset(&stLdcChnAttr, 0, sizeof(MI_LDC_CreateChannel_t));
    DBG_INFO(69, "%s %d: create Chn\n", __FUNCTION__, 69);
    stLdcChnAttr.devId = devId;
    stLdcChnAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_CREATE_CHANNEL, &stLdcChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(77, "Dev %d Chn%d failed\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }
    return 0;
}

MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_DestroyChannel_t stDestroyChn;

    memset(&stDestroyChn, 0, sizeof(MI_LDC_DestroyChannel_t));
    DBG_INFO(91, "%s Function In\n", __FUNCTION__);
    stDestroyChn.chnId = chnId;
    stDestroyChn.devId = devId;
    s32Ret = MI_SYSCALL(MI_LDC_DESTROY_CHANNEL, &stDestroyChn);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(99, "Dev %d Chn%d failed\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }
    DBG_INFO(103, "%s Function Exit\n", __FUNCTION__);
    return 0;
}

MI_S32 MI_LDC_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pConfigAddr, MI_U32 u32ConfigSize)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_SetConfig_t stSetConf;

    DBG_INFO(113, "%s Function In\n", __FUNCTION__);
    memset(&stSetConf, 0, sizeof(MI_LDC_SetConfig_t));
    stSetConf.devId = devId;
    stSetConf.chnId = chnId;
    stSetConf.pConfAddr = pConfigAddr;
    stSetConf.u32Size = u32ConfigSize;
    s32Ret = MI_SYSCALL(MI_LDC_SET_CONFIG, &stSetConf);
    DBG_INFO(122, "%s Function Exit\n", __FUNCTION__);
    return s32Ret;
}

MI_S32 MI_LDC_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_Config_t *pstCfg, MI_U32 u32CfgNum)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_SetBatchViewConfig_t stSetConf;

    DBG_INFO(132, "%s Function In\n", __FUNCTION__);
    memset(&stSetConf, 0, sizeof(MI_LDC_SetBatchViewConfig_t));
    stSetConf.devId = devId;
    stSetConf.chnId = chnId;
    stSetConf.pstCfg = pstCfg;
    stSetConf.u32CfgNum = u32CfgNum;
    s32Ret = MI_SYSCALL(MI_LDC_SET_BATCH_VIEW_CONFIG, &stSetConf);
    DBG_INFO(141, "%s Function Exit\n", __FUNCTION__);
    return s32Ret;
}

MI_S32 MI_LDC_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_GetOutputPortAttr_t stLdcGetOutputAttr;

    memset(&stLdcGetOutputAttr, 0, sizeof(MI_LDC_GetOutputPortAttr_t));
    stLdcGetOutputAttr.devId = devId;
    stLdcGetOutputAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_GET_OUTPUT_PORT_ATTR, &stLdcGetOutputAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstOutputAttr, &stLdcGetOutputAttr.stGetOutputAttr, sizeof(MI_LDC_OutputPortAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_LDC_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_StartChannel_t stStarChn;

    memset(&stStarChn, 0, sizeof(MI_LDC_StartChannel_t));
    stStarChn.devId = devId;
    stStarChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_START_CHANNEL, &stStarChn);
    return s32Ret;
}

MI_S32 MI_LDC_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_StopChannel_t stStopChn;

    memset(&stStopChn, 0, sizeof(MI_LDC_StopChannel_t));
    stStopChn.devId = devId;
    stStopChn.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_STOP_CHANNEL, &stStopChn);
    return s32Ret;
}

MI_S32 MI_LDC_InitDev(MI_LDC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_LDC_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
