#ifndef _MI_SYS_FRC_IMPL_H_
#define _MI_SYS_FRC_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_InputPort_s;
struct MI_SYS_OutputPort_s;
struct MI_SYS_DevPass_s;

struct MI_FrameRateClac_s
{
    mi_sys_FrameRate_t stFR;
    MI_U32 u32CurFrmCnt;
    MI_U32 u32LastJiffies;
    MI_U64 u64TimeStamp;
    MI_U64 u64LastTimeStamp;
    MI_U32 u32SurplusTimeDiffMs;
};

typedef struct MI_FrameRateClac_s MI_FrameRateClac_t;

struct MI_SYS_DebugFrc_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32PassId;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32BufType;
    MI_BOOL bEnableDebugFRC;
};

typedef struct MI_SYS_DebugFrc_s MI_SYS_DebugFrc_t;

typedef enum
{
    E_MI_SYS_FRC_APPLY = 0,
    E_MI_SYS_FRC_OBTAIN = 1,
    E_MI_SYS_FRC_MAX = 2,
} E_MI_SYS_FRC_TYPE_e;

MI_S32 MI_SYS_IMPL_ResetInputPortFRC(struct MI_SYS_InputPort_s *pstInputPort);

MI_S32 MI_SYS_IMPL_ResetOutputPortFRC(struct MI_SYS_OutputPort_s *pstOutputPort);

MI_S32 MI_SYS_IMPL_InitInputPortFRC(struct MI_SYS_InputPort_s *pstInputPort);

MI_S32 MI_SYS_IMPL_InitOutputPortFRC(struct MI_SYS_OutputPort_s *pstOutputPort);

MI_S32 MI_SYS_IMPL_SetFrameRate(struct MI_SYS_InputPort_s *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);

MI_BOOL MI_SYS_IMPL_RcAcceptBufDispatch(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_IMPL_StepRcBufDispatch(struct MI_SYS_InputPort_s *pstInputPort);

MI_BOOL MI_SYS_IMPL_RcAcceptBufAlloc(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_IMPL_StepRcBufAlloc(struct MI_SYS_InputPort_s *pstInputPort);

void MI_SYS_IMPL_CalcInputPortFrameRate(struct MI_SYS_InputPort_s *pstInputPort, E_MI_SYS_FRC_TYPE_e index);

void MI_SYS_IMPL_CalcOutputPortFrameRate(struct MI_SYS_OutputPort_s *pstOutputPort, E_MI_SYS_FRC_TYPE_e index);

MI_BOOL MI_SYS_IMPL_NeedDebugFRC(MI_ModuleId_e mod, MI_U32 dev, MI_U32 chn, MI_U32 pass, MI_U32 port, MI_U32 buf_type);

void MI_SYS_IMPL_DebugBufInfo(struct MI_SYS_OutputPort_s *pstOutputPort, struct MI_SYS_InputPort_s *pstInputPort, const MI_U8 *s8Msg);

MI_S32 MI_SYS_IMPL_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData);

MI_S32 MI_SYS_IMPL_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData);

#endif
