#ifndef DRV_DIS_H
#define DRV_DIS_H

#include "cam_os_wrapper.h"
#include "gyro.h"
#include "mhal_dis.h"

#define DIS_ERR(line, fmt, args...) CamOsPrintf("\0013\033[1;31m[%s @ %d] " fmt "\033[m", __FUNCTION__, line, ##args)
#define DIS_INFO(fmt, args...) CamOsPrintf("\0013\033[1;31m" fmt "\033[m", ##args)
#define DIS_ALGO_DBG(fmt, args...) \
    do \
    { \
        if (DIS_ALGO_DBG_ENABLE & 0x1) \
            CamOsPrintf("\0017\033[1;33m" fmt "\033[m", ##args); \
    } while (0)

#define DIS_LOGGER_CH_NUM   12
#define DIS_LOGGER_LEN      256
#define DIS_DEBUG_FRAME_NUM 50

typedef struct
{
    u32 u32DevId;
    CamOsMutex_t tLock;
    void *pPriv;
} DrvDisDevice_t;

typedef struct
{
    int x;
    int y;
} DisVector_t;

typedef struct
{
    u8 eis_enable;
    u8 reserved0;
    u8 rsc_enable;
    u8 reserved1[5];
    u16 sample_rate;
    u16 reserved2;
    u8 initialized;
    u8 reserved3;
} DisEisObj_t;

typedef struct
{
    int chan[3];
    int polar[3];
    int reserved[5];
    int delay;
} DisGyroInfo_t;

typedef struct
{
    int ch_num;
    int *buf[DIS_LOGGER_CH_NUM];
    u32 len;
    u32 ptr;
    u32 end_ptr;
    u32 next_fsync2;
    u32 fsync_ptr;
    u32 next_fsync;
    u32 st_ptr;
    u32 pre_st_ptr;
    int frame_total;
    int frame_left;
} DisLogger_t;

typedef struct
{
    int bias_x;
    int bias_y;
    u32 threshold_x;
    u32 threshold_y;
} DisGyroParam_t;

typedef struct
{
    u32 num;
    u64 den_x;
    u64 den_y;
    u32 cell_x;
    u32 cell_y;
} DisEisParam_t;

typedef struct
{
    u64 u64UserPts;
    u16 u16MatchId;
    MHAL_DIS_Param_t stParam;
} DisGyroDebug_t;

typedef struct
{
    int argc;
    char *argv[200];
} DisSysFsArg_t;

extern DisEisObj_t G_eis_obj;
extern int DIS_ALGO_DBG_ENABLE;
extern int DIS_DBG_ENABLE;
extern int extra_phase_offset;
extern u8 dis_debug_flag[3];
extern DisGyroDebug_t dis_gyro_buff_debug[DIS_DEBUG_FRAME_NUM];

int DRV_DIS_DevInitModule(DrvDisDevice_t *pstDev);
int DRV_DIS_DevDeInitModule(DrvDisDevice_t *pstDev);
void DRV_DIS_Init_KernelModule(void);
void DRV_DIS_DeInit_KernelModule(void);
void DRV_DIS_Init_Sysfs(void *pvDevice);

int DRV_DIS_ALGO_Calc_Matrix(u16 slice, int *m33, int suspend);
void DRV_DIS_ALGO_Gen_Fake_Fsync(int frame_cnt, int state);
void DRV_DIS_ALGO_Update_Logger(u8 *data, int size, int ch_num, int frame_cnt);
void DRV_DIS_ALGO_Update_Logger_2(u8 *data, int size, int ch_num, int frame_cnt, s8 shift, struct gyro_arg_fifo_info *info);
int DRV_DIS_ALGO_Calc_Initial_Offset(u32 *rsc_st_ptr, int vb_lines, int line_time, u32 shutter, u16 in_h, u16 out_h);
int DRV_DIS_ALGO_Calc_Rsc(int st_ptr, int total_lines, u32 line_time, int slice_cnt);
void DRV_DIS_ALGO_Calc_Lim(int total_lines, u32 slice_cnt, int in_w, int in_h, u16 out_w, u16 out_h);
void DRV_DIS_ALGO_Set_Frame_Rate(u32 frate);
void DRV_DIS_ALGO_Logger_Init(void);
void DRV_DIS_ALGO_Gyro_Param_Init(void);
void DRV_DIS_ALGO_EIS_Param_Init(u32 focal_x, u32 focal_y, int cell_w, int cell_h, u16 sens_num, u16 sens_den, u16 sample_rate);
void DRV_DIS_ALGO_EIS_Param_Runtime_Update(u32 scale_x, u32 scale_y);
void DRV_DIS_ALGO_Var_Init(void);
int DRV_DIS_ALGO_Set_Gyro_Axis(int *matrix);
void DRV_DIS_ALGO_Set_Focal_Length(u32 focal_x, u32 focal_y);

void _DisSysFsHelp(void);
int _DisSysFsSplit(char **argv, char *str, const char *delim);
void _DisSysFsParsingString(char *str, DisSysFsArg_t *arg);
void _DisSysFsLocalPrint(void);
void _DisSysFsPrint(DisSysFsArg_t *arg);
void DisTestStore(DisSysFsArg_t *arg);

int DIS_Simulate_fsync(int offset, u32 cnt, int size, s16 step);
int DIS_Get_SysCurPts(u64 *pu64Pts);
void DIS_Debug_Dump(void);

#endif
