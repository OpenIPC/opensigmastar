#ifndef _CHIP_COMMON_JPD_HAL_COMMON_INC_APIJPD_H_
#define _CHIP_COMMON_JPD_HAL_COMMON_INC_APIJPD_H_

#include "../../../drv/inc/mdrv_jpd_st.h"
#include "MsCommon.h"
#include <linux/types.h>

typedef enum
{
    E_JPEG_FAILED = 0,
    E_JPEG_OKAY = 1,
    E_JPEG_DONE = 2,
    E_JPEG_RETRY = 3,
} JPEG_Result;

typedef enum
{
    E_JPD_EVENT_NONE = 0,
    E_JPD_EVENT_DONE = 1,
    E_JPD_EVENT_ECS_ERROR = 2,
    E_JPD_EVENT_IS_ERROR = 4,
    E_JPD_EVENT_RST_ERROR = 8,
    E_JPD_EVENT_MRBL_DONE = 16,
    E_JPD_EVENT_MRBH_DONE = 32,
    E_JPD_EVENT_MRB_DONE = 48,
    E_JPD_EVENT_MWB_FULL = 64,
    E_JPD_EVENT_ERROR_MASK = 14,
} JPD_Status_Flag_e;

MS_S32 MApi_JPD_DefaultConfig(JPD_Ctx_t *pCtx);

MS_S32 MApi_JPD_Init(void);

MS_S32 MApi_JPD_DecodeHdr_FirstStage(MS_S32 s32Marker, JPD_Ctx_t *pCtx);

MS_S32 MApi_JPD_DecodeHdr_LastStage(MS_S32 s32Marker, JPD_Ctx_t *pCtx);

MS_S32 MApi_JPD_Rst(JPD_Dev_t *pJpdDev);

MS_S32 MApi_JPD_Exit(JPD_Ctx_t *pCtx);

JPEG_Result MApi_JPD_Start_Decode(JPD_Ctx_t *pCtx);

JPD_Status_e MApi_JPD_GetEventStatus(JPD_Ctx_t *pCtx);

MS_S32 MApi_JPD_RequestIrq(void *phDev);

void MApi_JPD_SetCbFunc(void *pstParam, bool IsEnable, int Devid);

MS_S32 JPEG_Init_ParseAddr(JPD_Ctx_t *pCtx);

MS_BOOL JPEG_locate_sof_marker(JPD_Ctx_t *pCtx);

MS_BOOL JPEG_locate_sos_marker(JPD_Ctx_t *pCtx);

MS_U32 JPEG_GetECS(JPD_Ctx_t *pCtx);

int JPEG_calc_block(JPD_Ctx_t *pCtx);

int JPEG_Get_ScaleInfo(JPD_Ctx_t *pCtx);

MS_S32 JPEG_DealHdrInfo(JPD_Ctx_t *pCtx);

void JPEG_free_all_blocks(JPD_Ctx_t *pCtx);

MS_BOOL JPEG_init_progressive(JPD_Ctx_t *pCtx);

#endif
