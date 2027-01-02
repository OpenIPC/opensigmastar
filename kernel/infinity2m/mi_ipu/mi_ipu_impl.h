#ifndef _MI_IPU_IMPL_H_
#define _MI_IPU_IMPL_H_

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "ccif_common.h"
#include "mi_ipu.h"
#include "mi_ipu_internal.h"
#include "mi_sys_debug.h"

typedef struct MI_IPU_InvokeParam_s
{
    unsigned int inputOutputvectorPhyAddr;
    MI_S32 invoke_result;
    MI_U32 channel;
} MI_IPU_InvokeParam_t;

typedef struct MI_IPU_InvokeList_s
{
    struct CamOsListHead_t entry;
    CamOsTsem_t tTsem;
} MI_IPU_InvokeList_t;

typedef struct
{
    MI_U32 channel;
    ccif_package_t *package;
    CamOsMutex_t invoke_mutex;
    struct CamOsListHead_t invoke_tsk_list;
    MI_PHY inputOutputVectorPhyAddr;
    void *inputOutputVectorVirAddr;
} MI_IPU_Channel_t;

typedef struct
{
    MI_U64 u64Start;
    MI_U64 u64End;
    MI_S32 s32DecoderId;
    MI_BOOL bOffline;
    char name[50];
} ST_TF_TimeStatistics_t;

typedef struct
{
    ST_TF_TimeStatistics_t stExeTotolTime;
    ST_TF_TimeStatistics_t astTime[200];
    MI_S32 s32Cnt;
    MI_BOOL bForceOnLineMode;
} ST_TF_TimeStatisticsMgr_t;

extern u32 g_VirtRiuBaseIPU;
extern u32 g_VirtRiuBaseChipTop;
extern MI_BOOL g_bUnitFound;

MI_S32 _Init_RISCV_IPU(MI_IPU_InitFirmware_t *pstFirmwareAttr);

MI_S32 MI_IPU_IMPL_DeviceLock(void *owner);

MI_S32 MI_IPU_IMPL_DeviceUnlock(void *owner);

MI_S32 MI_IPU_IMPL_DeviceIsAlive(void);

MI_S32 MI_IPU_IMPL_CreateDeviceRecord(void);

MI_S32 MI_IPU_IMPL_DestroyDeviceRecord(void);

MI_S32 MI_IPU_IMPL_SetFirmwareMem(MI_IPU_FirmwareAttr_t *firmMem);

MI_S32 MI_IPU_IMPL_GetFirmwareMem(MI_IPU_FirmwareAttr_t *firmMem);

MI_S32 MI_IPU_IMPL_InitFirmware(MI_IPU_InitFirmware_t *stInitFirmwareAttr);

MI_S32 MI_IPU_IMPL_DestroyFirmware(void);

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId);

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId);

MI_S32 MI_IPU_IMPL_CreateChannel(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_DestroyChannel(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *vector);

MI_S32 MI_IPU_IMPL_SetMallocRegion(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_SetIpuParameter(IPU_info_t *info);

MI_S32 MI_IPU_GetTimeStatistic(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_S32 MI_IPU_init(void);

MI_S32 MI_IPU_deinit(void);

#endif
