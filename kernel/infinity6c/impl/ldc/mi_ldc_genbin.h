#ifndef _IMPL_LDC_MI_LDC_GENBIN_H_
#define _IMPL_LDC_MI_LDC_GENBIN_H_

#include "mi_common_datatype.h"
#include "mi_ldc_blending.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_sys_datatype.h"

struct MI_LDC_GENBIN_Param_s
{
    MI_U16 u16UserSliceNum;
    MI_S32 as32Projection3x3Matrix[144];
    MI_LDC_RotationType_e eRotType;
    MI_U16 u16InImg_W;
    MI_U16 u16InImg_H;
    MI_SYS_WindowRect_t stCropRect;
    MI_U64 u64Pts;
};

typedef struct MI_LDC_GENBIN_Param_s MI_LDC_GENBIN_Param_t;

typedef enum
{
    E_MI_LDC_GENBIN_TYPE_INVALID = 0,
    E_MI_LDC_GENBIN_TYPE_LDC_MAPXY = 1,
    E_MI_LDC_GENBIN_TYPE_ST_REGION = 2,
    E_MI_LDC_GENBIN_TYPE_LDC_MAPX = 3,
    E_MI_LDC_GENBIN_TYPE_NUM = 4,
} MI_LDC_GENBIN_BINType_e;

struct MI_LDC_GENBIN_Bin_s
{
    MI_LDC_GENBIN_BINType_e eType;
    union
    {
        MI_LDC_IMPL_MmaBuf_t stBuf;
        MI_LDC_BLENDING_Info_t stStRegion;
    };
};

typedef struct MI_LDC_GENBIN_Bin_s MI_LDC_GENBIN_Bin_t;

MI_S32 MI_LDC_GENBIN_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen);

MI_S32 MI_LDC_GENBIN_LibDeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_GENBIN_GetBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum);

MI_S32 MI_LDC_GENBIN_PutBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum);

MI_BOOL MI_LDC_GENBIN_CheckDynamicParam(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Param_t *pstDynamicParam);

#endif
