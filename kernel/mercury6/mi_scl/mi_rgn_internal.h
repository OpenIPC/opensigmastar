#ifndef _MI_RGN_INTERNAL_H_
#define _MI_RGN_INTERNAL_H_

#include "mhal_cmdq.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"

int mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdInf);

int mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort);

#endif
