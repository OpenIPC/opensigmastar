#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "../../inc/linux/rgn_debug.h"
#include "../../../hal/common/hal_rgn_if.h"
#include "../../inc/drv_rgn_common.h"
#include "../../pub/mhal_rgn.h"

EXPORT_SYMBOL(MHAL_RGN_SetupCmdQ);
EXPORT_SYMBOL(MHAL_RGN_CoverInit);
EXPORT_SYMBOL(MHAL_RGN_CoverDeinit);
EXPORT_SYMBOL(MHAL_RGN_CoverSetColor);
EXPORT_SYMBOL(MHAL_RGN_CoverSetWindow);
EXPORT_SYMBOL(MHAL_RGN_CoverEnable);
EXPORT_SYMBOL(MHAL_RGN_CoverDisable);
EXPORT_SYMBOL(MHAL_RGN_GopInit);
EXPORT_SYMBOL(MHAL_RGN_GopDeinit);
EXPORT_SYMBOL(MHAL_RGN_SetGopBindOsd);
EXPORT_SYMBOL(MHAL_RGN_GetGopBindOsd);
EXPORT_SYMBOL(MHAL_RGN_GopSetPalette);
EXPORT_SYMBOL(MHAL_RGN_GopGwinSetBufferXoffset);
EXPORT_SYMBOL(MHAL_RGN_GopSetBaseWindow);
EXPORT_SYMBOL(MHAL_RGN_GopGwinSetPixelFormat);
EXPORT_SYMBOL(MHAL_RGN_GopGwinSetWindow);
EXPORT_SYMBOL(MHAL_RGN_GopGwinSetBuffer);
EXPORT_SYMBOL(MHAL_RGN_GopGwinEnable);
EXPORT_SYMBOL(MHAL_RGN_GopGwinDisable);
EXPORT_SYMBOL(MHAL_RGN_GopSetColorkey);
EXPORT_SYMBOL(MHAL_RGN_GopSetAlphaType);
EXPORT_SYMBOL(MHAL_RGN_GopSetArgb1555AlphaVal);
EXPORT_SYMBOL(MHAL_RGN_GopSetColorInverseEnable);
EXPORT_SYMBOL(MHAL_RGN_GopSetColorInverseParam);
EXPORT_SYMBOL(MHAL_RGN_GopSetColorInverseUpdate);
EXPORT_SYMBOL(MHAL_RGN_GopWriteColorInverseData);
EXPORT_SYMBOL(MHAL_RGN_GopReadColorInverseData);
EXPORT_SYMBOL(MHAL_RGN_GopSetAlphaZeroOpaque);
EXPORT_SYMBOL(MHAL_RGN_GetChipCapability);
EXPORT_SYMBOL(MHAL_RGN_GopSetMirFlip);
EXPORT_SYMBOL(MHAL_RGN_GopSetVideoTimingInfo);
EXPORT_SYMBOL(MHAL_RGN_GopSetCscConfig);
EXPORT_SYMBOL(MHAL_RGN_GopSetOutputFormat);
EXPORT_SYMBOL(HalRgnWrite2Byte);
EXPORT_SYMBOL(HalRgnWrite2ByteMsk);
EXPORT_SYMBOL(HalRgnRead2Byte);
EXPORT_SYMBOL(MHAL_RGN_GopInitByType);
EXPORT_SYMBOL(MHAL_RGN_GopDeinitByType);
EXPORT_SYMBOL(MHAL_RGN_GopCheckAvailable);
EXPORT_SYMBOL(MHAL_RGN_CoverCheckAvailable);
