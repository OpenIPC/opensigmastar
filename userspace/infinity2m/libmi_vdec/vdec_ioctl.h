#ifndef _VDEC_IOCTL_H_
#define _VDEC_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdec_datatype.h"

typedef struct MI_VDEC_InitDev_s
{
    MI_VDEC_InitParam_t stInitParam;
} MI_VDEC_InitDev_t;

typedef struct MI_VDEC_CreateChn_s
{
    MI_U32 VdecChn;
    MI_VDEC_ChnAttr_t stChnAttr;
} MI_VDEC_CreateChn_t;

typedef struct MI_VDEC_GetChnStat_s
{
    MI_U32 VdecChn;
    MI_VDEC_ChnStat_t stChnStat;
} MI_VDEC_GetChnStat_t;

typedef struct MI_VDEC_GetChnParam_s
{
    MI_U32 VdecChn;
    MI_VDEC_ChnParam_t stChnParam;
} MI_VDEC_GetChnParam_t;

typedef struct MI_VDEC_GetDisplayMode_s
{
    MI_U32 VdecChn;
    MI_VDEC_DisplayMode_e eDisplayMode;
} MI_VDEC_GetDisplayMode_t;

typedef struct MI_VDEC_GetUserData_s
{
    MI_U32 VdecChn;
    MI_BOOL bValid;
    MI_U16 u16DataLen;
    MI_S32 s32MilliSec;
    MI_U8 au8UserData[2048];
} MI_VDEC_GetUserData_t;

typedef struct MI_VDEC_GetOutputPortAttr_s
{
    MI_U32 VdecChn;
    MI_VDEC_OutputPortAttr_t stOutputPortAttr;
} MI_VDEC_GetOutputPortAttr_t;

typedef struct MI_SYS_ChnInputPortGetBuf_s
{
    MI_U32 VdecChn;
    MI_VDEC_BufConf_t stBufConf;
    MI_VDEC_BufInfo_t stBufInfo;
} MI_VDEC_ChnEsBuf_t;

typedef struct MI_VDEC_GetOutbufLayoutMode_s
{
    MI_VDEC_OutbufLayoutMode_e eBufTileMode;
} MI_VDEC_GetOutbufLayoutMode_t;

#define MI_VDEC_INIT_DEV                    _IOW('i', 0, MI_VDEC_InitDev_t)
#define MI_VDEC_DE_INIT_DEV                 _IOW('i', 1, MI_U16)
#define MI_VDEC_CREATE_CHN                  _IOW('i', 2, MI_VDEC_CreateChn_t)
#define MI_VDEC_DESTROY_CHN                 _IOW('i', 3, MI_U32)
#define MI_VDEC_GET_CHN_ATTR                _IOWR('i', 4, MI_VDEC_CreateChn_t)
#define MI_VDEC_START_CHN                   _IOW('i', 5, MI_U32)
#define MI_VDEC_STOP_CHN                    _IOW('i', 6, MI_U32)
#define MI_VDEC_GET_CHN_STAT                _IOWR('i', 7, MI_VDEC_GetChnStat_t)
#define MI_VDEC_FLUSH_CHN                   _IOW('i', 8, MI_U32)
#define MI_VDEC_RESET_CHN                   _IOW('i', 9, MI_U32)
#define MI_VDEC_SET_CHN_PARAM               _IOW('i', 10, MI_VDEC_GetChnParam_t)
#define MI_VDEC_GET_CHN_PARAM               _IOWR('i', 11, MI_VDEC_GetChnParam_t)
#define MI_VDEC_GET_USER_DATA               _IOWR('i', 12, MI_VDEC_GetUserData_t)
#define MI_VDEC_SET_DISPLAY_MODE            _IOW('i', 13, MI_VDEC_GetDisplayMode_t)
#define MI_VDEC_GET_DISPLAY_MODE            _IOWR('i', 14, MI_VDEC_GetDisplayMode_t)
#define MI_VDEC_SET_OUTPUT_PORT_ATTR        _IOW('i', 15, MI_VDEC_GetOutputPortAttr_t)
#define MI_VDEC_GET_OUTPUT_PORT_ATTR        _IOWR('i', 16, MI_VDEC_GetOutputPortAttr_t)
#define MI_VDEC_COPY_ESBUFFER_FROM_USER     _IOWR('i', 17, MI_VDEC_ChnEsBuf_t)
#define MI_VDEC_SET_OUTPUT_PORT_LAYOUT_MODE _IOW('i', 18, MI_VDEC_GetOutbufLayoutMode_t)
#define MI_VDEC_GET_OUTPUT_PORT_LAYOUT_MODE _IOWR('i', 19, MI_VDEC_GetOutbufLayoutMode_t)

#endif
