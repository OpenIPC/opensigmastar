#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../../interface/include/ipu/run_queue.h"

#define TASK_STATUS_WAITING 0
#define TASK_STATUS_RUNNING 1
#define TASK_STATUS_DEAD    2

#define CORE_STAT_SUSPEND 0x1
#define CORE_STAT_BUSY    0x2
#define CORE_STAT_OFFLINE 0x4

static inline int weight_before(MI_IPU_task_entity *a, MI_IPU_task_entity *b)
{
    return (a->s32Weight - b->s32Weight) < 0;
}

static void __enqueue_entity(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    struct rb_node **   link   = &pst_task_rq->tasks_root.rb_node;
    struct rb_node *    parent = NULL;
    MI_IPU_task_entity *entry;
    int                 leftmost = 1;

    while (*link)
    {
        parent = *link;
        entry  = rb_entry(parent, MI_IPU_task_entity, run_node);
        if (weight_before(pst_te, entry))
        {
            link = &parent->rb_left;
        }
        else
        {
            link     = &parent->rb_right;
            leftmost = 0;
        }
    }

    if (leftmost)
    {
        pst_task_rq->rb_leftmost = &pst_te->run_node;
    }

    rb_link_node(&pst_te->run_node, parent, link);
    rb_insert_color(&pst_te->run_node, &pst_task_rq->tasks_root);
    pst_task_rq->task_cnt++;
}

static inline void __dequeue_entity(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    if (pst_task_rq->rb_leftmost == &pst_te->run_node)
    {
        struct rb_node *next_node;

        next_node                = rb_next(&pst_te->run_node);
        pst_task_rq->rb_leftmost = next_node;
    }

    rb_erase(&pst_te->run_node, &pst_task_rq->tasks_root);
    pst_task_rq->task_cnt--;
}

static inline MI_IPU_task_entity *__pick_first_entity(MI_IPU_task_rq *pst_task_rq)
{
    struct rb_node *left = pst_task_rq->rb_leftmost;

    if (!left)
    {
        return NULL;
    }

    return rb_entry(left, MI_IPU_task_entity, run_node);
}

static inline MI_IPU_task_entity *__pick_next_entity(MI_IPU_task_rq *pst_task_rq, MI_IPU_task_entity *pst_te)
{
    struct rb_node *next = rb_next(&pst_te->run_node);

    if (!next)
    {
        return NULL;
    }

    return rb_entry(next, MI_IPU_task_entity, run_node);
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
    task              = get_first_task(pst_task_rq);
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

static inline int _right_task(MI_IPU_task_entity *task, unsigned int u32CurrDevId, unsigned int u32AllowHeavyTask, int *pavailable_core)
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
    int                 available_core = 0;
    int                 cond;
    MI_IPU_task_entity *next_task = NULL;

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstCurrTask)
    {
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

    if (!next_task && pstCurrTask)
    {
        pstCurrTask->s32Status = TASK_STATUS_RUNNING;
        pst_task_rq->s32RunningCnt++;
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

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstCurrTask)
    {
        pstCurrTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
    }

    first_task = get_first_task(pst_task_rq);
    if (!first_task && pstCurrTask)
    {
        pstCurrTask->s32Status = TASK_STATUS_RUNNING;
        pst_task_rq->s32RunningCnt++;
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
    else if (pstTask->s32Status == TASK_STATUS_RUNNING)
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

    CamOsSpinLock(&pst_task_rq->stSpinlock);
    if (pstTask->s32Status == TASK_STATUS_RUNNING)
    {
        pstTask->s32Status = TASK_STATUS_WAITING;
        pst_task_rq->s32RunningCnt--;
        giveup = 0;
    }
    CamOsSpinUnlock(&pst_task_rq->stSpinlock);

    return giveup;
}

int MI_IPU_Calc_Task_Weight(int s32TaskPrio)
{
    return s32TaskPrio * 1024;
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
    int                 ret        = 0;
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
