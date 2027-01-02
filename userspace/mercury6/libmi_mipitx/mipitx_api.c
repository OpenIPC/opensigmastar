#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_mipitx version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181448
#define MI_MODULE_NAME "mipitx"

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_mipitx_datatype.h"
#include "mipitx_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 MI_MipiTx_CreateChannel(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_ChannelAttr_t stChnAttr;

#ifdef CHIP_IFORD
    memset(&stChnAttr, 0, sizeof(MI_Mipitx_ChannelAttr_t));
#endif
    stChnAttr.u32Chnid = u32ChannelId;
    memcpy(&stChnAttr.stChnAttr, pstMipiTxChAttr, sizeof(MI_MipiTx_ChannelAttr_t));

    s32Ret = MI_SYSCALL(MI_MIPITX_CREATE_CHANNEL, &stChnAttr);

    return s32Ret;
}

MI_S32 MI_MipiTx_DestroyChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_MIPITX_DESTROY_CHANNEL, &u32ChannelId);

    return s32Ret;
}

MI_S32 MI_MipiTx_GetChannelAttr(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_ChannelAttr_t stChnAttr;

    memset(&stChnAttr, 0, sizeof(MI_Mipitx_ChannelAttr_t));

    stChnAttr.u32Chnid = u32ChannelId;
    s32Ret = MI_SYSCALL(MI_MIPITX_GET_CHANNEL_ATTR, &stChnAttr);

    memcpy(pstMipiTxChAttr, &stChnAttr.stChnAttr, sizeof(MI_MipiTx_ChannelAttr_t));

    return s32Ret;
}

MI_S32 MI_MipiTx_StartChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_MIPITX_START_CHANNEL, &u32ChannelId);

    return s32Ret;
}

MI_S32 MI_MipiTx_StopChannel(MI_U32 u32ChannelId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_MIPITX_STOP_CHANNEL, &u32ChannelId);

    return s32Ret;
}

MI_S32 MI_MipiTx_SetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pstMipiTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_TimingConfig_t stMipiTiming;

    memset(&stMipiTiming, 0, sizeof(MI_Mipitx_TimingConfig_t));

    stMipiTiming.u32Chnid = u32ChannelId;
    memcpy(&stMipiTiming.stMipitxTiming, pstMipiTimingCfg, sizeof(MI_MipiTx_TimingConfig_t));
    s32Ret = MI_SYSCALL(MI_MIPITX_SET_TIMING_CONFIG, &stMipiTiming);

    return s32Ret;
}

MI_S32 MI_MipiTx_GetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pstMipiTimingCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_Mipitx_TimingConfig_t stMipiTiming;

    memset(&stMipiTiming, 0, sizeof(MI_Mipitx_TimingConfig_t));

    stMipiTiming.u32Chnid = u32ChannelId;
    s32Ret = MI_SYSCALL(MI_MIPITX_GET_TIMING_CONFIG, &stMipiTiming);

    memcpy(pstMipiTimingCfg, &stMipiTiming.stMipitxTiming, sizeof(MI_MipiTx_TimingConfig_t));

    return s32Ret;
}

MI_S32 MI_MipiTx_InitDev(MI_MipiTx_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

#ifdef CHIP_IFORD
    if (_MI_WRAPPER_DEVICE_Open() < 0)
#else
    _MI_WRAPPER_DEVICE_Open();
    if (stDeviceAttr.midev_fd < 0)
#endif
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
