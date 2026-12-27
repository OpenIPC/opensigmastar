#ifndef _HAL_DISP_UTILITY_H_
#define _HAL_DISP_UTILITY_H_


#include "drv_disp_os_header.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_DISP_UTILITY_REG_ACCESS_CPU = 0,
    E_DISP_UTILITY_REG_ACCESS_CMDQ = 1,
    E_DISP_UTILITY_REG_ACCESS_CMDQ_DIRECT = 2,
    E_DISP_UTILITY_REG_ACCESS_NUM = 3,
} HAL_DISP_UTILITY_RegAccessMode_e;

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

MI_U16 HAL_DISP_UTILITY_R2BYTEDirect(MI_U32 u32Reg);

MI_U16 HAL_DISP_UTILITY_R2BYTEMaskDirect(MI_U32 u32Reg, MI_U16 u16Mask);

void HAL_DISP_UTILITY_W2BYTE(MI_U32 u32Reg, MI_U16 u16Val, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKDirect(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pCmdqCtx, HAL_DISP_UTILITY_RegAccessMode_e enRiuMode);

void HAL_DISP_UTILITY_W2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(void *pvCtxIn);

void HAL_DISP_UTILITY_KickoffCmdq(void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask);

void HAL_DISP_UTILITY_AddW2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

MI_U8 HAL_DISP_UTILITY_AddWaitCmd(void *pvCtxIn);

void HAL_DISP_UTILITY_SetRegAccessMode(MI_U32 u32Id, MI_U32 u32Mode);

MI_U32 HAL_DISP_UTILITY_GetRegAccessMode(MI_U32 u32Id);

MI_U8 HAL_DISP_UTILITY_PollWait(void *pvCmdqInf, MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq);

MI_U8 HAL_DISP_UTILITY_WritePollCmdByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq, void *pvCtxIn, HAL_DISP_UTILITY_RegAccessMode_e enRiuMode);

MI_U8 HAL_DISP_UTILITY_CheckCmdqIdle(void *pCfg);

MI_U32 HAL_DISP_UTILITY_R4BYTEDirect(MI_U32 u32Reg);

void HAL_DISP_UTILITY_WBYTEMSKDirect(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

void HAL_DISP_UTILITY_WBYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEDirect(MI_U32 u32Reg, MI_U16 u16Val, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKCmdq(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn);

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(void *pvCtxIn, MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask);

void HAL_DISP_UTILITY_WritePollCmd(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq, void *pvCtxIn);

void HAL_DISP_UTILITY_WriteDelayCmd(MI_U32 u32PollingTime, void *pvCtxIn);

void HAL_DISP_UTILITY_WriteWaitDoneCmd(void *pvCtxIn);

MI_U8 HAL_DISP_UTILITY_AddLcdWaitCmd(void *pvCtxIn);

MI_U8 HAL_DISP_UTILITY_AddDelayCmd(void *pvCtxIn, MI_U32 u32PollingTime);

#endif
