#ifndef _AO_IOCTL_H_
#define _AO_IOCTL_H_

typedef struct MI_AO_AdjustSpeed_s MI_AO_AdjustSpeed_t;
typedef struct MI_AO_AttachIfAttr_s MI_AO_AttachIfAttr_t;
typedef struct MI_AO_Attr_s MI_AO_Attr_t;
typedef struct MI_AO_DetachIfAttr_s MI_AO_DetachIfAttr_t;
typedef struct MI_AO_DevBuf_s MI_AO_DevBuf_t;
typedef struct MI_AO_DevConfigFilePath_s MI_AO_DevConfigFilePath_t;
typedef struct MI_AO_QueryDmaBufferStatus_s MI_AO_DmaBufferStatus_t;
typedef struct MI_AO_I2sConfig_s MI_AO_I2sConfig_t;
typedef struct MI_AO_IfMute_s MI_AO_IfMute_t;
typedef struct MI_AO_IfVolume_s MI_AO_IfVolume_t;
typedef struct MI_AO_Latency_s MI_AO_Latency_t;
typedef struct MI_AO_Mute_s MI_AO_Mute_t;
typedef struct MI_AO_OpenAttr_s MI_AO_OpenAttr_t;
typedef struct MI_AO_SetChannelModeAttr_s MI_AO_SetChannelModeAttr_t;
typedef struct MI_AO_Volume_s MI_AO_Volume_t;
typedef struct MI_AO_Write_s MI_AO_Write_t;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;

#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_common_datatype.h"

struct MI_AO_OpenAttr_s
{
    MI_U16 u16DevId;
    MI_AO_Attr_t stAttr;
};

typedef struct MI_AO_OpenAttr_s MI_AO_OpenAttr_t;

struct MI_AO_AttachIfAttr_s
{
    MI_U16 u16DevId;
    MI_AO_If_e enAoIfs;
    MI_U32 u32AudioDelay;
};

typedef struct MI_AO_AttachIfAttr_s MI_AO_AttachIfAttr_t;

struct MI_AO_DetachIfAttr_s
{
    MI_U16 u16DevId;
    MI_AO_If_e enAoIfs;
};

typedef struct MI_AO_DetachIfAttr_s MI_AO_DetachIfAttr_t;

struct MI_AO_SetChannelModeAttr_s
{
    MI_U16 u16DevId;
    MI_AO_ChannelMode_e enChannelMode;
};

typedef struct MI_AO_SetChannelModeAttr_s MI_AO_SetChannelModeAttr_t;

struct MI_AO_QueryDmaBufferStatus_s
{
    MI_U16 u16DevId;
    MI_U32 u32DmaBufferSize;
    MI_U32 u32CurrentLen;
};

typedef struct MI_AO_QueryDmaBufferStatus_s MI_AO_DmaBufferStatus_t;

struct MI_AO_Write_s
{
    MI_U16 u16DevId;
    MI_U32 u32Bytes;
};

typedef struct MI_AO_Write_s MI_AO_Write_t;

struct MI_AO_Volume_s
{
    MI_U16 u16DevId;
    MI_S16 s16LeftVolume;
    MI_S16 s16RightVolume;
    MI_AO_GainFading_e enFading;
};

typedef struct MI_AO_Volume_s MI_AO_Volume_t;

struct MI_AO_Mute_s
{
    MI_U16 u16DevId;
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
    MI_AO_GainFading_e enFading;
};

typedef struct MI_AO_Mute_s MI_AO_Mute_t;

struct MI_AO_IfVolume_s
{
    MI_AO_If_e enAoIf;
    MI_S16 s16LeftVolume;
    MI_S16 s16RightVolume;
};

typedef struct MI_AO_IfVolume_s MI_AO_IfVolume_t;

struct MI_AO_IfMute_s
{
    MI_AO_If_e enAoIf;
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
};

typedef struct MI_AO_IfMute_s MI_AO_IfMute_t;

struct MI_AO_DevBuf_s
{
    MI_U16 u16DevId;
    MI_PHY u64DevBufPhyAddr;
    MI_U32 u32BufferSize;
};

typedef struct MI_AO_DevBuf_s MI_AO_DevBuf_t;

struct MI_AO_I2sConfig_s
{
    MI_AO_If_e enAoI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;
};

typedef struct MI_AO_I2sConfig_s MI_AO_I2sConfig_t;

struct MI_AO_AdjustSpeed_s
{
    MI_U16 u16DevId;
    MI_S32 s32Speed;
};

typedef struct MI_AO_AdjustSpeed_s MI_AO_AdjustSpeed_t;

struct MI_AO_Latency_s
{
    MI_U16 u16DevId;
    MI_U32 u32Latency;
};

typedef struct MI_AO_Latency_s MI_AO_Latency_t;

struct MI_AO_DevConfigFilePath_s
{
    MI_U16 u16DevId;
    MI_U8 u8ConfigFilePath[512];
};

typedef struct MI_AO_DevConfigFilePath_s MI_AO_DevConfigFilePath_t;

#endif
