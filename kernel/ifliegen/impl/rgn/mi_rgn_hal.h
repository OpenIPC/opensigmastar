#ifndef _MI_RGN_HAL_H_
#define _MI_RGN_HAL_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MHAL_RGN_CmdBuf_s MHAL_RGN_CmdBuf_t;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_HAL_DevCntData_s MI_RGN_HAL_DevCntData_t;
typedef struct MI_RGN_HAL_FrontBufInfo_s MI_RGN_HAL_FrontBufInfo_t;
typedef struct MI_RGN_HAL_GwinInfo_s MI_RGN_HAL_GwinInfo_t;
typedef struct MI_RGN_HAL_YUVPaletteEntry_s MI_RGN_HAL_YUVPaletteEntry_t;
typedef struct MI_RGN_OsdAlphaAttr_s MI_RGN_OsdAlphaAttr_t;
typedef struct MI_RGN_Point_s MI_RGN_Point_t;
typedef struct MI_RGN_Size_s MI_RGN_Size_t;
typedef struct mi_rgn_BufInfo_s mi_rgn_BufInfo_t;
typedef struct mi_rgn_BufInitParam_s mi_rgn_BufInitParam_t;
typedef struct mi_rgn_ProcessCmdInfo_s mi_rgn_ProcessCmdInfo_t;

#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "rgn_macros.h"

static inline void _MI_RGN_HAL_BufFmtBitsPerPixel(MI_U32 *pu32Bits, MS_U32 pixels, mi_rgn_BufFmt_e fmt)
{
    switch (fmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
        case E_MI_RGN_BUF_FMT_ARGB4444:
        case E_MI_RGN_BUF_FMT_RGB565:
            *pu32Bits = pixels * 16;
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
            *pu32Bits = pixels * 2;
            break;
        case E_MI_RGN_BUF_FMT_4BPP:
            *pu32Bits = pixels * 4;
            break;
        case E_MI_RGN_BUF_FMT_8BPP:
            *pu32Bits = pixels * 8;
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            *pu32Bits = pixels * 32;
            break;
        default:
            *pu32Bits = 0;
            MI_SYS_PROC_BugOn(98);
            break;
    }
}

static inline void _MI_RGN_HAL_MapBufFormatToPixelFormat(MI_RGN_PixelFormat_e *pePixelFmt, mi_rgn_BufFmt_e fmt)
{
    switch (fmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_ARGB1555;
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_ARGB4444;
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_I2;
            break;
        case E_MI_RGN_BUF_FMT_4BPP:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_I4;
            break;
        case E_MI_RGN_BUF_FMT_8BPP:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_I8;
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_RGB565;
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_ARGB8888;
            break;
        default:
            *pePixelFmt = E_MI_RGN_PIXEL_FORMAT_MAX;
            break;
    }
}

static inline void _MI_RGN_HAL_MapBuffmtToMhal(MHAL_RGN_GopPixelFormat_e *peMhal, mi_rgn_BufFmt_e fmt)
{
    switch (fmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_I2;
            break;
        case E_MI_RGN_BUF_FMT_4BPP:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_I4;
            break;
        case E_MI_RGN_BUF_FMT_8BPP:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_I8;
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_RGB565;
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;
            break;
        default:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_MAX;
            break;
    }
}

static inline void _MI_RGN_HAL_MapPixformatToMhal(MHAL_RGN_GopPixelFormat_e *peMhal, MI_RGN_PixelFormat_e mi)
{
    switch (mi)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I2:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_I2;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_I4;
            break;
        case E_MI_RGN_PIXEL_FORMAT_I8:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_I8;
            break;
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_RGB565;
            break;
        case E_MI_RGN_PIXEL_FORMAT_ARGB8888:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;
            break;
        default:
            *peMhal = E_MHAL_GOP_PIXEL_FORMAT_MAX;
            break;
    }
}

static void _MI_RGN_HAL_MapGoptypeToMhal(MHAL_RGN_TargetType_e *peMhal, mi_rgn_ProcessSourceType_e mi)
{
    switch (mi)
    {
        case E_MI_RGN_SRC_TYPE_SCL:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_SCL;
            break;
        case E_MI_RGN_SRC_TYPE_DISP_UI:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_DISP_UI;
            break;
        case E_MI_RGN_SRC_TYPE_DISP_CUSR_0:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;
            break;
        case E_MI_RGN_SRC_TYPE_DISP_CUSR_1:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1;
            break;
        case E_MI_RGN_SRC_TYPE_VENC:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_VENC;
            break;
        case E_MI_RGN_SRC_TYPE_JPE:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_JPE;
            break;
        case E_MI_RGN_SRC_TYPE_SCL_ISP0:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_SCL_ISP;
            break;
        case E_MI_RGN_SRC_TYPE_SCL_RDMA0:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_SCL_RDMA;
            break;
        case E_MI_RGN_SRC_TYPE_SCL_VDEC:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_SCL_VEDC;
            break;
        case E_MI_RGN_SRC_TYPE_SCL_DISP:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_SCL_DISP;
            break;
        default:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_MAX;
            break;
    }
}

static inline void _MI_RGN_HAL_MapMosaicBlockSizeToMhal(MHAL_RGN_MffBlockSize_e *peMhal, MI_RGN_BlockSize_e mi)
{
    switch (mi)
    {
        case E_MI_RGN_BLOCK_SIZE_4:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_4;
            break;
        case E_MI_RGN_BLOCK_SIZE_8:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_8;
            break;
        case E_MI_RGN_BLOCK_SIZE_16:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_16;
            break;
        case E_MI_RGN_BLOCK_SIZE_32:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_32;
            break;
        case E_MI_RGN_BLOCK_SIZE_64:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_64;
            break;
        case E_MI_RGN_BLOCK_SIZE_128:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_128;
            break;
        case E_MI_RGN_BLOCK_SIZE_256:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_256;
            break;
        default:
            *peMhal = E_MHAL_RGN_MFF_BLOCK_SIZE_MAX;
            break;
    }
}

static inline void _MI_RGN_HAL_MapModToMhal(MHAL_RGN_TargetType_e *peMhal, MI_RGN_ChnPort_t stChnPort)
{
    switch (stChnPort.eModId)
    {
        case E_MI_MODULE_ID_SCL:
            *peMhal = stChnPort.bInputPort ? E_MHAL_RGN_TARGET_TYPE_SCL_RDMA : E_MHAL_RGN_TARGET_TYPE_SCL;
            break;
        case E_MI_MODULE_ID_VENC:
            *peMhal = stChnPort.s32DevId > 7 ? E_MHAL_RGN_TARGET_TYPE_JPE : E_MHAL_RGN_TARGET_TYPE_VENC;
            break;
        case E_MI_MODULE_ID_DISP:
            *peMhal = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;
            break;
        default:
            DBG_ERR(373, "Err format!!\n");
            *peMhal = E_MHAL_RGN_TARGET_TYPE_MAX;
            break;
    }
}

struct MI_RGN_HAL_YUVPaletteEntry_s
{
    MI_U16 u16RefCnt;
    MHAL_RGN_YUVPaletteEntry_t stEntry;
};

typedef struct MI_RGN_HAL_YUVPaletteEntry_s MI_RGN_HAL_YUVPaletteEntry_t;

struct MI_RGN_HAL_DevCntData_s
{
    MI_U16 u16CurCnt;
    MI_U16 u16PolyCnt;
    MI_U16 u16MaxCnt;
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

extern MHAL_RGN_ChipCapOps_t g_stMhalChipCapOps;
extern MI_U32 g_u32ColorKeyMask;
extern MI_BOOL g_bSupportOsdBlending;

MI_S32 MI_RGN_HAL_IncColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color);

MI_S32 MI_RGN_HAL_DecColorRef(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color);

MI_U8 MI_RGN_HAL_GetColorIndex(void *pPalette, MI_U8 u8PaletteNum, MI_U32 u32Color);

MI_S32 MI_RGN_HAL_CalOsdBufInitPara(mi_rgn_BufInitParam_t *pstInitParam, MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize);

MI_S32 MI_RGN_HAL_Active(void *pHalIns);

MI_S32 MI_RGN_HAL_Deactive(void *pHalIns);

MI_S32 MI_RGN_HAL_SetResolution(MI_RGN_Size_t *pstScreenSize, void *pHalIns);

MI_S32 MI_RGN_HAL_Reset(void *pHalIns);

MI_S32 MI_RGN_HAL_Process(MHAL_CMDQ_CmdqInterface_t *pstCmdqIntf, MHAL_RGN_CmdBuf_t *pstCmdBuf, void *pHalIns);

MI_S32 MI_RGN_HAL_ConfigGopGwin(MI_U32 u32GwinId, MI_RGN_HAL_GwinInfo_t *pstGwinInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_DisableGopGwin(MI_U32 u32GwinIdStart, MI_U32 u32GwinCnt, void *pHalIns);

MI_S32 MI_RGN_HAL_GopSetPalette(void *pPalette, MI_U32 u32Num, void *pHalIns);

MI_S32 MI_RGN_HAL_SetGopColorKey(mi_rgn_BufFmt_e eFmt, MS_BOOL bEn, MS_U32 u32ColorKeyVal, void *pGopHalIns);

MI_S32 MI_RGN_HAL_SetGopEncMode(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_SetGopBaseWin(MI_RGN_Size_t *pstScreenSize, void *pHalIns);

MI_S32 MI_RGN_HAL_ConfigMffWin(MHAL_RGN_MffWindowConfig_t *pstWinInfo, void *pHalIns);

MI_S32 MI_RGN_HAL_DisableMffWin(MI_U16 u16WinIdStart, MI_U16 u16WinCnt, MI_U8 u8GroupId, void *pHalIns);

MI_S32 MI_RGN_HAL_DisableMff(MI_U8 u8GroupNum, void *pHalIns);

MI_S32 MI_RGN_HAL_SetMffInputResolution(MI_RGN_Size_t *pstInputSize, void *pHalIns);

MI_S32 MI_RGN_HAL_SetMffPalette(MI_RGN_HAL_YUVPaletteEntry_t *pstYUVPalette, MI_U16 u16Num, MI_U8 u8GroupId, void *pHalIns);

MI_BOOL MI_RGN_HAL_CheckInstanceExist(MHAL_RGN_TargetType_e eMhalTargetType, MHAL_RGN_DevType_e eMhalDevType);

MI_BOOL MI_RGN_HAL_CheckAnyInstanceExist(mi_rgn_ProcessSourceType_e eType);

MI_S32 MI_RGN_HAL_GetStrongInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns);

MI_S32 MI_RGN_HAL_GetWeakInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType, void **ppIns);

MI_S32 MI_RGN_HAL_WeakenInstance(mi_rgn_ProcessSourceType_e eProcessSrcType, MI_U32 u32Id, MHAL_RGN_DevType_e eMhalDevType);

MI_S32 MI_RGN_HAL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id);

MI_S32 MI_RGN_HAL_Resume(mi_rgn_ProcessSourceType_e enType, MI_U32 u32Id);

MI_S32 MI_RGN_HAL_SetEnv(void);

void MI_RGN_HAL_Rmmod(void);

#endif
