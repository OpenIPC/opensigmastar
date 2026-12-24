#define MI_MODULE_NAME "mipitx"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_mipitx_datatype.h"
#include "mipitx_ioctl.h"
#include "mi_syscall.h"

#define MI_MIPITX_CREATE_CHANNEL    _IOW('i', 0, MI_Mipitx_ChannelAttr_t)
#define MI_MIPITX_DESTROY_CHANNEL   _IOW('i', 1, MI_U32)
#define MI_MIPITX_GET_CHANNEL_ATTR  _IOWR('i', 2, MI_Mipitx_ChannelAttr_t)
#define MI_MIPITX_START_CHANNEL     _IOW('i', 3, MI_U32)
#define MI_MIPITX_STOP_CHANNEL      _IOW('i', 4, MI_U32)
#define MI_MIPITX_GET_TIMING_CONFIG _IOWR('i', 5, MI_Mipitx_TimingConfig_t)
#define MI_MIPITX_SET_TIMING_CONFIG _IOW('i', 6, MI_Mipitx_TimingConfig_t)

MI_MODULE_DEFINE()

#define _MI_WRAPPER_DEVICE_Open(bGetPid) _MI_WRAPPER_DEVICE_Open(TRUE)

MI_S32 MI_MipiTx_CreateChannel(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_ChannelAttr_t stChnAttr;

    if (pstMipiTxChAttr == NULL)
    {
        return MI_ERR_MIPITX_NULL_PTR;
    }

    stChnAttr.u32Chnid = u32ChannelId;
    memcpy(&stChnAttr.stChnAttr, pstMipiTxChAttr, sizeof(stChnAttr.stChnAttr));

    s32Ret = MI_SYSCALL(0, MI_MIPITX_CREATE_CHANNEL, &stChnAttr);

    return s32Ret;
}

MI_S32 MI_MipiTx_DestroyChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_MIPITX_DESTROY_CHANNEL, &u32ChannelId);

    return s32Ret;
}

MI_S32 MI_MipiTx_GetChannelAttr(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_ChannelAttr_t stChnAttr;

    if (pstMipiTxChAttr == NULL)
    {
        return MI_ERR_MIPITX_NULL_PTR;
    }

    memset(&stChnAttr, 0, sizeof(MI_Mipitx_ChannelAttr_t));

    stChnAttr.u32Chnid = u32ChannelId;
    s32Ret = MI_SYSCALL(0, MI_MIPITX_GET_CHANNEL_ATTR, &stChnAttr);

    memcpy(pstMipiTxChAttr, &stChnAttr.stChnAttr, sizeof(stChnAttr.stChnAttr));

    return s32Ret;
}

MI_S32 MI_MipiTx_StartChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_MIPITX_START_CHANNEL, &u32ChannelId);

    return s32Ret;
}

MI_S32 MI_MipiTx_StopChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_MIPITX_STOP_CHANNEL, &u32ChannelId);

    return s32Ret;
}

MI_S32 MI_MipiTx_SetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pstMipiTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_TimingConfig_t stMipiTiming;

    if (pstMipiTimingCfg == NULL)
    {
        return MI_ERR_MIPITX_NULL_PTR;
    }

    memset(&stMipiTiming, 0, sizeof(MI_Mipitx_TimingConfig_t));

    stMipiTiming.u32Chnid = u32ChannelId;
    memcpy(&stMipiTiming.stMipitxTiming, pstMipiTimingCfg, sizeof(stMipiTiming.stMipitxTiming));
    s32Ret = MI_SYSCALL(0, MI_MIPITX_SET_TIMING_CONFIG, &stMipiTiming);

    return s32Ret;
}

MI_S32 MI_MipiTx_GetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pstMipiTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_TimingConfig_t stMipiTiming;

    if (pstMipiTimingCfg == NULL)
    {
        return MI_ERR_MIPITX_NULL_PTR;
    }

    memset(&stMipiTiming, 0, sizeof(MI_Mipitx_TimingConfig_t));

    stMipiTiming.u32Chnid = u32ChannelId;
    s32Ret = MI_SYSCALL(0, MI_MIPITX_GET_TIMING_CONFIG, &stMipiTiming);

    *pstMipiTimingCfg = stMipiTiming.stMipitxTiming;

    return s32Ret;
}

MI_S32 MI_MipiTx_InitDev(MI_MipiTx_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_WRAPPER_DEVICE_Open(TRUE) < 0)
    {
        return E_MI_ERR_FAILED;
    }

    return s32Ret;
}

MI_S32 MI_MipiTx_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
