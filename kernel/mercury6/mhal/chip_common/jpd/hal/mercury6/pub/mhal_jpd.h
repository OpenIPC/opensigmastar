#ifndef _CHIP_COMMON_JPD_HAL_MERCURY6_PUB_MHAL_JPD_H_
#define _CHIP_COMMON_JPD_HAL_MERCURY6_PUB_MHAL_JPD_H_

#include "../../common/inc/MsCommon.h"
#include "../../common/inc/njpeg_def.h"

typedef enum
{
    E_NJPD_OUTPUT_ORIGINAL = 0,
    E_NJPD_OUTPUT_YC_SWAP = 1,
    E_NJPD_OUTPUT_UV_SWAP = 2,
    E_NJPD_OUTPUT_UV_7BIT = 3,
    E_NJPD_OUTPUT_UV_MSB = 4,
} NJPD_OutputFormat;

typedef struct
{
    MS_U8 *pu8HalVer;
    MS_U8 *pu8FwVer;
} NJPD_HAL_Version;

void HAL_NJPD_SetMIU(MS_U8 eNJPDNum, MS_U8 u8Idx);

void HAL_NJPD_Set_GlobalSetting00(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_Get_GlobalSetting00(MS_U8 eNJPDNum);

void HAL_NJPD_Set_GlobalSetting01(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_Get_GlobalSetting01(MS_U8 eNJPDNum);

void HAL_NJPD_Set_GlobalSetting02(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_Get_GlobalSetting02(MS_U8 eNJPDNum);

void HAL_NJPD_SetMRCBuf0_StartLow(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf0_StartHigh(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf0_EndLow(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf0_EndHigh(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf1_StartLow(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf1_StartHigh(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf1_EndLow(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCBuf1_EndHigh(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCStart_Low(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMRCStart_High(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_GetMWCBuf_StartLow(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_GetMWCBuf_StartHigh(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_GetMWCBuf_WritePtrLow(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_GetMWCBuf_WritePtrHigh(MS_U8 eNJPDNum);

void HAL_NJPD_SetMWCBuf_StartLow(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetMWCBuf_StartHigh(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetPic_H(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetPic_V(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_ClearEventFlag(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_GetEventFlag(MS_U8 eNJPDNum);

void HAL_NJPD_SetROI_H(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetROI_V(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetROIWidth(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetROIHeight(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetClockGate(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_PowerOff(void);

void HAL_NJPD_InitRegBase(int u32DevId, MS_U64 JPD_Base);

void HAL_NJPD_SetRSTIntv(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetDbgLevel(MS_U8 u8DbgLevel);

void HAL_NJPD_GetLibVer(NJPD_HAL_Version *pHalVer);

void HAL_NJPD_Rst(MS_U8 eNJPDNum);

MS_U32 HAL_NJPD_GetCurMRCAddr(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_GetCurRow(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_GetCurCol(MS_U8 eNJPDNum);

void HAL_NJPD_SetAutoProtect(MS_U8 eNJPDNum, MS_BOOL enable);

void HAL_NJPD_SetWPENUBound_0_L(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetWPENUBound_0_H(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetWPENLBound_0_L(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetWPENLBound_0_H(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetSpare00(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_GetSpare00(MS_U8 eNJPDNum);

void HAL_NJPD_SetSpare02(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_GetSpare02(MS_U8 eNJPDNum);

void HAL_NJPD_SetWriteOneClearReg(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetWriteOneClearReg_2(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetHTableStart_Low(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetHTableStart_High(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetQTableStart_Low(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetQTableStart_High(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetGTableStart_Low(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetGTableStart_High(MS_U8 eNJPDNum, MS_U16 u16Value);

void HAL_NJPD_SetHTableSize(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_GetHTableSize(MS_U8 eNJPDNum);

void HAL_NJPD_SetRIUInterface(MS_U8 eNJPDNum, MS_U16 u16Value);

MS_U16 HAL_NJPD_GetRIUInterface(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_TBCReadData_L(MS_U8 eNJPDNum);

MS_U16 HAL_NJPD_TBCReadData_H(MS_U8 eNJPDNum);

void HAL_NJPD_Debug(MS_U8 eNJPDNum);

MS_BOOL HAL_NJPD_IsNeedToPatch(NJPD_PATCH_INDEX eIndex);

MS_U8 HAL_NJPD_JPDCount(void);

void HAL_NJPD_PZ1SetFlag(MS_U16 u16Value);

#endif
