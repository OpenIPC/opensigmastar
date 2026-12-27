#ifndef _AI_IOCTL_H_
#define _AI_IOCTL_H_

typedef struct MI_AI_AttachAttr_s MI_AI_AttachAttr_t;
typedef struct MI_AI_Attr_s MI_AI_Attr_t;
typedef struct MI_AI_ChnGrpBufInfo_s MI_AI_ChnGrpBufInfo_t;
typedef struct MI_AI_ChnGrpDpgaGain_s MI_AI_ChnGrpDpgaGain_t;
typedef struct MI_AI_ChnGrpEnableStatus_s MI_AI_ChnGrpEnableStatus_t;
typedef struct MI_AI_ChnGrpMuteStatus_s MI_AI_ChnGrpMuteStatus_t;
typedef struct MI_AI_DevConfigFilePath_s MI_AI_DevConfigFilePath_t;
typedef struct MI_AI_DisableChnGrp_s MI_AI_DisableChnGrp_t;
typedef struct MI_AI_EnableChnGrp_s MI_AI_EnableChnGrp_t;
typedef struct MI_AI_GetChnNumOfDev_s MI_AI_GetChnNumOfDev_t;
typedef struct MI_AI_I2sConfig_s MI_AI_I2sConfig_t;
typedef struct MI_AI_IfGain_s MI_AI_IfGain_t;
typedef struct MI_AI_IfMute_s MI_AI_IfMute_t;
typedef struct MI_AI_OpenAttr_s MI_AI_OpenAttr_t;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;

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
    MI_AI_If_e aenAiIfs[8];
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
    MI_BOOL abMutes[16];
    MI_U8 u8MuteSize;
};

typedef struct MI_AI_ChnGrpMuteStatus_s MI_AI_ChnGrpMuteStatus_t;

struct MI_AI_ChnGrpDpgaGain_s
{
    MI_U16 u16DevId;
    MI_U8 u8ChnGrpId;
    MI_S16 as16DpgaGains[16];
    MI_U8 u8GainSize;
};

typedef struct MI_AI_ChnGrpDpgaGain_s MI_AI_ChnGrpDpgaGain_t;

struct MI_AI_IfGain_s
{
    MI_AI_If_e enAiIf;
    MI_S16 s16LeftGain;
    MI_S16 s16RightGain;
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

struct MI_AI_IfMute_s
{
    MI_AI_If_e enAiIf;
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
};

typedef struct MI_AI_IfMute_s MI_AI_IfMute_t;

struct MI_AI_DevConfigFilePath_s
{
    MI_U16 u16DevId;
    MI_U8 u8ConfigFilePath[512];
};

typedef struct MI_AI_DevConfigFilePath_s MI_AI_DevConfigFilePath_t;

#endif
