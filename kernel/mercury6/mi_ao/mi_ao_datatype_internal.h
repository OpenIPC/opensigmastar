#ifndef _MI_AO_DATATYPE_INTERNAL_H_
#define _MI_AO_DATATYPE_INTERNAL_H_

#include <linux/fs.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"

#define MI_AO_MAX_DEV_NUM (6)
#define MI_AO_MAX_CHN_NUM (2)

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
    _MI_AO_IMPL_QueueInfo_t stUsrQueueInfo;
    MI_BOOL bMuteEnable;
};

typedef struct _MI_AO_ChanInfo_s _MI_AO_ChanInfo_t;

struct _MI_AO_DevInfo_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AoDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AO_ChanInfo_t astChanInfo[MI_AO_MAX_CHN_NUM];
    MI_S32 s32VolumeDb[MI_AO_MAX_CHN_NUM];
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
    MI_BOOL bStartPcmOut;
    MI_BOOL bInterleaved;
    MI_U64 u64DevMmaBufAddr;
    MI_BOOL bDevPause;
    MI_AO_ChnParam_t stChnParam[MI_AO_MAX_CHN_NUM];
    MI_U64 u64GetTotalSize;
};

typedef struct _MI_AO_DevInfo_s _MI_AO_DevInfo_t;

struct _MI_AO_TimerInfo_s
{
    CamOsTimer_t stTimer;
    MI_U32 u32CurrentSize;
    MI_U32 u32OldSize;
    MI_BOOL bTimerEnable;
};

typedef struct _MI_AO_TimerInfo_s _MI_AO_TimerInfo_t;

struct _MI_AO_DumpPcmInfo_s
{
    MI_BOOL bDumpEnable;
    struct file *pstFile;
};

typedef struct _MI_AO_DumpPcmInfo_s _MI_AO_DumpPcmInfo_t;

#endif
