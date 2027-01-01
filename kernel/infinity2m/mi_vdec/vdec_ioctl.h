#ifndef _VDEC_IOCTL_H_
#define _VDEC_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_vdec_datatype.h"

struct MI_VDEC_InitDev_s
{
    MI_VDEC_InitParam_t stInitParam;
};

typedef struct MI_VDEC_InitDev_s MI_VDEC_InitDev_t;

struct MI_VDEC_CreateChn_s
{
    MI_U32 VdecChn;
    MI_VDEC_ChnAttr_t stChnAttr;
};

typedef struct MI_VDEC_CreateChn_s MI_VDEC_CreateChn_t;

/* what SigmaStar's library sends since December 2020, for creating a channel and for reading its attributes */
struct MI_VDEC_CreateChnEx_s
{
    MI_VDEC_CreateChn_t stCreateChn;
    MI_VDEC_ErrHandlePolicy_t stErrHandlePolicy;
};

typedef struct MI_VDEC_CreateChnEx_s MI_VDEC_CreateChnEx_t;

struct MI_VDEC_GetChnStat_s
{
    MI_U32 VdecChn;
    MI_VDEC_ChnStat_t stChnStat;
};

typedef struct MI_VDEC_GetChnStat_s MI_VDEC_GetChnStat_t;

struct MI_VDEC_GetChnParam_s
{
    MI_U32 VdecChn;
    MI_VDEC_ChnParam_t stChnParam;
};

typedef struct MI_VDEC_GetChnParam_s MI_VDEC_GetChnParam_t;

struct MI_VDEC_GetDisplayMode_s
{
    MI_U32 VdecChn;
    MI_VDEC_DisplayMode_e eDisplayMode;
};

typedef struct MI_VDEC_GetDisplayMode_s MI_VDEC_GetDisplayMode_t;

struct MI_VDEC_GetUserData_s
{
    MI_U32 VdecChn;
    MI_BOOL bValid;
    MI_U16 u16DataLen;
    MI_S32 s32MilliSec;
    MI_U8 au8UserData[2048];
};

typedef struct MI_VDEC_GetUserData_s MI_VDEC_GetUserData_t;

struct MI_VDEC_GetOutputPortAttr_s
{
    MI_U32 VdecChn;
    MI_VDEC_OutputPortAttr_t stOutputPortAttr;
};

typedef struct MI_VDEC_GetOutputPortAttr_s MI_VDEC_GetOutputPortAttr_t;

struct MI_SYS_ChnInputPortGetBuf_s
{
    MI_U32 VdecChn;
    MI_VDEC_BufConf_t stBufConf;
    MI_VDEC_BufInfo_t stBufInfo;
};

typedef struct MI_SYS_ChnInputPortGetBuf_s MI_VDEC_ChnEsBuf_t;

struct MI_VDEC_GetOutbufLayoutMode_s
{
    MI_VDEC_OutbufLayoutMode_e eBufTileMode;
};

typedef struct MI_VDEC_GetOutbufLayoutMode_s MI_VDEC_GetOutbufLayoutMode_t;

#endif
