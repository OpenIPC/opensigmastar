#include "drv_clock.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "drv_ldc.h"
#include "mi_sys_datatype.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../../../mi_ldc_pass.h"
#include "../../../mi_ldc_modparam.h"
#include "../../../mi_ldc_debug.h"
#include "hal_ldc_def_all.h"
#include "iford/hal_ldc.h"
#include "../../../include/iford/mi_eptz_linux.h"
#include "../../../mi_ldc_log.h"

MI_U32 DRV_LDC_DeviceGetResourceIrq(MI_U8 u8DevId, MI_U32 *pu32IrqNum);
MI_U32 DRV_LDC_InitClk(LdcDev_t *pstDev);
void DRV_LDC_GetDeviceClkNode(MI_U8 u8DevId, DRV_LDC_PARAM_INIT_T *pstLdcParam);
MI_U32 DRV_LDC_DeInitClk(LdcDev_t *pstDev);




MI_U32 g_u32LdcReTriggerCount[640];


void *gp_LdcDeviceHandle;

static MI_U32 _DRV_LDC_DeviceInitializeModule(LdcDev_t *pstDev)
{
    MI_U32 MVar2;
    MI_U32 MVar3;

    if (pstDev == NULL)
    {
        MVar3 = 7;
        DBG_ERR(64, "NULL Pointer\n");
    }
    else
    {
        CamOsMutexLock(&pstDev->stDevMutex);
        pstDev->iState = 2;
        MVar3 = DRV_LDC_InitClk(pstDev);
        DBG_KMSG(74, "Clock Rate [%u] Hz", pstDev->u32ClkRate);
        MVar2 = HalLdcInitModule((u32)pstDev->u8DevId,pstDev->u32WorkMode);
        MVar3 = MVar3 | MVar2;
        CamOsMutexUnlock(&pstDev->stDevMutex);
    }
    return MVar3;
}

static MI_U32 _DRV_LDC_DeviceDeInitializeModule(LdcDev_t *pstDev)
{
    MI_U32 MVar2;
    MI_U32 MVar3;

    if (pstDev == NULL)
    {
        MVar3 = 7;
        DBG_ERR(93, "NULL Pointer\n");
    }
    else
    {
        CamOsMutexLock(&pstDev->stDevMutex);
        MVar3 = HalLdcUnInitModule((u32)pstDev->u8DevId);
        MVar2 = DRV_LDC_DeInitClk(pstDev);
        pstDev->iState = 2;
        MVar3 = MVar3 | MVar2;
        CamOsMutexUnlock(&pstDev->stDevMutex);
    }
    return MVar3;
}

static MI_S32 _DRV_LDC_DeviceRegister(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    MI_S32 MVar2;
    CamOsMutex_t *p0;

    if ((pstDev == NULL) || (pstInst == NULL))
    {
        DBG_ERR(118, "NULL Pointer\n");
        MVar2 = 7;
    }
    else
    {
        p0 = &pstDev->stDevMutex;
        CamOsMutexLock(p0);
        if (pstInst->iInstIdx < 0x10)
        {
            pstInst->pstDevice = pstDev;
            pstDev->pstInsts[pstInst->iInstIdx] = pstInst;
            CamOsMutexUnlock(p0);
            MVar2 = pstInst->iInstIdx;
        }
        else
        {
            pstInst->pstDevice = NULL;
            CamOsMutexUnlock(p0);
            MVar2 = -1;
        }
    }
    return MVar2;
}

static MI_U32 _DRV_LDC_DeviceUnRegister(LdcDev_t *pstDev, LdcInst_t *pstInst)
{
    MI_U32 MVar2;

    if ((pstDev == NULL) || (pstInst == NULL))
    {
        DBG_ERR(149, "NULL Pointer\n");
        MVar2 = 7;
    }
    else
    {
        MVar2 = 0;
        CamOsMutexLock(&pstDev->stDevMutex);
        pstDev->pstInsts[pstInst->iInstIdx] = NULL;
        pstInst->pstDevice = NULL;
        pstInst->iInstIdx = -1;
        CamOsMutexUnlock(&pstDev->stDevMutex);
    }
    return MVar2;
}

static MI_U32 _DRV_LDC_DevicePushFrameAttribute(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar2;

    if ((pstDev == NULL) || (pstInst == NULL))
    {
        DBG_ERR(176, "NULL Pointer\n");
        MVar2 = 7;
    }
    else
    {
        pstDev->iState = 1;
        MVar2 = HalLdcSetFrameAttr((u32)pstDev->u8DevId,pstDev->u32WorkMode,pvAttr,pvCmdBuf, pu32CurCmdLen,u32MaxCmdLen);
        pstDev->iState = 0;
    }
    return MVar2;
}

static MI_U32 _DRV_LDC_DevicePushWdmaAttribute(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar2;

    if ((pstDev == NULL) || (pstInst == NULL))
    {
        DBG_ERR(198, "NULL Pointer\n");
        MVar2 = 7;
    }
    else
    {
        pstDev->iState = 1;
        MVar2 = HalLdcSetWdmaAttr((u32)pstDev->u8DevId,pstDev->u32WorkMode,pvAttr,pvCmdBuf, pu32CurCmdLen,u32MaxCmdLen);
        pstDev->iState = 0;
    }
    return MVar2;
}

static MI_U32 _DRV_LDC_DeviceExecuteDeWarp(LdcDev_t *pstDev, LdcInst_t *pstInst, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar2;

    if ((pstDev == NULL) || (pstInst == NULL))
    {
        DBG_ERR(220, "NULL Pointer\n");
        MVar2 = 7;
    }
    else
    {
        pstDev->iState = 1;
        MVar2 = HalLdcTrigDeWrap((u32)pstDev->u8DevId,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
        pstDev->iState = 0;
    }
    return MVar2;
}

static MI_U32 _DRV_LDC_DeviceIsrFunction(LdcDev_t *pstDev)
{
    MI_U32 MVar1;
    MI_U32 MVar2;
    u32 uVar3;
    LdcInst_t *pLVar4;

    if (pstDev == NULL)
    {
        DBG_ERR(244, "NULL Pointer\n");
    }
    else
    {
        MVar1 = HalLdcIsr((u32)pstDev->u8DevId,pstDev->u32WorkMode);
        MVar2 = HalLdcGetCurExecInstId((u32)pstDev->u8DevId);
        if ((MVar2 < 0x10) && (pLVar4 = pstDev->pstInsts[MVar2], pLVar4 != NULL))
        {
            uVar3 = pLVar4->u32TotalBlockCnt;
            if (MVar1 != 0)
            {
                MVar1 = pLVar4->u32BlkErrCnt + 1;
                pLVar4->u32BlkErrCnt = MVar1;
                pLVar4->u32IsrErrCnt = pLVar4->u32IsrErrCnt + 1;
                if ((uVar3 <= MVar1 + pLVar4->u32BlkDoneCnt) && (uVar3 != 0))
                {
                    pLVar4->u32FrmDoneCnt = pLVar4->u32FrmDoneCnt + 1;
                    pLVar4->u32BlkDoneCnt = 0;
                    pLVar4->u32BlkErrCnt = 0;
                }
                return 2;
            }
            MVar1 = pLVar4->u32BlkDoneCnt + 1;
            pLVar4->u32BlkDoneCnt = MVar1;
            pLVar4->u32IsrDoneCnt = pLVar4->u32IsrDoneCnt + 1;
            if (pLVar4->u32BlkErrCnt + MVar1 < uVar3)
                return 0;
            if (uVar3 == 0)
                return 0;
            pLVar4->u32BlkDoneCnt = 0;
            pLVar4->u32BlkErrCnt = 0;
            pLVar4->u32FrmDoneCnt = pLVar4->u32FrmDoneCnt + 1;
            return 0;
        }
        DBG_ERR(259, "NULL Pointer\n");
    }
    return 7;
}

static void _DRV_LDC_InstanceRelease(void *pvInst)
{
    int iVar2;

    if (pvInst == NULL)
    {
        DBG_ERR(310, "NULL Pointer\n");
    }
    else
    {
        iVar2 = CamOsAtomicDecAndTest(pvInst);
        if (iVar2 != 0)
        {
            *(u32 *)((int)pvInst + 0x38) = 0xffffffff;
            CamOsMutexDestroy((void *)((int)pvInst + 0xc));
            CamOsMemRelease(pvInst);
            return;
        }
    }
}

static void _DRV_LDC_InstanceAddUser(void *pvInst)
{
    if (pvInst == NULL)
        DBG_ERR(333, "NULL Pointer\n");
    CamOsAtomicIncReturn(pvInst);
}

static LdcInst_t *_DRV_LDC_InstanceAcquire(LdcDev_t *pstDev)
{
    LdcInst_t *p0;

    if (pstDev == NULL)
    {
        DBG_ERR(349, "NULL Pointer\n");
    }
    else
    {
        p0 = CamOsMemCalloc(1,0x56c);
        if (p0 != NULL)
        {
            p0->release = _DRV_LDC_InstanceRelease;
            p0->adduser = _DRV_LDC_InstanceAddUser;
            CamOsMutexInit(&p0->stInstMutex);
            p0->pstDevice = NULL;
            p0->iState = -1;
            p0->u32CurViewBlockCnt = 0;
            p0->u32TotalBlockCnt = 0;
            p0->u32PreMiFrmInCnt = 0xffffffff;
            p0->u32FrmInCnt = 0;
            p0->u32FrmDoneCnt = 0;
            p0->u32BlkDoneCnt = 0;
            p0->u32BlkErrCnt = 0;
            p0->u32IsrDoneCnt = 0;
            p0->u32IsrErrCnt = 0;
            p0->u32BlkFence = 0;
            CamOsAtomicSet((CamOsAtomic_t *)p0,1);
            p0->iState = 0;
            p0->u32CurCmdLen = 0;
            return p0;
        }
        DBG_ERR(357, "NULL Pointer\n");
    }
    return NULL;
}

static MI_U32 _DRV_LDC_InstanceSetFrameAttribute(void *pvInst, void *pvFrmAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    MI_U32 MVar2;
    LdcDev_t *pstDev;
    LdcInst_t *pstInst = pvInst;
    DrvLdcFrmAttr_t *pstFrmAttr = pvFrmAttr;

    if (pstInst == NULL)
    {
        DBG_ERR(404, "NULL Pointer\n");
        return 7;
    }
    pstDev = pstInst->pstDevice;
    if (pstDev == NULL)
    {
        DBG_ERR(411, "NULL Pointer\n");
        return 7;
    }
    CamOsMutexLock(&pstInst->stInstMutex);
    if (pstInst->iState != 0)
    {
        MVar2 = 0;
        goto LAB_60000b76;
    }
    if (pstFrmAttr->u32IsFrmStart != 0)
    {
        if (pstInst->u32PreMiFrmInCnt == pstFrmAttr->u32FrmInCnt)
        {
            MVar2 = pstFrmAttr->u32BlockNum;
            pstInst->u32CurViewBlockCnt = MVar2;
            if (pstInst->u32FrmInCnt == 1)
            {
                MVar2 = pstInst->u32TotalBlockCnt + MVar2;
                goto LAB_60000b4e;
            }
        }
        else
        {
            MVar1 = pstInst->u32FrmInCnt + 1;
            pstInst->u32PreMiFrmInCnt = pstFrmAttr->u32FrmInCnt;
            pstInst->u32FrmInCnt = MVar1;
            MVar2 = pstFrmAttr->u32BlockNum;
            pstInst->u32CurViewBlockCnt = MVar2;
            if (MVar1 == 1)
            {
            LAB_60000b4e:
                pstInst->u32TotalBlockCnt = MVar2;
            }
        }
    }
    pstInst->stTblInfo.u32InputFmt = pstFrmAttr->u32InputFmt;
    pstInst->stTblInfo.u32FbWidthMode = pstFrmAttr->u32FbWidthMode;
    pstInst->iState = 1;
    MVar2 = _DRV_LDC_DevicePushFrameAttribute(pstDev,pstInst,pstFrmAttr,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
    pstInst->iState = 0;
LAB_60000b76:
    CamOsMutexUnlock(&pstInst->stInstMutex);
    return MVar2;
}

static MI_U32 _DRV_LDC_InstanceSetWdmAttribute(void *pvInst, void *pvWdmaAttr, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    LdcDev_t *pstDev;
    LdcInst_t *pstInst = pvInst;
    DrvLdcWdmaAttr_t *pstWdmaAttr = pvWdmaAttr;

    if (pstInst == NULL)
    {
        DBG_ERR(470, "NULL Pointer\n");
    }
    else
    {
        pstDev = pstInst->pstDevice;
        if (pstDev != NULL)
        {
            CamOsMutexLock(&pstInst->stInstMutex);
            if (pstInst->iState == 0)
            {
                pstInst->stTblInfo.u32WdmaOutFmt = pstWdmaAttr->u32WdmaOutFmt;
                pstInst->stTblInfo.u32HMirrorEn = pstWdmaAttr->u32HMirrorEn;
                pstInst->stTblInfo.u32VFlipEn = pstWdmaAttr->u32VFlipEn;
                pstInst->iState = 1;
                MVar1 = _DRV_LDC_DevicePushWdmaAttribute(pstDev,pstInst,pstWdmaAttr,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
                pstInst->iState = 0;
            }
            else
                MVar1 = 0;
            CamOsMutexUnlock(&pstInst->stInstMutex);
            return MVar1;
        }
        DBG_ERR(477, "NULL Pointer\n");
    }
    return 7;
}

static MI_U32 _DRV_LDC_InstanceExecuteDeWarp(void *pvInst, void *pvCmdBuf, MI_U32 *pu32CurCmdLen, MI_U32 u32MaxCmdLen)
{
    MI_U32 MVar1;
    LdcDev_t *pstDev;
    LdcInst_t *pstInst = pvInst;

    if (pstInst == NULL)
    {
        DBG_ERR(512, "NULL Pointer\n");
    }
    else
    {
        pstDev = pstInst->pstDevice;
        if (pstDev != NULL)
        {
            CamOsMutexLock(&pstInst->stInstMutex);
            if (pstInst->iState == 0)
            {
                pstInst->iState = 1;
                MVar1 = _DRV_LDC_DeviceExecuteDeWarp(pstDev,pstInst,pvCmdBuf,pu32CurCmdLen,u32MaxCmdLen);
            }
            else
                MVar1 = 0;
            CamOsMutexUnlock(&pstInst->stInstMutex);
            return MVar1;
        }
        DBG_ERR(519, "NULL Pointer\n");
    }
    return 7;
}

static MI_U32 _DRV_LDC_InstanceWaitDone(void *pvInst)
{
    LdcInst_t *pstInst = pvInst;

    if (pstInst == NULL)
    {
        DBG_ERR(548, "NULL Pointer\n");
    }
    else
    {
        if (pstInst->pstDevice != NULL)
        {
            pstInst->iState = 0;
            return 0;
        }
        DBG_ERR(555, "NULL Pointer\n");
    }
    return 7;
}

static MI_U32 _DRV_LDC_InstanceResetEngine(LdcDev_t *pstDev)
{
    MI_U32 MVar1;
    LdcInst_t *pLVar2;

    if (pstDev == NULL)
    {
        DBG_ERR(576, "NULL Pointer\n");
    }
    else
    {
        MVar1 = HalLdcGetCurExecInstId((u32)pstDev->u8DevId);
        if ((MVar1 < 0x10) && (pLVar2 = pstDev->pstInsts[MVar1], pLVar2 != NULL))
        {
            CamOsMutexLock(&pLVar2->stInstMutex);
            if (pLVar2->iState == 0)
            {
                pLVar2->iState = 1;
                MVar1 = HalLdcResetModule((u32)pstDev->u8DevId);
                pLVar2->iState = 0;
            }
            else
                MVar1 = 0;
            CamOsMutexUnlock(&pLVar2->stInstMutex);
            return MVar1;
        }
        DBG_ERR(589, "NULL Pointer\n");
    }
    return 7;
}

void DRV_LDC_InitKernelModule(void)
{
    DBG_INFO(613, "drv module [ldc] init");
}

void DRV_LDC_DeInitKernelModule(void)
{
    DBG_INFO(625, "drv module [ldc] deinit");
}

MI_S32 DRV_LDC_CreateDevice(MI_U8 u8DevId, MI_U32 u32ClkRate, DRV_LDC_DEV_HANDLE *ppDevHandle)
{
    LdcDev_t *pstDev;
    int iVar2;
    MI_U32 MVar4;

    if (ppDevHandle == NULL)
    {
        DBG_ERR(648, "NULL Pointer\n");
    }
    else
    {
        *ppDevHandle = (DRV_LDC_DEV_HANDLE)0x0;
        pstDev = CamOsMemAlloc(0x60);
        if (pstDev != NULL)
        {
            pstDev->u8DevId = u8DevId;
            pstDev->u32ClkRate = u32ClkRate;
            CamOsMutexInit(&pstDev->stDevMutex);
            CamOsAtomicSet(&pstDev->stInstCnt,0);
            iVar2 = DRV_LDC_DeviceGetResourceIrq(u8DevId,&pstDev->u32IrqNum);
            if (iVar2 == 0)
            {
                MVar4 = _DRV_LDC_DeviceInitializeModule(pstDev);
                if (MVar4 == 0)
                {
                    CamOsMemset(g_u32LdcReTriggerCount,0,0xa00);
                    gp_LdcDeviceHandle = pstDev;
                    *ppDevHandle = pstDev;
                    return 0;
                }
                DBG_ERR(695, "Init Module Fail\n");
            }
            else
                DBG_ERR(688, "Get IrqNum Fail\n");
            CamOsMemRelease(pstDev);
        }
    }
    return 3;
}

MI_S32 DRV_LDC_DestroyDevice(DRV_LDC_DEV_HANDLE pDevHandle)
{
    int iVar1;
    MI_U32 MVar3;
    MI_S32 MVar4;

    if (pDevHandle == (DRV_LDC_DEV_HANDLE)0x0)
    {
        MVar4 = 6;
    }
    else
    {
        iVar1 = CamOsAtomicRead((void *)((int)pDevHandle + 0xc));
        if (iVar1 != 0)
            DBG_ERR(729, "Some Instace Not DeInit\n");
        MVar3 = _DRV_LDC_DeviceDeInitializeModule(pDevHandle);
        if (MVar3 != 0)
            DBG_ERR(735, "DeInit Module Fail\n");
        CamOsMutexDestroy((void *)((int)pDevHandle + 0x10));
        CamOsMemRelease(pDevHandle);
        MVar4 = 0;
    }
    return MVar4;
}

MI_S32 DRV_LDC_GetDevConfig(DRV_LDC_DEV_HANDLE pDevHandle, MI_U32 eType, void *pvParam)
{
    MI_U32 MVar1;
    LdcInst_t *pLVar2;
    u64 uVar3;
    LdcDev_t *pstDev = (void *)pDevHandle;
    DRV_LDC_PARAM_INIT_T *pstLdcParam = pvParam;

    if ((pstDev == NULL) || (pstLdcParam == NULL))
    {
        DBG_ERR(776, "NULL Pointer\n");
        return 6;
    }
    if (10 < eType)
        return 6;
    switch (eType)
    {
        case 0:
            MVar1 = pstDev->u32IrqNum;
            break;
        case 1:
            MVar1 = 0x1c2000;
            break;
        default:
            MVar1 = HalLdcGetCurExecInstId((u32)pstDev->u8DevId);
            if (0xf < MVar1)
                return 6;
            pLVar2 = pstDev->pstInsts[MVar1];
            if (pLVar2 == NULL)
                return 6;
            switch (eType)
            {
                case 3:
                    MVar1 = pLVar2->u32FrmDoneCnt;
                    break;
                case 4:
                    MVar1 = pLVar2->u32BlkDoneCnt;
                    break;
                case 5:
                    MVar1 = pLVar2->u32BlkErrCnt;
                    break;
                case 6:
                    MVar1 = pLVar2->u32IsrDoneCnt;
                    break;
                case 7:
                    MVar1 = pLVar2->u32IsrErrCnt;
                    break;
                default:
                    MVar1 = pLVar2->u32FrmInCnt;
            }
            break;
        case 8:
            MVar1 = pstDev->u32ClkRate;
            break;
        case 9:
            DRV_LDC_GetDeviceClkNode(pstDev->u8DevId,pstLdcParam);
            return 0;
        case 10:
            MVar1 = HalLdcGetCycle((u32)pstDev->u8DevId);
            if (pstDev->u32ClkRate != 0)
            {
                uVar3 = ((u64)((u64)MVar1 * 1000000) / (u64)((u64)pstDev->u32ClkRate));
                pstLdcParam->u32Val = (MI_U32)uVar3;
                return 0;
            }
            pstLdcParam->u32Val = 0;
            return 0;
    }
    pstLdcParam->u32Val = MVar1;
    return 0;
}

MI_S32 DRV_LDC_GetDevCapability(DRV_LDC_DEV_HANDLE pDevHandle, MI_U32 eType, DRV_LDC_DEV_CAPABILITY_U *pstDevCaps)
{
    MI_S32 MVar1;
    LdcDev_t *pstDev = (void *)pDevHandle;

    if ((pstDev == NULL) || (pstDevCaps == NULL))
    {
        DBG_ERR(875, "NULL Pointer\n");
        MVar1 = 6;
    }
    else if (eType < 0xb)
    {
        if (eType == 0)
        {
            pstDevCaps->stInputRes.u32Min_w = 0x10;
            pstDevCaps->stInputRes.u32Max_w = 0xa80;
            pstDevCaps->stInputRes.u32Min_h = 2;
            pstDevCaps->stInputRes.u32Max_h = 0x780;
            MVar1 = 0;
        }
        else
        {
            if (eType == 1)
            {
                pstDevCaps->stInputRes.u32Min_w = 0x10;
                pstDevCaps->stInputRes.u32Max_w = 0xa80;
                pstDevCaps->stInputRes.u32Min_h = 2;
                pstDevCaps->stInputRes.u32Max_h = 0x780;
            }
            MVar1 = 0;
        }
    }
    else
        MVar1 = 3;
    return MVar1;
}

MI_S32 DRV_LDC_CreateInstance(DRV_LDC_DEV_HANDLE pDevHandle, DRV_LDC_INST_HANDLE *ppInstHandle)
{
    LdcInst_t *pstInst;
    MI_S32 MVar2;
    LdcInst_t **ppLVar3;
    int iVar5;
    LdcDev_t *pstDev = (void *)pDevHandle;

    if (pstDev == NULL)
    {
        DBG_ERR(923, "Dev Not Init\n");
    }
    else
    {
        if (ppInstHandle != NULL)
        {
            pstInst = _DRV_LDC_InstanceAcquire(pstDev);
            if (pstInst == NULL)
            {
                DBG_ERR(935, "NULL Pointer\n");
                return 0x12;
            }
            iVar5 = 0;
            ppLVar3 = pstDev->pstInsts;
            do
            {
                if (*ppLVar3 == NULL)
                    break;
                iVar5 = iVar5 + 1;
                ppLVar3 = ppLVar3 + 1;
            } while (iVar5 != 0x10);
            pstInst->iInstIdx = iVar5;
            MVar2 = _DRV_LDC_DeviceRegister(pstDev,pstInst);
            if (-1 < MVar2)
            {
                *ppInstHandle = pstInst;
                CamOsAtomicIncReturn(&pstDev->stInstCnt);
                return 0;
            }
            CamOsMemRelease(pstInst);
            return 3;
        }
        DBG_ERR(929, "NULL Pointer\n");
    }
    return 6;
}

MI_S32 DRV_LDC_DestroyInstance(DRV_LDC_INST_HANDLE pInstHandle)
{
    MI_S32 MVar1;
    LdcDev_t *pstDev;
    LdcInst_t *pstInst = (void *)pInstHandle;

    if ((pstInst == NULL) || (pstDev = pstInst->pstDevice, pstDev == NULL))
    {
        DBG_ERR(986, "NULL Pointer\n");
        MVar1 = 6;
    }
    else
    {
        _DRV_LDC_DeviceUnRegister(pstDev,pstInst);
        CamOsMutexDestroy(&pstInst->stInstMutex);
        CamOsMemRelease(pstInst);
        CamOsAtomicDecAndTest(&pstDev->stInstCnt);
        MVar1 = 0;
    }
    return MVar1;
}

MI_S32 DRV_LDC_SetFrmAttr(DRV_LDC_INST_HANDLE pInstHandle, DRV_LDC_IN_FRM_CONFIG_T *pstFrmCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MI_U16 MVar1;
    MI_U16 MVar2;
    MI_U32 MVar4;
    MI_U32 *pvCmdBuf;
    DRV_LDC_WORK_MODE_e DVar5;
    MI_U32 *pu32CurCmdLen;
    DrvLdcFrmAttr_t stFrmAttr;
    LdcInst_t *pstInst = (void *)pInstHandle;

    if ((pstInst == NULL) || (pstFrmCfg == NULL))
    {
        DBG_ERR(1255, "NULL Pointer\n");
        MVar4 = 6;
    }
    else if (pstInst->pstDevice->iState == 2)
    {
        pstInst->pstDevice->iState = 0;
        CamOsMemset(&stFrmAttr,0,0xa0);
        DVar5 = pstFrmCfg->eWorkMode;
        stFrmAttr.u32MiuSelect = 0;
        if (E_DRV_LDC_WORK_MODE_EIS < DVar5)
            DVar5 = E_DRV_LDC_WORK_MODE_LUT;
        pstInst->pstDevice->u32WorkMode = DVar5;
        stFrmAttr.u32InputFmt = pstFrmCfg->eImgFmt;
        if (E_DRV_LDC_RDMA_FMT_GRAY8 < stFrmAttr.u32InputFmt)
            stFrmAttr.u32InputFmt = E_DRV_LDC_RDMA_FMT_YUV420_SEMI_PLANAR;
        stFrmAttr.u32FbWidthMode = pstFrmCfg->eOpMode;
        *(u32 *)&stFrmAttr.u32ImgYAddr = (u32)pstFrmCfg->tPhyImgAddr[0];
        *(u32 *)((char *)&stFrmAttr.u32ImgYAddr + 4) = *(u32 *)((int)pstFrmCfg->tPhyImgAddr + 4);
        *(u32 *)&stFrmAttr.u32ImgUAddr = (u32)pstFrmCfg->tPhyImgAddr[1];
        *(u32 *)((char *)&stFrmAttr.u32ImgUAddr + 4) = *(u32 *)((int)pstFrmCfg->tPhyImgAddr + 0xc);
        *(u32 *)&stFrmAttr.u32ImgVAddr = (u32)pstFrmCfg->tPhyImgAddr[2];
        *(u32 *)((char *)&stFrmAttr.u32ImgVAddr + 4) = *(u32 *)((int)pstFrmCfg->tPhyImgAddr + 0x14);
        stFrmAttr.u32ImgWAddr = pstFrmCfg->stLUT.tPhyWeightMapAddr;
        stFrmAttr.u32ImgPXAddr = pstFrmCfg->stLUT.tPhyPosXAddr;
        stFrmAttr.u32ImgPYAddr = pstFrmCfg->stLUT.tPhyPosYAddr;
        stFrmAttr.u32DeltaTblAddr = pstFrmCfg->tPhyDeltaTblAddr;
        stFrmAttr.u32MaskTblAddr = pstFrmCfg->tPhyMaskTblAddr;
        stFrmAttr.u32TileBufAddr = pstFrmCfg->tPhyTileBufAddr;
        if (pstFrmCfg->eWorkMode == E_DRV_LDC_WORK_MODE_EIS)
        {
            stFrmAttr.u16EisA11 = pstFrmCfg->stMatrixEIS.u16A;
            stFrmAttr.u16EisA12 = pstFrmCfg->stMatrixEIS.u16B;
            stFrmAttr.u16EisA33 = pstFrmCfg->stMatrixEIS.u16I;
            stFrmAttr.u16EisA13 = pstFrmCfg->stMatrixEIS.u16C;
            stFrmAttr.u16EisA21 = pstFrmCfg->stMatrixEIS.u16D;
            stFrmAttr.u16EisA22 = pstFrmCfg->stMatrixEIS.u16E;
            stFrmAttr.u16EisA23 = pstFrmCfg->stMatrixEIS.u16F;
            stFrmAttr.u16EisA31 = pstFrmCfg->stMatrixEIS.u16G;
            stFrmAttr.u16EisA32 = pstFrmCfg->stMatrixEIS.u16H;
        }
        else if (pstFrmCfg->eWorkMode == E_DRV_LDC_WORK_MODE_LDC_LOW_LATENCY)
        {
            stFrmAttr.u8FrmIdx = pstFrmCfg->u8FrmIdx;
            stFrmAttr.u32ImgPitchY = pstFrmCfg->u32ImgPitch[1];
        }
        stFrmAttr.u32ImgPitchX = pstFrmCfg->u32ImgPitch[0];
        MVar1 = pstFrmCfg->stGainsCfg.u16StiGains;
        stFrmAttr.u32FrmInCnt = pstFrmCfg->u32FrmInCnt;
        stFrmAttr.u32BlockNum = pstFrmCfg->u32BlockNum;
        stFrmAttr.u32IsFrmStart = (MI_U32)pstFrmCfg->bFrmStart;
        stFrmAttr.u8PatternGenEn = pstFrmCfg->stPatternGen.u8En;
        stFrmAttr.u8PatternGenY0 = pstFrmCfg->stPatternGen.u8Y0;
        stFrmAttr.u8PatternGenU0 = pstFrmCfg->stPatternGen.u8U0;
        stFrmAttr.u8PatternGenV0 = pstFrmCfg->stPatternGen.u8V0;
        stFrmAttr.u8PatternGenY1 = pstFrmCfg->stPatternGen.u8Y1;
        stFrmAttr.u8PatternGenU1 = pstFrmCfg->stPatternGen.u8U1;
        stFrmAttr.u8PatternGenV1 = pstFrmCfg->stPatternGen.u8V1;
        stFrmAttr.u8PatternGenColorBar_w = pstFrmCfg->stPatternGen.u8Colorbar_w;
        stFrmAttr.u8DeltaBaseX = pstFrmCfg->stDeltaBase.u8DeltaBaseX;
        stFrmAttr.u8DeltaBaseY = pstFrmCfg->stDeltaBase.u8DeltaBaseY;
        stFrmAttr.u8OverUvDis = pstFrmCfg->bOverUvDis;
        stFrmAttr.u8BoundExtEn = pstFrmCfg->bBoundExtEn;
        stFrmAttr.u8YOnlyEn = pstFrmCfg->bYOnlyEn;
        stFrmAttr.u16SplitEn = pstFrmCfg->stSplitCfg.u16SplitEn;
        stFrmAttr.u16SplitPosX = pstFrmCfg->stSplitCfg.u16SplitPosX;
        MVar2 = pstFrmCfg->stGainsCfg.u16StiGainsShft;
        if (MVar1 != 0 || MVar2 != 0)
        {
            stFrmAttr.u16StiGainsShft = MVar2;
            stFrmAttr.u16StiGains = MVar1;
        }
        stFrmAttr.u8StiGenEn = MVar1 != 0 || MVar2 != 0;
        if (pstCmdQInf == NULL)
        {
            pvCmdBuf = NULL;
            pu32CurCmdLen = NULL;
            MVar4 = 0;
        }
        else
        {
            (*pstCmdQInf->MHAL_CMDQ_WriteRegX32CmdqMask) (pstCmdQInf,0x1b2868,stFrmAttr.u32FrmInCnt << 0x10,0xffff0000);
            pvCmdBuf = pstInst->pu32CmdBuf;
            pstInst->u32CurCmdLen = 0;
            MVar4 = 0xa0;
            pu32CurCmdLen = &pstInst->u32CurCmdLen;
        }
        MVar4 = _DRV_LDC_InstanceSetFrameAttribute(pstInst,&stFrmAttr,pvCmdBuf,pu32CurCmdLen,MVar4);
        if (MVar4 != 0)
            DBG_ERR(1396, "Set Frm Attr Fail\n");
    }
    else
    {
        DBG_ERR(1266, "Set Frm Attr Busy\n");
        MVar4 = 0x12;
    }
    return MVar4;
}

MI_S32 DRV_LDC_SetWDmaAttr(DRV_LDC_INST_HANDLE pInstHandle, DRV_LDC_WDMA_CONFIG_T *pstWDmaCfg, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MI_U32 MVar2;
    MI_U32 *pvCmdBuf;
    MI_U32 *pu32CurCmdLen;
    DrvLdcWdmaAttr_t stWdmaAttr;
    LdcInst_t *pstInst = (void *)pInstHandle;

    if ((pstInst == NULL) || (pstWDmaCfg == NULL))
    {
        DBG_ERR(1590, "NULL Pointer\n");
        MVar2 = 6;
    }
    else
    {
        CamOsMemset(&stWdmaAttr,0,0x68);
        stWdmaAttr.u32ARGBModeAValue = 0;
        stWdmaAttr.u32WdmaEn = 1;
        stWdmaAttr.u16Stride0 = (MI_U16)pstWDmaCfg->u32Pitch[2];
        if (pstInst->pstDevice->u32WorkMode == 4)
        {
            stWdmaAttr.u32WdmaOutFmt = 0;
            stWdmaAttr.u32LnOfstEn = 0;
            stWdmaAttr.u32YLineOfst = 0;
            stWdmaAttr.u32UVLineOfst = 0;
            stWdmaAttr.u32HMirrorEn = 0;
            stWdmaAttr.u32VFlipEn = 0;
        }
        else
        {
            stWdmaAttr.u32WdmaOutFmt = pstWDmaCfg->eFmt;
            stWdmaAttr.u32LnOfstEn = 1;
            if (E_DRV_LDC_WDMA_FMT_GRAY8 < stWdmaAttr.u32WdmaOutFmt)
                stWdmaAttr.u32WdmaOutFmt = E_DRV_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
            stWdmaAttr.u32YLineOfst = pstWDmaCfg->u32Pitch[0];
            stWdmaAttr.u32UVLineOfst = pstWDmaCfg->u32Pitch[1];
            stWdmaAttr.u16Stride1 = (MI_U16)pstWDmaCfg->u32Pitch[3];
            stWdmaAttr.u32HMirrorEn = (MI_U32)pstWDmaCfg->stMirFlip.bMirror;
            stWdmaAttr.u32VFlipEn = (MI_U32)pstWDmaCfg->stMirFlip.bFlip;
        }
        *(u32 *)&stWdmaAttr.u32WdmaYAddr = (u32)pstWDmaCfg->tPhyAddr[0];
        *(u32 *)((char *)&stWdmaAttr.u32WdmaYAddr + 4) = *(u32 *)((int)pstWDmaCfg->tPhyAddr + 4);
        *(u32 *)&stWdmaAttr.u32WdmaUAddr = (u32)pstWDmaCfg->tPhyAddr[1];
        *(u32 *)((char *)&stWdmaAttr.u32WdmaUAddr + 4) = *(u32 *)((int)pstWDmaCfg->tPhyAddr + 0xc);
        *(u32 *)&stWdmaAttr.u32WdmaVAddr = (u32)pstWDmaCfg->tPhyAddr[2];
        *(u32 *)((char *)&stWdmaAttr.u32WdmaVAddr + 4) = *(u32 *)((int)pstWDmaCfg->tPhyAddr + 0x14);
        *(u32 *)&stWdmaAttr.u32WdmaYAddr1 = (u32)pstWDmaCfg->tPhyAddr[3];
        *(u32 *)((char *)&stWdmaAttr.u32WdmaYAddr1 + 4) = *(u32 *)((int)pstWDmaCfg->tPhyAddr + 0x1c);
        *(u32 *)&stWdmaAttr.u32WdmaUAddr1 = (u32)pstWDmaCfg->tPhyAddr[4];
        *(u32 *)((char *)&stWdmaAttr.u32WdmaUAddr1 + 4) = *(u32 *)((int)pstWDmaCfg->tPhyAddr + 0x24);
        *(u32 *)&stWdmaAttr.u32WdmaVAddr1 = (u32)pstWDmaCfg->tPhyAddr[5];
        *(u32 *)((char *)&stWdmaAttr.u32WdmaVAddr1 + 4) = *(u32 *)((int)pstWDmaCfg->tPhyAddr + 0x2c);
        stWdmaAttr.u32WdmaHSize = pstWDmaCfg->u32Width;
        stWdmaAttr.u32WdmaVSize = pstWDmaCfg->u32Height;
        stWdmaAttr.u32WdmaMiuSel = 0;
        *(u32 *)((char *)&stWdmaAttr + 96) = *(u32 *)&pstWDmaCfg->stSplitCfg;
        if (pstCmdQInf == NULL)
        {
            pvCmdBuf = NULL;
            pu32CurCmdLen = NULL;
            MVar2 = 0;
        }
        else
        {
            pvCmdBuf = pstInst->pu32CmdBuf;
            MVar2 = 0xa0;
            pu32CurCmdLen = &pstInst->u32CurCmdLen;
        }
        MVar2 = _DRV_LDC_InstanceSetWdmAttribute(pstInst,&stWdmaAttr,pvCmdBuf,pu32CurCmdLen,MVar2);
        if (MVar2 != 0)
            DBG_ERR(1646, "Set Wdma Attr Fail\n");
    }
    return MVar2;
}

MI_S32 DRV_LDC_Trigger(DRV_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    u32 uVar2;
    MI_U32 MVar3;
    MS_S32 MVar4;
    MI_U32 MVar5;
    int v2;
    int iVar6;
    MI_U32 u32CmdQState;
    LdcInst_t *pstInst = (void *)pInstHandle;

    u32CmdQState = 0;
    if (pstInst == NULL)
    {
        DBG_ERR(1682, "NULL Pointer\n");
        uVar2 = 6;
    }
    else if (pstCmdQInf == NULL)
    {
        MVar3 = _DRV_LDC_InstanceExecuteDeWarp(pstInst,NULL,NULL,0);
    LAB_60001816:
        MVar5 = _DRV_LDC_InstanceWaitDone(pstInst);
        uVar2 = MVar3 | MVar5;
        if (uVar2 != 0)
            DBG_ERR(1875, "Trigger Fail\n");
        pstInst->pstDevice->iState = 2;
    }
    else
    {
        MVar3 = _DRV_LDC_InstanceExecuteDeWarp(pstInst,pstInst->pu32CmdBuf,&pstInst->u32CurCmdLen,0xa0);
        if (0x9f < pstInst->u32CurCmdLen)
            DBG_ERR(1695, "CmdQ CurLen [%d] Overflow Max [%d]\n", pstInst->u32CurCmdLen, 0xa0);
        v2 = 0;
        do
        {
            MVar4 = (*pstCmdQInf->MHAL_CMDQ_CheckBufAvailable)(pstCmdQInf,pstInst->u32CurCmdLen + 10);
            if (MVar4 != 0)
            {
                (*pstCmdQInf->MHAL_CMDQ_WriteRegX32CmdqMulti) (pstCmdQInf,(MHAL_CMDQ_MultiCmdBuf_t *)pstInst->pu32CmdBuf, (MS_U16)pstInst->u32CurCmdLen);
                goto LAB_60001816;
            }
            (*pstCmdQInf->MHAL_CMDQ_ReadStatusCmdq)(pstCmdQInf,&u32CmdQState);
            if ((u32CmdQState & 0x300) != 0)
            {
                DBG_ERR(1704, "CmdQ Status [%x] Error!\n", u32CmdQState);
                (*pstCmdQInf->MHAL_CMDQ_CmdqResetEngine)(pstCmdQInf);
            }
            iVar6 = v2 + 1;
            DBG_ERR(1708, "CmdQ Busy! RetryCnt [%d]\n", v2);
            CamOsUsSleep(2000);
            v2 = iVar6;
        } while (iVar6 != 1000);
        DBG_ERR(1714, "CmdQ Busy! [%d]ms Time Out!\n", 2000);
        uVar2 = 0xf;
    }
    return uVar2;
}

MI_S32 DRV_LDC_LdcWaitEvent(DRV_LDC_INST_HANDLE pInstHandle, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    MI_S32 MVar2;
    MS_S32 v2;
    MHAL_CMDQ_EventId_e MVar3;
    LdcInst_t *pstInst = (void *)pInstHandle;

    if ((pstInst == NULL) || (pstCmdQInf == NULL))
    {
        DBG_ERR(1908, "NULL Pointer\n");
        MVar2 = 6;
    }
    else
    {
        (*pstCmdQInf->MHAL_CMDQ_WriteRegX32CmdqMask) (pstCmdQInf,0x1b286a,(u32)(u16)pstInst->iInstIdx,0xffff);
        if (pstInst->pstDevice->u8DevId == 0)
        {
            MVar3 = E_MHAL_CMDQEVE_LDC_FEYE_TRIG0;
        }
        else
            MVar3 = E_MHAL_CMDQEVE_LDC_FEYE_TRIG1;
        v2 = (*pstCmdQInf->MHAL_CMDQ_CmdqAddWaitEventCmd)(pstCmdQInf,MVar3);
        if (v2 < 0)
            DBG_ERR(1953, "MHAL_CMDQ_CmdqAddWaitEventCmd Fail [%d]\n", v2);
        (*pstCmdQInf->MHAL_CMDQ_WriteRegX32CmdqMask)(pstCmdQInf,0x1b284e,0xffff,0xffff);
        (*pstCmdQInf->MHAL_CMDQ_WriteRegX32CmdqMask)(pstCmdQInf,0x1b2850,0xffff,0xffff);
        (*pstCmdQInf->MHAL_CMDQ_WriteRegX32CmdqMask)(pstCmdQInf,0x1b284e,0xfffe,0xffff);
        MVar2 = 0;
    }
    return MVar2;
}

MI_S32 DRV_LDC_IsrProc(DRV_LDC_DEV_HANDLE pDevHandle)
{
    MI_U32 MVar1;

    if (pDevHandle != (DRV_LDC_DEV_HANDLE)0x0)
    {
        MVar1 = _DRV_LDC_DeviceIsrFunction(pDevHandle);
        return MVar1;
    }
    return 7;
}

MI_S32 DRV_LDC_Reset(DRV_LDC_DEV_HANDLE pDevHandle)
{
    MI_U32 MVar1;

    MVar1 = _DRV_LDC_InstanceResetEngine(pDevHandle);
    if (MVar1 != 0)
        DBG_ERR(2071, "Reset Fail\n");
    return MVar1;
}

MI_S32 DRV_LDC_EnableClock(DRV_LDC_DEV_HANDLE pDevHandle)
{
    int iVar2;
    MI_S32 MVar3;

    if (pDevHandle == (DRV_LDC_DEV_HANDLE)0x0)
    {
        MVar3 = 7;
        DBG_ERR(2088, "NULL Pointer\n");
    }
    else
    {
        CamOsMutexLock((void *)((int)pDevHandle + 0x10));
        *(u32 *)((int)pDevHandle + 0x54) = 2;
        iVar2 = sstar_clk_prepare_enable(*(void **)((int)pDevHandle + 8));
        MVar3 = 0;
        if (iVar2 != 0)
        {
            MVar3 = 3;
            DBG_ERR(2099, "enable clock fail \n");
        }
        CamOsMutexUnlock((void *)((int)pDevHandle + 0x10));
    }
    return MVar3;
}

MI_S32 DRV_LDC_DisableClock(DRV_LDC_DEV_HANDLE pDevHandle)
{
    MI_S32 MVar2;

    if (pDevHandle == (DRV_LDC_DEV_HANDLE)0x0)
    {
        DBG_ERR(2117, "NULL Pointer\n");
        MVar2 = 7;
    }
    else
    {
        CamOsMutexLock((void *)((int)pDevHandle + 0x10));
        *(u32 *)((int)pDevHandle + 0x54) = 2;
        sstar_clk_disable_unprepare(*(void **)((int)pDevHandle + 8));
        CamOsMutexUnlock((void *)((int)pDevHandle + 0x10));
        MVar2 = 0;
    }
    return MVar2;
}
