#ifndef _MI_VENC_RGN_H_
#define _MI_VENC_RGN_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_VENC_CORE_ChnRes_s MI_VENC_CORE_ChnRes_t;
typedef struct MI_VENC_CORE_DevRes_s MI_VENC_CORE_DevRes_t;
typedef struct MI_VENC_IMPL_Buffer_s MI_VENC_IMPL_Buffer_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;

#include "mhal_common.h"
#include "mi_common_datatype.h"

MI_S32 MI_VENC_RGN_NotifyFrameDone(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_BOOL bReset, mi_sys_ChnInputTaskInfo_t *pstInputTask);

MI_S32 MI_VENC_RGN_CloseGwin(MI_VENC_CORE_DevRes_t *pstDevRes);

MI_S32 MI_VENC_RGN_Process(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_BOOL bOutputEs, MI_VENC_IMPL_Buffer_t *pstRgnRegInitBuf);

MS_S32 MI_VENC_RGN_GetCmdSize(void);

MS_S32 MI_VENC_RGN_OnSuspend(MI_VENC_CORE_DevRes_t *pstDevRes);

MS_S32 MI_VENC_RGN_OnResume(MI_VENC_CORE_DevRes_t *pstDevRes);

#endif
