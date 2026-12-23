#include <linux/kernel.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_hash.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "../../include/common/mi_common_process.h"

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

void MI_COMMON_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name)
{
    switch (eModuleId)
    {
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
        case E_MI_MODULE_ID_VPE:
            strcpy(prefix_name, "mi_vpe");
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
        case E_MI_MODULE_ID_DIVP:
            strcpy(prefix_name, "mi_divp");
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
        case E_MI_MODULE_ID_ISP:
            strcpy(prefix_name, "mi_isp");
            break;
        case E_MI_MODULE_ID_SCL:
            strcpy(prefix_name, "mi_scl");
            break;
        case E_MI_MODULE_ID_WBC:
            strcpy(prefix_name, "mi_wbc");
            break;
        case E_MI_MODULE_ID_DSP:
            strcpy(prefix_name, "mi_dsp");
            break;
        case E_MI_MODULE_ID_PCIE:
            strcpy(prefix_name, "mi_pcie");
            break;
        case E_MI_MODULE_ID_DUMMY:
            strcpy(prefix_name, "mi_dummy");
            break;
        case E_MI_MODULE_ID_NIR:
            strcpy(prefix_name, "mi_nir");
            break;
        case E_MI_MODULE_ID_DPU:
            strcpy(prefix_name, "mi_dpu");
            break;
        default:
            CamOsPrintf("fail,error!!!  eModuleId is %d ,bigger than E_MI_MODULE_ID_MAX=%d\n", eModuleId, E_MI_MODULE_ID_MAX);
            break;
    }
}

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
                                     pstResCollect->stResource.s32Pid, u32Index, u8ModName,
                                     pstResCollect->stResource.eProcessLevel,
                                     (MI_U32)(pstResCollect->stResource.u64Key >> 32),
                                     (MI_U32)pstResCollect->stResource.u64Key, pstResCollect->stResource.pPrivateData,
                                     pstResCollect->stResource.u32DataSize, pstResCollect->u32RefCnt);
                    u32Index++;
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

static void PutProcessResourceInfo(MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo)
{
    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo->u32UseCnt--;
    CamOsTsemUp(&g_ProcessResSemlock);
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
            return -1;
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
                        memset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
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
            return -1;
        }
        memset(pstProcessResourceInfo, 0, sizeof(MI_COMMON_ProcessResourceInfo_t));
        pstProcessResourceInfo->s32Pid = pstResourceInfo->s32Pid;
        CAM_OS_HASH_INIT(pstProcessResourceInfo->resource_hashlist);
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
        memset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
        pstResCollect->stResource = *pstResourceInfo;
        if (pstResourceInfo->u32DataSize && pstResourceInfo->pPrivateData)
        {
            pstResCollect->stResource.pPrivateData = CamOsMemAlloc(pstResourceInfo->u32DataSize);
            if (!pstResCollect->stResource.pPrivateData)
            {
                CamOsPrintf(KERN_ERR "Alloc Private Data Error.\n");
                memset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
                CamOsMemCacheFree(&g_ProcessResCachep, pstResCollect);
                goto fail;
            }
            memcpy(pstResCollect->stResource.pPrivateData, pstResourceInfo->pPrivateData, pstResourceInfo->u32DataSize);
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
    return -1;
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
        return -1;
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
        return -1;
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
        memset(pstResCollect, 0, sizeof(MI_COMMON_ResCollection_t));
        CamOsMemCacheFree(&g_ProcessResCachep, pstResCollect);
    }
    CamOsTsemUp(&pstProcessResourceInfo->resource_semlock);
    PutProcessResourceInfo(pstProcessResourceInfo);
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_ProcessExit(MI_ModuleId_e eModId, MI_S32 s32Pid,
                             MI_S32 (*mi_common_FreeResource)(MI_COMMON_ResourceInfo_t *))
{
    MI_U8                            u8Index                = 0;
    struct CamOsHListNode_t *        pos                    = NULL;
    MI_COMMON_ProcessResourceInfo_t *pstProcessResourceInfo = NULL;
    MI_COMMON_ResCollection_t *      pstResCollect          = NULL;

    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo = FindProcessResourceInfoByPid(s32Pid);
    if (!pstProcessResourceInfo)
    {
        CamOsTsemUp(&g_ProcessResSemlock);
        return -1;
    }
    pstProcessResourceInfo->u32UseCnt++;
    CamOsTsemUp(&g_ProcessResSemlock);

    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(pstProcessResourceInfo->resource_hashlist, pstResCollect, pos, list, eModId)
    {
        for (u8Index = E_MI_COMMON_RESOURCE_LEVEL_MAX - 1; u8Index >= E_MI_COMMON_RESOURCE_LEVEL_0; u8Index--)
        {
            if (pstResCollect->stResource.eProcessLevel == u8Index)
            {
                MI_U32 u32RefCnt = pstResCollect->u32RefCnt;

                while (u32RefCnt--)
                {
                    if (mi_common_FreeResource)
                    {
                        mi_common_FreeResource(&pstResCollect->stResource);
                    }
                }
                break;
            }
        }
    }

    CamOsTsemDown(&g_ProcessResSemlock);
    pstProcessResourceInfo->u32UseCnt--;
    if (!pstProcessResourceInfo->u32UseCnt && CAM_OS_HLIST_EMPTY(pstProcessResourceInfo->resource_hashlist)
        && !pstProcessResourceInfo->u32ResCount)
    {
        CAM_OS_LIST_DEL(&pstProcessResourceInfo->process_list);
        CamOsMemRelease(pstProcessResourceInfo);
    }
    CamOsTsemUp(&g_ProcessResSemlock);
    return MI_SUCCESS;
}
