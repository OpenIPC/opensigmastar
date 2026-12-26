#ifndef _HAL_JPE_OPS_H_
#define _HAL_JPE_OPS_H_

typedef struct HAL_JPE_DEFS_EncParams_s HAL_JPE_DEFS_EncParams_t;
typedef struct HAL_JPE_DEFS_EncTask_s HAL_JPE_DEFS_EncTask_t;
typedef struct HAL_JPE_DEFS_RegParams_s HAL_JPE_DEFS_RegParams_t;
typedef struct HAL_JPE_OPS_DumpRegister_s HAL_JPE_OPS_DumpRegister_t;

#include "cam_os_wrapper.h"

struct HAL_JPE_OPS_DumpRegister_s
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
};

typedef struct HAL_JPE_OPS_DumpRegister_s HAL_JPE_OPS_DumpRegister_t;

typedef enum
{
    E_DUMP_REG_COMMAND_IRQ_TYPE = 1,
    E_DUMP_REG_COMMAND_TOTALSIZE = 2,
    E_DUMP_REG_COMMAND_OUTPUT_START_ADDR = 3,
    E_DUMP_REG_COMMAND_OUTPUT_END_ADDR = 4,
} E_DUMP_REG_COMMAND;

s32 HAL_JPE_OPS_ParseToRegTable(HAL_JPE_DEFS_EncTask_t *pstEncTask, HAL_JPE_DEFS_EncParams_t *pstParams, HAL_JPE_DEFS_RegParams_t *pstJpeRegParams);

u64 HAL_JPE_OPS_GetDumpRegValue(HAL_JPE_OPS_DumpRegister_t *pstDumpReg, E_DUMP_REG_COMMAND cmd);

#endif
