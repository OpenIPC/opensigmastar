#ifndef _IMPL_LDC_MI_LDC_PASS_H_
#define _IMPL_LDC_MI_LDC_PASS_H_

#include "sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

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

typedef enum
{
    E_MI_LDC_MAP_TYPE_MAPXY = 0,
    E_MI_LDC_MAP_TYPE_MAPX = 1,
} MI_LDC_PASS_MapMode_e;

struct MI_LDC_PASS_ChnParam_s
{
    MI_LDC_PASS_MapMode_e eMapMode;
    MI_LDC_RotationType_e eRotType;
    MI_SYS_WindowRect_t stInputRect;
    MI_U32 u32ViewIndex;
};

typedef struct MI_LDC_PASS_ChnParam_s MI_LDC_PASS_ChnParam_t;

extern mi_sys_DevPassOpsInfo_t g_astDevPassOps[3];

void MI_LDC_PASS_DealWithOuputPortSideBandMsg(void *pChnInfo, MI_U32 u32PassId);
MI_S32 MI_LDC_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8PassId, MI_U8 *pu8PortId, void *pUsrData);
MI_S32 MI_LDC_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8PassId, MI_U8 *pu8PortId, void *pUsrData);

#endif
