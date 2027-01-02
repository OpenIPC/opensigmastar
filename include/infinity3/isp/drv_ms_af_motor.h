#ifndef _DRV_MS_AF_MOTOR_H_
#define _DRV_MS_AF_MOTOR_H_

#include "isp_i2c_api.h"
#include "drv_ms_isp_hal.h"
#include "drv_ms_cus_motor.h"
#include "MsTypes.h"

struct __cam_af_motor_handle_t;

typedef enum
{
    MOTOR_ISP_SOC = 0,
    MOTOR_ISP_EXT = 1,
} AFMOTOR_ISPTYPE;

typedef enum
{
    MOVE_SLOW = 0,
    MOVE_MIDDLE = 1,
    MOVE_QUICK = 2,
} AFMOTOR_GEAR;

typedef struct
{
    unsigned int step15ms;
    unsigned int step33ms;
    unsigned int step66ms;
} AFMOTOR_STEP_SPEC;

typedef struct
{
    unsigned int tele;
    unsigned int wide;
} AFMOTOR_RANGE;

typedef struct
{
    unsigned int num;
    unsigned int *dof;
} AFMOTOR_DOF;

typedef struct
{
    unsigned int Version;
    AFMOTOR_STEP_SPEC step_spec;
    unsigned int noise_limit;
    AFMOTOR_RANGE normal;
    AFMOTOR_DOF normal_dof;
    AFMOTOR_RANGE macro;
    AFMOTOR_DOF macro_dof;
    AFMOTOR_GEAR eGear;
} AF_MOTOR_INFO_v1;

typedef int (*AFMotor_isReady)(struct __cam_af_motor_handle_t *);
typedef int (*AFMotor_PowerDown)(struct __cam_af_motor_handle_t *);
typedef int (*AFMotor_PowerUp)(struct __cam_af_motor_handle_t *);
typedef int (*AFMotor_Parking)(struct __cam_af_motor_handle_t *);
typedef int (*AFMotor_SetPos)(struct __cam_af_motor_handle_t *, int, int);
typedef int (*AFMotor_GetPos)(struct __cam_af_motor_handle_t *, int *);
typedef int (*AFMotor_GetInfo)(struct __cam_af_motor_handle_t *, void *);
typedef int (*AFMotor_SetGear)(struct __cam_af_motor_handle_t *, AFMOTOR_GEAR);
struct __cam_af_motor_handle_t
{
    int version;
    bool use_cus_motor;
    struct __ms_cus_motor_hdl_t *cus_motor_handle;
    app_i2c_cfg i2c_cfg;
    i2c_handle_t *bus;
    isp_hal_handle_t *isp;
    AFMOTOR_GEAR eGear;
    AFMOTOR_ISPTYPE isp_type;
    AFMotor_isReady pAFMotor_isReady;
    AFMotor_PowerDown pAFMotor_PowerDown;
    AFMotor_PowerUp pAFMotor_PowerUp;
    AFMotor_Parking pAFMotor_Parking;
    AFMotor_SetPos pAFMotor_SetPos;
    AFMotor_GetPos pAFMotor_GetPos;
    AFMotor_GetInfo pAFMotor_GetInfo;
    AFMotor_SetGear pAFMotor_SetGear;
};

typedef struct __cam_af_motor_handle_t cam_af_motor_handle_t;

#endif
