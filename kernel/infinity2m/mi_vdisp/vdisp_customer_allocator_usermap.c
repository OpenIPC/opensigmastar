#include <linux/kernel.h>
#include <linux/err.h>
#include <linux/hashtable.h>
#include <linux/mm.h>
#include <linux/mman.h>
#include <linux/sched.h>
#include <linux/slab.h>

#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mi_vdisp_sys.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "vdisp_customer_allocator_usermap.h"

typedef struct mm_struct *VDISP_USER_MAP_CTX;

struct vdisp_user_map_record_s
{
    struct hlist_node node;
    phys_addr_t phy;
    void *user_va;
    unsigned long len;
    VDISP_USER_MAP_CTX usr_process_ctx;
    int refcnt;
};

typedef struct vdisp_user_map_record_s vdisp_user_map_record_t;

static CamOsMutex_t usrmaprcd_hashtbl_mtx = {{0}};
static DEFINE_HASHTABLE(usrmaprcd_hashtbl, 8);

static inline VDISP_USER_MAP_CTX _vdisp_allocation_get_cur_user_map_ctx(void)
{
    return current->mm;
}

static inline void _vdisp_add_record(vdisp_user_map_record_t *rcd)
{
    hash_add(usrmaprcd_hashtbl, &rcd->node, rcd->phy);
}

static inline void _vdisp_remove_record(vdisp_user_map_record_t *rcd)
{
    hash_del(&rcd->node);
}

static inline vdisp_user_map_record_t *_vdisp_find_record(phys_addr_t phys)
{
    vdisp_user_map_record_t *rcd;
    struct hlist_node *n;
    struct vm_area_struct *vma;
    bool valid;

    if (!current->mm)
        return NULL;
    hash_for_each_possible_safe(usrmaprcd_hashtbl, rcd, n, node, phys)
    {
        if (phys != rcd->phy || rcd->usr_process_ctx != _vdisp_allocation_get_cur_user_map_ctx())
            continue;
        down_read(&current->mm->mmap_sem);
        vma = find_vma(current->mm, (unsigned long)rcd->user_va);
        valid = vma && vma->vm_start == (unsigned long)rcd->user_va && vma->vm_private_data == rcd;
        up_read(&current->mm->mmap_sem);
        if (valid)
            return rcd;
        /* of a program that died with the picture; this one has got the same mm_struct */
        _vdisp_remove_record(rcd);
        kfree(rcd);
    }
    return NULL;
}

static inline void *_vdisp_map_record(vdisp_user_map_record_t *rcd)
{
    unsigned long populate;
    unsigned long va;
    unsigned long pfn = mi_sys_Miu2Cpu_BusAddr(rcd->phy) >> PAGE_SHIFT;
    struct vm_area_struct *vma;

    if (pfn + (rcd->len >> PAGE_SHIFT) <= pfn)
        return NULL;
    down_write(&current->mm->mmap_sem);
    va = do_mmap(NULL, 0, rcd->len, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_NORESERVE, 0, 0, &populate);
    if (IS_ERR_VALUE(va))
    {
        up_write(&current->mm->mmap_sem);
        return NULL;
    }
    vma = find_vma(current->mm, va);
    vma->vm_pgoff = 0;
    vma->vm_private_data = rcd;
    vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
    if (remap_pfn_range(vma, vma->vm_start, pfn, vma->vm_end - vma->vm_start, vma->vm_page_prot))
    {
        do_munmap(current->mm, va, rcd->len);
        va = 0;
    }
    up_write(&current->mm->mmap_sem);
    return (void *)va;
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
    pmaprecd = kmalloc(sizeof(*pmaprecd), GFP_KERNEL);
    if (!pmaprecd)
        goto out;
    pmaprecd->phy = phy;
    pmaprecd->len = len;
    pmaprecd->usr_process_ctx = _vdisp_allocation_get_cur_user_map_ctx();
    va = _vdisp_map_record(pmaprecd);
    if (!va)
    {
        MI_SYS_DBG_PRINT(MI_DBG_ERR, 143, "\033[1;31m<<<%s[%d] \n", "");
        kfree(pmaprecd);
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
            down_write(&current->mm->mmap_sem);
            ret = do_munmap(pmaprecd->usr_process_ctx, (unsigned long)pmaprecd->user_va, pmaprecd->len);
            up_write(&current->mm->mmap_sem);
            _vdisp_remove_record(pmaprecd);
            kfree(pmaprecd);
        }
    }
    CamOsMutexUnlock(&usrmaprcd_hashtbl_mtx);
    return ret;
}

/* No picture is left: what is still here belongs to programs that died with one. */
void vdisp_usermap_deinit(void)
{
    vdisp_user_map_record_t *rcd;
    struct hlist_node *n;
    int i;

    CamOsMutexLock(&usrmaprcd_hashtbl_mtx);
    hash_for_each_safe(usrmaprcd_hashtbl, i, n, rcd, node)
    {
        _vdisp_remove_record(rcd);
        kfree(rcd);
    }
    CamOsMutexUnlock(&usrmaprcd_hashtbl_mtx);
}
