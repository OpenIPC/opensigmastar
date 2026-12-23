#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include "mdrv_mma_heap.h"

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_mma.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_ringbuf_cust_heap.h"
#include "../../interface/include/common/mi_common_process.h"
#include "mi_sys_common.h"

#define __MI_SYS_BUFFIELD_MAGIC_NUM__   0x4d4e
#define __MI_SYS_MMA_HEAP_MAGIC_NUM__   0x484d4d41
#define MI_SYS_MMA_CALLER_USER          0x4d495f53

extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];
extern int                        mstar_driver_boot_mma_buffer_num;

extern CamOsMemCache_t        g_miSysBufhandledataCachep;
extern int                    g_sysInitCount;
extern struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           g_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
extern struct CamOsListHead_t g_miSysModuleOutputPriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           g_miSysModuleOutputPriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
extern struct CamOsListHead_t g_miSysUserGetbufInfoList;
extern CamOsMutex_t           g_miSysUserGetbufInfoListMute;
extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t            g_mmaListSemlock;
extern MI_U32                 g_mmu_entry_real_num;
extern MI_BOOL                g_mmuMmaEnable;

MI_SYS_OutputPort_t *MI_SYS_Mma_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bNeedDefaultPrint);

static MI_S32 _MI_SYS_Mma_FreeHeap(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum);
static MI_S32 _MI_SYS_Mma_FreeLogoMem(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum);

MI_SYS_FreeLxMem_Cmd_t g_pstFreeLxMemCmdTbl[2] = {
    {"mmaheap2free", 0, _MI_SYS_Mma_FreeHeap, {NULL}},
    {"logo2free", 1, _MI_SYS_Mma_FreeLogoMem, {NULL}},
};

MI_S32 MI_SYS_Mma_ConfigModDevRingPrivateHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_U8 *u8MMAHeapName,
                                              MI_BOOL bCreate, MI_U16 u16MaxWidth, MI_U16 u16MaxHeight,
                                              MI_U16 u16RingLine)
{
    struct CamOsListHead_t *     pos;
    MI_BOOL                      bFree               = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    char                         modulePrefixName[12];
    MI_U8                        nameBuf[64];
    MI_SYS_ModDev_t *            pstModuleDev = NULL;
    MI_SYS_RingConfig_t          stRingConfig;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(71, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid
            && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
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
        MI_SYS_BUG_ON(88, !pstDevChnPriMMAHeap->pstCustAlloc);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->list_dev_chn_heap);
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        pstModuleDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u32Devid);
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
        DBG_EXIT_ERR(113, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->s32Pid           = -1;
    pstDevChnPriMMAHeap->ePrivatePoolType = E_MI_SYS_PER_DEV_PRIVATE_RING_POOL;
    pstDevChnPriMMAHeap->u32Devid         = u32Devid;
    if (current->mm)
    {
        pstDevChnPriMMAHeap->s32Pid = current->tgid;
    }
    MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
    CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_ring_priMma", modulePrefixName);
    stRingConfig.u16MaxWidth   = u16MaxWidth;
    stRingConfig.u16MaxHeight  = u16MaxHeight;
    stRingConfig.u16RingLineCnt = u16RingLine;
    pstDevChnPriMMAHeap->pstCustAlloc =
        mi_sys_ringheap_allocator_create((char *)u8MMAHeapName, (char *)(nameBuf + 3), &stRingConfig);
    if (!pstDevChnPriMMAHeap->pstCustAlloc)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return MI_ERR_SYS_FAILED;
    }
    pstModuleDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u32Devid);
    if (pstModuleDev)
    {
        pstModuleDev->pstHWRingBufCusBufAllocator = pstDevChnPriMMAHeap->pstCustAlloc;
    }
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_heap, &g_miSysModulePriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Mma_ConfigDevChnPrivateHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                          MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *       pos, *q;
    MI_PHY                         phyAddr;
    MI_BOOL                        bFree = FALSE;
    MI_S32                         ret   = MI_SUCCESS;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_Mma_Allocator_t *       pstMmaAllocator     = NULL;
    char                           modulePrefixName[12];
    MI_U8                          nameBuf[64];
    char                           szMMAHeapName[32];
    char *                         strtoken  = NULL;
    char *                         szBufName = NULL;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    memset(szMMAHeapName, 0, sizeof(szMMAHeapName));
    if (u8MMAHeapName)
    {
        size_t len = strlen((char *)u8MMAHeapName);

        strncpy(szMMAHeapName, (char *)u8MMAHeapName, len > sizeof(szMMAHeapName) - 1 ? sizeof(szMMAHeapName) - 1 : len);
    }
    strtoken = strchr(szMMAHeapName, '#');
    if (strtoken && strtoken != szMMAHeapName + sizeof(szMMAHeapName))
    {
        szBufName = strtoken + 1;
        *strtoken = '\0';
    }

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(183, !pstDevChnPriMMAHeap);
        if (szBufName)
        {
            if (!strncmp(szBufName, (char *)pstDevChnPriMMAHeap->au8MmaName, strlen(szBufName)))
            {
                bFree = TRUE;
                break;
            }
        }
        else if (pstDevChnPriMMAHeap->u32Devid == u32Devid && pstDevChnPriMMAHeap->s32ChnId == s32ChnId
                 && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_POOL)
        {
            bFree = TRUE;
            break;
        }
    }
    if (bFree)
    {
        if (u32PrivateHeapSize)
        {
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        if (pstDevChnPriMMAHeap->privheap_chunk_mgr.avail < pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
        {
            CamOsTsemDown(&pstDevChnPriMMAHeap->privheap_chunk_mgr.semlock);
            MI_SYS_Chunk_DumpMgrPrintk(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
            CamOsTsemUp(&pstDevChnPriMMAHeap->privheap_chunk_mgr.semlock);
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_BUSY;
        }
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->list_dev_chn_heap);
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list);
        CamOsTsemUp(&g_mmaListSemlock);
        MI_SYS_Chunk_DeInit(&pstDevChnPriMMAHeap->privheap_chunk_mgr);
        ret = MI_SYS_Mma_Free(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
        pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = 0;
        memset(&pstDevChnPriMMAHeap->privheap_chunk_mgr, 0, sizeof(pstDevChnPriMMAHeap->privheap_chunk_mgr));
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
        DBG_EXIT_ERR(249, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_DevChnPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->s32Pid   = -1;
    pstDevChnPriMMAHeap->u32Devid = u32Devid;
    pstDevChnPriMMAHeap->s32ChnId = s32ChnId;
    if (current->mm)
    {
        pstDevChnPriMMAHeap->s32Pid = current->tgid;
    }
    if (szBufName)
    {
        MI_SYS_AllocInfo_t stAllocInfo;

        u32PrivateHeapSize   = ALIGN(u32PrivateHeapSize, 0x2000);
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = 0x2000;
        ret = MI_SYS_Mma_AllocByChn((MI_U8 *)szMMAHeapName, (MI_U8 *)szBufName, u32PrivateHeapSize, &phyAddr,
                                    &stAllocInfo, 0);
        pstDevChnPriMMAHeap->u32Devid = -1;
    }
    else
    {
        MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
        u32PrivateHeapSize = ALIGN(u32PrivateHeapSize, 0x1000);
        if (s32ChnId >= 0)
        {
            CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_dev%dchn%d_priMma", modulePrefixName, u32Devid, s32ChnId);
        }
        else
        {
            CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_priMma", modulePrefixName);
        }
        ret       = MI_SYS_Mma_AllocByChn((MI_U8 *)szMMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr, NULL, 0);
        szBufName = (char *)(nameBuf + 3);
    }
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(291, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }
    ret = MI_SYS_Chunk_Init(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32PrivateHeapSize);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        MI_SYS_Mma_Free(phyAddr);
        DBG_EXIT_ERR(300, "chunk init fail \n");
        return ret;
    }
    pstDevChnPriMMAHeap->privheap_chunk_mgr.phyBaseAddress = phyAddr;
    pstDevChnPriMMAHeap->privheap_chunk_mgr.u32BaseAlign   = gstMiSysModParam.g_memAllocAlignSize;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(309, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_HEAP_MAGIC_NUM__);
        if (pstMmaAllocator->bEnableMmu)
        {
            if (phyAddr >= MI_SYS_MMU_BASE_ADDR
                && phyAddr + u32PrivateHeapSize
                       <= (pstMmaAllocator->chunk_mgr.length + (unsigned long)MI_SYS_MMU_BASE_ADDR))
            {
                CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list,
                                     &pstMmaAllocator->chunk_mgr.children_list);
                break;
            }
        }
        else if (mi_sys_Miu2Cpu_BusAddr(phyAddr) >= pstMmaAllocator->heap_base_cpu_bus_addr
                 && mi_sys_Miu2Cpu_BusAddr(phyAddr) + u32PrivateHeapSize
                        <= pstMmaAllocator->heap_base_cpu_bus_addr + pstMmaAllocator->length)
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->privheap_chunk_mgr.children_list,
                                 &pstMmaAllocator->chunk_mgr.children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = phyAddr;
    pstDevChnPriMMAHeap->ePrivatePoolType     = E_MI_SYS_PER_DEV_PRIVATE_POOL;
    memcpy(pstDevChnPriMMAHeap->au8MmaName, szBufName, strlen(szBufName));
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_heap, &g_miSysModulePriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return ret;
}

MI_S32 MI_SYS_Mma_ConfigChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_U32 u32ChnId, MI_U32 u32Port,
                                              MI_U8 *u8MMAHeapName, MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *              pos, *q;
    MI_PHY                                phyAddr;
    MI_BOOL                               bFree = FALSE;
    MI_S32                                ret   = MI_SUCCESS;
    MI_U8                                 nameBuf[64];
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    char                                  modulePrefixName[12];
    MI_SYS_Mma_Allocator_t *              pstMmaAllocator = NULL;
    MI_SYS_ChnPort_t                      stChnPort;
    MI_SYS_OutputPort_t *                 pstOutputPort = NULL;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModuleOutputPriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_ChnPortOutputPrivateMMAHeap_t, list_dev_chn_port_buf_heap);
        MI_SYS_BUG_ON(356, !pstDevChnPriMMAHeap);
        if (pstDevChnPriMMAHeap->u32Devid == u32Devid && pstDevChnPriMMAHeap->u32ChnId == u32ChnId
            && pstDevChnPriMMAHeap->u32Port == u32Port)
        {
            bFree = TRUE;
            break;
        }
    }
    if (bFree)
    {
        if (u32PrivateHeapSize)
        {
            CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        MI_SYS_BUG_ON(373, !pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->list_dev_chn_port_buf_heap);
        CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        stChnPort.eModId    = eModule;
        stChnPort.u32DevId  = u32Devid;
        stChnPort.u32ChnId  = u32ChnId;
        stChnPort.u32PortId = u32Port;
        pstOutputPort       = MI_SYS_Mma_GetOutputPortInfo(&stChnPort, FALSE);
        if (pstOutputPort)
        {
            pstOutputPort->pstOutputBufAllocator = NULL;
        }
        pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator.ops->OnUnref(
            &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator);
        pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator = NULL;
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);

    if (!u32PrivateHeapSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChnPriMMAHeap =
        (MI_SYS_ChnPortOutputPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(404, "Kmalloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    memset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_ChnPortOutputPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->u32Devid = u32Devid;
    pstDevChnPriMMAHeap->u32ChnId = u32ChnId;
    pstDevChnPriMMAHeap->u32Port  = u32Port;
    pstDevChnPriMMAHeap->s32Pid   = -1;
    if (current->mm)
    {
        pstDevChnPriMMAHeap->s32Pid = current->tgid;
    }
    MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
    u32PrivateHeapSize = ALIGN(u32PrivateHeapSize, 0x1000);
    CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_D%dC%dP%d_priMma", modulePrefixName, u32Devid, u32ChnId, u32Port);
    ret = MI_SYS_Mma_Alloc(u8MMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(426, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator =
        MI_SYS_Mma_AllocatorCreate((char *)nameBuf, mi_sys_Miu2Cpu_BusAddr(phyAddr), u32PrivateHeapSize);
    if (!pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator)
    {
        MI_SYS_Mma_Free(phyAddr);
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(436, "create mma fail \n");
        return MI_ERR_SYS_FAILED;
    }

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(444, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_HEAP_MAGIC_NUM__);
        if (pstMmaAllocator->bEnableMmu)
        {
            if (phyAddr >= MI_SYS_MMU_BASE_ADDR
                && phyAddr + u32PrivateHeapSize
                       <= (pstMmaAllocator->chunk_mgr.length + (unsigned long)MI_SYS_MMU_BASE_ADDR))
            {
                CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->list,
                                     &pstMmaAllocator->children_list);
                break;
            }
        }
        else if (mi_sys_Miu2Cpu_BusAddr(phyAddr) >= pstMmaAllocator->heap_base_cpu_bus_addr
                 && mi_sys_Miu2Cpu_BusAddr(phyAddr) + u32PrivateHeapSize
                        <= pstMmaAllocator->heap_base_cpu_bus_addr + pstMmaAllocator->length)
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->list,
                                 &pstMmaAllocator->children_list);
            break;
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    stChnPort.eModId    = eModule;
    stChnPort.u32DevId  = u32Devid;
    stChnPort.u32ChnId  = u32ChnId;
    stChnPort.u32PortId = u32Port;
    pstOutputPort       = MI_SYS_Mma_GetOutputPortInfo(&stChnPort, FALSE);
    if (pstOutputPort && !pstOutputPort->pstOutputBufAllocator)
    {
        pstOutputPort->pstOutputBufAllocator = &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator;
    }
    CamOsMutexLock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->list_dev_chn_port_buf_heap,
                         &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&g_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    return ret;
}

MI_S32 MI_SYS_Mma_ConfigPrivatePool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller)
{
    MI_ModuleId_e eModule;
    MI_U32        u32Devid;
    MI_S32        s32ChnId;
    MI_U32        u32Port;
    MI_U32        u32PrivateHeapSize = 0;
    MI_U8 *       pu8MMAHeapName;

    if (g_mmuMmaEnable && u32Caller == MI_SYS_MMA_CALLER_USER
        && pstGlobalPrivPoolConf->eConfigType != E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
    {
        return MI_SUCCESS;
    }

    switch (pstGlobalPrivPoolConf->eConfigType)
    {
        case E_MI_SYS_PER_CHN_PRIVATE_POOL:
            eModule        = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
            u32Devid       = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
            s32ChnId       = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
            pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName;
            if (pstGlobalPrivPoolConf->bCreate)
            {
                u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;
            }
            break;
        case E_MI_SYS_PER_DEV_PRIVATE_POOL:
            eModule        = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.eModule;
            u32Devid       = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32Devid;
            s32ChnId       = -1;
            pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName;
            if (pstGlobalPrivPoolConf->bCreate)
            {
                u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize;
            }
            break;
        case E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL:
            eModule        = E_MI_MODULE_ID_SYS;
            u32Devid       = 0;
            s32ChnId       = 0;
            pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName;
            if (pstGlobalPrivPoolConf->bCreate)
            {
                u32PrivateHeapSize =
                    pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize;
            }
            break;
        case E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL:
            eModule        = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.eModule;
            u32Devid       = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Devid;
            s32ChnId       = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Channel;
            u32Port        = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
            pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName;
            if (pstGlobalPrivPoolConf->bCreate)
            {
                u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize;
                if (!u32PrivateHeapSize)
                {
                    return MI_ERR_SYS_ILLEGAL_PARAM;
                }
            }
            return MI_SYS_Mma_ConfigChnPortBufPrivateHeap(eModule, u32Devid, s32ChnId, u32Port, pu8MMAHeapName,
                                                          u32PrivateHeapSize);
        case E_MI_SYS_PER_DEV_PRIVATE_RING_POOL:
        {
            MI_U16 u16MaxWidth, u16MaxHeight, u16RingLine;

            eModule        = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.eModule;
            u32Devid       = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u32Devid;
            u16MaxWidth    = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16MaxWidth;
            u16MaxHeight   = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16MaxHeight;
            u16RingLine    = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16RingLine;
            pu8MMAHeapName = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u8MMAHeapName;
            return MI_SYS_Mma_ConfigModDevRingPrivateHeap(eModule, u32Devid, pu8MMAHeapName,
                                                          pstGlobalPrivPoolConf->bCreate, u16MaxWidth, u16MaxHeight,
                                                          u16RingLine);
        }
        default:
            DBG_ERR(577, "\n");
            return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SYS_Mma_ConfigDevChnPrivateHeap(eModule, u32Devid, s32ChnId, pu8MMAHeapName, u32PrivateHeapSize);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName,
                                         MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                         MI_SYS_AllocInfo_t *pstAllocInfo)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFind                   = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap     = NULL;
    MI_SYS_DevChnPrivateMMAHeap_t *pstTmpDevChnPrivMMAHeap = NULL;
    MI_ModuleId_e                  eModule;
    MI_U32                         u32Devid;
    MI_VIRTx2                      v2BufInfo;
    MI_S32                         ret = MI_SUCCESS;
    unsigned long                  offsetInHeap;
    MI_SYS_ModDev_t *              pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(603, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    u32Devid = pstModDev->u32DevId;
    eModule  = u8MmaName ? E_MI_MODULE_ID_SYS : pstModDev->eModuleId;

    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstTmpDevChnPrivMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(617, !pstTmpDevChnPrivMMAHeap);
        if (pstTmpDevChnPrivMMAHeap->ePrivatePoolType != E_MI_SYS_PER_CHN_PRIVATE_POOL
            && pstTmpDevChnPrivMMAHeap->ePrivatePoolType != E_MI_SYS_PER_DEV_PRIVATE_POOL)
        {
            continue;
        }
        if (u8MmaName)
        {
            if (pstTmpDevChnPrivMMAHeap->au8MmaName[0]
                && !strncmp((char *)u8MmaName, (char *)pstTmpDevChnPrivMMAHeap->au8MmaName,
                            strlen((char *)pstTmpDevChnPrivMMAHeap->au8MmaName)))
            {
                bFind               = TRUE;
                pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                break;
            }
        }
        else if (pstTmpDevChnPrivMMAHeap->u32Devid == u32Devid)
        {
            if (pstTmpDevChnPrivMMAHeap->s32ChnId == s32ChnId)
            {
                bFind               = TRUE;
                pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                break;
            }
            if (pstTmpDevChnPrivMMAHeap->s32ChnId == -1)
            {
                bFind               = TRUE;
                pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
            }
        }
    }

    {
        MI_SYS_BufFieldInfo_t stBufFieldInfo;

        stBufFieldInfo.mMagicNum = __MI_SYS_BUFFIELD_MAGIC_NUM__;
        stBufFieldInfo.mChnId    = s32ChnId == -1 ? 0 : s32ChnId;
        stBufFieldInfo.bChnBuf   = s32ChnId != -1;
        stBufFieldInfo.mModDev   = (MI_VIRT)pstModDev;
        v2BufInfo                = *(MI_VIRTx2 *)&stBufFieldInfo;
    }
    u32blkSize = (u32blkSize + gstMiSysModParam.g_memAllocAlignSize - 1) / gstMiSysModParam.g_memAllocAlignSize
                 * gstMiSysModParam.g_memAllocAlignSize;
    if (bFind)
    {
        pstDevChnPriMMAHeap->privheap_chunk_mgr.v2Private = v2BufInfo;
        ret = MI_SYS_Chunk_Alloc(&pstDevChnPriMMAHeap->privheap_chunk_mgr, u32blkSize, &offsetInHeap,
                                 (char *)u8BufName, pstAllocInfo);
        if (ret == MI_SUCCESS)
        {
            *phyAddr = pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + offsetInHeap;
            if (pstModDev && pstModDev->u32DevChnNum)
            {
                MI_SYS_BufHandleIdrData_t *pstHandleData;

                pstHandleData = (MI_SYS_BufHandleIdrData_t *)CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
                if (!pstHandleData)
                {
                    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
                    MI_SYS_Mma_PrivateDevChnHeapFree(miSysDrvHandle, *phyAddr);
                    return MI_ERR_SYS_NOMEM;
                }
                pstHandleData->eBufType  = E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC;
                pstHandleData->v2BufInfo = v2BufInfo;
                pstHandleData->phyAddr   = *phyAddr;
                pstHandleData->s32Pid    = -1;
                if (s32ChnId != -1)
                {
                    if (current->mm)
                    {
                        pstHandleData->s32Pid = current->tgid;
                    }
                    else
                    {
                        pstHandleData->s32Pid = pstModDev->astDevChn[s32ChnId].s32Pid;
                    }
                }
                CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
                CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
                CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
            }
            CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
            return ret;
        }
        DBG_ERR(668, " moudle %d, dev%d Chn%d, private heap doesn't have enough space!!\n", pstModDev->eModuleId,
                u32Devid, s32ChnId);
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SYS_Mma_AllocByChn(u8MmaName, u8BufName, u32blkSize, phyAddr, pstAllocInfo, v2BufInfo);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MmaName,
                                          MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                          MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u32Devid);

    if (!pstModDev)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(713, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_Mma_PrivateDevChnHeapAlloc(pstModDev, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr,
                                             pstAllocInfo);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFind               = FALSE;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_BufHandleIdrData_t *    pstHandleData, *pstHandleDataTmp;
    MI_ModuleId_e                  eModule;
    MI_SYS_ModDev_t *              pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(726, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    eModule = pstModDev->eModuleId;
    CamOsMutexLock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_DevChnPrivateMMAHeap_t, list_dev_chn_heap);
        MI_SYS_BUG_ON(732, !pstDevChnPriMMAHeap);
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
            MI_SYS_BUG_ON(750, !pstDevChnPriMMAHeap);
            if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
                && phyAddr
                       < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
            {
                bFind = TRUE;
                break;
            }
        }
    }
    if (bFind && pstDevChnPriMMAHeap->privheap_chunk_mgr.length
        && phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
        && phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->privheap_chunk_mgr.length)
    {
        CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, list)
        {
            if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC
                && pstHandleData->phyAddr == phyAddr)
            {
                CAM_OS_LIST_DEL(&pstHandleData->list);
                MI_SYS_FILL_LINE_NUM(780, pstHandleData, sizeof(*pstHandleData));
                CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
                break;
            }
        }
        CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        MI_SYS_Chunk_Free(&pstDevChnPriMMAHeap->privheap_chunk_mgr,
                          phyAddr - pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
        CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&g_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SYS_Mma_Free(phyAddr);
}

MI_S32 MI_SYS_Mma_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModule, u32Devid);

    if (!pstModDev)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(795, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_Mma_PrivateDevChnHeapFree(pstModDev, phyAddr);
}

MI_S32 MI_SYS_Mma_AllocByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                             MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private)
{
    MI_SYS_BufferAllocation_t *  tmp;
    MI_SYS_BufConf_t             pstBufConfig;
    char *                       strtoken            = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    if (!u32blkSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(809, !phyAddr);
    memset(&pstBufConfig, 0, sizeof(pstBufConfig));
    pstBufConfig.eBufType         = E_MI_SYS_BUFDATA_RAW;
    pstBufConfig.stRawCfg.u32Size = u32blkSize;

    if (u8MMAHeapName)
    {
        strtoken = strchr((char *)u8MMAHeapName, '#');
        if (strtoken && strtoken != (char *)u8MMAHeapName + 32)
        {
            u8BufName = (MI_U8 *)(strtoken + 1);
            *strtoken = '\0';
        }
    }
    if (u8BufName)
    {
        strtoken = strchr((char *)u8BufName, '#');
        if (strtoken && strtoken != (char *)u8BufName + 32)
        {
            u8MMAHeapName = (MI_U8 *)(strtoken + 1);
            *strtoken     = '\0';
            if (!*u8BufName)
            {
                u8BufName = (MI_U8 *)"app-privAlloc";
            }
        }
    }

    tmp = MI_SYS_Mma_AllocFromMmaAllocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                            &stFrameBufExtraConf, pstAllocInfo,
                                            (MI_VIRT)v2Private == MI_SYS_MMA_CALLER_USER ? 0 : v2Private);
    if (tmp)
    {
        MI_SYS_BUG_ON(861, tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW);
        MI_SYS_BUG_ON(862, CamOsAtomicRead(&tmp->ref_cnt) != 0);
        if (v2Private)
        {
            MI_VIRTx2                  v2BufInfo;
            MI_SYS_BufHandleIdrData_t *pstHandleData;

            v2BufInfo     = (MI_VIRT)v2Private == MI_SYS_MMA_CALLER_USER ? 0 : v2Private;
            pstHandleData = (MI_SYS_BufHandleIdrData_t *)CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
            if (!pstHandleData)
            {
                tmp->ops.OnRelease(tmp);
                return MI_ERR_SYS_NOMEM;
            }
            pstHandleData->eBufType  = E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC;
            pstHandleData->v2BufInfo = v2BufInfo;
            pstHandleData->phyAddr   = tmp->stBufInfo.stRawData.phyAddr;
            pstHandleData->s32Pid    = -1;
            if (v2BufInfo)
            {
                MI_BOOL bChnBuf;

                MI_SYS_BUG_ON(886,
                              ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFFIELD_MAGIC_NUM__);
                bChnBuf = ((MI_SYS_BufFieldInfo_t *)&v2BufInfo)->bChnBuf;
                if (bChnBuf)
                {
                    if (current->mm)
                    {
                        pstHandleData->s32Pid = current->tgid;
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
            }
            else if ((MI_VIRT)v2Private == MI_SYS_MMA_CALLER_USER)
            {
                if (current->mm)
                {
                    pstHandleData->s32Pid = current->tgid;
                }
            }
            CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
            CAM_OS_LIST_ADD(&pstHandleData->list, &g_miSysUserGetbufInfoList);
            CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        }
        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
        return MI_SUCCESS;
    }
    DBG_ERR(926, "fail\n");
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
            MI_SYS_FILL_LINE_NUM(946, pstHandleData, sizeof(*pstHandleData));
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    tmp = MI_SYS_Mma_FindAllocationByPa(phyAddr);
    if (tmp)
    {
        MI_SYS_BUG_ON(955, CamOsAtomicRead(&tmp->ref_cnt) != 0);
        MI_SYS_BUG_ON(956, !tmp->ops.OnRelease);
        tmp->ops.OnRelease(tmp);
        return MI_SUCCESS;
    }
    DBG_ERR(962, "find_allocation_by_pa fail phyAddr=0x%llx\n", phyAddr);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId,
                                                                    MI_SYS_BufConf_t *pstBufConfig)
{
    MI_VIRTx2                    v2BufInfo;
    MI_SYS_ModDev_t *            pstModDev           = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    MI_SYS_BUG_ON(973, !pstModDev);
    MI_SYS_BUG_ON(974, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    MI_SYS_BUG_ON(976, u32ChnId >= pstModDev->u32DevChnNum);
    MI_SYS_BUG_ON(977, !pstBufConfig);
    {
        MI_SYS_BufFieldInfo_t stBufFieldInfo;

        stBufFieldInfo.mMagicNum = __MI_SYS_BUFFIELD_MAGIC_NUM__;
        stBufFieldInfo.mChnId    = u32ChnId;
        stBufFieldInfo.bChnBuf   = 1;
        stBufFieldInfo.mModDev   = (MI_VIRT)pstModDev;
        v2BufInfo                = *(MI_VIRTx2 *)&stBufFieldInfo;
    }
    return MI_SYS_Mma_AllocFromMmaAllocators((char *)pstModDev->astDevChn[u32ChnId].pu8MMAHeapName, "AllocMMALowLevelBuf",
                                             pstBufConfig, &stFrameBufExtraConf, NULL, v2BufInfo);
}

MI_S32 MI_SYS_Mma_AllocSubHeap(MI_SYS_ModDev_t *pstModDev, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize,
                               MI_U32 u32MmaSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(990, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);
    MI_SYS_BUG_ON(991, !pu8MmaHeapName);
    if (!u32MmaSize)
    {
        return MI_ERR_SYS_FAILED;
    }
    {
        MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

        switch (pstModDev->eModuleId)
        {
            case E_MI_MODULE_ID_VENC:
            case E_MI_MODULE_ID_VDEC:
                strncpy((char *)pu8MmaHeapName, "mma_heap_codec", u32MmaHeapNameSize);
                break;
            case E_MI_MODULE_ID_IPU:
                strncpy((char *)pu8MmaHeapName, "mma_heap_ipu", u32MmaHeapNameSize);
                break;
            case E_MI_MODULE_ID_DSP:
                CamOsSnprintf((char *)pu8MmaHeapName, u32MmaHeapNameSize, "%s%d", "mma_heap_dsp", pstModDev->u32DevId);
                break;
            default:
                MI_SYS_BUG(1010);
                break;
        }
        memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_DEV_PRIVATE_POOL;
        if (u32MmaSize != -1)
        {
            stGlobalPrivPoolConf.bCreate                                            = TRUE;
            stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = u32MmaSize;
        }
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.eModule          = E_MI_MODULE_ID_SYS;
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName[0] = '#';
        strcat((char *)stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, (char *)pu8MmaHeapName);
        s32Ret = MI_SYS_Mma_ConfigPrivatePool(&stGlobalPrivPoolConf, 0);
        if (s32Ret == MI_ERR_SYS_EXIST)
        {
            s32Ret = MI_SUCCESS;
        }
    }
    return s32Ret;
}

MI_S32 MI_SYS_Mma_FreeHeap(MI_U32 *u32FreeMmaPageNum)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *       pstModDev;
    MI_U32                  u32MemFreePage = 0, u32MemFreeTotalPage = 0;
    int                     i;

    if (!u32FreeMmaPageNum)
    {
        return MI_ERR_SYS_NULL_PTR;
    }
    if (g_sysInitCount > 0)
    {
        MI_SYS_IMPL_Exit();
        if (!CAM_OS_LIST_EMPTY(&g_miSysGlobalDevList))
        {
            CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
            {
                pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
                CamOsPrintf("pstModDev:%d not exit! Cannot free mma memory.\n", pstModDev->eModuleId);
            }
            return MI_ERR_SYS_NOITEM;
        }
    }
    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++)
    {
        if (mma_config[i].reserved_start && mma_config[i].size)
        {
            u32MemFreePage =
                free_reserved_area(__va(mma_config[i].reserved_start),
                                   __va(mma_config[i].reserved_start + mma_config[i].size), -1, mma_config[i].name);
            mma_config[i].reserved_start = 0;
            mma_config[i].size           = 0;
            u32MemFreeTotalPage += u32MemFreePage;
            CamOsPrintf("free %s memory[0x%x @ 0x%x] back to kernel,return pages freed:0x%x.\n", mma_config[i].name,
                        mma_config[i].size, __va(mma_config[i].reserved_start), u32MemFreePage);
        }
    }
    *u32FreeMmaPageNum = u32MemFreeTotalPage;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Mma_FreeHeap(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum)
{
    return MI_SYS_Mma_FreeHeap(u32FreeMemPageNum);
}

static MI_S32 _MI_SYS_Mma_FreeLogoMem(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum)
{
    return MI_SYS_IMPL_FreeMMAPReservedArea(pszArg[0]);
}

MI_BOOL MI_SYS_Mma_PhyAddrIsInMmaHeapRange(MI_PHY phyAddr, MI_U32 u32Size)
{
    int    i;
    MI_PHY begCpuBusAddr;
    MI_PHY endCpuBusAddr;
    MI_PHY cpu_bus_addr = mi_sys_Miu2Cpu_BusAddr(phyAddr);

    MI_SYS_BUG_ON(1114, !u32Size || !cpu_bus_addr);
    begCpuBusAddr = cpu_bus_addr;
    endCpuBusAddr = cpu_bus_addr + u32Size;
    MI_SYS_BUG_ON(1123, mstar_driver_boot_mma_buffer_num > MAX_MMA_AREAS);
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
    if (phyAddr >= MI_SYS_MMU_BASE_ADDR)
    {
        MI_PHY mmu_start_addr = MI_SYS_MMU_BASE_ADDR;
        MI_PHY mmu_end_addr   = mmu_start_addr + (MI_U32)MI_SYS_MMU_PAGE_SIZE * g_mmu_entry_real_num;

        if (phyAddr <= mmu_end_addr && phyAddr + u32Size >= mmu_start_addr && phyAddr + u32Size <= mmu_end_addr)
        {
            return TRUE;
        }
    }
    return FALSE;
}
