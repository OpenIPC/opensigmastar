#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_IF_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_IF_H_

#include "../../mihdmitx/pub/mhal_hdmitx_datatype.h"
#include "int-ll64.h"
#include <linux/types.h>

MhalHdmitxRet_e DrvHdmitxIfCreateInstance(void **pCtx, u32 u32Id);

MhalHdmitxRet_e DrvHdmitxIfGetInstance(void **pCtx, u32 u32Id);

MhalHdmitxRet_e DrvHdmitxIfDestoryInstance(void *pCtx);

MhalHdmitxRet_e DrvHdmitxIfSetAttrBegin(void *pCtx);

MhalHdmitxRet_e DrvHdmitxIfSetAttr(void *pCtx, MhalHdmitxAttrConfig_t *pstAttrCfg);

MhalHdmitxRet_e DrvHdmitxIfSetAttrEnd(void *pCtx);

MhalHdmitxRet_e DrvHdmitxIfSetMute(void *pCtx, MhalHdmitxMuteConfig_t *pstMuteCfg);

MhalHdmitxRet_e DrvHdmitxIfSetSignal(void *pCtx, MhalHdmitxSignalConfig_t *pstSignalCfg);

MhalHdmitxRet_e DrvHdmitxIfGetSinkInfo(void *pCtx, MhalHdmitxSinkInfoConfig_t *pstSinkInfoCfg);

MhalHdmitxRet_e DrvHdmitxIfSetInfoFrame(void *pCtx, MhalHdmitxInfoFrameConfig_t *pstInfoFrameCfg);

MhalHdmitxRet_e DrvHdmitxIfSetAnalogDrvCur(void *pCtx, MhalHdmitxAnaloDrvCurConfig_t *pstDrvCurCfg);

MhalHdmitxRet_e DrvHdmitxIfSetDebugLevel(void *pCtx, u32 u32DbgLevel);

MhalHdmitxRet_e DrvHdmitxIfSetHpdConfig(void *pCtx, MhalHdmitxHpdConfig_t *pstHpdCfg);

MhalHdmitxRet_e DrvHdmitxIfSetClk(void *pCtx, bool *pbEn, u32 *pu32ClkRate, u32 u32ClkNum);

MhalHdmitxRet_e DrvHdmitxIfGetClk(void *pCtx, bool *pbEn, u32 *pu32ClkRate, u32 u32ClkNum);

#endif
