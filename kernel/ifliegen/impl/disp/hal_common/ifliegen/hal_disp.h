#ifndef _HAL_DISP_H_
#define _HAL_DISP_H_


#include "hal_disp_st.h"
#include "mi_common_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_sys_datatype.h"

typedef struct
{
    HAL_DISP_ST_QueryRet_e (*pGetInfoFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    MI_U16 u16CfgSize;
} HAL_DISP_QueryCallBackFunc_t;

typedef struct
{
    MI_U8 bClkGpCtrl[1];
    void *pvCmdqCtx[1];
    void *pvClkGpCtrl[1];
} HAL_DISP_HwContain_t;

MI_U8 HAL_DISP_GetCmdqByCtx(void *pCtx, void **pCmdqCtx);

MI_U8 HAL_DISP_GetUtilityIdByDevId(MI_U32 u32DevId, MI_U32 *pu32UtilityId);

MI_U32 HAL_DISP_GetDeviceId(void *pstCtx, MI_U8 u8bDevContain);

MI_U16 HAL_DISP_GetDeviceTimeGenStart(void *pstCtx, MI_U32 u32DevId);

void HAL_DISP_SetSwReset(MI_U8 u8Val, void *pCtx, MI_U32 u32DevId);

void HAL_DISP_SetInterCfgDispTestCb(MI_U8 u8DispTestCb, MI_U8 u8DispGray, void *pCtx);

void HAL_DISP_SetTgenHtt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenFwVtt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVtt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenHsyncSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenHsyncEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVsyncSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVsyncEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenHfdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenHfdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVfdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVfdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenHdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenHdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTgenVdeEnd(MI_U16 u16Val, void *pCtx);

MI_U16 HAL_DISP_GetTgenHtt(void *pCtx);

MI_U16 HAL_DISP_GetTgenVtt(void *pCtx);

void HAL_DISP_SetFrameColor(MI_U8 u8R, MI_U8 u8G, MI_U8 u8B, void *pCtx);

void HAL_DISP_SetFrameColorForce(MI_U8 u8Val, void *pCtx);

void HAL_DISP_SetInputPortCrop(void *pCtx);

void HAL_DISP_SetDispMux(void *pCtx);

void HAL_DISP_SetRdmaPatTgHtt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVtt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgHsyncSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgHsyncEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVsyncSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVsyncEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgHfdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgHfdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVfdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVfdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgHdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgHdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVdeSt(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetRdmaPatTgVdeEnd(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetSgRdmaCfg(MI_SYS_PixelFormat_e ePixelFormat, void *pCtx);

void HAL_DISP_SetSgRdmaSize(MI_SYS_PixelFormat_e ePixelFormat, void *pCtx);

void HAL_DISP_SetSgRdmaBufConfig(void *pCtx);

void HAL_DISP_SetSgRdmaEn(void *pCtx, void *pCfg);

void HAL_DISP_SetSgRdmaFifoPush(void *pCtx);

void HAL_DISP_SetCmdqIntMask(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetCmdqIntClear(MI_U16 u16Val, void *pCtx);

void HAL_DISP_SetTimeGenStartFlag(MI_U16 u16Val, void *pCtx, MI_U32 u32DevId);

void HAL_DISP_SetInterCfgRstLcd(MI_U16 u16Val);

MI_U32 HAL_DISP_WaitDeviceVdeStm(void *pstCtx, MI_U32 u32DevId, MI_U8 u8bDone);

void HAL_DISP_ClearCmdq(void *pCtx, MI_DISP_IMPL_MhalRegAccessType_e enRegType);

MI_U32 HAL_DISP_GetInterface(void *pstCtx, MI_U8 u8bDevContain);

MI_U32 HAL_DISP_WaitDeviceVdeDone(void *pstCtx, MI_U32 u32DevId);

MI_U16 HAL_DISP_GetTgenHsyncSt(void *pCtx);

MI_U16 HAL_DISP_GetTgenHsyncEnd(void *pCtx);

MI_U16 HAL_DISP_GetTgenHfdeSt(void *pCtx);

MI_U16 HAL_DISP_GetTgenHfdeEnd(void *pCtx);

MI_U16 HAL_DISP_GetTgenHdeSt(void *pCtx);

MI_U16 HAL_DISP_GetTgenHdeEnd(void *pCtx);

void HAL_DISP_SetDispWinColor(MI_U8 u8R, MI_U8 u8G, MI_U8 u8B, void *pCtx);
void HAL_DISP_SetDispWinColorForce(MI_U8 u8Val, void *pCtx);

void HAL_DISP_SetSgRdmaReset(void *pCmdqCtx);

void HAL_DISP_SetLcdAffReset(MI_U8 u8Val, void *pCtx);

void HAL_DISP_DumpRegTab(void *pCtx, MI_U16 *pData, MI_U16 u16RegNum, MI_U16 u16DataSize, MI_U8 u8DataOffset);

void HAL_DISP_SetRealtime(void *pCtx);

#endif
