#ifndef _IMPL_LDC_MI_LDC_PASS_H_
#define _IMPL_LDC_MI_LDC_PASS_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_datatype.h"

struct MI_LDC_PASS_BlkTask_s
{
    void *pstBin;
    void *pstBinHead;
    void *pstBlkCfg;
    MI_U32 u32NumRuns;
    MI_U32 u32BlockIndex;
    union
    {
        struct
        {
            void *pVirTableX;
            void *pVirTableY;
            void *pVirTableWeight;
        } LutTask;
        struct
        {
            MI_PHY phyTBlBaseAddr;
        } OtTask;
        struct
        {
            MI_S32 *ps32Matrix;
        } EisTask;
    };
    MHAL_CMDQ_CmdqInterface_t *pCmdqIntf;
    MI_SYS_FrameData_t *pstInputFrame;
    MI_SYS_FrameData_t *pstOutputFrame;
};

typedef struct MI_LDC_PASS_BlkTask_s MI_LDC_PASS_BlkTask_t;

typedef enum
{
    E_MI_LDC_ROTATION_OFF = 0,
    E_MI_LDC_ROTATION_90 = 1,
    E_MI_LDC_ROTATION_180 = 2,
    E_MI_LDC_ROTATION_270 = 3,
    E_MI_LDC_MIRROR = 4,
    E_MI_LDC_FLIP = 5,
    E_MI_LDC_ROTATION_90_MIRROR = 6,
    E_MI_LDC_ROTATION_270_MIRROR = 7,
    E_MI_LDC_ROTATION_TYPE = 8,
} MI_LDC_RotationType_e;

struct MI_LDC_PASS_ChnParam_s
{
    MI_LDC_IMPL_MapMode_e eMapMode;
    MI_LDC_RotationType_e eRotType;
    MI_SYS_WindowRect_t stInputRect;
};

typedef struct MI_LDC_PASS_ChnParam_s MI_LDC_PASS_ChnParam_t;

extern mi_sys_DevPassOpsInfo_t g_astDevPassOps[2];

MI_S32 MI_LDC_PASS_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_PASS_ChnParam_t *pstChnParam);

#endif
