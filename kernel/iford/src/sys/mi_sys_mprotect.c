#include "cam_os_wrapper.h"
#include "sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_frc.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_cmdq.h"
#include "sys/mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "drv_miu.h"
#include "mi_sys_mma.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_local.h"

#define INVALID_PHY_ADDR                   0xFFFFFFFFUL
#define ARM_MIU0_BUS_BASE                  0x20000000
#define MIU_NUM                            1
#define MIU_BLOCK_NUM                      64
#define MIU_CLIENT_ID_NUM                  64
#define KERNEL_PROTECT_ID_NUM              32
#define MIU_PROTECT_ALIGN_UP(x)            (((x) + 0xfffULL) & ~0xfffULL)
#define MIU_PROTECT_ALIGN_DOWN(x)          ((x) & ~0xfffULL)


int g_kprotectEnabled = 1;

static MI_SYS_Mprotect_Ranges_t g_miuKranges;

void MI_SYS_Mprotect_CpuBusAddrToMiuOffset(long long unsigned int cpu_bus_addr, unsigned int *miu,
                                           long unsigned int *offset)
{
    *miu = 0xff;
    if (cpu_bus_addr >= ARM_MIU0_BUS_BASE)
    {
        *miu    = 0;
        *offset = cpu_bus_addr - ARM_MIU0_BUS_BASE;
    }
    else
    {
        CamOsPrintf("\033[35mFunction = %s, Line = %d, Error, Unknown MIU, for cpu_bus_addr is 0x%llX\033[m\n",
                    __PRETTY_FUNCTION__, 60, cpu_bus_addr);
    }
}

static MI_U32 _MI_SYS_Mprotect_SetMiuProtect(unsigned char miuBlockIndex, short unsigned int *pu16ProtectId,
                                             long long unsigned int start, long long unsigned int end, int flag)
{
    if (!g_kprotectEnabled)
    {
        CamOsPrintf(KERN_DEBUG "ignore kernel miu protect on mma heap!!!\n");
        return 0;
    }
    CamOsPrintf(KERN_DEBUG "start:0x%llx,end:0x%llx,block_id:%d,flag:%d\n", start, end, miuBlockIndex, flag);
    if (flag)
    {
        return sstar_miu_protect_enable(miuBlockIndex, pu16ProtectId, FALSE, start, end);
    }
    return sstar_miu_protect_disable(miuBlockIndex);
}

int MI_SYS_Mprotect_GetIdleBlockIndx(int miu_index, MI_BOOL bNeedMmuBlock)
{
    return sstar_miu_protect_query(bNeedMmuBlock);
}

MI_BOOL MI_SYS_Mprotect_SetAccessFromVpaOnly(int miu_block_id, long long unsigned int start, long long unsigned int end, int flag)
{
    return FALSE;
}

int MI_SYS_Mprotect_SetMiuProtectIdList(unsigned char miu_number, unsigned char miu_block_id,
                                        short unsigned int *pu16ProtectId, unsigned int u32ClientIdNum,
                                        long long unsigned int start, long long unsigned int end, int flag)
{
    MI_SYS_Mprotect_Range_t *range;
    unsigned int             index;
    unsigned short           au16ClearProId[1] = {0};

    if (!pu16ProtectId || miu_block_id >= MIU_BLOCK_NUM || miu_number >= MIU_NUM)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsPrintf("miu_number:%d,start:0x%llx,end:0x%llx,block_id:%d,flag:%d\n", miu_number, start, end, miu_block_id,
                flag);
    CamOsMutexLock(&g_miuKranges.lock);
    if (flag == 0)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &g_miuKranges.list_head, list_node)
        {
            if (range->miuBlockIndex == miu_block_id)
            {
                break;
            }
        }
        if (&range->list_node == &g_miuKranges.list_head)
        {
            goto FAILED;
        }
        if (_MI_SYS_Mprotect_SetMiuProtect(miu_block_id, au16ClearProId, range->start_cpu_bus_pa,
                                           range->start_cpu_bus_pa + range->length, 0))
        {
            goto FAILED;
        }
        CAM_OS_LIST_DEL(&range->list_node);
        CamOsMemRelease(range);
        g_miuKranges.krange_num--;
    }
    else if (flag == 1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &g_miuKranges.list_head, list_node)
        {
            if (range->miuBlockIndex == miu_block_id)
            {
                goto FAILED;
            }
        }
        start = MIU_PROTECT_ALIGN_UP(start);
        end   = MIU_PROTECT_ALIGN_DOWN(end);
        if (_MI_SYS_Mprotect_SetMiuProtect(miu_block_id, pu16ProtectId, start, end, 1))
        {
            goto FAILED;
        }
        range = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
        if (!range)
        {
            CamOsPrintf("\nno memory\n");
            CamOsMutexUnlock(&g_miuKranges.lock);
            return MI_ERR_SYS_NOBUF;
        }
        CamOsMemset(range, 0, sizeof(MI_SYS_Mprotect_Range_t));
        range->miuBlockIndex    = miu_block_id;
        range->start_cpu_bus_pa = start;
        range->length           = end - start;
        u32ClientIdNum          = u32ClientIdNum > MIU_CLIENT_ID_NUM ? MIU_CLIENT_ID_NUM : u32ClientIdNum;
        for (index = 0; index < u32ClientIdNum; index++)
        {
            range->au16ProtectId[index] = pu16ProtectId[index];
        }
        range->au16ProtectId[index] = 0;
        CAM_OS_INIT_LIST_HEAD(&range->list_node);
        CAM_OS_LIST_ADD(&range->list_node, &g_miuKranges.list_head);
        g_miuKranges.krange_num++;
    }
    CamOsMutexUnlock(&g_miuKranges.lock);
    return MI_SUCCESS;

FAILED:
    CamOsMutexUnlock(&g_miuKranges.lock);
    return MI_ERR_SYS_FAILED;
}

MI_S32 MI_SYS_Mprotect_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId,
                                     long long unsigned int start, long long unsigned int end, int flag)
{
    unsigned short au16SetProId[MIU_CLIENT_ID_NUM + 1] = {0};
    unsigned char  uclength                            = 0;
    char *         dString;
    char *         ps8After = NULL;

    if (!MI_SYS_Mprotect_IsEnableMiuProtect())
    {
        return MI_SUCCESS;
    }
    if (!pu8ProtectId || !CamOsStrlen(pu8ProtectId) || miu_block_id >= MIU_BLOCK_NUM || miu_number >= MIU_NUM)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if ((start | end) & 0xfff)
    {
        CamOsPrintf("Start/end addr or size is not 4K aligned");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    while ((dString = CamOsStrsep(&pu8ProtectId, ",")) != NULL)
    {
        au16SetProId[uclength] = CamOsStrtoul(dString, &ps8After, 0);
        CamOsPrintf("au16SetProId[%d]:0x%x\n", uclength, au16SetProId[uclength]);
        uclength++;
        if (uclength >= MIU_CLIENT_ID_NUM)
        {
            au16SetProId[MIU_CLIENT_ID_NUM] = 0;
            break;
        }
    }

    return MI_SYS_Mprotect_SetMiuProtectIdList(0, miu_block_id, au16SetProId, uclength, start, end, flag);
}

MI_S32 MI_SYS_Mprotect_setMiuProtectMMa(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    struct CamOsListHead_t *pos, *q;
    unsigned long           offset            = 0;
    int                     miuIndex          = 0;
    unsigned long long      heapBaseCpuBusAddr = 0;
    MI_U64                  u32Length         = 0;
    MI_S32                  s32Ret            = MI_SUCCESS;
    MI_BOOL                 bMmuBlock         = FALSE;

    if (!MI_SYS_Mprotect_IsEnableMiuProtect())
    {
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(280, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(281, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));
        if (!CamOsStrncmp(pstMmaAllocator->heap_name, (char *)pu8MmaHeapName, CamOsStrlen((char *)pu8MmaHeapName) + 1))
        {
            heapBaseCpuBusAddr = pstMmaAllocator->heap_base_cpu_bus_addr;
            u32Length          = pstMmaAllocator->length;
        }
        else
        {
            MI_SYS_Chunk_Info_t *chunk;
            MI_SYS_Chunk_Mgr_t * pstChunkMgr = &pstMmaAllocator->chunk_mgr;
            CamOsTsemDown(&pstChunkMgr->semlock);
            chunk = pstChunkMgr->chunks;
            while (chunk)
            {
                if (chunk->used && !CamOsStrncmp(chunk->buf_name, (char *)pu8MmaHeapName, CamOsStrlen((char *)pu8MmaHeapName)))
                {
                    if (g_mmuMmaEnable && pstMmaAllocator->mmu_start_addr)
                    {
                        heapBaseCpuBusAddr = CamOsMemMiuToPhys(pstMmaAllocator->mmu_start_addr + chunk->offset);
                        if (!CamOsStrncmp(mi_sys_GetPlatformName(), "TIRAMISU", CamOsStrlen("TIRAMISU")))
                        {
                            heapBaseCpuBusAddr = pstMmaAllocator->mmu_start_addr + ARM_MIU0_BUS_BASE + chunk->offset;
                        }
                        bMmuBlock = TRUE;
                    }
                    else
                    {
                        heapBaseCpuBusAddr = pstMmaAllocator->heap_base_cpu_bus_addr + chunk->offset;
                    }
                    u32Length = chunk->length;
                    break;
                }
                chunk = chunk->next;
            }
            CamOsTsemUp(&pstChunkMgr->semlock);
        }
        if (heapBaseCpuBusAddr && u32Length)
        {
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    if (heapBaseCpuBusAddr && u32Length)
    {
        MI_SYS_Mprotect_Ranges_t *pranges;
        MI_SYS_Mprotect_Range_t * range;
        int                       miuBlockIndex = -1;
        int                       index;
        unsigned short            au16SetProId[MIU_CLIENT_ID_NUM + 1] = {0};
        MI_SYS_Mprotect_CpuBusAddrToMiuOffset(heapBaseCpuBusAddr, (unsigned int *)&miuIndex, &offset);
        pranges = &g_miuKranges;
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->start_cpu_bus_pa == MIU_PROTECT_ALIGN_UP(heapBaseCpuBusAddr)
                && range->length
                       == MIU_PROTECT_ALIGN_DOWN(heapBaseCpuBusAddr + u32Length) - MIU_PROTECT_ALIGN_UP(heapBaseCpuBusAddr))
            {
                miuBlockIndex = range->miuBlockIndex;
                break;
            }
        }
        u32ClientIdNum = u32ClientIdNum > MIU_CLIENT_ID_NUM ? MIU_CLIENT_ID_NUM : u32ClientIdNum;
        for (index = 0; index < u32ClientIdNum; index++)
        {
            au16SetProId[index] = au32ClientId[index];
            CamOsPrintf("au16SetProId[%d]:0x%x\n", index, au16SetProId[index]);
        }
        au16SetProId[index] = 0;
        if (flag)
        {
            if (miuBlockIndex != -1)
            {
                return MI_ERR_SYS_FAILED;
            }
            miuBlockIndex = MI_SYS_Mprotect_GetIdleBlockIndx(miuIndex, bMmuBlock);
        }
        if (miuBlockIndex >= MIU_BLOCK_NUM)
        {
            return MI_ERR_SYS_FAILED;
        }
        s32Ret = MI_SYS_Mprotect_SetMiuProtectIdList(miuIndex, miuBlockIndex, au16SetProId, u32ClientIdNum, heapBaseCpuBusAddr,
                                                     heapBaseCpuBusAddr + u32Length, flag);
        return s32Ret;
    }
    return MI_ERR_SYS_FAILED;
}

int MI_SYS_Mprotect_ResumeMiuProtect(void)
{
    MI_SYS_Mprotect_Range_t *range;
    int                      ret = 0;

    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(386, "resume_miu_protect_start+");
    if (!g_kprotectEnabled)
    {
        return ret;
    }
    if (g_miuKranges.krange_num)
    {
        CamOsMutexLock(&g_miuKranges.lock);
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &g_miuKranges.list_head, list_node)
        {
            if (_MI_SYS_Mprotect_SetMiuProtect(range->miuBlockIndex, range->au16ProtectId, range->start_cpu_bus_pa,
                                               range->start_cpu_bus_pa + range->length, 1))
            {
                DBG_ERR(433, "resume miu protect error\n");
                ret = MI_ERR_SYS_FAILED;
                CamOsMutexUnlock(&g_miuKranges.lock);
                goto EXIT;
            }
        }
        CamOsMutexUnlock(&g_miuKranges.lock);
    }

EXIT:
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(443, "resume_miu_protect_end-");
    return ret;
}

int MI_SYS_Mprotect_DeleteKRange(unsigned long long start_cpu_bus_pa, unsigned long length)
{
    MI_SYS_Mprotect_Ranges_t *pranges;
    MI_SYS_Mprotect_Range_t *range, *rFront = NULL, *rBack = NULL;
    unsigned char      oldBlockIndex;
    unsigned long long oldStart, oldEnd;
    unsigned long long rFrontLen, rBackLen;
    int miuBlockIndex;
    unsigned int index;
    int ret = 0;
    unsigned long offset = 0;
    int miuIndex = 0;
    if (!g_kprotectEnabled)
        return 0;
    if (!length)
        return 0;
    MI_SYS_Mprotect_CpuBusAddrToMiuOffset(start_cpu_bus_pa, (unsigned int *)&miuIndex, &offset);
    pranges = &g_miuKranges;
    CamOsMutexLock(&pranges->lock);
    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
    {
        if (start_cpu_bus_pa >= range->start_cpu_bus_pa
            && start_cpu_bus_pa + length <= range->start_cpu_bus_pa + range->length)
        {
            oldBlockIndex = range->miuBlockIndex;
            oldStart      = range->start_cpu_bus_pa;
            oldEnd        = range->start_cpu_bus_pa + range->length;
            rFrontLen = start_cpu_bus_pa - range->start_cpu_bus_pa;
            rBackLen = oldEnd - (start_cpu_bus_pa + length);
            break;
        }
    }
    if (&range->list_node == &pranges->list_head)
    {
        CamOsPrintf("not find the buffer: start_cpu_bus_pa %llx length %lu\n", start_cpu_bus_pa, length);
        ret = MI_ERR_SYS_UNEXIST;
        goto DELETE_KRANGE_DONE;
    }
    if (start_cpu_bus_pa == range->start_cpu_bus_pa)
    {
        if (rBackLen)
        {
            range->start_cpu_bus_pa = start_cpu_bus_pa + length;
            range->length           = rBackLen;
            rBack                   = range;
        }
        else
        {
            CAM_OS_LIST_DEL(&range->list_node);
            CamOsMemRelease(range);
            pranges->krange_num--;
        }
    }
    else if (rBackLen == 0)
    {
        range->length = rFrontLen;
        rFront = range;
    }
    else
    {
        miuBlockIndex = MI_SYS_Mprotect_GetIdleBlockIndx(miuIndex, FALSE);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miuIndex);
            ret = MI_ERR_SYS_UNEXIST;
            goto DELETE_KRANGE_DONE;
        }
        rBack = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
        if (!rBack)
        {
            CamOsPrintf("no memory\n");
            ret = MI_ERR_SYS_NOBUF;
            goto DELETE_KRANGE_DONE;
        }
        range->length = rFrontLen;
        rFront = range;
        CamOsMemset(rBack, 0, sizeof(MI_SYS_Mprotect_Range_t));
        rBack->start_cpu_bus_pa = start_cpu_bus_pa + length;
        rBack->length = rBackLen;
        rBack->miuBlockIndex = miuBlockIndex;
        for (index = 0; index < KERNEL_PROTECT_ID_NUM; index++)
        {
            rBack->au16ProtectId[index] = gp_kernelProtectClientId[index];
        }
        rBack->au16ProtectId[KERNEL_PROTECT_ID_NUM] = 0;
        CAM_OS_INIT_LIST_HEAD(&rBack->list_node);
        CAM_OS_LIST_ADD(&rBack->list_node, &range->list_node);
        pranges->krange_num++;
    }
    ret = _MI_SYS_Mprotect_SetMiuProtect(oldBlockIndex, gp_kernelProtectClientId, oldStart,
                                      oldEnd, 0);
    MI_SYS_BUG_ON(561, ret);
    if (rFront)
    {
        CamOsPrintf(KERN_DEBUG "r_front->miuBlockIndex:%d,r_front->start_cpu_bus_pa:0x%llx,r_front->start_cpu_bus_pa+r_front->length:0x%llx\n",
               rFront->miuBlockIndex, rFront->start_cpu_bus_pa, rFront->start_cpu_bus_pa + rFront->length);
        ret = _MI_SYS_Mprotect_SetMiuProtect(rFront->miuBlockIndex, gp_kernelProtectClientId, rFront->start_cpu_bus_pa,
                                          rFront->start_cpu_bus_pa + rFront->length, 1);
        MI_SYS_BUG_ON(571, ret);
    }
    if (rBack)
    {
        CamOsPrintf(KERN_DEBUG "r_back->miuBlockIndex:%d,r_back->start_cpu_bus_pa:0x%llx,r_back->start_cpu_bus_pa+r_back->length:0x%llx\n",
               rBack->miuBlockIndex, rBack->start_cpu_bus_pa, rBack->start_cpu_bus_pa + rBack->length);
        ret = _MI_SYS_Mprotect_SetMiuProtect(rBack->miuBlockIndex, gp_kernelProtectClientId, rBack->start_cpu_bus_pa,
                                          rBack->start_cpu_bus_pa + rBack->length, 1);
        MI_SYS_BUG_ON(582, ret);
    }
DELETE_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

int MI_SYS_Mprotect_AddKRange(unsigned long long start_cpu_bus_pa, unsigned long length)
{
    MI_SYS_Mprotect_Ranges_t *pranges;
    MI_SYS_Mprotect_Range_t *rPrev = NULL, *rNext = NULL;
    MI_SYS_Mprotect_Range_t *range;
    int miuBlockIndex;
    unsigned int index;
    int ret = 0;
    unsigned long offset = 0;
    int miuIndex = 0;
    if (!g_kprotectEnabled)
        return 0;
    if (!length)
        return 0;
    MI_SYS_Mprotect_CpuBusAddrToMiuOffset(start_cpu_bus_pa, (unsigned int *)&miuIndex, &offset);
    pranges = &g_miuKranges;
    CamOsMutexLock(&pranges->lock);
    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
    {
        if (start_cpu_bus_pa >= range->start_cpu_bus_pa + range->length)
            rPrev = range;
    }
    if (rPrev)
    {
        if (!CAM_OS_LIST_IS_LAST(&rPrev->list_node, &pranges->list_head))
            rNext = CAM_OS_LIST_ENTRY(rPrev->list_node.pNext, MI_SYS_Mprotect_Range_t, list_node);
    }

    if (rPrev && rNext && start_cpu_bus_pa == rPrev->start_cpu_bus_pa + rPrev->length
        && start_cpu_bus_pa + length == rNext->start_cpu_bus_pa)
    {
        ret = _MI_SYS_Mprotect_SetMiuProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(672, ret);
        ret = _MI_SYS_Mprotect_SetMiuProtect(rNext->miuBlockIndex, gp_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 0);
        MI_SYS_BUG_ON(678, ret);
        rPrev->length = rPrev->length + length + rNext->length;
        ret = _MI_SYS_Mprotect_SetMiuProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(684, ret);
        CAM_OS_LIST_DEL(&rNext->list_node);
        CamOsMemRelease(rNext);
        pranges->krange_num--;
    }
    else if (rPrev && start_cpu_bus_pa == rPrev->start_cpu_bus_pa + rPrev->length)
    {
        ret = _MI_SYS_Mprotect_SetMiuProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(701, ret);
        rPrev->length += length;
        ret = _MI_SYS_Mprotect_SetMiuProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(707, ret);
    }
    else if (rNext && start_cpu_bus_pa + length == rNext->start_cpu_bus_pa)
    {
        ret = _MI_SYS_Mprotect_SetMiuProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(720, ret);
        rNext->start_cpu_bus_pa = start_cpu_bus_pa;
        rNext->length += length;
        ret = _MI_SYS_Mprotect_SetMiuProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(727, ret);
    }
    else
    {
        miuBlockIndex = MI_SYS_Mprotect_GetIdleBlockIndx(miuIndex, FALSE);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miuIndex);
            ret = MI_ERR_SYS_UNEXIST;
            goto ADD_KRANGE_DONE;
        }
        range = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
        if (!range)
        {
            CamOsPrintf("no memory\n");
            ret = MI_ERR_SYS_NOBUF;
            goto ADD_KRANGE_DONE;
        }
        CamOsMemset(range, 0, sizeof(MI_SYS_Mprotect_Range_t));
        range->start_cpu_bus_pa = start_cpu_bus_pa;
        range->length = length;
        range->miuBlockIndex = miuBlockIndex;
        for (index = 0; index < KERNEL_PROTECT_ID_NUM; index++)
        {
            range->au16ProtectId[index] = gp_kernelProtectClientId[index];
        }
        range->au16ProtectId[KERNEL_PROTECT_ID_NUM] = 0;
        CAM_OS_INIT_LIST_HEAD(&range->list_node);
        if (rPrev)
            CAM_OS_LIST_ADD(&range->list_node, &rPrev->list_node);
        else
            CAM_OS_LIST_ADD(&range->list_node, &pranges->list_head);
        ret = _MI_SYS_Mprotect_SetMiuProtect(range->miuBlockIndex, gp_kernelProtectClientId, range->start_cpu_bus_pa,
                                          range->start_cpu_bus_pa + range->length, 1);
        MI_SYS_BUG_ON(770, ret);
        pranges->krange_num++;
    }
ADD_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

void MI_SYS_Mprotect_InitGlobMiuKranges(void)
{
    long unsigned int        offset    = 0;
    int                      miu_index = 0;
    MI_SYS_Mprotect_Range_t *krange;
    unsigned int             index;

    g_miuKranges.miu        = 0;
    g_miuKranges.krange_num = 0;
    CamOsMutexInit(&g_miuKranges.lock);
    CAM_OS_INIT_LIST_HEAD(&g_miuKranges.list_head);
    if (!g_kprotectEnabled)
    {
        DBG_WRN(793, "Miuprotect LX memory disable!!! Please remove miuprotect.txt in your partition!!!\n");
        return;
    }
    if (lx_mem_size != INVALID_PHY_ADDR)
    {
        MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem_addr, (unsigned int *)&miu_index, &offset);
        CamOsPrintf(KERN_DEBUG "\033[35mFunction = %s, Line = %d, Insert KProtect for LX @ MIU: %d\033[m\n",
                    __PRETTY_FUNCTION__, 803, miu_index);
        krange = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
        MI_SYS_BUG_ON(805, !krange);
        CamOsMemset(krange, 0, sizeof(MI_SYS_Mprotect_Range_t));
        CAM_OS_INIT_LIST_HEAD(&krange->list_node);
        krange->start_cpu_bus_pa = lx_mem_addr;
        krange->length           = lx_mem_size;
        krange->miuBlockIndex    = g_miuKranges.krange_num;
        for (index = 0; index < KERNEL_PROTECT_ID_NUM; index++)
        {
            krange->au16ProtectId[index] = gp_kernelProtectClientId[index];
        }
        krange->au16ProtectId[KERNEL_PROTECT_ID_NUM] = 0;
        CamOsPrintf(KERN_DEBUG "\033[35mFunction = %s, Line = %d, [INIT] for LX0 kprotect: from 0x%llX to 0x%llX, using "
                               "block %u\033[m\n",
                    __FUNCTION__, 816, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                    krange->miuBlockIndex);
        _MI_SYS_Mprotect_SetMiuProtect(krange->miuBlockIndex, gp_kernelProtectClientId, krange->start_cpu_bus_pa,
                                       krange->start_cpu_bus_pa + krange->length, 1);
        g_miuKranges.krange_num++;
        CAM_OS_LIST_ADD_TAIL(&krange->list_node, &g_miuKranges.list_head);
    }
}

int MI_SYS_Mprotect_ExitGlobMiuKranges(void)
{
    MI_SYS_Mprotect_Range_t *range;

    if (!g_kprotectEnabled)
    {
        DBG_WRN(836, "Miuprotect LX memory disable !\n");
        return 0;
    }
    CamOsMutexLock(&g_miuKranges.lock);
    while (!CAM_OS_LIST_EMPTY(&g_miuKranges.list_head))
    {
        range = CAM_OS_LIST_ENTRY(g_miuKranges.list_head.pNext, MI_SYS_Mprotect_Range_t, list_node);
        MI_SYS_BUG_ON(847, !range);
        CAM_OS_LIST_DEL(&range->list_node);
        CamOsMemRelease(range);
        g_miuKranges.krange_num--;
    }
    CamOsMutexUnlock(&g_miuKranges.lock);
    CamOsMutexDestroy(&g_miuKranges.lock);
    return 0;
}

void MI_SYS_MProtect_GetMiuInfo(MI_BOOL *bMiuProtectEnabled, MI_BOOL *bKprotectEnabled,
                                MI_SYS_Mprotect_Ranges_t **pstKranges)
{
    if (bMiuProtectEnabled)
    {
        *bMiuProtectEnabled = MI_SYS_Mprotect_IsEnableMiuProtect();
    }
    if (bKprotectEnabled)
    {
        *bKprotectEnabled = g_kprotectEnabled;
    }
    if (pstKranges)
    {
        *pstKranges = &g_miuKranges;
    }
}
