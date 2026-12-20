#include "../../../hal/m6/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/string.h>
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

static inline ram_msg *get_next_msg(int offset, ramlog_info *ramlog_mm);
static int print_idx(void *addr, int *idx);
static int RamlogHandler(void *context);
static inline int create_ramlog_thread(void);
static ssize_t ramlog_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf);
static ssize_t ramlog_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count);
void create_ramlog(void);
void ramlog_release_mem(void);
void ramlog_release_sysfs(void);

extern struct kobject *venc_sys;

static ramlog_cache ram_cache;

static CamOsMutex_t ramlog_mutex;

static RamlogContext s_RamlogContext;

static inline ram_msg *get_next_msg(int offset, ramlog_info *ramlog_mm)
{
    ram_msg *msg = (ram_msg *)(unsigned long)(ramlog_mm->msg_start + offset);

    if (ramlog_mm == NULL)
        return NULL;

    if (msg->next_offset == -1)
        return NULL;

    return (ram_msg *)(unsigned long)(ramlog_mm->msg_start + msg->next_offset);
}

static int print_idx(void *addr, int *idx)
{
    ramlog_info *info = (ramlog_info *)addr;
    ram_msg *msg = (ram_msg *)(unsigned long)(info->msg_start + info->r_offset);

    if ((void *)msg <= addr || (void *)msg > addr + info->ram_length
        || (void *)msg + msg->length > addr + info->ram_length || (void *)msg + msg->length <= addr
        || msg->msg_idx > info->log_count)
        return -1;

    *((char *)msg + msg->length - 1) = 0;

    if (*idx != -1)
    {
        if (msg->msg_idx <= *idx)
            return 0;
        *idx = msg->msg_idx;
    }

    CamOsPrintf("%d:%s\n", msg->msg_idx, (char *)(msg + 1));

    return 0;
}

static int RamlogHandler(void *context)
{
    ramlog_info *ramlog_mm, *verify_info;
    int size, verify_r, verify_count;
    int retry = 0, ret, count;
    ram_msg *msg_idx;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);
    vpuBuffer_t ramlog_vdb = pcodec3_device->ramlog_vdb;

    while (s_RamlogContext.ramlog_enable && !ram_cache.is_init)
    {
        if (ramlog_vdb.virt_addr)
        {
            ramlog_mm = CamOsMemAlloc(ramlog_vdb.size);
            size = ramlog_vdb.size;
        }
        else
        {
            ramlog_mm = CamOsMemAlloc(ram_cache.size);
            size = ram_cache.size;
        }

        if (!ramlog_mm)
        {
            CamOsPrintf("%s alloc mem fail %d\n", __FUNCTION__, ramlog_vdb.size);
            CamOsMsSleep(100);
            continue;
        }

        while (retry < 3)
        {
            CamOsMutexLock(&ramlog_mutex);
            if (ramlog_vdb.virt_addr)
            {
                verify_info = (ramlog_info *)ramlog_vdb.virt_addr;
                memcpy(ramlog_mm, (void *)ramlog_vdb.virt_addr, ramlog_vdb.size);
                CamOsSmpMemoryBarrier();
                verify_r = verify_info->r_offset;
                verify_count = verify_info->log_count;
            }
            else
            {
                memcpy(ramlog_mm, ram_cache.virt, ram_cache.size);
                verify_r = ramlog_mm->r_offset;
                verify_count = ramlog_mm->log_count;
            }
            CamOsMutexUnlock(&ramlog_mutex);
            CamOsSmpMemoryBarrier();
            if (ramlog_mm->wr_state == 0 && ramlog_mm->r_offset == verify_r && ramlog_mm->log_count == verify_count)
                break;

            retry++;
            CamOsMsSleep(100);
        }

        if (retry == 3 || ramlog_mm->magic != RAMLOG_MAGIC || ramlog_mm->log_count == 0
            || ramlog_mm->ram_length != size)
        {
            CamOsMemRelease(ramlog_mm);
            retry = 0;
            continue;
        }

        ramlog_mm->msg_start = ramlog_mm->msg_start + ((unsigned long)ramlog_mm - ramlog_mm->ram_addr);
        ramlog_mm->ram_addr = (unsigned long)ramlog_mm;
        count = 0;

        while (1)
        {
            ret = print_idx(ramlog_mm, &s_RamlogContext.idx);
            if (ret < 0)
            {
                s_RamlogContext.idx = 0;
                CamOsPrintf("err buf data0\n");
                break;
            }

            msg_idx = get_next_msg(ramlog_mm->r_offset, ramlog_mm);
            if (!msg_idx)
                break;

            ramlog_mm->r_offset = (unsigned long)msg_idx - (unsigned long)ramlog_mm->msg_start;
            count++;
            if ((ramlog_vdb.size && count > ramlog_vdb.size)
                || (ram_cache.is_init && count > ram_cache.size))
            {
                CamOsPrintf("err buf data\n");
                break;
            }
        }

        CamOsMemRelease(ramlog_mm);

        CamOsMsSleep(300);
    }

    s_RamlogContext.ramlog_thread_run = 0;
    CamOsPrintf("ramlog thread exit!!!\n");

    return 1;
}

static inline int create_ramlog_thread(void)
{
    int ret;

    if (s_RamlogContext.ramlog_thread_run == 1)
        return 1;

    s_RamlogContext.ramlog_thread_run = 1;
    ret = CamOsThreadCreate(&s_RamlogContext.thread, NULL, (void *)RamlogHandler, NULL);

    if (ret != CAM_OS_OK)
    {
        CamOsPrintf("Fail to create Thread.\n");
        return 0;
    }

    CamOsThreadWakeUp(s_RamlogContext.thread);

    return 1;
}

static ssize_t ramlog_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    int retry = 0, ret, idx = -1, count;
    int size, verify_r, verify_count;
    ram_msg *msg_idx;
    ramlog_info *ramlog_mm, *verify_info;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);
    vpuBuffer_t ramlog_vdb = pcodec3_device->ramlog_vdb;

    if (ramlog_vdb.virt_addr)
    {
        ramlog_mm = CamOsMemAlloc(ramlog_vdb.size);
        size = ramlog_vdb.size;
    }
    else
    {
        ramlog_mm = CamOsMemAlloc(ram_cache.size);
        size = ram_cache.size;
    }

    if (!ramlog_mm)
    {
        CamOsPrintf("%s alloc mem fail %d\n", __FUNCTION__, ramlog_vdb.size);
        return 0;
    }

    while (retry < 3)
    {
        CamOsMutexLock(&ramlog_mutex);
        if (ramlog_vdb.virt_addr)
        {
            verify_info = (ramlog_info *)ramlog_vdb.virt_addr;
            memcpy(ramlog_mm, (void *)ramlog_vdb.virt_addr, ramlog_vdb.size);
            CamOsSmpMemoryBarrier();
            verify_r = verify_info->r_offset;
            verify_count = verify_info->log_count;
        }
        else
        {
            memcpy(ramlog_mm, ram_cache.virt, ram_cache.size);
            verify_r = ramlog_mm->r_offset;
            verify_count = ramlog_mm->log_count;
        }
        CamOsMutexUnlock(&ramlog_mutex);
        CamOsSmpMemoryBarrier();
        if (ramlog_mm->wr_state == 0 && ramlog_mm->r_offset == verify_r && ramlog_mm->log_count == verify_count)
            break;

        retry++;
        CamOsMsSleep(100);
    }

    if (retry == 3 || ramlog_mm->magic != RAMLOG_MAGIC || ramlog_mm->log_count == 0
        || ramlog_mm->ram_length != size)
    {
        CamOsPrintf("print retry %d mag:%x log count:%d size: %d ram_length: %d\n", retry, ramlog_mm->magic,
                    ramlog_mm->log_count, size, ramlog_mm->ram_length);
        CamOsHexdump((char *)ramlog_mm, size);
        goto exit;
    }

    ramlog_mm->msg_start = ramlog_mm->msg_start + ((unsigned long)ramlog_mm - ramlog_mm->ram_addr);
    ramlog_mm->ram_addr = (unsigned long)ramlog_mm;
    count = 0;

    while (1)
    {
        ret = print_idx(ramlog_mm, &idx);
        if (ret < 0)
        {
            CamOsPrintf("buf data err\n");
            return 0;
        }

        msg_idx = get_next_msg(ramlog_mm->r_offset, ramlog_mm);
        if (!msg_idx)
            break;

        ramlog_mm->r_offset = (unsigned long)msg_idx - (unsigned long)ramlog_mm->msg_start;
        count++;
        if ((ramlog_vdb.size && count > ramlog_vdb.size) || (ram_cache.is_init && count > ram_cache.size))
        {
            CamOsPrintf("err buf data\n");
            break;
        }
    }

exit:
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

ramlog_attribute ramlog_attr = {
    .attr = __ATTR(ramlog, 0600, ramlog_show, ramlog_store),
};

static struct kobject *ramlog_sys = NULL;

static const struct attribute *ramlog_attrs[] = {
    &ramlog_attr.attr.attr,
    NULL,
};

static int is_init_sys = 0;

void create_ramlog(void)
{
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);
    vpuBuffer_t ramlog_vdb = pcodec3_device->ramlog_vdb;

    CamOsMutexInit(&ramlog_mutex);
    s_RamlogContext.ramlog_enable = 0;
    s_RamlogContext.idx = 0;
    CamOsMutexLock(&ramlog_mutex);
    if (ramlog_vdb.virt_addr)
    {
        if (ram_cache.is_init)
        {
            CamOsMemRelease(ram_cache.virt);
            ram_cache.virt = NULL;
            ram_cache.size = 0;
            ram_cache.is_init = 0;
        }
    }
    CamOsMutexUnlock(&ramlog_mutex);
    if (!is_init_sys)
    {
        if (venc_sys)
            ramlog_sys = venc_sys;
        else if (!ramlog_sys)
            ramlog_sys = CamKobjectCreateAndAdd("ram_log", NULL);

        if (ramlog_sys)
        {
            if (CamSysfsCreateFiles(ramlog_sys, ramlog_attrs))
                CamOsPrintf("create ramlog fail\n");
        }
        is_init_sys = 1;
    }

    if (s_RamlogContext.ramlog_enable)
    {
        create_ramlog_thread();
    }
}

void ramlog_release_mem(void)
{
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);
    vpuBuffer_t ramlog_vdb;

    if (ramlog_sys)
    {
        ramlog_vdb = pcodec3_device->ramlog_vdb;
        ram_cache.virt = CamOsMemAlloc(ramlog_vdb.size);
        if (ram_cache.virt && ramlog_vdb.virt_addr)
        {
            memcpy(ram_cache.virt, (void *)ramlog_vdb.virt_addr, ramlog_vdb.size);
            ram_cache.size = ramlog_vdb.size;
            ram_cache.is_init = 1;
        }
        CamOsMutexLock(&ramlog_mutex);

        CamOsMutexUnlock(&ramlog_mutex);
    }
    CamOsMutexDestroy(&ramlog_mutex);
}

void ramlog_release_sysfs(void)
{
    if (ramlog_sys)
    {
        CamSysfsRemoveFiles(ramlog_sys, ramlog_attrs);
        if (ram_cache.is_init)
        {
            CamOsMemRelease(ram_cache.virt);
            ram_cache.virt = NULL;
            ram_cache.size = 0;
            ram_cache.is_init = 0;
        }

        if (ramlog_sys != venc_sys)
            kobject_put(ramlog_sys);

        is_init_sys = 0;
        ramlog_sys = NULL;
    }
}
