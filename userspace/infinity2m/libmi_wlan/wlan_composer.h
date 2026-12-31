#ifndef _WLAN_COMPOSER_H_
#define _WLAN_COMPOSER_H_

#define WLAN_MSG(color, level, line, ...)                                           \
    do                                                                              \
    {                                                                               \
        printf("\033[" color "m[WLAN_" level "]:%s[%d]: ", __FUNCTION__, line);     \
        printf(__VA_ARGS__);                                                        \
        printf("\033[0m");                                                          \
    } while (0)

#define WLAN_ERR(line, ...) WLAN_MSG("0;31", "ERR", line, __VA_ARGS__)
#define WLAN_WRN(line, ...) WLAN_MSG("1;33", "WRN", line, __VA_ARGS__)

#define WLAN_CHECK_NULL(line, ptr)                                                  \
    do                                                                              \
    {                                                                               \
        if ((ptr) == NULL)                                                          \
        {                                                                           \
            WLAN_ERR(line, "%s %d " #ptr " = null\n", __FUNCTION__, line);          \
            return MI_WLAN_ERR_NULL_PTR;                                            \
        }                                                                           \
    } while (0)

typedef enum
{
    E_WLAN_CMD_INIT,
    E_WLAN_CMD_OPEN,
    E_WLAN_CMD_CLOSE,
    E_WLAN_CMD_DEINIT,
    E_WLAN_CMD_SCAN,
    E_WLAN_CMD_CONNECT,
    E_WLAN_CMD_CONNECT_addNetWork,
    E_WLAN_CMD_DISCONNECT,
    E_WLAN_CMD_STATUS,
    E_WLAN_CMD_VERSION,
    E_WLAN_CMD_CHANNEL,
    E_WLAN_CMD_NUM,
} E_WLAN_CMD;

/* the last argument of the calls with a variable number of them */
extern const int *pVarFence;

#include "wlan_resolver.h"

typedef enum
{
    E_WLAN_COMPOSE_FLAG_NONE,
    E_WLAN_COMPOSE_FLAG_WEP,
    E_WLAN_COMPOSE_FLAG_WPA,
    E_WLAN_COMPOSE_FLAG_INFRA = 0x100,
    E_WLAN_COMPOSE_FLAG_AP = 0x200,
    E_WLAN_COMPOSE_FLAG_CONNECTION_EXIST = 0x10000,
    E_WLAN_COMPOSE_FLAG_CONNECTION_NEW = 0x20000,
} E_WLAN_COMPOSE_FLAG;

typedef struct WiFi_Json_s
{
    cJSON *selfie;
    cJSON *init;
    cJSON *deinit;
    cJSON *universal;
    cJSON *individual;
} WiFi_Json_t;

typedef struct Wlan_Json_s
{
    cJSON *selfie;
    WiFi_Json_t wifi;
} Wlan_Json_t;

typedef struct Wlan_Composer_Meta_s
{
    WiFi_Json_t *pstWifi;
} Wlan_Composer_Meta_t;

typedef MI_S32 (*COMPOSER_INIT)(Wlan_Json_Meta_t *, Wlan_Composer_Meta_t *);

typedef MI_S32 (*COMPOSER_COMPOSE)(E_WLAN_CMD, MI_U8 *, ...);

typedef MI_S32 (*COMPOSER_DEINIT)(void);

typedef struct Wlan_Composer_Ops_s
{
    COMPOSER_INIT Init;
    COMPOSER_COMPOSE Compose;
    COMPOSER_DEINIT DeInit;
} Wlan_Composer_Ops_t;

typedef struct Wlan_Cmd_Composer_s
{
    Wlan_Composer_Meta_t stMeta;
    Wlan_Composer_Ops_t stOps;
} Wlan_Composer_t;

void InitComposer(Wlan_Composer_t *pstComposer);
MI_S32 compose(E_WLAN_CMD eCmd, char *pCmd, E_WLAN_COMPOSE_FLAG eFlg, WiFi_Json_t *pstWiFi,
    void **paArgList, MI_U8 u8Argc);

#endif
