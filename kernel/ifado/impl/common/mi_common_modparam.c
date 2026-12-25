#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_device.h"
#include "../../interface/include/common/cjson.h"
#include "../../interface/include/common/mi_common_cjson.h"
#include "../../interface/include/common/mi_common_modparam.h"

#define MODPARAM_PATH_SIZE 128

cJSON *mi_common_ModParamGetCjsonObjectItem(const char *const modid, const char *const val_name);

cJSON *g_ModParam_cJSON;
char   g_ModParamPath[MODPARAM_PATH_SIZE] = "/config/modparam.json";

static int mi_common_ModParamLoad(const char *filename)
{
    g_ModParam_cJSON = mi_common_CjsonLoad(filename);
    if (!g_ModParam_cJSON)
    {
        CamOsPrintf(KERN_DEBUG "mi_common_ModParamLoad err\n");
        return -1;
    }
    return 0;
}

static void mi_common_ModParamDelete(void)
{
    if (g_ModParam_cJSON)
    {
        mi_common_CjsonDelete(g_ModParam_cJSON);
        g_ModParam_cJSON = NULL;
    }
}

static char *mi_common_ModParamCjsonPrint(void)
{
    if (g_ModParam_cJSON)
    {
        return mi_common_CjsonPrint(g_ModParam_cJSON);
    }
    return NULL;
}

static void ModParamProcRead(CamProcSeqFile_t *s, void *pData)
{
    char *pStr;

    CamProcSeqPrintf(s, "%s\n", g_ModParamPath);
    pStr = mi_common_ModParamCjsonPrint();
    if (pStr)
    {
        CamProcSeqPrintf(s, "%s\n", pStr);
        CamOsMemRelease(pStr);
    }
}

static void ModParamProcWrite(char *pBuf, int nLen, void *pData)
{
    if (nLen > 1)
    {
        nLen = nLen > MODPARAM_PATH_SIZE ? MODPARAM_PATH_SIZE : nLen;
        CamOsMemset(g_ModParamPath, 0, sizeof(g_ModParamPath));
        CamOsMemcpy(g_ModParamPath, pBuf, nLen);
        g_ModParamPath[nLen - 1] = '\0';
    }
    mi_common_ModParamDelete();
    mi_common_ModParamLoad(g_ModParamPath);
}

int mi_common_ModParamInit(void)
{
    char *apPath[3];
    int   i;

    apPath[0] = g_ModParamPath;
    apPath[1] = "/vendor/etc/modparam.json";
    apPath[2] = "/system/etc/modparam.json";
    for (i = 0; i < sizeof(apPath) / sizeof(apPath[0]); i++)
    {
        if (!mi_common_ModParamLoad(apPath[i]))
        {
            break;
        }
    }
    if (i == sizeof(apPath) / sizeof(apPath[0]))
    {
        CamOsPrintf("\x1b[1;31mLoad modparam json fail.\n\x1b[0m");
        return -1;
    }
    if (!CamProcCreate("modparam", MI_DEVICE_GetProcCommonModuleDir(), ModParamProcRead, ModParamProcWrite, NULL))
    {
        CamOsPrintf("proc_create_seq modparam err\n");
        return -1;
    }
    return 0;
}

void mi_common_ModParamDeInit(void)
{
    CamProcRemoveEntry("modparam", MI_DEVICE_GetProcCommonModuleDir());
    mi_common_ModParamDelete();
}

cJSON *mi_common_ModParamGetCjsonObjectItem(const char *const modid, const char *const val_name)
{
    cJSON *pModule;

    if (!g_ModParam_cJSON)
    {
        CamOsPrintf("Get g_ModParam_cJSON non exist\n");
        return NULL;
    }
    pModule = mi_common_CjsonGetObjectItem(g_ModParam_cJSON, modid);
    if (!pModule)
    {
        return NULL;
    }
    return mi_common_CjsonGetObjectItem(pModule, val_name);
}

void MI_COMMON_MODPARAM_GETVALUE(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, void *pval)
{
    cJSON *pItem = mi_common_ModParamGetCjsonObjectItem(pModuleId, pname);

    if (!pItem)
    {
        return;
    }
    switch (eType)
    {
        case E_MI_MODPARAMTYPE_MI_U16:
        case E_MI_MODPARAMTYPE_MI_S16:
            *(MI_U16 *)pval = pItem->valueint;
            break;
        case E_MI_MODPARAMTYPE_MI_U64:
        case E_MI_MODPARAMTYPE_MI_S64:
            *(MI_S64 *)pval = pItem->valueint;
            break;
        case E_MI_MODPARAMTYPE_MI_U8:
        case E_MI_MODPARAMTYPE_MI_S8:
        case E_MI_MODPARAMTYPE_MI_BOOL:
            *(MI_U8 *)pval = pItem->valueint;
            break;
        case E_MI_MODPARAMTYPE_MI_U32:
        case E_MI_MODPARAMTYPE_MI_S32:
        case E_MI_MODPARAMTYPE_MI_VIRT:
            *(MI_U32 *)pval = pItem->valueint;
            break;
        default:
            CamOsPrintf("[%s]:%d UNKNOW type %d \n", __FUNCTION__, 221, eType);
            break;
    }
}

void MI_COMMON_MODPARAM_GETSTRING(const char *pModuleId, const char *pname, MI_U16 u16Size, void *pval)
{
    cJSON *pItem = mi_common_ModParamGetCjsonObjectItem(pModuleId, pname);

    if (pItem && pItem->valuestring && u16Size)
    {
        CamOsSnprintf(pval, u16Size, "%s", pItem->valuestring);
    }
}

void MI_COMMON_MODPARAM_GETARRAY(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType,
                                 MI_U16 u16Size, void *pval, MI_U32 *p32RealSize)
{
    cJSON *pArray = mi_common_ModParamGetCjsonObjectItem(pModuleId, pname);
    cJSON *pItem;
    int    size;
    int    i;

    if (!pArray || (size = mi_common_CjsonGetArraySize(pArray)) < 0)
    {
        *p32RealSize = 0;
        return;
    }
    size         = u16Size < size ? u16Size : size;
    *p32RealSize = size;
    for (i = 0; i < size; i++)
    {
        pItem = mi_common_CjsonGetArrayItem(pArray, i);
        if (!pItem)
        {
            *p32RealSize = i;
            return;
        }
        switch (eType)
        {
            case E_MI_MODPARAMTYPE_MI_U16:
            case E_MI_MODPARAMTYPE_MI_S16:
                ((MI_U16 *)pval)[i] = pItem->valueint;
                break;
            case E_MI_MODPARAMTYPE_MI_U64:
            case E_MI_MODPARAMTYPE_MI_S64:
                ((MI_S64 *)pval)[i] = pItem->valueint;
                break;
            case E_MI_MODPARAMTYPE_MI_U8:
            case E_MI_MODPARAMTYPE_MI_S8:
            case E_MI_MODPARAMTYPE_MI_BOOL:
                ((MI_U8 *)pval)[i] = pItem->valueint;
                break;
            case E_MI_MODPARAMTYPE_MI_U32:
            case E_MI_MODPARAMTYPE_MI_S32:
            case E_MI_MODPARAMTYPE_MI_VIRT:
                ((MI_U32 *)pval)[i] = pItem->valueint;
                break;
            default:
                CamOsPrintf("[%s]:%d UNKNOW type %d \n", __FUNCTION__, 327, eType);
                break;
        }
    }
}
