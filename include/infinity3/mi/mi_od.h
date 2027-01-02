#ifndef __MI_OD_H__
#define __MI_OD_H__

#include "mi_common.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum _MI_OD_WIN_STATE
{
     MI_OD_WIN_STATE_NON_TAMPER = 0,
     MI_OD_WIN_STATE_TAMPER = 1,
     MI_OD_WIN_STATE_NO_FEATURE = 2,
     MI_OD_WIN_STATE_FAIL = -1,
} MI_OD_WIN_STATE;

typedef enum
{
    OD_Y = 1,
    OD_COLOR_MAX
} ODColor_e;

typedef enum
{
    OD_WINDOW_1X1 = 0,
    OD_WINDOW_2X2,
    OD_WINDOW_3X3,
    OD_WINDOW_MAX
} ODWindow_e;

typedef void* OD_HANDLE;

OD_HANDLE MI_OD_Init(S32 inImgW, S32 inImgH, ODColor_e nClrType, ODWindow_e div);
void MI_OD_Uninit(OD_HANDLE odHandle);
MI_RET MI_OD_SetAttr(OD_HANDLE odHandle, S32 thd_tamper, S32 tamper_blk_thd, S32 min_duration, S32 alpha, S32 M);
MI_RET MI_OD_SetWindowEnable(OD_HANDLE odHandle, S32 col, S32 row, S32 bEnable);
MI_OD_WIN_STATE MI_OD_GetWindowResult(OD_HANDLE odHandle, S32 col, S32 row);
S32 MI_OD_Run(OD_HANDLE odHandle, const U8 * yImage);
MI_RET MI_OD_SetMotionSensitivity(OD_HANDLE odHandle, U8 level);

#ifdef __cplusplus
}
#endif

#endif
