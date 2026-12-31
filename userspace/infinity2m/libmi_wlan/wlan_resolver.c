#include <ctype.h>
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

typedef int (*FN_SCAN_PARSER)(char *, MI_WLAN_APInfo_t *);

typedef int (*FN_STATUS_STA_PARSER)(char *, MI_WLAN_Status_sta_t *);

typedef struct
{
    MI_U8 ipaddr[16];
    MI_U8 macaddr[18];
    MI_U8 hostname[256];
} st_resolver_wlan_lease;

typedef enum
{
    E_STATUS_AP_STEP_MACADDR,
    E_STATUS_AP_STEP_CONNECTTIME,
    E_STATUS_AP_STEP_NUM,
} E_CMD_STATUS_AP_STEP;

static char DISCONNECTED[13] = "DISCONNECTED";
static char INTERFACE_DISABLED[19] = "INTERFACE_DISABLED";
static char INACTIVE[9] = "INACTIVE";
static char SCANNING[9] = "SCANNING";
static char AUTHENTICATING[15] = "AUTHENTICATING";
static char ASSOCIATING[12] = "ASSOCIATING";
static char ASSOCIATED[11] = "ASSOCIATED";
static char GROUP_HANDSHAKE[16] = "GROUP_HANDSHAKE";
static char COMPLETED[10] = "COMPLETED";
#define SCAN_HASH(s) (toupper((s)[1]) + toupper((s)[2]) - 'A' - 'A')
#define STATUS_HASH(s) (toupper((s)[0]) - 'A')

#define SET_SCAN_PARSER(name, fn)                                                   \
    do                                                                              \
    {                                                                               \
        int hash = SCAN_HASH(name);                                                 \
        SCAN_PARSER[hash] = fn;                                                     \
    } while (0)

#define SET_STATUS_PARSER(name, fn)                                                 \
    do                                                                              \
    {                                                                               \
        int hash = STATUS_HASH(name);                                               \
        STATUS_STA_PARSER[hash] = fn;                                               \
    } while (0)

static FN_SCAN_PARSER SCAN_PARSER[50];
static FN_STATUS_STA_PARSER STATUS_STA_PARSER[25];

static void *malloc_fn(size_t sz)
{
    return malloc(sz);
}

static void free_fn(void *ptr)
{
    free(ptr);
}

MI_S32 resolverInit(Wlan_Json_Meta_t *pstMeta, char *filePath)
{
    memset(pstMeta, 0, sizeof(Wlan_Json_Meta_t));
    pstMeta->jsonHooks.free_fn = free_fn;
    pstMeta->jsonHooks.malloc_fn = malloc_fn;
    pstMeta->jsonfp = fopen(filePath, "r");
    if (pstMeta->jsonfp == NULL)
    {
        return MI_WLAN_ERR_NULL_PTR;
    }
    cJSON_InitHooks(&pstMeta->jsonHooks);
    return 0;
}

MI_S32 resolverParse(Wlan_Json_Meta_t *pstMeta)
{
    MI_U64 u64Flen = 0;

    if (pstMeta->jsonfp == NULL)
    {
        WLAN_ERR(225, "should open json file first\n");
        return MI_WLAN_ERR_NULL_PTR;
    }
    fseek(pstMeta->jsonfp, 0, SEEK_END);
    u64Flen = ftell(pstMeta->jsonfp);
    pstMeta->pFile = malloc(u64Flen + 1);
    fseek(pstMeta->jsonfp, 0, SEEK_SET);
    fread(pstMeta->pFile, u64Flen, 1, pstMeta->jsonfp);
    cJSON_Minify(pstMeta->pFile);
    pstMeta->pRoot = cJSON_Parse(pstMeta->pFile);
    return 0;
}

MI_S32 resolverDeInit(Wlan_Json_Meta_t *pstMeta)
{
    if (pstMeta->pRoot != NULL)
    {
        cJSON_Delete(pstMeta->pRoot);
        free(pstMeta->pFile);
    }
    pstMeta->pFile = NULL;
    pstMeta->pRoot = NULL;
    return 0;
}

static MI_S32 _CMD_STATUS_state(char *strState, MI_WLAN_WPAStatus_e *peWpaState)
{
    if (strcmp(strState, DISCONNECTED) == 0)
    {
        *peWpaState = WPA_DISCONNECTED;
        return 0;
    }
    if (strcmp(strState, INTERFACE_DISABLED) == 0)
    {
        *peWpaState = WPA_INTERFACE_DISABLED;
        return 0;
    }
    if (strcmp(strState, INACTIVE) == 0)
    {
        *peWpaState = WPA_INACTIVE;
        return 0;
    }
    if (strcmp(strState, SCANNING) == 0)
    {
        *peWpaState = WPA_SCANNING;
        return 0;
    }
    if (strcmp(strState, AUTHENTICATING) == 0)
    {
        *peWpaState = WPA_AUTHENTICATING;
        return 0;
    }
    if (strcmp(strState, ASSOCIATING) == 0)
    {
        *peWpaState = WPA_ASSOCIATING;
        return 0;
    }
    if (strcmp(strState, ASSOCIATED) == 0)
    {
        *peWpaState = WPA_ASSOCIATED;
        return 0;
    }
    if (strcmp(strState, GROUP_HANDSHAKE) == 0)
    {
        *peWpaState = WPA_GROUP_HANDSHAKE;
        return 0;
    }
    if (strcmp(strState, COMPLETED) == 0)
    {
        *peWpaState = WPA_COMPLETED;
        return 0;
    }
    *peWpaState = WPA_4WAY_HANDSHAKE;
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_BSSID(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "bssid=%s", pstStatusRst->bssid);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_FREQ(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "freq=%d", &pstStatusRst->freq);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_SSID(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "ssid=%s", pstStatusRst->ssid);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_ID(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "id=%hd", &pstStatusRst->id);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_MODE(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    char mode[128];

    memset(mode, 0, 128);
    sscanf(feedBackLine, "mode=%s", mode);
    if (strcmp("station", mode) == 0)
    {
        pstStatusRst->mode = E_MI_WLAN_NETWORKTYPE_INFRA;
    }
    else
    {
        pstStatusRst->mode = E_MI_WLAN_NETWORKTYPE_AP;
    }
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_PAIRCIPHER(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    char cipher[128];

    memset(cipher, 0, 128);
    sscanf(feedBackLine, "pairwise_cipher=%s", cipher);
    if (strstr(cipher, "TKIP") != NULL)
    {
        pstStatusRst->stCipher.ePairCipher |= E_MI_WLAN_ENCRYPT_TKIP;
    }
    if (strstr(cipher, "CCMP") != NULL)
    {
        pstStatusRst->stCipher.ePairCipher |= E_MI_WLAN_ENCRYPT_AES;
    }
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_GROUPCIPHER(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    char cipher[128];

    memset(cipher, 0, 128);
    sscanf(feedBackLine, "group_cipher=%s", cipher);
    if (strstr(cipher, "TKIP") != NULL)
    {
        pstStatusRst->stCipher.eGroupCipher |= E_MI_WLAN_ENCRYPT_TKIP;
    }
    if (strstr(cipher, "CCMP") != NULL)
    {
        pstStatusRst->stCipher.eGroupCipher |= E_MI_WLAN_ENCRYPT_AES;
    }
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_KEYMGMT(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "key_mgmt=%s", pstStatusRst->key_mgmt);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_STATE(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    char state[128];

    memset(state, 0, 128);
    sscanf(feedBackLine, "wpa_state=%s", state);
    _CMD_STATUS_state(state, &pstStatusRst->state);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_IPADDRESS(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "ip_address=%s", pstStatusRst->ip_address);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_ADDRESS(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "address=%s", pstStatusRst->address);
    return 0;
}

static MI_S32 _CMD_STATUS_sta(MI_U8 *pCmd, MI_WLAN_Status_sta_t *pstStatusRst)
{
    char feedBackLine[256];
    FILE *fp = popen(pCmd, "r");

    WLAN_CHECK_NULL(426, fp);
    while (fgets(feedBackLine, 256, fp) != NULL)
    {
        char *key;
        size_t spnsz = strspn(feedBackLine, " ");
        int hashkey;
        key = &feedBackLine[spnsz];
        hashkey = STATUS_HASH(key);
        if (STATUS_STA_PARSER[hashkey] != NULL)
        {
            STATUS_STA_PARSER[hashkey](key, pstStatusRst);
        }
        memset(feedBackLine, 0, 256);
    }
    pclose(fp);
    return 0;
}

static MI_S32 _CMD_STATUS_ap_sta(MI_U8 *pCmd, MI_WLAN_Status_ap_t *pstStatusRst)
{
    char feedBackLine[256];
    FILE *fd;
    E_CMD_STATUS_AP_STEP step = E_STATUS_AP_STEP_MACADDR;
    MI_U8 hostIdx = 0;

    sprintf(pCmd + strlen(pCmd), "%s",
        "| busybox awk ' /dot11RSNAStatsSTAAddress/ {print substr($1,1)} /connected_time/ {print substr($1,1)}'");
    fd = popen(pCmd, "r");
parseMac:
    step = E_STATUS_AP_STEP_MACADDR;
    switch (step)
    {
        case E_STATUS_AP_STEP_MACADDR:
            memset(feedBackLine, 0, 256);
            if (fgets(feedBackLine, 256, fd) == NULL)
            {
                goto finishParse;
            }
            if (strstr(feedBackLine, "dot11RSNAStatsSTAAddress") == NULL)
            {
                goto finishParse;
            }
            sscanf(feedBackLine, "dot11RSNAStatsSTAAddress=%s", pstStatusRst->astHosts[hostIdx].macaddr);
            step++;
            /* fall through */
        case E_STATUS_AP_STEP_CONNECTTIME:
            memset(feedBackLine, 0, 256);
            if (fgets(feedBackLine, 256, fd) == NULL)
            {
                goto finishParse;
            }
            if (strstr(feedBackLine, "connected_time") == NULL)
            {
                goto finishParse;
            }
            sscanf(feedBackLine, "connected_time=%lld", &pstStatusRst->astHosts[hostIdx].connectedtime);
            step++;
            /* fall through */
        default:
            break;
    }
    if (hostIdx < pstStatusRst->u16HostNum - 1)
    {
        hostIdx++;
        goto parseMac;
    }
finishParse:
    pclose(fd);
    pstStatusRst->u16HostNum = hostIdx;
    if (step == E_STATUS_AP_STEP_NUM)
    {
        return 0;
    }
    return MI_WLAN_ERR_FAIL;
}

static MI_S32 _CMD_STATUS_ap_lease(MI_WLAN_Status_ap_t *pstStaRst, Wlan_Composer_Meta_t *pstCompMeta)
{
    FILE *fd;
    st_resolver_wlan_lease stLease;
    char feedBackLine[256];
    cJSON *leasefile;

    leasefile = cJSON_GetObjectItem(pstCompMeta->pstWifi->universal, "dhcp-leasefile");
    WLAN_CHECK_NULL(556, leasefile);
    fd = fopen(cJSON_GetStringValue(leasefile), "r");
    if (fd == NULL)
    {
        return MI_WLAN_ERR_INVAL_HANDLE;
    }
    while (fgets(feedBackLine, 256, fd) != NULL)
    {
        MI_U8 i = 0;
        char *str = NULL;
        memset(&stLease, 0, sizeof(st_resolver_wlan_lease));
        str = strtok(feedBackLine, " ");
        str = strtok(NULL, " ");
        strcpy(stLease.macaddr, str);
        for (i = 0; i < pstStaRst->u16HostNum; i++)
        {
            if (strcmp(stLease.macaddr, pstStaRst->astHosts[i].macaddr) == 0)
            {
                str = strtok(NULL, " ");
                strcpy(pstStaRst->astHosts[i].ipaddr, str);
                str = strtok(NULL, " ");
                strcpy(pstStaRst->astHosts[i].hostname, str);
                break;
            }
        }
    }
    fclose(fd);
    return 0;
}

static MI_S32 _CMD_STATUS(MI_U8 *pCmd, MI_WLAN_Status_t *pstStatusRst, MI_WLAN_NetworkType_e eNetType,
    Wlan_Composer_Meta_t *pstCompMeta)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    switch (eNetType)
    {
        case E_MI_WLAN_NETWORKTYPE_AP:
        {
            MI_WLAN_Status_ap_t stRst;

            ret = _CMD_STATUS_ap_sta(pCmd, &stRst);
            ret = _CMD_STATUS_ap_lease(&stRst, pstCompMeta);
            pstStatusRst->stApStatus = stRst;
            break;
        }
        case E_MI_WLAN_NETWORKTYPE_INFRA:
        {
            MI_WLAN_Status_sta_t stRst;

            ret = _CMD_STATUS_sta(pCmd, &stRst);
            pstStatusRst->stStaStatus = stRst;
            break;
        }
        default:
            WLAN_ERR(617, "%d networktype unsupport\n", eNetType);
            break;
    }
    return ret;
}

static MI_S32 _SCAN_PARSER_CELL(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    sscanf(feedBackLine, "Cell %hd %s", &pstApInfo->u16CellId, pstApInfo->au8Mac);
    return 0;
}

static MI_S32 _SCAN_PARSER_CHANNEL(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    sscanf(feedBackLine, "Channel:%hhd", &pstApInfo->u8Channel);
    return 0;
}

static MI_S32 _SCAN_PARSER_FREQUENCY(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    sscanf(feedBackLine, "Frequency:%f", &pstApInfo->fFrequency);
    return 0;
}

static MI_S32 _SCAN_PARSER_QUALITY(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    sscanf(feedBackLine, "Quality=%hhd/%hhd Signal level=%hhd", &pstApInfo->stQuality.curLVL,
        &pstApInfo->stQuality.maxLVL, &pstApInfo->stQuality.signalSTR);
    return 0;
}

static MI_S32 _SCAN_PARSER_ENCRYPTIONKEY(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    char keyOnOff[32];

    memset(keyOnOff, 0, 32);
    sscanf(feedBackLine, "key:%s", keyOnOff);
    if (strcmp(keyOnOff, "on") == 0)
    {
        pstApInfo->bEncryptKey = 1;
    }
    else
    {
        pstApInfo->bEncryptKey = 0;
    }
    return 0;
}

static MI_S32 _SCAN_PARSER_ESSID(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    char *str = feedBackLine;
    int len = 6;

    strcpy(pstApInfo->au8SSId, &str[len]);
    pstApInfo->au8SSId[strlen(pstApInfo->au8SSId) - 1] = 0;
    return 0;
}

static MI_S32 _SCAN_PARSER_MODE(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    char mode[32];

    memset(mode, 0, 32);
    sscanf(feedBackLine, "Mode:%s", mode);
    if (strcmp("master", mode) == 0)
    {
        pstApInfo->eMode = E_MI_WLAN_NETWORKTYPE_MASTER;
    }
    else if (strcmp("slave", mode) == 0)
    {
        pstApInfo->eMode = E_MI_WLAN_NETWORKTYPE_SLAVE;
    }
    else
    {
        pstApInfo->eMode = E_MI_WLAN_NETWORKTYPE_MAX;
    }
    return 0;
}

static MI_S32 _CMD_SCAN(MI_U8 *pCmd, MI_WLAN_ScanResult_t *pstScanRst)
{
    char feedBackLine[256];
    FILE *fp;
    MI_WLAN_APInfo_t *pstApInfo = pstScanRst->stAPInfo;
    MI_S8 s8APIdx = -1;

    pstApInfo--;
    fp = popen(pCmd, "r");
    WLAN_CHECK_NULL(721, fp);
    while (fgets(feedBackLine, 256, fp) != NULL)
    {
        char *key;
        size_t spnsz = strspn(feedBackLine, " ");
        int hashkey;
        key = &feedBackLine[spnsz];
        hashkey = SCAN_HASH(key);
        if (SCAN_PARSER[hashkey] == _SCAN_PARSER_CELL)
        {
            pstApInfo++;
            s8APIdx++;
        }
        if (s8APIdx >= pstScanRst->u8APNumber - 1)
        {
            break;
        }
        if (s8APIdx < 0)
        {
            continue;
        }
        if (SCAN_PARSER[hashkey] != NULL)
        {
            SCAN_PARSER[hashkey](key, pstApInfo);
        }
        memset(feedBackLine, 0, 256);
    }
    pclose(fp);
    pstScanRst->u8APNumber = s8APIdx;
    if (s8APIdx > 0)
    {
        return 0;
    }
    pstScanRst->u8APNumber = 0;
    return MI_WLAN_ERR_FAIL;
}

static MI_S32 _CMD_CONNECT_addNetWork(MI_U8 *pCmd, WLAN_HANDLE *pHandle)
{
    char feedBackLine[128];
    FILE *fd;
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    fd = popen(pCmd, "r");
    WLAN_CHECK_NULL(752, fd);
    while (fgets(feedBackLine, 128, fd) != NULL)
    {
        if (isdigit((unsigned char)feedBackLine[0]))
        {
            *pHandle = atoi(feedBackLine);
            ret = 0;
            break;
        }
    }
    pclose(fd);
    return ret;
}

MI_S32 resolve(E_WLAN_CMD eCmd, MI_U8 *pCmd, void *pResult, ...)
{
    MI_S32 ret;
    const MI_U8 u8ParamLimit = 10;
    MI_U8 u8ParamNum = 0;
    void *paArgList[u8ParamLimit];
    va_list argp;

    memset(paArgList, 0, u8ParamLimit * sizeof(void *));
    va_start(argp, pResult);
    do
    {
        paArgList[u8ParamNum] = va_arg(argp, void *);
    } while (paArgList[u8ParamNum++] != pVarFence);
    va_end(argp);
    u8ParamNum--;
    switch (eCmd)
    {
        case E_WLAN_CMD_SCAN:
            ret = _CMD_SCAN(pCmd, pResult);
            break;
        case E_WLAN_CMD_STATUS:
            ret = _CMD_STATUS(pCmd, pResult, *(MI_WLAN_NetworkType_e *)paArgList[0], paArgList[1]);
            break;
        case E_WLAN_CMD_CONNECT_addNetWork:
            ret = _CMD_CONNECT_addNetWork(pCmd, pResult);
            break;
        default:
            WLAN_WRN(293, "unknown cmd %d\n", eCmd);
            break;
    }
    return ret;
}

void InitResolver(Wlan_Resolver_t *pstResolver)
{
    pstResolver->stOps.Init = resolverInit;
    pstResolver->stOps.Parse = resolverParse;
    pstResolver->stOps.DeInit = resolverDeInit;
    pstResolver->stOps.Resolve = resolve;
    memset(SCAN_PARSER, 0, sizeof(SCAN_PARSER));
    SET_SCAN_PARSER("Cell", _SCAN_PARSER_CELL);
    SET_SCAN_PARSER("Channel", _SCAN_PARSER_CHANNEL);
    SET_SCAN_PARSER("Frequency", _SCAN_PARSER_FREQUENCY);
    SET_SCAN_PARSER("Quality", _SCAN_PARSER_QUALITY);
    SET_SCAN_PARSER("key", _SCAN_PARSER_ENCRYPTIONKEY);
    SET_SCAN_PARSER("ESSID", _SCAN_PARSER_ESSID);
    SET_SCAN_PARSER("Mode", _SCAN_PARSER_MODE);
    memset(STATUS_STA_PARSER, 0, sizeof(STATUS_STA_PARSER));
    SET_STATUS_PARSER("bssid", _STATUS_STA_PARSER_BSSID);
    SET_STATUS_PARSER("freq", _STATUS_STA_PARSER_FREQ);
    SET_STATUS_PARSER("ssid", _STATUS_STA_PARSER_SSID);
    SET_STATUS_PARSER("id", _STATUS_STA_PARSER_ID);
    SET_STATUS_PARSER("mode", _STATUS_STA_PARSER_MODE);
    SET_STATUS_PARSER("pairwise_cipher", _STATUS_STA_PARSER_PAIRCIPHER);
    SET_STATUS_PARSER("group_cipher", _STATUS_STA_PARSER_GROUPCIPHER);
    SET_STATUS_PARSER("key_mgmt", _STATUS_STA_PARSER_KEYMGMT);
    SET_STATUS_PARSER("wpa_state", _STATUS_STA_PARSER_STATE);
    SET_STATUS_PARSER("ip_address", _STATUS_STA_PARSER_IPADDRESS);
    SET_STATUS_PARSER("address", _STATUS_STA_PARSER_ADDRESS);
}
