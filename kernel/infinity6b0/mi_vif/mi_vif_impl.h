#ifndef _IMPL_VIF_MI_VIF_IMPL_H_
#define _IMPL_VIF_MI_VIF_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV u32VifDev);

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV u32VifDev);

MI_S32 MI_VIF_IMPL_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);

MI_S32 MI_VIF_IMPL_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);

MI_S32 MI_VIF_IMPL_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat);

MI_S32 MI_VIF_IMPL_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length);

MI_S32 MI_VIF_IMPL_DeInit(void);

MI_S32 MI_VIF_IMPL_Init(void);

#endif
