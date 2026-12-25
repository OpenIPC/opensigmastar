#ifndef _INTERFACE_INCLUDE_IPU_IPU_RUN_QUEUE_H_
#define _INTERFACE_INCLUDE_IPU_IPU_RUN_QUEUE_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct CamOsListHead_t;

typedef struct
{
    MI_U64 task_cnt;
    MI_S32 s32RunningCnt;
    MI_S32 s32MaxRunningCnt;
    MI_U32 u32CoreMask;
    struct CamOsListHead_t astTaskList[50];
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
