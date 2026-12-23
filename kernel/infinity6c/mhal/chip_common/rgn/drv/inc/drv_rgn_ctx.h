#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_CTX_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_RGN_CTX_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../../hal/common/hal_rgn_st.h"
#include "../pub/mhal_rgn_datatype.h"
#include <linux/types.h>

typedef enum
{
    E_DRV_RGN_CTX_TYPE_GOP = 0,
    E_DRV_RGN_CTX_TYPE_COVER = 1,
    E_DRV_RGN_CTX_TYPE_MAX = 2,
} DrvRgnCtxType_e;

typedef struct
{
    MhalRgnWindowConfig_t stWinCfg;
    MhalRgnGopPixelFormat_e enPixelFormat;
    u8 bEn;
    u32 u32GwinBaseAddr;
    u32 u32Stride;
    u16 u16XOffset;
    u64 u64PhyAddr;
    MhalRgnGopGwinAlphaType_e enAlphaType;
    u8 u8ConstAlphaVal;
    u8 au8Argb1555AlphaVal[2];
} DrvRgnCtxGopGwinContain_t;

typedef struct
{
    MhalRgnGopType_e enType;
    u32 u32CtxId;
    s32 s32GopId;
    s32 s32DevId;
    u32 u32GopRegBase;
    u32 u32OsdRegBase;
    u32 u32DmaThrd;
    HalRgnGopWrRegType_e enWrRegType;
    MhalRgnGopOutFmtType_e enOutputFmt;
    MhalRgnWindowConfig_t stStretchSrcWinCfg;
    MhalRgnWindowConfig_t stStretchDestWinCfg;
    u8 bColorKeyEn;
    u8 u8ColorKeyR;
    u8 u8ColorKeyG;
    u8 u8ColorKeyB;
    MhalRgnGopEncMode_e enEncMode;
    u8 u8GwinNum;
    u8 u8GwinEnCnt;
    DrvRgnCtxGopGwinContain_t *pstGwinContain;
    u8 bSwReset;
} DrvRgnCtxGopContain_t;

typedef struct
{
    u32 u32CoverWinRegBase;
    u32 u32Color;
    MhalRgnWindowConfig_t stWinCfg;
    u8 bEn;
} DrvRgnCtxCoverWinContain_t;

typedef struct
{
    u32 u32CtxId;
    s32 s32CoverId;
    u32 u32CoverRegBase;
    u8 u8WinNum;
    DrvRgnCtxCoverWinContain_t *pstWinContain;
} DrvRgnCtxCoverContain_t;

typedef struct
{
    u8 abUsed[7];
    DrvRgnCtxGopContain_t astContain[7];
} DrvRgnCtxGopConfig_t;

typedef struct
{
    u8 abUsed[4];
    DrvRgnCtxCoverContain_t astContain[4];
} DrvRgnCtxCoverConfig_t;

typedef struct
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    void *pvCmdqBuf;
    HalRgnCmdqModeType_e enCmdqMode;
    u32 u32CmdqCnt;
} DrvRgnCtxCmdqContain_t;

typedef struct
{
    DrvRgnCtxType_e enType;
    u32 u32Idx;
    void *pstCtxContainCfg;
    DrvRgnCtxCmdqContain_t stCmdqContain;
} DrvRgnCtxConfig_t;

typedef struct
{
    DrvRgnCtxType_e enType;
    u32 u32Idx;
} DrvRgnCtxAllocConfig_t;

u8 DrvRgnCtxInit(void);

u8 DrvRgnCtxAllocate(DrvRgnCtxAllocConfig_t *ptAllocCfg, DrvRgnCtxConfig_t **ppstRgnCtxCfg);

u8 DrvRgnCtxFree(DrvRgnCtxConfig_t *pstRgnCtxCfg);

#endif
