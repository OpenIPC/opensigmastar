#ifndef _WLAN_RESOLVER_H_
#define _WLAN_RESOLVER_H_

typedef struct Wlan_Json_Meta_s
{
    cJSON_Hooks jsonHooks;
    FILE *jsonfp;
    cJSON *pRoot;
    char *pFile;
} Wlan_Json_Meta_t;

typedef MI_S32 (*RESOLVER_INIT)(Wlan_Json_Meta_t *, char *);

typedef MI_S32 (*RESOLVER_PARSE)(Wlan_Json_Meta_t *);

typedef MI_S32 (*RESOLVER_DEINIT)(Wlan_Json_Meta_t *);

typedef MI_S32 (*RESOLVER_RESOLVE)(E_WLAN_CMD, MI_U8 *, void *, ...);

typedef struct Wlan_Json_Ops_s
{
    RESOLVER_INIT Init;
    RESOLVER_PARSE Parse;
    RESOLVER_DEINIT DeInit;
    RESOLVER_RESOLVE Resolve;
} Wlan_Json_Ops_t;

typedef struct Wlan_Resolver_s
{
    Wlan_Json_Meta_t stMeta;
    Wlan_Json_Ops_t stOps;
} Wlan_Resolver_t;

void InitResolver(Wlan_Resolver_t *pstResolver);

#endif
