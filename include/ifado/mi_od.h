#ifndef __MI_OD_H__
#define __MI_OD_H__

#include <stdint.h>

typedef enum
{
    MI_OD_RET_SUCCESS            = 0,
    MI_OD_RET_INIT_ERROR         = 0x10000501,
    MI_OD_RET_IC_CHECK_ERROR     = 0x10000502,
    MI_OD_RET_INVALID_HANDLE     = 0x10000503,
    MI_OD_RET_INVALID_PARAMETER  = 0x10000504,
    MI_OD_RET_INVALID_WINDOW     = 0x10000505,
    MI_OD_RET_INVALID_COLOR_TYPE = 0x10000506,
} MI_OD_RET;

typedef enum
{
    MI_OD_WIN_STATE_FAIL       = -1,
    MI_OD_WIN_STATE_NON_TAMPER = 0,
    MI_OD_WIN_STATE_TAMPER     = 1,
    MI_OD_WIN_STATE_NO_FEATURE = 2,
} MI_OD_WIN_STATE;

typedef enum
{
    OD_Y = 1,
} ODColor_e;

typedef enum
{
    OD_WINDOW_1X1 = 0,
    OD_WINDOW_2X2 = 1,
    OD_WINDOW_3X3 = 2,
} ODWindow_e;

typedef struct
{
    uint16_t x;
    uint16_t y;
} ODPoint_t;

typedef struct
{
    uint8_t   num;
    ODPoint_t pnt[8];
} ODROI_t;

typedef struct
{
    void *   pu32PhyAddr;
    uint8_t *pu8VirAddr;
} MI_OD_IMG_t;

typedef struct
{
    uint64_t u64PhyAddr;
    uint8_t *pu8VirAddr;
} MI_OD_IMG64_t;

typedef struct
{
    uint16_t   inImgW;
    uint16_t   inImgH;
    uint32_t   inImgStride;
    ODColor_e  nClrType;
    ODWindow_e div;
    ODROI_t    roi_od;
    int32_t    alpha;
    int32_t    M;
    int32_t    MotionSensitivity;
} MI_OD_static_param_t;

typedef struct
{
    int32_t thd_tamper;
    int32_t tamper_blk_thd;
    int32_t min_duration;
} MI_OD_param_t;

typedef struct
{
    int32_t blocksize;
    int32_t search_range;
    uint8_t thd_ratio_zero_mv;
    uint8_t thd_ratio_max_mv;
    uint8_t thd_accu_dir_cnt;
    uint8_t sc_min_duration;
    uint8_t thd_sc_cnt_duration;
} MI_OD_sc_param_t;

typedef void *OD_HANDLE;

uint32_t        MI_OD_GetLibVersion(void);
OD_HANDLE       MI_OD_Init(MI_OD_static_param_t *static_param, MI_OD_param_t *param);
void            MI_OD_Uninit(OD_HANDLE odHandle);
int32_t         MI_OD_Run(OD_HANDLE odHandle, const MI_OD_IMG_t *yImage);
int32_t         MI_OD_Run64(OD_HANDLE odHandle, const MI_OD_IMG64_t *yImage);
MI_OD_RET       MI_OD_SetAttr(OD_HANDLE odHandle, MI_OD_param_t *param);
MI_OD_RET       MI_OD_GetAttr(OD_HANDLE odHandle, MI_OD_param_t *param);
MI_OD_WIN_STATE MI_OD_GetWindowResult(OD_HANDLE odHandle, uint8_t col, uint8_t row);
MI_OD_RET MI_OD_GetDetectWindowSize(OD_HANDLE odHandle, uint16_t *st_x, uint16_t *st_y, uint16_t *div_w,
                                    uint16_t *div_h);
MI_OD_RET MI_OD_AlarmReset(OD_HANDLE odHandle, uint8_t enable, uint8_t reset_duration);
MI_OD_RET MI_OD_ExcludeSceneChange(OD_HANDLE odHandle, uint8_t enable, MI_OD_sc_param_t *sc_param);
MI_OD_RET MI_OD_DoorbellSetting(OD_HANDLE odHandle, uint8_t enable, uint8_t db_param);

#endif
