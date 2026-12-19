#include "../inc/MsCommon.h"

#ifndef TRUE
#define TRUE            1
#endif
#ifndef FALSE
#define FALSE           0
#endif

struct __mem__
{
    struct __mem__ *next;
    MS_U32 len;
};

typedef struct __mem__ __memt__;
typedef struct __mem__ *__memp__;

#define HLEN            (sizeof(__memt__))
#define MIN_POOL_SIZE   (HLEN * 10)
#define MIN_BLOCK       (HLEN * 4)

void JPEG_MEMORY_free(void *memp);
MS_BOOL JPEG_MEMORY_init_mempool(void *pool, MS_U32 size);
void *JPEG_MEMORY_malloc(MS_U32 size);

__memt__ __mem_avail__[2] =
{
    { NULL, 0 },
    { NULL, 0 },
};

#define AVAIL           (__mem_avail__[0])
#define AVAIL_END       (__mem_avail__[1])

void JPEG_MEMORY_free(void *memp)
{
    __memp__ q;
    __memp__ p;
    __memp__ p0;

    if ((memp == NULL) || (AVAIL.len == 0))
        return;

    p0 = (__memp__)memp;
    p0 = &p0[-1];

    q = &AVAIL;
    while (TRUE)
    {
        p = q->next;
        if ((p == NULL) || (p > (__memp__)memp))
            break;
        q = p;
    }

    if ((p != NULL) && ((((unsigned char *)memp) + p0->len) == (unsigned char *)p))
    {
        p0->len += p->len + HLEN;
        p0->next = p->next;
    }
    else
    {
        p0->next = p;
    }

    if ((((unsigned char *)q) + q->len + HLEN) == (unsigned char *)p0)
    {
        q->len += p0->len + HLEN;
        q->next = p0->next;
    }
    else
    {
        q->next = p0;
    }
}

MS_BOOL JPEG_MEMORY_init_mempool(void *pool, MS_U32 size)
{
    if (size < MIN_POOL_SIZE)
        return FALSE;

    AVAIL_END.next = NULL;
    AVAIL_END.len = 0;

    if (pool == NULL)
    {
        pool = (void *)1;
        size--;
    }

    AVAIL.next = pool;
    AVAIL.len = size;

    (AVAIL.next)->next = NULL;
    (AVAIL.next)->len = size - HLEN;

    return TRUE;
}

void *JPEG_MEMORY_malloc(MS_U32 size)
{
    __memp__ q;
    __memp__ p;
    MS_U32 k;

    q = &AVAIL;

    while (TRUE)
    {
        if ((p = q->next) == NULL)
        {
            return NULL;
        }

        if (p->len >= size)
            break;

        q = p;
    }

    k = p->len - size;

    if (k < MIN_BLOCK)
    {
        q->next = p->next;
        return (&p[1]);
    }

    k -= HLEN;
    p->len = k;

    q = (__memp__)(((unsigned char *)(&p[1])) + k);
    q->len = size;
    q->next = NULL;

    return (&q[1]);
}
