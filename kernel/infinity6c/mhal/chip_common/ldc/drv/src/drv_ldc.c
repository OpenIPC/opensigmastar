#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../../hal/common/pub/hal_ldc_def_all.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/drv_ldc.h"
#include "../../hal/infinity6c/pub/hal_ldc.h"

#define LDC_MAX_INST_NUM 16

UINT32 DrvLdcDeviceInitializeModule(LdcDev_t *pstDev)
{
    UINT32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(65, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    pstDev->iState = 2;

    u32RetErr = HalLdcInitModule(pstDev->u32DevId, pstDev->u32WorkMode);

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}

UINT32 DrvLdcDeviceDeInitializeModule(LdcDev_t *pstDev)
{
    UINT32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(95, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    u32RetErr = HalLdcUnInitModule(pstDev->u32DevId);

    pstDev->iState = 2;

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}

INT32 DrvLdcDeviceRegister(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    if ((pstDev == NULL) || (pstInst == NULL))
    {
        LDC_ERR(123, "NULL Pointer\r\n");
        return -1;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    if (pstInst->iInstIdx >= LDC_MAX_INST_NUM)
    {
        pstInst->pstDevice = NULL;
        CamOsMutexUnlock(&pstDev->stDevMutex);
        return -1;
    }

    pstInst->pstDevice                  = pstDev;
    pstDev->pstInsts[pstInst->iInstIdx] = pstInst;

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return pstInst->iInstIdx;
}

UINT32 DrvLdcDeviceUnRegister(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    if ((pstDev == NULL) || (pstInst == NULL))
    {
        LDC_ERR(154, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    pstDev->pstInsts[pstInst->iInstIdx] = NULL;
    pstInst->pstDevice                  = NULL;
    pstInst->iInstIdx                   = -1;

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return LDC_ERR_NONE;
}

static inline UINT32 _DrvLdcDevicePushFrameAttribute(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    UINT32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HalLdcSetFrameAttr(pstDev->u32DevId, pstDev->u32WorkMode, pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline UINT32 _DrvLdcDevicePushBlockAttribute(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    UINT32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HalLdcSetBlockAttrEx(pstDev->u32DevId, pstDev->u32WorkMode, pvAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

static inline UINT32 _DrvLdcDeviceExecuteDeWarp(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    UINT32 u32RetErr;

    pstDev->iState = 1;

    u32RetErr = HalLdcTrigDeWrap(pstDev->u32DevId, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);

    pstDev->iState = 0;

    return u32RetErr;
}

UINT32 DrvLdcDeviceIsrFunction(LdcDev_t *pstDev)
{
    UINT32     u32CurInstId;
    LdcInst_t *pstCurInst;
    UINT32     u32HalErr;
    UINT32     u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(364, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    u32CurInstId = HalLdcGetCurExecInstId(pstDev->u32DevId);

    u32HalErr = HalLdcIsr(pstDev->u32DevId, pstDev->u32WorkMode);

    pstCurInst = pstDev->pstInsts[u32CurInstId];
    if (pstCurInst == NULL)
    {
        LDC_ERR(373, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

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
        pstCurInst->u32BlkErrCnt  = 0;
    }

    return u32RetErr;
}

static inline void _DrvLdcInstanceRelease(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;

    if (pstInst == NULL)
    {
        LDC_ERR(424, "NULL Pointer\r\n");
    }

    if (CamOsAtomicDecAndTest(&pstInst->stRefCnt))
    {
        pstInst->iState = -1;

        CamOsMutexDestroy(&pstInst->stInstMutex);
        CamOsMemRelease(pstInst);
    }
}

static void _DrvLdcInstanceAddUser(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;

    if (pstInst == NULL)
    {
        LDC_ERR(446, "NULL Pointer\r\n");
    }

    CamOsAtomicIncReturn(&pstInst->stRefCnt);
}

LdcInst_t *DrvLdcInstanceAcquire(LdcDev_t *pstDev)
{
    LdcInst_t *pstInst;

    if (pstDev == NULL)
    {
        LDC_ERR(462, "NULL Pointer\r\n");
        return NULL;
    }

    pstInst = CamOsMemCalloc(1, sizeof(LdcInst_t));
    if (pstInst == NULL)
    {
        LDC_ERR(470, "NULL Pointer\r\n");
        return NULL;
    }

    pstInst->release = _DrvLdcInstanceRelease;
    pstInst->adduser = _DrvLdcInstanceAddUser;

    CamOsMutexInit(&pstInst->stInstMutex);

    pstInst->pstDevice         = NULL;
    pstInst->iState            = -1;
    pstInst->u32CurViewBlockCnt = 0;
    pstInst->u32TotalBlockCnt  = 0;
    pstInst->u32PreMiFrmInCnt  = 0xFFFFFFFF;
    pstInst->u32FrmInCnt       = 0;
    pstInst->u32FrmDoneCnt     = 0;
    pstInst->u32BlkDoneCnt     = 0;
    pstInst->u32BlkErrCnt      = 0;
    pstInst->u32IsrDoneCnt     = 0;
    pstInst->u32IsrErrCnt      = 0;
    pstInst->u32BlkFence       = 0;

    CamOsAtomicSet(&pstInst->stRefCnt, 1);

    pstInst->iState       = 0;
    pstInst->u32CurCmdLen = 0;

    return pstInst;
}

UINT32 DrvLdcInstanceSetFrameAttribute(void *pvInst, void *pvFrmAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t  *pstDev;
    DrvLdcFrmAttr_t *pstFrmAttr = (DrvLdcFrmAttr_t *)pvFrmAttr;
    UINT32     u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(558, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pstFrmAttr == NULL))
    {
        LDC_ERR(565, "NULL Pointer\r\n");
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

        pstInst->stTblInfo.u32InputFmt    = pstFrmAttr->u32InputFmt;
        pstInst->stTblInfo.u32FbWidthMode = pstFrmAttr->u32FbWidthMode;

        pstInst->iState = 1;
        u32RetErr       = _DrvLdcDevicePushFrameAttribute(pstDev, pstInst, pvFrmAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

UINT32 DrvLdcInstanceSetBlockAttribute(void *pvInst, void *pvBlkAttr, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t  *pstDev;
    DrvLdcBlkAttr_t *pstBlkAttr = (DrvLdcBlkAttr_t *)pvBlkAttr;
    UINT32     u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(623, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if ((pstDev == NULL) || (pstBlkAttr == NULL))
    {
        LDC_ERR(630, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->stTblInfo.bOverUvDis  = pstBlkAttr->bOverUvDis;
        pstInst->stTblInfo.bBoundExtEn = pstBlkAttr->bBoundExtEn;
        pstInst->stTblInfo.bYOnlyEn    = pstBlkAttr->bYOnlyEn;
        pstInst->stTblInfo.bMaskTblEn  = pstBlkAttr->bMaskTblEn;

        pstInst->iState = 1;
        u32RetErr       = _DrvLdcDevicePushBlockAttribute(pstDev, pstInst, pvBlkAttr, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

UINT32 DrvLdcInstanceExecuteDeWarp(void *pvInst, void *pvCmdBuf, UINT32 *pu32CurCmdLen, UINT32 u32MaxCmdLen)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t  *pstDev;
    UINT32     u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(787, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        LDC_ERR(794, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->iState = 1;
        u32RetErr       = _DrvLdcDeviceExecuteDeWarp(pstDev, pstInst, pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen);
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

UINT32 DrvLdcInstanceWaitDone(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t  *pstDev;
    UINT32     u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(862, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        LDC_ERR(869, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstInst->iState = 0;

    return u32RetErr;
}

UINT32 DrvLdcInstanceResetEngine(void *pvInst)
{
    LdcInst_t *pstInst = (LdcInst_t *)pvInst;
    LdcDev_t  *pstDev;
    UINT32     u32RetErr = LDC_ERR_NONE;

    if (pstInst == NULL)
    {
        LDC_ERR(890, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        LDC_ERR(897, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstInst->stInstMutex);

    if (pstInst->iState == 0)
    {
        pstInst->iState = 1;
        u32RetErr       = HalLdcResetModule(pstDev->u32DevId);
        pstInst->iState = 0;
    }

    CamOsMutexUnlock(&pstInst->stInstMutex);

    return u32RetErr;
}

UINT32 DrvLdcInstanceDisableLdc(LdcDev_t *pstDev, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    UINT32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(925, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    u32RetErr = HalLdcDisable(pstDev->u32DevId, pstCmdQInf);

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}

UINT32 DrvLdcInstanceClreaIrq(LdcDev_t *pstDev, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    UINT32 u32RetErr;

    if (pstDev == NULL)
    {
        LDC_ERR(948, "NULL Pointer\r\n");
        return LDC_ERR_NULL_POINTER;
    }

    CamOsMutexLock(&pstDev->stDevMutex);

    u32RetErr = HalLdcClrIrq(pstDev->u32DevId, pstCmdQInf);

    CamOsMutexUnlock(&pstDev->stDevMutex);

    return u32RetErr;
}
