#ifndef _INTERFACE_INCLUDE_COMMON_MI_COMMON_RGNSUB_H_
#define _INTERFACE_INCLUDE_COMMON_MI_COMMON_RGNSUB_H_

#include "cam_os_wrapper.h"

typedef int BOOL;

typedef unsigned char BYTE;

typedef void *PBLOCKHEAP;

struct MI_COMMON_RgnsubHandle_s
{
    CamOsMemCache_t rgnsubCache;
};

typedef struct MI_COMMON_RgnsubHandle_s MI_COMMON_RgnsubHandle_t;

struct _RECT
{
    int left;
    int top;
    int right;
    int bottom;
};

typedef struct _RECT RECT;

struct _CLIPRECT
{
    RECT rc;
    struct _CLIPRECT *next;
    struct _CLIPRECT *prev;
};

typedef struct _CLIPRECT CLIPRECT;

typedef CLIPRECT *PCLIPRECT;

struct _CLIPRGN
{
    BYTE type;
    BYTE reserved[3];
    RECT rcBound;
    PCLIPRECT head;
    PCLIPRECT tail;
    PBLOCKHEAP heap;
};

typedef struct _CLIPRGN CLIPRGN;

typedef CLIPRGN *PCLIPRGN;

#endif
