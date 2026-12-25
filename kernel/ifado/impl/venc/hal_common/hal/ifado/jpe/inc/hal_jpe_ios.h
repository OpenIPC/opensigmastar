#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_JPE_INC_HAL_JPE_IOS_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_JPE_INC_HAL_JPE_IOS_H_

#include "../../../common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_reg.h"

typedef struct
{
    ST_JpeRegTable stJpeTable;
    u64 u64BaseAddr;
} JpeIos_t;

JpeIos_t *HalJpeIosAcquire(void);

void HalJpeIosRelease(void *pstJpeIos);

s32 HalJpeIosEncFire(JpeIos_t *pstJpeIos, ST_JpeRegParams *pstJpeRegParams, u64 *pCmdqBuf, u32 *pu32Cnt);

void HalJpeIosAddOutBuf(JpeIos_t *pstJpeIos, u64 u64PhyAddr, u32 u32PhyBuffSize);

void HalJpeIosAddBufTriggerHw(JpeIos_t *pstJpeIos);

s32 HalJpeIosIsr(JpeIos_t *pstJpeIos, u32 *pu32CtxId, codec_status_e *pIsrStatus, u64 *pu64InAddr, u64 *pu64OutputAddr, u32 *pu32EncSize);

s32 HalJpeIosResetHw(JpeIos_t *pstJpeIos);

s32 HalJpeIosMaskIrq(JpeIos_t *pstJpeIos);

void _HalJpeIosClearIrq(JpeIos_t *pstJpeIos, E_JPE_HAL_IRQ eMask);

void HalJpeIosForceCmdqIrq(JpeIos_t *pstJpeIos, u32 u32IrqType);

void HalJpeIosResetFrameIdx(JpeIos_t *pstJpeIos);

void HalJpeIosDebugDump(u64 u64BaseAddr);

#endif
