#ifndef _SENSOR_IOCTL_H_
#define _SENSOR_IOCTL_H_

typedef struct MI_SENSOR_AnadecSrcAttr_s MI_SENSOR_AnadecSrcAttr_t;
typedef struct MI_SENSOR_CustFunc_s MI_SENSOR_CustFunc_t;
typedef struct MI_SENSOR_Disable_s MI_SENSOR_Disable_t;
typedef struct MI_SENSOR_Enable_s MI_SENSOR_Enable_t;
typedef struct MI_SENSOR_GetCurRes_s MI_SENSOR_GetCurRes_t;
typedef struct MI_SENSOR_GetFps_s MI_SENSOR_GetFps_t;
typedef struct MI_SENSOR_GetHdrCap_s MI_SENSOR_GetHdrCap_t;
typedef struct MI_SENSOR_GetOrien_s MI_SENSOR_GetOrien_t;
typedef struct MI_SENSOR_GetPadInfo_s MI_SENSOR_GetPadInfo_t;
typedef struct MI_SENSOR_GetPlaneInfo_s MI_SENSOR_GetPlaneInfo_t;
typedef struct MI_SENSOR_GetPlaneMode_s MI_SENSOR_GetPlaneMode_t;
typedef struct MI_SENSOR_GetRes_s MI_SENSOR_GetRes_t;
typedef struct MI_SENSOR_QueryResCount_s MI_SENSOR_QueryResCount_t;
typedef struct MI_SENSOR_SetFps_s MI_SENSOR_SetFps_t;
typedef struct MI_SENSOR_SetHdrType_s MI_SENSOR_SetHdrType_t;
typedef struct MI_SENSOR_SetOrien_s MI_SENSOR_SetOrien_t;
typedef struct MI_SENSOR_SetPlaneMode_s MI_SENSOR_SetPlaneMode_t;
typedef struct MI_SENSOR_SetRes_s MI_SENSOR_SetRes_t;
typedef struct MI_SNR_Anadec_SrcAttr_s MI_SNR_Anadec_SrcAttr_t;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SNR_Res_s MI_SNR_Res_t;

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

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
    MI_SNR_Res_t stSnrRes __attribute__((aligned(4)));
} __attribute__((aligned(4)));

typedef struct MI_SENSOR_GetRes_s MI_SENSOR_GetRes_t;

struct MI_SENSOR_GetCurRes_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes __attribute__((aligned(4)));
} __attribute__((aligned(4)));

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

struct MI_SENSOR_GetHdrCap_s
{
    MI_SNR_PADID eSnrPadId;
    MI_U32 u32HdrCap;
};

typedef struct MI_SENSOR_GetHdrCap_s MI_SENSOR_GetHdrCap_t;

struct MI_SENSOR_SetHdrType_s
{
    MI_SNR_PADID eSnrPadId;
    MI_SNR_HDRType_e eHdrType;
};

typedef struct MI_SENSOR_SetHdrType_s MI_SENSOR_SetHdrType_t;

#endif
