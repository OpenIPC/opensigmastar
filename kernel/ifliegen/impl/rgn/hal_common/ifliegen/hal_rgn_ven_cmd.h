#ifndef _HAL_RGN_VEN_CMD_H_
#define _HAL_RGN_VEN_CMD_H_

typedef struct HAL_RGN_VEN_CmdMiu_s HAL_RGN_VEN_CmdMiu_t;
typedef struct MHAL_RGN_CmdBuf_s MHAL_RGN_CmdBuf_t;
typedef struct _reg_reg_ge_ reg_reg_ge;

#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "reg_ge.h"

struct HAL_RGN_VEN_CmdMiu_s
{
    reg_reg_ge stRegGe;
    MHAL_RGN_CmdBuf_t *pstCmdBuf;
};

typedef struct HAL_RGN_VEN_CmdMiu_s HAL_RGN_VEN_CmdMiu_t;

void HAL_RGN_VEN_CmdMiuW4BMSK(MS_U32 u32Reg, MI_U16 u16Offset, MS_U32 u32Val, MS_U32 u32Mask, void *pCmd);

void HAL_RGN_VEN_CmdCmdqW4BMSK(MS_U32 u32Reg, MI_U16 u16Offset, MS_U32 u32Val, MS_U32 u32Mask, void *pCmd);

#endif
