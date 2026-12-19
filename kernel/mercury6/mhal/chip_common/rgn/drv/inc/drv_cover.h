#ifndef _CHIP_COMMON_RGN_DRV_INC_DRV_COVER_H_
#define _CHIP_COMMON_RGN_DRV_INC_DRV_COVER_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_DRV_ISPSC0_COVER = 0,
    E_DRV_ISPSC1_COVER = 1,
    E_DRV_ISPSC2_COVER = 2,
    E_DRV_ISPSC3_COVER = 3,
    E_DRV_DIP_COVER = 4,
    E_DRV_ISPSC4_COVER = 5,
    E_DRV_ISPSC5_COVER = 6,
    E_DRV_COVER_ID_NUM = 7,
} DrvCoverIdType_e;

typedef enum
{
    E_DRV_COVER_CMDQ_VPE_ID_0 = 0,
    E_DRV_COVER_CMDQ_DIVP_ID_1 = 1,
    E_DRV_COVER_CMDQ_ID_NUM = 2,
} DrvCoverCmdqIdType_e;

typedef enum
{
    E_DRV_COVER_WIN_ID_0 = 0,
    E_DRV_COVER_WIN_ID_1 = 1,
    E_DRV_COVER_WIN_ID_2 = 2,
    E_DRV_COVER_WIN_ID_3 = 3,
    E_DRV_COVER_WIN_ID_NUM = 4,
} DrvCoverWinIdType_e;

typedef struct
{
    u16 u16X;
    u16 u16Y;
    u16 u16Width;
    u16 u16Height;
} DrvCoverWindowConfig_t;

typedef struct
{
    u8 u8R;
    u8 u8G;
    u8 u8B;
} DrvCoverColorConfig_t;

typedef struct
{
    unsigned char bBwinEn;
    DrvCoverWindowConfig_t tWinSet;
    DrvCoverColorConfig_t tWinColorSet;
} _DrvCoverWinLocalSettingsConfig_t;

typedef struct
{
    unsigned char bDbEn;
    _DrvCoverWinLocalSettingsConfig_t tCoverWinsSet[4];
} _DrvCoverLocalSettingsConfig_t;

unsigned char DrvCoverRgnInit(void);

unsigned char DrvCoverSetWinSize(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverWindowConfig_t *ptWinCfg);

unsigned char DrvCoverSetColor(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, DrvCoverColorConfig_t *ptColorCfg);

unsigned char DrvCoverSetEnableWin(DrvCoverIdType_e eCoverId, DrvCoverWinIdType_e eWinId, unsigned char bEn);

unsigned char DrvCoverCheckAvailable(DrvCoverIdType_e eCoverId);

#endif
