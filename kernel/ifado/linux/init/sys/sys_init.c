#include <linux/file.h>
#include <linux/fs.h>
#include <linux/highmem.h>
#include <linux/mm.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/pid.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/signal.h>
#include <linux/sched/task_stack.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <asm/pgtable.h>
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "cam_sysfs.h"
#include "mdrv_mma_heap.h"
#include "../common/mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "../common/common_print.h"

#define CMDLINE_BUF_SIZE  512
#define MIU_PROTECT_ALIGN 0x2000

typedef void (*process_func)(void *);

extern struct MMA_BootArgs_Config mma_config[];
extern int                        mstar_driver_boot_mma_buffer_num;
extern struct MMA_BootArgs_Config mmap_reserved_config[];
extern int                        mstar_driver_boot_mmap_reserved_buffer_num;
extern pgd_t *                    msys_get_pgd_offset_k(unsigned long addr);

int  sys__module_init(void);
void sys__module_exit(void);

void    MI_SYS_SetFreezable(void);
MI_S32  MI_SYS_TryToFreeze(void);
MI_S32  MI_SYS_IMPL_InitPmNotify(void);
MI_S32  MI_SYS_IMPL_DeInitPmNotify(void);
MI_U32  MI_SYS_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s);
MI_S32  MI_SYS_GetPid(void);
void *  MI_SYS_Buf_GetCurUserMapCtx(void);
void    MI_SYS_ShowTask(struct task_struct *p);
void    MI_SYS_ShowAllTask(void);
char *  parese_Cmdline(char *str);
MI_S32  MI_SYS_IMPL_ProcessFilePrivate(MI_S32 s32Fd, process_func func);
MI_S32  _MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);
MI_BOOL MI_SYS_Is_Va_Invalid(void *va, bool bUserVa);
MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va, MI_U32 u32Size);
MI_BOOL MI_SYS_Is_KernVa_Invalid(void *va, MI_U32 u32Size);
MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr);
MI_S32  MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr);
MI_S32  MI_SYS_GetIrqNum(const char *irqName, MI_U32 *pu32IrqNum);
void *  MI_SYS_FileGet(MI_S32 s32Fd, MI_U32 u32Major);
void *  MI_SYS_FilePrivGet(void *filp);
void    MI_SYS_FilePut(void *filp);

void MI_SYS_SetFreezable(void)
{
}

MI_S32 MI_SYS_TryToFreeze(void)
{
    return 0;
}

MI_S32 MI_SYS_IMPL_InitPmNotify(void)
{
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DeInitPmNotify(void)
{
    return MI_SUCCESS;
}

MI_U32 MI_SYS_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s)
{
    return free_reserved_area(__va(start), __va(end), poison, s);
}

MI_S32 MI_SYS_GetPid(void)
{
    if (current->mm)
    {
        return current->tgid;
    }
    return -1;
}

void *MI_SYS_Buf_GetCurUserMapCtx(void)
{
    return current->mm;
}

void MI_SYS_ShowTask(struct task_struct *p)
{
    unsigned long state = p->state;
    int           ppid;

    if (!try_get_task_stack(p))
    {
        return;
    }
    printk(KERN_INFO "%-15.15s %c", p->comm, task_state_to_char(p));
    if (state == TASK_RUNNING)
    {
        CamOsPrintf(KERN_CONT "  running task    ");
    }
    ppid = 0;
    if (pid_alive(p))
    {
        ppid = task_pid_nr(p->real_parent);
    }
    CamOsPrintf(KERN_CONT "%5d %6d 0x%08lx\n", task_pid_nr(p), ppid, (unsigned long)task_thread_info(p)->flags);
    show_stack(p, NULL, KERN_DEFAULT);
}

void MI_SYS_ShowAllTask(void)
{
    struct task_struct *g;
    struct task_struct *p;

    printk(KERN_INFO "  task                PC stack   pid father\n");
    for_each_process_thread(g, p)
    {
        MI_SYS_ShowTask(p);
    }
}

char *parese_Cmdline(char *str)
{
    static char *pCmd_Section;
    CamFsFd      fd;
    char         buf[CMDLINE_BUF_SIZE];
    char *       pStart;
    char *       pValue;
    int          len;
    int          i = 0;

    if (CamFsOpen(&fd, "/proc/cmdline", CAM_FS_O_RDONLY, 0644) != CAM_FS_OK)
    {
read_fail:
        CamOsPrintf("\x1b[0;36m read /proc/cmdline failed!\n");
        return NULL;
    }
    CamFsSeek(fd, 0, 0);
    len = CamFsRead(fd, buf, sizeof(buf) - 1);
    CamFsClose(fd);
    if (!len)
    {
        goto read_fail;
    }
    buf[sizeof(buf) - 1] = '\0';

    pStart = strstr(buf, str);
    if (!pStart)
    {
        CamOsPrintf("\x1b[0;36m Can't find str:%s in cmdline failed!\n", str);
        return NULL;
    }
    pValue = strchr(pStart, '=');
    while (pValue[i] != ' ' && pValue[i] != '\0')
    {
        i++;
    }
    if (!pCmd_Section)
    {
        pCmd_Section = CamOsMemAlloc(i);
        if (!pCmd_Section)
        {
            CamOsPrintf("\x1b[0;36m malloc fail.. str:%s in cmdline failed!\n", str);
            return NULL;
        }
    }
    i--;
    strncpy(pCmd_Section, pValue + 1, i);
    pCmd_Section[i] = '\0';
    CamOsPrintf("function:%s,pCmd_Section:%s\n", __FUNCTION__, pCmd_Section);
    return pCmd_Section;
}

MI_S32 MI_SYS_IMPL_ProcessFilePrivate(MI_S32 s32Fd, process_func func)
{
    struct file *filp;

    if (s32Fd < 0)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    filp = fget(s32Fd);
    if (!filp)
    {
        return MI_ERR_SYS_FAILED;
    }
    if (filp->private_data)
    {
        func(filp->private_data);
    }
    fput(filp);
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName)
{
    MI_S32 s32Ret = MI_ERR_SYS_UNEXIST;
    int    i;

    if (!pMMAPReserverAreaName)
    {
        return MI_ERR_SYS_NULL_PTR;
    }
    for (i = 0; i < mstar_driver_boot_mmap_reserved_buffer_num; i++)
    {
        if (!strcmp(mmap_reserved_config[i].name, (char *)pMMAPReserverAreaName))
        {
            s32Ret = MI_SUCCESS;
            if (mmap_reserved_config[i].reserved_start)
            {
                free_reserved_area(__va(mmap_reserved_config[i].reserved_start),
                                   __va(mmap_reserved_config[i].reserved_start + mmap_reserved_config[i].size), 0x100,
                                   (char *)pMMAPReserverAreaName);
                mmap_reserved_config[i].reserved_start = 0;
            }
            break;
        }
    }
    return s32Ret;
}

MI_BOOL MI_SYS_Is_Va_Invalid(void *va, bool bUserVa)
{
    struct task_struct *tsk = current;
    pgd_t *             pgd;
    pmd_t *             pmd;
    pte_t *             pte;

    if (bUserVa)
    {
        if (!va || !tsk->mm)
        {
            goto invalid;
        }
        pgd = pgd_offset(tsk->mm, (unsigned long)va);
    }
    else
    {
        if (!va)
        {
            goto invalid;
        }
        pgd = msys_get_pgd_offset_k((unsigned long)va);
    }

    pmd = pmd_offset(pud_offset(p4d_offset(pgd, (unsigned long)va), (unsigned long)va), (unsigned long)va);
    if (pmd_none(*pmd) || pmd_bad(*pmd))
    {
        SYS_INIT_INFO(328, "pmd is NULL!\n");
        goto invalid;
    }
    pte = pte_offset_kernel(pmd, (unsigned long)va);
    if (!pte_present(*pte))
    {
        SYS_INIT_INFO(341, "pte is NULL!\n");
        goto invalid;
    }
    return FALSE;

invalid:
    SYS_INIT_INFO(349, "mm:%p, active_mm:%p, pid:%d, tgid:%d, flags:%d, name:%s\n", tsk->mm, tsk->active_mm, tsk->pid,
                  tsk->tgid, tsk->flags & PF_EXITING, tsk->comm);
    return TRUE;
}

MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va, MI_U32 u32Size)
{
    struct task_struct *   tsk    = current;
    MI_S32                 s32Ret = MI_SUCCESS;
    struct vm_area_struct *vma;

    if (MI_SYS_Is_Va_Invalid(va, true))
    {
        goto invalid;
    }

    down_write(&tsk->mm->mmap_lock);
    vma = find_vma(tsk->mm, (unsigned long)va);
    if (!vma)
    {
        SYS_INIT_WRN(374, "vma is null\n");
        s32Ret = MI_ERR_SYS_FAILED;
    }
    else if (vma->vm_end - (unsigned long)va < u32Size)
    {
        SYS_INIT_WRN(379, "flush addr 0x%lx, size 0x%x, vma start addr 0x%lx, vma end 0x%lx\n", (unsigned long)va,
                     u32Size, vma->vm_start, vma->vm_end);
        s32Ret = MI_ERR_SYS_FAILED;
    }
    up_write(&current->mm->mmap_lock);
    if (s32Ret == MI_SUCCESS)
    {
        return FALSE;
    }

invalid:
    SYS_INIT_INFO(395, "mm:%p, active_mm:%p, pid:%d, tgid:%d, flags:%d, name:%s\n", tsk->mm, tsk->active_mm, tsk->pid,
                  tsk->tgid, tsk->flags & PF_EXITING, tsk->comm);
    return TRUE;
}

MI_BOOL MI_SYS_Is_KernVa_Invalid(void *va, MI_U32 u32Size)
{
    if ((unsigned long)va < PAGE_OFFSET)
    {
        SYS_INIT_ERR(405, "va:%px is not in kernel range, u32Size :%d %u\n", va, u32Size);
        return TRUE;
    }
    return MI_SYS_Is_Va_Invalid(va, false);
}

MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr)
{
    if ((unsigned long)pVirtAddr >= VMALLOC_START && (unsigned long)pVirtAddr < VMALLOC_END
        && !vmalloc_to_page(pVirtAddr))
    {
        SYS_INIT_ERR(430,
                     "In %s, output struct pointer unmap, maybe you meet race condition between dev unregister & buf "
                     "release!!!\n",
                     __FUNCTION__);
        return TRUE;
    }
    return FALSE;
}

MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr)
{
    unsigned long          vaddr = (unsigned long)pVirAddr;
    struct vm_area_struct *vma;
    unsigned long          pfn;
    int                    ret;

    *pPhyAddr = 0;
    if (!current->mm)
    {
        return MI_ERR_SYS_UNEXIST;
    }

    down_write(&current->mm->mmap_lock);
    vma = find_vma(current->mm, vaddr);
    if (!vma)
    {
        up_write(&current->mm->mmap_lock);
        SYS_INIT_ERR(480, "not find vma!!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (vaddr < vma->vm_start || vaddr > vma->vm_end)
    {
        up_write(&current->mm->mmap_lock);
        SYS_INIT_WRN(491, "vma mismatch\naddr:%lx, start:%lx, end:%lx.\n", vaddr, vma->vm_start, vma->vm_end);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    ret = follow_pfn(vma, vaddr, &pfn);
    up_write(&current->mm->mmap_lock);
    if (ret)
    {
        SYS_INIT_WRN(504, "follow_pfn return:%d!!\n", ret);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *pPhyAddr = CamOsMemPhysToMiu((pfn << PAGE_SHIFT) + offset_in_page(vaddr));
    return MI_SUCCESS;
}

MI_S32 MI_SYS_GetIrqNum(const char *irqName, MI_U32 *pu32IrqNum)
{
    struct device_node *    np;
    struct platform_device *pdev;

    if (!pu32IrqNum)
    {
        return MI_ERR_SYS_FAILED;
    }
    np = of_find_compatible_node(NULL, NULL, irqName);
    if (!np)
    {
        return -ENODEV;
    }
    pdev = of_find_device_by_node(np);
    if (!pdev)
    {
        return -ENODEV;
    }
    *pu32IrqNum = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    return MI_SUCCESS;
}

void *MI_SYS_FileGet(MI_S32 s32Fd, MI_U32 u32Major)
{
    struct file *filp = fget(s32Fd);

    if (filp && (!S_ISCHR(file_inode(filp)->i_mode) || imajor(file_inode(filp)) != u32Major))
    {
        fput(filp);
        return NULL;
    }
    return filp;
}

void *MI_SYS_FilePrivGet(void *filp)
{
    return ((struct file *)filp)->private_data;
}

void MI_SYS_FilePut(void *filp)
{
    fput(filp);
}

static int sys_heap_check(void)
{
    unsigned long long start;
    unsigned long long end;
    int                i;

    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        if (!mma_config[i].size)
        {
            continue;
        }
        start = mma_config[i].reserved_start;
        end   = start + mma_config[i].size;
        if (start == (phys_addr_t)-1 || ((start | end) & (MIU_PROTECT_ALIGN - 1)))
        {
            CamOsPrintf(KERN_ERR "mi: heap %s at 0x%llx-0x%llx cannot be used: start and end must be multiples of %d KiB, "
                                 "check mma_heap= and mmap_reserved= on the kernel command line\n",
                        mma_config[i].name, start, end, MIU_PROTECT_ALIGN / 1024);
            return -EINVAL;
        }
    }
    return 0;
}

static int sys_checked_init(void)
{
    int ret = sys_heap_check();

    return ret ? ret : sys__module_init();
}

MI_MODULE_DEFINE(sys, sys_checked_init, sys__module_exit);
