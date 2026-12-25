#ifndef _INTERFACE_INCLUDE_DEBUG_MI_SCL_DEBUG_H_
#define _INTERFACE_INCLUDE_DEBUG_MI_SCL_DEBUG_H_

#include "../../../linux/init/scl/scl_init.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "../../../impl/scl/mi_scl_impl_datatype.h"

struct HAL_SCL_DEBUG_StringCfg_s
{
    MI_U32 argc;
    MI_U8 **argv;
};

typedef struct HAL_SCL_DEBUG_StringCfg_s HAL_SCL_DEBUG_StringCfg_t;

void MI_SCL_DEBUG_ReleaseFilterTbl(MI_U16 u16Port, MI_BOOL bH);

MI_S32 MI_SCL_DEBUG_LoadHvspFilterTbl(MI_U16 u16Port, MI_BOOL bUp, MI_U32 u32TblSize, MI_U8 *pu8FilterTblH, MI_U8 *pu8FilterTblV);

MI_S32 MI_SCL_DEBUG_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt);

MI_S32 MI_SCL_DEBUG_GetIrqStat(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_SCL_IMPL_IrqStat_t **ppstIrqStat);

MI_S32 MI_SCL_DEBUG_SetFuncVal(MI_SCL_IMPL_FuncType_e eFuncType, MI_U8 u8FuncVal);

MI_S32 MI_SCL_DEBUG_GetFuncVal(MI_SCL_IMPL_FuncType_e eFuncType, MI_U8 *pu8FuncVal);

MI_S32 MI_SCL_DEBUG_SetDbgMsgLv(MI_U32 u32DbgMsgLv);

MI_S32 MI_SCL_DEBUG_GetDbgMsgLv(MI_U32 *pu32DbgMsgLv);

MI_S32 MI_SCL_DEBUG_SetLimitRange(MI_BOOL bLimitRangeEn);

MI_S32 MI_SCL_DEBUG_GetLimitRange(MI_BOOL *pbLimitRangeEn);

MI_S32 MI_SCL_DEBUG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg);

MI_S32 MI_SCL_DEBUG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstSclClkDescript);

MI_S32 MI_SCL_DEBUG_SetDbgReg(MI_U8 u8Dev, MI_BOOL bClear, MI_U16 u16bank, MI_U16 u16offset, MI_U16 u16Data, MI_U16 u16Mask);

MI_S32 MI_SCL_DEBUG_SetDoubleVsyncDrop(MI_SCL_DEV devId, MI_BOOL bDrop);

MI_S32 MI_SCL_DEBUG_GetDoubleVsyncDrop(MI_SCL_DEV devId, MI_BOOL *pbDrop);

#endif
