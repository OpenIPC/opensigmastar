#ifndef _IMPL_AO_MI_AO_DATATYPE_INTERNAL_H_
#define _IMPL_AO_MI_AO_DATATYPE_INTERNAL_H_

#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_common_datatype.h"
#include <linux/fs.h>

struct _MI_AO_IMPL_QueueInfo_s
{
    MI_S32 s32Max;
    MI_S32 s32Size;
    MI_U64 u64RunTime;
    MI_U64 u64GetTotalSize;
};

typedef struct _MI_AO_IMPL_QueueInfo_s _MI_AO_IMPL_QueueInfo_t;

struct _MI_AO_ChanInfo_s
{
    MI_BOOL bChanEnable;
    MI_BOOL bPortEnable;
    MI_S32 s32ChnId;
    MI_S32 s32InputPortId;
    MI_S32 s32OutputPortId;
    MI_BOOL bChanPause;
    MI_BOOL bResampleEnable;
    MI_AUDIO_SampleRate_e eInResampleRate;
    MI_BOOL bVqeEnable;
    MI_BOOL bVqeAttrSet;
    MI_BOOL bAdecEnable;
    MI_BOOL bAdecAttrSet;
    MI_AO_VqeConfig_t stAoVqeConfig;
    MI_AO_AdecConfig_t stAoAdecConfig;
    _MI_AO_IMPL_QueueInfo_t stUsrQueueInfo;
};

typedef struct _MI_AO_ChanInfo_s _MI_AO_ChanInfo_t;

struct _MI_AO_DevInfo_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AO_ChanInfo_t astChanInfo[2];
    MI_S32 s32VolumeDb[2];
    MI_BOOL bMuteEnable;
    MI_U64 u64DMAPhyBufAddr;
    void *pVirDMABufAddr;
    MI_U32 u32DmaBufferSize;
    MI_U64 u64TmpPhyBufAddr;
    MI_U32 u32TmpBufferSize;
    void *pVirTmpBufAddr;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U32 u32StartWriteSize;
    MI_U32 u32WriteTotalFrmCnt;
    MI_U64 u64StartTime;
    MI_U64 u64GetTotalSize;
    MI_BOOL bStartPcmOut;
    MI_BOOL bInterleaved;
    MI_AO_ChnParam_t stChnParam[2];
};

typedef struct _MI_AO_DevInfo_s _MI_AO_DevInfo_t;

struct _MI_AO_TimerInfo_s
{
    struct timer_list stTimer;
    MI_U32 u32CurrentSize;
    MI_U32 u32OldSize;
    MI_BOOL bTimerEnable;
};

typedef struct _MI_AO_TimerInfo_s _MI_AO_TimerInfo_t;

struct _MI_AO_DumpPcmInfo_s
{
    MI_U32 u32FrameIndex;
    MI_U32 u32FrameCount;
    MI_U32 u32TotalSize;
    MI_BOOL bDumpEnable;
    struct file *pstFile;
};

typedef struct _MI_AO_DumpPcmInfo_s _MI_AO_DumpPcmInfo_t;

#endif
