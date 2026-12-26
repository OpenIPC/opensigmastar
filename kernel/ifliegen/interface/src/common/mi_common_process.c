#include "mi_common_datatype.h"
#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_hash.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_process.h"
#include "mi_common_internal.h"
#include "mi_device.h"

#define MI_COMMON_RESOURCE_HASH_BITS 6

struct MI_COMMON_PROCESS_ResCollection_s
{
    MI_COMMON_PROCESS_ResourceInfo_t stResource;
    MI_U32                   u32RefCnt;
    struct CamOsHListNode_t  list;
};

#define MI_COMMON_PROCESS_KEYTYPE(key)                                                                 \
    ({                                                                                                 \
        MI_U32 u32KeyType = (MI_U32)(key);                                                             \
        u32KeyType < E_MI_COMMON_RESOURCE_KEY_MAX ? u32KeyType : E_MI_COMMON_RESOURCE_KEY_MAX;         \
    })

typedef struct MI_COMMON_PROCESS_ResCollection_s MI_COMMON_PROCESS_ResCollection_t;

struct MI_COMMON_PROCESS_ProcessResourceInfo_s
{
    MI_S32                  s32Pid;
    MI_U32                  u32ResCount;
    MI_U32                  u32UseCnt;
    CamOsTsem_t             resource_semlock;
    struct CamOsHListHead_t resource_hashlist[1 << MI_COMMON_RESOURCE_HASH_BITS];
    struct CamOsListHead_t  process_list;
};

typedef struct MI_COMMON_PROCESS_ProcessResourceInfo_s MI_COMMON_PROCESS_ProcessResourceInfo_t;

MI_S32          MI_COMMON_PROCESS_Init(void);
MI_S32          MI_COMMON_PROCESS_DeInit(void);
MI_S32          MI_COMMON_PROCESS_ExitFull(MI_ModuleId_e eModId, MI_S32 s32Pid,
                                           MI_S32 (*mi_common_FreeResourceEarly)(MI_COMMON_PROCESS_ResourceInfo_t *),
                                           MI_S32 (*mi_common_FreeResource)(MI_COMMON_PROCESS_ResourceInfo_t *));

static CamOsTsem_t            gp_processResSemlock;
static struct CamOsListHead_t g_processResList;
static MI_BOOL                g_processResInited;
static CamOsMemCache_t        gp_processResCachep;
static MI_COMMON_PROCESS_EARLY_FREE_CB gp_fEarlyFreeModResFunc;

static void _MI_COMMON_PROCESS_ResourceDumpInfo(CamProcSeqFile_t *m, void *pData)
{
    MI_U32                           u32Index               = 0;
    MI_ModuleId_e                    eModId                 = E_MI_MODULE_ID_IVE;
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;
    MI_U8                            u8ModName[12]          = {0};
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;
    struct CamOsHListNode_t *        pos1                   = NULL;

    CamProcSeqPrintf(m, "---------------- start dump MI_Process ResourceInfo ------------------------\n");
    CamProcSeqPrintf(m, "%s\t%9s\t%9s\t%9s\t%18s\t%20s\t%9s\t%9s\n", "Pid", "UsedId", "ModuleId", "Level",
                     "u64Key(VAL|TYPE)", "PrivateAddr", "DataSize", "RefCnt");
    CamOsTsemDown(&gp_processResSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_processResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_PROCESS_ProcessResourceInfo_t, process_list);
        u32Index = 0;
        CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
        for (eModId = E_MI_MODULE_ID_IVE; eModId < E_MI_MODULE_ID_MAX; eModId++)
        {
            CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos1, list,
                                               eModId)
            {
                MI_COMMON_ModuleIdToPrefixName(pstResCollect->stResource.eModuleId, (char *)u8ModName);
                CamProcSeqPrintf(m, "%d\t%9d\t%9s\t%9d\t%08X|%08X\t%20p\t%9d\t%9d\n",
                                 pstResCollect->stResource.s32Pid, ++u32Index, u8ModName,
                                 pstResCollect->stResource.eProcessLevel,
                                 (MI_U32)(pstResCollect->stResource.u64Key >> 32),
                                 MI_COMMON_PROCESS_KEYTYPE(pstResCollect->stResource.u64Key), pstResCollect->stResource.pPrivateData,
                                 pstResCollect->stResource.u32DataSize, pstResCollect->u32RefCnt);
            }
        }
        CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    }
    CamOsTsemUp(&gp_processResSemlock);
    CamProcSeqPrintf(m, "---------------- end dump MI_Process ResourceInfo --------------------------\n");
}

static MI_COMMON_PROCESS_ResCollection_t *_MI_COMMON_PROCESS_FindResourceByKey(MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo,
                                                    MI_ModuleId_e eModId, MI_U64 u64Key,
                                                    MI_COMMON_ProcessLevel_e eProcessLevel)
{
    MI_COMMON_PROCESS_ResCollection_t *pstResCollect = NULL;
    struct CamOsHListNode_t *  pos           = NULL;

    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list, eModId)
    {
        if (pstResCollect->stResource.u64Key == u64Key && pstResCollect->stResource.eProcessLevel == eProcessLevel)
        {
            return pstResCollect;
        }
    }
    return NULL;
}

static MI_COMMON_PROCESS_ProcessResourceInfo_t *_MI_COMMON_PROCESS_FindProcessResourceInfoByPid(MI_S32 s32Pid)
{
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;

    if (CAM_OS_LIST_EMPTY(&g_processResList))
    {
        return NULL;
    }
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_processResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_PROCESS_ProcessResourceInfo_t, process_list);
        if (pstProcessResourceInfo->s32Pid == s32Pid)
        {
            return pstProcessResourceInfo;
        }
    }
    return NULL;
}

MI_U32 MI_COMMON_PROCESS_GetResKeyVal(MI_U8 *u8String)
{
    MI_U32 seed = 31;
    MI_U32 hash = 0;

    while (*u8String)
    {
        hash = hash * seed + (*u8String++);
    }
    return hash & 0x7FFFFFFF;
}

MI_S32 MI_COMMON_PROCESS_Init(void)
{
    if (!g_processResInited)
    {
        CamProcEntry_t *pProcess_proc = NULL;

        CAM_OS_INIT_LIST_HEAD(&g_processResList);
        CamOsTsemInit(&gp_processResSemlock, 1);
        CamOsMemCacheCreate(&gp_processResCachep, "mi_process_resouce_cachep", sizeof(MI_COMMON_PROCESS_ResCollection_t), true);
        pProcess_proc = CamProcCreate("mi_process", MI_DEVICE_GetProcCommonModuleDir(),
                                      _MI_COMMON_PROCESS_ResourceDumpInfo, NULL, NULL);
        if (!pProcess_proc)
        {
            CamOsPrintf(KERN_ERR "failed to create procfs file mi_process.\n");
            return E_MI_ERR_FAILED;
        }
        g_processResInited = true;
    }
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_PROCESS_DeInit(void)
{
    if (g_processResInited)
    {
        MI_ModuleId_e                    eModId                 = E_MI_MODULE_ID_IVE;
        MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
        MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;
        struct CamOsListHead_t *         pos                    = NULL;
        struct CamOsListHead_t *         posN                   = NULL;
        struct CamOsHListNode_t *        pos1                   = NULL;

        CamProcRemoveEntry("mi_process", MI_DEVICE_GetProcCommonModuleDir());
        CamOsTsemDown(&gp_processResSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_processResList)
        {
            pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_PROCESS_ProcessResourceInfo_t, process_list);
            CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
            for (eModId = E_MI_MODULE_ID_IVE; eModId < E_MI_MODULE_ID_MAX; eModId++)
            {
                CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos1,
                                                   list, eModId)
                {
                    if (pstResCollect->stResource.pPrivateData && pstResCollect->stResource.u32DataSize)
                    {
                        CamOsMemRelease(pstResCollect->stResource.pPrivateData);
                        pstResCollect->stResource.pPrivateData = NULL;
                    }
                    CAM_OS_HASH_DEL(&pstResCollect->list);
                    CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_PROCESS_ResCollection_t));
                    CamOsMemCacheFree(&gp_processResCachep, pstResCollect);
                }
            }
            CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
            CAM_OS_HASH_INIT(pstProcessResourceInfo->resource_hashlist);
            CAM_OS_LIST_DEL_INIT(&pstProcessResourceInfo->process_list);
            CamOsTsemDeinit(&pstProcessResourceInfo->resource_semlock);
            CamOsMemRelease(pstProcessResourceInfo);
        }
        CAM_OS_LIST_DEL_INIT(&g_processResList);
        CamOsTsemUp(&gp_processResSemlock);
        CamOsTsemDeinit(&gp_processResSemlock);
        CamOsMemCacheDestroy(&gp_processResCachep);
        g_processResInited = false;
    }
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_PROCESS_FindResourcePidByKey(MI_ModuleId_e eModId, MI_U64 u64Key)
{
    MI_S32                           s32Pid                 = 0;
    MI_U32                           u32Count               = 0;
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;
    struct CamOsHListNode_t *        pos1                   = NULL;

    CamOsTsemDown(&gp_processResSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_processResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_PROCESS_ProcessResourceInfo_t, process_list);
        CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
        CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos1, list,
                                           eModId)
        {
            if (pstResCollect->stResource.u64Key == u64Key)
            {
                if (s32Pid == 0 || s32Pid == -1)
                {
                    s32Pid = pstProcessResourceInfo->s32Pid;
                }
                break;
            }
        }
        CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    }
    CamOsTsemUp(&gp_processResSemlock);
    return s32Pid;
}

MI_S32 MI_COMMON_PROCESS_CheckResourceExist(MI_ModuleId_e eModId, MI_U64 u64Key, MI_S32 s32Pid)
{
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;
    struct CamOsHListNode_t *        pos1                   = NULL;

    CamOsTsemDown(&gp_processResSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_processResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_PROCESS_ProcessResourceInfo_t, process_list);
        if (pstProcessResourceInfo->s32Pid == s32Pid)
        {
            CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
            CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos1, list,
                                               eModId)
            {
                if (pstResCollect->stResource.u64Key == u64Key)
                {
                    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
                    CamOsTsemUp(&gp_processResSemlock);
                    return MI_SUCCESS;
                }
            }
            CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
        }
    }
    CamOsTsemUp(&gp_processResSemlock);
    return E_MI_ERR_UNEXIST;
}

static void _MI_COMMON_PROCESS_PutProcessResourceInfo(MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo)
{
    CamOsTsemDown(&gp_processResSemlock);
    pstProcessResourceInfo->u32UseCnt--;
    CamOsTsemUp(&gp_processResSemlock);
}

MI_S32 MI_COMMON_PROCESS_AddResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResourceInfo)
{
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&gp_processResSemlock);
    pstProcessResourceInfo = _MI_COMMON_PROCESS_FindProcessResourceInfoByPid(pstResourceInfo->s32Pid);
    if (!pstProcessResourceInfo)
    {
        pstProcessResourceInfo = CamOsMemAlloc(sizeof(MI_COMMON_PROCESS_ProcessResourceInfo_t));
        if (!pstProcessResourceInfo)
        {
            CamOsPrintf(KERN_ERR "memory not enough to add process resource\n");
            CamOsTsemUp(&gp_processResSemlock);
            return E_MI_ERR_NOMEM;
        }
        CamOsMemset(pstProcessResourceInfo, 0, sizeof(MI_COMMON_PROCESS_ProcessResourceInfo_t));
        pstProcessResourceInfo->s32Pid = pstResourceInfo->s32Pid;
        CAM_OS_HASH_INIT(pstProcessResourceInfo->resource_hashlist);
        CAM_OS_INIT_LIST_HEAD(&pstProcessResourceInfo->process_list);
        CAM_OS_LIST_ADD_TAIL(&pstProcessResourceInfo->process_list, &g_processResList);
        CamOsTsemInit(&pstProcessResourceInfo->resource_semlock, 1);
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&gp_processResSemlock);

    CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
    pstResCollect = _MI_COMMON_PROCESS_FindResourceByKey(pstProcessResourceInfo, pstResourceInfo->eModuleId, pstResourceInfo->u64Key,
                                      pstResourceInfo->eProcessLevel);
    if (!pstResCollect)
    {
        pstResCollect = CamOsMemCacheAlloc(&gp_processResCachep);
        if (!pstResCollect)
        {
            CamOsPrintf(KERN_ERR "memory not enough to add resource info\n");
            CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
            _MI_COMMON_PROCESS_PutProcessResourceInfo(pstProcessResourceInfo);
            return E_MI_ERR_NOMEM;
        }
        CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_PROCESS_ResCollection_t));
        CamOsMemcpy(&pstResCollect->stResource, pstResourceInfo, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        if (pstResourceInfo->u32DataSize && pstResourceInfo->pPrivateData)
        {
            pstResCollect->stResource.pPrivateData = CamOsMemAlloc(pstResourceInfo->u32DataSize);
            if (!pstResCollect->stResource.pPrivateData)
            {
                CamOsPrintf(KERN_ERR "Alloc Private Data Error.\n");
                CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_PROCESS_ResCollection_t));
                CamOsMemCacheFree(&gp_processResCachep, pstResCollect);
                CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
                _MI_COMMON_PROCESS_PutProcessResourceInfo(pstProcessResourceInfo);
                return E_MI_ERR_NOMEM;
            }
            CamOsMemcpy(pstResCollect->stResource.pPrivateData, pstResourceInfo->pPrivateData, pstResourceInfo->u32DataSize);
        }
        pstResCollect->u32RefCnt++;
        pstProcessResourceInfo->u32ResCount++;
        CAM_OS_HASH_ADD(pstProcessResourceInfo->resource_hashlist, &pstResCollect->list, pstResourceInfo->eModuleId);
    }
    else
    {
        pstResCollect->u32RefCnt++;
    }
    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    _MI_COMMON_PROCESS_PutProcessResourceInfo(pstProcessResourceInfo);
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_PROCESS_DelResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResourceInfo)
{
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&gp_processResSemlock);
    pstProcessResourceInfo = _MI_COMMON_PROCESS_FindProcessResourceInfoByPid(pstResourceInfo->s32Pid);
    if (!pstProcessResourceInfo)
    {
        CamOsPrintf(KERN_ERR "current process %d have no resource\n", pstResourceInfo->s32Pid);
        CamOsTsemUp(&gp_processResSemlock);
        return E_MI_ERR_UNEXIST;
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&gp_processResSemlock);

    CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
    pstResCollect = _MI_COMMON_PROCESS_FindResourceByKey(pstProcessResourceInfo, pstResourceInfo->eModuleId, pstResourceInfo->u64Key,
                                      pstResourceInfo->eProcessLevel);
    if (!pstResCollect)
    {
        CamOsPrintf(KERN_ERR "current process %d have not find the resource eMod=%d, key=%llx\n",
                    pstProcessResourceInfo->s32Pid, pstResourceInfo->eModuleId, pstResourceInfo->u64Key);
        CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
        _MI_COMMON_PROCESS_PutProcessResourceInfo(pstProcessResourceInfo);
        return E_MI_ERR_UNEXIST;
    }
    pstResCollect->u32RefCnt--;
    if (!pstResCollect->u32RefCnt)
    {
        if (pstResCollect->stResource.pPrivateData && pstResCollect->stResource.u32DataSize)
        {
            CamOsMemRelease(pstResCollect->stResource.pPrivateData);
            pstResCollect->stResource.pPrivateData = NULL;
        }
        CAM_OS_HASH_DEL(&pstResCollect->list);
        pstProcessResourceInfo->u32ResCount--;
        CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_PROCESS_ResCollection_t));
        CamOsMemCacheFree(&gp_processResCachep, pstResCollect);
    }
    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    _MI_COMMON_PROCESS_PutProcessResourceInfo(pstProcessResourceInfo);
    return MI_SUCCESS;
}

void MI_COMMON_PROCESS_RegisterEarlyFreeCb(MI_COMMON_PROCESS_EARLY_FREE_CB pfEarlyFreeCb)
{
    gp_fEarlyFreeModResFunc = pfEarlyFreeCb;
}

MI_S32 MI_COMMON_PROCESS_Exit(MI_ModuleId_e eModId, MI_S32 s32Pid,
                              MI_S32 (*mi_common_FreeResource)(MI_COMMON_PROCESS_ResourceInfo_t *))
{
    return MI_COMMON_PROCESS_ExitFull(eModId, s32Pid, NULL, mi_common_FreeResource);
}

MI_S32 MI_COMMON_PROCESS_ExitFull(MI_ModuleId_e eModId, MI_S32 s32Pid,
                                  MI_S32 (*mi_common_FreeResourceEarly)(MI_COMMON_PROCESS_ResourceInfo_t *),
                                  MI_S32 (*mi_common_FreeResource)(MI_COMMON_PROCESS_ResourceInfo_t *))
{
    MI_S8                                    s8Index                = 0;
    struct CamOsHListNode_t *                pos                    = NULL;
    MI_COMMON_PROCESS_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_PROCESS_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&gp_processResSemlock);
    pstProcessResourceInfo = _MI_COMMON_PROCESS_FindProcessResourceInfoByPid(s32Pid);
    if (!pstProcessResourceInfo)
    {
        CamOsTsemUp(&gp_processResSemlock);
        return E_MI_ERR_UNEXIST;
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&gp_processResSemlock);

    for (s8Index = E_MI_COMMON_RESOURCE_LEVEL_MAX - 1; s8Index >= E_MI_COMMON_RESOURCE_LEVEL_0; s8Index--)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list, eModId)
        {
            if (pstResCollect->stResource.eProcessLevel == s8Index)
            {
                MI_U32 u32RefCnt = pstResCollect->u32RefCnt;

                while (u32RefCnt--)
                {
                    if (mi_common_FreeResourceEarly)
                    {
                        mi_common_FreeResourceEarly(&pstResCollect->stResource);
                    }
                }
            }
        }
    }

    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list,
                                       E_MI_MODULE_ID_SYS)
    {
        if (gp_fEarlyFreeModResFunc
            && !gp_fEarlyFreeModResFunc(eModId, MI_COMMON_PROCESS_KEYTYPE(pstResCollect->stResource.u64Key),
                                        pstResCollect->stResource.pPrivateData))
        {
            MI_COMMON_PROCESS_DelResource(&pstResCollect->stResource);
        }
    }

    for (s8Index = E_MI_COMMON_RESOURCE_LEVEL_MAX - 1; s8Index >= E_MI_COMMON_RESOURCE_LEVEL_0; s8Index--)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list, eModId)
        {
            if (pstResCollect->stResource.eProcessLevel == s8Index)
            {
                MI_U32 u32RefCnt = pstResCollect->u32RefCnt;

                while (u32RefCnt--)
                {
                    if (mi_common_FreeResource)
                    {
                        mi_common_FreeResource(&pstResCollect->stResource);
                    }
                }
            }
        }
    }

    CamOsTsemDown(&gp_processResSemlock);
    pstProcessResourceInfo->u32UseCnt--;
    if (!pstProcessResourceInfo->u32UseCnt && !pstProcessResourceInfo->u32ResCount)
    {
        CAM_OS_LIST_DEL(&pstProcessResourceInfo->process_list);
        CamOsTsemDeinit(&pstProcessResourceInfo->resource_semlock);
        CamOsMemRelease(pstProcessResourceInfo);
    }
    CamOsTsemUp(&gp_processResSemlock);
    return MI_SUCCESS;
}
