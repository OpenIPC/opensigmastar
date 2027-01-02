#ifndef _CHIP_COMMON_RGN_HAL_COMMON_HAL_COVER_IF_H_
#define _CHIP_COMMON_RGN_HAL_COMMON_HAL_COVER_IF_H_

#include "../infinity6e/inc/hal_cover.h"
#include "cam_os_wrapper.h"

typedef enum
{
    E_HAL_QUERY_COV_OK = 0,
    E_HAL_QUERY_COV_CFGERR = 1,
    E_HAL_QUERY_COV_SIZEERR = 2,
    E_HAL_QUERY_COV_NOTSUPPORT = 3,
    E_HAL_QUERY_COV_NOTBIND = 4,
    E_HAL_QUERY_COV_NONEED = 5,
} HalCovQueryRet_e;

typedef enum
{
    E_HAL_QUERY_COV_NULL = 0,
    E_HAL_QUERY_COV_MAX = 1,
} HalCovQueryFunction_e;

typedef struct
{
    HalCovQueryFunction_e enQF;
    HalCoverIdType_e eCovId;
    void *pCfg;
    u32 u32CfgSize;
} HalCovQueryInputConfig_t;

typedef struct
{
    HalCovQueryRet_e enQueryRet;
    void (*pfForSet)(HalCoverIdType_e, void *);
    void *pPatch;
    void (*pfForPatch)(HalCoverIdType_e, void *);
} HalCovQueryOutputConfig_t;

typedef struct
{
    HalCovQueryInputConfig_t stInQ;
    HalCovQueryOutputConfig_t stOutQ;
} HalCovQueryFuncConfig_t;

typedef struct
{
    u16 u16X;
    u16 u16Y;
    u16 u16Width;
    u16 u16Height;
} HalCoverWindowType_t;

typedef struct
{
    u8 u8R;
    u8 u8G;
    u8 u8B;
} HalCoverColorType_t;

void HalCoverInit(void);

void HalCoverSetWindowSize(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverWindowType_t *ptWinCfg);

void HalCoverSetColor(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverColorType_t *ptType);

void HalCoverSetEnableWin(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned char bEn);

unsigned char HalCoverTransHalId(const char *p8Str, HalCoverIdType_e *pCoverId);

#endif
