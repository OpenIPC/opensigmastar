#ifndef _CHIP_COMMON_VCODEC_HAL_M6_JPE_SSTAR_V2_INC_HAL_JPE_DEFS_H_
#define _CHIP_COMMON_VCODEC_HAL_M6_JPE_SSTAR_V2_INC_HAL_JPE_DEFS_H_


struct JpeQueueListHead_t
{
    struct JpeQueueListHead_t *pNext;
    struct JpeQueueListHead_t *pPrev;
};

static inline void _JPE_QUEUE_LIST_DEL(struct JpeQueueListHead_t *pPrev, struct JpeQueueListHead_t *pNext)
{
    pNext->pPrev = pPrev;
    pPrev->pNext = pNext;
}

static inline void JPE_QUEUE_LIST_DEL(struct JpeQueueListHead_t *pEntry)
{
    _JPE_QUEUE_LIST_DEL(pEntry->pPrev, pEntry->pNext);
    pEntry->pNext = NULL;
    pEntry->pPrev = NULL;
}

static inline void _JPE_QUEUE_LIST_ADD(struct JpeQueueListHead_t *pNew,
                                       struct JpeQueueListHead_t *pPrev,
                                       struct JpeQueueListHead_t *pNext)
{
    pNext->pPrev = pNew;
    pNew->pNext = pNext;
    pNew->pPrev = pPrev;
    pPrev->pNext = pNew;
}

static inline void JPE_QUEUE_LIST_ADD_TAIL(struct JpeQueueListHead_t *pNew, struct JpeQueueListHead_t *head)
{
    _JPE_QUEUE_LIST_ADD(pNew, head->pPrev, head);
}

static inline int JPE_QUEUE_LIST_EMPTY(const struct JpeQueueListHead_t *head)
{
    return head->pNext == head;
}

static inline void JPE_QUEUE_INIT_LIST_HEAD(struct JpeQueueListHead_t *pList)
{
    pList->pNext = pList;
    pList->pPrev = pList;
}

#endif
