#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include <linux/mman.h>
#include <linux/vmalloc.h>
#include <linux/scatterlist.h>

#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_sg.h"
#include "mi_sys_common.h"

MI_BOOL MI_SYS_Sg_NeedSgTable(MI_PHY phyAddr)
{
    if (MI_SYS_Mma_IsEnableMMU() && !strcmp(mi_sys_GetPlatformName(), "I7") && phyAddr >= MI_SYS_MMU_BASE_ADDR)
    {
        return TRUE;
    }
    return FALSE;
}

struct sg_table *MI_SYS_Sg_AllocSgTable(MI_PHY phyAddr, unsigned long len)
{
    int                     i;
    struct scatterlist *    sg;
    unsigned long           mmuEntryBegidx;
    unsigned long           mmuEntryEndidx;
    MI_PHY                  offset_in_heap;
    struct sg_table *       sg_table;
    MI_S32                  ret;
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;

    sg_table = CamOsMemAlloc(sizeof(struct sg_table));
    if (!sg_table)
    {
        DBG_ERR(57, " fail\n");
        return NULL;
    }

    offset_in_heap = phyAddr >= MI_SYS_MMU_BASE_ADDR ? phyAddr - MI_SYS_MMU_BASE_ADDR : phyAddr;
    mmuEntryBegidx = offset_in_heap / MI_SYS_MMU_PAGE_SIZE;
    mmuEntryEndidx = (offset_in_heap + len) / MI_SYS_MMU_PAGE_SIZE;
    if (((offset_in_heap + len) & (MI_SYS_MMU_PAGE_SIZE - 1)) == 0)
    {
        mmuEntryEndidx--;
    }

    ret = sg_alloc_table(sg_table, mmuEntryEndidx - mmuEntryBegidx + 1, GFP_KERNEL);
    if (ret)
    {
        DBG_ERR(74, " fail\n");
        CamOsMemRelease(sg_table);
        return NULL;
    }

    sg = sg_table->sgl;
    MI_SYS_BUG_ON(86, !MI_SYS_Mma_IsEnableMMU() || !(pstMmaAllocator = MI_SYS_Mma_GetMainMmuAllocator()));

    CamOsTsemDown(&pstMmaAllocator->semlock);
    for (i = mmuEntryBegidx; i <= mmuEntryEndidx; i++)
    {
        MI_PHY                   cpuBusAddr;
        MI_U32                   length;
        MI_SYS_Mma_MmuPaSlice_t *pstMMUPASlice;

        pstMMUPASlice = pstMmaAllocator->pstMmaMmuInfo->ppstmmu_va2pa_map[i];
        MI_SYS_BUG_ON(95, !pstMMUPASlice || pstMMUPASlice->current_mmu_index != i);
        cpuBusAddr = mi_sys_Miu2Cpu_BusAddr(pstMMUPASlice->phy_addr);
        length     = MI_SYS_MMU_PAGE_SIZE;
        if (i == mmuEntryBegidx)
        {
            int size = offset_in_heap & (MI_SYS_MMU_PAGE_SIZE - 1);

            cpuBusAddr += size;
            length -= size;
            if (length > len)
            {
                length = len;
            }
        }
        if (i == mmuEntryEndidx && mmuEntryEndidx != mmuEntryBegidx)
        {
            int size = (offset_in_heap + len) & (MI_SYS_MMU_PAGE_SIZE - 1);

            length = size ? size : MI_SYS_MMU_PAGE_SIZE;
        }
        sg_set_page(sg, pfn_to_page(__phys_to_pfn(cpuBusAddr)), length, offset_in_page(cpuBusAddr));
        sg = sg_next(sg);
    }
    CamOsTsemUp(&pstMmaAllocator->semlock);
    return sg_table;
}

void MI_SYS_Sg_FreeSgTable(struct sg_table *sg_table)
{
    MI_SYS_BUG_ON(142, !sg_table);
    sg_free_table(sg_table);
    CamOsMemRelease(sg_table);
}

void *MI_SYS_Sg_RemapVmaOnly(MI_SYS_VMA_HANDLE handle, MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    MI_S32                 ret;
    unsigned long          remap_addr;
    struct vm_area_struct *vma = (struct vm_area_struct *)handle;

    MI_SYS_BUG_ON(168, !handle);
    MI_SYS_BUG_ON(169, u64PhyAddr & (PAGE_SIZE - 1));
    if (!current->mm)
    {
        DBG_ERR(173, "current->mm not exist, return NULL\n");
        return NULL;
    }

    if (bCache)
    {
        vma->vm_page_prot = vm_get_page_prot(vma->vm_flags);
    }
    else
    {
        vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
    }
    remap_addr = vma->vm_start;
    MI_SYS_BUG_ON(186, vma->vm_end - vma->vm_start < u32Size);

    ret = remap_pfn_range(vma, remap_addr, __phys_to_pfn(mi_sys_Miu2Cpu_BusAddr(u64PhyAddr)), u32Size,
                          vma->vm_page_prot);
    if (ret)
    {
        DBG_ERR(192, "io_remap_pfn_range fail\n");
        return NULL;
    }
    return (void *)vma->vm_start;
}

void *MI_SYS_Sg_MapSgTableToUser(MI_SYS_VMA_HANDLE handle, struct sg_table *sg_table, MI_BOOL bCache)
{
    int                    i;
    unsigned long          populate;
    struct scatterlist *   sg;
    unsigned long          total_len  = 0;
    struct vm_area_struct *vma        = (struct vm_area_struct *)handle;
    unsigned long          virt_addr;
    unsigned long          remap_addr;
    unsigned long          map_offset = 0;

    MI_SYS_BUG_ON(223, !sg_table);
    if (!current->mm)
    {
        DBG_ERR(227, "current->mm not exist, return NULL\n");
        return NULL;
    }

    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        MI_SYS_BUG_ON(233, i != 0 && sg->offset);
        if (sg->offset)
        {
            map_offset = sg->offset;
        }
        total_len += sg->offset + sg->length;
    }

    if (!handle)
    {
        down_write(&current->mm->mmap_lock);
        virt_addr = do_mmap(NULL, 0, total_len, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_NORESERVE, 0, &populate, NULL);
        if (IS_ERR_VALUE(virt_addr) || !virt_addr)
        {
            goto map_fail;
        }
        vma = find_vma(current->mm, virt_addr);
        if (!vma || vma->vm_start > virt_addr)
        {
            goto map_fail;
        }
        MI_SYS_BUG_ON(284, vma->vm_start != virt_addr);
    }
    else
    {
        virt_addr = vma->vm_start;
    }
    MI_SYS_BUG_ON(285, vma->vm_end - virt_addr != PAGE_ALIGN(total_len));

    remap_addr = virt_addr;
    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        struct page * page = sg_page(sg);
        MI_S32        ret;
        unsigned long len;

        MI_SYS_BUG_ON(297, i != 0 && sg->offset);
        len           = sg->offset + sg->length;
        vma->vm_pgoff = 0;
        if (bCache)
        {
            vma->vm_page_prot = vm_get_page_prot(vma->vm_flags);
        }
        else
        {
            vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
        }
        ret = remap_pfn_range(vma, remap_addr, page_to_pfn(page), len, vma->vm_page_prot);
        if (ret)
        {
            DBG_ERR(315, "io_remap_pfn_range fail\n");
            goto map_fail;
        }
        remap_addr += sg->offset + sg->length;
    }
    MI_SYS_BUG_ON(321, remap_addr - virt_addr != total_len);

    vma->vm_flags |= VM_DONTCOPY;
    vma->vm_private_data = NULL;
    virt_addr            = vma->vm_start;
    if (!handle)
    {
        up_write(&current->mm->mmap_lock);
    }
    return (void *)(virt_addr + map_offset);

map_fail:
    DBG_ERR(343, "[thread:%s pid:%d] virt_addr:%lx, vma:%px, total_len:%lx, maybe mmap leak!!!\n", current->comm,
            current->pid, virt_addr, vma, total_len);
    if (!handle)
    {
        if (virt_addr && !IS_ERR_VALUE(virt_addr))
        {
            do_munmap(current->mm, virt_addr, total_len, NULL);
        }
        up_write(&current->mm->mmap_lock);
    }
    return NULL;
}

void *MI_SYS_Sg_MapSgTableToKernl(struct sg_table *sg_table, MI_BOOL bCache)
{
    struct scatterlist *sg;
    int                 page_count = 0;
    struct page **      pages;
    int                 i;
    int                 j;
    void *              kern_map_ptr;
    unsigned long       map_offset = 0;
    pgprot_t            pg_prot;
    int                 page_total = 0;

    MI_SYS_BUG_ON(388, !sg_table);
    pg_prot = bCache ? PAGE_KERNEL : pgprot_writecombine(PAGE_KERNEL);

    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        MI_SYS_BUG_ON(397, i != 0 && sg->offset);
        if (sg->offset)
        {
            map_offset = sg->offset;
        }
        page_total += (sg->offset + sg->length + PAGE_SIZE - 1) >> PAGE_SHIFT;
    }
    MI_SYS_BUG_ON(408, !page_total);

    pages = vmalloc(page_total * sizeof(struct page *));
    if (!pages)
    {
        DBG_ERR(414, "vmalloc fail\n");
        return NULL;
    }

    for_each_sg(sg_table->sgl, sg, sg_table->nents, i)
    {
        int count;

        MI_SYS_BUG_ON(420, i != 0 && sg->offset);
        count = (sg->offset + sg->length + PAGE_SIZE - 1) >> PAGE_SHIFT;
        for (j = 0; j < count; j++)
        {
            pages[page_count + j] = sg_page(sg) + j;
        }
        page_count += count;
    }

    kern_map_ptr = vmap(pages, page_count, VM_MAP, pg_prot);
    vfree(pages);
    if (!kern_map_ptr)
    {
        DBG_ERR(432, "vmap fail\n");
        return NULL;
    }
    kern_map_ptr += map_offset;
    MI_SYS_BUG_ON(434, (unsigned long)kern_map_ptr & 0x3);
    return kern_map_ptr;
}
