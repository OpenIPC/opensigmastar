#ifndef _DRV_ISP_USERSNR_H_
#define _DRV_ISP_USERSNR_H_


#include "cam_os_wrapper.h"
#include "mi_isp_hw_dep_datatype.h"

typedef CusUserSnrCommonBus_t ISP_UserSnrCommbus_t;

typedef CusUserSnrRegData_t ISP_UserSnrI2cData_t;

typedef CusUserSnrRegInfo_t ISP_UserSnrRegInfo_t;

typedef struct
{
    u32 regNum;
    ISP_UserSnrCommbus_t comBus;
    ISP_UserSnrI2cData_t regData[40];
} ISP_UserSnrI2cInfo_t;

#endif
