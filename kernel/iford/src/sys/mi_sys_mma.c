#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_ringbuf_cust_heap.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "common_init.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_mma.h"
#include "mi_sys_local.h"

#define MI_SYS_MMA_CALLER_USER 0x4d495f53

extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int                        mstar_driver_boot_mma_buffer_num;

extern struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           g_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
extern struct CamOsListHead_t g_miSysModuleOutputPriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           g_miSysModuleOutputPriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
extern struct CamOsListHead_t g_miSysUserGetbufInfoList;
extern CamOsMutex_t           g_miSysUserGetbufInfoListMute;

MI_S32 MI_SYS_Mma_ConfigModDevRingPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U8 *u8MMAHeapName, MI_BOOL bCreate,
                                              MI_U16 u16MaxWidth, MI_U16 u16MaxHeight, MI_U16 u16RingLine)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFree               = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    char                           modulePrefixName[12];
    MI_U8                          nameBuf[64];
    MI_SYS_ModDev_t *              pstModuleDev = NULL;
    MI_SYS_RingConfig_t            stRingConfig;
    MI_SYS_Ringbuf_Heap_t *        pstRingHeap;

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(65, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u8DevId == u8DevId && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
        {
            bFree = TRUE;
            break;
        }
    }
    if (bFree)
    {
        if (bCreate)
        {
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        MI_SYS_BUG_ON(82, !pstDevChnPriMMAHeap || !pstDevChnPriMMAHeap->pstCustAlloc);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->list_dev_chn_heap);
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        pstModuleDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);
        if (pstModuleDev)
        {
            pstModuleDev->pstHWRingBufCusBufAllocator = NULL;
        }
        pstDevChnPriMMAHeap->pstCustAlloc->ops->OnUnref(pstDevChnPriMMAHeap->pstCustAlloc);
        pstDevChnPriMMAHeap->pstCustAlloc = NULL;
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);

    if (!bCreate)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChnPriMMAHeap = (MI_SYS_DevChnPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(107, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMemset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->s32Pid           = -1;
    pstDevChnPriMMAHeap->ePrivatePoolType = E_MI_SYS_PER_DEV_PRIVATE_RING_POOL;
    pstDevChnPriMMAHeap->u8DevId          = u8DevId;
    if (MI_DEVICE_IsMmExist())
    {
        pstDevChnPriMMAHeap->s32Pid = MI_DEVICE_GetTgid();
    }
    MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
    CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_ring_priMma", modulePrefixName);
    CamOsMemset(&stRingConfig, 0, sizeof(stRingConfig));
    stRingConfig.u16MaxHeight  = u16MaxHeight;
    stRingConfig.u16MaxWidth   = u16MaxWidth;
    stRingConfig.u16RingLineCnt = u16RingLine;
    pstDevChnPriMMAHeap->pstCustAlloc =
        mi_sys_ringheap_allocator_create((char *)u8MMAHeapName, (char *)(nameBuf + 3), &stRingConfig);
    pstModuleDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);
    if (pstModuleDev)
    {
        pstRingHeap                     = MI_SYS_Adaptor_AllocatorGetPrivateData(pstDevChnPriMMAHeap->pstCustAlloc);
        pstRingHeap->bUseRingHeapStride = pstModuleDev->bUseRingHeapStride;
        pstModuleDev->pstHWRingBufCusBufAllocator = pstDevChnPriMMAHeap->pstCustAlloc;
    }
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_heap, &g_miSysModulePriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Mma_ConfigDevChnPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MMAHeapName,
                                          MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *       pos, *q;
    MI_PHY                         phyAddr;
    MI_BOOL                        bFree               = FALSE;
    MI_S32                         ret                 = MI_SUCCESS;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_Mma_Allocator_t *       pstMmaAllocator     = NULL;
    char                           modulePrefixName[12];
    MI_U8                          nameBuf[64];
    char                           szMMAHeapName[32];
    char *                         strtoken  = NULL;
    char *                         szBufName = NULL;

    CamOsMemset(szMMAHeapName, 0, sizeof(szMMAHeapName));
    if (u8MMAHeapName)
    {
        CamOsStrncpy(szMMAHeapName, (char *)u8MMAHeapName,
                     CamOsStrlen((char *)u8MMAHeapName) < (int)sizeof(szMMAHeapName) ? CamOsStrlen((char *)u8MMAHeapName)
                                                                                     : (int)sizeof(szMMAHeapName) - 1);
    }
    strtoken = CamOsStrstr(szMMAHeapName, "#");
    if (strtoken && strtoken != szMMAHeapName + sizeof(szMMAHeapName))
    {
        szBufName = strtoken + 1;
        *strtoken = '\0';
    }
    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(179, "eModule = %d is not belong to [0,E_MI_MODULE_ID_MAX) Faild\n", eModule);
        return MI_ERR_SYS_FAILED;
    }

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(187, !pstDevChnPriMMAHeap);
        if (!szBufName)
        {
            if (pstDevChnPriMMAHeap->u8DevId == u8DevId && pstDevChnPriMMAHeap->s16ChnId == s16ChnId
                     && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
            {
                bFree = TRUE;
                break;
            }
        }
        else
        {
            if (!CamOsStrncmp(szBufName, (char *)pstDevChnPriMMAHeap->au8MmaName, CamOsStrlen(szBufName)))
            {
                bFree = TRUE;
                break;
            }
        }
    }
    if (bFree)
    {
        if (u32PrivateHeapSize)
        {
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        MI_SYS_BUG_ON(220, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->privheap_chunk_mgr.avail < pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
        {
            CamOsTsemDown(&pstDevChnPriMMAHeap->privheap_chunk_mgr.semlock);
            if (g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk)
                g_stMiSysModRefDbgParam.MI_SYS_Dump_ChunkMgrPrintk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
            CamOsTsemUp(&pstDevChnPriMMAHeap->privheap_chunk_mgr.semlock);
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_BUSY;
        }
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->list_dev_chn_heap);
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
        MI_SYS_Chunk_DeInit(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
        ret                                       = MI_SYS_Mma_Free(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
        pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = 0;
        CamOsMemset(&pstDevChnPriMMAHeap->privheap_chunk_mgr, 0, sizeof(pstDevChnPriMMAHeap->privheap_chunk_mgr));
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return ret;
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);

    if (!u32PrivateHeapSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChnPriMMAHeap = (MI_SYS_DevChnPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(256, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMemset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    CAM_OS_INIT_LIST_HEAD(&pstDevChnPriMMAHeap->list_of_alloc_buffinfo);
    pstDevChnPriMMAHeap->s32Pid   = -1;
    pstDevChnPriMMAHeap->u8DevId  = u8DevId;
    pstDevChnPriMMAHeap->s16ChnId = s16ChnId;
    pstDevChnPriMMAHeap->s32Pid   = MI_SYS_GetPid();
    if (szBufName)
    {
        MI_SYS_AllocInfo_t stAllocInfo;

        u32PrivateHeapSize   = CAM_OS_ALIGN_UP(u32PrivateHeapSize, 0x1000);
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = 0x1000;
        ret = MI_SYS_Mma_AllocByChn((MI_U8 *)szMMAHeapName, (MI_U8 *)szBufName, u32PrivateHeapSize, &phyAddr, &stAllocInfo, 1);
        pstDevChnPriMMAHeap->u8DevId = -1;
    }
    else
    {
        MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
        u32PrivateHeapSize = CAM_OS_ALIGN_UP(u32PrivateHeapSize, 0x1000);
        if (s16ChnId >= 0)
        {
            CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_dev%dchn%d_priMma", modulePrefixName, u8DevId, s16ChnId);
        }
        else
        {
            CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_dev%d_priMma", modulePrefixName, u8DevId);
        }
        ret       = MI_SYS_Mma_AllocByChn((MI_U8 *)szMMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr, NULL, 1);
        szBufName = (char *)(nameBuf + 3);
    }
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(298, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }
    ret = MI_SYS_Chunk_Init(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32PrivateHeapSize);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        MI_SYS_Mma_Free(phyAddr);
        DBG_EXIT_ERR(307, "chunk init fail \n");
        return ret;
    }
    pstDevChnPriMMAHeap->privheap_chunk_mgr.phyBaseAddress = phyAddr;
    pstDevChnPriMMAHeap->privheap_chunk_mgr.u32BaseAlign   = gstMiSysModParam.g_memAllocAlignSize;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(316, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (pstMmaAllocator->bEnableMmu)
        {
            if (phyAddr >= MI_SYS_MMU_BASE_ADDR && phyAddr + u32PrivateHeapSize <= MI_SYS_MMU_BASE_ADDR + pstMmaAllocator->chunk_mgr.length)
            {
                CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list, &pstMmaAllocator->chunk_mgr.children_list);
                break;
            }
        }
        else if (CamOsMemMiuToPhys(phyAddr) >= pstMmaAllocator->heap_base_cpu_bus_addr
            && CamOsMemMiuToPhys(phyAddr) + u32PrivateHeapSize <= pstMmaAllocator->heap_base_cpu_bus_addr + pstMmaAllocator->length)
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list, &pstMmaAllocator->chunk_mgr.children_list);
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);

    pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = phyAddr;
    pstDevChnPriMMAHeap->ePrivatePoolType     = E_MI_SYS_PER_DEV_PRIVATE_POOL;
    CamOsMemcpy(pstDevChnPriMMAHeap->au8MmaName, szBufName, CamOsStrlen(szBufName));
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_heap, &g_miSysModulePriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return ret;
}

static MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPort(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port)
{
    MI_SYS_ChnPort_t stChnPort;

    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    stChnPort.eModId    = eModule;
    stChnPort.u32DevId  = u8DevId;
    stChnPort.u32ChnId  = u16ChnId;
    stChnPort.u32PortId = u8Port;
    return MI_SYS_Mma_GetOutputPortInfo(&stChnPort, FALSE);
}

static void MI_SYS_Mma_ConfigOutputPort(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port,
                                        struct mi_sys_Allocator_s *pstOutBufAllocator, MI_BOOL overwrite)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    pstOutputPort = MI_SYS_Mma_GetOutputPort(eModule, u8DevId, u16ChnId, u8Port);
    if (pstOutBufAllocator)
    {
        if (pstOutputPort && (!pstOutputPort->pstOutputBufAllocator || overwrite))
        {
            pstOutputPort->pstOutputBufAllocator = pstOutBufAllocator;
        }
    }
    else if (pstOutputPort)
    {
        pstOutputPort->pstOutputBufAllocator = pstOutBufAllocator;
    }
}

static MI_SYS_ChnPortOutputPrivateMMAHeap_t *MI_SYS_Mma_IsExistChnPortBufPrivateHeap(MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port,
                                                                                     struct CamOsListHead_t *pmma_heap_dev_list_head)
{
    struct CamOsListHead_t *              pos;
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;

    if (CAM_OS_LIST_EMPTY(pmma_heap_dev_list_head))
    {
        return NULL;
    }
    CAM_OS_LIST_FOR_EACH(pos, pmma_heap_dev_list_head)
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(391, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u8DevId == u8DevId && pstDevChnPriMMAHeap->u16ChnId == u16ChnId && pstDevChnPriMMAHeap->u8Port == u8Port)
        {
            return pstDevChnPriMMAHeap;
        }
    }
    return NULL;
}

static MI_S32 MI_SYS_Mma_FreeChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port,
                                                   struct CamOsListHead_t *pmma_heap_dev_list_head)
{
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap;

    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    pstDevChnPriMMAHeap = MI_SYS_Mma_IsExistChnPortBufPrivateHeap(u8DevId, u16ChnId, u8Port, pmma_heap_dev_list_head);
    if (!pstDevChnPriMMAHeap)
    {
        CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        return MI_ERR_SYS_UNEXIST;
    }
    MI_SYS_BUG_ON(415, !pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator);
    CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->list_dev_chn_port_buf_heap);
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    MI_SYS_Mma_ConfigOutputPort(eModule, u8DevId, u16ChnId, u8Port, NULL, TRUE);
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator.ops->OnUnref(
        &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator);
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator = NULL;
    CamOsMemRelease(pstDevChnPriMMAHeap);
    return MI_SUCCESS;
}

static MI_SYS_ChnPortOutputPrivateMMAHeap_t *MI_SYS_Mma_CreateChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port, MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    struct CamOsListHead_t *              pos, *q;
    MI_PHY                                phyAddr;
    MI_S32                                ret;
    MI_U8                                 nameBuf[64];
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    char                                  modulePrefixName[12];
    MI_SYS_Mma_Allocator_t *              pstMmaAllocator = NULL;

    pstDevChnPriMMAHeap = (MI_SYS_ChnPortOutputPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(446, "Kmalloc pstModDev Faild\n");
        return NULL;
    }
    CamOsMemset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->u8DevId  = u8DevId;
    pstDevChnPriMMAHeap->u16ChnId = u16ChnId;
    pstDevChnPriMMAHeap->u8Port   = u8Port;
    pstDevChnPriMMAHeap->s32Pid   = -1;
    if (MI_DEVICE_IsMmExist())
    {
        pstDevChnPriMMAHeap->s32Pid = MI_DEVICE_GetTgid();
    }
    MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
    u32PrivateHeapSize = CAM_OS_ALIGN_UP(u32PrivateHeapSize, 0x1000);
    CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_D%dC%dP%d_priMma", modulePrefixName, u8DevId, u16ChnId, u8Port);
    ret = MI_SYS_Mma_AllocByChn(u8MMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr, pstAllocInfo, 1);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(471, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return NULL;
    }
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator =
        MI_SYS_Mma_AllocatorCreate((char *)nameBuf, CamOsMemMiuToPhys(phyAddr), u32PrivateHeapSize);
    if (!pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator)
    {
        MI_SYS_Mma_Free(phyAddr);
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(482, "create mma fail \n");
        return NULL;
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(495, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (pstMmaAllocator->bEnableMmu)
        {
            if (phyAddr >= MI_SYS_MMU_BASE_ADDR && phyAddr + u32PrivateHeapSize <= MI_SYS_MMU_BASE_ADDR + pstMmaAllocator->chunk_mgr.length)
            {
                CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->list, &pstMmaAllocator->children_list);
                break;
            }
        }
        else if (CamOsMemMiuToPhys(phyAddr) >= pstMmaAllocator->heap_base_cpu_bus_addr
            && CamOsMemMiuToPhys(phyAddr) + u32PrivateHeapSize <= pstMmaAllocator->heap_base_cpu_bus_addr + pstMmaAllocator->length)
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->list, &pstMmaAllocator->children_list);
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.g_mmaListSemlock);
    return pstDevChnPriMMAHeap;
}

MI_S32 MI_SYS_Mma_ConfigChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port, MI_U8 *u8MMAHeapName,
                                              MI_U32 u32PrivateHeapSize)
{
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(521, "eModule:%u\n", eModule);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (u32PrivateHeapSize)
    {
        CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        pstDevChnPriMMAHeap =
            MI_SYS_Mma_IsExistChnPortBufPrivateHeap(u8DevId, u16ChnId, u8Port, &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
        if (pstDevChnPriMMAHeap)
        {
            CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);

        pstDevChnPriMMAHeap =
            MI_SYS_Mma_CreateChnPortBufPrivateHeap(eModule, u8DevId, u16ChnId, u8Port, u8MMAHeapName, u32PrivateHeapSize, NULL);
        if (!pstDevChnPriMMAHeap)
        {
            return MI_ERR_SYS_NOMEM;
        }
        MI_SYS_Mma_ConfigOutputPort(eModule, u8DevId, u16ChnId, u8Port, &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator, FALSE);
        CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_port_buf_heap, &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
        CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        return MI_SUCCESS;
    }
    return MI_SYS_Mma_FreeChnPortBufPrivateHeap(eModule, u8DevId, u16ChnId, u8Port, &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
}

MI_S32 MI_SYS_Mma_ConfigEarlyInitPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port, MI_U8 *u8MMAHeapName,
                                             MI_U32 u32PrivateHeapSize)
{
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Mma_ConfigEarlyInitChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port)
{
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Mma_ConfigPrivatePool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller)
{
    MI_ModuleId_e eModule;
    MI_U8         u8DevId;
    MI_S16        s16ChnId;
    MI_U8         u8Port;
    MI_U32        u32PrivateHeapSize = 0;
    MI_U8 *       pu8MMAHeapName;

    if (g_mmuMmaEnable && u32Caller == MI_SYS_MMA_CALLER_USER && pstGlobalPrivPoolConf->eConfigType != E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
    {
        DBG_KMSG(645, "The current project supports MMU, and the private pool is disabled by default\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_CHN_PRIVATE_POOL)
    {
        eModule        = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
        u8DevId        = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
        s16ChnId       = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
        {
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;
        }
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
    {
        eModule        = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.eModule;
        u8DevId        = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32Devid;
        s16ChnId       = -1;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
        {
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize;
        }
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL)
    {
        eModule        = E_MI_MODULE_ID_SYS;
        u8DevId        = 0;
        s16ChnId       = 0;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
        {
            u32PrivateHeapSize =
                pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize;
        }
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL)
    {
        eModule        = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.eModule;
        u8DevId        = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Devid;
        s16ChnId       = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Channel;
        u8Port         = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate)
        {
            u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize;
        }
        DBG_INFO(709, "eModule = %d u8DevId = %d s16ChnId = %d  u8Port = %d u8MMAHeapName = %s  u32PrivateHeapSize = %d\n",
                 eModule, u8DevId, s16ChnId, u8Port, pu8MMAHeapName, u32PrivateHeapSize);
        if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        return MI_SYS_Mma_ConfigChnPortBufPrivateHeap(eModule, u8DevId, s16ChnId, u8Port, pu8MMAHeapName,
                                                      u32PrivateHeapSize);
    }
    else if (pstGlobalPrivPoolConf->eConfigType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
    {
        MI_U16 u16MaxWidth, u16MaxHeight, u16RingLine;

        eModule        = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.eModule;
        u8DevId        = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u32Devid;
        u16MaxWidth    = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16MaxWidth;
        u16MaxHeight   = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16MaxHeight;
        u16RingLine    = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16RingLine;
        pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u8MMAHeapName;
        if (pstGlobalPrivPoolConf->bCreate && eModule == E_MI_MODULE_ID_SCL && u16RingLine >= u16MaxHeight
            && u16RingLine < u16MaxHeight + 2)
        {
            DBG_WRN(730,
                    "mod%d dev%d ringpool's RingLine = %d, please ensure that MaxHeight - RingLine >= 2 in one ring scene.",
                    eModule, u8DevId, u16RingLine);
        }
        return MI_SYS_Mma_ConfigModDevRingPrivateHeap(eModule, u8DevId, pu8MMAHeapName,
                                                      pstGlobalPrivPoolConf->bCreate, u16MaxWidth, u16MaxHeight,
                                                      u16RingLine);
    }
    else
    {
        DBG_ERR(738, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    DBG_INFO(741, "eModule = %d u8DevId = %d s16ChnId = %d  u8MMAHeapName = %s  u32PrivateHeapSize = %d\n", eModule, u8DevId, s16ChnId,
             pu8MMAHeapName, u32PrivateHeapSize);
    if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SYS_Mma_ConfigDevChnPrivateHeap(eModule, u8DevId, s16ChnId, pu8MMAHeapName, u32PrivateHeapSize);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *u8MmaName,
                                         MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                         MI_SYS_AllocInfo_t *pstAllocInfo)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFind                   = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap     = NULL;
    MI_SYS_DevChnPrivateMMAHeap_t *pstTmpDevChnPrivMMAHeap = NULL;
    MI_ModuleId_e                  eModule;
    MI_U32                         u8DevId;
    MI_VIRTx2                      v2BufInfo;
    MI_S32                         ret = MI_SUCCESS;
    MI_SYS_ModDev_t *              pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    if (!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__)
    {
        MI_SYS_BUG(766);
        return MI_ERR_SYS_FAILED;
    }
    u8DevId  = pstModDev->u8DevId;
    eModule  = u8MmaName ? E_MI_MODULE_ID_SYS : pstModDev->eModuleId;

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstTmpDevChnPrivMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(783, !pstTmpDevChnPrivMMAHeap);
        if (pstTmpDevChnPrivMMAHeap->ePrivatePoolType != E_MI_SYS_PER_CHN_PRIVATE_POOL
            && pstTmpDevChnPrivMMAHeap->ePrivatePoolType != E_MI_SYS_PER_DEV_PRIVATE_POOL)
        {
            continue;
        }
        if (!u8MmaName)
        {
            if (pstTmpDevChnPrivMMAHeap->u8DevId == u8DevId)
            {
                if (pstTmpDevChnPrivMMAHeap->s16ChnId == s16ChnId)
                {
                    bFind               = TRUE;
                    pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                    break;
                }
                if (pstTmpDevChnPrivMMAHeap->s16ChnId == -1)
                {
                    bFind               = TRUE;
                    pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                }
            }
        }
        else
        {
            if (pstTmpDevChnPrivMMAHeap->au8MmaName[0]
                && !CamOsStrncmp((char *)u8MmaName, (char *)pstTmpDevChnPrivMMAHeap->au8MmaName,
                            CamOsStrlen((char *)pstTmpDevChnPrivMMAHeap->au8MmaName)))
            {
                bFind               = TRUE;
                pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                break;
            }
        }
    }

    {
        MI_SYS_BufFieldInfo_t stBufFieldInfo;

        stBufFieldInfo.mMagicNum = __MI_SYS_BUFINFO_MAGIC_NUM__;
        stBufFieldInfo.bChnBuf   = s16ChnId != -1;
        stBufFieldInfo.mModDev   = (MI_VIRT)pstModDev;
        stBufFieldInfo.mChnId    = s16ChnId == -1 ? 0 : s16ChnId;
        v2BufInfo                = *(MI_VIRTx2 *)&stBufFieldInfo;
    }
    u32blkSize = (u32blkSize + gstMiSysModParam.g_memAllocAlignSize - 1) / gstMiSysModParam.g_memAllocAlignSize
                 * gstMiSysModParam.g_memAllocAlignSize;
    if (bFind)
    {
        unsigned long offsetInHeap;

        pstDevChnPriMMAHeap->privheap_chunk_mgr.v2Private = v2BufInfo;
        ret = MI_SYS_Chunk_Alloc(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32blkSize, &offsetInHeap,
                                 (char *)u8BufName, pstAllocInfo);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(833, " moudle %d, dev%d Chn%d, private heap doesn't have enough space!!\n", pstModDev->eModuleId,
                    u8DevId, s16ChnId);
            goto alloc_from_mma;
        }
        *phyAddr = pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + offsetInHeap;
        if (MI_SYS_Mma_IsEnableMMU() && *phyAddr >= MI_SYS_MMU_BASE_ADDR && MI_SYS_Mma_MapVpaToPa(*phyAddr, u32blkSize))
        {
            DBG_ERR(844, " moudle %d, dev%d Chn%d, private heap map fail!!\n", pstModDev->eModuleId, u8DevId, s16ChnId);
            MI_SYS_Chunk_Free(&pstDevChnPriMMAHeap->privheap_chunk_mgr, offsetInHeap);
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_NOMEM;
        }
        if (pstModDev->u16DevChnNum || pstModDev->eModuleId == E_MI_MODULE_ID_SYS)
        {
            MI_SYS_BufHandleIdrData_t *pstHandleData;

            pstHandleData = (MI_SYS_BufHandleIdrData_t *)CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
            if (!pstHandleData)
            {
                CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
                MI_SYS_Mma_PrivateDevChnHeapFree(miSysDrvHandle, *phyAddr);
                return MI_ERR_SYS_NOMEM;
            }
            CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_BufHandleIdrData_t));
            pstHandleData->eBufType  = E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC;
            pstHandleData->v2BufInfo = v2BufInfo;
            pstHandleData->phyAddr   = *phyAddr;
            pstHandleData->u32Size   = u32blkSize;
            pstHandleData->s32Pid    = -1;
            pstHandleData->stChnPort.eModId   = eModule;
            pstHandleData->stChnPort.u32DevId = u8DevId;
            pstHandleData->stChnPort.u32ChnId = s16ChnId;
            if (s16ChnId != -1)
            {
                pstHandleData->s32Pid = MI_SYS_GetPid();
                if (pstHandleData->s32Pid == -1)
                {
                    pstHandleData->s32Pid = pstModDev->astDevChn[s16ChnId].s32Pid;
                }
            }
            CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
            CAM_OS_LIST_ADD(&pstHandleData->list, &pstDevChnPriMMAHeap->list_of_alloc_buffinfo);
            CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        }
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        return ret;
    }

alloc_from_mma:
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SYS_Mma_AllocByChn(u8MmaName, u8BufName, u32blkSize, phyAddr, pstAllocInfo, v2BufInfo);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MmaName,
                                          MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                          MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);

    MI_SYS_BUG_ON(895, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_Mma_PrivateDevChnHeapAlloc(pstModDev, s16ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr,
                                             pstAllocInfo);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFind               = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_BufHandleIdrData_t *    pstHandleData, *pstHandleDataTmp;
    MI_U32                         u32Size = 0;
    MI_ModuleId_e                  eModule;
    MI_SYS_ModDev_t *              pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(909, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    eModule = pstModDev->eModuleId;
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(915, !pstDevChnPriMMAHeap);
        if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
            && phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
        {
            bFind = TRUE;
            break;
        }
    }
    if (!bFind)
    {
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        eModule = E_MI_MODULE_ID_SYS;
        CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
        {
            pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
            MI_SYS_BUG_ON(933, !pstDevChnPriMMAHeap);
            if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
                && phyAddr
                       < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
            {
                bFind = TRUE;
                break;
            }
        }
    }
    if (!bFind || !pstDevChnPriMMAHeap->privheap_chunk_mgr.length
        || phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
        || phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
    {
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        return MI_SYS_Mma_Free(phyAddr);
    }
    else
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &pstDevChnPriMMAHeap->list_of_alloc_buffinfo, list)
        {
            if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC
                && pstHandleData->phyAddr == phyAddr)
            {
                u32Size = pstHandleData->u32Size;
                CAM_OS_LIST_DEL(&pstHandleData->list);
                CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
                break;
            }
        }
        MI_SYS_Chunk_Free(&pstDevChnPriMMAHeap->privheap_chunk_mgr,
                          phyAddr - pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
        if (MI_SYS_Mma_IsEnableMMU() && phyAddr >= MI_SYS_MMU_BASE_ADDR)
        {
            MI_SYS_Mma_UnMapVpaToPa(phyAddr, u32Size);
        }
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        return MI_SUCCESS;
    }
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_PHY phyAddr)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);

    MI_SYS_BUG_ON(981, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_Mma_PrivateDevChnHeapFree(pstModDev, phyAddr);
}

MI_S32 MI_SYS_Mma_AllocByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                             MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private)
{
    MI_SYS_BufferAllocation_t *  tmp;
    MI_SYS_BufConf_t             pstBufConfig;
    char *                       strtoken            = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    if (u32blkSize <= 0)
    {
        DBG_ERR(996, "error:u32blkSize <= 0\n");
    }
    MI_SYS_BUG_ON(999, !phyAddr);
    CamOsMemset(&pstBufConfig, 0, sizeof(pstBufConfig));
    pstBufConfig.eBufType         = E_MI_SYS_BUFDATA_RAW;
    pstBufConfig.stRawCfg.u32Size = u32blkSize;

    if (u8MMAHeapName)
    {
        strtoken = CamOsStrstr((char *)u8MMAHeapName, "#");
        if (strtoken && strtoken != (char *)u8MMAHeapName + 32)
        {
            u8BufName = (MI_U8 *)(strtoken + 1);
            *strtoken = '\0';
        }
    }
    if (u8BufName)
    {
        strtoken = CamOsStrstr((char *)u8BufName, "#");
        if (strtoken && strtoken != (char *)u8BufName + 32)
        {
            u8MMAHeapName = (MI_U8 *)(strtoken + 1);
            *strtoken     = '\0';
            if (!CamOsStrlen((char *)u8BufName))
            {
                u8BufName = (MI_U8 *)"app-privAlloc";
            }
        }
    }

    tmp = MI_SYS_Mma_AllocFromMmaAllocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                            &stFrameBufExtraConf, pstAllocInfo,
                                            (MI_VIRT)v2Private == MI_SYS_MMA_CALLER_USER ? 0 : v2Private);
    DBG_INFO(1048, "\n");
    if (tmp)
    {
        MI_SYS_BUG_ON(1051, tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW);
        MI_SYS_BUG_ON(1052, CamOsAtomicRead(&tmp->ref_cnt) != 0);
        if (v2Private > 1)
        {
            MI_VIRTx2                  v2BufInfo;
            MI_SYS_BufHandleIdrData_t *pstHandleData;

            v2BufInfo     = (MI_VIRT)v2Private == MI_SYS_MMA_CALLER_USER ? 0 : v2Private;
            pstHandleData = (MI_SYS_BufHandleIdrData_t *)CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep);
            if (!pstHandleData)
            {
                tmp->ops.OnRelease(tmp);
                return MI_ERR_SYS_NOMEM;
            }
            CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_BufHandleIdrData_t));
            pstHandleData->eBufType  = E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC;
            pstHandleData->v2BufInfo = v2BufInfo;
            pstHandleData->phyAddr   = tmp->stBufInfo.stRawData.phyAddr;
            pstHandleData->s32Pid    = -1;
            if (v2BufInfo)
            {
                MI_BOOL bChnBuf;

                MI_SYS_BUG_ON(1077, ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
                bChnBuf = ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->bChnBuf;
                if (bChnBuf)
                {
                    if (MI_DEVICE_IsMmExist())
                    {
                        pstHandleData->s32Pid = MI_DEVICE_GetTgid();
                    }
                    else
                    {
                        MI_SYS_DevChn_t *pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);

                        if (pstDevChn)
                        {
                            pstHandleData->s32Pid = pstDevChn->s32Pid;
                        }
                    }
                }
                else
                {
                    pstHandleData->s32Pid = MI_SYS_GetPid();
                }
            }
            else if ((MI_VIRT)v2Private == MI_SYS_MMA_CALLER_USER)
            {
                pstHandleData->s32Pid = MI_SYS_GetPid();
            }
            CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
            CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
            CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        }
        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
        return MI_SUCCESS;
    }
    DBG_ERR(1120, "fail\n");
    return MI_ERR_SYS_NOMEM;
}

MI_S32 MI_SYS_Mma_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    return MI_SYS_Mma_AllocByChn(u8MMAHeapName, u8BufName, u32blkSize, phyAddr, NULL, 0);
}

MI_S32 MI_SYS_Mma_Free(MI_PHY phyAddr)
{
    MI_SYS_BufferAllocation_t *tmp;
    MI_SYS_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;

    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, list)
    {
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC && pstHandleData->phyAddr == phyAddr)
        {
            CAM_OS_LIST_DEL(&pstHandleData->list);
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.g_miSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    tmp = MI_SYS_Mma_FindAllocationByPa(phyAddr);
    if (tmp)
    {
        MI_SYS_BUG_ON(1148, CamOsAtomicRead(&tmp->ref_cnt) != 0);
        MI_SYS_BUG_ON(1149, !tmp->ops.OnRelease);
        tmp->ops.OnRelease(tmp);
        return MI_SUCCESS;
    }
    DBG_ERR(1155, "find_allocation_by_pa fail phyAddr=0x%llx\n", phyAddr);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_Mma_AllocSubHeap(MI_SYS_ModDev_t *pstModDev, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize,
                               MI_U32 u32MmaSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(1164, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(1165, !pu8MmaHeapName);
    if (!u32MmaSize)
    {
        return MI_ERR_SYS_FAILED;
    }
    {
        MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

        if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC || pstModDev->eModuleId == E_MI_MODULE_ID_VENC)
        {
            CamOsStrncpy((char *)pu8MmaHeapName, "mma_heap_codec", u32MmaHeapNameSize);
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_IPU)
        {
            CamOsStrncpy((char *)pu8MmaHeapName, "mma_heap_ipu", u32MmaHeapNameSize);
        }
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_DSP)
        {
            CamOsSnprintf((char *)pu8MmaHeapName, u32MmaHeapNameSize, "%s%d", "mma_heap_dsp", pstModDev->u8DevId);
        }
        else
        {
            MI_SYS_BUG(1184);
        }
        CamOsMemset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_DEV_PRIVATE_POOL;
        if (u32MmaSize != -1)
        {
            stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = u32MmaSize;
            stGlobalPrivPoolConf.bCreate                                            = TRUE;
        }
        else
        {
            stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = 0;
            stGlobalPrivPoolConf.bCreate                                            = FALSE;
        }
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.eModule          = E_MI_MODULE_ID_SYS;
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32Devid         = 0;
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName[0] = '#';
        if (CamOsStrlen((char *)pu8MmaHeapName) >= 32)
        {
            DBG_ERR(1208, "the pu8MmaHeapName length is %d > 32\n", CamOsStrlen((char *)pu8MmaHeapName));
            return MI_ERR_SYS_FAILED;
        }
        CamOsStrcat((char *)stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, (char *)pu8MmaHeapName);
        s32Ret = MI_SYS_Mma_ConfigPrivatePool(&stGlobalPrivPoolConf, 0);
        if (s32Ret == MI_ERR_SYS_EXIST)
        {
            s32Ret = MI_SUCCESS;
        }
    }
    return s32Ret;
}

MI_BOOL MI_SYS_Mma_PhyAddrIsInMmaHeapRange(MI_PHY phyAddr, MI_U32 u32Size)
{
    int    i;
    MI_PHY begCpuBusAddr;
    MI_PHY endCpuBusAddr;
    MI_PHY mmu_start_addr;
    MI_PHY mmu_end_addr;
    MI_PHY cpu_bus_addr = CamOsMemMiuToPhys(phyAddr);

    MI_SYS_BUG_ON(1229, !u32Size || !cpu_bus_addr);
    MI_SYS_BUG_ON(1231, mstar_driver_boot_mma_buffer_num > MAX_MMA_AREAS);
    begCpuBusAddr = cpu_bus_addr;
    endCpuBusAddr = cpu_bus_addr + u32Size;
    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        if (mma_config[i].size == 0)
        {
            continue;
        }
        if (begCpuBusAddr >= mma_config[i].reserved_start
            && begCpuBusAddr <= mma_config[i].reserved_start + mma_config[i].size
            && endCpuBusAddr >= mma_config[i].reserved_start
            && endCpuBusAddr <= mma_config[i].reserved_start + mma_config[i].size)
        {
            return TRUE;
        }
    }
    mmu_start_addr = MI_SYS_MMU_BASE_ADDR;
    mmu_end_addr   = mmu_start_addr + g_mmu_entry_real_num * (0x8000 << g_u16PageMode);
    DBG_INFO(1259, "mmu_start_addr = %llx, mmu_end_addr = %llx, phyAddr = %llx, u32Size = %x.\n", mmu_start_addr, mmu_end_addr, phyAddr,
             u32Size);
    if (phyAddr >= mmu_start_addr && phyAddr <= mmu_end_addr && phyAddr + u32Size >= mmu_start_addr && phyAddr + u32Size <= mmu_end_addr)
    {
        return TRUE;
    }
    DBG_INFO(1269, "No found cpu_bus_addr = %llx, end_cpu_bus_addr = %llx\n", begCpuBusAddr, endCpuBusAddr);
    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        DBG_INFO(1273, "mma_config[%d].reserved_start = %llx, reserved_end = %llx\n", i, mma_config[i].reserved_start,
                 mma_config[i].reserved_start + mma_config[i].size);
    }
    return FALSE;
}
