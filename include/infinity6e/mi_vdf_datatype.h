#ifndef _MI_VDF_DATATYPE_H_
#define _MI_VDF_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_md.h"
#include "mi_od.h"
#include "mi_vg.h"

#define VDF_VERSION_MAXLEN 64
#define MI_VDF_CHANNEL_MAX 8
#define MI_VDF_MAX_WIDTH 1920
#define MI_VDF_MAX_HEIGHT 1080
#define MI_VDF_MIN_WIDTH 320
#define MI_VDF_MIN_HEIGHT 180
#define MI_VDF_MD_RST_BUF_NUM_MAX 8
#define MI_VDF_OD_RST_BUF_NUM_MAX 16
#define MI_RET_SUCESS 0

typedef MI_S32 MI_VDF_CHANNEL;

typedef MI_S32 MI_VDF_PORT;

typedef MI_S32 VDF_RESULT_HANDLE;

typedef struct MI_VDF_Obj_s
{
    MI_U16 u16LtX;
    MI_U16 u16LtY;
    MI_U16 u16RbX;
    MI_U16 u16RbY;
    MI_U16 u16ImgW;
    MI_U16 u16ImgH;
} MI_VDF_Obj_t;

typedef enum
{
    E_MI_VDF_COLOR_Y = 1,
    E_MI_VDF_COLOR_MAX,
} MI_VDF_Color_e;

typedef struct MI_MD_ResultSize_s
{
    MI_U32 u32RstStatusLen;
    MI_U32 u32RstSadLen;
    MI_U32 u32RstObjLen;
} MI_MD_ResultSize_t;

typedef struct MI_VDF_MdAttr_s
{
    MI_U8 u8Enable;
    MI_U8 u8MdBufCnt;
    MI_U8 u8VDFIntvl;
    MI_U16 u16RstBufSize;
    MI_MD_ResultSize_t stSubResultSize;
    MDCCL_ctrl_t ccl_ctrl;
    MI_MD_static_param_t stMdStaticParamsIn;
    MI_MD_param_t stMdDynamicParamsIn;
} MI_VDF_MdAttr_t;

typedef enum
{
    E_MI_VDF_ODWINDOW_1X1,
    E_MI_VDF_ODWINDOW_2X2,
    E_MI_VDF_ODWINDOW_3X3,
    E_MI_VDF_ODWINDOW_MAX,
} MI_VDF_ODWindow_e;

typedef struct MI_VDF_OdAttr_s
{
    MI_U8 u8Enable;
    MI_U8 u8OdBufCnt;
    MI_U8 u8VDFIntvl;
    MI_U16 u16RstBufSize;
    MI_OD_static_param_t stOdStaticParamsIn;
    MI_OD_param_t stOdDynamicParamsIn;
} MI_VDF_OdAttr_t;

typedef struct MI_VDF_VgAttr_s
{
    MI_U8 u8Enable;
    MI_U8 u8VgBufCnt;
    MI_U8 u8VDFIntvl;
    MI_U16 u16RstBufSize;
    MI_U16 width;
    MI_U16 height;
    MI_U16 stride;
    float object_size_thd;
    uint8_t indoor;
    uint8_t function_state;
    uint16_t line_number;
    MI_VgLine_t line[4];
    MI_VgRegion_t vg_region;
    MI_VgSet_t stVgParamsIn;
} MI_VDF_VgAttr_t;

typedef enum
{
    E_MI_VDF_WORK_MODE_MD,
    E_MI_VDF_WORK_MODE_OD,
    E_MI_VDF_WORK_MODE_VG,
    E_MI_VDF_WORK_MODE_MAX,
} MI_VDF_WorkMode_e;

typedef struct MI_VDF_ChnAttr_s
{
    MI_VDF_WorkMode_e enWorkMode;
    union
    {
        MI_VDF_MdAttr_t stMdAttr;
        MI_VDF_OdAttr_t stOdAttr;
        MI_VDF_VgAttr_t stVgAttr;
    };
} MI_VDF_ChnAttr_t;

typedef struct MDRST_STATUS_s
{
    MI_U8 *paddr;
} MDRST_STATUS_t;

typedef struct MI_MD_Result_s
{
    MI_U64 u64Pts;
    MI_U8 u8Enable;
    MI_MD_ResultSize_t stSubResultSize;
    MDRST_STATUS_t *pstMdResultStatus;
    MDSAD_DATA_t *pstMdResultSad;
    MDOBJ_DATA_t *pstMdResultObj;
} MI_MD_Result_t;

typedef struct MI_OD_Result_s
{
    MI_U8 u8Enable;
    MI_U8 u8WideDiv;
    MI_U8 u8HightDiv;
    MI_U8 u8DataLen;
    MI_U64 u64Pts;
    MI_S8 u8RgnAlarm[3][3];
} MI_OD_Result_t;

typedef MI_VgResult_t MI_VG_Result_t;

typedef struct MI_VDF_Result_s
{
    MI_VDF_WorkMode_e enWorkMode;
    VDF_RESULT_HANDLE handle;
    union
    {
        MI_MD_Result_t stMdResult;
        MI_OD_Result_t stOdResult;
        MI_VG_Result_t stVgResult;
    };
} MI_VDF_Result_t;

typedef struct MI_VDF_ChnStat_s
{
    MI_BOOL bStart;
    MI_U8 u32LeftPic;
    MI_U8 u32LeftRst;
} MI_VDF_ChnStat_t;

typedef struct MI_VDF_DebugInfo_s
{
    MI_VDF_WorkMode_e enWorkMode;
    union
    {
        MI_VgDebug_t stVgDebugInfo;
    };
} MI_VDF_DebugInfo_t;

#endif
