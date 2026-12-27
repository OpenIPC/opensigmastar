#ifndef __MI_WLAN_DATATYPE_H__
#define __MI_WLAN_DATATYPE_H__

#include "mi_common_datatype.h"

#define MI_WLAN_ERR_FAIL (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED))
#define MI_WLAN_ERR_INVALID_DEVID (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_DEVID))
#define MI_WLAN_ERR_ILLEGAL_PARAM (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM))
#define MI_WLAN_ERR_NOT_SUPPORT (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_SUPPORT))
#define MI_WLAN_ERR_MOD_INITED (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INITED))
#define MI_WLAN_ERR_MOD_NOT_INIT (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_INIT))
#define MI_WLAN_ERR_NOT_CONFIG (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_CONFIG))
#define MI_WLAN_ERR_CONFIGED (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_EXIST))
#define MI_WLAN_ERR_INVAL_HANDLE (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BADADDR))
#define MI_WLAN_ERR_NULL_PTR (MI_DEF_ERR( E_MI_MODULE_ID_WLAN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR))
#define MI_WLAN_MAX_MAC_LEN 32
#define MI_WLAN_MAX_SSID_LEN 128
#define MI_WLAN_MAX_PASSWD_LEN 40
#define MI_WLAN_MAX_APINFO_NUM 64
#define MI_WLAN_MAX_FOLDERPATH_LEN 256
#define MI_MAX_INTERFACE_NAME 64
#define MI_WLAN_BSSID_LEN 48
#define MI_WLAN_MAX_HOSTS 64
#define MI_WLAN_MAX_HOST_NAME_LEN 256
#define MI_RESULT MI_S32
#define WLAN_HANDLE_AP AP_HANDLE

typedef MI_S32 WLAN_HANDLE;

typedef enum
{
    E_MI_WLAN_SECURITY_NONE = 1,
    E_MI_WLAN_SECURITY_UNKNOWTYPE,
    E_MI_WLAN_SECURITY_WEP = 4,
    E_MI_WLAN_SECURITY_WPA = 8,
    E_MI_WLAN_SECURITY_WPA2 = 16,
    E_MI_WLAN_SECURITY_MAX = 255,
} MI_WLAN_Security_e;

typedef enum
{
    E_MI_WLAN_ENCRYPT_NONE = 1,
    E_MI_WLAN_ENCRYPT_UNKNOWN,
    E_MI_WLAN_ENCRYPT_WEP = 4,
    E_MI_WLAN_ENCRYPT_TKIP = 8,
    E_MI_WLAN_ENCRYPT_AES = 16,
    E_MI_WLAN_ENCRYPT_MAX = 255,
} MI_WLAN_Encrypt_e;

typedef enum
{
    E_MI_WLAN_NETWORKTYPE_INFRA,
    E_MI_WLAN_NETWORKTYPE_AP,
    E_MI_WLAN_NETWORKTYPE_ADHOC,
    E_MI_WLAN_NETWORKTYPE_MONITOR,
    E_MI_WLAN_NETWORKTYPE_MASTER,
    E_MI_WLAN_NETWORKTYPE_SLAVE,
    E_MI_WLAN_NETWORKTYPE_MAX,
} MI_WLAN_NetworkType_e;

typedef enum
{
    E_MI_WLAN_AUTH_SUITE_PSK,
    E_MI_WLAN_AUTH_SUITE_UNKNOWN,
    E_MI_WLAN_AUTH_SUITE_MAX,
} MI_WLAN_Authentication_Suite_e;

typedef enum
{
    WPA_DISCONNECTED,
    WPA_INTERFACE_DISABLED,
    WPA_INACTIVE,
    WPA_SCANNING,
    WPA_AUTHENTICATING,
    WPA_ASSOCIATING,
    WPA_ASSOCIATED,
    WPA_4WAY_HANDSHAKE,
    WPA_GROUP_HANDSHAKE,
    WPA_COMPLETED,
} MI_WLAN_WPAStatus_e;

typedef struct MI_WLAN_InitParams_s
{
    MI_U8 au8JsonConfFilePath[MI_WLAN_MAX_FOLDERPATH_LEN];
    MI_U64 u64Reserved;
} MI_WLAN_InitParams_t;

typedef struct MI_WLAN_OpenParam_s
{
    MI_WLAN_NetworkType_e eNetworkType;
    MI_BOOL bReserved;
} MI_WLAN_OpenParams_t;

typedef struct
{
    MI_WLAN_Security_e eSecurity;
    MI_U8 au8SSId[MI_WLAN_MAX_SSID_LEN];
    MI_U8 au8Password[MI_WLAN_MAX_PASSWD_LEN];
    MI_U32 OverTimeMs;
} MI_WLAN_ConnectParam_t;

typedef struct
{
    MI_U8 curLVL;
    MI_U8 maxLVL;
    MI_S8 signalSTR;
} MI_WLAN_Quality_t;

typedef struct
{
    MI_WLAN_Security_e eSecurity;
    MI_WLAN_Encrypt_e eGroupCipher;
    MI_WLAN_Encrypt_e ePairCipher;
    MI_WLAN_Authentication_Suite_e eAuthSuite;
} MI_WLAN_Cipher_t;

typedef struct MI_WLAN_APInfo_s
{
    MI_U16 u16CellId;
    MI_FLOAT fFrequency;
    MI_FLOAT fBitRate;
    MI_WLAN_Quality_t stQuality;
    MI_BOOL bEncryptKey;
    MI_U8 au8SSId[MI_WLAN_MAX_SSID_LEN];
    MI_U8 u8Channel;
    MI_U8 au8Mac[MI_WLAN_MAX_MAC_LEN];
    MI_WLAN_Encrypt_e eEncrypt;
    MI_WLAN_NetworkType_e eMode;
    MI_WLAN_Cipher_t stCipher[2];
} MI_WLAN_APInfo_t;

typedef struct MI_WLAN_ScanParam_s
{
    MI_BOOL bBlock;
} MI_WLAN_ScanParam_t;

typedef struct MI_WLAN_ScanResult_s
{
    MI_WLAN_APInfo_t stAPInfo[MI_WLAN_MAX_APINFO_NUM];
    MI_U8 u8APNumber;
} MI_WLAN_ScanResult_t;

typedef struct MI_WLAN_Status_sta_s
{
    MI_U8 bssid[MI_WLAN_BSSID_LEN];
    MI_U32 freq;
    MI_U8 ssid[MI_WLAN_MAX_SSID_LEN];
    MI_U16 id;
    MI_WLAN_NetworkType_e mode;
    MI_WLAN_Cipher_t stCipher;
    MI_U8 key_mgmt[12];
    MI_WLAN_WPAStatus_e state;
    MI_U8 address[MI_WLAN_BSSID_LEN];
    MI_U8 ip_address[16];
    MI_U32 channel;
    MI_U32 RSSI;
    MI_U8 Bandwidth[8];
} MI_WLAN_Status_sta_t;

typedef struct MI_WLAN_Status_host_s
{
    MI_U8 hostname[MI_WLAN_MAX_HOST_NAME_LEN];
    MI_U8 ipaddr[16];
    MI_U8 macaddr[18];
    MI_U64 connectedtime;
} MI_WLAN_Status_host_t;

typedef struct MI_WLAN_Status_ap_s
{
    MI_WLAN_Status_host_t astHosts[MI_WLAN_MAX_HOSTS];
    MI_U16 u16HostNum;
} MI_WLAN_Status_ap_t;

typedef union MI_WLAN_Status_s
{
    MI_WLAN_Status_sta_t stStaStatus;
    MI_WLAN_Status_ap_t stApStatus;
} MI_WLAN_Status_t;

#endif
