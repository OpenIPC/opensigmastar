#ifndef _SENSORDRIVER_DRV_MS_CUS_VCM_H_
#define _SENSORDRIVER_DRV_MS_CUS_VCM_H_

#include "int-ll64.h"
#include "sensor_i2c_api.h"

typedef enum
{
    CUS_VCM_POL_POS = 0,
    CUS_VCM_POL_NEG = 1,
} CUS_VCM_POL;

struct __VcmIfAPI
{
    int (*PowerOff)(u32, CUS_VCM_POL);
    int (*Reset)(u32, CUS_VCM_POL);
};

typedef struct __VcmIfAPI VcmIfAPI;

struct __ms_cus_vcm
{
    char model_id[32];
    void *private_data;
    app_i2c_cfg i2c_cfg __attribute__((aligned(1)));
    i2c_handle_t *i2c_bus;
    VcmIfAPI *vcm_if_api;
    int (*pCus_vcm_PowerOn)(struct __ms_cus_vcm *, u32);
    int (*pCus_vcm_PowerOff)(struct __ms_cus_vcm *, u32);
    int (*pCus_vcm_Init)(struct __ms_cus_vcm *);
    int (*pCus_vcm_SetPos)(struct __ms_cus_vcm *, u32);
    int (*pCus_vcm_GetCurPos)(struct __ms_cus_vcm *, u32 *);
    int (*pCus_vcm_GetMinMaxPos)(struct __ms_cus_vcm *, u32 *, u32 *);
} __attribute__((aligned(4)));

typedef struct __ms_cus_vcm ms_cus_vcm;

typedef int (*VcmInitHandle)(ms_cus_vcm *);

#endif
