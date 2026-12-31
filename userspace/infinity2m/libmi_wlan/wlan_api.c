#include <ctype.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_wlan_datatype.h"
#include "cJSON.h"
#include "mi_wlan.h"
#include "wlan_composer.h"
#include "wlan_resolver.h"

typedef struct
{
    MI_WLAN_NetworkType_e eNetType;
    Wlan_Resolver_t stResolver;
    Wlan_Composer_t stComposer;
} MI_WLAN_DEVICE_t;

typedef enum
{
    E_MI_WLAN_STATUS_NONE = 1,
    E_MI_WLAN_STATUS_INITED,
    E_MI_WLAN_STATUS_OPENED = 4,
    E_MI_WLAN_STATUS_SCANNED = 8,
    E_MI_WLAN_STATUS_CONNECTED = 16,
    E_MI_WLAN_STATUS_MAX = 31,
} MI_WLAN_Status_e;

#define WLAN_INITED (E_MI_WLAN_STATUS_NONE | E_MI_WLAN_STATUS_INITED)
#define WLAN_OPENED (WLAN_INITED | E_MI_WLAN_STATUS_OPENED)

#define SCAN_FILTER \
    " | busybox awk '     " \
    "/ESSID/   {print; next};                 " \
    "$1==\"Cell\" && $3==\"-\" && $4==\"Address:\" {print substr($1,1)\" \"substr($2,1)\" \"substr($5,1)};                 " \
    "/Mode/    {print substr($1,1)};" \
    "                                                       " \
    "/Channel/ {print substr($1,1)};" \
    "                                                       " \
    "/Qual/    {print substr($1,1)\" \"substr($2,1)\" \"substr($3,1)};" \
    "                                    " \
    "/Encr/    {print substr($2,1)};" \
    "                                                       " \
    "/IE/      {print substr($1,1)substr($2,1)substr($3,1)substr($4,1)substr($5,1)};       " \
    "/Group Cipher/   {print substr($1,1)\" \"substr($2,1) substr($3,1) substr($4,1)};" \
    "                                    " \
    "/Pairwise Ciphers/   {print substr($1,1)\" \"substr($2,1)\" \"substr($3,1) substr($4,1) substr($5,1)\" \"substr($6,1)};" \
    "                                    " \
    "/Authentication Suites/     {print substr($1,1)\" \"substr($2,1)\" \"substr($3,1) substr($4,1) substr($5,1)\" \"substr($6,1)};" \
    "                                                   '"

static MI_WLAN_DEVICE_t gstWlanDev;
static MI_WLAN_Status_e geWLanStatus = E_MI_WLAN_STATUS_NONE;
static MI_S32 _s32WLanMutexId = -1;
static MI_WLAN_APInfo_t _stAPInfo[64];
static pthread_mutex_t devlock = PTHREAD_MUTEX_INITIALIZER;

static void _MI_WLAN_UnLock(void)
{
    pthread_mutex_unlock(&devlock);
}

static void _MI_WLAN_Lock(void)
{
    pthread_mutex_lock(&devlock);
}

MI_S32 mi_sys_LaunchSystemCmd(MI_U8 *pszCmd)
{
    if (system(pszCmd) != 0)
    {
        return MI_WLAN_ERR_FAIL;
    }
    return 0;
}

MI_S32 mi_sys_SystemCmdWithReturn(MI_U8 *pszCmd)
{
    pid_t status;

    signal(SIGCHLD, SIG_DFL);
    status = system(pszCmd);
    if (status == -1)
    {
        printf("system error\n");
        return MI_WLAN_ERR_FAIL;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) != 0)
    {
        return WEXITSTATUS(status);
    }
    return MI_WLAN_ERR_FAIL;
}

static void _MI_WLAN_ChoseChannel(MI_U32 singnals, MI_U32 *singnals_channel)
{
    switch (singnals)
    {
        case 2412:
            *singnals_channel = 1;
            break;
        case 2417:
            *singnals_channel = 2;
            break;
        case 2422:
            *singnals_channel = 3;
            break;
        case 2427:
            *singnals_channel = 4;
            break;
        case 2432:
            *singnals_channel = 5;
            break;
        case 2437:
            *singnals_channel = 6;
            break;
        case 2442:
            *singnals_channel = 7;
            break;
        case 2447:
            *singnals_channel = 8;
            break;
        case 2452:
            *singnals_channel = 9;
            break;
        case 2457:
            *singnals_channel = 10;
            break;
        case 2462:
            *singnals_channel = 11;
            break;
        case 2467:
            *singnals_channel = 12;
            break;
        case 2472:
            *singnals_channel = 13;
            break;
        case 2484:
            *singnals_channel = 14;
            break;
        default:
            break;
    }
}

static void _MI_WLAN_trim(char *c, int arrayLen)
{
    int idx = 0;

    for (idx = arrayLen - 1; idx >= 0; idx--)
    {
        if (!isspace(c[idx]))
        {
            c[idx + 1] = 0;
            break;
        }
    }
}

static MI_S32 _MI_WLAN_ScanIwpriv(MI_WLAN_ScanResult_t *pstResult)
{
    return 0;
}

static MI_S32 _MI_WLAN_Init(MI_WLAN_InitParams_t *pstInitParams)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256];

    memset(au8Cmd, 0, 256);
    InitResolver(&gstWlanDev.stResolver);
    InitComposer(&gstWlanDev.stComposer);
    ret = gstWlanDev.stResolver.stOps.Init(&gstWlanDev.stResolver.stMeta, pstInitParams->au8JsonConfFilePath);
    if (ret == MI_SUCCESS)
    {
        ret = gstWlanDev.stResolver.stOps.Parse(&gstWlanDev.stResolver.stMeta);
    }
    if (ret == MI_SUCCESS)
    {
        ret = gstWlanDev.stComposer.stOps.Init(&gstWlanDev.stResolver.stMeta, &gstWlanDev.stComposer.stMeta);
    }
    if (ret == MI_SUCCESS)
    {
        gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_INIT, au8Cmd, pVarFence);
        ret = mi_sys_LaunchSystemCmd(au8Cmd);
    }
    if (ret != MI_SUCCESS)
    {
        gstWlanDev.stResolver.stOps.DeInit(&gstWlanDev.stResolver.stMeta);
    }
    return ret;
}

static MI_S32 _MI_WLAN_DeInit(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256];

    memset(au8Cmd, 0, 256);
    gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_DEINIT, au8Cmd, pVarFence);
    ret = mi_sys_LaunchSystemCmd(au8Cmd);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    gstWlanDev.stResolver.stOps.DeInit(&gstWlanDev.stResolver.stMeta);
    gstWlanDev.stComposer.stOps.DeInit();
    return ret;
}

static MI_S32 _MI_WLAN_Open(MI_WLAN_OpenParams_t *pstParam)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256];

    memset(au8Cmd, 0, 256);
    ret = gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_OPEN, au8Cmd, &pstParam->eNetworkType, pVarFence);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    gstWlanDev.eNetType = pstParam->eNetworkType;
    ret = mi_sys_LaunchSystemCmd(au8Cmd);
    return ret;
}

static MI_S32 _MI_WLAN_Close(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256];

    memset(au8Cmd, 0, 256);
    gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_CLOSE, au8Cmd, &gstWlanDev.eNetType, pVarFence);
    ret = mi_sys_LaunchSystemCmd(au8Cmd);
    gstWlanDev.eNetType = E_MI_WLAN_NETWORKTYPE_MAX;
    return ret;
}

static MI_S32 _MI_WLAN_Connect(WLAN_HANDLE *hWLan, MI_WLAN_ConnectParam_t *pstConnectParam)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[2048];

    memset(au8Cmd, 0, 2048);
    ret = gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_CONNECT, au8Cmd, &gstWlanDev.eNetType,
        &pstConnectParam->eSecurity, hWLan, pstConnectParam->au8SSId, pstConnectParam->au8Password, gstWlanDev.stResolver.stOps.Resolve,
        pVarFence);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    ret = mi_sys_LaunchSystemCmd(au8Cmd);
    return ret;
}

static MI_S32 _MI_WLAN_Disconnect(WLAN_HANDLE hWLan)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256];

    memset(au8Cmd, 0, 256);
    gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_DISCONNECT, au8Cmd, &gstWlanDev.eNetType, &hWLan, pVarFence);
    ret = mi_sys_LaunchSystemCmd(au8Cmd);
    return ret;
}

static MI_S32 _MI_WLAN_Scan(MI_WLAN_ScanResult_t *pstResult)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[2048];

    if (gstWlanDev.eNetType == E_MI_WLAN_NETWORKTYPE_AP)
    {
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    memset(au8Cmd, 0, 2048);
    pstResult->u8APNumber = 64;
    gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_SCAN, au8Cmd, SCAN_FILTER, &gstWlanDev.eNetType, pVarFence);
    ret = gstWlanDev.stResolver.stOps.Resolve(E_WLAN_CMD_SCAN, au8Cmd, pstResult, pVarFence);
    return ret;
}

static MI_S32 _MI_WLAN_GetStatus(MI_WLAN_Status_t *status)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256];

    memset(au8Cmd, 0, 256);
    ret = gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_STATUS, au8Cmd, &gstWlanDev.eNetType, pVarFence);
    if (ret != MI_SUCCESS)
    {
        return ret;
    }
    ret = gstWlanDev.stResolver.stOps.Resolve(E_WLAN_CMD_STATUS, au8Cmd, status, &gstWlanDev.eNetType,
        &gstWlanDev.stComposer.stMeta, pVarFence);
    return ret;
}

static MI_S32 _MI_WLAN_GetWlanChipVersion(MI_U8 *ChipVersion)
{
    MI_S32 ret = MI_SUCCESS;
    MI_U8 au8Cmd[256] = {0};

    memset(au8Cmd, 0, 256);
    gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_VERSION, au8Cmd, pVarFence);
    if (au8Cmd[0] != 0)
    {
        strcpy(ChipVersion, au8Cmd);
        return ret;
    }
    return MI_WLAN_ERR_FAIL;
}

static MI_S32 _MI_WLAN_SetChannel(MI_S32 ch)
{
    MI_U8 au8Cmd[256] = {0};

    memset(au8Cmd, 0, 256);
    gstWlanDev.stComposer.stOps.Compose(E_WLAN_CMD_CHANNEL, au8Cmd, &ch, &gstWlanDev.eNetType, pVarFence);
    return mi_sys_LaunchSystemCmd(au8Cmd);
}

MI_S32 MI_WLAN_Init(MI_WLAN_InitParams_t *pstInitParams)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    if (pstInitParams == NULL)
    {
        WLAN_ERR(538, "param is Null!\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    _MI_WLAN_Lock();
    if (~geWLanStatus & E_MI_WLAN_STATUS_NONE)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(541, "Exit fail %u\n", MI_WLAN_ERR_FAIL);
        return MI_WLAN_ERR_FAIL;
    }
    if ((geWLanStatus & E_MI_WLAN_STATUS_INITED) != 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(547, "Exit fail %u\n", MI_WLAN_ERR_MOD_INITED);
        return MI_WLAN_ERR_MOD_INITED;
    }
    ret = _MI_WLAN_Init(pstInitParams);
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(559, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus |= E_MI_WLAN_STATUS_INITED;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_DeInit(void)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if ((geWLanStatus & E_MI_WLAN_STATUS_INITED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(580, "Exit fail %u\n", MI_WLAN_ERR_MOD_NOT_INIT);
        return MI_WLAN_ERR_MOD_NOT_INIT;
    }
    ret = _MI_WLAN_DeInit();
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(584, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus = E_MI_WLAN_STATUS_NONE;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_Open(MI_WLAN_OpenParams_t *pstParam)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if (~(geWLanStatus | E_MI_WLAN_STATUS_OPENED) & WLAN_INITED)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(605, "Exit fail %u\n", MI_WLAN_ERR_MOD_NOT_INIT);
        return MI_WLAN_ERR_MOD_NOT_INIT;
    }
    if (pstParam == NULL)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(607, "param is Null!\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    ret = _MI_WLAN_Open(pstParam);
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(608, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus |= E_MI_WLAN_STATUS_OPENED;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_Close(void)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if ((geWLanStatus & E_MI_WLAN_STATUS_OPENED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(626, "Exit fail %u\n", MI_WLAN_ERR_NOT_CONFIG);
        return MI_WLAN_ERR_NOT_CONFIG;
    }
    ret = _MI_WLAN_Close();
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(629, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus &= ~E_MI_WLAN_STATUS_OPENED;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_Connect(WLAN_HANDLE *hWLan, MI_WLAN_ConnectParam_t *pstConnectParam)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if (~(geWLanStatus | E_MI_WLAN_STATUS_OPENED) & WLAN_INITED)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(647, "Exit fail %u\n", MI_WLAN_ERR_MOD_NOT_INIT);
        return MI_WLAN_ERR_MOD_NOT_INIT;
    }
    if ((geWLanStatus & E_MI_WLAN_STATUS_OPENED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(647, "Exit fail %u\n", MI_WLAN_ERR_NOT_CONFIG);
        return MI_WLAN_ERR_NOT_CONFIG;
    }
    if (hWLan == NULL || pstConnectParam == NULL)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(649, "param is Null!\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    ret = _MI_WLAN_Connect(hWLan, pstConnectParam);
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(651, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus |= E_MI_WLAN_STATUS_CONNECTED;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_Disconnect(WLAN_HANDLE hWLan)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if ((geWLanStatus & E_MI_WLAN_STATUS_CONNECTED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(669, "Exit fail %u\n", MI_WLAN_ERR_NOT_CONFIG);
        return MI_WLAN_ERR_NOT_CONFIG;
    }
    ret = _MI_WLAN_Disconnect(hWLan);
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(672, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus &= ~E_MI_WLAN_STATUS_CONNECTED;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_Scan(MI_WLAN_ScanParam_t *pstParam, MI_WLAN_ScanResult_t *pstResult)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if (pstResult == NULL)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(690, "param is Null!\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    if (~(geWLanStatus | E_MI_WLAN_STATUS_SCANNED) & WLAN_OPENED)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(693, "Exit fail %u\n", MI_WLAN_ERR_NOT_CONFIG);
        return MI_WLAN_ERR_NOT_CONFIG;
    }
    ret = _MI_WLAN_Scan(pstResult);
    if (ret != MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(697, "exit fail %u\n", ret);
        return ret;
    }
    geWLanStatus |= E_MI_WLAN_STATUS_SCANNED;
    _MI_WLAN_UnLock();
    return 0;
}

MI_S32 MI_WLAN_GetStatus(MI_WLAN_Status_t *status)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if ((geWLanStatus & E_MI_WLAN_STATUS_OPENED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(726, "exit fail %u\n", MI_WLAN_ERR_NOT_CONFIG);
        return MI_WLAN_ERR_NOT_CONFIG;
    }
    if (status == NULL)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(728, "param is Null!\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    ret = _MI_WLAN_GetStatus(status);
    if (ret == MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        return 0;
    }
    _MI_WLAN_UnLock();
    WLAN_ERR(729, "Exit fail %u\n", ret);
    return ret;
}

MI_S32 MI_WLAN_GetWlanChipVersion(MI_U8 *ChipVersion)
{
    MI_S32 ret = MI_WLAN_ERR_FAIL;

    _MI_WLAN_Lock();
    if ((geWLanStatus & E_MI_WLAN_STATUS_INITED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(743, "exit fail %u\n", MI_WLAN_ERR_MOD_NOT_INIT);
        return MI_WLAN_ERR_MOD_NOT_INIT;
    }
    if (ChipVersion == NULL)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(745, "param is Null!\n");
        return MI_WLAN_ERR_ILLEGAL_PARAM;
    }
    ret = _MI_WLAN_GetWlanChipVersion(ChipVersion);
    if (ret == MI_SUCCESS)
    {
        _MI_WLAN_UnLock();
        return 0;
    }
    _MI_WLAN_UnLock();
    WLAN_ERR(746, "Exit fail %u\n", ret);
    return ret;
}

MI_S32 MI_WLAN_SetNetworkType(MI_WLAN_NetworkType_e eNetworkType)
{
    _MI_WLAN_Lock();
    if ((geWLanStatus & E_MI_WLAN_STATUS_CONNECTED) == 0)
    {
        _MI_WLAN_UnLock();
        WLAN_ERR(760, "exit fail %u\n", MI_WLAN_ERR_MOD_NOT_INIT);
        return MI_WLAN_ERR_MOD_NOT_INIT;
    }
    _MI_WLAN_UnLock();
    return 0;
}
