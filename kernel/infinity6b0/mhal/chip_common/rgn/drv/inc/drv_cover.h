#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_COVER_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_DRV_COVER_H_


typedef enum
{
    E_DRV_ISPSC0_COVER = 0,
    E_DRV_ISPSC1_COVER = 1,
    E_DRV_ISPSC2_COVER = 2,
    E_DRV_ISPSC3_COVER = 3,
    E_DRV_DIP_COVER = 4,
    E_DRV_COVER_ID_NUM = 5,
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
    short unsigned int u16X;
    short unsigned int u16Y;
    short unsigned int u16Width;
    short unsigned int u16Height;
} DrvCoverWindowConfig_t;

typedef struct
{
    unsigned char u8R;
    unsigned char u8G;
    unsigned char u8B;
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

#endif
