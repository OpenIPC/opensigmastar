#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "cjson.h"
#include "mi_common_cjson.h"
#include "mi_common_modparam.h"

#define MODPARAM_PATH_SIZE 128

cJSON *MI_COMMON_MODPARAM_GetCjsonObjectItem(const char *const modid, const char *const val_name);

cJSON *gp_modParamCJson;
extern char g_modParamJsonString[] __attribute__((weak));

char   g_modParamPath[MODPARAM_PATH_SIZE] = "/config/modparam.json";

static int _MI_COMMON_MODPARAM_Load(const char *filename, const char *buf)
{
    if (buf)
    {
        gp_modParamCJson = MI_COMMON_CJSON_Parse(buf);
    }
    else
    {
        gp_modParamCJson = MI_COMMON_CJSON_Load(filename);
    }
    if (!gp_modParamCJson)
    {
        CamOsPrintf(KERN_DEBUG "_MI_COMMON_MODPARAM_Load err\n");
        return -1;
    }
    return 0;
}

static void _MI_COMMON_MODPARAM_Delete(void)
{
    if (gp_modParamCJson)
    {
        MI_COMMON_CJSON_Delete(gp_modParamCJson);
        gp_modParamCJson = NULL;
    }
}

static char *_MI_COMMON_MODPARAM_CjsonPrint(void)
{
    if (gp_modParamCJson)
    {
        return MI_COMMON_CJSON_Print(gp_modParamCJson);
    }
    return NULL;
}

static void _MI_COMMON_MODPARAM_ProcRead(CamProcSeqFile_t *s, void *pData)
{
    char *pStr;

    CamProcSeqPrintf(s, "%s\n", g_modParamPath);
    pStr = _MI_COMMON_MODPARAM_CjsonPrint();
    if (pStr)
    {
        CamProcSeqPrintf(s, "%s\n", pStr);
        CamOsMemRelease(pStr);
    }
}

static void _MI_COMMON_MODPARAM_ProcWrite(char *pBuf, int nLen, void *pData)
{
    int min;

    if (nLen > 1)
    {
        min = nLen > MODPARAM_PATH_SIZE ? MODPARAM_PATH_SIZE : nLen;
        CamOsMemset(g_modParamPath, 0, sizeof(g_modParamPath));
        CamOsMemcpy(g_modParamPath, pBuf, min);
        g_modParamPath[min - 1] = '\0';
    }
    _MI_COMMON_MODPARAM_Delete();
    _MI_COMMON_MODPARAM_Load(g_modParamPath, NULL);
}

static void _MI_COMMON_MODPARAM_HandleModParamValue(const cJSON *item, void *pval, MI_COMMON_ModParamType_e eType,
                                                    MI_S32 index)
{
    switch (eType)
    {
        case E_MI_MODPARAMTYPE_MI_U8:
        {
            MI_U8 *pvalTemp = (MI_U8 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_U16:
        {
            MI_U16 *pvalTemp = (MI_U16 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_U64:
        {
            MI_U64 *pvalTemp = (MI_U64 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_S8:
        {
            MI_S8 *pvalTemp = (MI_S8 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_S16:
        {
            MI_S16 *pvalTemp = (MI_S16 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_U32:
        case E_MI_MODPARAMTYPE_MI_S32:
        {
            MI_S32 *pvalTemp = (MI_S32 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_S64:
        {
            MI_S64 *pvalTemp = (MI_S64 *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_BOOL:
        {
            MI_BOOL *pvalTemp = (MI_BOOL *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        case E_MI_MODPARAMTYPE_MI_VIRT:
        {
            MI_VIRT *pvalTemp = (MI_VIRT *)pval;

            *(index == -1 ? pvalTemp : pvalTemp + index) = item->valueint;
            break;
        }
        default:
            CamOsPrintf("[%s]:%d UNKNOW type %d \n", __FUNCTION__, 181, eType);
            break;
    }
}

int MI_COMMON_MODPARAM_Init(void)
{
    char * modparamJsonPath2   = "/vendor/etc/modparam.json";
    char * modparamJsonPath3   = "/system/etc/modparam.json";
    char * aModparamJsonPath[] = {g_modParamPath, modparamJsonPath2, modparamJsonPath3};
    char **ppModparamJsonPath  = aModparamJsonPath;
    int    pathArraySize       = sizeof(aModparamJsonPath) / sizeof(aModparamJsonPath[0]);

    CamProcEntry_t *modparamPde;

    if (g_modParamJsonString)
    {
        if (_MI_COMMON_MODPARAM_Load(NULL, g_modParamJsonString))
        {
            CamOsPrintf("\x1b[1;31mLoad modparam json fail.\n\x1b[0m");
            return -1;
        }
    }
    else
    {
        for (; pathArraySize > 0; pathArraySize--)
        {
            if (!_MI_COMMON_MODPARAM_Load(*ppModparamJsonPath, NULL))
            {
                break;
            }
            ppModparamJsonPath++;
        }
        if (!pathArraySize && ppModparamJsonPath == aModparamJsonPath + sizeof(aModparamJsonPath) / sizeof(aModparamJsonPath[0]))
        {
            CamOsPrintf("\x1b[1;31mLoad modparam json fail.\n\x1b[0m");
            return -1;
        }
    }
    modparamPde = CamProcCreate("modparam", MI_DEVICE_GetProcCommonModuleDir(), _MI_COMMON_MODPARAM_ProcRead,
                                _MI_COMMON_MODPARAM_ProcWrite, NULL);
    if (!modparamPde)
    {
        CamOsPrintf("proc_create_seq modparam err\n");
        return -1;
    }
    return 0;
}

void MI_COMMON_MODPARAM_DeInit(void)
{
    CamProcRemoveEntry("modparam", MI_DEVICE_GetProcCommonModuleDir());
    _MI_COMMON_MODPARAM_Delete();
}

cJSON *MI_COMMON_MODPARAM_GetCjsonObjectItem(const char *const modid, const char *const val_name)
{
    cJSON *pModule;

    if (!gp_modParamCJson)
    {
        CamOsPrintf("Get gp_modParamCJson non exist\n");
        return NULL;
    }
    pModule = MI_COMMON_CJSON_GetObjectItem(gp_modParamCJson, modid);
    if (!pModule)
    {
        return NULL;
    }
    return MI_COMMON_CJSON_GetObjectItem(pModule, val_name);
}

void MI_COMMON_MODPARAM_GETVALUE(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, void *pval)
{
    const cJSON *item = MI_COMMON_MODPARAM_GetCjsonObjectItem(pModuleId, pname);

    if (item)
    {
        _MI_COMMON_MODPARAM_HandleModParamValue(item, pval, eType, -1);
    }
}

void MI_COMMON_MODPARAM_GETSTRING(const char *pModuleId, const char *pname, MI_U16 u16Size, void *pval)
{
    cJSON *pItem = MI_COMMON_MODPARAM_GetCjsonObjectItem(pModuleId, pname);

    if (pItem && pItem->valuestring && u16Size)
    {
        CamOsSnprintf(pval, u16Size, "%s", pItem->valuestring);
    }
}

void MI_COMMON_MODPARAM_GETARRAY(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType,
                                 MI_U16 u16Size, void *pval, MI_U32 *p32RealSize)
{
    MI_S32       ret;
    MI_S32       i;
    MI_S32       count;
    const cJSON *item    = MI_COMMON_MODPARAM_GetCjsonObjectItem(pModuleId, pname);
    const cJSON *itemTmp = NULL;

    if (!item || (ret = MI_COMMON_CJSON_GetArraySize(item)) < 0)
    {
        *p32RealSize = 0;
        return;
    }
    count        = u16Size < ret ? u16Size : ret;
    *p32RealSize = count;
    for (i = 0; i < count; i++)
    {
        itemTmp = MI_COMMON_CJSON_GetArrayItem(item, i);
        if (!itemTmp)
        {
            *p32RealSize = i;
            return;
        }
        _MI_COMMON_MODPARAM_HandleModParamValue(itemTmp, pval, eType, i);
    }
}
