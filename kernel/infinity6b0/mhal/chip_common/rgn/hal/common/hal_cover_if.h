#ifndef _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_COVER_IF_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_COVER_IF_H_

#include "../infinity6b0/inc/hal_cover.h"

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
    unsigned int u32CfgSize;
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
    short unsigned int u16X;
    short unsigned int u16Y;
    short unsigned int u16Width;
    short unsigned int u16Height;
} HalCoverWindowType_t;

typedef struct
{
    unsigned char u8R;
    unsigned char u8G;
    unsigned char u8B;
} HalCoverColorType_t;

void HalCoverInit(void);

void HalCoverSetWindowSize(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverWindowType_t *ptWinCfg);

void HalCoverSetColor(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, HalCoverColorType_t *ptType);

void HalCoverSetEnableWin(HalCoverIdType_e eCoverId, HalCoverWinIdType_e eWinId, unsigned char bEn);

unsigned char HalCoverTransHalId(const char *p8Str, HalCoverIdType_e *pCoverId);

#endif
