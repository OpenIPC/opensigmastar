#ifndef _HAL_CMDQ_REG_H_
#define _HAL_CMDQ_REG_H_



typedef struct
{
    volatile short unsigned int L;
    volatile short unsigned int empty_L;
    volatile short unsigned int H;
    volatile short unsigned int empty_H;
} Reg32_t;

typedef struct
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
    Reg32_t cmdqInvalidCmdIntClr;
    Reg32_t cmdqVldRiuAdr;
    Reg32_t cmdqFrom0x1fTo0x18[4];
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
    Reg32_t cmdqTrigBusIrqClr;
    Reg32_t cmdqPtsFifoConfig;
    Reg32_t cmdqPtsFifoCount;
    Reg32_t cmdqPtsFifoFrameIdx;
    Reg32_t cmdqFrom0x5fTo0x5c[2];
    Reg32_t cmdqTrigBusSel[4];
    Reg32_t cmdqFrom0x6fTo0x68[4];
    Reg32_t cmdqRawIrqFinalIrq2;
    Reg32_t cmdqIrqMaskIrqForce2;
    Reg32_t cmdqSwTrigCapSelIrqClr2;
    Reg32_t cmdqHwDummy;
    Reg32_t cmdqDummy;
} RegCmdqCtrl_t;

#endif
