#ifndef _HAL_JPE_IOS_H_
#define _HAL_JPE_IOS_H_

typedef struct HAL_JPE_DEFS_RegParams_s HAL_JPE_DEFS_RegParams_t;
typedef struct HAL_JPE_REG_RegTable_s HAL_JPE_REG_RegTable_t;

#include "cam_os_wrapper.h"
#include "drv_types.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_reg.h"
#include "mhve_def.h"
#include "venc_macros.h"

typedef struct
{
    HAL_JPE_REG_RegTable_t stJpeTable;
    u64 u64BaseAddr;
} JpeIos_t;

JpeIos_t *HAL_JPE_IOS_Acquire(void);

void HAL_JPE_IOS_Release(void *pstJpeIos);

s32 HAL_JPE_IOS_EncFire(JpeIos_t *pstJpeIos, HAL_JPE_DEFS_RegParams_t *pstJpeRegParams, u64 *pCmdqBuf, u32 *pu32Cnt);

void HAL_JPE_IOS_AddOutBuf(JpeIos_t *pstJpeIos, u64 u64PhyAddr, u32 u32PhyBuffSize);

void HAL_JPE_IOS_AddBufTriggerHw(JpeIos_t *pstJpeIos);

s32 HAL_JPE_IOS_Isr(JpeIos_t *pstJpeIos, u32 *pu32CtxId, codec_status_e *pIsrStatus, u64 *pu64InAddr, u64 *pu64OutputAddr, u32 *pu32EncSize);

s32 HAL_JPE_IOS_ResetHw(JpeIos_t *pstJpeIos);

s32 HAL_JPE_IOS_MaskIrq(JpeIos_t *pstJpeIos);

static inline u32 _HAL_JPE_IOS_GetCurrCtxId(JpeIos_t *pstJpeIos)
{
    return JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x48) & 0xff;
}

static inline u32 _HAL_JPE_IOS_GetCurrFrmReg(JpeIos_t *pstJpeIos)
{
    return JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x4a) & 0xff;
}

static inline u64 _HAL_JPE_IOS_GetOutbufEndAddr(JpeIos_t *pstJpeIos)
{
    return (u64)(JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x65) | ((u32)JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x66) << 16)) << 4;
}

static inline u32 _HAL_JPE_IOS_GetHwFrameCycle(JpeIos_t *pstJpeIos)
{
    return JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x46) | ((u32)JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x47) << 16);
}

void HAL_JPE_IOS_ClearIrq(JpeIos_t *pstJpeIos, E_JPE_HAL_IRQ eMask);

void HAL_JPE_IOS_ForceCmdqIrq(JpeIos_t *pstJpeIos, u32 u32IrqType);

void HAL_JPE_IOS_ResetFrameIdx(JpeIos_t *pstJpeIos);

void HAL_JPE_IOS_DebugDump(u64 u64BaseAddr);

#endif
