#ifndef _JPD_IOCTL_H_
#define _JPD_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_jpd_datatype.h"

enum
{
    E_MI_JPD_CMD_INIT_DEV,
    E_MI_JPD_CMD_DEINIT_DEV,
    E_MI_JPD_CMD_CREATE_CHN,
    E_MI_JPD_CMD_DESTROY_CHN,
    E_MI_JPD_CMD_GET_CHN_ATTR,
    E_MI_JPD_CMD_START_CHN,
    E_MI_JPD_CMD_STOP_CHN,
    E_MI_JPD_CMD_GET_CHN_STATUS,
    E_MI_JPD_CMD_RESET_CHN,
    E_MI_JPD_CMD_GET_STREAM_BUF,
    E_MI_JPD_CMD_PUT_STREAM_BUF,
    E_MI_JPD_CMD_DROP_STREAM_BUF,
    E_MI_JPD_CMD_QUERY_STREAM_INFO,
    E_MI_JPD_CMD_DIRECT_BUF_DECODE,
    E_MI_JPD_CMD_GET_RINGPOOL_INFO,
    E_MI_JPD_CMD_GET_RINGPOOL_HANDLE,
    E_MI_JPD_CMD_MAX,
};

struct MI_JPD_CreateChn_s
{
    MI_U32 JpdChn;
    MI_JPD_ChnCreatConf_t stChnCreatConf;
};

typedef struct MI_JPD_CreateChn_s MI_JPD_CreateChn_t;

struct MI_JPD_GetChnAttr_s
{
    MI_U32 JpdChn;
    MI_JPD_ChnAttr_t stChnAttr;
};

typedef struct MI_JPD_GetChnAttr_s MI_JPD_GetChnAttr_t;

struct MI_JPD_GetChnStatus_s
{
    MI_U32 JpdChn;
    MI_JPD_ChnStatus_t stChnStatus;
};

typedef struct MI_JPD_GetChnStatus_s MI_JPD_GetChnStatus_t;

struct MI_JPD_GetStreamBuf_s
{
    MI_U32 JpdChn;
    MI_U32 u32RequiredLength;
    MI_JPD_StreamBuf_t stRetStreamBuf;
    MI_S32 s32MilliSecToWait;
};

typedef struct MI_JPD_GetStreamBuf_s MI_JPD_GetStreamBuf_t;

struct MI_JPD_PutStreamBuf_s
{
    MI_U32 JpdChn;
    MI_JPD_StreamBuf_t stRetStreamBuf;
};

typedef struct MI_JPD_PutStreamBuf_s MI_JPD_PutStreamBuf_t;

struct MI_JPD_DropStreamBuf_s
{
    MI_U32 JpdChn;
    MI_JPD_StreamBuf_t stRetStreamBuf;
};

typedef struct MI_JPD_DropStreamBuf_s MI_JPD_DropStreamBuf_t;

struct MI_JPD_QueryStreamInfo_s
{
    MI_U32 JpdChn;
    MI_JPD_DirectInputBuf_t stInputBuf;
    MI_JPD_StreamInfo_t stStreamInfo;
};

typedef struct MI_JPD_QueryStreamInfo_s MI_JPD_QueryStreamInfo_t;

struct MI_JPD_DirectBuf_s
{
    MI_U32 JpdChn;
    MI_JPD_DirectInputBuf_t stInputBuf;
    MI_JPD_DirectOutputBuf_t stOutputBuf;
};

typedef struct MI_JPD_DirectBuf_s MI_JPD_DirectBuf_t;

struct MI_JPD_RingPoolGetInfo_s
{
    MI_HANDLE hHandle;
    MI_U64 PA;
    MI_U32 u32Length;
};

typedef struct MI_JPD_RingPoolGetInfo_s MI_JPD_RingPoolGetInfo_t;

struct MI_JPD_RingPoolGetHandle_s
{
    MI_U32 JpdChn;
    MI_HANDLE hHandle;
};

typedef struct MI_JPD_RingPoolGetHandle_s MI_JPD_RingPoolGetHandle_t;

#define MI_JPD_IOCTL_MAGIC 'i'
#define MI_JPD_CREATE_CHN _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_CREATE_CHN, MI_JPD_CreateChn_t)
#define MI_JPD_DESTROY_CHN _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_DESTROY_CHN, MI_U32)
#define MI_JPD_GET_CHN_ATTR _IOWR(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_GET_CHN_ATTR, MI_JPD_GetChnAttr_t)
#define MI_JPD_START_CHN _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_START_CHN, MI_U32)
#define MI_JPD_STOP_CHN _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_STOP_CHN, MI_U32)
#define MI_JPD_GET_CHN_STATUS _IOWR(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_GET_CHN_STATUS, MI_JPD_GetChnStatus_t)
#define MI_JPD_RESET_CHN _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_RESET_CHN, MI_U32)
#define MI_JPD_GET_STREAM_BUF _IOWR(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_GET_STREAM_BUF, MI_JPD_GetStreamBuf_t)
#define MI_JPD_PUT_STREAM_BUF _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_PUT_STREAM_BUF, MI_JPD_PutStreamBuf_t)
#define MI_JPD_DROP_STREAM_BUF _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_DROP_STREAM_BUF, MI_JPD_DropStreamBuf_t)
#define MI_JPD_QUERY_STREAM_INFO _IOWR(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_QUERY_STREAM_INFO, MI_JPD_QueryStreamInfo_t)
#define MI_JPD_DIRECT_BUF_DECODE _IOW(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_DIRECT_BUF_DECODE, MI_JPD_DirectBuf_t)
#define MI_JPD_GET_RINGPOOL_INFO _IOWR(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_GET_RINGPOOL_INFO, MI_JPD_RingPoolGetInfo_t)
#define MI_JPD_GET_RINGPOOL_HANDLE _IOWR(MI_JPD_IOCTL_MAGIC, E_MI_JPD_CMD_GET_RINGPOOL_HANDLE, MI_JPD_RingPoolGetHandle_t)

#endif
