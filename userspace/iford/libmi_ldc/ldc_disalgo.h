#ifndef _LDC_DISALGO_H_
#define _LDC_DISALGO_H_

#include "gyro_demo.h"
#include "mi_common_datatype.h"
#include "mi_eis_algo.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_share_datatype.h"

struct LDC_DISALGO_GYRO_Param_s
{
    MI_U32 u32NeedBufSize;
    unsigned char *pBuf;
    MI_EIS_ALGO_RUNTIMEPARAM_t stAlgoRunParam;
    MI_EIS_ALGO_INITPARAM_t stAlgoInitParam;
    MI_EIS_ALGO_RUNTIMEOUT_t stAlgoRunOutParam;
    void *pstGyroDevInfo;
};

typedef struct LDC_DISALGO_GYRO_Param_s LDC_DISALGO_GYRO_Param_t;

typedef struct LDC_DISALGO_Instance_s LDC_DISALGO_Instance_t;

struct LDC_DISALGO_Ops_s
{
    MI_S32 (*startAlgo)(LDC_DISALGO_Instance_t *, mi_ldc_DisAlgoAttr_t *);
    void (*stopAlgo)(LDC_DISALGO_Instance_t *);
    MI_S32 (*calMatrix)(LDC_DISALGO_Instance_t *, mi_ldc_DisEventData_t *, mi_ldc_DisAlgoAttr_t *);
};

typedef struct LDC_DISALGO_Ops_s LDC_DISALGO_Ops_t;

struct LDC_DISALGO_Instance_s
{
    MI_BOOL bStarted;
    MI_LDC_DISMode_e eDisMode;
    LDC_DISALGO_Ops_t stDisAlgoOps;
    mi_ldc_ChnInfo_t *pstChnInfo;
    MI_EIS_ALGO_HANDLE pEisAlgoHandle;
    gyro_ioc_handle_t stGyroHandle;
    LDC_DISALGO_GYRO_Param_t stGyroParam;
    MI_S32 s32IMUCalibType;
};

void LDC_DISALGO_Init(LDC_DISALGO_Instance_t **ppstInst);

void LDC_DISALGO_DeInit(LDC_DISALGO_Instance_t *pstInst);

MI_S32 LDC_DISALGO_StartOps(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisAlgoAttr_t *pstDisalgoAttr);

void LDC_DISALGO_StopOps(LDC_DISALGO_Instance_t *pstInst);

MI_S32 LDC_DISALGO_CalMatrix(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisEventData_t *pstDisData, mi_ldc_DisAlgoAttr_t *pstDisAlgoAttr);

MI_S32 LDC_DISALGO_GYRO_StartAlgo(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisAlgoAttr_t *pstDisalgoAttr);

void LDC_DISALGO_GYRO_StopAlgo(LDC_DISALGO_Instance_t *pstInst);

MI_S32 LDC_DISALGO_GYRO_CalMatrix(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisEventData_t *pstDisData, mi_ldc_DisAlgoAttr_t *pstDisAlgoAttr);

#endif
