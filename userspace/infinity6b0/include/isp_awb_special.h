#ifndef _ISP_AWB_SPECIAL_H_
#define _ISP_AWB_SPECIAL_H_

#include "mi_isp_3a_datatype.h"
#include "mi_isp_api_id.h"

#define ID_API_ISP_AWB_SPECIALCASE            (ID_API_ISP_AWB_BASE + 11)
#define ID_API_ISP_AWB_QUERY_SPECIALCASE_INFO (ID_API_ISP_AWB_BASE + 12)

#define MI_ISP_AWB_SPECIAL_CASE_NUM 4
#define MI_ISP_AWB_SPECIAL_ZONE_NUM 8
#define MI_ISP_AWB_SPECIAL_NODE_NUM 4

typedef enum
{
    E_SS_AWB_SPECIAL_WEIGHTCTRL,
    E_SS_AWB_SPECIAL_PREFER_CT,
    E_SS_AWB_SPECIAL_PREFER_GAIN,
} MI_ISP_AWB_SpecialMode_e;

typedef struct MI_ISP_AWB_SpecialCaseParam_s
{
    MI_U8 u8Group1_ZoneNum;
    MI_U16 u16Group1_CenterX[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U16 u16Group1_CenterY[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group1_Radius[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group1_CntLutNodeNum;
    MI_S32 s32Group1_CntLutX[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_S32 s32Group1_CntLutY[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_U8 u8Group2_ZoneNum;
    MI_U16 u16Group2_CenterX[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U16 u16Group2_CenterY[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group2_Radius[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group2_CntLutNodeNum;
    MI_S32 s32Group2_CntLutX[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_S32 s32Group2_CntLutY[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_U8 u8BvLutNodeNum;
    MI_S32 s32BvLutX[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_S32 s32BvLutY[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_ISP_AWB_SpecialMode_e eMode;
    MI_U16 u16Weight[MI_ISP_AWB_CT_TBL_NUM];
    MI_U32 u32PreferCT;
    MI_U16 u16PreferRgain;
    MI_U16 u16PreferBgain;
} MI_ISP_AWB_SpecialCaseParam_t;

typedef struct MI_ISP_AWB_SpecialCaseType_s
{
    MI_U32 u32CaseNum;
    MI_ISP_AWB_SpecialCaseParam_t stCase[MI_ISP_AWB_SPECIAL_CASE_NUM];
} MI_ISP_AWB_SpecialCaseType_t;

typedef struct MI_ISP_AWB_SpecialCaseInfoType_s
{
    MI_U32 u32Group1Cnt[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32Group1CntRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32Group2Cnt[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32Group2CntRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32BvRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32CaseRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U16 u16CaseWeight[MI_ISP_AWB_SPECIAL_CASE_NUM][MI_ISP_AWB_CT_TBL_NUM];
    MI_U16 u16SpecialWeight[MI_ISP_AWB_CT_TBL_NUM];
    MI_U16 u16SpecialRgain[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U16 u16SpecialBgain[MI_ISP_AWB_SPECIAL_CASE_NUM];
} MI_ISP_AWB_SpecialCaseInfoType_t;

MI_S32 MI_ISP_AWB_SetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data);
MI_S32 MI_ISP_AWB_GetSpecialCase(MI_U32 Channel, MI_ISP_AWB_SpecialCaseType_t *data);
MI_S32 MI_ISP_AWB_QuerySpecialCaseInfo(MI_U32 Channel, MI_ISP_AWB_SpecialCaseInfoType_t *data);

#endif
