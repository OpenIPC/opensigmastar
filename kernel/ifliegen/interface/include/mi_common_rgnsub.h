#ifndef _MI_COMMON_RGNSUB_H_
#define _MI_COMMON_RGNSUB_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef int BOOL;

typedef unsigned char BYTE;

typedef void *PBLOCKHEAP;

struct MI_COMMON_RGNSUB_Handle_s
{
    CamOsMemCache_t rgnsubCache;
};

typedef struct MI_COMMON_RGNSUB_Handle_s MI_COMMON_RGNSUB_Handle_t;

struct MI_COMMON_RGNSUB_Rect_s
{
    MI_S32 left;
    MI_S32 top;
    MI_S32 right;
    MI_S32 bottom;
};

typedef struct MI_COMMON_RGNSUB_Rect_s MI_COMMON_RGNSUB_Rect_t;

struct MI_COMMON_RGNSUB_CliPrect_s
{
    MI_COMMON_RGNSUB_Rect_t rc;
    struct MI_COMMON_RGNSUB_CliPrect_s *next;
    struct MI_COMMON_RGNSUB_CliPrect_s *prev;
};

typedef struct MI_COMMON_RGNSUB_CliPrect_s MI_COMMON_RGNSUB_CliPrect_t;

typedef MI_COMMON_RGNSUB_CliPrect_t *PCLIPRECT;

struct MI_COMMON_RGNSUB_CliPrgn_s
{
    BYTE type;
    BYTE reserved[3];
    MI_COMMON_RGNSUB_Rect_t rcBound;
    PCLIPRECT head;
    PCLIPRECT tail;
    PBLOCKHEAP heap;
};

typedef struct MI_COMMON_RGNSUB_CliPrgn_s MI_COMMON_RGNSUB_CliPrgn_t;

typedef MI_COMMON_RGNSUB_CliPrgn_t *PCLIPRGN;

BOOL MI_COMMON_RGNSUB_IsEmptyClipRgn(const MI_COMMON_RGNSUB_CliPrgn_t *pRgn);
void MI_COMMON_RGNSUB_InitClipRgn(PCLIPRGN pRgn, PBLOCKHEAP heap);
void MI_COMMON_RGNSUB_EmptyClipRgn(MI_COMMON_RGNSUB_Handle_t *handle, PCLIPRGN pRgn);
BOOL MI_COMMON_RGNSUB_AddClipRect(MI_COMMON_RGNSUB_Handle_t *handle, PCLIPRGN region,
                                  const MI_COMMON_RGNSUB_Rect_t *rect);
BOOL MI_COMMON_RGNSUB_SubtractRgn(MI_COMMON_RGNSUB_Handle_t *handle, MI_COMMON_RGNSUB_CliPrgn_t *rgnD,
                                  const MI_COMMON_RGNSUB_CliPrgn_t *rgnM, const MI_COMMON_RGNSUB_CliPrgn_t *rgnS);
int  MI_COMMON_RGNSUB_InitRgn(MI_COMMON_RGNSUB_Handle_t *handle);
int  MI_COMMON_RGNSUB_DeinitRgn(MI_COMMON_RGNSUB_Handle_t *handle);
void MI_COMMON_RGNSUB_DbgDumpRgn(MI_COMMON_RGNSUB_CliPrgn_t *region);

#endif
