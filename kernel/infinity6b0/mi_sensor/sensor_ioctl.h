#ifndef _SENSOR_IOCTL_H_
#define _SENSOR_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct MI_SNR_Enable_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
};

typedef struct MI_SNR_Enable_s MI_SNR_Enable_t;

struct MI_SNR_Disable_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
};

typedef struct MI_SNR_Disable_s MI_SNR_Disable_t;

struct MI_SNR_GetPadInfo_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_SNR_PADInfo_t stPadInfo;
};

typedef struct MI_SNR_GetPadInfo_s MI_SNR_GetPadInfo_t;

struct MI_SNR_GetPlaneInfo_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32PlaneId;
    MI_SNR_PlaneInfo_t stPlaneInfo;
};

typedef struct MI_SNR_GetPlaneInfo_s MI_SNR_GetPlaneInfo_t;

struct MI_SNR_GetFps_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32Fps;
};

typedef struct MI_SNR_GetFps_s MI_SNR_GetFps_t;

struct MI_SNR_SetFps_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32Fps;
};

typedef struct MI_SNR_SetFps_s MI_SNR_SetFps_t;

struct MI_SNR_GetBT656SrcType_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32PlaneId;
    MI_SNR_Anadec_SrcType_e stSrcType;
};

typedef struct MI_SNR_GetBT656SrcType_s MI_SNR_GetBT656SrcType_t;

struct MI_SNR_QueryResCount_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32ResCount;
};

typedef struct MI_SNR_QueryResCount_s MI_SNR_QueryResCount_t;

struct MI_SNR_GetRes_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes __attribute__((aligned(4)));
} __attribute__((aligned(4)));

typedef struct MI_SNR_GetRes_s MI_SNR_GetRes_t;

struct MI_SNR_GetCurRes_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U8 u8ResIndex;
    MI_SNR_Res_t stSnrRes __attribute__((aligned(4)));
} __attribute__((aligned(4)));

typedef struct MI_SNR_GetCurRes_s MI_SNR_GetCurRes_t;

struct MI_SNR_SetRes_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U8 u8ResIndex;
};

typedef struct MI_SNR_SetRes_s MI_SNR_SetRes_t;

struct MI_SNR_SetOrien_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
};

typedef struct MI_SNR_SetOrien_s MI_SNR_SetOrien_t;

struct MI_SNR_GetOrien_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
};

typedef struct MI_SNR_GetOrien_s MI_SNR_GetOrien_t;

struct MI_SNR_SetPlaneMode_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bEnable;
};

typedef struct MI_SNR_SetPlaneMode_s MI_SNR_SetPlaneMode_t;

struct MI_SNR_GetPlaneMode_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_BOOL bEnable;
};

typedef struct MI_SNR_GetPlaneMode_s MI_SNR_GetPlaneMode_t;

struct MI_SNR_CustFunc_s
{
    MI_SNR_PAD_ID_e eSnrPadId;
    MI_U32 u32CmdId;
    MI_U32 u32DataSize;
    void *pCustData;
    MI_SNR_CUST_DIR_e eDir;
};

typedef struct MI_SNR_CustFunc_s MI_SNR_CustFunc_t;

#endif
