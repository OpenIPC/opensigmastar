#ifndef _INTERFACE_SRC_AI_AI_IOCTL_H_
#define _INTERFACE_SRC_AI_AI_IOCTL_H_

#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"

struct MI_AI_OpenAttr_s
{
    MI_U16 u16DevId;
    MI_AI_Attr_t stAttr;
};

typedef struct MI_AI_OpenAttr_s MI_AI_OpenAttr_t;

struct MI_AI_AttachAttr_s
{
    MI_U16 u16DevId;
    MI_AI_If_e aenAiIfs[4];
    MI_U8 u8AiIfSize;
};

typedef struct MI_AI_AttachAttr_s MI_AI_AttachAttr_t;

struct MI_AI_GetChnNumOfDev_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnNumOfDev;
};

typedef struct MI_AI_GetChnNumOfDev_s MI_AI_GetChnNumOfDev_t;

struct MI_AI_EnableChnGrp_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnGrpId;
};

typedef struct MI_AI_EnableChnGrp_s MI_AI_EnableChnGrp_t;

struct MI_AI_DisableChnGrp_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnGrpId;
};

typedef struct MI_AI_DisableChnGrp_s MI_AI_DisableChnGrp_t;

struct MI_AI_ChnGrpMuteStatus_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnGrpId;
    MI_BOOL abMutes[8];
    MI_U8 u8MuteSize;
};

typedef struct MI_AI_ChnGrpMuteStatus_s MI_AI_ChnGrpMuteStatus_t;

struct MI_AI_ChnGrpDpgaGain_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnGrpId;
    MI_S8 as8DpgaGains[8];
    MI_U8 u8GainSize;
};

typedef struct MI_AI_ChnGrpDpgaGain_s MI_AI_ChnGrpDpgaGain_t;

struct MI_AI_IfGain_s
{
    MI_AI_If_e enAiIf;
    MI_S8 s8LeftGain;
    MI_S8 s8RightGain;
};

typedef struct MI_AI_IfGain_s MI_AI_IfGain_t;

struct MI_AI_I2sConfig_s
{
    MI_AI_If_e enAiI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;
};

typedef struct MI_AI_I2sConfig_s MI_AI_I2sConfig_t;

struct MI_AI_ChnGrpBufInfo_s
{
    MI_U16 u16DevId;
    MI_AUDIO_Format_e enFormat;
    MI_BOOL bInterleaved;
    MI_U8 u8TotalChnCntOfBuf;
    MI_U8 u8IfChnCntOfBuf;
    MI_U8 u8EchoChnCntOfBuf;
};

typedef struct MI_AI_ChnGrpBufInfo_s MI_AI_ChnGrpBufInfo_t;

struct MI_AI_ChnGrpEnableStatus_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnGrpId;
    MI_BOOL bChnGrpEnable;
};

typedef struct MI_AI_ChnGrpEnableStatus_s MI_AI_ChnGrpEnableStatus_t;

#endif
