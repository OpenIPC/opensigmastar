#include <linux/file.h>
#include <linux/freezer.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/suspend.h>
#include <linux/vmalloc.h>
#include <asm/pgtable.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "cam_sysfs.h"
#include "mhal_cmdq.h"
#include "mi_module.h"
#include "mi_sys_impl.h"
#include "mi_sys_init.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "sys_macros.h"

pgd_t *         msys_get_pgd_offset_k(unsigned long va);
MI_S32          MI_SYS_PM_StrSuspendPrepare(void);
MI_S32          MI_SYS_PM_StrPostSuspend(void);
CamProcEntry_t *MI_SYS_PROC_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

void MI_SYS_SetFreezable(void)
{
    set_freezable();
}

MI_S32 MI_SYS_TryToFreeze(void)
{
    return CamTryToFreeze();
}

static int sys_pm_event(struct notifier_block *block, unsigned long event, void *data)
{
    switch (event)
    {
        case PM_SUSPEND_PREPARE:
            if (MI_SYS_PM_StrSuspendPrepare() == MI_SUCCESS)
                return NOTIFY_OK;
            DBG_ERR(__LINE__, "a module cannot suspend now\n");
            return NOTIFY_BAD;
        case PM_POST_SUSPEND:
            MI_SYS_PM_StrPostSuspend();
            return NOTIFY_OK;
        default:
            return NOTIFY_DONE;
    }
}

static struct notifier_block sys_pm_notifier = {
    .notifier_call = sys_pm_event,
};

MI_S32 MI_SYS_IMPL_InitPmNotify(void)
{
    return CamRegisterPmNotifier(&sys_pm_notifier);
}

MI_S32 MI_SYS_IMPL_DeInitPmNotify(void)
{
    return CamUnRegisterPmNotifier(&sys_pm_notifier);
}

MI_U32 MI_SYS_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s)
{
    return free_reserved_area(__va(start), __va(end), poison, (char *)s);
}

void *MI_SYS_Buf_GetCurUserMapCtx(void)
{
    return current->mm;
}

static void sys_show_task(struct task_struct *task)
{
    long state = task->state;

    if (!try_get_task_stack(task))
        return;
    printk(KERN_INFO "%-15.15s %lu%s%5d %6d 0x%08lx\n", task->comm, state,
           state == TASK_RUNNING ? "  running task    " : "", task_pid_nr(task),
           pid_alive(task) ? task_ppid_nr(task) : 0,
           (unsigned long)task_thread_info(task)->flags);
    show_stack(task, NULL);
    put_task_stack(task);
}

void MI_SYS_ShowAllTask(void)
{
    struct task_struct *process;
    struct task_struct *thread;

    printk(KERN_INFO "  task                PC stack   pid father\n");
    CamTaskListRwLock(false);
    for_each_process_thread(process, thread)
    {
        sys_show_task(thread);
    }
    CamTaskListRwUnlock(false);
}

static bool sys_page_present(pgd_t *pgd, unsigned long addr)
{
    pud_t *pud;
    pmd_t *pmd;
    pte_t *pte;
    bool   present;

    if (pgd_none(*pgd) || pgd_bad(*pgd))
        return false;
    pud = pud_offset(pgd, addr);
    if (pud_none(*pud) || pud_bad(*pud))
        return false;
    pmd = pmd_offset(pud, addr);
    if (pmd_none(*pmd) || pmd_bad(*pmd))
        return false;
    pte     = pte_offset_map(pmd, addr);
    present = pte_present(*pte);
    pte_unmap(pte);
    return present;
}

static MI_BOOL sys_bad_address(const void *va)
{
    DBG_INFO(__LINE__, "%px is not mapped, mm:%p, active_mm:%p, pid:%d, tgid:%d, flags:%d, name:%s\n", va,
             current->mm, current->active_mm, current->pid, current->tgid, current->flags & PF_EXITING,
             current->comm);
    return TRUE;
}

MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va, MI_U32 u32Size)
{
    unsigned long          addr = (unsigned long)va;
    struct mm_struct *     mm   = current->mm;
    struct vm_area_struct *vma;
    bool                   inside;

    if (!va || !mm || !sys_page_present(pgd_offset(mm, addr), addr))
        return sys_bad_address(va);
    down_read(&mm->mmap_sem);
    vma    = find_vma(mm, addr);
    inside = vma && vma->vm_end - addr >= u32Size;
    up_read(&mm->mmap_sem);
    if (inside)
        return FALSE;
    DBG_WRN(__LINE__, "0x%lx with size 0x%x is not inside one mapping\n", addr, u32Size);
    return sys_bad_address(va);
}

MI_BOOL MI_SYS_Is_KernVa_Invalid(void *va, MI_U32 u32Size)
{
    unsigned long addr = (unsigned long)va;

    if (addr < PAGE_OFFSET)
    {
        DBG_ERR(__LINE__, "va:%px is not in kernel range, u32Size:%u\n", va, u32Size);
        return TRUE;
    }
    if (sys_page_present(msys_get_pgd_offset_k(addr), addr))
        return FALSE;
    return sys_bad_address(va);
}

MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr)
{
    if (!is_vmalloc_addr(pVirtAddr) || vmalloc_to_page(pVirtAddr))
        return FALSE;
    DBG_ERR(__LINE__, "output buffer %px is not mapped any more\n", pVirtAddr);
    return TRUE;
}

MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr)
{
    unsigned long          addr = (unsigned long)pVirAddr;
    struct mm_struct *     mm   = current->mm;
    struct vm_area_struct *vma;
    unsigned long          pfn;
    int                    ret = -EFAULT;

    *pPhyAddr = 0;
    if (!mm)
        return MI_ERR_SYS_UNEXIST;
    down_read(&mm->mmap_sem);
    vma = find_vma(mm, addr);
    if (vma && addr >= vma->vm_start)
        ret = follow_pfn(vma, addr, &pfn);
    up_read(&mm->mmap_sem);
    if (ret)
    {
        DBG_WRN(__LINE__, "no physical address for 0x%lx: %d\n", addr, ret);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    *pPhyAddr = CamOsMemPhysToMiu(__pfn_to_phys(pfn) + offset_in_page(addr));
    return MI_SUCCESS;
}

void *MI_SYS_PROC_FuncName(void)
{
    return __builtin_return_address(0);
}

void MI_SYS_PROC_BugOn(MI_U32 u32Line)
{
    CamOsPrintf("[%ps][%d] BUGON!\n", __builtin_return_address(0), u32Line);
    CamOsPanic("BUG!");
}

void *MI_SYS_FileGet(MI_S32 s32Fd)
{
    return fget(s32Fd);
}

void *MI_SYS_FilePrivGet(void *filp)
{
    return ((struct file *)filp)->private_data;
}

void MI_SYS_FilePut(void *filp)
{
    fput(filp);
}

EXPORT_SYMBOL(g_miSysInternalApis);
EXPORT_SYMBOL(MHAL_CMDQ_GetApis);
EXPORT_SYMBOL(MI_COMMON_WakeUpClient);
EXPORT_SYMBOL(MI_SYS_POLL_GetPoll);
EXPORT_SYMBOL(MI_SYS_POLL_ReleasePollFd);
EXPORT_SYMBOL(MI_SYS_PROC_BugOn);
EXPORT_SYMBOL(MI_SYS_PROC_CommonRealGetSelfDir);
EXPORT_SYMBOL(MI_SYS_PROC_FuncName);
EXPORT_SYMBOL(MI_SYS_PROC_Print);
EXPORT_SYMBOL(MI_SYS_ShowAllTask);

MI_MODULE(sys);
