#ifndef _MI_SYS_FRC_H_
#define _MI_SYS_FRC_H_

typedef struct MI_SYS_ChnPortFrcAttr_s MI_SYS_ChnPortFrcAttr_t;
typedef struct MI_SYS_FRC_RateClac_s MI_SYS_FRC_RateClac_t;
typedef struct MI_SYS_IMPL_InputPort_s MI_SYS_IMPL_InputPort_t;
typedef struct MI_SYS_IMPL_OutputPort_s MI_SYS_IMPL_OutputPort_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_FRC_RateClac_s
{
    mi_sys_FrameRate_t stFR;
    MI_U32 u32CurFrmCnt;
    MI_U64 u64LastJiffies;
    MI_U64 u64TimeStamp;
    MI_U64 u64LastTimeStamp;
    MI_U32 u32SurplusTimeDiffMs;
    MI_U64 u64RefreshJitter;
};

typedef struct MI_SYS_FRC_RateClac_s MI_SYS_FRC_RateClac_t;

typedef enum
{
    E_MI_SYS_FRC_APPLY = 0,
    E_MI_SYS_FRC_OBTAIN = 1,
    E_MI_SYS_FRC_MAX = 2,
} MI_SYS_FRC_Type_e;

MI_S32 MI_SYS_FRC_ResetInputPort(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_S32 MI_SYS_FRC_ResetOutputPort(MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_S32 MI_SYS_FRC_InitInputPort(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_S32 MI_SYS_FRC_InitOutputPort(MI_SYS_IMPL_OutputPort_t *pstOutputPort);

MI_S32 MI_SYS_FRC_StopReceivedFrame(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_S32 MI_SYS_FRC_StartReceivedFrame(MI_SYS_IMPL_InputPort_t *pstInputPort);

MI_S32 MI_SYS_FRC_SetFrcAttr(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_FRC_GetFrcAttr(struct MI_SYS_IMPL_InputPort_s *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_FRC_RcAcceptBufDispatch(struct MI_SYS_IMPL_InputPort_s *pstInputPort);

void MI_SYS_FRC_StepRcBufDispatch(struct MI_SYS_IMPL_InputPort_s *pstInputPort);

MI_BOOL MI_SYS_FRC_RcAcceptBufAlloc(struct MI_SYS_IMPL_InputPort_s *pstInputPort);

void MI_SYS_FRC_StepRcBufAlloc(struct MI_SYS_IMPL_InputPort_s *pstInputPort);

void MI_SYS_FRC_CalcInputPortFrameRate(struct MI_SYS_IMPL_InputPort_s *pstInputPort, MI_SYS_FRC_Type_e index);

void MI_SYS_FRC_CalcOutputPortFrameRate(struct MI_SYS_IMPL_OutputPort_s *pstOutputPort, MI_SYS_FRC_Type_e index);

void MI_SYS_FRC_RevertOutputPortFrameRate(struct MI_SYS_IMPL_OutputPort_s *pstOutputPort, MI_SYS_FRC_Type_e index);

#endif
