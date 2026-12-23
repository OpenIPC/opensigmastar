#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_JPE_INC_HAL_JPE_OPS_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_JPE_INC_HAL_JPE_OPS_H_

#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"

typedef struct
{
    union
    {
        struct
        {
            u32 u32JpeRegIrqType : 5;
            u32 u32Dummy0 : 11;
            u32 u32FrameIdx : 4;
            u32 u32Dummy1 : 4;
            u32 u32LastBytesIndex : 4;
            u32 u32Dummy2 : 4;
            u32 u32OutBufStartAddr : 32;
            u32 u32OutBufEndAddr : 32;
            u32 u32OutBufSize : 32;
        } stReg;
        u32 u32Reg;
    } u32DumpReg1;
    union
    {
        struct
        {
            u32 u32FrameTotalSize : 32;
            u32 u32FrameCycle : 32;
            u32 u32InputYAddr : 32;
            u32 u32FrameNum : 16;
            u32 u32Dummy0 : 16;
        } stReg;
        u32 u32Reg;
    } u32DumpReg2;
    union
    {
        struct
        {
        } stReg;
        u32 u32Reg;
    } u32DumpReg3;
} ST_JpeDumpRegister;

typedef enum
{
    E_DUMP_REG_COMMAND_IRQ_TYPE = 1,
    E_DUMP_REG_COMMAND_TOTALSIZE = 2,
    E_DUMP_REG_COMMAND_OUTPUT_START_ADDR = 3,
    E_DUMP_REG_COMMAND_OUTPUT_END_ADDR = 4,
} E_DUMP_REG_COMMAND;

s32 HalJpeOpsParseToRegTable(ST_JpeEncTask *pstEncTask, ST_JpeEncParams *pstParams, ST_JpeRegParams *pstJpeRegParams);

u64 HalJpeOpsGetDumpRegValue(ST_JpeDumpRegister *pstDumpReg, E_DUMP_REG_COMMAND cmd);

#endif
