#ifndef _AI_LIST_H_
#define _AI_LIST_H_

#include <stddef.h>

typedef struct CamOsListHead_t
{
    struct CamOsListHead_t *pNext;
    struct CamOsListHead_t *pPrev;
} CamOsListHead_t;

#define CAM_OS_LIST_POISON1 ((void *)0x100)
#define CAM_OS_LIST_POISON2 ((void *)0x200)

#define CAM_OS_LIST_ENTRY(ptr, type, member)               \
    ({                                                     \
        void *__mptr = (void *)(ptr);                      \
        (type *)((char *)__mptr - offsetof(type, member)); \
    })

#define CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, head, member)                 \
    for (pos = CAM_OS_LIST_ENTRY((head)->pNext, __typeof__(*pos), member),    \
        n    = CAM_OS_LIST_ENTRY(pos->member.pNext, __typeof__(*pos), member); \
         &pos->member != (head);                                              \
         pos = n, n = CAM_OS_LIST_ENTRY(n->member.pNext, __typeof__(*n), member))

static inline void CAM_OS_INIT_LIST_HEAD(CamOsListHead_t *pList)
{
    pList->pNext = pList;
    pList->pPrev = pList;
}

static inline void _CAM_OS_LIST_ADD(CamOsListHead_t *pNew, CamOsListHead_t *pPrev, CamOsListHead_t *pNext)
{
    pNext->pPrev = pNew;
    pNew->pNext  = pNext;
    pNew->pPrev  = pPrev;
    pPrev->pNext = pNew;
}

static inline void CAM_OS_LIST_ADD_TAIL(CamOsListHead_t *pNew, CamOsListHead_t *head)
{
    _CAM_OS_LIST_ADD(pNew, head->pPrev, head);
}

static inline void _CAM_OS_LIST_DEL(CamOsListHead_t *pPrev, CamOsListHead_t *pNext)
{
    pNext->pPrev = pPrev;
    pPrev->pNext = pNext;
}

static inline void _CAM_OS_LIST_DEL_ENTRY(CamOsListHead_t *entry)
{
    _CAM_OS_LIST_DEL(entry->pPrev, entry->pNext);
}

static inline void CAM_OS_LIST_DEL(CamOsListHead_t *pEntry)
{
    _CAM_OS_LIST_DEL(pEntry->pPrev, pEntry->pNext);
    pEntry->pNext = CAM_OS_LIST_POISON1;
    pEntry->pPrev = CAM_OS_LIST_POISON2;
}

static inline void CAM_OS_LIST_DEL_INIT(CamOsListHead_t *entry)
{
    _CAM_OS_LIST_DEL_ENTRY(entry);
    CAM_OS_INIT_LIST_HEAD(entry);
}

static inline int CAM_OS_LIST_EMPTY_CAREFUL(const CamOsListHead_t *head)
{
    CamOsListHead_t *pNext = head->pNext;

    return (pNext == head) && (pNext == head->pPrev);
}

#endif
