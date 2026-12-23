#ifndef _IMPL_SENSOR_MI_SENSOR_IMPL_DATATYPE_H_
#define _IMPL_SENSOR_MI_SENSOR_IMPL_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct MI_SENSOR_IMPL_PlaneInfo_s
{
    MI_SNR_PlaneInfo_t stPlaneInfo;
    MI_SNR_Anadec_SrcAttr_t stBT656SrcAttr;
};

typedef struct MI_SENSOR_IMPL_PlaneInfo_s MI_SENSOR_IMPL_PlaneInfo_t;

struct MI_SNR_LvdsAttr_s
{
    MI_U32 u32LaneNum;
    MI_U32 u32DataFormat;
    MI_U32 u32HsyncMode;
    MI_U32 u32SamplingDelay;
    MI_SNR_HDRHWMode_e eHdrHWmode;
    MI_U32 u32HdrVirChnNum;
};

typedef struct MI_SNR_LvdsAttr_s MI_SENSOR_IMPL_AttrLvds_t;

typedef union
{
    MI_SENSOR_IMPL_AttrLvds_t stLvdsAttr;
} MI_SENSOR_IMPL_IntfAttr_u;

struct MI_SENSOR_LVDS_PADInfo_s
{
    MI_U32 u32PlaneCount;
    MI_SNR_IntfMode_e eIntfMode;
    MI_SNR_HDRType_e eHDRMode;
    MI_SENSOR_IMPL_IntfAttr_u unIntfAttr;
    MI_BOOL bEarlyInit;
};

typedef struct MI_SENSOR_LVDS_PADInfo_s MI_SENSOR_LVDS_PADInfo_t;

struct MI_SENSOR_IMPL_PadInfo_s
{
    MI_BOOL bEnable;
    MI_U32 u32Fps;
    MI_SENSOR_IMPL_PlaneInfo_t stPlane[4];
    MI_SNR_PADInfo_t stPadInfo;
    MI_U32 u32ResCount;
    MI_SNR_Res_t stCurRes __attribute__((aligned(4)));
    MI_U8 u8CurResIndex;
    MI_U8 u8SetResIndex;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_BOOL bPlaneMode;
    MI_SENSOR_LVDS_PADInfo_t stPadInfoImpl;
} __attribute__((aligned(4)));

typedef struct MI_SENSOR_IMPL_PadInfo_s MI_SENSOR_IMPL_PadInfo_t;

#endif
