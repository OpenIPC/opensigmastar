#include "../inc/hal_rgn_common.h"
#include "../inc/hal_gop.h"
#include "../../common/hal_gop_if.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "cam_os_wrapper.h"
#include "../../common/hal_rgn_if.h"
#include "../../../../../include/common/mhal_common.h"

#define HAL_GOP_REG_BASE(eGopId) \
    ((eGopId) == E_HAL_GOP_ID_0 ? 0x128100 : \
     (eGopId) == E_HAL_GOP_ID_1 ? 0x128400 : \
     (eGopId) == E_HAL_GOP_ID_2 ? 0x128700 : \
     (eGopId) == E_HAL_GOP_ID_3 ? 0x129100 : \
     (eGopId) == E_HAL_GOP_ID_4 ? 0x129400 : \
     (eGopId) == E_HAL_GOP_ID_5 ? 0x129700 : \
     (eGopId) == E_HAL_GOP_ID_6 ? 0x11A100 : \
     (eGopId) == E_HAL_GOP_ID_7 ? 0x11A400 : \
     (eGopId) == E_HAL_GOP_ID_8 ? 0x11B100 : \
     (eGopId) == E_HAL_GOP_ID_9 ? 0x11B400 : 0)

#define HAL_GOP_IS_DISP_UI(eGopId) ((eGopId) == E_HAL_GOP_ID_7 || (eGopId) == E_HAL_GOP_ID_9)

#define HAL_GOP_PIXEL_TO_BYTE(eFmt, u32Pixel) \
    (((eFmt) == E_HAL_GOP_GWIN_SRC_ARGB8888 || (eFmt) == E_HAL_GOP_GWIN_SRC_ABGR8888) ? ((u32Pixel) * 4) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_ARGB1555 || (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB4444 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_RGB1555 || (eFmt) == E_HAL_GOP_GWIN_SRC_RGB565 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_2266 || (eFmt) == E_HAL_GOP_GWIN_SRC_UV7Y8 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_UV8Y8 || (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA5551 || \
      (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA4444) ? ((u32Pixel) * 2) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_I8_PALETTE) ? (u32Pixel) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_I4_PALETTE) ? ((u32Pixel) / 2) : \
     ((eFmt) == E_HAL_GOP_GWIN_SRC_I2_PALETTE) ? ((u32Pixel) / 4) : (u32Pixel))

#define HAL_GOP_FMT_STR(eFmt) \
    ((eFmt) == E_HAL_GOP_GWIN_SRC_RGB1555 ? "RGB1555" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_RGB565 ? "RGB565" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB4444 ? "ARGB4444" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_2266 ? "2266" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_I8_PALETTE ? "I8_PALETTE" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB8888 ? "ARGB8888" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ARGB1555 ? "ARGB1555" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_ABGR8888 ? "ABGR8888" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_UV7Y8 ? "YV7Y8" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_UV8Y8 ? "UV8Y8" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA5551 ? "TGBA5551" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_RGBA4444 ? "RGBA444" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_I4_PALETTE ? "I4_PALETTE" : \
     (eFmt) == E_HAL_GOP_GWIN_SRC_I2_PALETTE ? "I2_PALETTE" : "UNKNOWN")

extern unsigned long gGopDmaThd;

unsigned char _HalGopIdTransCmdqID(HalGopIdType_e eGopId, HalRgnCmdqIdType_e *pCmdqId);
short unsigned int _HalGopGetDoubleRW(HalGopIdType_e eGopId);
void _HalGopWriteDoubleBuffer(unsigned int GOP_Reg_Base, HalGopIdType_e eGopId, HalRgnCmdqIdType_e eCmdqId);
unsigned int _HalGopGetBaseAddr(HalGopIdType_e eGopId);
unsigned int _HalGopGwinRegBaseShift(HalGopGwinIdType_e eGwinId);
short unsigned int _HalGopGetMiuAlign(HalGopIdType_e eGopId);
short unsigned int _HalGopGetShadow(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32Reg);
void _HalGopSetShadow(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32Reg, short unsigned int u16Val);
void _HalGopShadowHandler(HalGopShadowConfig_t *pCfg);
void _HalGopShadowInit(HalGopIdType_e eGopId);
void _HalGopGwinShadowInit(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId);
void HalGopGetClkNum(HalGopIdType_e eGopId, unsigned int *u32clknum);
unsigned char HalGopSetClkEnable(HalGopIdType_e eGopId);
unsigned char HalGopSetClkDisable(HalGopIdType_e eGopId, unsigned char bEn);
void HalGopMiuSelect(HalGopIdType_e eGopId, unsigned int *u32BaseAddr);
void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, short unsigned int u16Xoffset);
void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32BaseAddr);
void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32MemPitch);
unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId);
void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, unsigned char **p8Alpha);
void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg);
void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg);
void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg);
void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt);
void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt);
void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, unsigned char Alpha);
void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU);
void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg);
unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt);
void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv);
void HalGopBindOsd(HalGopIdType_e eGopId);
void HalGopEnsureIdle(HalGopIdType_e eGopId);
void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn);
void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, unsigned char u8AlphaVal);
void HalGopInit(void);
unsigned char HalGopQuery(void *pQF);

HalGopWrRegType_e _eGopWrRegMd = E_HAL_GOP_ALLBANK_DOUBLE_WR;

void (*gGoppfForSet[E_HAL_QUERY_GOP_MAX])(HalGopIdType_e, void *);

void (*gGoppfForSet[1])(HalGopIdType_e, void *);

short unsigned int u16GopShadow[4][5];

short unsigned int u16GwinShadow[4][4][2];

short unsigned int u16GopShadowReg[5] = {34, 36, 64, 72, 80};

short unsigned int u16GwinShadowReg[2] = {0, 16};

void (*gGoppfForSet[1])(HalGopIdType_e, void *);

unsigned char _HalGopIdTransCmdqID(HalGopIdType_e eGopId, HalRgnCmdqIdType_e *pCmdqId)
{
    if (eGopId < (E_HAL_ISPGOP_ID_1_ST|E_HAL_ISPGOP_ID_01))
    {
        if ((0xf < eGopId) || (eGopId < (E_HAL_ISPGOP_ID_0_ST|E_HAL_ISPGOP_ID_01)))
        {
LAB_0004f898:
            *pCmdqId = E_HAL_RGN_CMDQ_VPE_ID_0;
            return 1;
        }
    }
    else if (0x1f < eGopId)
    {
        if (eGopId < (E_HAL_ISPGOP_ID_2_ST|E_HAL_ISPGOP_ID_01)) goto LAB_0004f898;
        if (eGopId - E_HAL_ISPGOP_ID_30 < 3)
        {
            *pCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
            return 1;
        }
    }
    *pCmdqId = E_HAL_RGN_CMDQ_ID_NUM;
    CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x88);
    return 0;
}

short unsigned int _HalGopGetDoubleRW(HalGopIdType_e eGopId)
{
    MS_U16 u16DoubleRW;

    if (_eGopWrRegMd == E_HAL_GOP_FORCE_WR)
    {
        u16DoubleRW = E_HAL_GOP_FORCE_WR;
    }
    else if (_eGopWrRegMd == E_HAL_GOP_ALLBANK_DOUBLE_WR)
    {
        u16DoubleRW = E_HAL_GOP_ALLBANK_DOUBLE_WR;
    }
    else
    {
        u16DoubleRW = E_HAL_GOP_ONEBANK_DOUBLE_WR;
    }
    return u16DoubleRW;
}

void _HalGopWriteDoubleBuffer(unsigned int GOP_Reg_Base, HalGopIdType_e eGopId, HalRgnCmdqIdType_e eCmdqId)
{
    MS_U16 GOP_Reg_DB;

    GOP_Reg_DB = _HalGopGetDoubleRW(eGopId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0, 0x0F00, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, GOP_Reg_DB, 0x0F0F, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0, 0x0F00, eCmdqId);
}

unsigned int _HalGopGetBaseAddr(HalGopIdType_e eGopId)
{
    if (eGopId == E_HAL_ISPGOP_ID_1_ST)
    {
        return 0x123600;
    }
    if (eGopId < (E_HAL_ISPGOP_ID_1_ST|E_HAL_ISPGOP_ID_01))
    {
        if (eGopId == E_HAL_ISPGOP_ID_0_ST)
        {
            return 0x123300;
        }
        if (eGopId < (E_HAL_ISPGOP_ID_0_ST|E_HAL_ISPGOP_ID_01))
        {
            if (eGopId == E_HAL_ISPGOP_ID_00)
            {
                return 0x123100;
            }
            if (eGopId == E_HAL_ISPGOP_ID_01)
            {
                return 0x123200;
            }
        }
        else
        {
            if (eGopId == E_HAL_ISPGOP_ID_10)
            {
                return 0x123400;
            }
            if (eGopId == E_HAL_ISPGOP_ID_11)
            {
                return 0x123500;
            }
        }
    }
    else
    {
        if (eGopId == E_HAL_ISPGOP_ID_2_ST)
        {
            return 0x123900;
        }
        if (eGopId < (E_HAL_ISPGOP_ID_2_ST|E_HAL_ISPGOP_ID_01))
        {
            if (eGopId == E_HAL_ISPGOP_ID_20)
            {
                return 0x123700;
            }
            if (eGopId == E_HAL_ISPGOP_ID_21)
            {
                return 0x123800;
            }
        }
        else
        {
            if (eGopId == E_HAL_ISPGOP_ID_31)
            {
                return 0x122100;
            }
            if (eGopId == E_HAL_ISPGOP_ID_3_ST)
            {
                return 0x122200;
            }
            if (eGopId == E_HAL_ISPGOP_ID_30)
            {
                return 0x122000;
            }
        }
    }
    CamOsPrintf("\0014[%s]Wrong eGopId=%d",__FUNCTION__,eGopId);
    CamOsPanic("");
    return 0x123100;
}

unsigned int _HalGopGwinRegBaseShift(HalGopGwinIdType_e eGwinId)
{
    switch(eGwinId)
    {
        case E_HAL_GOP_GWIN_ID_0:
        break;
        case E_HAL_GOP_GWIN_ID_1:
        return 0x20;
        case E_HAL_GOP_GWIN_ID_2:
        return 0x40;
        case E_HAL_GOP_GWIN_ID_3:
        return 0x60;
        default:
        CamOsPrintf("\0014[%s]Wrong eGwinId=%d",__FUNCTION__,eGwinId);
        CamOsPanic("");
    }
    return 0;
}

short unsigned int _HalGopGetMiuAlign(HalGopIdType_e eGopId)
{
    HalGopIdType_e HVar1;

    if (eGopId < (E_HAL_ISPGOP_ID_1_ST|E_HAL_ISPGOP_ID_01))
    {
        HVar1 = eGopId;
        if (0xf < eGopId)
        {
            return 4;
        }
    }
    else
    {
        if (eGopId < E_HAL_ISPGOP_ID_20) goto LAB_0004fa28;
        if (eGopId < (E_HAL_ISPGOP_ID_2_ST|E_HAL_ISPGOP_ID_01))
        {
            return 4;
        }
        HVar1 = eGopId - E_HAL_ISPGOP_ID_30;
    }
    if (HVar1 < (E_HAL_ISPGOP_ID_0_ST|E_HAL_ISPGOP_ID_01))
    {
        return 4;
    }
LAB_0004fa28:
    CamOsPrintf("\0014[%s]Wrong eGopId=%d",__FUNCTION__,eGopId);
    CamOsPanic("");
    return 4;
}

short unsigned int _HalGopGetShadow(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32Reg)
{
    u16 uVar1;
    u32 uVar2;

    uVar2 = (eGopId & 0xff) >> 4;
    if ((eGopId & E_HAL_ISPGOP_ID_01) == E_HAL_ISPGOP_ID_00)
    {
        uVar1 = u16GopShadow[uVar2][u32Reg];
    }
    else
    {
        uVar1 = u16GwinShadow[uVar2][eGwinId][u32Reg];
    }
    return uVar1;
}

void _HalGopSetShadow(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32Reg, short unsigned int u16Val)
{
    u32 uVar2;

    uVar2 = (eGopId & 0xff) >> 4;
    if ((eGopId & E_HAL_ISPGOP_ID_01) == E_HAL_ISPGOP_ID_00)
    {
        u16GopShadow[uVar2][u32Reg] = u16Val;
    }
    else
    {
        u16GwinShadow[uVar2][eGwinId][u32Reg] = u16Val;
    }
}

void _HalGopShadowHandler(HalGopShadowConfig_t *pCfg)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u32 u32Reg;
    HalGopIdType_e eGopId;
    HalGopGwinIdType_e eGwinId;

    u32Reg = pCfg->u32RegType;
    eGopId = pCfg->eGopId;
    eGwinId = pCfg->eGwinId;
    if ((eGopId & E_HAL_ISPGOP_ID_01) == E_HAL_ISPGOP_ID_00)
    {
        uVar1 = u16GopShadowReg[u32Reg];
    }
    else
    {
        uVar1 = u16GwinShadowReg[u32Reg];
    }
    uVar2 = _HalGopGetShadow(eGopId,eGwinId,u32Reg);
    uVar3 = (u16)pCfg->u16Msk;
    uVar3 = uVar2 & ~uVar3 | (u16)pCfg->u16Val & uVar3;
    _HalGopSetShadow(eGopId,eGwinId,u32Reg,uVar3);
    HalRgnWrite2ByteMsk(pCfg->u32Reg + (u32)uVar1,uVar3,0xffff,pCfg->eCmdqId);
}

void _HalGopShadowInit(HalGopIdType_e eGopId)
{
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;

    uVar2 = _HalGopGetBaseAddr(eGopId);
    uVar3 = (eGopId & 0xff) >> 4;
    uVar1 = HalRgnRead2Byte(uVar2 + 0x22);
    u16GopShadow[uVar3][0] = uVar1;
    uVar1 = HalRgnRead2Byte(uVar2 + 0x24);
    u16GopShadow[uVar3][1] = uVar1;
    uVar1 = HalRgnRead2Byte(uVar2 + 0x40);
    u16GopShadow[uVar3][2] = uVar1;
    uVar1 = HalRgnRead2Byte(uVar2 + 0x48);
    u16GopShadow[uVar3][3] = uVar1;
    uVar1 = HalRgnRead2Byte(uVar2 + 0x50);
    u16GopShadow[uVar3][4] = uVar1;
}

void _HalGopGwinShadowInit(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId)
{
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;

    uVar2 = _HalGopGetBaseAddr(eGopId);
    uVar4 = (eGopId & 0xff) >> 4;
    uVar3 = _HalGopGwinRegBaseShift(eGwinId);
    uVar1 = HalRgnRead2Byte(uVar2 + uVar3);
    u16GwinShadow[uVar4][eGwinId][0] = uVar1;
    uVar1 = HalRgnRead2Byte(uVar2 + uVar3 + 0x10);
    u16GwinShadow[uVar4][eGwinId][1] = uVar1;
}

void HalGopGetClkNum(HalGopIdType_e eGopId, unsigned int *u32clknum)
{
    u8 uVar1;
    HalRgnCmdqIdType_e eCmdqId;

    eCmdqId = (HalRgnCmdqIdType_e)u32clknum;
    uVar1 = _HalGopIdTransCmdqID(eGopId,&eCmdqId);
    if (uVar1 == 0)
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x167);
        *u32clknum = 0;
    }
    else
    {
        *u32clknum = 1;
    }
}

unsigned char HalGopSetClkEnable(HalGopIdType_e eGopId)
{
    HalRgnCmdqIdType_e HVar1;
    u16 uVar2;
    u32 u32Reg;
    HalRgnCmdqIdType_e local_14[2];

    local_14[0] = E_HAL_RGN_CMDQ_ID_NUM;
    _HalGopIdTransCmdqID(eGopId,local_14);
    HVar1 = local_14[0];
    local_14[0] = E_HAL_RGN_CMDQ_ID_NUM;
    if (HVar1 == E_HAL_RGN_CMDQ_DIVP_ID_1)
    {
        u32Reg = 0x1038a4;
    }
    else
    {
        u32Reg = 0x1038c8;
    }
    uVar2 = HalRgnRead2Byte(u32Reg);
    if ((uVar2 & 1) != 0)
    {
        HalRgnWrite2ByteMsk(u32Reg,0,1,local_14[0]);
    }
    return (u8)uVar2 & 1;
}

unsigned char HalGopSetClkDisable(HalGopIdType_e eGopId, unsigned char bEn)
{
    u32 u32Reg;
    HalRgnCmdqIdType_e local_c;

    local_c = E_HAL_RGN_CMDQ_ID_NUM;
    _HalGopIdTransCmdqID(eGopId,&local_c);
    if (local_c == E_HAL_RGN_CMDQ_DIVP_ID_1)
    {
        u32Reg = 0x1038a4;
    }
    else
    {
        u32Reg = 0x1038c8;
    }
    if (bEn != 0)
    {
        HalRgnRead2Byte(u32Reg);
    }
    return bEn;
}

void HalGopMiuSelect(HalGopIdType_e eGopId, unsigned int *u32BaseAddr)
{
}

void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, short unsigned int u16Xoffset)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_40;
    HalGopShadowConfig_t stCfg;

    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    if ((gbrgndbglv & 1) != 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, in, Xoffset=0x%x \n",__FUNCTION__,0x1a6,eGopId,(u32)u16Xoffset);
    }
    _HalGopIdTransCmdqID(eGopId,&local_40);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        stCfg.u16Msk = 0x3f00;
        stCfg.u32RegType = 1;
        stCfg.u16Val = (u32)u16Xoffset << 8;
        stCfg.u32Reg = uVar1 + GOP_Reg_Base;
        stCfg.eCmdqId = local_40;
        stCfg.eGopId = eGopId;
        stCfg.eGwinId = eGwinId;
        _HalGopShadowHandler(&stCfg);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_40);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId for base addr settings\n",__FUNCTION__,0x1bc);
    }
    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: out \n",__FUNCTION__,0x1bf);
    }
}

void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32BaseAddr)
{
    u16 uVar1;
    u32 GOP_Reg_Base;
    u32 uVar2;
    u32 uVar3;
    HalRgnCmdqIdType_e local_1c;

    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar2 = _HalGopGwinRegBaseShift(eGwinId);
    uVar1 = _HalGopGetMiuAlign(eGopId);
    if (gbrgndbglv & 0x4)
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, in, addr=0x%x \n", __FUNCTION__, 0x1cb, eGopId, u32BaseAddr);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if ((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500) || (GOP_Reg_Base == 0x123800) || (GOP_Reg_Base == 0x122100))
    {
        uVar3 = u32BaseAddr >> (uVar1 & 0xff);
        HalRgnWrite2ByteMsk(uVar2 + GOP_Reg_Base + 2,uVar3,0xffff,local_1c);
        HalRgnWrite2ByteMsk(uVar2 + GOP_Reg_Base + 4,(u16)(uVar3 >> 0x10),0xffff,local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId for base addr settings\n", __FUNCTION__, 473);
}

void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned int u32MemPitch)
{
    u16 uVar1;
    u32 GOP_Reg_Base;
    u32 uVar2;
    HalRgnCmdqIdType_e local_1c;

    local_1c = eGwinId;
    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d\n",__FUNCTION__,0x1e3,(u32)gbrgndbglv << 0x1f,eGopId);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar2 = _HalGopGwinRegBaseShift(eGwinId);
    uVar1 = _HalGopGetMiuAlign(eGopId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + uVar2 + 0xe,(u16)(u32MemPitch >> (uVar1 & 0xff)),0x7ff, local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x1f1);
    }
}

unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId)
{
    u8 bSupport = eGopId <= E_HAL_ISPGOP_ID_3_ST;

    if ((int)((u32)gbrgndbglv << 0x1d) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %hhd\n",__FUNCTION__,bSupport);
    }
    return bSupport;
}

void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, unsigned char **p8Alpha)
{
    switch (enType)
    {
        case E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA0:
            *p8Alpha = &tAlphaVal->u8ConstantAlpahValue;
            break;
        case E_HAL_GOP_GWIN_ALPHA_DEFINE_ALPHA1:
            *p8Alpha = &tAlphaVal->u8Argb1555Alpha1Val;
            break;
        case E_HAL_GOP_GWIN_ALPHA_DEFINE_CONST:
            *p8Alpha = &tAlphaVal->u8ConstantAlpahValue;
            break;
        default:
            break;
    }
}

void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg)
{
    u32 u32Reg;
    u16 u16Val;
    char *pcVar1;
    char *pcVar2;
    HalRgnCmdqIdType_e local_14;

    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        if (ptParamCfg->eDisplayMode == E_HAL_GOP_DISPLAY_MODE_INTERLACE)
        {
            pcVar1 = "INTERLACE";
        }
        else
        {
            pcVar1 = "UNKNOWN";
            if (ptParamCfg->eDisplayMode == E_HAL_GOP_DISPLAY_MODE_PROGRESS)
            {
                pcVar1 = "PROGRESS";
            }
        }
        if (ptParamCfg->eOutFormat == E_HAL_GOP_OUT_FMT_RGB)
        {
            pcVar2 = "RGB";
        }
        else if (ptParamCfg->eOutFormat == E_HAL_GOP_OUT_FMT_YUV)
        {
            pcVar2 = "YUV";
        }
        else
        {
            pcVar2 = "UNKNOWIN";
        }
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, Disp:%s, Out:%s, (%d %d %d %d)\n",__FUNCTION__,0x216,eGopId,pcVar1,pcVar2, (ptParamCfg->tStretchWindow).u16X,(ptParamCfg->tStretchWindow).u16Y, (ptParamCfg->tStretchWindow).u16Width,(ptParamCfg->tStretchWindow).u16Height);
    }
    u32Reg = _HalGopGetBaseAddr(eGopId);
    ptParamCfg->eOutFormat = E_HAL_GOP_OUT_FMT_YUV;
    _HalGopIdTransCmdqID(eGopId,&local_14);
    _HalGopShadowInit(eGopId);
    if ((((u32Reg == 0x123100) || (u32Reg == 0x123400)) || (u32Reg == 0x123700)) || (u32Reg == 0x122000))
    {
        HalRgnWrite2ByteMsk(u32Reg,1,1,local_14);
        HalRgnWrite2ByteMsk(u32Reg,0,1,local_14);
        HalRgnWrite2ByteMsk(u32Reg,(u16)(ptParamCfg->eOutFormat << 10),0x400,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 2,0x4200,0xff00,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 0x1c,((ptParamCfg->tStretchWindow).u16Width >> 1) + 1,0x7ff, local_14);
        if (gGopDmaThd == 0)
        {
            u16Val = 0xd0;
        }
        else
        {
            u16Val = (u16)gGopDmaThd;
        }
        HalRgnWrite2ByteMsk(u32Reg + 0x32,u16Val,0xff,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 0x60,(ptParamCfg->tStretchWindow).u16Width,0xfff,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 0x62,(ptParamCfg->tStretchWindow).u16Height,0xfff,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 100,(ptParamCfg->tStretchWindow).u16X,0xfff,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 0x68,(ptParamCfg->tStretchWindow).u16Y,0xfff,local_14);
        HalRgnWrite2ByteMsk(u32Reg + 0xe0,0,0xc000,local_14);
        _HalGopWriteDoubleBuffer(u32Reg,eGopId,local_14);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x230);
    }
}

void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg)
{
    u16 uVar1;
    u16 uVar2;
    u16 u16Val;
    u16 u16Val_00;
    u16 uVar3;
    u16 uVar4;
    u32 GOP_Reg_Base;
    u32 uVar5;
    HalGopGwinSrcFormat_e HVar6;
    char *pcVar7;
    u32 uVar8;
    HalRgnCmdqIdType_e local_48;
    HalGopShadowConfig_t stCfg;

    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        HVar6 = ptParamCfg->eSrcFmt;
        if (HVar6 == E_HAL_GOP_GWIN_SRC_2266)
        {
            pcVar7 = "RGB1555";
        }
        else if (HVar6 == E_HAL_GOP_GWIN_SRC_ARGB4444)
        {
            pcVar7 = "ARGB4444";
        }
        else if (HVar6 == E_HAL_GOP_GWIN_SRC_I8_PALETTE)
        {
            pcVar7 = "I8_PALETTE";
        }
        else if (HVar6 == E_HAL_GOP_GWIN_SRC_ARGB1555)
        {
            pcVar7 = "ARGB1555";
        }
        else if (HVar6 == E_HAL_GOP_GWIN_SRC_I4_PALETTE)
        {
            pcVar7 = "I4_PALETTE";
        }
        else if (HVar6 == E_HAL_GOP_GWIN_SRC_I2_PALETTE)
        {
            pcVar7 = "I2_PALETTE";
        }
        else
        {
            pcVar7 = "UNKNOWN";
        }
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, Src:%s, (%d %d %d %d), Base:%08x Offset(%04x, %08x)\n",__FUNCTION__,0x246,eGopId,pcVar7, (ptParamCfg->tDispWindow).u16X,(ptParamCfg->tDispWindow).u16Y, (ptParamCfg->tDispWindow).u16Width,(ptParamCfg->tDispWindow).u16Height, ptParamCfg->u32BaseAddr,ptParamCfg->u16Base_XOffset,ptParamCfg->u32Base_YOffset);
    }
    _HalGopGwinShadowInit(eGopId,eGwinId);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar5 = _HalGopGwinRegBaseShift(eGwinId);
    uVar4 = _HalGopGetMiuAlign(eGopId);
    u16Val = (ptParamCfg->tDispWindow).u16Y;
    uVar1 = (ptParamCfg->tDispWindow).u16Height;
    u16Val_00 = (ptParamCfg->tDispWindow).u16X;
    uVar3 = (ptParamCfg->tDispWindow).u16Width;
    _HalGopIdTransCmdqID(eGopId,&local_48);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        stCfg.u16Msk = 0xf0;
        uVar5 = uVar5 + GOP_Reg_Base;
        stCfg.u16Val = (u32)(u8)(char)ptParamCfg->eSrcFmt << 4;
        stCfg.u32RegType = 0;
        stCfg.eCmdqId = local_48;
        stCfg.eGopId = eGopId;
        stCfg.eGwinId = eGwinId;
        stCfg.u32Reg = uVar5;
        _HalGopShadowHandler(&stCfg);
        uVar8 = ptParamCfg->u32BaseAddr >> (uVar4 & 0xff);
        HalRgnWrite2ByteMsk(uVar5 + 2,(u16)uVar8,0xffff,local_48);
        HalRgnWrite2ByteMsk(uVar5 + 4,(u16)(uVar8 >> 0x10),0xfff,local_48);
        HVar6 = ptParamCfg->eSrcFmt;
        uVar2 = (ptParamCfg->tDispWindow).u16Width;
        uVar8 = (u32)uVar2;
        if (HVar6 == E_HAL_GOP_GWIN_SRC_2266)
        {
            uVar8 = uVar8 << 2;
        }
        else if (HVar6 - E_HAL_GOP_GWIN_SRC_ARGB1555 < 2)
        {
            uVar8 = uVar8 << 1;
        }
        else if (HVar6 != E_HAL_GOP_GWIN_SRC_I8_PALETTE)
        {
            if (HVar6 == E_HAL_GOP_GWIN_SRC_I4_PALETTE)
            {
                uVar8 = (u32)(uVar2 >> 1);
            }
            else if (HVar6 == E_HAL_GOP_GWIN_SRC_I2_PALETTE)
            {
                uVar8 = (u32)(uVar2 >> 2);
            }
        }
        HalRgnWrite2ByteMsk(uVar5 + 0xe,(u16)((int)uVar8 >> (uVar4 & 0xff)),0x7ff,local_48);
        stCfg.u16Msk = 0x3fff;
        stCfg.u16Val = (u32)ptParamCfg->u16Base_XOffset << 8 | 0xff;
        stCfg.u32RegType = 1;
        _HalGopShadowHandler(&stCfg);
        HalRgnWrite2ByteMsk(uVar5 + 6,u16Val_00,0xfff,local_48);
        HalRgnWrite2ByteMsk(uVar5 + 8,uVar3 + u16Val_00,0xfff,local_48);
        HalRgnWrite2ByteMsk(uVar5 + 10,u16Val,0xfff,local_48);
        HalRgnWrite2ByteMsk(uVar5 + 0xc,uVar1 + u16Val,0xfff,local_48);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_48);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x278);
    }
}

void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg)
{
    u32 GOP_Reg_Base;
    HalGopIdType_e HVar1;
    HalGopWindowType_t *local_14;

    HVar1 = eGopId;
    local_14 = ptSrcWinCfg;
    if (gbrgndbglv & 0x1)
    {
        CamOsPrintf("\0017[GOP]%s %d\n",__FUNCTION__,0x280);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId,(HalRgnCmdqIdType_e *)&local_14);
    if (((GOP_Reg_Base == 0x123100) || (GOP_Reg_Base == 0x123400)) || (GOP_Reg_Base == 0x123700) || (GOP_Reg_Base == 0x122000))
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x1c,(ptSrcWinCfg->u16Width >> 1) + 1,0x7ff, (HalRgnCmdqIdType_e)local_14);
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x60,ptSrcWinCfg->u16Width,0xffff, (HalRgnCmdqIdType_e)local_14);
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x62,ptSrcWinCfg->u16Height,0xffff, (HalRgnCmdqIdType_e)local_14);
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 100,ptSrcWinCfg->u16X,0xffff,(HalRgnCmdqIdType_e)local_14);
        HalRgnWrite2ByteMsk(GOP_Reg_Base + 0x68,ptSrcWinCfg->u16Y,0xffff,(HalRgnCmdqIdType_e)local_14);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,(HalRgnCmdqIdType_e)local_14);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x291);
    }
}

void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt)
{
    u16 uVar1;
    u16 uVar2;
    u16 u16Val;
    u16 u16Val_00;
    u32 GOP_Reg_Base;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    HalGopIdType_e HVar6;
    HalRgnCmdqIdType_e local_24;

    HVar6 = eGopId;
    local_24 = eGwinId;
    if (gbrgndbglv & 0x1)
    {
        CamOsPrintf("\0017[GOP]%s %d\n",__FUNCTION__,0x29c);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar3 = _HalGopGwinRegBaseShift(eGwinId);
    u16Val = ptGwinCfg->u16X;
    u16Val_00 = ptGwinCfg->u16Y;
    uVar1 = ptGwinCfg->u16Width;
    uVar2 = ptGwinCfg->u16Height;
    _HalGopIdTransCmdqID(eGopId,&local_24);

    if (GOP_Reg_Base == 0x123200 || GOP_Reg_Base == 0x123500 || GOP_Reg_Base == 0x123800 || GOP_Reg_Base == 0x122100)
    {
        iVar5 = uVar3 + GOP_Reg_Base;
        HalRgnWrite2ByteMsk(iVar5 + 6,u16Val,0xfff,local_24);
        HalRgnWrite2ByteMsk(iVar5 + 8,(uVar1 + u16Val) - 1,0xfff,local_24);
        HalRgnWrite2ByteMsk(iVar5 + 10,u16Val_00,0xfff,local_24);
        HalRgnWrite2ByteMsk(iVar5 + 0xc,(uVar2 + u16Val_00) - 1,0xfff,local_24);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_24);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x2af);
    }
}

void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_38;
    HalGopShadowConfig_t stCfg;

    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d\n",__FUNCTION__,0x2b9);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_38);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        stCfg.u16Msk = 0xf0;
        stCfg.u16Val = eSrcFmt << 4;
        stCfg.u32Reg = uVar1 + GOP_Reg_Base;
        stCfg.eCmdqId = local_38;
        stCfg.u32RegType = 0;
        stCfg.eGopId = eGopId;
        stCfg.eGwinId = eGwinId;
        _HalGopShadowHandler(&stCfg);
        stCfg.eGwinId = E_HAL_GOP_GWIN_ID_0;
        stCfg.u32Reg = GOP_Reg_Base;
        _HalGopShadowHandler(&stCfg);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_38);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x2d5);
    }
}

void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, unsigned char Alpha)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_40;
    HalGopShadowConfig_t stCfg;

    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, bConstantAlpha:%d, Alpha:%x\n",__FUNCTION__,0x2e2,eGopId,bConstantAlpha,(u32)Alpha);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_40);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        stCfg.u16Val = 2;
        stCfg.u16Msk = 2;
        if (bConstantAlpha != 0)
        {
            stCfg.u16Val = 0;
        }
        stCfg.u32RegType = 0;
        stCfg.u32Reg = uVar1 + GOP_Reg_Base;
        stCfg.eCmdqId = local_40;
        stCfg.eGopId = eGopId;
        stCfg.eGwinId = eGwinId;
        _HalGopShadowHandler(&stCfg);
        if (bConstantAlpha != 0)
        {
            stCfg.u16Msk = 0xff;
            stCfg.u32RegType = 1;
            stCfg.u16Val = (u32)Alpha;
            _HalGopShadowHandler(&stCfg);
        }
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_40);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x306);
    }
}

void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU)
{
    u8 bVar1;
    u32 u32Reg;
    u32 u32Reg_00;
    u16 u16Mask;
    HalRgnCmdqIdType_e local_1c;

    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, bEn:%d, (R=%x, G=%x, B=%x)\n", __FUNCTION__, 785, eGopId, ptCfg->bEn, ptCfg->u8R, ptCfg->u8G, ptCfg->u8B);
    u32Reg = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if (bVYU == 0)
    {
        if (((u32Reg == 0x123100) || (u32Reg == 0x123400)) || (u32Reg == 0x123700) || (u32Reg == 0x122000))
        {
            u16Mask = 0x820;
            if (ptCfg->bEn == 0)
            {
                bVar1 = 0;
                u32Reg_00 = u32Reg;
            }
            else
            {
                HalRgnWrite2ByteMsk(u32Reg,0x800,0x820,local_1c);
                HalRgnWrite2ByteMsk(u32Reg + 0x48,((u16)((u8)(ptCfg->u8G) << 8) | (u8)(ptCfg->u8B)),0xffff,local_1c);
                _HalGopSetShadow(eGopId,E_HAL_GOP_GWIN_ID_0,3,((u16)((u8)(ptCfg->u8G) << 8) | (u8)(ptCfg->u8B)));
                u16Mask = 0xff;
                bVar1 = ptCfg->u8R;
                u32Reg_00 = u32Reg + 0x4a;
            }
            HalRgnWrite2ByteMsk(u32Reg_00,bVar1,u16Mask,local_1c);
            _HalGopWriteDoubleBuffer(u32Reg,eGopId,local_1c);
        }
        else
            CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 820);
    }
}

void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg)
{
    u32 uVar1;
    u32 u32Reg;

    uVar1 = _HalGopGetBaseAddr(eGopId);
    if ((((uVar1 != 0x123100) && (uVar1 != 0x123400)) && (uVar1 != 0x123700)) && (uVar1 != 0x122000))
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x35b);
        return;
    }
    u32Reg = uVar1 + 10;
    HalRgnWrite2ByteMsk(uVar1 + 0xfe,0x200,0x200,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(u32Reg,0,0x3000,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(uVar1 + 6,((u16)((u8)(ptCfg->u8G) << 8) | (u8)(ptCfg->u8B)),0xffff,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(uVar1 + 8,((u16)((u8)(ptCfg->u8A) << 8) | (u8)(ptCfg->u8R)),0xffff,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(u32Reg,(u16)ptCfg->u8Idx,0xff,E_HAL_RGN_CMDQ_ID_NUM);
    if ((ptCfg->u8Idx == 0) && ((int)((u32)gbrgndbglv << 0x1f) < 0))
    {
        CamOsPrintf("\0017[GOP]%s %d\n",__FUNCTION__,0x351);
    }
    HalRgnWrite2ByteMsk(u32Reg,0x100,0x100,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(u32Reg,0,0x100,E_HAL_RGN_CMDQ_ID_NUM);
    HalRgnWrite2ByteMsk(uVar1 + 0xfe,0,0x200,E_HAL_RGN_CMDQ_ID_NUM);
}

unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt)
{
    return bEn;
}

void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 870);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base, bInv ? 0x8000 : 0x0000, 0x8000, eCmdqId);

    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopBindOsd(HalGopIdType_e eGopId)
{

}

void HalGopEnsureIdle(HalGopIdType_e eGopId)
{
}

void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_38;
    HalGopShadowConfig_t stCfg;

    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: Set GopId=%d GwinId=%d enable_GOP = [%d]\n",__FUNCTION__,0x37b,eGopId,eGwinId,bEn);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_38);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        stCfg.u16Msk = 1;
        stCfg.u32RegType = 0;
        stCfg.u16Val = (u32)(bEn != 0);
        stCfg.u32Reg = uVar1 + GOP_Reg_Base;
        stCfg.eCmdqId = local_38;
        stCfg.eGopId = eGopId;
        stCfg.eGwinId = eGwinId;
        _HalGopShadowHandler(&stCfg);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_38);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x393);
    }
}

void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, unsigned char u8AlphaVal)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_40;
    HalGopShadowConfig_t stCfg;

    if ((int)((u32)gbrgndbglv << 0x1f) < 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: Set GopId=%d GwinId=%d, argb1555 alpha type=%d, val=%d\n",__FUNCTION__,0x39d,eGopId,eGwinId,eAlphaType, (u32)u8AlphaVal);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_40);
    if ((((GOP_Reg_Base == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123800)) || (GOP_Reg_Base == 0x122100))
    {
        if (eAlphaType == E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0)
        {
            stCfg.u32Reg = uVar1 + GOP_Reg_Base;
            stCfg.u16Msk = 0xff;
            stCfg.u32RegType = 1;
            stCfg.eCmdqId = local_40;
            stCfg.eGopId = eGopId;
            stCfg.eGwinId = eGwinId;
            stCfg.u16Val = (u32)u8AlphaVal;
            _HalGopShadowHandler(&stCfg);
        }
        else if (eAlphaType == E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1)
        {
            HalRgnWrite2ByteMsk(GOP_Reg_Base + uVar1 + 0x12,(u16)u8AlphaVal,0xff,local_40);
        }
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_40);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n",__FUNCTION__,0x3bc);
    }
}

void HalGopInit(void)
{
    __memzero(gGoppfForSet,4);
}

unsigned char HalGopQuery(void *pQF)
{
    unsigned char bRet = TRUE;
    HalGopQueryFuncConfig_t *pQFunc = (HalGopQueryFuncConfig_t *)pQF;

    if (pQFunc->stInQ.enQF < E_HAL_QUERY_GOP_MAX)
    {
        pQFunc->stOutQ.pfForSet = gGoppfForSet[pQFunc->stInQ.enQF];
        pQFunc->stOutQ.pfForPatch = NULL;
    }
    if (pQFunc->stOutQ.pfForSet != NULL)
    {
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_GOP_OK;
    }
    else
        pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_GOP_NOTSUPPORT;
    return bRet;
}
