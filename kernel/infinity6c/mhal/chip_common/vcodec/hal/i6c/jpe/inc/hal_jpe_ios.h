#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_JPE_INC_HAL_JPE_IOS_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_JPE_INC_HAL_JPE_IOS_H_

#include "../../../common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_reg.h"
#include <linux/types.h>

#define JPE_IOS_READ(base, reg)                                 \
    ({                                                          \
        u16 val = *(volatile u16 *)((u32)(base) + ((reg) << 2)); \
        val;                                                    \
    })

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

void HalJpeIosForceCmdqIrq(JpeIos_t *pstJpeIos, u32 u32IrqType);

void HalJpeIosResetFrameIdx(JpeIos_t *pstJpeIos);

void HalJpeIosDebugDump(u64 u64BaseAddr);

static inline u32 HalJpeIosGetCurrCtxId(JpeIos_t *pstJpeIos)
{
    return JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x48) & 0xFF;
}

static inline u64 HalJpeIosGetOutbufEndAddr(JpeIos_t *pstJpeIos)
{
    return (u64)(((u32)JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x66) << 16) | JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x65)) << 4;
}

static inline u32 HalJpeIosGetHwFrameCycle(JpeIos_t *pstJpeIos)
{
    return ((u32)JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x47) << 16) | JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x46);
}

#endif
