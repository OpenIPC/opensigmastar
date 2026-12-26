#ifndef _IMPL_RGN_MI_RGN_COVER_H_
#define _IMPL_RGN_MI_RGN_COVER_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_pass.h"

MI_S32 MI_RGN_COVER_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr);

MI_S32 MI_RGN_COVER_BitMapUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo);

MI_S32 MI_RGN_COVER_BitMapDone(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd);

MI_S32 MI_RGN_COVER_HalConfigCover(MI_RGN_COMMON_MffInfo_t *pstMffInfo, MI_U32 u32GroupId, MI_U32 u32WinId, MI_RGN_CoverChnPortParam_t *pstCommonCoverPara, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_ProcessCmdInfo_t *pstCmdInfo);

MI_S32 MI_RGN_COVER_BufDeinit(MI_RGN_COMMON_MffCoverInfo_t *pstCoverInfo);

#endif
