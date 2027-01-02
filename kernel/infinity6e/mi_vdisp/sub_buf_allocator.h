#ifndef _SUB_BUF_ALLOCATOR_H_
#define _SUB_BUF_ALLOCATOR_H_

#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "region_substract.h"

typedef enum
{
    VIDSP_BUF_TYPE_NORMAL = 0,
    VIDSP_BUF_TYPE_SUB = 1,
    VIDSP_BUF_TYPE_NORMAL_FIRST = 2,
    VIDSP_BUF_TYPE_SUB_FIRST = 3,
} sba_buf_type_e;

struct sba_plane_s
{
    void *vaddr;
    phys_addr_t paddr;
    unsigned long stride;
    unsigned long (*pixel_offset)(struct sba_plane_s *, unsigned long, unsigned long);
};

typedef struct sba_plane_s sba_plane_t;

typedef struct
{
    sba_buf_type_e type;
    struct CamOsListHead_t node;
    struct CamOsListHead_t subbuf_list;
    unsigned long flags;
    MI_SYS_PixelFormat_e ePixelFormat;
    unsigned long width;
    unsigned long height;
    unsigned long planenum;
    sba_plane_t bufplane[3];
    uint64_t u64pts;
    unsigned long pts_tolerance;
    unsigned long buf_id;
    CLIPRGN dirtyRGN;
    MI_U32 dirtyChnMap;
    MI_U32 deprecatedChnMap;
    MI_U32 taintedChnMap;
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
    unsigned long x;
    unsigned long y;
    unsigned long width;
    unsigned long height;
    int64_t ptsadjust;
    int bunregisted;
    uint64_t alloccounter;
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
    unsigned long next_buf_id;
    CamOsMutex_t mtx;
} sba_buf_queue_t;

unsigned long sba_subbufvalidwidth(sba_subbufhead_t *subbuf);

unsigned long sba_subbufvalidheight(sba_subbufhead_t *subbuf);

int sba_init(void);

int sba_deinit(void);

int sba_bufqinit(sba_buf_queue_t *bufq);

int sba_bufqdestroy(sba_buf_queue_t *bufq);

sba_subbufhead_t *sba_alloc(sba_buf_queue_t *bufq, int sub_buf_id, uint64_t u64pts, unsigned long flag);

void sba_free(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead);

int sba_queuebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

void sba_completeChn(sba_buf_queue_t *bufq, sba_subbufhead_t *subbufhead, MI_U16 u16Chn, void *inputport, MI_BOOL bNotCopyPreFrame);

sba_bufhead_t *sba_dequeuebuf(sba_buf_queue_t *bufq);

sba_bufhead_t *sba_dequeuebufnocheck(sba_buf_queue_t *bufq);

void sba_dump_bufQ(sba_buf_queue_t *bufq);

void sba_dumpbufQ(sba_buf_queue_t *bufq, int *idMaskArray, int *idMaskArray1, int *flagMaskArray, int *bufCnt, int *bufid);

int sba_isbufempty(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

int sba_isbufcomplete(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

void sba_completebuf(sba_buf_queue_t *bufq, sba_bufhead_t *buf);

int sba_registersubbuf(sba_buf_queue_t *bufq, unsigned long x, unsigned long y, unsigned long width, unsigned long height, int old_subbufid, void *priv);

void sba_unregistersubbuf(sba_buf_queue_t *bufq, int sub_buf_id);

int sba_enable(sba_buf_queue_t *bufq, int sub_buf_id, int enable);

sba_bufhead_t *sba_firstbuf(sba_buf_queue_t *bufq);

void sba_skipallocfromfirst(sba_buf_queue_t *bufq);

sba_bufhead_t *sba_newbufhead(void);

void sba_freebufhead(sba_bufhead_t *bufhead);

unsigned long sba_getnextbufid(sba_buf_queue_t *bufq, int subbufid);

#endif
