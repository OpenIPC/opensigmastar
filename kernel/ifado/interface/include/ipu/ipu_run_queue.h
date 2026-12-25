#ifndef _INTERFACE_INCLUDE_IPU_IPU_RUN_QUEUE_H_
#define _INTERFACE_INCLUDE_IPU_IPU_RUN_QUEUE_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

#define TASK_PRIO_MIN  -10
#define TASK_PRIO_MAX  40
#define TASK_PRIO_NUM  (TASK_PRIO_MAX - TASK_PRIO_MIN)

#define TASK_STATUS_WAITING     0x01
#define TASK_STATUS_RUNNING     0x02
#define TASK_STATUS_DEAD        0x04
#define TASK_STATUS_CANCELED    0x08
#define TASK_STATUS_CORE_READY  0x10
#define TASK_STATUS_IPU_RUNNING 0x20
#define TASK_STATUS_IPU_DONE    0x40
#define TASK_STATUS_VARIABLE    0x80

#define CANCEL_TASK_NOT_FOUND   -1
#define CANCEL_TASK_OK          0
#define CANCEL_TASK_CORE_READY  1
#define CANCEL_TASK_IPU_RUNNING 2
#define CANCEL_TASK_IPU_DONE    3
#define CANCEL_TASK_VARIABLE    4

#define CORE_STAT_SUSPEND 0x1
#define CORE_STAT_BUSY    0x2
#define CORE_STAT_OFFLINE 0x4

typedef struct
{
    MI_U64 task_cnt;
    MI_S32 s32RunningCnt;
    MI_S32 s32MaxRunningCnt;
    MI_U32 u32CoreMask;
    struct CamOsListHead_t astTaskList[TASK_PRIO_NUM];
    struct CamOsListHead_t *pstFirstEntity;
    MI_S32 s32FirstPrio;
    CamOsSpinlock_t stSpinlock;
    MI_U32 u32SuspendCoreMask;
    MI_U32 u32AliveCore;
} MI_IPU_task_rq;

typedef struct
{
    struct CamOsListHead_t run_node;
    CamOsTsem_t stTsem;
    MI_U32 u32IpuAffinity;
    MI_U32 u32HeavyTask;
    MI_S32 s32Weight;
    MI_S32 s32Status;
    MI_U32 u32YieldCnt;
    MI_U32 u32ChnId;
    MI_U32 u32IpuCore;
    MI_S32 tid;
    MI_S32 tgid;
    CamOsSpinlock_t stSpinLock;
    MI_U64 u64TaskId;
} MI_IPU_task_entity;

unsigned int get_core_mask_of_queue(MI_IPU_task_rq *pst_task_rq);

int update_core_stat_of_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id, int mask);

void dequeue_task_pure(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te);

void enqueue_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te);

void dequeue_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te);

int wake_up_next_task(MI_IPU_task_rq *pst_task_rq, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, MI_IPU_task_entity *pstCurrTask);

int wake_up_first_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pstCurrTask);

int give_up_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pstTask);

int MI_IPU_Calc_Task_Weight(int s32TaskPrio);

void recover_core_stat_of_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id);

int suspend_task_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id);

int resume_task_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id);

int update_task_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id, int enable);

int check_core_stat_of_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id);

int cancel_task(MI_IPU_task_rq *pst_task_rq, int tgid, int tid, unsigned int u32ChnId, unsigned int *pcore, long long unsigned int *pu64TaskId);

#endif
