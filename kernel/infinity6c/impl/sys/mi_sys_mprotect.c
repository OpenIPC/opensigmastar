#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/printk.h>
#include "mdrv_miu.h"
#include "mstar_chip.h"

#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_common.h"

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#define INVALID_PHY_ADDR                   0xFFFFFFFFUL
#define MIU_NUM                            16
#define MIU_BLOCK_NUM                      16
#define MMU_BLOCK_NUM                      16
#define MIU_CLIENT_ID_NUM                  32

typedef enum
{
    E_MIU_BLOCK_IDLE = 0,
    E_MIU_BLOCK_BUSY = 1,
} MI_SYS_MPROTECT_BLOCK_STATUS_e;

struct MI_SYS_Mprotect_Ranges_s
{
    unsigned char                  miu;
    MI_SYS_MPROTECT_BLOCK_STATUS_e miuBlockStatus[MIU_BLOCK_NUM + MMU_BLOCK_NUM];
    unsigned int                   krange_num;
    struct CamOsListHead_t         list_head;
    CamOsMutex_t                   lock;
};
typedef struct MI_SYS_Mprotect_Ranges_s MI_SYS_Mprotect_Ranges_t;

struct MI_SYS_Mprotect_Range_s
{
    unsigned char          miuBlockIndex;
    unsigned long long     start_cpu_bus_pa;
    unsigned long long     length;
    struct CamOsListHead_t list_node;
};
typedef struct MI_SYS_Mprotect_Range_s MI_SYS_Mprotect_Range_t;

extern unsigned long          lx_mem_addr;
extern unsigned long          lx_mem_size;
extern unsigned long          lx_mem2_addr;
extern unsigned long          lx_mem2_size;
extern unsigned long          lx_mem3_addr;
extern unsigned long          lx_mem3_size;
extern unsigned char          u8_MiuWhiteListNum;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t            g_mmaListSemlock;
extern MI_BOOL                g_mmuMmaEnable;

void MI_SYS_Mprotect_MiuProtectWrite(char *pBuf, int nLen, void *pData);
void MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData);
int  MI_SYS_Mprotect_SetMiuProtectIdList(unsigned char miu_number, unsigned char miu_block_id,
                                         unsigned short *pu16ProtectId, unsigned long long start,
                                         unsigned long long end, int flag);

int g_kprotectEnabled = 1;

static MI_SYS_Mprotect_Ranges_t g_miuKranges[MIU_NUM];

static inline void _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(unsigned long long cpu_bus_addr, unsigned int *miu,
                                                          unsigned long *offset)
{
    *miu = 0xff;
    if (cpu_bus_addr >= ARM_MIU2_BUS_BASE)
    {
        *miu    = 2;
        *offset = cpu_bus_addr - ARM_MIU2_BUS_BASE;
    }
    else if (cpu_bus_addr >= ARM_MIU1_BUS_BASE)
    {
        *miu    = 1;
        *offset = cpu_bus_addr - ARM_MIU1_BUS_BASE;
    }
    else if (cpu_bus_addr >= ARM_MIU0_BUS_BASE)
    {
        *miu    = 0;
        *offset = cpu_bus_addr - ARM_MIU0_BUS_BASE;
    }
    else
    {
        CamOsPrintf("\033[35mFunction = %s, Line = %d, Error, Unknown MIU, for cpu_bus_addr is 0x%llX\033[m\n",
                    __PRETTY_FUNCTION__, 101, cpu_bus_addr);
    }
}

static inline bool _MI_SYS_Mprotect_MiuKernelProtect(unsigned char miuBlockIndex, unsigned short *pu8ProtectId,
                                                     unsigned long long start, unsigned long long end, int flag)
{
    bool ret = TRUE;

    MI_SYS_BUG_ON(111, !gp_kernelProtectClientId);

    if (g_kprotectEnabled)
    {
        CamOsPrintf("start:0x%llx,end:0x%llx,block_id:%d,flag:%d\n", start, end, miuBlockIndex, flag);
        ret = MDrv_MIU_Protect(miuBlockIndex, pu8ProtectId, start, end, flag);
    }
    else
    {
        CamOsPrintf("ignore kernel miu protect on mma heap!!!\n");
    }

    return ret;
}

static inline int _insertKRange(int miu_index, unsigned long lx_addr, unsigned long lx_length)
{
    MI_SYS_Mprotect_Range_t *krange;

    if (!g_kprotectEnabled)
    {
        return 0;
    }

    if (!CAM_OS_LIST_EMPTY(&g_miuKranges[miu_index].list_head))
    {
        krange = CAM_OS_LIST_LAST_ENTRY(&g_miuKranges[miu_index].list_head, MI_SYS_Mprotect_Range_t, list_node);
        if (krange->start_cpu_bus_pa + krange->length == lx_addr)
        {
            _MI_SYS_Mprotect_MiuKernelProtect(krange->miuBlockIndex, gp_kernelProtectClientId, krange->start_cpu_bus_pa,
                                              krange->start_cpu_bus_pa + krange->length, 0);
            krange->length += lx_length;
            _MI_SYS_Mprotect_MiuKernelProtect(krange->miuBlockIndex, gp_kernelProtectClientId, krange->start_cpu_bus_pa,
                                              krange->start_cpu_bus_pa + krange->length, 1);
            return 0;
        }
    }

    return -1;
}

inline int MI_SYS_Mprotect_GetIdleBlockIndx(int miu_index, bool bNeedMmuBlock)
{
    int                       index;
    MI_SYS_Mprotect_Ranges_t *pranges = &g_miuKranges[miu_index];

    if (bNeedMmuBlock)
    {
        for (index = MIU_BLOCK_NUM; index < MIU_BLOCK_NUM + MMU_BLOCK_NUM; index++)
        {
            if (pranges->miuBlockStatus[index] == E_MIU_BLOCK_IDLE)
            {
                return index;
            }
        }
    }
    else
    {
        for (index = 0; index < MIU_BLOCK_NUM; index++)
        {
            if (pranges->miuBlockStatus[index] == E_MIU_BLOCK_IDLE)
            {
                return index;
            }
        }
    }

    return -1;
}

bool MI_SYS_Mprotect_SetAccessFromVpaOnly(int miu_block_id, unsigned long long start, unsigned long long end, int flag)
{
    return FALSE;
}

int MI_SYS_Mprotect_SetMiuProtectIdList(unsigned char miu_number, unsigned char miu_block_id,
                                        unsigned short *pu16ProtectId, unsigned long long start, unsigned long long end,
                                        int flag)
{
    bool                      bProtectRet;
    MI_SYS_Mprotect_Ranges_t *pranges;
    unsigned short            au8ClearProId[1] = {0};
    MI_SYS_Mprotect_Range_t * range;
    int                       ret = 0;

    if (!pu16ProtectId || miu_block_id >= MIU_BLOCK_NUM + MMU_BLOCK_NUM || miu_number >= MIU_NUM)
    {
        return -4;
    }

    CamOsPrintf("miu_number:%d,start:0x%llx,end:0x%llx,block_id:%d,flag:%d\n", miu_number, start, end, miu_block_id,
                flag);

    pranges = &g_miuKranges[miu_number];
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
            {
                break;
            }
        }

        bProtectRet = MDrv_MIU_Protect(miu_block_id, au8ClearProId, range->start_cpu_bus_pa,
                                       range->start_cpu_bus_pa + range->length, 0);
        if (!bProtectRet)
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
            {
                break;
            }
        }

        start       = ALIGN(start, 0x2000);
        end         = ALIGN_DOWN(end, 0x2000);
        bProtectRet = MDrv_MIU_Protect(miu_block_id, pu16ProtectId, start, end, 1);
        if (!bProtectRet)
        {
            CamOsMutexUnlock(&pranges->lock);
            return -3;
        }

        range = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
        if (!range)
        {
            CamOsPrintf("\nno memory\n");
            CamOsMutexUnlock(&pranges->lock);
            return -5;
        }

        range->miuBlockIndex    = miu_block_id;
        range->start_cpu_bus_pa = start;
        range->length           = end - start;
        CAM_OS_INIT_LIST_HEAD(&range->list_node);
        CAM_OS_LIST_ADD(&range->list_node, &pranges->list_head);
        pranges->krange_num++;
        pranges->miuBlockStatus[miu_block_id] = E_MIU_BLOCK_BUSY;
    }

    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

MI_S32 MI_SYS_Mprotect_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId,
                                     unsigned long long start, unsigned long long end, int flag)
{
    unsigned short au16SetProId[MIU_CLIENT_ID_NUM + 1] = {0};
    unsigned char  uclength;
    char *         dString;
    char *         ps8After = NULL;

    if (!MI_SYS_Mprotect_IsEnableMiuProtect())
    {
        return 0;
    }

    if (!pu8ProtectId || miu_block_id >= MIU_BLOCK_NUM + MMU_BLOCK_NUM || miu_number >= MIU_NUM)
    {
        return -4;
    }

    if ((start | end) & 0xfff)
    {
        CamOsPrintf("Start/end addr or size is not 4K aligned");
        return -4;
    }

    for (uclength = 0; uclength < MIU_CLIENT_ID_NUM; uclength++)
    {
        dString = strsep(&pu8ProtectId, ",");
        if (!dString)
        {
            break;
        }
        au16SetProId[uclength] = CamOsStrtoul(dString, &ps8After, 0);
        CamOsPrintf("au16SetProId[%d]:0x%x\n", uclength, au16SetProId[uclength]);
    }
    au16SetProId[uclength] = 0;

    return MI_SYS_Mprotect_SetMiuProtectIdList(miu_number, miu_block_id, au16SetProId, start, end, flag);
}

int MI_SYS_Mprotect_ResumeMiuProtect(void)
{
    MI_SYS_Mprotect_Ranges_t *pranges;
    MI_SYS_Mprotect_Range_t * range;
    int                       ret = 0;
    int                       miu_index;
    bool                      protect_ret;

    if (!g_kprotectEnabled)
    {
        return ret;
    }

    for (miu_index = 0; miu_index < MIU_NUM; miu_index++)
    {
        pranges = &g_miuKranges[miu_index];
        if (pranges->krange_num)
        {
            CamOsMutexLock(&pranges->lock);
            CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
            {
                CamOsPrintf("miuBlockIndex:%d,start_cpu_bus_pa:0x%lx,length:0x%lx\n", range->miuBlockIndex,
                            range->start_cpu_bus_pa, range->length);
                protect_ret =
                    _MI_SYS_Mprotect_MiuKernelProtect(range->miuBlockIndex, gp_kernelProtectClientId, range->start_cpu_bus_pa,
                                                      range->start_cpu_bus_pa + range->length, 1);
                if (!protect_ret)
                {
                    DBG_ERR(385, "Enable protect error\n");
                    CamOsMutexUnlock(&pranges->lock);
                    return ret;
                }
            }
            CamOsMutexUnlock(&pranges->lock);
        }
    }

    return ret;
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

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(413, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        MI_SYS_BUG_ON(414, CAM_OS_LIST_EMPTY(&pstMmaAllocator->list));

        if (!strcmp(pstMmaAllocator->heap_name, (char *)pu8MmaHeapName))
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
                if (chunk->used && !strcmp(chunk->buf_name, (char *)pu8MmaHeapName))
                {
                    if (g_mmuMmaEnable && pstMmaAllocator->mmu_start_addr)
                    {
                        heapBaseCpuBusAddr = mi_sys_Miu2Cpu_BusAddr(pstMmaAllocator->mmu_start_addr + chunk->offset);
                        if (!strcmp(mi_sys_GetPlatformName(), "M6"))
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
    CamOsTsemUp(&g_mmaListSemlock);

    if (heapBaseCpuBusAddr && u32Length)
    {
        MI_SYS_Mprotect_Ranges_t *pranges;
        MI_SYS_Mprotect_Range_t * range;
        int                       miuBlockIndex = -1;
        int                       index;
        unsigned short            au16SetProId[MIU_CLIENT_ID_NUM + 1] = {0};

        _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(heapBaseCpuBusAddr, (unsigned int *)&miuIndex, &offset);
        if (miuIndex >= MIU_NUM)
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }

        pranges = &g_miuKranges[miuIndex];
        CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
        {
            if (range->start_cpu_bus_pa == ALIGN(heapBaseCpuBusAddr, 0x2000)
                && range->length
                       == ALIGN_DOWN(heapBaseCpuBusAddr + u32Length, 0x2000) - ALIGN(heapBaseCpuBusAddr, 0x2000))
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
                return MI_SUCCESS;
            }
            miuBlockIndex = MI_SYS_Mprotect_GetIdleBlockIndx(miuIndex, bMmuBlock);
        }

        if (miuBlockIndex >= MIU_BLOCK_NUM + MMU_BLOCK_NUM)
        {
            return MI_ERR_SYS_FAILED;
        }

        s32Ret = MI_SYS_Mprotect_SetMiuProtectIdList(miuIndex, miuBlockIndex, au16SetProId, heapBaseCpuBusAddr,
                                                     heapBaseCpuBusAddr + u32Length, flag);
        return s32Ret;
    }

    return MI_ERR_SYS_FAILED;
}

int MI_SYS_Mprotect_DeleteKRange(unsigned long long start_cpu_bus_pa, unsigned long length)
{
    MI_SYS_Mprotect_Ranges_t *pranges;
    MI_SYS_Mprotect_Range_t *range, *rFront = NULL, *rBack = NULL;
    MI_SYS_Mprotect_Range_t old;
    unsigned long long rFrontLen, rBackLen;
    int miuBlockIndex;
    bool find = FALSE, protectRet;
    int ret = 0;
    unsigned long offset = 0;
    int miuIndex = 0;

    if (!g_kprotectEnabled)
        return 0;

    if (!length)
        return 0;

    _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(start_cpu_bus_pa, (unsigned int *)&miuIndex, &offset);
    if (miuIndex >= MIU_NUM)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pranges = &g_miuKranges[miuIndex];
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
        rBack = range;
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
        rBack->start_cpu_bus_pa = start_cpu_bus_pa + length;
        rBack->length = rBackLen;
        rBack->miuBlockIndex = miuBlockIndex;
        CAM_OS_INIT_LIST_HEAD(&rBack->list_node);
        CAM_OS_LIST_ADD(&rBack->list_node, &range->list_node);
        pranges->krange_num++;
    }

    protectRet = _MI_SYS_Mprotect_MiuKernelProtect(old.miuBlockIndex, gp_kernelProtectClientId, old.start_cpu_bus_pa,
                                      old.start_cpu_bus_pa + old.length, 0);
    MI_SYS_BUG_ON(622, !protectRet);
    pranges->miuBlockStatus[old.miuBlockIndex] = E_MIU_BLOCK_IDLE;

    if (rFront)
    {
        printk(KERN_NOTICE "r_front->miuBlockIndex:%d,r_front->start_cpu_bus_pa:0x%llx,r_front->start_cpu_bus_pa+r_front->length:0x%llx\n",
               rFront->miuBlockIndex, rFront->start_cpu_bus_pa, rFront->start_cpu_bus_pa + rFront->length);
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rFront->miuBlockIndex, gp_kernelProtectClientId, rFront->start_cpu_bus_pa,
                                          rFront->start_cpu_bus_pa + rFront->length, 1);
        MI_SYS_BUG_ON(635, !protectRet);
        pranges->miuBlockStatus[rFront->miuBlockIndex] = E_MIU_BLOCK_BUSY;
    }

    if (rBack)
    {
        printk(KERN_NOTICE "r_back->miuBlockIndex:%d,r_back->start_cpu_bus_pa:0x%llx,r_back->start_cpu_bus_pa+r_back->length:0x%llx\n",
               rBack->miuBlockIndex, rBack->start_cpu_bus_pa, rBack->start_cpu_bus_pa + rBack->length);
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rBack->miuBlockIndex, gp_kernelProtectClientId, rBack->start_cpu_bus_pa,
                                          rBack->start_cpu_bus_pa + rBack->length, 1);
        MI_SYS_BUG_ON(648, !protectRet);
        pranges->miuBlockStatus[rBack->miuBlockIndex] = E_MIU_BLOCK_BUSY;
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
    bool protectRet;
    int ret = 0;
    unsigned long offset = 0;
    int miuIndex = 0;

    if (!g_kprotectEnabled)
        return 0;

    if (!length)
        return 0;

    _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(start_cpu_bus_pa, (unsigned int *)&miuIndex, &offset);
    if (miuIndex >= MIU_NUM)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pranges = &g_miuKranges[miuIndex];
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
            rNext = CAM_OS_LIST_FIRST_ENTRY(&pranges->list_head, MI_SYS_Mprotect_Range_t, list_node);
    }

    if (rPrev && rNext && start_cpu_bus_pa == rPrev->start_cpu_bus_pa + rPrev->length
        && start_cpu_bus_pa + length == rNext->start_cpu_bus_pa)
    {
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(740, !protectRet);
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rNext->miuBlockIndex, gp_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 0);
        MI_SYS_BUG_ON(746, !protectRet);
        pranges->miuBlockStatus[rNext->miuBlockIndex] = E_MIU_BLOCK_IDLE;
        rPrev->length += length + rNext->length;
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(753, !protectRet);
        CAM_OS_LIST_DEL(&rNext->list_node);
        CamOsMemRelease(rNext);
        pranges->krange_num--;
    }
    else if (rPrev && start_cpu_bus_pa == rPrev->start_cpu_bus_pa + rPrev->length)
    {
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 0);
        MI_SYS_BUG_ON(770, !protectRet);
        rPrev->length += length;
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rPrev->miuBlockIndex, gp_kernelProtectClientId, rPrev->start_cpu_bus_pa,
                                          rPrev->start_cpu_bus_pa + rPrev->length, 1);
        MI_SYS_BUG_ON(776, !protectRet);
    }
    else if (rNext && start_cpu_bus_pa + length == rNext->start_cpu_bus_pa)
    {
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rNext->miuBlockIndex, gp_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 0);
        MI_SYS_BUG_ON(789, !protectRet);
        rNext->start_cpu_bus_pa = start_cpu_bus_pa;
        rNext->length += length;
        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(rNext->miuBlockIndex, gp_kernelProtectClientId, rNext->start_cpu_bus_pa,
                                          rNext->start_cpu_bus_pa + rNext->length, 1);
        MI_SYS_BUG_ON(796, !protectRet);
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

        range->start_cpu_bus_pa = start_cpu_bus_pa;
        range->length = length;
        range->miuBlockIndex = miuBlockIndex;
        CAM_OS_INIT_LIST_HEAD(&range->list_node);
        if (rPrev)
            CAM_OS_LIST_ADD(&range->list_node, &rPrev->list_node);
        else
            CAM_OS_LIST_ADD(&range->list_node, &pranges->list_head);

        protectRet = _MI_SYS_Mprotect_MiuKernelProtect(range->miuBlockIndex, gp_kernelProtectClientId, range->start_cpu_bus_pa,
                                          range->start_cpu_bus_pa + range->length, 1);
        MI_SYS_BUG_ON(837, !protectRet);
        pranges->miuBlockStatus[range->miuBlockIndex] = E_MIU_BLOCK_BUSY;
        pranges->krange_num++;
    }

ADD_KRANGE_DONE:
    CamOsMutexUnlock(&pranges->lock);
    return ret;
}

void MI_SYS_Mprotect_InitGlobMiuKranges(void)
{
    unsigned long            offset = 0;
    MI_SYS_Mprotect_Range_t *krange;
    int                      i, miu_index = 0;

    if (!g_kprotectEnabled)
    {
        DBG_WRN(856, "Miuprotect LX memory disable!!! Please remove miuprotect.txt in your partition!!!\n");
        return;
    }

    for (i = 0; i < MIU_NUM; i++)
    {
        g_miuKranges[i].miu = i;
        memset(g_miuKranges[i].miuBlockStatus, 0, sizeof(MI_SYS_MPROTECT_BLOCK_STATUS_e) * MIU_BLOCK_NUM);
        g_miuKranges[i].krange_num = 0;
        CamOsMutexInit(&g_miuKranges[i].lock);
        CAM_OS_INIT_LIST_HEAD(&g_miuKranges[i].list_head);
    }

    if (lx_mem_size != INVALID_PHY_ADDR)
    {
        _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem_addr, (unsigned int *)&miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX @ MIU: %d\033[m\n",
               __PRETTY_FUNCTION__, 874, miu_index);
        krange = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
        MI_SYS_BUG_ON(876, !krange);
        CAM_OS_INIT_LIST_HEAD(&krange->list_node);
        krange->start_cpu_bus_pa = lx_mem_addr;
        krange->length           = lx_mem_size;
        krange->miuBlockIndex    = g_miuKranges[miu_index].krange_num;
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX0 kprotect: from 0x%llX to 0x%llX, using block %u\033[m\n",
               __PRETTY_FUNCTION__, 886, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
               krange->miuBlockIndex);
        _MI_SYS_Mprotect_MiuKernelProtect(krange->miuBlockIndex, gp_kernelProtectClientId, krange->start_cpu_bus_pa,
                                          krange->start_cpu_bus_pa + krange->length, 1);
        g_miuKranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = E_MIU_BLOCK_BUSY;
        g_miuKranges[miu_index].krange_num++;
        CAM_OS_LIST_ADD_TAIL(&krange->list_node, &g_miuKranges[miu_index].list_head);
    }

    if (lx_mem2_size != INVALID_PHY_ADDR)
    {
        _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem2_addr, (unsigned int *)&miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX2 @ MIU: %d\033[m\n",
               __PRETTY_FUNCTION__, 901, miu_index);
        if (_insertKRange(miu_index, lx_mem2_addr, lx_mem2_size))
        {
            krange = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
            MI_SYS_BUG_ON(907, !krange);
            CAM_OS_INIT_LIST_HEAD(&krange->list_node);
            krange->start_cpu_bus_pa = lx_mem2_addr;
            krange->length           = lx_mem2_size;
            krange->miuBlockIndex    = g_miuKranges[miu_index].krange_num;
            printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX2 kprotect: from 0x%llX to 0x%llX, using block %u\033[m\n",
                   __PRETTY_FUNCTION__, 918, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                   krange->miuBlockIndex);
            _MI_SYS_Mprotect_MiuKernelProtect(krange->miuBlockIndex, gp_kernelProtectClientId, krange->start_cpu_bus_pa,
                                              krange->start_cpu_bus_pa + krange->length, 1);
            g_miuKranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = E_MIU_BLOCK_BUSY;
            g_miuKranges[miu_index].krange_num++;
            CAM_OS_LIST_ADD_TAIL(&krange->list_node, &g_miuKranges[miu_index].list_head);
        }
    }

    if (lx_mem3_size != INVALID_PHY_ADDR)
    {
        _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem3_addr, (unsigned int *)&miu_index, &offset);
        printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, Insert KProtect for LX3 @ MIU: %d\033[m\n",
               __PRETTY_FUNCTION__, 934, miu_index);
        if (_insertKRange(miu_index, lx_mem3_addr, lx_mem3_size))
        {
            krange = CamOsMemAlloc(sizeof(MI_SYS_Mprotect_Range_t));
            MI_SYS_BUG_ON(940, !krange);
            CAM_OS_INIT_LIST_HEAD(&krange->list_node);
            krange->start_cpu_bus_pa = lx_mem3_addr;
            krange->length           = lx_mem3_size;
            krange->miuBlockIndex    = g_miuKranges[miu_index].krange_num;
            printk(KERN_NOTICE "\033[35mFunction = %s, Line = %d, [INIT] for LX3 kprotect: from 0x%llX to 0x%llX, using block %u\033[m\n",
                   __PRETTY_FUNCTION__, 952, krange->start_cpu_bus_pa, krange->start_cpu_bus_pa + krange->length,
                   krange->miuBlockIndex);
            _MI_SYS_Mprotect_MiuKernelProtect(krange->miuBlockIndex, gp_kernelProtectClientId, krange->start_cpu_bus_pa,
                                              krange->start_cpu_bus_pa + krange->length, 1);
            g_miuKranges[miu_index].miuBlockStatus[krange->miuBlockIndex] = E_MIU_BLOCK_BUSY;
            g_miuKranges[miu_index].krange_num++;
            CAM_OS_LIST_ADD_TAIL(&krange->list_node, &g_miuKranges[miu_index].list_head);
        }
    }
}

int MI_SYS_Mprotect_ExitGlobMiuKranges(void)
{
    MI_SYS_Mprotect_Ranges_t *pranges;
    MI_SYS_Mprotect_Range_t * range;
    int                       ret = 0;
    int                       i;

    if (!g_kprotectEnabled)
    {
        DBG_WRN(975, "Miuprotect LX memory disable !\n");
        return ret;
    }

    for (i = 0; i < MIU_NUM; i++)
    {
        pranges = &g_miuKranges[i];
        CamOsMutexLock(&pranges->lock);
        if (!CAM_OS_LIST_EMPTY(&pranges->list_head))
        {
            while (!CAM_OS_LIST_EMPTY(&pranges->list_head))
            {
                range = CAM_OS_LIST_FIRST_ENTRY(&pranges->list_head, MI_SYS_Mprotect_Range_t, list_node);
                MI_SYS_BUG_ON(994, !range);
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

void MI_SYS_Mprotect_MiuProtectWrite(char *pBuf, int nLen, void *pData)
{
    if (MI_SYS_Mprotect_IsEnableMiuProtect())
    {
        char          dir_name_buf[150];
        char *        dString[7];
        char *        pString  = dir_name_buf;
        char *        ps8After = NULL;
        unsigned char uCount;
        int           ret;
        size_t        dir_name_buf_size = sizeof(dir_name_buf);

        if (!memcpy(dir_name_buf, pBuf, min_t(unsigned int, nLen, dir_name_buf_size - 1)))
        {
            DBG_ERR(1036, "%s :%d \n", __FUNCTION__, 1036);
            return;
        }

        if (nLen < 2)
        {
            CamOsPrintf("\n====================================================================================\n");
            CamOsPrintf("Usage:  ------------------------------------------------------------------------------\n");
            CamOsPrintf("set_miu_block_status miu_number miu_block_id ProtectId Start_address End_address 1/0-\n");
            CamOsPrintf("Parameters:\n");
            CamOsPrintf("miu_number:                0,1,2\n");
            CamOsPrintf("miu_block_id:              miu: (%d...%d) mmu: (%d...%d)\n", 0, MIU_BLOCK_NUM - 1, MIU_BLOCK_NUM,
                        MIU_BLOCK_NUM + MMU_BLOCK_NUM - 1);
            CamOsPrintf("ProtectId :                You can check in mhal_miu.c in kernel\n");
            CamOsPrintf("Start_address~End_address: The area you want to protect(Add MIU_BUS_BASE)\n");
            CamOsPrintf("\n=======================================================================\n");
            return;
        }

        for (uCount = 0; uCount < 7; uCount++)
        {
            dString[uCount] = strsep(&pString, " ");
            if (!dString[uCount])
            {
                break;
            }
        }

        if (!strcmp(dString[0], "set_miu_block3_status"))
        {
            unsigned char      miu_number, miu_block_id;
            unsigned long long start, end;
            int                flag;

            if (!dString[6])
            {
                CamOsPrintf("Too few arguments!!!\n");
                return;
            }
            miu_number   = CamOsStrtoul(dString[1], &ps8After, 0);
            miu_block_id = CamOsStrtoul(dString[2], &ps8After, 0);
            start        = CamOsStrtoull(dString[4], &ps8After, 0);
            end          = CamOsStrtoull(dString[5], &ps8After, 0);
            flag         = CamOsStrtoul(dString[6], &ps8After, 0);

            ret = MI_SYS_Mprotect_SetMiuProtect(miu_number, miu_block_id, dString[3], start, end, flag);
            if (ret)
            {
                CamOsPrintf("\nSet miu Fail!!! ret =:%d\n", ret);
                return;
            }
            CamOsPrintf("\nSet miu Success!!!\n");
        }
        else
        {
            CamOsPrintf("\n================================================================================\n");
            CamOsPrintf("Usage:  --------------------------------------------------------------------------\n");
            CamOsPrintf("set_miu_block_status miu_number Block_id ProtectId Start_address End_address 1/0-\n");
            CamOsPrintf("Parameters:\n");
            CamOsPrintf("miu_number:                0,1,2\n");
            CamOsPrintf("miu_block_id:              miu: (%d...%d) mmu: (%d...%d)\n", 0, MIU_BLOCK_NUM - 1, MIU_BLOCK_NUM,
                        MIU_BLOCK_NUM + MMU_BLOCK_NUM - 1);
            CamOsPrintf("ProtectId :                You can check in mhal_miu.c in kernel\n");
            CamOsPrintf("Start_address~End_address: The area you want to protect(Add MIU_BUS_BASE)\n");
            CamOsPrintf("\n=======================================================================\n");
        }
    }
}

void MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData)
{
    if (MI_SYS_Mprotect_IsEnableMiuProtect())
    {
        int                       i, j;
        unsigned int              u8ArrayIndex;
        MI_SYS_Mprotect_Ranges_t *pranges;
        MI_SYS_Mprotect_Range_t * range;
        unsigned long             offset          = 0;
        int                       miu_index       = 0;
        int                       lx_used_miu[16] = {-1, -1, -1};
        char *                    clientName      = CamOsMemAlloc(40);
        MI_U16 *                  pu16ProtectList;

        CamProcSeqPrintf(m, "===================  start miu_protect_info  ================================\n");
        if (!g_kprotectEnabled)
        {
            CamProcSeqPrintf(m, "Miu protect Mma Heap disabled\n");
        }
        if (lx_mem_size != INVALID_PHY_ADDR)
        {
            _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem_addr, (unsigned int *)&miu_index, &offset);
            lx_used_miu[0] = miu_index;
            CamProcSeqPrintf(m, "LX :\n");
            CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", lx_mem_addr, lx_mem_size);
        }
        if (lx_mem2_size != INVALID_PHY_ADDR)
        {
            _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem2_addr, (unsigned int *)&miu_index, &offset);
            lx_used_miu[1] = miu_index;
            CamProcSeqPrintf(m, "LX2 :\n");
            CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", lx_mem2_addr, lx_mem2_size);
        }
        if (lx_mem3_size != INVALID_PHY_ADDR)
        {
            _MI_SYS_Mprotect_CpuBusAddrToMiuOffset(lx_mem3_addr, (unsigned int *)&miu_index, &offset);
            lx_used_miu[2] = miu_index;
            CamProcSeqPrintf(m, "LX3 :\n");
            CamProcSeqPrintf(m, "cpu_start_addr:0x%llx    size:0x%llx\n", lx_mem3_addr, lx_mem3_size);
        }

        for (i = 0; i < 15; i++)
        {
            if (lx_used_miu[i] != -1)
            {
                for (j = i + 1; j < 16; j++)
                {
                    if (lx_used_miu[j] == lx_used_miu[i])
                    {
                        lx_used_miu[j] = -1;
                    }
                }
            }
        }

        CamProcSeqPrintf(m, "\n\nmiu_index   miuBlockIndex   start_cpu_bus_pa   length\n");
        for (i = 0; i < 16; i++)
        {
            if (lx_used_miu[i] == -1)
            {
                continue;
            }
            miu_index = lx_used_miu[i];
            pranges   = &g_miuKranges[miu_index];
            for (j = 0; j < MIU_BLOCK_NUM; j++)
            {
                if (pranges->miuBlockStatus[j] == E_MIU_BLOCK_BUSY)
                {
                    break;
                }
            }
            if (j == MIU_BLOCK_NUM)
            {
                CamProcSeqPrintf(m, "%d  NA NA NA\n", miu_index);
                continue;
            }

            CamOsMutexLock(&pranges->lock);
            CAM_OS_LIST_FOR_EACH_ENTRY(range, &pranges->list_head, list_node)
            {
                CamProcSeqPrintf(m, "\n\n%15s%15s%25s%25s%20s\n", "miu_index", "miuBlockIndex", "start_cpu_bus_pa",
                                 "end_cpu_bus_pa", "length");
                CamProcSeqPrintf(m, "Hex: %10x%15x%25llx%25llx%20llx\n", miu_index, range->miuBlockIndex,
                                 range->start_cpu_bus_pa, range->start_cpu_bus_pa + range->length, range->length);
                CamProcSeqPrintf(m, "\n");
                if (range->miuBlockIndex < MIU_BLOCK_NUM)
                {
                    CamProcSeqPrintf(m, "    KernelProtect IP white list:\n");
                    pu16ProtectList = MDrv_MIU_GetClientID_KernelProtect(miu_index);
                }
                else
                {
                    CamProcSeqPrintf(m, "    MmuProtect IP white list:\n");
                    pu16ProtectList = MDrv_MMU_GetClientID_KernelProtect(miu_index);
                }
                CamProcSeqPrintf(m, "%15s%40s\n", "clientId", "name");
                if (clientName)
                {
                    memset(clientName, 0, 40);
                    for (u8ArrayIndex = 0; u8ArrayIndex < u8_MiuWhiteListNum; u8ArrayIndex++)
                    {
                        if (MDrv_MIU_Get_IDEnables_Value(miu_index, range->miuBlockIndex, u8ArrayIndex))
                        {
                            CamProcSeqPrintf(m, "%13s%02x", "0x", pu16ProtectList[u8ArrayIndex]);
                            if (clientId_KernelProtectToName(pu16ProtectList[u8ArrayIndex], clientName) == -1)
                            {
                                CamProcSeqPrintf(m, "%40s", "error");
                            }
                            else
                            {
                                CamProcSeqPrintf(m, "%40s", clientName);
                            }
                            CamProcSeqPrintf(m, "\n");
                        }
                    }
                    CamProcSeqPrintf(m, "\n");
                }
            }
            CamOsMutexUnlock(&pranges->lock);
        }
        CamOsMemRelease(clientName);
    }
}
