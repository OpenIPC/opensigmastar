#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "ipu_run_queue.h"
#include "mi_module_define.h"
#include "ipu_macros.h"

static void _IPU_RUN_QUEUE_EnqueueEntity(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    int prio = pst_te->s32Weight;
    int pos  = prio - TASK_PRIO_MIN;

    if (pos < 0 || pos >= TASK_PRIO_NUM)
    {
        return;
    }
    CAM_OS_LIST_ADD_TAIL(&pst_te->run_node, &pst_task_rq->astTaskList[pos]);
    if (prio < pst_task_rq->s32FirstPrio)
    {
        pst_task_rq->pstFirstEntity = &pst_te->run_node;
        pst_task_rq->s32FirstPrio   = prio;
    }
    pst_task_rq->task_cnt++;
}

static void _IPU_RUN_QUEUE_DequeueEntity(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    int prio = pst_te->s32Weight;
    int pos  = prio - TASK_PRIO_MIN;

    if (pos < 0 || pos >= TASK_PRIO_NUM)
    {
        return;
    }
    CAM_OS_LIST_DEL(&pst_te->run_node);
    pst_task_rq->task_cnt--;
    if (&pst_te->run_node == pst_task_rq->pstFirstEntity)
    {
        if (pst_task_rq->task_cnt)
        {
            do
            {
                if (!CAM_OS_LIST_EMPTY(&pst_task_rq->astTaskList[pos]))
                {
                    pst_task_rq->s32FirstPrio   = prio;
                    pst_task_rq->pstFirstEntity = pst_task_rq->astTaskList[pos].pNext;
                    return;
                }
                prio++;
                pos++;
            } while (prio < TASK_PRIO_MAX);
            pst_task_rq->s32FirstPrio   = TASK_PRIO_MAX;
            pst_task_rq->pstFirstEntity = NULL;
            CamOsPrintf("[%d]Error: do not find next task, current task:0x%lx, priority:%d\n", CamOsThreadGetID(), (unsigned long)pst_te, pst_te->s32Weight);
        }
        else
        {
            pst_task_rq->s32FirstPrio   = TASK_PRIO_MAX;
            pst_task_rq->pstFirstEntity = NULL;
        }
    }
}

static MI_IPU_task_entity_t *_IPU_RUN_QUEUE_PickFirstEntity(MI_IPU_task_rq_t *pst_task_rq)
{
    struct CamOsListHead_t *pstFirstEntity = pst_task_rq->pstFirstEntity;

    if (!pstFirstEntity)
    {
        return NULL;
    }
    return CAM_OS_LIST_ENTRY(pstFirstEntity, MI_IPU_task_entity_t, run_node);
}

static MI_IPU_task_entity_t *_IPU_RUN_QUEUE_PickNextEntity(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    int prio, pos;

    if (pst_task_rq->task_cnt < 2)
    {
        return NULL;
    }
    prio = pst_te->s32Weight;
    pos  = prio - TASK_PRIO_MIN;
    if (pos < 0 || pos >= TASK_PRIO_NUM)
    {
        return NULL;
    }
    if (pst_te->run_node.pNext != &pst_task_rq->astTaskList[pos])
    {
        return CAM_OS_LIST_ENTRY(pst_te->run_node.pNext, MI_IPU_task_entity_t, run_node);
    }
    for (pos++; pos < TASK_PRIO_NUM; pos++)
    {
        if (!CAM_OS_LIST_EMPTY(&pst_task_rq->astTaskList[pos]))
        {
            return CAM_OS_LIST_ENTRY(pst_task_rq->astTaskList[pos].pNext, MI_IPU_task_entity_t, run_node);
        }
    }
    return NULL;
}

unsigned int IPU_RUN_QUEUE_GetCoreMask(MI_IPU_task_rq_t *pst_task_rq)
{
    unsigned int coreMask;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    coreMask = pst_task_rq->u32CoreMask;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return coreMask;
}

int IPU_RUN_QUEUE_UpdateCoreStat(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id, int mask)
{
    int ret = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (mask == 1)
    {
        if (pst_task_rq->u32SuspendCoreMask & (1 << dev_id))
        {
            ret = CORE_STAT_SUSPEND;
        }
        else
        {
            pst_task_rq->u32CoreMask |= 1 << dev_id;
        }
    }
    else
    {
        pst_task_rq->u32CoreMask &= ~(1 << dev_id);
        if (pst_task_rq->u32SuspendCoreMask & (1 << dev_id))
        {
            ret |= CORE_STAT_SUSPEND;
        }
        if (!(pst_task_rq->u32AliveCore & (1 << dev_id)))
        {
            ret |= CORE_STAT_OFFLINE;
        }
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return ret;
}

void IPU_RUN_QUEUE_EnqueueTaskPure(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    CamOsSpinLock(&pst_task_rq->stSpinlock);
    _IPU_RUN_QUEUE_EnqueueEntity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_WAITING;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
}

void IPU_RUN_QUEUE_DequeueTaskPure(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    CamOsSpinLock(&pst_task_rq->stSpinlock);
    _IPU_RUN_QUEUE_DequeueEntity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_DEAD;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
}

static MI_IPU_task_entity_t *_IPU_RUN_QUEUE_GetFirstTask(MI_IPU_task_rq_t *pst_task_rq)
{
    MI_IPU_task_entity_t *task = NULL;

    if (pst_task_rq->s32MaxRunningCnt <= pst_task_rq->s32RunningCnt)
    {
        return NULL;
    }

    for (task = _IPU_RUN_QUEUE_PickFirstEntity(pst_task_rq); task; task = _IPU_RUN_QUEUE_PickNextEntity(pst_task_rq, task))
    {
        if (task->s32Status == TASK_STATUS_WAITING && (task->u32IpuAffinity & ~pst_task_rq->u32CoreMask))
        {
            task->s32Status = TASK_STATUS_RUNNING;
            pst_task_rq->s32RunningCnt++;
            return task;
        }
    }

    return NULL;
}

void IPU_RUN_QUEUE_EnqueueTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    MI_IPU_task_entity_t *task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    _IPU_RUN_QUEUE_EnqueueEntity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_WAITING;
    task = _IPU_RUN_QUEUE_GetFirstTask(pst_task_rq);
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (task)
    {
        CamOsTsemUp(&task->stTsem);
    }
}

void IPU_RUN_QUEUE_DequeueTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pst_te)
{
    MI_IPU_task_entity_t *pstFirstTask = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    _IPU_RUN_QUEUE_DequeueEntity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_DEAD;
    pst_task_rq->s32RunningCnt--;
    pstFirstTask = _IPU_RUN_QUEUE_GetFirstTask(pst_task_rq);
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (pstFirstTask)
    {
        CamOsTsemUp(&pstFirstTask->stTsem);
    }
}

static int _IPU_RUN_QUEUE_RightTask(MI_IPU_task_entity_t *task, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, int *pavailable_core)
{
    int cond0, cond1, cond2;

    *pavailable_core = task->u32IpuAffinity & ~(1 << u32CurrDevId);

    cond0 = *pavailable_core != 0;
    cond1 = u32AllowHeavyTask || !task->u32HeavyTask;
    cond2 = task->s32Status == TASK_STATUS_WAITING;

    return cond0 && cond1 && cond2;
}

int IPU_RUN_QUEUE_WakeUpNextTask(MI_IPU_task_rq_t *pst_task_rq, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, MI_IPU_task_entity_t *pstCurrTask)
{
    int availableCore = 0;
    int cond;
    int status = 0;
    MI_IPU_task_entity_t *next_task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstCurrTask)
    {
        status = pstCurrTask->s32Status;
        pstCurrTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
    }

    if (pst_task_rq->s32MaxRunningCnt > pst_task_rq->s32RunningCnt)
    {
        for (next_task = _IPU_RUN_QUEUE_PickFirstEntity(pst_task_rq); next_task; next_task = _IPU_RUN_QUEUE_PickNextEntity(pst_task_rq, next_task))
        {
            cond = _IPU_RUN_QUEUE_RightTask(next_task, u32CurrDevId, u32AllowHeavyTask, &availableCore);
            if (cond && (availableCore & ~pst_task_rq->u32CoreMask))
            {
                next_task->s32Status = TASK_STATUS_RUNNING;
                pst_task_rq->s32RunningCnt++;
                break;
            }
        }
    }

    if (pstCurrTask)
    {
        if (next_task == NULL)
        {
            pstCurrTask->s32Status = status;
            pst_task_rq->s32RunningCnt++;
        }
        else if (next_task == pstCurrTask)
        {
            pstCurrTask->s32Status = status;
            next_task = NULL;
        }
        else if (status == TASK_STATUS_CANCELED)
        {
            pst_task_rq->s32RunningCnt++;
            pstCurrTask->s32Status = TASK_STATUS_CANCELED;
            CamOsTsemUp(&pstCurrTask->stTsem);
        }
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (next_task)
    {
        CamOsTsemUp(&next_task->stTsem);
        return 0;
    }

    return -1;
}

int IPU_RUN_QUEUE_WakeUpFirstTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pstCurrTask)
{
    MI_IPU_task_entity_t *pstFirstTask = NULL;
    int status = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstCurrTask)
    {
        status = pstCurrTask->s32Status;
        pstCurrTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
    }

    pstFirstTask = _IPU_RUN_QUEUE_GetFirstTask(pst_task_rq);
    if (pstFirstTask == NULL && pstCurrTask)
    {
        pstCurrTask->s32Status = status;
        pst_task_rq->s32RunningCnt++;
    }
    else if (pstCurrTask)
    {
        if (pstCurrTask == pstFirstTask)
        {
            pstCurrTask->s32Status = status;
            pstFirstTask = NULL;
        }
        else if (status == TASK_STATUS_CANCELED)
        {
            pst_task_rq->s32RunningCnt++;
            pstCurrTask->s32Status = TASK_STATUS_CANCELED;
            CamOsTsemUp(&pstCurrTask->stTsem);
        }
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (pstFirstTask)
    {
        CamOsTsemUp(&pstFirstTask->stTsem);
        return 0;
    }

    return -1;
}

int IPU_RUN_QUEUE_WakeUpTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pstTask)
{
    int wake = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstTask->s32Status == TASK_STATUS_WAITING)
    {
        if (pst_task_rq->s32MaxRunningCnt > pst_task_rq->s32RunningCnt)
        {
            pstTask->s32Status = TASK_STATUS_RUNNING;
            pst_task_rq->s32RunningCnt++;
            wake = 1;
        }
    }
    else if ((pstTask->s32Status & TASK_STATUS_RUNNING) || pstTask->s32Status == TASK_STATUS_CANCELED)
    {
        wake = 1;
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (wake)
    {
        CamOsTsemUp(&pstTask->stTsem);
        return 0;
    }

    return -1;
}

int IPU_RUN_QUEUE_GiveUpTask(MI_IPU_task_rq_t *pst_task_rq, MI_IPU_task_entity_t *pstTask)
{
    int giveup = -1;
    int wake = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstTask->s32Status & TASK_STATUS_RUNNING)
    {
        pstTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
        giveup = 0;
    }
    else if (pstTask->s32Status == TASK_STATUS_CANCELED)
    {
        wake = 1;
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (wake)
        CamOsTsemUp(&pstTask->stTsem);

    return giveup;
}

int IPU_RUN_QUEUE_CalcTaskWeight(int s32TaskPrio)
{
    return s32TaskPrio;
}

void IPU_RUN_QUEUE_RecoverCoreStat(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id)
{
    CamOsSpinLock(&pst_task_rq->stSpinlock);
    pst_task_rq->u32CoreMask &= ~(1 << dev_id);
    pst_task_rq->s32RunningCnt--;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
}

int IPU_RUN_QUEUE_SuspendTaskQueue(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id)
{
    int ret = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (!(pst_task_rq->u32SuspendCoreMask & (1 << dev_id)))
    {
        pst_task_rq->u32SuspendCoreMask |= 1 << dev_id;
        if (pst_task_rq->u32CoreMask & (1 << dev_id))
        {
            ret = CORE_STAT_BUSY;
        }
        pst_task_rq->s32MaxRunningCnt--;
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return ret;
}

int IPU_RUN_QUEUE_ResumeTaskQueue(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id)
{
    int ret = 0;
    MI_IPU_task_entity_t *pstFirstTask = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pst_task_rq->u32SuspendCoreMask & (1 << dev_id))
    {
        pst_task_rq->u32SuspendCoreMask &= ~(1 << dev_id);
        pst_task_rq->s32MaxRunningCnt++;
        pstFirstTask = _IPU_RUN_QUEUE_GetFirstTask(pst_task_rq);
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (pstFirstTask)
    {
        CamOsTsemUp(&pstFirstTask->stTsem);
    }

    return ret;
}

int IPU_RUN_QUEUE_UpdateTaskQueue(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id, int enable)
{
    int ret = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (enable)
    {
        if (!(pst_task_rq->u32AliveCore & (1 << dev_id)))
        {
            pst_task_rq->u32AliveCore |= 1 << dev_id;
            pst_task_rq->s32MaxRunningCnt++;
        }
    }
    else
    {
        if (pst_task_rq->u32AliveCore & (1 << dev_id))
        {
            pst_task_rq->u32AliveCore &= ~(1 << dev_id);
            pst_task_rq->s32MaxRunningCnt--;
            if (pst_task_rq->u32CoreMask & (1 << dev_id))
            {
                ret = CORE_STAT_BUSY;
            }
        }
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return ret;
}

int IPU_RUN_QUEUE_CheckCoreStat(MI_IPU_task_rq_t *pst_task_rq, unsigned int dev_id)
{
    int ret = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pst_task_rq->u32SuspendCoreMask & (1 << dev_id))
    {
        ret |= CORE_STAT_SUSPEND;
    }
    if (!(pst_task_rq->u32AliveCore & (1 << dev_id)))
    {
        ret |= CORE_STAT_OFFLINE;
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return ret;
}

int IPU_RUN_QUEUE_CancelTask(MI_IPU_task_rq_t *pst_task_rq, int tgid, int tid, unsigned int u32ChnId, unsigned int *pcore, long long unsigned int *pu64TaskId, int mode)
{
    int                   runnable = 0, status, cond;
    int                   eCancelStatus = CANCEL_TASK_NOT_FOUND;
    MI_IPU_task_entity_t *task;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    task = _IPU_RUN_QUEUE_PickFirstEntity(pst_task_rq);
    while (task)
    {
        if (mode & 1)
            cond = task->tgid == tgid && task->tid == tid && task->u32ChnId == u32ChnId;
        else
            cond = task->tid == tid && task->u32ChnId == u32ChnId;
        if (cond)
        {
            CamOsSpinLock(&task->stSpinLock);
            status = task->s32Status;
            if (status & TASK_STATUS_RUNNING)
            {
                if (status & TASK_STATUS_CORE_READY)
                {
                    eCancelStatus = (status & TASK_STATUS_VARIABLE) ? CANCEL_TASK_VARIABLE : CANCEL_TASK_CORE_READY;
                    *pcore        = task->u32IpuCore;
                }
                else if (status & TASK_STATUS_IPU_RUNNING)
                {
                    eCancelStatus = CANCEL_TASK_IPU_RUNNING;
                    *pcore        = task->u32IpuCore;
                    *pu64TaskId   = task->u64TaskId;
                }
                else if (status & TASK_STATUS_IPU_DONE)
                {
                    eCancelStatus = CANCEL_TASK_IPU_DONE;
                }
                else
                {
                    eCancelStatus = CANCEL_TASK_OK;
                }
                task->s32CancelMode = mode;
                task->s32Status     = TASK_STATUS_CANCELED;
            }
            else if (status == TASK_STATUS_WAITING)
            {
                task->s32CancelMode = mode;
                task->s32Status     = TASK_STATUS_CANCELED;
                pst_task_rq->s32RunningCnt++;
                eCancelStatus = CANCEL_TASK_OK;
                runnable      = 1;
            }
            else if (status == TASK_STATUS_CANCELED)
            {
                eCancelStatus = CANCEL_TASK_OK;
            }
            CamOsSpinUnlock(&task->stSpinLock);
            break;
        }
        task = _IPU_RUN_QUEUE_PickNextEntity(pst_task_rq, task);
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
    if (runnable)
    {
        CamOsTsemUp(&task->stTsem);
    }
    return eCancelStatus;
}
