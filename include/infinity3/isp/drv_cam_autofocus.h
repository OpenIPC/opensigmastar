#ifndef _DRV_CAM_AUTOFOCUS_H_
#define _DRV_CAM_AUTOFOCUS_H_

#include <pthread.h>
#include "drv_ms_isp_hal.h"
#include "drv_ms_af_motor.h"

#include "MsTypes.h"

struct __cam_af_handle_t;
struct __camsensor_handle_t;

typedef struct __camsensor_handle_t camsensor_handle_t;
typedef struct __cam_ae_handle_t cam_ae_handle_t;

typedef enum
{
    AF_RANGE_NORMAL = 0,
    AF_RANGE_MACRO = 1,
    AF_RANGE_INF = 2,
} AF_RANGE;

typedef enum
{
    AF_SINGLE = 0,
    AF_CONTINUOUS = 1,
    AF_MANUAL = 2,
    AF_STOP = 3,
} AF_MODE;

typedef enum
{
    AF_SCENE_OFF = 0,
    AF_SCENE_NORMAL = 1,
    AF_SCENE_MACRO = 2,
    AF_SCENE_PORTRAIT = 3,
    AF_SCENE_LANDSCAPE = 4,
    AF_SCENE_SUNSET = 5,
    AF_SCENE_NIGHT = 6,
    AF_SCENE_TEXT = 7,
} AF_SCENE;

typedef enum
{
    AF_WIN_SINGLE = 0,
    AF_WIN_MULTI = 1,
} AF_WIN_MODE;

typedef enum
{
    AF_STS_IDLE = 0,
    AF_STS_BUSY = 1,
    AF_STS_SUCCESS = 2,
    AF_STS_FAIL = 3,
    AF_STS_ABORT = 4,
} AF_STS;

typedef enum
{
    AF_SM_INIT = 0,
    AF_SM_RUN = 1,
    AF_SM_STOP = 2,
    AF_SM_END = 3,
} AF_SM_STATE;

typedef struct
{
    int min;
    int max;
    int max_step;
} AF_SEARCH_RANGE;

typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
    unsigned int idx;
    unsigned int weight;
} AF_STAT_WIN;

typedef struct
{
    unsigned int Width;
    unsigned int Height;
} AF_WIN_PERCENT;

typedef struct
{
    AF_WIN_MODE afwin_mode;
    unsigned int nWeight[10];
    unsigned int nPERCENT_W_AUTO;
    unsigned int nPERCENT_H_AUTO;
    unsigned int nPERCENT_W_LAND;
    unsigned int nPERCENT_H_LAND;
    unsigned int nPERCENT_W_PORT;
    unsigned int nPERCENT_H_PORT;
    unsigned int nPERCENT_W_SUNSET;
    unsigned int nPERCENT_H_SUNSET;
    unsigned int nPERCENT_W_NIGHT;
    unsigned int nPERCENT_H_NIGHT;
} AF_WIN_CFG;

typedef enum
{
    PARKING_POS_TELE = 0,
    PARKING_POS_WIDE = 1,
} AF_PARKING_POS;

typedef void (*AF_TESTPIN)(struct __cam_af_handle_t *);
typedef int (*AF_SetWin)(struct __cam_af_handle_t *, AF_STAT_WIN);
typedef int (*AF_GetWin)(struct __cam_af_handle_t *, AF_STAT_WIN *);
typedef int (*AF_SetMultiWin)(struct __cam_af_handle_t *, AF_STAT_WIN);
typedef int (*AF_StateMachine)(struct __cam_af_handle_t *);
typedef int (*AF_SetScene)(struct __cam_af_handle_t *, AF_SCENE);
typedef int (*AF_Enable)(struct __cam_af_handle_t *);
typedef int (*AF_Disable)(struct __cam_af_handle_t *);
typedef int (*AF_Start)(struct __cam_af_handle_t *);
typedef int (*AF_Stop)(struct __cam_af_handle_t *);
typedef int (*AF_SetMode)(struct __cam_af_handle_t *, AF_MODE);
typedef int (*AF_SetSearchRange)(struct __cam_af_handle_t *, AF_RANGE);
typedef int (*AF_SetPos)(struct __cam_af_handle_t *, int, int);
typedef int (*AF_GetStatus)(struct __cam_af_handle_t *, AF_STS *);
typedef int (*AF_GetState)(struct __cam_af_handle_t *, AF_SM_STATE *);
typedef int (*AF_ChangeAE)(struct __cam_af_handle_t *, cam_ae_handle_t *);
typedef int (*AF_ChangeMotor)(struct __cam_af_handle_t *, cam_af_motor_handle_t *);
typedef int (*AF_GetFocalLength)(struct __cam_af_handle_t *, u32 *);
typedef int (*AF_SetWinCfg)(struct __cam_af_handle_t *, AF_WIN_CFG);
typedef int (*AF_GetWinNums)(struct __cam_af_handle_t *, unsigned int *);
typedef int (*AF_Parking)(struct __cam_af_handle_t *, AF_PARKING_POS);
typedef struct
{
    int Pos;
    int FValue;
} AF_FValuePos;

typedef enum
{
    S_AF_INIT = 0,
    S_AF_JUDGE_DIR = 1,
    S_AF_CLIMB_P1 = 2,
    S_AF_CLIMB_P2 = 3,
    S_AF_MOVE_PEAK = 4,
    S_AF_IDLE = 5,
} S_AF_STATE;

typedef enum
{
    C_AF_INIT = 0,
    C_AF_FIND_PEAK = 1,
    C_AF_TRACKING = 2,
    C_AF_CHECKPEAK = 3,
    C_AF_MONITORING = 4,
    C_AF_IDLE = 5,
} C_AF_STATE;

typedef struct
{
    AF_FValuePos *Max;
    AF_FValuePos *CurPos;
    AF_FValuePos *PrevPos;
    u32 Hist[1024];
    u32 MaxofWins;
    u32 PosofMaxofWins;
    u32 avgPos;
    u32 avgFValue;
    u32 avgPrevPos;
    u32 avgPrevFValue;
    u32 max_avgFValue;
    u32 max_avgFValuePos;
    u32 min_avgFValue;
    u32 min_avgFValuePos;
    u32 max_avgPrevFValue;
    u32 max_avgPrevFValuePos;
    int cur_step;
    int up_cnt;
    int down_thd;
    int down_cnt;
    int switch_cnt;
    int stable_cnt;
    int stable_thd;
    int judge_climb_thd;
    int judge_climb_cnt;
    int judge_cnt_limit;
    int judge_up_cnt;
    int judge_down_cnt;
    int judge_max_fvalue;
    int judge_max_pos;
    int judge_min_fvalue;
    int judge_min_pos;
    int up_fvalue_thd;
    int down_fvalue_thd;
    int dir;
    int target_pos;
    int target_fvalue;
    int peak_pos;
    S_AF_STATE s_af_state;
    C_AF_STATE c_af_state;
} AF_Params;

struct __cam_af_handle_t
{
    unsigned int numWin;
    volatile int FValues[10];
    AF_Params algo_params;
    unsigned int CurPos;
    AF_SEARCH_RANGE CurSearchRange;
    AF_RANGE CurRange;
    AF_MODE mode;
    AF_SCENE scene;
    AF_SM_STATE user_op;
    AF_SM_STATE sm_state;
    AF_STS status;
    AF_WIN_PERCENT win_percent;
    AF_WIN_CFG afwin_cfg;
    isp_hal_handle_t *isp;
    cam_ae_handle_t *ae;
    cam_af_motor_handle_t *motor;
    AF_MOTOR_INFO_v1 motor_info;
    struct __camsensor_handle_t *sensor;
    AF_SetScene pAF_SetScene;
    AF_Enable pAF_Enable;
    AF_Disable pAF_Disable;
    AF_StateMachine pAF_StateMachine;
    AF_Start pAF_Start;
    AF_Stop pAF_Stop;
    AF_SetMode pAF_SetMode;
    AF_SetSearchRange pAF_SetSearchRange;
    AF_SetPos pAF_SetPos;
    AF_GetStatus pAF_GetStatus;
    AF_GetState pAF_GetState;
    AF_SetWin pAF_SetWin;
    AF_GetWin pAF_GetWin;
    AF_SetMultiWin pAF_SetMultiWin;
    AF_ChangeAE pAF_ChangeAE;
    AF_ChangeMotor pAF_ChangeMotor;
    AF_GetFocalLength pAF_GetFocalLength;
    AF_SetWinCfg pAF_SetWinCfg;
    pthread_mutex_t CmdMutex;
    pthread_cond_t CmdCond;
    AF_TESTPIN pAF_TESTPIN;
    AF_GetWinNums pAF_GetWinNum;
    AF_Parking pAF_Parking;
    u32 (*pAF_GetFValue)(struct __cam_af_handle_t *);
    u32 (*release)(struct __cam_af_handle_t *);
};

typedef struct __cam_af_handle_t cam_af_handle_t;
int af_handle_init(void *, isp_hal_handle_t *, cam_ae_handle_t *, cam_af_motor_handle_t *, struct __camsensor_handle_t *);
int af_handle_release(void *);

#endif
