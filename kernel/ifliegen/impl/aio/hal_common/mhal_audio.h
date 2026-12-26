#ifndef _MHAL_AUDIO_H_
#define _MHAL_AUDIO_H_

typedef struct MHAL_AUDIO_MixerCfg_s MHAL_AUDIO_MixerCfg_t;
typedef struct MHAL_AUDIO_PcmCfg_s MHAL_AUDIO_PcmCfg_t;

#include "mhal_audio_common.h"
#include "mhal_audio_datatype.h"
#include "mi_common_datatype.h"

typedef struct
{
    MHAL_AI_Dma_e enAiDma;
    MHAL_AI_IF_e aenAiIf[8];
} MHAL_AI_Attach_t;

typedef struct
{
    MHAL_AO_Dma_e enAoDma;
    MI_U8 nAoDmaCh;
    MHAL_AO_IF_e enAoIf;
    MI_BOOL nUseSrc;
} MHAL_AO_Attach_t;

typedef struct
{
    MHAL_SineGen_Freq_e enFreq;
    MI_S8 s8Gain;
} MHAL_SineGen_Cfg_t;

typedef struct
{
    MI_S32 (*pMHAL_AUDIO_Init)(void *);
    MI_S32 (*pMHAL_AUDIO_DeInit)(void);
    MI_S32 (*pMHAL_AUDIO_AI_If_Setting)(MHAL_AI_IF_e, void *);
    MI_S32 (*pMHAL_AUDIO_AO_If_Setting)(MHAL_AO_IF_e, void *);
    MI_S32 (*pMHAL_AUDIO_AI_If_Gain)(MHAL_AI_IF_e, MI_S16, MI_S16);
    MI_S32 (*pMHAL_AUDIO_AO_If_Gain)(MHAL_AO_IF_e, MI_S16);
    MI_S32 (*pMHAL_AUDIO_AI_If_Mute)(MHAL_AI_IF_e, MI_BOOL, MI_BOOL);
    MI_S32 (*pMHAL_AUDIO_AO_If_Mute)(MHAL_AO_IF_e, MI_BOOL);
    MI_S32 (*pMHAL_AUDIO_AI_Dpga_Gain)(MHAL_AI_Dma_e, MI_U8, MI_S16);
    MI_S32 (*pMHAL_AUDIO_AO_Dpga_Gain)(MHAL_AO_Dma_e, MI_U8, MI_S16, MHAL_AUDIO_GainFading_e);
    MI_S32 (*pMHAL_AUDIO_AI_Dpga_Mute)(MHAL_AI_Dma_e, MI_U8, MI_BOOL);
    MI_S32 (*pMHAL_AUDIO_AO_Dpga_Mute)(MHAL_AO_Dma_e, MI_U8, MI_BOOL, MHAL_AUDIO_GainFading_e);
    MI_S32 (*pMHAL_AUDIO_AI_Config)(MHAL_AI_Dma_e, MHAL_AUDIO_PcmCfg_t *);
    MI_S32 (*pMHAL_AUDIO_AO_Config)(MHAL_AO_Dma_e, MHAL_AUDIO_PcmCfg_t *);
    MI_S32 (*pMHAL_AUDIO_AI_Open)(MHAL_AI_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_Open)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AI_Attach)(MHAL_AI_Attach_t *);
    MI_S32 (*pMHAL_AUDIO_AO_Attach)(MHAL_AO_Attach_t *);
    MI_S32 (*pMHAL_AUDIO_AO_Detach)(MHAL_AO_Attach_t *);
    MI_S32 (*pMHAL_AUDIO_AI_Close)(MHAL_AI_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_Close)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AI_Start)(MHAL_AI_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_Start)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AI_Stop)(MHAL_AI_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_Stop)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AI_Read_Data)(MHAL_AI_Dma_e, void *, MI_U32);
    MI_S32 (*pMHAL_AUDIO_AO_Write_Data)(MHAL_AO_Dma_e, void *, MI_U32);
    MI_BOOL (*pMHAL_AUDIO_AI_IsXrun)(MHAL_AI_Dma_e);
    MI_BOOL (*pMHAL_AUDIO_AO_IsXrun)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AI_PrepareToRestart)(MHAL_AI_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_PrepareToRestart)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AI_GetCurrDataLen)(MHAL_AI_Dma_e, MI_U32 *);
    MI_S32 (*pMHAL_AUDIO_AO_GetCurrDataLen)(MHAL_AO_Dma_e, MI_U32 *);
    MI_BOOL (*pMHAL_AUDIO_AI_IsDmaFree)(MHAL_AI_Dma_e);
    MI_BOOL (*pMHAL_AUDIO_AO_IsDmaFree)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_Pause)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_Resume)(MHAL_AO_Dma_e);
    MI_S32 (*pMHAL_AUDIO_AO_SetChannelMode)(MHAL_AO_Dma_e, MHAL_AO_ChMode_e);
    MI_S32 (*pMHAL_AUDIO_AO_Mixer_Setting)(MHAL_AO_Dma_e, MHAL_AO_IF_e, MHAL_AUDIO_MixerCfg_t *);
    MI_S32 (*pMHAL_AUDIO_AI_SetIntCallBackConfig)(MHAL_AI_Dma_e, MHAL_AUDIO_IntCallBackConfig_t *);
    MI_S32 (*pMHAL_AUDIO_AO_SetIntCallBackConfig)(MHAL_AO_Dma_e, MHAL_AUDIO_IntCallBackConfig_t *);
    MI_S32 (*pMHAL_AUDIO_I2sTxChSwap)(MHAL_AO_IF_e, MI_U8, MI_U8, MI_U8, MI_U8);
    void (*pMHAL_AUDIO_RdmaStatus)(MHAL_AO_Dma_e);
    MI_S32 (*pMhal_AUDIO_Ao_Adjust_Rate)(MHAL_AO_Dma_e, MI_S32, MI_U8);
    MI_S32 (*pMHAL_AUDIO_DmicBckExtMode)(MI_BOOL);
    MI_S32 (*pMHAL_AUDIO_I2sRxChSwap)(MHAL_AI_IF_e, MI_U8, MI_U8, MI_U8, MI_U8);
    void (*pMHAL_AUDIO_WdmaStatus)(MHAL_AI_Dma_e);
    MI_S32 (*pMHAL_AUDIO_SetMicHpf)(MHAL_AI_IF_e, MI_U16);
    MI_S32 (*pMhal_AUDIO_Ai_Adjust_Rate)(MHAL_AI_Dma_e, MI_S32, MI_U8);
    void (*pMHAL_AUDIO_Debug_Msg_Proc)(MHAL_Msg_Module_e, MHAL_Msg_Proc_e, MHAL_AUDIO_DebugMsg_t *);
    MI_S32 (*pMHAL_AUDIO_SineGen_Start)(MHAL_SineGen_e, MHAL_SineGen_Cfg_t *);
    MI_S32 (*pMHAL_AUDIO_SineGen_Stop)(MHAL_SineGen_e);
    MI_S32 (*pMHAL_AUDIO_SetDtsValue)(const char *, MI_U32);
    MI_S32 (*pMHAL_AUDIO_SetDtsValues)(const char *, MI_U8, MI_U32);
    void (*pMHAL_AUDIO_Set_Debug_Level)(MI_U32);
    void (*pMHAL_AUDIO_Resume)(void);
    void (*pMHAL_AUDIO_Suspend)(void);
    void (*pMHAL_AUDIO_Module_Init)(void);
    void (*pMHAL_AUDIO_Module_DeInit)(void);
} MHAL_AUDIO_InternalApi_t;

typedef struct
{
    void (*pMHAL_AUDIO_WdmaStatus)(MHAL_AI_Dma_e);
    void (*pMHAL_AUDIO_Debug_Msg_Proc)(MHAL_Msg_Module_e, MHAL_Msg_Proc_e, MHAL_AUDIO_DebugMsg_t *);
} MHAL_AUDIO_AiDebugApi_t;

typedef struct
{
    void (*pMHAL_AUDIO_RdmaStatus)(MHAL_AO_Dma_e);
    void (*pMHAL_AUDIO_Debug_Msg_Proc)(MHAL_Msg_Module_e, MHAL_Msg_Proc_e, MHAL_AUDIO_DebugMsg_t *);
} MHAL_AUDIO_AoDebugApi_t;

MHAL_AUDIO_InternalApi_t *MHAL_AUDIO_GetInternalApi(void);

MHAL_AUDIO_AiDebugApi_t *MHAL_AUDIO_GetAiDebugApi(void);

MHAL_AUDIO_AoDebugApi_t *MHAL_AUDIO_GetAoDebugApi(void);

#endif
