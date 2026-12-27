#ifndef _MI_IVE_DEBUG_H_
#define _MI_IVE_DEBUG_H_

typedef struct MI_IVE_DEBUG_ModDbgParam_s MI_IVE_DEBUG_ModDbgParam_t;
typedef struct MI_IVE_DEBUG_ProcfsOps_s MI_IVE_DEBUG_ProcfsOps_t;
typedef struct MI_IVE_DEBUG_StatParam_s MI_IVE_DEBUG_StatParam_t;

#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "mi_common_datatype.h"

struct MI_IVE_DEBUG_ProcfsOps_s
{
    void (*mi_ive_debug_GetRequestListStatus)(MI_U8, void *, MI_S8 *, MI_U8 *);
};

typedef struct MI_IVE_DEBUG_ProcfsOps_s MI_IVE_DEBUG_ProcfsOps_t;

typedef enum
{
    E_MI_IVE_ISR_DONE = 0,
    E_MI_IVE_ISR_BACK_PRES = 1,
    E_MI_IVE_ISR_OTHER = 2,
    E_MI_IVE_ISR_MAX = 3,
} MI_IVE_IsrType_e;

struct MI_IVE_DEBUG_StatParam_s
{
    MI_U32 u32TaskCnt;
    MI_U32 u32FireCnt;
    MI_U32 u32IsrCnt[3];
    MI_U32 u32ResetCnt;
    CamOsAtomic_t stWorkCnt;
};

typedef struct MI_IVE_DEBUG_StatParam_s MI_IVE_DEBUG_StatParam_t;

struct MI_IVE_DEBUG_ModDbgParam_s
{
    CamOsAtomic_t *pstDevState;
    MI_U32 *pu32ClkRate;
    MI_U32 *pu32IrqNum;
    MI_U8 u8RequestListNum;
    MI_IVE_DEBUG_StatParam_t stDbgStat;
    MI_U32 u32TimeoutCnt;
    DRV_IVE_IOC_CONFIG stTimeoutCfg[8];
    MI_PHY u64DebugMemPa[256];
    void *pDebugMemUsrVa[256];
    void *pDebugMemKnlVa[256];
    CamOsMutex_t stChnMutex[256];
    MI_IVE_DEBUG_ProcfsOps_t *pstIveProcfsOps;
};

typedef struct MI_IVE_DEBUG_ModDbgParam_s MI_IVE_DEBUG_ModDbgParam_t;

void *MI_IVE_DEBUG_GetModDbgParam(void);

MI_S32 MI_IVE_DEBUG_InitChnDbgInfo(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa);

MI_S32 MI_IVE_DEBUG_DeinitChnDbgInfo(MI_IVE_HANDLE hHandle, MI_U8 bForceDeinit);

void MI_IVE_DEBUG_UpdateTimeoutInfo(void *pFileData);

void MI_IVE_DEBUG_InitProcFs(void *pDevData);

void MI_IVE_DEBUG_DeinitProcFs(void);

#endif
