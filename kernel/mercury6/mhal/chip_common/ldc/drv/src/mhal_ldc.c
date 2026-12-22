#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_ldc.h"
#include "cam_os_wrapper.h"
#include "../../hal/common/pub/hal_ldc_def_all.h"
#include "../pub/drv_ldc.h"
#include "../../hal/mercury6/pub/hal_ldc.h"

#define LDC_CMDQ_REG(bank, reg)     (((bank) << 8) + ((reg) << 1))
#define LDC_CMDQ_BANK0              0x12F0
#define LDC_CMDQ_BANK1              0x12F1
#define LDC_MIU_BASE_ADDR           0x20000000
#define LDC_MAX_CMD_LEN(pstInst)    (sizeof((pstInst)->pu32CmdBuf) / sizeof(MHAL_CMDQ_MultiCmdBuf_t))
#define LDC_CMDQ_RETRY_CNT          1000
#define LDC_CMDQ_RETRY_DELAY_US     2000
#define LDC_CMDQ_ERR_STATUS         0x1700
#define LDC_RETRIG_BLK_MAX          640

uint32 m_u32LdcReTrigCnt[LDC_RETRIG_BLK_MAX];
void *m_pvLdcDevHandle;

static inline MHAL_ErrCode_e _LdcCheckHeader(void *pvHeader, MS_U32 u32Size)
{
    MHAL_LDC_VERSION_T *pstHeader = (MHAL_LDC_VERSION_T *)pvHeader;

    if (pstHeader->u32Size != u32Size)
    {
        LDC_ERR(76, "The header has a wrong size %i should be %i\r\n", pstHeader->u32Size, u32Size);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if ((pstHeader->stVersion.u8VersionMajor != 1) || (pstHeader->stVersion.u8VersionMinor != 0))
    {
        LDC_ERR(83, "The version does not match\r\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

static inline void *_LdcTransPhyAddr2MiuAddr(void *pvPhyAddr)
{
    unsigned long ulPhyAddr = (unsigned long)pvPhyAddr;

    if (ulPhyAddr >= LDC_MIU_BASE_ADDR)
    {
        ulPhyAddr -= LDC_MIU_BASE_ADDR;
    }

    return (void *)ulPhyAddr;
}

static inline int _LdcCheckMiuSelect(void *pvPhyAddr)
{
    return 0;
}

MS_S32 MHAL_LDC_CreateDevice(MS_U32 u32DevId, MHAL_LDC_DEV_HANDLE *ppDevHandle)
{
    LdcDev_t *pstDev;
    void *pvLdcBankBase = NULL;
    uint32 u32BankSize = 0;
    uint32 u32DrvRet;

    if (ppDevHandle == NULL)
    {
        LDC_ERR(139, "NULL Pointer\r\n");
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

    u32DrvRet = DRV_LDC_DevGetResourceBank(u32DevId, &pvLdcBankBase, &u32BankSize);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(157, "Get Bank Fail\r\n");
        goto CREATE_DEVICE_FAIL;
    }

    DRV_LDC_DevSetBank(pstDev, (uint32)pvLdcBankBase);

    u32DrvRet = DRV_LDC_DevGetResourceIrq(u32DevId, &pstDev->u32IrqNum);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(177, "Get IrqNum Fail\r\n");
        goto CREATE_DEVICE_FAIL;
    }

    u32DrvRet = DRV_LDC_DevInitModule(pstDev);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(183, "Init Module Fail\r\n");
        goto CREATE_DEVICE_FAIL;
    }

    memset(m_u32LdcReTrigCnt, 0, sizeof(m_u32LdcReTrigCnt));

    m_pvLdcDevHandle = pstDev;

    *ppDevHandle = pstDev;

    return 0;

CREATE_DEVICE_FAIL:

    CamOsMemRelease(pstDev);

    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MHAL_LDC_DestroyDevice(MHAL_LDC_DEV_HANDLE pDevHandle)
{
    MHAL_ErrCode_e eError;
    LdcDev_t *pstDev = (LdcDev_t *)pDevHandle;
    uint32 u32DrvRet;

    if (pstDev == NULL)
    {
        eError = E_MHAL_ERR_NULL_PTR;
        return eError;
    }

    if (CamOsAtomicRead(&pstDev->stInstCnt))
    {
        LDC_ERR(216, "Some Instace Not DeInit\r\n");
    }

    u32DrvRet = DRV_LDC_DevDeInitModule(pstDev);
    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(221, "DeInit Module Fail\r\n");
    }

    if (m_pvLdcDevHandle == pstDev)
    {
        m_pvLdcDevHandle = NULL;
    }

    CamOsMutexDestroy(&pstDev->stDevMutex);

    CamOsMemRelease(pstDev);

    return 0;
}

MS_S32 MHAL_LDC_GetDevConfig(MHAL_LDC_DEV_HANDLE pDevHandle, MS_U32 eType, void *pvParam)
{
    MHAL_ErrCode_e eError;
    uint32 u32CurInstId;
    LdcDev_t *pstDev = (LdcDev_t *)pDevHandle;
    LdcInst_t *pstInst;
    MHAL_LDC_PARAM_INIT_T *pstLdcParam = (MHAL_LDC_PARAM_INIT_T *)pvParam;

    u32CurInstId = HAL_LDC_GetCurExecInstId();

    if ((pstDev == NULL) || (pstLdcParam == NULL))
    {
        LDC_ERR(259, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    pstInst = (u32CurInstId < CAM_OS_ARRAY_SIZE(pstDev->pstInsts)) ? pstDev->pstInsts[u32CurInstId] : NULL;

    if (eType > 7 || (eType > 1 && pstInst == NULL))
    {
        return E_MHAL_ERR_NULL_PTR;
    }

    eError = _LdcCheckHeader(pstLdcParam, sizeof(MHAL_LDC_PARAM_INIT_T));
    if (eError != 0)
    {
        return eError;
    }

    switch (eType)
    {
        case 0:
            pstLdcParam->u32Val = pstDev->u32IrqNum;
            break;
        case 1:
            pstLdcParam->u32Val = 230400;
            break;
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

MS_S32 MHAL_LDC_CreateInstance(MHAL_LDC_DEV_HANDLE pDevHandle, MHAL_LDC_INST_HANDLE *ppInstHandle)
{
    LdcDev_t *pstDev = (LdcDev_t *)pDevHandle;
    LdcInst_t *pstInst;

    if (pstDev == NULL)
    {
        LDC_ERR(333, "Dev Not Init\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (ppInstHandle == NULL)
    {
        LDC_ERR(338, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    pstInst = DRV_LDC_InstAcquire(pstDev);
    if (pstInst == NULL)
    {
        LDC_ERR(343, "NULL Pointer\r\n");
        return E_MHAL_ERR_BUSY;
    }

    if (pstDev->pstInsts[0] == NULL)
        pstInst->iInstIdx = 0;
    else if (pstDev->pstInsts[1] == NULL)
        pstInst->iInstIdx = 1;
    else
        pstInst->iInstIdx = 2;

    if (DRV_LDC_DevRegister(pstDev, pstInst) >= 0)
    {
        *ppInstHandle = pstInst;
        CamOsAtomicIncReturn(&pstDev->stInstCnt);
        return 0;
    }

    CamOsMutexDestroy(&pstInst->stInstMutex);
    CamOsMemRelease(pstInst);

    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MHAL_LDC_DestroyInstance(MHAL_LDC_INST_HANDLE pInstHandle)
{
    MHAL_ErrCode_e eError;
    LdcInst_t *pstInst = (LdcInst_t *)pInstHandle;
    LdcDev_t *pstDev;

    if ((pstInst == NULL) || ((pstDev = pstInst->pstDevice) == NULL))
    {
        LDC_ERR(383, "NULL Pointer\r\n");
        eError = E_MHAL_ERR_NULL_PTR;
        return eError;
    }

    DRV_LDC_DevUnRegister(pstDev, pstInst);

    CamOsMutexDestroy(&pstInst->stInstMutex);
    CamOsMemRelease(pstInst);

    CamOsAtomicDecAndTest(&pstDev->stInstCnt);

    return 0;
}

MS_S32 MHAL_LDC_SetFrmAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError = 0;
    LdcInst_t *pstInst = (LdcInst_t *)pInstHandle;
    DRV_LDC_FRM_ATTR stFrmAttr;
    uint32 u32DrvRet;
    MS_U32 u32MaxCmdLen;
    MS_U32 u32RegAddr;
    MS_U16 u16RegValue;
    MS_U16 u16RegMask;
    MS_S32 s32CmdQRet;

    if ((pstInst == NULL) || (pstFrmCfg == NULL))
    {
        LDC_ERR(408, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCmdQInf)
    {
        u32RegAddr = LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x00);
        u16RegValue = 0x0000;
        u16RegMask = 0xFFFF;

        if (u16RegMask == 0xFFFF)
        {
            s32CmdQRet = pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);
        }
        else
        {
            s32CmdQRet = pstCmdQInf->MHAL_CMDQ_WriteRegCmdqMask(pstCmdQInf, u32RegAddr, u16RegValue, u16RegMask);
        }
    }

    stFrmAttr.u32InputFmt = pstFrmCfg->eImgFmt;
    stFrmAttr.u32FbWidthMode = pstFrmCfg->eOpMode;
    stFrmAttr.u32ImgYAddr = (uint32)pstFrmCfg->tPhyImgAddr[0];
    stFrmAttr.u32ImgUAddr = (uint32)pstFrmCfg->tPhyImgAddr[1];
    stFrmAttr.u32ImgVAddr = (uint32)pstFrmCfg->tPhyImgAddr[2];
    stFrmAttr.u32MiuSelect = 0;
    stFrmAttr.u32ImgPitch = pstFrmCfg->u32ImgPitch[0];
    stFrmAttr.u32BlockNum = pstFrmCfg->u32BlockNum;
    stFrmAttr.u32FrmInCnt = pstFrmCfg->u32FrmInCnt;
    stFrmAttr.u32IsFrmStart = pstFrmCfg->bFrmStart;

    if (pstCmdQInf)
    {
        u32RegAddr = LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x54);
        u16RegValue = (MS_U16)stFrmAttr.u32FrmInCnt;
        s32CmdQRet = pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);

        pstInst->u32CurCmdLen = 0;

        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet = DRV_LDC_InstSetFrmAttr(pstInst, &stFrmAttr, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);
    }
    else
    {
        u32DrvRet = DRV_LDC_InstSetFrmAttr(pstInst, &stFrmAttr, NULL, NULL, 0);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(467, "Set Frm Attr Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_SetBlkAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_BLK_CONFIG_T *pstBlkCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError = 0;
    LdcInst_t *pstInst = (LdcInst_t *)pInstHandle;
    DRV_LDC_BLK_ATTR stBlkAttr;
    uint32 u32DrvRet;
    MS_U32 u32MaxCmdLen;

    if ((pstInst == NULL) || (pstBlkCfg == NULL))
    {
        LDC_ERR(489, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    stBlkAttr.u32DeltaBaseX = pstBlkCfg->stDeltaBase.u8DeltaBaseX;
    stBlkAttr.u32DeltaBaseY = pstBlkCfg->stDeltaBase.u8DeltaBaseY;
    stBlkAttr.u32InputStX = pstBlkCfg->stInBlock.u16StartX;
    stBlkAttr.u32InputStY = pstBlkCfg->stInBlock.u16StartY;
    stBlkAttr.u32InputW = pstBlkCfg->stInBlock.u16Width;
    stBlkAttr.u32InputH = pstBlkCfg->stInBlock.u16Height;
    stBlkAttr.u32InputXratio = pstBlkCfg->stScale.u8XScale;
    stBlkAttr.u32InputYratio = pstBlkCfg->stScale.u8YScale;
    stBlkAttr.bOutCrop = pstBlkCfg->bOutCropEn;
    stBlkAttr.u32OutputStX = pstBlkCfg->stOutBlock.u16StartX;
    stBlkAttr.u32OutputStY = pstBlkCfg->stOutBlock.u16StartY;
    stBlkAttr.u32OutputW = pstBlkCfg->stOutBlock.u16Width;
    stBlkAttr.u32OutputH = pstBlkCfg->stOutBlock.u16Height;
    stBlkAttr.u32PosTblAddr = (uint32)pstBlkCfg->tPhyPosTblAddr;
    stBlkAttr.u32DeltaTblAddr = (uint32)pstBlkCfg->tPhyDeltaTblAddr;
    stBlkAttr.u32MaskTblAddr = (uint32)pstBlkCfg->tPhyMaskTblAddr;
    stBlkAttr.bMaskTblEn = DRV_LDC_GetMaskTblEn();

    if (pstCmdQInf)
    {
        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet = DRV_LDC_InstSetBlkAttr(pstInst, &stBlkAttr, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);
    }
    else
    {
        u32DrvRet = DRV_LDC_InstSetBlkAttr(pstInst, &stBlkAttr, NULL, NULL, 0);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(525, "Set Blk Attr Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_SetWDmaAttr(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError = 0;
    LdcInst_t *pstInst = (LdcInst_t *)pInstHandle;
    DRV_LDC_WDMA_ATTR stWdmaAttr;
    uint32 u32DrvRet;
    MS_U32 u32MaxCmdLen;

    if ((pstInst == NULL) || (pstWDmaCfg == NULL))
    {
        LDC_ERR(545, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    stWdmaAttr.u32ARGBModeAValue = 0;
    stWdmaAttr.u32WdmaEn = 1;

    switch (pstWDmaCfg->eFmt)
    {
        case MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
            break;
        case MHAL_LDC_WDMA_FMT_YUV420_PLANAR:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_YUV420_PLANAR;
            break;
        case MHAL_LDC_WDMA_FMT_YUV422_PACK:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_YUV422_PACK;
            break;
        case MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR;
            break;
        case MHAL_LDC_WDMA_FMT_YUV422_PLANAR:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_YUV422_PLANAR;
            break;
        case MHAL_LDC_WDMA_FMT_ARGB8888:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_ARGB8888;
            break;
        case MHAL_LDC_WDMA_FMT_BGRA8888:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_BGRA8888;
            break;
        default:
            stWdmaAttr.u32WdmaOutFmt = MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
            break;
    }

    stWdmaAttr.u32WdmaYAddr = (uint32)pstWDmaCfg->tPhyAddr[0];
    stWdmaAttr.u32WdmaUAddr = (uint32)pstWDmaCfg->tPhyAddr[1];
    stWdmaAttr.u32WdmaVAddr = (uint32)pstWDmaCfg->tPhyAddr[2];
    stWdmaAttr.u32WdmaHSize = pstWDmaCfg->u32Width;
    stWdmaAttr.u32WdmaVSize = pstWDmaCfg->u32Height;
    stWdmaAttr.u32WdmaMiuSel = 0;
    stWdmaAttr.u32LnOfstEn = 1;
    stWdmaAttr.u32YLineOfst = pstWDmaCfg->u32Pitch[0];
    stWdmaAttr.u32UVLineOfst = pstWDmaCfg->u32Pitch[1];
    stWdmaAttr.u32HMirrorEn = pstWDmaCfg->stMirFlip.bMirror;
    stWdmaAttr.u32VFlipEn = pstWDmaCfg->stMirFlip.bFlip;

    if (pstCmdQInf)
    {
        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet = DRV_LDC_InstSetWdmaAttr(pstInst, &stWdmaAttr, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);
    }
    else
    {
        u32DrvRet = DRV_LDC_InstSetWdmaAttr(pstInst, &stWdmaAttr, NULL, NULL, 0);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(584, "Set Wdma Attr Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_SetBlkFence(MHAL_LDC_INST_HANDLE pInstHandle, MS_U32 u32Fence)
{
    MHAL_ErrCode_e eError = 0;
    LdcInst_t *pstInst = (LdcInst_t *)pInstHandle;

    if (pstInst == NULL)
    {
        LDC_ERR(601, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstInst->u32TotalBlockCnt >= pstInst->u32CurViewBlockCnt)
        pstInst->u32BlkFence = pstInst->u32TotalBlockCnt + u32Fence - pstInst->u32CurViewBlockCnt;
    else
        pstInst->u32BlkFence = u32Fence;

    return eError;
}

MS_S32 MHAL_LDC_Trigger(MHAL_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MHAL_ErrCode_e eError = 0;
    LdcInst_t *pstInst = (LdcInst_t *)pInstHandle;
    uint32 u32DrvRet;
    MS_U32 u32MaxCmdLen;
    MS_U32 u32CmdQInfRetryCnt = 0;
    MS_U32 u32CmdQState = 0;
    MS_S32 s32CmdQRet;
    MS_U32 u32RegAddr;
    MS_U16 u16RegValue;
    MS_U16 u16RegMask;
    MS_U16 u16OpenInt;
    MS_U16 u16MaskInt;

    if (pstInst == NULL)
    {
        LDC_ERR(635, "NULL Pointer\r\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstCmdQInf)
    {
        u32MaxCmdLen = LDC_MAX_CMD_LEN(pstInst);
        u32DrvRet = DRV_LDC_InstExecDeWarp(pstInst, pstInst->pu32CmdBuf, &pstInst->u32CurCmdLen, u32MaxCmdLen);

        if (pstInst->u32CurCmdLen >= u32MaxCmdLen)
        {
            LDC_ERR(646, "CmdQ CurLen [%d] Overflow Max [%d]\r\n", pstInst->u32CurCmdLen, u32MaxCmdLen);
        }

        while (0 == pstCmdQInf->MHAL_CMDQ_CheckBufAvailable(pstCmdQInf, pstInst->u32CurCmdLen + 16))
        {
            pstCmdQInf->MHAL_CMDQ_ReadStatusCmdq(pstCmdQInf, &u32CmdQState);

            if (u32CmdQState & LDC_CMDQ_ERR_STATUS)
            {
                LDC_ERR(657, "CmdQ Status [%x] Error!\r\n", u32CmdQState);
                pstCmdQInf->MHAL_CMDQ_CmdqResetEngine(pstCmdQInf);
            }

            LDC_ERR(661, "CmdQ Busy! RetryCnt [%d]\r\n", u32CmdQInfRetryCnt);
            CamOsUsSleep(LDC_CMDQ_RETRY_DELAY_US);

            u32CmdQInfRetryCnt++;
            if (u32CmdQInfRetryCnt == LDC_CMDQ_RETRY_CNT)
            {
                LDC_ERR(666, "CmdQ Busy! [%d]ms Time Out!\r\n", LDC_CMDQ_RETRY_CNT * LDC_CMDQ_RETRY_DELAY_US / 1000);
                break;
            }
        }

        pstCmdQInf->MHAL_CMDQ_WriteRegCmdqMulti(pstCmdQInf, (MHAL_CMDQ_MultiCmdBuf_t *)pstInst->pu32CmdBuf, (MS_U16)pstInst->u32CurCmdLen);

        u32RegAddr = LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x53);
        u16RegValue = (MS_U16)pstInst->iInstIdx;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);

        u32RegAddr = LDC_CMDQ_REG(LDC_CMDQ_BANK0, 0x36);
        u16RegValue = (MS_U16)pstInst->u32BlkFence;
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);

        pstCmdQInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdQInf, LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x38), 0x0400, 0x0400, 1);

        s32CmdQRet = pstCmdQInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInf, E_MHAL_CMDQEVE_LDC_TRIG);
        if (s32CmdQRet < 0)
        {
            LDC_ERR(694, "MHAL_CMDQ_CmdqAddWaitEventCmd Fail [%d]\r\n", s32CmdQRet);
        }

        u32RegAddr = LDC_CMDQ_REG(LDC_CMDQ_BANK0, 0x38);
        u16RegValue = (MS_U16)(pstInst->u32BlkFence + 1);
        u16RegMask = 0xFFFF;
        if (u16RegMask == 0xFFFF)
        {
            pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, u32RegAddr, u16RegValue);
        }
        else
        {
            pstCmdQInf->MHAL_CMDQ_WriteRegCmdqMask(pstCmdQInf, u32RegAddr, u16RegValue, u16RegMask);
        }

        u16OpenInt = 0x0100;
        u16MaskInt = ~u16OpenInt;

        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x36), 0xFFFF);
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x3B), 0xFFFF);
        pstCmdQInf->MHAL_CMDQ_WriteRegCmdq(pstCmdQInf, LDC_CMDQ_REG(LDC_CMDQ_BANK1, 0x36), u16MaskInt);

        u32DrvRet |= DRV_LDC_InstWaitDone(pstInst);
    }
    else
    {
        u32DrvRet = DRV_LDC_InstExecDeWarp(pstInst, NULL, NULL, 0);
        u32DrvRet |= DRV_LDC_InstWaitDone(pstInst);
    }

    if (u32DrvRet != LDC_ERR_NONE)
    {
        LDC_ERR(746, "Trigger Fail\r\n");
        eError = 0;
    }

    return eError;
}

MS_S32 MHAL_LDC_ReTrigger(MHAL_LDC_INST_HANDLE pInstHandle)
{
    uint32 u32DrvRet;
    uint16 u16FrmTrigFence = 0;
    uint16 u16BlkTrigFence = 0, u16BlkDoneFence = 0;

    HAL_LDC_GetFrameFence(&u16FrmTrigFence);
    HAL_LDC_GetBlockFence(&u16BlkTrigFence, &u16BlkDoneFence);

    LDC_ERR(764, "Frm [%d] Blk Fence [%d][%d]\r\n", u16FrmTrigFence, u16BlkTrigFence, u16BlkDoneFence);

    if (u16BlkTrigFence < LDC_RETRIG_BLK_MAX)
        m_u32LdcReTrigCnt[u16BlkTrigFence]++;

    if (u16BlkDoneFence == u16BlkTrigFence)
    {
        u32DrvRet = DRV_LDC_InstReExecDeWarp(pInstHandle);
        if (u32DrvRet != LDC_ERR_NONE)
        {
            LDC_ERR(774, "ReTrigger Fail\r\n");
        }
    }

    return 0;
}

MS_S32 MHAL_LDC_IsrProc(MHAL_LDC_DEV_HANDLE pDevHandle)
{
    LdcDev_t *pstDev = (LdcDev_t *)pDevHandle;
    uint32 u32DrvRet = LDC_ERR_NONE;

    if (pstDev)
    {
        u32DrvRet = DRV_LDC_DevIsrFunc(pstDev);
    }

    return u32DrvRet;
}
