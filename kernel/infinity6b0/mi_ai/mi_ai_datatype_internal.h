#ifndef _MI_AI_DATATYPE_INTERNAL_H_
#define _MI_AI_DATATYPE_INTERNAL_H_

#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include <linux/fs.h>

struct _MI_AI_ExtAecAttr_s
{
    MI_BOOL bEnableExtAec;
    MI_AI_CHN AiAecSndChn;
};

typedef struct _MI_AI_ExtAecAttr_s _MI_AI_ExtAecAttr_t;

struct _MI_AI_ChanInfo_s
{
    MI_BOOL bChanEnable;
    MI_BOOL bPortEnable;
    MI_S32 s32ChnId;
    MI_S32 s32OutputPortId;
    MI_AI_ChnParam_t stChnParam;
    MI_BOOL bResampleEnable;
    MI_AUDIO_SampleRate_e eOutResampleRate;
    MI_BOOL bVqeEnable;
    MI_BOOL bVqeAttrSet;
    MI_AI_VqeConfig_t stAiVqeConfig;
    MI_BOOL bAencAttrSet;
    MI_BOOL bAencEnable;
    MI_AI_AencConfig_t stAiAencConfig;
    MI_BOOL bAedAttrSet;
    MI_BOOL bAedEnable;
    MI_AI_AedConfig_t stAiAedConfig;
    MI_BOOL bSslInitAttrSet;
    MI_BOOL bSslConfigAttrSet;
    MI_BOOL bSslEnable;
    MI_AI_SslInitAttr_t stAiSslInitAttr;
    MI_AI_SslConfigAttr_t stAiSslConfigAttr;
    MI_BOOL bBfInitAttrSet;
    MI_BOOL bBfConfigAttrSet;
    MI_BOOL bBfEnable;
    MI_AI_BfInitAttr_t stAiBfInitAttr;
    MI_AI_BfConfigAttr_t stAiBfConfigAttr;
    MI_U8 u8BfOutputGainDen;
    MI_U8 u8BfOutputGainNum;
    MI_BOOL bSetBfDoa;
    MI_S32 s32BfDoa;
    _MI_AI_ExtAecAttr_t stAiExtAecAttr;
    MI_BOOL bExtAecSndChn;
    MI_U64 u64LastPts;
    MI_U32 u32ReadTotalFrmCnt;
    MI_U64 u64BufIndex;
    MI_BOOL bMute;
};

typedef struct _MI_AI_ChanInfo_s _MI_AI_ChanInfo_t;

struct _MI_AI_Timer_s
{
    CamOsTimer_t stAiTimer;
    MI_U64 triggerCount;
    MI_U32 u32TimerId;
};

typedef struct _MI_AI_Timer_s _MI_AI_Timer_t;

struct _MI_AI_DevInfo_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AI_ChanInfo_t astChanInfo[8];
    MI_BOOL bInterleaved;
    MI_U64 u64PhyBufAddr;
    void *pVirBufAddr;
    MI_U32 u32DmaBufSize;
    MI_U8 *pu8TempBufAddr;
    MI_U32 u32TmpBufSize;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U32 u32CurProcessChn;
    MI_BOOL bInitAiPts;
    MI_U64 u64AiHwStartPts;
    MI_BOOL bReadDataSuccess;
    _MI_AI_Timer_t ai_fake_isr[3];
    MI_U64 u64TriggerPts;
    MI_U64 totalTriggerTime;
    MI_BOOL bInitStartPcmIn;
    CamOsMutex_t stMhalLock;
    CamOsMutex_t stDmaBufLock;
    CamOsMutex_t stTmpBufLock;
    MI_BOOL bInitMhal;
    MI_U32 u32ChnBufferSize;
    MI_U64 u64WakeUpNsecs;
};

typedef struct _MI_AI_DevInfo_s _MI_AI_DevInfo_t;

struct _MI_AI_DumpPcmInfo_s
{
    MI_U32 u32TotalSize;
    MI_U32 u32Count;
    MI_BOOL bDumpEnable;
    struct file *astFile[8];
};

typedef struct _MI_AI_DumpPcmInfo_s _MI_AI_DumpPcmInfo_t;

struct _MI_AI_DumpMhalChnInfo_s
{
    MI_U32 u32ChnCnt;
    MI_BOOL bDumpMhalChnEnable;
    struct file *astFile[8];
};

typedef struct _MI_AI_DumpMhalChnInfo_s _MI_AI_DumpMhalChnInfo_t;

struct _MI_AI_HwTimerInfo_s
{
    MI_BOOL bTimerInit;
    void *base;
    int irq;
};

typedef struct _MI_AI_HwTimerInfo_s _MI_AI_HwTimerInfo_t;

#endif
