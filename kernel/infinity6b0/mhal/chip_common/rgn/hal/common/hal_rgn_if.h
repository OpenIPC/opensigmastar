#ifndef _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_RGN_IF_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_COMMON_HAL_RGN_IF_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../infinity6b0/inc/hal_rgn_common.h"

extern long unsigned int geGopOsdFlag;

typedef enum
{
    E_HAL_QUERY_RGN_OK = 0,
    E_HAL_QUERY_RGN_CFGERR = 1,
    E_HAL_QUERY_RGN_SIZEERR = 2,
    E_HAL_QUERY_RGN_NOTSUPPORT = 3,
    E_HAL_QUERY_RGN_NOTBIND = 4,
    E_HAL_QUERY_RGN_NONEED = 5,
} HalRgnQueryRet_e;

typedef enum
{
    E_HAL_QUERY_RGN_NULL = 0,
    E_HAL_QUERY_RGN_MAX = 1,
} HalRgnQueryFunction_e;

typedef struct
{
    HalRgnQueryFunction_e enQF;
    HalRgnOsdFlag_e eRgnId;
    void *pCfg;
    unsigned int u32CfgSize;
} HalRgnQueryInputConfig_t;

typedef struct
{
    HalRgnQueryRet_e enQueryRet;
    void (*pfForSet)(HalRgnOsdFlag_e, void *);
    void *pPatch;
    void (*pfForPatch)(HalRgnOsdFlag_e, void *);
} HalRgnQueryOutputConfig_t;

typedef struct
{
    HalRgnQueryInputConfig_t stInQ;
    HalRgnQueryOutputConfig_t stOutQ;
} HalRgnQueryFuncConfig_t;

void HalRgnInitCmdq(void);

void HalRgnUseCmdq(unsigned char bEn);

void HalRgnSetCmdq(MHAL_CMDQ_CmdqInterface_t *pstCmdq, HalRgnCmdqIdType_e eHalCmdqId);

void HalRgnWrite2Byte(unsigned int u32Reg, short unsigned int u16Val, HalRgnCmdqIdType_e eCmdqId);

void HalRgnWrite2ByteMsk(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, HalRgnCmdqIdType_e eCmdqId);

short unsigned int HalRgnRead2Byte(unsigned int u32Reg);

unsigned char HalRgnCheckBindRation(HalRgnOsdFlag_e *enFlag);

void HalRgnUpdateReg(void);

void HalRgnInit(void);

void HalRgnDeinit(void);

unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId);

#endif
