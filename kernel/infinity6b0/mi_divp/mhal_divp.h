#ifndef _MHAL_INCLUDE_DIVP_MHAL_DIVP_H_
#define _MHAL_INCLUDE_DIVP_MHAL_DIVP_H_

#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_divp_datatype.h"

MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e);

MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e);

MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e, MS_U32 *);

MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e, MS_U16, MS_U16, PfnAlloc, PfnFree, MS_U8, void **);

MS_S32 MHAL_DIVP_DestroyInstance(void *);

MS_S32 MHAL_DIVP_ProcessDramData(void *, MHAL_DIVP_InputInfo_t *, MHAL_DIVP_OutPutInfo_t *, MHAL_CMDQ_CmdqInterface_t *);

MS_S32 MHAL_DIVP_SetAttr(void *, MHAL_DIVP_AttrType_e, const void *, MHAL_CMDQ_CmdqInterface_t *);

MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL);

MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void);

MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_EventId_e);

MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *);

#endif
