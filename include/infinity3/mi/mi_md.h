#ifndef __MI_MD_H__
#define __MI_MD_H__

#include "mi_common.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{

    U8 enable;

    U8 size_perct_thd_min;

    U8 size_perct_thd_max;

    U8 sensitivity;

    U16 learn_rate;
} MDParamsIn_t;

typedef struct
{
    U8 md_result;
    U32 obj_cnt;
} MDParamsOut_t;

typedef struct
{
    U16 st_x;
    U16 st_y;
    U16 end_x;
    U16 end_y;
} MDBlockInfo_t;

typedef enum MDSAD_MODE_E
{
    MDSAD_MODE_MB_4x4 = 0x0,
    MDSAD_MODE_MB_8x8 = 0x1,
    MDSAD_MODE_MB_16x16 = 0x2,
    MDSAD_MODE_BUTT
} MDSAD_MODE_e;

typedef enum MDSAD_OUT_CTRL_E
{
    MDSAD_OUT_CTRL_16BIT_SAD = 0x0,
    MDSAD_OUT_CTRL_8BIT_SAD = 0x1,
    MDSAD_OUT_CTRL_BUTT
} MDSAD_OUT_CTRL_e;

typedef struct MDSAD_ctrl_s
{
    MDSAD_MODE_e enMode;
    MDSAD_OUT_CTRL_e enOutCtrl;
} MDSAD_ctrl_t;

typedef void* MD_HANDLE;

U32 MI_MD_GetLibVersion();
MD_HANDLE MI_MD_Init(U16 width, U16 height, U8 color, U8 w_div, U8 h_div);
void MI_MD_Uninit(MD_HANDLE handle);
S32 MI_MD_Run(const U8* pImage);
MI_RET MI_MD_SetDetectWindow(U16 lt_x, U16 lt_y, U16 rb_x, U16 rb_y, U8 w_div, U8 h_div);
MI_RET MI_MD_GetDetectWindowSize(U16* st_x, U16* st_y, U16* div_w, U16* div_h);
MI_RET MI_MD_SetWindowParamsIn(U8 w_num, U8 h_num, const MDParamsIn_t* param);
MI_RET MI_MD_GetWindowParamsIn(U8 w_num, U8 h_num, MDParamsIn_t* param);
MI_RET MI_MD_GetWindowParamsOut(U8 w_num, U8 h_num, MDParamsOut_t* param);
MI_RET MI_MD_SetRegionInfo(U8 num, MDBlockInfo_t* blk_info);
MI_RET MI_MD_ComputeImageSAD(const U8* _ucImage, void* psad_result, MDSAD_ctrl_t* psad_ctrl);
void MI_MD_SetTime(U32 time_diff);
void MI_MD_GetYMean(U32* mean);

#ifdef __cplusplus
}
#endif

#endif
