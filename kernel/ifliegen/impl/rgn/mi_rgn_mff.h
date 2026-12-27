#ifndef _MI_RGN_MFF_H_
#define _MI_RGN_MFF_H_

typedef struct MI_RGN_COMBINE_ChnPortListData_s MI_RGN_COMBINE_ChnPortListData_t;
typedef struct MI_RGN_COMMON_ChnPortHeadData_s MI_RGN_COMMON_ChnPortHeadData_t;
typedef struct MI_RGN_COMMON_WindowOps_s MI_RGN_COMMON_WindowOps_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

MI_S32 MI_RGN_MFF_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr);

void MI_RGN_MFF_SetEnv(MI_RGN_COMMON_WindowOps_t *pstOps);

#endif
