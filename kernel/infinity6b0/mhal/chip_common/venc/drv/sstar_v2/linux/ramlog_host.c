#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6b0/fwVPU_if.h"
#include "cam_sysfs.h"

#define RAMLOG_MAGIC 0xaa55

typedef struct
{
    int msg_idx;
    unsigned int length;
    unsigned int next_offset;
    int level;
} ram_msg;

typedef struct
{
    long long unsigned int ram_addr;
    long long unsigned int msg_start;
    int wr_state;
    int ram_length;
    int msg_length;
    int msg_num;
    int r_offset;
    int magic;
    int w_offset;
    int w_req;
    int log_count;
} ramlog_info;

typedef struct
{
    void *virt;
    unsigned int size;
    int is_init;
} ramlog_cache;

typedef struct
{
    CamOsThread thread;
    int ramlog_thread_run;
    int ramlog_enable;
    int idx;
} RamlogContext;

struct ramlog_attribute
{
    void *dev;
    struct kobj_attribute attr;
};

typedef struct ramlog_attribute ramlog_attribute;

ram_msg *get_next_msg(int offset, ramlog_info *ramlog_mm);
int print_idx(void *addr, int *idx);
int RamlogHandler(void *context);
int create_ramlog_thread(void);
static ssize_t ramlog_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf);
static ssize_t ramlog_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count);
void create_ramlog(void);
void ramlog_release_mem(void);
void ramlog_release_sysfs(void);

vpuBuffer_t g_ramlog_vdb;

extern struct kobject *venc_sys;

static ramlog_cache ram_cache;

static CamOsMutex_t ramlog_mutex;

static RamlogContext s_RamlogContext;

ram_msg *get_next_msg(int offset, ramlog_info *ramlog_mm)
{
    ram_msg *msg = (ram_msg *)(unsigned long)(ramlog_mm->msg_start + offset);

    if (ramlog_mm == NULL)
        return NULL;

    if (msg->next_offset == -1)
        return NULL;

    return (ram_msg *)(unsigned long)(ramlog_mm->msg_start + msg->next_offset);
}

int print_idx(void *addr, int *idx)
{
    int iVar1;
    void *pvVar2;
    void *pvVar3;
    int iVar4;
    void *pvVar5;
    int iVar6;
    int iVar7;

    iVar7 = *(int *)((int)addr + 0x20);
    iVar6 = *(int *)((int)addr + 8);
    pvVar2 = (void *)(iVar7 + iVar6);
    if ((((addr < pvVar2) && (pvVar5 = (void *)(*(int *)((int)addr + 0x14) + (int)addr), pvVar2 <= pvVar5)) && (pvVar3 = (void *)(*(int *)((int)pvVar2 + 4) + (int)pvVar2), pvVar3 <= pvVar5)) && ((addr < pvVar3 && (*(int *)(iVar7 + iVar6) <= *(int *)((int)addr + 0x30)))))
    {
        *(u8 *)((int)pvVar3 + -1) = 0;
        iVar4 = *(int *)(iVar7 + iVar6);
        iVar1 = *idx;
        if (iVar1 < iVar4)
        {
            if (iVar1 != -1)
            {
                *idx = iVar4;
                iVar4 = *(int *)(iVar7 + iVar6);
            }
        }
        else if (iVar1 != -1)
        {
            return 0;
        }
        CamOsPrintf("%d:%s\n",iVar4,(int)pvVar2 + 0x10);
        return 0;
    }
    return -1;
}

int RamlogHandler(void *context)
{
    uint32 uVar1;
    ramlog_info *ramlog_mm;
    u32 uVar3;
    char *pcVar4;
    ram_msg *prVar5;
    int iVar6;
    int iVar7;
    int iVar10;

    iVar10 = 0;
    do
    {
        while ( true )
        {
            if ((s_RamlogContext.ramlog_enable == 0) || (ram_cache.is_init != 0))
            {
                s_RamlogContext.ramlog_thread_run = 0;
                CamOsPrintf("ramlog thread exit!!!\n");
                return 1;
            }
            if (g_ramlog_vdb.virt_addr == 0)
            {
                ramlog_mm = (ramlog_info *)CamOsMemAlloc(ram_cache.size);
                uVar3 = ram_cache.size;
            }
            else
            {
                ramlog_mm = (ramlog_info *)CamOsMemAlloc(g_ramlog_vdb.size);
                uVar3 = g_ramlog_vdb.size;
            }
            if (ramlog_mm == NULL)
                CamOsPrintf("%s alloc mem fail %d\n", __FUNCTION__, g_ramlog_vdb.size);
            for (; iVar10 < 3; iVar10 = iVar10 + 1)
            {
                CamOsMutexLock(&ramlog_mutex);
                if (g_ramlog_vdb.virt_addr != 0)
                {
                    memcpy(ramlog_mm,(void *)g_ramlog_vdb.virt_addr,g_ramlog_vdb.size);
                    CamOsSmpMemoryBarrier();
                    iVar6 = *(int *)(g_ramlog_vdb.virt_addr + 0x20);
                    iVar7 = *(int *)(g_ramlog_vdb.virt_addr + 0x30);
                }
                else
                {
                    memcpy(ramlog_mm,ram_cache.virt,ram_cache.size);
                    iVar6 = ramlog_mm->r_offset;
                    iVar7 = ramlog_mm->log_count;
                }
                CamOsMutexUnlock(&ramlog_mutex);
                CamOsSmpMemoryBarrier();
                if (((ramlog_mm->wr_state == 0) && (ramlog_mm->r_offset == iVar6)) && (ramlog_mm->log_count == iVar7))
                    goto LAB_0006b2e0;
                CamOsMsSleep(100);
            }
            if (iVar10 != 3)
                break;
        LAB_0006b2ea:
            CamOsMemRelease(ramlog_mm);
            iVar10 = 0;
        }
    LAB_0006b2e0:
        if (((ramlog_mm->magic != 0xaa55) || (ramlog_mm->log_count == 0)) || (ramlog_mm->ram_length != uVar3))
            goto LAB_0006b2ea;
        ramlog_mm->msg_start = ramlog_mm->msg_start - ramlog_mm->ram_addr + (u32)ramlog_mm;
        ramlog_mm->ram_addr = (u32)ramlog_mm;
        uVar3 = 0;
        do
        {
            iVar6 = print_idx(ramlog_mm,&s_RamlogContext.idx);
            if (iVar6 < 0)
            {
                pcVar4 = "err buf data0\n";
                s_RamlogContext.idx = 0;
                goto LAB_0006b352;
            }
            prVar5 = get_next_msg(ramlog_mm->r_offset,ramlog_mm);
            uVar1 = g_ramlog_vdb.size;
            if (prVar5 == NULL)
                goto LAB_0006b356;
            uVar3 = uVar3 + 1;
            ramlog_mm->r_offset = (int)prVar5 - (int)ramlog_mm->msg_start;
        } while (((uVar1 == 0) || (uVar3 <= uVar1)) && ((ram_cache.is_init == 0 || (uVar3 <= ram_cache.size))));
        pcVar4 = "err buf data\n";
    LAB_0006b352:
        CamOsPrintf(pcVar4);
    LAB_0006b356:
        CamOsMemRelease(ramlog_mm);
        CamOsMsSleep(300);
    } while ( true );
}

int create_ramlog_thread(void)
{
    if (s_RamlogContext.ramlog_thread_run == 1)
        return 1;
    s_RamlogContext.ramlog_thread_run = 1;
    if (CamOsThreadCreate(&s_RamlogContext.thread, NULL, (void *)RamlogHandler, NULL) != CAM_OS_OK)
    {
        CamOsPrintf("Fail to create Thread.\n");
        return 0;
    }
    CamOsThreadWakeUp(s_RamlogContext.thread);
    return 1;
}

static ssize_t ramlog_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    unsigned long uVar2;
    ramlog_info *ramlog_mm;
    ram_msg *prVar3;
    u32 uVar4;
    int iVar7;
    int iVar8;
    int iVar9;
    int local_2c;

    local_2c = -1;
    if (g_ramlog_vdb.virt_addr != 0)
    {
        ramlog_mm = (ramlog_info *)CamOsMemAlloc(g_ramlog_vdb.size);
        uVar4 = g_ramlog_vdb.size;
    }
    else
    {
        ramlog_mm = (ramlog_info *)CamOsMemAlloc(ram_cache.size);
        uVar4 = ram_cache.size;
    }
    if (ramlog_mm == NULL)
    {
        CamOsPrintf("%s alloc mem fail %d\n", __FUNCTION__, g_ramlog_vdb.size);
        return 0;
    }
    iVar7 = 0;
    do
    {
        CamOsMutexLock(&ramlog_mutex);
        if (g_ramlog_vdb.virt_addr != 0)
        {
            memcpy(ramlog_mm,(void *)g_ramlog_vdb.virt_addr,g_ramlog_vdb.size);
            uVar2 = g_ramlog_vdb.virt_addr;
            CamOsSmpMemoryBarrier();
            iVar9 = *(int *)(uVar2 + 0x20);
            iVar8 = *(int *)(uVar2 + 0x30);
        }
        else
        {
            memcpy(ramlog_mm,ram_cache.virt,ram_cache.size);
            iVar9 = ramlog_mm->r_offset;
            iVar8 = ramlog_mm->log_count;
        }
        CamOsMutexUnlock(&ramlog_mutex);
        CamOsSmpMemoryBarrier();
        if (((ramlog_mm->wr_state == 0) && (ramlog_mm->r_offset == iVar9)) && (ramlog_mm->log_count == iVar8))
        {
            if (ramlog_mm->magic == 0xaa55 && iVar8 != 0 && ramlog_mm->ram_length == uVar4)
            {
                ramlog_mm->msg_start = ramlog_mm->msg_start - ramlog_mm->ram_addr + (u32)ramlog_mm;
                ramlog_mm->ram_addr = (u32)ramlog_mm;
                uVar4 = 0;
                goto LAB_0006b4dc;
            }
            break;
        }
        iVar7 = iVar7 + 1;
        CamOsMsSleep(100);
    } while (iVar7 != 3);
    CamOsPrintf("print retry %d mag:%x log count:%d size: %d ram_length: %d\n", iVar7, ramlog_mm->magic, ramlog_mm->log_count, uVar4, ramlog_mm->ram_length);
    CamOsHexdump((char *)ramlog_mm,uVar4);
    CamOsMemRelease(ramlog_mm);
    return 0;
    while ( true )
    {
        uVar4 = uVar4 + 1;
        ramlog_mm->r_offset = (int)prVar3 - (int)ramlog_mm->msg_start;
        if (((g_ramlog_vdb.size != 0) && (g_ramlog_vdb.size < uVar4)) || ((ram_cache.is_init != 0 && (ram_cache.size < uVar4))))
            break;
    LAB_0006b4dc:
        iVar7 = print_idx(ramlog_mm,&local_2c);
        if (iVar7 < 0)
        {
            CamOsPrintf("buf data err\n");
            return 0;
        }
        prVar3 = get_next_msg(ramlog_mm->r_offset,ramlog_mm);
        if (prVar3 == NULL)
        {
            CamOsMemRelease(ramlog_mm);
            return 0;
        }
    }
    CamOsPrintf("err buf data\n");
    CamOsMemRelease(ramlog_mm);
    return 0;
}

static ssize_t ramlog_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    s_RamlogContext.ramlog_enable = !s_RamlogContext.ramlog_enable;
    if (s_RamlogContext.ramlog_enable && !ram_cache.is_init)
        create_ramlog_thread();
    return count;
}

ramlog_attribute ramlog_attr = {NULL, {{"ramlog", 384}, ramlog_show, ramlog_store}};

static struct kobject *ramlog_sys;

static const struct attribute *ramlog_attrs[2] = {(void *)((char *)&ramlog_attr + 4)};

static int is_init_sys;

void create_ramlog(void)
{
    u32 uVar1;

    CamOsMutexInit(&ramlog_mutex);
    s_RamlogContext.ramlog_enable = 0;
    s_RamlogContext.idx = 0;
    CamOsMutexLock(&ramlog_mutex);
    if (g_ramlog_vdb.virt_addr != 0)
    {
        if (g_ramlog_vdb.size != 0)
        {
            __memzero((void *)g_ramlog_vdb.virt_addr,g_ramlog_vdb.size);
        }
        if (ram_cache.is_init != 0)
        {
            CamOsMemRelease(ram_cache.virt);
            ram_cache.virt = NULL;
            ram_cache.size = 0;
            ram_cache.is_init = 0;
        }
    }
    CamOsMutexUnlock(&ramlog_mutex);
    if (is_init_sys == 0)
    {
        if (venc_sys != NULL)
        {
            ramlog_sys = venc_sys;
        }
        if (ramlog_sys == NULL)
        {
            ramlog_sys = CamKobjectCreateAndAdd("ram_log",NULL);
        }
        if ((ramlog_sys != NULL) && (uVar1 = CamSysfsCreateFiles(ramlog_sys,ramlog_attrs), uVar1 != 0))
        {
            CamOsPrintf("create ramlog fail\n");
        }
        is_init_sys = 1;
    }
}

void ramlog_release_mem(void)
{
    if (ramlog_sys != NULL)
    {
        ram_cache.virt = (void *)CamOsMemAlloc(g_ramlog_vdb.size);
        if ((ram_cache.virt != NULL) && (g_ramlog_vdb.virt_addr != 0))
        {
            memcpy(ram_cache.virt,(void *)g_ramlog_vdb.virt_addr,g_ramlog_vdb.size);
            ram_cache.size = g_ramlog_vdb.size;
            ram_cache.is_init = 1;
        }
        CamOsMutexLock(&ramlog_mutex);
        g_ramlog_vdb.virt_addr = 0;
        g_ramlog_vdb.phys_addr = 0;
        g_ramlog_vdb.base = 0;
        g_ramlog_vdb.size = 0;
        CamOsMutexUnlock(&ramlog_mutex);
    }
    CamOsMutexDestroy(&ramlog_mutex);
}

void ramlog_release_sysfs(void)
{
    if (ramlog_sys != NULL)
    {
        CamSysfsRemoveFiles(ramlog_sys,ramlog_attrs);
        if (ram_cache.is_init != 0)
        {
            CamOsMemRelease(ram_cache.virt);
            __memzero(&ram_cache,0xc);
        }
        if (ramlog_sys != venc_sys)
        {
            kobject_put(ramlog_sys);
        }
        ramlog_sys = NULL;
        is_init_sys = 0;
    }
}
