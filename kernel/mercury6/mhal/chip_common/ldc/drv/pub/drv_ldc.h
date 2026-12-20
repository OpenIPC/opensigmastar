#ifndef _CHIP_COMMON_LDC_DRV_PUB_DRV_LDC_H_
#define _CHIP_COMMON_LDC_DRV_PUB_DRV_LDC_H_

#include "../../hal/common/pub/hal_ldc_def_all.h"
#include "cam_os_wrapper.h"

typedef struct _LdcTblInfo_t LdcTblInfo_t;

typedef struct _LdcInst_t LdcInst_t;

typedef struct _LdcDev_t LdcDev_t;

struct _DRV_LDC_FRM_ATTR
{
    uint32 u32InputFmt;
    uint32 u32FbWidthMode;
    uint32 u32ImgYAddr;
    uint32 u32ImgUAddr;
    uint32 u32ImgVAddr;
    uint32 u32MiuSelect;
    uint32 u32ImgPitch;
    uint32 u32BlockNum;
    uint32 u32FrmInCnt;
    uint32 u32IsFrmStart;
};

typedef struct _DRV_LDC_FRM_ATTR DRV_LDC_FRM_ATTR;

struct _DRV_LDC_BLK_ATTR
{
    uint32 u32DeltaBaseX;
    uint32 u32DeltaBaseY;
    uint32 u32InputStX;
    uint32 u32InputStY;
    uint32 u32InputW;
    uint32 u32InputH;
    uint32 u32InputXratio;
    uint32 u32InputYratio;
    uint32 bOutCrop;
    uint32 u32OutputStX;
    uint32 u32OutputStY;
    uint32 u32OutputW;
    uint32 u32OutputH;
    uint32 u32PosTblAddr;
    uint32 u32DeltaTblAddr;
    uint32 u32MaskTblAddr;
    uint32 bMaskTblEn;
};

typedef struct _DRV_LDC_BLK_ATTR DRV_LDC_BLK_ATTR;

struct _DRV_LDC_WDMA_MIU_PRIO_ATTR
{
    uint32 u32HpCutInEn0;
    uint32 u32HpCutInEn1;
    uint32 u32HpCutMin0;
    uint32 u32HpCutMin1;
    uint32 u32HpMask;
    uint32 u32ReqMaskY;
    uint32 u32ReqMaskUV;
    uint32 u32ReqLenY;
    uint32 u32ReqLenUV;
    uint32 u32ReqThdY;
    uint32 u32ReqThdUV;
    uint32 u32LastCtrlY;
    uint32 u32LastCtrlUV;
    uint32 u32ForcePrioEn;
    uint32 u32ForcePrioByWfEn;
    uint32 u32PrioByWfEn;
    uint32 u32PrioThd;
    uint32 u32MaxLenR0;
    uint32 u32MaxLenR1;
    uint32 u32MaxLenAll;
    uint32 u32LdcPrio;
};

typedef struct _DRV_LDC_WDMA_MIU_PRIO_ATTR DRV_LDC_WDMA_MIU_PRIO_ATTR;

struct _DRV_LDC_WDMA_CSC_ATTR
{
    uint32 u32CbsBri;
    uint32 u32CbsClampMode;
    uint32 u32CscY2rEn;
    uint32 u32CscY2rYOfst8;
    uint32 u32CscY2rCbOfst8;
    uint32 u32CscY2rCrOfst8;
    uint32 u32CscY2rA11;
    uint32 u32CscY2rA12;
    uint32 u32CscY2rA13;
    uint32 u32CscY2rA21;
    uint32 u32CscY2rA22;
    uint32 u32CscY2rA23;
    uint32 u32CscY2rA31;
    uint32 u32CscY2rA32;
    uint32 u32CscY2rA33;
};

typedef struct _DRV_LDC_WDMA_CSC_ATTR DRV_LDC_WDMA_CSC_ATTR;

struct _DRV_LDC_WDMA_ATTR
{
    uint32 u32ARGBModeAValue;
    uint32 u32WdmaEn;
    uint32 u32WdmaOutFmt;
    uint32 u32WdmaYAddr;
    uint32 u32WdmaUAddr;
    uint32 u32WdmaVAddr;
    uint32 u32WdmaHSize;
    uint32 u32WdmaVSize;
    uint32 u32WdmaMiuSel;
    uint32 u32LnOfstEn;
    uint32 u32YLineOfst;
    uint32 u32UVLineOfst;
    uint32 u32HMirrorEn;
    uint32 u32VFlipEn;
};

typedef struct _DRV_LDC_WDMA_ATTR DRV_LDC_WDMA_ATTR;

struct _LdcTblInfo_t
{
    uint32 u32InputFmt;
    uint32 u32FbWidthMode;
    uint32 bMaskTblEn;
    uint32 u32WdmaOutFmt;
    uint32 u32HMirrorEn;
    uint32 u32VFlipEn;
};

struct _LdcInst_t
{
    CamOsAtomic_t stRefCnt;
    void (*release)(void *);
    void (*adduser)(void *);
    CamOsMutex_t stInstMutex;
    LdcDev_t *pstDevice;
    LdcTblInfo_t stTblInfo;
    int iState;
    int iInstIdx;
    uint32 pu32CmdBuf[320];
    uint32 u32CurCmdLen;
    uint32 u32CurViewBlockCnt;
    uint32 u32TotalBlockCnt;
    uint32 u32PreMiFrmInCnt;
    uint32 u32FrmInCnt;
    uint32 u32FrmDoneCnt;
    uint32 u32BlkDoneCnt;
    uint32 u32BlkErrCnt;
    uint32 u32IsrDoneCnt;
    uint32 u32IsrErrCnt;
    uint32 u32BlkFence;
};

struct _LdcDev_t
{
    uint32 u32DevId;
    CamOsAtomic_t stInstCnt;
    CamOsMutex_t stDevMutex;
    LdcInst_t *pstInsts[2];
    int iState;
    uint32 u32IrqNum;
};

void DRV_LDC_Init_Sysfs(void *pvDevice);

void DRV_LDC_Init_KernelModule(void);

void DRV_LDC_Init_ClockSetting(void);

void DRV_LDC_DeInit_KernelModule(void);

void DRV_LDC_DeInit_ClockSetting(void);

void DRV_LDC_ModulePreSetClkRate(uint32 u32ClockRate);

void DRV_LDC_ModulePreSetClkIdx(int32 s32ClockIdx);

uint32 DRV_LDC_GetMaskTblEn(void);

uint32 DRV_LDC_DevClkGetRate(void);

uint32 DRV_LDC_DevClkGetEnable(void);

uint32 DRV_LDC_DevClkSetByRate(uint32 u32ClkRateHz, uint32 bForceRIU);

uint32 DRV_LDC_DevClkSetByIndex(uint32 u32ClkIdx, uint32 bForceRIU);

uint32 DRV_LDC_DevCloseClk(uint32 bForceRIU);

uint32 DRV_LDC_DevClkInit(uint32 u32DevId);

uint32 DRV_LDC_DevClkDeInit(uint32 u32DevId);

uint32 DRV_LDC_DevGetResourceBank(uint32 u32DevId, void **ppvLdcBase, uint32 *pu32Size);

uint32 DRV_LDC_DevGetResourceIrq(uint32 u32DevId, uint32 *pu32IrqNum);

long unsigned int DRV_LDC_GetFileSize(void *pfp);

uint32 DRV_LDC_DevSetBank(LdcDev_t *pstDev, uint32 u32LdcBankAddr);

uint32 DRV_LDC_DevInitModule(LdcDev_t *pstDev);

uint32 DRV_LDC_DevDeInitModule(LdcDev_t *pstDev);

int32 DRV_LDC_DevRegister(LdcDev_t *pstDev, LdcInst_t *pstInst);

uint32 DRV_LDC_DevUnRegister(LdcDev_t *pstDev, LdcInst_t *pstInst);

uint32 DRV_LDC_DevIsrFunc(LdcDev_t *pstDev);

LdcInst_t *DRV_LDC_InstAcquire(LdcDev_t *pstDev);

uint32 DRV_LDC_InstSetFrmAttr(void *pvInst, void *pvFrmAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 DRV_LDC_InstSetBlkAttr(void *pvInst, void *pvBlkAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 DRV_LDC_InstSetWdmaMiuPrioAttr(void *pvInst, void *pvMiuPrioAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 DRV_LDC_InstSetWdmaCscAttr(void *pvInst, void *pvCscAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 DRV_LDC_InstSetWdmaAttr(void *pvInst, void *pvWdmaAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 DRV_LDC_InstExecDeWarp(void *pvInst, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen);

uint32 DRV_LDC_InstReExecDeWarp(void *pvInst);

uint32 DRV_LDC_InstWaitDone(void *pvInst);

extern uint32 m_u32LdcOdLevel;

extern uint32 m_u32LdcReTrigCnt[640];

extern void *m_pvLdcDevHandle;

#endif
