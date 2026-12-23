#ifndef _MI_AI_DATATYPE_INTERNAL_H_
#define _MI_AI_DATATYPE_INTERNAL_H_

#include <linux/fs.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"

#define MI_AI_MAX_DEV_NUM (9)
#define MI_AI_MAX_CHN_NUM (8)

struct _MI_AI_ExtAecAttr_s
{
    MI_BOOL bEnableExtAec;
    MI_AI_CHN AiAecSndChn;
};

typedef struct _MI_AI_ExtAecAttr_s _MI_AI_ExtAecAttr_t;

struct _MI_AI_ChanInfo_s
{
    MI_BOOL bChanEnable;
    MI_S32 s32ChnId;
    MI_AI_ChnParam_t stChnParam;
    _MI_AI_ExtAecAttr_t stAiExtAecAttr;
    MI_BOOL bExtAecSndChn;
    MI_U64 u64LastPts;
    MI_U32 u32ReadTotalFrmCnt;
    MI_U64 u64BufIndex;
    MI_BOOL bMute;
};

typedef struct _MI_AI_ChanInfo_s _MI_AI_ChanInfo_t;

struct _MI_AI_DevInfo_s
{
    MI_BOOL bDevEnable;
    MI_BOOL bDevAttrSet;
    MI_AUDIO_DEV AiDevId;
    MI_AUDIO_Attr_t stDevAttr;
    _MI_AI_ChanInfo_t astChanInfo[MI_AI_MAX_CHN_NUM];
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
    MI_BOOL bInitStartPcmIn;
    CamOsMutex_t stMhalLock;
    CamOsMutex_t stDmaBufLock;
    CamOsMutex_t stTmpBufLock;
    MI_BOOL bInitMhal;
    MI_U32 u32ChnBufferSize;
    void *pHwTimerHandle;
};

typedef struct _MI_AI_DevInfo_s _MI_AI_DevInfo_t;

struct _MI_AI_DumpPcmInfo_s
{
    MI_U32 u32TotalSize;
    MI_U32 u32Count;
    MI_BOOL bDumpEnable;
    struct file *astFile[MI_AI_MAX_CHN_NUM];
};

typedef struct _MI_AI_DumpPcmInfo_s _MI_AI_DumpPcmInfo_t;

struct _MI_AI_DumpMhalChnInfo_s
{
    MI_U32 u32ChnCnt;
    MI_BOOL bDumpMhalChnEnable;
    struct file *astFile[MI_AI_MAX_CHN_NUM];
};

typedef struct _MI_AI_DumpMhalChnInfo_s _MI_AI_DumpMhalChnInfo_t;

typedef enum
{
    E_MI_AI_INVALID_DATA = 0,
    E_MI_AI_MIC_DATA = 1,
    E_MI_AI_SRC_DATA = 2,
    E_MI_AI_GARBAGE_DATA = 3,
} eDataType;

struct _MI_AI_DmaChannelInfo_s
{
    MI_U32 u32TotalChnCnt;
    MI_U32 u32MicDataChnCnt;
    MI_U32 u32SrcDataChnCnt;
    MI_U32 u32GarbageDataChnCnt;
    eDataType eChnDataType[MI_AI_MAX_CHN_NUM];
};

typedef struct _MI_AI_DmaChannelInfo_s _MI_AI_DmaChannelInfo_t;

#endif
