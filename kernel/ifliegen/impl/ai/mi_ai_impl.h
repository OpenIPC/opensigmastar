#ifndef _MI_AI_IMPL_H_
#define _MI_AI_IMPL_H_

typedef struct MI_AI_Attr_s MI_AI_Attr_t;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;

#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"

void MI_AI_IMPL_InitGlobalData(void);

void MI_AI_IMPL_DeInitGlobalData(void);

MI_S32 MI_AI_IMPL_Open(MI_U16 u16DevId, MI_AI_Attr_t *pstAttr);

MI_S32 MI_AI_IMPL_AttachIf(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize);

MI_S32 MI_AI_IMPL_Close(MI_U16 u16DevId);

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum);

MI_S32 MI_AI_IMPL_GetChnNumOfDev(MI_U16 u16DevId, MI_U8 *pu8ChnNumOfDev);

MI_S32 MI_AI_IMPL_GetDevAttr(MI_U16 u16DevId, MI_AI_Attr_t *pstAttr);

MI_S32 MI_AI_IMPL_EnableChnGrp(MI_U16 u16DevId, MI_U8 u8ChnGrpId);

MI_S32 MI_AI_IMPL_DisableChnGrp(MI_U16 u16DevId, MI_U8 u8ChnGrpId);

MI_S32 MI_AI_IMPL_SetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_S16 *as16DpgaGain, MI_U8 u8GainSize);

MI_S32 MI_AI_IMPL_GetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_S16 *as16DpgaGain, MI_U8 *pu8GainSize);

MI_S32 MI_AI_IMPL_SetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_BOOL *abMutes, MI_U8 u8MuteSize);

MI_S32 MI_AI_IMPL_GetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *abMutes, MI_U8 *pu8MuteSize);

MI_S32 MI_AI_IMPL_SetIfGain(MI_AI_If_e enAiIf, MI_S16 s16LeftGain, MI_S16 s16RightGain);

MI_S32 MI_AI_IMPL_GetIfGain(MI_AI_If_e enAiIf, MI_S16 *ps16LeftGain, MI_S16 *ps16RightGain);

MI_S32 MI_AI_IMPL_SetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig);

MI_S32 MI_AI_IMPL_GetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig);

MI_S32 MI_AI_IMPL_GetChnGrpBufInfo(MI_U16 u16DevId, MI_BOOL *pbInterleaved, MI_AUDIO_Format_e *penFormat, MI_U8 *pu8TotalChnCntOfBuf, MI_U8 *pu8IfChnCntOfBuf, MI_U8 *pu8EchoChnCntOfBuf);

MI_S32 MI_AI_IMPL_GetChnGrpEnableStatus(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *pbChnGrpEnable);

MI_S32 MI_AI_IMPL_SetIfMute(MI_AI_If_e enAiIf, MI_BOOL bLeftMute, MI_BOOL bRightMute);

MI_S32 MI_AI_IMPL_GetIfMute(MI_AI_If_e enAiIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute);

MI_S32 MI_AI_IMPL_OpenWithCfgFile(MI_U16 u16DevId, MI_U8 *pu8Path);

MI_S32 MI_AI_IMPL_CheckAndPrintModulePara(void);

MI_S32 MI_AI_IMPL_Init(void);

MI_S32 MI_AI_IMPL_DeInit(void);

#endif
