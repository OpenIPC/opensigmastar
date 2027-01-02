#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../include/ipu_run_queue.h"

#define TASK_LIST(rq, weight) (&(rq)->astTaskList[(weight) - TASK_PRIO_MIN])

static void __enqueue_entity(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    MI_S32 s32Weight = pst_te->s32Weight;

    CAM_OS_LIST_ADD_TAIL(&pst_te->run_node, TASK_LIST(pst_task_rq, s32Weight));
    if (s32Weight < pst_task_rq->s32FirstPrio)
    {
        pst_task_rq->pstFirstEntity = &pst_te->run_node;
        pst_task_rq->s32FirstPrio = s32Weight;
    }
    pst_task_rq->task_cnt++;
}

static void __dequeue_entity(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    u32 v0;
    struct CamOsListHead_t *pCVar1;
    MI_IPU_task_entity *pMVar2;
    struct CamOsListHead_t **ppCVar3;
    int iVar4;
    int iVar5;
    int iVar6;

    iVar4 = pst_te->s32Weight;
    CAM_OS_LIST_DEL(&pst_te->run_node);
    iVar6 = (int)pst_task_rq->task_cnt;
    iVar5 = iVar6 + -1;
    pMVar2 = (MI_IPU_task_entity *)pst_task_rq->pstFirstEntity;
    iVar6 = *(int *)((int)&pst_task_rq->task_cnt + 4) + -1 + (u32)(iVar6 != 0);
    *(int *)&pst_task_rq->task_cnt = iVar5;
    *(int *)((int)&pst_task_rq->task_cnt + 4) = iVar6;
    if (pst_te == pMVar2)
    {
        if (iVar5 == 0 && iVar6 == 0)
        {
            pst_task_rq->pstFirstEntity = NULL;
            pst_task_rq->s32FirstPrio = 0x28;
        }
        else
        {
            ppCVar3 = &pst_task_rq->astTaskList[iVar4 + -3].pPrev;
            while (pCVar1 = ((struct CamOsListHead_t *)(ppCVar3 + 0x19))->pNext, pCVar1 == (struct CamOsListHead_t *)(ppCVar3 + 0x19))
            {
                iVar4 = iVar4 + 1;
                ppCVar3 = ppCVar3 + 2;
                if (0x27 < iVar4)
                {
                    pst_task_rq->pstFirstEntity = NULL;
                    pst_task_rq->s32FirstPrio = 0x28;
                    v0 = CamOsThreadGetID();
                    CamOsPrintf("[%d]Error: do not find next task, current task:0x%lx, priority:%d\n",v0, (u32)pst_te,pst_te->s32Weight);
                    return;
                }
            }
            pst_task_rq->pstFirstEntity = pCVar1;
            pst_task_rq->s32FirstPrio = iVar4;
        }
    }
}

static MI_IPU_task_entity *__pick_first_entity(MI_IPU_task_rq *pst_task_rq)
{
    return (MI_IPU_task_entity *)pst_task_rq->pstFirstEntity;
}

static MI_IPU_task_entity *__pick_next_entity(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    MI_S32 s32Weight = pst_te->s32Weight;
    struct CamOsListHead_t *pstList;

    if (pst_task_rq->task_cnt < 2)
        return NULL;

    if (pst_te->run_node.pNext != TASK_LIST(pst_task_rq, s32Weight))
        return (MI_IPU_task_entity *)pst_te->run_node.pNext;

    for (s32Weight++; s32Weight < TASK_PRIO_MAX; s32Weight++)
    {
        pstList = TASK_LIST(pst_task_rq, s32Weight);
        if (pstList->pNext != pstList)
            return (MI_IPU_task_entity *)pstList->pNext;
    }

    return NULL;
}

unsigned int get_core_mask_of_queue(MI_IPU_task_rq *pst_task_rq)
{
    unsigned int core_mask;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    core_mask = pst_task_rq->u32CoreMask;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return core_mask;
}

int update_core_stat_of_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id, int mask)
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
        if (pst_task_rq->u32SuspendCoreMask & (1 << dev_id))
        {
            ret |= CORE_STAT_SUSPEND;
        }
        if (!(pst_task_rq->u32AliveCore & (1 << dev_id)))
        {
            ret |= CORE_STAT_OFFLINE;
        }
        pst_task_rq->u32CoreMask &= ~(1 << dev_id);
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return ret;
}

void enqueue_task_pure(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    CamOsSpinLock(&pst_task_rq->stSpinlock);
    __enqueue_entity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_WAITING;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
}

void dequeue_task_pure(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    CamOsSpinLock(&pst_task_rq->stSpinlock);
    __dequeue_entity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_DEAD;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
}

static MI_IPU_task_entity *get_first_task(MI_IPU_task_rq *pst_task_rq)
{
    MI_IPU_task_entity *task = NULL;

    if (pst_task_rq->s32RunningCnt >= pst_task_rq->s32MaxRunningCnt)
    {
        return NULL;
    }

    for (task = __pick_first_entity(pst_task_rq); task; task = __pick_next_entity(pst_task_rq, task))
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

void enqueue_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    MI_IPU_task_entity *task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    __enqueue_entity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_WAITING;
    task = get_first_task(pst_task_rq);
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (task)
    {
        CamOsTsemUp(&task->stTsem);
    }
}

void dequeue_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    MI_IPU_task_entity *first_task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    __dequeue_entity(pst_task_rq, pst_te);
    pst_te->s32Status = TASK_STATUS_DEAD;
    pst_task_rq->s32RunningCnt--;
    first_task = get_first_task(pst_task_rq);
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (first_task)
    {
        CamOsTsemUp(&first_task->stTsem);
    }
}

static int _right_task(MI_IPU_task_entity *task, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, int *pavailable_core)
{
    int cond0, cond1, cond2;

    *pavailable_core = task->u32IpuAffinity & ~(1 << u32CurrDevId);

    cond0 = *pavailable_core != 0;
    cond1 = u32AllowHeavyTask || !task->u32HeavyTask;
    cond2 = task->s32Status == TASK_STATUS_WAITING;

    return cond0 && cond1 && cond2;
}

int wake_up_next_task(MI_IPU_task_rq *pst_task_rq, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, MI_IPU_task_entity *pstCurrTask)
{
    int available_core = 0;
    int cond;
    int status = 0;
    MI_IPU_task_entity *next_task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstCurrTask)
    {
        status = pstCurrTask->s32Status;
        pstCurrTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
    }

    if (pst_task_rq->s32RunningCnt < pst_task_rq->s32MaxRunningCnt)
    {
        for (next_task = __pick_first_entity(pst_task_rq); next_task; next_task = __pick_next_entity(pst_task_rq, next_task))
        {
            cond = _right_task(next_task, u32CurrDevId, u32AllowHeavyTask, &available_core);
            if (cond && (available_core & ~pst_task_rq->u32CoreMask))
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

int wake_up_first_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pstCurrTask)
{
    MI_IPU_task_entity *first_task = NULL;
    int status = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstCurrTask)
    {
        status = pstCurrTask->s32Status;
        pstCurrTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
    }

    first_task = get_first_task(pst_task_rq);
    if (pstCurrTask)
    {
        if (first_task == NULL)
        {
            pstCurrTask->s32Status = status;
            pst_task_rq->s32RunningCnt++;
        }
        else if (first_task == pstCurrTask)
        {
            pstCurrTask->s32Status = status;
            first_task = NULL;
        }
        else if (status == TASK_STATUS_CANCELED)
        {
            pst_task_rq->s32RunningCnt++;
            pstCurrTask->s32Status = TASK_STATUS_CANCELED;
            CamOsTsemUp(&pstCurrTask->stTsem);
        }
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (first_task)
    {
        CamOsTsemUp(&first_task->stTsem);
        return 0;
    }

    return -1;
}

int wake_up_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pstTask)
{
    int wake = 0;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstTask->s32Status == TASK_STATUS_WAITING)
    {
        if (pst_task_rq->s32RunningCnt < pst_task_rq->s32MaxRunningCnt)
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

int give_up_task(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pstTask)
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

int MI_IPU_Calc_Task_Weight(int s32TaskPrio)
{
    return s32TaskPrio;
}

void recover_core_stat_of_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id)
{
    CamOsSpinLock(&pst_task_rq->stSpinlock);
    pst_task_rq->u32CoreMask &= ~(1 << dev_id);
    pst_task_rq->s32RunningCnt--;
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);
}

int suspend_task_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id)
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

int resume_task_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id)
{
    int ret = 0;
    MI_IPU_task_entity *first_task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pst_task_rq->u32SuspendCoreMask & (1 << dev_id))
    {
        pst_task_rq->u32SuspendCoreMask &= ~(1 << dev_id);
        pst_task_rq->s32MaxRunningCnt++;
        first_task = get_first_task(pst_task_rq);
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (first_task)
    {
        CamOsTsemUp(&first_task->stTsem);
    }

    return ret;
}

int update_task_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id, int enable)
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

int check_core_stat_of_queue(MI_IPU_task_rq *pst_task_rq, unsigned int dev_id)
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

int cancel_task(MI_IPU_task_rq *pst_task_rq, int tgid, int tid, unsigned int u32ChnId, unsigned int *pcore, long long unsigned int *pu64TaskId)
{
    int ret = CANCEL_TASK_NOT_FOUND;
    int wake = 0;
    MI_IPU_task_entity *task;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    for (task = __pick_first_entity(pst_task_rq); task; task = __pick_next_entity(pst_task_rq, task))
    {
        if (task->tgid == tgid && task->tid == tid && task->u32ChnId == u32ChnId)
            break;
    }

    if (task)
    {
        CamOsSpinLock(&task->stSpinLock);
        if (task->s32Status & TASK_STATUS_RUNNING)
        {
            if (task->s32Status & TASK_STATUS_CORE_READY)
            {
                ret = (task->s32Status & TASK_STATUS_VARIABLE) ? CANCEL_TASK_VARIABLE : CANCEL_TASK_CORE_READY;
                *pcore = task->u32IpuCore;
            }
            else if (task->s32Status & TASK_STATUS_IPU_RUNNING)
            {
                ret = CANCEL_TASK_IPU_RUNNING;
                *pcore = task->u32IpuCore;
                *pu64TaskId = task->u64TaskId;
            }
            else if (task->s32Status & TASK_STATUS_IPU_DONE)
            {
                ret = CANCEL_TASK_IPU_DONE;
            }
            else
            {
                ret = CANCEL_TASK_OK;
            }
            task->s32Status = TASK_STATUS_CANCELED;
        }
        else if (task->s32Status == TASK_STATUS_WAITING)
        {
            task->s32Status = TASK_STATUS_CANCELED;
            pst_task_rq->s32RunningCnt++;
            ret = CANCEL_TASK_OK;
            wake = 1;
        }
        else if (task->s32Status == TASK_STATUS_CANCELED)
        {
            ret = CANCEL_TASK_OK;
        }
        CamOsSpinUnlock(&task->stSpinLock);
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    if (wake)
        CamOsTsemUp(&task->stTsem);

    return ret;
}
