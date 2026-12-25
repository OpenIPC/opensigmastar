#ifndef _VDEC_IOCTL_H_
#define _VDEC_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_vdec_datatype.h"

typedef struct MI_VDEC_InitDev_s
{
    MI_VDEC_InitParam_t stInitParam;
} MI_VDEC_InitDev_t;

typedef struct MI_VDEC_CreateChn_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_ChnAttr_t stChnAttr;
} MI_VDEC_CreateChn_t;

typedef struct MI_VDEC_GetChnStat_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_ChnStat_t stChnStat;
} MI_VDEC_GetChnStat_t;

typedef struct MI_VDEC_GetChnParam_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_ChnParam_t stChnParam;
} MI_VDEC_GetChnParam_t;

typedef struct MI_VDEC_ChnVideoStream_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_VideoStream_t stVideoStream;
    MI_S32 s32MilliSec;
} MI_VDEC_ChnVideoStream_t;

typedef struct MI_VDEC_GetUserData_s
{
    MI_VDEC_CHN VdecChn;
    MI_BOOL bValid;
    MI_U16 u16DataLen;
    MI_S32 s32MilliSec;
    MI_U8 au8UserData[2048];
} MI_VDEC_GetUserData_t;

typedef struct MI_VDEC_GetDisplayMode_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_DisplayMode_e eDisplayMode;
} MI_VDEC_GetDisplayMode_t;

typedef struct MI_VDEC_GetOutputPortAttr_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_OutputPortAttr_t stOutputPortAttr;
} MI_VDEC_GetOutputPortAttr_t;

typedef struct MI_VDEC_GetOutbufLayoutMode_s
{
    MI_VDEC_OutbufLayoutMode_e eBufTileMode;
} MI_VDEC_GetOutbufLayoutMode_t;

typedef struct MI_VDEC_GetDestCrop_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_CropCfg_t stCropCfg;
} MI_VDEC_GetDestCrop_t;

typedef struct MI_VDEC_SetChnErrHandlePolicy_s
{
    MI_VDEC_CHN VdecChn;
    MI_VDEC_ErrHandlePolicy_t stErrHandlePolicy;
} MI_VDEC_SetChnErrHandlePolicy_t;

#define MI_VDEC_INIT_DEV                  _IOW('i', 0, MI_VDEC_InitDev_t)
#define MI_VDEC_DEINIT_DEV                _IOW('i', 1, MI_U16)
#define MI_VDEC_CREATE_CHN                _IOW('i', 2, MI_VDEC_CreateChn_t)
#define MI_VDEC_DESTROY_CHN               _IOW('i', 3, MI_VDEC_CHN)
#define MI_VDEC_GET_CHN_ATTR              _IOWR('i', 4, MI_VDEC_CreateChn_t)
#define MI_VDEC_START_CHN                 _IOW('i', 5, MI_VDEC_CHN)
#define MI_VDEC_STOP_CHN                  _IOW('i', 6, MI_VDEC_CHN)
#define MI_VDEC_GET_CHN_STAT              _IOWR('i', 7, MI_VDEC_GetChnStat_t)
#define MI_VDEC_FLUSH_CHN                 _IOW('i', 8, MI_VDEC_CHN)
#define MI_VDEC_RESET_CHN                 _IOW('i', 9, MI_VDEC_CHN)
#define MI_VDEC_SET_CHN_PARAM             _IOW('i', 10, MI_VDEC_GetChnParam_t)
#define MI_VDEC_GET_CHN_PARAM             _IOWR('i', 11, MI_VDEC_GetChnParam_t)
#define MI_VDEC_SEND_STREAM               _IOWR('i', 12, MI_VDEC_ChnVideoStream_t)
#define MI_VDEC_PAUSE_CHN                 _IOW('i', 13, MI_VDEC_CHN)
#define MI_VDEC_REFRESH_CHN               _IOW('i', 14, MI_VDEC_CHN)
#define MI_VDEC_RESUME_CHN                _IOW('i', 15, MI_VDEC_CHN)
#define MI_VDEC_STEP_CHN                  _IOW('i', 16, MI_VDEC_CHN)
#define MI_VDEC_GET_USER_DATA             _IOWR('i', 17, MI_VDEC_GetUserData_t)
#define MI_VDEC_SET_DISPLAY_MODE          _IOW('i', 18, MI_VDEC_GetDisplayMode_t)
#define MI_VDEC_GET_DISPLAY_MODE          _IOWR('i', 19, MI_VDEC_GetDisplayMode_t)
#define MI_VDEC_SET_OUTPUTPORT_ATTR       _IOW('i', 20, MI_VDEC_GetOutputPortAttr_t)
#define MI_VDEC_GET_OUTPUTPORT_ATTR       _IOWR('i', 21, MI_VDEC_GetOutputPortAttr_t)
#define MI_VDEC_SET_OUTBUF_LAYOUT_MODE    _IOW('i', 22, MI_VDEC_GetOutbufLayoutMode_t)
#define MI_VDEC_GET_OUTBUF_LAYOUT_MODE    _IOWR('i', 23, MI_VDEC_GetOutbufLayoutMode_t)
#define MI_VDEC_SET_DEST_CROP             _IOW('i', 24, MI_VDEC_GetDestCrop_t)
#define MI_VDEC_GET_DEST_CROP             _IOWR('i', 25, MI_VDEC_GetDestCrop_t)
#define MI_VDEC_SET_CHN_ERR_HANDLEPOLICY  _IOW('i', 26, MI_VDEC_SetChnErrHandlePolicy_t)

#endif
