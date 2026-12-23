#ifndef _MHAL_CHIP_COMMON_LDC_HAL_INFINITY6C_PUB_HAL_LDC_H_
#define _MHAL_CHIP_COMMON_LDC_HAL_INFINITY6C_PUB_HAL_LDC_H_

#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../common/pub/hal_ldc_def_all.h"

typedef struct
{
    MS_U8 u8Force;
    MS_U8 u8En;
    MS_U8 u8Y0;
    MS_U8 u8U0;
    MS_U8 u8V0;
    MS_U8 u8Y1;
    MS_U8 u8U1;
    MS_U8 u8V1;
    MS_U8 U8ColorBarWidth;
} HAL_LDC_PATTERN_GEN_T;

UINT32 HalLdcInitModule(UINT32 u32DevId, UINT32 u32WorkMode);

UINT32 HalLdcUnInitModule(UINT32 u32DevId);

UINT32 HalLdcSetFrameAttr(UINT32 u32DevId, UINT32 u32WorkMode, void *pAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen);

UINT32 HalLdcSetBlockAttrEx(UINT32 u32DevId, UINT32 u32WorkMode, void *pAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen);

UINT32 HalLdcTrigDeWrap(UINT32 u32DevId, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen);

UINT32 HalLdcGetCurExecInstId(UINT32 u32DevId);

UINT32 HalLdcIsr(UINT32 u32DevId, UINT32 u32WorkMode);

UINT32 HalLdcResetModule(UINT32 u32DevId);

UINT32 HalLdcDisable(UINT32 u32DevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

UINT32 HalLdcClrIrq(UINT32 u32DevId, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

#endif
