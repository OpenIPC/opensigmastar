#ifndef _MIPITX_IOCTL_H_
#define _MIPITX_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_mipitx_datatype.h"

struct MI_Mipitx_ChannelAttr_s
{
    MI_U32 u32Chnid;
    MI_MipiTx_ChannelAttr_t stChnAttr;
};

typedef struct MI_Mipitx_ChannelAttr_s MI_Mipitx_ChannelAttr_t;

struct MI_Mipitx_TimingConfig_s
{
    MI_U32 u32Chnid;
    MI_MipiTx_TimingConfig_t stMipitxTiming;
};

typedef struct MI_Mipitx_TimingConfig_s MI_Mipitx_TimingConfig_t;

#endif
