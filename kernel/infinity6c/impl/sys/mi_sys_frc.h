#ifndef _IMPL_SYS_MI_SYS_FRC_H_
#define _IMPL_SYS_MI_SYS_FRC_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SYS_InputPort_s;
struct MI_SYS_OutputPort_s;

struct MI_SYS_Frc_RateClac_s
{
    mi_sys_FrameRate_t stFR;
    MI_U32 u32CurFrmCnt;
    MI_VIRT vLastJiffies;
    MI_U64 u64TimeStamp;
    MI_U64 u64LastTimeStamp;
    MI_U32 u32SurplusTimeDiffMs;
    MI_U64 u64RefreshJitter;
};

typedef struct MI_SYS_Frc_RateClac_s MI_SYS_Frc_RateClac_t;

struct MI_SYS_Frc_Debug_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32PassId;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32BufType;
    MI_BOOL bEnableDebugFRC;
};

typedef struct MI_SYS_Frc_Debug_s MI_SYS_Frc_Debug_t;

typedef enum
{
    E_MI_SYS_FRC_APPLY = 0,
    E_MI_SYS_FRC_OBTAIN = 1,
    E_MI_SYS_FRC_MAX = 2,
} MI_SYS_FRC_TYPE_e;

MI_S32 MI_SYS_Frc_ResetInputPort(struct MI_SYS_InputPort_s *pstInputPort);

MI_S32 MI_SYS_Frc_ResetOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort);

MI_S32 MI_SYS_Frc_InitInputPort(struct MI_SYS_InputPort_s *pstInputPort);

MI_S32 MI_SYS_Frc_InitOutputPort(struct MI_SYS_OutputPort_s *pstOutputPort);

MI_S32 MI_SYS_Frc_StopReceivedFrame(struct MI_SYS_InputPort_s *pstInputPort);

MI_S32 MI_SYS_Frc_StartReceivedFrame(struct MI_SYS_InputPort_s *pstInputPort);

MI_S32 MI_SYS_Frc_SetFrcAttr(struct MI_SYS_InputPort_s *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_Frc_GetFrcAttr(struct MI_SYS_InputPort_s *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_BOOL MI_SYS_Frc_RcAcceptBufDispatch(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_Frc_StepRcBufDispatch(struct MI_SYS_InputPort_s *pstInputPort);

MI_BOOL MI_SYS_Frc_RcAcceptBufAlloc(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_Frc_StepRcBufAlloc(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_Frc_CalcInputPortFrameRate(struct MI_SYS_InputPort_s *pstInputPort, MI_SYS_FRC_TYPE_e index);

void MI_SYS_Frc_CalcOutputPortFrameRate(struct MI_SYS_OutputPort_s *pstOutputPort, MI_SYS_FRC_TYPE_e index);

#endif
