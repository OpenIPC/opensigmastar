#ifndef _MHAL_DIVP_H_
#define _MHAL_DIVP_H_

#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_divp_datatype.h"

MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId);

MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId);

MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps);

MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx);

MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx);

MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);

MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void);

MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId);

MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum);

#endif
