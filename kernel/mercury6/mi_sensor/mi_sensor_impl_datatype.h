#ifndef _MI_SENSOR_IMPL_DATATYPE_H_
#define _MI_SENSOR_IMPL_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct MI_SENSOR_IMPL_PlaneInfo_s
{
    MI_SNR_PlaneInfo_t stPlaneInfo;
    MI_SNR_Anadec_SrcAttr_t stBT656SrcAttr;
};

typedef struct MI_SENSOR_IMPL_PlaneInfo_s MI_SENSOR_IMPL_PlaneInfo_t;

struct MI_SENSOR_IMPL_PadInfo_s
{
    MI_BOOL bEnable;
    MI_U32 u32Fps;
    MI_SENSOR_IMPL_PlaneInfo_t stPlane[4];
    MI_SNR_PADInfo_t stPadInfo;
    MI_U32 u32ResCount;
    MI_SNR_Res_t stCurRes;
    MI_U8 u8CurResIndex;
    MI_U8 u8SetResIndex;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_BOOL bPlaneMode;
};

typedef struct MI_SENSOR_IMPL_PadInfo_s MI_SENSOR_IMPL_PadInfo_t;

#endif
