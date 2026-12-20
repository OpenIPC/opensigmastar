#ifndef _CAM_OS_WRAPPER_H_
#define _CAM_OS_WRAPPER_H_


typedef unsigned int u32;

typedef enum
{
    CAM_OS_OK               = 0,
    CAM_OS_FAIL             = -1,
    CAM_OS_PARAM_ERR        = -2,
    CAM_OS_ALLOCMEM_FAIL    = -3,
    CAM_OS_TIMEOUT          = -4,
    CAM_OS_RESOURCE_BUSY    = -5,
    CAM_OS_INTERRUPTED      = -6,
} CamOsRet_e;

typedef struct
{
    u32 nPriv[5];
} CamOsTsem_t;

CamOsRet_e CamOsTsemInit(CamOsTsem_t *ptTsem, u32 nVal);

CamOsRet_e CamOsTsemDeinit(CamOsTsem_t *ptTsem);

void CamOsTsemUp(CamOsTsem_t *ptTsem);

void CamOsTsemDown(CamOsTsem_t *ptTsem);

#endif
