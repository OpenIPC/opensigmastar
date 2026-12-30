#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_OSD_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_OSD_H_


typedef enum
{
    E_DRV_OSD_PORT0 = 0,
    E_DRV_OSD_PORT1 = 1,
    E_DRV_OSD_PORT2 = 2,
    E_DRV_OSD_PORT3 = 3,
    E_DRV_OSD_DIP = 4,
    E_DRV_OSD_LDC = 5,
    E_DRV_OSD_ID_MAX = 6,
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
    short unsigned int u16Th1;
    short unsigned int u16Th2;
    short unsigned int u16Th3;
    short unsigned int u16X;
    short unsigned int u16Y;
    short unsigned int u16W;
    short unsigned int u16H;
    short unsigned int u16BlkNumX;
    short unsigned int u16BlkNumY;
} DrvOsdColorInvParamConfig_t;

typedef struct
{
    unsigned char bOsdEn;
    unsigned char bBypassEn;
    unsigned char bColorInv;
    DrvOsdColorInvParamConfig_t stColorInvCfg[8];
} _DrvOsdLocalSettingsConfig_t;

unsigned char DrvOsdSetEnable(DrvOsdId_e eOsdId, unsigned char bEn);

unsigned char DrvOsdSetBindGop(unsigned int u32GopOsdFlag);

unsigned char DrvOsdInit(void);

unsigned char DrvOsdSetColorInverseEn(DrvOsdId_e eOsdId, unsigned char bEn);

unsigned char DrvOsdSetColorInverseParam(DrvOsdId_e eOsdId, DrvOsdColorInvWindowIdType_e eAeId, DrvOsdColorInvParamConfig_t *ptColInvCfg);

unsigned char DrvOsdSetColorInverseUpdate(DrvOsdId_e eOsdId);

unsigned char DrvOsdWriteColorInverseData(DrvOsdId_e eOsdId, short unsigned int addr, unsigned int wdata);

unsigned char DrvOsdReadColorInverseData(DrvOsdId_e eOsdId, short unsigned int addr, unsigned int *rdata);

#endif
