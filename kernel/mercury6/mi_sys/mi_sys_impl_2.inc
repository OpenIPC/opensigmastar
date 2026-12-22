#ifndef MI_SYS_DBG_ON
#define MI_SYS_DBG_ON(lvl) (MI_DEVICE_GetDebugLevel() >= (lvl) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) || MI_DEVICE_IsDebugFileMatch(__BASE_FILE__))
#endif
#ifndef DBG_ERR_L
#define DBG_ERR_L(line, fmt, args...) do { if (MI_SYS_DBG_ON(MI_DBG_ERR)) MI_SYS_LOG_IMPL_PrintLog("\x1b[1;31m[MI ERR ]: %s[%d]: " fmt "\x1b[0m", __FUNCTION__, line, ##args); } while (0)
#endif
#ifndef DBG_WRN_L
#define DBG_WRN_L(line, fmt, args...) do { if (MI_SYS_DBG_ON(MI_DBG_WRN)) MI_SYS_LOG_IMPL_PrintLog("\x1b[1;33m[MI WRN ]: %s[%d]: " fmt "\x1b[0m", __FUNCTION__, line, ##args); } while (0)
#endif
#ifndef DBG_ENTER_L
#define DBG_ENTER_L(line) do { if (MI_SYS_DBG_ON(MI_DBG_API)) MI_SYS_LOG_IMPL_PrintLog("\x1b[1;36m>>>%s[%d] \n\x1b[0m", __FUNCTION__, line); } while (0)
#endif
#ifndef DBG_EXIT_OK_L
#define DBG_EXIT_OK_L(line) do { if (MI_SYS_DBG_ON(MI_DBG_API)) MI_SYS_LOG_IMPL_PrintLog("\x1b[1;36m<<<%s[%d] \n\x1b[0m", __FUNCTION__, line); } while (0)
#endif
#ifndef DBG_KMSG_L
#define DBG_KMSG_L(line, fmt, args...) do { if (MI_SYS_DBG_ON(MI_DBG_KMSG)) MI_SYS_LOG_IMPL_PrintLog("\x1b[1;32m[MI INFO]: %s[%d]: " fmt "\x1b[0m", __FUNCTION__, line, ##args); } while (0)
#endif
#ifndef DBG_INFO_L
#define DBG_INFO_L(line, fmt, args...) do { if (MI_SYS_DBG_ON(MI_DBG_INFO)) MI_SYS_LOG_IMPL_PrintLog("\x1b[1;32m[MI INFO]:%s[%d]: " fmt "\x1b[0m", __FUNCTION__, line, ##args); } while (0)
#endif
#ifndef MI_SYS_BUG_L
#define MI_SYS_BUG_L(line) MI_SYS_BUG_ON_L(1, line)
#endif
#ifndef __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__
#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41
#endif
#ifndef __MI_SYS_DIRECTBUFTASK_MAGIC_NUM__
#define __MI_SYS_DIRECTBUFTASK_MAGIC_NUM__ 0x0454534b
#endif
#ifndef __MI_SYS_BUFINFO_MAGIC_NUM__
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e000000000000ULL
#endif
#ifndef MI_SYS_SIDEBAND_MSG_ACKED
#define MI_SYS_SIDEBAND_MSG_ACKED(msg) ((msg) & 0x1000000000000000ULL)
#endif
#ifndef MI_SYS_POISON
#define MI_SYS_POISON(line, ptr)                                       \
    do {                                                               \
        int cur_size = sizeof(*(ptr));                                 \
        long unsigned int *local_ptr = (long unsigned int *)(ptr);     \
        while (cur_size > 0) {                                         \
            *local_ptr++ = line;                                       \
            cur_size -= sizeof(long unsigned int);                     \
        }                                                              \
    } while (0)
#endif
#ifndef MI_SYS_USER_PRIVATE_MAGIC
#define MI_SYS_USER_PRIVATE_MAGIC 0x4d495f53
#endif
#ifndef MI_SYS_MAGIC_NUM
#define MI_SYS_MAGIC_NUM(u64BufInfo) ((u64BufInfo) & 0xffff000000000000ULL)
#endif
#ifndef MI_SYS_MEMCACHE_POISON_L
#define MI_SYS_MEMCACHE_POISON_L(ptr, size, line) \
    do { \
        int cur_size; \
        unsigned long *local_ptr = (unsigned long *)(ptr); \
        for (cur_size = 0; cur_size < (size); cur_size += sizeof(unsigned long)) \
            *local_ptr++ = (line); \
    } while (0)
#endif
#ifndef MI_SYS_PERF_STATIC_CALL_L
#define MI_SYS_PERF_STATIC_CALL_L(line, pstPerfChnPass, eOps, u32InfoNs, name, call) do { \
    MI_U64 u64BegTickInNs = mi_sys_get_boot_time_in_ns(); \
    MI_U32 u32DiffNs; \
    call; \
    u32DiffNs = mi_sys_get_boot_time_in_ns() - u64BegTickInNs; \
    _MI_SYS_IMPL_StaticChnPassPerf(pstPerfChnPass, eOps, u32DiffNs); \
    if (u32DiffNs >= 200000000) \
        DBG_WRN_L(line, "%s costs %dus[M%d:D%d:P%d]\n", name, u32DiffNs / 1000, \
                  (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u32DevId, \
                  (pstPerfChnPass)->pstDevPass->s32PassId); \
    else if (u32DiffNs >= (u32InfoNs)) \
        DBG_KMSG_L(line, "%s costs %dus[M%d:D%d:P%d]\n", name, u32DiffNs / 1000, \
                   (pstPerfChnPass)->pstDevPass->pstModDev->eModuleId, (pstPerfChnPass)->pstDevPass->pstModDev->u32DevId, \
                   (pstPerfChnPass)->pstDevPass->s32PassId); \
} while (0)
#endif
#ifndef MI_SYS_MEMSET_LINE_L
#define MI_SYS_MEMSET_LINE_L(ptr, line) do { \
    int cur_size = sizeof(*(ptr)); \
    unsigned long *local_ptr = (unsigned long *)(ptr); \
    while (cur_size > 0) { \
        *local_ptr++ = line; \
        cur_size -= sizeof(unsigned long); \
    } \
} while (0)
#endif
#ifndef __MI_SYS_BUFREF_MAGIC_NUM__
#define __MI_SYS_BUFREF_MAGIC_NUM__ 0x42554652
#endif

extern CamOsTsem_t g_mmaListSemlock;
extern struct CamOsListHead_t g_mmaHeapList;
extern struct MMA_BootArgs_Config mma_config[];
extern int mstar_driver_boot_mma_buffer_num;
extern struct MMA_BootArgs_Config mmap_reserved_config[];
extern int mstar_driver_boot_mmap_reserved_buffer_num;
extern MI_BOOL g_mmuMmaEnable;

static inline MI_U32 _MI_SYS_Pass_GetDirectBufSize(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_U32 u32PortId, MI_BOOL bInputPort)
{
    MI_U32 u32Size = 0;
    MI_SYS_BufConf_t *pstBufConf;

    if (bInputPort)
        pstBufConf = &pstDirectBufTask->stInputPortBufConf[u32PortId];
    else
        pstBufConf = &pstDirectBufTask->stOutputPortBufConf[u32PortId];

    MI_SYS_BUG_ON_L(!pstBufConf, 7133);

    if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        u32Size = pstBufConf->stFrameMetaCfg.u32BufSize;
    else if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FBC)
        u32Size = pstBufConf->stFbcCfg.u32BufSize;

    return u32Size;
}

static inline MI_SYS_BufInfo_t *_MI_SYS_IMPL_GetDircetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_DirectBufInfo_t *pstDirectBufInfo)
{
    MI_SYS_BufferAllocation_t *pBufAllocation;
    MI_SYS_BufRef_t *pstBufRef;
    MI_U32 u32OutputPortId = pstOutputPort->u32PortId;

    if (pstDirectBufInfo && _MI_SYS_Pass_GetDirectBufSize(&pstDirectBufInfo->stDirectBufTask, u32OutputPortId, FALSE)) {
        pBufAllocation = g_miSysPstDirectBufAllocator->ops->alloc(g_miSysPstDirectBufAllocator, "directbuf_out",
                                                                  &pstDirectBufInfo->stDirectBufTask.stOutputPortBufConf[u32OutputPortId],
                                                                  &pstOutputPort->stOutputBufExtraRequirements);
        if (pBufAllocation) {
            pstBufRef = mi_sys_create_bufref(pBufAllocation, &pstDirectBufInfo->stDirectBufTask.stOutputPortBufConf[u32OutputPortId],
                                             _MI_SYS_IMPL_OutputPortDirectBufRefRelFunc, pstOutputPort,
                                             pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
            if (pstBufRef) {
                _MI_SYS_Pass_FillDirectBufinfo(&pstBufRef->bufinfo, FALSE, &pstDirectBufInfo->stDirectBufTask, u32OutputPortId);
                CamOsAtomicIncReturn(&pstDirectBufInfo->s32DirectBufInfoRefCnt);
                return &pstBufRef->bufinfo;
            }
        }
    }
    return NULL;
}

MI_S32 MI_SYS_IMPL_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_DirectBufInfo_t *pstDirectBufInfo;
    MI_BOOL bBlock;
    MI_S32 ret;

    DBG_ENTER_L(7187);

    pstModDev = (MI_SYS_ModDev_t *)pstDirectBufTask->miSysDrvHandle;
    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 7190);
    pstChnPass = &pstModDev->astDevChn[pstDirectBufTask->u32ChnId].astChnPass[pstDirectBufTask->u32PassId];
    MI_SYS_BUG_ON_L(pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 7192);
    pstDevPass = &pstModDev->astDevPass[pstDirectBufTask->u32PassId];

    pstDirectBufInfo = CamOsMemAlloc(sizeof(MI_SYS_DirectBufInfo_t));
    if (!pstDirectBufInfo) {
        DBG_ERR_L(7198, "alloc MI_SYS_DirectBufInfo_t fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    memset(pstDirectBufInfo, 0, sizeof(MI_SYS_DirectBufInfo_t));
    pstDirectBufInfo->u32MagicNumber = __MI_SYS_DIRECTBUFTASK_MAGIC_NUM__;
    pstDirectBufInfo->pstDevPass = pstDevPass;
    memcpy(&pstDirectBufInfo->stDirectBufTask, pstDirectBufTask, sizeof(MI_SYS_DirectBufTask_t));
    if (pstDirectBufTask->u32InputPortCnt == 0)
        pstDirectBufInfo->eInputTaskStatus = E_MI_SYS_TASK_DONE;
    if (pstDirectBufTask->u32OutputPortCnt == 0)
        pstDirectBufInfo->eOutputTaskStatus = E_MI_SYS_TASK_DONE;
    CamOsAtomicSet(&pstDirectBufInfo->s32DirectBufInfoRefCnt, 0);
    if (!g_miSysPstDirectBufAllocator)
        g_miSysPstDirectBufAllocator = mi_sys_directbufwrapper_heap_allocator_create();

    CamOsMutexLock(&g_miSysDirectBufInfoListMute);
    CAM_OS_LIST_ADD(&pstDirectBufInfo->list_in_DirectInfoQueue, &mi_sys_direct_buf_info_list);
    CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);

    bBlock = s32TimeOutMs ? TRUE : FALSE;
    pstDirectBufInfo->bBlock = bBlock;

    CamOsAtomicIncReturn(&pstChnPass->atomDoDirectCnt);
    ret = MI_SYS_IMPL_InsertDirectBufinfo(pstChnPass, pstDirectBufInfo);
    if (ret != MI_SUCCESS) {
        bBlock = TRUE;
        goto Exit;
    }
    if (CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) <= 0) {
        ret = MI_ERR_SYS_FAILED;
        goto Exit;
    }

    pstChnPass->pstDevPass->bNewInputEnqueueEvent = TRUE;
    CamOsConditionWakeUpAll(&pstChnPass->pstDevPass->input_thread_waitqueue);
    CamOsConditionWakeUpAll(&pstChnPass->pstDevPass->output_thread_waitqueue);

    if (!bBlock)
        goto Exit;

    do {
        CamOsConditionTimedWait(&pstDevPass->directbuftask_waitqueue,
                                CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) == 0, 100);
    } while (CamOsAtomicRead(&pstDirectBufInfo->s32DirectBufInfoRefCnt) > 0);

    if (pstDirectBufInfo->eInputTaskStatus == E_MI_SYS_TASK_DONE
        && pstDirectBufInfo->eOutputTaskStatus == E_MI_SYS_TASK_DONE)
        ret = MI_SUCCESS;
    else
        ret = MI_ERR_SYS_FAILED;

Exit:
    if (bBlock) {
        MI_SYS_BUG_ON_L(CamOsAtomicDecReturn(&pstChnPass->atomDoDirectCnt) < 0, 7268);
        CamOsMutexLock(&g_miSysDirectBufInfoListMute);
        CAM_OS_LIST_DEL(&pstDirectBufInfo->list_in_DirectInfoQueue);
        CamOsMutexUnlock(&g_miSysDirectBufInfoListMute);
        CamOsMemRelease(pstDirectBufInfo);
    }
    return ret;
}

static MI_SYS_BufInfo_t *_MI_SYS_IMPL_GetOutputPortBuf(MI_SYS_OutputPort_t *pstOutputPort, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl)
{
    int iValidFifoCnt;
    MI_SYS_DevChn_t *pstDevChn;
    struct CamOsListHead_t *pos;
    MI_SYS_BufferAllocation_t *pBufAllocation = NULL;
    MI_SYS_BufRef_t *pstBufRef = NULL;
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_BOOL bUseGlobalSequenceNumber = FALSE;
    MI_BOOL bSideBandMsgSetted = FALSE;
    MI_U64 u64SidebandMsg = 0;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SYS_FrameData_PhySignalType ePhySignalType;
    MI_SYS_FrameSpecial_t stFrameDataInfo;
    MI_U32 u32Size;

    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    pstDevChn = pstOutputPort->pstChnPass->pstDevChn;

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    pstOutputPort->u32GetTotalCnt++;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON_L(!pstCurInputPort || pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__, 7306);
        MI_SYS_BUG_ON_L(pstCurInputPort->pstBindPeerOutputPort != pstOutputPort, 7307);
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
            || pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING) {
            bNeedAllocBuf = TRUE;
            break;
        }
        if (pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
            bUseGlobalSequenceNumber = TRUE;
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    if (!bNeedAllocBuf) {
        MI_SYS_BUG_ON_L(pstOutputPort->u32OutputPortBufCntQuota == 0, 7323);
        if (CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf) >= pstOutputPort->u32OutputPortBufCntQuota) {
            if (MI_SYS_IMPL_NeedDebugFRC(pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u32DevId,
                                         pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->s32PassId,
                                         pstOutputPort->u32PortId, 1))
                MI_SYS_IMPL_DebugBufInfo(pstOutputPort, NULL, (MI_U8 *)"Total Used Buffer >= Total Output Port Buffer Quota-->");
            return NULL;
        }
    }

    iValidFifoCnt = pstOutputPort->u32UsrFifoCount - CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
    if (iValidFifoCnt > 0) {
        if (iValidFifoCnt - (int)pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count > 0
            || !pstOutputPort->bUserFIFOBlockMode)
            bNeedAllocBuf = TRUE;
    }

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    MI_SYS_IMPL_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_APPLY);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON_L(pstCurInputPort->pstBindPeerOutputPort != pstOutputPort, 7362);
        if (MI_SYS_IMPL_RcAcceptBufAlloc(pstCurInputPort)) {
            bNeedAllocBuf = TRUE;
            if (pstCurInputPort->u64SidebandMsg) {
                if (bSideBandMsgSetted) {
                    if (u64SidebandMsg != pstCurInputPort->u64SidebandMsg)
                        u64SidebandMsg = 0;
                } else {
                    u64SidebandMsg = pstCurInputPort->u64SidebandMsg;
                    bSideBandMsgSetted = TRUE;
                }
            }
        }
        if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME || pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE) {
            _mi_sys_mergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
            pstOutputPort->bClearWholeBuf |= pstCurInputPort->bClearWholeBuf;
        }
    }

    if (!bNeedAllocBuf) {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_IMPL_StepRcBufDispatch(pstCurInputPort);
            MI_SYS_IMPL_StepRcBufAlloc(pstCurInputPort);
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

        *pbBlockedByRateCtrl = (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList)
                                || pstOutputPort->pstDevPass->u32InputPortNum) ? TRUE : FALSE;
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_IMPL_StepRcBufAlloc(pstCurInputPort);
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    *pbBlockedByRateCtrl = FALSE;

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME) {
        mi_sys_Allocator_t *pstHWRingBufCusBufAllocator;

        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        ePhySignalType = _MI_SYS_IMPL_GetFramePhySignalType(pstOutputPort, &pstHWRingBufCusBufAllocator);
        _mi_sys_setBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
        if (ePhySignalType == REALTIME_FRAME_DATA) {
            pstBufRef = mi_sys_create_realtime_bufref(pstBufConfig, _MI_SYS_IMPL_OutputPortOnBufRefRelFunc, pstOutputPort,
                                                      pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, &stBufExtraConf);
            if (!pstBufRef) {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                DBG_ERR_L(7458, "Create RealTime Meta Data Buffer Reference Faild\n");
                return NULL;
            }
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            goto GOT_BUF_REF;
        } else if (ePhySignalType == RINGBUF_FRAME_DATA) {
            if (!pstHWRingBufCusBufAllocator) {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                return NULL;
            }
            pBufAllocation = pstHWRingBufCusBufAllocator->ops->alloc(pstHWRingBufCusBufAllocator, "HWRingBuf",
                                                                     pstBufConfig, &stBufExtraConf);
            if (!pBufAllocation) {
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
                return NULL;
            }
            CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            goto GOT_BUF_ALLOCATION;
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    } else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META) {
        mi_sys_Allocator_t *pstMetaAllocator;

        pstMetaAllocator = mi_sys_get_global_meta_allocator();
        if (!pstMetaAllocator
            || !(pBufAllocation = pstMetaAllocator->ops->alloc(pstMetaAllocator, "sys-meta", pstBufConfig, &stBufExtraConf))) {
            DBG_ERR_L(7495, "Get Meta Data Buffer Faild\n");
            return NULL;
        }
    } else if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE) {
        _mi_sys_setBufClearFlag(&stBufExtraConf, pstOutputPort->bClearWholeBuf);
    }

    u32Size = ALIGN(mi_sys_buf_mgr_get_size(pstBufConfig, &pstOutputPort->stOutputBufExtraRequirements, &stFrameDataInfo), 4096);
    if (bEnableMmuPool && g_mmuMmaEnable && pstOutputPort->pstOutputBufAllocator) {
        mi_sys_mma_allocator_t *pst_mma_allocator = CAM_OS_CONTAINER_OF(pstOutputPort->pstOutputBufAllocator, mi_sys_mma_allocator_t, stdAllocator);

        if (pstOutputPort->u32OutputPortBufCntQuota * u32Size != pst_mma_allocator->length) {
            MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

            memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
            memset(&stFrameDataInfo, 0, sizeof(stFrameDataInfo));
            stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL;
            stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.eModule =
                pstOutputPort->pstDevPass->pstModDev->eModuleId;
            stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Devid =
                pstOutputPort->pstDevPass->pstModDev->u32DevId;
            stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Channel =
                pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
            stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Port = pstOutputPort->u32PortId;
            MI_SYS_IMPL_ConfigPrivateMMAPool(&stGlobalPrivPoolConf, 0);
            pstOutputPort->pstOutputBufAllocator = NULL;
        }
    }
    if (bEnableMmuPool && g_mmuMmaEnable && !pstOutputPort->pstOutputBufAllocator) {
        MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

        memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.bCreate = TRUE;
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.eModule =
            pstOutputPort->pstDevPass->pstModDev->eModuleId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Devid =
            pstOutputPort->pstDevPass->pstModDev->u32DevId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Channel =
            pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32Port = pstOutputPort->u32PortId;
        stGlobalPrivPoolConf.uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize =
            pstOutputPort->u32OutputPortBufCntQuota * u32Size;
        MI_SYS_IMPL_ConfigPrivateMMAPool(&stGlobalPrivPoolConf, 0);
    }

    if (pstOutputPort->pstOutputBufAllocator) {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        pstOutputPort->pstOutputBufAllocator->u64Private =
            __MI_SYS_BUFINFO_MAGIC_NUM__ | ((MI_U64)(unsigned long)pstOutputPort->pstDevPass->pstModDev << 16)
            | (MI_U64)(0x8000 | (pstOutputPort->pstChnPass->pstDevChn->u32ChannelId << 9));
        pBufAllocation = pstOutputPort->pstOutputBufAllocator->ops->alloc(pstOutputPort->pstOutputBufAllocator,
                                                                          (char *)pstOutputPort->u8PortBufName,
                                                                          pstBufConfig, &stBufExtraConf);
        if (!pBufAllocation)
            return NULL;
    }

    if (pstOutputPort->pstCusBufAllocator) {
        if (pBufAllocation)
            pBufAllocation->ops.OnRelease(pBufAllocation);
        pstOutputPort->pstCusBufAllocator->u64Private =
            __MI_SYS_BUFINFO_MAGIC_NUM__ | ((MI_U64)(unsigned long)pstOutputPort->pstDevPass->pstModDev << 16)
            | (MI_U64)(0x8000 | (pstOutputPort->pstChnPass->pstDevChn->u32ChannelId << 9));
        pBufAllocation = pstOutputPort->pstCusBufAllocator->ops->alloc(pstOutputPort->pstCusBufAllocator,
                                                                       (char *)pstOutputPort->u8PortBufName,
                                                                       pstBufConfig, &stBufExtraConf);
        if (!pBufAllocation)
            return NULL;
    }

    if (pBufAllocation) {
GOT_BUF_ALLOCATION:
        pstBufRef = mi_sys_create_bufref(pBufAllocation, pstBufConfig, _MI_SYS_IMPL_OutputPortOnBufRefRelFunc, pstOutputPort,
                                         pstOutputPort->pstChnPass->pstDevChn->u32ChannelId);
        if (!pstBufRef) {
            pBufAllocation->ops.OnRelease(pBufAllocation);
            DBG_ERR_L(7607, "Create BufRef Error in %s\n", __FUNCTION__);
            return NULL;
        }
    } else {
        pstBufRef = _MI_SYS_IMPL_AllocBufDefaultPolicy(pstDevChn, pstBufConfig, &stBufExtraConf,
                                                       _MI_SYS_IMPL_OutputPortOnBufRefRelFunc, pstOutputPort,
                                                       pstOutputPort->u8PortBufName);
    }

    if (pstBufRef) {
GOT_BUF_REF:
        MI_SYS_IMPL_CalcOutputPortFrameRate(pstOutputPort, E_MI_SYS_FRC_OBTAIN);
        if (pstBufRef->pstBufAllocation) {
            pstBufRef->pstBufAllocation->private1 = pstBufRef->pstBufAllocation->ops.OnRelease;
            pstBufRef->pstBufAllocation->private2 = pstOutputPort;
            pstBufRef->pstBufAllocation->ops.OnRelease = _MI_SYS_IMPL_Ouputport_wrapper_allocation_on_release;
            CamOsAtomicIncReturn(&pstOutputPort->totalOutputPortInUsedBuf);

            if (pstBufConfig->u32Flags & MI_SYS_MAP_VA)
                mi_sys_buf_map_kern_va(pstBufRef->pstBufAllocation, &pstBufRef->bufinfo, FALSE);

            MI_SYS_BUG_ON_L(CamOsAtomicRead(&pstBufRef->pstBufAllocation->ref_cnt) != 1, 7637);
        }

        MI_SYS_BUG_ON_L(MI_SYS_SIDEBAND_MSG_ACKED(u64SidebandMsg), 7640);
        pstBufRef->bufinfo.u64SidebandMsg = u64SidebandMsg;
        pstBufRef->u32ExtFlag = pstBufConfig->u32Flags;
        pstBufRef->u32ChannelId = pstDevChn->u32ChannelId;
        if (!bUseGlobalSequenceNumber) {
            pstBufRef->bufinfo.u32SequenceNumber = pstOutputPort->u32SequenceNumber;
            pstOutputPort->u32SequenceNumber = (pstOutputPort->u32SequenceNumber + 1) % 0xFFFFFFFF;
        } else {
            pstBufRef->bufinfo.u32SequenceNumber =
                pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId];
            pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId]++;
            if (pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId] == 0xFFFFFFFF)
                pstOutputPort->pstDevPass->pu32OutputPortsSequenceNumber[pstOutputPort->u32PortId] = 0;
        }
        return &pstBufRef->bufinfo;
    }

    CamOsPrintf(KERN_WARNING "Get Buffer Faild, modId=%d, devId=%d, chnId=%d, portId=%d\n",
                pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u32DevId, pstDevChn->u32ChannelId,
                pstOutputPort->u32PortId);
    return NULL;
}

inline MI_S32 MI_SYS_IMPL_ExchangeBufInfo(MI_SYS_EXCHANGE_BUFINFO_TYPE_e eBufInfoType, MI_U64 u64Data, MI_U64 u64Private)
{
    MI_SYS_BufferAllocation_t *tmp;

    if (eBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY) {
        MI_PHY phyAddr = u64Data;

        tmp = mi_sys_mma_find_allocation_by_pa(phyAddr);
        if (!tmp) {
            DBG_ERR_L(7689, "find_allocation_by_pa fail phyAddr=0x%llx\n", phyAddr);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        mi_sys_mma_exchange_bufinfo(tmp, u64Private);
    } else if (eBufInfoType == E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE) {
        struct CamOsListHead_t *pos, *q;
        struct CamOsListHead_t *tmp_pos, *tmp_q;
        mi_sys_mma_allocator_t *pst_mma_allocator, *pst_mma_children_alloctor;

        CamOsTsemDown(&g_mmaListSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList) {
            pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
            MI_SYS_BUG_ON_L(pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__, 7700);
            mi_sys_exchange_bufinfo_chunk(&pst_mma_allocator->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE,
                                          (void *)(unsigned long)u64Data);
            CAM_OS_LIST_FOR_EACH_SAFE(tmp_pos, tmp_q, &pst_mma_allocator->children_list) {
                pst_mma_children_alloctor = CAM_OS_LIST_ENTRY(tmp_pos, mi_sys_mma_allocator_t, list);
                MI_SYS_BUG_ON_L(pst_mma_children_alloctor->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__, 7705);
                mi_sys_exchange_bufinfo_chunk(&pst_mma_children_alloctor->chunk_mgr, E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE,
                                              (void *)(unsigned long)u64Data);
            }
        }
        CamOsTsemUp(&g_mmaListSemlock);
    }
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_CheckSramFlagDone(MI_SYS_ModDev_t *pstMoveDev)
{
    CamOsTsemDown(&g_miSysGlobalSramInfo);
    if (!pstMoveDev->stDevSramInfo.pstShareSramDev) {
        if (pstMoveDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_NONE) {
            CamOsTsemUp(&g_miSysGlobalSramInfo);
            return TRUE;
        }
    } else {
        MI_SYS_ModDev_t *pstShareSramDev = pstMoveDev->stDevSramInfo.pstShareSramDev;

        if (pstShareSramDev->stDevSramInfo.phySramAddr == pstMoveDev->stDevSramInfo.phySramAddr
            && pstShareSramDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_NONE
            && pstMoveDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_NONE) {
            CamOsTsemUp(&g_miSysGlobalSramInfo);
            return TRUE;
        } else if (pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr == pstMoveDev->stDevSramInfo.phySramAddr
                   && pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus == E_MI_SYS_SRAM_NONE
                   && pstMoveDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_NONE) {
            CamOsTsemUp(&g_miSysGlobalSramInfo);
            return TRUE;
        }
    }
    CamOsTsemUp(&g_miSysGlobalSramInfo);
    return FALSE;
}

inline MI_S32 MI_SYS_FreeSramBuf(MI_SYS_ModDev_t *pCurModDev)
{
    if (pCurModDev->stDevSramInfo.u32SramSize != 0 && pCurModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1
        && pCurModDev->astModuleDevOps.onConfigSramBuf) {
        CamOsTsemDown(&g_miSysGlobalSramInfo);
        if (((pCurModDev->eModuleId == E_MI_MODULE_ID_VENC && pCurModDev->u32DevId == 0)
             || pCurModDev->eModuleId == E_MI_MODULE_ID_VDEC)
            && pCurModDev->stDevSramInfo.pstShareSramDev) {
            MI_U64 u64BufInfo = __MI_SYS_BUFINFO_MAGIC_NUM__
                                | ((MI_U64)(unsigned long)pCurModDev->stDevSramInfo.pstShareSramDev << 16);

            pCurModDev->stDevSramInfo.pstShareSramDev->stDevSramInfo.bIsAllocDev = TRUE;
            pCurModDev->stDevSramInfo.pstShareSramDev->stDevSramInfo.pstShareSramDev = NULL;
            MI_SYS_IMPL_ExchangeBufInfo(E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY, pCurModDev->stDevSramInfo.phySramAddr, u64BufInfo);
        } else if (pCurModDev->stDevSramInfo.bIsAllocDev) {
            MI_SYS_IMPL_MmaFree(pCurModDev->stDevSramInfo.phySramAddr);
            pCurModDev->stDevSramInfo.phySramAddr = (MI_PHY)-1;
            pCurModDev->stDevSramInfo.u32SramSize = 0;
            pCurModDev->stDevSramInfo.bIsAllocDev = FALSE;
            pCurModDev->stDevSramInfo.pstShareSramDev = NULL;
        }
        CamOsTsemUp(&g_miSysGlobalSramInfo);
    }
    return MI_SUCCESS;
}

MI_S32 _MI_SYS_SyncShareSram(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_BOOL *pbUseShareBuf)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pCurModDev->stDevSramInfo.u32SramSize == 0 || pCurModDev->stDevSramInfo.phySramAddr == (MI_PHY)-1) {
        if (pCurModDev->eModuleId == E_MI_MODULE_ID_VENC && pCurModDev->u32DevId == 0) {
            CamOsTsemDown(&mi_sys_global_dev_list_semlock);
            CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list) {
                pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
                if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC
                    && pstModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1
                    && pstModDev->stDevSramInfo.eSram == E_MI_SYS_SRAM) {
                    CamOsTsemDown(&g_miSysGlobalSramInfo);
                    pstModDev->stDevSramInfo.pstShareSramDev = pCurModDev;
                    if (pstModDev->stDevSramInfo.u32SramSize >= u32RamSize) {
                        pCurModDev->stDevSramInfo.bIsAllocDev = FALSE;
                        pCurModDev->stDevSramInfo.eSram = pstModDev->stDevSramInfo.eSram;
                        pCurModDev->stDevSramInfo.phySramAddr = pstModDev->stDevSramInfo.phySramAddr;
                        pCurModDev->stDevSramInfo.u32SramSize = pstModDev->stDevSramInfo.u32SramSize;
                        pCurModDev->stDevSramInfo.bAllowPreemptionSram = pstModDev->stDevSramInfo.bAllowPreemptionSram;
                        pCurModDev->stDevSramInfo.pstShareSramDev = pstModDev;
                        *pbUseShareBuf = TRUE;
                    } else {
                        s32Ret = MI_ERR_SYS_FAILED;
                    }
                    CamOsTsemUp(&g_miSysGlobalSramInfo);
                    break;
                }
            }
            CamOsTsemUp(&mi_sys_global_dev_list_semlock);
        } else if (pCurModDev->eModuleId == E_MI_MODULE_ID_VDEC) {
            CamOsTsemDown(&mi_sys_global_dev_list_semlock);
            CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list) {
                pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
                if (pstModDev->eModuleId == E_MI_MODULE_ID_VENC && pstModDev->u32DevId == 0
                    && pstModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1
                    && pstModDev->stDevSramInfo.eSram == E_MI_SYS_SRAM) {
                    CamOsTsemDown(&g_miSysGlobalSramInfo);
                    pstModDev->stDevSramInfo.pstShareSramDev = pCurModDev;
                    if (pstModDev->stDevSramInfo.u32SramSize >= u32RamSize) {
                        pCurModDev->stDevSramInfo.bIsAllocDev = FALSE;
                        pCurModDev->stDevSramInfo.eSram = pstModDev->stDevSramInfo.eSram;
                        pCurModDev->stDevSramInfo.phySramAddr = pstModDev->stDevSramInfo.phySramAddr;
                        pCurModDev->stDevSramInfo.u32SramSize = pstModDev->stDevSramInfo.u32SramSize;
                        pCurModDev->stDevSramInfo.bAllowPreemptionSram = pstModDev->stDevSramInfo.bAllowPreemptionSram;
                        pCurModDev->stDevSramInfo.pstShareSramDev = pstModDev;
                        *pbUseShareBuf = TRUE;
                    } else {
                        s32Ret = MI_ERR_SYS_FAILED;
                    }
                    CamOsTsemUp(&g_miSysGlobalSramInfo);
                    break;
                }
            }
            CamOsTsemUp(&mi_sys_global_dev_list_semlock);
        }
    } else if ((pCurModDev->eModuleId == E_MI_MODULE_ID_VENC && pCurModDev->u32DevId == 0)
               || pCurModDev->eModuleId == E_MI_MODULE_ID_VDEC) {
        CamOsTsemDown(&g_miSysGlobalSramInfo);
        if (!pCurModDev->stDevSramInfo.bIsAllocDev && pCurModDev->stDevSramInfo.pstShareSramDev) {
            MI_SYS_ModDev_t *pstShareSramDev = pCurModDev->stDevSramInfo.pstShareSramDev;

            if (pCurModDev->stDevSramInfo.eSram != pstShareSramDev->stDevSramInfo.eSram
                || pCurModDev->stDevSramInfo.phySramAddr != pstShareSramDev->stDevSramInfo.phySramAddr
                || pCurModDev->stDevSramInfo.u32SramSize != pstShareSramDev->stDevSramInfo.u32SramSize) {
                pCurModDev->stDevSramInfo.eSram = pstShareSramDev->stDevSramInfo.eSram;
                pCurModDev->stDevSramInfo.phySramAddr = pstShareSramDev->stDevSramInfo.phySramAddr;
                pCurModDev->stDevSramInfo.u32SramSize = pstShareSramDev->stDevSramInfo.u32SramSize;
                pCurModDev->stDevSramInfo.bAllowPreemptionSram = pstShareSramDev->stDevSramInfo.bAllowPreemptionSram;
            }
        }
        CamOsTsemUp(&g_miSysGlobalSramInfo);
    }
    return s32Ret;
}

void _MI_SYS_GetShareDevSramsize(MI_SYS_ModDev_t *pCurModDev, MI_U32 *pu32ShareDevNeedSize)
{
    MI_U32 u32ShareDevNeedSize = 0;
    MI_BOOL bNeedSram = FALSE, bUsePreDevBuf = FALSE;

    if ((pCurModDev->eModuleId == E_MI_MODULE_ID_VENC && pCurModDev->u32DevId == 0)
        || pCurModDev->eModuleId == E_MI_MODULE_ID_VDEC) {
        CamOsTsemDown(&g_miSysGlobalSramInfo);
        if (pCurModDev->stDevSramInfo.pstShareSramDev
            && pCurModDev->stDevSramInfo.pstShareSramDev->astModuleDevOps.onConfigSramBuf) {
            pCurModDev->stDevSramInfo.pstShareSramDev->astModuleDevOps.onConfigSramBuf(
                pCurModDev->stDevSramInfo.pstShareSramDev, pCurModDev->stDevSramInfo.pstShareSramDev->u32DevId,
                &bNeedSram, &u32ShareDevNeedSize, &bUsePreDevBuf);
            *pu32ShareDevNeedSize = u32ShareDevNeedSize;
        }
        CamOsTsemUp(&g_miSysGlobalSramInfo);
    }
}

MI_S32 MI_SYS_PreAllocSramBuf(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_BOOL bAllowPreemptionSram)
{
    MI_S32 s32Ret;
    MI_BOOL bDropDone;
    MI_PHY phyAddr = 0;
    MI_U32 u32RetryCount;
    MI_U64 u64BufInfo;
    struct CamOsListHead_t *pos;
    MI_U32 u32BegTick, u32CurTick;
    MI_SYS_ModDev_t *pstShareSramDev;
    MI_SYS_ModDev_t *pstModDev;
    MI_PHY phySramAddrTmp;
    MI_U32 u32ShareDevNeedSize = 0;
    MI_BOOL bUseShareBuf = FALSE;

    CamOsTsemDown(&pCurModDev->stDevSramInfo.stDevSramSemlock);

    s32Ret = _MI_SYS_SyncShareSram(pCurModDev, u32RamSize, &bUseShareBuf);
    if (s32Ret != MI_SUCCESS || bUseShareBuf == TRUE)
        goto EXIT;

    _MI_SYS_GetShareDevSramsize(pCurModDev, &u32ShareDevNeedSize);
    if (u32RamSize < u32ShareDevNeedSize)
        u32RamSize = u32ShareDevNeedSize;

    if (pCurModDev->stDevSramInfo.u32SramSize != 0 && pCurModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1) {
        if (pCurModDev->stDevSramInfo.u32SramSize == u32RamSize)
            goto DONE;
        if (!pCurModDev->stDevSramInfo.bIsAllocDev) {
            CamOsTsemUp(&pCurModDev->stDevSramInfo.stDevSramSemlock);
            return MI_ERR_SYS_FAILED;
        }
        if (pCurModDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_NONE) {
            DBG_WRN_L(7955, "ModuleId:%d, DevId:%d Enter change sram size from 0x%x to 0x%x\n",
                      pCurModDev->eModuleId, pCurModDev->u32DevId, pCurModDev->stDevSramInfo.u32SramSize, u32RamSize);
            pCurModDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_CHANGE_BUF_SIZE;
        }
        if (_MI_SYS_IMPL_CheckDevHasJobs(pCurModDev) == TRUE
            || (pCurModDev->stDevSramInfo.pstShareSramDev
                && _MI_SYS_IMPL_CheckDevHasJobs(pCurModDev->stDevSramInfo.pstShareSramDev) == TRUE)) {
            CamOsTsemUp(&pCurModDev->stDevSramInfo.stDevSramSemlock);
            return MI_ERR_SYS_FAILED;
        }
        MI_SYS_IMPL_MmaFree(pCurModDev->stDevSramInfo.phySramAddr);
    }

    pstModDev = NULL;
    u32RetryCount = 13;
    phySramAddrTmp = (MI_PHY)-1;
    u64BufInfo = __MI_SYS_BUFINFO_MAGIC_NUM__ | ((MI_U64)(unsigned long)pCurModDev << 16);
RETRY:
    pCurModDev->stDevSramInfo.bAllowPreemptionSram = bAllowPreemptionSram;
    DBG_INFO_L(7977, "ModuleId:%d, DevId:%d Ramtype:%d, AllowPreemption:%d, CurrentRamSize:0x%x, WantRamSize:0x%x\n",
               pCurModDev->eModuleId, pCurModDev->u32DevId, pCurModDev->stDevSramInfo.eSram,
               pCurModDev->stDevSramInfo.bAllowPreemptionSram, pCurModDev->stDevSramInfo.u32SramSize, u32RamSize);

    if (_MI_SYS_IMPL_MmaAlloc_ByDev((MI_U8 *)"imi_mma_heap", (MI_U8 *)"SRAM", u32RamSize, &phyAddr, u64BufInfo) == MI_SUCCESS) {
        pCurModDev->stDevSramInfo.bIsAllocDev = TRUE;
        pCurModDev->stDevSramInfo.phySramAddr = phyAddr;
        pCurModDev->stDevSramInfo.u32SramSize = u32RamSize;
        pCurModDev->stDevSramInfo.eSram = E_MI_SYS_SRAM;
        DBG_INFO_L(7989, "SRAM Alloc success, PhyAddr:0x%llx, size:0x%x\n", phyAddr, u32RamSize);
        goto DONE;
    }

    bDropDone = FALSE;
    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list) {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        DBG_INFO_L(8016, "ModuleId:%d,DevId:%d,Ramtype:%d,AllowPreemp:%d\n", pstModDev->eModuleId,
                   pstModDev->u32DevId, pstModDev->stDevSramInfo.eSram, pstModDev->stDevSramInfo.bAllowPreemptionSram);

        if (pstModDev->stDevSramInfo.eSram == E_MI_SYS_SRAM
            && pstModDev->stDevSramInfo.bAllowPreemptionSram == TRUE) {
            phySramAddrTmp = pstModDev->stDevSramInfo.phySramAddr;
            if (MI_SYS_IMPL_MmaAlloc(NULL, (MI_U8 *)"SRAM", pstModDev->stDevSramInfo.u32SramSize, &phyAddr) == MI_SUCCESS) {
                DBG_WRN_L(8027, "ModuleId:%d,DevId:%d,phySramAddr:0x%llx,size:0x%x Drop Success\n", pstModDev->eModuleId,
                          pstModDev->u32DevId, pstModDev->stDevSramInfo.phySramAddr, pstModDev->stDevSramInfo.u32SramSize);

                CamOsTsemDown(&g_miSysGlobalSramInfo);
                pstShareSramDev = pstModDev->stDevSramInfo.pstShareSramDev;
                if (pstShareSramDev) {
                    if (pstShareSramDev->stDevSramInfo.phySramAddr == pstModDev->stDevSramInfo.phySramAddr) {
                        pstShareSramDev->stDevSramInfo.phySramAddr = phyAddr;
                        pstShareSramDev->stDevSramInfo.eSram = E_MI_SYS_DRAM;
                        pstShareSramDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_WAIT_BUF_DONE;
                    } else if (pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr == pstModDev->stDevSramInfo.phySramAddr) {
                        pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = phyAddr;
                        pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.eSram = E_MI_SYS_DRAM;
                        pstShareSramDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus = E_MI_SYS_SRAM_WAIT_BUF_DONE;
                    }
                }
                pstModDev->stDevSramInfo.phySramAddr = phyAddr;
                pstModDev->stDevSramInfo.eSram = E_MI_SYS_DRAM;
                pstModDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_WAIT_BUF_DONE;
                CamOsTsemUp(&g_miSysGlobalSramInfo);

                g_bSramChange = TRUE;
                bDropDone = TRUE;
                break;
            } else {
                DBG_ERR_L(8059, "DRAM alloc error");
                MI_SYS_BUG_L(8060);
            }
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    DBG_WRN_L(8066, "Enter wait, jiffies %u\n", CamOsGetJiffies());
    u32BegTick = CamOsGetJiffies();
    if (CamOsConditionTimedWait(&mi_sys_SramWaitCond, TRUE == MI_SYS_CheckSramFlagDone(pstModDev), 10000) == CAM_OS_TIMEOUT) {
        u32CurTick = CamOsGetJiffies();
        DBG_ERR_L(8074, "timer wait error module id:%d, dev id:%d, waittime %d", pstModDev->eModuleId,
                  pstModDev->u32DevId, CamOsJiffiesDiff(u32BegTick, u32CurTick));
        MI_SYS_BUG_L(8076);
    }
    DBG_INFO_L(8079, "after wait signal\n");

    if (bDropDone == TRUE && --u32RetryCount) {
        MI_SYS_IMPL_MmaFree(phySramAddrTmp);
        g_bSramChange = FALSE;
        goto RETRY;
    }
    MI_SYS_BUG_L(8089);

DONE:
    if (pCurModDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_CHANGE_BUF_SIZE) {
        DBG_WRN_L(8096, "ModuleId:%d, DevId:%d Enter change sram size to 0x%x done\n",
                  pCurModDev->eModuleId, pCurModDev->u32DevId, u32RamSize);
        pCurModDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_NONE;
    }
EXIT:
    CamOsTsemUp(&pCurModDev->stDevSramInfo.stDevSramSemlock);
    return s32Ret;
}

static MI_S32 _MI_SYS_IMPL_PrepareOutputTaskBuf(mi_sys_InternalChnInputTaskInfo_t *pstInputTask, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask, mi_sys_ChnTaskOutBufConfig_t *pstOutputTaskBufConfig)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_BOOL bBlockedByRateCtrl = FALSE;
    MI_U32 u32PortId;
    MI_U32 u32DidSomeProcess = 0;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON_L(!pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8117);

    pstChnPass = pstOutputTask->pstChnPass;

    if (pstInputTask && pstChnPass->u32OutputPortNum == 1 && pstOutputTaskBufConfig->bSupportInplaceProcess[0]
        && pstChnPass->u32InputPortNum == 1 && pstOutputTaskBufConfig->bNeedAllocOutputBuf[0]
        && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]) {
        MI_SYS_BufRef_t *pstInputBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0], MI_SYS_BufRef_t, bufinfo);
        MI_SYS_BufRef_t *pstOutputBufRef;

        pstOutputBufRef = mi_sys_dup_bufref(pstInputBufRef, NULL, NULL, pstChnPass->pstDevChn->u32ChannelId);
        if (!pstOutputBufRef)
            return MI_ERR_SYS_NOMEM;

        pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[0] = &pstOutputBufRef->bufinfo;
        return MI_SUCCESS;
    }

    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++) {
        pstOutputPort = &pstChnPass->pstOutputPorts[u32PortId];
        MI_SYS_BUG_ON_L(pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__, 8141);
        MI_SYS_BUG_ON_L(pstOutputPort->u32PortId != u32PortId || pstOutputPort->pstChnPass != pstChnPass, 8142);

        if (!pstOutputTaskBufConfig->bNeedAllocOutputBuf[u32PortId]
            || !_MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort))
            continue;

        if (CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) && pstOutputPort->u32UsrFifoCount == 0
            && pstOutputPort->pstDevPass->u32InputPortNum == 0) {
            pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u32PortId] = TRUE;
            continue;
        }

        if (!_MI_SYS_IMPL_CheckBufConfValid(&pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u32PortId])) {
            DBG_ERR_L(8161, "Invalid bufconfig allocated from module%d, pass %d, channel%d, output port %d!\n",
                      pstChnPass->pstDevChn->pstModDev->eModuleId, pstChnPass->s32PassId,
                      pstOutputTask->stOutputTaskInfo.u32ChnId, u32PortId);
            goto ERR_RETURN;
        }

        if (!pstOutputTask->stOutputTaskInfo.bDirectOutputTask) {
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId] =
                _MI_SYS_IMPL_GetOutputPortBuf(pstOutputPort, &pstOutputTaskBufConfig->astOutputPortPerfBufConfig[u32PortId],
                                              &bBlockedByRateCtrl);
            if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId]) {
                CamOsTsemDown(&pstOutputPort->stPortStateSemlock);
                CamOsAtomicIncReturn(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt);
                if (!_MI_SYS_IMPL_IsOutputPortEnabled(pstOutputPort)) {
                    _MI_SYS_IMPL_OutputPortRewindBuf(CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo),
                                                     FALSE);
                    pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId] = NULL;
                }
                CamOsTsemUp(&pstOutputPort->stPortStateSemlock);
            }
        } else {
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId] =
                _MI_SYS_IMPL_GetDircetOutputPortBuf(pstOutputPort, pstOutputTask->pstDirecBufInfo);
            bBlockedByRateCtrl = FALSE;
        }
        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u32PortId] = bBlockedByRateCtrl;
        if (pstOutputPort->bEnableLowLatency) {
            pstOutputTask->stOutputTaskInfo.au32LowLatenyParam[u32PortId] = pstOutputPort->u32LowLatencyParam;
            CAM_OS_SET_BIT(u32PortId, pstOutputTask->stOutputTaskInfo.bPartialDone);
        }

        MI_SYS_BUG_ON_L(bBlockedByRateCtrl && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], 8185);
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId]) {
            MI_SYS_BUG_ON_L(CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo)
                            ->u32ChannelId != pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, 8188);
            CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo)
                ->u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
            CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo)
                ->s64BufContentTimeStampInNS = pstOutputTask->s64TaskBufContentTimeStampInNS;
        }
        if (bBlockedByRateCtrl || pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId])
            u32DidSomeProcess++;
    }

    if (u32DidSomeProcess)
        return MI_SUCCESS;
    return MI_ERR_SYS_NOMEM;

ERR_RETURN:
    for (u32PortId = 0; u32PortId < pstChnPass->u32OutputPortNum; u32PortId++) {
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId], MI_SYS_BufRef_t, bufinfo);
            _MI_SYS_IMPL_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[u32PortId] = NULL;
        }
        pstOutputTask->stOutputTaskInfo.bOutputPortMaskedByFrmrateCtrl[u32PortId] = FALSE;
    }
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 MI_SYS_IMPL_FinishAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstInternalOutputTask)
{
    int i;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON_L(!pstInternalOutputTask->pstDevPass || pstInternalOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8230);

    if (!pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask)
        MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstInternalOutputTask);

    for (i = 0; i < pstInternalOutputTask->pstChnPass->u32OutputPortNum; i++) {
        if (pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstInternalOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            if (pstInternalOutputTask->stOutputTaskInfo.bRewindOutputPortBuf[i]) {
                _MI_SYS_IMPL_OutputPortRewindBuf(pstBufRef, pstInternalOutputTask->stOutputTaskInfo.bDirectOutputTask);
            } else {
                _MI_SYS_IMPL_OutputPortFinishBuf(pstInternalOutputTask, pstBufRef);
            }
        }
    }

    MI_SYS_POISON(8259, pstInternalOutputTask);
    CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstInternalOutputTask);

    return MI_SUCCESS;
}

inline MI_S32 MI_SYS_IMPL_DropAndReleaseOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    int i;
    MI_S32 ret;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON_L(!pstOutputTask->pstDevPass || pstOutputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8270);

    for (i = 0; i < pstOutputTask->pstDevPass->u32OutputPortNum; i++) {
        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            ret = _MI_SYS_IMPL_OutputPortRewindBuf(pstBufRef, pstOutputTask->stOutputTaskInfo.bDirectOutputTask);
            if (ret != MI_SUCCESS)
                MI_SYS_BUG_L(8285);
            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i] = NULL;
        }
    }

    MI_SYS_InferGraph_Finish_Output_Task(pstRTInfo, pstOutputTask);

    MI_SYS_POISON(8292, pstOutputTask);
    CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstOutputTask);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_FinishAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    int i;
    MI_S32 ret;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON_L(!pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8302);

    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++) {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            ret = _MI_SYS_IMPL_InputPortFinishBuf(pstBufRef);
            if (ret != MI_SUCCESS)
                MI_SYS_BUG_L(8316);
        }
    }

    MI_SYS_POISON(8319, pstInputTask);
    CamOsMemCacheFree(&mi_sys_inputtaskinfo_cachep, pstInputTask);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SYS_IMPL_RewindAndReleaseInputTask(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    int i;
    MI_S32 ret;
    MI_SYS_BufRef_t *pstBufRef;

    MI_SYS_BUG_ON_L(!pstInputTask->pstDevPass || pstInputTask->pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8330);

    for (i = 0; i < pstInputTask->pstDevPass->u32InputPortNum; i++) {
        if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i]) {
            pstBufRef = CAM_OS_CONTAINER_OF(pstInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
            ret = _MI_SYS_IMPL_InputPortRewindBuf(pstBufRef, pstInputTask->stInputTaskInfo.bDirectInputTask);
            if (ret != MI_SUCCESS)
                MI_SYS_BUG_L(8344);
        }
    }

    MI_SYS_POISON(8347, pstInputTask);
    CamOsMemCacheFree(&mi_sys_inputtaskinfo_cachep, pstInputTask);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    int portId;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8361);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8362);

    MI_SYS_BUG_ON_L(pstChnBufInfo == NULL, 8364);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8365);
    MI_SYS_BUG_ON_L(u32PassId >= pstModDev->u32DevPassNum, 8366);
    pstDevChn = &pstModDev->astDevChn[u32ChnId];
    MI_SYS_BUG_ON_L(!pstDevChn || pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__, 8368);

    MI_SYS_BUG_ON_L(pstModDev->u32DevPassNum < 1, 8370);

    memset(pstChnBufInfo, 0, sizeof(*pstChnBufInfo));

    pstChnPass = &pstDevChn->astChnPass[u32PassId];
    MI_SYS_BUG_ON_L(!pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 8375);
    for (portId = 0; portId < pstChnPass->u32InputPortNum; portId++) {
        pstInputPort = &pstChnPass->pstInputPorts[portId];
        pstChnBufInfo->au16InputPortBindConnectBufPendingCnt[portId] =
            CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt);
        pstChnBufInfo->au16InputPortBufHoldByDrv[portId] = 0;
        pstChnBufInfo->au16InputPortUserBufPendingCnt[portId] =
            CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt);
    }
    pstChnBufInfo->u32InputPortNum = pstChnPass->u32InputPortNum;

    MI_SYS_BUG_ON_L(!pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 8388);
    for (portId = 0; portId < pstChnPass->u32OutputPortNum; portId++) {
        pstOutputPort = &pstChnPass->pstOutputPorts[portId];
        pstChnBufInfo->au16OutputPortBufInUsrFIFONum[portId] = pstOutputPort->u32UsrFifoCount;
        pstChnBufInfo->au16OutputPortBufUsrLockedNum[portId] = CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt);
        pstChnBufInfo->au16OutputPortBufTotalInUsedNum[portId] =
            CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf);
    }
    pstChnBufInfo->u32OutputPortNum = pstChnPass->u32OutputPortNum;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MmaAlloc_ByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U64 u64Private)
{
    MI_SYS_BufferAllocation_t *tmp;
    MI_SYS_BufConf_t pstBufConfig;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};
    char *strtoken;

    MI_SYS_BUG_ON_L(!u32blkSize, 8410);
    MI_SYS_BUG_ON_L(!phyAddr, 8411);
    memset(&pstBufConfig, 0, sizeof(pstBufConfig));

    pstBufConfig.stRawCfg.u32Size = u32blkSize;

    if (u8MMAHeapName) {
        strtoken = strchr((char *)u8MMAHeapName, '#');
        if (strtoken && strtoken != (char *)u8MMAHeapName + 32) {
            u8BufName = (MI_U8 *)strtoken;
            *u8BufName++ = '\0';
        }
    }

    if (u8BufName) {
        strtoken = strchr((char *)u8BufName, '#');
        if (strtoken && strtoken != (char *)u8BufName + 32) {
            u8MMAHeapName = (MI_U8 *)strtoken;
            *u8MMAHeapName++ = '\0';
            if (u8BufName[0] == '\0')
                u8BufName = (MI_U8 *)"app-privAlloc";
        }
    }

    if ((MI_U32)u64Private == MI_SYS_USER_PRIVATE_MAGIC)
        tmp = mi_sys_alloc_from_mma_allocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                               &stFrameBufExtraConf, 0);
    else
        tmp = mi_sys_alloc_from_mma_allocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                               &stFrameBufExtraConf, u64Private);

    DBG_INFO_L(8460, "\n");
    if (tmp) {
        MI_SYS_BUG_ON_L(tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW, 8463);
        MI_SYS_BUG_ON_L(CamOsAtomicRead(&tmp->ref_cnt) != 0, 8464);

        if (u64Private > 1) {
            MI_U64 u64BufInfo = u64Private;
            MI_SYS_BufHandleIdrData_t *pstHandleData;

            if ((MI_U32)u64Private == MI_SYS_USER_PRIVATE_MAGIC)
                u64BufInfo = 0;

            pstHandleData = CamOsMemCacheAlloc(&g_miSysBufhandledataCachep);
            if (!pstHandleData) {
                tmp->ops.OnRelease(tmp);
                return MI_ERR_SYS_NOMEM;
            }

            pstHandleData->eBufType = E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC;
            pstHandleData->u64BufInfo = u64BufInfo;
            pstHandleData->phyAddr = tmp->stBufInfo.stRawData.phyAddr;
            pstHandleData->s32Pid = -1;
            if (u64BufInfo) {
                MI_BOOL bChnBuf;

                MI_SYS_BUG_ON_L(MI_SYS_MAGIC_NUM(u64BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__, 8488);
                bChnBuf = (u64BufInfo >> 15) & 0x1;
                if (bChnBuf) {
                    if (current->mm) {
                        pstHandleData->s32Pid = current->tgid;
                    } else {
                        MI_SYS_DevChn_t *pstDevChn;

                        pstDevChn = _MI_SYS_IMPL_GetDevChnInfo(u64BufInfo);
                        if (pstDevChn)
                            pstHandleData->s32Pid = pstDevChn->s32Pid;
                    }
                }
            } else if ((MI_U32)u64Private == MI_SYS_USER_PRIVATE_MAGIC) {
                if (current->mm)
                    pstHandleData->s32Pid = current->tgid;
            }

            CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
            CAM_OS_LIST_ADD(&pstHandleData->list, &mi_sys_user_getbuf_info_list);
            CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
        }

        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
        return MI_SUCCESS;
    } else {
        DBG_ERR_L(8528, "fail\n");
    }
    return MI_ERR_SYS_NOMEM;
}

static inline MI_S32 _MI_SYS_IMPL_MmaAlloc_ByDev(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U64 u64Private)
{
    MI_SYS_BufferAllocation_t *tmp;
    MI_SYS_BufConf_t pstBufConfig;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    MI_SYS_BUG_ON_L(!u32blkSize, 8539);
    MI_SYS_BUG_ON_L(!phyAddr, 8540);
    memset(&pstBufConfig, 0, sizeof(pstBufConfig));

    pstBufConfig.stRawCfg.u32Size = u32blkSize;

    tmp = mi_sys_alloc_from_mma_allocators((char *)u8MMAHeapName, (char *)u8BufName, &pstBufConfig,
                                           &stFrameBufExtraConf, u64Private);
    if (tmp) {
        MI_SYS_BUG_ON_L(tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW, 8549);
        MI_SYS_BUG_ON_L(CamOsAtomicRead(&tmp->ref_cnt) != 0, 8550);
        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
    } else {
        DBG_WRN_L(8555, "fail\n");
        return MI_ERR_SYS_NOMEM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MmaAlloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr)
{
    return MI_SYS_IMPL_MmaAlloc_ByChn(u8MMAHeapName, u8BufName, u32blkSize, phyAddr, 0);
}

MI_S32 MI_SYS_IMPL_MmaFree(MI_PHY phyAddr)
{
    MI_SYS_BufferAllocation_t *tmp;
    MI_SYS_BufHandleIdrData_t *pstHandleData;
    MI_SYS_BufHandleIdrData_t *pstHandleDataTmp;

    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &mi_sys_user_getbuf_info_list, list) {
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC && pstHandleData->phyAddr == phyAddr) {
            CAM_OS_LIST_DEL(&pstHandleData->list);
            MI_SYS_MEMCACHE_POISON_L(pstHandleData, sizeof(*pstHandleData), 8575);
            CamOsMemCacheFree(&g_miSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);
    tmp = mi_sys_mma_find_allocation_by_pa(phyAddr);
    if (tmp) {
        MI_SYS_BUG_ON_L(CamOsAtomicRead(&tmp->ref_cnt) != 0, 8584);
        MI_SYS_BUG_ON_L(tmp->ops.OnRelease == NULL, 8585);
        tmp->ops.OnRelease(tmp);
    } else {
        DBG_ERR_L(8591, "find_allocation_by_pa fail phyAddr=0x%llx\n", phyAddr);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_ChnInnerBufRefRelFunc(MI_SYS_BufRef_t *pstBufRef, void *pCBData)
{
}

void *MI_SYS_IMPL_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache)
{
    return CamOsMemMap(mi_sys_Miu2Cpu_BusAddr(u64PhyAddr), PAGE_ALIGN(u32Size), bCache);
}

void MI_SYS_IMPL_UnVmap(void *pVirtAddr)
{
    CamOsMemUnmap(pVirtAddr, 0);
}

MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma)
{
    *pbMmuMma = g_mmuMmaEnable;
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SYS_IMPL_IsInputPortInInputTask(MI_SYS_InputPort_t *pstInputPort, mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON_L(!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__, 8627);
    pstDevPass = pstInputPort->pstDevPass;
    MI_SYS_BUG_ON_L(!pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8629);
    pstModDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8631);

    if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[pstInputPort->u32PortId]
        && pstInputTask->pstChnPass == pstInputPort->pstChnPass)
        return TRUE;
    return FALSE;
}

void MI_SYS_IMPL_FlushInputPortTasks(MI_SYS_InputPort_t *pstNextInputPort, const char *caller)
{
    MI_S64 s64BegTime = mi_sys_get_boot_time_in_ns();
    MI_S64 s64CurTime;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;

    MI_SYS_BUG_ON_L(!pstNextInputPort || pstNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__, 8649);

    pstChnPass = pstNextInputPort->pstChnPass;
    MI_SYS_BUG_ON_L(!pstChnPass || pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 8652);

    pstDevPass = pstChnPass->pstDevPass;
    MI_SYS_BUG_ON_L(!pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8655);
    MI_SYS_BUG_ON_L(pstDevPass != pstNextInputPort->pstDevPass, 8656);

    MI_SYS_IMPL_EnsureInputPortFifoEmpty(pstDevPass, pstNextInputPort, FALSE);

    while (1) {
        CamOsTsemDown(&pstDevPass->input_task_semlock);
        if (CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist))
            break;
        CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue) {
            if (_MI_SYS_IMPL_IsInputPortInInputTask(pstNextInputPort, pstCurInputTask))
                break;
        }
        if (&pstCurInputTask->list_in_work_queue == &pstDevPass->input_working_tasklist)
            break;
        CamOsTsemUp(&pstDevPass->input_task_semlock);

        CamOsMsSleep(10);
        s64CurTime = mi_sys_get_boot_time_in_ns();
        if (s64CurTime - s64BegTime > 1000000000) {
            DBG_ERR_L(8683, "[waiting channnel taskdone not finished in one seconds[caller:%s].\n"
                      "module id[%u] dev id[%u] pass id[%u] channel id[%d] port id[%u]! workingTask[%u] rewindTask[%u]\n",
                      caller, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                      pstChnPass->pstDevPass->s32PassId, pstChnPass->pstDevChn->u32ChannelId,
                      pstNextInputPort->u32PortId, MI_SYS_IMPL_GetWorkingInputTaskCnt(pstNextInputPort),
                      MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstNextInputPort));
            s64BegTime = s64CurTime;
        }
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);
}

static inline MI_BOOL _MI_SYS_IMPL_IsOutputPortInOutputTask(MI_SYS_OutputPort_t *pstOutputPort, mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON_L(!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__, 8701);
    pstDevPass = pstOutputPort->pstDevPass;
    MI_SYS_BUG_ON_L(!pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 8703);
    pstModDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8705);

    if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[pstOutputPort->u32PortId]
        && pstOutputTask->pstChnPass == pstOutputPort->pstChnPass)
        return TRUE;
    return FALSE;
}

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_OutputPort_t *pstOutputPort;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    pstOutputPort->bPortEnable = TRUE;
    pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
    pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;

    DBG_INFO_L(8779, "eModuleId:%d, u32DevId:%d, u32ChnId:%d, s32PassId:%d u32PortId:%d pstOutputPort[0x%p]\n",
               pstModDev->eModuleId, pstModDev->u32DevId, u32ChnId, s32PassId, u32PortId, pstOutputPort);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsBlock, MI_S32 s32TimeOutMs)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (pstOutputPort->bPortEnable) {
        CamOsTsemDown(&pstOutputPort->stPortStateSemlock);
        pstOutputPort->bPortEnable = FALSE;
        CamOsTsemUp(&pstOutputPort->stPortStateSemlock);

        if (bIsBlock) {
            CamOsConditionTimedWait(&pstOutputPort->stTcondWaitBufClear,
                                    CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt) == 0,
                                    s32TimeOutMs < 0 ? 100 : s32TimeOutMs);
            if (CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt)) {
                DBG_WRN_L(9003, "eModuleId:%d, u32DevId:%d, u32PortId:%d, usrOutputPortBufQueuePipeInBufCnt %d \n",
                          pstOutputPort->pstDevPass->pstModDev->eModuleId, pstOutputPort->pstDevPass->pstModDev->u32DevId,
                          pstOutputPort->u32PortId, CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt));
                pstOutputPort->bPortEnable = TRUE;
                s32Ret = E_MI_ERR_BUSY;
            }
        }

        while ((pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stUsrGetFifoBufQueue)))
            mi_sys_release_bufref(pstBufRef);
        pstOutputPort->u64UsrGetFifoBufQueueAddCnt = 0;
        pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt = 0;

        while ((pstBufRef = mi_sys_remove_from_queue_tail(&pstOutputPort->stDrvBkRefFifoQueue)))
            mi_sys_release_bufref(pstBufRef);

        MI_SYS_IMPL_ResetOutputPortFRC(pstOutputPort);
    }

    return s32Ret;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8826);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8827);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8828);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevOutputPortNum, 8829);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (pstBufExtraConf->u16BufHAlignment == 0 || pstBufExtraConf->u16BufVAlignment == 0
        || pstBufExtraConf->u16BufChromaAlignment == 0) {
        DBG_ERR_L(8837, "H alignment %d, V alignment %d, Chroma alignment %d can not equal to 0\n",
                  pstBufExtraConf->u16BufHAlignment, pstBufExtraConf->u16BufVAlignment,
                  pstBufExtraConf->u16BufChromaAlignment);
        _mi_sys_mergeBufExtraRequirement(&pstOutputPort->stOutputBufExtraRequirements, pstBufExtraConf);
    } else {
        pstOutputPort->stOutputBufExtraRequirements.u16BufHAlignment = pstBufExtraConf->u16BufHAlignment;
        pstOutputPort->stOutputBufExtraRequirements.u16BufVAlignment = pstBufExtraConf->u16BufVAlignment;
        pstOutputPort->stOutputBufExtraRequirements.u16BufChromaAlignment = pstBufExtraConf->u16BufChromaAlignment;
        pstOutputPort->stOutputBufExtraRequirements.bClearPadding = pstBufExtraConf->bClearPadding;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8861);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8862);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8863);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevOutputPortNum, 8864);
    MI_SYS_BUG_ON_L(!pstBufExtraConf, 8865);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON_L(pstCurInputPort->pstBindPeerOutputPort != pstOutputPort, 8876);
        _mi_sys_mergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
    }
    *pstBufExtraConf = stBufExtraConf;
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_S32 s32PassId = 0;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8892);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8893);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8894);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevOutputPortNum, 8895);

    if (pstModDev->u32DevPassNum > 0)
        s32PassId = pstModDev->u32DevPassNum - 1;

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstOutputPort->bForeAlloc = bForceAlloc;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8914);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8915);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8916);
    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 8917);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevOutputPortNum, 8918);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstOutputPort->bClearWholeBuf = bClear;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8933);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8934);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8935);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevOutputPortNum, 8936);
    MI_SYS_BUG_ON_L(mode != FALSE && mode != TRUE, 8937);
    MI_SYS_BUG_ON_L(pstModDev->u32DevPassNum < 1, 8938);

    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[pstModDev->u32DevPassNum - 1].pstOutputPorts[u32PortId];
    MI_SYS_BUG_ON_L(!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__, 8941);
    pstOutputPort->bUserFIFOBlockMode = mode;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8953);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8954);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8955);
    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 8956);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevInputPortNum, 8957);

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    _mi_sys_InitBufExtraConf(&stBufExtraConf);
    _mi_sys_mergeBufExtraRequirement(&stBufExtraConf, pstBufExtraConf);
    pstInputPort->stInputBufExtraConf = stBufExtraConf;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf = {0};
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 8974);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 8975);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 8976);
    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 8977);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevInputPortNum, 8978);
    MI_SYS_BUG_ON_L(!pstBufExtraConf, 8979);

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (pstInputPort->pstBindPeerOutputPort) {
        MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

        MI_SYS_BUG_ON_L(!pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__, 8987);

        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        stBufExtraConf = pstOutputPort->stOutputBufExtraRequirements;
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
            MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_BUG_ON_L(pstCurInputPort->pstBindPeerOutputPort != pstOutputPort, 8995);
            _mi_sys_mergeBufExtraRequirement(&stBufExtraConf, &pstCurInputPort->stInputBufExtraConf);
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    }

    *pstBufExtraConf = stBufExtraConf;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 9010);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 9011);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 9012);
    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 9013);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevInputPortNum, 9014);

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstInputPort->bClearWholeBuf = bClear;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);
    pstInputPort->bPortEnable = TRUE;

    DBG_INFO_L(9034, "eModuleId:%d, u32DevId:%d, u32ChnId:%d, s32PassId:%d u32PortId:%d pstInputPort[0x%p]\n",
               pstModDev->eModuleId, pstModDev->u32DevId, u32ChnId, s32PassId, u32PortId, pstInputPort);
    DBG_EXIT_OK_L(9036);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg)
{
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 9046);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 9047);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 9048);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevInputPortNum, 9049);

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    pstInputPort->u64SidebandMsg = u64SidebandMsg;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U64 u64SidebandMsg = 0;
    MI_BOOL bSideBandMsgSetted = FALSE;
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 9067);
    MI_SYS_BUG_ON_L(pstModDev->u32DevChnNum > MI_SYS_MAX_DEV_CHN_CNT, 9068);
    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 9069);
    MI_SYS_BUG_ON_L(u32PortId >= pstModDev->u32DevOutputPortNum, 9070);
    MI_SYS_BUG_ON_L(!pu64SidebandMsg, 9071);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList) {
        MI_SYS_InputPort_t *pstCurInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);

        MI_SYS_BUG_ON_L(pstCurInputPort->pstBindPeerOutputPort != pstOutputPort, 9081);

        if (pstCurInputPort->u64SidebandMsg) {
            if (bSideBandMsgSetted) {
                if (u64SidebandMsg != pstCurInputPort->u64SidebandMsg) {
                    u64SidebandMsg = 0;
                    DBG_WRN_L(9089, "pstCurInputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n",
                              pstCurInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                              pstCurInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                              pstCurInputPort->pstChnPass->s32PassId,
                              pstCurInputPort->pstChnPass->pstDevChn->u32ChannelId,
                              pstCurInputPort->u32PortId);
                    DBG_WRN_L(9094, "pstOutputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n",
                              pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                              pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId,
                              pstOutputPort->pstChnPass->s32PassId,
                              pstOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                              pstOutputPort->u32PortId);
                    DBG_WRN_L(9098, "The side msgs from input ports  are different, we will ingore it instead(%llx %llx).\n",
                              u64SidebandMsg, pstCurInputPort->u64SidebandMsg);
                }
            } else {
                u64SidebandMsg = pstCurInputPort->u64SidebandMsg;
                bSideBandMsgSetted = TRUE;
            }
        }
    }
    CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    *pu64SidebandMsg = u64SidebandMsg;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsBlock, MI_S32 s32TimeOutMs)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_BufRef_t *pstBufTmp;
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32PortId);

    if (pstInputPort->bPortEnable) {
        CamOsTsemDown(&pstInputPort->stPortStateSemlock);
        pstInputPort->bPortEnable = FALSE;
        CamOsTsemUp(&pstInputPort->stPortStateSemlock);

        CamOsTsemDown(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->pstDevPass->new_pulse_fifo_inputqueue, list_in_pass) {
            if (pstBufRef->pCBData == pstInputPort) {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->new_pulse_fifo_inputqueque_semlock);

        CamOsTsemDown(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
            if (pstBufRef->pCBData == pstInputPort) {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->next_todo_pulse_inputqueque_semlock);

        CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port) {
            CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
            CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
            mi_sys_release_bufref(pstBufRef);
        }

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->direct_input_queue, list_in_port) {
            CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
            CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
            mi_sys_release_bufref(pstBufRef);
        }
        CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

        MI_SYS_IMPL_ResetInputPortFRC(pstInputPort);

        if (bIsBlock) {
            CamOsConditionTimedWait(&pstInputPort->stTcondWaitBufClear,
                                    CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt)
                                        + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt) == 0,
                                    s32TimeOutMs < 0 ? 100 : s32TimeOutMs);
            if (CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt)
                + CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt)) {
                DBG_WRN_L(9389, "eModuleId:%d, u32DevId:%d, u32PortId:%d, usrInputPortBufQueueInjectBufCnt %d, usrInputPortBufQueuePipeInBufCnt %d\n",
                          pstInputPort->pstDevPass->pstModDev->eModuleId, pstInputPort->pstDevPass->pstModDev->u32DevId,
                          pstInputPort->u32PortId, CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt),
                          CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));
                pstInputPort->bPortEnable = TRUE;
                return E_MI_ERR_BUSY;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_S32 s32Ret;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstPassCur;

    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u32ChnId);
    pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 9184);
    MI_SYS_BUG_ON_L(pstModDev->u32DevPassNum < 1, 9185);
    s32Ret = MI_SYS_IMPL_BindAllInnerPasses(pstModDev, u32ChnId);
    MI_SYS_BUG_ON_L(s32Ret != MI_SUCCESS, 9187);
    for (s32PassId = 0; s32PassId < pstModDev->u32DevPassNum; s32PassId++) {
        pstPassCur = &pstDevChn->astChnPass[s32PassId];
        if (s32PassId < pstModDev->u32DevPassNum - 1) {
            if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort) {
                u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort(pstModDev, u32ChnId,
                                                                                               s32PassId, pstModDev->pUsrData);
                if (u32PortId != 0xFFFF)
                    MI_SYS_BUG_ON_L(u32PortId >= pstPassCur->pstDevPass->u32OutputPortNum, 9201);
            } else {
                u32PortId = 0;
            }
            if (u32PortId != 0xFFFF)
                MI_SYS_IMPL_EnableOutputPort(pstModDev, u32ChnId, s32PassId, u32PortId);
        }
        if (s32PassId > 0) {
            if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort) {
                u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort(pstModDev, u32ChnId,
                                                                                              s32PassId, pstModDev->pUsrData);
                if (u32PortId == 0xFFFF)
                    continue;

                MI_SYS_BUG_ON_L(u32PortId >= pstPassCur->pstDevPass->u32InputPortNum, 9219);
            } else {
                u32PortId = 0;
            }
            MI_SYS_IMPL_EnableInputPort(pstModDev, u32ChnId, s32PassId, u32PortId);
        }
    }

    if (current->mm)
        pstDevChn->s32Pid = current->tgid;

    pstDevChn->u32VirtRunCount = 0;
    pstDevChn->bChnEnable = TRUE;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_S32 s32PassId;
    MI_U32 u32PortId;
    MI_SYS_ChnPass_t *pstPassCur;

    pstDevChn = _MI_SYS_IMPL_GetChannelByIdInfo(miSysDrvHandle, u32ChnId);
    pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 9251);
    MI_SYS_BUG_ON_L(pstModDev->u32DevPassNum < 1, 9252);
    if (pstDevChn->bChnEnable) {
        for (s32PassId = pstModDev->u32DevPassNum - 1; s32PassId >= 0; s32PassId--) {
            pstPassCur = &pstDevChn->astChnPass[s32PassId];
            if (s32PassId < pstModDev->u32DevPassNum - 1) {
                if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort) {
                    u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindOutputPort(pstModDev, u32ChnId,
                                                                                                   s32PassId, pstModDev->pUsrData);
                    if (u32PortId != 0xFFFF)
                        MI_SYS_BUG_ON_L(u32PortId >= pstPassCur->pstDevPass->u32OutputPortNum, 9271);
                } else {
                    u32PortId = 0;
                }
                if (u32PortId != 0xFFFF)
                    MI_SYS_IMPL_DisableOutputPort(pstModDev, u32ChnId, s32PassId, u32PortId, FALSE, 0);
            }
            if (s32PassId > 0) {
                if (pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort) {
                    u32PortId = pstPassCur->pstDevPass->stPassOpsInfo.OnGetPassInnerBindInputPort(pstModDev, u32ChnId,
                                                                                                  s32PassId, pstModDev->pUsrData);
                    if (u32PortId == 0xFFFF)
                        continue;

                    MI_SYS_BUG_ON_L(u32PortId >= pstPassCur->pstDevPass->u32InputPortNum, 9289);
                } else {
                    u32PortId = 0;
                }
                MI_SYS_IMPL_DisableInputPort(pstModDev, u32ChnId, s32PassId, u32PortId, FALSE, 0);
            }
        }
        pstDevChn->u32VirtRunCount = 2;
        pstDevChn->bChnEnable = FALSE;

        MI_SYS_IMPL_UnBindAllInnerPasses(pstModDev, u32ChnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32InputportId);

    if (pstUserAllocator)
        pstUserAllocator->ops->OnRef(pstUserAllocator);

    if (pstInputPort->pstCusBufAllocator)
        pstInputPort->pstCusBufAllocator->ops->OnUnref(pstInputPort->pstCusBufAllocator);

    pstInputPort->pstCusBufAllocator = pstUserAllocator;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_DevChn_t *pstDevChn;

    MI_SYS_BUG_ON_L(!pstModDev, 9338);
    MI_SYS_BUG_ON_L(pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 9339);

    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 9341);
    MI_SYS_BUG_ON_L(u32OutputportId >= pstModDev->u32DevOutputPortNum, 9342);

    pstDevChn = &pstModDev->astDevChn[u32ChnId];

    MI_SYS_BUG_ON_L(pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__, 9346);

    pstOutputPort = &pstDevChn->astChnPass[pstModDev->u32DevPassNum - 1].pstOutputPorts[u32OutputportId];
    MI_SYS_BUG_ON_L(pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__, 9349);

    if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList)) {
        DBG_ERR_L(9355, "has BindPeerInputPort, do not allowed set UserAllocator again!!\n");
        return MI_ERR_SYS_FAILED;
    }

    if (pstUserAllocator)
        pstUserAllocator->ops->OnRef(pstUserAllocator);

    if (pstOutputPort->pstCusBufAllocator)
        pstOutputPort->pstCusBufAllocator->ops->OnUnref(pstOutputPort->pstCusBufAllocator);

    pstOutputPort->pstCusBufAllocator = pstUserAllocator;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator)
{
    MI_SYS_OutputPort_t *pstPeerOutputPort;
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_IMPL_GetInputPortByIdInfo(miSysDrvHandle, u32ChnId, s32PassId, u32InputportId);

    pstPeerOutputPort = pstInputPort->pstBindPeerOutputPort;

    if (pstPeerOutputPort) {
        MI_SYS_BUG_ON_L(CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList), 9386);

        MI_SYS_BUG_ON_L(pstPeerOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__, 9388);
        _MI_SYS_IMPL_CheckInputOutputBindCoherence(pstInputPort, pstPeerOutputPort);

        if (pstUserAllocator)
            pstUserAllocator->ops->OnRef(pstUserAllocator);

        if (pstPeerOutputPort->pstCusBufAllocator)
            pstPeerOutputPort->pstCusBufAllocator->ops->OnUnref(pstPeerOutputPort->pstCusBufAllocator);

        pstPeerOutputPort->pstCusBufAllocator = pstUserAllocator;

        return MI_SUCCESS;
    }

    MI_SYS_BUG_ON_L(!CAM_OS_LIST_EMPTY(&pstInputPort->stBindRelationShipList), 9406);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    int ret;
    MSYS_DMA_FILL stFillConfig;

    MI_SYS_BUG_ON_L(!pa, 9414);
    MI_SYS_BUG_ON_L(!u32Lenth, 9415);

    stFillConfig.phyaddr = pa;
    stFillConfig.length = u32Lenth;
    stFillConfig.pattern = u32Val;

    ret = msys_dma_fill(&stFillConfig);
    if (ret) {
        DBG_ERR_L(9424, "Fail!");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    int ret;
    MSYS_DMA_COPY stCopyConfig;

    MI_SYS_BUG_ON_L(!paDst, 9436);
    MI_SYS_BUG_ON_L(!paSrc, 9437);
    MI_SYS_BUG_ON_L(!u32Lenth, 9438);

    stCopyConfig.phyaddr_src = paSrc;
    stCopyConfig.phyaddr_dst = paDst;
    stCopyConfig.length = u32Lenth;

    ret = msys_dma_copy(&stCopyConfig);
    if (ret) {
        DBG_ERR_L(9458, "Fail!");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    MI_U32 u32DstWidthDataBytes[3] = {0};
    MI_U32 u32DstWidthOffsetBytes[3] = {0};
    MI_U32 u32DstWriteHeight[3];
    MI_U8 u8UsedBufCnt = 0;
    MI_U8 i = 0;
    MI_U16 u16WGap = 0;
    MI_U16 u16HGap = 0;
    MI_U16 u16WidthAlign = 0;
    MI_U16 u16XposAlign = 0;
    MI_U32 au32Val[3] = {0};
    MI_U32 au32Y[3] = {0};
    MSYS_DMA_FILL stFillConfig;
    MSYS_DMA_BLIT stBlitConfig;
    MI_PHY phyTmpBuf = 0;
    int ret;

    MI_SYS_BUG_ON_L(!pstBuf, 9486);
    MI_SYS_BUG_ON_L(!pstRect, 9487);
    if (pstRect->u16X >= pstBuf->u16Width || pstRect->u16Y >= pstBuf->u16Height)
        return MI_SUCCESS;

    u16HGap = pstBuf->u16Height - pstRect->u16Y;
    au32Y[0] = au32Y[1] = pstRect->u16Y;
    switch (pstBuf->ePixelFormat) {
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420: {
        MI_U8 y, u, v;

        y = (u32Val >> 8) & 0xFF;
        u = (u32Val >> 16) & 0xFF;
        v = u32Val & 0xFF;
        au32Val[0] = (y << 24) | (y << 16) | (y << 8) | y;
        au32Val[1] = (v << 24) | (u << 16) | (v << 8) | u;

        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = pstRect->u16Width < u16WGap ? pstRect->u16Width : u16WGap;
        u32DstWidthOffsetBytes[0] = pstRect->u16X;
        u32DstWriteHeight[0] = u16HGap < pstRect->u16Height ? u16HGap : pstRect->u16Height;

        u32DstWidthDataBytes[1] = u32DstWidthDataBytes[0];
        u32DstWidthOffsetBytes[1] = pstRect->u16X;
        u32DstWriteHeight[1] = u32DstWriteHeight[0] / 2;
        au32Y[1] = pstRect->u16Y / 2;

        u8UsedBufCnt = 2;
        break;
    }
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        au32Val[0] = (u32Val & 0xFFFFF) >> 16;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = pstRect->u16Width < u16WGap ? pstRect->u16Width : u16WGap;
        u32DstWidthOffsetBytes[0] = pstRect->u16X;
        u32DstWriteHeight[0] = u16HGap < pstRect->u16Height ? u16HGap : pstRect->u16Height;

        au32Val[1] = u32Val & 0xFF;

        u32DstWidthDataBytes[1] = u32DstWidthDataBytes[0];
        u32DstWidthOffsetBytes[1] = pstRect->u16X;
        u32DstWriteHeight[1] = u32DstWriteHeight[0];
        u8UsedBufCnt = 2;
        break;
    case E_MI_SYS_PIXEL_FRAME_RGB888:
    case E_MI_SYS_PIXEL_FRAME_BGR888:
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = (pstRect->u16Width < u16WGap ? pstRect->u16Width : u16WGap) * 3;
        u32DstWidthOffsetBytes[0] = pstRect->u16X * 3;
        u32DstWriteHeight[0] = pstRect->u16Height <= u16HGap ? pstRect->u16Height : u16HGap;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = (pstRect->u16Width < u16WGap ? pstRect->u16Width : u16WGap) * 4;
        u32DstWidthOffsetBytes[0] = pstRect->u16X * 4;
        u32DstWriteHeight[0] = pstRect->u16Height <= u16HGap ? pstRect->u16Height : u16HGap;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_RGB565:
    case E_MI_SYS_PIXEL_FRAME_ARGB1555:
    case E_MI_SYS_PIXEL_FRAME_ARGB4444:
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = (pstRect->u16Width < u16WGap ? pstRect->u16Width : u16WGap) * 2;
        u32DstWidthOffsetBytes[0] = pstRect->u16X * 2;
        u32DstWriteHeight[0] = pstRect->u16Height <= u16HGap ? pstRect->u16Height : u16HGap;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I2:
        u16WidthAlign = ((pstBuf->u16Width + 3) >> 2) << 2;
        u16XposAlign = pstRect->u16X & ~0x3;
        u16WGap = u16WidthAlign - u16XposAlign;
        au32Val[0] = u32Val;
        u32DstWidthDataBytes[0] = (u16WGap < pstRect->u16Width ? u16WGap : pstRect->u16Width) >> 2;
        u32DstWidthOffsetBytes[0] = pstRect->u16X >> 2;
        u32DstWriteHeight[0] = pstRect->u16Height <= u16HGap ? pstRect->u16Height : u16HGap;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I4:
        u16WidthAlign = ((pstBuf->u16Width + 1) >> 1) << 1;
        u16XposAlign = pstRect->u16X & ~0x1;
        u16WGap = u16WidthAlign - u16XposAlign;
        au32Val[0] = u32Val;
        u32DstWidthDataBytes[0] = (u16WGap < pstRect->u16Width ? u16WGap : pstRect->u16Width) >> 1;
        u32DstWidthOffsetBytes[0] = pstRect->u16X >> 1;
        u32DstWriteHeight[0] = pstRect->u16Height <= u16HGap ? pstRect->u16Height : u16HGap;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I8:
        u8UsedBufCnt = 1;
        au32Val[0] = u32Val;
        u16WGap = pstBuf->u16Width - pstRect->u16X;
        u32DstWidthDataBytes[0] = pstRect->u16Width <= u16WGap ? pstRect->u16Width : u16WGap;
        u32DstWidthOffsetBytes[0] = pstRect->u16X;
        u32DstWriteHeight[0] = pstRect->u16Height <= u16HGap ? pstRect->u16Height : u16HGap;
        break;
    default:
        DBG_ERR_L(9607, "Not support this format!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stBlitConfig, 0, sizeof(stBlitConfig));
    memset(&stFillConfig, 0, sizeof(stFillConfig));

    for (i = 0; i < u8UsedBufCnt; i++) {
        MI_SYS_BUG_ON_L(!pstBuf->phyAddr[i], 9643);
        MI_SYS_BUG_ON_L(!pstBuf->u32Stride[i], 9644);

        stBlitConfig.phyaddr_dst = pstBuf->phyAddr[i] + u32DstWidthOffsetBytes[i] + au32Y[i] * pstBuf->u32Stride[i];
        stBlitConfig.lineofst_dst = pstBuf->u32Stride[i];
        stBlitConfig.lineofst_src = u32DstWidthDataBytes[i];
        stBlitConfig.width_src = u32DstWidthDataBytes[i];
        stBlitConfig.width_dst = u32DstWidthDataBytes[i];
        stBlitConfig.length = u32DstWriteHeight[i] * u32DstWidthDataBytes[i];

        if (pstBuf->u32Stride[i] == u32DstWidthDataBytes[i]) {
            stFillConfig.phyaddr = stBlitConfig.phyaddr_dst;
            stFillConfig.length = stBlitConfig.length;
            stFillConfig.pattern = au32Val[i];
            ret = msys_dma_fill(&stFillConfig);
            if (ret) {
                DBG_ERR_L(9660, "Fail!");
                return MI_ERR_SYS_FAILED;
            }
        } else {
            if (MI_SYS_IMPL_MmaAlloc(NULL, (MI_U8 *)"SYS DMA", stBlitConfig.length, &phyTmpBuf)) {
                DBG_ERR_L(9669, "No buf!\n");
                return MI_ERR_SYS_NOBUF;
            }
            stBlitConfig.phyaddr_src = phyTmpBuf;
            stFillConfig.phyaddr = phyTmpBuf;
            stFillConfig.length = stBlitConfig.length;
            stFillConfig.pattern = au32Val[i];
            ret = msys_dma_fill(&stFillConfig);
            if (ret) {
                DBG_ERR_L(9678, "Fail!");
                MI_SYS_IMPL_MmaFree(phyTmpBuf);
                return MI_ERR_SYS_FAILED;
            }

            ret = msys_dma_blit(&stBlitConfig);
            if (ret) {
                DBG_ERR_L(9686, "Fail!");
                MI_SYS_IMPL_MmaFree(phyTmpBuf);
                return MI_ERR_SYS_FAILED;
            }
            MI_SYS_IMPL_MmaFree(phyTmpBuf);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_U8 u8UsedBufCnt = 0;
    MI_U8 i = 0;
    MI_U16 u16SrcWGap = 0;
    MI_U16 u16SrcHGap = 0;
    MI_U16 u16DstWGap = 0;
    MI_U16 u16DstHGap = 0;
    MI_U16 au16SrcHGap[3] = {0};
    MI_U16 au16DstHGap[3] = {0};
    MI_U16 au16SrcY[3] = {0};
    MI_U16 au16DstY[3] = {0};
    MI_U32 u32DstWidthDataBytes[3];
    MI_U32 u32DstWidthOffsetBytes[3];
    MI_U32 u32SrcWidthDataBytes[3];
    MI_U32 u32SrcWidthOffsetBytes[3];
    MSYS_DMA_COPY stCopyConfig;
    MSYS_DMA_BLIT stBlitConfig;
    int ret;

    MI_SYS_BUG_ON_L(!pstDstBuf, 9723);
    MI_SYS_BUG_ON_L(!pstDstRect, 9724);
    MI_SYS_BUG_ON_L(!pstSrcBuf, 9725);
    MI_SYS_BUG_ON_L(!pstSrcRect, 9726);

    if (pstDstRect->u16X >= pstDstBuf->u16Width || pstDstRect->u16Y >= pstDstBuf->u16Height)
        return MI_SUCCESS;
    if (pstSrcRect->u16X >= pstSrcBuf->u16Width || pstSrcRect->u16Y >= pstSrcBuf->u16Height)
        return MI_SUCCESS;

    u16DstWGap = pstDstBuf->u16Width - pstDstRect->u16X;
    u16DstHGap = pstDstBuf->u16Height - pstDstRect->u16Y;
    u16SrcWGap = pstSrcBuf->u16Width - pstSrcRect->u16X;
    u16SrcHGap = pstSrcBuf->u16Height - pstSrcRect->u16Y;
    au16DstY[0] = au16DstY[1] = pstDstRect->u16Y;
    au16SrcY[0] = au16SrcY[1] = pstSrcRect->u16Y;
    au16SrcHGap[0] = au16SrcHGap[1] = u16SrcHGap;
    au16DstHGap[0] = au16DstHGap[1] = u16DstHGap;

    switch ((MI_U32)pstDstBuf->ePixelFormat) {
    case E_MI_SYS_PIXEL_FRAME_RGB888:
    case E_MI_SYS_PIXEL_FRAME_BGR888:
        u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) * 3;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 3;
        u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) * 3;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 3;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) * 4;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 4;
        u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) * 4;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 4;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_RGB565:
    case E_MI_SYS_PIXEL_FRAME_ARGB1555:
    case E_MI_SYS_PIXEL_FRAME_ARGB4444:
        u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) * 2;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 2;
        u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) * 2;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 2;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        u32DstWidthDataBytes[0] = u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
        u32SrcWidthDataBytes[0] = u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
        u32DstWidthDataBytes[1] = u32DstWidthDataBytes[0];
        u32DstWidthOffsetBytes[1] = u32DstWidthOffsetBytes[0];
        u32SrcWidthDataBytes[1] = u32SrcWidthDataBytes[0];
        u32SrcWidthOffsetBytes[1] = u32SrcWidthOffsetBytes[0];
        au16DstY[1] = au16DstY[0] / 2;
        au16SrcY[1] = au16SrcY[0] / 2;
        au16DstHGap[1] = au16DstHGap[0] / 2;
        au16SrcHGap[1] = au16SrcHGap[0] / 2;
        u8UsedBufCnt = 2;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        u32DstWidthDataBytes[0] = u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
        u32SrcWidthDataBytes[0] = u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
        u32DstWidthDataBytes[1] = u32DstWidthDataBytes[0];
        u32DstWidthOffsetBytes[1] = u32DstWidthOffsetBytes[0];
        u32SrcWidthDataBytes[1] = u32SrcWidthDataBytes[0];
        u32SrcWidthOffsetBytes[1] = u32SrcWidthOffsetBytes[0];
        u8UsedBufCnt = 2;
        break;
    case E_MI_SYS_PIXEL_FRAME_I2:
        u32DstWidthDataBytes[0] = ((MI_U32)(u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) + 3) / 4;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X / 4;
        u32SrcWidthDataBytes[0] = ((MI_U32)(u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) + 3) / 4;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X / 4;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I4:
        u32DstWidthDataBytes[0] = ((MI_U32)(u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) + 1) / 2;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X / 2;
        u32SrcWidthDataBytes[0] = ((MI_U32)(u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) + 1) / 2;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X / 2;
        u8UsedBufCnt = 1;
        break;
    case E_MI_SYS_PIXEL_FRAME_I8:
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_RG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_GR):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_BG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, E_MI_SYS_PIXEL_BAYERID_GB):
        u32DstWidthDataBytes[0] = pstDstRect->u16Width <= u16DstWGap ? pstDstRect->u16Width : u16DstWGap;
        u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
        u32SrcWidthDataBytes[0] = pstSrcRect->u16Width <= u16SrcWGap ? pstSrcRect->u16Width : u16SrcWGap;
        u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
        u8UsedBufCnt = 1;
        break;
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_RG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_GR):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_BG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, E_MI_SYS_PIXEL_BAYERID_GB):
        if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT) {
            u32DstWidthDataBytes[0] = pstDstRect->u16Width <= u16DstWGap ? pstDstRect->u16Width : u16DstWGap;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0] = pstSrcRect->u16Width <= u16SrcWGap ? pstSrcRect->u16Width : u16SrcWGap;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u8UsedBufCnt = 1;
        } else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE) {
            MI_U8 u8BitNumber = 10;
            MI_U8 u8AlignPixelNum = 4;

            u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32DstWidthOffsetBytes[0] = (pstDstRect->u16X + u8AlignPixelNum - 1) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32SrcWidthOffsetBytes[0] = (pstSrcRect->u16X + u8AlignPixelNum - 1) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u8UsedBufCnt = 1;
        }
        break;
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_BAYERID_RG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_BAYERID_GR):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_BAYERID_BG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, E_MI_SYS_PIXEL_BAYERID_GB):
        if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT) {
            u32DstWidthDataBytes[0] = pstDstRect->u16Width <= u16DstWGap ? pstDstRect->u16Width : u16DstWGap;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0] = pstSrcRect->u16Width <= u16SrcWGap ? pstSrcRect->u16Width : u16SrcWGap;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u8UsedBufCnt = 1;
        } else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE) {
            MI_U8 u8BitNumber = 12;
            MI_U8 u8AlignPixelNum = 2;

            u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32DstWidthOffsetBytes[0] = (pstDstRect->u16X + u8AlignPixelNum - 1) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32SrcWidthOffsetBytes[0] = (pstSrcRect->u16X + u8AlignPixelNum - 1) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u8UsedBufCnt = 1;
        }
        break;
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_RG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_GR):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_BG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_GB):
        if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT) {
            u32DstWidthDataBytes[0] = pstDstRect->u16Width <= u16DstWGap ? pstDstRect->u16Width : u16DstWGap;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0] = pstSrcRect->u16Width <= u16SrcWGap ? pstSrcRect->u16Width : u16SrcWGap;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u8UsedBufCnt = 1;
        } else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE) {
            MI_U8 u8BitNumber = 14;
            MI_U8 u8AlignPixelNum = 4;

            u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32DstWidthOffsetBytes[0] = (pstDstRect->u16X + u8AlignPixelNum - 1) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u32SrcWidthOffsetBytes[0] = (pstSrcRect->u16X + u8AlignPixelNum - 1) / u8AlignPixelNum * u8AlignPixelNum * u8BitNumber / 8;
            u8UsedBufCnt = 1;
        }
        break;
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_BAYERID_RG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_BAYERID_GR):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_BAYERID_BG):
    case RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, E_MI_SYS_PIXEL_BAYERID_GB):
        if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT) {
            u32DstWidthDataBytes[0] = pstDstRect->u16Width <= u16DstWGap ? pstDstRect->u16Width : u16DstWGap;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0] = pstSrcRect->u16Width <= u16SrcWGap ? pstSrcRect->u16Width : u16SrcWGap;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u8UsedBufCnt = 1;
        } else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE) {
            u32DstWidthDataBytes[0] = (u16DstWGap < pstDstRect->u16Width ? u16DstWGap : pstDstRect->u16Width) * 2;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 2;
            u32SrcWidthDataBytes[0] = (u16SrcWGap < pstSrcRect->u16Width ? u16SrcWGap : pstSrcRect->u16Width) * 2;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 2;
            u8UsedBufCnt = 1;
        }
        break;
    default:
        DBG_ERR_L(9962, "Not support this format!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(&stBlitConfig, 0, sizeof(stBlitConfig));
    memset(&stCopyConfig, 0, sizeof(stCopyConfig));

    for (i = 0; i < u8UsedBufCnt; i++) {
        MI_SYS_BUG_ON_L(!pstDstBuf->phyAddr[i], 10006);
        MI_SYS_BUG_ON_L(!pstDstBuf->u32Stride[i], 10007);
        MI_SYS_BUG_ON_L(!pstSrcBuf->phyAddr[i], 10008);
        MI_SYS_BUG_ON_L(!pstSrcBuf->u32Stride[i], 10009);

        stBlitConfig.phyaddr_src = pstSrcBuf->phyAddr[i] + u32SrcWidthOffsetBytes[i] + pstSrcBuf->u32Stride[i] * au16SrcY[i];
        stBlitConfig.phyaddr_dst = pstDstBuf->phyAddr[i] + u32DstWidthOffsetBytes[i] + pstDstBuf->u32Stride[i] * au16DstY[i];
        stBlitConfig.lineofst_src = pstSrcBuf->u32Stride[i];
        stBlitConfig.lineofst_dst = pstDstBuf->u32Stride[i];
        stBlitConfig.width_src = stBlitConfig.width_dst =
            u32SrcWidthDataBytes[i] < u32DstWidthDataBytes[i] ? u32SrcWidthDataBytes[i] : u32DstWidthDataBytes[i];
        stBlitConfig.length = stBlitConfig.width_src * (au16DstHGap[i] < au16SrcHGap[i] ? au16DstHGap[i] : au16SrcHGap[i]);
        DBG_INFO_L(10018, "Src bytes %d src offset %d dst bytes %d dst offset %d\n", u32SrcWidthDataBytes[i],
                   u32SrcWidthOffsetBytes[i], u32DstWidthDataBytes[i], u32DstWidthOffsetBytes[i]);
        DBG_INFO_L(10020, "phy src %llx phy dst %llx lineoffset_src %d lineoffsetdst %d wid_src %d wid_dst %d size %d\n",
                   stBlitConfig.phyaddr_src, stBlitConfig.phyaddr_dst, stBlitConfig.lineofst_src, stBlitConfig.lineofst_dst,
                   stBlitConfig.width_src, stBlitConfig.width_dst, stBlitConfig.length);

        MI_SYS_BUG_ON_L(!stBlitConfig.length, 10023);

        if (u32SrcWidthDataBytes[i] == pstSrcBuf->u32Stride[i] && u32DstWidthDataBytes[i] == pstDstBuf->u32Stride[i]
            && u32SrcWidthDataBytes[i] == u32DstWidthDataBytes[i]) {
            stCopyConfig.phyaddr_src = stBlitConfig.phyaddr_src;
            stCopyConfig.phyaddr_dst = stBlitConfig.phyaddr_dst;
            stCopyConfig.length = stBlitConfig.length;
            DBG_INFO_L(10032, "BDMA Copy Src 0x%llx Dst 0x%llx length 0x%x\n", stCopyConfig.phyaddr_src,
                       stCopyConfig.phyaddr_dst, stCopyConfig.length);

            ret = msys_dma_copy(&stCopyConfig);
            if (ret) {
                DBG_ERR_L(10037, "Fail!");
                return MI_ERR_SYS_FAILED;
            }
        } else {
            ret = msys_dma_blit(&stBlitConfig);
            if (ret) {
                DBG_ERR_L(10047, "Fail!");
                return MI_ERR_SYS_FAILED;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_Read_Uuid(MI_U64 *u64Uuid)
{
    int ret;

    ret = msys_read_uuid(u64Uuid);
    if (ret) {
        DBG_ERR_L(10065, "Fail!");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_SetPollState(MI_SYS_OutputPort_t *pstOutputPort)
{
    if (pstOutputPort->pstPollFile) {
        CamOsTsemDown(&pstOutputPort->stPollSemlock);
        if (pstOutputPort->pstPollFile)
            MI_COMMON_WakeUpClient(pstOutputPort->pstPollFile);
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
    }
}

static MI_COMMON_PollFlag_e _MI_SYS_IMPL_PollFdState(MI_COMMON_PollFile_t *c)
{
    MI_COMMON_PollFlag_e ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_SYS_OutputPort_t *pstOutputPort = c ? c->private : NULL;

    if (pstOutputPort && pstOutputPort->pstPollFile) {
        if (pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count)
            ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
    }

    return ePollFlag;
}

static inline void _MI_SYS_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON_L(!c, 10228);
    pstOutputPort = c->private;
    if (pstOutputPort) {
        CamOsTsemDown(&pstOutputPort->stPollSemlock);
        if (pstOutputPort->pstPollFile)
            pstOutputPort->pstPollFile = NULL;

        if (pstOutputPort->s32Fd != -1)
            pstOutputPort->s32Fd = -1;
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
    }
}

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON_L(!pPrivate, 10246);
    MI_SYS_BUG_ON_L(!pstChnPort, 10247);

    DBG_INFO_L(10249, "eModId:%d, u32DevId:%d, u32ChnId:%d, u32PortId:%d\n", pstChnPort->eModId, pstChnPort->u32DevId,
               pstChnPort->u32ChnId, pstChnPort->u32PortId);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    MI_COMMON_CreatePoll(&pstOutputPort->pstPollFile, _MI_SYS_IMPL_PollFdState, _MI_SYS_IMPL_ReleaseFd);
    pstOutputPort->pstPollFile->private = pstOutputPort;
    *pPrivate = pstOutputPort->pstPollFile;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);

    DBG_INFO_L(10269, "pstPollFile:%p\n", pstOutputPort->pstPollFile);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd)
{
    MI_COMMON_PollFileWrapper_t *pstPollFileWrapper;
    struct file *pFile;

    if (s32Fd < 0)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pFile = fget(s32Fd);
    if (!pFile)
        return MI_ERR_SYS_FAILED;

    pstPollFileWrapper = pFile->private_data;
    if (pstPollFileWrapper)
        MI_COMMON_PollRelease(&pstPollFileWrapper->pstPollFile);

    fput(pFile);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetFdFromChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *s32Fd)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON_L(!s32Fd, 10309);
    MI_SYS_BUG_ON_L(!pstChnPort, 10310);

    DBG_INFO_L(10312, "eModId:%d, u32DevId:%d, u32ChnId:%d, u32PortId:%d\n", pstChnPort->eModId, pstChnPort->u32DevId,
               pstChnPort->u32ChnId, pstChnPort->u32PortId);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    if (pstOutputPort->s32Fd < 0) {
        CamOsTsemUp(&pstOutputPort->stPollSemlock);
        return MI_ERR_SYS_UNEXIST;
    }
    *s32Fd = pstOutputPort->s32Fd;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);

    DBG_INFO_L(10332, "*s32Fd:%d\n", *s32Fd);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetFdToChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 s32Fd)
{
    MI_SYS_OutputPort_t *pstOutputPort;

    MI_SYS_BUG_ON_L(!pstChnPort, 10342);

    DBG_INFO_L(10344, "eModId:%d, u32DevId:%d, u32ChnId:%d, u32PortId:%d\n", pstChnPort->eModId, pstChnPort->u32DevId,
               pstChnPort->u32ChnId, pstChnPort->u32PortId);

    pstOutputPort = _MI_SYS_IMPL_GetOutputPortInfo(pstChnPort, TRUE);
    if (!pstOutputPort)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsTsemDown(&pstOutputPort->stPollSemlock);
    MI_SYS_BUG_ON_L(s32Fd < 0, 10354);
    MI_SYS_BUG_ON_L(pstOutputPort->s32Fd >= 0, 10355);
    pstOutputPort->s32Fd = s32Fd;
    CamOsTsemUp(&pstOutputPort->stPollSemlock);

    DBG_INFO_L(10358, "*s32Fd:%d\n", s32Fd);

    return MI_SUCCESS;
}

MI_PHY MI_SYS_IMPL_Cpu2Miu_BusAddr(MI_PHY cpu_addr)
{
    if (cpu_addr >= 0x100000000ULL)
        return cpu_addr - 0x100000000ULL;

    if (cpu_addr >= 0x20000000ULL)
        return cpu_addr - 0x20000000ULL;

    DBG_ERR_L(10390, "cpu_addr=0x%llx\n", cpu_addr);
    DBG_ERR_L(10391, "ARM_MIU2_BUS_BASE=0x%llx  ARM_MIU2_BASE_ADDR=0x%llx \n", 0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFFULL);
    DBG_ERR_L(10393, "ARM_MIU1_BUS_BASE=0x%llx  ARM_MIU1_BASE_ADDR=0x%llx   \n", 0x200000000ULL, 0x80000000ULL);
    DBG_ERR_L(10395, "ARM_MIU0_BUS_BASE=0x%llx  ARM_MIU0_BASE_ADDR=0x%llx    \n", 0x20000000ULL, 0x0ULL);
    MI_SYS_BUG_L(10397);

    return 0;
}

MI_PHY MI_SYS_IMPL_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr)
{
    if (miu_phy_addr == 0xFFFFFFFFFFFFFFFFULL)
        return miu_phy_addr;

    if (miu_phy_addr >= 0x80000000ULL)
        return miu_phy_addr - 0x80000000ULL + 0x200000000ULL;

    if (miu_phy_addr >= 0x60000000ULL)
        return miu_phy_addr + 0x100000000ULL;

    return miu_phy_addr + 0x20000000ULL;
}

MI_SYS_BufferAllocation_t *MI_SYS_IMPL_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig)
{
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};
    MI_U64 u64BufInfo;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON_L(!pstModDev, 10433);
    MI_SYS_BUG_ON_L(pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 10434);

    MI_SYS_BUG_ON_L(u32ChnId >= pstModDev->u32DevChnNum, 10436);
    MI_SYS_BUG_ON_L(!pstBufConfig, 10437);

    u64BufInfo = 0x4D4E000000008000ULL | ((MI_U64)(MI_U32)pstModDev << 16) | (u32ChnId << 9);

    return mi_sys_alloc_from_mma_allocators(pstModDev->astDevChn[u32ChnId].pu8MMAHeapName, "AllocMMALowLevelBuf", pstBufConfig,
                                            &stFrameBufExtraConf, u64BufInfo);
}

MI_U32 MI_SYS_IMPL_Gfx_Ops_Callback(mi_sys_ModuleDevGfxOps_t *ops)
{
    MI_SYS_BUG_ON_L(!ops, 10447);
    return 0;
}

static inline void _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(MI_SYS_DevPass_t *pstDevPass, mi_sys_DevPassRTInfo_t *pstRTInfo, MI_BOOL bForceFlush)
{
    if (pstRTInfo->pCmdInf != pstDevPass->pstLastCmdQ || bForceFlush) {
        long unsigned int begJiffies = CamOsGetJiffies();
        struct mi_sys_CmdQ_s *pCmdInf;

        pCmdInf = pstRTInfo->pCmdInf;

        DBG_KMSG_L(10462, " [thread:%d]  switch CMDQ from %p to %p for dev pass module id[%u] dev id[%u] pass id[%u] bForceFlush[%u]\n",
                   CamOsThreadGetID(), pstDevPass->pstLastCmdQ, pstRTInfo->pCmdInf, pstDevPass->pstModDev->eModuleId,
                   pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId, bForceFlush);

        pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;
        while (!CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
               || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
               || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist)) {
            MI_SYS_IMPL_DequeueInputOutputTasks(pstRTInfo, pstDevPass);
            MI_SYS_IMPL_FinishOutputTasks(pstRTInfo, pstDevPass, (MI_U32)-1);

            CamOsMsSleep(1);
            if (CamOsGetJiffies() - begJiffies >= CamOsGetHz()) {
                DBG_ERR_L(10479, "abnormal (dev pass module id[%u] dev id[%u] pass id[%u]) flush input/output task queue more than 1 second!\n",
                          pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);

                begJiffies = CamOsGetJiffies();
            }
        }

        pstRTInfo->pCmdInf = pCmdInf;

        MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
        pstDevPass->pstLastCmdQ = MI_SYS_IMPL_DupCMDQ(pCmdInf);
    }
}

static inline MI_BOOL _MI_SYS_AddDevPassToLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnInputTaskInfo_t *pstInputTask, MI_U32 u32InferFrameNumber, MI_S64 s64TaskBufContentTimeStampInNS)
{
    MI_SYS_DevPass_t *pstDevPass = pstInputTask->pstChnPass->pstDevPass;

    if (!CAM_OS_LIST_EMPTY(&pstDevPass->listhead_in_later_barrier_list)) {
        if (!_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass)) {
            DBG_ERR_L(10506, "Last logged in RT%p(%s), current RT%p(%s)\n", pstDevPass->pstLoggedRT,
                      pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
            if (pstDevPass->pstLoggedRT)
                DBG_ERR_L(10510, "  Tracked by  RT%p %d\n", pstDevPass->pstLoggedRT,
                          _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
            MI_SYS_BUG_L(10514);
        }
        MI_SYS_BUG_ON_L(!pstDevPass->pstLastNeedToBarrierChnPass, 10516);
        MI_SYS_PERF_STATIC_CALL_L(10517, pstInputTask->pstChnPass, MI_SYS_CHNOPS_BARRIER_INPUTTASK, 2000000, "BarrierInputTask",
                                pstDevPass->stPassOpsInfo.BarrierInputTask(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                           pstDevPass->pstLastBarrierInputTaskInfo,
                                                                           pstDevPass->pstLastBarrierOutputTaskInfo,
                                                                           pstDevPass->pstModDev->pUsrData));

        MI_SYS_BUG_ON_L(!pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 10522);

        MI_SYS_InferGraph_RecAction(pstRTInfo, pstDevPass->pstLastNeedToBarrierChnPass, "BarrierInputTask",
                                    pstDevPass->u32LastBarrierInferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastTaskBufContentTimeStampInNS) / 1000);
        if (pstRTInfo->pCmdInf)
            MI_SYS_IMPL_UpdateFence(pstRTInfo->pCmdInf, pstDevPass->u16LastSWKickOffFence);

        pstDevPass->pstLastNeedToBarrierChnPass = pstInputTask->pstChnPass;
    } else {
        CAM_OS_LIST_ADD_TAIL(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass);

        pstDevPass->pstLastNeedToBarrierChnPass = pstInputTask->pstChnPass;
        pstDevPass->pstLoggedRT = pstRTInfo;
    }
    pstDevPass->u32LastBarrierInferFrameNumber = u32InferFrameNumber;
    pstDevPass->pstLastBarrierInputTaskInfo = &pstInputTask->stInputTaskInfo;
    pstDevPass->pstLastBarrierOutputTaskInfo = NULL;
    pstDevPass->s64LastTaskBufContentTimeStampInNS = s64TaskBufContentTimeStampInNS;

    return TRUE;
}

static inline void _MI_SYS_RemoveDevPassFromLaterBarrierList(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_DevPass_t *pstDevPass = pstChnPass->pstDevPass;

    if (!_MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstRTInfo->list_of_later_barrier_devpass)) {
        DBG_ERR_L(10557, "Last logged in RT%p(%s), current RT%p(%s)\n", pstDevPass->pstLoggedRT,
                  pstDevPass->pstLoggedRT ? pstDevPass->pstLoggedRT->comm_name : "", pstRTInfo, pstRTInfo->comm_name);
        if (pstDevPass->pstLoggedRT)
            DBG_ERR_L(10561, "  Tracked by  RT%p %d\n", pstDevPass->pstLoggedRT,
                      _MI_SYS_IMPL_POS_IN_LIST(&pstDevPass->listhead_in_later_barrier_list, &pstDevPass->pstLoggedRT->list_of_later_barrier_devpass));
        MI_SYS_BUG_L(10565);
    }
    MI_SYS_BUG_ON_L(pstDevPass->pstLoggedRT != pstRTInfo || pstDevPass->pstLastNeedToBarrierChnPass != pstChnPass, 10567);
    CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    pstDevPass->pstLastNeedToBarrierChnPass = NULL;
    pstDevPass->pstLoggedRT = NULL;
}

static inline MI_U16 _MI_SYS_IMPL_GetNextSWFence(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    if (pstRTInfo->pCmdInf)
        return MI_SYS_IMPL_CMDQ_GetNextSWFence(pstRTInfo->pCmdInf);

    return 0xFFFF;
}

static inline MI_BOOL _MI_SYS_IMPL_IsInputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                       mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    if (pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf) {
        MI_SYS_DevPass_t *pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        pstDevPass = pstInputTask->pstDevPass;
        MI_SYS_BUG_ON_L(!pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 10590);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 10592);
        DBG_ERR_L(10593, "[thread:%d] pstRTInfo:pCmdInf[0x%p] pstInputTask:pKickoffCmdInf[0x%p] mod[%u] dev[%u] pass[%u]\n",
                  CamOsThreadGetID(), pstRTInfo->pCmdInf, pstInputTask->pKickoffCmdInf,
                  pstModDev->eModuleId, pstModDev->u32DevId, pstDevPass->s32PassId);
        CamOsCallStack();
    }
    MI_SYS_BUG_ON_L(pstRTInfo->pCmdInf != pstInputTask->pKickoffCmdInf, 10599);
    if (!pstRTInfo->pCmdInf)
        return TRUE;

    return MI_SYS_IMPL_CMDQ_IsSWFenceDone(pstRTInfo->pCmdInf, pstInputTask->u16SWKickOffFence);
}

static inline MI_BOOL _MI_SYS_IMPL_IsOutputTaskCMDQDone(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf) {
        MI_SYS_DevPass_t *pstDevPass;
        MI_SYS_ModDev_t *pstModDev;

        pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_BUG_ON_L(!pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 10615);
        pstModDev = pstDevPass->pstModDev;
        MI_SYS_BUG_ON_L(!pstModDev || pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 10617);
        DBG_ERR_L(10618, "[thread:%d] pstRTInfo:pCmdInf[0x%p] pstOutputTask:pKickoffCmdInf[0x%p] mod[%u] dev[%u] pass[%u]\n",
                  CamOsThreadGetID(), pstRTInfo->pCmdInf, pstOutputTask->pKickoffCmdInf,
                  pstModDev->eModuleId, pstModDev->u32DevId, pstDevPass->s32PassId);
        CamOsCallStack();
    }
    MI_SYS_BUG_ON_L(pstRTInfo->pCmdInf != pstOutputTask->pKickoffCmdInf, 10624);
    if (!pstRTInfo->pCmdInf)
        return TRUE;

    return MI_SYS_IMPL_CMDQ_IsSWFenceDone(pstRTInfo->pCmdInf, pstOutputTask->u16SWKickOffFence);
}

static inline MI_BOOL _MI_SYS_IMPL_InputTaskMayHang(mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_U32 u32InputTaskTimeOutHZ = pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS ?
                                   CamOsMsToJiffies(pstInputTask->pstDevPass->stPassOpsInfo.u16InputTaskTimeoutMS) :
                                   CamOsGetHz() * 2;

    return CamOsJiffiesDiff(pstInputTask->u32EqueueJiffies, CamOsGetJiffies()) > u32InputTaskTimeOutHZ;
}

static inline MI_BOOL _MI_SYS_IMPL_OutputTaskMayHang(mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32OutputTaskTimeOutHZ = pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS ?
                                    CamOsMsToJiffies(pstOutputTask->pstDevPass->stPassOpsInfo.u16OutputTaskTimeoutMS) :
                                    CamOsGetHz() * 5;

    return CamOsJiffiesDiff(pstOutputTask->u32EqueueJiffies, CamOsGetJiffies()) > u32OutputTaskTimeOutHZ;
}

void MI_IMPL_Notify_PulseBufReady(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 u32NewEnqueuedDMABasedBufPulseIndex = pstRTInfo->u32InferPulseIndex;

    if (u32NewEnqueuedDMABasedBufPulseIndex == (MI_U32)-1)
        DBG_WRN_L(10662, "Unknow error(invalid pulse index)(mod%d, dev%d, Pass%d, reject_cmdq%d)!!!!\n",
                  pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                  _MI_SYS_IMPL_RejectCmdq(pstDevPass));

    if (!pstRTInfo->pCmdInf)
        return;

    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive) {
        if (pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr > 0x100200
            && pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr < 0x1A24FF) {
            MHAL_CMDQ_CmdqInterface_t *pMHALCmdInf = MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf);

            pMHALCmdInf->MHAL_CMDQ_WriteRegCmdqMask(pMHALCmdInf,
                                                    pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr,
                                                    0x926 + (pstDevPass->u32NextToDoQueueSequenceNumber & 0x3),
                                                    0xFFFF);
        } else {
            DBG_INFO_L(10684, "Synchronized inferenced Node(mod%d, dev%d, Pass%d, reject_cmdq%d)Use self CMDQ but no sync dummy reg!!!!\n",
                       pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                       _MI_SYS_IMPL_RejectCmdq(pstDevPass));
        }
    } else {
        DBG_WRN_L(10694, "Should not arrive here(bUseDevForceSelfThreadDrive=FALSE)(mod%d, dev%d, Pass%d, reject_cmdq%d)!!!!\n",
                  pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId,
                  _MI_SYS_IMPL_RejectCmdq(pstDevPass));
    }
}

static inline void _MI_IMPL_Poll_PulseBufReady(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    if (!pstRTInfo->pCmdInf)
        return;

    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive
        && pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr > 0x100200
        && pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr < 0x1A24FF) {
        MHAL_CMDQ_CmdqInterface_t *pMHALCmdInf = MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf);

        pMHALCmdInf->MHAL_CMDQ_CmdqPollRegBits(pMHALCmdInf,
                                               pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr,
                                               0x926 + (pstDevPass->u32NextToDoQueueSequenceNumber & 0x3),
                                               0xFFFF, TRUE);
    }
}

static mi_sys_TaskStatus_e _MI_SYS_KickOff_InputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass,
                                                     mi_sys_InternalChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 ret, i;
    MI_BOOL bNeedOutputBuf = FALSE;
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask = NULL;
    mi_sys_ChnTaskOutBufConfig_t stOutputTaskBufConfig;
    MI_U32 u32MaxValidOutputPortNum = 0;
    mi_sys_TaskStatus_e eTaskStatus;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    MI_BOOL bAllowPreemptionSram;

    CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, pstRTInfo, FALSE);
    CamOsTsemUp(&mi_sys_global_devLastCmdqLock);

    if (!pstInputTask->pstChnPass->pstDevChn->bChnEnable)
        return E_MI_SYS_TASK_DROP;

    memset(&stOutputTaskBufConfig, 0, sizeof(stOutputTaskBufConfig));

    MI_SYS_PERF_STATIC_CALL_L(10757, pstInputTask->pstChnPass, MI_SYS_CHNOPS_PREPROCESS_INPUTTASK, 4000000, "OnPreProcessInputTask",
                            eTaskPrepareRes = pstDevPass->stPassOpsInfo.OnPreProcessInputTask(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                              &pstInputTask->stInputTaskInfo,
                                                                                              &stOutputTaskBufConfig,
                                                                                              pstDevPass->pstModDev->pUsrData));

    if (eTaskPrepareRes != E_MI_SYS_TASK_PREPARE_SUCCESS) {
        if (CamOsJiffiesDiff(pstInputTask->pstChnPass->u32LastSuccessPreProcessInputTaskJiffies, CamOsGetJiffies())
            >= CamOsGetHz()) {
            DBG_KMSG_L(10767, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] failed to preprocessInputTask for more than 1 second!!!!\n",
                       pstRTInfo->comm_name, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                       pstInputTask->pstDevPass->s32PassId, pstInputTask->pstChnPass->pstDevChn->u32ChannelId);

            pstInputTask->pstChnPass->u32LastSuccessPreProcessInputTaskJiffies = CamOsGetJiffies();
        }
    } else {
        pstInputTask->pstChnPass->u32LastSuccessPreProcessInputTaskJiffies = CamOsGetJiffies();
    }

    pstInputTask->pstChnPass->pstDevChn->au32PreTaskCnt[eTaskPrepareRes]++;
    switch (eTaskPrepareRes) {
    case E_MI_SYS_TASK_PREPARE_BUSY:
        if (_MI_SYS_IMPL_CheckRealTimeMode(pstInputTask))
            return E_MI_SYS_TASK_DROP;
        return E_MI_SYS_TASK_RETRY_LATER;
    case E_MI_SYS_TASK_PREPARE_DROP:
        return E_MI_SYS_TASK_DROP;
    case E_MI_SYS_TASK_PREPARE_SUCCESS:
        break;
    default:
        MI_SYS_BUG_L(10792);
    }

    for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
        if (stOutputTaskBufConfig.bNeedAllocOutputBuf[i]) {
            bNeedOutputBuf = TRUE;
            u32MaxValidOutputPortNum = i + 1;
        }
    }

    if (pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf) {
        MI_BOOL bNeedSram = FALSE, bUsePreDevBuf = FALSE;
        MI_U32 u32SramSize = 0;

        pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf(pstDevPass->pstModDev, pstDevPass->pstModDev->u32DevId,
                                                               &bNeedSram, &u32SramSize, &bUsePreDevBuf);
        if (bNeedSram) {
            bAllowPreemptionSram = pstDevPass->pstModDev->astModuleDevOps.AllowPreemptionSram(pstDevPass->pstModDev,
                                                                                               pstDevPass->pstModDev->u32DevId);
            if (MI_SYS_PreAllocSramBuf(pstDevPass->pstModDev, u32SramSize, bAllowPreemptionSram) != MI_SUCCESS)
                return E_MI_SYS_TASK_RETRY_LATER;
            if (!bNeedOutputBuf) {
                pstInputTask->stInputTaskInfo.eRam = pstDevPass->pstModDev->stDevSramInfo.eSram;
                pstInputTask->stInputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevSramInfo.phySramAddr;
                pstInputTask->stInputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevSramInfo.u32SramSize;
            }
        } else if (pstDevPass->pstModDev->stDevSramInfo.bIsAllocDev) {
            MI_SYS_FreeSramBuf(pstDevPass->pstModDev);
        }

        if (bUsePreDevBuf) {
            MI_SYS_InputPort_t *pstInputPort;
            MI_SYS_ChnPass_t *pstChnPass;
            MI_U32 u32PortId;

            pstChnPass = pstInputTask->pstChnPass;
            for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++) {
                pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
                MI_SYS_BUG_ON_L(pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__, 10846);
                MI_SYS_BUG_ON_L(pstInputPort->u32PortId != u32PortId || pstInputPort->pstChnPass != pstChnPass, 10847);
                if ((pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
                     || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                    && pstInputPort->pstBindPeerOutputPort) {
                    if (pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.eSramStatus
                        == E_MI_SYS_SRAM_CHANGE_BUF_SIZE)
                        return E_MI_SYS_TASK_RETRY_LATER;

                    if (pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram
                        != pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.eSram
                        || pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr
                        != pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.phySramAddr
                        || pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize
                        != pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.u32SramSize) {
                        CamOsTsemDown(&g_miSysGlobalSramInfo);
                        pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.pstShareSramDev =
                            pstInputPort->pstDevPass->pstModDev;
                        pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram =
                            pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.eSram;
                        pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr =
                            pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.phySramAddr;
                        pstInputPort->pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize =
                            pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.u32SramSize;
                        CamOsTsemUp(&g_miSysGlobalSramInfo);
                    }
                    pstInputTask->stInputTaskInfo.eRam =
                        pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.eSram;
                    pstInputTask->stInputTaskInfo.phyRamAddr =
                        pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.phySramAddr;
                    pstInputTask->stInputTaskInfo.u32RamSize =
                        pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->stDevSramInfo.u32SramSize;
                    break;
                }
            }
        } else {
            if (pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != (MI_PHY)-1
                && pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize) {
                CamOsTsemDown(&g_miSysGlobalSramInfo);
                pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr = (MI_PHY)-1;
                pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize = 0;
                CamOsTsemUp(&g_miSysGlobalSramInfo);
            }
        }
    }

    if (bNeedOutputBuf) {
        pstOutputTask = CamOsMemCacheAlloc(&mi_sys_outputtaskinfo_cachep);
        if (!pstOutputTask) {
            DBG_ERR_L(10912, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
        } else {
            memset(pstOutputTask, 0, sizeof(*pstOutputTask));

            pstOutputTask->stOutputTaskInfo.bDirectOutputTask = pstInputTask->stInputTaskInfo.bDirectInputTask;
            pstOutputTask->pstDevPass = pstDevPass;
            pstOutputTask->pstChnPass = pstInputTask->pstChnPass;
            pstOutputTask->stOutputTaskInfo.u32ChnId = pstInputTask->stInputTaskInfo.u32ChnId;
            pstOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum = u32MaxValidOutputPortNum;
            pstOutputTask->u32InferFrameNumber = pstInputTask->u32InferFrameNumber;
            pstOutputTask->s64TaskBufContentTimeStampInNS = pstInputTask->s64TaskBufContentTimeStampInNS;
            pstOutputTask->pstDirecBufInfo = pstInputTask->pstDirecBufInfo;
            if (pstDevPass->pstModDev->stDevSramInfo.bIsAllocDev
                && pstDevPass->pstModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1) {
                pstOutputTask->stOutputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevSramInfo.phySramAddr;
                pstOutputTask->stOutputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevSramInfo.u32SramSize;
                pstOutputTask->stOutputTaskInfo.eRam = pstDevPass->pstModDev->stDevSramInfo.eSram;
            } else {
                pstOutputTask->stOutputTaskInfo.phyRamAddr = (MI_PHY)-1;
            }

            CAM_OS_BITMAP_CLEAR(pstOutputTask->stOutputTaskInfo.bPartialDone);

            MI_SYS_BUG_ON_L(pstOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum > pstOutputTask->pstChnPass->u32OutputPortNum, 10939);

            CAM_OS_INIT_LIST_HEAD(&pstOutputTask->list_in_work_queue);

            ret = _MI_SYS_IMPL_PrepareOutputTaskBuf(pstInputTask, pstOutputTask, &stOutputTaskBufConfig);
            if (ret != MI_SUCCESS) {
                if (CamOsJiffiesDiff(pstOutputTask->pstChnPass->u32LastOutputAllocFailedWarningJiffies, CamOsGetJiffies())
                    >= CamOsGetHz()) {
                    DBG_INFO_L(10950, " [thread:%s]  module id[%u] dev id[%u] pass id[%u] [chn%d] outbuf allocation failed more than one second!!!!\n",
                               pstRTInfo->comm_name, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                               pstOutputTask->pstDevPass->s32PassId, pstOutputTask->pstChnPass->pstDevChn->u32ChannelId);

                    pstOutputTask->pstChnPass->u32LastOutputAllocFailedWarningJiffies = CamOsGetJiffies();
                }

                MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
                pstOutputTask = NULL;
            }

            pstDevPass->pstLastBarrierOutputTaskInfo = pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL;
            if (pstOutputTask) {
                pstOutputTask->u16SWKickOffFence = pstInputTask->u16SWKickOffFence;
                pstOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
                pstOutputTask->stOutputTaskInfo.u16TaskFence = pstInputTask->u16SWKickOffFence;
                pstOutputTask->u16CmdqResetCount = pstInputTask->u16CmdqResetCount;

                if (pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]
                    && pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME) {
                    for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                        if (pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                            && pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                            pstOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]->stFrameData.stFrameIspInfo =
                                pstInputTask->stInputTaskInfo.pastInputPortBufInfo[0]->stFrameData.stFrameIspInfo;
                    }
                }

                if (pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo)
                    pstDevPass->stPassOpsInfo.OnPrepareOutputTaskMetaInfo(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                          &pstInputTask->stInputTaskInfo,
                                                                          &pstOutputTask->stOutputTaskInfo,
                                                                          pstDevPass->pstModDev->pUsrData);

                MI_SYS_Kickoff_RealTime_OutputTasks(pstRTInfo, pstOutputTask);
            }
        }
    }

    MI_SYS_PERF_STATIC_CALL_L(11003, pstInputTask->pstChnPass, MI_SYS_CHNOPS_ENQUEUE_INPUTTASK, 4000000, "EnqueueInputTask",
                            eTaskStatus = pstDevPass->stPassOpsInfo.EnqueueInputTask(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                     &pstInputTask->stInputTaskInfo,
                                                                                     pstOutputTask ? &pstOutputTask->stOutputTaskInfo : NULL,
                                                                                     pstDevPass->pstModDev->pUsrData));

    pstInputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[eTaskStatus]++;
    pstInputTask->u32EqueueJiffies = CamOsGetJiffies();
    pstInputTask->u32LastWarningJiffies = CamOsGetJiffies();
    if (pstOutputTask) {
        pstOutputTask->u32EqueueJiffies = CamOsGetJiffies();
        pstOutputTask->u32LastWarningJiffies = CamOsGetJiffies();
    }

    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
    if (eTaskStatus != E_MI_SYS_TASK_RETRY_LATER)
        CamOsConditionWakeUpAll(&pstDevPass->input_buf_monitor_waitqueue);

    if (pstOutputTask && pstOutputTask->pstDirecBufInfo)
        pstOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;

    if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER)
        eTaskStatus = _MI_SYS_IMPL_CheckRealTimeMode(pstInputTask) ? E_MI_SYS_TASK_DROP : E_MI_SYS_TASK_RETRY_LATER;

    switch (eTaskStatus) {
    case E_MI_SYS_TASK_RETRY_LATER:
    case E_MI_SYS_TASK_DROP:
        DBG_INFO_L(11036, "EnqueueInputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n",
                   pstRTInfo->comm_name, pstInputTask->pstChnPass->pstDevChn->pstModDev->eModuleId,
                   pstInputTask->pstDevPass->pstModDev->u32DevId, pstInputTask->pstDevPass->s32PassId,
                   pstInputTask->pstChnPass->pstDevChn->u32ChannelId);

        if (pstOutputTask)
            MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstOutputTask);
        break;
    case E_MI_SYS_TASK_DONE:
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, "EnqueueInputTask", pstInputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstInputTask->s64TaskBufContentTimeStampInNS) / 1000);
        if (pstOutputTask) {
            MI_SYS_ChnPass_t *pstChnPass = pstOutputTask->pstChnPass;
            MI_U32 u32InferFrameNumber = pstOutputTask->u32InferFrameNumber;
            MI_S64 s64TaskBufContentTimeStampInNS = pstOutputTask->s64TaskBufContentTimeStampInNS;

            MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(pstRTInfo, pstOutputTask);

            MI_SYS_IMPL_FinishAndReleaseOutputTask(pstRTInfo, pstOutputTask);
            MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, "FinDMADispatch", u32InferFrameNumber,
                                        (mi_sys_get_boot_time_in_ns() - s64TaskBufContentTimeStampInNS) / 1000);
        }
        break;
    case E_MI_SYS_TASK_RUNING:
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstInputTask->pstChnPass, "EnqueueInputTask", pstInputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstInputTask->s64TaskBufContentTimeStampInNS) / 1000);
        break;
    default:
        MI_SYS_BUG_L(11074);
    }

    if (eTaskStatus == E_MI_SYS_TASK_RUNING && pstOutputTask) {
        pstOutputTask->pstDevPass = pstDevPass;
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList);
    }

    return eTaskStatus;
}

static inline mi_sys_InternalChnInputTaskInfo_t *_MI_SYS_IMPL_BuildChnInputTask(MI_SYS_DevPass_t *pstDevPass, MI_S64 s64LEKickoffTimeInNS, MI_U32 u32ChannelId, MI_U32 u32InferFrameNumber)
{
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask = NULL;
    MI_SYS_BufRef_t *pstBufRef;
    MI_U32 u32InputPortNum, index, u32DequeueBufCnt;
    MI_SYS_ModDev_t *pstDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ChnPass_t *pstChnPass;
    struct CamOsListHead_t *pdo_input_queue;

    pstDev = pstDevPass->pstModDev;
    MI_SYS_BUG_ON_L(!pstDev, 11101);
    MI_SYS_BUG_ON_L(pstDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 11102);

    pstInputTask = CamOsMemCacheAlloc(&mi_sys_inputtaskinfo_cachep);
    if (!pstInputTask) {
        DBG_ERR_L(11107, "%s, run out of memory\n", __FUNCTION__);
        return NULL;
    }
    memset(pstInputTask, 0, sizeof(mi_sys_InternalChnInputTaskInfo_t));

    if (pstDevPass->stPassOpsInfo.OnGetPassInputPortNum)
        u32InputPortNum = pstDevPass->stPassOpsInfo.OnGetPassInputPortNum();
    else if (pstDevPass->s32PassId == 0)
        u32InputPortNum = pstDev->u32DevInputPortNum;
    else
        u32InputPortNum = 1;

    MI_SYS_BUG_ON_L(u32ChannelId >= pstDev->u32DevChnNum, 11125);
    MI_SYS_BUG_ON_L(pstDevPass->s32PassId >= pstDev->u32DevPassNum, 11127);
    pstDevChn = &pstDev->astDevChn[u32ChannelId];
    pstChnPass = &pstDevChn->astChnPass[pstDevPass->s32PassId];

    pstInputTask->u64InputTaskPTS = (MI_U64)-1;
    pstInputTask->stInputTaskInfo.u32ChnId = u32ChannelId;
    CAM_OS_INIT_LIST_HEAD(&pstInputTask->list_in_work_queue);
    pstInputTask->pstDevPass = pstDevPass;
    pstInputTask->pstChnPass = pstChnPass;
    pstInputTask->stInputTaskInfo.u32ChnId = pstChnPass->pstDevChn->u32ChannelId;
    pstInputTask->u32InferFrameNumber = u32InferFrameNumber;
    pstInputTask->stInputTaskInfo.phyRamAddr = (MI_PHY)-1;

    if (!CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
        pstInputTask->stInputTaskInfo.bDirectInputTask = TRUE;

    u32DequeueBufCnt = 0;
    for (index = 0; index < u32InputPortNum; index++) {
        MI_SYS_InputPort_t *pstInputPort = &pstChnPass->pstInputPorts[index];

        if (pstInputTask->stInputTaskInfo.bDirectInputTask)
            pdo_input_queue = &pstInputPort->direct_input_queue;
        else
            pdo_input_queue = &pstInputPort->cur_working_input_queue;

        if (CAM_OS_LIST_EMPTY(pdo_input_queue))
            continue;

        pstBufRef = CAM_OS_LIST_FIRST_ENTRY(pdo_input_queue, MI_SYS_BufRef_t, list_in_port);
        if (pstBufRef->uTimeStamp.s64FireTimeStampInNS > s64LEKickoffTimeInNS)
            continue;

        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_port);
        CAM_OS_LIST_DEL_INIT(&pstBufRef->list_in_pass);
        u32DequeueBufCnt++;
        pstInputTask->stInputTaskInfo.u32MaxValidInputPortNum = index + 1;
        pstInputTask->stInputTaskInfo.pastInputPortBufInfo[index] = &pstBufRef->bufinfo;
        if (pstBufRef->bufinfo.u64Pts < pstInputTask->u64InputTaskPTS)
            pstInputTask->u64InputTaskPTS = pstBufRef->bufinfo.u64Pts;
        pstInputTask->u32InferFrameNumber = u32InferFrameNumber;
        pstInputTask->s64TaskBufContentTimeStampInNS = pstBufRef->s64BufContentTimeStampInNS;
        if (pstInputTask->stInputTaskInfo.bDirectInputTask && !pstInputTask->pstDirecBufInfo)
            pstInputTask->pstDirecBufInfo = MI_SYS_IMPL_FindDirectBufInfoByAddr(TRUE, index, &pstBufRef->bufinfo);
    }

    MI_SYS_BUG_ON_L(u32DequeueBufCnt == 0, 11185);
    return pstInputTask;
}

static inline MI_BOOL _MI_SYS_DEVCHN_HWRING(MI_SYS_DevPass_t *pstDevPass, MI_U32 u32ChannelId)
{
    MI_U32 i;
    MI_SYS_ChnPass_t *pstChnPass;

    MI_SYS_BUG_ON_L(u32ChannelId >= pstDevPass->pstModDev->u32DevChnNum, 11194);
    pstChnPass = &pstDevPass->pstModDev->astDevChn[u32ChannelId].astChnPass[pstDevPass->s32PassId];
    MI_SYS_BUG_ON_L(pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 11196);
    MI_SYS_BUG_ON_L(pstChnPass->u32InputPortNum != pstDevPass->u32InputPortNum, 11197);

    for (i = 0; i < pstChnPass->u32InputPortNum; i++) {
        if (pstChnPass->pstInputPorts[i].pstBindPeerOutputPort
            && pstChnPass->pstInputPorts[i].stInferDAGInfo.eInferType == INFER_HWRING) {
            MI_SYS_BUG_ON_L(pstChnPass->pstInputPorts[i].eBindType != E_MI_SYS_BIND_TYPE_HW_RING, 11205);
            return TRUE;
        }
    }
    return FALSE;
}

static inline MI_BOOL MI_IMPL_KickOff_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId, MI_U32 u32PendingInputTaskQuota, MI_BOOL bNeedToPreProcessInqueueTasks)
{
    MI_BOOL bFilterOutHWRingChn = TRUE;
    MI_BOOL bHasHWRingChn = FALSE;
    MI_BOOL bSuccessfulFlushTask = FALSE;
    unsigned long skipedChnMask[2];
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask, *pstInputTmpTask;
    MI_SYS_BufRef_t *pstFirstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;
    MI_S64 s64CurBootTimeInNS;
    MI_U16 u16SWKickoffFence = 0;
    MI_BOOL bNeedUpdateKickoffFence = TRUE;
    MI_U16 u16TaskCnt = 0;
    struct CamOsListHead_t *pdo_input_queue;

    s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, MI_SYS_DEVOPS_KICKOFF_INTERVAL,
                                s64CurBootTimeInNS - pstDevPass->s64LastKickoffTimeStamp);
    pstDevPass->s64LastKickoffTimeStamp = s64CurBootTimeInNS;

    if (u32TargetChannelId == (MI_U32)-1) {
        CAM_OS_BITMAP_CLEAR(skipedChnMask);
    } else {
        MI_SYS_BUG_ON_L(u32TargetChannelId >= MI_SYS_MAX_DEV_CHN_CNT || u32TargetChannelId >= pstDevPass->pstModDev->u32DevChnNum, 11249);
        memset(skipedChnMask, 0xff, sizeof(skipedChnMask));
        CAM_OS_CLEAR_BIT(u32TargetChannelId, skipedChnMask);
    }

KICKOFF_START:
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue) || !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue)) {
        mi_sys_TaskStatus_e eTaskStatus;

        s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        while (1) {
            if (!u32PendingInputTaskQuota) {
                CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
                goto KICKOFF_EXIT;
            }

            if (CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
                pdo_input_queue = &pstDevPass->cur_working_input_queue;
            else
                pdo_input_queue = &pstDevPass->direct_input_queue;

            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, pdo_input_queue, list_in_pass) {
                if (CAM_OS_TEST_BIT(pstFirstBufRef->u32ChannelId, skipedChnMask)) {
                    MI_SYS_BUG_ON_L(pstFirstBufRef->u32ChannelId >= pstDevPass->pstModDev->u32DevChnNum, 11289);
                    continue;
                }
                if (bFilterOutHWRingChn && _MI_SYS_DEVCHN_HWRING(pstDevPass, pstFirstBufRef->u32ChannelId)) {
                    bHasHWRingChn = TRUE;
                    continue;
                }
                if (pstFirstBufRef->uTimeStamp.s64FireTimeStampInNS > s64CurBootTimeInNS)
                    break;
                goto KICKOFF_ONE_TASK;
            }

            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            if (bFilterOutHWRingChn && bHasHWRingChn) {
                MI_SYS_BUG_ON_L(!pstDevPass->stInferDAGInfo.bHasHWRingInInput, 11383);
                bFilterOutHWRingChn = FALSE;
                goto KICKOFF_START;
            }
            goto KICKOFF_EXIT;

KICKOFF_ONE_TASK:
            pstInputTask = _MI_SYS_IMPL_BuildChnInputTask(pstDevPass, s64CurBootTimeInNS,
                                                          pstFirstBufRef->u32ChannelId, pstFirstBufRef->u32InferFrameNumber);
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

            if (bNeedToPreProcessInqueueTasks)
                MI_SYS_ProcessChnPassInqueueTasks(pstRTInfo, pstInputTask->pstChnPass);

            if (!pstInputTask)
                goto KICKOFF_EXIT;

            if (bNeedUpdateKickoffFence) {
                u16SWKickoffFence = _MI_SYS_IMPL_GetNextSWFence(pstRTInfo);
                pstDevPass->u16LastSWKickOffFence = u16SWKickoffFence;
                _MI_SYS_AddDevPassToLaterBarrierList(pstRTInfo, pstInputTask, pstInputTask->u32InferFrameNumber,
                                                     pstInputTask->s64TaskBufContentTimeStampInNS);
            }

            if (pstDevPass->pstLastCmdQ)
                pstInputTask->u16CmdqResetCount = pstDevPass->pstLastCmdQ->u16CmdqResetCount;

            u16TaskCnt++;
            pstInputTask->u16SWKickOffFence = u16SWKickoffFence;
            pstInputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
            pstInputTask->stInputTaskInfo.u16TaskFence = u16SWKickoffFence;
            if (pstDevPass->stPassOpsInfo.BarrierByPass) {
                if (pstDevPass->stPassOpsInfo.BarrierByPass(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                            pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData))
                    bNeedUpdateKickoffFence = FALSE;
            }

            eTaskStatus = _MI_SYS_KickOff_InputTask(pstRTInfo, pstDevPass, pstInputTask);
            if (pstInputTask->pstDirecBufInfo)
                pstInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;

            switch (eTaskStatus) {
            case E_MI_SYS_TASK_DONE:
            case E_MI_SYS_TASK_DROP:
                if (u16TaskCnt == 1 || bNeedUpdateKickoffFence) {
                    bNeedUpdateKickoffFence = TRUE;
                    _MI_SYS_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                }
                u16TaskCnt--;
                bSuccessfulFlushTask = TRUE;
                _MI_SYS_IMPL_FinishAndReleaseInputTask(pstInputTask);
                break;
            case E_MI_SYS_TASK_RETRY_LATER:
                if (u16TaskCnt == 1 || bNeedUpdateKickoffFence) {
                    bNeedUpdateKickoffFence = TRUE;
                    _MI_SYS_RemoveDevPassFromLaterBarrierList(pstRTInfo, pstInputTask->pstChnPass);
                }
                u16TaskCnt--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u32ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->lazzy_rewind_inputtask_list);
                CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);
                break;
            case E_MI_SYS_TASK_RUNING:
                bSuccessfulFlushTask = TRUE;
                u32PendingInputTaskQuota--;
                CAM_OS_SET_BIT(pstInputTask->stInputTaskInfo.u32ChnId, skipedChnMask);
                CamOsTsemDown(&pstDevPass->input_task_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstInputTask->list_in_work_queue, &pstDevPass->input_working_tasklist);
                CamOsTsemUp(&pstDevPass->input_task_semlock);
                break;
            default:
                MI_SYS_BUG_L(11374);
            }

            CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        }
    }

KICKOFF_EXIT:
    CamOsTsemDown(&pstDevPass->lazzy_rewind_inputtask_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstInputTmpTask, &pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue) {
        CAM_OS_LIST_DEL(&pstInputTask->list_in_work_queue);
        _MI_SYS_IMPL_RewindAndReleaseInputTask(pstInputTask);
    }
    CamOsTsemUp(&pstDevPass->lazzy_rewind_inputtask_semlock);

    return bSuccessfulFlushTask;
}

MI_BOOL MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    if (pstDevPass->stInferDAGInfo.bFinalDelayInferenceNode) {
        if (pstRTInfo->bRenderDelayProcDevPassPhase != TRUE) {
            MI_SYS_BUG_ON_L(pstRTInfo->pstDelayProcDevPass && pstRTInfo->pstDelayProcDevPass != pstDevPass, 11412);
            pstRTInfo->pstDelayProcDevPass = pstDevPass;
            return TRUE;
        } else {
            MI_SYS_BUG_ON_L(pstRTInfo->pstDelayProcDevPass != pstDevPass, 11418);
        }
    }

    MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(pstDevPass, TRUE);
    if (pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive) {
        MI_IMPL_Notify_PulseBufReady(pstRTInfo, pstDevPass);
        return TRUE;
    }
    MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(pstRTInfo, pstDevPass, TRUE);
    return MI_IMPL_KickOff_DevPassInputBufs(pstRTInfo, pstDevPass, u32TargetChannelId, (MI_U32)-1, FALSE);
}

static inline void _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo)
{
    MI_SYS_DevPass_t *pstDevPass;

    while (!CAM_OS_LIST_EMPTY(&pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList)) {
        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask =
            CAM_OS_LIST_FIRST_ENTRY(&pstRTInfo->stDMABasedLowLatencyOutputTaskPendingList,
                                    mi_sys_InternalChnOutputTaskInfo_t, list_in_work_queue);

        CAM_OS_LIST_DEL(&pstOutputTask->list_in_work_queue);
        pstDevPass = pstOutputTask->pstDevPass;
        MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(pstRTInfo, pstOutputTask);
        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_ADD_TAIL(&pstOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
    }
}

static inline void _MI_SYS_ProcessDelayTasks_n_KickOff(mi_sys_DevPassRTInfo_t *pstRTInfo, mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask)
{
    MI_SYS_DevPass_t *pstDevPass, *pstDevPassTmp;

    MI_SYS_BUG_ON_L(pstRTInfo->bRenderDelayProcDevPassPhase, 11456);

    _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    if (pstRTInfo->pstDelayProcDevPass) {
        pstRTInfo->bRenderDelayProcDevPassPhase = TRUE;
        MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(pstRTInfo, pstRTInfo->pstDelayProcDevPass, (MI_U32)-1);
        pstRTInfo->pstDelayProcDevPass = NULL;
        pstRTInfo->bRenderDelayProcDevPassPhase = FALSE;
    }

    _MI_SYS_RescursivelyKickoffDMABasedSyncInferOutputTasks(pstRTInfo);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevPass, pstDevPassTmp, &pstRTInfo->list_of_later_barrier_devpass, listhead_in_later_barrier_list) {
        MI_SYS_PERF_STATIC_CALL_L(11474, pstDevPass->pstLastNeedToBarrierChnPass, MI_SYS_CHNOPS_BARRIER_INPUTTASK,
                                       4000000, "BarrierInputTask",
                                       pstDevPass->stPassOpsInfo.BarrierInputTask(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                  pstDevPass->pstLastBarrierInputTaskInfo,
                                                                                  pstDevPass->pstLastBarrierOutputTaskInfo,
                                                                                  pstDevPass->pstModDev->pUsrData));
        pstDevPass->pstModDev->astDevChn[pstDevPass->pstLastBarrierInputTaskInfo->u32ChnId].u32BarrierTaskCnt++;
        MI_SYS_BUG_ON_L(!pstDevPass->pstLastNeedToBarrierChnPass || pstDevPass->pstLastNeedToBarrierChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 11480);
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstDevPass->pstLastNeedToBarrierChnPass, "BarrierInputTask",
                                    pstDevPass->u32LastBarrierInferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastTaskBufContentTimeStampInNS) / 1000);
        if (pstRTInfo->pCmdInf)
            MI_SYS_IMPL_UpdateFence(pstRTInfo->pCmdInf, pstDevPass->u16LastSWKickOffFence);
        pstDevPass->pstLastNeedToBarrierChnPass = NULL;
        CAM_OS_LIST_DEL_INIT(&pstDevPass->listhead_in_later_barrier_list);
    }

    if (pstAsyncOutputTask) {
        MI_SYS_BUG_ON_L(pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__ || !pstAsyncOutputTask->pstChnPass->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask, 11496);
        MI_SYS_PERF_STATIC_CALL_L(11499, pstAsyncOutputTask->pstChnPass, MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK,
                                       4000000, "BarrierAsyncOutputTask",
                                       pstAsyncOutputTask->pstDevPass->stPassOpsInfo.BarrierAsyncOutputTask(MI_SYS_IMPL_GetBarrierPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                                             &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                                             pstAsyncOutputTask->pstDevPass->pstModDev->pUsrData));
        pstAsyncOutputTask->pstChnPass->pstDevChn->u32BarrierTaskCnt++;
        if (pstRTInfo->pCmdInf)
            MI_SYS_IMPL_UpdateFence(pstRTInfo->pCmdInf, pstAsyncOutputTask->pstDevPass->u16LastSWKickOffFence);
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, "BarrierAsyncOutputTask",
                                    pstAsyncOutputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstAsyncOutputTask->s64TaskBufContentTimeStampInNS) / 1000);
    }

    if (pstRTInfo->pCmdInf)
        MI_SYS_IMPL_KickOffCMDQ(pstRTInfo->pCmdInf);
}

MI_S32 MI_SYS_IMPL_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_BufRef_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_BufRef_t *pstNewBufRef;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S64 s64CurBootTimeInNS;

    MI_SYS_BUG_ON_L(!pstCurInputPort, 11530);

    CamOsTsemDown(&pstCurInputPort->stPortStateSemlock);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstCurInputPort)) {
        CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);
        return ret;
    }

    if (g_bSramChange && pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE) {
        if (CamOsAtomicRead(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt) + 1
            >= CamOsAtomicRead(&pstPearOutputPort->totalOutputPortInUsedBuf)) {
            CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);
            DBG_WRN_L(11543, "Sram doning change, drop enqueue buf\n");
            return ret;
        }
    }

    pstNewBufRef = mi_sys_dup_bufref(pstBufRef,
                                     bFromUsrInject ? _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc : _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc,
                                     pstCurInputPort, pstCurInputPort->pstChnPass->pstDevChn->u32ChannelId);
    pstDevPass = pstCurInputPort->pstDevPass;
    if (!pstNewBufRef) {
        CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);
        return MI_ERR_SYS_NOMEM;
    }

    if (bFromUsrInject) {
        MI_SYS_BUG_ON_L(pstPearOutputPort || pstRTInfo, 11558);
        pstNewBufRef->u32EnqueueInferPulseIndex = (MI_U32)-1;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueueInjectBufCnt);
    } else {
        MI_SYS_BUG_ON_L(!pstPearOutputPort || !pstRTInfo, 11564);
        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag)
            pstNewBufRef->u32EnqueueInferPulseIndex = (MI_U32)-1;
        else
            pstNewBufRef->u32EnqueueInferPulseIndex = pstRTInfo->u32InferPulseIndex;
        CamOsAtomicIncReturn(&pstCurInputPort->usrInputPortBufQueuePipeInBufCnt);
    }

    CamOsTsemUp(&pstCurInputPort->stPortStateSemlock);

    s64CurBootTimeInNS = mi_sys_get_boot_time_in_ns();
    MI_SYS_BUG_ON_L(pstPearOutputPort && (pstCurInputPort->pstBindPeerOutputPort != pstPearOutputPort), 11582);

    pstNewBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurBootTimeInNS;
    CamOsTsemDown(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstCurInputPort)) {
        CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
        mi_sys_release_bufref(pstNewBufRef);
        return ret;
    }
    CAM_OS_LIST_ADD_TAIL(&pstNewBufRef->list_in_pass, &pstDevPass->new_pulse_fifo_inputqueue);
    pstDevPass->bNewInputEnqueueEvent = TRUE;
    CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag || pstCurInputPort->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE) {
        MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(pstDevPass, FALSE);
        MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(pstRTInfo, pstDevPass, FALSE);
    }

    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);

    return ret;
}

static void MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(MI_SYS_DevPass_t *pstDevPass, MI_BOOL bDropLastPendingTasks)
{
    MI_SYS_BufRef_t *pstFirstBufRef, *pstTempBufRef;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue))
        return;

    CamOsTsemDown(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CamOsTsemDown(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    if (bDropLastPendingTasks) {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
            CAM_OS_LIST_DEL(&pstFirstBufRef->list_in_pass);
            _MI_SYS_IMPL_FlushNReleaseBuf(pstFirstBufRef);
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->new_pulse_fifo_inputqueue, list_in_pass) {
        CAM_OS_LIST_DEL(&pstFirstBufRef->list_in_pass);
        CAM_OS_LIST_ADD_TAIL(&pstFirstBufRef->list_in_pass, &pstDevPass->next_todo_pulse_inputqueue);
    }
    CamOsTsemUp(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);

    pstDevPass->s64LastNextToDoQueueApplyTimeStamp = mi_sys_get_boot_time_in_ns();
    pstDevPass->u32NextToDoQueueSequenceNumber++;
}

static inline void MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_BOOL bNeedToBarrier)
{
    MI_SYS_BufRef_t *pstFirstBufRef;
    MI_SYS_BufRef_t *pstTempBufRef;

    if (CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue))
        return;

    CamOsTsemDown(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFirstBufRef, pstTempBufRef, &pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
        MI_SYS_InputPort_t *pstInputPort = pstFirstBufRef->pCBData;

        CAM_OS_LIST_DEL(&pstFirstBufRef->list_in_pass);
        MI_SYS_BUG_ON_L(!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__, 11653);
        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        _MI_SYS_IMPL_AddToListTail(pstFirstBufRef, &pstDevPass->cur_working_input_queue,
                                   offsetof(MI_SYS_BufRef_t, list_in_pass), FALSE);
        _MI_SYS_IMPL_AddToListTail(pstFirstBufRef, &pstInputPort->cur_working_input_queue,
                                   offsetof(MI_SYS_BufRef_t, list_in_port), TRUE);
        if (pstFirstBufRef->onRelCB == _MI_SYS_IMPL_InputPortOnPipeInBufRefRelFunc)
            _MI_SYS_IMPL_DupBufrefIntoBindInQueue(pstInputPort, pstFirstBufRef);
        else if (pstFirstBufRef->onRelCB == _MI_SYS_IMPL_InputPortOnUserInjectBufRefRelFunc)
            _MI_SYS_IMPL_DupBufrefIntoInjectQueue(pstInputPort, pstFirstBufRef);
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
    }
    CamOsTsemUp(&pstDevPass->next_todo_pulse_inputqueque_semlock);

    _MI_SYS_IMPL_DevChnPassPerf(pstDevPass, MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY,
                                mi_sys_get_boot_time_in_ns() - pstDevPass->s64LastKickoffTimeStamp);
}

static inline MI_BOOL _MI_SYS_IMPL_IsChnOuputPortUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;

    MI_SYS_BUG_ON_L(pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 11701);

    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
        return TRUE;

    for (i = 0; i < pstChnPass->u32OutputPortNum; i++) {
        if (!CAM_OS_LIST_EMPTY(&pstChnPass->pstOutputPorts[i].stBindPeerInputPortList)
            || pstChnPass->pstOutputPorts[i].u32UsrFifoCount)
            return TRUE;
    }
    return FALSE;
}

static inline void _MI_SYS_UpdateDevChnVirtRunCount(MI_SYS_ModDev_t *pstModDev, MI_SYS_DevChn_t *pstDevChn)
{
    int i;

    MI_SYS_BUG_ON_L(!pstModDev, 11723);
    MI_SYS_BUG_ON_L(!pstDevChn, 11724);
    pstDevChn->u32VirtRunCount = (pstDevChn->u32VirtRunCount + 1) % 2;
    if (pstDevChn->u32VirtRunCount == 0)
        return;

    for (i = 0; i < pstModDev->u32DevChnNum; i++) {
        if (pstModDev->astDevChn[i].bChnEnable) {
            if (pstModDev->astDevChn[i].u32VirtRunCount != 1)
                return;
        }
    }

    for (i = 0; i < pstModDev->u32DevChnNum; i++) {
        if (pstModDev->astDevChn[i].bChnEnable)
            pstModDev->astDevChn[i].u32VirtRunCount = 0;
    }
}

MI_BOOL _MI_SYS_IMPL_TryProcessAsyncOutputTask(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_S32 ret, i;
    bool bNoEnabledChannel = TRUE;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_U32 u32MaxValidOutputPortNum;
    mi_sys_ChnTaskOutBufConfig_t stOutputTaskBufConfig;
    mi_sys_InternalChnOutputTaskInfo_t *pstAsyncOutputTask = NULL;
    mi_sys_TaskStatus_e eTaskStatus;
    MI_SYS_ChnPass_t *pstChnPass;
    CAM_OS_DECLARE_BITMAP(pickedChnBitMap, MI_SYS_MAX_DEV_CHN_CNT);
    MI_SYS_DevChn_t *pstDevChn;
    MI_BOOL bDidSomeProgress = FALSE;
    MI_U32 u32CurLoopCnt;
    MI_U32 u32CurChnIdx;
    MI_U32 u32TargetChn = 0;
    MI_U32 u32MinVirtRunCount;
    MI_U32 u32TaskCount = 0;

    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass->s32PassId;

    MI_SYS_BUG_ON_L(!pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig, 11777);
    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 11778);

    for (i = 0; i < pstModDev->u32DevChnNum; i++) {
        MI_SYS_BUG_ON_L(pstModDev->astDevChn[i].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__, 11782);
        if (pstModDev->astDevChn[i].bChnEnable
            && (!pstModDev->bEnableChnIsrCheck || CamOsAtomicRead(&pstModDev->astDevChn[i].chnIsrDone) > 0)) {
            MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[i].astChnPass[s32PassId];

            MI_SYS_BUG_ON_L(pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 11787);
            MI_SYS_ProcessChnPassInqueueTasks(pstRTInfo, pstChnPass);
            bNoEnabledChannel = FALSE;
            if (pstModDev->bEnableChnIsrCheck)
                CamOsAtomicDecReturn(&pstModDev->astDevChn[i].chnIsrDone);
        }
    }

    if (bNoEnabledChannel)
        MI_SYS_IMPL_DequeueInputOutputTasks(pstRTInfo, pstDevPass);

    if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        MI_SYS_IMPL_FinishOutputTasks(pstRTInfo, pstDevPass, (MI_U32)-1);

    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0) {
        mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask;
        mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask;

        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue)
        {
            u32TaskCount++;
        }
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count == u32TaskCount)
            return FALSE;
    }

    CAM_OS_BITMAP_CLEAR(pickedChnBitMap);
    for (u32CurLoopCnt = 0; u32CurLoopCnt < pstModDev->u32DevChnNum; u32CurLoopCnt++) {
        if (!pstModDev->astDevChn[u32CurLoopCnt].bChnEnable)
            continue;

        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;

        u32MinVirtRunCount = 2;
        for (u32CurChnIdx = 0; u32CurChnIdx < pstModDev->u32DevChnNum; u32CurChnIdx++) {
            if (!pstModDev->astDevChn[u32CurChnIdx].bChnEnable)
                continue;

            if (pstModDev->astDevChn[u32CurChnIdx].u32VirtRunCount < u32MinVirtRunCount
                && !CAM_OS_TEST_BIT(u32CurChnIdx, pickedChnBitMap)) {
                u32MinVirtRunCount = pstModDev->astDevChn[u32CurChnIdx].u32VirtRunCount;
                u32TargetChn = u32CurChnIdx;
            }
        }

        if (u32MinVirtRunCount == 2)
            break;

        MI_SYS_BUG_ON_L(u32TargetChn >= pstModDev->u32DevChnNum, 11852);
        CAM_OS_SET_BIT(u32TargetChn, pickedChnBitMap);
        _MI_SYS_UpdateDevChnVirtRunCount(pstModDev, &pstModDev->astDevChn[u32TargetChn]);

        memset(&stOutputTaskBufConfig, 0, sizeof(stOutputTaskBufConfig));
        stOutputTaskBufConfig.u32ChnId = u32TargetChn;

        MI_SYS_PERF_STATIC_CALL_L(11862, &pstModDev->astDevChn[stOutputTaskBufConfig.u32ChnId].astChnPass[s32PassId],
                                  MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK, 2000000, "OnPollingAsyncOutputTaskConfig",
                                  ret = pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &stOutputTaskBufConfig, TRUE, pstDevPass->pstModDev->pUsrData));

        pstDevChn = &pstDevPass->pstModDev->astDevChn[u32TargetChn];
        if (ret == MI_SUCCESS) {
            u32MaxValidOutputPortNum = 0;
            pstDevChn->au32PreTaskCnt[E_MI_SYS_TASK_PREPARE_SUCCESS]++;
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                if (stOutputTaskBufConfig.bNeedAllocOutputBuf[i]) {
                    u32MaxValidOutputPortNum = i + 1;
                    stOutputTaskBufConfig.astOutputPortPerfBufConfig[i].u64TargetPts = (MI_U64)-1;
                }
            }

            MI_SYS_BUG_ON_L(u32MaxValidOutputPortNum == 0, 11881);

            MI_SYS_BUG_ON_L(stOutputTaskBufConfig.u32ChnId >= pstModDev->u32DevChnNum, 11883);
            pstChnPass = &pstModDev->astDevChn[stOutputTaskBufConfig.u32ChnId].astChnPass[s32PassId];
            if (!_MI_SYS_IMPL_IsChnOuputPortUsed(pstChnPass)) {
                DBG_INFO_L(11887, "the chn[Mod:%d Dev:%d Chn:%d] output port is not used\n",
                           pstModDev->eModuleId, pstModDev->u32DevId, stOutputTaskBufConfig.u32ChnId);
            } else {
                pstAsyncOutputTask = CamOsMemCacheAlloc(&mi_sys_outputtaskinfo_cachep);
                if (!pstAsyncOutputTask) {
                    DBG_ERR_L(11895, "Alloc mi_sys_innerChnOutputTaskInfo_t from slab Faild\n");
                    continue;
                }

                memset(pstAsyncOutputTask, 0, sizeof(*pstAsyncOutputTask));
                pstAsyncOutputTask->pstDevPass = pstDevPass;
                pstAsyncOutputTask->pstChnPass = pstChnPass;
                pstAsyncOutputTask->stOutputTaskInfo.u32ChnId = stOutputTaskBufConfig.u32ChnId;
                pstAsyncOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum = u32MaxValidOutputPortNum;
                pstAsyncOutputTask->u32InferFrameNumber = pstRTInfo->u32AsyncOutputAccumFrameNumber;
                pstAsyncOutputTask->s64TaskBufContentTimeStampInNS = mi_sys_get_boot_time_in_ns();
                pstAsyncOutputTask->stOutputTaskInfo.phyRamAddr = (MI_PHY)-1;

                MI_SYS_BUG_ON_L(pstAsyncOutputTask->stOutputTaskInfo.u32MaxValidOutputPortNum > pstAsyncOutputTask->pstChnPass->u32OutputPortNum, 11909);

                CAM_OS_INIT_LIST_HEAD(&pstAsyncOutputTask->list_in_work_queue);

                if (pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf) {
                    MI_BOOL bNeedSram = FALSE, bUsePreDevBuf = FALSE, bAllowPreemptionSram;
                    MI_U32 u32SramSize = 0;

                    pstDevPass->pstModDev->astModuleDevOps.onConfigSramBuf(pstDevPass->pstModDev, pstDevPass->pstModDev->u32DevId,
                                                                           &bNeedSram, &u32SramSize, &bUsePreDevBuf);
                    if (bNeedSram) {
                        bAllowPreemptionSram = pstDevPass->pstModDev->astModuleDevOps.AllowPreemptionSram(pstDevPass->pstModDev,
                                                                                                          pstDevPass->pstModDev->u32DevId);
                        ret = MI_SYS_PreAllocSramBuf(pstDevPass->pstModDev, u32SramSize, bAllowPreemptionSram);
                        if (ret != MI_SUCCESS) {
                            MI_SYS_MEMSET_LINE_L(pstAsyncOutputTask, 11935);
                            CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstAsyncOutputTask);
                            DBG_INFO_L(11937, "_MI_SYS_IMPL_PrepareOutputTaskBuf() Faild in[%d]n", CamOsThreadGetID());
                            pstAsyncOutputTask = NULL;
                            continue;
                        }
                        pstAsyncOutputTask->stOutputTaskInfo.eRam = pstDevPass->pstModDev->stDevSramInfo.eSram;
                        pstAsyncOutputTask->stOutputTaskInfo.phyRamAddr = pstDevPass->pstModDev->stDevSramInfo.phySramAddr;
                        pstAsyncOutputTask->stOutputTaskInfo.u32RamSize = pstDevPass->pstModDev->stDevSramInfo.u32SramSize;
                    } else {
                        if (pstDevPass->pstModDev->stDevSramInfo.bIsAllocDev)
                            MI_SYS_FreeSramBuf(pstDevPass->pstModDev);
                    }
                }

                MI_SYS_BUG_ON_L(!pstAsyncOutputTask->pstChnPass || pstAsyncOutputTask->pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 11948);
                MI_SYS_BUG_ON_L(!pstAsyncOutputTask->pstChnPass->pstDevChn || pstAsyncOutputTask->pstChnPass->pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__, 11950);
                MI_SYS_BUG_ON_L(!pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev || pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 11952);

                ret = _MI_SYS_IMPL_PrepareOutputTaskBuf(NULL, pstAsyncOutputTask, &stOutputTaskBufConfig);
                if (ret == MI_SUCCESS) {
                    MI_U16 u16SWKickoffFence;

                    pstRTInfo->u32InferPulseIndex = (pstRTInfo->u32InferPulseIndex == (MI_U32)-2) ? 1 : pstRTInfo->u32InferPulseIndex + 2;
                    pstRTInfo->u32InferSequenceNumber = 0;

                    if (pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo) {
                        pstDevPass->stPassOpsInfo.OnPrepareAsyncOutputTaskMetaInfo(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                                                   &pstAsyncOutputTask->stOutputTaskInfo,
                                                                                   pstDevPass->pstModDev->pUsrData);
                    }

                    MI_SYS_Kickoff_RealTime_OutputTasks(pstRTInfo, pstAsyncOutputTask);

                    u16SWKickoffFence = _MI_SYS_IMPL_GetNextSWFence(pstRTInfo);
                    pstAsyncOutputTask->u16SWKickOffFence = u16SWKickoffFence;
                    pstAsyncOutputTask->pKickoffCmdInf = pstRTInfo->pCmdInf;
                    pstDevPass->u16LastSWKickOffFence = u16SWKickoffFence;
                    pstAsyncOutputTask->stOutputTaskInfo.u16TaskFence = u16SWKickoffFence;

                    MI_SYS_PERF_STATIC_CALL_L(11977, pstAsyncOutputTask->pstChnPass, MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK, 4000000,
                                              "EnqueueAsyncOutputTask",
                                              eTaskStatus = pstDevPass->stPassOpsInfo.EnqueueAsyncOutputTask(
                                                  MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                  &pstAsyncOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));

                    pstAsyncOutputTask->pstChnPass->pstDevChn->au32EnqTaskCnt[eTaskStatus]++;
                    pstAsyncOutputTask->u32EqueueJiffies = CamOsGetJiffies();
                    pstAsyncOutputTask->u32LastWarningJiffies = CamOsGetJiffies();
                    MI_SYS_InferGraph_RecAction(pstRTInfo, pstAsyncOutputTask->pstChnPass, "EnqueueAsyncOutputTask",
                                                pstAsyncOutputTask->u32InferFrameNumber,
                                                (mi_sys_get_boot_time_in_ns() - pstAsyncOutputTask->s64TaskBufContentTimeStampInNS) / 1000);

                    if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER || eTaskStatus == E_MI_SYS_TASK_DROP) {
                        DBG_INFO_L(11991, "EnqueueAsyncOutputTask() Faild in[%s] for eModuleId%d, DevId%d, PassId%d, ChnId%d\n",
                                   pstRTInfo->comm_name, pstAsyncOutputTask->pstChnPass->pstDevChn->pstModDev->eModuleId,
                                   pstAsyncOutputTask->pstDevPass->pstModDev->u32DevId, pstAsyncOutputTask->pstDevPass->s32PassId,
                                   pstAsyncOutputTask->pstChnPass->pstDevChn->u32ChannelId);
                        MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                        pstAsyncOutputTask = NULL;
                    } else {
                        MI_SYS_Kickoff_DMABasedLowLatency_OutputTasks(pstRTInfo, pstAsyncOutputTask);
                        pstRTInfo->u32AsyncOutputAccumFrameNumber++;
                        if (eTaskStatus == E_MI_SYS_TASK_DONE) {
                            MI_SYS_ChnPass_t *pstChnPass = pstAsyncOutputTask->pstChnPass;
                            MI_U32 u32InferFrameNumber = pstAsyncOutputTask->u32InferFrameNumber;
                            MI_S64 s64TaskBufContentTimeStampInNS = pstAsyncOutputTask->s64TaskBufContentTimeStampInNS;

                            MI_SYS_IMPL_FinishAndReleaseOutputTask(pstRTInfo, pstAsyncOutputTask);
                            pstAsyncOutputTask = NULL;
                            MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, "FinDMADispatch", u32InferFrameNumber,
                                                        (mi_sys_get_boot_time_in_ns() - s64TaskBufContentTimeStampInNS) / 1000);
                        }
                    }
                } else {
                    MI_SYS_MEMSET_LINE_L(pstAsyncOutputTask, 12016);
                    CamOsMemCacheFree(&mi_sys_outputtaskinfo_cachep, pstAsyncOutputTask);
                    DBG_INFO_L(12018, "_MI_SYS_IMPL_PrepareOutputTaskBuf [Mod:%d Dev:%d Chn:%d] ret = %d\n",
                               pstModDev->eModuleId, pstModDev->u32DevId, stOutputTaskBufConfig.u32ChnId, ret);
                    pstAsyncOutputTask = NULL;
                }
            }
        } else {
            pstDevChn->au32PreTaskCnt[E_MI_SYS_TASK_PREPARE_BUSY]++;
            DBG_INFO_L(12026, "OnPollingAsyncOutputTaskConfig [Mod:%d Dev:%d Chn:%d] ret = %d\n",
                       pstModDev->eModuleId, pstModDev->u32DevId, stOutputTaskBufConfig.u32ChnId, ret);
        }

        if (pstAsyncOutputTask) {
            _MI_SYS_ProcessDelayTasks_n_KickOff(pstRTInfo, pstAsyncOutputTask);

            if (eTaskStatus == E_MI_SYS_TASK_RUNING) {
                CamOsTsemDown(&pstDevPass->output_task_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstAsyncOutputTask->list_in_work_queue, &pstDevPass->output_working_tasklist);
                CamOsTsemUp(&pstDevPass->output_task_semlock);
                pstAsyncOutputTask = NULL;
                bDidSomeProgress = TRUE;
                if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0) {
                    u32TaskCount++;
                    if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count == u32TaskCount)
                        return FALSE;
                }
            }
        }
    }

    return bDidSomeProgress;
}

typedef struct stTimerMonitor_Info_s
{
    CamOsThread *pTask;
    CamOsTimer_t *pCurTimer;
    MI_SYS_DevPass_t *pstDevPass;
} stTimerMonitor_Info_t;

static void mi_sys_worker_thread_timeout_monitor(long unsigned int data)
{
    stTimerMonitor_Info_t *pstTimerInfo = (stTimerMonitor_Info_t *)data;

    DBG_WRN_L(12068, "mod%u dev%u pass%u infer timeout for 10 seconds\n", pstTimerInfo->pstDevPass->pstModDev->eModuleId,
              pstTimerInfo->pstDevPass->pstModDev->u32DevId, pstTimerInfo->pstDevPass->s32PassId);
    CamOsTimerModify(pstTimerInfo->pCurTimer, 2000);
}

static int mi_sys_internal_async_output_worker_thread(void *pstDevParam)
{
    MI_BOOL bDidSomeProgress;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_S64 s64CurTimeInNS;
    MI_U32 lastWRNJiffiess = CamOsGetJiffies();
    CamOsTimer_t monitorTimer;
    stTimerMonitor_Info_t timerInfo;

    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass - pstModDev->astDevPass;

    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 12090);

    stRTInfo.pCmdInf = NULL;
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.list_of_later_barrier_devpass);
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.stDMABasedLowLatencyOutputTaskPendingList);
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex = 0;
    stRTInfo.u32AsyncOutputAccumFrameNumber = 0;
    stRTInfo.u32InferSequenceNumber = 0;
    memset(stRTInfo.comm_name, 0, sizeof(stRTInfo.comm_name));
    CamOsThreadGetName(NULL, stRTInfo.comm_name, sizeof(stRTInfo.comm_name) - 1);

    CamOsTimerInit(&monitorTimer);

    timerInfo.pTask = NULL;
    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pstDevPass = pstDevPass;

    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, mi_sys_worker_thread_timeout_monitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK) {
        CamOsTimerModify(&monitorTimer, 10000);

        if (!pstDevPass->stPassOpsInfo.OnPollingAsyncOutputTaskConfig || !pstDevPass->u32InputPortNum)
            MI_SYS_BUG_L(12111);

        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;
        stRTInfo.bMainWorkerThread = FALSE;
        MI_SYS_InferGraph_ReadLock();
        bDidSomeProgress = _MI_SYS_IMPL_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass);
        MI_SYS_InferGraph_ReadUnlock();

        if (!bDidSomeProgress) {
            MI_U32 u32ISRCnt = pstDevPass->u32ISRCnt;

            CamOsConditionTimedWait(&pstDevPass->output_thread_waitqueue,
                                    pstDevPass->bInternalInputDequeueEvent || pstDevPass->u32ISRCnt != u32ISRCnt, 100);

            pstDevPass->bInternalInputDequeueEvent = FALSE;

            if (CamOsJiffiesDiff(lastWRNJiffiess, CamOsGetJiffies()) >= CamOsGetHz() * 5) {
                lastWRNJiffiess = CamOsGetJiffies();
                s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
                if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL) {
                    DBG_INFO_L(12145, "[%s]ROOT module%d pass %d no wakeup event for more than 5 seconds!\n",
                               stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId);
                }
            }
        }
    }

    stRTInfo.pCmdInf = NULL;
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex = (stRTInfo.u32InferPulseIndex == (MI_U32)-2) ? 1 : stRTInfo.u32InferPulseIndex + 2;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.bMainWorkerThread = FALSE;
    CamOsTimerDelete(&monitorTimer);

    CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
    CamOsTsemUp(&mi_sys_global_devLastCmdqLock);

    return 0;
}

static inline MI_BOOL _MI_SYS_IMPL_MainWorkerThreadHasJobs(MI_SYS_DevPass_t *pstDevPass, MI_U32 lastISRCnt, MI_BOOL *pbBufTaskPending)
{
    *pbBufTaskPending = TRUE;
    if (!CAM_OS_LIST_EMPTY(&pstDevPass->new_pulse_fifo_inputqueue)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->next_todo_pulse_inputqueue)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist)
        || !CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
        return TRUE;

    *pbBufTaskPending = FALSE;

    if (pstDevPass->u32ISRCnt != lastISRCnt)
        return TRUE;

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_SelfThreadDrive(MI_SYS_DevPass_t *pstDevPass)
{
    return pstDevPass->stInferDAGInfo.bFinalRenderRootFlag || pstDevPass->stInferDAGInfo.bUseDevForceSelfThreadDrive;
}

static MI_BOOL _MI_SYS_IMPL_IsRealtimeSlaveEvent(MI_SYS_DevPass_t *pstDevPass, MI_U32 u32ISRCnt)
{
    return pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_VENC && pstDevPass->u32ISRCnt != u32ISRCnt;
}

static MI_SYS_InputPort_t *_MI_SYS_IMPL_GetRealtimeInputPort(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U32 i;

    for (i = 0; i < pstChnPass->u32InputPortNum; i++) {
        if (pstChnPass->pstInputPorts[i].pstBindPeerOutputPort
            && pstChnPass->pstInputPorts[i].eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            return &pstChnPass->pstInputPorts[i];
    }
    return NULL;
}

static void _MI_SYS_IMPL_WakeupRealtimeRoot(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *pstModDev = pstDevPass->pstModDev;
    MI_U32 i;

    for (i = 0; i < pstModDev->u32DevChnNum; i++) {
        MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[i].astChnPass[pstDevPass->s32PassId];
        MI_SYS_InputPort_t *pstInputPort = _MI_SYS_IMPL_GetRealtimeInputPort(pstChnPass);

        if (!pstInputPort)
            continue;

        while (pstInputPort) {
            pstChnPass = pstInputPort->pstBindPeerOutputPort->pstChnPass;
            pstInputPort = _MI_SYS_IMPL_GetRealtimeInputPort(pstChnPass);
        }

        if (pstChnPass->pstDevPass->u32InputPortNum) {
            pstChnPass->pstDevPass->bRealtimeSlaveEvent = TRUE;
            CamOsConditionWakeUpAll(&pstChnPass->pstDevPass->input_thread_waitqueue);
        }
    }
}

static int mi_sys_internal_main_worker_thread(void *pstDevParam)
{
    MI_S32 ret;
    MI_S64 s64CurTimeInNS, s64TimeToSleepInNS;
    MI_SYS_BufRef_t *pstBufRef;
    mi_sys_DevPassRTInfo_t stRTInfo;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pstDevParam;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;
    MI_U32 u32PendingInputTaskCnt;
    struct CamOsListHead_t *pos;
    MI_U32 lastWRNJiffiess = CamOsGetJiffies();
    CamOsTimer_t monitorTimer;
    stTimerMonitor_Info_t timerInfo;
    MI_BOOL bBufTaskPending;
    MI_U32 u32LastTaskJiffies = CamOsGetJiffies();
    MI_U32 u32MaxConcurrentInputTaskCnt;
    MI_U32 u32SlaveISRCnt = pstDevPass->u32ISRCnt;

    pstModDev = pstDevPass->pstModDev;
    s32PassId = pstDevPass->s32PassId;
    MI_SYS_BUG_ON_L(s32PassId >= pstModDev->u32DevPassNum, 12213);
    pstDevPass->u32WorkerThreadStartJiffies = CamOsGetJiffies();
    pstDevPass->bInternalInputDequeueEvent = FALSE;
    pstDevPass->bRealtimeSlaveEvent = FALSE;

    stRTInfo.pCmdInf = NULL;
    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.list_of_later_barrier_devpass);
    CAM_OS_INIT_LIST_HEAD(&stRTInfo.stDMABasedLowLatencyOutputTaskPendingList);
    stRTInfo.u32InferPulseIndex = 0;
    stRTInfo.u32AsyncOutputAccumFrameNumber = 0;
    stRTInfo.u32InferSequenceNumber = 0;
    memset(stRTInfo.comm_name, 0, sizeof(stRTInfo.comm_name));
    CamOsThreadGetName(NULL, stRTInfo.comm_name, sizeof(stRTInfo.comm_name) - 1);

    CamOsTimerInit(&monitorTimer);

    timerInfo.pCurTimer = &monitorTimer;
    timerInfo.pTask = NULL;
    timerInfo.pstDevPass = pstDevPass;

    CamOsTimerAdd(&monitorTimer, 10000, &timerInfo, mi_sys_worker_thread_timeout_monitor);

    while (CamOsThreadShouldStop() != CAM_OS_OK) {
        MI_U32 u32ISRCnt = pstDevPass->u32ISRCnt;

        CamOsTimerModify(&monitorTimer, 10000);
        pstDevPass->bNewInputEnqueueEvent = 0;

        MI_SYS_InferGraph_ReadLock();

        if (!_MI_SYS_IMPL_SelfThreadDrive(pstDevPass)) {
            if (stRTInfo.pCmdInf) {
                CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
                if (pstDevPass->pstLastCmdQ == stRTInfo.pCmdInf) {
                    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
                    MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
                    DBG_KMSG_L(12250, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                               __FUNCTION__, 12250, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                               pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
                    pstDevPass->pstLastCmdQ = NULL;
                }
                pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr = 0;
                MI_SYS_IMPL_PutCMDQ(stRTInfo.pCmdInf);
                stRTInfo.pCmdInf = NULL;
                CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
            }

            if (_MI_SYS_IMPL_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending) && bBufTaskPending) {
                if (CamOsAtomicRead(&pstDevPass->stInferDAGInfo.bindCnt)
                    && CamOsJiffiesDiff(pstDevPass->last_inputbuf_process_tick, CamOsGetJiffies()) >= CamOsGetHz()) {
                    DBG_WRN_L(12272, "[%s] NON-SelfDrive module mod%d pass%d input buffer has not been processed for more than 1 seconds!\n",
                              stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId);
                    pstDevPass->last_inputbuf_process_tick = CamOsGetJiffies();
                }
            }

            if (_MI_SYS_IMPL_IsRealtimeSlaveEvent(pstDevPass, u32SlaveISRCnt)) {
                u32SlaveISRCnt = pstDevPass->u32ISRCnt;
                _MI_SYS_IMPL_WakeupRealtimeRoot(pstDevPass);
            }

            MI_SYS_InferGraph_ReadUnlock();

            CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue,
                                    _MI_SYS_IMPL_SelfThreadDrive(pstDevPass)
                                        || _MI_SYS_IMPL_IsRealtimeSlaveEvent(pstDevPass, u32SlaveISRCnt),
                                    100);
            continue;
        }

        stRTInfo.bMainWorkerThread = TRUE;
        stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
        stRTInfo.pstDelayProcDevPass = NULL;

        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag && pstDevPass->pstLastCmdQ
            && pstDevPass->pstLastCmdQ->bDelayReset) {
            MI_SYS_IMPL_CMDQ_Reset(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ->bDelayReset = FALSE;
            pstDevPass->pstLastCmdQ->u16CmdqResetCount++;
            pstDevPass->u16LastSWKickOffFence = MI_SYS_IMPL_CMDQ_GetNextSWFence(pstDevPass->pstLastCmdQ);
            MI_SYS_IMPL_UpdateFence(pstDevPass->pstLastCmdQ, pstDevPass->u16LastSWKickOffFence);
        }

        if (pstDevPass->u32InputPortNum == 0) {
            MI_BOOL bDidSomeProgress;

            if (!stRTInfo.pCmdInf) {
                CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
                stRTInfo.pCmdInf = MI_SYS_IMPL_GetCMDQ(pstDevPass);
                if (stRTInfo.pCmdInf)
                    DBG_KMSG_L(12308, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                               __FUNCTION__, 12308, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                               pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
                CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
            }

            if (pstDevPass->pstLastCmdQ != stRTInfo.pCmdInf) {
                CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
                _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
                MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
                pstDevPass->pstLastCmdQ = MI_SYS_IMPL_DupCMDQ(stRTInfo.pCmdInf);
                DBG_KMSG_L(12321, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                           __FUNCTION__, 12321, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                           pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
                CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
            }

            bDidSomeProgress = _MI_SYS_IMPL_TryProcessAsyncOutputTask(&stRTInfo, pstDevPass);
            MI_SYS_InferGraph_ReadUnlock();

            if (!bDidSomeProgress)
                CamOsConditionTimedWait(&pstDevPass->output_thread_waitqueue, pstDevPass->u32ISRCnt != u32ISRCnt, 100);
            continue;
        }

        if (CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue))
            MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(&stRTInfo, pstDevPass, FALSE);

        if (pstDevPass->stInferDAGInfo.bFinalRenderRootFlag) {
            MI_SYS_IMPL_ApplyNewFifoBufsToNextToDoQueue(pstDevPass, FALSE);
            MI_SYS_IMPL_ApplyNextToDoPulseToCurWorkingQueue(&stRTInfo, pstDevPass, FALSE);
        }

        if (pstDevPass->bRealtimeSlaveEvent) {
            MI_U32 i;

            pstDevPass->bRealtimeSlaveEvent = FALSE;
            for (i = 0; i < pstModDev->u32DevChnNum; i++)
                MI_SYS_ProcessChnPassInqueueTasks(&stRTInfo, &pstModDev->astDevChn[i].astChnPass[s32PassId]);
        }

        if (!_MI_SYS_IMPL_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending)) {
            MI_SYS_InferGraph_ReadUnlock();

            CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue,
                                    _MI_SYS_IMPL_MainWorkerThreadHasJobs(pstDevPass, u32ISRCnt, &bBufTaskPending)
                                        || pstDevPass->bRealtimeSlaveEvent,
                                    100);

            if (!bBufTaskPending && CamOsJiffiesDiff(u32LastTaskJiffies, CamOsGetJiffies()) >= CamOsGetHz() / 10) {
                int i;

                MI_SYS_InferGraph_ReadLock();
                for (i = 0; i < pstModDev->u32DevChnNum; i++) {
                    MI_SYS_ChnPass_t *pstChnPass;

                    MI_SYS_BUG_ON_L(pstModDev->astDevChn[i].u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__, 12365);
                    pstChnPass = &pstModDev->astDevChn[i].astChnPass[s32PassId];
                    MI_SYS_BUG_ON_L(pstChnPass->u32MagicNumber != __MI_SYS_CHNPASS_MAGIC_NUM__, 12369);
                    DBG_INFO_L(12370, "[%s] dev%d pass%d,Force Flush channel%d's working queue!\n",
                               stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId, i);
                    MI_SYS_ProcessChnPassInqueueTasks(&stRTInfo, pstChnPass);
                }
                MI_SYS_InferGraph_ReadUnlock();
                u32LastTaskJiffies = CamOsGetJiffies();
            }
            continue;
        }

        u32LastTaskJiffies = CamOsGetJiffies();
        if (!stRTInfo.pCmdInf) {
            CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
            stRTInfo.pCmdInf = MI_SYS_IMPL_GetCMDQ(pstDevPass);
            if (stRTInfo.pCmdInf)
                DBG_KMSG_L(12387, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                           __FUNCTION__, 12387, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                           pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
            CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
        }

        if (stRTInfo.pCmdInf
            && (pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr <= 0x100200
                || pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr >= 0x1A24FF))
            pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr = MI_SYS_IMPL_CMDQ_GetCMDQAppEventDummyRegAddr(stRTInfo.pCmdInf);

        if (pstDevPass->pstLastCmdQ != stRTInfo.pCmdInf) {
            CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
            _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
            MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
            pstDevPass->pstLastCmdQ = MI_SYS_IMPL_DupCMDQ(stRTInfo.pCmdInf);
            DBG_KMSG_L(12406, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
                       __FUNCTION__, 12406, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                       pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
            CamOsTsemUp(&mi_sys_global_devLastCmdqLock);
        }

        MI_SYS_IMPL_DequeueInputOutputTasks(&stRTInfo, pstDevPass);
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
            MI_SYS_IMPL_FinishOutputTasks(&stRTInfo, pstDevPass, (MI_U32)-1);

        u32PendingInputTaskCnt = 0;
        CamOsTsemDown(&pstDevPass->input_task_semlock);
        CAM_OS_LIST_FOR_EACH(pos, &pstDevPass->input_working_tasklist) {
            u32PendingInputTaskCnt++;
        }
        CamOsTsemUp(&pstDevPass->input_task_semlock);

        if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > 0) {
            u32MaxConcurrentInputTaskCnt = pstModDev->u32DevChnNum * 4;
            if (pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count > u32MaxConcurrentInputTaskCnt)
                DBG_WRN_L(12432, "[%s] module mod%d pass%d has only %d devchns but required %d concurrent tasks, force it to be %d!\n",
                          stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId,
                          pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count, u32MaxConcurrentInputTaskCnt);
            else
                u32MaxConcurrentInputTaskCnt = pstDevPass->stPassOpsInfo.force_accept_multi_inputtsk_count;
        } else {
            if (stRTInfo.pCmdInf)
                u32MaxConcurrentInputTaskCnt = 2;
            else
                u32MaxConcurrentInputTaskCnt = 1;
        }

        if (u32PendingInputTaskCnt >= u32MaxConcurrentInputTaskCnt) {
            s64TimeToSleepInNS = 100000000;
            goto WAIT_FOR_NEXT_EVENT;
        }

        CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
        if (pstDevPass->u32InputPortNum && CAM_OS_LIST_EMPTY(&pstDevPass->cur_working_input_queue)
            && CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue)) {
            s64TimeToSleepInNS = 100000000;
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);
            goto WAIT_FOR_NEXT_EVENT;
        }

        s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
        if (CAM_OS_LIST_EMPTY(&pstDevPass->direct_input_queue))
            pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstDevPass->cur_working_input_queue, MI_SYS_BufRef_t, list_in_pass);
        else
            pstBufRef = CAM_OS_LIST_FIRST_ENTRY(&pstDevPass->direct_input_queue, MI_SYS_BufRef_t, list_in_pass);
        s64TimeToSleepInNS = pstBufRef->uTimeStamp.s64FireTimeStampInNS - s64CurTimeInNS;
        if (s64TimeToSleepInNS >= 2000000000LL)
            pstBufRef->uTimeStamp.s64FireTimeStampInNS = s64CurTimeInNS;
        CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

        if (s64TimeToSleepInNS <= 0) {
            stRTInfo.u32InferPulseIndex = (stRTInfo.u32InferPulseIndex + 2) ? (stRTInfo.u32InferPulseIndex + 2) : 1;
            stRTInfo.u32InferSequenceNumber = 0;
            if (pstDevPass->stPassOpsInfo.BarrierByPass
                && pstDevPass->stPassOpsInfo.BarrierByPass(MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(stRTInfo.pCmdInf),
                                                           pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData))
                ret = MI_IMPL_KickOff_DevPassInputBufs(&stRTInfo, pstDevPass, (MI_U32)-1, (MI_U32)-1, FALSE);
            else
                ret = MI_IMPL_KickOff_DevPassInputBufs(&stRTInfo, pstDevPass, (MI_U32)-1, 1, TRUE);

            if (ret) {
                _MI_SYS_ProcessDelayTasks_n_KickOff(&stRTInfo, NULL);
                MI_SYS_InferGraph_ReadUnlock();
                continue;
            }
            s64TimeToSleepInNS = 100000000;
        } else if (s64TimeToSleepInNS >= 2000000000LL) {
            DBG_WRN_L(12507, "the buf fire Time stamp abnormal s64TimeToSleepInNS= %lld  s64CurTimeInNS = %lld\n",
                      s64TimeToSleepInNS, s64CurTimeInNS);
        }

WAIT_FOR_NEXT_EVENT:
        _MI_SYS_ProcessDelayTasks_n_KickOff(&stRTInfo, NULL);
        MI_SYS_InferGraph_ReadUnlock();

        CamOsConditionTimedWait(&pstDevPass->input_thread_waitqueue,
                                pstDevPass->u32ISRCnt != u32ISRCnt || pstDevPass->bNewInputEnqueueEvent
                                    || pstDevPass->bRealtimeSlaveEvent,
                                s64TimeToSleepInNS / 1000000);

        if (CamOsJiffiesDiff(lastWRNJiffiess, CamOsGetJiffies()) >= CamOsGetHz() * 5) {
            lastWRNJiffiess = CamOsGetJiffies();
            s64CurTimeInNS = mi_sys_get_boot_time_in_ns();
            if (s64CurTimeInNS - pstDevPass->last_async_wakeup_event_NS >= 5000000000LL)
                DBG_WRN_L(12532, "[%s]ROOT mod%d pass%d s64CurTimeInNS[%lld] s64TimeToSleepInNS[%lld] no wakeup event for more than 5 seconds!\n",
                          stRTInfo.comm_name, pstDevPass->pstModDev->eModuleId, s32PassId, s64CurTimeInNS, s64TimeToSleepInNS);
        }
    }

    stRTInfo.bRenderDelayProcDevPassPhase = FALSE;
    stRTInfo.pstDelayProcDevPass = NULL;
    stRTInfo.u32InferPulseIndex = (stRTInfo.u32InferPulseIndex + 2) ? (stRTInfo.u32InferPulseIndex + 2) : 1;
    stRTInfo.u32InferSequenceNumber = 0;
    stRTInfo.bMainWorkerThread = TRUE;
    CamOsTimerDelete(&monitorTimer);

    CamOsTsemDown(&mi_sys_global_devLastCmdqLock);
    _MI_SYS_IMPL_CheckSwitchCMDQ_Nolock(pstDevPass, &stRTInfo, TRUE);
    MI_SYS_IMPL_PutCMDQ(pstDevPass->pstLastCmdQ);
    pstDevPass->pstLastCmdQ = NULL;
    DBG_INFO_L(12554, "[%s][%d] mod%u dev%u pass%d devLastCmdq[0x%p] pCmdInf[0x%p]\n",
               __FUNCTION__, 12554, pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
               pstDevPass->s32PassId, pstDevPass->pstLastCmdQ, stRTInfo.pCmdInf);
    CamOsTsemUp(&mi_sys_global_devLastCmdqLock);

    pstDevPass->stInferDAGInfo.u32CrossCMDQSyncDummyRegAddr = 0;

    MI_SYS_IMPL_PutCMDQ(stRTInfo.pCmdInf);

    return 0;
}

static inline MI_U32 _MI_SYS_Debug_DumpInputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
    MI_U32 index = 0;
    int i;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue) {
        for (i = 0; i < pstDevPass->u32InputPortNum; i++) {
            if (pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i]) {
                MI_SYS_BufRef_t *pstBufRef;

                pstBufRef = CAM_OS_CONTAINER_OF(pstCurInputTask->stInputTaskInfo.pastInputPortBufInfo[i], MI_SYS_BufRef_t, bufinfo);
                DBG_KMSG_L(12584, "[%d:%p %p] fence%u pulseindex%d\n", index, pstCurInputTask,
                           pstCurInputTask->stInputTaskInfo.pInputTaskDrvPrivData, pstCurInputTask->u16SWKickOffFence,
                           pstBufRef->u32EnqueueInferPulseIndex);
                index++;
            }
        }
    }
    MI_SYS_BUG_ON_L(index == 0, 12591);

    return index;
}

static inline MI_U32 _MI_SYS_Debug_DumpOutputTaskFence(MI_SYS_DevPass_t *pstDevPass)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_U32 index = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue) {
        DBG_WRN_L(12600, "[%d:%p %p] fence%u\n", index, pstCurOutputTask,
                  pstCurOutputTask->stOutputTaskInfo.pOutputTaskDrvPrivData, pstCurOutputTask->u16SWKickOffFence);
        index++;
    }

    return index;
}

static inline MI_BOOL _MI_SYS_Try_DequeueInputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                         MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bDidSomeProcess = FALSE;
    mi_sys_CmdQ_t *pCmdInf;
    MI_U16 u16LastTskFence = 0xFFFF;
    struct CamOsListHead_t *plist, *plist_tmp;

    pCmdInf = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

    CamOsTsemDown(&pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(plist, plist_tmp, &pstDevPass->input_working_tasklist) {
        mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask =
            CAM_OS_LIST_ENTRY(plist, mi_sys_InternalChnInputTaskInfo_t, list_in_work_queue);

        if (pstRTInfo->pCmdInf && pstRTInfo->pCmdInf->u16CmdqResetCount != pstCurInputTask->u16CmdqResetCount
            && pstRTInfo->pCmdInf == pstCurInputTask->pKickoffCmdInf) {
            if (pstDevPass->stPassOpsInfo.OnResetDevPass)
                pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev,
                                                         MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                         pstDevPass->pstModDev->pUsrData);
            _MI_SYS_IMPL_ForceDropAllBufInQueue(pstRTInfo, pstDevPass);
            break;
        }
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);

    CamOsTsemDown(&pstDevPass->input_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(plist, plist_tmp, &pstDevPass->input_working_tasklist) {
        mi_sys_InternalChnInputTaskInfo_t *pstCurInputTask;
        mi_sys_TaskStatus_e eTaskStatus;
        mi_sys_TaskStatus_e eTaskStatus_tmp;

        pstCurInputTask = CAM_OS_LIST_ENTRY(plist, mi_sys_InternalChnInputTaskInfo_t, list_in_work_queue);

        if (u16LastTskFence != 0xFFFF) {
            if (!MI_SYS_IMPL_CMDQ_IsFenceGE(pstCurInputTask->u16SWKickOffFence, u16LastTskFence)) {
                DBG_ERR_L(12650, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n",
                          pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                          pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId, u16LastTskFence,
                          pstCurInputTask->u16SWKickOffFence);
                MI_SYS_BUG_L(12658);
            }
        }
        u16LastTskFence = pstCurInputTask->u16SWKickOffFence;

        if (!_MI_SYS_IMPL_IsInputTaskCMDQDone(pstRTInfo, pstCurInputTask)) {
            MI_BOOL bNeedCheckInputTaskHang;

            if (CamOsJiffiesDiff(pstCurInputTask->u32LastWarningJiffies, CamOsGetJiffies())
                >= CamOsGetHz() * 2) {
                DBG_WRN_L(12670, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask's fence is not finished more than %dms\n",
                          pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                          pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                          CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u32EqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Debug_DumpInputTaskFence(pstDevPass);
                pstCurInputTask->u32LastWarningJiffies = CamOsGetJiffies();
            }

            bNeedCheckInputTaskHang = _MI_SYS_IMPL_InputTaskMayHang(pstCurInputTask);
            if (!bNeedCheckInputTaskHang)
                continue;

            if (CamOsJiffiesDiff(pstCurInputTask->u32LastWarningJiffies, CamOsGetJiffies())
                >= CamOsGetHz() * 2) {
                DBG_KMSG_L(12696, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask is not finished more than %dms\n force check inputtask status!!!!\n",
                           pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                           pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                           pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                           CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u32EqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Debug_DumpInputTaskFence(pstDevPass);
                pstCurInputTask->u32LastWarningJiffies = CamOsGetJiffies();
            }
        }

        MI_SYS_PERF_STATIC_CALL_L(12711, pstCurInputTask->pstChnPass, MI_SYS_CHNOPS_CHECK_INPUTTASK, 2000000,
                                  "CheckInputTaskStatus",
                                  eTaskStatus = pstDevPass->stPassOpsInfo.CheckInputTaskStatus(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurInputTask->stInputTaskInfo,
                                      CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u32EqueueJiffies, CamOsGetJiffies())),
                                      pstDevPass->pstModDev->pUsrData));

        pstCurInputTask->pstChnPass->pstDevChn->au32CheckInputTaskCnt[eTaskStatus]++;
        if (eTaskStatus == E_MI_SYS_TASK_RUNING) {
            if (CamOsJiffiesDiff(pstCurInputTask->u32LastWarningJiffies, CamOsGetJiffies())
                >= CamOsGetHz() * 2) {
                if (pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_DISP)
                    DBG_KMSG_L(12725, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %dms,total pending task%d\n",
                               pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                               pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                               pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                               CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u32EqueueJiffies, CamOsGetJiffies())));
                else
                    DBG_WRN_L(12736, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] inputtask CheckInputTaskStatus failed more than %dms,total pending task%d\n",
                              pstRTInfo->comm_name, pstCurInputTask->pstDevPass->pstModDev->eModuleId,
                              pstCurInputTask->pstDevPass->pstModDev->u32DevId, pstCurInputTask->pstDevPass->s32PassId,
                              pstCurInputTask->pstChnPass->pstDevChn->u32ChannelId,
                              CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurInputTask->u32EqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Debug_DumpInputTaskFence(pstDevPass);
                pstCurInputTask->u32LastWarningJiffies = CamOsGetJiffies();
            }
            continue;
        }

        if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER) {
            if (_MI_SYS_IMPL_CheckRealTimeMode(pstCurInputTask))
                eTaskStatus = E_MI_SYS_TASK_DROP;
        }

        CAM_OS_LIST_DEL(&pstCurInputTask->list_in_work_queue);
        MI_SYS_PERF_STATIC_CALL_L(12757, pstCurInputTask->pstChnPass, MI_SYS_CHNOPS_DEQUEUE_INPUTTASK, 2000000,
                                  "DequeueInputTask",
                                  eTaskStatus_tmp = pstDevPass->stPassOpsInfo.DequeueInputTask(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurInputTask->stInputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurInputTask->pstChnPass, "DequeueInputTask",
                                    pstCurInputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstCurInputTask->s64TaskBufContentTimeStampInNS) / 1000);

        pstCurInputTask->pstChnPass->pstDevChn->au32DeqInputTaskCnt[eTaskStatus_tmp]++;
        if (eTaskStatus_tmp != E_MI_SYS_TASK_DONE)
            eTaskStatus = eTaskStatus_tmp;

        if (pstCurInputTask->pstDirecBufInfo)
            pstCurInputTask->pstDirecBufInfo->eInputTaskStatus = eTaskStatus;

        if (eTaskStatus == E_MI_SYS_TASK_DONE || eTaskStatus == E_MI_SYS_TASK_DROP) {
            _MI_SYS_IMPL_FinishAndReleaseInputTask(pstCurInputTask);
        } else {
            DBG_INFO_L(12782, "task is not done\n");
            _MI_SYS_IMPL_RewindAndReleaseInputTask(pstCurInputTask);
        }
        bDidSomeProcess = TRUE;
    }
    CamOsTsemUp(&pstDevPass->input_task_semlock);
    pstRTInfo->pCmdInf = pCmdInf;

    return bDidSomeProcess;
}

static inline MI_BOOL _MI_SYS_Try_DequeueOutputTaskNoLock(mi_sys_DevPassRTInfo_t *pstRTInfo,
                                                          MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bDidSomeProcess = FALSE;
    MI_U32 i;
    mi_sys_CmdQ_t *pCmdInf;
    MI_U16 u16LastTskFence = 0xFFFF;
    MI_BOOL bSupportOutTaskReorder;
    struct CamOsListHead_t *plist, *plist_tmp;
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask;
    MI_SYS_BufRef_t *pstBufRef;
    MI_SYS_OutputPort_t *pstOutputPort;

    bSupportOutTaskReorder = pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder ?
                             pstDevPass->stPassOpsInfo.OnSupportOutputTaskReorder() : FALSE;

    pCmdInf = pstRTInfo->pCmdInf;
    pstRTInfo->pCmdInf = pstDevPass->pstLastCmdQ;

    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(plist, plist_tmp, &pstDevPass->output_working_tasklist) {
        pstCurOutputTask = CAM_OS_LIST_ENTRY(plist, mi_sys_InternalChnOutputTaskInfo_t, list_in_work_queue);
        if (pstRTInfo->pCmdInf && pstRTInfo->pCmdInf->u16CmdqResetCount != pstCurOutputTask->u16CmdqResetCount
            && pstRTInfo->pCmdInf == pstCurOutputTask->pKickoffCmdInf && pstDevPass->u32InputPortNum == 0) {
            if (pstDevPass->stPassOpsInfo.OnResetDevPass)
                pstDevPass->stPassOpsInfo.OnResetDevPass(pstDevPass->pstModDev,
                                                         MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                                         pstDevPass->pstModDev->pUsrData);
            _MI_SYS_IMPL_ForceDropAllBufInQueue(pstRTInfo, pstDevPass);
            break;
        }
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);

restart:
    CamOsTsemDown(&pstDevPass->output_task_semlock);
    CAM_OS_LIST_FOR_EACH_SAFE(plist, plist_tmp, &pstDevPass->output_working_tasklist) {
        mi_sys_TaskStatus_e eTaskStatus;

        pstCurOutputTask = CAM_OS_LIST_ENTRY(plist, mi_sys_InternalChnOutputTaskInfo_t, list_in_work_queue);
        if (u16LastTskFence != 0xFFFF) {
            if (!MI_SYS_IMPL_CMDQ_IsFenceGE(pstCurOutputTask->u16SWKickOffFence, u16LastTskFence)) {
                DBG_ERR_L(12849, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] last Task Fence is 0x%02x, current Task Fence is0x%02x, is not in sequential order!!!\n",
                          pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                          pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId, u16LastTskFence,
                          pstCurOutputTask->u16SWKickOffFence);
                MI_SYS_BUG_L(12857);
            }
        }
        u16LastTskFence = pstCurOutputTask->u16SWKickOffFence;

        if (!_MI_SYS_IMPL_IsOutputTaskCMDQDone(pstRTInfo, pstCurOutputTask)) {
            MI_BOOL bNeedCheckOutputTaskHang = TRUE;

            for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                if (pstCurOutputTask->pstChnPass->pstOutputPorts[i].bEnableLowLatency
                    && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                    && CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone)) {
                    bNeedCheckOutputTaskHang = FALSE;
                    break;
                }
            }

            if (bNeedCheckOutputTaskHang) {
                if (CamOsJiffiesDiff(pstCurOutputTask->u32LastWarningJiffies, CamOsGetJiffies())
                    >= CamOsGetHz() * 5) {
                    DBG_WRN_L(12878, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask's fence is not finished more than %dms\n",
                              pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                              pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                              pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                              CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u32EqueueJiffies, CamOsGetJiffies())));
                    _MI_SYS_Debug_DumpOutputTaskFence(pstDevPass);
                    pstCurOutputTask->u32LastWarningJiffies = CamOsGetJiffies();
                }

                if (!_MI_SYS_IMPL_OutputTaskMayHang(pstCurOutputTask)) {
                    if (bSupportOutTaskReorder)
                        continue;
                    break;
                }

                if (CamOsJiffiesDiff(pstCurOutputTask->u32LastWarningJiffies, CamOsGetJiffies())
                    >= CamOsGetHz() * 5) {
                    DBG_WRN_L(12909, "[thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] outputtask is not finished more than %dms\n force check output task status!!!!\n",
                              pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                              pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                              pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                              CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u32EqueueJiffies, CamOsGetJiffies())));
                    _MI_SYS_Debug_DumpOutputTaskFence(pstDevPass);
                    pstCurOutputTask->u32LastWarningJiffies = CamOsGetJiffies();
                }
            }
        }

        MI_SYS_PERF_STATIC_CALL_L(12924, pstCurOutputTask->pstChnPass, MI_SYS_CHNOPS_CHECK_OUTPUTTASK, 2000000,
                                  "CheckOutputTaskStatus",
                                  eTaskStatus = pstDevPass->stPassOpsInfo.CheckOutputTaskStatus(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurOutputTask->stOutputTaskInfo,
                                      CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u32EqueueJiffies, CamOsGetJiffies())),
                                      pstDevPass->pstModDev->pUsrData));

        pstCurOutputTask->pstChnPass->pstDevChn->au32CheckOutputTaskCnt[eTaskStatus]++;
        if (eTaskStatus == E_MI_SYS_TASK_RUNING) {
            if (CamOsJiffiesDiff(pstCurOutputTask->u32LastWarningJiffies, CamOsGetJiffies())
                >= CamOsGetHz() * 5) {
                DBG_WRN_L(12936, " [thread:%s] mod[%u] dev[%u] pass[%u] chn[%u] output not finished more than %dms\n",
                          pstRTInfo->comm_name, pstCurOutputTask->pstDevPass->pstModDev->eModuleId,
                          pstCurOutputTask->pstDevPass->pstModDev->u32DevId, pstCurOutputTask->pstDevPass->s32PassId,
                          pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId,
                          CamOsJiffiesToMs(CamOsJiffiesDiff(pstCurOutputTask->u32EqueueJiffies, CamOsGetJiffies())));
                _MI_SYS_Debug_DumpOutputTaskFence(pstDevPass);
                pstCurOutputTask->u32LastWarningJiffies = CamOsGetJiffies();
            }
            if (bSupportOutTaskReorder)
                continue;
            break;
        } else if (eTaskStatus == E_MI_SYS_TASK_PARTIAL_DONE) {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                if (CAM_OS_TEST_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone)) {
                    pstOutputPort = &pstCurOutputTask->pstChnPass->pstOutputPorts[i];
                    if (pstOutputPort->bEnableLowLatency && pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i]
                        && pstCurOutputTask->stOutputTaskInfo.bOutputPortBufPartialDone[i]) {
                        pstBufRef = CAM_OS_CONTAINER_OF(pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i],
                                                        MI_SYS_BufRef_t, bufinfo);
                        BUG_ON(pstBufRef->u32MagicNumber != __MI_SYS_BUFREF_MAGIC_NUM__);
                        CAM_OS_CLEAR_BIT(i, pstCurOutputTask->stOutputTaskInfo.bPartialDone);
                        _MI_SYS_IMPL_DupBufrefIntoOutputFifoQueue(pstOutputPort, pstBufRef);
                    }
                }
            }
            if (bSupportOutTaskReorder)
                continue;
            break;
        }

        CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
        CamOsTsemUp(&pstDevPass->output_task_semlock);
        MI_SYS_PERF_STATIC_CALL_L(12978, pstCurOutputTask->pstChnPass, MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK, 2000000,
                                  "DequeueOutputTask",
                                  pstDevPass->stPassOpsInfo.DequeueOutputTask(
                                      MI_SYS_IMPL_GetAsyncKickoffPhaseMHALCMDQ(pstRTInfo->pCmdInf),
                                      &pstCurOutputTask->stOutputTaskInfo, pstDevPass->pstModDev->pUsrData));
        MI_SYS_InferGraph_RecAction(pstRTInfo, pstCurOutputTask->pstChnPass, "DequeueOutputTask",
                                    pstCurOutputTask->u32InferFrameNumber,
                                    (mi_sys_get_boot_time_in_ns() - pstCurOutputTask->s64TaskBufContentTimeStampInNS) / 1000);

        pstCurOutputTask->pstChnPass->pstDevChn->au32DeqOutputTaskCnt[eTaskStatus]++;

        if (pstCurOutputTask->pstDirecBufInfo)
            pstCurOutputTask->pstDirecBufInfo->eOutputTaskStatus = eTaskStatus;

        if (eTaskStatus == E_MI_SYS_TASK_DONE) {
            for (i = 0; i < pstDevPass->u32OutputPortNum; i++) {
                MI_SYS_BufInfo_t *pstBufInfo = pstCurOutputTask->stOutputTaskInfo.pastOutputPortBufInfo[i];

                if (pstBufInfo) {
                    if (pstBufInfo->u64Pts == (MI_U64)-1)
                        pstBufInfo->u64Pts = pstDevPass->last_async_wakeup_event_NS / 1000;
                }
            }
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstCurOutputTask->list_in_work_queue, &pstDevPass->output_finished_tasklist);
            CamOsTsemUp(&pstDevPass->output_task_semlock);
        } else {
            MI_SYS_IMPL_DropAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
        }
        bDidSomeProcess = TRUE;
        goto restart;
    }
    CamOsTsemUp(&pstDevPass->output_task_semlock);
    pstRTInfo->pCmdInf = pCmdInf;

    return bDidSomeProcess;
}

static MI_BOOL _MI_SYS_IMPL_CheckDevHasJobs(MI_SYS_ModDev_t *pstCurModDev)
{
    MI_SYS_DevPass_t *pstDevPass;
    MI_U32 u32PassId;

    for (u32PassId = 0; u32PassId < pstCurModDev->u32DevPassNum; u32PassId++) {
        pstDevPass = &pstCurModDev->astDevPass[u32PassId];
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->lazzy_rewind_inputtask_list)
            || !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
            || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
            || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
            return TRUE;
    }

    return FALSE;
}

static inline MI_U32 _MI_SYS_IMPL_CheckUsePreDevOldSramTaskDone(MI_SYS_ModDev_t *pstCurModDev)
{
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask = NULL;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask = NULL;
    MI_SYS_DevPass_t *pstDevPass = NULL;
    MI_U32 u32PassId = 0;

    for (u32PassId = 0; u32PassId < pstCurModDev->u32DevPassNum; u32PassId++) {
        pstDevPass = &pstCurModDev->astDevPass[u32PassId];

        CamOsTsemDown(&pstDevPass->input_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue) {
            if (pstInputTask->stInputTaskInfo.phyRamAddr !=
                pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr) {
                CamOsTsemUp(&pstDevPass->input_task_semlock);
                return FALSE;
            }
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue) {
            if (pstInputTask->stInputTaskInfo.phyRamAddr !=
                pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr) {
                CamOsTsemUp(&pstDevPass->input_task_semlock);
                return FALSE;
            }
        }
        CamOsTsemUp(&pstDevPass->input_task_semlock);
    }

    return TRUE;
}

static inline MI_U32 _MI_SYS_IMPL_CheckUseOldSramTaskDone(MI_SYS_ModDev_t *pstCurModDev)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstOutputTask = NULL;
    mi_sys_InternalChnOutputTaskInfo_t *pstTempOutputTask = NULL;
    mi_sys_InternalChnInputTaskInfo_t *pstInputTask = NULL;
    mi_sys_InternalChnInputTaskInfo_t *pstTempInputTask = NULL;
    MI_SYS_DevPass_t *pstDevPass = NULL;
    MI_U32 u32PassId = 0;

    for (u32PassId = 0; u32PassId < pstCurModDev->u32DevPassNum; u32PassId++) {
        pstDevPass = &pstCurModDev->astDevPass[u32PassId];
        if (pstDevPass->u32OutputPortNum) {
            CamOsTsemDown(&pstDevPass->output_task_semlock);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstDevPass->output_working_tasklist, list_in_work_queue) {
                if (pstOutputTask->stOutputTaskInfo.phyRamAddr != pstDevPass->pstModDev->stDevSramInfo.phySramAddr) {
                    CamOsTsemUp(&pstDevPass->output_task_semlock);
                    return FALSE;
                }
            }
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOutputTask, pstTempOutputTask, &pstDevPass->output_finished_tasklist, list_in_work_queue) {
                if (pstOutputTask->stOutputTaskInfo.phyRamAddr != pstDevPass->pstModDev->stDevSramInfo.phySramAddr) {
                    CamOsTsemUp(&pstDevPass->output_task_semlock);
                    return FALSE;
                }
            }
            CamOsTsemUp(&pstDevPass->output_task_semlock);
        } else {
            CamOsTsemDown(&pstDevPass->input_task_semlock);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstDevPass->input_working_tasklist, list_in_work_queue) {
                if (pstInputTask->stInputTaskInfo.phyRamAddr != pstDevPass->pstModDev->stDevSramInfo.phySramAddr) {
                    CamOsTsemUp(&pstDevPass->input_task_semlock);
                    return FALSE;
                }
            }
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInputTask, pstTempInputTask, &pstDevPass->lazzy_rewind_inputtask_list, list_in_work_queue) {
                if (pstInputTask->stInputTaskInfo.phyRamAddr != pstDevPass->pstModDev->stDevSramInfo.phySramAddr) {
                    CamOsTsemUp(&pstDevPass->input_task_semlock);
                    return FALSE;
                }
            }
            CamOsTsemUp(&pstDevPass->input_task_semlock);
        }
    }

    return TRUE;
}

void MI_SYS_IMPL_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_BOOL bProcessInputTask = pstRTInfo->bMainWorkerThread;
    MI_BOOL bProcessOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;

    if (bProcessInputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)) {
        if (_MI_SYS_Try_DequeueInputTaskNoLock(pstRTInfo, pstDevPass)
            && !bProcessOutputTask) {
            pstDevPass->bInternalInputDequeueEvent = TRUE;
            CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
        }
    }

    if (bProcessOutputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist))
        _MI_SYS_Try_DequeueOutputTaskNoLock(pstRTInfo, pstDevPass);

    CamOsTsemDown(&g_miSysGlobalSramInfo);
    if (pstDevPass->pstModDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_WAIT_BUF_DONE) {
        DBG_WRN_L(13172, "Module id %d, Dev id %d Sram status %d, jiffies %u\n",
                  pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                  pstDevPass->pstModDev->stDevSramInfo.eSramStatus, CamOsGetJiffies());
        if (_MI_SYS_IMPL_CheckUseOldSramTaskDone(pstDevPass->pstModDev)) {
            pstDevPass->pstModDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_NONE;
            CamOsConditionWakeUpAll(&mi_sys_SramWaitCond);
            DBG_WRN_L(13178, "Wake up Module id %d, Dev id %d, jiffies %u \n",
                      pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, CamOsGetJiffies());
        }
    }

    if (pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != (MI_PHY)-1
        && pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus == E_MI_SYS_SRAM_WAIT_BUF_DONE) {
        DBG_WRN_L(13185, "UsePreSram Module id %d, Dev id %d Sram status %d, jiffies %u\n",
                  pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                  pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus, CamOsGetJiffies());
        if (_MI_SYS_IMPL_CheckUsePreDevOldSramTaskDone(pstDevPass->pstModDev)) {
            pstDevPass->pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus = E_MI_SYS_SRAM_NONE;
            CamOsConditionWakeUpAll(&mi_sys_SramWaitCond);
            DBG_WRN_L(13192, "Wake up Module id %d, Dev id %d, jiffies %u \n",
                      pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId, CamOsGetJiffies());
        }
    }
    CamOsTsemUp(&g_miSysGlobalSramInfo);
}

inline void MI_SYS_IMPL_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId)
{
    mi_sys_InternalChnOutputTaskInfo_t *pstCurOutputTask, *pstTmpOutputTask;
    MI_BOOL bProcessOutputTask = !pstRTInfo->bMainWorkerThread || !pstDevPass->async_output_thread_handle;

    if (bProcessOutputTask && !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist)) {
        CamOsTsemDown(&pstDevPass->output_task_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstCurOutputTask, pstTmpOutputTask, &pstDevPass->output_finished_tasklist, list_in_work_queue) {
            if (u32TargetChannelId == (MI_U32)-1
                || u32TargetChannelId == pstCurOutputTask->pstChnPass->pstDevChn->u32ChannelId) {
                MI_SYS_ChnPass_t *pstChnPass = pstCurOutputTask->pstChnPass;
                MI_U32 u32InferFrameNumber = pstCurOutputTask->u32InferFrameNumber;
                MI_S64 s64TaskBufContentTimeStampInNS = pstCurOutputTask->s64TaskBufContentTimeStampInNS;

                CAM_OS_LIST_DEL(&pstCurOutputTask->list_in_work_queue);
                MI_SYS_IMPL_FinishAndReleaseOutputTask(pstRTInfo, pstCurOutputTask);
                MI_SYS_InferGraph_RecAction(pstRTInfo, pstChnPass, "FinDMADispatch", u32InferFrameNumber,
                                            (mi_sys_get_boot_time_in_ns() - s64TaskBufContentTimeStampInNS) / 1000);
            }
        }
        CamOsTsemUp(&pstDevPass->output_task_semlock);
    }
}

void MI_SYS_IMPL_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_DevPass_t *pstDevPass;

    MI_SYS_BUG_ON_L(pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__, 13232);
    MI_SYS_BUG_ON_L(s32PassId < 0 || s32PassId > pstModDev->u32DevPassNum, 13233);
    pstDevPass = &pstModDev->astDevPass[s32PassId];
    pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    pstDevPass->u32ISRCnt++;
    if (pstDevPass->pstModDev->bEnableChnIsrCheck) {
        BUG_ON(s32ChnId < 0 && s32ChnId >= pstDevPass->pstModDev->u32DevChnNum);
        CamOsAtomicIncReturn(&pstDevPass->pstModDev->astDevChn[s32ChnId].chnIsrDone);
    }
    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
}

MI_S32 MI_SYS_IMPL_FreeUsrProcessBufById(MI_S32 s32Pid)
{
    int index;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap = NULL;
    MI_SYS_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeapTmp = NULL;
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnOuputMmaHeap = NULL;
    MI_SYS_ChnPortOutputPrivateMMAHeap_t *pstDevChnOuputMmaHeapTmp = NULL;
    MI_SYS_BufHandleIdrData_t *pstHandleData = NULL;
    MI_SYS_BufHandleIdrData_t *pstHandleDataTmp = NULL;
    struct CamOsListHead_t stRemoveList;

    Chip_Flush_CacheAll();

    CAM_OS_INIT_LIST_HEAD(&stRemoveList);
    CamOsMutexLock(&g_miSysUserGetbufInfoListMute);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &mi_sys_user_getbuf_info_list, list) {
        if (pstHandleData->s32Pid == s32Pid) {
            _MI_SYS_IMPL_DetachBufHandleNolock(pstHandleData);
            CAM_OS_LIST_ADD_TAIL(&pstHandleData->list, &stRemoveList);
        }
    }
    CamOsMutexUnlock(&g_miSysUserGetbufInfoListMute);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandleData, pstHandleDataTmp, &stRemoveList, list) {
        CAM_OS_LIST_DEL(&pstHandleData->list);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT
            || pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT) {
            _MI_SYS_IMPL_ReleaseBufHandleData(pstHandleData);
        } else {
            MI_PHY phyAddr = pstHandleData->phyAddr;
            MI_SYS_ModDev_t *pstModDev = NULL;

            if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC)
                pstModDev = MI_SYS_BUFINFO_MODDEV(pstHandleData->u64BufInfo);
            _MI_SYS_IMPL_FreeBufHandleData(pstHandleData);
            if (pstModDev)
                MI_SYS_IMPL_PrivateDevChnHeapFree(pstModDev, phyAddr);
            else
                MI_SYS_IMPL_MmaFree(phyAddr);
        }
    }

    for (index = 0; index < E_MI_MODULE_ID_MAX; index++) {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnPriMMAHeap, pstDevChnPriMMAHeapTmp,
                                        &mi_sys_module_pri_mma_heap_dev_list[index], list_dev_chn_heap) {
            MI_SYS_BUG_ON_L(!pstDevChnPriMMAHeap, 13293);
            if (pstDevChnPriMMAHeap->s32Pid == s32Pid)
                _MI_SYS_IMPL_ConfigDevChnPrivateMMAHeap(index, pstDevChnPriMMAHeap->u32Devid,
                                                        pstDevChnPriMMAHeap->s32ChnId, NULL, 0);
        }
    }

    for (index = 0; index < E_MI_MODULE_ID_MAX; index++) {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstDevChnOuputMmaHeap, pstDevChnOuputMmaHeapTmp,
                                        &mi_sys_module_output_pri_mma_heap_dev_list[index], list_dev_chn_port_buf_heap) {
            MI_SYS_BUG_ON_L(!pstDevChnOuputMmaHeap, 13307);
            if (pstDevChnOuputMmaHeap->s32Pid == s32Pid)
                _MI_SYS_IMPL_ConfigChnPortBufPrivateMMAHeap(index, pstDevChnOuputMmaHeap->u32Devid,
                                                            pstDevChnOuputMmaHeap->u32ChnId,
                                                            pstDevChnOuputMmaHeap->u32Port, NULL, 0);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize)
{
    mi_sys_mma_allocator_t *pst_mma_allocator = NULL;
    struct CamOsListHead_t *pos, *q;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;
    MI_SYS_GlobalPrivPoolConfig_t stGlobalPrivPoolConf;

    MI_SYS_BUG_ON_L(pstModDev->eModuleId >= E_MI_MODULE_ID_MAX, 13329);
    MI_SYS_BUG_ON_L(!pu8MmaHeapName, 13330);
    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList) {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);

        MI_SYS_BUG_ON_L(u32MmaHeapNameSize <= 0, 13335);
        MI_SYS_BUG_ON_L(pst_mma_allocator->u32MagicNumber != __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__, 13336);
        MI_SYS_BUG_ON_L(CAM_OS_LIST_EMPTY(&pst_mma_allocator->list), 13337);
        if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC || pstModDev->eModuleId == E_MI_MODULE_ID_VENC) {
            if (!strcmp(pst_mma_allocator->heap_name, "mma_heap_codec")) {
                strncpy(pu8MmaHeapName, pst_mma_allocator->heap_name, u32MmaHeapNameSize);
                CamOsTsemUp(&g_mmaListSemlock);
                return MI_SUCCESS;
            }
        } else if (pstModDev->eModuleId == E_MI_MODULE_ID_IPU) {
            if (!strcmp(pst_mma_allocator->heap_name, "mma_heap_ipu")) {
                strncpy(pu8MmaHeapName, pst_mma_allocator->heap_name, u32MmaHeapNameSize);
                CamOsTsemUp(&g_mmaListSemlock);
                return MI_SUCCESS;
            }
        } else {
            MI_SYS_BUG_L(13358);
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);

    if (!strcmp(mi_sys_GetPlatformName(), "M6") && u32MmaSize) {
        if (pstModDev->eModuleId == E_MI_MODULE_ID_VDEC || pstModDev->eModuleId == E_MI_MODULE_ID_VENC)
            strncpy(pu8MmaHeapName, "mma_heap_codec", u32MmaHeapNameSize);
        else if (pstModDev->eModuleId == E_MI_MODULE_ID_IPU)
            strncpy(pu8MmaHeapName, "mma_heap_ipu", u32MmaHeapNameSize);
        else
            MI_SYS_BUG_L(13376);

        memset(&stGlobalPrivPoolConf, 0, sizeof(stGlobalPrivPoolConf));
        stGlobalPrivPoolConf.eConfigType = E_MI_SYS_PER_DEV_PRIVATE_POOL;
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.eModule = E_MI_MODULE_ID_SYS;
        if (u32MmaSize == 0xFFFFFFFF) {
            stGlobalPrivPoolConf.bCreate = FALSE;
        } else {
            stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize = u32MmaSize;
            stGlobalPrivPoolConf.bCreate = TRUE;
        }
        stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName[0] = '#';
        strcat(stGlobalPrivPoolConf.uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, pu8MmaHeapName);

        s32Ret = MI_SYS_IMPL_ConfigPrivateMMAPool(&stGlobalPrivPoolConf, 0);
        if (s32Ret == MI_ERR_SYS_EXIST)
            s32Ret = MI_SUCCESS;
        return s32Ret;
    }

    return MI_ERR_SYS_FAILED;
}

void _MI_SYS_IMPL_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name)
{
    switch (eModuleId) {
    case E_MI_MODULE_ID_IVE:
        strcpy(prefix_name, "mi_ive");
        break;
    case E_MI_MODULE_ID_VDF:
        strcpy(prefix_name, "mi_vdf");
        break;
    case E_MI_MODULE_ID_VENC:
        strcpy(prefix_name, "mi_venc");
        break;
    case E_MI_MODULE_ID_RGN:
        strcpy(prefix_name, "mi_rgn");
        break;
    case E_MI_MODULE_ID_AI:
        strcpy(prefix_name, "mi_ai");
        break;
    case E_MI_MODULE_ID_AO:
        strcpy(prefix_name, "mi_ao");
        break;
    case E_MI_MODULE_ID_VIF:
        strcpy(prefix_name, "mi_vif");
        break;
    case E_MI_MODULE_ID_DIVP:
        strcpy(prefix_name, "mi_divp");
        break;
    case E_MI_MODULE_ID_VPE:
        strcpy(prefix_name, "mi_vpe");
        break;
    case E_MI_MODULE_ID_ISP:
        strcpy(prefix_name, "mi_isp");
        break;
    case E_MI_MODULE_ID_SCL:
        strcpy(prefix_name, "mi_scl");
        break;
    case E_MI_MODULE_ID_VDEC:
        strcpy(prefix_name, "mi_vdec");
        break;
    case E_MI_MODULE_ID_SYS:
        strcpy(prefix_name, "mi_sys");
        break;
    case E_MI_MODULE_ID_FB:
        strcpy(prefix_name, "mi_fb");
        break;
    case E_MI_MODULE_ID_HDMI:
        strcpy(prefix_name, "mi_hdmi");
        break;
    case E_MI_MODULE_ID_GFX:
        strcpy(prefix_name, "mi_gfx");
        break;
    case E_MI_MODULE_ID_VDISP:
        strcpy(prefix_name, "mi_vdisp");
        break;
    case E_MI_MODULE_ID_DISP:
        strcpy(prefix_name, "mi_disp");
        break;
    case E_MI_MODULE_ID_OS:
        strcpy(prefix_name, "mi_os");
        break;
    case E_MI_MODULE_ID_IAE:
        strcpy(prefix_name, "mi_iae");
        break;
    case E_MI_MODULE_ID_MD:
        strcpy(prefix_name, "mi_md");
        break;
    case E_MI_MODULE_ID_OD:
        strcpy(prefix_name, "mi_od");
        break;
    case E_MI_MODULE_ID_SHADOW:
        strcpy(prefix_name, "mi_shadow");
        break;
    case E_MI_MODULE_ID_WARP:
        strcpy(prefix_name, "mi_warp");
        break;
    case E_MI_MODULE_ID_UAC:
        strcpy(prefix_name, "mi_uac");
        break;
    case E_MI_MODULE_ID_LDC:
        strcpy(prefix_name, "mi_ldc");
        break;
    case E_MI_MODULE_ID_SD:
        strcpy(prefix_name, "mi_sd");
        break;
    case E_MI_MODULE_ID_PANEL:
        strcpy(prefix_name, "mi_panel");
        break;
    case E_MI_MODULE_ID_CIPHER:
        strcpy(prefix_name, "mi_cipher");
        break;
    case E_MI_MODULE_ID_SNR:
        strcpy(prefix_name, "mi_sensor");
        break;
    case E_MI_MODULE_ID_WLAN:
        strcpy(prefix_name, "mi_wlan");
        break;
    case E_MI_MODULE_ID_IPU:
        strcpy(prefix_name, "mi_ipu");
        break;
    case E_MI_MODULE_ID_MIPITX:
        strcpy(prefix_name, "mi_mipitx");
        break;
    case E_MI_MODULE_ID_GYRO:
        strcpy(prefix_name, "mi_gyro");
        break;
    case E_MI_MODULE_ID_JPD:
        strcpy(prefix_name, "mi_jpd");
        break;
    case E_MI_MODULE_ID_WBC:
        strcpy(prefix_name, "mi_wbc");
        break;
    default:
        DBG_ERR_L(13519, "fail,error!!!  eModuleId is %d ,bigger than E_MI_MODULE_ID_MAX=%d\n", eModuleId, E_MI_MODULE_ID_MAX);
        MI_SYS_BUG_L(13521);
        break;
    }
}

inline MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName)
{
    int i = 0;

    if (!pMMAPReserverAreaName)
        return MI_ERR_SYS_NULL_PTR;

    for (i = 0; i < mstar_driver_boot_mmap_reserved_buffer_num; i++) {
        if (!strcmp(mmap_reserved_config[i].name, pMMAPReserverAreaName)) {
            if (mmap_reserved_config[i].reserved_start) {
                free_reserved_area(__va(mmap_reserved_config[i].reserved_start),
                                   __va(mmap_reserved_config[i].reserved_start + mmap_reserved_config[i].size),
                                   0x100, pMMAPReserverAreaName);
                mmap_reserved_config[i].reserved_start = 0;
            }
            return MI_SUCCESS;
        }
    }

    return MI_ERR_SYS_UNEXIST;
}

MI_S32 MI_SYS_IMPL_FreeMmaHeap(MI_U32 *u32FreeMmaPageNum)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev;
    MI_U32 u32MemFreePage = 0;
    MI_U32 u32MemFreeTotalPage = 0;
    int i;

    if (!u32FreeMmaPageNum)
        return MI_ERR_SYS_NULL_PTR;

    if (gSysInitCount > 0) {
        if (!CAM_OS_LIST_EMPTY(&mi_sys_global_dev_list)) {
            CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list) {
                pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
                MI_COMMON_Print("pstModDev:%d not exit! Cannot free mma memory.\n", pstModDev->eModuleId);
            }
            return MI_ERR_SYS_NOITEM;
        }
    }

    for (i = 0; i < mstar_driver_boot_mma_buffer_num; i++) {
        if (mma_config[i].reserved_start && mma_config[i].size) {
            u32MemFreePage = free_reserved_area(__va(mma_config[i].reserved_start),
                                                __va(mma_config[i].reserved_start + mma_config[i].size),
                                                -1, mma_config[i].name);
            mma_config[i].reserved_start = 0;
            mma_config[i].size = 0;
            u32MemFreeTotalPage += u32MemFreePage;
            MI_COMMON_Print("free %s memory[0x%x @ 0x%x] back to kernel,return pages freed:0x%x.\n",
                            mma_config[i].name, mma_config[i].size, __va(mma_config[i].reserved_start), u32MemFreePage);
        }
    }

    *u32FreeMmaPageNum = u32MemFreeTotalPage;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_FreeMmaHeap(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum)
{
    return MI_SYS_IMPL_FreeMmaHeap(u32FreeMemPageNum);
}

static MI_S32 _MI_SYS_IMPL_FreeLogoMem(MI_U8 **pszArg, MI_U32 *u32FreeMemPageNum)
{
    return MI_SYS_IMPL_FreeMMAPReservedArea(pszArg[0]);
}

static inline MI_S32 _MI_SYS_IMPL_ForceDropAllBufInQueue(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_BufRef_t *pstBufRef, *pstBufTmp;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_DevChn_t *pstDevChn;
    int u32PortId;
    int i;

    MI_SYS_BUG_ON_L(!pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__, 13626);
    CamOsTsemDown(&pstDevPass->new_pulse_fifo_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstDevPass->new_pulse_fifo_inputqueue, list_in_pass) {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        mi_sys_release_bufref(pstBufRef);
    }
    CamOsTsemUp(&pstDevPass->new_pulse_fifo_inputqueque_semlock);

    CamOsTsemDown(&pstDevPass->next_todo_pulse_inputqueque_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstDevPass->next_todo_pulse_inputqueue, list_in_pass) {
        CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
        mi_sys_release_bufref(pstBufRef);
    }
    CamOsTsemUp(&pstDevPass->next_todo_pulse_inputqueque_semlock);

    for (i = 0; i < pstDevPass->pstModDev->u32DevChnNum; i++) {
        pstDevChn = &pstDevPass->pstModDev->astDevChn[i];
        pstChnPass = &pstDevChn->astChnPass[pstDevPass->s32PassId];
        for (u32PortId = 0; u32PortId < pstChnPass->u32InputPortNum; u32PortId++) {
            pstInputPort = &pstChnPass->pstInputPorts[u32PortId];
            MI_SYS_BUG_ON_L(!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__, 13650);
            MI_SYS_BUG_ON_L(pstInputPort->pstChnPass != pstChnPass, 13651);
            CamOsTsemDown(&pstDevPass->input_workingqueue_semlock);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->cur_working_input_queue, list_in_port) {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufRef, pstBufTmp, &pstInputPort->direct_input_queue, list_in_port) {
                CAM_OS_LIST_DEL(&pstBufRef->list_in_port);
                CAM_OS_LIST_DEL(&pstBufRef->list_in_pass);
                mi_sys_release_bufref(pstBufRef);
            }
            CamOsTsemUp(&pstDevPass->input_workingqueue_semlock);

            while ((pstBufRef = mi_sys_remove_from_queue_head(&pstInputPort->stDumpBindInBufQueue)))
                mi_sys_release_bufref(pstBufRef);

            while ((pstBufRef = mi_sys_remove_from_queue_head(&pstInputPort->stDumpInjectBufQueue)))
                mi_sys_release_bufref(pstBufRef);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetOuputPortDepthForDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_SYS_ModDev_t *pstModDev = NULL;
    MI_SYS_ChnPass_t *pstChnPass = NULL;
    MI_SYS_OutputPort_t *pstOutputPort = NULL;
    MI_U32 u32DebugDevId = 0, u32PassId = 0, u32ChnId = 0, u32OutputId = 0;
    MI_U32 u32UserFrameDepth = 0, u32BufQueueDepth = 0;

    if (argc > 7) {
        eModuleId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
        u32DebugDevId = CamOsStrtoul(argv[2], NULL, 10);
        u32ChnId = CamOsStrtoul(argv[3], NULL, 10);
        u32PassId = CamOsStrtoul(argv[4], NULL, 10);
        u32OutputId = CamOsStrtoul(argv[5], NULL, 10);
        u32UserFrameDepth = CamOsStrtoul(argv[6], NULL, 10);
        u32BufQueueDepth = CamOsStrtoul(argv[7], NULL, 10);

        if (eModuleId < E_MI_MODULE_ID_MAX) {
            pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModuleId, u32DebugDevId);
            if (pstModDev && u32ChnId < pstModDev->u32DevChnNum && u32PassId < pstModDev->u32DevPassNum) {
                pstChnPass = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId];
                if (u32OutputId < pstChnPass->u32OutputPortNum) {
                    pstOutputPort = &pstChnPass->pstOutputPorts[u32OutputId];
                    pstOutputPort->u32UsrFifoCount = u32UserFrameDepth;
                    pstOutputPort->u32OutputPortBufCntQuota = u32BufQueueDepth;
                    return MI_SUCCESS;
                }
            }
        }
    }

    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d , arg[3] = %d , arg[4] = %d , arg[5] = %d , arg[6] = %d , arg[7] = %d \nEx:echo set_ouputport_depth [Modid] [Devid] [Chnid] [Passid] [Portid] u32UserFrameDepth u32BufQueueDepth > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      eModuleId, u32DebugDevId, u32ChnId, u32PassId, u32OutputId, u32UserFrameDepth, u32BufQueueDepth);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_SetModuleDevWorkThreadPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ModuleId_e eModuleId = E_MI_MODULE_ID_MAX;
    MI_U32 u32DebugDevId = 0;
    MI_SYS_ModDev_t *pstModDev = NULL;
    MI_U32 u32Priority = 0;
    int i;

    if (argc > 3) {
        eModuleId = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
        u32DebugDevId = CamOsStrtoul(argv[2], NULL, 10);
        u32Priority = CamOsStrtoul(argv[3], NULL, 10);

        if (eModuleId < E_MI_MODULE_ID_MAX) {
            if (eModuleId == E_MI_MODULE_ID_SYS) {
                struct task_struct *p, *g;

                for_each_process_thread(g, p) {
                    if (p->pid == u32DebugDevId) {
                        CamOsThreadChangePriority(p, u32Priority);
                        break;
                    }
                }
            } else {
                pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModuleId, u32DebugDevId);
                if (!pstModDev)
                    goto err;
                for (i = 0; i < pstModDev->u32DevPassNum; i++) {
                    if (pstModDev->astDevPass[i].main_worker_thread_handle)
                        CamOsThreadChangePriority(pstModDev->astDevPass[i].main_worker_thread_handle,
                                                  u32Priority >= 100 ? 100 : u32Priority);
                    if (pstModDev->astDevPass[i].async_output_thread_handle)
                        CamOsThreadChangePriority(pstModDev->astDevPass[i].async_output_thread_handle,
                                                  u32Priority >= 100 ? 100 : u32Priority);
                }
            }
            return MI_SUCCESS;
        }
    }

err:
    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d , arg[3] = %d \nEx :echo set_thread_priority [Modid] [Devid] [u32Priority] > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      eModuleId, u32DebugDevId, u32Priority);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_IMPL_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_U32 i;
    MI_BOOL bPrintModuleInfo;
    char moduleName[12];

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list) {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        if (!pstModDev)
            continue;
        bPrintModuleInfo = TRUE;
        for (i = 0; i < pstModDev->u32DevChnNum; i++) {
            pstDevChn = &pstModDev->astDevChn[i];
            if (!pstDevChn->bChnEnable)
                continue;
            if (bPrintModuleInfo) {
                memset(moduleName, 0, sizeof(moduleName));
                _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, moduleName);
                handle.OnPrintOut(handle, "-------------module: %s   devId:%d  ------------\n", moduleName, pstModDev->u32DevId);
                handle.OnPrintOut(handle, "chn pre  suc     busy     drop  Enq  run     done    retry     drop      bar checkin  run     done    retry     drop checkout  run     done    retry     drop\n");
            }
            handle.OnPrintOut(handle, "%2d%10x%9x%9x%10x%9x%9x%9x%9x%13x%9x%9x%9x%14x%9x%9x%9x\n",
                              pstDevChn->u32ChannelId,
                              pstDevChn->au32PreTaskCnt[0], pstDevChn->au32PreTaskCnt[1], pstDevChn->au32PreTaskCnt[2],
                              pstDevChn->au32EnqTaskCnt[0], pstDevChn->au32EnqTaskCnt[1],
                              pstDevChn->au32EnqTaskCnt[2], pstDevChn->au32EnqTaskCnt[3],
                              pstDevChn->u32BarrierTaskCnt,
                              pstDevChn->au32CheckInputTaskCnt[0], pstDevChn->au32CheckInputTaskCnt[1],
                              pstDevChn->au32CheckInputTaskCnt[2], pstDevChn->au32CheckInputTaskCnt[3],
                              pstDevChn->au32CheckOutputTaskCnt[0], pstDevChn->au32CheckOutputTaskCnt[1],
                              pstDevChn->au32CheckOutputTaskCnt[2], pstDevChn->au32CheckOutputTaskCnt[3]);
            bPrintModuleInfo = FALSE;
        }
    }
    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_file_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int _MI_SYS_IMPL_FreeLxMem_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, _MI_SYS_IMPL_file_show, PDE_DATA(inode));
}

static MI_S32 _MI_SYS_IMPL_FreeLxMem_write(struct file *filp, const char *buf, MI_U32 size, loff_t *off)
{
    int len = size < 256 ? size : 256;
    char *pstr = PDE_DATA(file_inode(filp));
    MI_U32 u32FreeMmaPageNum = 0;
    MI_U8 u8CmdTblSize = sizeof(g_pstFreeLxMemCmdTbl) / sizeof(g_pstFreeLxMemCmdTbl[0]);
    MI_BOOL bIsBadCmd = TRUE;
    char *pszMemArg = NULL;
    MI_U8 *split = NULL;
    MI_U8 i = 0, j = 0;
    MI_U8 u8SerialSpaceCount = 0;

    if (copy_from_user(pstr, buf, size))
        return -EFAULT;

    pstr[len - 1] = '\0';

    for (i = 0, j = 0; pstr[i] != '\0'; i++) {
        if (pstr[i] == ' ')
            u8SerialSpaceCount++;
        else
            u8SerialSpaceCount = 0;

        if (u8SerialSpaceCount < 2 || i == 0) {
            if (i == 0 && pstr[0] == ' ')
                continue;
            pstr[j] = pstr[i];
            j++;
        }
    }

    if (j > 0 && pstr[j - 1] == ' ')
        pstr[j - 1] = '\0';
    else
        pstr[j] = '\0';

    DBG_INFO_L(13930, "received cmd:%s, cmdTblNum:%d.\n", pstr, u8CmdTblSize);

    pszMemArg = strsep(&pstr, " ");
    MI_COMMON_Print("cmd:%s.\n", pszMemArg);
    if (pszMemArg) {
        for (i = 0; i < u8CmdTblSize; i++) {
            DBG_INFO_L(13938, "pszMemName size:%d, cmd[%d] size:%d\n", strlen(pszMemArg), i, strlen(g_pstFreeLxMemCmdTbl[i].cmd));
            if (!strncmp(pszMemArg, g_pstFreeLxMemCmdTbl[i].cmd, strlen(g_pstFreeLxMemCmdTbl[i].cmd))) {
                bIsBadCmd = FALSE;
                for (j = 0; j < g_pstFreeLxMemCmdTbl[i].arg_num; j++) {
                    split = strsep(&pstr, " ");
                    if (!split) {
                        bIsBadCmd = TRUE;
                        break;
                    }
                    g_pstFreeLxMemCmdTbl[i].arg[j] = split;
                    MI_COMMON_Print("arg[%d]:%s.\n", j, split);
                }
                g_pstFreeLxMemCmdTbl[i].freeMemFunc(g_pstFreeLxMemCmdTbl[i].arg, &u32FreeMmaPageNum);
                MI_COMMON_Print("free mem page num:0x%x.\n", u32FreeMmaPageNum);
                break;
            }
        }
    }

    if (bIsBadCmd)
        MI_COMMON_Print("Please echo vaild cmd: [mmaheap2free], [logo2free memName].\n");

    return size;
}

const struct file_operations mi_device_mma_heap_file_ops = {
    .owner = THIS_MODULE,
    .open = _MI_SYS_IMPL_FreeLxMem_open,
    .read = seq_read,
    .write = (ssize_t (*)(struct file *, const char __user *, size_t, loff_t *))_MI_SYS_IMPL_FreeLxMem_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_mma_heap_file_ops);

