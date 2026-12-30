#ifndef _MI_RGN_INTERNAL_H_
#define _MI_RGN_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_rgn_datatype_internal.h"

MI_S32 mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf);

MI_S32 mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort);

MI_S32 mi_rgn_SetEnv(void);

MI_S32 mi_rgn_DrvInit(void);

MI_S32 mi_rgn_DrvDeinit(void);

MI_S32 mi_rgn_DrvInitBufWork(void);

MI_S32 mi_rgn_DrvdeinitBufWork(void);

MI_S32 mi_rgn_DrvGetInstance(mi_rgn_WindowManger_t *pstWm, mi_rgn_BufferManager_t *pstBm);

#endif
