#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_fs_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_device.h"
#include "cjson.h"
#include "mi_common_cjson.h"

#define JSON_PATH_SIZE     128
#define JSON_NEW_PATH_SIZE JSON_PATH_SIZE

typedef struct MI_COMMON_CJSON_CusJson_s
{
    struct CamOsListHead_t list;
    char                   aJsonPath[JSON_PATH_SIZE];
    cJSON *                pJson;
} MI_COMMON_CJSON_CusJson_t;

cJSON *MI_COMMON_CJSON_GetCustomerCjson(const char *path);
cJSON *MI_COMMON_CJSON_AddCustomerCjson(const char *path);
void   MI_COMMON_CJSON_FreeCustomerCjson(const char *path);
void   MI_COMMON_CJSON_DumpInfoCustomerCjson(void);
cJSON *MI_COMMON_CJSON_Parse(const char *value);
void   MI_COMMON_CJSON_FreeAllCustomerCjson(void);
char * MI_COMMON_CJSON_GetConfigJsonPath(void);

char *gp_jsonPath                      = "/config/";
char  g_configJsonPath[JSON_PATH_SIZE] = "/misc/config.json";

static CamOsMemCache_t gp_miCommonCjsonCacheLevel1;
static CamOsMemCache_t gp_miCommonCjsonCacheLevel2;
static CamOsMemCache_t gp_miCommonCjsonCacheLevel3;
static CamOsMemCache_t gp_miCommonCjsonCacheLevel4;

static CAM_OS_LIST_HEAD(g_miCommonGlobalCusJsonList);

static char *_MI_COMMON_CJSON_GetAllPath(const char *path, char *pNewPath, MI_U32 size)
{
    MI_U32 pathLen;

    if (!path || !*path)
    {
        return NULL;
    }
    pathLen = CamOsStrlen(path);
    if (pathLen >= size)
    {
        return NULL;
    }
    if (*path == '/')
    {
        CamOsStrncpy(pNewPath, path, size - 1);
    }
    else
    {
        pathLen += CamOsStrlen(gp_jsonPath);
        if (pathLen >= size)
        {
            return NULL;
        }
        CamOsStrncpy(pNewPath, gp_jsonPath, size - 1);
        CamOsStrcat(pNewPath, path);
    }
    return pNewPath;
}

cJSON *MI_COMMON_CJSON_GetCustomerCjson(const char *path)
{
    MI_COMMON_CJSON_CusJson_t *pCusJson;
    MI_COMMON_CJSON_CusJson_t *pNext;
    char                 aNewPath[JSON_NEW_PATH_SIZE] = {0};
    char *               pAllPath                     = _MI_COMMON_CJSON_GetAllPath(path, aNewPath, sizeof(aNewPath));

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCusJson, pNext, &g_miCommonGlobalCusJsonList, list)
    {
        if (!pAllPath || !CamOsStrncmp(pAllPath, pCusJson->aJsonPath, CamOsStrlen(pAllPath) + 1))
        {
            return pCusJson->pJson;
        }
    }
    if (!pAllPath)
    {
        return NULL;
    }
    return MI_COMMON_CJSON_AddCustomerCjson(pAllPath);
}

cJSON *MI_COMMON_CJSON_AddCustomerCjson(const char *path)
{
    MI_COMMON_CJSON_CusJson_t *pCusJson;
    cJSON *              pJson;
    char                 aNewPath[JSON_NEW_PATH_SIZE] = {0};
    char *               pAllPath                     = _MI_COMMON_CJSON_GetAllPath(path, aNewPath, sizeof(aNewPath));

    if (!pAllPath)
    {
        CamOsPrintf("[%s][%d] Not support add path=NULL.\n", __FUNCTION__, 143);
        return NULL;
    }
    pJson = MI_COMMON_CJSON_Load(pAllPath);
    if (!pJson)
    {
        CamOsPrintf(KERN_DEBUG " MI_COMMON_CJSON_Load(%s) NULL!\n", pAllPath);
        return NULL;
    }
    pCusJson = CamOsMemAlloc(sizeof(MI_COMMON_CJSON_CusJson_t));
    if (!pCusJson)
    {
        CamOsPrintf("CamOsMemAlloc(sizeof(MI_COMMON_CJSON_CusJson_t)) NULL!\n");
        MI_COMMON_CJSON_Delete(pJson);
        return NULL;
    }
    CamOsStrncpy(pCusJson->aJsonPath, pAllPath, CamOsStrlen(pAllPath) + 1);
    pCusJson->pJson = pJson;
    CAM_OS_LIST_ADD_TAIL(&pCusJson->list, &g_miCommonGlobalCusJsonList);
    return pJson;
}

void MI_COMMON_CJSON_FreeCustomerCjson(const char *path)
{
    MI_COMMON_CJSON_CusJson_t *pCusJson;
    MI_COMMON_CJSON_CusJson_t *pNext;
    char                 aNewPath[JSON_NEW_PATH_SIZE] = {0};
    char *               pAllPath;

    if (!path)
    {
        CamOsPrintf("[%s][%d] Not support free path=NULL.\n", __FUNCTION__, 174);
        return;
    }
    pAllPath = _MI_COMMON_CJSON_GetAllPath(path, aNewPath, sizeof(aNewPath));
    if (!pAllPath)
    {
        CamOsPrintf("[%s][%d] Not support free path=NULL.\n", __FUNCTION__, 181);
        return;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCusJson, pNext, &g_miCommonGlobalCusJsonList, list)
    {
        if (!CamOsStrncmp(pCusJson->aJsonPath, pAllPath, CamOsStrlen(pAllPath) + 1))
        {
            MI_COMMON_CJSON_Delete(pCusJson->pJson);
            CAM_OS_LIST_DEL(&pCusJson->list);
            CamOsMemRelease(pCusJson);
        }
    }
    MI_COMMON_CJSON_DumpInfoCustomerCjson();
}

void MI_COMMON_CJSON_DumpInfoCustomerCjson(void)
{
    MI_COMMON_CJSON_CusJson_t *pCusJson;
    int                  i = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pCusJson, &g_miCommonGlobalCusJsonList, list)
    {
        CamOsPrintf("pCusJson[%d]->aJsonPath :%s\n", i, pCusJson->aJsonPath);
        i++;
    }
}

cJSON *MI_COMMON_CJSON_Parse(const char *value)
{
    return cJSON_Parse(value);
}

cJSON_bool MI_COMMON_CJSON_HasObjectItem(const cJSON *object, const char *string)
{
    return cJSON_HasObjectItem(object, string);
}

cJSON *MI_COMMON_CJSON_GetObjectItem(const cJSON *const object, const char *const string)
{
    return cJSON_GetObjectItem(object, string);
}

int MI_COMMON_CJSON_GetArraySize(const cJSON *array)
{
    return cJSON_GetArraySize(array);
}

cJSON *MI_COMMON_CJSON_GetArrayItem(const cJSON *array, int index)
{
    return cJSON_GetArrayItem(array, index);
}

char *MI_COMMON_CJSON_Print(const cJSON *item)
{
    return cJSON_Print(item);
}

void MI_COMMON_CJSON_Delete(cJSON *c)
{
    cJSON_Delete(c);
}

static MI_S32 _MI_COMMON_CJSON_GetFileSize(const char *pName)
{
    CamFsFd fd;
    MI_S32  s32Size;

    if (CamFsOpen(&fd, pName, CAM_FS_O_RDONLY, 0644) != CAM_FS_OK)
    {
        CamOsPrintf(KERN_DEBUG "CAM_FS_OK != s32Ret, open[%s] fail.\n", pName);
        return -1;
    }
    s32Size = CamFsSeek(fd, 0, CAM_FS_SEEK_END);
    CamFsClose(fd);
    return s32Size;
}

cJSON *MI_COMMON_CJSON_Load(const char *filename)
{
    cJSON * pJson = NULL;
    CamFsFd fd      = NULL;
    char *  pBuf;
    int     s32Size;
    int     s32ReadSize;
    int     s32Ret;

    s32Size = _MI_COMMON_CJSON_GetFileSize(filename) + 1;
    if (s32Size <= 0)
    {
        CamOsPrintf(KERN_DEBUG "cjson: %s get file size error.\n", filename);
        return NULL;
    }
    pBuf = CamOsMemAlloc(s32Size + 1);
    if (!pBuf)
    {
        CamOsPrintf("cjson: no mem to alloc\n");
        return NULL;
    }
    CamOsMemset(pBuf, 0, s32Size + 1);
    s32Ret = CamFsOpen(&fd, filename, CAM_FS_O_RDONLY, 0644);
    if (s32Ret != CAM_FS_OK)
    {
        CamOsPrintf("cjson: Open[%s] error\n", filename);
        CamOsMemRelease(pBuf);
        return NULL;
    }
    s32ReadSize = CamFsRead(fd, pBuf, s32Size);
    if (s32ReadSize <= 0)
    {
        CamOsPrintf("cjson: read[%s] error, s32ReadSize:%d.\n", filename, s32ReadSize);
        goto out;
    }
    pJson = cJSON_Parse(pBuf);
    if (!pJson)
    {
        CamOsPrintf("cjson: parser[%s] error\n pBuf:%s.\n", filename, pBuf);
    }
out:
    CamOsMemRelease(pBuf);
    CamFsClose(fd);
    return pJson;
}

void MI_COMMON_CJSON_FreeAllCustomerCjson(void)
{
    MI_COMMON_CJSON_CusJson_t *pCusJson;
    MI_COMMON_CJSON_CusJson_t *pNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCusJson, pNext, &g_miCommonGlobalCusJsonList, list)
    {
        if (!pCusJson->pJson)
        {
            CamOsPrintf("bad pJson!!!\n");
            continue;
        }
        MI_COMMON_CJSON_Delete(pCusJson->pJson);
        CAM_OS_LIST_DEL(&pCusJson->list);
        CamOsMemRelease(pCusJson);
    }
}

char *MI_COMMON_CJSON_GetConfigJsonPath(void)
{
    return g_configJsonPath;
}

static char *_MI_COMMON_CJSON_ConfigCjsonPrint(void)
{
    MI_COMMON_CJSON_CusJson_t *pCusJson;

    if (g_miCommonGlobalCusJsonList.pNext && g_miCommonGlobalCusJsonList.pNext != &g_miCommonGlobalCusJsonList)
    {
        pCusJson = CAM_OS_LIST_ENTRY(g_miCommonGlobalCusJsonList.pNext, MI_COMMON_CJSON_CusJson_t, list);
        return MI_COMMON_CJSON_Print(pCusJson->pJson);
    }
    return NULL;
}

static void _MI_COMMON_CJSON_ConfigJsonProcRead(CamProcSeqFile_t *s, void *pData)
{
    char *pStr = _MI_COMMON_CJSON_ConfigCjsonPrint();

    if (pStr)
    {
        CamProcSeqPrintf(s, "%s\n", pStr);
        CamOsMemRelease(pStr);
    }
    else
    {
        CamProcSeqPrintf(s, "%s\n", "json list empty!");
    }
}

static void _MI_COMMON_CJSON_ConfigJsonProcWrite(char *pBuf, int nLen, void *pData)
{
    int min;

    if (nLen > 1)
    {
        min = nLen > JSON_PATH_SIZE ? JSON_PATH_SIZE : nLen;
        CamOsMemset(g_configJsonPath, 0, sizeof(g_configJsonPath));
        CamOsMemcpy(g_configJsonPath, pBuf, min);
        g_configJsonPath[min - 1] = '\0';
    }

    if (g_miCommonGlobalCusJsonList.pNext && g_miCommonGlobalCusJsonList.pNext != &g_miCommonGlobalCusJsonList)
    {
        cJSON *                    pJson;
        MI_COMMON_CJSON_CusJson_t *pCusJson;

        pJson = MI_COMMON_CJSON_Load(g_configJsonPath);
        if (pJson)
        {
            pCusJson = CAM_OS_LIST_ENTRY(g_miCommonGlobalCusJsonList.pNext, MI_COMMON_CJSON_CusJson_t, list);
            MI_COMMON_CJSON_Delete(pCusJson->pJson);
            pCusJson->pJson = pJson;
            CamOsStrncpy(pCusJson->aJsonPath, g_configJsonPath, CamOsStrlen(g_configJsonPath) + 1);
            CamOsPrintf("reload %s success!\n", g_configJsonPath);
        }
        else
        {
            CamOsPrintf("reload %s fail!\n", g_configJsonPath);
        }
    }
}

static MI_S32 _MI_COMMON_CJSON_CreateCjsonProc(void)
{
    if (!CamProcCreate("config_json", MI_DEVICE_GetProcCommonModuleDir(), _MI_COMMON_CJSON_ConfigJsonProcRead, _MI_COMMON_CJSON_ConfigJsonProcWrite,
                       NULL))
    {
        CamOsPrintf("proc_create_seq json err\n");
        return -1;
    }
    return 0;
}

static void *_MI_COMMON_CJSON_MemoryAlloc(unsigned long size)
{
    if (size <= 8)
    {
        return CamOsMemCacheAlloc(&gp_miCommonCjsonCacheLevel1);
    }
    else if (size <= 16)
    {
        return CamOsMemCacheAlloc(&gp_miCommonCjsonCacheLevel2);
    }
    else if (size <= 24)
    {
        return CamOsMemCacheAlloc(&gp_miCommonCjsonCacheLevel3);
    }
    else if (size <= sizeof(cJSON))
    {
        return CamOsMemCacheAlloc(&gp_miCommonCjsonCacheLevel4);
    }
    return CamOsMemAlloc(size);
}

static void _MI_COMMON_CJSON_MemoryFree(void *pointer)
{
    CamOsMemRelease(pointer);
}

#define CJSON_EXEC(line, func)                                                                        \
    do                                                                                                \
    {                                                                                                 \
        MI_S32 _ret = func;                                                                           \
        if (_ret)                                                                                     \
        {                                                                                             \
            CamOsPrintf("[%s %d]exec function failed, error:%x\n", __FUNCTION__, line, _ret);         \
            return _ret;                                                                              \
        }                                                                                             \
    } while (0)

static MI_S32 _MI_COMMON_CJSON_MemoryInit(void)
{
    cJSON_Hooks hooks;

    CamOsMemset(&hooks, 0, sizeof(hooks));
    hooks.malloc_fn = _MI_COMMON_CJSON_MemoryAlloc;
    hooks.free_fn   = _MI_COMMON_CJSON_MemoryFree;
    cJSON_InitHooks(&hooks);
    CJSON_EXEC(557, CamOsMemCacheCreate(&gp_miCommonCjsonCacheLevel1, "gp_miCommonCjsonCacheLevel1", 8, 0));
    CJSON_EXEC(559, CamOsMemCacheCreate(&gp_miCommonCjsonCacheLevel2, "gp_miCommonCjsonCacheLevel2", 16, 0));
    CJSON_EXEC(561, CamOsMemCacheCreate(&gp_miCommonCjsonCacheLevel3, "gp_miCommonCjsonCacheLevel3", 24, 0));
    CJSON_EXEC(563, CamOsMemCacheCreate(&gp_miCommonCjsonCacheLevel4, "gp_miCommonCjsonCacheLevel4", sizeof(cJSON), 0));
    return 0;
}

static void _MI_COMMON_CJSON_MemoryDeinit(void)
{
    CamOsPrintf("Cache Destroy!\n");
    CamOsMemCacheDestroy(&gp_miCommonCjsonCacheLevel1);
    CamOsMemCacheDestroy(&gp_miCommonCjsonCacheLevel2);
    CamOsMemCacheDestroy(&gp_miCommonCjsonCacheLevel3);
    CamOsMemCacheDestroy(&gp_miCommonCjsonCacheLevel4);
}

int MI_COMMON_CJSON_InitCustomerCjson(void)
{
    char * configJsonPath2   = "/config/config.json";
    char * configJsonPath3   = "/config/model/config.json";
    char * configJsonPath4   = "/vendor/etc/config.json";
    char * configJsonPath5   = "/system/etc/config.json";
    char * aConfigJsonPath[] = {g_configJsonPath, configJsonPath2, configJsonPath3, configJsonPath4, configJsonPath5};
    cJSON *mPCustomerjson    = NULL;
    char **ppConfigJsonPath  = aConfigJsonPath;
    int    pathArraySize     = sizeof(aConfigJsonPath) / sizeof(aConfigJsonPath[0]);

    _MI_COMMON_CJSON_MemoryInit();
    for (; pathArraySize > 0; pathArraySize--)
    {
        mPCustomerjson = MI_COMMON_CJSON_GetCustomerCjson(*ppConfigJsonPath);
        if (mPCustomerjson)
        {
            int cpSize = CamOsStrlen(*ppConfigJsonPath);

            CamOsMemcpy(g_configJsonPath, *ppConfigJsonPath, cpSize);
            g_configJsonPath[cpSize] = '\0';
            CamOsPrintf(KERN_DEBUG "\x1b[1;32mLoad Customer json[%s].\n\x1b[0m", *ppConfigJsonPath);
            break;
        }
        ppConfigJsonPath++;
    }
    if (!mPCustomerjson)
    {
        CamOsPrintf("\x1b[1;31mLoad Customer json fail.\n\x1b[0m");
        return -1;
    }
    return _MI_COMMON_CJSON_CreateCjsonProc();
}

void MI_COMMON_CJSON_DeInitCustomerCjson(void)
{
    MI_COMMON_CJSON_FreeAllCustomerCjson();
    _MI_COMMON_CJSON_MemoryDeinit();
}
