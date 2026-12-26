#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_fs_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_device.h"
#include "../../interface/include/common/cjson.h"
#include "../../interface/include/common/mi_common_cjson.h"

#define JSON_PATH_SIZE 128

typedef struct MI_COMMON_CusJson_s
{
    struct CamOsListHead_t list;
    char                   aJsonPath[JSON_PATH_SIZE];
    cJSON *                p_cjson;
} MI_COMMON_CusJson_t;

cJSON *mi_common_CjsonGetCustomerCjson(const char *path);
cJSON *mi_common_CjsonAddCustomerCjson(const char *path);
void   mi_common_CjsonFreeCustomerCjson(const char *path);
void   mi_common_CjsonDumpInfoCustomerCjson(void);
cJSON *mi_common_CjsonParse(const char *value);
void   mi_common_CjsonFreeAllCustomerCjson(void);
char * mi_common_GetConfigJsonPath(void);
MI_S32 _createCjsonProc(void);
void * _mi_common_CjsonMemoryAlloc(unsigned long size);
void   _mi_common_CjsonMemoryFree(void *pointer);
MI_S32 _mi_common_CjsonMemoryInit(void);
void   _mi_common_CjsonMemoryDeinit(void);

char *gp_jsonPath                      = "/config/";
char  config_json_path[JSON_PATH_SIZE] = "/misc/config.json";

static CamOsMemCache_t g_miCommonCjsonCacheLevel1;
static CamOsMemCache_t g_miCommonCjsonCacheLevel2;
static CamOsMemCache_t g_miCommonCjsonCacheLevel3;
static CamOsMemCache_t g_miCommonCjsonCacheLevel4;

static CAM_OS_LIST_HEAD(g_miCommonGlobalCusJsonList);

static char *_getAllPath(const char *path, char *pNewPath)
{
    if (!path || !*path)
    {
        return NULL;
    }
    if (CamOsSnprintf(pNewPath, JSON_PATH_SIZE, "%s%s", *path == '/' ? "" : gp_jsonPath, path) >= JSON_PATH_SIZE)
    {
        CamOsPrintf("json path %s is too long\n", path);
        return NULL;
    }
    return pNewPath;
}

cJSON *mi_common_CjsonGetCustomerCjson(const char *path)
{
    MI_COMMON_CusJson_t *pCusJson;
    MI_COMMON_CusJson_t *pNext;
    char                 aNewPath[JSON_PATH_SIZE] = {0};
    char *               pAllPath                     = _getAllPath(path, aNewPath);

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCusJson, pNext, &g_miCommonGlobalCusJsonList, list)
    {
        if (!pAllPath || !CamOsStrncmp(pAllPath, pCusJson->aJsonPath, CamOsStrlen(pAllPath) + 1))
        {
            return pCusJson->p_cjson;
        }
    }
    if (!pAllPath)
    {
        return NULL;
    }
    return mi_common_CjsonAddCustomerCjson(pAllPath);
}

cJSON *mi_common_CjsonAddCustomerCjson(const char *path)
{
    MI_COMMON_CusJson_t *pCusJson;
    cJSON *              p_cjson;
    char                 aNewPath[JSON_PATH_SIZE] = {0};
    char *               pAllPath                     = _getAllPath(path, aNewPath);

    if (!pAllPath)
    {
        return NULL;
    }
    p_cjson = mi_common_CjsonLoad(pAllPath);
    if (!p_cjson)
    {
        CamOsPrintf(KERN_DEBUG " mi_common_CjsonLoad(%s) NULL!\n", pAllPath);
        return NULL;
    }
    pCusJson = CamOsMemAlloc(sizeof(MI_COMMON_CusJson_t));
    if (!pCusJson)
    {
        CamOsPrintf("CamOsMemAlloc(sizeof(MI_COMMON_CusJson_t)) NULL!\n");
        mi_common_CjsonDelete(p_cjson);
        return NULL;
    }
    CamOsStrncpy(pCusJson->aJsonPath, pAllPath, CamOsStrlen(pAllPath) + 1);
    pCusJson->p_cjson = p_cjson;
    CAM_OS_LIST_ADD_TAIL(&pCusJson->list, &g_miCommonGlobalCusJsonList);
    return p_cjson;
}

void mi_common_CjsonFreeCustomerCjson(const char *path)
{
    MI_COMMON_CusJson_t *pCusJson;
    MI_COMMON_CusJson_t *pNext;
    char                 aNewPath[JSON_PATH_SIZE] = {0};
    char *               pAllPath;

    if (!path)
    {
        CamOsPrintf("Not support free path=NULL.\n");
        return;
    }
    pAllPath = _getAllPath(path, aNewPath);
    if (!pAllPath)
    {
        return;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCusJson, pNext, &g_miCommonGlobalCusJsonList, list)
    {
        if (!CamOsStrncmp(pCusJson->aJsonPath, pAllPath, CamOsStrlen(pAllPath) + 1))
        {
            mi_common_CjsonDelete(pCusJson->p_cjson);
            CAM_OS_LIST_DEL(&pCusJson->list);
            CamOsMemRelease(pCusJson);
        }
    }
    mi_common_CjsonDumpInfoCustomerCjson();
}

void mi_common_CjsonDumpInfoCustomerCjson(void)
{
    MI_COMMON_CusJson_t *pCusJson;
    int                  i = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pCusJson, &g_miCommonGlobalCusJsonList, list)
    {
        CamOsPrintf("pCusJson[%d]->aJsonPath :%s\n", i, pCusJson->aJsonPath);
        i++;
    }
}

cJSON *mi_common_CjsonParse(const char *value)
{
    return cJSON_Parse(value);
}

cJSON_bool mi_common_CjsonHasObjectItem(const cJSON *object, const char *string)
{
    return cJSON_HasObjectItem(object, string);
}

cJSON *mi_common_CjsonGetObjectItem(const cJSON *const object, const char *const string)
{
    return cJSON_GetObjectItem(object, string);
}

int mi_common_CjsonGetArraySize(const cJSON *array)
{
    return cJSON_GetArraySize(array);
}

cJSON *mi_common_CjsonGetArrayItem(const cJSON *array, int index)
{
    return cJSON_GetArrayItem(array, index);
}

char *mi_common_CjsonPrint(const cJSON *item)
{
    return cJSON_Print(item);
}

void mi_common_CjsonDelete(cJSON *c)
{
    cJSON_Delete(c);
}

static MI_S32 _GetFileSize(const char *pName)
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

cJSON *mi_common_CjsonLoad(const char *filename)
{
    cJSON * p_cjson = NULL;
    CamFsFd fd;
    char *  pBuf;
    int     s32Size;
    int     s32ReadSize;
    int     s32Ret;

    s32Size = _GetFileSize(filename) + 1;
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
    p_cjson = cJSON_Parse(pBuf);
    if (!p_cjson)
    {
        CamOsPrintf("cjson: parser[%s] error\n pBuf:%s.\n", filename, pBuf);
    }
out:
    CamOsMemRelease(pBuf);
    CamFsClose(fd);
    return p_cjson;
}

void mi_common_CjsonFreeAllCustomerCjson(void)
{
    MI_COMMON_CusJson_t *pCusJson;
    MI_COMMON_CusJson_t *pNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pCusJson, pNext, &g_miCommonGlobalCusJsonList, list)
    {
        if (!pCusJson->p_cjson)
        {
            CamOsPrintf("bad p_json!!!\n");
            continue;
        }
        mi_common_CjsonDelete(pCusJson->p_cjson);
        CAM_OS_LIST_DEL(&pCusJson->list);
        CamOsMemRelease(pCusJson);
    }
}

char *mi_common_GetConfigJsonPath(void)
{
    return config_json_path;
}

static char *mi_common_ConfigCjsonPrint(void)
{
    MI_COMMON_CusJson_t *pCusJson;

    CAM_OS_LIST_FOR_EACH_ENTRY(pCusJson, &g_miCommonGlobalCusJsonList, list)
    {
        return mi_common_CjsonPrint(pCusJson->p_cjson);
    }
    return NULL;
}

static void _ConfigJsonProcRead(CamProcSeqFile_t *s, void *pData)
{
    char *pStr = mi_common_ConfigCjsonPrint();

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

static void _ConfigJsonProcWrite(char *pBuf, int nLen, void *pData)
{
    MI_COMMON_CusJson_t *pCusJson;
    cJSON *              p_cjson;

    if (nLen > 1)
    {
        nLen = nLen > JSON_PATH_SIZE ? JSON_PATH_SIZE : nLen;
        CamOsMemset(config_json_path, 0, sizeof(config_json_path));
        CamOsMemcpy(config_json_path, pBuf, nLen);
        config_json_path[nLen - 1] = '\0';
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pCusJson, &g_miCommonGlobalCusJsonList, list)
    {
        p_cjson = mi_common_CjsonLoad(config_json_path);
        if (!p_cjson)
        {
            CamOsPrintf("reload %s fail!\n", config_json_path);
            break;
        }
        mi_common_CjsonDelete(pCusJson->p_cjson);
        pCusJson->p_cjson = p_cjson;
        CamOsStrncpy(pCusJson->aJsonPath, config_json_path, CamOsStrlen(config_json_path) + 1);
        CamOsPrintf("reload %s success!\n", config_json_path);
        break;
    }
}

MI_S32 _createCjsonProc(void)
{
    if (!CamProcCreate("config_json", MI_DEVICE_GetProcCommonModuleDir(), _ConfigJsonProcRead, _ConfigJsonProcWrite,
                       NULL))
    {
        CamOsPrintf("proc_create_seq json err\n");
        return -1;
    }
    return 0;
}

void *_mi_common_CjsonMemoryAlloc(unsigned long size)
{
    if (size <= 8)
    {
        return CamOsMemCacheAlloc(&g_miCommonCjsonCacheLevel1);
    }
    else if (size <= 16)
    {
        return CamOsMemCacheAlloc(&g_miCommonCjsonCacheLevel2);
    }
    else if (size <= 24)
    {
        return CamOsMemCacheAlloc(&g_miCommonCjsonCacheLevel3);
    }
    else if (size <= sizeof(cJSON))
    {
        return CamOsMemCacheAlloc(&g_miCommonCjsonCacheLevel4);
    }
    return CamOsMemAlloc(size);
}

void _mi_common_CjsonMemoryFree(void *pointer)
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

MI_S32 _mi_common_CjsonMemoryInit(void)
{
    cJSON_Hooks hooks;

    CamOsMemset(&hooks, 0, sizeof(hooks));
    hooks.malloc_fn = _mi_common_CjsonMemoryAlloc;
    hooks.free_fn   = _mi_common_CjsonMemoryFree;
    cJSON_InitHooks(&hooks);
    CJSON_EXEC(452, CamOsMemCacheCreate(&g_miCommonCjsonCacheLevel1, "g_miCommonCjsonCacheLevel1", 8, 0));
    CJSON_EXEC(453, CamOsMemCacheCreate(&g_miCommonCjsonCacheLevel2, "g_miCommonCjsonCacheLevel2", 16, 0));
    CJSON_EXEC(454, CamOsMemCacheCreate(&g_miCommonCjsonCacheLevel3, "g_miCommonCjsonCacheLevel3", 24, 0));
    CJSON_EXEC(455, CamOsMemCacheCreate(&g_miCommonCjsonCacheLevel4, "g_miCommonCjsonCacheLevel4", sizeof(cJSON), 0));
    return 0;
}

void _mi_common_CjsonMemoryDeinit(void)
{
    CamOsPrintf("Cache Destroy!\n");
    CamOsMemCacheDestroy(&g_miCommonCjsonCacheLevel1);
    CamOsMemCacheDestroy(&g_miCommonCjsonCacheLevel2);
    CamOsMemCacheDestroy(&g_miCommonCjsonCacheLevel3);
    CamOsMemCacheDestroy(&g_miCommonCjsonCacheLevel4);
}

MI_S32 mi_common_CjsonInitCustomerCjson(void)
{
    char *apPath[5];
    int   i;
    int   len;

    apPath[0] = config_json_path;
    apPath[1] = "/config/config.json";
    apPath[2] = "/config/model/config.json";
    apPath[3] = "/vendor/etc/config.json";
    apPath[4] = "/system/etc/config.json";
    _mi_common_CjsonMemoryInit();
    for (i = 0; i < sizeof(apPath) / sizeof(apPath[0]); i++)
    {
        if (mi_common_CjsonGetCustomerCjson(apPath[i]))
        {
            len = CamOsStrlen(apPath[i]);
            CamOsMemcpy(config_json_path, apPath[i], len);
            config_json_path[len] = '\0';
            CamOsPrintf(KERN_DEBUG "\x1b[1;32mLoad Customer json[%s].\n\x1b[0m", apPath[i]);
            return _createCjsonProc();
        }
    }
    CamOsPrintf("\x1b[1;31mLoad Customer json fail.\n\x1b[0m");
    return -1;
}

void mi_common_CjsonDeInitCustomerCjson(void)
{
    mi_common_CjsonFreeAllCustomerCjson();
    _mi_common_CjsonMemoryDeinit();
}
