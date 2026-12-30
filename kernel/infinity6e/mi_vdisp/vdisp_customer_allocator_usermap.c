#include <linux/kernel.h>
#include <linux/err.h>
#include <linux/mm.h>
#include <linux/sched.h>

#include "cam_os_wrapper.h"
#include "cam_os_util.h"
#include "cam_os_util_hash.h"
#include "vdisp_customer_allocator_usermap.h"

typedef void *VDISP_USER_MAP_CTX;

struct vdisp_user_map_record_s
{
    struct CamOsHListNode_t node;
    phys_addr_t phy;
    void *user_va;
    unsigned long len;
    VDISP_USER_MAP_CTX usr_process_ctx;
    int refcnt;
};

typedef struct vdisp_user_map_record_s vdisp_user_map_record_t;

static CamOsMutex_t usrmaprcd_hashtbl_mtx = {{0}};
static CAM_OS_DEFINE_HASHTABLE(usrmaprcd_hashtbl, 8);

static inline VDISP_USER_MAP_CTX _vdisp_allocation_get_cur_user_map_ctx(void)
{
    return current->mm;
}

static inline void _vdisp_add_record(vdisp_user_map_record_t *rcd)
{
    CAM_OS_HASH_ADD(usrmaprcd_hashtbl, &rcd->node, rcd->phy);
}

static inline void _vdisp_remove_record(vdisp_user_map_record_t *rcd)
{
    CAM_OS_HASH_DEL(&rcd->node);
}

static inline vdisp_user_map_record_t *_vdisp_find_record(phys_addr_t phys)
{
    vdisp_user_map_record_t *rcd;

    CAM_OS_HASH_FOR_EACH_POSSIBLE(usrmaprcd_hashtbl, rcd, node, phys)
    {
        if (phys == rcd->phy && rcd->usr_process_ctx == _vdisp_allocation_get_cur_user_map_ctx())
            return rcd;
    }
    return NULL;
}

void *vdisp_map_usr(phys_addr_t phy, unsigned long len)
{
    void *va = NULL;
    vdisp_user_map_record_t *pmaprecd;
    phys_addr_t oldpa = phy;

    CamOsMutexLock(&usrmaprcd_hashtbl_mtx);
    phy = phy & PAGE_MASK;
    len = PAGE_ALIGN(len + oldpa - phy);
    pmaprecd = _vdisp_find_record(phy);
    if (pmaprecd)
    {
        va = pmaprecd->user_va + (oldpa - phy);
        pmaprecd->refcnt++;
        goto out;
    }
    pmaprecd = CamOsMemAlloc(sizeof(*pmaprecd));
    if (!pmaprecd)
        goto out;
    pmaprecd->phy = phy;
    pmaprecd->len = len;
    pmaprecd->usr_process_ctx = _vdisp_allocation_get_cur_user_map_ctx();
    va = CamOsMemMap(&pmaprecd->phy, len, 0);
    if (IS_ERR(va))
    {
        CamOsMemRelease(pmaprecd);
        va = NULL;
        goto out;
    }
    pmaprecd->user_va = va;
    pmaprecd->refcnt = 1;
    _vdisp_add_record(pmaprecd);
    va += oldpa - phy;
out:
    CamOsMutexUnlock(&usrmaprcd_hashtbl_mtx);
    return va;
}

int vdisp_unmap_usr(phys_addr_t phy)
{
    int ret = -1;
    vdisp_user_map_record_t *pmaprecd;

    CamOsMutexLock(&usrmaprcd_hashtbl_mtx);
    phy = phy & PAGE_MASK;
    pmaprecd = _vdisp_find_record(phy);
    if (pmaprecd)
    {
        pmaprecd->refcnt--;
        if (pmaprecd->refcnt <= 0)
        {
            CamOsMemUnmap(pmaprecd->user_va, pmaprecd->len);
            _vdisp_remove_record(pmaprecd);
            CamOsMemRelease(pmaprecd);
        }
    }
    CamOsMutexUnlock(&usrmaprcd_hashtbl_mtx);
    return ret;
}
