#ifndef _IMPL_RGN_MI_RGN_HAL_H_
#define _IMPL_RGN_MI_RGN_HAL_H_

#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

struct MI_RGN_HAL_YUVPaletteEntry_s
{
    MI_U32 u32RefCnt;
    MHAL_RGN_YUVPaletteEntry_t stEntry;
};

typedef struct MI_RGN_HAL_YUVPaletteEntry_s MI_RGN_HAL_YUVPaletteEntry_t;

struct MI_RGN_HAL_DevCntData_s
{
    MI_U32 u32CurCnt;
    MI_U32 u32PolyCnt;
    MI_U32 u32MaxCnt;
};

typedef struct MI_RGN_HAL_DevCntData_s MI_RGN_HAL_DevCntData_t;

struct MI_RGN_HAL_FrontBufInfo_s
{
    mi_rgn_BufInfo_t stBufInfo;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow;
    MI_U8 u8PaletteIdx;
    MI_BOOL bBufSetbyFb;
};

typedef struct MI_RGN_HAL_FrontBufInfo_s MI_RGN_HAL_FrontBufInfo_t;

struct MI_RGN_HAL_GwinInfo_s
{
    MI_RGN_HAL_FrontBufInfo_t stFront;
    MI_U8 u8UpdateMultiListCnt;
    MI_U8 u8UpdateOsdCnt;
    MI_BOOL bOff;
};

typedef struct MI_RGN_HAL_GwinInfo_s MI_RGN_HAL_GwinInfo_t;

struct MI_RGN_HAL_Line_s
{
    MI_RGN_Point_t stPointFrom;
    MI_RGN_Point_t stPointTo;
    MI_U32 u32Width;
};

typedef struct MI_RGN_HAL_Line_s MI_RGN_HAL_Line_t;

struct MI_RGN_HAL_MffWinInfo_s
{
    MHAL_RGN_AreaType_e eAreaType;
    union
    {
        MI_RGN_Rect_t stRect;
        MI_RGN_HAL_Line_t stLine;
    };
    union
    {
        MI_U32 u32Color;
        MI_U8 u8ColorIdx;
    };
    MI_RGN_BlockSize_e eBlkSize;
    MI_U32 u32Thickness;
};

typedef struct MI_RGN_HAL_MffWinInfo_s MI_RGN_HAL_MffWinInfo_t;

MI_S32 MI_RGN_HAL_IncColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color);

MI_S32 MI_RGN_HAL_DecColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color);

MI_U8 MI_RGN_HAL_GetColorIndex(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color);

MI_S32 MI_RGN_HAL_CalOsdBufInitPara(mi_rgn_BufInitParam_t *pstInitParam, MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize);

MI_S32 MI_RGN_HAL_Active(void *pHalIns);

MI_S32 MI_RGN_HAL_Deactive(void *pHalIns);

MI_S32 MI_RGN_HAL_SetResolution(MI_RGN_Size_t *pstScreenSize, void *pHalIns);

MI_S32 MI_RGN_HAL_Reset(void *pHalIns);

MI_S32 MI_RGN_HAL_Process(MHAL_CMDQ_CmdqInterface_t *pstCmdqIntf, void *pHalIns);

MI_S32 MI_RGN_HAL_ConfigGopGwin(MI_U32 u32GwinId, MI_RGN_HAL_GwinInfo_t *pstGwinInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_DisableGopGwin(MI_U32 u32GwinIdStart, MI_U32 u32GwinCnt, void *pHalIns);

MI_S32 MI_RGN_HAL_GopSetPalette(void *pPalette, MI_U32 u32Num, void *pHalIns);

MI_S32 MI_RGN_HAL_SetGopColorKey(mi_rgn_BufFmt_e eFmt, MS_BOOL bEn, MS_U32 u32ColorKeyVal, void *pGopHalIns);

MI_S32 MI_RGN_HAL_SetGopEncMode(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_SetGopBaseWin(MI_RGN_Size_t *pstScreenSize, void *pHalIns);

MI_S32 MI_RGN_HAL_ConfigMffCoverWin(MI_U32 u32WinId, MHAL_RGN_TargetType_e eMhalTargetType, MI_U32 u32GroupId, MI_RGN_HAL_MffWinInfo_t *pstWinInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_ConfigMffFrameWin(MI_U32 u32WinId, MHAL_RGN_TargetType_e eMhalTargetType, MI_U32 u32GroupId, MI_RGN_HAL_MffWinInfo_t *pstWinInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_DisableMffWin(MI_U32 u32WinIdStart, MI_U32 u32WinCnt, MI_U32 u32GroupId, void *pHalIns);

MI_S32 MI_RGN_HAL_DisableMff(MHAL_RGN_TargetType_e eMhalTargetType, void *pHalIns);

MI_S32 MI_RGN_HAL_SetMffCmdBuf(MI_PHY phyAddr, MI_VIRT virtAddr, void *pHalIns);

MI_S32 MI_RGN_HAL_SetMffInputResolution(MI_RGN_Size_t *pstInputSize, void *pHalIns);

MI_S32 MI_RGN_HAL_SetMffPalette(MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette, MI_U8 u8Num, MI_U32 u32GroupId, void *pHalIns);

MI_S32 MI_RGN_HAL_SetMffCoverMap(MI_BOOL bEn, MHAL_RGN_MffMapBlockSize_e eBlockSize, MI_PHY phyAddr, void *pHalIns);

MI_BOOL MI_RGN_HAL_CheckInstanceExist(mi_rgn_ProcessSourceType_e eType, MHAL_RGN_DevType_e eMhalDevType);

MI_S32 MI_RGN_HAL_GetStrongInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns);

MI_S32 MI_RGN_HAL_GetWeakInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns);

MI_S32 MI_RGN_HAL_WeakenInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType);

MI_S32 MI_RGN_HAL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id);

MI_S32 MI_RGN_HAL_Resume(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id);

MI_S32 MI_RGN_HAL_SetEnv(void);

void MI_RGN_HAL_Rmmod(void);

#endif
