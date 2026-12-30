#include "cam_os_wrapper.h"
#include "../../../drv/inc/linux/rgn_debug.h"
#include "../inc/hal_rgn_common.h"
#include "../../common/hal_rgn_if.h"
#include "../inc/hal_gop.h"
#include "../../common/hal_gop_if.h"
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
u16 _HalGopGetDoubleRW(HalGopIdType_e eGopId);
void _HalGopWriteDoubleBuffer(u32 GOP_Reg_Base, HalGopIdType_e eGopId, HalRgnCmdqIdType_e eCmdqId);
u32 _HalGopGetBaseAddr(HalGopIdType_e eGopId);
u32 _HalGopGwinRegBaseShift(HalGopGwinIdType_e eGwinId);
u16 _HalGopGetMiuAlign(HalGopIdType_e eGopId);
void HalGopGetClkNum(HalGopIdType_e eGopId, u32 *u32clknum);
unsigned char HalGopSetClkEnable(HalGopIdType_e eGopId);
unsigned char HalGopSetClkDisable(HalGopIdType_e eGopId, unsigned char bEn);
void HalGopMiuSelect(HalGopIdType_e eGopId, u32 *u32BaseAddr);
void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, u16 u16Xoffset);
void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, u32 u32BaseAddr);
void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, u32 u32MemPitch);
unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId);
void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, u8 **p8Alpha);
void HalGopUpdateParam(HalGopIdType_e eGopId, HalGopParamConfig_t *ptParamCfg);
void HalGopUpdateGwinParam(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinParamConfig_t *ptParamCfg);
void HalGopSetStretchWindowSize(HalGopIdType_e eGopId, HalGopWindowType_t *ptSrcWinCfg, HalGopWindowType_t *ptDstWinCfg);
void HalGopSetGwinSize(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopWindowType_t *ptGwinCfg, HalGopGwinSrcFormat_e eSrcFmt);
void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt);
void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, u8 Alpha);
void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU);
void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg);
unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt);
void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv);
void HalGopBindOsd(HalGopIdType_e eGopId);
void HalGopEnsureIdle(HalGopIdType_e eGopId);
void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn);
void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, u8 u8AlphaVal);
void HalGopInit(void);
unsigned char HalGopQuery(void *pQF);

HalGopWrRegType_e _eGopWrRegMd = E_HAL_GOP_ALLBANK_DOUBLE_WR;

void (*gGoppfForSet[E_HAL_QUERY_GOP_MAX])(HalGopIdType_e, void *);

void (*gGoppfForSet[1])(HalGopIdType_e, void *);

unsigned char _HalGopIdTransCmdqID(HalGopIdType_e eGopId, HalRgnCmdqIdType_e *pCmdqId)
{
    HalRgnCmdqIdType_e HVar1;

    if (eGopId >= (E_HAL_ISPGOP_ID_12|E_HAL_ISPGOP_ID_01))
    {
        if (2 < eGopId - E_HAL_ISPGOP_ID_20)
        {
            *pCmdqId = E_HAL_RGN_CMDQ_ID_NUM;
            CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x8f);
            return 0;
        }
        if (geGopOsdFlag & 0x10)
        {
            *pCmdqId = E_HAL_RGN_CMDQ_DIVP_ID_1;
            return 1;
        }
        HVar1 = E_HAL_RGN_CMDQ_VPE_ID_0;
        if (geGopOsdFlag & 0x20)
            HVar1 = E_HAL_RGN_CMDQ_LDC_ID_2;
    }
    else
    {
        if (eGopId + ~E_HAL_ISPGOP_ID_02 < 0xd)
        {
            *pCmdqId = E_HAL_RGN_CMDQ_ID_NUM;
            CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x8f);
            return 0;
        }
        HVar1 = E_HAL_RGN_CMDQ_VPE_ID_0;
    }
    *pCmdqId = HVar1;
    return 1;
}

u16 _HalGopGetDoubleRW(HalGopIdType_e eGopId)
{
    u16 uVar1;
    HalGopWrRegType_e HVar2;

    HVar2 = _eGopWrRegMd;
    if (_eGopWrRegMd == E_HAL_GOP_FORCE_WR)
        return HVar2;
    if (_eGopWrRegMd == E_HAL_GOP_ALLBANK_DOUBLE_WR)
        return HVar2;
    if (eGopId >> 4 == 0)
        return E_HAL_GOP_ONEBANK_DOUBLE_WR;
    uVar1 = 0x403;
    if (eGopId >> 4 != 1)
        return 0x406;
    return uVar1;
}

void _HalGopWriteDoubleBuffer(u32 GOP_Reg_Base, HalGopIdType_e eGopId, HalRgnCmdqIdType_e eCmdqId)
{
    MS_U16 GOP_Reg_DB;

    GOP_Reg_DB = _HalGopGetDoubleRW(eGopId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0, 0x0F00, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, GOP_Reg_DB, 0x0F0F, eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base + 0xFE, 0, 0x0F00, eCmdqId);
}

u32 _HalGopGetBaseAddr(HalGopIdType_e gop_id)
{
	switch (gop_id) {
	case 0x00:
		return 0x123100;
	case 0x01:
		return 0x123200;
	case 0x02:
		return 0x123300;
	case 0x10:
		return 0x123400;
	case 0x11:
		return 0x123500;
	case 0x12:
		return 0x123600;
	case 0x20:
		return 0x123700;
	case 0x21:
		return 0x123800;
	case 0x22:
		return 0x123900;
	}
	CamOsPrintf(KERN_WARNING "[%s]Wrong eGopId=%d", __func__, gop_id);
	CamOsPanic("");
	return 0x123100;
}

u32 _HalGopGwinRegBaseShift(HalGopGwinIdType_e eGwinId)
{
    MS_U32 u32RegBaseShift = 0;

    switch (eGwinId)
    {
        case E_HAL_GOP_GWIN_ID_0:
            u32RegBaseShift = 0x00;
            break;
        case E_HAL_GOP_GWIN_ID_1:
            u32RegBaseShift = 0x20;
            break;
        case E_HAL_GOP_GWIN_ID_2:
            u32RegBaseShift = 0x40;
            break;
        case E_HAL_GOP_GWIN_ID_3:
            u32RegBaseShift = 0x60;
            break;
        case E_HAL_GOP_GWIN_ID_4:
            u32RegBaseShift = 0x00;
            break;
        case E_HAL_GOP_GWIN_ID_5:
            u32RegBaseShift = 0x20;
            break;
        case E_HAL_GOP_GWIN_ID_6:
            u32RegBaseShift = 0x40;
            break;
        case E_HAL_GOP_GWIN_ID_7:
            u32RegBaseShift = 0x60;
            break;
        default:
            HALRGNERR("[%s]Wrong eGwinId=%d", __FUNCTION__, eGwinId);
            CamOsPanic("");
            break;
    }
    return u32RegBaseShift;
}

u16 _HalGopGetMiuAlign(HalGopIdType_e eGopId)
{
    if (eGopId >= (E_HAL_ISPGOP_ID_12|E_HAL_ISPGOP_ID_01))
    {
        if (eGopId - E_HAL_ISPGOP_ID_20 < 3)
            return 4;
    }
    else if (0xc < eGopId + ~E_HAL_ISPGOP_ID_02)
        return 4;
    CamOsPrintf("\0014[%s]Wrong eGopId=%d", __FUNCTION__, eGopId);
    CamOsPanic("");
    return 4;
}

void HalGopGetClkNum(HalGopIdType_e eGopId, u32 *u32clknum)
{
    u32 * local_14;

    if (_HalGopIdTransCmdqID(eGopId,(HalRgnCmdqIdType_e *)&local_14) == 0)
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x16b);
        *u32clknum = 0;
    }
    else
        *u32clknum = (local_14 == (u32 *)0x2) ? 3 : (local_14 == (u32 *)0x1) ? 2 : 1;
}

unsigned char HalGopSetClkEnable(HalGopIdType_e eGopId)
{
    u16 uVar1;
    u32 u32Reg;
    HalRgnCmdqIdType_e local_14;

    local_14 = E_HAL_RGN_CMDQ_ID_NUM;
    _HalGopIdTransCmdqID(eGopId,&local_14);
    if (local_14 != E_HAL_RGN_CMDQ_DIVP_ID_1)
    {
        u32Reg = 0x1038a6;
        if (local_14 != E_HAL_RGN_CMDQ_LDC_ID_2)
            u32Reg = 0x1038c8;
    }
    else
        u32Reg = 0x1038a4;
    local_14 = E_HAL_RGN_CMDQ_ID_NUM;
    uVar1 = HalRgnRead2Byte(u32Reg);
    if (uVar1 & 0x1)
        HalRgnWrite2ByteMsk(u32Reg,0,1,local_14);
    return uVar1 & 1;
}

unsigned char HalGopSetClkDisable(HalGopIdType_e eGopId, unsigned char bEn)
{
    u32 u32Reg;
    HalRgnCmdqIdType_e local_c;

    local_c = E_HAL_RGN_CMDQ_ID_NUM;
    _HalGopIdTransCmdqID(eGopId,&local_c);
    if (local_c != E_HAL_RGN_CMDQ_DIVP_ID_1)
    {
        u32Reg = 0x1038a6;
        if (local_c != E_HAL_RGN_CMDQ_LDC_ID_2)
            u32Reg = 0x1038c8;
    }
    else
        u32Reg = 0x1038a4;
    if (bEn != 0)
        HalRgnRead2Byte(u32Reg);
    return bEn;
}

void HalGopMiuSelect(HalGopIdType_e eGopId, u32 *u32BaseAddr)
{
}

void HalGopUpdateBaseXoffset(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, u16 u16Xoffset)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    u32 uVar3;
    HalGopIdType_e HVar4;
    HalGopIdType_e HVar6;
    HalRgnCmdqIdType_e local_1c;

    HVar6 = ((HalGopIdType_e)u16Xoffset);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    if ((gbrgndbglv & 1) != 0)
    {
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, in, Xoffset=0x%x \n", __FUNCTION__, 0x1b4, eGopId, ((HalGopIdType_e)u16Xoffset));
        HVar4 = ((HalGopIdType_e)u16Xoffset);
    }
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    uVar3 = GOP_Reg_Base & 0xfffffeff;
    if ((((uVar3 == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || (uVar3 == 0x123800))
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + uVar1 + 0x10,u16Xoffset << 8,0x3f00,local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId for base addr settings\n", __FUNCTION__, 0x1ca);
    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[GOP]%s %d: out \n", __FUNCTION__, 0x1cd);
}

void HalGopUpdateBase(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, u32 u32BaseAddr)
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
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, in, addr=0x%x \n", __FUNCTION__, 0x1d9, eGopId, u32BaseAddr);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    uVar3 = GOP_Reg_Base & 0xfffffeff;
    if ((((uVar3 == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || (uVar3 == 0x123800))
    {
        uVar3 = u32BaseAddr >> (uVar1 & 0xff);
        HalRgnWrite2ByteMsk(uVar2 + GOP_Reg_Base + 2,uVar3,0xffff,local_1c);
        HalRgnWrite2ByteMsk(uVar2 + GOP_Reg_Base + 4,(u16)(uVar3 >> 0x10),0xffff,local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId for base addr settings\n", __FUNCTION__, 0x1e7);
}

void HalGopSetGwinMemPitchDirect(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, u32 u32MemPitch)
{
    u16 uVar1;
    u32 GOP_Reg_Base;
    u32 uVar2;
    HalRgnCmdqIdType_e local_1c;

    local_1c = eGwinId;
    if (gbrgndbglv & 0x1)
    {
        CamOsPrintf("\0017[GOP]%s %d\n","HalGopSetGwinMemPitchDirect",0x1f1);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar2 = _HalGopGwinRegBaseShift(eGwinId);
    uVar1 = _HalGopGetMiuAlign(eGopId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if (((((GOP_Reg_Base & 0xfffffeff) == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || ((GOP_Reg_Base & 0xfffffeff) == 0x123800))
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + uVar2 + 0xe,(u16)(u32MemPitch >> (uVar1 & 0xff)),0x7ff, local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n","HalGopSetGwinMemPitchDirect",0x1ff);
    }
}

unsigned char HalGopCheckIdSupport(HalGopIdType_e eGopId)
{
    if (gbrgndbglv & 0x4)
    {
        CamOsPrintf("\0017[GOP]%s %hhd\n",__FUNCTION__, eGopId < (E_HAL_ISPGOP_ID_22|E_HAL_ISPGOP_ID_01));
    }
    return eGopId < (E_HAL_ISPGOP_ID_22|E_HAL_ISPGOP_ID_01);
}

void HalGopSetAlphaPointVal(HalGopGwinAlphaDef_e enType, HalGopGwinAlphaVal_t *tAlphaVal, u8 **p8Alpha)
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
    u16 uVar1;
    unsigned long uVar2;
    char *pcVar3;
    char *pcVar4;
    HalRgnCmdqIdType_e local_1c;

    if (gbrgndbglv & 0x1)
    {
        if (ptParamCfg->eDisplayMode != E_HAL_GOP_DISPLAY_MODE_INTERLACE)
        {
            pcVar4 = "PROGRESS";
            if (ptParamCfg->eDisplayMode != E_HAL_GOP_DISPLAY_MODE_PROGRESS)
                pcVar4 = "UNKNOWN";
        }
        else
            pcVar4 = "INTERLACE";
        if (ptParamCfg->eOutFormat != E_HAL_GOP_OUT_FMT_RGB)
        {
            pcVar3 = "YUV";
            if (ptParamCfg->eOutFormat != E_HAL_GOP_OUT_FMT_YUV)
                pcVar3 = "UNKNOWIN";
        }
        else
            pcVar3 = "RGB";
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, Disp:%s, Out:%s, (%d %d %d %d)\n", __FUNCTION__, 0x21f, eGopId, pcVar4, pcVar3, (ptParamCfg->tStretchWindow).u16X, (ptParamCfg->tStretchWindow).u16Y, (ptParamCfg->tStretchWindow).u16Width, (ptParamCfg->tStretchWindow).u16Height);
    }
    u32Reg = _HalGopGetBaseAddr(eGopId);
    ptParamCfg->eOutFormat = E_HAL_GOP_OUT_FMT_YUV;
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if (((u32Reg == 0x123100) || (u32Reg == 0x123400)) || (u32Reg == 0x123700))
    {
        HalRgnWrite2ByteMsk(u32Reg,1,1,local_1c);
        HalRgnWrite2ByteMsk(u32Reg,0,1,local_1c);
        uVar1 = (u16)((ptParamCfg->eOutFormat & 0xffff) << 10);
        HalRgnWrite2ByteMsk(u32Reg,(local_1c - E_HAL_RGN_CMDQ_DIVP_ID_1 < 2) ? uVar1 | 0x4000 : uVar1 | 0x4002,0x4402,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 4,0,0x40,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 4,0x80,0x80,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 0x1c,(ptParamCfg->tStretchWindow).u16Width >> 1,0x7ff,local_1c);
        uVar2 = gGopDmaThd;
        if (gGopDmaThd == 0)
            uVar2 = 0x40;
        HalRgnWrite2ByteMsk(u32Reg + 0x32,uVar2,0xff,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 0x60,(ptParamCfg->tStretchWindow).u16Width,0xfff,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 0x62,(ptParamCfg->tStretchWindow).u16Height,0xfff,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 100,(ptParamCfg->tStretchWindow).u16X,0xfff,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 0x68,(ptParamCfg->tStretchWindow).u16Y,0xfff,local_1c);
        HalRgnWrite2ByteMsk(u32Reg + 0xe0,0,0xc000,local_1c);
        _HalGopWriteDoubleBuffer(u32Reg,eGopId,local_1c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x25a);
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
    HalRgnCmdqIdType_e local_2c;

    if (gbrgndbglv & 0x1)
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
        else if (HVar6 != E_HAL_GOP_GWIN_SRC_I4_PALETTE)
        {
            pcVar7 = "I2_PALETTE";
            if (HVar6 != E_HAL_GOP_GWIN_SRC_I2_PALETTE)
                pcVar7 = "UNKNOWN";
        }
        else
            pcVar7 = "I4_PALETTE";
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, Src:%s, (%d %d %d %d), Base:%08x Offset(%04x, %08x)\n", __FUNCTION__, 0x26c, eGopId, pcVar7, (ptParamCfg->tDispWindow).u16X, (ptParamCfg->tDispWindow).u16Y, (ptParamCfg->tDispWindow).u16Width, (ptParamCfg->tDispWindow).u16Height, ptParamCfg->u32BaseAddr, ptParamCfg->u16Base_XOffset, ptParamCfg->u32Base_YOffset);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar5 = _HalGopGwinRegBaseShift(eGwinId);
    uVar4 = _HalGopGetMiuAlign(eGopId);
    u16Val = (ptParamCfg->tDispWindow).u16Y;
    uVar1 = (ptParamCfg->tDispWindow).u16Height;
    u16Val_00 = (ptParamCfg->tDispWindow).u16X;
    uVar3 = (ptParamCfg->tDispWindow).u16Width;
    _HalGopIdTransCmdqID(eGopId,&local_2c);
    if (((((GOP_Reg_Base & 0xfffffeff) == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || ((GOP_Reg_Base & 0xfffffeff) == 0x123800))
    {
        uVar5 = uVar5 + GOP_Reg_Base;
        HalRgnWrite2ByteMsk(uVar5,(u16)(u8)(s8)ptParamCfg->eSrcFmt << 4,0xf0,local_2c);
        uVar8 = ptParamCfg->u32BaseAddr >> (uVar4 & 0xff);
        HalRgnWrite2ByteMsk(uVar5 + 2,uVar8,0xffff,local_2c);
        HalRgnWrite2ByteMsk(uVar5 + 4,(u16)(uVar8 >> 0x10),0xfff,local_2c);
        HVar6 = ptParamCfg->eSrcFmt;
        uVar2 = (ptParamCfg->tDispWindow).u16Width;
        uVar8 = uVar2;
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
                uVar8 = (uVar2 >> 1);
            }
            else if (HVar6 == E_HAL_GOP_GWIN_SRC_I2_PALETTE)
                uVar8 = (uVar2 >> 2);
        }
        HalRgnWrite2ByteMsk(uVar5 + 0xe,(u16)(uVar8 >> (uVar4 & 0xff)),0x7ff,local_2c);
        HalRgnWrite2ByteMsk(uVar5 + 0x10,ptParamCfg->u16Base_XOffset << 8 | 0xff,0x3fff,local_2c);
        HalRgnWrite2ByteMsk(uVar5 + 6,u16Val_00,0xfff,local_2c);
        HalRgnWrite2ByteMsk(uVar5 + 8,uVar3 + u16Val_00,0xfff,local_2c);
        HalRgnWrite2ByteMsk(uVar5 + 10,u16Val,0xfff,local_2c);
        HalRgnWrite2ByteMsk(uVar5 + 0xc,uVar1 + u16Val,0xfff,local_2c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_2c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x2a6);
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
        CamOsPrintf("\0017[GOP]%s %d\n","HalGopSetStretchWindowSize",0x2ae);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId,(HalRgnCmdqIdType_e *)&local_14);
    if (((GOP_Reg_Base == 0x123100) || (GOP_Reg_Base == 0x123400)) || (GOP_Reg_Base == 0x123700))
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
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n","HalGopSetStretchWindowSize",0x2bf);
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
        CamOsPrintf("\0017[GOP]%s %d\n","HalGopSetGwinSize",0x2ca);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar3 = _HalGopGwinRegBaseShift(eGwinId);
    u16Val = ptGwinCfg->u16X;
    u16Val_00 = ptGwinCfg->u16Y;
    uVar1 = ptGwinCfg->u16Width;
    uVar2 = ptGwinCfg->u16Height;
    _HalGopIdTransCmdqID(eGopId,&local_24);
    uVar4 = GOP_Reg_Base & 0xfffffeff;
    if ((((uVar4 == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || (uVar4 == 0x123800))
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
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n","HalGopSetGwinSize",0x2dd);
    }
}

void HalGopSetGwinSrcFmt(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinSrcFormat_e eSrcFmt)
{
    u32 uVar1;
    u32 uVar2;
    u16 u16Val;
    HalGopIdType_e eGopId_00;
    HalGopGwinIdType_e HVar4;
    HalGopIdType_e eGopId_01;
    HalRgnCmdqIdType_e local_1c;

    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[GOP]%s %d\n", __FUNCTION__, 0x2e9);
    eGopId_01 = eGopId & 0xf0 | E_HAL_ISPGOP_ID_01;
    uVar1 = _HalGopGetBaseAddr(eGopId_01);
    _HalGopIdTransCmdqID(eGopId_01,&local_1c);
    for (HVar4 = E_HAL_GOP_GWIN_ID_0; HVar4 < E_HAL_GOP_GWIN_ID_4; HVar4 += E_HAL_GOP_GWIN_ID_1)
    {
        uVar2 = _HalGopGwinRegBaseShift(HVar4);
        u16Val = (u16)(eSrcFmt << 4);
        HalRgnWrite2ByteMsk(uVar2 + uVar1,u16Val,0xf0,local_1c);
    }
    eGopId_00 = eGopId & 0xf0 | E_HAL_ISPGOP_ID_02;
    _HalGopWriteDoubleBuffer(uVar1,eGopId_01,local_1c);
    uVar1 = _HalGopGetBaseAddr(eGopId_00);
    _HalGopIdTransCmdqID(eGopId_00,&local_1c);
    for (HVar4 = E_HAL_GOP_GWIN_ID_4; HVar4 < E_HAL_GOP_GWIN_ID_NUM; HVar4 += E_HAL_GOP_GWIN_ID_1)
    {
        uVar2 = _HalGopGwinRegBaseShift(HVar4);
        HalRgnWrite2ByteMsk(uVar2 + uVar1,u16Val,0xf0,local_1c);
    }
    _HalGopWriteDoubleBuffer(uVar1,eGopId_00,local_1c);
}

void HalGopSetAlphaBlending(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bConstantAlpha, u8 Alpha)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    u32 uVar4;
    HalGopIdType_e HVar5;
    HalRgnCmdqIdType_e HVar6;
    HalGopIdType_e HVar7;
    HalRgnCmdqIdType_e local_1c;

    HVar7 = ((HalGopIdType_e)bConstantAlpha);
    local_1c = ((HalRgnCmdqIdType_e)Alpha);
    if (gbrgndbglv & 0x1)
    {
        HVar5 = ((HalGopIdType_e)bConstantAlpha);
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, bConstantAlpha:%d, Alpha:%x\n", __FUNCTION__, 0x30e, eGopId, ((HalGopIdType_e)bConstantAlpha), ((HalRgnCmdqIdType_e)Alpha));
        HVar6 = ((HalRgnCmdqIdType_e)Alpha);
    }
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    uVar4 = GOP_Reg_Base & 0xfffffeff;
    if ((((uVar4 == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || (uVar4 == 0x123800))
    {
        HalRgnWrite2ByteMsk(uVar1 + GOP_Reg_Base,(((HalGopIdType_e)bConstantAlpha) == E_HAL_ISPGOP_ID_00) ? 2 : 0,2,local_1c);
        if (((HalGopIdType_e)bConstantAlpha) != E_HAL_ISPGOP_ID_00)
            HalRgnWrite2ByteMsk(uVar1 + GOP_Reg_Base + 0x10,Alpha,0xff,local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x332);
}

void HalGopSetColorKey(HalGopIdType_e eGopId, HalGopColorKeyConfig_t *ptCfg, unsigned char bVYU)
{
    u8 bVar1;
    u32 u32Reg;
    u32 u32Reg_00;
    u16 u16Mask;
    HalRgnCmdqIdType_e local_1c;

    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[GOP]%s %d: Id:%02x, bEn:%d, (R=%x, G=%x, B=%x)\n", __FUNCTION__, 0x33c, eGopId, ptCfg->bEn, ptCfg->u8R, ptCfg->u8G, ptCfg->u8B);
    u32Reg = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if (bVYU == 0)
    {
        if (((u32Reg == 0x123100) || (u32Reg == 0x123400)) || (u32Reg == 0x123700))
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
                u16Mask = 0xff;
                bVar1 = ptCfg->u8R;
                u32Reg_00 = u32Reg + 0x4a;
            }
            HalRgnWrite2ByteMsk(u32Reg_00,bVar1,u16Mask,local_1c);
            _HalGopWriteDoubleBuffer(u32Reg,eGopId,local_1c);
        }
        else
            CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x35f);
    }
}

void HalGopSetPaletteRiu(HalGopIdType_e eGopId, HalGopPaletteConfig_t *ptCfg)
{
    u32 uVar1;
    u32 u32Reg;
    HalGopPaletteConfig_t *local_1c[2];

    _HalGopIdTransCmdqID(eGopId,(HalRgnCmdqIdType_e *)local_1c);
    uVar1 = _HalGopGetBaseAddr(eGopId);
    if (((uVar1 == 0x123100) || (uVar1 == 0x123400)) || (uVar1 == 0x123700))
    {
        HalRgnWrite2ByteMsk(uVar1 + 0xfe,0x200,0x200,E_HAL_RGN_CMDQ_ID_NUM);
        if (ptCfg->u8Idx == 0)
            HalRgnWrite2ByteMsk(uVar1 + 0x20,(local_1c[0] == (HalGopPaletteConfig_t *)0x1) ? 0 : (local_1c[0] == (HalGopPaletteConfig_t *)0x2) ? 0x4000 : 0x2000,0x7800,E_HAL_RGN_CMDQ_ID_NUM);
        u32Reg = uVar1 + 10;
        HalRgnWrite2ByteMsk(u32Reg,0,0x3000,E_HAL_RGN_CMDQ_ID_NUM);
        HalRgnWrite2ByteMsk(uVar1 + 6,((u16)((u8)(ptCfg->u8G) << 8) | (u8)(ptCfg->u8B)),0xffff,E_HAL_RGN_CMDQ_ID_NUM);
        HalRgnWrite2ByteMsk(uVar1 + 8,((u16)((u8)(ptCfg->u8A) << 8) | (u8)(ptCfg->u8R)),0xffff,E_HAL_RGN_CMDQ_ID_NUM);
        HalRgnWrite2ByteMsk(u32Reg,ptCfg->u8Idx,0xff,E_HAL_RGN_CMDQ_ID_NUM);
        if ((ptCfg->u8Idx == 0) && ((gbrgndbglv & 0x1) != 0))
            CamOsPrintf("\0017[GOP]%s %d\n", __FUNCTION__, 0x38f);
        HalRgnWrite2ByteMsk(u32Reg,0x100,0x100,E_HAL_RGN_CMDQ_ID_NUM);
        HalRgnWrite2ByteMsk(u32Reg,0,0x100,E_HAL_RGN_CMDQ_ID_NUM);
        HalRgnWrite2ByteMsk(uVar1 + 0xfe,0,0x200,E_HAL_RGN_CMDQ_ID_NUM);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x399);
}

unsigned char HalGopCheckAlphaZeroOpaque(HalGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, HalGopGwinSrcFormat_e eFmt)
{
    return bEn;
}

void HalGopSetAlphaInvert(HalGopIdType_e eGopId, unsigned char bInv)
{
    MS_U32 GOP_Reg_Base;
    HalRgnCmdqIdType_e eCmdqId;

    HALRGNDBG(HAL_RGN_DBG_LV_HAL, "[GOP]%s %d\n", __FUNCTION__, 932);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId, &eCmdqId);
    HalRgnWrite2ByteMsk(GOP_Reg_Base, bInv ? 0x8000 : 0x0000, 0x8000, eCmdqId);
    _HalGopWriteDoubleBuffer(GOP_Reg_Base, eGopId, eCmdqId);
}

void HalGopBindOsd(HalGopIdType_e eGopId)
{
    u32 u32Reg;
    u16 u16Val;
    HalRgnCmdqIdType_e local_14[2];

    u32Reg = _HalGopGetBaseAddr(eGopId);
    _HalGopIdTransCmdqID(eGopId,local_14);
    if (local_14[0] == E_HAL_RGN_CMDQ_DIVP_ID_1)
    {
        HalRgnWrite2ByteMsk(u32Reg,0x4000,0x4002,E_HAL_RGN_CMDQ_DIVP_ID_1);
        u16Val = 0;
    }
    else if (local_14[0] == E_HAL_RGN_CMDQ_LDC_ID_2)
    {
        HalRgnWrite2ByteMsk(u32Reg,0x4000,0x4002,E_HAL_RGN_CMDQ_LDC_ID_2);
        u16Val = 0x4000;
    }
    else
    {
        HalRgnWrite2ByteMsk(u32Reg,0x4002,0x4002,local_14[0]);
        u16Val = 0x2000;
    }
    HalRgnWrite2ByteMsk(u32Reg + 0x20,u16Val,0x7800,local_14[0]);
}

void HalGopEnsureIdle(HalGopIdType_e eGopId)
{
}

void HalGopSetEnableGwin(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, unsigned char bEn)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_1c;

    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[GOP]%s %d: Set GopId=%d GwinId=%d enable_GOP = [%d]\n", __FUNCTION__, 0x3dc, eGopId, eGwinId, bEn);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if (((((GOP_Reg_Base & 0xfffffeff) == 0x123200) || (GOP_Reg_Base == 0x123500)) || (GOP_Reg_Base == 0x123600)) || ((GOP_Reg_Base & 0xfffffeff) == 0x123800))
    {
        HalRgnWrite2ByteMsk(GOP_Reg_Base + uVar1,(u16)(bEn != 0),1,local_1c);
        _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
    }
    else
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x3f4);
}

void HalGopSetArgb1555Alpha(HalGopIdType_e eGopId, HalGopGwinIdType_e eGwinId, HalGopGwinArgb1555Def_e eAlphaType, u8 u8AlphaVal)
{
    u32 GOP_Reg_Base;
    u32 uVar1;
    HalRgnCmdqIdType_e local_1c;

    if (gbrgndbglv & 0x1)
        CamOsPrintf("\0017[GOP]%s %d: Set GopId=%d GwinId=%d, argb1555 alpha type=%d, val=%d\n", __FUNCTION__, 0x400, eGopId, eGwinId, eAlphaType, u8AlphaVal);
    GOP_Reg_Base = _HalGopGetBaseAddr(eGopId);
    uVar1 = _HalGopGwinRegBaseShift(eGwinId);
    _HalGopIdTransCmdqID(eGopId,&local_1c);
    if (((((GOP_Reg_Base & 0xfffffeff) != 0x123200) && (GOP_Reg_Base != 0x123500)) && (GOP_Reg_Base != 0x123600)) && ((GOP_Reg_Base & 0xfffffeff) != 0x123800))
    {
        CamOsPrintf("\0014[GOP]%s %d: wrong GOPId\n", __FUNCTION__, 0x41f);
        return;
    }
    if (eAlphaType == E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0)
    {
        uVar1 = GOP_Reg_Base + uVar1 + 0x10;
    }
    else
    {
        if (eAlphaType != E_HAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1)
            goto LAB_00059f24;
        uVar1 = uVar1 + GOP_Reg_Base + 0x12;
    }
    HalRgnWrite2ByteMsk(uVar1,u8AlphaVal,0xff,local_1c);
LAB_00059f24:
    _HalGopWriteDoubleBuffer(GOP_Reg_Base,eGopId,local_1c);
}

void HalGopInit(void)
{
    gGoppfForSet[0] = NULL;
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
