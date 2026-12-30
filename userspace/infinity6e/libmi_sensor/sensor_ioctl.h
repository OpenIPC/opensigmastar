#ifndef _SENSOR_IOCTL_H_
#define _SENSOR_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_SNR_Enable_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
} MI_SNR_Enable_t;

typedef struct MI_SNR_Disable_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
} MI_SNR_Disable_t;

typedef struct MI_SNR_GetPadInfo_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_SNR_PADInfo_t stPadInfo;
} MI_SNR_GetPadInfo_t;

typedef struct MI_SNR_GetPlaneInfo_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32PlaneId;
    MI_SNR_PlaneInfo_t stPlaneInfo;
} MI_SNR_GetPlaneInfo_t;

typedef struct MI_SNR_GetFps_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32Fps;
} MI_SNR_GetFps_t;

typedef struct MI_SNR_SetFps_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32Fps;
} MI_SNR_SetFps_t;

typedef struct MI_SNR_GetBT656SrcType_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32PlaneId;
    MI_SNR_Anadec_SrcType_e stSrcType;
} MI_SNR_GetBT656SrcType_t;

typedef struct MI_SNR_QueryResCount_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32ResCount;
} MI_SNR_QueryResCount_t;

typedef struct MI_SNR_GetRes_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes;
} MI_SNR_GetRes_t;

typedef struct MI_SNR_GetCurRes_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes;
} MI_SNR_GetCurRes_t;

typedef struct MI_SNR_SetRes_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U8 u8ResIndex;
} MI_SNR_SetRes_t;

typedef struct MI_SNR_SetOrien_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
} MI_SNR_SetOrien_t;

typedef struct MI_SNR_GetOrien_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
} MI_SNR_GetOrien_t;

typedef struct MI_SNR_SetPlaneMode_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bEnable;
} MI_SNR_SetPlaneMode_t;

typedef struct MI_SNR_GetPlaneMode_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bEnable;
} MI_SNR_GetPlaneMode_t;

typedef struct MI_SNR_CustFunc_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32CmdId;
    MI_U32 u32DataSize;
    void *pCustData;
    MI_SNR_CUST_DIR_e eDir;
} MI_SNR_CustFunc_t;

#define MI_SENSOR_ENABLE             _IOW('i', 0, MI_SNR_Enable_t)
#define MI_SENSOR_DISABLE            _IOW('i', 1, MI_SNR_Disable_t)
#define MI_SENSOR_GET_PAD_INFO       _IOWR('i', 2, MI_SNR_GetPadInfo_t)
#define MI_SENSOR_GET_PLANE_INFO     _IOWR('i', 3, MI_SNR_GetPlaneInfo_t)
#define MI_SENSOR_GET_FPS            _IOWR('i', 4, MI_SNR_GetFps_t)
#define MI_SENSOR_SET_FPS            _IOW('i', 5, MI_SNR_SetFps_t)
#define MI_SENSOR_GET_BT656_SRC_TYPE _IOWR('i', 6, MI_SNR_GetBT656SrcType_t)
#define MI_SENSOR_QUERY_RES_COUNT    _IOWR('i', 7, MI_SNR_QueryResCount_t)
#define MI_SENSOR_GET_RES            _IOWR('i', 8, MI_SNR_GetRes_t)
#define MI_SENSOR_GET_CUR_RES        _IOWR('i', 9, MI_SNR_GetCurRes_t)
#define MI_SENSOR_SET_RES            _IOW('i', 10, MI_SNR_SetRes_t)
#define MI_SENSOR_SET_ORIEN          _IOW('i', 11, MI_SNR_SetOrien_t)
#define MI_SENSOR_GET_ORIEN          _IOWR('i', 12, MI_SNR_GetOrien_t)
#define MI_SENSOR_SET_PLANE_MODE     _IOW('i', 13, MI_SNR_SetPlaneMode_t)
#define MI_SENSOR_GET_PLANE_MODE     _IOWR('i', 14, MI_SNR_GetPlaneMode_t)
#define MI_SENSOR_CUST_FUNCTION      _IOWR('i', 15, MI_SNR_CustFunc_t)

#endif
