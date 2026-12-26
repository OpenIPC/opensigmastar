#ifndef _DRV_ISP_IP_H_
#define _DRV_ISP_IP_H_


#include "cam_os_wrapper.h"

typedef enum
{
    E_ISP_DNR_PREHIST_DS_1 = 0,
    E_ISP_DNR_PREHIST_DS_2 = 1,
    E_ISP_DNR_PREHIST_DS_4 = 2,
    E_ISP_DNR_PREHIST_DS_8 = 3,
} ISP_DnrPreHistDs_e;

typedef struct
{
    u8 reg_rgb_in;
    u8 reg_yuv_order;
    u8 reg_yc16bit;
    u8 reg_ext_mode;
    u8 reg_sensor_array;
    u8 reg_rgbir_format;
} ISP_InputDataFormatCtrl_t;

typedef struct
{
    u32 actualHeight;
    u32 offset;
    u32 currentAddr;
    u32 originAddr;
    u32 lastOffset;
    u32 lastAddr;
} ISP_TnrRingRecord_t;

#endif
