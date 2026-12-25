#ifndef _IMPL_SYS_HAL_COMMON_HAL_CMDQ_REG_H_
#define _IMPL_SYS_HAL_COMMON_HAL_CMDQ_REG_H_

#include "ms_platform.h"

struct Reg32_s
{
    volatile u16 L;
    volatile u16 empty_L;
    volatile u16 H;
    volatile u16 empty_H;
};

typedef struct Reg32_s Reg32_t;

struct RegCmdqCtrl_s
{
    Reg32_t cmdqEnable;
    Reg32_t cmdqTrigMode;
    Reg32_t cmdqCmdStPtr;
    Reg32_t cmdqCmdEndPtr;
    Reg32_t cmdqSwWrMiWadr;
    Reg32_t cmdqRdMiRadr;
    Reg32_t cmdqBufRadrWadr;
    Reg32_t cmdqFrom0x0fTo0x0e;
    Reg32_t cmdqLengthReadMode;
    Reg32_t cmdqFrom0x13To0x12;
    Reg32_t cmdqFrom0x15To0x14;
    Reg32_t cmdqFrom0x1fTo0x12[5];
    Reg32_t cmdqMaskSetting;
    Reg32_t cmdqWaitTrig;
    Reg32_t cmdqForceSkip;
    Reg32_t cmdqFrom0x27To0x26;
    Reg32_t cmdqToutBaseAmount;
    Reg32_t cmdqCmdModeEnable;
    Reg32_t cmdqOneStepTrig;
    Reg32_t cmdqCmdReplaceDat2and3;
    Reg32_t cmdqEnClkMiu;
    Reg32_t cmdqDebugSel;
    Reg32_t cmdqFrom0x3bTo0x34[4];
    Reg32_t cmdqToutIrqCmd;
    Reg32_t cmdqFrom0x3fTo0x3e;
    Reg32_t cmdqDmaStateRbCmd;
    Reg32_t cmdqCmdSelDecodeState;
    Reg32_t cmdqRawIrqFinalIrq;
    Reg32_t cmdqIrqMaskIrqForce;
    Reg32_t cmdqSwTrigCapSelIrqClr;
    Reg32_t cmdqPollRatioWaitTime;
    Reg32_t cmdqCmdPtrVld;
    Reg32_t cmdqFrom0x4fTo0x4e;
    Reg32_t cmdqRoundRobinWeight01;
    Reg32_t cmdqRoundRobinWeight23;
    Reg32_t cmdqPtsCounter;
    Reg32_t cmdqPtsFifoCtrl;
    Reg32_t cmdqPtsFifoValue;
    Reg32_t cmdqFrom0x5fTo0x5a[3];
    Reg32_t cmdqTrigBusSel[4];
    Reg32_t cmdqFrom0x6fTo0x68[4];
    Reg32_t cmdqRawIrqFinalIrq2;
    Reg32_t cmdqIrqMaskIrqForce2;
    Reg32_t cmdqSwTrigCapSelIrqClr2;
    Reg32_t cmdqHwDummy;
    Reg32_t cmdqDummy;
};

typedef struct RegCmdqCtrl_s RegCmdqCtrl_t;

#endif
