#include "cam_os_wrapper.h"
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_frc.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "drv_miu.h"
#include "mi_sys_mma.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_heap.h"
#include "sys_macros.h"

#define INVALID_PHY_ADDR                   0xFFFFFFFFUL
#define ARM_MIU0_BUS_BASE                  0x20000000
#define MIU_NUM                            1
#define MIU_BLOCK_NUM                      8
#define MIU_CLIENT_ID_NUM                  32
#define MIU_PROTECT_ALIGN_UP(x)            (((x) + 0xfffULL) & ~0xfffULL)
#define MIU_PROTECT_ALIGN_DOWN(x)          ((x) & ~0xfffULL)

#define MIU_PROTECT_COPY_ID(dst, src, num)                                \
    do                                                                    \
    {                                                                     \
        MI_U32 i, n;                                                      \
        n = (num); \
        for (i = 0; i < (n > MIU_CLIENT_ID_NUM ? MIU_CLIENT_ID_NUM : n); i++) \
        {                                                                 \
            (dst)[i] = (src)[i];                                          \
        }                                                                 \
        (dst)[i] = 0;                                                     \
    } while (0)

int g_kprotectEnabled = 1;

static MI_SYS_MPROTECT_Ranges_t g_miuKranges;

void MI_SYS_MPROTECT_CpuBusAddrToMiuOffset(long long unsigned int cpu_bus_addr, unsigned int *miu,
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
                    __FUNCTION__, 61, cpu_bus_addr);
    }
}

static MI_U32 _MI_SYS_MPROTECT_SetMiuProtect(unsigned char miuBlockIndex, short unsigned int *pu16ProtectId,
                                             long long unsigned int cpu_bus_start_addr,
                                             long long unsigned int cpu_bus_end_addr, int flag)
{
    MI_U32 ret = 0;

    if (g_kprotectEnabled)
    {
        CamOsPrintf(KERN_DEBUG "start:0x%llx,end:0x%llx,block_id:%d,flag:%d\n", cpu_bus_start_addr, cpu_bus_end_addr,
                    miuBlockIndex, flag);
        if (flag)
        {
            ret = drv_miu_protect_enable(miuBlockIndex, pu16ProtectId, FALSE, cpu_bus_start_addr, cpu_bus_end_addr);
        }
        else
        {
            ret = drv_miu_protect_disable(miuBlockIndex);
        }
    }
    else
    {
        CamOsPrintf(KERN_DEBUG "ignore kernel miu protect on mma heap!!!\n");
    }
    return ret;
}

int MI_SYS_MPROTECT_GetIdleBlockIndx(int miu_index)
{
    unsigned char index;

    index = drv_miu_protect_query(FALSE);
    return index == 0xFF ? -1 : index;
}

int MI_SYS_MPROTECT_SetMiuProtectIdList(unsigned char miu_number, unsigned char miu_block_id,
                                        short unsigned int *pu16ProtectId, unsigned int u32ClientIdNum,
                                        long long unsigned int cpu_bus_start_addr,
                                        long long unsigned int cpu_bus_end_addr, int flag)
{
    MI_SYS_MPROTECT_Ranges_t *pranges            = &g_miuKranges;
    unsigned short            au16ClearProId[1] = {0};
    MI_SYS_MPROTECT_Range_t * range;
    MI_BOOL                   bFound = FALSE;
    int                       ret;

    if (!pu16ProtectId || miu_block_id >= MIU_BLOCK_NUM || miu_number >= MIU_NUM)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsPrintf("miu_number:%d,start:0x%llx,end:0x%llx,block_id:%d,flag:%d\n", miu_number, cpu_bus_start_addr,
                cpu_bus_end_addr, miu_block_id, flag);
    CamOsMutexLock(&pranges->pstMutexLock);
    if (flag == 0)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->stListHead, stListNode)
        {
            if (range->u8MiuBlockIndex == miu_block_id)
            {
                bFound = TRUE;
                break;
            }
        }
        if (!bFound)
        {
            CamOsMutexUnlock(&pranges->pstMutexLock);
            return MI_ERR_SYS_FAILED;
        }
        ret = _MI_SYS_MPROTECT_SetMiuProtect(miu_block_id, au16ClearProId, range->phyStartCpuBusPa,
                                             range->phyStartCpuBusPa + range->u64Length, 0);
        if (ret)
        {
            CamOsMutexUnlock(&pranges->pstMutexLock);
            return MI_ERR_SYS_FAILED;
        }
        CAM_OS_LIST_DEL(&range->stListNode);
        CamOsMemRelease(range);
        pranges->u32KrangeNum--;
    }
    else if (flag == 1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->stListHead, stListNode)
        {
            if (range->u8MiuBlockIndex == miu_block_id)
            {
                CamOsMutexUnlock(&pranges->pstMutexLock);
                return MI_ERR_SYS_FAILED;
            }
        }
        cpu_bus_start_addr = MIU_PROTECT_ALIGN_UP(cpu_bus_start_addr);
        cpu_bus_end_addr   = MIU_PROTECT_ALIGN_DOWN(cpu_bus_end_addr);
        if (cpu_bus_start_addr >= cpu_bus_end_addr)
        {
            CamOsMutexUnlock(&pranges->pstMutexLock);
            return MI_ERR_SYS_FAILED;
        }
        range = CamOsMemAlloc(sizeof(MI_SYS_MPROTECT_Range_t));
        if (!range)
        {
            CamOsPrintf("\nno memory\n");
            CamOsMutexUnlock(&pranges->pstMutexLock);
            return MI_ERR_SYS_NOBUF;
        }
        ret = _MI_SYS_MPROTECT_SetMiuProtect(miu_block_id, pu16ProtectId, cpu_bus_start_addr, cpu_bus_end_addr, 1);
        if (ret)
        {
            CamOsMemRelease(range);
            CamOsMutexUnlock(&pranges->pstMutexLock);
            return MI_ERR_SYS_FAILED;
        }
        CamOsMemset(range, 0, sizeof(MI_SYS_MPROTECT_Range_t));
        range->phyStartCpuBusPa = cpu_bus_start_addr;
        range->u64Length        = cpu_bus_end_addr - cpu_bus_start_addr;
        range->u8MiuBlockIndex  = miu_block_id;
        MIU_PROTECT_COPY_ID(range->au16ProtectId, pu16ProtectId, u32ClientIdNum);
        CAM_OS_INIT_LIST_HEAD(&range->stListNode);
        CAM_OS_LIST_ADD(&range->stListNode, &pranges->stListHead);
        pranges->u32KrangeNum++;
    }
    CamOsMutexUnlock(&pranges->pstMutexLock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_MPROTECT_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId,
                                     long long unsigned int start, long long unsigned int end, int flag)
{
    unsigned short au16SetProId[MIU_CLIENT_ID_NUM + 1] = {0};
    unsigned char  uclength                            = 0;
    char *         dString;
    char *         ps8After = NULL;

    if (!MI_SYS_IMPL_MprotectIsEnableMiuProtect())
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

    return MI_SYS_MPROTECT_SetMiuProtectIdList(0, miu_block_id, au16SetProId, uclength, start, end, flag);
}

MI_S32 MI_SYS_MPROTECT_SetMiuProtectMma(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag)
{
    if (MI_SYS_IMPL_MprotectIsEnableMiuProtect())
    {
        MI_SYS_MMA_Allocator_t *pstMmaAllocator;
        struct CamOsListHead_t *pos, *q;
        unsigned long           offset             = 0;
        int                     miuIndex           = 0;
        unsigned long long      heapBaseCpuBusAddr = 0;
        MI_U64                  u32Length          = 0;
        MI_S32                  s32Ret             = MI_SUCCESS;

        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
        {
            pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_MMA_Allocator_t, stList);
            MI_SYS_BUG_ON(278, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
            MI_SYS_BUG_ON(279, CAM_OS_LIST_EMPTY(&pstMmaAllocator->stList));
            if (!CamOsStrncmp(pstMmaAllocator->au8HeapName, (char *)pu8MmaHeapName, CamOsStrlen((char *)pu8MmaHeapName) + 1))
            {
                heapBaseCpuBusAddr = pstMmaAllocator->phyHeapBaseCpuBusAddr;
                u32Length          = pstMmaAllocator->vLength;
            }
            else
            {
                MI_SYS_CHUNK_Info_t *chunk;
                MI_SYS_CHUNK_Mgr_t * pstChunkMgr = &pstMmaAllocator->stChunkMgr;

                CamOsTsemDown(&pstChunkMgr->pstSemLock);
                chunk = pstChunkMgr->pstChunks;
                while (chunk)
                {
                    if (chunk->s32Used && !CamOsStrncmp(chunk->au8BufName, (char *)pu8MmaHeapName, CamOsStrlen((char *)pu8MmaHeapName)))
                    {
                        heapBaseCpuBusAddr = pstMmaAllocator->phyHeapBaseCpuBusAddr + chunk->vOffset;
                        u32Length          = chunk->vLength;
                        break;
                    }
                    chunk = chunk->next;
                }
                CamOsTsemUp(&pstChunkMgr->pstSemLock);
            }
            if (heapBaseCpuBusAddr && u32Length)
            {
                break;
            }
        }
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        if (heapBaseCpuBusAddr && u32Length)
        {
            MI_SYS_MPROTECT_Ranges_t *pranges;
            MI_SYS_MPROTECT_Range_t * range;
            int                       miuBlockIndex = -1;
            int                       index;
            unsigned short            au16SetProId[MIU_CLIENT_ID_NUM + 1] = {0};

            MI_SYS_MPROTECT_CpuBusAddrToMiuOffset(heapBaseCpuBusAddr, (unsigned int *)&miuIndex, &offset);
            pranges = &g_miuKranges;
            CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->stListHead, stListNode)
            {
                if (range->phyStartCpuBusPa == MIU_PROTECT_ALIGN_UP(heapBaseCpuBusAddr)
                    && range->u64Length
                           == MIU_PROTECT_ALIGN_DOWN(heapBaseCpuBusAddr + u32Length) - MIU_PROTECT_ALIGN_UP(heapBaseCpuBusAddr))
                {
                    miuBlockIndex = range->u8MiuBlockIndex;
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
                miuBlockIndex = MI_SYS_MPROTECT_GetIdleBlockIndx(miuIndex);
            }
            if (miuBlockIndex < MIU_BLOCK_NUM)
            {
            s32Ret = MI_SYS_MPROTECT_SetMiuProtectIdList(miuIndex, miuBlockIndex, au16SetProId, u32ClientIdNum,
                                                         heapBaseCpuBusAddr, heapBaseCpuBusAddr + u32Length, flag);
            return s32Ret;
            }
        }
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

int MI_SYS_MPROTECT_ResumeMiuProtect(void)
{
    MI_SYS_MPROTECT_Range_t *range;
    int                      ret = 0;

    g_miSysInternalApis.mi_sys_RecodeTimeStamp(373, "resume_miu_protect_start+");
    if (!g_kprotectEnabled)
    {
        return ret;
    }
    if (g_miuKranges.u32KrangeNum)
    {
        CamOsMutexLock(&g_miuKranges.pstMutexLock);
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &g_miuKranges.stListHead, stListNode)
        {
            if (_MI_SYS_MPROTECT_SetMiuProtect(range->u8MiuBlockIndex, range->au16ProtectId, range->phyStartCpuBusPa,
                                               range->phyStartCpuBusPa + range->u64Length, 1))
            {
                DBG_ERR(419, "resume miu protect error\n");
                ret = MI_ERR_SYS_FAILED;
                CamOsMutexUnlock(&g_miuKranges.pstMutexLock);
                goto EXIT;
            }
        }
        CamOsMutexUnlock(&g_miuKranges.pstMutexLock);
    }

EXIT:
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(429, "resume_miu_protect_end-");
    return ret;
}

int MI_SYS_MPROTECT_DeleteKRange(unsigned long long phyStartCpuBusPa, unsigned long length)
{
    MI_SYS_MPROTECT_Ranges_t *pranges;
    MI_SYS_MPROTECT_Range_t * range, *rFront = NULL, *rBack = NULL;
    MI_SYS_MPROTECT_Range_t   old;
    unsigned long long        rFrontLen, rBackLen;
    int                       miuBlockIndex;
    MI_BOOL                   find     = FALSE;
    int                       ret      = 0;
    unsigned long             offset   = 0;
    int                       miuIndex = 0;

    if (!g_kprotectEnabled)
    {
        return 0;
    }
    if (!length)
    {
        return 0;
    }
    MI_SYS_MPROTECT_CpuBusAddrToMiuOffset(phyStartCpuBusPa, (unsigned int *)&miuIndex, &offset);
    pranges = &g_miuKranges;
    CamOsMutexLock(&pranges->pstMutexLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->stListHead, stListNode)
    {
        if (phyStartCpuBusPa >= range->phyStartCpuBusPa
            && phyStartCpuBusPa + length <= range->phyStartCpuBusPa + range->u64Length)
        {
            find                 = TRUE;
            old.phyStartCpuBusPa = range->phyStartCpuBusPa;
            old.u64Length        = range->u64Length;
            old.u8MiuBlockIndex  = range->u8MiuBlockIndex;
            break;
        }
    }
    if (!find)
    {
        CamOsPrintf("not find the buffer: phyStartCpuBusPa %llx length %lu\n", phyStartCpuBusPa, length);
        ret = MI_ERR_SYS_UNEXIST;
        goto DELETE_KRANGE_DONE;
    }
    rFrontLen = phyStartCpuBusPa - range->phyStartCpuBusPa;
    rBackLen  = range->phyStartCpuBusPa + range->u64Length - (phyStartCpuBusPa + length);

    if (rFrontLen && rBackLen)
    {
        miuBlockIndex = MI_SYS_MPROTECT_GetIdleBlockIndx(miuIndex);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miuIndex);
            ret = MI_ERR_SYS_UNEXIST;
            goto DELETE_KRANGE_DONE;
        }
        rBack = CamOsMemAlloc(sizeof(MI_SYS_MPROTECT_Range_t));
        if (!rBack)
        {
            CamOsPrintf("no memory\n");
            ret = MI_ERR_SYS_NOBUF;
            goto DELETE_KRANGE_DONE;
        }
        rFront            = range;
        rFront->u64Length = rFrontLen;

        CamOsMemset(rBack, 0, sizeof(MI_SYS_MPROTECT_Range_t));
        rBack->phyStartCpuBusPa = phyStartCpuBusPa + length;
        rBack->u64Length        = rBackLen;
        rBack->u8MiuBlockIndex  = miuBlockIndex;
        MIU_PROTECT_COPY_ID(rBack->au16ProtectId, gp_kernelProtectClientId, MIU_CLIENT_ID_NUM);
        CAM_OS_INIT_LIST_HEAD(&rBack->stListNode);
        CAM_OS_LIST_ADD(&rBack->stListNode, &rFront->stListNode);
        pranges->u32KrangeNum++;
    }
    else if (rFrontLen)
    {
        rFront            = range;
        rFront->u64Length = rFrontLen;
    }
    else if (rBackLen)
    {
        rBack                   = range;
        rBack->phyStartCpuBusPa = phyStartCpuBusPa + length;
        rBack->u64Length        = rBackLen;
    }
    else
    {
        CAM_OS_LIST_DEL(&range->stListNode);
        CamOsMemRelease(range);
        pranges->u32KrangeNum--;
    }

    ret = _MI_SYS_MPROTECT_SetMiuProtect(old.u8MiuBlockIndex, gp_kernelProtectClientId, old.phyStartCpuBusPa,
                                         old.phyStartCpuBusPa + old.u64Length, 0);
    MI_SYS_BUG_ON(547, ret);
    if (rFront)
    {
        CamOsPrintf(KERN_DEBUG "r_front->u8MiuBlockIndex:%d,r_front->phyStartCpuBusPa:0x%llx,r_front->phyStartCpuBusPa+r_front->length:0x%llx\n",
                    rFront->u8MiuBlockIndex, rFront->phyStartCpuBusPa, rFront->phyStartCpuBusPa + rFront->u64Length);
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rFront->u8MiuBlockIndex, gp_kernelProtectClientId, rFront->phyStartCpuBusPa,
                                             rFront->phyStartCpuBusPa + rFront->u64Length, 1);
        MI_SYS_BUG_ON(559, ret);
    }
    if (rBack)
    {
        CamOsPrintf(KERN_DEBUG "r_back->u8MiuBlockIndex:%d,r_back->phyStartCpuBusPa:0x%llx,r_back->phyStartCpuBusPa+r_back->length:0x%llx\n",
                    rBack->u8MiuBlockIndex, rBack->phyStartCpuBusPa, rBack->phyStartCpuBusPa + rBack->u64Length);
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rBack->u8MiuBlockIndex, gp_kernelProtectClientId, rBack->phyStartCpuBusPa,
                                             rBack->phyStartCpuBusPa + rBack->u64Length, 1);
        MI_SYS_BUG_ON(571, ret);
    }
DELETE_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->pstMutexLock);
    return ret;
}

int MI_SYS_MPROTECT_AddKRange(unsigned long long phyStartCpuBusPa, unsigned long length)
{
    MI_SYS_MPROTECT_Ranges_t *pranges;
    MI_SYS_MPROTECT_Range_t *rPrev = NULL, *rNext = NULL;
    MI_SYS_MPROTECT_Range_t *range;
    int miuBlockIndex;
    int ret = 0;
    unsigned long offset = 0;
    int miuIndex = 0;
    if (!g_kprotectEnabled)
        return 0;
    if (!length)
        return 0;
    MI_SYS_MPROTECT_CpuBusAddrToMiuOffset(phyStartCpuBusPa, (unsigned int *)&miuIndex, &offset);
    pranges = &g_miuKranges;
    CamOsMutexLock(&pranges->pstMutexLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->stListHead, stListNode)
    {
        if (phyStartCpuBusPa >= range->phyStartCpuBusPa + range->u64Length)
            rPrev = range;
    }
    if (rPrev)
    {
        if (!CAM_OS_LIST_IS_LAST(&rPrev->stListNode, &pranges->stListHead))
            rNext = CAM_OS_LIST_ENTRY(rPrev->stListNode.pNext, MI_SYS_MPROTECT_Range_t, stListNode);
    }

    if (rPrev && rNext && phyStartCpuBusPa == rPrev->phyStartCpuBusPa + rPrev->u64Length
        && phyStartCpuBusPa + length == rNext->phyStartCpuBusPa)
    {
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rPrev->u8MiuBlockIndex, gp_kernelProtectClientId, rPrev->phyStartCpuBusPa,
                                          rPrev->phyStartCpuBusPa + rPrev->u64Length, 0);
        MI_SYS_BUG_ON(662, ret);
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rNext->u8MiuBlockIndex, gp_kernelProtectClientId, rNext->phyStartCpuBusPa,
                                          rNext->phyStartCpuBusPa + rNext->u64Length, 0);
        MI_SYS_BUG_ON(668, ret);
        rPrev->u64Length = rPrev->u64Length + length + rNext->u64Length;
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rPrev->u8MiuBlockIndex, gp_kernelProtectClientId, rPrev->phyStartCpuBusPa,
                                          rPrev->phyStartCpuBusPa + rPrev->u64Length, 1);
        MI_SYS_BUG_ON(674, ret);
        CAM_OS_LIST_DEL(&rNext->stListNode);
        CamOsMemRelease(rNext);
        pranges->u32KrangeNum--;
    }
    else if (rPrev && phyStartCpuBusPa == rPrev->phyStartCpuBusPa + rPrev->u64Length)
    {
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rPrev->u8MiuBlockIndex, gp_kernelProtectClientId, rPrev->phyStartCpuBusPa,
                                          rPrev->phyStartCpuBusPa + rPrev->u64Length, 0);
        MI_SYS_BUG_ON(691, ret);
        rPrev->u64Length += length;
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rPrev->u8MiuBlockIndex, gp_kernelProtectClientId, rPrev->phyStartCpuBusPa,
                                          rPrev->phyStartCpuBusPa + rPrev->u64Length, 1);
        MI_SYS_BUG_ON(697, ret);
    }
    else if (rNext && phyStartCpuBusPa + length == rNext->phyStartCpuBusPa)
    {
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rNext->u8MiuBlockIndex, gp_kernelProtectClientId, rNext->phyStartCpuBusPa,
                                          rNext->phyStartCpuBusPa + rNext->u64Length, 0);
        MI_SYS_BUG_ON(710, ret);
        rNext->phyStartCpuBusPa = phyStartCpuBusPa;
        rNext->u64Length += length;
        ret = _MI_SYS_MPROTECT_SetMiuProtect(rNext->u8MiuBlockIndex, gp_kernelProtectClientId, rNext->phyStartCpuBusPa,
                                          rNext->phyStartCpuBusPa + rNext->u64Length, 1);
        MI_SYS_BUG_ON(717, ret);
    }
    else
    {
        miuBlockIndex = MI_SYS_MPROTECT_GetIdleBlockIndx(miuIndex);
        if (miuBlockIndex < 0)
        {
            CamOsPrintf("no idle miu protect block in miu %d\n", miuIndex);
            ret = MI_ERR_SYS_UNEXIST;
            goto ADD_KRANGE_DONE;
        }
        range = CamOsMemAlloc(sizeof(MI_SYS_MPROTECT_Range_t));
        if (!range)
        {
            CamOsPrintf("no memory\n");
            ret = MI_ERR_SYS_NOBUF;
            goto ADD_KRANGE_DONE;
        }
        CamOsMemset(range, 0, sizeof(MI_SYS_MPROTECT_Range_t));
        range->phyStartCpuBusPa = phyStartCpuBusPa;
        range->u64Length = length;
        range->u8MiuBlockIndex = miuBlockIndex;
        MIU_PROTECT_COPY_ID(range->au16ProtectId, gp_kernelProtectClientId, MIU_CLIENT_ID_NUM);
        CAM_OS_INIT_LIST_HEAD(&range->stListNode);
        if (rPrev)
            CAM_OS_LIST_ADD(&range->stListNode, &rPrev->stListNode);
        else
            CAM_OS_LIST_ADD(&range->stListNode, &pranges->stListHead);
        ret = _MI_SYS_MPROTECT_SetMiuProtect(range->u8MiuBlockIndex, gp_kernelProtectClientId, range->phyStartCpuBusPa,
                                          range->phyStartCpuBusPa + range->u64Length, 1);
        MI_SYS_BUG_ON(759, ret);
        pranges->u32KrangeNum++;
    }
ADD_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->pstMutexLock);
    return ret;
}

void MI_SYS_MPROTECT_InitGlobMiuKranges(void)
{
    long unsigned int        offset    = 0;
    int                      miu_index = 0;
    MI_SYS_MPROTECT_Range_t *krange;

    g_miuKranges.u8Miu        = 0;
    g_miuKranges.u32KrangeNum = 0;
    CamOsMutexInit(&g_miuKranges.pstMutexLock);
    CAM_OS_INIT_LIST_HEAD(&g_miuKranges.stListHead);
    if (!g_kprotectEnabled)
    {
        DBG_WRN(780, "Miuprotect LX memory disable!!! Please remove miuprotect.txt in your partition!!!\n");
        return;
    }
    if (lx_mem_size != INVALID_PHY_ADDR)
    {
        MI_SYS_MPROTECT_CpuBusAddrToMiuOffset(lx_mem_addr, (unsigned int *)&miu_index, &offset);
        CamOsPrintf(KERN_DEBUG "\033[35mFunction = %s, Line = %d, Insert KProtect for LX @ MIU: %d\033[m\n",
                    __FUNCTION__, 789, miu_index);
        krange = CamOsMemAlloc(sizeof(MI_SYS_MPROTECT_Range_t));
        MI_SYS_BUG_ON(791, !krange);
        CamOsMemset(krange, 0, sizeof(MI_SYS_MPROTECT_Range_t));
        CAM_OS_INIT_LIST_HEAD(&krange->stListNode);
        krange->phyStartCpuBusPa = lx_mem_addr;
        krange->u64Length           = lx_mem_size;
        krange->u8MiuBlockIndex    = g_miuKranges.u32KrangeNum;
        MIU_PROTECT_COPY_ID(krange->au16ProtectId, gp_kernelProtectClientId, MIU_CLIENT_ID_NUM);
        CamOsPrintf(KERN_DEBUG "\033[35mFunction = %s, Line = %d, [INIT] for LX0 kprotect: from 0x%llX to 0x%llX, using "
                               "block %u\033[m\n",
                    __FUNCTION__, 804, krange->phyStartCpuBusPa, krange->phyStartCpuBusPa + krange->u64Length,
                    krange->u8MiuBlockIndex);
        _MI_SYS_MPROTECT_SetMiuProtect(krange->u8MiuBlockIndex, gp_kernelProtectClientId, krange->phyStartCpuBusPa,
                                       krange->phyStartCpuBusPa + krange->u64Length, 1);
        g_miuKranges.u32KrangeNum++;
        CAM_OS_LIST_ADD_TAIL(&krange->stListNode, &g_miuKranges.stListHead);
    }
}

int MI_SYS_MPROTECT_ExitGlobMiuKranges(void)
{
    MI_SYS_MPROTECT_Ranges_t *pranges;
    MI_SYS_MPROTECT_Range_t * range;
    int                       ret = 0;

    if (!g_kprotectEnabled)
    {
        DBG_WRN(822, "Miuprotect LX memory disable !\n");
        return 0;
    }
    pranges = &g_miuKranges;
    CamOsMutexLock(&pranges->pstMutexLock);
    while (!CAM_OS_LIST_EMPTY(&pranges->stListHead))
    {
        range = CAM_OS_LIST_ENTRY(pranges->stListHead.pNext, MI_SYS_MPROTECT_Range_t, stListNode);
        CAM_OS_LIST_DEL(&range->stListNode);
        CamOsMemRelease(range);
        pranges->u32KrangeNum--;
    }
    CamOsMutexUnlock(&pranges->pstMutexLock);
    CamOsMutexDestroy(&pranges->pstMutexLock);
    return ret;
}

void MI_SYS_MPROTECT_GetMiuInfo(MI_BOOL *bMiuProtectEnabled, MI_BOOL *bKprotectEnabled,
                                MI_SYS_MPROTECT_Ranges_t **pstKranges)
{
    if (bMiuProtectEnabled)
    {
        *bMiuProtectEnabled = MI_SYS_IMPL_MprotectIsEnableMiuProtect();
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
