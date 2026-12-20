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

short unsigned int *g_kernelProtectClientId;

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define INVALID_PHY_ADDR 0xFFFFFFFFUL

typedef enum
{
    E_MIU_BLOCK_IDLE,
    E_MIU_BLOCK_BUSY,
} MIU_PROTECT_BLOCK_STATUS_e;

struct MIU_ProtectRanges
{
    unsigned char miu;
    MIU_PROTECT_BLOCK_STATUS_e miuBlockStatus[32];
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

typedef struct MIU_ProtectRanges MIU_ProtectRanges;

extern unsigned long lx_mem_addr;
extern unsigned long lx_mem_size;
extern unsigned long lx_mem2_addr;
extern unsigned long lx_mem2_size;
extern unsigned long lx_mem3_addr;
extern unsigned long lx_mem3_size;
extern unsigned char u8_MiuWhiteListNum;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t g_mmaListSemlock;
extern MI_BOOL g_mmuMmaEnable;

int g_kprotectEnabled = 1;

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
                    __FUNCTION__, 94, cpu_bus_addr);
        *miu = 0xFF;
    }
}

static inline bool _miu_kernel_protect(unsigned char miuBlockIndex, unsigned short *pu8ProtectId, unsigned long start,
                                       unsigned long end, int flag)
{
    bool ret = TRUE;

    MI_SYS_BUG_ON(104, !g_kernelProtectClientId);

    if (g_kprotectEnabled)
        ret = MDrv_MIU_Protect(miuBlockIndex, pu8ProtectId, start, end, flag);
    else
        CamOsPrintf("ignore kernel miu protect on mma heap!!!\n");

    return ret;
}

static inline int _insertKRange(int miu_index, unsigned long lx_addr, unsigned long lx_length)
{
    MIU_ProtectRange *krange;

    if (!g_kprotectEnabled)
        return 0;

    if (!CAM_OS_LIST_EMPTY(&glob_miu_kranges[miu_index].list_head))
    {
        krange = CAM_OS_LIST_LAST_ENTRY(&glob_miu_kranges[miu_index].list_head, MIU_ProtectRange, list_node);
        if (krange->start_cpu_bus_pa + krange->length == lx_addr)
        {
            _miu_kernel_protect(krange->miuBlockIndex, g_kernelProtectClientId, krange->start_cpu_bus_pa, lx_addr, 0);
            krange->length += lx_length;
            _miu_kernel_protect(krange->miuBlockIndex, g_kernelProtectClientId, krange->start_cpu_bus_pa,
                                krange->start_cpu_bus_pa + krange->length, 1);
            return 0;
        }
    }

    return -1;
}

inline int mi_sys_GetIdleBlockIndx(int miu_index, bool bNeedMmuBlock)
{
    int index;
    MIU_ProtectRanges *pranges = &glob_miu_kranges[miu_index];

    if (bNeedMmuBlock)
    {
        for (index = 16; index < 20; index++)
        {
            if (pranges->miuBlockStatus[index] == E_MIU_BLOCK_IDLE)
                return index;
        }
    }
    else
    {
        for (index = 0; index < 5; index++)
        {
            if (pranges->miuBlockStatus[index] == E_MIU_BLOCK_IDLE)
                return index;
        }
    }

    return -1;
}

bool mi_sys_SetAccessFromVpaOnly(int miu_block_id, unsigned long start, unsigned long end, int flag)
{
    int miu_index;
    unsigned long offset;
    MIU_ProtectRanges *pranges;

    cpu_bus_addr_to_MiuOffset(start, &miu_index, &offset);
    if (miu_index >= 3)
        return FALSE;
    pranges = &glob_miu_kranges[miu_index];

    if (MDrv_MIU_SetAccessFromVpaOnly(miu_block_id, start, end, flag) == TRUE)
    {
        if (flag)
            pranges->miuBlockStatus[miu_block_id] = E_MIU_BLOCK_BUSY;
        else
            pranges->miuBlockStatus[miu_block_id] = E_MIU_BLOCK_IDLE;
        return TRUE;
    }

    return FALSE;
}

int mi_sys_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId, unsigned long start,
                         unsigned long end, int flag)
{
    bool bProtect_ret;
    MIU_ProtectRanges *pranges;
    unsigned short au8ClearProId[1] = {0};
    MIU_ProtectRange *range;
    unsigned short au8SetProId[16];
    unsigned char uclength;
    char *dString[16];
    char *ps8After;
    int ret = 0;

    memset(au8SetProId, 0, sizeof(au8SetProId));
    ps8After = NULL;

    if (!pu8ProtectId || miu_block_id >= 32 || miu_number >= 3)
        return -4;

    for (uclength = 0; uclength < 16; uclength++)
    {
        dString[uclength] = strsep(&pu8ProtectId, ",");
        if (!dString[uclength])
            break;
        au8SetProId[uclength] = CamOsStrtoul(dString[uclength], &ps8After, 0);
        CamOsPrintf("au8SetProId[%d]:0x%x\n", uclength, au8SetProId[uclength]);
    }

    CamOsPrintf("miu_number:%d,start:0x%lx,end:0x%lx,block_id,flag:%d\n", miu_number, start, end, miu_block_id, flag);

    pranges = &glob_miu_kranges[miu_number];
    CamOsMutexLock(&pranges->lock);

    if (flag == 0)
    {
        if (pranges->miuBlockStatus[miu_block_id] == E_MIU_BLOCK_IDLE)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -2;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->miuBlockIndex == miu_block_id)
                break;
        }
        if (&range->list_node == &pranges->list_head)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -2;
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
        pranges->miuBlockStatus[miu_block_id] = E_MIU_BLOCK_IDLE;
    }
    else if (flag == 1)
    {
        if (pranges->miuBlockStatus[miu_block_id] == E_MIU_BLOCK_BUSY)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -1;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->miuBlockIndex == miu_block_id)
                break;
        }

        start = ALIGN(start, 0x2000);
        end = ALIGN_DOWN(end, 0x2000);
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
        pranges->miuBlockStatus[miu_block_id] = E_MIU_BLOCK_BUSY;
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
    int miuIndex;
    unsigned long long heapBaseCpuBusAddr = 0;
    MI_U32 u32Length = 0;
    MI_S32 s32Ret;
    MI_BOOL bMmuBlock = FALSE;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(330, pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(331, CAM_OS_LIST_EMPTY(&pst_mma_allocator->list));

        if (!strcmp(pst_mma_allocator->heap_name, pu8MmaHeapName))
        {
            heapBaseCpuBusAddr = pst_mma_allocator->heap_base_cpu_bus_addr;
            u32Length = pst_mma_allocator->length;
        }
        else
        {
            mi_sys_chunk_t *chunk;
            mi_sys_chunk_mgr_t *pstChunkMgr = &pst_mma_allocator->chunk_mgr;

            CamOsTsemDown(&pstChunkMgr->semlock);
            chunk = pstChunkMgr->chunks;
            while (chunk)
            {
                if (!strcmp(chunk->buf_name, pu8MmaHeapName))
                {
                    if (g_mmuMmaEnable && pst_mma_allocator->mmu_start_addr)
                    {
                        heapBaseCpuBusAddr = mi_sys_Miu2Cpu_BusAddr(pst_mma_allocator->mmu_start_addr + chunk->offset);
                        if (!strcmp(mi_sys_GetPlatformName(), "M6"))
                            heapBaseCpuBusAddr = pst_mma_allocator->mmu_start_addr + ARM_MIU0_BUS_BASE + chunk->offset;
                        bMmuBlock = TRUE;
                    }
                    else
                    {
                        heapBaseCpuBusAddr = pst_mma_allocator->heap_base_cpu_bus_addr + chunk->offset;
                    }
                    u32Length = chunk->length;
                    break;
                }
                chunk = chunk->next;
            }
            CamOsTsemUp(&pstChunkMgr->semlock);
        }

        if (heapBaseCpuBusAddr && u32Length)
            break;
    }
    CamOsTsemUp(&g_mmaListSemlock);

    if (!heapBaseCpuBusAddr || !u32Length)
        return MI_ERR_SYS_FAILED;

    {
        MI_U8 au8ProtectId[128];
        MI_U8 au8ProtectIdCopy[64];
        MIU_ProtectRanges *pranges;
        MIU_ProtectRange *range;
        int miuBlockIndex = -1;
        int index;

        cpu_bus_addr_to_MiuOffset(heapBaseCpuBusAddr, &miuIndex, &offset);
        if (miuIndex >= 3)
            return MI_ERR_SYS_FAILED;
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

        pranges = &glob_miu_kranges[miuIndex];
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->start_cpu_bus_pa == ALIGN(heapBaseCpuBusAddr, 0x2000)
                && range->length == ALIGN_DOWN(heapBaseCpuBusAddr + u32Length, 0x2000) - ALIGN(heapBaseCpuBusAddr, 0x2000))
            {
                miuBlockIndex = range->miuBlockIndex;
                break;
            }
        }

        if (flag)
        {
            if (miuBlockIndex != -1)
                return MI_SUCCESS;
            miuBlockIndex = mi_sys_GetIdleBlockIndx(miuIndex, bMmuBlock);
        }

        if (miuBlockIndex > 31)
            return MI_ERR_SYS_FAILED;

        s32Ret = mi_sys_SetMiuProtect(miuIndex, miuBlockIndex, au8ProtectId, heapBaseCpuBusAddr,
                                      heapBaseCpuBusAddr + u32Length, flag);
    }

    return s32Ret;
}
EXPORT_SYMBOL(mi_sys_setMiuProtectMMa);

int mi_sys_ResumeMiuProtect(void)
{
    MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range;
    int ret = 0;
    int miuIndex;
    bool protect_ret;

    if (!g_kprotectEnabled)
        return ret;

    for (miuIndex = 0; miuIndex < 3; miuIndex++)
    {
        pranges = &glob_miu_kranges[miuIndex];
        if (pranges->krange_num)
        {
            CamOsMutexLock(&pranges->lock);
            CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
            {
                CamOsPrintf("miuBlockIndex:%d,start_cpu_bus_pa:0x%lx,length:0x%lx\n", range->miuBlockIndex,
                            range->start_cpu_bus_pa, range->length);
                protect_ret = _miu_kernel_protect(range->miuBlockIndex, g_kernelProtectClientId,
                                                  range->start_cpu_bus_pa, range->start_cpu_bus_pa + range->length, 1);
                if (!protect_ret)
                {
                    DBG_ERR(468, "Enable protect error\n");
                    CamOsMutexUnlock(&pranges->lock);
                    return ret;
                }
            }
            CamOsMutexUnlock(&pranges->lock);
        }
    }

    return ret;
}

int deleteKRange(unsigned long long start_cpu_bus_pa, unsigned long length)
{
    MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range, *r_front = NULL, *r_back = NULL;
    MIU_ProtectRange old;
    unsigned long rFrontLen, rBackLen;
    int miuBlockIndex;
    bool find = FALSE, protect_ret;
    int ret = 0;
    unsigned long offset;
    int miuIndex;

    if (!g_kprotectEnabled)
        return 0;

    if (!length)
        return 0;

    cpu_bus_addr_to_MiuOffset(start_cpu_bus_pa, &miuIndex, &offset);
    if (miuIndex >= 3)
        return MI_ERR_SYS_FAILED;
    pranges = &glob_miu_kranges[miuIndex];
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
    rFrontLen = start_cpu_bus_pa - range->start_cpu_bus_pa;
    rBackLen = range->start_cpu_bus_pa + range->length - (start_cpu_bus_pa + length);

    if (rFrontLen == 0 && rBackLen == 0)
    {
        CAM_OS_LIST_DEL(&range->list_node);
        CamOsMemRelease(range);
        pranges->krange_num--;
    }
    else if (rFrontLen == 0)
    {
        range->start_cpu_bus_pa = start_cpu_bus_pa + length;
        range->length = rBackLen;
        r_back = range;
    }
    else if (rBackLen == 0)
    {
        range->length = rFrontLen;
        r_front = range;
    }
    else
    {
        miuBlockIndex = mi_sys_GetIdleBlockIndx(miuIndex, FALSE);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miuIndex);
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

        range->length = rFrontLen;
        r_front = range;
        r_back->start_cpu_bus_pa = start_cpu_bus_pa + length;
        r_back->length = rBackLen;
        r_back->miuBlockIndex = miuBlockIndex;
        CAM_OS_INIT_LIST_HEAD(&r_back->list_node);
        CAM_OS_LIST_ADD(&r_back->list_node, &range->list_node);
        pranges->krange_num++;
    }

    protect_ret = _miu_kernel_protect(old.miuBlockIndex, g_kernelProtectClientId, old.start_cpu_bus_pa,
                                      old.start_cpu_bus_pa + old.length, 0);
    MI_SYS_BUG_ON(591, !protect_ret);
    pranges->miuBlockStatus[old.miuBlockIndex] = E_MIU_BLOCK_IDLE;

    if (r_front)
    {
        printk(KERN_NOTICE "r_front->miuBlockIndex:%d,r_front->start_cpu_bus_pa:0x%lx,r_front->start_cpu_bus_pa+r_front->length:0x%lx\n",
               r_front->miuBlockIndex, r_front->start_cpu_bus_pa, r_front->start_cpu_bus_pa + r_front->length);
        protect_ret = _miu_kernel_protect(r_front->miuBlockIndex, g_kernelProtectClientId, r_front->start_cpu_bus_pa,
                                          r_front->start_cpu_bus_pa + r_front->length, 1);
        MI_SYS_BUG_ON(602, !protect_ret);
        pranges->miuBlockStatus[r_front->miuBlockIndex] = E_MIU_BLOCK_BUSY;
    }

    if (r_back)
    {
        printk(KERN_NOTICE "r_back->miuBlockIndex:%d,r_back->start_cpu_bus_pa:0x%lx,r_back->start_cpu_bus_pa+r_back->length:0x%lx\n",
               r_back->miuBlockIndex, r_back->start_cpu_bus_pa, r_back->start_cpu_bus_pa + r_back->length);
        protect_ret = _miu_kernel_protect(r_back->miuBlockIndex, g_kernelProtectClientId, r_back->start_cpu_bus_pa,
                                          r_back->start_cpu_bus_pa + r_back->length, 1);
        MI_SYS_BUG_ON(613, !protect_ret);
        pranges->miuBlockStatus[r_back->miuBlockIndex] = E_MIU_BLOCK_BUSY;
    }

DELETE_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

int addKRange(unsigned long long start_cpu_bus_pa, unsigned long length)
{
    MIU_ProtectRanges *pranges;
    MIU_ProtectRange *rPrev = NULL, *rNext = NULL;
    MIU_ProtectRange *range;
    int miuBlockIndex;
    bool protect_ret;
    int ret = 0;
    unsigned long offset;
    int miuIndex;

    if (!g_kprotectEnabled)
        return 0;

    if (!length)
        return 0;

    cpu_bus_addr_to_MiuOffset(start_cpu_bus_pa, &miuIndex, &offset);
    if (miuIndex >= 3)
        return MI_ERR_SYS_FAILED;
    pranges = &glob_miu_kranges[miuIndex];
    CamOsMutexLock(&pranges->lock);

    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
    {
        if (start_cpu_bus_pa >= range->start_cpu_bus_pa + range->length)
            rPrev = range;
    }

    if (rPrev)
    {
        if (!CAM_OS_LIST_IS_LAST(&rPrev->list_node, &pranges->list_head))
            rNext = CAM_OS_LIST_NEXT_ENTRY(rPrev, list_node);
    }
    else
    {
        if (!CAM_OS_LIST_EMPTY(&pranges->list_head))
            rNext = CAM_OS_LIST_FIRST_ENTRY(&pranges->list_head, MIU_ProtectRange, list_node);
    }

    if (rPrev && rNext && start_cpu_bus_pa == rPrev->start_cpu_bus_pa + rPrev->length
        && start_cpu_bus_pa + length == rNext->start_cpu_bus_pa)
    {
        protect_ret = _miu_kernel_protect(rPrev->miuBlockIndex, g_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(703, !protect_ret);
        protect_ret = _miu_kernel_protect(rNext->miuBlockIndex, g_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 0);
        MI_SYS_BUG_ON(708, !protect_ret);
        pranges->miuBlockStatus[rNext->miuBlockIndex] = E_MIU_BLOCK_IDLE;
        rPrev->length += length + rNext->length;
        protect_ret = _miu_kernel_protect(rPrev->miuBlockIndex, g_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(714, !protect_ret);
        CAM_OS_LIST_DEL(&rNext->list_node);
        CamOsMemRelease(rNext);
        pranges->krange_num--;
    }
    else if (rPrev && start_cpu_bus_pa == rPrev->start_cpu_bus_pa + rPrev->length)
    {
        protect_ret = _miu_kernel_protect(rPrev->miuBlockIndex, g_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(730, !protect_ret);
        rPrev->length += length;
        protect_ret = _miu_kernel_protect(rPrev->miuBlockIndex, g_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(735, !protect_ret);
    }
    else if (rNext && start_cpu_bus_pa + length == rNext->start_cpu_bus_pa)
    {
        protect_ret = _miu_kernel_protect(rNext->miuBlockIndex, g_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 0);
        MI_SYS_BUG_ON(747, !protect_ret);
        rNext->start_cpu_bus_pa = start_cpu_bus_pa;
        rNext->length += length;
        protect_ret = _miu_kernel_protect(rNext->miuBlockIndex, g_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 1);
        MI_SYS_BUG_ON(753, !protect_ret);
    }
    else
    {
        miuBlockIndex = mi_sys_GetIdleBlockIndx(miuIndex, FALSE);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miuIndex);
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
        if (rPrev)
            CAM_OS_LIST_ADD(&range->list_node, &rPrev->list_node);
        else
            CAM_OS_LIST_ADD(&range->list_node, &pranges->list_head);

        protect_ret = _miu_kernel_protect(range->miuBlockIndex, g_kernelProtectClientId, range->start_cpu_bus_pa,
                                          range->start_cpu_bus_pa + range->length, 1);
        MI_SYS_BUG_ON(792, !protect_ret);
        pranges->miuBlockStatus[range->miuBlockIndex] = E_MIU_BLOCK_BUSY;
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

    if (!g_kprotectEnabled)
    {
        DBG_WRN(809, "Miuprotect LX memory disable!!! Please remove miuprotect.txt in your partition!!!\n");
        return;
    }

    for (i = 0; i < 3; i++)
    {
        glob_miu_kranges[i].miu = i;
        memset(glob_miu_kranges[i].miuBlockStatus, 0, sizeof(MIU_PROTECT_BLOCK_STATUS_e) * 5);
        glob_miu_kranges[i].krange_num = 0;
        CamOsMutexInit(&glob_miu_kranges[i].lock);
        CAM_OS_INIT_LIST_HEAD(&glob_miu_kranges[i].list_head);
    }

    if (lx_mem_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem_addr, &miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX @ MIU: %d\033[m\n", __FUNCTION__, 827,
               miu_index);
        krange = CamOsMemAlloc(sizeof(MIU_ProtectRange));
        MI_SYS_BUG_ON(829, !krange);
        CAM_OS_INIT_LIST_HEAD(&krange->list_node);
        krange->start_cpu_bus_pa = lx_mem_addr;
        krange->length = lx_mem_size;
        krange->miuBlockIndex = glob_miu_kranges[miu_index].krange_num;
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX0 kprotect: from 0x%lX to 0x%lX, using block %u\033[m\n",
               __FUNCTION__, 838, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
               krange->miuBlockIndex);
        _miu_kernel_protect(krange->miuBlockIndex, g_kernelProtectClientId, krange->start_cpu_bus_pa,
                            krange->start_cpu_bus_pa + krange->length, 1);
        glob_miu_kranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = E_MIU_BLOCK_BUSY;
        glob_miu_kranges[miu_index].krange_num++;
        CAM_OS_LIST_ADD_TAIL(&krange->list_node, &glob_miu_kranges[miu_index].list_head);
    }

    if (lx_mem2_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem2_addr, &miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX2 @ MIU: %d\033[m\n", __FUNCTION__, 853,
               miu_index);
        if (_insertKRange(miu_index, lx_mem2_addr, lx_mem2_size))
        {
            krange = CamOsMemAlloc(sizeof(MIU_ProtectRange));
            MI_SYS_BUG_ON(859, !krange);
            CAM_OS_INIT_LIST_HEAD(&krange->list_node);
            krange->start_cpu_bus_pa = lx_mem2_addr;
            krange->length = lx_mem2_size;
            krange->miuBlockIndex = glob_miu_kranges[miu_index].krange_num;
            printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX2 kprotect: from 0x%lX to 0x%lX, using block %u\033[m\n",
                   __FUNCTION__, 870, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                   krange->miuBlockIndex);
            _miu_kernel_protect(krange->miuBlockIndex, g_kernelProtectClientId, krange->start_cpu_bus_pa,
                                krange->start_cpu_bus_pa + krange->length, 1);
            glob_miu_kranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = E_MIU_BLOCK_BUSY;
            glob_miu_kranges[miu_index].krange_num++;
            CAM_OS_LIST_ADD_TAIL(&krange->list_node, &glob_miu_kranges[miu_index].list_head);
        }
    }

    if (lx_mem3_size != INVALID_PHY_ADDR)
    {
        cpu_bus_addr_to_MiuOffset(lx_mem3_addr, &miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX3 @ MIU: %d\033[m\n", __FUNCTION__, 886,
               miu_index);
        if (_insertKRange(miu_index, lx_mem3_addr, lx_mem3_size))
        {
            krange = CamOsMemAlloc(sizeof(MIU_ProtectRange));
            MI_SYS_BUG_ON(892, !krange);
            CAM_OS_INIT_LIST_HEAD(&krange->list_node);
            krange->start_cpu_bus_pa = lx_mem3_addr;
            krange->length = lx_mem3_size;
            krange->miuBlockIndex = glob_miu_kranges[miu_index].krange_num;
            printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX3 kprotect: from 0x%lX to 0x%lX, using block %u\033[m\n",
                   __FUNCTION__, 904, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                   krange->miuBlockIndex);
            _miu_kernel_protect(krange->miuBlockIndex, g_kernelProtectClientId, krange->start_cpu_bus_pa,
                                krange->start_cpu_bus_pa + krange->length, 1);
            glob_miu_kranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = E_MIU_BLOCK_BUSY;
            glob_miu_kranges[miu_index].krange_num++;
            CAM_OS_LIST_ADD_TAIL(&krange->list_node, &glob_miu_kranges[miu_index].list_head);
        }
    }
}

int exit_glob_miu_kranges(void)
{
    MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range;
    int ret = 0;
    int i;

    if (!g_kprotectEnabled)
    {
        DBG_WRN(926, "Miuprotect LX memory disable !\n");
        return ret;
    }

    for (i = 0; i < 3; i++)
    {
        pranges = &glob_miu_kranges[i];
        CamOsMutexLock(&pranges->lock);
        if (!CAM_OS_LIST_EMPTY(&pranges->list_head))
        {
            while (!CAM_OS_LIST_EMPTY(&pranges->list_head))
            {
                range = CAM_OS_LIST_FIRST_ENTRY(&pranges->list_head, MIU_ProtectRange, list_node);
                MI_SYS_BUG_ON(945, !range);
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
    MI_U16 *pu16ProtectList;
    MI_BOOL bMiuProtect = TRUE;
    MI_BOOL bMmuProtect = TRUE;

    seq_printf(m, "ARM_MIU0_BUS_BASE 0x%llx       ARM_MIU0_BASE_ADDR 0x%llx\n", (unsigned long long)ARM_MIU0_BUS_BASE,
               (unsigned long long)ARM_MIU0_BASE_ADDR);
    seq_printf(m, "ARM_MIU1_BUS_BASE 0x%llx       ARM_MIU1_BASE_ADDR 0x%llx\n", (unsigned long long)ARM_MIU1_BUS_BASE,
               (unsigned long long)ARM_MIU1_BASE_ADDR);
    seq_printf(m, "ARM_MIU2_BUS_BASE 0x%llx       ARM_MIU2_BASE_ADDR 0x%llx\n", (unsigned long long)ARM_MIU2_BUS_BASE,
               (unsigned long long)ARM_MIU2_BASE_ADDR);
    seq_printf(m, "lx_mem_addr  0x%lx     lx_mem_size  0x%lx\n", lx_mem_addr, lx_mem_size);
    seq_printf(m, "lx_mem2_addr 0x%lx     lx_mem2_size 0x%lx\n", lx_mem2_addr, lx_mem2_size);
    seq_printf(m, "lx_mem3_addr 0x%lx     lx_mem3_size 0x%lx\n", lx_mem3_addr, lx_mem3_size);

    clientName = CamOsMemAlloc(40);
    if (!clientName)
        return;

    while (bMiuProtect || bMmuProtect)
    {
        memset(clientName, 0, 40);
        if (bMiuProtect)
        {
            seq_printf(m, "\n\nKernelProtect IP white list:\n");
            pu16ProtectList = MDrv_MIU_GetClientID_KernelProtect(0);
            bMiuProtect = FALSE;
        }
        else
        {
            seq_printf(m, "\n\nMmuProtect IP white list:\n");
            pu16ProtectList = MDrv_MMU_GetClientID_KernelProtect(0);
            bMmuProtect = FALSE;
        }

        seq_printf(m, "%15s%40s\n", "clientId", "name");
        for (i = 0; i < u8_MiuWhiteListNum; i++)
        {
            seq_printf(m, "%15d", pu16ProtectList[i]);
            seq_printf(m, "%40s", clientId_KernelProtectToName(pu16ProtectList[i], clientName) == -1 ? "error" : clientName);
            seq_printf(m, "\n");
        }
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
        DBG_ERR(1049, "%s :%d \n", __FUNCTION__, 1049);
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
    MIU_ProtectRanges *pranges;
    MIU_ProtectRange *range;
    unsigned long offset;
    int miu_index;
    int lx_used_miu[3] = {-1, -1, -1};
    char *clientName = CamOsMemAlloc(40);
    MI_U16 *pu16ProtectList;

    seq_printf(m, "===================  start miu_protect_info  ================================\n");
    if (!g_kprotectEnabled)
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
        for (j = 0; j < 5; j++)
        {
            if (pranges->miuBlockStatus[j] == E_MIU_BLOCK_BUSY)
                break;
        }
        if (j == 5)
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
            if (range->miuBlockIndex < 16)
            {
                seq_printf(m, "    KernelProtect IP white list:\n");
                pu16ProtectList = MDrv_MIU_GetClientID_KernelProtect(miu_index);
            }
            else
            {
                seq_printf(m, "    MmuProtect IP white list:\n");
                pu16ProtectList = MDrv_MMU_GetClientID_KernelProtect(miu_index);
            }
            seq_printf(m, "%15s%40s\n", "clientId", "name");
            if (clientName)
            {
                memset(clientName, 0, 40);
                for (u8ArrayIndex = 0; u8ArrayIndex < u8_MiuWhiteListNum; u8ArrayIndex++)
                {
                    if (MDrv_MIU_Get_IDEnables_Value(miu_index, range->miuBlockIndex, u8ArrayIndex))
                    {
                        seq_printf(m, "%15d", pu16ProtectList[u8ArrayIndex]);
                        seq_printf(m, "%40s",
                                   clientId_KernelProtectToName(pu16ProtectList[u8ArrayIndex], clientName) == -1 ? "error" : clientName);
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
