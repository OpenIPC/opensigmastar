#define MI_MODULE_NAME "mipitx"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_mipitx_datatype.h"
#include "mi_mipitx.h"
#include "mi_syscall.h"
#include "mipitx_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_MipiTx_CreateChannel(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_S32 s32Ret = -1608638460;
    MI_Mipitx_ChannelAttr_t stChnAttr;

    memset(&stChnAttr, 0, sizeof(MI_Mipitx_ChannelAttr_t));
    stChnAttr.u32Chnid = u32ChannelId;
    memcpy(&stChnAttr.stChnAttr, pstMipiTxChAttr, sizeof(MI_MipiTx_ChannelAttr_t));
    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_CREATE_CHANNEL, &stChnAttr);
    return s32Ret;
}

MI_S32 MI_MipiTx_DestroyChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = -1608638460;

    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_DESTROY_CHANNEL, &u32ChannelId);
    return s32Ret;
}

MI_S32 MI_MipiTx_GetChannelAttr(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_S32 s32Ret = -1608638460;
    MI_Mipitx_ChannelAttr_t stChnAttr;

    memset(&stChnAttr, 0, sizeof(MI_Mipitx_ChannelAttr_t));
    stChnAttr.u32Chnid = u32ChannelId;
    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_GET_CHANNEL_ATTR, &stChnAttr);
    memcpy(pstMipiTxChAttr, &stChnAttr.stChnAttr, sizeof(MI_MipiTx_ChannelAttr_t));
    return s32Ret;
}

MI_S32 MI_MipiTx_StartChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = -1608638460;

    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_START_CHANNEL, &u32ChannelId);
    return s32Ret;
}

MI_S32 MI_MipiTx_StopChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = -1608638460;

    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_STOP_CHANNEL, &u32ChannelId);
    return s32Ret;
}

MI_S32 MI_MipiTx_SetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pstMipiTimingCfg)
{
    MI_S32 s32Ret = -1608638460;
    MI_Mipitx_TimingConfig_t stMipiTiming;

    memset(&stMipiTiming, 0, sizeof(MI_Mipitx_TimingConfig_t));
    stMipiTiming.u32Chnid = u32ChannelId;
    stMipiTiming.stMipitxTiming = *pstMipiTimingCfg;
    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_SET_TIMING_CONFIG, &stMipiTiming);
    return s32Ret;
}

MI_S32 MI_MipiTx_GetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pstMipiTimingCfg)
{
    MI_S32 s32Ret = -1608638460;
    MI_Mipitx_TimingConfig_t stMipiTiming;

    memset(&stMipiTiming, 0, sizeof(MI_Mipitx_TimingConfig_t));
    stMipiTiming.u32Chnid = u32ChannelId;
    s32Ret = MI_SYSCALL(MI_MIPITX_MI_MIPI_TX_GET_TIMING_CONFIG, &stMipiTiming);
    *pstMipiTimingCfg = stMipiTiming.stMipitxTiming;
    return s32Ret;
}

MI_S32 MI_MipiTx_InitDev(MI_MipiTx_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    return 0;
}

MI_S32 MI_MipiTx_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}
