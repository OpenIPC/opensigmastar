#include "cam_os_wrapper.h"
#include "../../hal/common/pub/hal_ldc_def_all.h"
#include "../pub/drv_ldc.h"
#include "../../hal/mercury6/pub/hal_ldc.h"

#define LDC_MAX_INST_NUM 2

uint32 DRV_LDC_DevSetBank(LdcDev_t *pstDev, uint32 u32LdcBankAddr)
{
    uint32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(40, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    u32RetErr = HAL_LDC_SetBank(u32LdcBankAddr);

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}

uint32 DRV_LDC_DevInitModule(LdcDev_t *pstDev)
{
    uint32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(62, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    pstDev->iState = 0;

    DRV_LDC_Init_KernelModule();
    DRV_LDC_Init_ClockSetting();

    u32RetErr = HAL_LDC_InitModule();

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}

uint32 DRV_LDC_DevDeInitModule(LdcDev_t *pstDev)
{
    uint32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(89, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    u32RetErr = HAL_LDC_UnInitModule();

    DRV_LDC_DeInit_KernelModule();
    DRV_LDC_DeInit_ClockSetting();

    pstDev->iState = 0;

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}

int32 DRV_LDC_DevRegister(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    if ((pstDev == NULL) || (pstInst == NULL))
    {
        LDC_ERR(114, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    if (pstInst->iInstIdx >= LDC_MAX_INST_NUM)
    {
        pstInst->pstDevice = NULL;
        CamOsMutexUnlock(&pstDev->stDevMutex);
        return -1;
    }

    pstInst->pstDevice = pstDev;
    pstDev->pstInsts[pstInst->iInstIdx] = pstInst;

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return pstInst->iInstIdx;
}

uint32 DRV_LDC_DevUnRegister(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    if ((pstDev == NULL) || (pstInst == NULL))
    {
        LDC_ERR(143, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    pstDev->pstInsts[pstInst->iInstIdx] = NULL;
    pstInst->pstDevice = NULL;
    pstInst->iInstIdx = -1;

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return LDC_ERR_NONE;
}

static inline uint32 _DRV_LDC_DevPushFrmAttr(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_SetFrameAttr(pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline uint32 _DRV_LDC_DevPushBlkAttr(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_SetBlockAttrEx(pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline uint32 _DRV_LDC_DevPushWdmaMiuPrioAttr(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_SetWdmaMiuPriorityAttr(pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline uint32 _DRV_LDC_DevPushWdmaCscAttr(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_SetWdmaCscAttr(pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline uint32 _DRV_LDC_DevPushWdmaAttr(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_SetWdmaAttr(pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline uint32 _DRV_LDC_DevExecDeWarp(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_TrigDeWrap(pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline uint32 _DRV_LDC_DevReExecDeWarp(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    uint32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HAL_LDC_ReTrigDeWrap();

    pstDev->iState = 0;

    return u32RetErr;
}

uint32 DRV_LDC_DevIsrFunc(LdcDev_t *pstDev)
{
    uint32 u32CurInstId = HAL_LDC_GetCurExecInstId();
    LdcInst_t *pstCurInst;
    uint32 u32HalErr;
    uint32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(311, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    if (u32CurInstId >= LDC_MAX_INST_NUM)
    {
        LDC_ERR(317, "Invalid instance id %u\r\n", u32CurInstId);
        return LDC_ERR_PARAM;
    }

    pstCurInst = pstDev->pstInsts[u32CurInstId];

    if (pstCurInst == NULL)
    {
        LDC_ERR(317, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    u32HalErr = HAL_LDC_ISR();

    if (u32HalErr != LDC_ERR_NONE)
    {
        pstCurInst->u32BlkErrCnt++;
        pstCurInst->u32IsrErrCnt++;
        u32RetErr = LDC_ERR_INT_STS;
    }
    else
    {
        pstCurInst->u32BlkDoneCnt++;
        pstCurInst->u32IsrDoneCnt++;
        u32RetErr = LDC_ERR_NONE;
    }

    if (((pstCurInst->u32BlkDoneCnt + pstCurInst->u32BlkErrCnt) >= pstCurInst->u32TotalBlockCnt) && (pstCurInst->u32TotalBlockCnt != 0))
    {
        pstCurInst->u32FrmDoneCnt++;
        pstCurInst->u32BlkDoneCnt = 0;
        pstCurInst->u32BlkErrCnt = 0;
    }

    return u32RetErr;
}

static inline void _DRV_LDC_InstRelease(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;

    if (pstInst == NULL)
    {
        LDC_ERR(363, "NULL Pointer\r\n");
    }

    if (CamOsAtomicDecAndTest(&pstInst->stRefCnt))
    {
        pstInst->iState = -1;

        CamOsMutexDestroy(&pstInst->stInstMutex);
        CamOsMemRelease(pstInst);
    }
}

static void _DRV_LDC_InstAddUser(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;

    if (pstInst == NULL)
    {
        LDC_ERR(384, "NULL Pointer\r\n");
    }

    CamOsAtomicIncReturn(&pstInst->stRefCnt);
}

LdcInst_t *DRV_LDC_InstAcquire(LdcDev_t *pstDev)
{
    LdcInst_t *pstInst;

    if (pstDev == NULL)
    {
        LDC_ERR(399, "NULL Pointer\r\n");
        return NULL;
    }

    pstInst = CamOsMemCalloc(1, sizeof(LdcInst_t));

    if (pstInst == NULL)
    {
        LDC_ERR(406, "NULL Pointer\r\n");
        return NULL;
    }

    pstInst->release = _DRV_LDC_InstRelease;
    pstInst->adduser = _DRV_LDC_InstAddUser;

    CamOsMutexInit(&pstInst->stInstMutex);

    pstInst->pstDevice = NULL;
    pstInst->iState = -1;
    pstInst->u32CurViewBlockCnt = 0;
    pstInst->u32TotalBlockCnt = 0;
    pstInst->u32PreMiFrmInCnt = 0xFFFFFFFF;
    pstInst->u32FrmInCnt = 0;
    pstInst->u32FrmDoneCnt = 0;
    pstInst->u32BlkDoneCnt = 0;
    pstInst->u32BlkErrCnt = 0;
    pstInst->u32IsrDoneCnt = 0;
    pstInst->u32IsrErrCnt = 0;
    pstInst->u32BlkFence = 0;

    CamOsAtomicSet(&pstInst->stRefCnt, 1);

    pstInst->iState = 0;
    pstInst->u32CurCmdLen = 0;

    return pstInst;
}

uint32 DRV_LDC_InstSetFrmAttr(void *pvInst, void *pvFrmAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    DRV_LDC_FRM_ATTR *pstFrmAttr = (DRV_LDC_FRM_ATTR *)pvFrmAttr;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(451, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pstFrmAttr == NULL))
    {
        LDC_ERR(457, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        if (pstFrmAttr->u32IsFrmStart)
        {
            if (pstInst->u32PreMiFrmInCnt != pstFrmAttr->u32FrmInCnt)
            {
                pstInst->u32PreMiFrmInCnt = pstFrmAttr->u32FrmInCnt;
                pstInst->u32FrmInCnt++;

                pstInst->u32CurViewBlockCnt = pstFrmAttr->u32BlockNum;
                if (pstInst->u32FrmInCnt == 1)
                {
                    pstInst->u32TotalBlockCnt = pstInst->u32CurViewBlockCnt;
                }
            }
            else
            {
                pstInst->u32CurViewBlockCnt = pstFrmAttr->u32BlockNum;
                if (pstInst->u32FrmInCnt == 1)
                {
                    pstInst->u32TotalBlockCnt += pstInst->u32CurViewBlockCnt;
                }
            }
        }

        pstInst->stTblInfo.u32InputFmt = pstFrmAttr->u32InputFmt;
        pstInst->stTblInfo.u32FbWidthMode = pstFrmAttr->u32FbWidthMode;

        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevPushFrmAttr(pstDev, pstInst, pvFrmAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstSetBlkAttr(void *pvInst, void *pvBlkAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(507, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pvBlkAttr == NULL))
    {
        LDC_ERR(513, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->stTblInfo.bMaskTblEn = DRV_LDC_GetMaskTblEn();

        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevPushBlkAttr(pstDev, pstInst, pvBlkAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstSetWdmaMiuPrioAttr(void *pvInst, void *pvMiuPrioAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(544, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pvMiuPrioAttr == NULL))
    {
        LDC_ERR(550, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevPushWdmaMiuPrioAttr(pstDev, pstInst, pvMiuPrioAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstSetWdmaCscAttr(void *pvInst, void *pvCscAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(579, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pvCscAttr == NULL))
    {
        LDC_ERR(585, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevPushWdmaCscAttr(pstDev, pstInst, pvCscAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstSetWdmaAttr(void *pvInst, void *pvWdmaAttr, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    DRV_LDC_WDMA_ATTR *pstWdmaAttr = (DRV_LDC_WDMA_ATTR *)pvWdmaAttr;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(615, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pstWdmaAttr == NULL))
    {
        LDC_ERR(621, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->stTblInfo.u32WdmaOutFmt = pstWdmaAttr->u32WdmaOutFmt;
        pstInst->stTblInfo.u32HMirrorEn = pstWdmaAttr->u32HMirrorEn;
        pstInst->stTblInfo.u32VFlipEn = pstWdmaAttr->u32VFlipEn;

        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevPushWdmaAttr(pstDev, pstInst, pvWdmaAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstExecDeWarp(void *pvInst, void *pvCmdBuf, uint32 *pu32CurCmdLen, uint32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(654, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        LDC_ERR(660, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevExecDeWarp(pstDev, pstInst, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstReExecDeWarp(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(688, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        LDC_ERR(694, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->iState = 1;
        u32RetErr = _DRV_LDC_DevReExecDeWarp(pstDev, pstInst);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

uint32 DRV_LDC_InstWaitDone(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t *pstDev;
    uint32 u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(723, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        LDC_ERR(729, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstInst->iState = 0;

    return u32RetErr;
}
