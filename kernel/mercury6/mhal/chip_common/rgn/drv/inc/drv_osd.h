#ifndef _CHIP_COMMON_RGN_DRV_INC_DRV_OSD_H_
#define _CHIP_COMMON_RGN_DRV_INC_DRV_OSD_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_DRV_OSD_PORT0 = 0,
    E_DRV_OSD_PORT1 = 1,
    E_DRV_OSD_PORT2 = 2,
    E_DRV_OSD_PORT3 = 3,
    E_DRV_OSD_DIP = 4,
    E_DRV_OSD_LDC = 5,
    E_DRV_OSD_PORT4 = 6,
    E_DRV_OSD_PORT5 = 7,
    E_DRV_OSD_DISP0_CUR = 8,
    E_DRV_OSD_DISP0_UI = 9,
    E_DRV_OSD_DISP1_CUR = 10,
    E_DRV_OSD_DISP1_UI = 11,
    E_DRV_OSD_ID_MAX = 12,
} DrvOsdId_e;

typedef enum
{
    E_DRV_OSD_AE0 = 0,
    E_DRV_OSD_AE1 = 1,
    E_DRV_OSD_AE2 = 2,
    E_DRV_OSD_AE3 = 3,
    E_DRV_OSD_AE4 = 4,
    E_DRV_OSD_AE5 = 5,
    E_DRV_OSD_AE6 = 6,
    E_DRV_OSD_AE7 = 7,
    E_DRV_OSD_AE_MAX = 8,
} DrvOsdColorInvWindowIdType_e;

typedef struct
{
    u16 u16Th1;
    u16 u16Th2;
    u16 u16Th3;
    u16 u16X;
    u16 u16Y;
    u16 u16W;
    u16 u16H;
    u16 u16BlkNumX;
    u16 u16BlkNumY;
} DrvOsdColorInvParamConfig_t;

typedef struct
{
    unsigned char bOsdEn;
    unsigned char bBypassEn;
    unsigned char bColorInv;
    DrvOsdColorInvParamConfig_t stColorInvCfg[8];
} _DrvOsdLocalSettingsConfig_t;

unsigned char DrvOsdSetEnable(DrvOsdId_e eOsdId, unsigned char bEn);

unsigned char DrvOsdSetBindGop(u32 u32GopOsdFlag);

unsigned char DrvOsdInit(void);

unsigned char DrvOsdSetColorInverseEn(DrvOsdId_e eOsdId, unsigned char bEn);

unsigned char DrvOsdSetColorInverseParam(DrvOsdId_e eOsdId, DrvOsdColorInvWindowIdType_e eAeId, DrvOsdColorInvParamConfig_t *ptColInvCfg);

unsigned char DrvOsdSetColorInverseUpdate(DrvOsdId_e eOsdId);

unsigned char DrvOsdWriteColorInverseData(DrvOsdId_e eOsdId, u16 addr, u32 wdata);

unsigned char DrvOsdReadColorInverseData(DrvOsdId_e eOsdId, u16 addr, u32 *rdata);

#endif
