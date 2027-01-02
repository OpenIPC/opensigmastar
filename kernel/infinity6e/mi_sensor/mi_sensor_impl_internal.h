#ifndef _MI_SENSOR_IMPL_INTERNAL_H_
#define _MI_SENSOR_IMPL_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_sensor_datatype.h"

struct mi_Snr_PlaneInfo_s
{
    MI_SNR_PlaneInfo_t stPlaneInfo;
    MI_SNR_Anadec_SrcType_e eBT656SrcType;
};

typedef struct mi_Snr_PlaneInfo_s mi_Snr_PlaneInfo_t;

struct mi_Snr_PadInfo_s
{
    MI_BOOL bEnable;
    MI_U32 u32Fps;
    mi_Snr_PlaneInfo_t stPlane[3];
    MI_SNR_PADInfo_t stPadInfo;
    MI_U32 u32ResCount;
    MI_SNR_Res_t stCurRes __attribute__((aligned(4)));
    MI_U8 u8CurResIndex;
    MI_U8 u8SetResIndex;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_BOOL bPlaneMode;
} __attribute__((aligned(4)));

typedef struct mi_Snr_PadInfo_s mi_Snr_PadInfo_t;

#endif
