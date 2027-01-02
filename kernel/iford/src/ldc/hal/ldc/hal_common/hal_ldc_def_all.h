#ifndef _IMPL_LDC_HAL_LDC_HAL_COMMON_HAL_LDC_DEF_ALL_H_
#define _IMPL_LDC_HAL_LDC_HAL_COMMON_HAL_LDC_DEF_ALL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct LdcDevT_s;
struct LdcInstT_s;
struct LdcTblInfoT_s;

typedef MI_PHY LDC_PHY;

typedef struct
{
    MI_U32 u32ClkSpeed;
    MI_U32 u32ClkIdx;
} HalLdcClk_t;

typedef struct LdcTblInfoT_s LdcTblInfo_t;

typedef struct LdcInstT_s LdcInst_t;

typedef struct LdcDevT_s LdcDev_t;

struct DrvLdcFrmAttr_s
{
    MI_U32 u32WorkMode;
    MI_U32 u32InputFmt;
    MI_U32 u32FbWidthMode;
    LDC_PHY u32ImgYAddr;
    LDC_PHY u32ImgUAddr;
    LDC_PHY u32ImgVAddr;
    LDC_PHY u32ImgWAddr;
    LDC_PHY u32ImgPXAddr;
    LDC_PHY u32ImgPYAddr;
    MI_U32 u32MiuSelect;
    MI_U32 u32ImgPitchX;
    MI_U32 u32ImgPitchY;
    MI_U32 u32BlockNum;
    MI_U32 u32FrmInCnt;
    MI_U32 u32IsFrmStart;
    MI_U16 u16EisA11;
    MI_U16 u16EisA12;
    MI_U16 u16EisA13;
    MI_U16 u16EisA21;
    MI_U16 u16EisA22;
    MI_U16 u16EisA23;
    MI_U16 u16EisA31;
    MI_U16 u16EisA32;
    MI_U16 u16EisA33;
    MI_U8 u8PatternGenEn;
    MI_U8 u8PatternGenY0;
    MI_U8 u8PatternGenU0;
    MI_U8 u8PatternGenV0;
    MI_U8 u8PatternGenY1;
    MI_U8 u8PatternGenU1;
    MI_U8 u8PatternGenV1;
    MI_U8 u8PatternGenColorBar_w;
    MI_U8 u8DeltaBaseX;
    MI_U8 u8DeltaBaseY;
    MI_U8 u8OverUvDis;
    MI_U8 u8BoundExtEn;
    MI_U8 u8YOnlyEn;
    LDC_PHY u32DeltaTblAddr;
    LDC_PHY u32MaskTblAddr;
    LDC_PHY u32TileBufAddr;
    MI_U8 u8FrmIdx;
    MI_U16 u16SplitPosX;
    MI_U16 u16SplitEn;
    MI_U8 u8StiGenEn;
    MI_U16 u16StiGainsShft;
    MI_U16 u16StiGains;
};

typedef struct DrvLdcFrmAttr_s DrvLdcFrmAttr_t;

struct DrvLdcWdmaAttr_s
{
    MI_U32 u32ARGBModeAValue;
    MI_U32 u32WdmaEn;
    MI_U32 u32WdmaOutFmt;
    LDC_PHY u32WdmaYAddr;
    LDC_PHY u32WdmaUAddr;
    LDC_PHY u32WdmaVAddr;
    LDC_PHY u32WdmaYAddr1;
    LDC_PHY u32WdmaUAddr1;
    LDC_PHY u32WdmaVAddr1;
    MI_U32 u32WdmaHSize;
    MI_U32 u32WdmaVSize;
    MI_U32 u32WdmaMiuSel;
    MI_U32 u32LnOfstEn;
    MI_U32 u32YLineOfst;
    MI_U32 u32UVLineOfst;
    MI_U32 u32HMirrorEn;
    MI_U32 u32VFlipEn;
    MI_U16 u16SplitPosX;
    MI_U16 u16SplitEn;
    MI_U16 u16Stride0;
    MI_U16 u16Stride1;
};

typedef struct DrvLdcWdmaAttr_s DrvLdcWdmaAttr_t;

struct LdcTblInfoT_s
{
    MI_U32 u32InputFmt;
    MI_U32 u32FbWidthMode;
    MI_U32 bOverUvDis;
    MI_U32 bBoundExtEn;
    MI_U32 bYOnlyEn;
    MI_U32 bMaskTblEn;
    MI_U32 u32WdmaOutFmt;
    MI_U32 u32HMirrorEn;
    MI_U32 u32VFlipEn;
};

struct LdcInstT_s
{
    CamOsAtomic_t stRefCnt;
    void (*release)(void *);
    void (*adduser)(void *);
    CamOsMutex_t stInstMutex;
    LdcDev_t *pstDevice;
    LdcTblInfo_t stTblInfo;
    int iState;
    int iInstIdx;
    MI_U32 pu32CmdBuf[320];
    MI_U32 u32CurCmdLen;
    MI_U32 u32CurViewBlockCnt;
    MI_U32 u32TotalBlockCnt;
    MI_U32 u32PreMiFrmInCnt;
    MI_U32 u32FrmInCnt;
    MI_U32 u32FrmDoneCnt;
    MI_U32 u32BlkDoneCnt;
    MI_U32 u32BlkErrCnt;
    MI_U32 u32IsrDoneCnt;
    MI_U32 u32IsrErrCnt;
    MI_U32 u32BlkFence;
};

struct LdcDevT_s
{
    MI_U8 u8DevId;
    MI_U32 u32ClkRate;
    void *pClkHandle;
    CamOsAtomic_t stInstCnt;
    CamOsMutex_t stDevMutex;
    LdcInst_t *pstInsts[16];
    int iState;
    MI_U32 u32IrqNum;
    MI_U32 u32WorkMode;
};

#endif
