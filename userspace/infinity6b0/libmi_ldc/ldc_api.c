#define MI_MODULE_NAME "ldc"

#include <stdlib.h>
#include <sys/stat.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc.h"
#include "mi_print.h"
#include "mi_syscall_2019.h"
#include "ldc_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId, MI_LDC_WorkMode_e eWorkMode)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_CreateDevice_t stCreateDev;

    memset(&stCreateDev, 0, sizeof(MI_LDC_CreateDevice_t));
    stCreateDev.devId = devId;
    stCreateDev.eWorkMode = eWorkMode;
    s32Ret = MI_SYSCALL(MI_LDC_CREATE_DEVICE, &stCreateDev);
    return s32Ret;
}

MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;

    s32Ret = MI_SYSCALL(MI_LDC_DESTROY_DEVICE, &devId);
    return s32Ret;
}

MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChannelAttr_t *pstChnlAttr)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_CreateChannel_t stLdcChnAttr;

    memset(&stLdcChnAttr, 0, sizeof(MI_LDC_CreateChannel_t));
    DBG_INFO(87, "%s %d: create Chn\n", __FUNCTION__, 87);
    memcpy(&stLdcChnAttr.LdcChnattr, pstChnlAttr, sizeof(MI_LDC_ChannelAttr_t));
    stLdcChnAttr.devId = devId;
    stLdcChnAttr.chnId = chnId;
    s32Ret = MI_SYSCALL(MI_LDC_CREATE_CHANNEL, &stLdcChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(96, "Dev %d Chn%d failed\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }
    return 0;
}

MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_DestroyChannel_t stDestroyChn;

    memset(&stDestroyChn, 0, sizeof(MI_LDC_DestroyChannel_t));
    DBG_INFO(109, "%s Function In\n", __FUNCTION__);
    if (devId != 0)
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (chnId != 0)
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    stDestroyChn.chnId = chnId;
    stDestroyChn.devId = devId;
    s32Ret = MI_SYSCALL(MI_LDC_DESTROY_CHANNEL, &stDestroyChn);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(119, "Dev %d Chn%d failed\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }
    DBG_INFO(123, "%s Function Exit\n", __FUNCTION__);
    return 0;
}

MI_S32 MI_LDC_SetChnBin(MI_LDC_DEV devId, MI_LDC_CHN chnId, const MI_S8 *pConfigPath)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    struct stat statbuff;
    MI_U8 *pBufData = NULL;
    MI_S32 s32Fd = 0;
    MI_U32 u32Size = 0;

    if (pConfigPath == NULL)
    {
        DBG_ERR(139, "File path null!\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    DBG_INFO(142, "Read file %s\n", pConfigPath);
    memset(&statbuff, 0, sizeof(struct stat));
    if (stat(pConfigPath, &statbuff) < 0)
    {
        DBG_ERR(146, "Bb table file not exit!\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (statbuff.st_size == 0)
    {
        DBG_ERR(153, "File size is zero!\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    u32Size = statbuff.st_size;
    s32Fd = open(pConfigPath, 0);
    if (s32Fd < 0)
    {
        DBG_ERR(161, "Open file[%d] error!\n", s32Fd);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pBufData = malloc(u32Size);
    if (pBufData == NULL)
    {
        DBG_ERR(167, "Malloc error!\n");
        close(s32Fd);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    memset(pBufData, 0, u32Size);
    read(s32Fd, pBufData, u32Size);
    close(s32Fd);
    s32Ret = _MI_LDC_SetConfig(devId, chnId, pBufData, u32Size);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(179, "_MI_LDC_SetConfig error!\n");
        free(pBufData);
        return s32Ret;
    }
    free(pBufData);
    return 0;
}

MI_S32 MI_LDC_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_SetOutputPortAttr_t stSsetOutputAttr;

    memset(&stSsetOutputAttr, 0, sizeof(MI_LDC_SetOutputPortAttr_t));
    stSsetOutputAttr.devId = devId;
    stSsetOutputAttr.chnId = chnId;
    memcpy(&stSsetOutputAttr.stSetOutputAttr, pstOutputAttr, sizeof(MI_LDC_OutputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_LDC_SET_OUTPUT_PORT_ATTR, &stSsetOutputAttr);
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

MI_S32 _MI_LDC_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pConfAddr, MI_U32 u32Size)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;
    MI_LDC_SetConfig_t stSetConf;

    DBG_INFO(231, "%s Function In\n", __FUNCTION__);
    memset(&stSetConf, 0, sizeof(MI_LDC_SetConfig_t));
    stSetConf.devId = devId;
    stSetConf.chnId = chnId;
    stSetConf.pConfAddr = pConfAddr;
    stSetConf.u32Size = u32Size;
    s32Ret = MI_SYSCALL(MI_LDC_SET_CONFIG, &stSetConf);
    DBG_INFO(239, "%s Function Exit\n", __FUNCTION__);
    return s32Ret;
}
