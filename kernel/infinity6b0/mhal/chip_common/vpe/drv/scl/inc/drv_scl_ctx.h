#ifndef _MHAL_CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_CTX_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_CTX_H_

#include "../../../hal/infinity6b0/scl/inc/hal_scl_st.h"

typedef enum
{
    E_DRV_SCL_CTX_ID_SC_ALL = 0,
    E_DRV_SCL_CTX_ID_SC_VIP = 0,
    E_DRV_SCL_CTX_ID_NUM = 1,
} DrvSclCtxIdType_e;

typedef enum
{
    E_DRV_SCL_CTX_LAST_SC_NONE = 0,
    E_DRV_SCL_CTX_LAST_SC_MAIN = 1,
    E_DRV_SCL_CTX_LAST_SC_SUB = 2,
    E_DRV_SCL_CTX_LAST_SC_ALL = 3,
} DrvSclCtxLastCtxType_e;

typedef struct
{
    unsigned char bUsed;
    short unsigned int u16InstId;
    DrvSclCtxIdType_e enCtxId;
    HalSclHandlerConfig_t stCtx;
} DrvSclCtxConfig_t;

typedef struct
{
    unsigned char bLock;
    long int s32Mutex;
    long int s32Sem;
} DrvSclCtxLockConfig_t;

unsigned char DrvSclCtxInit(void);

unsigned char DrvSclCtxDeInit(void);

DrvSclCtxConfig_t *DrvSclCtxAllocate(DrvSclCtxIdType_e enCtxId);

unsigned char DrvSclCtxFree(DrvSclCtxConfig_t *pstDrvCtx);

DrvSclCtxLastCtxType_e DrvSclCtxIsLastHandler(DrvSclCtxConfig_t *pstDrvCtx);

unsigned char DrvSclCtxSetLockConfig(DrvSclCtxIdType_e enCtxId);

unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId);

void DrvSclCtxDumpInquireBuf(void *pvCtx);

void DrvSclCtxDumpRegSetting(long unsigned int u32RegAddr, unsigned char bAllbank, void *pvCtx);

DrvSclCtxConfig_t *DrvSclCtxGetCtx(short unsigned int u16Inst);

#endif
