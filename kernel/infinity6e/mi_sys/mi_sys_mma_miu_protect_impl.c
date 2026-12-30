#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>

#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_mma_heap_impl.h"
#include "mdrv_miu.h"
#include "mstar_chip.h"
#include "mi_sys_debug.h"

unsigned short *g_kernel_protect_client_id;
unsigned short *g_kernel_real_protect_client_id;

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define INVALID_PHY_ADDR 0xFFFFFFFFUL

typedef enum
{
    MIU_BLOCK_IDLE = 0,
    MIU_BLOCK_BUSY = 1,
} MIU_PROTECT_BLOCK_STATUS;

struct MIU_ProtectRanges
{
    unsigned char miu;
    MIU_PROTECT_BLOCK_STATUS miuBlockStatus[4];
    unsigned int krange_num;
    struct CamOsListHead_t list_head;
    CamOsMutex_t lock;
};

typedef struct
{
    unsigned char miuBlockIndex;
    unsigned long start_cpu_bus_pa;
    unsigned long length;
    struct CamOsListHead_t list_node;
} MIU_ProtectRange;

extern unsigned long lx_mem_addr;
extern unsigned long lx_mem_size;
extern unsigned long lx_mem2_addr;
extern unsigned long lx_mem2_size;
extern unsigned long lx_mem3_addr;
extern unsigned long lx_mem3_size;
extern unsigned int u8_MiuWhiteListNum;
extern struct CamOsListHead_t g_mma_heap_list;
extern CamOsTsem_t g_mma_list_semlock;

int g_kprotect_enabled = 1;

static struct MIU_ProtectRanges glob_miu_kranges[3];

static inline void cpu_bus_addr_to_MiuOffset(unsigned long cpu_bus_addr, unsigned int *miu, unsigned long *offset)
{
    if (cpu_bus_addr >= ARM_MIU2_BUS_BASE)
    {
        *miu = 2;
        *offset = cpu_bus_addr - ARM_MIU2_BUS_BASE;
    }
    else if (cpu_bus_addr >= ARM_MIU1_BUS_BASE)
    {
        *miu = 1;
        *offset = cpu_bus_addr - ARM_MIU1_BUS_BASE;
    }
    else if (cpu_bus_addr >= ARM_MIU0_BUS_BASE)
    {
        *miu = 0;
        *offset = cpu_bus_addr - ARM_MIU0_BUS_BASE;
    }
    else
    {
        CamOsPrintf("\033[35mFunction = %s, Line = %d, Error, Unknown MIU, for cpu_bus_addr is 0x%lX\033[m\n",
                    __FUNCTION__, 122, cpu_bus_addr);
        *miu = 0xFF;
    }
}

static bool _miu_kernel_protect(unsigned char miuBlockIndex, short unsigned int *pu8ProtectId, unsigned long start,
                                unsigned long end, int flag)
{
    bool ret = TRUE;

    MI_SYS_BUG_ON(132, !g_kernel_protect_client_id);

    if (g_kprotect_enabled)
        ret = MDrv_MIU_Protect(miuBlockIndex, g_kernel_protect_client_id, start, end, flag);
    else
        CamOsPrintf("ignore kernel miu protect on mma heap!!!\n");

    return ret;
}

static int _insertKRange(int miu_index, unsigned long lx_addr, unsigned long lx_length)
{
    MIU_ProtectRange *krange;

    if (!g_kprotect_enabled)
        return 0;

    if (!CAM_OS_LIST_EMPTY(&glob_miu_kranges[miu_index].list_head))
    {
        krange = CAM_OS_LIST_LAST_ENTRY(&glob_miu_kranges[miu_index].list_head, MIU_ProtectRange, list_node);
        if (krange->start_cpu_bus_pa + krange->length == lx_addr)
        {
            _miu_kernel_protect(krange->miuBlockIndex, g_kernel_protect_client_id, krange->start_cpu_bus_pa, lx_addr, 0);
            krange->length += lx_length;
            _miu_kernel_protect(krange->miuBlockIndex, g_kernel_protect_client_id, krange->start_cpu_bus_pa,
                                krange->start_cpu_bus_pa + krange->length, 1);
            return 0;
        }
    }

    return -1;
}

static int idleBlockIndx(struct MIU_ProtectRanges *pranges)
{
    int index;

    for (index = 0; index < 4; index++)
    {
        if (pranges->miuBlockStatus[index] == MIU_BLOCK_IDLE)
            return index;
    }

    return -1;
}

int mi_sys_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId, unsigned long start,
                         unsigned long end, int flag)
{
    bool bProtect_ret;
    struct MIU_ProtectRanges *pranges;
    unsigned short au8ClearProId[1] = {0};
    MIU_ProtectRange *range;
    unsigned short au8SetProId[16];
    unsigned char uclength;
    char *dString[16];
    char *ps8After;
    int ret = 0;

    memset(au8SetProId, 0, sizeof(au8SetProId));
    ps8After = NULL;

    if (miu_number >= 3 || !pu8ProtectId || miu_block_id >= 4)
        return -4;

    for (uclength = 0; uclength < 16; uclength++)
    {
        dString[uclength] = strsep(&pu8ProtectId, ",");
        if (!dString[uclength])
            break;
        au8SetProId[uclength] = CamOsStrtoul(dString[uclength], &ps8After, 0);
        CamOsPrintf("au8SetProId[%d]:0x%x\n", uclength, au8SetProId[uclength]);
    }

    CamOsPrintf("miu_number:%d,start:0x%lx,end:0x%lx,flag:%d\n", miu_number, start, end, flag);

    pranges = &glob_miu_kranges[miu_number];
    CamOsMutexLock(&pranges->lock);

    if (flag == 0)
    {
        if (pranges->miuBlockStatus[miu_block_id] == MIU_BLOCK_IDLE)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -2;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->miuBlockIndex == miu_block_id)
                break;
        }

        bProtect_ret = MDrv_MIU_Protect(miu_block_id, au8ClearProId, range->start_cpu_bus_pa,
                                        range->start_cpu_bus_pa + range->length, 0);
        if (!bProtect_ret)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -3;
        }

        CAM_OS_LIST_DEL(&range->list_node);
        CamOsMemRelease(range);
        pranges->krange_num--;
        pranges->miuBlockStatus[miu_block_id] = MIU_BLOCK_IDLE;
    }
    else if (flag == 1)
    {
        if (pranges->miuBlockStatus[miu_block_id] == MIU_BLOCK_BUSY)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -1;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->miuBlockIndex == miu_block_id)
                break;
        }

        bProtect_ret = MDrv_MIU_Protect(miu_block_id, au8SetProId, start, end, 1);
        if (!bProtect_ret)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -3;
        }

        range = CamOsMemAlloc(sizeof(MIU_ProtectRange));
        if (!range)
        {
            CamOsPrintf("\nno memory\n");
            CamOsMutexUnlock(&pranges->lock);
            return -5;
        }

        range->miuBlockIndex = miu_block_id;
        range->start_cpu_bus_pa = start;
        range->length = end - start;
        CAM_OS_INIT_LIST_HEAD(&range->list_node);
        CAM_OS_LIST_ADD(&range->list_node, &pranges->list_head);
        pranges->krange_num++;
        pranges->miuBlockStatus[miu_block_id] = MIU_BLOCK_BUSY;
    }

    CamOsMutexUnlock(&pranges->lock);
    return ret;
}
EXPORT_SYMBOL(mi_sys_SetMiuProtect);

int mi_sys_setMiuProtectMMa(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag)
{
    mi_sys_mma_allocator_t *pst_mma_allocator;
    struct CamOsListHead_t *pos, *q;
    unsigned long offset;
    int miu_index;
    MI_S32 s32Ret;

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(317, pst_mma_allocator->u32MagicNumber!=__MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(318, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));

        if (!strcmp(pst_mma_allocator->heap_name, pu8MmaHeapName))
        {
            MI_U8 au8ProtectId[128];
            MI_U8 au8ProtectIdCopy[64];
            struct MIU_ProtectRanges *pranges;
            MIU_ProtectRange *range;
            int miuBlockIndex = -1;
            int index;

            cpu_bus_addr_to_MiuOffset(pst_mma_allocator->heap_base_cpu_bus_addr, &miu_index, &offset);
            memset(au8ProtectId, 0, sizeof(au8ProtectId));
            memset(au8ProtectIdCopy, 0, sizeof(au8ProtectIdCopy));

            for (index = 0; index < u32ClientIdNum; index++)
            {
                if (index == 0)
                    sprintf(au8ProtectId, "%u", au32ClientId[index]);
                else
                    sprintf(au8ProtectId, "%s,%u", au8ProtectIdCopy, au32ClientId[index]);
                strncpy(au8ProtectIdCopy, au8ProtectId,
                        strlen(au8ProtectId) > sizeof(au8ProtectIdCopy) - 1 ? sizeof(au8ProtectIdCopy) - 1 : strlen(au8ProtectId));
            }

            pranges = &glob_miu_kranges[miu_index];
            CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
            {
                if (range->start_cpu_bus_pa == pst_mma_allocator->heap_base_cpu_bus_addr && range->length == pst_mma_allocator->length)
                {
                    if (flag)
                    {
                        s32Ret = MI_SUCCESS;
                        goto EXIT;
                    }
                    miuBlockIndex = range->miuBlockIndex;
                    break;
                }
            }

            if (flag)
                miuBlockIndex = idleBlockIndx(pranges);

            if (miuBlockIndex > 3)
                break;

            s32Ret = mi_sys_SetMiuProtect(miu_index, miuBlockIndex, au8ProtectId, pst_mma_allocator->heap_base_cpu_bus_addr,
                                          pst_mma_allocator->heap_base_cpu_bus_addr + pst_mma_allocator->length, flag);
EXIT:
            CamOsTsemUp(&g_mma_list_semlock);
            return s32Ret;
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);
    return MI_ERR_SYS_FAILED;
}
EXPORT_SYMBOL(mi_sys_setMiuProtectMMa);

int mi_sys_ResumeMiuProtect(void)
{
    struct MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range;
    int ret = 0;
    int miu_index;
    bool protect_ret;

    if (!g_kprotect_enabled)
        return ret;

    for (miu_index = 0; miu_index < 3; miu_index++)
    {
        pranges = &glob_miu_kranges[miu_index];
        if (pranges->krange_num)
        {
            CamOsMutexLock(&pranges->lock);
            CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
            {
                CamOsPrintf("miuBlockIndex:%d,start_cpu_bus_pa:0x%lx,length:0x%lx\n", range->miuBlockIndex,
                            range->start_cpu_bus_pa, range->length);
                protect_ret = _miu_kernel_protect(range->miuBlockIndex, g_kernel_protect_client_id,
                                                  range->start_cpu_bus_pa, range->start_cpu_bus_pa + range->length, 1);
                if (!protect_ret)
                {
                    DBG_ERR(400, "Enable protect error\n");
                    CamOsMutexUnlock(&pranges->lock);
                    return ret;
                }
            }
            CamOsMutexUnlock(&pranges->lock);
        }
    }

    return ret;
}

int deleteKRange(long unsigned long start_cpu_bus_pa, unsigned long length)
{
    struct MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range, *r_front = NULL, *r_back = NULL;
    MIU_ProtectRange old;
    unsigned long r_front_len, r_back_len;
    int miuBlockIndex;
    bool find = FALSE, protect_ret;
    int ret = 0;
    unsigned long offset;
    int miu_index;

    if (!g_kprotect_enabled)
        return 0;

    if (!length)
        return 0;

    cpu_bus_addr_to_MiuOffset(start_cpu_bus_pa, &miu_index, &offset);
    pranges = &glob_miu_kranges[miu_index];
    CamOsMutexLock(&pranges->lock);

    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
    {
        if (start_cpu_bus_pa >= range->start_cpu_bus_pa
            && start_cpu_bus_pa + length <= range->start_cpu_bus_pa + range->length)
        {
            find = TRUE;
            break;
        }
    }

    if (!find)
    {
        CamOsPrintf("not find the buffer: start_cpu_bus_pa %llx length %lu\n", start_cpu_bus_pa, length);
        ret = MI_ERR_SYS_UNEXIST;
        goto DELETE_KRANGE_DONE;
    }

    old = *range;
    r_front_len = start_cpu_bus_pa - range->start_cpu_bus_pa;
    r_back_len = range->start_cpu_bus_pa + range->length - (start_cpu_bus_pa + length);

    if (r_front_len == 0 && r_back_len == 0)
    {
        CAM_OS_LIST_DEL(&range->list_node);
        CamOsMemRelease(range);
        pranges->krange_num--;
    }
    else if (r_front_len == 0)
    {
        range->start_cpu_bus_pa = start_cpu_bus_pa + length;
        range->length = r_back_len;
        r_back = range;
    }
    else if (r_back_len == 0)
    {
        range->length = r_front_len;
        r_front = range;
    }
    else
    {
        miuBlockIndex = idleBlockIndx(pranges);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miu_index);
            ret = MI_ERR_SYS_UNEXIST;
            goto DELETE_KRANGE_DONE;
        }

        r_back = CamOsMemAlloc(sizeof(MIU_ProtectRange));
        if (!r_back)
        {
            CamOsPrintf("no memory\n");
            ret = MI_ERR_SYS_NOBUF;
            goto DELETE_KRANGE_DONE;
        }

        range->length = r_front_len;
        r_front = range;
        r_back->start_cpu_bus_pa = start_cpu_bus_pa + length;
        r_back->length = r_back_len;
        r_back->miuBlockIndex = miuBlockIndex;
        CAM_OS_INIT_LIST_HEAD(&r_back->list_node);
        CAM_OS_LIST_ADD(&r_back->list_node, &range->list_node);
        pranges->krange_num++;
    }

    protect_ret = _miu_kernel_protect(old.miuBlockIndex, g_kernel_protect_client_id, old.start_cpu_bus_pa,
                                      old.start_cpu_bus_pa + old.length, 0);
    MI_SYS_BUG_ON(519, !protect_ret);
    pranges->miuBlockStatus[old.miuBlockIndex] = MIU_BLOCK_IDLE;

    if (r_front)
    {
        printk(KERN_NOTICE "r_front->miuBlockIndex:%d,r_front->start_cpu_bus_pa:0x%lx,r_front->start_cpu_bus_pa+r_front->length:0x%lx\n",
               r_front->miuBlockIndex, r_front->start_cpu_bus_pa, r_front->start_cpu_bus_pa + r_front->length);
        protect_ret = _miu_kernel_protect(r_front->miuBlockIndex, g_kernel_protect_client_id, r_front->start_cpu_bus_pa,
                                          r_front->start_cpu_bus_pa + r_front->length, 1);
        MI_SYS_BUG_ON(527, !protect_ret);
        pranges->miuBlockStatus[r_front->miuBlockIndex] = MIU_BLOCK_BUSY;
    }

    if (r_back)
    {
        printk(KERN_NOTICE "r_back->miuBlockIndex:%d,r_back->start_cpu_bus_pa:0x%lx,r_back->start_cpu_bus_pa+r_back->length:0x%lx\n",
               r_back->miuBlockIndex, r_back->start_cpu_bus_pa, r_back->start_cpu_bus_pa + r_back->length);
        protect_ret = _miu_kernel_protect(r_back->miuBlockIndex, g_kernel_protect_client_id, r_back->start_cpu_bus_pa,
                                          r_back->start_cpu_bus_pa + r_back->length, 1);
        MI_SYS_BUG_ON(536, !protect_ret);
        pranges->miuBlockStatus[r_back->miuBlockIndex] = MIU_BLOCK_BUSY;
    }

DELETE_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

int addKRange(long unsigned long start_cpu_bus_pa, unsigned long length)
{
    struct MIU_ProtectRanges *pranges;
    MIU_ProtectRange *r_prev = NULL, *r_next = NULL;
    MIU_ProtectRange *range;
    int miuBlockIndex;
    bool protect_ret;
    int ret = 0;
    unsigned long offset;
    int miu_index;

    if (!g_kprotect_enabled)
        return 0;

    if (!length)
        return 0;

    cpu_bus_addr_to_MiuOffset(start_cpu_bus_pa, &miu_index, &offset);
    pranges = &glob_miu_kranges[miu_index];
    CamOsMutexLock(&pranges->lock);

    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
    {
        if (start_cpu_bus_pa >= range->start_cpu_bus_pa + range->length)
            r_prev = range;
    }

    if (r_prev)
    {
        if (!CAM_OS_LIST_IS_LAST(&r_prev->list_node, &pranges->list_head))
            r_next = CAM_OS_LIST_NEXT_ENTRY(r_prev, list_node);
    }
    else
    {
        if (!CAM_OS_LIST_EMPTY(&pranges->list_head))
            r_next = CAM_OS_LIST_FIRST_ENTRY(&pranges->list_head, MIU_ProtectRange, list_node);
    }

    if (r_prev && r_next && start_cpu_bus_pa == r_prev->start_cpu_bus_pa + r_prev->length
        && start_cpu_bus_pa + length == r_next->start_cpu_bus_pa)
    {
        protect_ret = _miu_kernel_protect(r_prev->miuBlockIndex, g_kernel_protect_client_id, r_prev->start_cpu_bus_pa,
                                          r_prev->start_cpu_bus_pa + r_prev->length, 0);
        MI_SYS_BUG_ON(612, !protect_ret);
        protect_ret = _miu_kernel_protect(r_next->miuBlockIndex, g_kernel_protect_client_id, r_next->start_cpu_bus_pa,
                                          r_next->start_cpu_bus_pa + r_next->length, 0);
        MI_SYS_BUG_ON(617, !protect_ret);
        pranges->miuBlockStatus[r_next->miuBlockIndex] = MIU_BLOCK_IDLE;
        r_prev->length += length + r_next->length;
        protect_ret = _miu_kernel_protect(r_prev->miuBlockIndex, g_kernel_protect_client_id, r_prev->start_cpu_bus_pa,
                                          r_prev->start_cpu_bus_pa + r_prev->length, 1);
        MI_SYS_BUG_ON(623, !protect_ret);
        CAM_OS_LIST_DEL(&r_next->list_node);
        CamOsMemRelease(r_next);
        pranges->krange_num--;
    }
    else if (r_prev && start_cpu_bus_pa == r_prev->start_cpu_bus_pa + r_prev->length)
    {
        protect_ret = _miu_kernel_protect(r_prev->miuBlockIndex, g_kernel_protect_client_id, r_prev->start_cpu_bus_pa,
                                          r_prev->start_cpu_bus_pa + r_prev->length, 0);
        MI_SYS_BUG_ON(639, !protect_ret);
        r_prev->length += length;
        protect_ret = _miu_kernel_protect(r_prev->miuBlockIndex, g_kernel_protect_client_id, r_prev->start_cpu_bus_pa,
                                          r_prev->start_cpu_bus_pa + r_prev->length, 1);
        MI_SYS_BUG_ON(644, !protect_ret);
    }
    else if (r_next && start_cpu_bus_pa + length == r_next->start_cpu_bus_pa)
    {
        protect_ret = _miu_kernel_protect(r_next->miuBlockIndex, g_kernel_protect_client_id, r_next->start_cpu_bus_pa,
                                          r_next->start_cpu_bus_pa + r_next->length, 0);
        MI_SYS_BUG_ON(656, !protect_ret);
        r_next->start_cpu_bus_pa = start_cpu_bus_pa;
        r_next->length += length;
        protect_ret = _miu_kernel_protect(r_next->miuBlockIndex, g_kernel_protect_client_id, r_next->start_cpu_bus_pa,
                                          r_next->start_cpu_bus_pa + r_next->length, 1);
        MI_SYS_BUG_ON(662, !protect_ret);
    }
    else
    {
        miuBlockIndex = idleBlockIndx(pranges);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miu_index);
            ret = MI_ERR_SYS_UNEXIST;
            goto ADD_KRANGE_DONE;
        }

        range = CamOsMemAlloc(sizeof(MIU_ProtectRange));
        if (!range)
        {
            CamOsPrintf("no memory\n");
            ret = MI_ERR_SYS_NOBUF;
            goto ADD_KRANGE_DONE;
        }

        range->start_cpu_bus_pa = start_cpu_bus_pa;
        range->length = length;
        range->miuBlockIndex = miuBlockIndex;
        CAM_OS_INIT_LIST_HEAD(&range->list_node);
        if (r_prev)
            CAM_OS_LIST_ADD(&range->list_node, &r_prev->list_node);
        else
            CAM_OS_LIST_ADD(&range->list_node, &pranges->list_head);

        protect_ret = _miu_kernel_protect(range->miuBlockIndex, g_kernel_protect_client_id, range->start_cpu_bus_pa,
                                          range->start_cpu_bus_pa + range->length, 1);
        MI_SYS_BUG_ON(696, !protect_ret);
        pranges->miuBlockStatus[range->miuBlockIndex] = MIU_BLOCK_BUSY;
        pranges->krange_num++;
    }

ADD_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

void init_glob_miu_kranges(void)
{
    unsigned long offset;
    MIU_ProtectRange *krange;
    int i, miu_index = 0;

    for (i = 0; i < 3; i++)
    {
        glob_miu_kranges[i].miu = i;
        memset(glob_miu_kranges[i].miuBlockStatus, 0, sizeof(glob_miu_kranges[i].miuBlockStatus));
        glob_miu_kranges[i].krange_num = 0;
        CamOsMutexInit(&glob_miu_kranges[i].lock);
        CAM_OS_INIT_LIST_HEAD(&glob_miu_kranges[i].list_head);
    }

    if (!g_kprotect_enabled)
    {
        DBG_ERR(723, "Miuprotect LX memory disable!!! Please remove miuprotect.txt in your partition!!!\n");
        return;
    }

    if (lx_mem_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem_addr, &miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX @ MIU: %d\033[m\n", __FUNCTION__, 731,
               miu_index);
        krange = CamOsMemAlloc(sizeof(MIU_ProtectRange));
        MI_SYS_BUG_ON(733, !krange);
        CAM_OS_INIT_LIST_HEAD(&krange->list_node);
        krange->start_cpu_bus_pa = lx_mem_addr;
        krange->length = lx_mem_size;
        krange->miuBlockIndex = glob_miu_kranges[miu_index].krange_num;
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX0 kprotect: from 0x%lX to 0x%lX, using block %u\033[m\n",
               __FUNCTION__, 740, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
               krange->miuBlockIndex);
        _miu_kernel_protect(krange->miuBlockIndex, g_kernel_protect_client_id, krange->start_cpu_bus_pa,
                            krange->start_cpu_bus_pa + krange->length, 1);
        glob_miu_kranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = MIU_BLOCK_BUSY;
        glob_miu_kranges[miu_index].krange_num++;
        CAM_OS_LIST_ADD_TAIL(&krange->list_node, &glob_miu_kranges[miu_index].list_head);
    }

    if (lx_mem2_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem2_addr, &miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX2 @ MIU: %d\033[m\n", __FUNCTION__, 753,
               miu_index);
        if (_insertKRange(miu_index, lx_mem2_addr, lx_mem2_size))
        {
            krange = CamOsMemAlloc(sizeof(MIU_ProtectRange));
            MI_SYS_BUG_ON(757, !krange);
            CAM_OS_INIT_LIST_HEAD(&krange->list_node);
            krange->start_cpu_bus_pa = lx_mem2_addr;
            krange->length = lx_mem2_size;
            krange->miuBlockIndex = glob_miu_kranges[miu_index].krange_num;
            printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX2 kprotect: from 0x%lX to 0x%lX, using block %u\033[m\n",
                   __FUNCTION__, 765, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                   krange->miuBlockIndex);
            _miu_kernel_protect(krange->miuBlockIndex, g_kernel_protect_client_id, krange->start_cpu_bus_pa,
                                krange->start_cpu_bus_pa + krange->length, 1);
            glob_miu_kranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = MIU_BLOCK_BUSY;
            glob_miu_kranges[miu_index].krange_num++;
            CAM_OS_LIST_ADD_TAIL(&krange->list_node, &glob_miu_kranges[miu_index].list_head);
        }
    }

    if (lx_mem3_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem3_addr, &miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX3 @ MIU: %d\033[m\n", __FUNCTION__, 779,
               miu_index);
        if (_insertKRange(miu_index, lx_mem3_addr, lx_mem3_size))
        {
            krange = CamOsMemAlloc(sizeof(MIU_ProtectRange));
            MI_SYS_BUG_ON(783, !krange);
            CAM_OS_INIT_LIST_HEAD(&krange->list_node);
            krange->start_cpu_bus_pa = lx_mem3_addr;
            krange->length = lx_mem3_size;
            krange->miuBlockIndex = glob_miu_kranges[miu_index].krange_num;
            printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX3 kprotect: from 0x%lX to 0x%lX, using block %u\033[m\n",
                   __FUNCTION__, 792, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                   krange->miuBlockIndex);
            _miu_kernel_protect(krange->miuBlockIndex, g_kernel_protect_client_id, krange->start_cpu_bus_pa,
                                krange->start_cpu_bus_pa + krange->length, 1);
            glob_miu_kranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = MIU_BLOCK_BUSY;
            glob_miu_kranges[miu_index].krange_num++;
            CAM_OS_LIST_ADD_TAIL(&krange->list_node, &glob_miu_kranges[miu_index].list_head);
        }
    }
}

int exit_glob_miu_kranges(void)
{
    struct MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range;
    int ret = 0;
    int i;

    for (i = 0; i < 3; i++)
    {
        pranges = &glob_miu_kranges[i];
        CamOsMutexLock(&pranges->lock);
        if (!CAM_OS_LIST_EMPTY(&pranges->list_head))
        {
            while (!CAM_OS_LIST_EMPTY(&pranges->list_head))
            {
                range = CAM_OS_LIST_FIRST_ENTRY(&pranges->list_head, MIU_ProtectRange, list_node);
                MI_SYS_BUG_ON(826, !range);
                CAM_OS_LIST_DEL(&range->list_node);
                CamOsMemRelease(range);
                pranges->krange_num--;
            }
        }
        CamOsMutexUnlock(&pranges->lock);
        CamOsMutexDestroy(&pranges->lock);
    }

    return ret;
}

extern int clientId_KernelProtectToName(unsigned short clientId, char *clientName);
void dump_miu_and_lx_info(struct seq_file *m)
{
    int i;
    char *clientName;

    seq_printf(m, "ARM_MIU0_BUS_BASE 0x%llx       ARM_MIU0_BASE_ADDR 0x%llx\n", (unsigned long long)ARM_MIU0_BUS_BASE,
               (unsigned long long)ARM_MIU0_BASE_ADDR);
    seq_printf(m, "ARM_MIU1_BUS_BASE 0x%llx       ARM_MIU1_BASE_ADDR 0x%llx\n", (unsigned long long)ARM_MIU1_BUS_BASE,
               (unsigned long long)ARM_MIU1_BASE_ADDR);
    seq_printf(m, "ARM_MIU2_BUS_BASE 0x%llx       ARM_MIU2_BASE_ADDR 0x%llx\n", (unsigned long long)ARM_MIU2_BUS_BASE,
               (unsigned long long)ARM_MIU2_BASE_ADDR);
    seq_printf(m, "lx_mem_addr  0x%lx     lx_mem_size  0x%lx\n", lx_mem_addr, lx_mem_size);
    seq_printf(m, "lx_mem2_addr 0x%lx     lx_mem2_size 0x%lx\n", lx_mem2_addr, lx_mem2_size);
    seq_printf(m, "lx_mem3_addr 0x%lx     lx_mem3_size 0x%lx\n", lx_mem3_addr, lx_mem3_size);

    seq_printf(m, "\n\nKernelProtect IP white list:\n");
    seq_printf(m, "%15s%40s\n", "clientId", "name");
    clientName = CamOsMemAlloc(40);
    if (!clientName)
        return;

    memset(clientName, 0, 40);
    for (i = 0; i < u8_MiuWhiteListNum; i++)
    {
        seq_printf(m, "%15d", g_kernel_real_protect_client_id[i]);
        seq_printf(m, "%40s", clientId_KernelProtectToName(g_kernel_real_protect_client_id[i], clientName) == -1 ? "error" : clientName);
        seq_printf(m, "\n");
    }
    seq_printf(m, "\n");
    CamOsMemRelease(clientName);
}

ssize_t miu_protect_write(struct file *file, const char *user_buf, size_t count, loff_t *ppos)
{
    char dir_name_buf[150];
    char *dString[7];
    char *pString = dir_name_buf;
    char *ps8After = NULL;
    unsigned char uCount = 0;
    int ret;
    size_t dir_name_buf_size = min(count, sizeof(dir_name_buf) - 1);

    if (CamOsCopyFromUpperLayer(dir_name_buf, user_buf, dir_name_buf_size))
    {
        DBG_ERR(901, "%s :%d \n", __FUNCTION__, 901);
        return -EFAULT;
    }

    if (count < 2)
    {
        CamOsPrintf("\n====================================================================================\n");
        CamOsPrintf("Usage:  ------------------------------------------------------------------------------\n");
        CamOsPrintf("set_miu_block3_status miu_number miu_block_id ProtectId Start_address End_address 1/0-\n");
        CamOsPrintf("Parameters:\n");
        CamOsPrintf("miu_number:                0,1,2\n");
        CamOsPrintf("miu_block_id:                0,1,2\n");
        CamOsPrintf("ProtectId :                You can check in mhal_miu.c in kernel\n");
        CamOsPrintf("Start_address~End_address: The area you want to protect(Add MIU_BUS_BASE)\n");
        CamOsPrintf("\n=======================================================================\n");
        return -EFAULT;
    }

    do
    {
        dString[uCount] = strsep(&pString, " ");
        uCount++;
    } while (uCount < 7 && dString[uCount - 1]);

    if (!strcmp(dString[0], "set_miu_block3_status"))
    {
        if (!dString[6])
        {
            CamOsPrintf("Too few arguments!!!\n");
            return -EFAULT;
        }

        ret = mi_sys_SetMiuProtect(CamOsStrtoul(dString[1], &ps8After, 0), CamOsStrtoul(dString[2], &ps8After, 0),
                                   dString[3], CamOsStrtoul(dString[4], &ps8After, 0),
                                   CamOsStrtoul(dString[5], &ps8After, 0), CamOsStrtoul(dString[6], &ps8After, 0));
        if (ret == 0)
            CamOsPrintf("\nSet miu Success!!!\n");
        else
            CamOsPrintf("\nSet miu Fail!!! ret =:%d\n", ret);
    }
    else
    {
        CamOsPrintf("\n================================================================================\n");
        CamOsPrintf("Usage:  --------------------------------------------------------------------------\n");
        CamOsPrintf("set_miu_block3_status miu_number Block_id ProtectId Start_address End_address 1/0-\n");
        CamOsPrintf("Parameters:\n");
        CamOsPrintf("miu_number:                0,1,2\n");
        CamOsPrintf("miu_block_id:                0,1,2\n");
        CamOsPrintf("ProtectId :                You can check in mhal_miu.c in kernel\n");
        CamOsPrintf("Start_address~End_address: The area you want to protect(Add MIU_BUS_BASE)\n");
        CamOsPrintf("\n=======================================================================\n");
    }

    return dir_name_buf_size;
}

int kprotect_status(struct seq_file *m, void *v)
{
    int i, j;
    unsigned int u8ArrayIndex;
    struct MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range;
    unsigned long offset;
    int miu_index;
    int lx_used_miu[3] = {-1, -1, -1};
    char *clientName = CamOsMemAlloc(40);

    seq_printf(m, "===================  start miu_protect_info  ================================\n");
    if (!g_kprotect_enabled)
        seq_printf(m, "Miu protect Mma Heap disabled\n");

    if (lx_mem_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem_addr, &lx_used_miu[0], &offset);
        seq_printf(m, "LX :\n");
        seq_printf(m, "cpu_start_addr:0x%lx    size:0x%lx\n", lx_mem_addr, lx_mem_size);
    }
    if (lx_mem2_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem2_addr, &lx_used_miu[1], &offset);
        seq_printf(m, "LX2 :\n");
        seq_printf(m, "cpu_start_addr:0x%lx    size:0x%lx\n", lx_mem2_addr, lx_mem2_size);
    }
    if (lx_mem3_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem3_addr, &lx_used_miu[2], &offset);
        seq_printf(m, "LX3 :\n");
        seq_printf(m, "cpu_start_addr:0x%lx    size:0x%lx\n", lx_mem3_addr, lx_mem3_size);
    }

    for (i = 0; i < 3; i++)
    {
        if (lx_used_miu[i] == -1)
            continue;
        for (j = i + 1; j < 3; j++)
        {
            if (lx_used_miu[i] == lx_used_miu[j])
                lx_used_miu[j] = -1;
        }
    }

    seq_printf(m, "\n\nmiu_index   miuBlockIndex   start_cpu_bus_pa   length\n");
    for (i = 0; i < 3; i++)
    {
        miu_index = lx_used_miu[i];
        if (miu_index == -1)
            continue;

        pranges = &glob_miu_kranges[miu_index];
        for (j = 0; j < 4; j++)
        {
            if (pranges->miuBlockStatus[j] == MIU_BLOCK_BUSY)
                break;
        }
        if (j == 4)
        {
            seq_printf(m, "%d  NA NA NA\n", miu_index);
            continue;
        }

        CamOsMutexLock(&pranges->lock);
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            seq_printf(m, "0x%x                0x%02x       0x%lx        0x%lx\n", miu_index, range->miuBlockIndex,
                       range->start_cpu_bus_pa, range->length);
            seq_printf(m, "\n");
            seq_printf(m, "    KernelProtect IP white list:\n");
            seq_printf(m, "%15s%40s\n", "clientId", "name");
            if (clientName)
            {
                memset(clientName, 0, 40);
                for (u8ArrayIndex = 0; u8ArrayIndex < u8_MiuWhiteListNum; u8ArrayIndex++)
                {
                    if (MDrv_MIU_Get_IDEnables_Value(miu_index, range->miuBlockIndex, u8ArrayIndex))
                    {
                        seq_printf(m, "%15d", g_kernel_real_protect_client_id[u8ArrayIndex]);
                        seq_printf(m, "%40s",
                                   clientId_KernelProtectToName(g_kernel_real_protect_client_id[u8ArrayIndex], clientName) == -1 ? "error" : clientName);
                        seq_printf(m, "\n");
                    }
                }
                seq_printf(m, "\n");
            }
        }
        CamOsMutexUnlock(&pranges->lock);
    }

    CamOsMemRelease(clientName);
    return 0;
}

int miu_protect_open(struct inode *inode, struct file *file)
{
    return single_open(file, kprotect_status, PDE_DATA(inode));
}
