#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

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

static char DISCONNECTED[13] = "DISCONNECTED";
static char INTERFACE_DISABLED[19] = "INTERFACE_DISABLED";
static char INACTIVE[9] = "INACTIVE";
static char SCANNING[9] = "SCANNING";
static char AUTHENTICATING[15] = "AUTHENTICATING";
static char ASSOCIATING[12] = "ASSOCIATING";
static char ASSOCIATED[11] = "ASSOCIATED";
static char GROUP_HANDSHAKE[16] = "GROUP_HANDSHAKE";
static char COMPLETED[10] = "COMPLETED";
typedef struct
{
    const char *name;
    FN_SCAN_PARSER fn;
} st_scan_parser;

typedef struct
{
    const char *name;
    FN_STATUS_STA_PARSER fn;
} st_status_sta_parser;

static int hexDigit(char c)
{
    return isdigit((unsigned char)c) ? c - '0' : tolower((unsigned char)c) - 'a' + 10;
}

/*
 * Undoes the escapes of wpa_supplicant in place, or those of iwlist: that one writes only control characters, bytes
 * above 0x7e and a backslash as \xNN.
 */
static void unescape(char *str, MI_BOOL bIwlist)
{
    char *in = str;
    char *out = str;
    unsigned char c;

    while (*in != 0)
    {
        if (in[0] == '\\' && in[1] == 'x' && isxdigit((unsigned char)in[2]) && isxdigit((unsigned char)in[3]) &&
            (c = hexDigit(in[2]) << 4 | hexDigit(in[3])) != 0 && (!bIwlist || c < 0x20 || c > 0x7e || c == '\\'))
        {
            *out++ = c;
            in += 4;
        }
        else if (!bIwlist && in[0] == '\\' && in[1] != 0 && strchr("\"\\enrt", in[1]) != NULL)
        {
            *out++ = in[1] == 'e' ? '\033' : in[1] == 'n' ? '\n' : in[1] == 'r' ? '\r' : in[1] == 't' ? '\t' : in[1];
            in += 2;
        }
        else
        {
            *out++ = *in++;
        }
    }
    *out = 0;
}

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
    long len = 0;

    if (pstMeta->jsonfp == NULL)
    {
        WLAN_ERR(225, "should open json file first\n");
        return MI_WLAN_ERR_NULL_PTR;
    }
    fseek(pstMeta->jsonfp, 0, SEEK_END);
    len = ftell(pstMeta->jsonfp);
    if (len >= 0)
    {
        pstMeta->pFile = malloc(len + 1);
    }
    if (pstMeta->pFile != NULL)
    {
        fseek(pstMeta->jsonfp, 0, SEEK_SET);
        pstMeta->pFile[fread(pstMeta->pFile, 1, len, pstMeta->jsonfp)] = 0;
        cJSON_Minify(pstMeta->pFile);
        pstMeta->pRoot = cJSON_Parse(pstMeta->pFile);
    }
    fclose(pstMeta->jsonfp);
    pstMeta->jsonfp = NULL;
    return pstMeta->pRoot != NULL ? 0 : MI_WLAN_ERR_NULL_PTR;
}

MI_S32 resolverDeInit(Wlan_Json_Meta_t *pstMeta)
{
    if (pstMeta->pRoot != NULL)
    {
        cJSON_Delete(pstMeta->pRoot);
    }
    free(pstMeta->pFile);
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
    sscanf(feedBackLine, "bssid=%47s", pstStatusRst->bssid);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_FREQ(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "freq=%d", &pstStatusRst->freq);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_SSID(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    feedBackLine[strcspn(feedBackLine, "\n")] = 0;
    unescape(feedBackLine, FALSE);
    snprintf(pstStatusRst->ssid, MI_WLAN_MAX_SSID_LEN, "%s", &feedBackLine[5]);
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
    sscanf(feedBackLine, "mode=%127s", mode);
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
    sscanf(feedBackLine, "pairwise_cipher=%127s", cipher);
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
    sscanf(feedBackLine, "group_cipher=%127s", cipher);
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
    sscanf(feedBackLine, "key_mgmt=%11s", pstStatusRst->key_mgmt);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_STATE(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    char state[128];

    memset(state, 0, 128);
    sscanf(feedBackLine, "wpa_state=%127s", state);
    _CMD_STATUS_state(state, &pstStatusRst->state);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_IPADDRESS(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "ip_address=%15s", pstStatusRst->ip_address);
    return 0;
}

static MI_S32 _STATUS_STA_PARSER_ADDRESS(char *feedBackLine, MI_WLAN_Status_sta_t *pstStatusRst)
{
    sscanf(feedBackLine, "address=%47s", pstStatusRst->address);
    return 0;
}

static const st_status_sta_parser STATUS_STA_PARSER[] = {
    {"bssid=", _STATUS_STA_PARSER_BSSID},
    {"freq=", _STATUS_STA_PARSER_FREQ},
    {"ssid=", _STATUS_STA_PARSER_SSID},
    {"id=", _STATUS_STA_PARSER_ID},
    {"mode=", _STATUS_STA_PARSER_MODE},
    {"pairwise_cipher=", _STATUS_STA_PARSER_PAIRCIPHER},
    {"group_cipher=", _STATUS_STA_PARSER_GROUPCIPHER},
    {"key_mgmt=", _STATUS_STA_PARSER_KEYMGMT},
    {"wpa_state=", _STATUS_STA_PARSER_STATE},
    {"ip_address=", _STATUS_STA_PARSER_IPADDRESS},
    {"address=", _STATUS_STA_PARSER_ADDRESS},
};

/* 0 at -100 dBm and below, 100 from -50 dBm on; stays 0 when the driver does not tell */
static MI_U32 _CMD_STATUS_sta_getRSSI(const char *pCmd)
{
    char ifname[MI_MAX_INTERFACE_NAME];
    char line[256];
    const char *str = strstr(pCmd, " -i");
    MI_U32 u32Rssi = 0;
    size_t len;
    FILE *fp;

    if (str == NULL || sscanf(str + 3, "%63s", ifname) != 1)
    {
        return 0;
    }
    fp = fopen("/proc/net/wireless", "r");
    if (fp == NULL)
    {
        return 0;
    }
    len = strlen(ifname);
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *name = &line[strspn(line, " ")];
        MI_S32 s32Level;

        if (strncmp(name, ifname, len) == 0 && name[len] == ':')
        {
            if (sscanf(&name[len + 1], "%*s %*s %d", &s32Level) == 1 && s32Level > -100)
            {
                u32Rssi = s32Level >= -50 ? 100 : (s32Level + 100) * 2;
            }
            break;
        }
    }
    fclose(fp);
    return u32Rssi;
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
        size_t i;
        key = &feedBackLine[spnsz];
        for (i = 0; i < sizeof(STATUS_STA_PARSER) / sizeof(STATUS_STA_PARSER[0]); i++)
        {
            if (strncmp(key, STATUS_STA_PARSER[i].name, strlen(STATUS_STA_PARSER[i].name)) == 0)
            {
                STATUS_STA_PARSER[i].fn(key, pstStatusRst);
                break;
            }
        }
    }
    pclose(fp);
    pstStatusRst->RSSI = _CMD_STATUS_sta_getRSSI(pCmd);
    return 0;
}

static MI_S32 _CMD_STATUS_ap_sta(MI_U8 *pCmd, MI_WLAN_Status_ap_t *pstStatusRst)
{
    char feedBackLine[256];
    FILE *fd;
    MI_U16 hostNum = 0;

    sprintf(pCmd + strlen(pCmd), "%s",
        "| busybox awk ' /dot11RSNAStatsSTAAddress/ {print substr($1,1)} /connected_time/ {print substr($1,1)}'");
    fd = popen(pCmd, "r");
    WLAN_CHECK_NULL(470, fd);
    while (hostNum < MI_WLAN_MAX_HOSTS)
    {
        MI_WLAN_Status_host_t *pstHost = &pstStatusRst->astHosts[hostNum];

        if (fgets(feedBackLine, 256, fd) == NULL ||
            sscanf(feedBackLine, "dot11RSNAStatsSTAAddress=%17s", pstHost->macaddr) != 1)
        {
            break;
        }
        if (fgets(feedBackLine, 256, fd) == NULL ||
            sscanf(feedBackLine, "connected_time=%lld", &pstHost->connectedtime) != 1)
        {
            break;
        }
        hostNum++;
    }
    pclose(fd);
    pstStatusRst->u16HostNum = hostNum;
    return 0;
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
        /* nobody has asked for an address yet */
        return 0;
    }
    while (fgets(feedBackLine, 256, fd) != NULL)
    {
        MI_U8 i = 0;
        memset(&stLease, 0, sizeof(st_resolver_wlan_lease));
        if (sscanf(feedBackLine, "%*s %17s %15s %255s", stLease.macaddr, stLease.ipaddr, stLease.hostname) != 3)
        {
            continue;
        }
        for (i = 0; i < pstStaRst->u16HostNum; i++)
        {
            if (strcmp(stLease.macaddr, pstStaRst->astHosts[i].macaddr) == 0)
            {
                strcpy(pstStaRst->astHosts[i].ipaddr, stLease.ipaddr);
                strcpy(pstStaRst->astHosts[i].hostname, stLease.hostname);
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

            memset(&stRst, 0, sizeof(stRst));
            ret = _CMD_STATUS_ap_sta(pCmd, &stRst);
            if (ret == MI_SUCCESS)
            {
                ret = _CMD_STATUS_ap_lease(&stRst, pstCompMeta);
            }
            pstStatusRst->stApStatus = stRst;
            break;
        }
        case E_MI_WLAN_NETWORKTYPE_INFRA:
        {
            MI_WLAN_Status_sta_t stRst;

            memset(&stRst, 0, sizeof(stRst));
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

/* The name of a network can have line breaks, so a line may be anything: the number and the address must be right. */
static MI_BOOL _SCAN_IsCell(const char *feedBackLine)
{
    MI_U16 id;
    char mac[19];
    int i;

    if (sscanf(feedBackLine, "Cell %hu %18s", &id, mac) != 2 || strlen(mac) != 17)
    {
        return FALSE;
    }
    for (i = 0; i < 17; i++)
    {
        if (i % 3 == 2 ? mac[i] != ':' : !isxdigit((unsigned char)mac[i]))
        {
            return FALSE;
        }
    }
    return TRUE;
}

/* Wireless Tools 30 writes unusual bytes of a name as \xNN, earlier versions write them as they are. */
static MI_BOOL _SCAN_ToolEscapes(const char *pCmd)
{
    static int s32Version = 0;
    char line[256];
    char *str;
    FILE *fp;

    if (s32Version == 0 && snprintf(line, sizeof(line), "%.*s --version 2>/dev/null", (int)strcspn(pCmd, " "), pCmd) <
                               (int)sizeof(line))
    {
        fp = popen(line, "r");
        while (fp != NULL && fgets(line, sizeof(line), fp) != NULL)
        {
            str = strstr(line, "Wireless-Tools version ");
            if (str != NULL)
            {
                s32Version = atoi(str + strlen("Wireless-Tools version "));
                break;
            }
        }
        if (fp != NULL)
        {
            pclose(fp);
        }
    }
    return s32Version >= 30;
}

static MI_S32 _SCAN_PARSER_CELL(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    sscanf(feedBackLine, "Cell %hd %31s", &pstApInfo->u16CellId, pstApInfo->au8Mac);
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
    sscanf(feedBackLine, "key:%31s", keyOnOff);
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
    char *name = &feedBackLine[6];
    size_t len = strlen(name);

    if (len > 0 && name[len - 1] == '\n')
    {
        name[len - 1] = 0;
    }
    if (strcmp(name, "off/any/hidden") == 0 || (name[0] == '"' && strrchr(name, '"') != name))
    {
        snprintf(pstApInfo->au8SSId, MI_WLAN_MAX_SSID_LEN, "%s", name);
    }
    return 0;
}

static MI_S32 _SCAN_PARSER_MODE(char *feedBackLine, MI_WLAN_APInfo_t *pstApInfo)
{
    char mode[32];

    memset(mode, 0, 32);
    sscanf(feedBackLine, "Mode:%31s", mode);
    if (strcasecmp("master", mode) == 0)
    {
        pstApInfo->eMode = E_MI_WLAN_NETWORKTYPE_MASTER;
    }
    else if (strcasecmp("slave", mode) == 0)
    {
        pstApInfo->eMode = E_MI_WLAN_NETWORKTYPE_SLAVE;
    }
    else
    {
        pstApInfo->eMode = E_MI_WLAN_NETWORKTYPE_MAX;
    }
    return 0;
}

static const st_scan_parser SCAN_PARSER[] = {
    {"Cell", _SCAN_PARSER_CELL},
    {"Channel:", _SCAN_PARSER_CHANNEL},
    {"Frequency:", _SCAN_PARSER_FREQUENCY},
    {"Quality=", _SCAN_PARSER_QUALITY},
    {"key:", _SCAN_PARSER_ENCRYPTIONKEY},
    {"ESSID:", _SCAN_PARSER_ESSID},
    {"Mode:", _SCAN_PARSER_MODE},
};

static MI_S32 _CMD_SCAN(MI_U8 *pCmd, MI_WLAN_ScanResult_t *pstScanRst)
{
    char feedBackLine[256];
    FILE *fp;
    MI_WLAN_APInfo_t *pstApInfo = pstScanRst->stAPInfo;
    MI_U8 u8APNum = 0;
    MI_BOOL bEscapes = _SCAN_ToolEscapes(pCmd);

    pstApInfo--;
    fp = popen(pCmd, "r");
    if (fp == NULL)
    {
        pstScanRst->u8APNumber = 0;
    }
    WLAN_CHECK_NULL(721, fp);
    while (fgets(feedBackLine, 256, fp) != NULL)
    {
        char *key;
        size_t spnsz = strspn(feedBackLine, " ");
        size_t i;
        key = &feedBackLine[spnsz];
        for (i = 0; i < sizeof(SCAN_PARSER) / sizeof(SCAN_PARSER[0]); i++)
        {
            if (strncmp(key, SCAN_PARSER[i].name, strlen(SCAN_PARSER[i].name)) == 0)
            {
                break;
            }
        }
        if (i == sizeof(SCAN_PARSER) / sizeof(SCAN_PARSER[0]))
        {
            continue;
        }
        if (SCAN_PARSER[i].fn == _SCAN_PARSER_ESSID && bEscapes)
        {
            unescape(key, TRUE);
        }
        if (SCAN_PARSER[i].fn == _SCAN_PARSER_CELL)
        {
            if (!_SCAN_IsCell(key))
            {
                continue;
            }
            if (u8APNum == pstScanRst->u8APNumber)
            {
                break;
            }
            pstApInfo++;
            u8APNum++;
            memset(pstApInfo, 0, sizeof(*pstApInfo));
        }
        if (u8APNum == 0)
        {
            continue;
        }
        SCAN_PARSER[i].fn(key, pstApInfo);
    }
    pclose(fp);
    pstScanRst->u8APNumber = u8APNum;
    return 0;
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
    MI_S32 ret = MI_WLAN_ERR_FAIL;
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
}
