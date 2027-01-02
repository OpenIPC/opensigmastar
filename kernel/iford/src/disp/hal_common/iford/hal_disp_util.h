#ifndef _IMPL_DISP_HAL_COMMON_IFORD_HAL_DISP_UTIL_H_
#define _IMPL_DISP_HAL_COMMON_IFORD_HAL_DISP_UTIL_H_

#include "disp/mi_disp_impl_datatype.h"
#include "../../hal_linux/drv_disp_os_header.h"
#include "mi_common_datatype.h"

typedef struct
{
    MI_U32 u32Addr;
    MI_U16 u16Data;
    MI_U16 u16Mask;
} HAL_DISP_UTILITY_CmdReg_t;

typedef struct
{
    MI_U32 u32CmdqBufIdx;
    MI_U32 u32Addr;
    MI_U16 u16Data;
    MI_U16 u16Mask;
    MI_U32 u32Time;
    MI_U8 bPollEq;
} HAL_DISP_UTILITY_CmdqCmd_t;

typedef struct
{
    MI_S32 s32UtilityId;
    void *pvDirectCmdqBuffer;
    MI_U32 u32DirectCmdqCnt;
    void *pvCmdqCmdBuffer;
    MI_U32 u32CmdqCmdCnt;
    void *pvCmdqInf;
    MI_U16 u16RegFlipCnt;
    MI_U16 u16WaitDoneCnt;
    DRV_DISP_OS_MutexConfig_t stMutxCfg;
} HAL_DISP_UTILITY_CmdqContext_t;

MI_U8 HAL_DISP_UTILITY_Init(MI_U32 u32UtilityId);

MI_U8 HAL_DISP_UTILITY_DeInit(MI_U32 u32CtxId);

MI_U8 HAL_DISP_UTILITY_GetCmdqContext(void **pvCtx, MI_U32 u32CtxId);

void HAL_DISP_UTILITY_SetCmdqInf(void *pCmdqInf, MI_U32 u32CtxId);

MI_U16 HAL_DISP_UTILITY_R2BYTEMaskDirect(MI_U32 u32Reg, MI_U16 u16Mask);

void HAL_DISP_UTILITY_W2BYTEMSKDirect(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask);

void HAL_DISP_UTILITY_W2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pCmdqCtx, MI_DISP_IMPL_MhalRegAccessType_e enRegType);

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(void *pvCtxIn);

void HAL_DISP_UTILITY_KickoffCmdq(void *pvCtxIn);

MI_U8 HAL_DISP_UTILITY_AddWaitCmd(void *pvCtxIn);

void HAL_DISP_UTILITY_SetRegAccessMode(MI_U32 u32Id, MI_U32 u32Mode);

MI_U32 HAL_DISP_UTILITY_GetRegAccessMode(MI_U32 u32Id);

MI_U8 HAL_DISP_UTILITY_CheckCmdqIdle(void *pCfg);

#endif
