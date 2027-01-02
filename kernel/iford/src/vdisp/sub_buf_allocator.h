#ifndef _IMPL_VDISP_SUB_BUF_ALLOCATOR_H_
#define _IMPL_VDISP_SUB_BUF_ALLOCATOR_H_

#include <linux/types.h>
#include "common/mi_common_rgnsub.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct CamOsListHead_t;

typedef enum
{
    E_VIDSP_BUF_TYPE_NORMAL = 0,
    E_VIDSP_BUF_TYPE_SUB = 1,
    E_VIDSP_BUF_TYPE_NORMAL_FIRST = 2,
    E_VIDSP_BUF_TYPE_SUB_FIRST = 3,
} sba_buf_type_e;

struct SbaPlane_s
{
    void *vaddr;
    phys_addr_t paddr;
    long unsigned int stride;
    long unsigned int (*pixel_offset)(struct SbaPlane_s *, long unsigned int, long unsigned int);
};

typedef struct SbaPlane_s SbaPlane_t;

typedef struct
{
    sba_buf_type_e type;
    struct CamOsListHead_t node;
    struct CamOsListHead_t subbuf_list;
    long unsigned int flags;
    MI_SYS_PixelFormat_e ePixelFormat;
    long unsigned int width;
    long unsigned int height;
    long unsigned int planenum;
    SbaPlane_t bufplane[3];
    long long unsigned int u64pts;
    long unsigned int pts_tolerance;
    long unsigned int buf_id;
    CLIPRGN dirtyRGN;
    MI_U64 dirtyChnMap;
    MI_U64 deprecatedChnMap;
    MI_U64 taintedChnMap;
    MI_U64 expectedChnMap;
    void *priv;
    unsigned char padding[16];
} sba_bufhead_t;

typedef struct
{
    struct CamOsListHead_t node;
    sba_bufhead_t *cur_alloc;
    struct CamOsListHead_t allcinfo_subbuf_list;
    struct CamOsListHead_t pending_list_node;
    int sub_buf_id;
    int enabled;
    long unsigned int x;
    long unsigned int y;
    long unsigned int width;
    long unsigned int height;
    long long int ptsadjust;
    int bunregisted;
    long long unsigned int alloccounter;
    int unsync_cnt;
    void *priv;
} sba_subbufallocinfo_t;

typedef struct
{
    sba_buf_type_e type;
    struct CamOsListHead_t node;
    sba_bufhead_t *buf;
    struct CamOsListHead_t allcinfo_subbuf_node;
    sba_subbufallocinfo_t *suballcinfo;
    unsigned char padding[36];
} sba_subbufhead_t;

typedef struct
{
    struct CamOsListHead_t buf_queue;
    struct CamOsListHead_t subbufinfo_list;
    struct CamOsListHead_t subbufinfo_pending_list;
    int benable;
    int count;
    long unsigned int next_buf_id;
    CamOsMutex_t mtx;
} sba_buf_queue_t;

long unsigned int SUB_BUF_ALLOCATOR_Subbufvalidwidth(sba_subbufhead_t *subbuf);

long unsigned int SUB_BUF_ALLOCATOR_Subbufvalidheight(sba_subbufhead_t *subbuf);

int SUB_BUF_ALLOCATOR_Init(void);

int SUB_BUF_ALLOCATOR_Deinit(void);

int SUB_BUF_ALLOCATOR_Bufqinit(sba_buf_queue_t *bufq);

int SUB_BUF_ALLOCATOR_Bufqdestroy(sba_buf_queue_t *bufq);

sba_subbufhead_t *SUB_BUF_ALLOCATOR_Alloc(sba_buf_queue_t *bufq, int sub_buf_id, long long unsigned int u64pts, long unsigned int flag);

void SUB_BUF_ALLOCATOR_Free(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead);

int SUB_BUF_ALLOCATOR_Queuebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

void SUB_BUF_ALLOCATOR_CompleteChn(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead, MI_U16 u16Chn, MI_BOOL bNotCopyPreFrame);

sba_bufhead_t *SUB_BUF_ALLOCATOR_Dequeuebuf(sba_buf_queue_t *bufq);

void SUB_BUF_ALLOCATOR_DumpbufQ(sba_buf_queue_t *bufq, MI_U64 *idMaskArray, MI_U64 *idMaskArray1, int *flagMaskArray, int *bufCnt, int *bufid);

int SUB_BUF_ALLOCATOR_Isbufempty(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

int SUB_BUF_ALLOCATOR_Isbufcomplete(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

void SUB_BUF_ALLOCATOR_Completebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

int SUB_BUF_ALLOCATOR_Registersubbuf(sba_buf_queue_t *bufq, long unsigned int x, long unsigned int y, long unsigned int width, long unsigned int height, int old_subbufid, void *priv);

void SUB_BUF_ALLOCATOR_Unregistersubbuf(sba_buf_queue_t *bufq, int sub_buf_id);

int SUB_BUF_ALLOCATOR_Enable(sba_buf_queue_t *bufq, int sub_buf_id, int enable);

sba_bufhead_t *SUB_BUF_ALLOCATOR_Firstbuf(sba_buf_queue_t *bufq);

MI_BOOL SUB_BUF_ALLOCATOR_Skipalloc(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

sba_bufhead_t *SUB_BUF_ALLOCATOR_Newbufhead(void);

void SUB_BUF_ALLOCATOR_Freebufhead(sba_bufhead_t *bufhead);

long unsigned int SUB_BUF_ALLOCATOR_Getnextbufid(sba_buf_queue_t *bufq, int subbufid);

#endif
