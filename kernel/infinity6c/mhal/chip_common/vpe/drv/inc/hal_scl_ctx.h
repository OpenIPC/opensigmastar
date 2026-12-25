#ifndef _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_CTX_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_CTX_H_

#include "../pub/mhal_vpe.h"
#include "hal_scl_common.h"
#include "mi_common_datatype.h"

#define HAL_SCL_CTX_SRAM_TBL_CNT 336

typedef enum
{
    E_HAL_SCL_CTX_LAST_TYPE_NONE = 0,
    E_HAL_SCL_CTX_LAST_TYPE_ONE = 1,
    E_HAL_SCL_CTX_LAST_TYPE_ALL = 2,
    E_HAL_SCL_CTX_LAST_TYPE_MAX = 3,
} HAL_SCL_CTX_LastType_e;

typedef struct
{
    MI_BOOL bUsed;
    MI_U16 u16InstId;
    void *pvInquireTbl;
    MI_U32 u32TblCnt;
    void *apvSramTbl[11];
    MI_U32 au32SramTblCnt[11];
    MI_BOOL abSramTblUpdate[11];
    MHalSclInputPortMode_e enInMode;
    MHalSclInputDevice_e enInDev;
    MHalSclOutputMode_e enOutMode;
    MHalVpeSclPreCropConfig_t astPreCrop[11];
    MHalVpeSclPortSizeConfig_t astSize[11];
    MHalVpeSclPortMirrorFlipConfig_t astMirFlip[11];
    MHalVpeSclDmaConfig_t astDma[11];
    MHalVpeSclOutputPortBufferConfig_t astBuf[11];
    void *pvCmdqHandler;
    HAL_SCL_COMMON_InModeType_e enHalInMode;
    MI_U16 au16Plane[11];
    MI_BOOL abJpeUnlock[11];
    MI_BOOL abVencUnlock[11];
    HAL_SCL_COMMON_SetSizeConfig_t astHalSizeCfg[11];
    HAL_SCL_COMMON_LineOffsetConfig_t astLineOffset[11];
    MI_BOOL bExec;
    MI_BOOL abChange[11];
} HAL_SCL_CTX_Config_t;

HAL_SCL_CTX_Config_t *HAL_SCL_CTX_Allocate(void);

MI_BOOL HAL_SCL_CTX_Free(HAL_SCL_CTX_Config_t *pstCtx);

HAL_SCL_CTX_LastType_e HAL_SCL_CTX_IsLastInst(HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CTX_Clear(HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CTX_SetLockSemaphore(MI_BOOL bLock);

void HAL_SCL_CTX_Init(void);

void HAL_SCL_CTX_Deinit(void);

#endif
