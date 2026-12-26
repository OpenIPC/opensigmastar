#ifndef _HAL_VIF_AI_H_
#define _HAL_VIF_AI_H_


#include "cam_os_wrapper.h"
#include "hal_vif_ai_datatype.h"

void HAL_VIF_IqCfgUpdateMode(VIF_StaUpdateCfg_t *sta_cfg);

void HAL_VIF_IqUpdateStopP23(u8 en);

void HAL_VIF_AeGainSetP3(aegcfg_t *cfg);

void HAL_VIF_AeGainSetP7(aegcfg_t *cfg);

void HAL_VIF_WbGainSetP3(wbgcfg_t *cfg);

void HAL_VIF_WbGainSetP7(wbgcfg_t *cfg);

void HAL_VIF_OgoCfgSetP3(ogocfg_t *cfg);

void HAL_VIF_OgoCfgSetP7(ogocfg_t *cfg);

void HAL_VIF_AiPipeFmtSet(u8 pipe, u8 bayer_id, u16 width, u16 height);

void HAL_VIF_AiPipeFmtSetForIsp(u8 pipe, u8 bayer_id);

void HAL_VIF_IqUpdateStopP67(u8 en);

#endif
