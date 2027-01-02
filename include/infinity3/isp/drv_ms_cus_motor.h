#ifndef _DRV_MS_CUS_MOTOR_H_
#define _DRV_MS_CUS_MOTOR_H_

#include "isp_i2c_api.h"

struct __ms_cus_motor_hdl_t;

typedef enum
{
    CUS_MOTOR_ISP_SOC = 0,
    CUS_MOTOR_ISP_EXT = 1,
} CUS_AFMOTOR_ISPTYPE;

typedef enum
{
    CUS_MOVE_SLOW = 0,
    CUS_MOVE_MIDDLE = 1,
    CUS_MOVE_QUICK = 2,
} CUS_AFMOTOR_GEAR;

typedef int (*Cus_AFMotor_Init)(struct __ms_cus_motor_hdl_t *);
typedef int (*Cus_AFMotor_Release)(struct __ms_cus_motor_hdl_t *);
typedef int (*Cus_AFMotor_isReady)(struct __ms_cus_motor_hdl_t *);
typedef int (*Cus_AFMotor_PowerDown)(struct __ms_cus_motor_hdl_t *);
typedef int (*Cus_AFMotor_PowerUp)(struct __ms_cus_motor_hdl_t *);
typedef int (*Cus_AFMotor_Parking)(struct __ms_cus_motor_hdl_t *);
typedef int (*Cus_AFMotor_SetPos)(struct __ms_cus_motor_hdl_t *, int, int);
typedef int (*Cus_AFMotor_GetPos)(struct __ms_cus_motor_hdl_t *, int *);
typedef int (*Cus_AFMotor_GetNormalRange)(struct __ms_cus_motor_hdl_t *, int *, int *);
typedef int (*Cus_AFMotor_GetMacroRange)(struct __ms_cus_motor_hdl_t *, int *, int *);
typedef int (*Cus_AFMotor_GetMaxStep)(struct __ms_cus_motor_hdl_t *, int *);
typedef int (*Cus_AFMotor_GetMinStep)(struct __ms_cus_motor_hdl_t *, int *);
typedef int (*Cus_AFMotor_GetInfo)(struct __ms_cus_motor_hdl_t *, void *);
typedef int (*Cus_AFMotor_SetGear)(struct __ms_cus_motor_hdl_t *, CUS_AFMOTOR_GEAR);
struct __ms_cus_motor_hdl_t
{
    short lib_idx;
    app_i2c_cfg i2c_cfg;
    unsigned int : 16;
    void *motor_hdl;
    CUS_AFMOTOR_GEAR eGear;
    CUS_AFMOTOR_ISPTYPE isp_type;
    Cus_AFMotor_Init pCus_AFMotor_Init;
    Cus_AFMotor_Release pCus_AFMotor_Release;
    Cus_AFMotor_isReady pCus_AFMotor_isReady;
    Cus_AFMotor_PowerDown pCus_AFMotor_PowerDown;
    Cus_AFMotor_PowerUp pCus_AFMotor_PowerUp;
    Cus_AFMotor_Parking pCus_AFMotor_Parking;
    Cus_AFMotor_SetPos pCus_AFMotor_SetPos;
    Cus_AFMotor_GetPos pCus_AFMotor_GetPos;
    Cus_AFMotor_GetNormalRange pCus_AFMotor_GetNormalRange;
    Cus_AFMotor_GetMacroRange pCus_AFMotor_GetMacroRange;
    Cus_AFMotor_GetMaxStep pCus_AFMotor_GetMaxStep;
    Cus_AFMotor_GetMinStep pCus_AFMotor_GetMinStep;
    Cus_AFMotor_GetInfo pCus_AFMotor_GetInfo;
    Cus_AFMotor_SetGear pCus_AFMotor_SetGear;
} __attribute__((packed, aligned(2)));

#endif
