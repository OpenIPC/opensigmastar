#include <linux/module.h>
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../inc/drv_vif.h"
#include "../../inc/vif_log.h"
#include "../../../hal/mercury6/pub/hal_vif.h"

EXPORT_SYMBOL(DrvVif_DoVifFrameEndCb);
EXPORT_SYMBOL(DrvVifGetRtHdrBufHandle);
EXPORT_SYMBOL(DrvVif_EnableInterrupt);
EXPORT_SYMBOL(DrvVif_InputMask);
EXPORT_SYMBOL(DrvVif_GetDev2SNRPadID);
EXPORT_SYMBOL(DrvVif_ChnID2DevID);
EXPORT_SYMBOL(DrvVif_ChnID2PhyChn);
EXPORT_SYMBOL(DrvVif_GetDevIDBySNRPadID);
EXPORT_SYMBOL(DrvVif_SNRPad2GroupID);
EXPORT_SYMBOL(DrvVif_Dev2ChnID);
EXPORT_SYMBOL(DrvVif_SetMclk);
EXPORT_SYMBOL(DrvVif_QueryMCLK);
EXPORT_SYMBOL(DrvVif_SensorReset);
EXPORT_SYMBOL(DrvVif_SensorPdwn);
EXPORT_SYMBOL(DrvVif_GetSensorFrmCnt64);
EXPORT_SYMBOL(DrvVif_SetUseDefaultPadMap);
EXPORT_SYMBOL(DrvVif_SetDev2SNRPadMap);
EXPORT_SYMBOL(DrvVif_SetIOPad);
EXPORT_SYMBOL(DrvVif_IsUseDefaultPadMap);
EXPORT_SYMBOL(DrvVif_InputMaskFrameSync);
EXPORT_SYMBOL(DrvVif_CheckMaskStatus);
EXPORT_SYMBOL(DrvVif_CheckInputMask);
EXPORT_SYMBOL(DrvVif_TriggerMaskChange);
EXPORT_SYMBOL(DrvVif_IntGet);
EXPORT_SYMBOL(DrvVif_GetSensorInputFmt);
EXPORT_SYMBOL(DrvVif_GetWdmaInputFmt);
EXPORT_SYMBOL(DrvVif_GetVifChnByPipe);
EXPORT_SYMBOL(DrvVif_GetStreamMask);
EXPORT_SYMBOL(DrvVif_Dev2GroupID);
EXPORT_SYMBOL(DrvVif_Group2DevID);
EXPORT_SYMBOL(DrvVif_GetHdrMode);
EXPORT_SYMBOL(DrvVif_ResetTotalFrameCount);
EXPORT_SYMBOL(DrvVif_GetTotalFrameCount);
EXPORT_SYMBOL(DrvVif_GetPhyChnStatus);
EXPORT_SYMBOL(HalVif_DevID2GroupID);
EXPORT_SYMBOL(HalVif_GetInfo);
EXPORT_SYMBOL(VIFPipeDbgSetEn);
