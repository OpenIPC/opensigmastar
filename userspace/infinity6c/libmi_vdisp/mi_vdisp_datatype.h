#ifndef _MI_VDISP_DATATYPE_H_
#define _MI_VDISP_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define MI_ERR_VDISP_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_VDISP, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef MI_S32 MI_VDISP_DEV;

typedef MI_S32 MI_VDISP_PORT;

typedef MI_S32 MI_VDISP_CHN;

typedef struct MI_VDISP_OutputPortAttr_s
{
    MI_U32 u32BgColor;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U64 u64pts;
    MI_U32 u32FrmRate;
    MI_U32 u32Width;
    MI_U32 u32Height;
} MI_VDISP_OutputPortAttr_t;

typedef struct MI_VDISP_InputPortAttr_s
{
    MI_U32 u32OutX;
    MI_U32 u32OutY;
    MI_U32 u32OutWidth;
    MI_U32 u32OutHeight;
    MI_S32 s32IsFreeRun;
} MI_VDISP_InputChnAttr_t;

typedef struct MI_VDISP_InitParam_s
{
    MI_U32 u32DevId;
    MI_U8 *u8Data;
} MI_VDISP_InitParam_t;

#endif
