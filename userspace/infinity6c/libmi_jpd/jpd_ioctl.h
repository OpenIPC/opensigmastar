#ifndef _JPD_IOCTL_H_
#define _JPD_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_jpd_datatype.h"

typedef struct MI_JPD_CreateDev_s
{
    MI_U32 JpdDev;
    MI_JPD_InitParam_t stInitParam;
} MI_JPD_CreateDev_t;

typedef struct MI_JPD_DestroyDev_s
{
    MI_U32 JpdDev;
} MI_JPD_DestroyDev_t;

typedef struct MI_JPD_CreateChn_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_ChnCreatConf_t stChnCreatConf;
} MI_JPD_CreateChn_t;

typedef struct MI_JPD_DestroyChn_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
} MI_JPD_DestroyChn_t;

typedef struct MI_JPD_StartChn_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
} MI_JPD_StartChn_t;

typedef struct MI_JPD_StopChn_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
} MI_JPD_StopChn_t;

typedef struct MI_JPD_GetChnAttr_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_ChnAttr_t stChnAttr;
} MI_JPD_GetChnAttr_t;

typedef struct MI_JPD_GetChnStatus_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_ChnStatus_t stChnStatus;
} MI_JPD_GetChnStatus_t;

typedef struct MI_JPD_ResetChn_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
} MI_JPD_ResetChn_t;

typedef struct MI_JPD_GetStreamBuf_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_U32 u32RequiredLength;
    MI_JPD_StreamBuf_t stRetStreamBuf;
    MI_S32 s32MilliSecToWait;
} MI_JPD_GetStreamBuf_t;

typedef struct MI_JPD_PutStreamBuf_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_StreamBuf_t stRetStreamBuf;
} MI_JPD_PutStreamBuf_t;

typedef struct MI_JPD_DropStreamBuf_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_StreamBuf_t stRetStreamBuf;
} MI_JPD_DropStreamBuf_t;

typedef struct MI_JPD_QueryStreamInfo_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_DirectInputBuf_t stInputBuf;
    MI_JPD_StreamInfo_t stStreamInfo;
} MI_JPD_QueryStreamInfo_t;

typedef struct MI_JPD_DirectBuf_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_JPD_DirectInputBuf_t stInputBuf;
    MI_JPD_DirectOutputBuf_t stOutputBuf;
} MI_JPD_DirectBuf_t;

typedef struct MI_JPD_RingPoolGetInfo_s
{
    MI_HANDLE hHandle;
    MI_U64 PA;
    MI_U32 u32Length;
} MI_JPD_RingPoolGetInfo_t;

typedef struct MI_JPD_RingPoolGetHandle_s
{
    MI_U32 JpdDev;
    MI_U32 JpdChn;
    MI_HANDLE hHandle;
} MI_JPD_RingPoolGetHandle_t;

#endif
