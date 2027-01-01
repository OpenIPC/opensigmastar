#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_wlan_datatype.h"
#include "cJSON.h"
#include "mi_wlan.h"
#include "wlan_composer.h"

static cJSON *gpRefs;

static MI_S32 _CMD_Pattern2Argp(char *strPattern, MI_U8 *argc, char (*argv)[64])
{
    char *p;

    *argc = 0;
    for (p = strtok(strPattern, " "); p != NULL; p = strtok(NULL, " "))
    {
        MI_U8 len = strlen(p);
        if (len > 64)
        {
            WLAN_ERR(51, "option (%s) too long(>%d)\n", p, 64);
        }
        strcpy(argv[*argc], p);
        (*argc)++;
    }
    return 0;
}

static cJSON *__CMD_option_refs(cJSON *option)
{
    if (gpRefs == NULL)
    {
        return NULL;
    }
    if (cJSON_IsString(option))
    {
        char *strOpt = cJSON_GetStringValue(option);
        char *str = calloc(strlen(strOpt) + 1, 1);
        memcpy(str, strOpt, strlen(strOpt) + 1);
        if (strlen(str) > 1 && str[0] == '$')
        {
            cJSON *obj = gpRefs;
            char *strobj = NULL;

            for (strobj = strtok(str, ":"); strobj != NULL; strobj = strtok(NULL, ":"))
            {
                obj = cJSON_GetObjectItem(obj, strobj + 1);
            }
            free(str);
            return obj;
        }
        free(str);
    }
    return NULL;
}

static MI_S32 _CMD_Wrapper(char *pCmd, ...)
{
    cJSON *obj;
    MI_U16 pos = 0;
    va_list ap;

    va_start(ap, pCmd);
    for (obj = va_arg(ap, cJSON *); obj != NULL && (const void *)obj != pVarFence; obj = va_arg(ap, cJSON *))
    {
        if (obj == NULL)
        {
            continue;
        }
        if (cJSON_IsArray(obj))
        {
            MI_U8 i = 0;
            MI_U8 u8ArgNum = cJSON_GetArraySize(obj);

            for (i = 0; i < u8ArgNum; i++)
            {
                cJSON *arrItem = cJSON_GetArrayItem(obj, i);
                cJSON *ref = __CMD_option_refs(arrItem);

                if (ref != NULL)
                {
                    arrItem = ref;
                }
                sprintf(&pCmd[pos], "%s ", cJSON_GetStringValue(arrItem));
                pos += strlen(cJSON_GetStringValue(arrItem)) + 1;
            }
        }
        else
        {
            sprintf(&pCmd[pos], "%s ", cJSON_GetStringValue(obj));
            pos += strlen(cJSON_GetStringValue(obj)) + 1;
        }
    }
    va_end(ap);
    return 0;
}

static MI_S32 _CMD_SetWrapper(char *pCmd, cJSON *cmdSet, cJSON *gRef, cJSON *argA, char *delimiter)
{
    cJSON *binary = NULL;
    cJSON *option = NULL;
    cJSON *binSet = NULL;
    MI_U16 pos = 0;
    MI_U8 cmdNum = 0;
    MI_U8 i = 0;
    char optionN[32];
    MI_S16 k = 0;
    MI_U8 j = 0;

    binSet = cJSON_GetObjectItem(cmdSet, "binary");
    WLAN_CHECK_NULL(145, binSet);
    if (!cJSON_IsArray(binSet))
    {
        WLAN_ERR(149, "not a binary array\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    gpRefs = gRef;
    cmdNum = cJSON_GetArraySize(binSet);
    i = 0;
    j = 0;
    while (i < cmdNum)
    {
        memset(optionN, 0, 32);
        sprintf(optionN, "option%d", i);
        option = cJSON_Duplicate(cJSON_GetObjectItem(cmdSet, optionN), 1);
        WLAN_CHECK_NULL(162, option);
        binary = cJSON_GetArrayItem(binSet, i);
        if (argA != NULL && cJSON_IsArray(option))
        {
            MI_U8 itemNum = cJSON_GetArraySize(option);
            MI_U8 k = 0;
            for (k = 0; k < itemNum; k++)
            {
                cJSON *item = cJSON_GetArrayItem(option, k);
                char *itemV = cJSON_GetStringValue(item);
                if (strchr(itemV, '%') != NULL)
                {
                    cJSON_ReplaceItemInArray(option, k, cJSON_Duplicate(cJSON_GetArrayItem(argA, j++), 1));
                }
            }
        }
        _CMD_Wrapper(pCmd + pos, binary, option, pVarFence);
        cJSON_Delete(option);
        pos = strlen(pCmd);
        k = pos - 1;
        while (delimiter != NULL && k > 0)
        {
            if (pCmd[k] == ' ')
            {
                k--;
            }
            else
            {
                if (pCmd[k] == '&')
                {
                    break;
                }
                sprintf(pCmd + pos, delimiter);
                pos += strlen(delimiter);
                break;
            }
        }
        i++;
    }
    gpRefs = NULL;
    return 0;
}

static MI_S32 _CMD_ScriptWrapper(char *pCmd, cJSON *scriptObj, cJSON *gRef)
{
    cJSON *path = NULL;
    cJSON *parser = NULL;
    cJSON *script = NULL;
    cJSON *option = NULL;
    char absName[256];

    parser = cJSON_GetObjectItem(scriptObj, "parser");
    if (parser == NULL)
    {
        WLAN_CHECK_NULL(222, parser = cJSON_GetObjectItem(gRef, "parser"));
    }
    script = cJSON_GetObjectItem(scriptObj, "name");
    WLAN_CHECK_NULL(226, script);
    path = cJSON_GetObjectItem(gRef, "scriptPath");
    WLAN_CHECK_NULL(228, path);
    memset(absName, 0, 256);
    sprintf(absName, "%s/%s", cJSON_GetStringValue(path), cJSON_GetStringValue(script));
    script = cJSON_CreateString(absName);
    option = cJSON_GetObjectItem(scriptObj, "option");
    _CMD_Wrapper(pCmd, parser, script, option, pVarFence);
    cJSON_Delete(script);
    return 0;
}

/* TRUE when a list with ":" between its parts has these parts already. */
static MI_BOOL __CMD_INIT_envHas(const char *list, const char *parts)
{
    size_t len = strlen(parts);
    const char *p = list;

    while ((p = strstr(p, parts)) != NULL)
    {
        if ((p == list || p[-1] == ':') && (p[len] == 0 || p[len] == ':'))
        {
            return TRUE;
        }
        if (*p++ == 0)
        {
            break;
        }
    }
    return FALSE;
}

static MI_S32 __CMD_INIT_env(cJSON *env)
{
    cJSON *name;
    cJSON *val;
    MI_U8 u8EnvNum;

    name = NULL;
    val = NULL;
    name = cJSON_GetObjectItem(env, "name");
    val = cJSON_GetObjectItem(env, "value");
    if (cJSON_IsArray(name) || cJSON_IsArray(val))
    {
        u8EnvNum = cJSON_GetArraySize(name);
        if (u8EnvNum >= cJSON_GetArraySize(val))
        {
            MI_U8 i;
            char *envVal;
            for (i = 0; i < u8EnvNum; i++)
            {
                char *envV;
                char *envN = cJSON_GetStringValue(cJSON_GetArrayItem(name, i));
                char *envNVal;
                envV = cJSON_GetStringValue(cJSON_GetArrayItem(val, i));
                if (envN == NULL || envV == NULL)
                {
                    WLAN_ERR(285, "lack of env value\n");
                    continue;
                }
                envNVal = getenv(envN);
                if (envNVal != NULL && __CMD_INIT_envHas(envNVal, envV))
                {
                    continue;
                }
                if (envNVal != NULL)
                {
                    envVal = calloc((strlen(envNVal) + strlen(envV)) + 2, 1);
                    sprintf(envVal, "%s:%s", envNVal, envV);
                }
                else
                {
                    envVal = strdup(envV);
                }
                setenv(envN, envVal, 1);
                free(envVal);
            }
        }
        else
        {
            WLAN_ERR(285, "lack of env value\n");
        }
    }
    else
    {
        WLAN_ERR(291, "name/value should be array\n");
    }
    return 0;
}

static MI_S32 _CMD_INIT(char *pCmd, WiFi_Json_t *pstWiFi)
{
    cJSON *scriptObj = NULL;
    cJSON *env = NULL;

    env = cJSON_GetObjectItem(pstWiFi->init, "env");
    WLAN_CHECK_NULL(302, env);
    __CMD_INIT_env(env);
    scriptObj = cJSON_GetObjectItem(pstWiFi->init, "script");
    WLAN_CHECK_NULL(307, scriptObj);
    _CMD_ScriptWrapper(pCmd, scriptObj, pstWiFi->selfie);
    return 0;
}

static MI_S32 _CMD_DEINIT(char *pCmd, WiFi_Json_t *pstWiFi)
{
    cJSON *scriptObj = NULL;

    scriptObj = cJSON_GetObjectItem(pstWiFi->deinit, "script");
    WLAN_CHECK_NULL(317, scriptObj);
    _CMD_ScriptWrapper(pCmd, scriptObj, pstWiFi->selfie);
    return 0;
}

static MI_S32 _CMD_SCAN(char *pCmd, WiFi_Json_t *pstWiFi)
{
    cJSON *action = NULL;
    cJSON *scan = NULL;

    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(326, action);
    scan = cJSON_GetObjectItem(action, "scan");
    WLAN_CHECK_NULL(328, scan);
    _CMD_SetWrapper(pCmd, scan, pstWiFi->universal, NULL, NULL);
    return 0;
}

static MI_S32 _CMD_OPEN(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi)
{
    cJSON *action = NULL;
    cJSON *open = NULL;
    cJSON *deviceup = NULL;
    cJSON *serviceup = NULL;
    cJSON *dev_networkType = NULL;
    cJSON *serv_networkType = NULL;
    MI_U32 pos = 0;

    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(343, action);
    open = cJSON_GetObjectItem(action, "open");
    WLAN_CHECK_NULL(345, open);
    deviceup = cJSON_GetObjectItem(open, "deviceup");
    WLAN_CHECK_NULL(347, deviceup);
    serviceup = cJSON_GetObjectItem(open, "serviceup");
    WLAN_CHECK_NULL(349, serviceup);
    switch (eFlg & (E_WLAN_COMPOSE_FLAG_INFRA | E_WLAN_COMPOSE_FLAG_AP))
    {
        case E_WLAN_COMPOSE_FLAG_INFRA:
            dev_networkType = cJSON_GetObjectItem(deviceup, "infra");
            WLAN_CHECK_NULL(357, dev_networkType);
            serv_networkType = cJSON_GetObjectItem(serviceup, "infra");
            WLAN_CHECK_NULL(359, serv_networkType);
            break;
        case E_WLAN_COMPOSE_FLAG_AP:
            dev_networkType = cJSON_GetObjectItem(deviceup, "ap");
            WLAN_CHECK_NULL(366, dev_networkType);
            serv_networkType = cJSON_GetObjectItem(serviceup, "ap");
            WLAN_CHECK_NULL(368, serv_networkType);
            break;
        default:
            WLAN_ERR(376, "unknown network type\n");
            return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    _CMD_SetWrapper(pCmd, dev_networkType, pstWiFi->universal, NULL, " ; ");
    pos = strlen(pCmd);
    _CMD_SetWrapper(&pCmd[pos], serv_networkType, pstWiFi->universal, NULL, " ; ");
    return 0;
}

static MI_S32 _CMD_CLOSE(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi)
{
    cJSON *action = NULL;
    cJSON *open = NULL;
    cJSON *devicedown = NULL;
    cJSON *servicedown = NULL;
    cJSON *dev_networkType = NULL;
    cJSON *serv_networkType = NULL;
    cJSON *scriptObj = NULL;
    MI_U32 pos = 0;

    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(399, action);
    open = cJSON_GetObjectItem(action, "close");
    WLAN_CHECK_NULL(401, open);
    devicedown = cJSON_GetObjectItem(open, "devicedown");
    WLAN_CHECK_NULL(403, devicedown);
    servicedown = cJSON_GetObjectItem(open, "servicedown");
    WLAN_CHECK_NULL(405, servicedown);
    switch (eFlg & (E_WLAN_COMPOSE_FLAG_INFRA | E_WLAN_COMPOSE_FLAG_AP))
    {
        case E_WLAN_COMPOSE_FLAG_INFRA:
            dev_networkType = cJSON_GetObjectItem(devicedown, "infra");
            WLAN_CHECK_NULL(413, dev_networkType);
            serv_networkType = cJSON_GetObjectItem(servicedown, "infra");
            WLAN_CHECK_NULL(415, serv_networkType);
            break;
        case E_WLAN_COMPOSE_FLAG_AP:
            dev_networkType = cJSON_GetObjectItem(devicedown, "ap");
            WLAN_CHECK_NULL(423, dev_networkType);
            serv_networkType = cJSON_GetObjectItem(servicedown, "ap");
            WLAN_CHECK_NULL(425, serv_networkType);
            break;
        default:
            WLAN_ERR(433, "unknown network type\n");
            break;
    }
    _CMD_SetWrapper(pCmd, dev_networkType, pstWiFi->universal, NULL, " ; ");
    pos = strlen(pCmd);
    scriptObj = cJSON_GetObjectItem(serv_networkType, "script");
    WLAN_CHECK_NULL(440, scriptObj);
    _CMD_ScriptWrapper(&pCmd[pos], scriptObj, pstWiFi->selfie);
    return 0;
}

/*
 * A name or password as one word of the shell that is a string in quotes for wpa_supplicant. wpa_supplicant looks for
 * the last quote, so quotes inside need nothing more. The name can also be given in hexadecimal: this is used for bytes
 * other than printable ASCII. A password cannot, there 64 digits mean a key.
 */
static cJSON *__CMD_CreateQuoted(const MI_U8 *pu8Str, size_t maxLen, MI_BOOL bHexAllowed)
{
    char str[2 * MI_WLAN_MAX_SSID_LEN + 7];
    size_t len = strnlen((const char *)pu8Str, maxLen);
    size_t i;
    char *p = str;
    MI_BOOL bHex = FALSE;

    for (i = 0; bHexAllowed && i < len; i++)
    {
        bHex |= pu8Str[i] < 0x20 || pu8Str[i] > 0x7e;
    }
    if (bHex)
    {
        for (i = 0; i < len; i++)
        {
            p += sprintf(p, "%02x", pu8Str[i]);
        }
        return cJSON_CreateString(str);
    }
    p = stpcpy(p, "\"\\\"");
    for (i = 0; i < len; i++)
    {
        if (strchr("\"\\$`", pu8Str[i]) != NULL)
        {
            *p++ = '\\';
        }
        *p++ = pu8Str[i];
    }
    strcpy(p, "\\\"\"");
    return cJSON_CreateString(str);
}

static MI_S32 __CMD_CONNECT_infra(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, cJSON *infra, cJSON *gRef,
    void **paArgList, MI_U8 u8Argc)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;
    MI_U16 pos = 0;
    cJSON *add = NULL;
    cJSON *enable = NULL;
    cJSON *dhcpc = NULL;
    cJSON *save = NULL;
    cJSON *argA = NULL;
    cJSON *tmp = NULL;
    cJSON *ssid = NULL;
    cJSON *password = NULL;
    char tmpStr[128];
    MI_U8 *pu8Password = paArgList[4];
    MI_U8 i;

    /* save_config writes the password into the file as it is */
    for (i = 0; i < MI_WLAN_MAX_PASSWD_LEN && pu8Password[i] != 0; i++)
    {
        if (pu8Password[i] < 0x20 || pu8Password[i] == 0x7f)
        {
            WLAN_ERR(459, "control character in the password\n");
            return MI_WLAN_ERR_ILLEGAL_PARAM;
        }
    }
    if (pu8Password[0] != 0 && (eFlg & (E_WLAN_COMPOSE_FLAG_WEP | E_WLAN_COMPOSE_FLAG_WPA)) == 0)
    {
        WLAN_ERR(541, "unknown security\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    add = cJSON_GetObjectItem(infra, "add");
    WLAN_CHECK_NULL(461, add);
    cJSON *setup = cJSON_GetObjectItem(infra, "setup");
    WLAN_CHECK_NULL(466, setup);
    ssid = cJSON_GetObjectItem(setup, "ssid");
    WLAN_CHECK_NULL(468, ssid);
    password = cJSON_GetObjectItem(setup, "password");
    WLAN_CHECK_NULL(470, password);
    enable = cJSON_GetObjectItem(infra, "enable");
    WLAN_CHECK_NULL(473, enable);
    dhcpc = cJSON_GetObjectItem(infra, "dhcpc");
    WLAN_CHECK_NULL(475, dhcpc);
    save = cJSON_GetObjectItem(infra, "save");
    WLAN_CHECK_NULL(477, save);
    if (eFlg & E_WLAN_COMPOSE_FLAG_CONNECTION_NEW)
    {
        WLAN_HANDLE HnewConn = -1;
        _CMD_SetWrapper(pCmd, add, gRef, NULL, " ; ");
        ret = ((RESOLVER_RESOLVE)paArgList[u8Argc - 1])(E_WLAN_CMD_CONNECT_addNetWork, pCmd, &HnewConn, pVarFence);
        if (ret != MI_SUCCESS)
        {
            return ret;
        }
        *(WLAN_HANDLE *)paArgList[2] = HnewConn;
        pos = 0;
    }
    argA = cJSON_CreateArray();
    memset(tmpStr, 0, 128);
    sprintf(tmpStr, "%d", *(WLAN_HANDLE *)paArgList[2]);
    tmp = cJSON_CreateString(tmpStr);
    cJSON_AddItemToArray(argA, tmp);
    tmp = __CMD_CreateQuoted(paArgList[3], MI_WLAN_MAX_SSID_LEN, TRUE);
    cJSON_AddItemToArray(argA, tmp);
    _CMD_SetWrapper(pCmd, ssid, gRef, argA, " ; ");
    pos = strlen(pCmd);
    tmp = __CMD_CreateQuoted(paArgList[4], MI_WLAN_MAX_PASSWD_LEN, FALSE);
    cJSON_ReplaceItemInArray(argA, 1, tmp);
    /* a second command for the password, as "key_mgmt" in newer configurations, takes the number of the network */
    cJSON_AddItemToArray(argA, cJSON_Duplicate(cJSON_GetArrayItem(argA, 0), TRUE));
    if (*(MI_U8 *)paArgList[4] != 0)
    {
        cJSON *keyon = cJSON_GetObjectItem(password, "keyon");
        WLAN_CHECK_NULL(521, keyon);
        switch (eFlg & (E_WLAN_COMPOSE_FLAG_WEP | E_WLAN_COMPOSE_FLAG_WPA))
        {
            case E_WLAN_COMPOSE_FLAG_WEP:
                password = cJSON_GetObjectItem(keyon, "wep");
                WLAN_CHECK_NULL(528, password);
                break;
            case E_WLAN_COMPOSE_FLAG_WPA:
                password = cJSON_GetObjectItem(keyon, "wpa");
                WLAN_CHECK_NULL(535, password);
                break;
        }
    }
    else
    {
        password = cJSON_GetObjectItem(password, "keyoff");
        WLAN_CHECK_NULL(550, password);
    }
    _CMD_SetWrapper(&pCmd[pos], password, gRef, argA, " ; ");
    pos = strlen(pCmd);
    memset(tmpStr, 0, 128);
    sprintf(tmpStr, "%d", *(WLAN_HANDLE *)paArgList[2]);
    tmp = cJSON_CreateString(tmpStr);
    cJSON_ReplaceItemInArray(argA, 1, tmp);
    _CMD_SetWrapper(&pCmd[pos], enable, gRef, argA, " ; ");
    pos = strlen(pCmd);
    _CMD_SetWrapper(&pCmd[pos], dhcpc, gRef, NULL, " ; ");
    pos = strlen(pCmd);
    _CMD_SetWrapper(&pCmd[pos], save, gRef, NULL, " ; ");
    cJSON_Delete(argA);
    return 0;
}

static MI_S32 __CMD_CONNECT_ap(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, cJSON *ap, cJSON *gRef,
    void **paArgList, MI_U8 u8Argc)
{
    _CMD_SetWrapper(pCmd, ap, gRef, NULL, " ; ");
    return 0;
}

static MI_S32 _CMD_CONNECT(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi, void **paArgList, MI_U8 u8Argc)
{
    cJSON *action = NULL;
    cJSON *connect = NULL;
    cJSON *netWorkType = NULL;

    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(584, action);
    connect = cJSON_GetObjectItem(action, "connect");
    WLAN_CHECK_NULL(586, connect);
    switch (eFlg & (E_WLAN_COMPOSE_FLAG_INFRA | E_WLAN_COMPOSE_FLAG_AP))
    {
        case E_WLAN_COMPOSE_FLAG_INFRA:
            netWorkType = cJSON_GetObjectItem(connect, "infra");
            WLAN_CHECK_NULL(594, netWorkType);
            return __CMD_CONNECT_infra(pCmd, eFlg, netWorkType, pstWiFi->universal, paArgList, u8Argc);
        case E_WLAN_COMPOSE_FLAG_AP:
            netWorkType = cJSON_GetObjectItem(connect, "ap");
            WLAN_CHECK_NULL(602, netWorkType);
            __CMD_CONNECT_ap(pCmd, eFlg, netWorkType, pstWiFi->universal, paArgList, u8Argc);
            break;
        default:
            WLAN_ERR(609, "unknown network type\n");
            return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    return 0;
}

static MI_S32 __CMD_DISCONNECT_infra(char *pCmd, cJSON *infra, cJSON *gRef, void **paArgList, MI_U8 u8Argc)
{
    cJSON *argA = NULL;
    cJSON *tmp = NULL;
    char tmpStr[64];

    argA = cJSON_CreateArray();
    memset(tmpStr, 0, 64);
    sprintf(tmpStr, "%d", *(WLAN_HANDLE *)paArgList[1]);
    tmp = cJSON_CreateString(tmpStr);
    cJSON_AddItemToArray(argA, tmp);
    _CMD_SetWrapper(pCmd, infra, gRef, argA, " ; ");
    cJSON_Delete(argA);
    return 0;
}

static MI_S32 __CMD_DISCONNECT_ap(char *pCmd, cJSON *ap, cJSON *gRef, void **paArgList, MI_U8 u8Argc)
{
    _CMD_SetWrapper(pCmd, ap, gRef, NULL, " ; ");
    return 0;
}

static MI_S32 _CMD_DISCONNECT(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi, void **paArgList, MI_U8 u8Argc)
{
    cJSON *action = NULL;
    cJSON *disconnect = NULL;
    cJSON *netWorkType = NULL;

    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(646, action);
    disconnect = cJSON_GetObjectItem(action, "disconnect");
    WLAN_CHECK_NULL(648, disconnect);
    switch (eFlg & (E_WLAN_COMPOSE_FLAG_INFRA | E_WLAN_COMPOSE_FLAG_AP))
    {
        case E_WLAN_COMPOSE_FLAG_INFRA:
            netWorkType = cJSON_GetObjectItem(disconnect, "infra");
            WLAN_CHECK_NULL(656, netWorkType);
            __CMD_DISCONNECT_infra(pCmd, netWorkType, pstWiFi->universal, paArgList, u8Argc);
            break;
        case E_WLAN_COMPOSE_FLAG_AP:
            netWorkType = cJSON_GetObjectItem(disconnect, "ap");
            WLAN_CHECK_NULL(664, netWorkType);
            __CMD_DISCONNECT_ap(pCmd, netWorkType, pstWiFi->universal, paArgList, u8Argc);
            break;
        default:
            WLAN_ERR(671, "unknown network type\n");
            break;
    }
    return 0;
}

MI_S32 _CMD_VERSION(char *pCmd, WiFi_Json_t *pstWiFi)
{
    cJSON *version = NULL;
    cJSON *name = NULL;

    version = cJSON_GetObjectItem(pstWiFi->selfie, "version");
    name = cJSON_GetObjectItem(pstWiFi->selfie, "name");
    _CMD_Wrapper(pCmd, name, version, pVarFence);
    return 0;
}

MI_S32 _CMD_CHANNEL(char *pCmd, WiFi_Json_t *pstWiFi, void **paArgList, MI_U8 u8Argc)
{
    cJSON *action = NULL;
    cJSON *channel = NULL;
    cJSON *binary = NULL;
    cJSON *option = NULL;
    cJSON *iface = NULL;

    iface = cJSON_GetObjectItem(pstWiFi->universal, "iface");
    WLAN_CHECK_NULL(696, iface);
    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(698, action);
    channel = cJSON_GetObjectItem(action, "channel");
    WLAN_CHECK_NULL(700, channel);
    binary = cJSON_GetObjectItem(channel, "binary");
    WLAN_CHECK_NULL(702, binary);
    option = cJSON_GetObjectItem(channel, "option");
    _CMD_Wrapper(pCmd, binary, iface, option, pVarFence);
    return 0;
}

MI_S32 _CMD_STATUS_infra(char *pCmd, cJSON *infra, cJSON *gRef)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    ret = _CMD_SetWrapper(pCmd, infra, gRef, NULL, " ; ");
    return ret;
}

MI_S32 _CMD_STATUS_ap(char *pCmd, cJSON *ap, cJSON *gRef)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;
    cJSON *all_sta = NULL;

    all_sta = cJSON_GetObjectItem(ap, "all_sta");
    WLAN_CHECK_NULL(720, all_sta);
    ret = _CMD_SetWrapper(pCmd, all_sta, gRef, NULL, NULL);
    return ret;
}

MI_S32 _CMD_STATUS(char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi)
{
    cJSON *action = NULL;
    cJSON *status = NULL;
    cJSON *netWorkType = NULL;

    action = cJSON_GetObjectItem(pstWiFi->individual, "action");
    WLAN_CHECK_NULL(735, action);
    status = cJSON_GetObjectItem(action, "status");
    WLAN_CHECK_NULL(737, status);
    switch (eFlg & (E_WLAN_COMPOSE_FLAG_INFRA | E_WLAN_COMPOSE_FLAG_AP))
    {
        case E_WLAN_COMPOSE_FLAG_INFRA:
            netWorkType = cJSON_GetObjectItem(status, "infra");
            _CMD_STATUS_infra(pCmd, netWorkType, pstWiFi->universal);
            WLAN_CHECK_NULL(746, netWorkType);
            break;
        case E_WLAN_COMPOSE_FLAG_AP:
            netWorkType = cJSON_GetObjectItem(status, "ap");
            _CMD_STATUS_ap(pCmd, netWorkType, pstWiFi->universal);
            WLAN_CHECK_NULL(754, netWorkType);
            break;
        default:
            WLAN_ERR(760, "unknown network type\n");
            break;
    }
    return 0;
}

MI_S32 compose(E_WLAN_CMD eCmd, char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi,
    void **paArgList, MI_U8 u8Argc)
{
    MI_S32 ret = MI_SUCCESS;

    switch (eCmd)
    {
        case E_WLAN_CMD_INIT:
            ret = _CMD_INIT(pCmd, pstWiFi);
            break;
        case E_WLAN_CMD_DEINIT:
            ret = _CMD_DEINIT(pCmd, pstWiFi);
            break;
        case E_WLAN_CMD_SCAN:
            ret = _CMD_SCAN(pCmd, pstWiFi);
            break;
        case E_WLAN_CMD_OPEN:
            ret = _CMD_OPEN(pCmd, eFlg, pstWiFi);
            break;
        case E_WLAN_CMD_CLOSE:
            ret = _CMD_CLOSE(pCmd, eFlg, pstWiFi);
            break;
        case E_WLAN_CMD_CONNECT:
            ret = _CMD_CONNECT(pCmd, eFlg, pstWiFi, paArgList, u8Argc);
            break;
        case E_WLAN_CMD_DISCONNECT:
            ret = _CMD_DISCONNECT(pCmd, eFlg, pstWiFi, paArgList, u8Argc);
            break;
        case E_WLAN_CMD_VERSION:
            ret = _CMD_VERSION(pCmd, pstWiFi);
            break;
        case E_WLAN_CMD_CHANNEL:
            ret = _CMD_CHANNEL(pCmd, pstWiFi, paArgList, u8Argc);
            break;
        case E_WLAN_CMD_STATUS:
            ret = _CMD_STATUS(pCmd, eFlg, pstWiFi);
            break;
        case E_WLAN_CMD_CONNECT_addNetWork:
        default:
            WLAN_WRN(816, "unknown cmd :%d", eCmd);
    }
    return ret;
}
