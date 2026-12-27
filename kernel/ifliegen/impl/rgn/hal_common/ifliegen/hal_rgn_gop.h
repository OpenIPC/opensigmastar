#ifndef _HAL_RGN_GOP_H_
#define _HAL_RGN_GOP_H_

typedef struct HAL_RGN_GOP_Dev_s HAL_RGN_GOP_Dev_t;
typedef struct HAL_RGN_GOP_GwinInfo_s HAL_RGN_GOP_GwinInfo_t;
typedef struct HAL_RGN_GOP_Ops_s HAL_RGN_GOP_Ops_t;
typedef struct MHAL_RGN_ChipCapOps_s MHAL_RGN_ChipCapOps_t;
typedef struct MHAL_RGN_GopDev_s MHAL_RGN_GopDev_t;
typedef struct MHAL_RGN_WindowConfig_s MHAL_RGN_WindowConfig_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal_datatype.h"

struct HAL_RGN_GOP_GwinInfo_s
{
    MS_U32 u32GwinRegBase;
    MS_PHYADDR phyAddr;
    MHAL_RGN_WindowConfig_t stSrcWinCfg;
    MHAL_RGN_WindowConfig_t stDestWinCfg;
    MHAL_RGN_GopPixelFormat_e ePixelFmt;
    MS_U32 u32Stride;
    MS_U16 u16XOffset;
    MHAL_RGN_GopGwinAlphaType_e eAlphaType;
    MS_U8 u8ConstAlphaVal;
    MS_U8 au8Argb1555AlphaVal[2];
    MS_U8 u8PaletteIdx;
    MS_BOOL bEn;
};

typedef struct HAL_RGN_GOP_GwinInfo_s HAL_RGN_GOP_GwinInfo_t;

struct HAL_RGN_GOP_Ops_s
{
    void (*fpSetColorKey)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetDest)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetAlphaInvert)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetOutputFormat)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetBlendMode)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetBaseWindow)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetPalette)(struct HAL_RGN_GOP_Dev_s *, MS_U8);
    void (*fpSetPaletteTbl)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetEncMode)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpSetGwinPaletteIdx)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *);
    void (*fpSetGwinArgb1555Alpha)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *, MHAL_RGN_GopGwinArgb1555AlpahType_e);
    void (*fpSetGwinSrcFmt)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *);
    void (*fpSetGwinSize)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *);
    void (*fpSetGwinBuffer)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *);
    void (*fpSetGwinEnable)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *);
    void (*fpSetGwinAlphaType)(const struct HAL_RGN_GOP_Dev_s *, HAL_RGN_GOP_GwinInfo_t *);
    void (*fpSetOsdEnable)(const struct HAL_RGN_GOP_Dev_s *);
    void (*fpRegReset)(const struct HAL_RGN_GOP_Dev_s *);
    void (*fpRegSync)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpProcess)(struct HAL_RGN_GOP_Dev_s *);
    void (*fpActivate)(const struct HAL_RGN_GOP_Dev_s *);
    void (*fpDeactivate)(const struct HAL_RGN_GOP_Dev_s *);
};

typedef struct HAL_RGN_GOP_Ops_s HAL_RGN_GOP_Ops_t;

struct HAL_RGN_GOP_Dev_s
{
    MHAL_RGN_GopDev_t stGopDev;
    MS_U32 u32GopRegBase;
    MS_U32 u32OsdRegBase;
    MHAL_RGN_GopPaletteEntry_t astPalette[256];
    MHAL_RGN_GopStretchWinConfig_t stBaseWindow;
    MHAL_RGN_GopColorKeyConfig_t stColorKey;
    MHAL_RGN_GopOutputFmtConfig_t stOutputFmtCfg;
    MHAL_RGN_GopEncFormatConfig_t stEncFmtCfg;
    MHAL_RGN_GopBlendConfig_t stBlendCfg;
    MHAL_RGN_GopDestConfig_t stDestCfg;
    MS_U32 u32DmaThrd;
    MHAL_RGN_ResetMode_e eResetMode;
    MS_PHY phyPaleAddr;
    MS_VIRT virtPaleAddr;
    MS_U8 u8GwinNum;
    MS_U8 u8GwinEnCnt;
    MS_BOOL bAlphaZeroOpaque;
    HAL_RGN_GOP_Ops_t stGopOps;
    HAL_RGN_GOP_GwinInfo_t *pastGwinInfo;
};

typedef struct HAL_RGN_GOP_Dev_s HAL_RGN_GOP_Dev_t;

MHAL_RGN_Dev_t *HAL_RGN_GOP_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_GOP_Destory(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_GOP_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps);

#endif
