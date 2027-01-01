#ifndef _MI_SYS_FRC_IMPL_H_
#define _MI_SYS_FRC_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_InputPort_s;
struct MI_SYS_OutputPort_s;

/* the value of u32BufRcParamAlloc when the clock decides instead of the ratio of two rates */
#define MI_SYS_FRC_BY_CLOCK ((MI_U32)-1)

typedef struct MI_FrameRateClac_s
{
    mi_sys_FrameRate_t stFR; /* pictures * 1000 / ms, renewed once a second */
    MI_U32 u32CurFrmCnt;
    MI_U32 u32LastJiffies;
    MI_U64 u64TimeStamp;
} MI_FrameRateClac_t;

typedef enum
{
    E_MI_SYS_FRC_APPLY = 0,  /* asked for, or offered to the port */
    E_MI_SYS_FRC_OBTAIN = 1, /* got */
    E_MI_SYS_FRC_MAX = 2,
} E_MI_SYS_FRC_TYPE_e;

void MI_SYS_IMPL_ResetInputPortFRC(struct MI_SYS_InputPort_s *pstInputPort);
void MI_SYS_IMPL_ResetOutputPortFRC(struct MI_SYS_OutputPort_s *pstOutputPort);
void MI_SYS_IMPL_SetFrameRate(struct MI_SYS_InputPort_s *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);
MI_BOOL MI_SYS_IMPL_RcAcceptBufDispatch(struct MI_SYS_InputPort_s *pstInputPort);
void MI_SYS_IMPL_StepRcBufDispatch(struct MI_SYS_InputPort_s *pstInputPort);
MI_BOOL MI_SYS_IMPL_RcAcceptBufAlloc(struct MI_SYS_InputPort_s *pstInputPort, MI_BOOL bForce);
void MI_SYS_IMPL_StepRcBufAlloc(struct MI_SYS_InputPort_s *pstInputPort);
void MI_SYS_IMPL_CalcInputPortFrameRate(struct MI_SYS_InputPort_s *pstInputPort, E_MI_SYS_FRC_TYPE_e eType);
void MI_SYS_IMPL_CalcOutputPortFrameRate(struct MI_SYS_OutputPort_s *pstOutputPort, E_MI_SYS_FRC_TYPE_e eType);
MI_S32 MI_SYS_IMPL_FrameRate_EnableDebugFRC(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_SYS_IMPL_DebugOutputPortFull(struct MI_SYS_OutputPort_s *pstOutputPort);
MI_S32 MI_SYS_IMPL_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData);
MI_S32 MI_SYS_IMPL_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData);

#endif
