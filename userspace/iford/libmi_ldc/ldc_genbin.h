#ifndef _LDC_GENBIN_H_
#define _LDC_GENBIN_H_

#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_share_datatype.h"

struct LDC_GENBIN_ChnAttr_s
{
    mi_ldc_ChnParam_t *pstChnParam;
    mi_ldc_ChnParamUser_t *pstChnParamUser;
    MI_LDC_InputPortAttr_t *pstSrcWin;
    MI_LDC_OutputPortAttr_t *pstPortMode;
};

typedef struct LDC_GENBIN_ChnAttr_s LDC_GENBIN_ChnAttr_t;

struct MI_LDC_GENBIN_DisParam_s
{
    mi_ldc_DisBlk_t stDisBlk[12];
    MI_S32 as32Projection3x3Matrix[108];
};

typedef struct MI_LDC_GENBIN_DisParam_s MI_LDC_GENBIN_DisParam_t;

struct LDC_GENBIN_Param_s
{
    MI_U32 u32UserSliceNum;
    MI_U64 u64Pts;
    MI_S32 s32RscAlignupH;
    MI_S32 s32RscAligndownH;
    MI_S32 s32RscAlignupNum;
    MI_LDC_GENBIN_DisParam_t stDisParam;
};

typedef struct LDC_GENBIN_Param_s LDC_GENBIN_Param_t;

typedef enum
{
    E_LDC_GENBIN_TYPE_LDC = 0,
    E_LDC_GENBIN_TYPE_ST_REGION = 1,
    E_LDC_GENBIN_TYPE_ST_CUSTOM = 2,
    E_LDC_GENBIN_TYPE_BUTT = 255,
} LDC_GENBIN_BINType_e;

struct LDC_GENBIN_Bin_s
{
    LDC_GENBIN_BINType_e eType;
    mi_ldc_MMaBuf_t stBuf;
    MI_BOOL bSupportMatrix;
    MI_BOOL bHwPadding;
    MI_S32 as32Projection3x3Matrix[9];
};

typedef struct LDC_GENBIN_Bin_s LDC_GENBIN_Bin_t;

struct MI_LDC_BoundaryParam_s
{
    MI_S32 s32BoundaryRight;
    MI_S32 s32BoundaryDown;
    MI_S32 s32BoundaryLeft;
    MI_S32 s32BoundaryUp;
    MI_S32 s32BoundaryWidth;
    MI_S32 s32BoundaryHeight;
};

typedef struct MI_LDC_BoundaryParam_s MI_LDC_BoundaryParam_t;

MI_S32 LDC_GENBIN_LibInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam);

MI_S32 LDC_GENBIN_LibDeInit(mi_ldc_ChnInfo_t *pstChnInfo);

MI_S32 LDC_GENBIN_UpdateCfg(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen);

MI_S32 LDC_GENBIN_GetBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum);

MI_S32 LDC_GENBIN_PutBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum);

MI_S32 MI_LDC_GENBIN_GetDispMapSize(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_DispMapConf_t *pstMapConf, MI_LDC_DispMapSize_t *pstMapSize);

MI_S32 MI_LDC_GENBIN_GetDispMapInfo(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_DispMapConf_t *pstMapConf, MI_LDC_DispMapInfo_t *pstMapInfo);

MI_S32 MI_LDC_GENBIN_QueryMapPoint(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_DispMapSize_t *pstMapSize, MI_LDC_DispMapInfo_t *pstMapInfo, MI_LDC_Point_t *pstOriPoint, MI_LDC_Point_t *pstMapPoint);

MI_S32 LDC_GENBIN_MapBorderInit(mi_ldc_ChnInfo_t *pstChnInfo);

MI_S32 LDC_GENBIN_MapBorderDeInit(mi_ldc_ChnInfo_t *pstChnInfo);

MI_S32 LDC_GENBIN_MapBorderGetSize(mi_ldc_ChnInfo_t *pstChnInfo, MI_U32 u32RegionId, MI_U32 *pu32MapBorderSize);

MI_S32 LDC_GENBIN_MapBorderGetData(mi_ldc_ChnInfo_t *pstChnInfo, MI_U32 u32RegionId, MI_LDC_Point_t *pMapBorderData);

MI_S32 LDC_GENBIN_GetBoundaryParam(mi_ldc_ChnInfo_t *pstChnInfo, MI_LDC_BoundaryParam_t *pstBoundaryParam);

#endif
