#ifndef _MIPITX_IOCTL_H_
#define _MIPITX_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_Mipitx_ChannelAttr_s
{
    MI_U32 u32Chnid;
    MI_MipiTx_ChannelAttr_t stChnAttr;
} MI_Mipitx_ChannelAttr_t;

typedef struct MI_Mipitx_TimingConfig_s
{
    MI_U32 u32Chnid;
    MI_MipiTx_TimingConfig_t stMipitxTiming;
} MI_Mipitx_TimingConfig_t;

#define MI_MIPITX_MI_MIPI_TX_CREATE_CHANNEL    _IOW('i', 0, MI_Mipitx_ChannelAttr_t)
#define MI_MIPITX_MI_MIPI_TX_DESTROY_CHANNEL   _IOW('i', 1, MI_U32)
#define MI_MIPITX_MI_MIPI_TX_GET_CHANNEL_ATTR  _IOWR('i', 2, MI_Mipitx_ChannelAttr_t)
#define MI_MIPITX_MI_MIPI_TX_START_CHANNEL     _IOW('i', 3, MI_U32)
#define MI_MIPITX_MI_MIPI_TX_STOP_CHANNEL      _IOW('i', 4, MI_U32)
#define MI_MIPITX_MI_MIPI_TX_GET_TIMING_CONFIG _IOWR('i', 5, MI_Mipitx_TimingConfig_t)
#define MI_MIPITX_MI_MIPI_TX_SET_TIMING_CONFIG _IOW('i', 6, MI_Mipitx_TimingConfig_t)

#endif
