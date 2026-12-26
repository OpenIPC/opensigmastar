#ifndef _HAL_RGN_MFF_H_
#define _HAL_RGN_MFF_H_

typedef struct HAL_RGN_MFF_Dev_s HAL_RGN_MFF_Dev_t;
typedef struct HAL_RGN_MFF_WinDev_s HAL_RGN_MFF_WinDev_t;
typedef struct MHAL_RGN_ChipCapOps_s MHAL_RGN_ChipCapOps_t;
typedef struct MHAL_RGN_MffDev_s MHAL_RGN_MffDev_t;
typedef struct MHAL_RGN_ResolutionConfig_s MHAL_RGN_ResolutionConfig_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal_datatype.h"

struct HAL_RGN_MFF_WinDev_s
{
    MS_U32 u32WinNum;
    MS_U32 *pu32WinEnCnt;
    MHAL_RGN_MffWindowConfig_t *pastWin;
};

typedef struct HAL_RGN_MFF_WinDev_s HAL_RGN_MFF_WinDev_t;

struct HAL_RGN_MFF_Dev_s
{
    MHAL_RGN_MffDev_t stMffDev;
    MS_U8 u8GroupNum;
    MS_U32 u32CoverRegBase;
    MS_U32 u32CoverPltBase;
    MS_U32 u32MosaicRegBase;
    MS_U32 u32FrameRegBase;
    MS_U32 u32FramePltBase;
    MS_U16 u16MosaicSramBase;
    MHAL_RGN_ResolutionConfig_t stInputResolution;
    MHAL_RGN_ResolutionConfig_t stResolution;
    MS_BOOL bScalerDownMT;
    MHAL_RGN_MffMapConfig_t stMap;
    MHAL_RGN_MffBlockSize_e eBlockSize;
    MHAL_RGN_BufferConfig_t stWinBuffer;
    MHAL_RGN_YUVPaletteEntry_t *pstCoverPalette;
    MHAL_RGN_YUVPaletteEntry_t *pstFramePalette;
    HAL_RGN_MFF_WinDev_t stCoverWinDev;
    HAL_RGN_MFF_WinDev_t stMosaicWinDev;
    HAL_RGN_MFF_WinDev_t stFrameWinDev;
    MS_U32 au32WinEnCnt[3];
    MHAL_RGN_MffWindowConfig_t *pastWin[3];
    MHAL_RGN_YUVPaletteEntry_t *pastPalette[3];
};

typedef struct HAL_RGN_MFF_Dev_s HAL_RGN_MFF_Dev_t;

MHAL_RGN_Dev_t *HAL_RGN_MFF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr);

void HAL_RGN_MFF_Destory(const MHAL_RGN_Dev_t *pstRgnDev);

MS_S32 HAL_RGN_MFF_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps);

#endif
