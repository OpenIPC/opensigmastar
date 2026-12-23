#ifndef _IMPL_SYS_MI_SYS_CMD_H_
#define _IMPL_SYS_MI_SYS_CMD_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"

MI_BOOL MI_SYS_Cmd_NeedFRC(MI_ModuleId_e mod, MI_U32 dev, MI_U32 chn, MI_U32 pass, MI_U32 port, MI_U32 buf_type);

void MI_SYS_Cmd_BufInfo(struct MI_SYS_OutputPort_s *pstOutputPort, struct MI_SYS_InputPort_s *pstInputPort, const MI_U8 *s8Msg);

MI_S32 MI_SYS_Cmd_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData);

MI_S32 MI_SYS_Cmd_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData);

MI_S32 MI_SYS_Cmd_ProcShowThreads(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_S32 MI_SYS_Cmd_CmdqMemDumpInfo(MI_SYS_DEBUG_HANDLE_t handle);

#endif
