#ifndef _SENSOR_IOCTL_H_
#define _SENSOR_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"
#include <linux/ioctl.h>

struct MI_SENSOR_Enable_s
{
    MI_SNR_PADID eSnrPadId;
};

typedef struct MI_SENSOR_Enable_s MI_SENSOR_Enable_t;

struct MI_SENSOR_Disable_s
{
    MI_SNR_PADID eSnrPadId;
};

typedef struct MI_SENSOR_Disable_s MI_SENSOR_Disable_t;

struct MI_SENSOR_GetPadInfo_s
{
    MI_SNR_PADID eSnrPadId;
    MI_SNR_PADInfo_t stPadInfo;
};

typedef struct MI_SENSOR_GetPadInfo_s MI_SENSOR_GetPadInfo_t;

struct MI_SENSOR_GetPlaneInfo_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32PlaneId;
    MI_SNR_PlaneInfo_t stPlaneInfo;
};

typedef struct MI_SENSOR_GetPlaneInfo_s MI_SENSOR_GetPlaneInfo_t;

struct MI_SENSOR_GetFps_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32Fps;
};

typedef struct MI_SENSOR_GetFps_s MI_SENSOR_GetFps_t;

struct MI_SENSOR_SetFps_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32Fps;
};

typedef struct MI_SENSOR_SetFps_s MI_SENSOR_SetFps_t;

struct MI_SENSOR_AnadecSrcAttr_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t stSrcType;
};

typedef struct MI_SENSOR_AnadecSrcAttr_s MI_SENSOR_AnadecSrcAttr_t;

struct MI_SENSOR_QueryResCount_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32ResCount;
};

typedef struct MI_SENSOR_QueryResCount_s MI_SENSOR_QueryResCount_t;

struct MI_SENSOR_GetRes_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes;
};

typedef struct MI_SENSOR_GetRes_s MI_SENSOR_GetRes_t;

struct MI_SENSOR_GetCurRes_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes;
};

typedef struct MI_SENSOR_GetCurRes_s MI_SENSOR_GetCurRes_t;

struct MI_SENSOR_SetRes_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U8 u8ResIndex;
};

typedef struct MI_SENSOR_SetRes_s MI_SENSOR_SetRes_t;

struct MI_SENSOR_SetOrien_s
{
    MI_SNR_PADID eSnrPadId;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
};

typedef struct MI_SENSOR_SetOrien_s MI_SENSOR_SetOrien_t;

struct MI_SENSOR_GetOrien_s
{
    MI_SNR_PADID eSnrPadId;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
};

typedef struct MI_SENSOR_GetOrien_s MI_SENSOR_GetOrien_t;

struct MI_SENSOR_SetPlaneMode_s
{
    MI_SNR_PADID eSnrPadId;
    MI_BOOL bEnable;
};

typedef struct MI_SENSOR_SetPlaneMode_s MI_SENSOR_SetPlaneMode_t;

struct MI_SENSOR_GetPlaneMode_s
{
    MI_SNR_PADID eSnrPadId;
    MI_BOOL bEnable;
};

typedef struct MI_SENSOR_GetPlaneMode_s MI_SENSOR_GetPlaneMode_t;

struct MI_SENSOR_CustFunc_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32CmdId;
    MI_U32 u32DataSize;
    void *pCustData;
    MI_SNR_CUST_DIR_e eDir;
};

typedef struct MI_SENSOR_CustFunc_s MI_SENSOR_CustFunc_t;

#define MI_SENSOR_ENABLE _IOW('i', 0, MI_SENSOR_Enable_t)
#define MI_SENSOR_DISABLE _IOW('i', 1, MI_SENSOR_Disable_t)
#define MI_SENSOR_GET_PAD_INFO _IOWR('i', 2, MI_SENSOR_GetPadInfo_t)
#define MI_SENSOR_GET_PLANE_INFO _IOWR('i', 3, MI_SENSOR_GetPlaneInfo_t)
#define MI_SENSOR_GET_FPS _IOWR('i', 4, MI_SENSOR_GetFps_t)
#define MI_SENSOR_SET_FPS _IOW('i', 5, MI_SENSOR_SetFps_t)
#define MI_SENSOR_GET_ANADEC_SRC_ATTR _IOWR('i', 6, MI_SENSOR_AnadecSrcAttr_t)
#define MI_SENSOR_SET_ANADEC_SRC_ATTR _IOWR('i', 7, MI_SENSOR_AnadecSrcAttr_t)
#define MI_SENSOR_QUERY_RES_COUNT _IOWR('i', 8, MI_SENSOR_QueryResCount_t)
#define MI_SENSOR_GET_RES _IOWR('i', 9, MI_SENSOR_GetRes_t)
#define MI_SENSOR_GET_CUR_RES _IOWR('i', 10, MI_SENSOR_GetCurRes_t)
#define MI_SENSOR_SET_RES _IOW('i', 11, MI_SENSOR_SetRes_t)
#define MI_SENSOR_SET_ORIEN _IOW('i', 12, MI_SENSOR_SetOrien_t)
#define MI_SENSOR_GET_ORIEN _IOWR('i', 13, MI_SENSOR_GetOrien_t)
#define MI_SENSOR_SET_PLANE_MODE _IOW('i', 14, MI_SENSOR_SetPlaneMode_t)
#define MI_SENSOR_GET_PLANE_MODE _IOWR('i', 15, MI_SENSOR_GetPlaneMode_t)
#define MI_SENSOR_CUST_FUNC _IOWR('i', 16, MI_SENSOR_CustFunc_t)
#define E_MI_SENSOR_CMD_MAX 17

#endif
