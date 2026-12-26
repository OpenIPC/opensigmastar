#ifndef _MHAL_VPE_ISP_H_
#define _MHAL_VPE_ISP_H_


#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"

typedef MS_U32 MHAL_ISP_DEV;

typedef struct
{
    MHAL_ISP_DEV u32DevId;
    u32 u32Channel;
    u32 u32Width;
    u32 u32Height;
    MI_SYS_PixelFormat_e ePixelFmt;
    MS_BOOL bEnable;
} MHalVpeIspDatagenConfig_t;

#endif
