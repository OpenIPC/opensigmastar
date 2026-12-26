#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_ringbuf_cust_heap.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "mi_common_internal.h"
#include "mi_sys_adaptor_heap.h"
#include "mi_sys_mma.h"
#include "mi_sys_heap.h"
#include "sys_macros.h"

#define MI_SYS_MMA_CALLER_USER 0x4d495f53

extern struct MMA_BootArgs_Config mma_config[MAX_MMA_AREAS];

extern struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
extern struct CamOsListHead_t g_miSysModuleOutputPriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           gp_miSysModuleOutputPriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];
extern struct CamOsListHead_t g_miSysUserGetbufInfoList;
extern CamOsMutex_t           gp_miSysUserGetbufInfoListMute;

int MI_DEVICE_IsMmExist(void);
int MI_DEVICE_GetTgid(void);

MI_SYS_IMPL_OutputPort_t *MI_SYS_IMPL_GetOutputPortInfo(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bCheck);

MI_S32 MI_SYS_MMA_ConfigModDevRingPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U8 *u8MMAHeapName, MI_BOOL bCreate,
                                              MI_U16 u16MaxWidth, MI_U16 u16MaxHeight, MI_U16 u16RingLine)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFree               = FALSE;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    char                           modulePrefixName[12];
    MI_U8                          nameBuf[64];
    MI_SYS_IMPL_ModDev_t *              pstModuleDev = NULL;
    MI_SYS_RINGBUF_RingConfig_t            stRingConfig;
    MI_SYS_RINGBUF_Heap_t *        pstRingHeap;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMemset(modulePrefixName, 0, sizeof(modulePrefixName));
    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
        if (pstDevChnPriMMAHeap->u8DevId == u8DevId && pstDevChnPriMMAHeap->ePrivatePoolType == E_MI_SYS_PER_DEV_PRIVATE_RING_POOL)
        {
            if (bCreate)
            {
                CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
                return MI_ERR_SYS_EXIST;
            }
            bFree = TRUE;
            break;
        }
    }
    if (bFree)
    {
        MI_SYS_BUG_ON(81, !pstDevChnPriMMAHeap || !pstDevChnPriMMAHeap->pstCustAlloc);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->stListDevChnHeap);
        CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
        pstModuleDev = MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);
        if (pstModuleDev)
        {
            pstModuleDev->pstHWRingBufCusBufAllocator = NULL;
        }
        pstDevChnPriMMAHeap->pstCustAlloc->pstOps->OnUnref(pstDevChnPriMMAHeap->pstCustAlloc);
        pstDevChnPriMMAHeap->pstCustAlloc = NULL;
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);

    if (!bCreate)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!u16MaxWidth || !u16MaxHeight || !u16RingLine)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChnPriMMAHeap = (MI_SYS_IMPL_DevChnPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_IMPL_DevChnPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(106, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMemset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_IMPL_DevChnPrivateMMAHeap_t));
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
        MI_SYS_RINGBUF_RingHeapAllocatorCreate((char *)u8MMAHeapName, (char *)(nameBuf + 3), &stRingConfig);
    if (!pstDevChnPriMMAHeap->pstCustAlloc)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return MI_ERR_SYS_NOMEM;
    }
    pstModuleDev = MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);
    if (pstModuleDev)
    {
        pstRingHeap                     = MI_SYS_ADAPTOR_AllocatorGetPrivateData(pstDevChnPriMMAHeap->pstCustAlloc);
        pstRingHeap->bUseRingHeapStride = pstModuleDev->bUseRingHeapStride;
        pstModuleDev->pstHWRingBufCusBufAllocator = pstDevChnPriMMAHeap->pstCustAlloc;
    }
    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->stListDevChnHeap, &g_miSysModulePriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_MMA_ConfigDevChnPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MMAHeapName,
                                          MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *       pos, *q;
    MI_PHY                         phyAddr;
    MI_BOOL                        bFree               = FALSE;
    MI_S32                         ret                 = MI_SUCCESS;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_MMA_Allocator_t *       pstMmaAllocator     = NULL;
    char                           modulePrefixName[12];
    MI_U8                          nameBuf[64];
    char                           szMMAHeapName[32];
    char *                         strtoken  = NULL;
    char *                         szBufName = NULL;

    CamOsMemset(szMMAHeapName, 0, sizeof(szMMAHeapName));
    CamOsMemset(modulePrefixName, 0, sizeof(modulePrefixName));
    if (u8MMAHeapName)
    {
        CamOsStrncpy(szMMAHeapName, (char *)u8MMAHeapName,
                     CamOsStrlen((char *)u8MMAHeapName) < sizeof(szMMAHeapName) ? CamOsStrlen((char *)u8MMAHeapName)
                                                                            : sizeof(szMMAHeapName) - 1);
    }
    strtoken = CamOsStrstr(szMMAHeapName, "#");
    if (strtoken && strtoken != szMMAHeapName + sizeof(szMMAHeapName))
    {
        szBufName = strtoken + 1;
        *strtoken = '\0';
        if (!szBufName[0])
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_EXIT_ERR(181, "eModule = %d is not belong to [0,E_MI_MODULE_ID_MAX) Faild\n", eModule);
        return MI_ERR_SYS_FAILED;
    }

    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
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
            CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        if (pstDevChnPriMMAHeap->stPrivHeapChunkMgr.vAvail < pstDevChnPriMMAHeap->stPrivHeapChunkMgr.vLength)
        {
            CamOsTsemDown(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr.pstSemLock);
            if (g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk)
                g_stMiSysModRefDbgParam.MI_SYS_DUMP_ChunkMgrPrintk(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr);
            CamOsTsemUp(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr.pstSemLock);
            CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_BUSY;
        }
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->stListDevChnHeap);
        CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
        CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr.stChildrenList);
        CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
        MI_SYS_CHUNK_DeInit(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr);
        ret                                       = MI_SYS_Mma_Free(pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
        pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = 0;
        CamOsMemset(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr, 0, sizeof(pstDevChnPriMMAHeap->stPrivHeapChunkMgr));
        CamOsMemRelease(pstDevChnPriMMAHeap);
        return ret;
    }
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);

    if (!u32PrivateHeapSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevChnPriMMAHeap = (MI_SYS_IMPL_DevChnPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_IMPL_DevChnPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(256, "CamOsMemAlloc pstModDev Faild\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMemset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_IMPL_DevChnPrivateMMAHeap_t));
    CAM_OS_INIT_LIST_HEAD(&pstDevChnPriMMAHeap->stListOfAllocBuffinfo);
    pstDevChnPriMMAHeap->s32Pid   = -1;
    pstDevChnPriMMAHeap->u8DevId  = u8DevId;
    pstDevChnPriMMAHeap->s16ChnId = s16ChnId;
    pstDevChnPriMMAHeap->s32Pid   = CamOsThreadGetPID();
    if (szBufName)
    {
        mi_sys_AllocInfo_t stAllocInfo;

        u32PrivateHeapSize   = CAM_OS_ALIGN_UP(u32PrivateHeapSize, 0x1000);
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = 0x1000;
        ret = MI_SYS_MMA_AllocByChn((MI_U8 *)szMMAHeapName, (MI_U8 *)szBufName, u32PrivateHeapSize, &phyAddr, &stAllocInfo, 1);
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
        ret       = MI_SYS_MMA_AllocByChn((MI_U8 *)szMMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr, NULL, 1);
        szBufName = (char *)(nameBuf + 3);
    }
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(300, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return ret;
    }
    ret = MI_SYS_CHUNK_Init(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr, u32PrivateHeapSize);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        MI_SYS_Mma_Free(phyAddr);
        DBG_EXIT_ERR(309, "chunk init fail \n");
        return ret;
    }
    pstDevChnPriMMAHeap->stPrivHeapChunkMgr.phyBaseAddress = phyAddr;
    pstDevChnPriMMAHeap->stPrivHeapChunkMgr.u32BaseAlign   = g_stMiSysModParam.u32MemAllocAlignSize;

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_MMA_Allocator_t, stList);
        MI_SYS_BUG_ON(318, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (pstMmaAllocator->phyHeapBaseCpuBusAddr <= CamOsMemMiuToPhys(phyAddr)
            && pstMmaAllocator->phyHeapBaseCpuBusAddr + pstMmaAllocator->vLength >= CamOsMemMiuToPhys(phyAddr) + u32PrivateHeapSize)
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr.stChildrenList, &pstMmaAllocator->stChunkMgr.stChildrenList);
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);

    pstDevChnPriMMAHeap->u64DevPrivHeapBasePA = phyAddr;
    pstDevChnPriMMAHeap->ePrivatePoolType     = E_MI_SYS_PER_DEV_PRIVATE_POOL;
    CamOsMemcpy(pstDevChnPriMMAHeap->au8MmaName, szBufName, CamOsStrlen(szBufName));
    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->stListDevChnHeap, &g_miSysModulePriMmaHeapDevList[eModule]);
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    return ret;
}

static MI_SYS_IMPL_OutputPort_t *_MI_SYS_MMA_GetOutputPort(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port)
{
    MI_SYS_ChnPort_t stChnPort;

    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    stChnPort.eModId    = eModule;
    stChnPort.u32DevId  = u8DevId;
    stChnPort.u32ChnId  = u16ChnId;
    stChnPort.u32PortId = u8Port;
    return MI_SYS_IMPL_GetOutputPortInfo(&stChnPort, FALSE);
}

static void _MI_SYS_MMA_ConfigOutputPort(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port,
                                        struct mi_sys_Allocator_s *pstOutBufAllocator, MI_BOOL overwrite)
{
    MI_SYS_IMPL_OutputPort_t *pstOutputPort;

    pstOutputPort = _MI_SYS_MMA_GetOutputPort(eModule, u8DevId, u16ChnId, u8Port);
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

static MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *_MI_SYS_MMA_IsExistChnPortBufPrivateHeap(MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port,
                                                                                     struct CamOsListHead_t *pmma_heap_dev_list_head)
{
    struct CamOsListHead_t *              pos;
    MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;

    if (CAM_OS_LIST_EMPTY(pmma_heap_dev_list_head))
    {
        return NULL;
    }
    CAM_OS_LIST_FOR_EACH(pos, pmma_heap_dev_list_head)
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t, stListDevChnPortBufHeap);
        if (pstDevChnPriMMAHeap->u8DevId == u8DevId && pstDevChnPriMMAHeap->u16ChnId == u16ChnId && pstDevChnPriMMAHeap->u8Port == u8Port)
        {
            return pstDevChnPriMMAHeap;
        }
    }
    return NULL;
}

static MI_S32 _MI_SYS_MMA_FreeChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port,
                                                   struct CamOsListHead_t *pmma_heap_dev_list_head)
{
    MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap;

    CamOsMutexLock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    pstDevChnPriMMAHeap = _MI_SYS_MMA_IsExistChnPortBufPrivateHeap(u8DevId, u16ChnId, u8Port, pmma_heap_dev_list_head);
    if (!pstDevChnPriMMAHeap)
    {
        CamOsMutexUnlock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        return MI_ERR_SYS_UNEXIST;
    }
    MI_SYS_BUG_ON(414, !pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator);
    CAM_OS_LIST_DEL(&pstDevChnPriMMAHeap->stListDevChnPortBufHeap);
    CamOsMutexUnlock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
    _MI_SYS_MMA_ConfigOutputPort(eModule, u8DevId, u16ChnId, u8Port, NULL, TRUE);
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator.pstOps->OnUnref(
        &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator);
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator = NULL;
    CamOsMemRelease(pstDevChnPriMMAHeap);
    return MI_SUCCESS;
}

static MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *_MI_SYS_MMA_CreateChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId,
                                                                                    MI_U8 u8Port, MI_U8 *u8MMAHeapName,
                                                                                    MI_U32 u32PrivateHeapSize)
{
    struct CamOsListHead_t *              pos, *q;
    MI_PHY                                phyAddr;
    MI_S32                                ret;
    MI_U8                                 nameBuf[64];
    MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    char                                  modulePrefixName[12];
    MI_SYS_MMA_Allocator_t *              pstMmaAllocator = NULL;

    CamOsMemset(modulePrefixName, 0, sizeof(modulePrefixName));
    pstDevChnPriMMAHeap = (MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *)CamOsMemAlloc(sizeof(MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t));
    if (!pstDevChnPriMMAHeap)
    {
        DBG_EXIT_ERR(447, "Kmalloc pstModDev Faild\n");
        return NULL;
    }
    CamOsMemset(pstDevChnPriMMAHeap, 0, sizeof(MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t));
    pstDevChnPriMMAHeap->u8DevId  = u8DevId;
    pstDevChnPriMMAHeap->u16ChnId = u16ChnId;
    pstDevChnPriMMAHeap->u8Port   = u8Port;
    pstDevChnPriMMAHeap->s32Pid   = -1;
    if (MI_DEVICE_IsMmExist())
    {
        pstDevChnPriMMAHeap->s32Pid = MI_DEVICE_GetTgid();
    }
    MI_COMMON_ModuleIdToPrefixName(eModule, modulePrefixName);
    CamOsSnprintf((char *)nameBuf, sizeof(nameBuf), "%s_D%dC%dP%d_priMma", modulePrefixName, u8DevId, u16ChnId, u8Port);
    ret = MI_SYS_MMA_AllocByChn(u8MMAHeapName, nameBuf + 3, u32PrivateHeapSize, &phyAddr, NULL, 1);
    if (ret != MI_SUCCESS)
    {
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(474, "%s mma alloc size(%d) fail \n", u8MMAHeapName, u32PrivateHeapSize);
        return NULL;
    }
    pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator =
        MI_SYS_MMA_AllocatorCreate((char *)nameBuf, CamOsMemMiuToPhys(phyAddr), u32PrivateHeapSize);
    if (!pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator)
    {
        MI_SYS_Mma_Free(phyAddr);
        CamOsMemRelease(pstDevChnPriMMAHeap);
        DBG_EXIT_ERR(485, "create mma fail \n");
        return NULL;
    }

    CamOsTsemDown(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_MMA_Allocator_t, stList);
        MI_SYS_BUG_ON(498, pstMmaAllocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__);
        if (pstMmaAllocator->phyHeapBaseCpuBusAddr <= CamOsMemMiuToPhys(phyAddr)
            && pstMmaAllocator->phyHeapBaseCpuBusAddr + pstMmaAllocator->vLength >= CamOsMemMiuToPhys(phyAddr) + u32PrivateHeapSize)
        {
            CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stList, &pstMmaAllocator->stChildrenList);
            break;
        }
    }
    CamOsTsemUp(&g_stMiSysModRefDbgParam.pstMmaListSemlock);
    return pstDevChnPriMMAHeap;
}

MI_S32 MI_SYS_MMA_ConfigChnPortBufPrivateHeap(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8Port, MI_U8 *u8MMAHeapName,
                                              MI_U32 u32PrivateHeapSize)
{
    MI_SYS_IMPL_ChnPortOutputPrivateMMAHeap_t *pstDevChnPriMMAHeap;

    if ((MI_U32)eModule >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(520, "eModule:%u\n", eModule);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (u32PrivateHeapSize)
    {
        CamOsMutexLock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        pstDevChnPriMMAHeap =
            _MI_SYS_MMA_IsExistChnPortBufPrivateHeap(u8DevId, u16ChnId, u8Port, &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
        if (pstDevChnPriMMAHeap)
        {
            CamOsMutexUnlock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
            return MI_ERR_SYS_EXIST;
        }
        CamOsMutexUnlock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);

        pstDevChnPriMMAHeap =
            _MI_SYS_MMA_CreateChnPortBufPrivateHeap(eModule, u8DevId, u16ChnId, u8Port, u8MMAHeapName, u32PrivateHeapSize);
        if (!pstDevChnPriMMAHeap)
        {
            return MI_ERR_SYS_NOMEM;
        }
        _MI_SYS_MMA_ConfigOutputPort(eModule, u8DevId, u16ChnId, u8Port, &pstDevChnPriMMAHeap->pstChnPortBufBufMmaAllocator->stdAllocator, FALSE);
        CamOsMutexLock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        CAM_OS_LIST_ADD_TAIL(&pstDevChnPriMMAHeap->stListDevChnPortBufHeap, &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
        CamOsMutexUnlock(&gp_miSysModuleOutputPriMmaHeapDevListMute[eModule]);
        return MI_SUCCESS;
    }
    return _MI_SYS_MMA_FreeChnPortBufPrivateHeap(eModule, u8DevId, u16ChnId, u8Port, &g_miSysModuleOutputPriMmaHeapDevList[eModule]);
}

MI_S32 MI_SYS_MMA_ConfigPrivatePool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf, MI_U32 u32Caller)
{
    MI_ModuleId_e eModule;
    MI_U8         u8DevId;
    MI_S16        s16ChnId;
    MI_U8         u8Port;
    MI_U32        u32PrivateHeapSize = 0;
    MI_U8 *       pu8MMAHeapName;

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
        DBG_INFO(712, "eModule = %d u8DevId = %d s16ChnId = %d  u8Port = %d u8MMAHeapName = %s  u32PrivateHeapSize = %d\n",
                 eModule, u8DevId, s16ChnId, u8Port, pu8MMAHeapName, u32PrivateHeapSize);
        if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        return MI_SYS_MMA_ConfigChnPortBufPrivateHeap(eModule, u8DevId, s16ChnId, u8Port, pu8MMAHeapName,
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
            DBG_WRN(734,
                    "mod%d dev%d ringpool's RingLine = %d, please ensure that MaxHeight - RingLine >= 2 in one ring scene.",
                    eModule, u8DevId, u16RingLine);
        }
        return MI_SYS_MMA_ConfigModDevRingPrivateHeap(eModule, u8DevId, pu8MMAHeapName,
                                                      pstGlobalPrivPoolConf->bCreate, u16MaxWidth, u16MaxHeight,
                                                      u16RingLine);
    }
    else
    {
        DBG_ERR(744, "\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    DBG_INFO(747, "eModule = %d u8DevId = %d s16ChnId = %d  u8MMAHeapName = %s  u32PrivateHeapSize = %d\n", eModule, u8DevId, s16ChnId,
             pu8MMAHeapName, u32PrivateHeapSize);
    if (pstGlobalPrivPoolConf->bCreate && !u32PrivateHeapSize)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SYS_MMA_ConfigDevChnPrivateHeap(eModule, u8DevId, s16ChnId, pu8MMAHeapName, u32PrivateHeapSize);
}

MI_S32 MI_SYS_MMA_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *u8MmaName,
                                         MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                         mi_sys_AllocInfo_t *pstAllocInfo)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFind                   = FALSE;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap     = NULL;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstTmpDevChnPrivMMAHeap = NULL;
    MI_ModuleId_e                  eModule;
    MI_U32                         u8DevId;
    MI_VIRTx2                      v2BufInfo;
    MI_S32                         ret = MI_SUCCESS;
    unsigned long                  offsetInHeap;
    MI_SYS_IMPL_ModDev_t *              pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    if (!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__ || pstModDev->eModuleId >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(772, "pstModDev is NULL, or the magic number of pstModDev is wrong\n");
        return MI_ERR_SYS_FAILED;
    }
    if (u32blkSize > (MI_U32)-g_stMiSysModParam.u32MemAllocAlignSize)
    {
        DBG_ERR(772, "illegal size %u\n", u32blkSize);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u8DevId  = pstModDev->u8DevId;
    eModule  = pstModDev->eModuleId;
    if (u8MmaName)
    {
        eModule = E_MI_MODULE_ID_SYS;
    }

    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstTmpDevChnPrivMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
        if (pstTmpDevChnPrivMMAHeap->ePrivatePoolType != E_MI_SYS_PER_CHN_PRIVATE_POOL
            && pstTmpDevChnPrivMMAHeap->ePrivatePoolType != E_MI_SYS_PER_DEV_PRIVATE_POOL)
        {
            continue;
        }
        if (!u8MmaName)
        {
            if (pstTmpDevChnPrivMMAHeap->u8DevId == u8DevId && pstTmpDevChnPrivMMAHeap->s16ChnId == s16ChnId)
            {
                bFind               = TRUE;
                pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
                break;
            }
            else if (pstTmpDevChnPrivMMAHeap->u8DevId == u8DevId && pstTmpDevChnPrivMMAHeap->s16ChnId == -1)
            {
                bFind               = TRUE;
                pstDevChnPriMMAHeap = pstTmpDevChnPrivMMAHeap;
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
        MI_SYS_IMPL_BufFieldInfo_t stBufFieldInfo;
        MI_VIRTx2 *                pPtr = (MI_VIRTx2 *)&stBufFieldInfo;

        stBufFieldInfo.mMagicNum = __MI_SYS_BUFINFO_MAGIC_NUM__;
        stBufFieldInfo.bChnBuf   = s16ChnId != -1;
        stBufFieldInfo.mChnId    = s16ChnId == -1 ? 0 : s16ChnId;
        stBufFieldInfo.mModDev   = (MI_VIRT)pstModDev;
        v2BufInfo                = *pPtr;
    }
    u32blkSize = (u32blkSize + g_stMiSysModParam.u32MemAllocAlignSize - 1) / g_stMiSysModParam.u32MemAllocAlignSize
                 * g_stMiSysModParam.u32MemAllocAlignSize;
    if (bFind)
    {
        mi_sys_AllocInfo_t stAllocInfo = {0};

        stAllocInfo.u32Align                              = pstDevChnPriMMAHeap->stPrivHeapChunkMgr.u32BaseAlign;
        pstDevChnPriMMAHeap->stPrivHeapChunkMgr.v2Private = v2BufInfo;
        ret = MI_SYS_CHUNK_Alloc(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr, u32blkSize, &offsetInHeap,
                                 (char *)u8BufName, pstAllocInfo && pstAllocInfo->u32Align ? pstAllocInfo : &stAllocInfo);
        if (ret != MI_SUCCESS)
        {
            DBG_ERR(840, "moudle %d, dev%d Chn%d, private heap doesn't have enough space for bufname %s, size %u!!\n", pstModDev->eModuleId,
                u8DevId, s16ChnId, u8BufName, u32blkSize);
        }
        else
        {
            *phyAddr = pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + offsetInHeap;
            if (pstModDev->u16DevChnNum || pstModDev->eModuleId == E_MI_MODULE_ID_SYS)
            {
                MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;

                pstHandleData = (MI_SYS_IMPL_BufHandleIdrData_t *)CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
                if (!pstHandleData)
                {
                    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
                    MI_SYS_MMA_PrivateDevChnHeapFree(miSysDrvHandle, *phyAddr);
                    return MI_ERR_SYS_NOMEM;
                }
                CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_IMPL_BufHandleIdrData_t));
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
                    pstHandleData->s32Pid = CamOsThreadGetPID();
                    if (pstHandleData->s32Pid == -1)
                    {
                        pstHandleData->s32Pid = pstModDev->astDevChn[s16ChnId].s32Pid;
                    }
                }
                CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
                CAM_OS_LIST_ADD(&pstHandleData->stList, &pstDevChnPriMMAHeap->stListOfAllocBuffinfo);
                CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
            }
            CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
            return ret;
        }
    }
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SYS_MMA_AllocByChn(u8MmaName, u8BufName, u32blkSize, phyAddr, pstAllocInfo, v2BufInfo);
}

MI_S32 MI_SYS_MMA_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_U8 *u8MmaName,
                                          MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                                          mi_sys_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);

    if (!pstModDev || s16ChnId < -1 || (s16ChnId != -1 && s16ChnId >= pstModDev->u16DevChnNum))
    {
        DBG_ERR(893, "invalid mod:%d dev:%d chn:%d\n", eModule, u8DevId, s16ChnId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(896, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_MMA_PrivateDevChnHeapAlloc(pstModDev, s16ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr,
                                             pstAllocInfo);
}

MI_S32 MI_SYS_MMA_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY phyAddr)
{
    struct CamOsListHead_t *       pos;
    MI_BOOL                        bFind               = FALSE;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_IMPL_BufHandleIdrData_t *    pstHandleData, *pstHandleDataTmp;
    MI_ModuleId_e                  eModule;
    MI_SYS_IMPL_ModDev_t *              pstModDev = (MI_SYS_IMPL_ModDev_t *)miSysDrvHandle;

    if (!pstModDev || pstModDev->eModuleId >= E_MI_MODULE_ID_MAX)
    {
        DBG_ERR(913, "invalid pstModDev\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(916, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    eModule = pstModDev->eModuleId;
    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
        if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
            && phyAddr < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->stPrivHeapChunkMgr.vLength)
        {
            bFind = TRUE;
            break;
        }
    }
    if (!bFind)
    {
        CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
        eModule = E_MI_MODULE_ID_SYS;
        CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
        CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[eModule])
        {
            pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
            if (phyAddr >= pstDevChnPriMMAHeap->u64DevPrivHeapBasePA
                && phyAddr
                       < pstDevChnPriMMAHeap->u64DevPrivHeapBasePA + pstDevChnPriMMAHeap->stPrivHeapChunkMgr.vLength)
            {
                bFind = TRUE;
                break;
            }
        }
    }
    if (!bFind)
    {
        CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
        return MI_SYS_Mma_Free(phyAddr);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &pstDevChnPriMMAHeap->stListOfAllocBuffinfo, stList)
    {
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC
            && pstHandleData->phyAddr == phyAddr)
        {
            CAM_OS_LIST_DEL(&pstHandleData->stList);
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
    MI_SYS_CHUNK_Free(&pstDevChnPriMMAHeap->stPrivHeapChunkMgr,
                      phyAddr - pstDevChnPriMMAHeap->u64DevPrivHeapBasePA);
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[eModule]);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_MMA_PrivateDevChnHeapFree2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S16 s16ChnId, MI_PHY phyAddr)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = MI_SYS_IMPL_GetModDevInfoById(eModule, u8DevId);

    if (!pstModDev)
    {
        DBG_ERR(980, "invalid mod:%d dev:%d\n", eModule, u8DevId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(983, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return MI_SYS_MMA_PrivateDevChnHeapFree(pstModDev, phyAddr);
}

MI_S32 MI_SYS_MMA_AllocByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr,
                             mi_sys_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private)
{
    mi_sys_BufferAllocation_t *  tmp;
    MI_SYS_BufConf_t             pstBufConfig;
    char *                       strtoken            = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    if (u32blkSize <= 0)
    {
        DBG_ERR(998, "error:u32blkSize <= 0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_BUG_ON(1001, !phyAddr);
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

    if ((MI_VIRT)v2Private != MI_SYS_MMA_CALLER_USER)
    {
        tmp = MI_SYS_MMA_AllocFromMmaAllocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                                &stFrameBufExtraConf, pstAllocInfo, v2Private);
    }
    else
    {
        tmp = MI_SYS_MMA_AllocFromMmaAllocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                                &stFrameBufExtraConf, pstAllocInfo, 0);
    }
    DBG_INFO(1050, "\n");
    if (tmp)
    {
        MI_SYS_BUG_ON(1053, tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW);
        MI_SYS_BUG_ON(1054, CamOsAtomicRead(&tmp->stRefCnt) != 0);
        if (v2Private > 1)
        {
            MI_VIRTx2                  v2BufInfo = 0;
            MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;

            if ((MI_VIRT)v2Private != MI_SYS_MMA_CALLER_USER)
            {
                v2BufInfo = v2Private;
            }
            pstHandleData = (MI_SYS_IMPL_BufHandleIdrData_t *)CamOsMemCacheAlloc(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep);
            if (!pstHandleData)
            {
                tmp->stOps.OnRelease(tmp);
                return MI_ERR_SYS_NOMEM;
            }
            CamOsMemset(pstHandleData, 0, sizeof(MI_SYS_IMPL_BufHandleIdrData_t));
            pstHandleData->eBufType  = E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC;
            pstHandleData->v2BufInfo = v2BufInfo;
            pstHandleData->phyAddr   = tmp->stBufInfo.stRawData.phyAddr;
            pstHandleData->s32Pid    = -1;
            if (v2BufInfo)
            {
                MI_BOOL bChnBuf;

                MI_SYS_BUG_ON(1079, ((MI_SYS_IMPL_BufFieldInfo_t *)&v2BufInfo)->mMagicNum != __MI_SYS_BUFINFO_MAGIC_NUM__);
                bChnBuf = ((MI_SYS_IMPL_BufFieldInfo_t *)&v2BufInfo)->bChnBuf;
                if (bChnBuf)
                {
                    if (MI_DEVICE_IsMmExist())
                    {
                        pstHandleData->s32Pid = MI_DEVICE_GetTgid();
                    }
                    else
                    {
                        MI_SYS_IMPL_DevChn_t *pstDevChn = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);

                        if (pstDevChn)
                        {
                            pstHandleData->s32Pid = pstDevChn->s32Pid;
                        }
                    }
                }
                else
                {
                    pstHandleData->s32Pid = CamOsThreadGetPID();
                }
            }
            else
            {
                pstHandleData->s32Pid = CamOsThreadGetPID();
            }
            CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
            CAM_OS_LIST_ADD(&pstHandleData->stList, &g_miSysUserGetbufInfoList);
            CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);
        }
        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
        return MI_SUCCESS;
    }
    DBG_ERR(1120, "fail\n");
    return MI_ERR_SYS_NOMEM;
}

MI_S32 MI_SYS_Mma_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    return MI_SYS_MMA_AllocByChn(u8MMAHeapName, u8BufName, u32blkSize, phyAddr, NULL, 0);
}

MI_S32 MI_SYS_Mma_Free(MI_PHY phyAddr)
{
    mi_sys_BufferAllocation_t *tmp;
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData, *pstHandleDataTmp;

    CamOsMutexLock(&gp_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &g_miSysUserGetbufInfoList, stList)
    {
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC && pstHandleData->phyAddr == phyAddr)
        {
            CAM_OS_LIST_DEL(&pstHandleData->stList);
            CamOsMemCacheFree(&g_stMiSysModRefDbgParam.pstMiSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
    CamOsMutexUnlock(&gp_miSysUserGetbufInfoListMute);

    tmp = MI_SYS_MMA_FindAllocationByPa(phyAddr);
    if (tmp)
    {
        if (CamOsAtomicRead(&tmp->stRefCnt) != 0)
        {
            DBG_ERR(1148, "phyAddr=0x%llx is in use\n", phyAddr);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        MI_SYS_BUG_ON(1149, !tmp->stOps.OnRelease);
        tmp->stOps.OnRelease(tmp);
        return MI_SUCCESS;
    }
    DBG_ERR(1155, "find_allocation_by_pa fail phyAddr=0x%llx\n", phyAddr);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_MMA_AllocSubHeap(MI_SYS_IMPL_ModDev_t *pstModDev, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize,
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

        if (pstModDev->eModuleId == E_MI_MODULE_ID_VENC || pstModDev->eModuleId == E_MI_MODULE_ID_VDEC)
        {
            if (CamOsStrncmp((char *)pu8MmaHeapName, "mma_heap_vdec", CamOsStrlen("mma_heap_vdec")))
            {
                CamOsStrncpy((char *)pu8MmaHeapName, "mma_heap_codec", u32MmaHeapNameSize);
            }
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
            MI_SYS_BUG(1187);
        }
        CamOsMemset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_DEV_PRIVATE_POOL;
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.eModule          = E_MI_MODULE_ID_SYS;
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32Devid         = 0;
        if (u32MmaSize == -1)
        {
            stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = 0;
            stGlobalPrivPoolConf.bCreate                                            = FALSE;
        }
        else
        {
            stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = u32MmaSize;
            stGlobalPrivPoolConf.bCreate                                            = TRUE;
        }
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName[0] = '#';
        if (CamOsStrlen((char *)pu8MmaHeapName) < 32)
        {
            CamOsStrcat((char *)stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, (char *)pu8MmaHeapName);
        }
        else
        {
            DBG_ERR(1213, "the pu8MmaHeapName length is %d > 32\n", CamOsStrlen((char *)pu8MmaHeapName));
            return MI_ERR_SYS_FAILED;
        }
        s32Ret = MI_SYS_MMA_ConfigPrivatePool(&stGlobalPrivPoolConf, 0);
        if (s32Ret == MI_ERR_SYS_EXIST)
        {
            s32Ret = MI_SUCCESS;
        }
    }
    return s32Ret;
}

MI_BOOL MI_SYS_MMA_PhyAddrIsInMmaHeapRange(MI_PHY phyAddr, MI_U32 u32Size)
{
    int    i;
    MI_PHY begCpuBusAddr;
    MI_PHY endCpuBusAddr;
    MI_PHY cpuBusAddr = CamOsMemMiuToPhys(phyAddr);

    MI_SYS_BUG_ON(1233, !u32Size || !cpuBusAddr);
    MI_SYS_BUG_ON(1235, sgs_driver_boot_mma_buffer_num > MAX_MMA_AREAS);
    begCpuBusAddr = cpuBusAddr;
    endCpuBusAddr = cpuBusAddr + u32Size;
    for (i = 0; i < sgs_driver_boot_mma_buffer_num; i++)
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
    DBG_INFO(1257, "No found cpuBusAddr = %llx, end_cpu_bus_addr = %llx\n", begCpuBusAddr, endCpuBusAddr);
    for (i = 0; i < sgs_driver_boot_mma_buffer_num; i++)
    {
        DBG_INFO(1261, "mma_config[%d].reserved_start = %llx, reserved_end = %llx\n", i, mma_config[i].reserved_start,
                 mma_config[i].reserved_start + mma_config[i].size);
    }
    return FALSE;
}
