#ifndef _MHAL_CHIP_COMMON_LDC_DRV_PUB_DRV_LDC_H_
#define _MHAL_CHIP_COMMON_LDC_DRV_PUB_DRV_LDC_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../../hal/common/pub/hal_ldc_def_all.h"
#include "cam_os_wrapper.h"

typedef struct LdcTblInfoT_s LdcTblInfo_t;

typedef struct LdcInstT_s LdcInst_t;

typedef struct LdcDevT_s LdcDev_t;

struct DrvLdcFrmAttr_s
{
    UINT32 u32WorkMode;
    UINT32 u32InputFmt;
    UINT32 u32FbWidthMode;
    LDC_PHY u32ImgYAddr;
    LDC_PHY u32ImgUAddr;
    LDC_PHY u32ImgVAddr;
    LDC_PHY u32ImgWAddr;
    LDC_PHY u32ImgPXAddr;
    LDC_PHY u32ImgPYAddr;
    UINT32 u32MiuSelect;
    UINT32 u32ImgPitch;
    UINT32 u32BlockNum;
    UINT32 u32FrmInCnt;
    UINT32 u32IsFrmStart;
    UINT16 u16EisA11;
    UINT16 u16EisA12;
    UINT16 u16EisA13;
    UINT16 u16EisA21;
    UINT16 u16EisA22;
    UINT16 u16EisA23;
    UINT16 u16EisA31;
    UINT16 u16EisA32;
    UINT16 u16EisA33;
    UINT8 u8PatternGenEn;
    UINT8 u8PatternGenY0;
    UINT8 u8PatternGenU0;
    UINT8 u8PatternGenV0;
    UINT8 u8PatternGenY1;
    UINT8 u8PatternGenU1;
    UINT8 u8PatternGenV1;
    UINT8 u8PatternGenColorBar_w;
};

typedef struct DrvLdcFrmAttr_s DrvLdcFrmAttr_t;

struct DrvLdcBlkAttr_s
{
    UINT32 u32DeltaBaseX;
    UINT32 u32DeltaBaseY;
    UINT32 u32DeltaTableM;
    UINT32 u32DeltaTableW;
    UINT32 u32DeltaTableH;
    UINT32 u32InputStX;
    UINT32 u32InputStY;
    UINT32 u32InputW;
    UINT32 u32InputH;
    UINT32 u32InputXratio;
    UINT32 u32InputYratio;
    UINT32 bOutCrop;
    UINT32 bMaskTable;
    UINT32 u32OutputStX;
    UINT32 u32OutputStY;
    UINT32 u32OutputW;
    UINT32 u32OutputH;
    UINT32 u32EisStartX;
    UINT32 u32EisStartY;
    LDC_PHY u32PosTblAddr;
    LDC_PHY u32DeltaTblAddr;
    LDC_PHY u32MaskTblAddr;
    UINT32 bOverUvDis;
    UINT32 bBoundExtEn;
    UINT32 bYOnlyEn;
    UINT32 bMaskTblEn;
};

typedef struct DrvLdcBlkAttr_s DrvLdcBlkAttr_t;

struct LdcTblInfoT_s
{
    UINT32 u32InputFmt;
    UINT32 u32FbWidthMode;
    UINT32 bOverUvDis;
    UINT32 bBoundExtEn;
    UINT32 bYOnlyEn;
    UINT32 bMaskTblEn;
    UINT32 u32WdmaOutFmt;
    UINT32 u32HMirrorEn;
    UINT32 u32VFlipEn;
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
    UINT32 pu32CmdBuf[60];
    UINT32 u32CurCmdLen;
    UINT32 u32CurViewBlockCnt;
    UINT32 u32TotalBlockCnt;
    UINT32 u32PreMiFrmInCnt;
    UINT32 u32FrmInCnt;
    UINT32 u32FrmDoneCnt;
    UINT32 u32BlkDoneCnt;
    UINT32 u32BlkErrCnt;
    UINT32 u32IsrDoneCnt;
    UINT32 u32IsrErrCnt;
    UINT32 u32BlkFence;
};

struct LdcDevT_s
{
    UINT32 u32DevId;
    CamOsAtomic_t stInstCnt;
    CamOsMutex_t stDevMutex;
    LdcInst_t *pstInsts[16];
    int iState;
    UINT32 u32IrqNum;
    UINT32 u32WorkMode;
};

void DrvLdcInitializeSysfs(void *pvDevice);

void DRV_LDC_Init_KernelModule(void);

void DRV_LDC_DeInit_KernelModule(void);

UINT32 DrvLdcGetMaskTableEnable(void);

UINT32 DrvLdcDeviceGetResourceBank(UINT32 u32DevId, void **ppvLdcBase, UINT32 *pu32Size);

UINT32 DrvLdcDeviceGetResourceIrq(UINT32 u32DevId, UINT32 *pu32IrqNum);

UINT32 DrvLdcDeviceInitializeModule(LdcDev_t *pstDev);

UINT32 DrvLdcDeviceDeInitializeModule(LdcDev_t *pstDev);

INT32 DrvLdcDeviceRegister(LdcDev_t *pstDev, LdcInst_t *pstInst);

UINT32 DrvLdcDeviceUnRegister(LdcDev_t *pstDev, LdcInst_t *pstInst);

UINT32 DrvLdcDeviceIsrFunction(LdcDev_t *pstDev);

LdcInst_t *DrvLdcInstanceAcquire(LdcDev_t *pstDev);

UINT32 DrvLdcInstanceSetFrameAttribute(void *pvInst, void *pvFrmAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen);

UINT32 DrvLdcInstanceSetBlockAttribute(void *pvInst, void *pvBlkAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen);

UINT32 DrvLdcInstanceExecuteDeWarp(void *pvInst, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen);

UINT32 DrvLdcInstanceWaitDone(void *pvInst);

UINT32 DrvLdcInstanceResetEngine(void *pvInst);

UINT32 DrvLdcInstanceDisableLdc(LdcDev_t *pstDev, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

UINT32 DrvLdcInstanceClreaIrq(LdcDev_t *pstDev, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

#endif
