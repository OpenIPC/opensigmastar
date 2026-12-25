#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_debug.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_state.h"

struct MI_RGN_COMMON_HashMapHeadListData_s
{
    struct CamOsListHead_t           stList;
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;
};
typedef struct MI_RGN_COMMON_HashMapHeadListData_s MI_RGN_COMMON_HashMapHeadListData_t;

#define MI_RGN_COMMON_MATCH_CHNPORT(chnport, head)                                                 \
    ((chnport)->eModId == (head)->stChnPort.eModId && (chnport)->s32DevId == (head)->stChnPort.s32DevId \
     && (chnport)->s32ChnId == (head)->stChnPort.s32ChnId                                          \
     && ((chnport)->eModId != E_MI_MODULE_ID_SCL                                                   \
         || ((chnport)->s32PortId == (head)->stChnPort.s32PortId                                   \
             && (chnport)->bInputPort == (head)->stChnPort.bInputPort)))

static CamOsRwsem_t gp_stHeadDataSem;
static CAM_OS_DEFINE_HASHTABLE(g_rgnChnHashMap, 8);

static void _MI_RGN_COMMON_DestroyChnPortListHead(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    if (pstHashMapHead->stChnPortHeadData.stOsdInfoOps.fpDestroy)
    {
        pstHashMapHead->stChnPortHeadData.stOsdInfoOps.fpDestroy(&pstHashMapHead->stChnPortHeadData);
    }
    if (pstHashMapHead->stChnPortHeadData.stMffInfoOps.fpDestroy)
    {
        pstHashMapHead->stChnPortHeadData.stMffInfoOps.fpDestroy(&pstHashMapHead->stChnPortHeadData);
    }
    if (pstHashMapHead->stChnPortHeadData.stCiInfoOps.fpDestroy)
    {
        pstHashMapHead->stChnPortHeadData.stCiInfoOps.fpDestroy(&pstHashMapHead->stChnPortHeadData);
    }
}

MI_S32 MI_RGN_COMMON_GetChnPortListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_COMMON_ChnPortHeadData_t **ppststChnPortListHead)
{
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;

    *ppststChnPortListHead = NULL;
    CamOsRwsemDownRead(&gp_stHeadDataSem);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, pstChnPort->s32ChnId)
    {
        if (MI_RGN_COMMON_MATCH_CHNPORT(pstChnPort, pstHashMapHead))
        {
            *ppststChnPortListHead = &pstHashMapHead->stChnPortHeadData;
            CamOsRwsemUpRead(&gp_stHeadDataSem);
            return MI_SUCCESS;
        }
    }
    CamOsRwsemUpRead(&gp_stHeadDataSem);
    CamOsRwsemDownWrite(&gp_stHeadDataSem);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, pstChnPort->s32ChnId)
    {
        if (MI_RGN_COMMON_MATCH_CHNPORT(pstChnPort, pstHashMapHead))
        {
            *ppststChnPortListHead = &pstHashMapHead->stChnPortHeadData;
            CamOsRwsemUpWrite(&gp_stHeadDataSem);
            return MI_SUCCESS;
        }
    }
    pstHashMapHead = CamOsMemAlloc(sizeof(MI_RGN_COMMON_HashMapHeadData_t));
    if (!pstHashMapHead)
    {
        CamOsRwsemUpWrite(&gp_stHeadDataSem);
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstHashMapHead, 0, sizeof(MI_RGN_COMMON_HashMapHeadData_t));
    CamOsMutexInit(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    pstHashMapHead->stChnPort = *pstChnPort;
    if (pstHashMapHead->stChnPort.eModId != E_MI_MODULE_ID_SCL && pstHashMapHead->stChnPort.bInputPort)
    {
        pstHashMapHead->stChnPort.bInputPort = FALSE;
    }
    MI_RGN_PASS_InitBufManager(&pstHashMapHead->stChnPortHeadData.stPassBufManager);
    CamOsMemset(&pstHashMapHead->stChnPortHeadData.stUpdateCnt, 0, sizeof(mi_rgn_TimeCntFifo_t));
    pstHashMapHead->stChnPortHeadData.stUpdateCnt.u8Front = 10;
    CamOsMemset(&pstHashMapHead->stChnPortHeadData.stDoneCnt, 0, sizeof(mi_rgn_TimeCntFifo_t));
    pstHashMapHead->stChnPortHeadData.stDoneCnt.u8Front = 10;
    CAM_OS_HASH_ADD(g_rgnChnHashMap, &pstHashMapHead->stHlistNode, pstChnPort->s32ChnId);
    *ppststChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsRwsemUpWrite(&gp_stHeadDataSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_ResetChnPortListHead(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U32 u32Ret = 0;

    pstChnPortListHead->fpNotifyVsync       = NULL;
    pstChnPortListHead->pVsyncCbPrivateData = NULL;
    if (pstChnPortListHead->stOsdInfoOps.fpReset)
    {
        u32Ret |= pstChnPortListHead->stOsdInfoOps.fpReset(pstChnPortListHead);
    }
    if (pstChnPortListHead->stMffInfoOps.fpReset)
    {
        u32Ret |= pstChnPortListHead->stMffInfoOps.fpReset(pstChnPortListHead);
    }
    if (pstChnPortListHead->stCiInfoOps.fpReset)
    {
        u32Ret |= pstChnPortListHead->stCiInfoOps.fpReset(pstChnPortListHead);
    }
    MI_BUG_ON(136, u32Ret);
    CamOsMemset(&pstChnPortListHead->stScreenWin, 0, sizeof(MI_RGN_Size_t));
    CamOsMemset(&pstChnPortListHead->stWindowWin, 0, sizeof(MI_RGN_Size_t));
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_ForEachHashMapHead(MI_S32 (*fpDoHashMapHeadNormal)(MI_RGN_COMMON_HashMapHeadData_t *), MI_S32 (*fpDoHashMapHeadTimeout)(MI_RGN_COMMON_HashMapHeadData_t *))
{
    MI_RGN_COMMON_HashMapHeadData_t     *pstHashMapHead;
    MI_RGN_COMMON_HashMapHeadListData_t *pstListData;
    MI_RGN_COMMON_HashMapHeadListData_t *pstListDataNext;
    struct CamOsListHead_t               stListHead;
    MI_U32                               u32Bkt;

    MI_BUG_ON(155, !fpDoHashMapHeadNormal);
    CAM_OS_INIT_LIST_HEAD(&stListHead);
    CamOsRwsemDownRead(&gp_stHeadDataSem);
    CAM_OS_HASH_FOR_EACH(g_rgnChnHashMap, u32Bkt, pstHashMapHead, stHlistNode)
    {
        pstListData = CamOsMemAlloc(sizeof(MI_RGN_COMMON_HashMapHeadListData_t));
        mi_rgn_MemAllocCnt((MI_U32)pstListData, sizeof(MI_RGN_COMMON_HashMapHeadListData_t), E_MI_RGN_BUF_TYPE_MAX,
                           162);
        MI_BUG_ON(163, !pstListData);
        CamOsMemset(pstListData, 0, sizeof(MI_RGN_COMMON_HashMapHeadListData_t));
        pstListData->pstHashMapHead = pstHashMapHead;
        CAM_OS_LIST_ADD_TAIL(&pstListData->stList, &stListHead);
    }
    CamOsRwsemUpRead(&gp_stHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstListData, pstListDataNext, &stListHead, stList)
    {
        if (fpDoHashMapHeadNormal(pstListData->pstHashMapHead) == MI_SUCCESS)
        {
            CAM_OS_LIST_DEL(&pstListData->stList);
            mi_rgn_MemFreeCnt((MI_U32)pstListData, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstListData);
        }
    }
    if (!CAM_OS_LIST_EMPTY(&stListHead))
    {
        CamOsMsSleep(500);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstListData, pstListDataNext, &stListHead, stList)
        {
            if (fpDoHashMapHeadTimeout)
            {
                fpDoHashMapHeadTimeout(pstListData->pstHashMapHead);
            }
            CAM_OS_LIST_DEL(&pstListData->stList);
            mi_rgn_MemFreeCnt((MI_U32)pstListData, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstListData);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_WindowWaitForBufferReady(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_CHECK_POINTER_BUG(199, pstChnPortListHead);
    MI_RGN_CHECK_POINTER_BUG(200, pstChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortSwBufInfo->eState & E_MI_RGN_STATE_REBUILD)
    {
        MI_RGN_STATE_CHECKOUT(207, pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_FREEZE);
    }
    if (pstChnPortSwBufInfo->eState & E_MI_RGN_STATE_DRAW_WORK)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        MI_RGN_COMBINE_FlushWork(pstChnPortSwBufInfo);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_SetEnv(void)
{
    CamOsRwsemInit(&gp_stHeadDataSem);
    CAM_OS_HASH_INIT(g_rgnChnHashMap);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_Rmmod(void)
{
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;
    struct CamOsHListNode_t         *pstTmp;
    MI_U32                           u32Bkt;

    CamOsRwsemDownWrite(&gp_stHeadDataSem);
    for (u32Bkt = 0; u32Bkt < CAM_OS_HASH_SIZE(g_rgnChnHashMap); u32Bkt++)
    {
        CAM_OS_HLIST_FOR_EACH_ENTRY_SAFE(pstHashMapHead, pstTmp, &g_rgnChnHashMap[u32Bkt], stHlistNode)
        {
            _MI_RGN_COMMON_DestroyChnPortListHead(pstHashMapHead);
            CAM_OS_HLIST_DEL(&pstHashMapHead->stHlistNode);
            CamOsMutexDestroy(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
            CamOsMemRelease(pstHashMapHead);
        }
    }
    CamOsRwsemUpWrite(&gp_stHeadDataSem);
    CamOsRwsemDeinit(&gp_stHeadDataSem);
    return MI_SUCCESS;
}
