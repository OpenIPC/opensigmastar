#ifndef _CHIP_COMMON_RGN_DRV_INC_RGN_SYSFS_ST_H_
#define _CHIP_COMMON_RGN_DRV_INC_RGN_SYSFS_ST_H_

#include "../../../../include/common/mhal_common.h"
#include "drv_cover.h"
#include "drv_gop.h"
#include "drv_osd.h"

extern MS_U32 geGopIdFromOsd[12];

extern _DrvGopLocalSettingsConfig_t _tGopLocSettings[10];

extern _DrvOsdLocalSettingsConfig_t _tOsdpLocSettings[12];

extern _DrvCoverLocalSettingsConfig_t _tCoverLocSettings[7];

#endif
