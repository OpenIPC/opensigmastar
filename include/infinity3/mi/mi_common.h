#ifndef __MI_COMMON_H__
#define __MI_COMMON_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/time.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <math.h>
#include <unistd.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <limits.h>
#include <malloc.h>
#include <assert.h>

#include "mi_common_debug.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef char S8;
typedef short S16;
typedef int S32;

typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned int U32;
typedef unsigned long long U64;
typedef long long S64;

typedef float F32;

typedef enum
{
    FALSE = 0,
    TRUE = 1,
} BOOL;

#ifndef VOID
#define VOID void
#endif

#ifndef NULL
#define NULL 0L
#endif

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define MIN(x,y) (((x) < (y)) ? (x) : (y))
#define MAX(x,y) (((x) > (y)) ? (x) : (y))
#define MID(x,y,z) MAX((x), MIN((y), (z)))
#define SGN(x) (((x) >= 0) ? 1 : -1)

#define MI_ISP_CHECK_STATUS_ENABLE TRUE

#define WRAPER_CHECK_FUNCPTR(PTR) if(NULL == PTR){LOG_ERROR(DBG_MODULE_WRAPER,"not support %s now.\n",__func__);return -1;}
#define WRAPER_CHECK_FUNCPTR_NORETURN(PTR) if(NULL == PTR){LOG_ERROR(DBG_MODULE_WRAPER,"not support %s now.\n",__func__);return;}

#define MI_RETURN(ERRORCODE) switch((int)ERRORCODE) {case OMX_ErrorNone: return MI_RET_SUCCESS;case OMX_ErrorTimeout:case MI_RET_TIMEOUT:return MI_RET_TIMEOUT;case OMX_ErrorBadParameter:case MI_RET_BAD_PARAMETER:return MI_RET_BAD_PARAMETER;case OMX_ErrorNotReady:case MI_RET_NOT_READY:return MI_RET_NOT_READY;case MI_RET_BUSY:return MI_RET_BUSY;case MI_RET_DEVICE_NOT_EXIST:return MI_RET_DEVICE_NOT_EXIST;case OMX_ErrorComponentNotFound:case MI_RET_RESOURCE_LIMITED:return MI_RET_RESOURCE_LIMITED;case OMX_ErrorUndefined:case MI_RET_UNDERFINED:return MI_RET_UNDERFINED;case MI_RET_FAIL:default:return MI_RET_FAIL;}

typedef void *MI_HANDLE;

typedef enum _MI_RET_E
{
    MI_RET_FAIL = -1,
    MI_RET_SUCCESS = 0x00000000,
    MI_RET_BAD_PARAMETER = 0x00000001,
    MI_RET_NOT_CONFIG = 0x00000002,
    MI_RET_NOT_SUPPORT = 0x00000003,
    MI_RET_MEMORY_OUT = 0x00000004,
    MI_RET_OVERFLOW = 0x00000005,
    MI_RET_NOT_READY = 0x00000006,
    MI_RET_BUSY = 0x00000007,
    MI_RET_TIMEOUT = 0x00000008,
    MI_RET_INVALID_STATE = 0x00000009,
    MI_RET_HARDWARE_ERROR = 0x0000000A,
    MI_RET_VERSION_MISMATCH = 0x0000000B,
    MI_RET_RESOURCE_LIMITED = 0x0000000C,
    MI_RET_DEVICE_EXIST = 0x0000000D,
    MI_RET_DEVICE_NOT_EXIST = 0x0000000E,
    MI_RET_CHANNEL_EXIST = 0x0000000F,
    MI_RET_CHANNEL_NOT_EXIST = 0x00000010,
    MI_RET_SAT_X_FAIL = 0X10000000,
    MI_RET_UNDERFINED = 0x00000011,

    MI_MVE_RET_INIT_ERROR = 0x10000101,
    MI_MVE_RET_IC_CHECK_ERROR = 0x10000102,
    MI_MVE_RET_INVALID_HANDLE = 0x10000103,
    MI_MVE_RET_INVALID_PARAMETER = 0x10000104,
    MI_MVE_RET_INVALID_ADDRESS = 0x10000105,
    MI_MVE_RET_NOT_SUPPORT = 0x10000106,
    MI_MVE_RET_HARDWARE_TIMEOUT = 0x10000107,
    MI_MVE_RET_HARDWARE_ERROR = 0x10000108,
    MI_MVE_RET_HARDWARE_BUSY = 0x10000109,
    MI_MVE_RET_INVALID_BUFFER_NAME = 0x1000010A,
    MI_MVE_RET_MALLOC_ERROR = 0x1000010B,

    MI_BCRY_RET_INIT_ERROR = 0x10000201,
    MI_BCRY_RET_IC_CHECK_ERROR = 0x10000202,
    MI_BCRY_RET_INVALID_HANDLE = 0x10000203,
    MI_BCRY_RET_INVALID_SAMPLERATE = 0x10000204,

    MI_VG_RET_INIT_ERROR = 0x10000301,
    MI_VG_RET_IC_CHECK_ERROR = 0x10000302,
    MI_VG_RET_INVALID_HANDLE = 0x10000303,
    MI_VG_RET_INVALID_USER_INFO_POINTER = 0x10000304,
    MI_VG_RET_INVALID_ENVIRONMENT_STATE = 0x10000305,
    MI_VG_RET_INVALID_ENVIRONMENT_POINTER = 0x10000306,
    MI_VG_RET_INVALID_LINE_NUMBER = 0x10000307,
    MI_VG_RET_INVALID_LINE_POINTER = 0x10000308,
    MI_VG_RET_INVALID_COORDINATE_POINTER = 0x10000309,
    MI_VG_RET_INVALID_FIRST_LINE_INFO = 0x1000030A,
    MI_VG_RET_INVALID_SECOND_LINE_INFO = 0x1000030B,
    MI_VG_RET_INVALID_THRESHOLD = 0x1000030C,
    MI_VG_RET_INVALID_THRESHOLD_POINTER = 0x1000030D,
    MI_VG_RET_INVALID_INPUT_POINTER = 0x1000030E,
    MI_VG_RET_OPERATE_ERROR = 0x1000030F,
    MI_VG_RET_INVALID_ALARM_POINTER = 0x10000310,
    MI_VG_RET_INVALID_DEBUG_POINTER = 0x10000311,

    MI_MD_RET_INIT_ERROR = 0x10000401,
    MI_MD_RET_IC_CHECK_ERROR = 0x10000402,
    MI_MD_RET_INVALID_HANDLE = 0x10000403,
    MI_MD_RET_INVALID_PARAMETER = 0x10000404,
    MI_MD_RET_MALLOC_ERROR = 0x10000405,
    MI_MD_RET_REGION_INIT_ERROR = 0x10000406,

    MI_OD_RET_INIT_ERROR = 0x10000501,
    MI_OD_RET_IC_CHECK_ERROR = 0x10000502,
    MI_OD_RET_INVALID_HANDLE = 0x10000503,
    MI_OD_RET_INVALID_PARAMETER = 0x10000504,
    MI_OD_RET_INVALID_WINDOW = 0x10000505,
    MI_OD_RET_INVALID_COLOR_TYPE = 0x10000506,

    MI_FDFR_RET_INIT_ERROR = 0x10000601,
    MI_FDFR_RET_IC_CHECK_ERROR = 0x10000602,
    MI_FDFR_RET_INVALID_HANDLE = 0x10000603,
    MI_FDFR_RET_INVALID_PARAMETER = 0x10000604,
    MI_FDFR_RET_FD_ENABLE_ERROR = 0x10000605,
    MI_FDFR_RET_FR_ENABLE_ERROR = 0x10000606,
    MI_FDFR_RET_FR_GET_FEATURE_DATA_ERROR = 0x10000607,
    MI_FDFR_RET_FR_SET_FEATURE_DATA_ERROR = 0x10000608,
    MI_FDFR_RET_IN_IMAGE_ERROR = 0x10000609
} MI_RET;

#define MALLOC(s) malloc(s)
#define FREEIF(m) if(m!=0){free(m);m=NULL;}

typedef struct _Point_t
{
    S32 x;
    S32 y;
} Point_t;

typedef struct _Size_t
{
    U32 width;
    U32 height;
} Size_t;

typedef struct _Rect_t
{
    S32 x;
    S32 y;
    U32 width;
    U32 height;
} Rect_t;

typedef struct _YUVColor_t
{
    U8 y;
    U8 u;
    U8 v;
    U8 transparent;
} YUVColor_t;

typedef enum _Rotate_e
{
    ROTATE_0 = 0,
    ROTATE_90 = 1,
    ROTATE_180 = 2,
    ROTATE_270 = 3,
} Rotate_e;

typedef struct _Color_t
{
    U8 a;
    U8 r;
    U8 g;
    U8 b;
} Color_t;

typedef S32 VI_CHN;
typedef S32 VENC_CHN;

typedef enum _ChnType_e
{
    AI_CHANNEL = 0,
    AO_CHANNEL,
    AENC_CHANNEL,
    ADEC_CHANNEL,

    VI_CHANNEL,
    VENC_CHANNEL,

    CHANNEL_NUM,
} ChnType_e;

typedef enum
{
    TUNNEL_MODE = 0,
    USER_MODE,
    SHARE_MODE,
    NOT_TUNNEL_MODE,
    INVALID_MODE
} ChannelMode_e;

typedef struct _Chn_t
{
    ChnType_e chnType;
    U32 deviceID;
    U32 chnID;
} Chn_t;

#ifdef __cplusplus
}
#endif

#endif
