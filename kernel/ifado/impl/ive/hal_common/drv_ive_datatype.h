#ifndef _IMPL_IVE_HAL_COMMON_DRV_IVE_DATATYPE_H_
#define _IMPL_IVE_HAL_COMMON_DRV_IVE_DATATYPE_H_

#include "../../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "ifado/hal_ive.h"

struct CamOsListHead_t;

typedef enum
{
    IVE_DRV_STATE_READY = 0,
    IVE_DRV_STATE_PROCESSING = 1,
    IVE_DRV_STATE_DONE = 2,
    IVE_DRV_STATE_SUSPEND = 3,
} IVE_DRV_STATE;

typedef enum
{
    IVE_FILE_STATE_READY = 0,
    IVE_FILE_STATE_PROCESSING = 1,
    IVE_FILE_STATE_DONE = 2,
    IVE_FILE_STATE_IN_QUEUE = 3,
} IVE_FILE_STATE;

typedef enum
{
    E_IVE_TASK_INIT = 0,
    E_IVE_TASK_SUCCESS = 1,
    E_IVE_TASK_FAILED = 2,
} E_IVE_TASK_RESULT;

typedef struct
{
    ive_hal_handle hal_handle;
    CamOsAtomic_t dev_state;
    IVE_IOC_TASK_PRIORITY_E eDrvPriority;
    struct CamOsListHead_t request_list[2];
} ive_drv_handle;

typedef struct
{
    void *hMiDev;
    void *pvClk;
    void *pDevNode;
    CamOsAtomic_t bClkEnable;
    u32 u32ClkRate;
    unsigned int irq;
    ive_drv_handle drv_handle;
    CamOsWorkQueue work_queue;
    CamOsMutex_t mutex;
    CamOsAtomic_t stChnCnt;
} ive_dev_data;

typedef struct
{
    ive_dev_data *dev_data;
    ive_ioc_config ioc_config;
    IVE_FILE_STATE state;
    E_IVE_TASK_RESULT eTaskResult;
    CamOsCondition_t wait_queue;
    MI_COMMON_PollFile_t *pstPollFile;
    u8 bUseMiPoll;
} ive_file_data;

typedef struct
{
    struct CamOsListHead_t list;
    ive_file_data *file_data;
} ive_request_data;

#endif
