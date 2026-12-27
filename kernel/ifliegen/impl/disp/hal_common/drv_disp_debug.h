#ifndef _DRV_DISP_DEBUG_H_
#define _DRV_DISP_DEBUG_H_


#include "disp_debug.h"
#include "mi_common_datatype.h"

void DRV_DISP_DEBUG_Str(void *pstDispCtx, MI_U8 bResume);

MI_BOOL DRV_DISP_DEBUG_GetHalProcfsOps(DRV_DISP_DEBUG_ProcfsOps_t **ppProcfsOps);

MI_U32 DRV_DISP_DEBUG_GetCrc16(MI_U32 u32DmaId, MI_U64 *p64Crc16);

MI_U32 DRV_DISP_DEBUG_GetAffCnt(MI_U32 u32Dev, MI_U32 u32Vid, MI_U32 *p32Cnt);

MI_U8 DRV_DISP_DEBUG_SetClk(MI_U8 *p8ClkName, MI_U32 u32Enable, MI_U32 u32ClkRate, MI_U32 *pu32ClkRate);

MI_U8 DRV_DISP_DEBUG_GetClk(MI_U8 *pbClkEn, MI_U32 *pu32ClkRate);

MI_U8 DRV_DISP_DEBUG_SetDbgmgFlag(MI_U32 u32Level);

MI_U8 DRV_DISP_DEBUG_GetDbgmgFlag(void *m);

MI_U8 DRV_DISP_DEBUG_SetFunc(MI_U8 *p8FuncType, MI_U32 u32val, MI_U32 u32DevId);

MI_U8 DRV_DISP_DEBUG_GetFunc(MI_U8 u8DevIdx, void *pstDevCfg);

MI_U8 DRV_DISP_DEBUG_SetTurnDrv(MI_U32 u32Argc, MI_U8 *p8TrimName, MI_U16 *pu16Trim);

MI_U8 DRV_DISP_DEBUG_GetTurnDrv(void);

MI_U8 DRV_DISP_DEBUG_GetIrqHist(void *pstDispIrqHist);

MI_U8 DRV_DISP_DEBUG_GetDeviceInstance(MI_U32 u32DeviceId, void **ppstDevCtx);

#endif
