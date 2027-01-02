#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../inc/drv_rgn_common.h"
#include "../pub/mhal_rgn_datatype.h"
#include "../../hal/common/hal_gop_if.h"
#include "../inc/drv_gop.h"
#include "../../hal/infinity6b0/inc/hal_cover.h"
#include "../inc/drv_cover.h"
#include "../inc/drv_osd.h"
#include "../inc/linux/rgn_debug.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_rgn_os.h"
#include "../../hal/common/hal_rgn_if.h"

MS_BOOL _MHAL_RGN_CoverTransId(MHAL_RGN_CoverType_e eCoverId, DrvCoverIdType_e *pDrvId);
MS_BOOL _MHAL_RGN_CmdqCoverTransId(MHAL_RGN_CmdqType_e eCoverCmdId, DrvCoverCmdqIdType_e *pDrvId);
MS_BOOL _MHAL_RGN_CmdqGopTransId(MHAL_RGN_CmdqType_e eGopCmdId, DrvRgnCmdqIdType_e *pDrvId);
void _MHAL_RGN_SetGopIdFromOsdFlag(void);
MS_BOOL _MHAL_RGN_GopTransId(MHAL_RGN_GopType_e eGopId, DrvGopIdType_e *pDrvId);
inline MS_BOOL _MHAL_RGN_OsdTransId(MHAL_RGN_GopType_e eGopId, DrvOsdId_e *pDrvId);
MS_BOOL _MHAL_RGN_GopTransSrcFmt(MHAL_RGN_GopPixelFormat_e eRgnSrcFmt, DrvGopGwinSrcFmtType_e *pDrvSrcFmt);
MS_S32 MHAL_RGN_SetGopBindOsd(MS_U32 eGopNum);
MS_S32 MHAL_RGN_GetGopBindOsd(MS_U32 *eGopNum);
MS_S32 MHAL_RGN_SetupCmdQ(MHAL_CMDQ_CmdqInterface_t *pstCmdInf, MHAL_RGN_CmdqType_e eRgnCmdqId);
MS_S32 MHAL_RGN_CoverInit(void);
MS_S32 MHAL_RGN_CoverDeinit(void);
MS_S32 MHAL_RGN_CoverSetColor(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer, MS_U32 u32Color);
MS_S32 MHAL_RGN_CoverSetWindow(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer, MS_U32 u32X, MS_U32 u32Y, MS_U32 u32Width, MS_U32 u32Height);
MS_S32 MHAL_RGN_CoverEnable(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer);
MS_S32 MHAL_RGN_CoverDisable(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer);
MS_S32 MHAL_RGN_GopInit(void);
MS_S32 MHAL_RGN_GopDeinit(void);
MS_S32 MHAL_RGN_GopSetPalette(MHAL_RGN_GopType_e eGopId, MS_U8 u8Alpha, MS_U8 u8Red, MS_U8 u8Green, MS_U8 u8Blue, MS_U8 u8Idx);
MS_S32 MHAL_RGN_GopSetBaseWindow(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopWindowConfig_t *ptSrcWinCfg, MHAL_RGN_GopWindowConfig_t *ptDstWinCfg);
MS_S32 MHAL_RGN_GopSetMirFlip(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopMirFlip_e eMode);
MS_S32 MHAL_RGN_GopGwinSetPixelFormat(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopPixelFormat_e eFormat);
MS_S32 MHAL_RGN_GopGwinSetWindow(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_U32 u32Width, MS_U32 u32Height, MS_U32 u32Stride, MS_U32 u32X, MS_U32 u32Y);
MS_S32 MHAL_RGN_GopGwinSetBufferXoffset(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_U16 u16Xoffset);
MS_S32 MHAL_RGN_GopGwinSetBuffer(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_PHYADDR phyAddr);
MS_S32 MHAL_RGN_GopGwinEnable(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId);
MS_S32 MHAL_RGN_GopGwinDisable(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId);
MS_S32 MHAL_RGN_GopSetColorkey(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn, MS_U8 u8R, MS_U8 u8G, MS_U8 u8B);
MS_S32 MHAL_RGN_GopSetAlphaType(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopGwinAlphaType_e eAlphaType, MS_U8 u8ConstAlphaVal);
MS_S32 MHAL_RGN_GopSetArgb1555AlphaVal(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopGwinArgb1555Def_e eAlphaType, MS_U8 u8AlphaVal);
MS_S32 MHAL_RGN_GopSetColorInverseEnable(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn);
MS_S32 MHAL_RGN_GopSetColorInverseParam(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopColorInvWindowIdType_e eAeId, MHAL_RGN_GopColorInvConfig_t tColInvCfg);
MS_S32 MHAL_RGN_GopSetColorInverseUpdate(MHAL_RGN_GopType_e eGopId);
MS_S32 MHAL_RGN_GopWriteColorInverseData(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopColorInvWindowIdType_e eAeId, MS_U16 u16DataLength, MS_U32 *pu32WData);
MS_S32 MHAL_RGN_GopReadColorInverseData(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopColorInvWindowIdType_e eAeId, MS_U16 u16DataLength, MS_U32 *pu32RData);
MS_S32 MHAL_RGN_GopSetAlphaZeroOpaque(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn, MS_BOOL bConstAlpha, MHAL_RGN_GopPixelFormat_e eFormat);
MS_S32 MHAL_RGN_GetChipCapability(MHAL_RGN_ChipCapType_e eType, MHAL_RGN_GopPixelFormat_e eFormat);
MS_S32 MHAL_RGN_GopSetVideoTimingInfo(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopVideoTimingInfoConfig_t *ptTimingCfg);

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

#define RGN_GOP_OSD_FLAG_DEFAULT 0xF5F

#define RGN_GOP_ID_FROM_OSD_FLAG(id) \
    ((id) == E_DRV_OSD_PORT0 ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_PORT0) ? E_DRV_GOP_ID_0 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_PORT1 ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_PORT1) ? E_DRV_GOP_ID_1 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_PORT2 ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_PORT2) ? E_DRV_GOP_ID_2 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_PORT3 ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_PORT3) ? E_DRV_GOP_ID_3 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_PORT4 ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_PORT4) ? E_DRV_GOP_ID_4 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_PORT5 ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_PORT5) ? E_DRV_GOP_ID_5 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_DIP ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_DIP) ? E_DRV_GOP_ID_5 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_LDC ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_LDC) ? E_DRV_GOP_ID_5 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_DISP0_CUR ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_DISP0_CUR) ? E_DRV_GOP_ID_6 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_DISP0_UI ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_DISP0_UI) ? E_DRV_GOP_ID_7 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_DISP1_CUR ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_DISP1_CUR) ? E_DRV_GOP_ID_8 : E_DRV_GOP_UNBIND) : \
     (id) == E_DRV_OSD_DISP1_UI ? ((geGopOsdFlag & E_HAL_RGN_OSD_FLAG_DISP1_UI) ? E_DRV_GOP_ID_9 : E_DRV_GOP_UNBIND) : \
                                  E_DRV_GOP_UNBIND)

long unsigned int geGopIdFromOsd = 0x636210;
long unsigned int geGopOsdFlag = 23;

DrvRgnInitType_e geRgnInit;

MS_BOOL _MHAL_RGN_CoverTransId(MHAL_RGN_CoverType_e eCoverId, DrvCoverIdType_e *pDrvId)
{
    DrvCoverIdType_e DVar1;

    switch(eCoverId)
    {
        case E_MHAL_COVER_VPE_PORT0:
        DVar1 = E_DRV_ISPSC0_COVER;
        break;
        case E_MHAL_COVER_VPE_PORT1:
        *pDrvId = E_DRV_ISPSC1_COVER;
        return 1;
        case E_MHAL_COVER_VPE_PORT2:
        DVar1 = E_DRV_ISPSC2_COVER;
        break;
        case E_MHAL_COVER_VPE_PORT3:
        DVar1 = E_DRV_ISPSC3_COVER;
        break;
        case E_MHAL_COVER_DIVP_PORT0:
        DVar1 = E_DRV_DIP_COVER;
        break;
        default:
        *pDrvId = E_DRV_COVER_ID_NUM;
        return 0;
    }
    *pDrvId = DVar1;
    return 1;
}

MS_BOOL _MHAL_RGN_CmdqCoverTransId(MHAL_RGN_CmdqType_e eCoverCmdId, DrvCoverCmdqIdType_e *pDrvId)
{
    MS_BOOL bRet = TRUE;

    switch (eCoverCmdId)
    {
        case E_MHAL_RGN_VPE_CMDQ:
            *pDrvId = E_DRV_COVER_CMDQ_VPE_ID_0;
            break;
        case E_MHAL_RGN_DIVP_CMDQ:
            *pDrvId = E_DRV_COVER_CMDQ_DIVP_ID_1;
            break;
        default:
            *pDrvId = E_DRV_COVER_CMDQ_ID_NUM;
            bRet = FALSE;
            break;
    }

    return bRet;
}

MS_BOOL _MHAL_RGN_CmdqGopTransId(MHAL_RGN_CmdqType_e eGopCmdId, DrvRgnCmdqIdType_e *pDrvId)
{
    MS_BOOL bRet = TRUE;

    switch(eGopCmdId)
    {
        case E_MHAL_RGN_VPE_CMDQ:
            *pDrvId = E_DRV_RGN_VPE_CMDQ_ID_0;
            break;

        case E_MHAL_RGN_DIVP_CMDQ:
            *pDrvId = E_DRV_RGN_DIVP_CMDQ_ID_1;
            break;
        case E_MHAL_RGN_LDC_CMDQ:
            *pDrvId = E_DRV_RGN_LDC_CMDQ_ID_2;
            break;
        default:
            *pDrvId = E_DRV_RGN_CMDQ_ID_NUM;
            bRet = FALSE;
            break;

    }
    return bRet;
}

void _MHAL_RGN_SetGopIdFromOsdFlag(void)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;

    geGopIdFromOsd = 0;
    uVar2 = 0;
    do
    {
        if (uVar2 == 0)
        {
            if ((geGopOsdFlag & 1) == 0)
            {
                iVar1 = 6;
            }
            else
            {
                iVar1 = 0;
            }
        }
        else if (uVar2 == 1)
        {
            if ((geGopOsdFlag & 2) == 0)
            {
                iVar1 = 6;
            }
            else
            {
                iVar1 = 1;
            }
        }
        else if (uVar2 == 2)
        {
            if ((geGopOsdFlag & 4) == 0)
            {
                iVar1 = 6;
            }
            else
            {
                iVar1 = 2;
            }
        }
        else if (uVar2 == 4)
        {
            if ((geGopOsdFlag & 0x10) == 0)
            {
                iVar1 = 6;
            }
            else
            {
                iVar1 = 3;
            }
        }
        else
        {
            iVar1 = 6;
        }
        uVar3 = uVar2 + 1;
        geGopIdFromOsd = geGopIdFromOsd | iVar1 << ((uVar2 & 0x3f) << 2);
        uVar2 = uVar3;
    } while (uVar3 != 6);
    if ((int)((u32)gbrgndbglv << 0x1e) < 0)
    {
        CamOsPrintf("\0017%s %d: ID %lx\n",__FUNCTION__,0x7c,geGopIdFromOsd);
        return;
    }
}

MS_BOOL _MHAL_RGN_GopTransId(MHAL_RGN_GopType_e eGopId, DrvGopIdType_e *pDrvId)
{
    DrvGopIdType_e DVar1;

    DVar1 = (0xf << (eGopId << 2 & 0xff) & geGopIdFromOsd) >> (eGopId << 2 & 0xff);
    *pDrvId = DVar1;
    if (gbrgndbglv & 0x4)
    {
        CamOsPrintf("\0017%s %d: ID %lx %x\n", __FUNCTION__, 0x87, geGopIdFromOsd, DVar1);
        return DVar1 != E_DRV_GOP_UNBIND;
    }
    return DVar1 != E_DRV_GOP_UNBIND;
}

inline MS_BOOL _MHAL_RGN_OsdTransId(MHAL_RGN_GopType_e eGopId, DrvOsdId_e *pDrvId)
{
    MS_BOOL bRet = TRUE;

    *pDrvId = (DrvOsdId_e)eGopId;
    if (eGopId == E_MHAL_GOP_TYPE_MAX)
    {
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL _MHAL_RGN_GopTransSrcFmt(MHAL_RGN_GopPixelFormat_e eRgnSrcFmt, DrvGopGwinSrcFmtType_e *pDrvSrcFmt)
{
    MS_BOOL bRet = TRUE;

    switch (eRgnSrcFmt)
    {
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB1555:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_ARGB1555;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB4444:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_ARGB4444;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I2:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_I2_PALETTE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I4:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_I4_PALETTE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I8:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_RGB565:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_RGB565;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB8888:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_ARGB8888;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_UV8Y8:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_UV8Y8;
            break;
        default:
            *pDrvSrcFmt = E_DRV_GOP_GWIN_SRC_FMT_NUM;
            bRet = FALSE;
            break;
    }

    return bRet;
}

MS_S32 MHAL_RGN_SetGopBindOsd(MS_U32 eGopNum)
{
    unsigned char bRet;

    bRet = DrvRgnSetOsdBindGop(eGopNum);
    if (bRet)
    {
        _MHAL_RGN_SetGopIdFromOsdFlag();
        DrvOsdSetBindGop(eGopNum);
        DrvGopSetBindOsd();
        DrvRgnUpdateReg();
        return 0;
    }

    return 0xFF;
}

MS_S32 MHAL_RGN_GetGopBindOsd(MS_U32 *eGopNum)
{
    DrvRgnGetOsdBindGop(eGopNum);
    return 0;
}

MS_S32 MHAL_RGN_SetupCmdQ(MHAL_CMDQ_CmdqInterface_t *pstCmdInf, MHAL_RGN_CmdqType_e eRgnCmdqId)
{
    DrvRgnCmdqIdType_e eCmdqId;

    if (_MHAL_RGN_CmdqGopTransId(eRgnCmdqId, &eCmdqId))
    {
        if (DrvRgnSetCmdq(pstCmdInf, eCmdqId) == FALSE)
        {
            return -1;
        }
    }
    else
    {
        return -1;
    }

    return 0;
}

MS_S32 MHAL_RGN_CoverInit(void)
{
    DrvRgnInit();
    DrvCoverRgnInit();
    geRgnInit |= E_DRV_RGN_INIT_COVER;
    DrvRgnUpdateReg();
    return 0;
}

MS_S32 MHAL_RGN_CoverDeinit(void)
{
    DrvRgnUseCmdq(0);
    DrvCoverRgnInit();
    DrvRgnUseCmdq(1);
    geRgnInit = geRgnInit & ~E_DRV_RGN_INIT_COVER;
    if (geRgnInit == 0)
    {
        DrvRgnDeinit();
    }
    DrvRgnUpdateReg();
    return 0;
}

MS_S32 MHAL_RGN_CoverSetColor(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer, MS_U32 u32Color)
{
    DrvCoverIdType_e eDrvCoverId;
    DrvCoverWinIdType_e eDrvWinId = (DrvCoverWinIdType_e)eLayer;
    DrvCoverColorConfig_t tColorCfg;

    if (_MHAL_RGN_CoverTransId(eCoverId, &eDrvCoverId) == TRUE)
    {
        tColorCfg.u8B = (u32Color & 0xFF);
        tColorCfg.u8G = (u32Color >> 8) & 0xFF;
        tColorCfg.u8R = (u32Color >> 16) & 0xFF;
        DrvCoverSetColor(eDrvCoverId, eDrvWinId, &tColorCfg);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_CoverSetWindow(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer, MS_U32 u32X, MS_U32 u32Y, MS_U32 u32Width, MS_U32 u32Height)
{
    DrvCoverIdType_e eDrvCoverId;
    DrvCoverWinIdType_e eDrvWinId = (DrvCoverWinIdType_e)eLayer;
    DrvCoverWindowConfig_t tCoverWinCfg;

    if (_MHAL_RGN_CoverTransId(eCoverId, &eDrvCoverId) == TRUE)
    {
        tCoverWinCfg.u16X = u32X;
        tCoverWinCfg.u16Y = u32Y;
        tCoverWinCfg.u16Width = u32Width;
        tCoverWinCfg.u16Height = u32Height;
        DrvCoverSetWinSize(eDrvCoverId, eDrvWinId, &tCoverWinCfg);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_CoverEnable(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer)
{
    DrvCoverIdType_e eDrvCoverId;
    DrvCoverWinIdType_e eDrvWinId = (DrvCoverWinIdType_e)eLayer;
    MS_BOOL bEn = TRUE;

    if (_MHAL_RGN_CoverTransId(eCoverId, &eDrvCoverId) == TRUE)
    {
        DrvCoverSetEnableWin(eDrvCoverId, eDrvWinId, bEn);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_CoverDisable(MHAL_RGN_CoverType_e eCoverId, MHAL_RGN_CoverLayerId_e eLayer)
{
    DrvCoverIdType_e eDrvCoverId;
    DrvCoverWinIdType_e eDrvWinId = (DrvCoverWinIdType_e)eLayer;
    MS_BOOL bDisEn = FALSE;

    if (_MHAL_RGN_CoverTransId(eCoverId, &eDrvCoverId) == TRUE)
    {
        DrvCoverSetEnableWin(eDrvCoverId, eDrvWinId, bDisEn);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopInit(void)
{
    u8 uVar1;

    DrvRgnInit();
    uVar1 = DrvOsdInit();
    if (uVar1 == 0)
    {
        geGopOsdFlag = 0x17;
    }
    _MHAL_RGN_SetGopIdFromOsdFlag();
    DrvGopClkRegister();
    DrvGopRgnInit();
    geRgnInit = geRgnInit | E_DRV_RGN_INIT_GOP;
    DrvRgnUpdateReg();
    return 0;
}

MS_S32 MHAL_RGN_GopDeinit(void)
{
    DrvRgnUseCmdq(0);
    DrvGopRgnInit();
    DrvOsdInit();
    DrvRgnUseCmdq(1);
    geRgnInit = geRgnInit & ~E_DRV_RGN_INIT_GOP;
    geGopOsdFlag = 0x17;
    _MHAL_RGN_SetGopIdFromOsdFlag();
    if (geRgnInit == 0)
    {
        DrvRgnDeinit();
    }
    DrvGopClkUnregister();
    DrvRgnUpdateReg();
    return 0;
}

MS_S32 MHAL_RGN_GopSetPalette(MHAL_RGN_GopType_e eGopId, MS_U8 u8Alpha, MS_U8 u8Red, MS_U8 u8Green, MS_U8 u8Blue, MS_U8 u8Idx)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopPaletteConfig_t tCfg;
    static unsigned char bForceClk[E_MHAL_GOP_TYPE_MAX] = {0};

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        tCfg.u8Idx = u8Idx;
        tCfg.u8A = u8Alpha;
        tCfg.u8B = u8Blue;
        tCfg.u8G = u8Green;
        tCfg.u8R = u8Red;
        if (u8Idx == 0)
        {
            bForceClk[eGopId] = DrvRgnOsSetGopClkEnable(eDrvGopId);
        }
        DrvGopSetPaletteRiuOneMem(eDrvGopId, &tCfg);
        if (u8Idx == 0xFF)
        {
            DrvRgnOsSetGopClkDisable(eDrvGopId, bForceClk[eGopId]);
            bForceClk[eGopId] = 0;
        }
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopSetBaseWindow(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopWindowConfig_t *ptSrcWinCfg, MHAL_RGN_GopWindowConfig_t *ptDstWinCfg)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopWindowConfig_t tDrvSrcWinCfg, tDrvDstWinCfg;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        tDrvSrcWinCfg.u16X = ptSrcWinCfg->u32X;
        tDrvSrcWinCfg.u16Y = ptSrcWinCfg->u32Y;
        tDrvSrcWinCfg.u16Width = ptSrcWinCfg->u32Width;
        tDrvSrcWinCfg.u16Height = ptSrcWinCfg->u32Height;
        tDrvDstWinCfg.u16X = ptDstWinCfg->u32X;
        tDrvDstWinCfg.u16Y = ptDstWinCfg->u32Y;
        tDrvDstWinCfg.u16Width = ptDstWinCfg->u32Width;
        tDrvDstWinCfg.u16Height = ptDstWinCfg->u32Height;
        DrvGopSetStretchWindowSize(eDrvGopId, &tDrvSrcWinCfg, &tDrvDstWinCfg);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopSetMirFlip(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopMirFlip_e eMode)
{
    DrvGopIdType_e eDrvGopId;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        DrvGopSetMirror(eDrvGopId, (eMode & E_MHAL_RGN_MIRFLIP_MIRROR) ? TRUE : FALSE);
        DrvGopSetFlip(eDrvGopId, (eMode & E_MHAL_RGN_MIRFLIP_FLIP) ? TRUE : FALSE);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopGwinSetPixelFormat(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopPixelFormat_e eFormat)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopGwinSrcFmtType_e eSrcFmt;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        if (_MHAL_RGN_GopTransSrcFmt(eFormat, &eSrcFmt) == TRUE)
        {
            if (DrvGopSetSrcFmt(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, eSrcFmt))
            {
                DrvRgnUpdateReg();
                return 0;
            }
        }
    }

    return -1;
}

MS_S32 MHAL_RGN_GopGwinSetWindow(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_U32 u32Width, MS_U32 u32Height, MS_U32 u32Stride, MS_U32 u32X, MS_U32 u32Y)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopWindowConfig_t tDrvWinCfg;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        tDrvWinCfg.u16X = u32X;
        tDrvWinCfg.u16Y = u32Y;
        tDrvWinCfg.u16Width = u32Width;
        tDrvWinCfg.u16Height = u32Height;
        DrvGopSetGwinSizeWithoutFmt(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, &tDrvWinCfg);
        DrvGopSetMemPitchDirect(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, u32Stride);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopGwinSetBufferXoffset(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_U16 u16Xoffset)
{
    DrvGopIdType_e eDrvGopId;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        DrvGopUpdateBufferXoffset(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, u16Xoffset);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopGwinSetBuffer(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MS_PHYADDR phyAddr)
{
    DrvGopIdType_e eDrvGopId;
    MS_U32 u32BaseAddr = (MS_U32)phyAddr;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        DrvGopUpdateBase(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, u32BaseAddr);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopGwinEnable(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId)
{
    DrvGopIdType_e eDrvGopId;
    DrvOsdId_e eDrvOsdId = (DrvOsdId_e)eGopId;
    MS_BOOL bEn = TRUE;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        DrvGopRgnSetEnable(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, bEn);
        DrvOsdSetEnable(eDrvOsdId, bEn);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopGwinDisable(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopGwinIdType_e eDrvGwinId = E_DRV_GOP_GWIN_ID_0;
    DrvOsdId_e eDrvOsdId = (DrvOsdId_e)eGopId;
    MS_BOOL bEn = FALSE;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        if (DrvGopGetGwinEnableCount(eDrvGopId, &eDrvGwinId) == 1 && eDrvGwinId == (DrvGopGwinIdType_e)eGwinId)
        {
            DrvOsdSetEnable(eDrvOsdId, bEn);
            DRVRGNDBG("%s %d: Disable OSD\n", __FUNCTION__, 588);
        }
        DrvGopRgnSetEnable(eDrvGopId, (DrvGopGwinIdType_e)eGwinId, bEn);
        DrvRgnUpdateReg();
        return 0;
    }
    return -1;
}

MS_S32 MHAL_RGN_GopSetColorkey(MHAL_RGN_GopType_e gop, MS_BOOL enabled, MS_U8 red, MS_U8 green, MS_U8 blue)
{
	struct {
		u8 enabled;
		u8 red;
		u8 green;
		u8 blue;
	} key;
	u32 hw_gop;

	if (_MHAL_RGN_GopTransId(gop, &hw_gop) != 1)
		return -1;

	key.enabled = enabled;
	key.red = red;
	key.green = green;
	key.blue = blue;

	DrvGopSetColorKey(hw_gop, (DrvGopColorKeyConfig_t *)&key, 0);
	DrvRgnUpdateReg();
	return 0;
}

MS_S32 MHAL_RGN_GopSetAlphaType(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopGwinAlphaType_e eAlphaType, MS_U8 u8ConstAlphaVal)
{
    MS_BOOL MVar1;
    DrvGopIdType_e local_18;
    DrvGopGwinAlphaConfig_t tAlphaCfg;

    if ((eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT) || (eAlphaType == E_MHAL_GOP_GWIN_ALPHA_PIXEL))
    {
        tAlphaCfg.tAlphaVal.u8Argb1555Alpha0Val = 0;
        tAlphaCfg.tAlphaVal.u8Argb1555Alpha1Val = 0;
        *(u8 *)((char *)&tAlphaCfg + 11) = 0;
        tAlphaCfg.tAlphaVal.u8ConstantAlpahValue = u8ConstAlphaVal;
        tAlphaCfg.ePixelAlphaType = E_DRV_GOP_GWIN_ARGB1555_DEFINE_NOUSE;
        local_18 = eGopId;
        tAlphaCfg.eAlphaType = eAlphaType;
        MVar1 = _MHAL_RGN_GopTransId(eGopId,&local_18);
        if (MVar1 == 1)
        {
            DrvGopSetAlphaBlending(local_18,eGwinId,&tAlphaCfg);
            DrvRgnUpdateReg();
            return 0;
        }
    }
    return -1;
}

MS_S32 MHAL_RGN_GopSetArgb1555AlphaVal(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e eGwinId, MHAL_RGN_GopGwinArgb1555Def_e eAlphaType, MS_U8 u8AlphaVal)
{
    MS_BOOL MVar1;
    DrvGopIdType_e local_18;
    DrvGopGwinAlphaConfig_t tAlphaCfg;

    if (eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0)
    {
        tAlphaCfg.tAlphaVal.u8Argb1555Alpha0Val = u8AlphaVal;
        tAlphaCfg.tAlphaVal.u8ConstantAlpahValue = u8AlphaVal;
        *(u16 *)((char *)&tAlphaCfg + 10) = 0;
    }
    else
    {
        if (eAlphaType != E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1)
        {
            return -1;
        }
        tAlphaCfg.tAlphaVal.u8Argb1555Alpha0Val = 0;
        tAlphaCfg.tAlphaVal.u8ConstantAlpahValue = u8AlphaVal;
        tAlphaCfg.tAlphaVal.u8Argb1555Alpha1Val = u8AlphaVal;
        *(u8 *)((char *)&tAlphaCfg + 11) = 0;
    }
    local_18 = eGopId;
    tAlphaCfg.eAlphaType = eGwinId;
    tAlphaCfg.ePixelAlphaType = eAlphaType;
    MVar1 = _MHAL_RGN_GopTransId(eGopId,&local_18);
    if (MVar1 != 1)
    {
        return -1;
    }
    DrvGopSetAlphaBlending(local_18,eGwinId,&tAlphaCfg);
    DrvRgnUpdateReg();
    return 0;
}

MS_S32 MHAL_RGN_GopSetColorInverseEnable(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn)
{
    DrvOsdId_e eDrvOsdId;

    if (_MHAL_RGN_OsdTransId(eGopId, &eDrvOsdId))
    {
        DrvOsdSetColorInverseEn(eDrvOsdId, bEn);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopSetColorInverseParam(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopColorInvWindowIdType_e eAeId, MHAL_RGN_GopColorInvConfig_t tColInvCfg)
{
    DrvOsdColorInvParamConfig_t tDrvColInvCfg;
    DrvOsdId_e eDrvOsdId;

    if (_MHAL_RGN_OsdTransId(eGopId, &eDrvOsdId))
    {
        tDrvColInvCfg.u16Th1 = tColInvCfg.u16Th1;
        tDrvColInvCfg.u16Th2 = tColInvCfg.u16Th2;
        tDrvColInvCfg.u16Th3 = tColInvCfg.u16Th3;
        tDrvColInvCfg.u16W = tColInvCfg.u16W;
        tDrvColInvCfg.u16H = tColInvCfg.u16H;
        tDrvColInvCfg.u16X = tColInvCfg.u16X;
        tDrvColInvCfg.u16Y = tColInvCfg.u16Y;
        tDrvColInvCfg.u16BlkNumX = tColInvCfg.u16BlkNumX;
        tDrvColInvCfg.u16BlkNumY = tColInvCfg.u16BlkNumY;
        DrvOsdSetColorInverseParam(eDrvOsdId, (DrvOsdColorInvWindowIdType_e)eAeId, &tDrvColInvCfg);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopSetColorInverseUpdate(MHAL_RGN_GopType_e eGopId)
{
    DrvOsdId_e eDrvOsdId;

    if (_MHAL_RGN_OsdTransId(eGopId, &eDrvOsdId))
    {
        DrvOsdSetColorInverseUpdate(eDrvOsdId);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GopWriteColorInverseData(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopColorInvWindowIdType_e eAeId, MS_U16 u16DataLength, MS_U32 *pu32WData)
{
    u32 uVar1;

    if (eGopId != E_MHAL_GOP_TYPE_MAX)
    {
        for (uVar1 = 0; uVar1 != u16DataLength; uVar1 = uVar1 + 1)
        {
            DrvOsdWriteColorInverseData(eGopId,(short)eAeId * 0x40 + (short)uVar1,pu32WData[uVar1]);
        }
        DrvRgnUpdateReg();
        return 0;
    }
    return -1;
}

MS_S32 MHAL_RGN_GopReadColorInverseData(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopColorInvWindowIdType_e eAeId, MS_U16 u16DataLength, MS_U32 *pu32RData)
{
    u32 uVar1;

    if (eGopId != E_MHAL_GOP_TYPE_MAX)
    {
        for (uVar1 = 0; uVar1 != u16DataLength; uVar1 = uVar1 + 1)
        {
            DrvOsdReadColorInverseData(eGopId,(short)eAeId * 0x40 + (short)uVar1,pu32RData + uVar1);
        }
        DrvRgnUpdateReg();
        return 0;
    }
    return -1;
}

MS_S32 MHAL_RGN_GopSetAlphaZeroOpaque(MHAL_RGN_GopType_e eGopId, MS_BOOL bEn, MS_BOOL bConstAlpha, MHAL_RGN_GopPixelFormat_e eFormat)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopGwinSrcFmtType_e eSrcFmt;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        _MHAL_RGN_GopTransSrcFmt(eFormat, &eSrcFmt);
        DrvGopSetAlphaZeroOpaque(eDrvGopId, bEn, bConstAlpha, eSrcFmt);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

MS_S32 MHAL_RGN_GetChipCapability(MHAL_RGN_ChipCapType_e eType, MHAL_RGN_GopPixelFormat_e eFormat)
{
    MS_S32 MVar1;

    switch(eType)
    {
        case E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT:
        return (u32)(eFormat < E_MHAL_RGN_PIXEL_FORMAT_RGB565);
        case E_MHAL_RGN_CHIP_OSD_OVERLAP_SUPPORT:
        case E_MHAL_RGN_CHIP_OSD_XPOS_OVERLAP_SUPPORT:
        return 1;
        case E_MHAL_RGN_CHIP_OSD_WIDTH_ALIGNMENT:
        case E_MHAL_RGN_CHIP_OSD_XPOS_ALIGNMENT:
        break;
        case E_MHAL_RGN_CHIP_OSD_PITCH_ALIGNMENT:
        return 0x10;
        case E_MHAL_RGN_CHIP_OSD_HW_GWIN_CNT:
        return 4;
        default:
        return -1;
    }
    if (eFormat < E_MHAL_RGN_PIXEL_FORMAT_RGB565)
    {
        MVar1 = 1;
    }
    else
    {
        MVar1 = -1;
    }
    return MVar1;
}

MS_S32 MHAL_RGN_GopSetVideoTimingInfo(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopVideoTimingInfoConfig_t *ptTimingCfg)
{
    DrvGopIdType_e eDrvGopId;
    DrvGopVideoTimingInfoConfig_t tDrvVdTmgCfg;

    if (_MHAL_RGN_GopTransId(eGopId, &eDrvGopId) == TRUE)
    {
        tDrvVdTmgCfg.u16Htotal = ptTimingCfg->u16Htotal;
        tDrvVdTmgCfg.u16Vtotal = ptTimingCfg->u16Vtotal;
        tDrvVdTmgCfg.u16HdeStart = ptTimingCfg->u16HdeStart;
        tDrvVdTmgCfg.u16VdeStart = ptTimingCfg->u16VdeStart;
        tDrvVdTmgCfg.u16Width = ptTimingCfg->u16Width;
        tDrvVdTmgCfg.u16Height = ptTimingCfg->u16Height;
        tDrvVdTmgCfg.bInterlaceMode = ptTimingCfg->bInterlaceMode;
        tDrvVdTmgCfg.bYuvOutput = ptTimingCfg->bYuvOutput;
        DrvGopSetVideoTimingInfo(eDrvGopId, &tDrvVdTmgCfg);
        DrvRgnUpdateReg();
        return 0;
    }
    else
    {
        return -1;
    }
}

