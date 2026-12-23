#ifndef _IMPL_LDC_MI_LDC_BLENDING_H_
#define _IMPL_LDC_MI_LDC_BLENDING_H_

#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_datatype.h"

struct MI_LDC_BLENDING_Param_s
{
    MI_U32 u32DevId;
    MI_U32 u32BlendingWidth;
    MI_U32 u32BlendingHeight;
};

typedef struct MI_LDC_BLENDING_Param_s MI_LDC_BLENDING_Param_t;

struct MI_LDC_BLENDING_DirectBuf_s
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_PHY phyAddr[3];
    void *pVirAddr[3];
    MI_U32 u32Stride[3];
};

typedef struct MI_LDC_BLENDING_DirectBuf_s MI_LDC_BLENDING_DirectBuf_t;

struct MI_LDC_BLENDING_Area_s
{
    MI_U32 u32LeftTopX;
    MI_U32 u32LeftTopY;
    MI_U32 u32Width;
    MI_U32 u32Height;
};

typedef struct MI_LDC_BLENDING_Area_s MI_LDC_BLENDING_Area_t;

typedef struct
{
    MI_PHY phyTblStartAddr;
    MI_U32 u32MaskTblsize;
    MI_U32 u32MaskWidth;
    MI_U32 u32MaskHeigh;
    MI_U8 u32LayerNum;
    MI_U8 u8LayerIndex[6];
} MI_LDC_BLENDING_MaskTableInfo_t;

struct MI_LDC_BLENDING_RegionPair_s
{
    MI_LDC_BLENDING_Area_t stDstRegion;
    MI_LDC_BLENDING_Area_t stSrcRegion;
    MI_LDC_BLENDING_MaskTableInfo_t stMaskTableInfo;
};

typedef struct MI_LDC_BLENDING_RegionPair_s MI_LDC_BLENDING_RegionPair_t;

struct MI_LDC_BLENDING_Info_s
{
    MI_U32 u32PairNum;
    MI_LDC_BLENDING_Area_t stTargetRegion;
    MI_LDC_BLENDING_Area_t stOverlapRegion;
    MI_LDC_BLENDING_RegionPair_t astBlendRegions[0];
};

typedef struct MI_LDC_BLENDING_Info_s MI_LDC_BLENDING_Info_t;

MI_S32 MI_LDC_BLENDING_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_BLENDING_Param_t *pstParam);

MI_S32 MI_LDC_BLENDING_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

#endif
