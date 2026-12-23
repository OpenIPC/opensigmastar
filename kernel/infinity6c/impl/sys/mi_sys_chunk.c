#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc_dev.h"
#include "../../interface/include/common/mi_common_process.h"

#define DBG_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...) MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 10, "", "\033[1;31m", fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)

#define MI_SYS_BUG_ON(line, exp)                      \
    do                                                \
    {                                                 \
        if (exp)                                      \
        {                                             \
            CamOsPrintf("[%d] BUGON!\n", line);       \
            BUG();                                    \
        }                                             \
    } while (0)
#define MI_SYS_BUG(line) MI_SYS_BUG_ON(line, 1)
#define MI_SYS_ASSERT(line, x)                                                        \
    do                                                                                \
    {                                                                                 \
        if (!(x))                                                                     \
        {                                                                             \
            CamOsPrintf("%s %d \n", __FUNCTION__, line);                              \
            BUG_ON(!(x));                                                             \
        }                                                                             \
    } while (0)
#define MI_SYS_SET_MAGIC(line, p, m)                                                  \
    do                                                                                \
    {                                                                                 \
        MI_SYS_ASSERT(line, p);                                                       \
        (p)->magic = (m);                                                             \
    } while (0)
#define MI_SYS_CHECK_MAGIC(line, p, type, m)                                          \
    do                                                                                \
    {                                                                                 \
        MI_SYS_ASSERT(line, p);                                                       \
        if ((p)->magic != (m))                                                        \
        {                                                                             \
            CamOsPrintf("Magic '%s' = '0x%08x'\n", #type, m);                         \
            CamOsPrintf("     current magic is '0x%08x\n", (p)->magic);               \
            MI_SYS_BUG_ON(line, 1);                                                   \
        }                                                                             \
    } while (0)
#define MI_SYS_CLEAR_MAGIC(line, p)                                                   \
    do                                                                                \
    {                                                                                 \
        MI_SYS_ASSERT(line, p);                                                       \
        MI_SYS_ASSERT(line, (p)->magic);                                              \
        (p)->magic = 0;                                                               \
    } while (0)

#define __MI_SYS_CHUNK_MAGIC_NUM__ 0x48454150
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e
#define MI_SYS_BUFINFO_MAGIC(x) ((MI_U16)(x))
#define MI_SYS_BUFINFO_MODDEV(x) ((MI_SYS_ModDev_t *)(MI_U32)((x) >> 32))

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);

extern CamOsTsem_t g_mmaListSemlock;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsAtomic_t g_atomMmuPrintLog;
extern MI_U64 g_u64ModulePrintLog;

void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, void *pPrivate);
void MI_SYS_Chunk_DumpMgrPrintk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr);
MI_S32 MI_SYS_Chunk_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_SYS_Chunk_StatMemoryUsagePrintk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr);
void MI_SYS_Chunk_StatMemoryUsage(CamProcSeqFile_t *m, void *pData);
int MI_SYS_Chunk_Init(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size);
void MI_SYS_Chunk_DeInit(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr);
static inline MI_SYS_Chunk_Info_t *_MI_SYS_Chunk_SplitChunk(MI_SYS_Chunk_Mgr_t *manager, MI_SYS_Chunk_Info_t *chunk, int length, MI_SYS_AllocInfo_t *pstAllocInfo);
static inline void _MI_SYS_Chunk_ShrinkUsedChunk(MI_SYS_Chunk_Info_t *chunk, int target_length);
static inline MI_SYS_Chunk_Info_t *_MI_SYS_Chunk_OccupyChunk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_Chunk_Info_t *chunk, int length, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo);
int MI_SYS_Chunk_Alloc(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo);
void MI_SYS_Chunk_Shrink(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length);
void MI_SYS_Chunk_Free(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);
void MI_SYS_Chunk_ExchangeBufinfo(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData);

void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, void *pPrivate)
{
    MI_SYS_Chunk_Info_t *chunk;
    char fatherName[42] = "";
    char addr[12] = "";
    MI_BOOL bMmuEnable;

    if (pPrivate)
    {
        MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pst_chunk_mgr, MI_SYS_DevChnPrivateMMAHeap_t, privheap_chunk_mgr);

        bMmuEnable = ((MI_SYS_Mma_Allocator_t *)pPrivate)->bEnableMmu;
        sprintf(fatherName, "(%s)sub_", pstDevChnPriMMAHeap->au8MmaName);
    }
    else
    {
        bMmuEnable = CAM_OS_CONTAINER_OF(pst_chunk_mgr, MI_SYS_Mma_Allocator_t, chunk_mgr)->bEnableMmu;
    }
    sprintf(addr, "%s_start", bMmuEnable ? "vpa" : "pa");

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    handle.OnPrintOut(handle, "\n%schunk_mgr:\n", pPrivate ? fatherName : "main_");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", addr, "length", "avail", "used", "HighPeak", "LowPeak");
    handle.OnPrintOut(handle, "%20llx%20lx%20lx%20lx%20lx%20lx\n", pst_chunk_mgr->phyBaseAddress, pst_chunk_mgr->length,
                      pst_chunk_mgr->avail, pst_chunk_mgr->length - pst_chunk_mgr->avail,
                      CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize), CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize));

    chunk = pst_chunk_mgr->chunks;
    handle.OnPrintOut(handle, "\n%20s\n", "          ------------------------------------------------------------------------------------------------------------------");
    handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");

    while (chunk)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        char prefixName[16] = "mi_sys";
        MI_S32 pid = -1;

        if (chunk->used == 1 && chunk->v2Private)
        {
            MI_VIRTx2 v2BufInfo = chunk->v2Private;
            MI_ModuleId_e eModuleId = E_MI_MODULE_ID_SYS;

            MI_SYS_BUG_ON(0x5b, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(0x5f, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                pid = pstDevChn->s32Pid;
                eModuleId = pstDevChn->pstModDev->eModuleId;
            }
            else
            {
                MI_SYS_ModDev_t *pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);

                if (pstModDev)
                    eModuleId = pstModDev->eModuleId;
            }
            MI_COMMON_ModuleIdToPrefixName(eModuleId, prefixName);
        }

        if (!strlen(chunk->buf_name))
            handle.OnPrintOut(handle, "%20lx%20lx%20x%20s%20d%20s\n", chunk->offset, chunk->length, chunk->used,
                              chunk->used == 1 ? chunk->task_comm : "NA", pid, prefixName);
        else
            handle.OnPrintOut(handle, "%20lx%20lx%20x%20s%20d%20s\n", chunk->offset, chunk->length, chunk->used,
                              chunk->used == 1 ? chunk->buf_name : "NA", pid, prefixName);

        chunk = chunk->next;
    }
    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void MI_SYS_Chunk_DumpMgrPrintk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr)
{
    MI_SYS_Chunk_Info_t *chunk;
    MI_BOOL bEnableLog = CamOsAtomicRead(&g_atomMmuPrintLog);
    struct CamOsListHead_t *pos;
    int count = 0;

    MI_SYS_BUG_ON(0x88, !pst_chunk_mgr);

    CAM_OS_LIST_FOR_EACH(pos, &pst_chunk_mgr->children_list)
    {
        count++;
    }

    if (!count)
    {
        MI_SYS_Mma_Allocator_t *pstMmaAllocator = CAM_OS_CONTAINER_OF(pst_chunk_mgr, MI_SYS_Mma_Allocator_t, chunk_mgr);

        MI_SYS_BUG_ON(0x92, !pstMmaAllocator);
        if (bEnableLog)
        {
            CamOsPrintf(KERN_WARNING "%15s%15s%15s%15s\n", "mma heap name", "heap_base_cpu_bus_addr", "length", "chunk_mgr_avail");
            CamOsPrintf(KERN_WARNING "%20s%20llx%20lx%20lx\n", pstMmaAllocator->heap_name, pstMmaAllocator->heap_base_cpu_bus_addr,
                        pstMmaAllocator->length, pstMmaAllocator->length - pst_chunk_mgr->length + pst_chunk_mgr->avail);
        }
    }
    else if (bEnableLog)
    {
        CamOsPrintf(KERN_WARNING "PrivateHeap\n");
    }

    if (bEnableLog)
    {
        CamOsPrintf(KERN_WARNING "chunk_mgr info:\n");
        CamOsPrintf(KERN_WARNING "%20s%20s%20s\n", "offset", "length", "avail");
        CamOsPrintf(KERN_WARNING "%20lx%20lx%20lx\n", pst_chunk_mgr->offset, pst_chunk_mgr->length, pst_chunk_mgr->avail);
    }

    chunk = pst_chunk_mgr->chunks;
    if (bEnableLog)
    {
        CamOsPrintf(KERN_WARNING "\neach chunk info:\n");
        CamOsPrintf(KERN_WARNING "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name", "pid", "Module");
    }

    while (chunk)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        char prefixName[16] = "mi_sys";
        MI_S32 pid = -1;

        if (chunk->used == 1 && chunk->v2Private)
        {
            MI_VIRTx2 v2BufInfo = chunk->v2Private;
            MI_ModuleId_e eModuleId = E_MI_MODULE_ID_SYS;

            MI_SYS_BUG_ON(0xb4, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(0xb8, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                pid = pstDevChn->s32Pid;
                eModuleId = pstDevChn->pstModDev->eModuleId;
            }
            else
            {
                MI_SYS_ModDev_t *pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);

                if (pstModDev)
                    eModuleId = pstModDev->eModuleId;
            }
            MI_COMMON_ModuleIdToPrefixName(eModuleId, prefixName);
        }

        if (!strlen(chunk->buf_name))
        {
            if (bEnableLog)
                CamOsPrintf(KERN_WARNING "%20lx%20lx%20x%20s%20x%20s\n", chunk->offset, chunk->length, chunk->used,
                            chunk->used == 1 ? chunk->task_comm : "NA", pid, prefixName);
        }
        else
        {
            if (bEnableLog)
                CamOsPrintf(KERN_WARNING "%20lx%20lx%20x%20s%20x%20s\n", chunk->offset, chunk->length, chunk->used,
                            chunk->used == 1 ? chunk->buf_name : "NA", pid, prefixName);
        }

        chunk = chunk->next;
    }
}

MI_S32 MI_SYS_Chunk_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator;
    struct CamOsListHead_t *pos, *q;
    MI_U32 u32LowPeakSize, u32HighPeakSize;

    u32LowPeakSize = CamOsStrtoul((char *)argv[2], NULL, 0);
    u32HighPeakSize = CamOsStrtoul((char *)argv[3], NULL, 0);

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        if (strcmp(pstMmaAllocator->heap_name, (char *)argv[1]))
        {
            CamOsTsemDown(&pstMmaAllocator->chunk_mgr.semlock);
            CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomHighPeakSize, 0);
            CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomLowPeakSize, 0);
            if (u32LowPeakSize)
            {
                CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomUserPrintLowPeakSize, u32LowPeakSize);
                pstMmaAllocator->chunk_mgr.bPrintLowPeakInfo = TRUE;
            }
            if (u32HighPeakSize)
            {
                CamOsAtomicSet(&pstMmaAllocator->chunk_mgr.atomUserPrintHighPeakSize, u32HighPeakSize);
                pstMmaAllocator->chunk_mgr.bPrintHighPeakInfo = TRUE;
            }
            CamOsTsemUp(&pstMmaAllocator->chunk_mgr.semlock);
            break;
        }
    }

    CamOsTsemUp(&g_mmaListSemlock);

    return MI_SUCCESS;
}

void MI_SYS_Chunk_StatMemoryUsagePrintk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32Index;
    char prefix_name[16] = "mi_sys";
    MI_BOOL bExist;
    MI_U64 u64ModuleUsdTotalSize, u64TotalSize = 0;
    MI_SYS_Chunk_Info_t *chunk;

    for (u32Index = 0; u32Index < E_MI_MODULE_ID_MAX; u32Index++)
    {
        struct CamOsListHead_t mem_sort_list;
        MI_SYS_Chunk_Info_t *pChunkTmp, *pChunkTmp1;

        bExist = FALSE;
        u64ModuleUsdTotalSize = 0;
        MI_COMMON_ModuleIdToPrefixName(u32Index, prefix_name);
        CAM_OS_INIT_LIST_HEAD(&mem_sort_list);

        chunk = pst_chunk_mgr->chunks;
        while (chunk)
        {
            if (chunk->used == 1)
            {
                MI_SYS_DevChn_t *pstDevChn = NULL;
                MI_SYS_ModDev_t *pstModDev = NULL;
                MI_VIRTx2 v2BufInfo = chunk->v2Private;

                if (v2BufInfo)
                {
                    MI_SYS_BUG_ON(287, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
                    if (pstDevChn)
                    {
                        MI_SYS_BUG_ON(291, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                        pstModDev = pstDevChn->pstModDev;
                        eModuleId = pstModDev->eModuleId;
                    }
                    else
                    {
                        pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                        if (pstModDev)
                            eModuleId = pstModDev->eModuleId;
                    }
                }
                else
                {
                    if (!strncmp("mma_heap_codec", chunk->buf_name, strlen("mma_heap_codec")))
                        eModuleId = E_MI_MODULE_ID_VENC;
                    else if (!strncmp("mma_heap_ipu", chunk->buf_name, strlen("mma_heap_ipu")))
                        eModuleId = E_MI_MODULE_ID_IPU;
                    else if (!strncmp("mma_heap_dsp", chunk->buf_name, strlen("mma_heap_dsp")))
                        eModuleId = E_MI_MODULE_ID_DSP;
                    else
                        eModuleId = E_MI_MODULE_ID_SYS;
                }

                if (eModuleId == u32Index)
                {
                    if (!bExist)
                    {
                        CamOsPrintf(KERN_WARNING "%20s\n", prefix_name);
                    }

                    if (CAM_OS_LIST_EMPTY(&mem_sort_list))
                    {
                        _CAM_OS_LIST_ADD(&chunk->sort_list, &mem_sort_list, mem_sort_list.pNext);
                    }
                    else
                    {
                        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
                        {
                            if ((strlen(pChunkTmp->buf_name) > strlen(chunk->buf_name))
                                || ((strlen(pChunkTmp->buf_name) == strlen(chunk->buf_name))
                                    && (strcmp(pChunkTmp->buf_name, chunk->buf_name) >= 0)))
                            {
                                _CAM_OS_LIST_ADD(&chunk->sort_list, pChunkTmp->sort_list.pPrev, &pChunkTmp->sort_list);
                                break;
                            }
                            if (pChunkTmp->sort_list.pNext == &mem_sort_list)
                            {
                                _CAM_OS_LIST_ADD(&chunk->sort_list, &pChunkTmp->sort_list, &mem_sort_list);
                                break;
                            }
                        }
                    }

                    u64ModuleUsdTotalSize += chunk->length;
                    bExist = TRUE;
                }
            }
            chunk = chunk->next;
        }

        if (bExist)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
            {
                CamOsPrintf(KERN_WARNING "%40s%20lx\n", pChunkTmp->buf_name, pChunkTmp->length);
                CAM_OS_LIST_DEL(&pChunkTmp->sort_list);
            }
            CamOsPrintf(KERN_WARNING "%40s%20llx\n", "TotalSize", u64ModuleUsdTotalSize);
        }
        u64TotalSize += u64ModuleUsdTotalSize;
    }
    CamOsPrintf(KERN_WARNING "%40s%20llx\n", "AllTotalSize", u64TotalSize);
}

void MI_SYS_Chunk_StatMemoryUsage(CamProcSeqFile_t *m, void *pData)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32Index;
    char prefix_name[16] = "mi_sys";
    MI_BOOL bExist;
    MI_U64 u64ModuleUsdTotalSize, u64TotalSize = 0;
    MI_SYS_DEBUG_HANDLE_t handle = {.OnPrintOut = MI_SYS_Proc_DevOnPrintOutSeqWrite, .file = m};
    MI_SYS_Chunk_Info_t *chunk;

    for (u32Index = 0; u32Index < E_MI_MODULE_ID_MAX; u32Index++)
    {
        MI_SYS_Mma_Allocator_t *pst_mma_allocator;
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t mem_sort_list;
        MI_SYS_Chunk_Info_t *pChunkTmp, *pChunkTmp1;

        CamOsTsemDown(&g_mmaListSemlock);
        bExist = FALSE;
        u64ModuleUsdTotalSize = 0;
        MI_COMMON_ModuleIdToPrefixName(u32Index, prefix_name);
        CAM_OS_INIT_LIST_HEAD(&mem_sort_list);
        CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
        {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
            MI_SYS_BUG_ON(385, !pst_mma_allocator);

            if (!strncmp("imi_mma_heap", pst_mma_allocator->heap_name, strlen("imi_mma_heap")))
                continue;

            chunk = pst_mma_allocator->chunk_mgr.chunks;
            while (chunk)
            {
                if (chunk->used == 1)
                {
                    MI_SYS_DevChn_t *pstDevChn = NULL;
                    MI_SYS_ModDev_t *pstModDev = NULL;
                    MI_VIRTx2 v2BufInfo = chunk->v2Private;

                    if (v2BufInfo)
                    {
                        MI_SYS_BUG_ON(400, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
                        if (pstDevChn)
                        {
                            MI_SYS_BUG_ON(404, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                            pstModDev = pstDevChn->pstModDev;
                            eModuleId = pstModDev->eModuleId;
                        }
                        else
                        {
                            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                            if (pstModDev)
                                eModuleId = pstModDev->eModuleId;
                        }
                    }
                    else
                    {
                        if (!strncmp("mma_heap_codec", chunk->buf_name, strlen("mma_heap_codec")))
                            eModuleId = E_MI_MODULE_ID_VENC;
                        else if (!strncmp("mma_heap_ipu", chunk->buf_name, strlen("mma_heap_ipu")))
                            eModuleId = E_MI_MODULE_ID_IPU;
                        else if (!strncmp("mma_heap_dsp", chunk->buf_name, strlen("mma_heap_dsp")))
                            eModuleId = E_MI_MODULE_ID_DSP;
                        else
                            eModuleId = E_MI_MODULE_ID_SYS;
                    }

                    if (eModuleId == u32Index)
                    {
                        if (!bExist)
                        {
                            handle.OnPrintOut(handle, "%20s\n", prefix_name);
                        }

                        if (CAM_OS_LIST_EMPTY(&mem_sort_list))
                        {
                            _CAM_OS_LIST_ADD(&chunk->sort_list, &mem_sort_list, mem_sort_list.pNext);
                        }
                        else
                        {
                            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
                            {
                                if ((strlen(pChunkTmp->buf_name) > strlen(chunk->buf_name))
                                    || ((strlen(pChunkTmp->buf_name) == strlen(chunk->buf_name))
                                        && (strcmp(pChunkTmp->buf_name, chunk->buf_name) >= 0)))
                                {
                                    _CAM_OS_LIST_ADD(&chunk->sort_list, pChunkTmp->sort_list.pPrev,
                                                     &pChunkTmp->sort_list);
                                    break;
                                }
                                if (pChunkTmp->sort_list.pNext == &mem_sort_list)
                                {
                                    _CAM_OS_LIST_ADD(&chunk->sort_list, &pChunkTmp->sort_list, &mem_sort_list);
                                    break;
                                }
                            }
                        }

                        u64ModuleUsdTotalSize += chunk->length;
                        bExist = TRUE;
                    }
                }
                chunk = chunk->next;
            }
        }

        if (bExist)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pChunkTmp, pChunkTmp1, &mem_sort_list, sort_list)
            {
                handle.OnPrintOut(handle, "%40s%20lx\n", pChunkTmp->buf_name, pChunkTmp->length);
                CAM_OS_LIST_DEL(&pChunkTmp->sort_list);
            }
            handle.OnPrintOut(handle, "%40s%20llx\n", "TotalSize", u64ModuleUsdTotalSize);
        }
        u64TotalSize += u64ModuleUsdTotalSize;
        CamOsTsemUp(&g_mmaListSemlock);
    }
    handle.OnPrintOut(handle, "%40s%20llx\n", "AllTotalSize", u64TotalSize);
}

CamOsMemCache_t g_miSysChunkCachep;

int MI_SYS_Chunk_Init(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size)
{
    MI_SYS_Chunk_Info_t *chunk;

    CamOsTsemInit(&pst_chunk_mgr->semlock, 1);
    CamOsTsemDown(&pst_chunk_mgr->semlock);

    chunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!chunk)
    {
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        DBG_ERR(488, " fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    CAM_OS_INIT_LIST_HEAD(&pst_chunk_mgr->children_list);
    pst_chunk_mgr->chunks = chunk;
    pst_chunk_mgr->offset = 0;
    pst_chunk_mgr->length = size;
    pst_chunk_mgr->avail = size;
    pst_chunk_mgr->v2Private = 0;
    pst_chunk_mgr->phyBaseAddress = 0;
    pst_chunk_mgr->u32BaseAlign = gstMiSysModParam.g_memAllocAlignSize;
    CamOsAtomicSet(&pst_chunk_mgr->atomHighPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomUserPrintLowPeakSize, 0);
    CamOsAtomicSet(&pst_chunk_mgr->atomUserPrintHighPeakSize, 0);

    MI_SYS_SET_MAGIC(504, pst_chunk_mgr, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk->offset = pst_chunk_mgr->offset;
    chunk->length = pst_chunk_mgr->avail;
    chunk->v2Private = 0;
    chunk->used = 0;

    MI_SYS_SET_MAGIC(511, chunk, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk->prev = NULL;
    chunk->next = NULL;

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void MI_SYS_Chunk_DeInit(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr)
{
    MI_SYS_Chunk_Info_t *chunk;
    void *next;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_BUG_ON(528, pst_chunk_mgr->avail != pst_chunk_mgr->length - pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(529, !pst_chunk_mgr->chunks);
    MI_SYS_BUG_ON(530, pst_chunk_mgr->chunks->used);
    MI_SYS_BUG_ON(531, pst_chunk_mgr->chunks->next);
    MI_SYS_BUG_ON(532, pst_chunk_mgr->chunks->offset != pst_chunk_mgr->offset);
    MI_SYS_BUG_ON(533, pst_chunk_mgr->chunks->length != pst_chunk_mgr->avail);

    MI_SYS_CHECK_MAGIC(535, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;
    while (chunk)
    {
        next = chunk->next;
        MI_SYS_CLEAR_MAGIC(540, chunk);
        CamOsMemCacheFree(&g_miSysChunkCachep, chunk);
        chunk = next;
    }

    MI_SYS_CLEAR_MAGIC(545, pst_chunk_mgr);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    CamOsTsemDeinit(&pst_chunk_mgr->semlock);
}

static inline MI_SYS_Chunk_Info_t *_MI_SYS_Chunk_SplitChunk(MI_SYS_Chunk_Mgr_t *manager, MI_SYS_Chunk_Info_t *chunk, int length, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Chunk_Info_t *newchunk, *newchunk_tmp = NULL;
    MI_U64 u64Mod = 0;

    MI_SYS_CHECK_MAGIC(0x230, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (chunk->length == length)
        return chunk;

    CamOsMathDivU64(manager->phyBaseAddress + chunk->offset, pstAllocInfo->u32Align, &u64Mod);
    if (u64Mod)
    {
        newchunk_tmp = CamOsMemCacheAlloc(&g_miSysChunkCachep);
        if (!newchunk_tmp)
        {
            DBG_ERR(0x23e, " fail\n");
            return NULL;
        }
        memset(newchunk_tmp, 0, sizeof(MI_SYS_Chunk_Info_t));
        newchunk_tmp->length = pstAllocInfo->u32Align - u64Mod;
        newchunk_tmp->magic = __MI_SYS_CHUNK_MAGIC_NUM__;
        newchunk_tmp->next = chunk;
        newchunk_tmp->prev = chunk->prev;
        if (chunk->prev)
            chunk->prev->next = newchunk_tmp;
        else
            manager->chunks = newchunk_tmp;
        chunk->prev = newchunk_tmp;
        newchunk_tmp->offset = chunk->offset;
        chunk->offset += newchunk_tmp->length;
        chunk->length -= newchunk_tmp->length;
    }

    if (chunk->length == length)
        return chunk;

    MI_SYS_ASSERT(599, chunk->length > length);
    newchunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!newchunk)
    {
        if (newchunk_tmp)
        {
            chunk->prev = newchunk_tmp->prev;
            if (newchunk_tmp->prev)
                newchunk_tmp->prev->next = chunk;
            else
                manager->chunks = chunk;
            chunk->offset -= newchunk_tmp->length;
            chunk->length += newchunk_tmp->length;
            MI_SYS_CLEAR_MAGIC(0x269, newchunk_tmp);
            CamOsMemCacheFree(&g_miSysChunkCachep, newchunk_tmp);
        }
        DBG_ERR(0x26c, " fail\n");
        return NULL;
    }

    memset(newchunk, 0, sizeof(MI_SYS_Chunk_Info_t));

    if (pstAllocInfo->bTail)
    {
        newchunk->offset = chunk->offset + chunk->length - length;
        newchunk->length = length;

        chunk->length -= length;
    }
    else
    {
        newchunk->offset = chunk->offset + length;
        newchunk->length = chunk->length - length;

        chunk->length = length;
    }

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    MI_SYS_SET_MAGIC(0x28f, newchunk, __MI_SYS_CHUNK_MAGIC_NUM__);
    if (pstAllocInfo->bTail)
        return newchunk;

    return chunk;
}

static inline void _MI_SYS_Chunk_ShrinkUsedChunk(MI_SYS_Chunk_Info_t *chunk, int target_length)
{
    MI_SYS_Chunk_Info_t *newchunk;

    MI_SYS_CHECK_MAGIC(671, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(672, chunk->used == 1);

    if (chunk->length == target_length)
        return;

    MI_SYS_ASSERT(679, chunk->length > target_length);
    newchunk = CamOsMemCacheAlloc(&g_miSysChunkCachep);
    if (!newchunk)
    {
        DBG_ERR(683, " fail\n");
        return;
    }

    newchunk->offset = chunk->offset + target_length;
    newchunk->length = chunk->length - target_length;

    newchunk->used = 0;

    chunk->length = target_length;

    newchunk->prev = chunk;
    newchunk->next = chunk->next;
    if (chunk->next)
    {
        chunk->next->prev = newchunk;
    }
    chunk->next = newchunk;

    MI_SYS_SET_MAGIC(703, newchunk, __MI_SYS_CHUNK_MAGIC_NUM__);
}

static inline MI_SYS_Chunk_Info_t *_MI_SYS_Chunk_OccupyChunk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_Chunk_Info_t *chunk, int length, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_CHECK_MAGIC(711, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_CHECK_MAGIC(712, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);
    MI_SYS_ASSERT(713, chunk->used == 0);

    chunk = _MI_SYS_Chunk_SplitChunk(pst_chunk_mgr, chunk, length, pstAllocInfo);
    if (!chunk)
        return NULL;

    MI_SYS_BUG_ON(721, chunk->used);
    chunk->used = 1;

    CamOsThreadGetName(0, chunk->task_comm, sizeof(chunk->task_comm));
    if (name)
    {
        memset(chunk->buf_name, 0, sizeof(chunk->buf_name));
        CamOsSnprintf(chunk->buf_name, sizeof(chunk->buf_name), "%s", name);
    }

    pst_chunk_mgr->avail -= length;

    return chunk;
}

int MI_SYS_Chunk_Alloc(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_Chunk_Info_t *chunk;
    MI_SYS_Chunk_Info_t *retChunk = NULL;
    MI_SYS_Chunk_Info_t *bestFree = NULL;
    MI_BOOL bprint = TRUE;

    MI_SYS_BUG_ON(0x2f3, !pstAllocInfo);
    MI_SYS_BUG_ON(0x2f4, !pstAllocInfo->u32Align);
    MI_SYS_BUG_ON(0x2f5, pstAllocInfo->u32Align & (pstAllocInfo->u32Align - 1));

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_ASSERT(762, offset_in_heap);

    MI_SYS_CHECK_MAGIC(764, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pst_chunk_mgr->avail < size_to_alloc)
    {
        MI_SYS_Chunk_DumpMgrPrintk(pst_chunk_mgr);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    if (size_to_alloc == 0)
    {
        DBG_WRN(800, "%s %d  fail,error avail=0x%lx  size_to_alloc=0x%lx\n", __FUNCTION__, 800, pst_chunk_mgr->avail,
                size_to_alloc);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    chunk = pst_chunk_mgr->chunks;
    MI_SYS_CHECK_MAGIC(808, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (pstAllocInfo->bTail)
    {
        while (chunk->next)
        {
            MI_SYS_ASSERT(815, chunk->offset + chunk->length == chunk->next->offset);
            chunk = chunk->next;
            MI_SYS_CHECK_MAGIC(817, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);
        }
    }

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(823, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (!chunk->used)
        {
            MI_U64 u64Mod = 0;
            int real_size = 0;

            CamOsMathDivU64(pst_chunk_mgr->phyBaseAddress + chunk->offset, pstAllocInfo->u32Align, &u64Mod);
            if (u64Mod)
                real_size = pstAllocInfo->u32Align - u64Mod;
            real_size += size_to_alloc;

            if (chunk->length >= real_size)
            {
                if (!bestFree || chunk->length < bestFree->length)
                {
                    bestFree = chunk;
                    if (pstAllocInfo->bTail)
                        break;
                }

                if (chunk->length == real_size)
                    break;
            }
        }

        chunk = pstAllocInfo->bTail ? chunk->prev : chunk->next;
    }

    if (bestFree)
    {
        retChunk = _MI_SYS_Chunk_OccupyChunk(pst_chunk_mgr, bestFree, size_to_alloc, name, pstAllocInfo);
    }

    if (!retChunk)
    {
        MI_SYS_Chunk_DumpMgrPrintk(pst_chunk_mgr);
        CamOsTsemUp(&pst_chunk_mgr->semlock);
        *offset_in_heap = -1;
        return MI_ERR_SYS_NOMEM;
    }

    *offset_in_heap = retChunk->offset;

    retChunk->v2Private = pst_chunk_mgr->v2Private;
    if (retChunk->v2Private)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_VIRTx2 v2BufInfo = pst_chunk_mgr->v2Private;

        MI_SYS_BUG_ON(890, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(894, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, size_to_alloc))
            {
                CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
            }
            bprint = !!(g_u64ModulePrintLog & (1 << pstDevChn->pstModDev->eModuleId));
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(912, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, size_to_alloc))
                {
                    CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                }
                bprint = !!(g_u64ModulePrintLog & (1 << pstModDev->eModuleId));
            }
        }
    }

    if (pst_chunk_mgr->length - pst_chunk_mgr->avail > CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->atomHighPeakSize, pst_chunk_mgr->length - pst_chunk_mgr->avail);
        if (pst_chunk_mgr->bPrintHighPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->atomHighPeakSize) > CamOsAtomicRead(&pst_chunk_mgr->atomUserPrintHighPeakSize))
        {
            MI_SYS_Chunk_StatMemoryUsagePrintk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintHighPeakInfo = FALSE;
        }
    }

    if ((CamOsAtomicRead(&g_atomMmuPrintLog) & 2) && bprint)
        CamOsPrintf(KERN_WARNING "al:%lx sz:%lx ed:%lx na:%s\n", *offset_in_heap, size_to_alloc, *offset_in_heap + size_to_alloc, name);

    CamOsTsemUp(&pst_chunk_mgr->semlock);
    return MI_SUCCESS;
}

void MI_SYS_Chunk_Shrink(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap, long unsigned int target_length)
{
    MI_SYS_Chunk_Info_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(949, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(955, " fail\n");
        MI_SYS_BUG_ON(956, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(963, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(973, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG_ON(975, 1);
        }

        if (chunk->used)
            break;

        DBG_ERR(981, "can't find chunk at offset_in_heap=0x%lx , MI_SYS_Chunk_Shrink(0x%lx, 0x%lx)\n", offset_in_heap,
                chunk->offset, chunk->length);
        MI_SYS_BUG_ON(983, 1);
    }

    if (chunk->length > target_length)
    {
        pst_chunk_mgr->avail += chunk->length - target_length;
        _MI_SYS_Chunk_ShrinkUsedChunk(chunk, target_length);
        MI_SYS_ASSERT(1001, chunk->length == target_length);
    }
    else if (chunk->length < target_length)
    {
        DBG_ERR(994, "Invalid parameter, chunk length%u less than target length%u\n", chunk->length, target_length);
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void MI_SYS_Chunk_Free(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap)
{
    MI_SYS_Chunk_Info_t *chunk;
    MI_BOOL bprint = TRUE;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(1020, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    if (offset_in_heap < pst_chunk_mgr->offset
        || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
    {
        DBG_ERR(1026, " fail\n");
        MI_SYS_BUG_ON(1027, 1);
    }

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        MI_SYS_CHECK_MAGIC(1034, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);

        if (chunk->offset + chunk->length <= offset_in_heap)
        {
            chunk = chunk->next;
            continue;
        }
        if (chunk->offset != offset_in_heap)
        {
            DBG_ERR(1044, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                    chunk->offset, chunk->length, chunk->used);
            MI_SYS_BUG_ON(1046, 1);
        }

        if (chunk->used)
            break;

        DBG_ERR(1052, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap, chunk->offset,
                chunk->length);
        MI_SYS_BUG_ON(1054, 1);
    }

    if (chunk->v2Private)
    {
        MI_SYS_DevChn_t *pstDevChn = NULL;
        MI_VIRTx2 v2BufInfo = chunk->v2Private;

        MI_SYS_BUG_ON(1067, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
        pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
        if (pstDevChn)
        {
            MI_SYS_BUG_ON(1071, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
            CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
            bprint = !!(g_u64ModulePrintLog & (1 << pstDevChn->pstModDev->eModuleId));
        }
        else
        {
            MI_SYS_ModDev_t *pstModDev = NULL;

            pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
            if (pstModDev)
            {
                MI_SYS_BUG_ON(1084, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
                bprint = !!(g_u64ModulePrintLog & (1 << pstModDev->eModuleId));
            }
        }
    }

    if ((CamOsAtomicRead(&g_atomMmuPrintLog) & 4) && bprint)
        CamOsPrintf(KERN_WARNING "fr:%lx sz:%lx ed:%lx  na:%s\n", offset_in_heap, chunk->length, offset_in_heap + chunk->length, chunk->buf_name);

    pst_chunk_mgr->avail += chunk->length;
    chunk->used = 0;

    if (chunk->prev && !chunk->prev->used)
    {
        MI_SYS_Chunk_Info_t *prev = chunk->prev;

        MI_SYS_BUG_ON(1104, prev->offset + prev->length != chunk->offset);

        prev->length += chunk->length;

        prev->next = chunk->next;
        if (chunk->next)
        {
            chunk->next->prev = prev;
        }

        MI_SYS_CLEAR_MAGIC(1115, chunk);
        CamOsMemCacheFree(&g_miSysChunkCachep, chunk);
        chunk = prev;
    }

    if (chunk->next && !chunk->next->used)
    {
        MI_SYS_Chunk_Info_t *next = chunk->next;

        MI_SYS_BUG_ON(1130, chunk->offset + chunk->length != next->offset);

        chunk->length += next->length;

        chunk->next = next->next;
        if (next->next)
        {
            next->next->prev = chunk;
        }

        MI_SYS_CLEAR_MAGIC(1140, next);

        CamOsMemCacheFree(&g_miSysChunkCachep, next);
    }

    if (pst_chunk_mgr->length - pst_chunk_mgr->avail < CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize)
        || !CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize))
    {
        CamOsAtomicSet(&pst_chunk_mgr->atomLowPeakSize, pst_chunk_mgr->length - pst_chunk_mgr->avail);
        if (pst_chunk_mgr->bPrintLowPeakInfo
            && CamOsAtomicRead(&pst_chunk_mgr->atomLowPeakSize) < CamOsAtomicRead(&pst_chunk_mgr->atomUserPrintLowPeakSize))
        {
            MI_SYS_Chunk_StatMemoryUsagePrintk(pst_chunk_mgr);
            pst_chunk_mgr->bPrintLowPeakInfo = FALSE;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

void MI_SYS_Chunk_ExchangeBufinfo(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData)
{
    MI_SYS_Chunk_Info_t *chunk;
    long unsigned int offset_in_heap;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    MI_SYS_CHECK_MAGIC(1172, pst_chunk_mgr, MI_SYS_Chunk_Mgr_t, __MI_SYS_CHUNK_MAGIC_NUM__);

    chunk = pst_chunk_mgr->chunks;

    if (eExchangeBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY)
    {
        offset_in_heap = (long unsigned int)pUsrData;
        if (offset_in_heap < pst_chunk_mgr->offset
            || offset_in_heap > pst_chunk_mgr->offset + pst_chunk_mgr->length - 1)
        {
            DBG_ERR(1184, " fail\n");
            MI_SYS_BUG_ON(1185, 1);
        }

        while (chunk)
        {
            MI_SYS_CHECK_MAGIC(1189, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);

            if (chunk->offset + chunk->length <= offset_in_heap)
            {
                chunk = chunk->next;
                continue;
            }
            if (chunk->offset != offset_in_heap)
            {
                DBG_ERR(1199, "double free  offset_in_heap=0x%lx , chunk(0x%lx, 0x%lx) used%d\n", offset_in_heap,
                        chunk->offset, chunk->length, chunk->used);
                MI_SYS_BUG_ON(1201, 1);
            }

            if (chunk->used)
            {
                if (chunk->v2Private)
                {
                    MI_SYS_DevChn_t *pstDevChn = NULL;
                    MI_VIRTx2 v2BufInfo = chunk->v2Private;

                    MI_SYS_BUG_ON(1223, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
                    if (pstDevChn)
                    {
                        MI_SYS_BUG_ON(1227, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                        CamOsAtomicSubReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length);
                    }
                    else
                    {
                        MI_SYS_ModDev_t *pstModDev = NULL;

                        pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                        if (pstModDev)
                        {
                            MI_SYS_BUG_ON(1236, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                            CamOsAtomicSubReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length);
                        }
                    }
                }
                break;
            }

            DBG_ERR(1207, "double free  offset_in_heap=0x%lx , free chunk(0x%lx, 0x%lx)\n", offset_in_heap,
                    chunk->offset, chunk->length);
            MI_SYS_BUG_ON(1209, 1);
        }

        if (pst_chunk_mgr->v2Private)
        {
            MI_SYS_DevChn_t *pstDevChn = NULL;
            MI_VIRTx2 v2BufInfo = pst_chunk_mgr->v2Private;

            MI_SYS_BUG_ON(1250, MI_SYS_BUFINFO_MAGIC(v2BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
            if (pstDevChn)
            {
                MI_SYS_BUG_ON(1254, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
                if (CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize)
                    < CamOsAtomicAddReturn(&pstDevChn->s32ChnUsdCurrentBufSize, chunk->length))
                {
                    CamOsAtomicSet(&pstDevChn->s32ChnUsdPeakBufSize, CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
                }
            }
            else
            {
                MI_SYS_ModDev_t *pstModDev = NULL;

                pstModDev = MI_SYS_BUFINFO_MODDEV(v2BufInfo);
                if (pstModDev)
                {
                    MI_SYS_BUG_ON(1268, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
                    if (CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize)
                        < CamOsAtomicAddReturn(&pstModDev->s32DevUsdCurrentBufSize, chunk->length))
                    {
                        CamOsAtomicSet(&pstModDev->s32DevUsdPeakBufSize, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
                    }
                }
            }
            chunk->v2Private = pst_chunk_mgr->v2Private;
        }
    }
    else if (eExchangeBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE)
    {
        while (chunk)
        {
            MI_SYS_CHECK_MAGIC(1285, chunk, MI_SYS_Chunk_Info_t, __MI_SYS_CHUNK_MAGIC_NUM__);
            if (chunk->v2Private)
            {
                MI_SYS_DevChn_t *pstDevChn = NULL;

                pstDevChn = MI_SYS_IMPL_GetDevChnInfo(chunk->v2Private);
                if (pstDevChn)
                {
                    if (pstDevChn->pstModDev == pUsrData)
                        chunk->v2Private = 0;
                }
                else
                {
                    MI_SYS_ModDev_t *pstModDev = NULL;

                    MI_SYS_BUG_ON(1300, MI_SYS_BUFINFO_MAGIC(chunk->v2Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
                    pstModDev = MI_SYS_BUFINFO_MODDEV(chunk->v2Private);
                    if (pstModDev && pstModDev == pUsrData)
                        chunk->v2Private = 0;
                }
            }
            chunk = chunk->next;
        }
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}
