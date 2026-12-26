#ifndef _IPU_RUN_QUEUE_H_
#define _IPU_RUN_QUEUE_H_

struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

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
} MI_IPU_task_rq_t;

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
    MI_S32 s32CancelMode;
} MI_IPU_task_entity_t;

unsigned int IPU_RUN_QUEUE_GetCoreMask(MI_IPU_task_rq_t *pst_task_rq);

int IPU_RUN_QUEUE_UpdateCoreStat(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id, int mask);

void IPU_RUN_QUEUE_DequeueTaskPure(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te);

void IPU_RUN_QUEUE_EnqueueTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te);

void IPU_RUN_QUEUE_DequeueTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te);

int IPU_RUN_QUEUE_WakeUpNextTask(MI_IPU_task_rq_t *pst_task_rq, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, MI_IPU_task_entity_t *pstCurrTask);

int IPU_RUN_QUEUE_WakeUpFirstTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pstCurrTask);

int IPU_RUN_QUEUE_GiveUpTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pstTask);

int IPU_RUN_QUEUE_CalcTaskWeight(int s32TaskPrio);

void IPU_RUN_QUEUE_RecoverCoreStat(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id);

int IPU_RUN_QUEUE_SuspendTaskQueue(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id);

int IPU_RUN_QUEUE_ResumeTaskQueue(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id);

int IPU_RUN_QUEUE_UpdateTaskQueue(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id, int enable);

int IPU_RUN_QUEUE_CheckCoreStat(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id);

int IPU_RUN_QUEUE_CancelTask(MI_IPU_task_rq_t *pst_task_rq, int tgid, int tid, unsigned int u32ChnId, unsigned int *pcore, long long unsigned int *pu64TaskId, int mode);

#endif
