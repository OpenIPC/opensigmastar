#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_CTX_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_CTX_H_

#include "../../../hal/pub/hal_hdmitx_st.h"
#include "int-ll64.h"
#include <linux/types.h>

typedef struct
{
    bool bInit;
    bool bAvMute;
    bool bVideoOnOff;
    bool bAudioOnOff;
    bool bSignal;
    HalHdmitxStatusFlag_e enStatusFlag;
    HalHdmitxHpdConfig_t stHpdCfg;
    HalHdmitxAnaloDrvCurConfig_t stAnalogDrvCurCfg;
    HalHdmitxAttrConfig_t stAttrCfg;
    HalHdmitxInfoFrameConfig_t stInfoFrameCfg;
} DrvHdmitxCtxHalContain_t;

typedef struct
{
    bool bUsed;
    s32 s32CtxId;
    DrvHdmitxCtxHalContain_t *pstHalCtx;
} DrvHdmitxCtxConfig_t;

typedef struct
{
    s32 s32CtxId;
} DrvHdmitxCtxAllocConfig_t;

bool DrvHdmitxCtxInit(void);

bool DrvHdmitxCtxAllocate(DrvHdmitxCtxAllocConfig_t *pAllocCfg, DrvHdmitxCtxConfig_t **pCtx);

bool DrvHdmitxCtxFree(DrvHdmitxCtxConfig_t *pCtx);

bool DrvHdmitxCtxGet(DrvHdmitxCtxAllocConfig_t *pAllocCfg, DrvHdmitxCtxConfig_t **pCtx);

#endif
