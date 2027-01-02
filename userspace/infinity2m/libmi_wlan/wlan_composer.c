#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_wlan_datatype.h"
#include "cJSON.h"
#include "mi_wlan.h"
#include "wlan_composer.h"

const int varFence = 0;
const int *pVarFence = &varFence;
static Wlan_Json_t gstWlanJson;

MI_S32 composerInit(Wlan_Json_Meta_t *pstMeta, Wlan_Composer_Meta_t *pstCompMeta)
{
    cJSON *pJsonObj;
    char *pWiFiModName;

    if (pstMeta->pRoot == NULL)
    {
        WLAN_ERR(68, "resolver should parse in ahead\n");
        return MI_WLAN_ERR_NULL_PTR;
    }
    gstWlanJson.selfie = cJSON_GetObjectItem(pstMeta->pRoot, "selfie");
    WLAN_CHECK_NULL(73, gstWlanJson.selfie);
    pJsonObj = cJSON_GetObjectItem(gstWlanJson.selfie, "wifi");
    WLAN_CHECK_NULL(75, pJsonObj);
    pWiFiModName = cJSON_GetStringValue(pJsonObj);
    WLAN_CHECK_NULL(77, pWiFiModName);
    pJsonObj = cJSON_GetObjectItem(pstMeta->pRoot, pWiFiModName);
    WLAN_CHECK_NULL(80, pJsonObj);
    gstWlanJson.wifi.selfie = cJSON_GetObjectItem(pJsonObj, "selfie");
    WLAN_CHECK_NULL(82, gstWlanJson.wifi.selfie);
    gstWlanJson.wifi.init = cJSON_GetObjectItem(pJsonObj, "init");
    WLAN_CHECK_NULL(84, gstWlanJson.wifi.init);
    gstWlanJson.wifi.deinit = cJSON_GetObjectItem(pJsonObj, "deinit");
    WLAN_CHECK_NULL(86, gstWlanJson.wifi.deinit);
    gstWlanJson.wifi.universal = cJSON_GetObjectItem(pJsonObj, "universal");
    WLAN_CHECK_NULL(88, gstWlanJson.wifi.universal);
    gstWlanJson.wifi.individual = cJSON_GetObjectItem(pJsonObj, "individual");
    WLAN_CHECK_NULL(90, gstWlanJson.wifi.individual);
    pstCompMeta->pstWifi = &gstWlanJson.wifi;
    return 0;
}

MI_S32 composerDeinit(void)
{
    return 0;
}

void _composerFlag_NetWorkType(E_WLAN_COMPOSE_FLAG *peFlag, MI_WLAN_NetworkType_e eNetworkType)
{
    switch (eNetworkType)
    {
        case E_MI_WLAN_NETWORKTYPE_INFRA:
            *peFlag |= E_WLAN_COMPOSE_FLAG_INFRA;
            break;
        case E_MI_WLAN_NETWORKTYPE_AP:
            *peFlag |= E_WLAN_COMPOSE_FLAG_AP;
            break;
        case E_MI_WLAN_NETWORKTYPE_ADHOC:
        case E_MI_WLAN_NETWORKTYPE_MONITOR:
        case E_MI_WLAN_NETWORKTYPE_MASTER:
        case E_MI_WLAN_NETWORKTYPE_SLAVE:
            WLAN_WRN(115, " not support yet!!\n");
        default:
            WLAN_ERR(119, " unkown network type\n");
    }
}

MI_S32 composerFlag(E_WLAN_CMD eCmd, E_WLAN_COMPOSE_FLAG *peFlag, void **paArgList, MI_U8 u8Argc)
{
    switch (eCmd)
    {
        case E_WLAN_CMD_CONNECT:
        {
            MI_WLAN_NetworkType_e eNetworkType = *(MI_WLAN_NetworkType_e *)paArgList[0];
            MI_WLAN_Security_e eSecurity = *(MI_WLAN_Security_e *)paArgList[1];
            WLAN_HANDLE hdl = *(WLAN_HANDLE *)paArgList[2];

            if (hdl < 0)
            {
                *peFlag |= E_WLAN_COMPOSE_FLAG_CONNECTION_NEW;
            }
            else
            {
                *peFlag |= E_WLAN_COMPOSE_FLAG_CONNECTION_EXIST;
            }
            _composerFlag_NetWorkType(peFlag, eNetworkType);
            switch (eSecurity)
            {
                case E_MI_WLAN_SECURITY_WEP:
                    *peFlag |= E_WLAN_COMPOSE_FLAG_WEP;
                    break;
                case E_MI_WLAN_SECURITY_WPA:
                case E_MI_WLAN_SECURITY_WPA2:
                    *peFlag |= E_WLAN_COMPOSE_FLAG_WPA;
                    break;
                default:
                    WLAN_ERR(157, " unkown security type\n");
                    break;
            }
            break;
        }
        case E_WLAN_CMD_DISCONNECT:
        {
            MI_WLAN_NetworkType_e eNetworkType = *(MI_WLAN_NetworkType_e *)paArgList[0];
            WLAN_HANDLE hdl = *(WLAN_HANDLE *)paArgList[1];

            if (hdl < 0)
            {
                *peFlag |= E_WLAN_COMPOSE_FLAG_CONNECTION_NEW;
            }
            else
            {
                *peFlag |= E_WLAN_COMPOSE_FLAG_CONNECTION_EXIST;
            }
            _composerFlag_NetWorkType(peFlag, eNetworkType);
            break;
        }
        case E_WLAN_CMD_OPEN:
        case E_WLAN_CMD_CLOSE:
        {
            MI_WLAN_NetworkType_e eNetworkType = *(MI_WLAN_NetworkType_e *)paArgList[0];

            _composerFlag_NetWorkType(peFlag, eNetworkType);
        }
        /* fall through */
        case E_WLAN_CMD_STATUS:
        {
            MI_WLAN_NetworkType_e eNetworkType = *(MI_WLAN_NetworkType_e *)paArgList[0];

            _composerFlag_NetWorkType(peFlag, eNetworkType);
        }
        /* fall through */
        default:
            break;
    }
    return 0;
}

static MI_S32 _CMD_SCAN(char *pCmd, void **paArgList, MI_U8 u8Argc)
{
    if (u8Argc == 0)
    {
        WLAN_ERR(250, "wrong scan mode\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    sprintf(pCmd + strlen(pCmd), "%s ", (char *)paArgList[0]);
    return 0;
}

static MI_S32 _CMD_CHANNEL(char *pCmd, void **paArgList, MI_U8 u8Argc)
{
    if (u8Argc == 0)
    {
        WLAN_ERR(261, "lack of channel id\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    sprintf(pCmd + strlen(pCmd), "%s ", (char *)paArgList[0]);
    return 0;
}

MI_S32 composerCmd(E_WLAN_CMD eCmd, char *pCmd, ...)
{
    const MI_U8 u8ParamLimit = 10;
    MI_U8 u8ParamNum = 0;
    void *paArgList[u8ParamLimit];
    MI_S32 ret = MI_SUCCESS;
    E_WLAN_COMPOSE_FLAG eComposeFlg = E_WLAN_COMPOSE_FLAG_NONE;
    va_list argp;

    memset(paArgList, 0, u8ParamLimit * sizeof(void *));
    va_start(argp, pCmd);
    do
    {
        paArgList[u8ParamNum] = va_arg(argp, void *);
    } while (paArgList[u8ParamNum++] != pVarFence);
    va_end(argp);
    u8ParamNum--;
    composerFlag(eCmd, &eComposeFlg, paArgList, u8ParamNum);
    ret = compose(eCmd, pCmd, eComposeFlg, &gstWlanJson.wifi, paArgList, u8ParamNum);
    switch (eCmd)
    {
        case E_WLAN_CMD_SCAN:
            _CMD_SCAN(pCmd, paArgList, u8ParamNum);
            break;
        case E_WLAN_CMD_CHANNEL:
            _CMD_CHANNEL(pCmd, paArgList, u8ParamNum);
            break;
        default:
            if (eCmd >= E_WLAN_CMD_NUM)
            {
                WLAN_WRN(240, "unknown cmd %d \n", eCmd);
            }
            break;
    }
    return ret;
}

void InitComposer(Wlan_Composer_t *pstComposer)
{
    pstComposer->stOps.Init = composerInit;
    pstComposer->stOps.Compose = (COMPOSER_COMPOSE)composerCmd;
    pstComposer->stOps.DeInit = composerDeinit;
}
