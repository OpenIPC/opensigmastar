#ifndef _CHIP_COMMON_RGN_HAL_COMMON_HAL_RGN_IF_H_
#define _CHIP_COMMON_RGN_HAL_COMMON_HAL_RGN_IF_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../infinity6e/inc/hal_rgn_common.h"
#include "cam_os_wrapper.h"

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
    u32 u32CfgSize;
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

void HalRgnWrite2Byte(u32 u32Reg, u16 u16Val, HalRgnCmdqIdType_e eCmdqId);

void HalRgnWrite2ByteMsk(u32 u32Reg, u16 u16Val, u16 u16Mask, HalRgnCmdqIdType_e eCmdqId);

u16 HalRgnRead2Byte(u32 u32Reg);

unsigned char HalRgnCheckBindRation(HalRgnOsdFlag_e *enFlag);

void HalRgnUpdateReg(void);

void HalRgnInit(void);

void HalRgnDeinit(void);

unsigned char HalRgnTransCmdqId(const char *p8Str, HalRgnCmdqIdType_e *pHalCmdqId);

#endif
