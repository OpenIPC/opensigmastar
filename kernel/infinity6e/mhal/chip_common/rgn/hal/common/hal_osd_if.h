#ifndef _CHIP_COMMON_RGN_HAL_COMMON_HAL_OSD_IF_H_
#define _CHIP_COMMON_RGN_HAL_COMMON_HAL_OSD_IF_H_

#include "../infinity6e/inc/hal_osd.h"
#include "cam_os_wrapper.h"

typedef enum
{
    E_HAL_QUERY_OSD_OK = 0,
    E_HAL_QUERY_OSD_CFGERR = 1,
    E_HAL_QUERY_OSD_SIZEERR = 2,
    E_HAL_QUERY_OSD_NOTSUPPORT = 3,
    E_HAL_QUERY_OSD_NOTBIND = 4,
    E_HAL_QUERY_OSD_NONEED = 5,
} HalOsdQueryRet_e;

typedef enum
{
    E_HAL_QUERY_OSD_CI_EN = 0,
    E_HAL_QUERY_OSD_CI_PARAM_CHECK = 1,
    E_HAL_QUERY_OSD_CI_PARAM = 2,
    E_HAL_QUERY_OSD_CI_UPDATE = 3,
    E_HAL_QUERY_OSD_CI_WRITEDATA = 4,
    E_HAL_QUERY_OSD_CI_READDATA = 5,
    E_HAL_QUERY_OSD_MAX = 6,
} HalOsdQueryFunction_e;

typedef struct
{
    HalOsdQueryFunction_e enQF;
    HalOsdIdType_e eOsdId;
    void *pCfg;
    u32 u32CfgSize;
} HalOsdQueryInputConfig_t;

typedef struct
{
    HalOsdQueryRet_e enQueryRet;
    void (*pfForSet)(HalOsdIdType_e, void *);
    void *pPatch;
    void (*pfForPatch)(HalOsdIdType_e, void *);
} HalOsdQueryOutputConfig_t;

typedef struct
{
    HalOsdQueryInputConfig_t stInQ;
    HalOsdQueryOutputConfig_t stOutQ;
} HalOsdQueryFuncConfig_t;

typedef struct
{
    u16 addr;
    u32 wdata;
    u32 *rdata;
} HalOsdColorInvRWConfig_t;

typedef struct
{
    u16 u16Th1;
    u16 u16Th2;
    u16 u16Th3;
    u16 u16X;
    u16 u16Y;
    u16 u16W;
    u16 u16H;
    u16 u16BlkNumX;
    u16 u16BlkNumY;
    HalOsdColorInvWindowIdType_e enCiWin;
} HalOsdColorInvParamConfig_t;

void HalOsdInit(void);

unsigned char HalOsdQuery(void *pQF);

unsigned char HalOsdTransId(const char *p8Str, HalOsdIdType_e *pHalId);

void HalOsdSetOsdBypassForScEnable(HalOsdIdType_e eOsdId, unsigned char bEn);

void HalOsdSetOsdEnable(HalOsdIdType_e eOsdId, unsigned char bEn);

unsigned char HalOsdSetBindGop(u32 u32GopOsdFlag);

#endif
