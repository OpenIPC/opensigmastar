#ifndef _IMPL_VENC_MI_VENC_RGN_H_
#define _IMPL_VENC_MI_VENC_RGN_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "mi_common_datatype.h"

MI_S32 MI_VENC_RGN_NotifyFrameDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bReset, mi_sys_ChnInputTaskInfo_t *pstInputTask);

MI_S32 MI_VENC_RGN_CloseGwin(MI_VENC_DEV VeDev);

MI_S32 MI_VENC_RGN_Process(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_BOOL bOutputEs);

MI_S32 MI_VENC_RGN_DestroyMemCmdq(MI_VENC_DEV VeDev);

void MI_VENC_RGN_AllocMemCmdq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

void MI_VENC_RGN_FreeMemCmdq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MS_S32 MI_VENC_RGN_OnSuspend(MI_VENC_DEV VeDev);

MS_S32 MI_VENC_RGN_OnResume(MI_VENC_DEV VeDev);

#endif
