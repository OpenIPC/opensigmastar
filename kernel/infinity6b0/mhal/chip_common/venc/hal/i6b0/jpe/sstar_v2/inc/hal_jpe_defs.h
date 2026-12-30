#ifndef _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_HAL_JPE_DEFS_H_
#define _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_HAL_JPE_DEFS_H_


struct JpeQueueListHead_t
{
    struct JpeQueueListHead_t *pNext;
    struct JpeQueueListHead_t *pPrev;
};

static void _JPE_QUEUE_LIST_DEL(struct JpeQueueListHead_t *pPrev, struct JpeQueueListHead_t *pNext);

static void JPE_QUEUE_LIST_DEL(struct JpeQueueListHead_t *pEntry);

static void _JPE_QUEUE_LIST_ADD(struct JpeQueueListHead_t *pNew, struct JpeQueueListHead_t *pPrev, struct JpeQueueListHead_t *pNext);

static void JPE_QUEUE_LIST_ADD_TAIL(struct JpeQueueListHead_t *pNew, struct JpeQueueListHead_t *head);

static int JPE_QUEUE_LIST_EMPTY(const struct JpeQueueListHead_t *head);

static void JPE_QUEUE_INIT_LIST_HEAD(struct JpeQueueListHead_t *pList);

#endif
