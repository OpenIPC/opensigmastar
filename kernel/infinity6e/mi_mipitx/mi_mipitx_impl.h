#ifndef _MI_MIPITX_IMPL_H_
#define _MI_MIPITX_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_mipitx_datatype.h"

MI_S32 MI_MipiTx_IMPL_CreateChannel(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr);

MI_S32 MI_MipiTx_IMPL_DestroyChannel(MI_U32 u32ChannelId);

MI_S32 MI_MipiTx_IMPL_GetChannelAttr(MI_U32 u32ChannelId, MI_MipiTx_ChannelAttr_t *pstMipiTxChAttr);

MI_S32 MI_MipiTx_IMPL_StartChannel(MI_U32 u32ChannelId);

MI_S32 MI_MipiTx_IMPL_StopChannel(MI_U32 u32ChannelId);

MI_S32 MI_MipiTx_IMPL_SetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pMipiTimingCfg);

MI_S32 MI_MipiTx_IMPL_GetTimingConfig(MI_U32 u32ChannelId, MI_MipiTx_TimingConfig_t *pMipiTimingCfg);

MI_S32 MI_MipiTx_IMPL_Init(void);

MI_S32 MI_MipiTx_IMPL_DeInit(void);

#endif
