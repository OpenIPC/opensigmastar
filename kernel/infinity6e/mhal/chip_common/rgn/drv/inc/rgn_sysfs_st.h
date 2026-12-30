#ifndef _CHIP_COMMON_RGN_DRV_INC_RGN_SYSFS_ST_H_
#define _CHIP_COMMON_RGN_DRV_INC_RGN_SYSFS_ST_H_

#include "drv_cover.h"
#include "drv_gop.h"
#include "drv_osd.h"

extern long unsigned int geGopIdFromOsd;

extern _DrvGopLocalSettingsConfig_t _tGopLocSettings[3];

extern _DrvOsdLocalSettingsConfig_t _tOsdpLocSettings[5];

extern _DrvCoverLocalSettingsConfig_t _tCoverLocSettings[4];

#endif
