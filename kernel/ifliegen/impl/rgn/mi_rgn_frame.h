#ifndef _MI_RGN_FRAME_H_
#define _MI_RGN_FRAME_H_

typedef struct MI_RGN_COMBINE_ChnPortListData_s MI_RGN_COMBINE_ChnPortListData_t;
typedef struct MI_RGN_COMMON_ChnPortHeadData_s MI_RGN_COMMON_ChnPortHeadData_t;
typedef struct MI_RGN_COMMON_MffInfo_s MI_RGN_COMMON_MffInfo_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;
typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

MI_S32 MI_RGN_FRAME_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr);

MI_S32 MI_RGN_FRAME_HalConfigFrame(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U8 u8GroupId, MI_U16 u16WinId, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo);

#endif
