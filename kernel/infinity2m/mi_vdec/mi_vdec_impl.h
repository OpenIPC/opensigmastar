#ifndef _MI_VDEC_IMPL_H_
#define _MI_VDEC_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_vdec_datatype.h"

void MI_VDEC_IMPL_Insmod(void);

MI_BOOL MI_VDEC_IMPL_IsInited(void);
MI_S32 MI_VDEC_IMPL_Init(void);

MI_S32 MI_VDEC_IMPL_DeInit(void);

MI_S32 MI_VDEC_IMPL_InitDev(MI_VDEC_InitParam_t *pstInitParam);

MI_S32 MI_VDEC_IMPL_DeInitDev(void);

MI_S32 MI_VDEC_IMPL_CreateChn(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr, MI_VDEC_ErrHandlePolicy_t *pstErrHandlePolicy);

MI_S32 MI_VDEC_IMPL_DestroyChn(MI_U32 VdecChn);

MI_S32 MI_VDEC_IMPL_GetChnAttr(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr, MI_VDEC_ErrHandlePolicy_t *pstErrHandlePolicy);

MI_S32 MI_VDEC_IMPL_StartChn(MI_U32 VdecChn);

MI_S32 MI_VDEC_IMPL_StopChn(MI_U32 VdecChn);

MI_S32 MI_VDEC_IMPL_GetChnStat(MI_U32 VdecChn, MI_VDEC_ChnStat_t *pstChnStat);

MI_S32 MI_VDEC_IMPL_FlushChn(MI_U32 VdecChn);

MI_S32 MI_VDEC_IMPL_ResetChn(MI_U32 VdecChn);

MI_S32 MI_VDEC_IMPL_SetChnParam(MI_U32 VdecChn, MI_VDEC_ChnParam_t *pstChnParam);

MI_S32 MI_VDEC_IMPL_GetChnParam(MI_U32 VdecChn, MI_VDEC_ChnParam_t *pstChnParam);

MI_S32 MI_VDEC_IMPL_GetUserData(MI_U32 VdecChn, MI_VDEC_UserData_t *pstUserData, MI_S32 s32MilliSec);

MI_S32 MI_VDEC_IMPL_SetDisplayMode(MI_U32 VdecChn, MI_VDEC_DisplayMode_e eDisplayMode);

MI_S32 MI_VDEC_IMPL_GetDisplayMode(MI_U32 VdecChn, MI_VDEC_DisplayMode_e *peDisplayMode);

MI_S32 MI_VDEC_IMPL_SetOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDEC_IMPL_GetOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDEC_IMPL_CopyEsbufferFromUser(MI_U32 VdecChn, MI_VDEC_BufConf_t *pstBufConf, MI_VDEC_BufInfo_t *pstBufInfo);

MI_S32 MI_VDEC_IMPL_SetOutputPortLayoutMode(MI_VDEC_OutbufLayoutMode_e eBufTileMode);

MI_S32 MI_VDEC_IMPL_GetOutputPortLayoutMode(MI_VDEC_OutbufLayoutMode_e *peBufTileMode);

#endif
