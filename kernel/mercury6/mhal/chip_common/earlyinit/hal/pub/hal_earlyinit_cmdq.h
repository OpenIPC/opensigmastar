#ifndef _CHIP_COMMON_EARLYINIT_HAL_PUB_HAL_EARLYINIT_CMDQ_H_
#define _CHIP_COMMON_EARLYINIT_HAL_PUB_HAL_EARLYINIT_CMDQ_H_


typedef struct
{
    short unsigned int mask : 16;
    short unsigned int data : 16;
    long unsigned int addr : 24;
    long unsigned int dbg : 4;
    long unsigned int cmd : 4;
} CmdQTable_t;

#endif
