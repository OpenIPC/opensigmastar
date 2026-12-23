#ifndef _MI_IPU_IMPL_H_
#define _MI_IPU_IMPL_H_

#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_common.h"
#include "mi_ipu_internal.h"
#include "ccif_common.h"

struct MI_IPU_InvokeParam_s
{
    unsigned int inputOutputvectorPhyAddr;
    MI_S32 invoke_result;
    MI_U32 channel;
};

typedef struct MI_IPU_InvokeParam_s MI_IPU_InvokeParam_t;

struct MI_IPU_InvokeList_s
{
    struct CamOsListHead_t entry;
    CamOsTsem_t tTsem;
};

typedef struct MI_IPU_InvokeList_s MI_IPU_InvokeList_t;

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
    CamOsTsem_t deviceTsem;
    pid_t pid;
} device_lock_struct;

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
    MI_U32 u32DmaLoadCount;
    MI_U32 u32DmaStoreCount;
} ST_TF_DmaAccessStatistic_t;

typedef struct
{
    ST_TF_TimeStatistics_t stExeTotolTime;
    ST_TF_TimeStatistics_t astTime[200];
    MI_S32 s32TimeStCnt;
    MI_BOOL bForceOnLineMode;
    ST_TF_DmaAccessStatistic_t stDmaStatistic;
} ST_TF_IPUStatisticsMgr_t;

struct MI_IPU_CHN_List_s
{
    struct CamOsListHead_t entry;
    MI_IPU_CHN channel;
};

typedef struct MI_IPU_CHN_List_s MI_IPU_CHN_List_t;

struct MI_IPU_Task_s
{
    struct CamOsListHead_t entry;
    pid_t tgid;
    struct CamOsListHead_t chn_list_head;
    CamOsMutex_t chn_mutex;
};

typedef struct MI_IPU_Task_s MI_IPU_Task_t;

struct MI_IPU_Device_Task_s
{
    MI_S32 tasks;
    struct CamOsListHead_t task_list_head;
    CamOsMutex_t task_mutex;
};

typedef struct MI_IPU_Device_Task_s MI_IPU_Device_Task_t;

struct MI_IPU_LogInstance_s
{
    MI_PHY phy_base;
    void *buf_base;
    void *log_base;
    MI_U32 size;
};

typedef struct MI_IPU_LogInstance_s MI_IPU_LogInstance_t;

MI_S32 MI_IPU_IMPL_DeviceLock(void);

MI_S32 MI_IPU_IMPL_DeviceUnlock(void);

MI_S32 MI_IPU_IMPL_DeviceIsAlive(void);

MI_S32 MI_IPU_IMPL_CreateDeviceRecord(void);

MI_S32 MI_IPU_IMPL_DestroyDeviceRecord(void);

MI_S32 MI_IPU_IMPL_SetFirmwareMem(MI_IPU_FirmwareAttr_t *firmMem);

MI_S32 MI_IPU_IMPL_GetFirmwareMem(MI_IPU_FirmwareAttr_t *firmMem);

MI_S32 MI_IPU_IMPL_InitFirmware(MI_IPU_InitFirmware_t *pstInitFirmwareAttr);

MI_S32 MI_IPU_IMPL_DestroyFirmware(void);

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId);

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId);

MI_S32 MI_IPU_IMPL_CreateChannel(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_DestroyChannel(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *vector);

MI_S32 MI_IPU_IMPL_SetMallocRegion(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_SetIpuParameter(IPU_info_t *info);

MI_S32 MI_IPU_IMPL_GetIpuVersion(MI_IPU_Version_t *pstVersion);

MI_S32 MI_IPU_IMPL_GetIpuMmaName(MI_IPU_MmaName_t *pMmaName);

MI_S32 MI_IPU_IMPL_GetIpuFirmwareInfo(MI_IPU_FirmwareSize_t *pstFirmwareSize);

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer);

int MI_IPU_Scaling_Freq(unsigned int freq_mhz);

MI_S32 MI_IPU_SysFsInit(void);

void MI_IPU_SysFsDeinit(void);

MI_S32 MI_IPU_TrackTaskInit(pid_t tgid);

MI_S32 MI_IPU_TrackTaskExit(pid_t tgid);

MI_S32 MI_IPU_init(void);

MI_S32 MI_IPU_deinit(void);

#endif
