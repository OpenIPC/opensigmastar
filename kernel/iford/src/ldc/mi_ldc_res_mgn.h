#ifndef _IMPL_LDC_MI_LDC_RES_MGN_H_
#define _IMPL_LDC_MI_LDC_RES_MGN_H_

#include "include/mi_ldc_share_datatype.h"
#include "mhal_common.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_pass.h"

struct CamOsListHead_t;

struct MI_LDC_RES_ViewInfo_s
{
    mi_ldc_MMaBuf_t stLdcViewBinInfo;
    mi_ldc_MMaBuf_t stLdcTileBufInfo;
    MI_S32 as32Projection3x3Matrix[9];
    MS_U32 u32StitchGain;
    MS_U32 u32StitchGainShift;
};

typedef struct MI_LDC_RES_ViewInfo_s MI_LDC_RES_ViewInfo_t;

struct MI_LDC_RES_ViewRes_s
{
    MI_U32 u32Ref;
    MI_S32 s32ViewNum;
    MI_U64 u64Pts;
    MI_BOOL bHwPadding[12];
    MI_LDC_PASS_MapMode_e eType;
    MI_LDC_RES_ViewInfo_t stLdcViewInfo[12];
    MS_S32 s32PrivateCnt;
    mi_ldc_MMaBuf_t stPrivateRes[10];
    struct CamOsListHead_t node;
};

typedef struct MI_LDC_RES_ViewRes_s MI_LDC_RES_ViewRes_t;

struct MI_LDC_RES_ViewCfg_s
{
    MI_U32 u32CfgNum;
    MI_U64 u64Pts;
    mi_ldc_BinBuf_t *pstCfg;
};

typedef struct MI_LDC_RES_ViewCfg_s MI_LDC_RES_ViewCfg_t;

MI_S32 MI_LDC_RES_ViewResInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_RES_ViewResDeinit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_RES_AddViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_RES_ViewCfg_t *pstViewCfg, MI_BOOL bLimit);

MI_S32 MI_LDC_RES_CopySuitableViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void **ppstViewRes, MI_U64 u64ExpectPts);

MI_S32 MI_LDC_RES_ReleaseViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void *pstViewRes);

MI_S32 MI_LDC_RES_GetSuitableViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void **ppstViewRes, MI_U64 u64ExpectPts);

MI_S32 MI_LDC_RES_PutViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void *pstViewRes);

#endif
