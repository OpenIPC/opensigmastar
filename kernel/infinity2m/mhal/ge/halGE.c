#include "mhal_common.h"
#include "cam_os_wrapper.h"
#include "drv_ge_os.h"
#include "drvGE.h"
#include "halGE.h"
#include <linux/math64.h>

#ifndef TRUE
#define TRUE                        1
#endif
#ifndef FALSE
#define FALSE                       0
#endif

#define GE_TABLE_REGNUM             0x80
#define GE_REG_BANK                 0x281200
#define GE_REG(addr)                (*((volatile MS_U16 *)(_gGE_PM_MapBase + GE_REG_BANK + ((addr) << 2))))

#define HAL_MIU1_BASE               0x80000000UL
#define HAL_MIU2_BASE               0xC0000000UL

#define REG_GE_EN                   0x0000
#define REG_GE_CFG                  0x0001
#define REG_GE_DBG                  0x0002
#define REG_GE_TH                   0x0003
#define REG_GE_VCMDQ_STAT           0x0004
#define REG_GE_VCMDQ_STAT_H         0x0005
#define REG_GE_STAT                 0x0007
#define REG_GE_MIU_PROT_LTH_L(miu)  (0x0008UL + ((miu) << 2))
#define REG_GE_MIU_PROT_LTH_H(miu)  (0x0009UL + ((miu) << 2))
#define REG_GE_MIU_PROT_HTH_L(miu)  (0x000AUL + ((miu) << 2))
#define REG_GE_MIU_PROT_HTH_H(miu)  (0x000BUL + ((miu) << 2))
#define REG_GE_BLEND                0x0011
#define REG_GE_ALPHA                0x0012
#define REG_GE_ALPHA_CONST          0x0013
#define REG_GE_INT                  0x001E
#define REG_GE_TAG_WAIT_L           0x0024
#define REG_GE_TAG_WAIT_H           0x0025
#define REG_GE_VCMDQ_BASE_L         0x0028
#define REG_GE_VCMDQ_BASE_H         0x0029
#define REG_GE_VCMDQ_SIZE           0x002A
#define REG_GE_DFB_BLD_FLAGS        0x002B
#define REG_GE_DFB_BLD_OP           0x002A
#define REG_GE_DFB_CONST_RG         0x002C
#define REG_GE_CLUT_L               0x002D
#define REG_GE_CLUT_H               0x002E
#define REG_GE_CLUT_CTRL            0x002F
#define REG_GE_TAG                  0x0032
#define REG_GE_FMT                  0x0034
#define REG_GE_CLIP_L               0x0055
#define REG_GE_CLIP_R               0x0056
#define REG_GE_ROT_MODE             0x0059
#define REG_GE_STBB_INIT_DX         0x005E
#define REG_GE_STBB_INIT_DY         0x005F
#define REG_GE_CMD                  0x0060
#define REG_GE_LINE_STYLE           0x0062
#define REG_GE_STBB_DX              0x0064
#define REG_GE_STBB_DY              0x0065
#define REG_GE_PRIM_V1_X            0x006A
#define REG_GE_PRIM_ADY             0x007F

#define GE_EN_GE                    0x0001
#define GE_CFG_CMDQ                 0x0001
#define GE_CFG_VCMDQ                0x0002
#define GE_CFG_MIU0_PROT            0x0400
#define GE_STAT_BUSY                0x0001
#define GE_INT_TAG_MODE             0x0020
#define GE_INT_MASK                 0x00C0
#define GE_INT_CLR                  0x0C00

#define GE_WAIT_COUNT_MAX           0x80000
#define GE_WAIT_RESET_COUNT         10

typedef enum
{
    E_GE_CLEAR_INT = 1,
    E_GE_MASK_INT = 2,
    E_GE_UNMASK_INT = 4,
    E_GE_INT_TAG_MODE = 8,
    E_GE_INT_NORMAL_MODE = 16,
} E_GE_INT_OP;

void GE_Chip_Proprity_Init(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_Result _GE_SetBltScaleRatio2HW(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_ScaleInfo *pScaleinfo);
void GE_SetActiveCtrlMiu1(GE_CTX_HAL_LOCAL *pGEHalLocal);
static void GE_DumpReg(GE_CTX_HAL_LOCAL *pGEHalLocal);
static MS_U32 _GET_MIU_MASK_SHIFT(void);
MS_U8 _GFXAPI_MIU_ID(MS_PHY ge_fbaddr);
MS_PHY _GFXAPI_PHYS_ADDR_IN_MIU(MS_PHY ge_fbaddr);
MS_PHY _GFXAPI_PHYS_ADDR_2_API(MS_U8 u8MIUId, MS_PHY ge_addrInMIU);
void GE_SetIsrNum(u32 u32IsrNum);
void GE_GetIsrNum(u32 *u32IsrNum);
static GE_Result _GE_Ctrl_IntMode(GE_CTX_HAL_LOCAL *pGEHalLocal, E_GE_INT_OP int_op);
static MS_BOOL _GE_IsTagInterruptEnabled(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_VcmqBufSize _GE_ConvertVQSize2VQSizeEnum(MS_U32 u32VcmdqSize);
static void GE_Reset(GE_CTX_HAL_LOCAL *pGEHalLocal);
static MS_U8 GE_MapVQ2Reg(GE_VcmqBufSize enBufSize);
void GE_WaitCmdQAvail(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U32 u32Count);
MS_PHY GE_ConvertAPIAddr2HAL(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8MIUId, MS_PHY PhyGE_APIAddrInMIU);
MS_PHY GE_ConvertHALAddr2API(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8MIUId, MS_PHY PhyGE_HALAddr);
void GE_WaitIdle(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_Result GE_Map_Share_Reg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr);
GE_Result GE_Map_Share_RegEX(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr);
MS_U16 GE_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr);
void GE_WriteReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value);
MS_U16 GE2_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr);
void GE_RestoreReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value);
void GE_ResetState(GE_CTX_HAL_LOCAL *pGEHalLocal);
void GE_Init_RegImage(GE_CTX_HAL_LOCAL *pGEHalLocal);
void GE_Init(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Config *cfg);
GE_Result GE_SetRotate(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RotateAngle geRotAngle);
GE_Result GE_SetOnePixelMode(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_SetBlend(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_BlendOp eBlendOp);
GE_Result GE_SetAlpha(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_AlphaSrc eAlphaSrc);
GE_Result GE_QueryDFBBldCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 *pU16SupportedBldFlags);
GE_Result GE_EnableDFBBld(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_SetDFBBldFlags(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 u16DFBBldFlags);
GE_Result GE_SetDFBBldOP(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_DFBBldOP geSrcBldOP, GE_DFBBldOP geDstBldOP);
GE_Result GE_SetDFBBldConstColor(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RgbColor geRgbColor);
GE_Result GE_SetDFBBldSrcColorMask(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RgbColor geRgbColor);
GE_Result GE_WriteProtect(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GE_WPType eWPType);
GE_Result GE_SetSrcTile(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL tile);
GE_Result GE_SetDstTile(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL tile);
GE_Result GE_SetASCK(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_SetADCK(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_GetFmtCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_BufFmt fmt, GE_BufType type, GE_FmtCaps *caps);
GE_Result GE_Set_IOMap_Base(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_VIRT addr);
static MS_S32 direct_serial_diff(MS_U16 tagID1, MS_U16 tagID2);
GE_Result GE_Enable_INT(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_Result GE_Disable_INT(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_Result GE_Clear_INT(GE_CTX_HAL_LOCAL *pGEHalLocal);
MS_BOOL GE_Tag_Finish(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tagID);
GE_Result GE_WaitTAGID(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tagID);
GE_Result GE_Restore_HAL_Context(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bNotFirstInit);
GE_Result GE_CalcBltScaleRatio(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 u16SrcWidth, MS_U16 u16SrcHeight, MS_U16 u16DstWidth, MS_U16 u16DstHeight, GE_ScaleInfo *pScaleinfo);
GE_Result GE_SetBltScaleRatio(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Rect *src, GE_DstBitBltType *dst, GE_Flag flags, GE_ScaleInfo *scaleinfo);
GE_Result GE_BitBltEX_Trape(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Rect *pSrcRect, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo);
GE_Result GE_FillTrapezoid(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bYTrapezoid, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Color, GE_ColorDelta *pColorDeltaX, GE_ColorDelta *pColorDeltaY);
GE_Result GE_SetDisaMIUAccess(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_ClrInvalMIUFlg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_EnableDynaClkGate(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);
GE_Result GE_EnableTrapezoidAA(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);
GE_Result GE_EnableTrapSubPixCorr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);
MS_U16 GE_GetNextTAGID(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bStepTagBefore);
GE_Result GE_SetVCmdBuffer(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY PhyAddr, GE_VcmqBufSize enBufSize);
GE_Result GE_InitCtxHalPalette(GE_CTX_HAL_LOCAL *pGEHalLocal);
void GE_Init_HAL_Context(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_CTX_HAL_SHARED *pHALShared, MS_BOOL bNeedInitShared);
GE_Result GE_Set_IOMap_Base2(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_VIRT addr);
GE_Result GE_SetClock(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bOnOff);
MS_BOOL GE_NonOnePixelModeCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, PatchBitBltInfo *patchInfo);
GE_Result HAL_GE_EnableCalcSrc_WidthHeight(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);
GE_Result GEWD_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 *value);
GE_Result GEWD_WriteReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value);
GE_Result GE_SetTLBMode(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_TLB_Mode tlb_type);
GE_Result GE_GetTLBSRCADDR(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY *addr);
GE_Result GE_GetTLBDSTADDR(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY *addr);
GE_Result GE_SetTLBSrcBaseAddr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY addr);
GE_Result GE_SetTLBDstBaseAddr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY addr);
GE_Result GE_FlushTLBTable(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);
GE_Result GE_SetTLBTag(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tag);
GE_Result GE_StopFlushTLB(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_Result GE_Get_MIU_INTERVAL(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 miu, MS_PHY *value);
GE_Result HAL_GE_AdjustDstWin(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bDstXInv);
GE_Result HAL_GE_AdjustRotateDstWin(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8Rotate);
GE_Result HAL_GE_exit(GE_CTX_HAL_LOCAL *pGEHalLocal);
GE_Result HAL_GE_SetBurstMiuLen(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable, MS_U32 u32BurstLen);

MS_U32 _gGE_PM_MapBase = 0;


const MS_U8 _GE_Reg_Backup[] =
{
    0x00, 0x01, 0x03, 0x10, 0x11, 0x12, 0x13, 0x14,
    0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c,
    0x1d, 0x1f, 0x20, 0x21, 0x26, 0x27, 0x30, 0x33,
    0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b,
    0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43,
    0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b,
    0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53,
    0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x59, 0x5c,
    0x5d, 0x5e, 0x5f, 0x61, 0x62, 0x63, 0x64, 0x65,
    0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d,
    0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75,
    0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d,
    0x7e, 0x7f, 0xff,
};

GE_CHIP_PROPERTY g_GeChipPro =
{
    .WordUnit = 16,
    .bSupportFourePixelMode = TRUE,
    .bFourPixelModeStable = TRUE,
    .bSupportMultiPixel = FALSE,
    .bSupportSpiltMode = TRUE,
    .bSupportTLBMode = FALSE,
    .bSupportTwoSourceBitbltMode = FALSE,
    .BltDownScaleCaps =
    {
        .u8RangeMax = 1,
        .u8RangeMin = 32,
        .u8ContinuousRangeMin = 1,
        .bFullRangeSupport = TRUE,
        .u8ShiftRangeMax = 0,
        .u8ShiftRangeMin = 5,
        .u8ShiftContinuousRangeMin = 0,
    },
    .MIUSupportMaxNUM = 2,
};

static MS_U32 u32GeIrqNum = 0;

bool bIrqInit = FALSE;

static MS_U32 __maybe_unused s32HalIomapBaseAddr = 0;

static MS_BOOL bGeIrqInited = FALSE;

static MS_S32 __maybe_unused s32WaitingTagPid = 0;

void GE_Chip_Proprity_Init(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    pGEHalLocal->pGeChipPro = &g_GeChipPro;
}

GE_Result _GE_SetBltScaleRatio2HW(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_ScaleInfo *pScaleinfo)
{
    MS_U16 u16RegVal;

    GE_WriteReg(pGEHalLocal, REG_GE_STBB_DX, (MS_U16)pScaleinfo->x);
    GE_WriteReg(pGEHalLocal, REG_GE_STBB_DY, (MS_U16)pScaleinfo->y);

    GE_WriteReg(pGEHalLocal, REG_GE_STBB_INIT_DX, (MS_U16)pScaleinfo->init_x);
    GE_WriteReg(pGEHalLocal, REG_GE_STBB_INIT_DY, (MS_U16)pScaleinfo->init_y);

    u16RegVal = GE_ReadReg(pGEHalLocal, REG_GE_STBB_INIT_DX) & 0x7FFF;
    u16RegVal |= ((pScaleinfo->x >> 16) << 15);
    GE_WriteReg(pGEHalLocal, REG_GE_STBB_INIT_DX, u16RegVal);

    u16RegVal = GE_ReadReg(pGEHalLocal, REG_GE_STBB_INIT_DY) & 0x7FFF;
    u16RegVal |= ((pScaleinfo->y >> 16) << 15);
    GE_WriteReg(pGEHalLocal, REG_GE_STBB_INIT_DY, u16RegVal);

    return E_GE_OK;
}

void GE_SetActiveCtrlMiu1(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    *((volatile MS_U16 *)(pGEHalLocal->va_mmio_base + 0xDF4)) |= 0x8000;
}

static void GE_DumpReg(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    MS_U32 i;

    CamOsPrintf("Dump GE register:\n");
    for (i = 0; i < 0x80; i++)
    {
        if (i % 0x08 == 0)
        {
            CamOsPrintf("    \n");
            CamOsPrintf("h%02x    ", i);
        }
        CamOsPrintf("%04x ", GE_REG(i));
    }
    CamOsPrintf("    \n");
}

static MS_U32 _GET_MIU_MASK_SHIFT(void)
{
    CamOsPrintf("\n[%s] !!!!!! get miu1 base error!!!!!!", __FUNCTION__);
    return 27;
}

MS_U8 _GFXAPI_MIU_ID(MS_PHY ge_fbaddr)
{
    if (ge_fbaddr >= HAL_MIU2_BASE)
    {
        return 2;
    }
    else if (ge_fbaddr >= HAL_MIU1_BASE)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

MS_PHY _GFXAPI_PHYS_ADDR_IN_MIU(MS_PHY ge_fbaddr)
{
    if (ge_fbaddr >= HAL_MIU2_BASE)
    {
        return ge_fbaddr - HAL_MIU2_BASE;
    }
    else if (ge_fbaddr >= HAL_MIU1_BASE)
    {
        return ge_fbaddr - HAL_MIU1_BASE;
    }
    else
    {
        return ge_fbaddr;
    }
}

MS_PHY _GFXAPI_PHYS_ADDR_2_API(MS_U8 u8MIUId, MS_PHY ge_addrInMIU)
{
    if (u8MIUId == 2)
    {
        return (ge_addrInMIU & ((1UL << _GET_MIU_MASK_SHIFT()) - 1)) | HAL_MIU2_BASE;
    }
    else if (u8MIUId == 1)
    {
        return (ge_addrInMIU & ((1UL << _GET_MIU_MASK_SHIFT()) - 1)) | HAL_MIU1_BASE;
    }
    else
    {
        return ge_addrInMIU & ((1UL << _GET_MIU_MASK_SHIFT()) - 1);
    }
}

void GE_SetIsrNum(u32 u32IsrNum)
{
    u32GeIrqNum = u32IsrNum;
    bIrqInit = TRUE;
}

void GE_GetIsrNum(u32 *u32IsrNum)
{
    if (bIrqInit)
    {
        *u32IsrNum = u32GeIrqNum;
    }
    else
    {
        *u32IsrNum = 0;
        CamOsPrintf("[%s] Get IQR Number wrong, not init!", __FUNCTION__);
    }
}

static GE_Result _GE_Ctrl_IntMode(GE_CTX_HAL_LOCAL *pGEHalLocal, E_GE_INT_OP int_op)
{
    MS_U16 u16IntReg;

    u16IntReg = GE_ReadReg(pGEHalLocal, REG_GE_INT);

    if (int_op & E_GE_CLEAR_INT)
    {
        u16IntReg |= GE_INT_CLR;
        GE_WriteReg(pGEHalLocal, REG_GE_INT, u16IntReg);
        u16IntReg &= ~GE_INT_CLR;
    }

    if (int_op & E_GE_MASK_INT)
    {
        u16IntReg |= GE_INT_MASK;
    }

    if (int_op & E_GE_UNMASK_INT)
    {
        u16IntReg &= ~GE_INT_MASK;
    }

    if (int_op & E_GE_INT_TAG_MODE)
    {
        u16IntReg |= GE_INT_TAG_MODE;
    }

    if (int_op & E_GE_INT_NORMAL_MODE)
    {
        u16IntReg &= ~GE_INT_TAG_MODE;
    }

    GE_WriteReg(pGEHalLocal, REG_GE_INT, u16IntReg);

    return E_GE_OK;
}

static MS_BOOL _GE_IsTagInterruptEnabled(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    MS_BOOL bret = FALSE;
    MS_U16 u16IntReg;

    u16IntReg = GE_ReadReg(pGEHalLocal, REG_GE_INT);

    if (u16IntReg & GE_INT_TAG_MODE)
    {
        bret = TRUE;
    }

    return bret;
}

GE_VcmqBufSize _GE_ConvertVQSize2VQSizeEnum(MS_U32 u32VcmdqSize)
{
    GE_VcmqBufSize vqSize;

    if (u32VcmdqSize >= (1024 * 1024))
        vqSize = E_GE_VCMD_1024K;
    else if (u32VcmdqSize >= (512 * 1024))
        vqSize = E_GE_VCMD_512K;
    else if (u32VcmdqSize >= (256 * 1024))
        vqSize = E_GE_VCMD_256K;
    else if (u32VcmdqSize >= (128 * 1024))
        vqSize = E_GE_VCMD_128K;
    else if (u32VcmdqSize >= (64 * 1024))
        vqSize = E_GE_VCMD_64K;
    else if (u32VcmdqSize >= (32 * 1024))
        vqSize = E_GE_VCMD_32K;
    else if (u32VcmdqSize >= (16 * 1024))
        vqSize = E_GE_VCMD_16K;
    else if (u32VcmdqSize >= (8 * 1024))
        vqSize = E_GE_VCMD_8K;
    else
        vqSize = E_GE_VCMD_4K;

    return vqSize;
}

static void GE_Reset(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    MS_U16 reg0, reg1;

    reg0 = GE_REG(REG_GE_EN);
    reg1 = GE_REG(REG_GE_CFG);

    GE_REG(REG_GE_EN) = 0;
    GE_REG(REG_GE_CFG) = 0;

    GE_REG(REG_GE_EN) = reg0;
    GE_REG(REG_GE_CFG) = reg1;
}

static MS_U8 GE_MapVQ2Reg(GE_VcmqBufSize enBufSize)
{
    switch (enBufSize)
    {
        case E_GE_VCMD_1024K:
            return 7;
        case E_GE_VCMD_512K:
            return 6;
        case E_GE_VCMD_256K:
            return 5;
        case E_GE_VCMD_128K:
            return 4;
        case E_GE_VCMD_64K:
            return 3;
        case E_GE_VCMD_32K:
            return 2;
        case E_GE_VCMD_16K:
            return 1;
        default:
            return 0;
    }
}

void GE_WaitCmdQAvail(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U32 u32Count)
{
    MS_U32 waitcount = 0;
    MS_U16 tmp1 = 0;
    MS_U32 u32CmdMax;

    if (GE_REG(REG_GE_CFG) & GE_CFG_VCMDQ)
    {
        u32CmdMax = (512 << (GE_REG(REG_GE_VCMDQ_SIZE) & 0x7));
        if (u32Count > u32CmdMax)
        {
            u32Count = u32CmdMax;
        }

        while ((GE_REG(REG_GE_STAT) >> 11) < u32Count)
        {
            if (waitcount >= GE_WAIT_COUNT_MAX)
            {
                CamOsPrintf("[GE] V0 Wait command queue: %d : %x, %tx\n", tmp1, GE_REG(REG_GE_STAT) >> 11, u32Count);
                waitcount = 0;
                tmp1++;
                if (tmp1 > GE_WAIT_RESET_COUNT)
                {
                    GE_DumpReg(pGEHalLocal);
                    GE_Reset(pGEHalLocal);
                }
            }
            waitcount++;
        }

        waitcount = 0;
        tmp1 = 0;

        while ((MS_U32)(GE_REG(REG_GE_VCMDQ_STAT) + ((GE_REG(REG_GE_VCMDQ_STAT_H) & 1) << 16)) >= (u32CmdMax - u32Count))
        {
            if (waitcount >= GE_WAIT_COUNT_MAX)
            {
                CamOsPrintf("[GE] Wait VCMQ : %d : %tx, %tx \n", tmp1, GE_REG(REG_GE_VCMDQ_STAT) + ((GE_REG(REG_GE_VCMDQ_STAT_H) & 1) << 16), u32Count);
                waitcount = 0;
                tmp1++;
                if (tmp1 > GE_WAIT_RESET_COUNT)
                {
                    GE_DumpReg(pGEHalLocal);
                    GE_Reset(pGEHalLocal);
                }
            }
            waitcount++;
        }
    }
    else
    {
        if (u32Count > 8)
        {
            u32Count = 8;
        }

        while ((GE_REG(REG_GE_STAT) >> 11) < u32Count)
        {
            if (waitcount >= GE_WAIT_COUNT_MAX)
            {
                CamOsPrintf("[GE] Wait command queue: %d : %x, %tx \n", tmp1, GE_REG(REG_GE_STAT) >> 11, u32Count);
                waitcount = 0;
                tmp1++;
                if (tmp1 > GE_WAIT_RESET_COUNT)
                {
                    GE_DumpReg(pGEHalLocal);
                    GE_Reset(pGEHalLocal);
                }
            }
            waitcount++;
        }
    }
}

MS_PHY GE_ConvertAPIAddr2HAL(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8MIUId, MS_PHY PhyGE_APIAddrInMIU)
{
    PhyGE_APIAddrInMIU &= 0x7FFFFFFFUL;
    if (u8MIUId == 1)
        PhyGE_APIAddrInMIU |= HAL_MIU1_BASE;

    return PhyGE_APIAddrInMIU;
}

MS_PHY GE_ConvertHALAddr2API(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8MIUId, MS_PHY PhyGE_HALAddr)
{
    return _GFXAPI_PHYS_ADDR_2_API(u8MIUId, PhyGE_HALAddr & 0x7FFFFFFFUL);
}

void GE_WaitIdle(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    MS_U32 waitcount = 0;
    MS_U16 tmp1 = 0;

    GE_WriteReg(pGEHalLocal, REG_GE_TAG, GE_GetNextTAGID(pGEHalLocal, FALSE));

    GE_WaitCmdQAvail(pGEHalLocal, 8);

    while (((GE_REG(REG_GE_STAT) & 0x00F8) >> 3) != 16)
    {
        if (waitcount >= GE_WAIT_COUNT_MAX)
        {
            CamOsPrintf("[GE] Wait Idle: %u : %x\n", tmp1, GE_REG(REG_GE_STAT) >> 11);
            waitcount = 0;
            tmp1++;
            if (tmp1 > GE_WAIT_RESET_COUNT)
            {
                GE_DumpReg(pGEHalLocal);
                GE_Reset(pGEHalLocal);
            }
        }
        waitcount++;
    }

    waitcount = 0;
    tmp1 = 0;

    while (GE_REG(REG_GE_STAT) & GE_STAT_BUSY)
    {
        if (waitcount >= GE_WAIT_COUNT_MAX)
        {
            CamOsPrintf("[GE] Wait Busy: %d : %x\n", tmp1, GE_REG(REG_GE_STAT) >> 11);
            waitcount = 0;
            tmp1++;
            if (tmp1 > GE_WAIT_RESET_COUNT)
            {
                GE_DumpReg(pGEHalLocal);
                GE_Reset(pGEHalLocal);
            }
        }
        waitcount++;
    }
}

GE_Result GE_Map_Share_Reg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr)
{
    if (addr == REG_GE_CFG)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

GE_Result GE_Map_Share_RegEX(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr)
{
    return FALSE;
}

MS_U16 GE_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr)
{
    MS_U16 u16NoFIFOMask;

    if (addr >= GE_TABLE_REGNUM)
    {
        GE_WaitIdle(pGEHalLocal);
        return GE_REG(addr - GE_TABLE_REGNUM);
    }

    switch (addr)
    {
        case REG_GE_EN:
            u16NoFIFOMask = GE_EN_GE;
            break;
        case 0x0002:
        case 0x0003:
        case 0x0004:
        case 0x0005:
        case 0x0007:
        case 0x0008:
        case 0x0009:
        case 0x000A:
        case 0x000B:
        case 0x000C:
        case 0x000D:
        case 0x000E:
        case 0x000F:
        case REG_GE_VCMDQ_BASE_L:
        case REG_GE_VCMDQ_BASE_H:
        case REG_GE_TAG:
            u16NoFIFOMask = 0xFFFF;
            break;
        case REG_GE_VCMDQ_SIZE:
            u16NoFIFOMask = 0x0007;
            break;
        default:
            u16NoFIFOMask = 0;
            break;
    }

    if (0 == u16NoFIFOMask)
    {
        if (GE_Map_Share_Reg(pGEHalLocal, addr) == TRUE)
        {
            return pGEHalLocal->pHALShared->u16ShareRegImage[addr];
        }
        else
        {
            return pGEHalLocal->u16RegGETable[addr];
        }
    }

    return (GE_REG(addr) & u16NoFIFOMask) | (pGEHalLocal->u16RegGETable[addr] & ~u16NoFIFOMask);
}

void GE_WriteReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value)
{
    MS_U16 i;

    if (addr < GE_TABLE_REGNUM)
    {
        if (GE_Map_Share_Reg(pGEHalLocal, addr) == TRUE)
        {
            pGEHalLocal->pHALShared->u16ShareRegImage[addr] = value;
        }
        pGEHalLocal->u16RegGETable[addr] = value;
    }
    else
    {
        CamOsPrintf("[%s][%d] Reg Index [%d]is out of GE_TABLE_REGNUM [0x%lx]range!!!!\n", __FUNCTION__, 768, addr, GE_TABLE_REGNUM);
    }

    if (pGEHalLocal->pHALShared->bGE_DirectToReg == TRUE)
    {
        GE_WaitCmdQAvail(pGEHalLocal, 1);
        GE_REG(addr) = value;
        return;
    }

    switch (addr)
    {
        case 0x0000:
        case 0x0001:
        case 0x0002:
        case 0x0003:
        case 0x0004:
        case 0x0005:
        case 0x0007:
        case 0x0008:
        case 0x0009:
        case 0x000A:
        case 0x000B:
        case 0x000C:
        case 0x000D:
        case 0x000E:
        case 0x000F:
        case REG_GE_VCMDQ_BASE_L:
        case REG_GE_VCMDQ_BASE_H:
        case REG_GE_VCMDQ_SIZE:
        case REG_GE_CLUT_L:
        case REG_GE_CLUT_H:
        case REG_GE_CLUT_CTRL:
        case REG_GE_TAG:
            GE_WaitCmdQAvail(pGEHalLocal, 1);
            GE_REG(addr) = value;
            break;

        case REG_GE_CMD:
            GE_WaitIdle(pGEHalLocal);

            for (i = 0; i < GE_TABLE_REGNUM; i++)
            {
                if ((i <= 0x05) || ((i >= 0x08) && (i <= 0x0F)))
                {
                    continue;
                }
                if ((i == REG_GE_VCMDQ_BASE_L) || (i == REG_GE_VCMDQ_BASE_H) || (i == REG_GE_VCMDQ_SIZE)
                    || (i == REG_GE_CLUT_L) || (i == REG_GE_CLUT_H) || (i == REG_GE_CLUT_CTRL) || (i == REG_GE_TAG))
                {
                    continue;
                }
                if (i == REG_GE_CMD)
                {
                    continue;
                }

                if (i == REG_GE_PRIM_ADY)
                {
                    GE_REG(REG_GE_PRIM_ADY) = pGEHalLocal->u16RegGETable[REG_GE_PRIM_ADY];
                    GE_REG(REG_GE_CMD) = pGEHalLocal->u16RegGETable[REG_GE_CMD];
                }
                else
                {
                    GE_REG(i) = pGEHalLocal->u16RegGETable[i];
                }
            }
            break;

        default:
            break;
    }
}

MS_U16 GE2_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr)
{
    return 0;
}

void GE_RestoreReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value)
{
    switch (addr)
    {
        case REG_GE_CMD:
            break;
        default:
            GE_WriteReg(pGEHalLocal, addr, value);
            break;
    }
}

void GE_ResetState(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    GE_WaitIdle(pGEHalLocal);

    GE_WriteReg(pGEHalLocal, REG_GE_EN, GE_EN_GE);

    GE_WriteReg(pGEHalLocal, REG_GE_TH, 0);

    GE_WriteReg(pGEHalLocal, REG_GE_LINE_STYLE, 0x0100);
    GE_WriteReg(pGEHalLocal, REG_GE_ROT_MODE, 0x0040);
    GE_WriteReg(pGEHalLocal, REG_GE_BLEND, 0xFF00);
}

void GE_Init_RegImage(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    MS_U8 addr;

    for (addr = 0; addr < GE_TABLE_REGNUM; addr++)
    {
        if (GE_Map_Share_Reg(pGEHalLocal, addr) == TRUE)
        {
            pGEHalLocal->pHALShared->u16ShareRegImage[addr] = GE_REG(addr);
        }
        pGEHalLocal->u16RegGETable[addr] = GE_REG(addr);
    }
}

void GE_Init(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Config *cfg)
{
    MS_U16 u16temp = 0;

    GE_WaitIdle(pGEHalLocal);

    GE_SetClock(pGEHalLocal, TRUE);

    u16temp = GE_ReadReg(pGEHalLocal, REG_GE_CFG);

    if (!(u16temp & GE_CFG_VCMDQ))
    {
        GE_WriteReg(pGEHalLocal, REG_GE_CFG, GE_ReadReg(pGEHalLocal, REG_GE_CFG) | GE_CFG_CMDQ);

        GE_WriteReg(pGEHalLocal, REG_GE_FMT, 0x0909);

        if (cfg->u32VCmdQSize >= (8 * 1024))
        {
            MS_PHY PhyVQAddr = cfg->PhyVCmdQAddr;
            MS_U32 u32VcmdqBufSz = cfg->u32VCmdQSize;

            GE_WriteReg(pGEHalLocal, REG_GE_CFG, GE_ReadReg(pGEHalLocal, REG_GE_CFG) | GE_CFG_VCMDQ);
            GE_SetVCmdBuffer(pGEHalLocal, PhyVQAddr, _GE_ConvertVQSize2VQSizeEnum(u32VcmdqBufSz));
        }

        GE_ResetState(pGEHalLocal);
    }
    else
    {
        CamOsPrintf(" warning!!! Virtual Command queue has been activated!! \n");
    }

    GE_WriteReg(pGEHalLocal, REG_GE_TH, GE_ReadReg(pGEHalLocal, REG_GE_TH) | 0x000D);
    GE_WriteReg(pGEHalLocal, REG_GE_CFG, GE_ReadReg(pGEHalLocal, REG_GE_CFG) | 0x8000);

    GE_WriteReg(pGEHalLocal, REG_GE_INT, GE_INT_MASK);

    GE_EnableDynaClkGate(pGEHalLocal, TRUE);

    if (bGeIrqInited == FALSE)
    {
        if (_GE_IsTagInterruptEnabled(pGEHalLocal) == FALSE)
        {
            _GE_Ctrl_IntMode(pGEHalLocal, E_GE_INT_TAG_MODE | E_GE_MASK_INT);
        }
        bGeIrqInited = TRUE;
    }
}

GE_Result GE_SetRotate(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RotateAngle geRotAngle)
{
    MS_U16 u16RegVal;

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_ROT_MODE) & ~0x0003) | (geRotAngle << 0);
    GE_WriteReg(pGEHalLocal, REG_GE_ROT_MODE, u16RegVal);

    return E_GE_OK;
}

GE_Result GE_SetOnePixelMode(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16en;

    u16en = GE_ReadReg(pGEHalLocal, REG_GE_EN);
    if (enable)
    {
        u16en |= 0x8000;
    }
    else
    {
        u16en &= ~0x8000;
    }
    GE_WriteReg(pGEHalLocal, REG_GE_EN, u16en | 0x4000);

    return E_GE_OK;
}

GE_Result GE_SetBlend(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_BlendOp eBlendOp)
{
    MS_U16 u16op;

    switch (eBlendOp)
    {
        case E_GE_BLEND_ONE:
        case E_GE_BLEND_CONST:
        case E_GE_BLEND_ASRC:
        case E_GE_BLEND_ADST:
        case E_GE_BLEND_ROP8_ALPHA:
        case E_GE_BLEND_ROP8_SRCOVER:
        case E_GE_BLEND_ROP8_DSTOVER:
        case E_GE_BLEND_ALPHA_ADST:
        case E_GE_BLEND_ZERO:
        case E_GE_BLEND_CONST_INV:
        case E_GE_BLEND_ASRC_INV:
        case E_GE_BLEND_ADST_INV:
        case E_GE_BLEND_SRC_ATOP_DST:
        case E_GE_BLEND_DST_ATOP_SRC:
        case E_GE_BLEND_SRC_XOR_DST:
        case E_GE_BLEND_INV_CONST:
            u16op = eBlendOp;
            break;
        default:
            return E_GE_FAIL_PARAM;
    }

    u16op = (GE_ReadReg(pGEHalLocal, REG_GE_BLEND) & ~0x000FUL) | u16op;
    GE_WriteReg(pGEHalLocal, REG_GE_BLEND, u16op);

    return E_GE_OK;
}

GE_Result GE_SetAlpha(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_AlphaSrc eAlphaSrc)
{
    MS_U16 u16src;

    switch (eAlphaSrc)
    {
        case E_GE_ALPHA_CONST:
        case E_GE_ALPHA_ASRC:
        case E_GE_ALPHA_ADST:
        case E_GE_ALPHA_ROP8_SRC:
        case E_GE_ALPHA_ROP8_IN:
        case E_GE_ALPHA_ROP8_DSTOUT:
        case E_GE_ALPHA_ROP8_SRCOUT:
        case E_GE_ALPHA_ROP8_OVER:
        case E_GE_ALPHA_ROP8_INV_CONST:
        case E_GE_ALPHA_ROP8_INV_ASRC:
        case E_GE_ALPHA_ROP8_INV_ADST:
        case E_GE_ALPHA_ROP8_SRC_ATOP_DST:
        case E_GE_ALPHA_ROP8_DST_ATOP_SRC:
        case E_GE_ALPHA_ROP8_SRC_XOR_DST:
        case E_GE_ALPHA_ROP8_INV_SRC_ATOP_DST:
        case E_GE_ALPHA_ROP8_INV_DST_ATOP_SRC:
            u16src = eAlphaSrc;
            break;
        default:
            return E_GE_FAIL_PARAM;
    }

    u16src = (GE_ReadReg(pGEHalLocal, REG_GE_ALPHA) & ~0x1F00UL) | (u16src << 8);
    GE_WriteReg(pGEHalLocal, REG_GE_ALPHA, u16src);

    return E_GE_OK;
}

GE_Result GE_QueryDFBBldCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 *pU16SupportedBldFlags)
{
    if (NULL == pU16SupportedBldFlags)
    {
        return E_GE_FAIL_PARAM;
    }

    (*pU16SupportedBldFlags) = 0x03FF;

    return E_GE_OK;
}

GE_Result GE_EnableDFBBld(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16RegVal;

    u16RegVal = GE_ReadReg(pGEHalLocal, REG_GE_EN);

    if (enable)
    {
        u16RegVal |= 0x0400;
    }
    else
    {
        u16RegVal &= (~0x0400);
    }

    GE_WriteReg(pGEHalLocal, REG_GE_EN, u16RegVal);

    return E_GE_OK;
}

GE_Result GE_SetDFBBldFlags(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 u16DFBBldFlags)
{
    MS_U16 u16RegVal;

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_DFB_BLD_FLAGS) & ~0x00FF);

    if (u16DFBBldFlags & 0x0001)
    {
        u16RegVal |= 0x0001;
    }

    if (u16DFBBldFlags & 0x0002)
    {
        u16RegVal |= 0x0002;
    }

    if (u16DFBBldFlags & 0x0004)
    {
        u16RegVal |= 0x0004;
    }

    if (u16DFBBldFlags & 0x0008)
    {
        u16RegVal |= 0x0008;
    }

    if (u16DFBBldFlags & 0x0010)
    {
        u16RegVal |= 0x0010;
    }

    if (u16DFBBldFlags & 0x0020)
    {
        u16RegVal |= 0x0020;
    }

    if (u16DFBBldFlags & 0x0040)
    {
        u16RegVal |= 0x0040;
    }

    if (u16DFBBldFlags & 0x0080)
    {
        u16RegVal |= 0x0080;
    }

    GE_WriteReg(pGEHalLocal, REG_GE_DFB_BLD_FLAGS, u16RegVal);

    u16RegVal = GE_ReadReg(pGEHalLocal, REG_GE_DFB_BLD_OP);

    return E_GE_OK;
}

GE_Result GE_SetDFBBldOP(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_DFBBldOP geSrcBldOP, GE_DFBBldOP geDstBldOP)
{
    MS_U16 u16RegVal;

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_DFB_BLD_OP) & ~0xFF00);
    u16RegVal |= ((geSrcBldOP << 8) | (geDstBldOP << 12));

    GE_WriteReg(pGEHalLocal, REG_GE_DFB_BLD_OP, u16RegVal);

    return E_GE_OK;
}

GE_Result GE_SetDFBBldConstColor(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RgbColor geRgbColor)
{
    MS_U16 u16RegVal;

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_ALPHA_CONST) & ~0x00FF) | geRgbColor.a;
    GE_WriteReg(pGEHalLocal, REG_GE_ALPHA_CONST, u16RegVal);

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_DFB_CONST_RG) & ~0xFF00) | (geRgbColor.r << 8);
    GE_WriteReg(pGEHalLocal, REG_GE_DFB_CONST_RG, u16RegVal);

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_DFB_CONST_RG) & ~0x00FF) | geRgbColor.g;
    GE_WriteReg(pGEHalLocal, REG_GE_DFB_CONST_RG, u16RegVal);

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_DFB_BLD_FLAGS) & ~0xFF00) | (geRgbColor.b << 8);
    GE_WriteReg(pGEHalLocal, REG_GE_DFB_BLD_FLAGS, u16RegVal);

    return E_GE_OK;
}

GE_Result GE_SetDFBBldSrcColorMask(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RgbColor geRgbColor)
{
    return E_GE_OK;
}

GE_Result GE_WriteProtect(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GE_WPType eWPType)
{
    MS_U16 u16cfg = 0;

    if (miu > 2)
    {
        return E_GE_FAIL;
    }

    if (eWPType <= E_GE_WP_OUT_RANGE)
    {
        GE_WriteReg(pGEHalLocal, REG_GE_MIU_PROT_LTH_L(miu), addr_low & 0xFFFF);
        GE_WriteReg(pGEHalLocal, REG_GE_MIU_PROT_LTH_H(miu), ((addr_low >> 16) & 0x7FFF) | (eWPType << 15));
        GE_WriteReg(pGEHalLocal, REG_GE_MIU_PROT_HTH_L(miu), addr_high & 0xFFFF);
        GE_WriteReg(pGEHalLocal, REG_GE_MIU_PROT_HTH_H(miu), (addr_high >> 16) & 0x7FFF);

        u16cfg = GE_ReadReg(pGEHalLocal, REG_GE_CFG) | (GE_CFG_MIU0_PROT << miu);
    }
    else if (eWPType == E_GE_WP_DISABLE)
    {
        u16cfg = GE_ReadReg(pGEHalLocal, REG_GE_CFG) & ~(GE_CFG_MIU0_PROT << miu);
    }
    else
    {
        return E_GE_FAIL;
    }

    GE_WriteReg(pGEHalLocal, REG_GE_CFG, u16cfg);

    return E_GE_OK;
}

GE_Result GE_SetSrcTile(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL tile)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetDstTile(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL tile)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetASCK(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16cfg;

    u16cfg = GE_ReadReg(pGEHalLocal, REG_GE_EN);
    if (enable)
    {
        u16cfg |= 0x0008;
    }
    else
    {
        u16cfg &= ~0x0008;
    }
    GE_WriteReg(pGEHalLocal, REG_GE_EN, u16cfg);

    return E_GE_OK;
}

GE_Result GE_SetADCK(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16cfg;

    u16cfg = GE_ReadReg(pGEHalLocal, REG_GE_EN);
    if (enable)
    {
        u16cfg |= 0x0010;
    }
    else
    {
        u16cfg &= ~0x0010;
    }
    GE_WriteReg(pGEHalLocal, REG_GE_EN, u16cfg);

    return E_GE_OK;
}

GE_Result GE_GetFmtCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_BufFmt fmt, GE_BufType type, GE_FmtCaps *caps)
{
    static const MS_U8 _u8GETileWidth[5] = {0x08, 0x04, 0x02, 0x00, 0x01};

    caps->fmt = fmt;
    if (type == E_GE_BUF_SRC)
    {
        switch (fmt)
        {
            case E_GE_FMT_I1:
            case E_GE_FMT_I2:
            case E_GE_FMT_I4:
            case E_GE_FMT_I8:
                caps->u8BaseAlign = 1;
                caps->u8PitchAlign = 1;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 1;
                caps->u8TileBaseAlign = 0x80;
                caps->u8TileWidthAlign = _u8GETileWidth[fmt];
                caps->u8TileHeightAlign = 16;
                break;
            case E_GE_FMT_RGB565:
            case E_GE_FMT_ARGB1555:
            case E_GE_FMT_ARGB4444:
            case E_GE_FMT_RGBA5551:
            case E_GE_FMT_RGBA4444:
            case E_GE_FMT_1ABFgBg12355:
            case E_GE_FMT_FaBaFgBg2266:
            case E_GE_FMT_YUV422:
                caps->u8BaseAlign = 2;
                caps->u8PitchAlign = 2;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 2;
                caps->u8TileBaseAlign = 0x80;
                caps->u8TileWidthAlign = 16;
                caps->u8TileHeightAlign = 16;
                break;
            case E_GE_FMT_RGBA8888:
            case E_GE_FMT_BGRA8888:
            case E_GE_FMT_ABGR8888:
            case E_GE_FMT_ARGB8888:
                caps->u8BaseAlign = 4;
                caps->u8PitchAlign = 4;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 4;
                caps->u8TileBaseAlign = 0x80;
                caps->u8TileWidthAlign = 8;
                caps->u8TileHeightAlign = 16;
                break;
            default:
                caps->fmt = E_GE_FMT_GENERIC;
                caps->u8BaseAlign = 4;
                caps->u8PitchAlign = 4;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 4;
                caps->u8TileBaseAlign = 0;
                caps->u8TileWidthAlign = 0;
                caps->u8TileHeightAlign = 0;
                return E_GE_FAIL_FORMAT;
        }
    }
    else
    {
        switch (fmt)
        {
            case E_GE_FMT_I8:
                caps->u8BaseAlign = 1;
                caps->u8PitchAlign = 1;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 1;
                caps->u8TileBaseAlign = 8;
                caps->u8TileWidthAlign = _u8GETileWidth[fmt];
                caps->u8TileHeightAlign = 16;
                break;
            case E_GE_FMT_RGB565:
            case E_GE_FMT_ARGB1555:
            case E_GE_FMT_ARGB4444:
            case E_GE_FMT_RGBA5551:
            case E_GE_FMT_RGBA4444:
            case E_GE_FMT_1ABFgBg12355:
            case E_GE_FMT_FaBaFgBg2266:
            case E_GE_FMT_YUV422:
            case E_GE_FMT_ARGB1555_DST:
                caps->u8BaseAlign = 2;
                caps->u8PitchAlign = 2;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 2;
                caps->u8TileBaseAlign = 8;
                caps->u8TileWidthAlign = 16;
                caps->u8TileHeightAlign = 16;
                break;
            case E_GE_FMT_RGBA8888:
            case E_GE_FMT_BGRA8888:
            case E_GE_FMT_ABGR8888:
            case E_GE_FMT_ARGB8888:
                caps->u8BaseAlign = 4;
                caps->u8PitchAlign = 4;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 4;
                caps->u8TileBaseAlign = 8;
                caps->u8TileWidthAlign = 8;
                caps->u8TileHeightAlign = 16;
                break;
            default:
                caps->fmt = E_GE_FMT_GENERIC;
                caps->u8BaseAlign = 4;
                caps->u8PitchAlign = 4;
                caps->u8Non1pAlign = 0;
                caps->u8HeightAlign = 1;
                caps->u8StretchAlign = 4;
                caps->u8TileBaseAlign = 0;
                caps->u8TileWidthAlign = 0;
                caps->u8TileHeightAlign = 0;
                return E_GE_FAIL_FORMAT;
        }
    }

    return E_GE_OK;
}

GE_Result GE_Set_IOMap_Base(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_VIRT addr)
{
    pGEHalLocal->va_mmio_base = addr;
    _gGE_PM_MapBase = addr;

    return E_GE_OK;
}

static inline MS_S32 direct_serial_diff(MS_U16 tagID1, MS_U16 tagID2)
{
    if (tagID1 < tagID2)
    {
        if ((tagID2 - tagID1) > 0x7FFF)
        {
            return (MS_S32)(0xFFFFUL - tagID2 + tagID1 + 1);
        }
        else
            return -(MS_S32)(tagID2 - tagID1);
    }
    else
    {
        if ((tagID1 - tagID2) > 0x7FFF)
        {
            return -(MS_S32)(0xFFFFUL - tagID1 + tagID2 + 1);
        }
        else
            return (MS_S32)(tagID1 - tagID2);
    }
}

GE_Result GE_Enable_INT(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    GE_Result ret;

    ret = _GE_Ctrl_IntMode(pGEHalLocal, E_GE_CLEAR_INT | E_GE_UNMASK_INT | E_GE_INT_NORMAL_MODE);

    return ret;
}

GE_Result GE_Disable_INT(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    GE_Result ret;

    ret = _GE_Ctrl_IntMode(pGEHalLocal, E_GE_MASK_INT | E_GE_INT_TAG_MODE);

    return ret;
}

GE_Result GE_Clear_INT(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    GE_Result ret;

    ret = _GE_Ctrl_IntMode(pGEHalLocal, E_GE_CLEAR_INT);

    return ret;
}

MS_BOOL GE_Tag_Finish(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tagID)
{
    MS_U16 tagID_HW;

    tagID_HW = GE_ReadReg(pGEHalLocal, REG_GE_TAG);
    if (direct_serial_diff(tagID_HW, tagID) >= 0)
    {
        return TRUE;
    }

    return (GE_ReadReg(pGEHalLocal, REG_GE_STAT) & GE_STAT_BUSY) ? FALSE : TRUE;
}

GE_Result GE_WaitTAGID(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tagID)
{
    MS_U16 tagID_HW;
    MS_U8 i;

    tagID_HW = GE_ReadReg(pGEHalLocal, REG_GE_TAG);
    if (tagID_HW < tagID)
    {
        _GE_Ctrl_IntMode(pGEHalLocal, E_GE_CLEAR_INT | E_GE_UNMASK_INT);

        for (i = 0; i < 4; i++)
        {
            GE_WriteReg(pGEHalLocal, REG_GE_TAG_WAIT_L, 0);
            GE_WriteReg(pGEHalLocal, REG_GE_TAG_WAIT_H, tagID);
        }

        _GE_Ctrl_IntMode(pGEHalLocal, E_GE_MASK_INT | E_GE_INT_TAG_MODE);
    }

    return E_GE_OK;
}

GE_Result GE_Restore_HAL_Context(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bNotFirstInit)
{
    MS_U16 i = 0;
    MS_U16 u16RegVal;

    while (_GE_Reg_Backup[i] < GE_TABLE_REGNUM)
    {
        if (bNotFirstInit)
        {
            u16RegVal = GE_ReadReg(pGEHalLocal, _GE_Reg_Backup[i]);
        }
        else
        {
            u16RegVal = GE_ReadReg(pGEHalLocal, _GE_Reg_Backup[i] + GE_TABLE_REGNUM);
        }
        GE_RestoreReg(pGEHalLocal, _GE_Reg_Backup[i], u16RegVal);
        i++;
    }

    return E_GE_OK;
}

// where the first source pixel of a stretch lies, in 1/1000 of the step
#define GE_SCALINGCOEFF_HALF 500
static MS_U16 g_scallingcoeff_mole = GE_SCALINGCOEFF_HALF;

GE_Result GE_SetBltScaleCoeff(MS_U16 scallingcoeff)
{
    if ((scallingcoeff > 0) && (scallingcoeff < 1000))
    {
        g_scallingcoeff_mole = scallingcoeff;
    }
    else
    {
        g_scallingcoeff_mole = GE_SCALINGCOEFF_HALF;
    }

    return E_GE_OK;
}

GE_Result GE_GetBltScaleCoeff(MS_U16 *scallingcoeff)
{
    *scallingcoeff = g_scallingcoeff_mole;

    return E_GE_OK;
}

static MS_U32 GE_CalcBltScaleInit(MS_U16 u16Src, MS_U16 u16Dst)
{
    MS_U16 u16Coeff = READ_ONCE(g_scallingcoeff_mole);
    MS_U32 u32Diff, u32Init;

    if ((u16Coeff == GE_SCALINGCOEFF_HALF) || (u16Dst == 0))
    {
        return GE_Divide2Fixed(u16Src - u16Dst, u16Dst << 1, 0, 12);
    }

    u32Diff = (u16Src >= u16Dst) ? (u16Src - u16Dst) : (u16Dst - u16Src);
    u32Init = div_u64((u64)(u32Diff << 12) * u16Coeff, u16Dst * 1000);
    if (u16Src < u16Dst)
    {
        u32Init = -u32Init;
    }

    return u32Init & 0x1FFF;
}

GE_Result GE_CalcBltScaleRatio(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 u16SrcWidth, MS_U16 u16SrcHeight, MS_U16 u16DstWidth, MS_U16 u16DstHeight, GE_ScaleInfo *pScaleinfo)
{
    if (NULL == pScaleinfo)
    {
        return E_GE_FAIL_PARAM;
    }

    if (u16SrcWidth >= (u16DstWidth << g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin))
    {
        pScaleinfo->x = 0xFFFFFFFF;
    }
    else
    {
        pScaleinfo->x = GE_Divide2Fixed(u16SrcWidth, u16DstWidth, g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin, 12);
    }

    if (u16SrcHeight >= (u16DstHeight << g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin))
    {
        pScaleinfo->y = 0xFFFFFFFF;
    }
    else
    {
        pScaleinfo->y = GE_Divide2Fixed(u16SrcHeight, u16DstHeight, g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin, 12);
    }

    pScaleinfo->init_x = GE_CalcBltScaleInit(u16SrcWidth, u16DstWidth);
    if (u16SrcWidth >= u16DstWidth)
    {
        pScaleinfo->init_x &= (~(1 << 12));
    }
    else
    {
        pScaleinfo->init_x |= (1 << 12);
    }

    pScaleinfo->init_y = GE_CalcBltScaleInit(u16SrcHeight, u16DstHeight);
    if (u16SrcHeight >= u16DstHeight)
    {
        pScaleinfo->init_y &= (~(1 << 12));
    }
    else
    {
        pScaleinfo->init_y |= (1 << 12);
    }

    if (pGEHalLocal->bYScalingPatch)
    {
        if (u16SrcHeight <= 5)
        {
            pScaleinfo->init_y = (1 << 12);
        }
    }

    return E_GE_OK;
}

GE_Result GE_SetBltScaleRatio(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Rect *src, GE_DstBitBltType *dst, GE_Flag flags, GE_ScaleInfo *scaleinfo)
{
    GE_ScaleInfo geScaleinfo, *pGeScaleInfo = scaleinfo;

    if (flags & E_GE_FLAG_BYPASS_STBCOEF)
    {
        _GE_SetBltScaleRatio2HW(pGEHalLocal, scaleinfo);
        return E_GE_OK;
    }
    else if (flags & E_GE_FLAG_BLT_STRETCH)
    {
        if ((src->width - 1) >= (dst->dstblk.width << g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin))
        {
            if (pGEHalLocal->bIsComp == FALSE)
            {
                return E_GE_FAIL_PARAM;
            }
            else
            {
                dst->dstblk.width = ((src->width - 1) >> g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin) + 1;
            }
        }

        if ((src->height - 1) >= (dst->dstblk.height << g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin))
        {
            if (pGEHalLocal->bIsComp == FALSE)
            {
                return E_GE_FAIL_PARAM;
            }
            else
            {
                dst->dstblk.height = ((src->height - 1) >> g_GeChipPro.BltDownScaleCaps.u8ShiftRangeMin) + 1;
            }
        }

        pGeScaleInfo = &geScaleinfo;
        GE_CalcBltScaleRatio(pGEHalLocal, src->width, src->height, dst->dstblk.width, dst->dstblk.height, pGeScaleInfo);
    }
    else
    {
        pGeScaleInfo = &geScaleinfo;
        pGeScaleInfo->x = (1 << 12);
        pGeScaleInfo->y = (1 << 12);
        pGeScaleInfo->init_x = 0;
        pGeScaleInfo->init_y = 0;
    }

    _GE_SetBltScaleRatio2HW(pGEHalLocal, pGeScaleInfo);

    return E_GE_OK;
}

GE_Result GE_BitBltEX_Trape(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Rect *pSrcRect, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_FillTrapezoid(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bYTrapezoid, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Color, GE_ColorDelta *pColorDeltaX, GE_ColorDelta *pColorDeltaY)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetDisaMIUAccess(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16en;

    CamOsPrintf("%s\n", __FUNCTION__);

    u16en = GE_ReadReg(pGEHalLocal, REG_GE_CFG);
    if (enable)
    {
        u16en |= 0x0008;
    }
    else
    {
        u16en &= ~0x0008;
    }
    GE_WriteReg(pGEHalLocal, REG_GE_CFG, u16en);

    return E_GE_OK;
}

GE_Result GE_ClrInvalMIUFlg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16en;

    CamOsPrintf("%s\n", __FUNCTION__);

    u16en = GE_ReadReg(pGEHalLocal, REG_GE_CFG);
    if (enable)
    {
        u16en |= 0x1000;
    }
    else
    {
        u16en &= ~0x1000;
    }
    GE_WriteReg(pGEHalLocal, REG_GE_CFG, u16en);

    return E_GE_OK;
}

GE_Result GE_EnableDynaClkGate(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable)
{
    MS_U16 u16en;

    CamOsPrintf("%s\n", __FUNCTION__);

    u16en = GE_ReadReg(pGEHalLocal, REG_GE_CFG);
    if (enable)
    {
        u16en |= 0x8000;
    }
    else
    {
        u16en &= ~0x8000;
    }
    GE_WriteReg(pGEHalLocal, REG_GE_CFG, u16en);

    return E_GE_OK;
}

GE_Result GE_EnableTrapezoidAA(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_EnableTrapSubPixCorr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable)
{
    return E_GE_NOT_SUPPORT;
}

MS_U16 GE_GetNextTAGID(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bStepTagBefore)
{
    MS_U16 tagID;

    if (bStepTagBefore)
    {
        if (0 == ++pGEHalLocal->pHALShared->global_tagID)
            ++pGEHalLocal->pHALShared->global_tagID;
    }
    tagID = pGEHalLocal->pHALShared->global_tagID;

    return tagID;
}

GE_Result GE_SetVCmdBuffer(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY PhyAddr, GE_VcmqBufSize enBufSize)
{
    MS_U16 u16RegVal;
    MS_U16 i;

    if (enBufSize >= E_GE_VCMD_1024K)
    {
        return E_GE_NOT_SUPPORT;
    }

    PhyAddr = GE_ConvertAPIAddr2HAL(pGEHalLocal, _GFXAPI_MIU_ID(PhyAddr), _GFXAPI_PHYS_ADDR_IN_MIU(PhyAddr));

    for (i = 0; i < 5; i++)
    {
        GE_WriteReg(pGEHalLocal, REG_GE_VCMDQ_BASE_H, (PhyAddr >> 16));
        GE_WriteReg(pGEHalLocal, REG_GE_VCMDQ_BASE_L, (PhyAddr & 0xFFFF));
    }

    u16RegVal = (GE_ReadReg(pGEHalLocal, REG_GE_VCMDQ_SIZE) & ~0x0007);
    GE_WriteReg(pGEHalLocal, REG_GE_VCMDQ_SIZE, u16RegVal | (GE_MapVQ2Reg(enBufSize) & 0x0007));

    return E_GE_OK;
}

GE_Result GE_InitCtxHalPalette(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    MS_U32 u32Idx;

    for (u32Idx = 0; u32Idx < 256; u32Idx++)
    {
        GE_WriteReg(pGEHalLocal, REG_GE_CLUT_CTRL, u32Idx);
        GE_WaitIdle(pGEHalLocal);
        pGEHalLocal->u32Palette[u32Idx] = ((MS_U32)(GE_ReadReg(pGEHalLocal, REG_GE_CLUT_L) & 0x00FF) << 24)
                                        | ((MS_U32)(GE_ReadReg(pGEHalLocal, REG_GE_CLUT_L) >> 8) << 16)
                                        | ((MS_U32)(GE_ReadReg(pGEHalLocal, REG_GE_CLUT_H) & 0x00FF) << 8)
                                        | ((MS_U32)(GE_ReadReg(pGEHalLocal, REG_GE_CLUT_H) >> 8));
    }

    pGEHalLocal->bPaletteDirty = FALSE;

    return E_GE_OK;
}

void GE_Init_HAL_Context(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_CTX_HAL_SHARED *pHALShared, MS_BOOL bNeedInitShared)
{
    memset(pGEHalLocal, 0, sizeof(*pGEHalLocal));

    if (bNeedInitShared)
    {
        memset(pHALShared, 0, sizeof(*pHALShared));
        pHALShared->global_tagID = 1;
    }

    pGEHalLocal->pHALShared = pHALShared;
    pGEHalLocal->bYScalingPatch = FALSE;
}

GE_Result GE_Set_IOMap_Base2(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_VIRT addr)
{
    pGEHalLocal->va_mmio_base2 = addr;

    return E_GE_OK;
}

GE_Result GE_SetClock(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bOnOff)
{
    MS_U16 u16tmp = 0;

    u16tmp = *((volatile MS_U16 *)(pGEHalLocal->va_mmio_base + 0x1720));
    if (bOnOff)
    {
        u16tmp &= ~0x1;
    }
    else
    {
        u16tmp |= 0x1;
    }
    *((volatile MS_U16 *)(pGEHalLocal->va_mmio_base + 0x1720)) = u16tmp;

    return E_GE_OK;
}

MS_BOOL GE_NonOnePixelModeCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, PatchBitBltInfo *patchInfo)
{
    GE_ScaleInfo geScaleinfo;
    GE_Result ret;

    patchInfo->scaleinfo = &geScaleinfo;
    ret = GE_CalcBltScaleRatio(pGEHalLocal, patchInfo->src.width, patchInfo->src.height, patchInfo->dst.dstblk.width, patchInfo->dst.dstblk.height, patchInfo->scaleinfo);

    if (ret == E_GE_FAIL_PARAM)
    {
        return pGEHalLocal->pGeChipPro->bFourPixelModeStable;
    }
    else if ((patchInfo->scaleinfo->init_x >= 0x1000) || (patchInfo->scaleinfo->init_y >= 0x1000))
    {
        return FALSE;
    }

    return pGEHalLocal->pGeChipPro->bFourPixelModeStable;
}

GE_Result HAL_GE_EnableCalcSrc_WidthHeight(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable)
{
    MS_U16 u16en;

    u16en = GE_ReadReg(pGEHalLocal, REG_GE_EN);

    if (bEnable)
    {
        if (u16en & 0x4000)
        {
            GE_WriteReg(pGEHalLocal, REG_GE_EN, u16en | 0x2000);
        }
    }
    else
    {
        GE_WriteReg(pGEHalLocal, REG_GE_EN, u16en & ~0x2000);
    }

    return E_GE_OK;
}

GE_Result GEWD_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 *value)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GEWD_WriteReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetTLBMode(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_TLB_Mode tlb_type)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_GetTLBSRCADDR(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY *addr)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_GetTLBDSTADDR(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY *addr)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetTLBSrcBaseAddr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY addr)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetTLBDstBaseAddr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY addr)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_FlushTLBTable(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_SetTLBTag(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tag)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_StopFlushTLB(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    return E_GE_NOT_SUPPORT;
}

GE_Result GE_Get_MIU_INTERVAL(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 miu, MS_PHY *value)
{
    if (miu == 2)
    {
        *value = HAL_MIU2_BASE;
    }
    else if (miu == 1)
    {
        *value = HAL_MIU1_BASE;
    }
    else if (miu == 0)
    {
        *value = 0;
    }
    else
    {
        *value = 0;
        return E_GE_FAIL;
    }

    return E_GE_OK;
}

GE_Result HAL_GE_AdjustDstWin(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bDstXInv)
{
    MS_U16 u16ClipL = 0, u16ClipR = 0;
    MS_U16 u16DstX = 0;

    u16DstX = GE_ReadReg(pGEHalLocal, REG_GE_PRIM_V1_X);

    if (bDstXInv == FALSE)
    {
        u16ClipR = GE_ReadReg(pGEHalLocal, REG_GE_CLIP_R);
        if (u16DstX > u16ClipR)
        {
            GE_WriteReg(pGEHalLocal, REG_GE_PRIM_V1_X, u16ClipR);
        }
    }
    else
    {
        u16ClipL = GE_ReadReg(pGEHalLocal, REG_GE_CLIP_L);
        if (u16DstX < u16ClipL)
        {
            GE_WriteReg(pGEHalLocal, REG_GE_PRIM_V1_X, u16ClipL);
        }
    }

    return E_GE_OK;
}

GE_Result HAL_GE_AdjustRotateDstWin(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8Rotate)
{
    return E_GE_OK;
}

GE_Result HAL_GE_exit(GE_CTX_HAL_LOCAL *pGEHalLocal)
{
    printk("##### HAL_GE_exit :%d\n", 1);
    return E_GE_OK;
}

GE_Result HAL_GE_SetBurstMiuLen(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable, MS_U32 u32BurstLen)
{
    MS_U16 u16Reg = 0;

    u16Reg = GE_ReadReg(pGEHalLocal, REG_GE_DBG);
    u16Reg &= 0x0DFF;
    u16Reg |= (((u32BurstLen - 1) << 8) & 0xF200);
    GE_WriteReg(pGEHalLocal, REG_GE_DBG, u16Reg);

    u16Reg = GE_ReadReg(pGEHalLocal, REG_GE_CFG);
    if (bEnable)
        u16Reg |= 0x0080;
    else
        u16Reg &= ~0x0080;
    GE_WriteReg(pGEHalLocal, REG_GE_CFG, u16Reg);

    return E_GE_OK;
}
