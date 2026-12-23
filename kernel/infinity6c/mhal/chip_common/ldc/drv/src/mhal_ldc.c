#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_ldc.h"
#include "cam_os_wrapper.h"
#include "../../hal/common/pub/hal_ldc_def_all.h"
#include "../pub/drv_ldc.h"
#include "../../hal/infinity6c/pub/hal_ldc.h"

#define LDC_CMDQ_REG(bank, reg)  (((bank) << 8) + ((reg) << 1))
#define LDC_CMDQ_BANK0           0x1378
#define LDC_CMDQ_BANK2           0x137A
#define LDC_MAX_CMD_LEN(pstInst) (sizeof((pstInst)->pu32CmdBuf) / sizeof(MHAL_CMDQ_MultiCmdBuf_t))
#define LDC_CMDQ_RETRY_CNT       1000
#define LDC_CMDQ_RETRY_DELAY_US  2000
#define LDC_CMDQ_ERR_STATUS      0x1700
#define LDC_RETRIG_CNT           10
#define LDC_CLK_RATE             11520
#define LDC_MAX_INST_NUM         16

UINT32 g_u32LdcReTriggerCount[LDC_RETRIG_CNT];
void  *g_pLdcDeviceHandle;

static inline MHAL_ErrCode_e _LdcCheckHeader(void *pvHeader, MS_U32 u32Size)
{
    MHAL_ErrCode_e      eError = 0;
    MHAL_LDC_VERSION_T *pstVer = (MHAL_LDC_VERSION_T *)pvHeader;

    if (pstVer->u32Size != u32Size)
    {
        LDC_ERR(78, "The header has a wrong size %i should be %i\r\n", pstVer->u32Size, u32Size);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if ((pstVer->stVersion.u8VersionMajor != 1) || (pstVer->stVersion.u8VersionMinor != 0))
    {
        LDC_ERR(86, "The version does not match\r\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

void MHAL_LDC_InitKernelModule(void)
{
    DRV_LDC_Init_KernelModule();
}

void MHAL_LDC_DeInitKernelModule(void)
{
    DRV_LDC_DeInit_KernelModule();
}

MS_S32 MHAL_LDC_CreateDevice(MS_U32 u32DevId, MHAL_LDC_DEV_HANDLE *ppDevHandle)
{
    LdcDev_t *pstDev;
    void     *pvLdcBankBase = NULL;
    UINT32    u32BankSize   = 0;
    UINT32    u32DrvRet;

    if (ppDevHandle == NULL)
    {
        LDC_ERR(126, "NULL Pointer\r\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    *ppDevHandle = NULL;

    pstDev = CamOsMemAlloc(sizeof(LdcDev_t));
    if (pstDev == NULL)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstDev->u32DevId = u32DevId;

    CamOsMutexInit(&pstDev->stDevMutex);
    CamOsAtomicSet(&pstDev->stInstCnt, 0);

    u32DrvRet = DrvLdcDeviceGetResourceBank(u32DevId, &pvLdcBankBase, &u32BankSize);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(145, "Get Bank Fail\r\n");
        goto CREATE_DEVICE_FAIL;
    }

    u32DrvRet = DrvLdcDeviceGetResourceIrq(u32DevId, &pstDev->u32IrqNum);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(165, "Get IrqNum Fail\r\n");
        goto CREATE_DEVICE_FAIL;
    }

    u32DrvRet = DrvLdcDeviceInitializeModule(pstDev);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(172, "Init Module Fail\r\n");
        goto CREATE_DEVICE_FAIL;
    }

    memset(g_u32LdcReTriggerCount, 0, sizeof(g_u32LdcReTriggerCount));

    g_pLdcDeviceHandle = pstDev;

    *ppDevHandle = pstDev;

    return 0;

CREATE_DEVICE_FAIL:

    CamOsMemRelease(pstDev);

    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MHAL_LDC_DestroyDevice(MHAL_LDC_DEV_HANDLE pDevHandle)
{
    MHAL_ErrCode_e eError = 0;
    LdcDev_t      *pstDev = (LdcDev_t *)pDevHandle;
    UINT32         u32DrvRet;

    if (pstDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }

    if (CamOsAtomicRead(&pstDev->stInstCnt))
    {
        LDC_ERR(206, "Some Instace Not DeInit\r\n");
    }

    u32DrvRet = DrvLdcDeviceDeInitializeModule(pstDev);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(212, "DeInit Module Fail\r\n");
    }

    CamOsMutexDestroy(&pstDev->stDevMutex);

    CamOsMemRelease(pstDev);

    return eError;
}

MS_S32 MHAL_LDC_GetDevConfig(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, void *pvParam)
{
    MHAL_ErrCode_e         eError;
    LdcDev_t              *pstDev      = (LdcDev_t *)pDevHandle;
    LdcInst_t             *pstInst;
    MHAL_LDC_PARAM_INIT_T *pstLdcParam = (MHAL_LDC_PARAM_INIT_T *)pvParam;
    UINT32                 u32CurInstId;

    u32CurInstId = HalLdcGetCurExecInstId(pstDev->u32DevId);

    if ((pstDev == NULL) || (pstLdcParam == NULL))
    {
        LDC_ERR(252, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (eType > 7)
    {
        return E_MHAL_ERR_NULL_PTR;
    }

    eError = _LdcCheckHeader(pstLdcParam, sizeof(MHAL_LDC_PARAM_INIT_T));
    if (eError != 0)
    {
        return eError;
    }

    if (eType == 0)
    {
        pstLdcParam->u32Val = pstDev->u32IrqNum;
        return 0;
    }

    if (eType == 1)
    {
        pstLdcParam->u32Val = LDC_CLK_RATE;
        return 0;
    }

    pstInst = pstDev->pstInsts[u32CurInstId];
    if (pstInst == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }

    switch (eType)
    {
        case 2:
            pstLdcParam->u32Val = pstInst->u32FrmInCnt;
            break;
        case 3:
            pstLdcParam->u32Val = pstInst->u32FrmDoneCnt;
            break;
        case 4:
            pstLdcParam->u32Val = pstInst->u32BlkDoneCnt;
            break;
        case 5:
            pstLdcParam->u32Val = pstInst->u32BlkErrCnt;
            break;
        case 6:
            pstLdcParam->u32Val = pstInst->u32IsrDoneCnt;
            break;
        case 7:
            pstLdcParam->u32Val = pstInst->u32IsrErrCnt;
            break;
    }

    return 0;
}

MS_S32 MHAL_LDC_GetDevCapability(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, MHAL_LDC_DEV_CAPABILITY_U *pstDevCaps)
{
    MHAL_ErrCode_e eError = 0;
    LdcDev_t      *pstDev = (LdcDev_t *)pDevHandle;

    if ((pstDev == NULL) || (pstDevCaps == NULL))
    {
        LDC_ERR(335, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (eType > 7)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    switch (eType)
    {
        case 0:
            pstDevCaps->stInputRes.u32Min_w = 32;
            pstDevCaps->stInputRes.u32Max_w = 4064;
            pstDevCaps->stInputRes.u32Min_h = 32;
            pstDevCaps->stInputRes.u32Max_h = 4064;
            break;
        case 1:
            pstDevCaps->stOutputRes.u32Min_w = 32;
            pstDevCaps->stOutputRes.u32Max_w = 4064;
            pstDevCaps->stOutputRes.u32Min_h = 32;
            pstDevCaps->stOutputRes.u32Max_h = 4064;
            break;
        default:
            break;
    }

    return eError;
}

MS_S32 MHAL_LDC_CreateInstance(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_LDC_INST_HANDLE *ppInstHandle)
{
    LdcDev_t  *pstDev = (LdcDev_t *)pDevHandle;
    LdcInst_t *pstInst;
    MS_U32     u32InstIdx;

    if (pstDev == NULL)
    {
        LDC_ERR(383, "Dev Not Init\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (ppInstHandle == NULL)
    {
        LDC_ERR(389, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    pstInst = DrvLdcInstanceAcquire(pstDev);
    if (pstInst == NULL)
    {
        LDC_ERR(395, "NULL Pointer\r\n");
        return E_MHAL_ERR_BUSY;
    }

    for (u32InstIdx = 0; u32InstIdx < LDC_MAX_INST_NUM; u32InstIdx++)
    {
        if (pstDev->pstInsts[u32InstIdx] == NULL)
        {
            break;
        }
    }

    pstInst->iInstIdx = u32InstIdx;

    if (DrvLdcDeviceRegister(pstDev, pstInst) >= 0)
    {
        *ppInstHandle = pstInst;
        CamOsAtomicIncReturn(&pstDev->stInstCnt);
        return 0;
    }

    CamOsMemRelease(pstInst);

    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MHAL_LDC_DestroyInstance(MHAL_LDC_INST_HANDLE pInstHandle)
{
    MHAL_ErrCode_e eError  = 0;
    LdcInst_t     *pstInst = (LdcInst_t *)pInstHandle;
    LdcDev_t      *pstDev;

    if ((pstInst == NULL) || ((pstDev = pstInst->pstDevice) == NULL))
    {
        LDC_ERR(446, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    DrvLdcDeviceUnRegister(pstDev, pstInst);

    CamOsMutexDestroy(&pstInst->stInstMutex);
    CamOsMemRelease(pstInst);

    CamOsAtomicDecAndTest(&pstDev->stInstCnt);

    return eError;
}

inline MS_S32 MHAL_LDC_SetCscR2yAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_CSC_CONFIG_T *pstCscConfig, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    return 0;
}

MS_S32 MHAL_LDC_SetCscY2rAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_CSC_CONFIG_T *pstCscConfig, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    return 0;
}

MS_S32 MHAL_LDC_SetFrmAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e  eError = 0;
    DrvLdcFrmAttr_t stFrmAttr;
    LdcInst_t      *pstInst = (LdcInst_t *)pInstHandle;
    UINT32          u32DrvRet;
    MS_U32          u32MaxCmdLen;
    MS_U32          u32RegAddr;
    MS_U16          u16RegValue;
    static int      seq      = 120;
    int             seqStart = 121;
    int             seqEnd   = 130;

    if (pstInst->pstDevice->iState == 2)
    {
        pstInst->pstDevice->iState = 0;
    }
    else
    {
        LDC_ERR(605, "Set Frm Attr Busy\r\n");
        return 0;
    }

    seq = (seq < seqEnd) ? (seq + 1) : seqStart;

    if ((pstInst == NULL) || (pstFrmCfg == NULL))
    {
        LDC_ERR(617, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    memset(&stFrmAttr, 0, sizeof(stFrmAttr));

    if (pstCmdQInf)
    {
        u32RegAddr  = LDC_CMDQ_REG(LDC_CMDQ_BANK2, 0x00);
        u16RegValue = 0x0000;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);
        u16RegValue = 0x0001;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);
    }

    switch (pstFrmCfg->eWorkMode)
    {
        case MHAL_LDC_WORK_MODE_LDC:
            pstInst->pstDevice->u32WorkMode = 0;
            break;
        case MHAL_LDC_WORK_MODE_EIS:
            pstInst->pstDevice->u32WorkMode = 1;
            break;
        default:
            pstInst->pstDevice->u32WorkMode = 2;
            break;
    }

    switch (pstFrmCfg->eImgFmt)
    {
        case MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR:
            stFrmAttr.u32InputFmt = 0;
            break;
        case MHAL_LDC_IMG_FMT_YUV420_PLANAR:
            stFrmAttr.u32InputFmt = 1;
            break;
        case MHAL_LDC_IMG_FMT_ARGB8888:
            stFrmAttr.u32InputFmt = 2;
            break;
        case MHAL_LDC_IMG_FMT_BGRA8888:
            stFrmAttr.u32InputFmt = 3;
            break;
        case MHAL_LDC_IMG_FMT_RGBA8888:
            stFrmAttr.u32InputFmt = 4;
            break;
        default:
            stFrmAttr.u32InputFmt = 0;
            break;
    }

    stFrmAttr.u32FbWidthMode = pstFrmCfg->eOpMode;
    stFrmAttr.u32ImgYAddr    = pstFrmCfg->tPhyImgAddr[0];
    stFrmAttr.u32ImgUAddr    = pstFrmCfg->tPhyImgAddr[1];
    stFrmAttr.u32ImgVAddr    = pstFrmCfg->tPhyImgAddr[2];
    stFrmAttr.u32ImgWAddr    = pstFrmCfg->stLUT.tPhyWeightMapAddr;
    stFrmAttr.u32ImgPXAddr   = pstFrmCfg->stLUT.tPhyPosXAddr;
    stFrmAttr.u32ImgPYAddr   = pstFrmCfg->stLUT.tPhyPosYAddr;
    stFrmAttr.u32MiuSelect   = 0;

    if (pstFrmCfg->eWorkMode == MHAL_LDC_WORK_MODE_EIS)
    {
        stFrmAttr.u16EisA11 = pstFrmCfg->stMatrixEIS.u16A;
        stFrmAttr.u16EisA12 = pstFrmCfg->stMatrixEIS.u16B;
        stFrmAttr.u16EisA13 = pstFrmCfg->stMatrixEIS.u16C;
        stFrmAttr.u16EisA21 = pstFrmCfg->stMatrixEIS.u16D;
        stFrmAttr.u16EisA22 = pstFrmCfg->stMatrixEIS.u16E;
        stFrmAttr.u16EisA23 = pstFrmCfg->stMatrixEIS.u16F;
        stFrmAttr.u16EisA31 = pstFrmCfg->stMatrixEIS.u16G;
        stFrmAttr.u16EisA32 = pstFrmCfg->stMatrixEIS.u16H;
        stFrmAttr.u16EisA33 = pstFrmCfg->stMatrixEIS.u16I;
    }

    stFrmAttr.u32ImgPitch   = pstFrmCfg->u32ImgPitch[0];
    stFrmAttr.u32BlockNum   = pstFrmCfg->u32BlockNum;
    stFrmAttr.u32FrmInCnt   = pstFrmCfg->u32FrmInCnt;
    stFrmAttr.u32IsFrmStart = pstFrmCfg->bFrmStart;

    stFrmAttr.u8PatternGenEn         = pstFrmCfg->stPatternGen.u8En;
    stFrmAttr.u8PatternGenY0         = pstFrmCfg->stPatternGen.u8Y0;
    stFrmAttr.u8PatternGenU0         = pstFrmCfg->stPatternGen.u8U0;
    stFrmAttr.u8PatternGenV0         = pstFrmCfg->stPatternGen.u8V0;
    stFrmAttr.u8PatternGenY1         = pstFrmCfg->stPatternGen.u8Y1;
    stFrmAttr.u8PatternGenU1         = pstFrmCfg->stPatternGen.u8U1;
    stFrmAttr.u8PatternGenV1         = pstFrmCfg->stPatternGen.u8V1;
    stFrmAttr.u8PatternGenColorBar_w = pstFrmCfg->stPatternGen.u8Colorbar_w;

    if (pstCmdQInf)
    {
        pstInst->u32CurCmdLen = 0;

        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet    = DrvLdcInstanceSetFrameAttribute(pstInst, &stFrmAttr, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);
    }
    else
    {
        u32DrvRet = DrvLdcInstanceSetFrameAttribute(pstInst, &stFrmAttr, NULL, NULL, 0);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(745, "Set Frm Attr Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_SetBlkAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_BLK_CONFIG_T *pstBlkCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e  eError = 0;
    DrvLdcBlkAttr_t stBlkAttr;
    LdcInst_t      *pstInst = (LdcInst_t *)pInstHandle;
    UINT32          u32DrvRet;
    MS_U32          u32MaxCmdLen;

    if ((pstInst == NULL) || (pstBlkCfg == NULL))
    {
        LDC_ERR(769, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    memset(&stBlkAttr, 0, sizeof(stBlkAttr));

    stBlkAttr.u32DeltaBaseX  = pstBlkCfg->stDeltaBase.u8DeltaBaseX;
    stBlkAttr.u32DeltaBaseY  = pstBlkCfg->stDeltaBase.u8DeltaBaseY;
    stBlkAttr.u32DeltaTableM = pstBlkCfg->stDeltaTable.eMode;
    stBlkAttr.u32DeltaTableW = pstBlkCfg->stDeltaTable.eWidth;
    stBlkAttr.u32DeltaTableH = pstBlkCfg->stDeltaTable.u16Height;
    stBlkAttr.u32InputStX    = pstBlkCfg->stInBlock.u16StartX;
    stBlkAttr.u32InputStY    = pstBlkCfg->stInBlock.u16StartY;
    stBlkAttr.u32InputW      = pstBlkCfg->stInBlock.u16Width;
    stBlkAttr.u32InputH      = pstBlkCfg->stInBlock.u16Height;
    stBlkAttr.u32InputXratio = pstBlkCfg->stScale.u8XScale;
    stBlkAttr.u32InputYratio = pstBlkCfg->stScale.u8YScale;
    stBlkAttr.bOutCrop       = pstBlkCfg->bOutCropEn;
    stBlkAttr.u32OutputStX   = pstBlkCfg->stOutBlock.u16StartX;
    stBlkAttr.u32OutputStY   = pstBlkCfg->stOutBlock.u16StartY;
    stBlkAttr.u32OutputW     = pstBlkCfg->stOutBlock.u16Width;
    stBlkAttr.u32OutputH     = pstBlkCfg->stOutBlock.u16Height;

    if (pstInst->pstDevice->u32WorkMode == 1)
    {
        stBlkAttr.u32EisStartX = pstBlkCfg->stInBlock.u16StartX;
        stBlkAttr.u32EisStartY = pstBlkCfg->stInBlock.u16StartY;
    }

    stBlkAttr.u32PosTblAddr   = pstBlkCfg->tPhyPosTblAddr;
    stBlkAttr.u32DeltaTblAddr = pstBlkCfg->tPhyDeltaTblAddr;
    stBlkAttr.u32MaskTblAddr  = pstBlkCfg->tPhyMaskTblAddr;
    stBlkAttr.bOverUvDis      = pstBlkCfg->bOverUvDis;
    stBlkAttr.bBoundExtEn     = pstBlkCfg->bBoundExtEn;
    stBlkAttr.bYOnlyEn        = pstBlkCfg->bYOnlyEn;
    stBlkAttr.bMaskTblEn      = DrvLdcGetMaskTableEnable() || pstBlkCfg->bMaskTableEn;

    if (pstCmdQInf)
    {
        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet    = DrvLdcInstanceSetBlockAttribute(pstInst, &stBlkAttr, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);
    }
    else
    {
        u32DrvRet = DrvLdcInstanceSetBlockAttribute(pstInst, &stBlkAttr, NULL, NULL, 0);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(822, "Set Blk Attr Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_SetWDmaAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    return 0;
}

MS_S32 MHAL_LDC_SetBlkFence(MHAL_LDC_INST_HANDLE pInstHandle, MS_U32 u32Fence)
{
    return 0;
}

MS_S32 MHAL_LDC_Trigger(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError  = 0;
    LdcInst_t     *pstInst = (LdcInst_t *)pInstHandle;
    UINT32         u32DrvRet;
    MS_U32         u32MaxCmdLen;
    MS_U32         u32CmdQInfRetryCnt = 0;
    MS_U32         u32CmdQState       = 0;
    MS_U32         u32RegAddr;
    MS_U16         u16RegValue;
    static int     seq      = 130;
    int            seqStart = 131;
    int            seqEnd   = 140;

    seq = (seq < seqEnd) ? (seq + 1) : seqStart;

    if (pstInst == NULL)
    {
        LDC_ERR(980, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCmdQInf)
    {
        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet    = DrvLdcInstanceExecuteDeWarp(pstInst, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);

        if (pstInst->u32CurCmdLen >= u32MaxCmdLen)
        {
            LDC_ERR(997, "CmdQ CurLen [%d] Overflow Max [%d]\r\n", pstInst->u32CurCmdLen, u32MaxCmdLen);
        }

        while (0 == pstCmdQInf->MHAL_CMDQ_CheckBufAvailable(pstCmdQInf, pstInst->u32CurCmdLen + 10))
        {
            pstCmdQInf->MHAL_CMDQ_ReadStatusCmdq(pstCmdQInf, &u32CmdQState);

            if (u32CmdQState & LDC_CMDQ_ERR_STATUS)
            {
                LDC_ERR(1012, "CmdQ Status [%x] Error!\r\n", u32CmdQState);
                pstCmdQInf->MHAL_CMDQ_CmdqResetEngine(pstCmdQInf);
            }

            LDC_ERR(1016, "CmdQ Busy! RetryCnt [%d]\r\n", u32CmdQInfRetryCnt);
            CamOsUsSleep(LDC_CMDQ_RETRY_DELAY_US);

            u32CmdQInfRetryCnt++;
            if (u32CmdQInfRetryCnt == LDC_CMDQ_RETRY_CNT)
            {
                LDC_ERR(1022, "CmdQ Busy! [%d]ms Time Out!\r\n", LDC_CMDQ_RETRY_CNT * LDC_CMDQ_RETRY_DELAY_US / 1000);
                break;
            }
        }

        pstCmdQInf->MHAL_CMDQ_WriteRegCmdqMulti(pstCmdQInf, (MHAL_CMDQ_MultiCmdBuf_t *)pstInst->pu32CmdBuf, (MS_U16)pstInst->u32CurCmdLen);

        u32RegAddr  = LDC_CMDQ_REG(LDC_CMDQ_BANK0, 0x2F);
        u16RegValue = (MS_U16)pstInst->iInstIdx;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);

        u32DrvRet |= DrvLdcInstanceWaitDone(pstInst);
    }
    else
    {
        u32DrvRet = DrvLdcInstanceExecuteDeWarp(pstInst, NULL, NULL, 0);
        u32DrvRet |= DrvLdcInstanceWaitDone(pstInst);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(1222, "Trigger Fail\r\n");
        eError = 0;
    }

    pstInst->pstDevice->iState = 2;

    return eError;
}

MS_S32 MHAL_LDC_ReTrigger(MHAL_LDC_INST_HANDLE pInstHandle)
{
    return 0;
}

MS_S32 MHAL_LDC_IsrProc(MHAL_LDC_DEV_HANDLE pDevHandle)
{
    LdcDev_t *pstDev    = (LdcDev_t *)pDevHandle;
    UINT32    u32DrvRet = LDC_ERR_NONE;

    if (pstDev)
    {
        u32DrvRet = DrvLdcDeviceIsrFunction(pstDev);
    }

    return u32DrvRet;
}

MS_S32 MHAL_LDC_Reset(MHAL_LDC_INST_HANDLE pInstHandle)
{
    UINT32 u32DrvRet;

    u32DrvRet = DrvLdcInstanceResetEngine(pInstHandle);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(1294, "Reset Fail\r\n");
    }

    return 0;
}

MS_S32 MHAL_LDC_Disable(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError = 0;
    LdcDev_t      *pstDev = (LdcDev_t *)pDevHandle;
    UINT32         u32DrvRet;

    if (pstDev == NULL)
    {
        LDC_ERR(1309, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    u32DrvRet = DrvLdcInstanceDisableLdc(pstDev, pstCmdQInf);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(1317, "Disable LDC Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_ClearIrq(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError = 0;
    LdcDev_t      *pstDev = (LdcDev_t *)pDevHandle;
    UINT32         u32DrvRet;

    if (pstDev == NULL)
    {
        LDC_ERR(1332, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    u32DrvRet = DrvLdcInstanceClreaIrq(pstDev, pstCmdQInf);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(1340, "Disable LDC Fail\r\n");
        eError = 0;
    }

    return eError;
}
