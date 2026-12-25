#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_hash.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "../../include/common/mi_common_process.h"
#include "../../include/internal/kernel/mi_common_internal.h"

#define MI_COMMON_RESOURCE_HASH_BITS 6

struct MI_COMMON_ResCollection_s
{
    MI_COMMON_ResourceInfo_t stResource;
    MI_U32                   u32RefCnt;
    struct CamOsHListNode_t  list;
};

typedef struct MI_COMMON_ResCollection_s MI_COMMON_ResCollection_t;

struct MI_COMMON_ProcessResourceInfo_s
{
    MI_S32                  s32Pid;
    MI_U32                  u32ResCount;
    MI_U32                  u32UseCnt;
    CamOsTsem_t             resource_semlock;
    struct CamOsHListHead_t resource_hashlist[1 << MI_COMMON_RESOURCE_HASH_BITS];
    struct CamOsListHead_t  process_list;
};

typedef struct MI_COMMON_ProcessResourceInfo_s MI_COMMON_ProcessResourceInfo_t;

CamProcEntry_t *MI_DEVICE_GetProcCommonModuleDir(void);
MI_S32          MI_COMMON_ProcessInit(void);
MI_S32          MI_COMMON_ProcessDeInit(void);

static CamOsTsem_t            g_ProcessResSemlock;
static struct CamOsListHead_t g_ProcessResList;
static MI_BOOL                g_ProcessResInited;
static CamOsMemCache_t        g_ProcessResCachep;
static MI_S32 (*g_pfnProcessEarlyFree)(MI_ModuleId_e eModId, MI_U32 u32Key, void *pPrivateData);

static void MI_COMMON_ProcessResource_DumpInfo(CamProcSeqFile_t *m, void *pData)
{
    MI_U32                           u32Index               = 0;
    MI_ModuleId_e                    eModId                 = E_MI_MODULE_ID_IVE;
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;
    MI_U8                            u8ModName[12]          = {0};
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;
    struct CamOsHListNode_t *        pos1                   = NULL;

    CamProcSeqPrintf(m, "---------------- start dump MI_Process ResourceInfo ------------------------\n");
    CamProcSeqPrintf(m, "%s\t%9s\t%9s\t%9s\t%18s\t%20s\t%9s\t%9s\n", "Pid", "UsedId", "ModuleId", "Level",
                     "u64Key(VAL|TYPE)", "PrivateAddr", "DataSize", "RefCnt");
    CamOsTsemDown(&g_ProcessResSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_ProcessResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_ProcessResourceInfo_t, process_list);
        if (pstProcessResourceInfo)
        {
            u32Index = 0;
            CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
            for (eModId = E_MI_MODULE_ID_IVE; eModId < E_MI_MODULE_ID_MAX; eModId++)
            {
                CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos1, list,
                                                   eModId)
                {
                    MI_COMMON_ModuleIdToPrefixName(pstResCollect->stResource.eModuleId, (char *)u8ModName);
                    CamProcSeqPrintf(m, "%d\t%9d\t%9s\t%9d\t%08X|%08X\t%20p\t%9d\t%9d\n",
                                     pstResCollect->stResource.s32Pid, u32Index++, u8ModName,
                                     pstResCollect->stResource.eProcessLevel,
                                     (MI_U32)(pstResCollect->stResource.u64Key >> 32),
                                     (MI_U32)pstResCollect->stResource.u64Key, pstResCollect->stResource.pPrivateData,
                                     pstResCollect->stResource.u32DataSize, pstResCollect->u32RefCnt);
                }
            }
            CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
        }
    }
    CamOsTsemUp(&g_ProcessResSemlock);
    CamProcSeqPrintf(m, "---------------- end dump MI_Process ResourceInfo --------------------------\n");
}

static MI_COMMON_ResCollection_t *FindResourceByKey(MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo,
                                                    MI_ModuleId_e eModId, MI_U64 u64Key,
                                                    MI_COMMON_ProcessLevel_e eProcessLevel)
{
    MI_COMMON_ResCollection_t *pstResCollect = NULL;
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

static MI_COMMON_ProcessResourceInfo_t *FindProcessResourceInfoByPid(MI_S32 s32Pid)
{
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;

    if (CAM_OS_LIST_EMPTY(&g_ProcessResList))
    {
        return NULL;
    }
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_ProcessResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_ProcessResourceInfo_t, process_list);
        if (pstProcessResourceInfo && pstProcessResourceInfo->s32Pid == s32Pid)
        {
            return pstProcessResourceInfo;
        }
    }
    return NULL;
}

MI_U32 MI_COMMON_GetResKeyVal(MI_U8 *u8String)
{
    MI_U32 seed = 31;
    MI_U32 hash = 0;

    while (*u8String)
    {
        hash = hash * seed + (*u8String++);
    }
    return hash & 0x7FFFFFFF;
}

MI_S32 MI_COMMON_ProcessInit(void)
{
    if (!g_ProcessResInited)
    {
        CamProcEntry_t *pProcess_proc = NULL;

        CAM_OS_INIT_LIST_HEAD(&g_ProcessResList);
        CamOsTsemInit(&g_ProcessResSemlock, 1);
        CamOsMemCacheCreate(&g_ProcessResCachep, "mi_process_resouce_cachep", sizeof(MI_COMMON_ResCollection_t), true);
        pProcess_proc = CamProcCreate("mi_process", MI_DEVICE_GetProcCommonModuleDir(),
                                      MI_COMMON_ProcessResource_DumpInfo, NULL, NULL);
        if (!pProcess_proc)
        {
            CamOsPrintf(KERN_ERR "failed to create procfs file mi_process.\n");
            return E_MI_ERR_FAILED;
        }
        g_ProcessResInited = true;
    }
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_ProcessDeInit(void)
{
    if (g_ProcessResInited)
    {
        MI_ModuleId_e                    eModId                 = E_MI_MODULE_ID_IVE;
        MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
        MI_COMMON_ResCollection_t *      pstResCollect          = NULL;
        struct CamOsListHead_t *         pos                    = NULL;
        struct CamOsListHead_t *         posN                   = NULL;
        struct CamOsHListNode_t *        pos1                   = NULL;

        CamProcRemoveEntry("mi_process", MI_DEVICE_GetProcCommonModuleDir());
        CamOsTsemDown(&g_ProcessResSemlock);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_ProcessResList)
        {
            pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_ProcessResourceInfo_t, process_list);
            if (pstProcessResourceInfo)
            {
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
                        CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
                        CamOsMemCacheFree(&g_ProcessResCachep, pstResCollect);
                    }
                }
                CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
                CAM_OS_HASH_INIT(pstProcessResourceInfo->resource_hashlist);
                CAM_OS_LIST_DEL_INIT(&pstProcessResourceInfo->process_list);
                CamOsTsemDeinit(&pstProcessResourceInfo->resource_semlock);
                CamOsMemRelease(pstProcessResourceInfo);
            }
        }
        CAM_OS_LIST_DEL_INIT(&g_ProcessResList);
        CamOsTsemUp(&g_ProcessResSemlock);
        CamOsTsemDeinit(&g_ProcessResSemlock);
        CamOsMemCacheDestroy(&g_ProcessResCachep);
        g_ProcessResInited = false;
    }
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_FindResourcePidByKey(MI_ModuleId_e eModId, MI_U64 u64Key)
{
    MI_S32                           s32Pid                 = 0;
    MI_U32                           u32Count               = 0;
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;
    struct CamOsHListNode_t *        pos1                   = NULL;

    CamOsTsemDown(&g_ProcessResSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_ProcessResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_ProcessResourceInfo_t, process_list);
        if (pstProcessResourceInfo)
        {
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
    }
    CamOsTsemUp(&g_ProcessResSemlock);
    return s32Pid;
}

MI_S32 MI_COMMON_CheckResourceExist(MI_ModuleId_e eModId, MI_U64 u64Key, MI_S32 s32Pid)
{
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;
    struct CamOsListHead_t *         pos                    = NULL;
    struct CamOsListHead_t *         posN                   = NULL;
    struct CamOsHListNode_t *        pos1                   = NULL;

    CamOsTsemDown(&g_ProcessResSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, posN, &g_ProcessResList)
    {
        pstProcessResourceInfo = CAM_OS_LIST_ENTRY(pos, MI_COMMON_ProcessResourceInfo_t, process_list);
        if (pstProcessResourceInfo && pstProcessResourceInfo->s32Pid == s32Pid)
        {
            CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
            CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos1, list,
                                               eModId)
            {
                if (pstResCollect->stResource.u64Key == u64Key)
                {
                    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
                    CamOsTsemUp(&g_ProcessResSemlock);
                    return MI_SUCCESS;
                }
            }
            CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
        }
    }
    CamOsTsemUp(&g_ProcessResSemlock);
    return E_MI_ERR_UNEXIST;
}

static void PutProcessResourceInfo(MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo)
{
    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo->u32UseCnt--;
    CamOsTsemUp(&g_ProcessResSemlock);
}

MI_S32 MI_COMMON_AddResource(MI_COMMON_ResourceInfo_t *pstResourceInfo)
{
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo = FindProcessResourceInfoByPid(pstResourceInfo->s32Pid);
    if (!pstProcessResourceInfo)
    {
        pstProcessResourceInfo = CamOsMemAlloc(sizeof(MI_COMMON_ProcessResourceInfo_t));
        if (!pstProcessResourceInfo)
        {
            CamOsPrintf(KERN_ERR "memory not enough to add process resource\n");
            CamOsTsemUp(&g_ProcessResSemlock);
            return E_MI_ERR_NOMEM;
        }
        CamOsMemset(pstProcessResourceInfo, 0, sizeof(MI_COMMON_ProcessResourceInfo_t));
        pstProcessResourceInfo->s32Pid = pstResourceInfo->s32Pid;
        CAM_OS_HASH_INIT(pstProcessResourceInfo->resource_hashlist);
        CAM_OS_INIT_LIST_HEAD(&pstProcessResourceInfo->process_list);
        CAM_OS_LIST_ADD_TAIL(&pstProcessResourceInfo->process_list, &g_ProcessResList);
        CamOsTsemInit(&pstProcessResourceInfo->resource_semlock, 1);
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&g_ProcessResSemlock);

    CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
    pstResCollect = FindResourceByKey(pstProcessResourceInfo, pstResourceInfo->eModuleId, pstResourceInfo->u64Key,
                                      pstResourceInfo->eProcessLevel);
    if (!pstResCollect)
    {
        pstResCollect = CamOsMemCacheAlloc(&g_ProcessResCachep);
        if (!pstResCollect)
        {
            CamOsPrintf(KERN_ERR "memory not enough to add resource info\n");
            goto fail;
        }
        CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
        CamOsMemcpy(&pstResCollect->stResource, pstResourceInfo, sizeof(MI_COMMON_ResourceInfo_t));
        if (pstResourceInfo->u32DataSize && pstResourceInfo->pPrivateData)
        {
            pstResCollect->stResource.pPrivateData = CamOsMemAlloc(pstResourceInfo->u32DataSize);
            if (!pstResCollect->stResource.pPrivateData)
            {
                CamOsPrintf(KERN_ERR "Alloc Private Data Error.\n");
                CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
                CamOsMemCacheFree(&g_ProcessResCachep, pstResCollect);
                goto fail;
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
    PutProcessResourceInfo(pstProcessResourceInfo);
    return MI_SUCCESS;

fail:
    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    PutProcessResourceInfo(pstProcessResourceInfo);
    return E_MI_ERR_NOMEM;
}

MI_S32 MI_COMMON_DelResource(MI_COMMON_ResourceInfo_t *pstResourceInfo)
{
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo = FindProcessResourceInfoByPid(pstResourceInfo->s32Pid);
    if (!pstProcessResourceInfo)
    {
        CamOsPrintf(KERN_ERR "current process %d have no resource\n", pstResourceInfo->s32Pid);
        CamOsTsemUp(&g_ProcessResSemlock);
        return E_MI_ERR_UNEXIST;
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&g_ProcessResSemlock);

    CamOsTsemDown(&pstProcessResourceInfo->resource_semlock);
    pstResCollect = FindResourceByKey(pstProcessResourceInfo, pstResourceInfo->eModuleId, pstResourceInfo->u64Key,
                                      pstResourceInfo->eProcessLevel);
    if (!pstResCollect)
    {
        CamOsPrintf(KERN_ERR "current process %d have not find the resource eMod=%d, key=%llx\n",
                    pstProcessResourceInfo->s32Pid, pstResourceInfo->eModuleId, pstResourceInfo->u64Key);
        CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
        PutProcessResourceInfo(pstProcessResourceInfo);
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
        CamOsMemset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
        CamOsMemCacheFree(&g_ProcessResCachep, pstResCollect);
    }
    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    PutProcessResourceInfo(pstProcessResourceInfo);
    return MI_SUCCESS;
}

void MI_COMMON_ProcessRegisterEarlyFreeCb(MI_S32 (*pfnEarlyFree)(MI_ModuleId_e eModId, MI_U32 u32Key, void *pPrivateData))
{
    g_pfnProcessEarlyFree = pfnEarlyFree;
}

MI_S32 MI_COMMON_ProcessExit(MI_ModuleId_e eModId, MI_S32 s32Pid,
                             MI_S32 (*mi_common_FreeResource)(MI_COMMON_ResourceInfo_t *))
{
    MI_S32                           s32Index               = 0;
    MI_U32                           u32RefCnt              = 0;
    struct CamOsHListNode_t *        pos                    = NULL;
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo = FindProcessResourceInfoByPid(s32Pid);
    if (!pstProcessResourceInfo)
    {
        CamOsTsemUp(&g_ProcessResSemlock);
        return E_MI_ERR_UNEXIST;
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&g_ProcessResSemlock);

    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list,
                                       E_MI_MODULE_ID_SYS)
    {
        if (g_pfnProcessEarlyFree
            && !g_pfnProcessEarlyFree(eModId, (MI_U32)pstResCollect->stResource.u64Key,
                                      pstResCollect->stResource.pPrivateData))
        {
            MI_COMMON_DelResource(&pstResCollect->stResource);
        }
    }

    for (s32Index = E_MI_COMMON_RESOURCE_LEVEL_MAX - 1; s32Index >= E_MI_COMMON_RESOURCE_LEVEL_0; s32Index--)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list, eModId)
        {
            if (pstResCollect->stResource.eProcessLevel == s32Index)
            {
                u32RefCnt = pstResCollect->u32RefCnt;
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

    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo->u32UseCnt--;
    if (!pstProcessResourceInfo->u32UseCnt && !pstProcessResourceInfo->u32ResCount)
    {
        CAM_OS_LIST_DEL(&pstProcessResourceInfo->process_list);
        CamOsTsemDeinit(&pstProcessResourceInfo->resource_semlock);
        CamOsMemRelease(pstProcessResourceInfo);
    }
    CamOsTsemUp(&g_ProcessResSemlock);
    return MI_SUCCESS;
}
