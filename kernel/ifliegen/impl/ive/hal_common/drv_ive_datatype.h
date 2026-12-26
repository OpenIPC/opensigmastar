#ifndef _DRV_IVE_DATATYPE_H_
#define _DRV_IVE_DATATYPE_H_

typedef struct mi_sys_PollFile_s mi_sys_PollFile_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "hal_ive.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_DRV_IVE_STATE_READY = 0,
    E_DRV_IVE_STATE_PROCESSING = 1,
    E_DRV_IVE_STATE_DONE = 2,
    E_DRV_IVE_STATE_SUSPEND = 3,
} DRV_IVE_STATE_e;

typedef enum
{
    E_DRV_IVE_FILE_STATE_READY = 0,
    E_DRV_IVE_FILE_STATE_PROCESSING = 1,
    E_DRV_IVE_FILE_STATE_DONE = 2,
    E_DRV_IVE_FILE_STATE_IN_QUEUE = 3,
} DRV_IVE_FILE_STATE_e;

typedef enum
{
    E_DRV_IVE_TASK_INIT = 0,
    E_DRV_IVE_TASK_SUCCESS = 1,
    E_DRV_IVE_TASK_FAILED = 2,
} DRV_IVE_TASK_RESULT_e;

typedef struct
{
    HAL_IVE_HANDLE hal_handle;
    CamOsAtomic_t dev_state;
    struct CamOsListHead_t request_list;
} DRV_IVE_HANDLE;

typedef struct
{
    void *hMiDev;
    void *pvClk;
    void *pDevNode;
    CamOsAtomic_t bClkEnable;
    u32 u32ClkRate;
    unsigned int irq;
    DRV_IVE_HANDLE drv_handle;
    CamOsWorkQueue work_queue;
    CamOsAtomic_t stWorkCnt;
    CamOsMutex_t mutex;
    CamOsAtomic_t stChnCnt;
} DRV_IVE_DEV_DATA;

typedef struct
{
    DRV_IVE_DEV_DATA *dev_data;
    DRV_IVE_IOC_CONFIG ioc_config;
    DRV_IVE_FILE_STATE_e state;
    DRV_IVE_TASK_RESULT_e eTaskResult;
    CamOsCondition_t wait_queue;
    mi_sys_PollFile_t *pstPollFile;
    u8 bUseMiPoll;
    MI_IVE_HANDLE ive_handle;
} DRV_IVE_FILE_DATA;

typedef struct
{
    struct CamOsListHead_t list;
    DRV_IVE_FILE_DATA *file_data;
} DRV_IVE_REQUEST_DATA;

#endif
