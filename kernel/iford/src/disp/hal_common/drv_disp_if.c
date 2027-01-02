#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "iford/hal_disp_chip.h"
#include "hal_disp_st.h"
#include "hal_disp_irq.h"
#include "iford/hal_disp_color.h"
#include "iford/hal_disp.h"
#include "iford/hal_disp_picture.h"
#include "drv_disp_ctx.h"
#include "drv_disp_if.h"
#include "hal_disp_if.h"
#include "drv_disp_irq.h"
#include "drv_disp_os.h"

#define HAL_DISP_DEVICE_ID(x) ((x) ? HAL_DISP_DEVICE_MAX : 0)

#define DRV_DISP_IF_CLK_NUM 3
#define DISP_DBG_LEVEL_DRV          0x00000001

static MI_U8 _DRV_DISP_IF_SetClkOn(void *pCtx);
static MI_U8 _DRV_DISP_IF_SetClkOff(void *pCtx);

typedef struct
{
    MI_U8 bValid;
    MI_DISP_OutputTiming_e enDevTimingType;
    HAL_DISP_ST_DeviceTimingConfig_t stDevTiming;
} DRV_DISP_IF_TimingData_t;

typedef struct
{
    MI_U32 u32DataSize;
    DRV_DISP_IF_TimingData_t *pstData;
} DRV_DISP_IF_TimingConfig_t;


DRV_DISP_IF_TimingConfig_t g_stDispDevTimingCfg;


MI_U32 g_u32DispDbgLevel;

static HAL_DISP_ST_DeviceTimingConfig_t *_DRV_DISP_IF_GetTimingFromTbl(MI_DISP_OutputTiming_e eOutputTiming)
{
    MI_U32 i;
    HAL_DISP_ST_DeviceTimingConfig_t *pstHalDeviceTimingCfg = NULL;
    DRV_DISP_IF_TimingData_t *pstTimingData = g_stDispDevTimingCfg.pstData;

    for (i = 0; i < g_stDispDevTimingCfg.u32DataSize; i++)
    {
        if (pstTimingData[i].bValid && pstTimingData[i].enDevTimingType == eOutputTiming)
        {
            pstHalDeviceTimingCfg = &pstTimingData[i].stDevTiming;
            break;
        }
    }
    return pstHalDeviceTimingCfg;
}

static MI_U8 _DRV_DISP_IF_TransDeviceOutpuTimingInfoToHal(MI_DISP_IMPL_MhalDeviceTimingInfo_t *pstDeviceTimingInfo, HAL_DISP_ST_DeviceTimingInfo_t *pstHalDevTimingInfo)
{
    MI_DISP_OutputTiming_e eOutputTiming;
    u32 uVar1;
    HAL_DISP_ST_DeviceTimingConfig_t *p1;
    u32 uVar2;
    MI_DISP_SyncInfo_t *pMVar3;
    u16 uVar4;
    u16 uVar5;
    u32 b;

    eOutputTiming = pstDeviceTimingInfo->eTimeType;
    pstHalDevTimingInfo->eTimeType = eOutputTiming;
    if ((eOutputTiming == E_MI_DISP_OUTPUT_USER) && (pstDeviceTimingInfo->pstSyncInfo != NULL))
    {
        CamOsMemset(&pstHalDevTimingInfo->stDeviceTimingCfg,0,0x30);
        pstHalDevTimingInfo->stDeviceTimingCfg.u16HsyncWidth = pstDeviceTimingInfo->pstSyncInfo->u16Hpw;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16HsyncBackPorch = pstDeviceTimingInfo->pstSyncInfo->u16Hbb;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Hactive = pstDeviceTimingInfo->pstSyncInfo->u16Hact;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Hstart = pstDeviceTimingInfo->pstSyncInfo->u16HStart ;
        pMVar3 = pstDeviceTimingInfo->pstSyncInfo;
        uVar4 = pMVar3->u16Hpw + pMVar3->u16Hbb + pMVar3->u16Hfb + pMVar3->u16Hact;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Htotal = uVar4;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16VsyncWidth = pstDeviceTimingInfo->pstSyncInfo->u16Vpw;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16VsyncBackPorch = pstDeviceTimingInfo->pstSyncInfo->u16Vbb;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Vactive = pstDeviceTimingInfo->pstSyncInfo->u16Vact;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Vstart = pstDeviceTimingInfo->pstSyncInfo->u16VStart ;
        pMVar3 = pstDeviceTimingInfo->pstSyncInfo;
        uVar5 = pMVar3->u16Vpw + pMVar3->u16Vbb + pMVar3->u16Vfb + pMVar3->u16Vact;
        b = (u32)uVar5;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Vtotal = uVar5;
        uVar2 = pstDeviceTimingInfo->pstSyncInfo->u32FrameRate;
        pstHalDevTimingInfo->stDeviceTimingCfg.u16Fps = (MI_U16)uVar2;
        uVar2 = uVar2 & 0xffff;
        pstHalDevTimingInfo->stDeviceTimingCfg.u32Dclk = uVar2 * b * uVar4;
        uVar2 = ((u32)(1000000) / (u32)(uVar2));
        uVar1 = ((u32)(uVar2 * pstDeviceTimingInfo->pstSyncInfo->u16Vpw) / (u32)(b));
        pstHalDevTimingInfo->stDeviceTimingCfg.u32VSyncPeriod = uVar1;
        uVar1 = ((u32)(uVar2 * pstDeviceTimingInfo->pstSyncInfo->u16Vbb) / (u32)(b));
        pstHalDevTimingInfo->stDeviceTimingCfg.u32VBackPorchPeriod = uVar1;
        uVar1 = ((u32)(uVar2 * pstDeviceTimingInfo->pstSyncInfo->u16Vact) / (u32)(b));
        pstHalDevTimingInfo->stDeviceTimingCfg.u32VActivePeriod = uVar1;
        uVar2 = ((u32)(uVar2 * pstDeviceTimingInfo->pstSyncInfo->u16Vfb) / (u32)(b));
        pstHalDevTimingInfo->stDeviceTimingCfg.u32VFrontPorchPeriod = uVar2;
    }
    else
    {
        p1 = _DRV_DISP_IF_GetTimingFromTbl(eOutputTiming);
        if (p1 == NULL)
            return 0;
        CamOsMemcpy(&pstHalDevTimingInfo->stDeviceTimingCfg,p1,0x30);
    }
    return 1;
}

static void _DRV_DISP_IF_TransDeviceCvbsParamToHal(MI_DISP_CvbsParam_t *pstCvbsParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc,pstCvbsParam,0x14);
    pstHalDevParam->bEnable = 1;
    pstHalDevParam->u32Sharpness = pstCvbsParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceVgaParamToHal(MI_DISP_VgaParam_t *pstVgaParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc,pstVgaParam,0x14);
    pstHalDevParam->bEnable = 1;
    pstHalDevParam->u32Gain = pstVgaParam->u32Gain;
    pstHalDevParam->u32Sharpness = pstVgaParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceHdmiParamToHal(MI_DISP_HdmiParam_t *pstHdmiParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc,pstHdmiParam,0x14);
    pstHalDevParam->bEnable = 1;
    pstHalDevParam->u32Sharpness = pstHdmiParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceLcdParamToHal(MI_DISP_LcdParam_t *pstLcdParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(&pstHalDevParam->stCsc,pstLcdParam,0x14);
    pstHalDevParam->bEnable = 1;
    pstHalDevParam->u32Sharpness = pstLcdParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceHdmiParamToMI(MI_DISP_HdmiParam_t *pstHdmiParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(pstHdmiParam,&pstHalDevParam->stCsc,0x14);
    pstHdmiParam->u32Sharpness = pstHalDevParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceCvbsParamToMI(MI_DISP_CvbsParam_t *pstCvbsParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(pstCvbsParam,&pstHalDevParam->stCsc,0x14);
    pstCvbsParam->u32Sharpness = pstHalDevParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceVgaParamToMI(MI_DISP_VgaParam_t *pstVgaParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(pstVgaParam,&pstHalDevParam->stCsc,0x14);
    pstVgaParam->u32Gain = pstHalDevParam->u32Gain;
    pstVgaParam->u32Sharpness = pstHalDevParam->u32Sharpness;
}

static void _DRV_DISP_IF_TransDeviceLcdParamToMI(MI_DISP_LcdParam_t *pstLcdParam, HAL_DISP_ST_DeviceParam_t *pstHalDevParam)
{
    CamOsMemcpy(pstLcdParam,&pstHalDevParam->stCsc,0x14);
    pstLcdParam->u32Sharpness = pstHalDevParam->u32Sharpness;
}

static MI_U8 _DRV_DISP_IF_SetClkOn(void *pCtx)
{
    u8 uVar1;
    MI_U8 MVar2;
    MI_U32 *pu32ClkRate;
    MI_U8 *pbEn;
    MI_U32 *pu32ClkRate_00;
    MI_U8 *pbEn_00;
    MI_U8 MVar3;

    pu32ClkRate = CamOsMemAlloc(0xc);
    pbEn = CamOsMemAlloc(3);
    pu32ClkRate_00 = CamOsMemAlloc(0xc);
    pbEn_00 = CamOsMemAlloc(3);
    if (pu32ClkRate == NULL)
    {
        MVar3 = 0;
    }
    else
    {
        if (pbEn == NULL)
        {
            MVar3 = 0;
        }
        else if (pu32ClkRate_00 == NULL)
        {
            MVar3 = 0;
        }
        else if (pbEn_00 == NULL)
        {
            MVar3 = 0;
        }
        else
        {
            MVar3 = 1;
            *pbEn = 1;
            *pu32ClkRate = 0;
            pbEn[1] = 1;
            pu32ClkRate[1] = 2;
            pbEn[2] = 1;
            pu32ClkRate[2] = 0x8d9ee20;
            DRV_DISP_IF_GetClk(pCtx,pbEn_00,pu32ClkRate_00,3);
            uVar1 = DRV_DISP_OS_SetClkOn(pbEn_00,pu32ClkRate,3);
            if (uVar1 == 0)
            {
                MVar2 = DRV_DISP_IF_SetClk(pCtx,pbEn,pu32ClkRate,3);
                MVar3 = 0;
                if (MVar2 != 0)
                    MVar3 = 1;
            }
        }
        CamOsMemRelease(pu32ClkRate);
    }
    if (pu32ClkRate_00 != NULL)
        CamOsMemRelease(pu32ClkRate_00);
    if (pbEn != NULL)
        CamOsMemRelease(pbEn);
    if (pbEn_00 != NULL)
        CamOsMemRelease(pbEn_00);
    return MVar3;
}

static MI_U8 _DRV_DISP_IF_SetClkOff(void *pCtx)
{
    u8 uVar1;
    MI_U8 MVar2;
    MI_U32 *pu32ClkRate;
    MI_U8 *pbEn;
    MI_U32 *pu32ClkRate_00;
    MI_U8 *pbEn_00;
    MI_U8 MVar3;

    pu32ClkRate = CamOsMemAlloc(0xc);
    pbEn = CamOsMemAlloc(3);
    pu32ClkRate_00 = CamOsMemAlloc(0xc);
    pbEn_00 = CamOsMemAlloc(3);
    if (pu32ClkRate == NULL)
    {
        MVar3 = 0;
    }
    else
    {
        if (pbEn == NULL)
        {
            MVar3 = 0;
        }
        else if (pu32ClkRate_00 == NULL)
        {
            MVar3 = 0;
        }
        else if (pbEn_00 == NULL)
        {
            MVar3 = 0;
        }
        else
        {
            *pbEn = 0;
            *pu32ClkRate = 0;
            pbEn[1] = 0;
            pu32ClkRate[1] = 0;
            pbEn[2] = 0;
            pu32ClkRate[2] = 0x8d9ee20;
            DRV_DISP_IF_GetClk(pCtx,pbEn_00,pu32ClkRate_00,3);
            uVar1 = DRV_DISP_OS_SetClkOff(pbEn_00,pu32ClkRate,3);
            if (uVar1 == 0)
            {
                MVar2 = DRV_DISP_IF_SetClk(pCtx,pbEn,pu32ClkRate,3);
                MVar3 = 0;
                if (MVar2 != 0)
                    MVar3 = 1;
            }
            else
                MVar3 = 1;
        }
        CamOsMemRelease(pu32ClkRate);
    }
    if (pu32ClkRate_00 != NULL)
        CamOsMemRelease(pu32ClkRate_00);
    if (pbEn != NULL)
        CamOsMemRelease(pbEn);
    if (pbEn_00 != NULL)
        CamOsMemRelease(pbEn_00);
    return MVar3;
}

static MI_U8 _DRV_DISP_IF_Presuspend(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;

    DRV_DISP_DEBUG_Str(pstDispCtxCfg,0);
    pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
    pstDispCtxCfg->u32ContainIdx = 0;
    if ((pstDispCtxCfg->pstCtxContain->bInputPortContainUsed[0] != 0) && (pstDispCtxCfg->pstCtxContain->pstInputPortContain[0]->bEnInPort != 0))
        DRV_DISP_IF_InputPortEnable(pstDispCtxCfg,0);
    pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    pstDispCtxCfg->u32ContainIdx = 0;
    if ((pstDispCtxCfg->pstCtxContain->bDevContainUsed[0] != 0) && (pstDispCtxCfg->pstCtxContain->pstDevContain[0]->bEnable != 0))
    {
        stRegFlipCfg.pCmdqInf = NULL;
        stRegFlipCfg.bEnable = 1;
        DRV_DISP_IF_SetRegFlipConfig(pstDispCtxCfg,&stRegFlipCfg);
    }
    return 1;
}

static MI_U8 _DRV_DISP_IF_ExecuteQueryWithoutCtx(HAL_DISP_ST_QueryConfig_t *pstQueryCfg)
{
    MI_U8 MVar1;
    MI_U8 MVar2;
    HAL_DISP_ST_QueryRet_e HVar3;
    void (*p_Var4)(void *, void *);
    DRV_DISP_CTX_Config_t stFakeDispCtxCfg;

    CamOsMemset(&stFakeDispCtxCfg,0,0x14);
    MVar1 = HAL_DISP_IF_Query(&stFakeDispCtxCfg,pstQueryCfg);
    MVar2 = 0;
    if (MVar1 != 0)
    {
        HVar3 = pstQueryCfg->stOutCfg.enQueryRet;
        if ((HVar3 == E_HAL_DISP_ST_QUERY_RET_OK) || (HVar3 == E_HAL_DISP_ST_QUERY_RET_NONEED))
        {
            p_Var4 = pstQueryCfg->stOutCfg.pSetFunc;
            if (p_Var4 != NULL)
                (*p_Var4)(&stFakeDispCtxCfg,pstQueryCfg->stInCfg.pInCfg);
            MVar2 = 1;
        }
        else
            MVar2 = 0;
    }
    return MVar2;
}

static MI_U8 _DRV_DISP_IF_ExecuteQuery(void *pCtx, HAL_DISP_ST_QueryConfig_t *pstQueryCfg)
{
    MI_U8 bRet = 1;

    if (HAL_DISP_IF_Query(pCtx, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_ST_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_DISP_ST_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else
        {
            bRet = 0;
            if (pstQueryCfg->stOutCfg.enQueryRet != E_HAL_DISP_ST_QUERY_RET_IMPLICIT_ERR)
            {
            }
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_GetClk(void *pDevCtx, MI_U8 *pbEn, MI_U32 *pu32ClkRate, MI_U32 u32ClkNum)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkConfig_t stHalClkCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    CamOsMemset(&stHalClkCfg, 0, sizeof(HAL_DISP_ST_ClkConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkCfg;
    stHalClkCfg.u32Num = u32ClkNum;
    if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
    {
        if (stHalClkCfg.u32Num == u32ClkNum)
        {
            CamOsMemcpy(pu32ClkRate, stHalClkCfg.u32Rate, sizeof(stHalClkCfg.u32Rate));
            CamOsMemcpy(pbEn, stHalClkCfg.bEn, sizeof(stHalClkCfg.bEn));
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetClk(void *pDevCtx, MI_U8 *pbEn, MI_U32 *pu32ClkRate, MI_U32 u32ClkNum)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkConfig_t stHalClkCfg;

    if (u32ClkNum * sizeof(MI_U32) != sizeof(stHalClkCfg.u32Rate) || u32ClkNum * sizeof(MI_U8) != sizeof(stHalClkCfg.bEn))
    {
        bRet = 0;
    }
    else
    {
        HAL_DISP_IF_Init();
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkConfig_t);
        stQueryCfg.stInCfg.pInCfg = &stHalClkCfg;
        stHalClkCfg.u32Num = u32ClkNum;
        CamOsMemcpy(stHalClkCfg.u32Rate, pu32ClkRate, sizeof(stHalClkCfg.u32Rate));
        CamOsMemcpy(stHalClkCfg.bEn, pbEn, sizeof(stHalClkCfg.bEn));
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_InitPanelConfig(MI_DISP_IMPL_MhalPanelConfig_t *pstPanelConfig, MI_U8 u8Size)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    DRV_DISP_IF_TimingData_t *pDVar5;
    MI_U16 MVar6;
    u32 uVar7;
    MI_DISP_OutputTiming_e MVar8;
    u32 uVar9;
    u32 uVar10;
    u32 b;
    u32 uVar11;
    u64 uVar12;

    uVar7 = (u32)u8Size;
    if (uVar7 < 0x3c)
    {
        if (g_stDispDevTimingCfg.pstData != NULL)
        {
            CamOsMemRelease(g_stDispDevTimingCfg.pstData);
            g_stDispDevTimingCfg.u32DataSize = 0;
            g_stDispDevTimingCfg.pstData = NULL;
        }
        g_stDispDevTimingCfg.pstData = CamOsMemAlloc(uVar7 * 0x38);
        g_stDispDevTimingCfg.u32DataSize = uVar7;
        if (g_stDispDevTimingCfg.pstData != NULL)
        {
            for (uVar11 = 0; pDVar5 = g_stDispDevTimingCfg.pstData, (uVar11 & 0xff) < uVar7; uVar11 = uVar11 + 1)
            {
                if (pstPanelConfig->bValid != 0)
                {
                    g_stDispDevTimingCfg.pstData[uVar11].bValid = pstPanelConfig->bValid;
                    MVar8 = pstPanelConfig->stPnlUniParamCfg.eDisplayTiming;
                    pDVar5[uVar11].enDevTimingType = MVar8;
                    pDVar5[uVar11].stDevTiming.u16HsyncWidth = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16HSyncWidth;
                    pDVar5[uVar11].stDevTiming.u16HsyncBackPorch = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16HSyncBackPorch;
                    pDVar5[uVar11].stDevTiming.u16Hstart = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16HStart;
                    pDVar5[uVar11].stDevTiming.u16Hactive = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16HActive;
                    pDVar5[uVar11].stDevTiming.u16Htotal = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16HTotal;
                    uVar1 = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16VSyncWidth;
                    pDVar5[uVar11].stDevTiming.u16VsyncWidth = uVar1;
                    uVar2 = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16VSyncBackPorch;
                    pDVar5[uVar11].stDevTiming.u16VsyncBackPorch = uVar2;
                    pDVar5[uVar11].stDevTiming.u16Vstart = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16VStart;
                    uVar3 = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16VActive;
                    pDVar5[uVar11].stDevTiming.u16Vactive = uVar3;
                    uVar4 = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16VTotal;
                    b = (u32)uVar4;
                    pDVar5[uVar11].stDevTiming.u16Vtotal = uVar4;
                    uVar9 = pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u32Dclk;
                    pDVar5[uVar11].stDevTiming.u32Dclk = uVar9;
                    uVar10 = (u32)pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16HTotal * (u32)pstPanelConfig->stPnlUniParamCfg.stTgnTimingInfo.u16VTotal;
                    if (uVar10 != 0)
                    {
                        if (MVar8 == E_MI_DISP_OUTPUT_USER)
                        {
                            if (uVar9 < uVar10 / 100)
                                uVar9 = uVar9 * 1000000;
                            uVar12 = (((u64)((u32)(uVar9) % (u32)(uVar10)) << 32) | ((u32)(uVar9) / (u32)(uVar10)));
                            MVar6 = (MI_U16)uVar12;
                            if (uVar10 >> 1 < (u32)(uVar12 >> 0x20))
                            {
                                uVar9 = ((u32)((uVar10 - 1) + uVar9) / (u32)(uVar10));
                                MVar6 = (MI_U16)uVar9;
                            }
                            pDVar5[uVar11].stDevTiming.u16Fps = MVar6;
                        }
                        else
                        {
                            pDVar5[uVar11].stDevTiming.u32Dclk = uVar10;
                            pDVar5[uVar11].stDevTiming.u16Fps = 1;
                        }
                        uVar4 = pDVar5[uVar11].stDevTiming.u16Fps;
                        pDVar5[uVar11].stDevTiming.u16SscSpan = pstPanelConfig->stPnlUniParamCfg.stTgnSscInfo.u16SpreadSpectrumSpan;
                        pDVar5[uVar11].stDevTiming.u16SscStep = pstPanelConfig->stPnlUniParamCfg.stTgnSscInfo.u16SpreadSpectrumStep;
                        uVar9 = ((u32)(1000000) / (u32)((u32)uVar4));
                        uVar10 = ((u32)(uVar1 * uVar9) / (u32)(b));
                        pDVar5[uVar11].stDevTiming.u32VSyncPeriod = uVar10;
                        uVar10 = ((u32)(uVar9 * uVar2) / (u32)(b));
                        pDVar5[uVar11].stDevTiming.u32VBackPorchPeriod = uVar10;
                        uVar10 = ((u32)(uVar9 * uVar3) / (u32)(b));
                        pDVar5[uVar11].stDevTiming.u32VActivePeriod = uVar10;
                        uVar9 = ((u32)(uVar9 * ((((b - uVar1) - (u32)uVar2) - (u32)uVar3) & 0xffff)) / (u32)(b));
                        pDVar5[uVar11].stDevTiming.u32VFrontPorchPeriod = uVar9;
                    }
                }
                pstPanelConfig = pstPanelConfig + 1;
            }
            return 1;
        }
    }
    return 0;
}

MI_U8 DRV_DISP_IF_SetRegAccessConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegAccessConfig_t *pstRegAccessCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_REG_ACCESS;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRegAccessConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstRegAccessCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetRegFlipConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegFlipConfig_t *pstRegFlipCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_REG_FLIP;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstRegFlipCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_SetRegWaitDoneConfig(void *pDevCtx, MI_DISP_IMPL_MhalRegWaitDoneConfig_t *pstRegWaitDoneCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_REG_WAITDONE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRegWaitDoneConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstRegWaitDoneCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetCmdqInterfaceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalCmdqInfConfig_t *pstCmdqInfCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_CmdqInfConfig_t stHalCmdqIfCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CMDQINF;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_CmdqInfConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalCmdqIfCfg;
    stHalCmdqIfCfg.pCmdqInf = pstCmdqInfCfg->pCmdqInf;
    stHalCmdqIfCfg.u32DevId = u32DevId;
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, MI_U32 u32DeviceId, void **pDevCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    pstDispCtx = NULL;
    DRV_DISP_CTX_Init();
    stCtxAllocCfg.stMemAllcCfg.alloc = pstAlloc->alloc;
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_DEVICE;
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.stMemAllcCfg.free = pstAlloc->free;
    stCtxAllocCfg.u32DevId = u32DeviceId;
    MVar1 = DRV_DISP_CTX_Allocate(&stCtxAllocCfg,&pstDispCtx);
    if (MVar1 == 0)
    {
        *pDevCtx = NULL;
    }
    else
    {
        *pDevCtx = pstDispCtx;
        MVar1 = _DRV_DISP_IF_SetClkOn(pstDispCtx);
        if (MVar1 != 0)
        {
            CamOsMemset(&stQueryCfg,0,0x14);
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_INIT;
            stQueryCfg.stInCfg.pInCfg = NULL;
            stQueryCfg.stInCfg.u32CfgSize = 0;
            MVar1 = _DRV_DISP_IF_ExecuteQuery(pstDispCtx,&stQueryCfg);
            if ((MVar1 != 0) && (MVar1 = DRV_DISP_CTX_SetCurCtx(pstDispCtx,pstDispCtx->u32ContainIdx), MVar1 != 0))
            {
                DRV_DISP_IRQ_CreateInternalIsr(pstDispCtx);
                return 1;
            }
        }
    }
    return 0;
}

MI_U8 DRV_DISP_IF_DeviceDestroyInstance(void *pDevCtx)
{
    MI_U8 MVar1;
    MI_BOOL bVar2;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    MVar1 = DRV_DISP_CTX_SetCurCtx(pDevCtx,*(MI_U32 *)((int)pDevCtx + 4));
    if (MVar1 == 0)
        return 0;
    MVar1 = DRV_DISP_IRQ_DestroyInternalIsr(pDevCtx);
    if (MVar1 == 0)
        return 1;
    MVar1 = DRV_DISP_CTX_IsLastDeviceCtx(pDevCtx);
    if (MVar1 != 0)
    {
        CamOsMemset(&stQueryCfg,0,0x14);
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_DEINIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        MVar1 = _DRV_DISP_IF_ExecuteQuery(pDevCtx,&stQueryCfg);
        if (MVar1 != 0)
        {
            MVar1 = _DRV_DISP_IF_SetClkOff(pDevCtx);
            bVar2 = MVar1 != 0;
            goto LAB_0001d454;
        }
    }
    bVar2 = 1;
LAB_0001d454:
    MVar1 = DRV_DISP_CTX_Free(pDevCtx);
    if (MVar1 == 0)
        bVar2 = 0;
    MVar1 = DRV_DISP_CTX_IsAllFree();
    if (MVar1 != 0)
        DRV_DISP_CTX_DeInit();
    return bVar2;
}

MI_U8 DRV_DISP_IF_DeviceEnable(void *pDevCtx, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_ENABLE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
        stQueryCfg.stInCfg.pInCfg = &bEnable;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetBackGroundColor(void *pDevCtx, MI_U32 u32BgColor)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U32);
        stQueryCfg.stInCfg.pInCfg = &u32BgColor;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceAddOutInterface(void *pDevCtx, MI_U32 u32Interface)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U32);
        stQueryCfg.stInCfg.pInCfg = &u32Interface;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetOutputTiming(void *pDevCtx, MI_U32 u32Interface, MI_DISP_IMPL_MhalDeviceTimingInfo_t *pstTimingInfo)
{
    MI_U8 MVar1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceTimingInfo_t stHalTimingIfo;

    MVar1 = DRV_DISP_CTX_SetCurCtx(pDevCtx,*(MI_U32 *)((int)pDevCtx + 4));
    if (MVar1 != 0)
    {
        CamOsMemset(&stQueryCfg,0,0x14);
        stQueryCfg.stInCfg.pInCfg = &stHalTimingIfo;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING;
        stQueryCfg.stInCfg.u32CfgSize = 0x34;
        MVar1 = _DRV_DISP_IF_TransDeviceOutpuTimingInfoToHal(pstTimingInfo,stQueryCfg.stInCfg.pInCfg);
        if (MVar1 != 0)
        {
            MVar1 = _DRV_DISP_IF_ExecuteQuery(pDevCtx,&stQueryCfg);
            return MVar1;
        }
    }
    return 0;
}

MI_U8 DRV_DISP_IF_DeviceSetColortemp(void *pDevCtx, MI_DISP_ColorTemperature_t *pstcolorTemp)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_ColorTemperature_t);
        stQueryCfg.stInCfg.pInCfg = pstcolorTemp;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetCvbsParam(void *pDevCtx, MI_DISP_CvbsParam_t *pstCvbsInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        _DRV_DISP_IF_TransDeviceCvbsParamToHal(pstCvbsInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetCvbsParam(void *pDevCtx, MI_DISP_CvbsParam_t *pstCvbsInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceCvbsParamToMI(pstCvbsInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetHdmiParam(void *pDevCtx, MI_DISP_HdmiParam_t *pstHdmiInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        _DRV_DISP_IF_TransDeviceHdmiParamToHal(pstHdmiInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetHdmiParam(void *pDevCtx, MI_DISP_HdmiParam_t *pstHdmiInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceHdmiParamToMI(pstHdmiInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetLcdParam(void *pDevCtx, MI_DISP_LcdParam_t *pstLcdInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        _DRV_DISP_IF_TransDeviceLcdParamToHal(pstLcdInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetLcdParam(void *pDevCtx, MI_DISP_LcdParam_t *pstLcdInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceLcdParamToMI(pstLcdInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetVgaParam(void *pDevCtx, MI_DISP_VgaParam_t *pstVgaInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        _DRV_DISP_IF_TransDeviceVgaParamToHal(pstVgaInfo, &stDeviceParam);
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetVgaParam(void *pDevCtx, MI_DISP_VgaParam_t *pstVgaInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceParam_t stDeviceParam;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        CamOsMemset(&stDeviceParam, 0, sizeof(HAL_DISP_ST_DeviceParam_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        stQueryCfg.stInCfg.pInCfg = &stDeviceParam;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            _DRV_DISP_IF_TransDeviceVgaParamToMI(pstVgaInfo, &stDeviceParam);
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetGammaParam(void *pDevCtx, MI_DISP_GammaParam_t *pstGammaInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_GAMMA_PARAM;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_GammaParam_t);
        stQueryCfg.stInCfg.pInCfg = pstGammaInfo;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceAttach(void *pSrcDevCtx, void *pDstDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pSrcDevCtx, ((DRV_DISP_CTX_Config_t *)pSrcDevCtx)->u32ContainIdx)
        && DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDstDevCtx, ((DRV_DISP_CTX_Config_t *)pDstDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_ATTACH;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(void *);
        stQueryCfg.stInCfg.pInCfg = pDstDevCtx;
        bRet = _DRV_DISP_IF_ExecuteQuery(pSrcDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceDetach(void *pSrcDevCtx, void *pDstDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pSrcDevCtx, ((DRV_DISP_CTX_Config_t *)pSrcDevCtx)->u32ContainIdx)
        && DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDstDevCtx, ((DRV_DISP_CTX_Config_t *)pDstDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_DETACH;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(void *);
        stQueryCfg.stInCfg.pInCfg = pDstDevCtx;
        bRet = _DRV_DISP_IF_ExecuteQuery(pSrcDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetTimeZone(void *pDevCtx, MI_DISP_IMPL_MhalTimeZone_t *pstTimeZone)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalTimeZone_t);
        stQueryCfg.stInCfg.pInCfg = pstTimeZone;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
        if (bRet == 0)
        {
            pstTimeZone->enType = E_MI_DISP_TIMEZONE_UNKONWN;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceSetTimeZoneConfig(void *pDevCtx, MI_DISP_IMPL_MhalTimeZoneConfig_t *pstTimeZoneCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalTimeZoneConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstTimeZoneCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MHAL_DISP_DisplayInfo_t);
    stQueryCfg.stInCfg.pInCfg = pstDisplayInfo;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    if (bRet == 0)
    {
        CamOsMemset(pstDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetInstance(MI_U32 u32DeviceId, void **pDevCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Config_t *pDVar2;
    DRV_DISP_CTX_Config_t *pstDispCtx;

    pstDispCtx = NULL;
    MVar1 = DRV_DISP_CTX_GetDeviceCurCtx(u32DeviceId,&pstDispCtx);
    pDVar2 = pstDispCtx;
    if (MVar1 == 0)
        pDVar2 = NULL;
    *(DRV_DISP_CTX_Config_t **)pDevCtx = pDVar2;
    return MVar1 != 0;
}

MI_U8 DRV_DISP_IF_DeviceSetPqConfig(void *pDevCtx, MI_DISP_IMPL_MhalPqConfig_t *pstPqCfg)
{
    MI_U8 MVar1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg,0,0x14);
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PQ_SET;
    stQueryCfg.stInCfg.u32CfgSize = 0xc;
    stQueryCfg.stInCfg.pInCfg = pstPqCfg;
    if ((pDevCtx == NULL) && ((pstPqCfg->u32PqFlags - 1 < 2 || (pstPqCfg->u32PqFlags - 4 < 2))) )
    {
        HAL_DISP_IF_Init();
        MVar1 = _DRV_DISP_IF_ExecuteQueryWithoutCtx(&stQueryCfg);
    }
    else
        MVar1 = _DRV_DISP_IF_ExecuteQuery(pDevCtx,&stQueryCfg);
    return MVar1;
}

MI_U8 DRV_DISP_IF_DeviceGetHwCount(MI_U32 *pu32Count)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_HwInfoConfig_t stHalHwInfoCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_HwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalHwInfoCfg;
    CamOsMemset(&stHalHwInfoCfg, 0, sizeof(HAL_DISP_ST_HwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_ST_HW_INFO_DEVICE;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetDeviceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceConfig_t *pstDevCfg)
{
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    MI_U8 bRet = 1;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INTERCFG_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDeviceConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDevCfg;
    stDispCtxCfg.u32ContainIdx = HAL_DISP_DEVICE_ID(u32DevId);
    stDispCtxCfg.enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    if (pstDevCfg->eType & 0x2000)
    {
        pstDevCfg->bCtx = 1;
    }
    if (pstDevCfg->bCtx)
    {
        DRV_DISP_IF_DeviceGetInstance(u32DevId, (void **)&pstDispCtx);
        stDispCtxCfg.pstCtxContain = pstDispCtx ? pstDispCtx->pstCtxContain : NULL;
    }
    else
    {
        stDispCtxCfg.pstCtxContain = NULL;
    }
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_GetDeviceConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceConfig_t *pstDevCfg)
{
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    MI_U8 bRet = 1;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stDispCtxCfg.u32ContainIdx = HAL_DISP_DEVICE_ID(u32DevId);
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INTERCFG_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDeviceConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDevCfg;
    stDispCtxCfg.enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.pstCtxContain = NULL;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetCapabilityConfig(MI_U32 u32DevId, MI_DISP_IMPL_MhalDeviceCapabilityConfig_t *pstDevCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DeviceCapabilityConfig_t stHalDevCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DeviceCapabilityConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalDevCapCfg;
    stHalDevCapCfg.u32DevId = HAL_DISP_DEVICE_ID(u32DevId);
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstDevCapCfg, &stHalDevCapCfg.stDevCapCfg, sizeof(MI_DISP_IMPL_MhalDeviceCapabilityConfig_t));
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DeviceGetInterfaceCapabilityConfig(MI_U32 u32Interface,
                                                     MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t *pstInterfaceCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_InterfaceCapabilityConfig_t stHalInterfaceCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_InterfaceCapabilityConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalInterfaceCapCfg;
    stHalInterfaceCapCfg.u32Interface = u32Interface;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstInterfaceCapCfg, &stHalInterfaceCapCfg.stInterfaceCapCfg,
                    sizeof(MI_DISP_IMPL_MhalInterfaceCapabilityConfig_t));
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, void **pVidLayerCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    pstDispCtx = NULL;
    DRV_DISP_CTX_Init();
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = (P_DISP_MEM_ALLOC)0x0;
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_VIDLAYER;
    stCtxAllocCfg.stMemAllcCfg.free = (P_DISP_MEM_FREE)0x0;
    stCtxAllocCfg.u32DevId = eVidLayerType;
    MVar1 = DRV_DISP_CTX_Allocate(&stCtxAllocCfg,&pstDispCtx);
    if (MVar1 == 0)
    {
        *pVidLayerCtx = NULL;
        MVar1 = 0;
    }
    else
    {
        *pVidLayerCtx = pstDispCtx;
        CamOsMemset(&stQueryCfg,0,0x14);
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        MVar1 = _DRV_DISP_IF_ExecuteQuery(pstDispCtx,&stQueryCfg);
    }
    return MVar1;
}

MI_U8 DRV_DISP_IF_VideoLayerDestoryInstance(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pVidLayerCtx;

    if (DRV_DISP_CTX_Free(pstDispCtx))
    {
        if (DRV_DISP_CTX_IsAllFree())
        {
            DRV_DISP_CTX_DeInit();
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerEnable(void *pVidLayerCtx, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
    stQueryCfg.stInCfg.pInCfg = &bEnable;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND;
    stQueryCfg.stInCfg.u32CfgSize = 0x4;
    stQueryCfg.stInCfg.pInCfg = pDevCtx;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND;
    stQueryCfg.stInCfg.u32CfgSize = 0x4;
    stQueryCfg.stInCfg.pInCfg = pDevCtx;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerSetAttr(void *pVidLayerCtx, MI_DISP_VideoLayerAttr_t *pstAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_VideoLayerAttr_t);
    stQueryCfg.stInCfg.pInCfg = pstAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerBufferFire(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerCheckBufferFired(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerSetCompress(void *pVidLayerCtx, MI_BOOL bCompress)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_BOOL);
    stQueryCfg.stInCfg.pInCfg = &bCompress;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerSetPriority(void *pVidLayerCtx, MI_U32 u32Priority)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U32);
    stQueryCfg.stInCfg.pInCfg = &u32Priority;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_VideoLayerGetCapabilityConfig(MI_DISP_IMPL_MhalVideoLayerType_e eVidLayerType, MI_DISP_IMPL_MhalVideoLayerCapabilityConfig_t *pstVidLayerCapCfg)
{
    MI_U8 MVar1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    HAL_DISP_ST_VideoLayerCapabilityConfig_t stHalVidLayerCapCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg,0,0x14);
    stQueryCfg.stInCfg.pInCfg = &stHalVidLayerCapCfg;
    stQueryCfg.stInCfg.u32CfgSize = 0x20;
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET;
    CamOsMemset(stQueryCfg.stInCfg.pInCfg,0,0x20);
    stHalVidLayerCapCfg.stVidLayerCapCfg.u8DevId = pstVidLayerCapCfg->u8DevId;
    stHalVidLayerCapCfg.eVidLayerType = eVidLayerType;
    MVar1 = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg,&stQueryCfg);
    if (MVar1 != 0)
        CamOsMemcpy(pstVidLayerCapCfg,&stHalVidLayerCapCfg.stVidLayerCapCfg,0x1c);
    return MVar1 != 0;
}

MI_U8 DRV_DISP_IF_InputPortCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, void *pVidLayerCtx, MI_U32 u32PortId, void **pCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    pstDispCtx = NULL;
    DRV_DISP_CTX_Init();
    stCtxAllocCfg.stMemAllcCfg.alloc = (P_DISP_MEM_ALLOC)0x0;
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
    stCtxAllocCfg.stMemAllcCfg.free = (P_DISP_MEM_FREE)0x0;
    stCtxAllocCfg.u32DevId = u32PortId;
    stCtxAllocCfg.pstBindCtx = pVidLayerCtx;
    MVar1 = DRV_DISP_CTX_Allocate(&stCtxAllocCfg,&pstDispCtx);
    if (MVar1 == 0)
    {
        *pCtx = NULL;
        MVar1 = 0;
    }
    else
    {
        *pCtx = pstDispCtx;
        CamOsMemset(&stQueryCfg,0,0x14);
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_INIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        MVar1 = _DRV_DISP_IF_ExecuteQuery(pstDispCtx,&stQueryCfg);
    }
    return MVar1;
}

MI_U8 DRV_DISP_IF_InputPortDestroyInstance(void *pInputPortCtx)
{
    return DRV_DISP_IF_VideoLayerDestoryInstance(pInputPortCtx);
}


MI_U8 DRV_DISP_IF_InputPortRotate(void *pInputPortCtx, MI_DISP_RotateConfig_t *pstRotateCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_RotateConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstRotateCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetCropAttr(void *pInputPortCtx, MI_DISP_VidWinRect_t *pstCropAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_CROP;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_VidWinRect_t);
    stQueryCfg.stInCfg.pInCfg = pstCropAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortFlip(void *pInputPortCtx, MI_DISP_IMPL_MhalVideoFrameData_t *pstVideoFrameData)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalVideoFrameData_t);
    stQueryCfg.stInCfg.pInCfg = pstVideoFrameData;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetRingBuffAttr(void *pInputPortCtx, MI_DISP_IMPL_MhalRingBufferAttr_t *pstRingBufAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalRingBufferAttr_t);
    stQueryCfg.stInCfg.pInCfg = pstRingBufAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortEnable(void *pInputPortCtx, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
    stQueryCfg.stInCfg.pInCfg = &bEnable;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetAttr(void *pInputPortCtx, MI_DISP_InputPortAttr_t *pstAttr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_InputPortAttr_t);
    stQueryCfg.stInCfg.pInCfg = pstAttr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortShow(void *pInputPortCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortHide(void *pInputPortCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortAttrBegin(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortAttrEnd(void *pVidLayerCtx)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_END;
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.pInCfg = NULL;
    bRet = _DRV_DISP_IF_ExecuteQuery(pVidLayerCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_InputPortSetImiAddr(void *pInputPortCtx, MI_DISP_IMPL_MhalVideoFrameData_t *pstImiAddr)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalVideoFrameData_t);
    stQueryCfg.stInCfg.pInCfg = pstImiAddr;
    bRet = _DRV_DISP_IF_ExecuteQuery(pInputPortCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_SetDbgLevel(void *p)
{
    g_u32DispDbgLevel = *(MI_U32 *)p;
    return 1;
}

MI_U8 DRV_DISP_IF_DmaCreateInstance(MI_DISP_IMPL_MhalMemAllocConfig_t *pstAlloc, MI_U32 u32DmaId, void **pDmaCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Config_t *pstDispCtx;
    DRV_DISP_CTX_AllocConfig_t stCtxAllocCfg;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    pstDispCtx = NULL;
    DRV_DISP_CTX_Init();
    stCtxAllocCfg.pstBindCtx = NULL;
    stCtxAllocCfg.stMemAllcCfg.alloc = (P_DISP_MEM_ALLOC)0x0;
    stCtxAllocCfg.enType = E_DRV_DISP_CTX_TYPE_DMA;
    stCtxAllocCfg.stMemAllcCfg.free = (P_DISP_MEM_FREE)0x0;
    stCtxAllocCfg.u32DevId = u32DmaId;
    MVar1 = DRV_DISP_CTX_Allocate(&stCtxAllocCfg,&pstDispCtx);
    if (MVar1 == 0)
    {
        *pDmaCtx = NULL;
        MVar1 = 0;
    }
    else
    {
        *pDmaCtx = pstDispCtx;
        CamOsMemset(&stQueryCfg,0,0x14);
        stQueryCfg.stInCfg.u32CfgSize = 0;
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_INIT;
        stQueryCfg.stInCfg.pInCfg = NULL;
        MVar1 = _DRV_DISP_IF_ExecuteQuery(pstDispCtx,&stQueryCfg);
    }
    return MVar1;
}

MI_U8 DRV_DISP_IF_DmaDestoryInstance(void *pDmaCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDmaCtx;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.u32CfgSize = 0;
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_DEINIT;
    stQueryCfg.stInCfg.pInCfg = NULL;
    if (_DRV_DISP_IF_ExecuteQuery(pstDispCtx, &stQueryCfg))
    {
        if (DRV_DISP_CTX_Free(pstDispCtx))
        {
            if (DRV_DISP_CTX_IsAllFree())
            {
                DRV_DISP_CTX_DeInit();
            }
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaBind(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBindConfig_t *pstDmaBindCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_BIND;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaBindConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDmaBindCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaUnBind(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBindConfig_t *pstDmaBindCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_UNBIND;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaBindConfig_t);
    stQueryCfg.stInCfg.pInCfg = pstDmaBindCfg;
    bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaSetAttr(void *pDmaCtx, MI_DISP_IMPL_MhalDmaAttrConfig_t *pstDmaAttrCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDmaCtx, ((DRV_DISP_CTX_Config_t *)pDmaCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_ATTR;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaAttrConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstDmaAttrCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaSetBufferAttr(void *pDmaCtx, MI_DISP_IMPL_MhalDmaBufferAttrConfig_t *pstDmaBufferAttrCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDmaCtx, ((DRV_DISP_CTX_Config_t *)pDmaCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_BUFFERATTR;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalDmaBufferAttrConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstDmaBufferAttrCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDmaCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaGetHwCount(MI_U32 *pu32Count)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_HwInfoConfig_t stHalHwInfoCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_HW_INFO;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_HwInfoConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalHwInfoCfg;
    CamOsMemset(&stHalHwInfoCfg, 0, sizeof(HAL_DISP_ST_HwInfoConfig_t));
    stHalHwInfoCfg.eType = E_HAL_DISP_ST_HW_INFO_DMA;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        *pu32Count = stHalHwInfoCfg.u32Count;
        bRet = 1;
    }
    else
    {
        *pu32Count = 0;
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_DmaGetCapabilityConfig(MI_U32 u32DmaId, MI_DISP_IMPL_MhalDmaCapabiliytConfig_t *pstDmaCapCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DmaCapabilitytConfig_t stHalDmaCapCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DmaCapabilitytConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalDmaCapCfg;
    CamOsMemset(&stHalDmaCapCfg, 0, sizeof(HAL_DISP_ST_DmaCapabilitytConfig_t));
    stHalDmaCapCfg.u32DmaId = u32DmaId;
    if (_DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg))
    {
        CamOsMemcpy(pstDmaCapCfg, &stHalDmaCapCfg.stDmaCapCfg, sizeof(MI_DISP_IMPL_MhalDmaCapabiliytConfig_t));
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_ClkOn(void)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkInitConfig_t stHalClkInitCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_INIT;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkInitConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkInitCfg;
    stHalClkInitCfg.bEn = 1;
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_ClkOff(void)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_ClkInitConfig_t stHalClkInitCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_CLK_INIT;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_ClkInitConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stHalClkInitCfg;
    stHalClkInitCfg.bEn = 0;
    bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
    return bRet;
}

MI_U8 DRV_DISP_IF_Suspend(MI_DISP_IMPL_MhalPreSuspendConfig_t *pCfg)
{
    MI_U8 MVar1;
    MI_U8 MVar2;
    MI_DISP_IMPL_MhalPreSuspendType_e MVar3;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg,0,0x14);
    CamOsMemset(&stDispCtxCfg,0,0x14);
    MVar3 = pCfg->enPreSuspendType;
    stDispCtxCfg.pstCtxContain = g_stDispCtxContainTbl;
    if (1 < MVar3 - E_MI_DISP_PRESUSPEND_GOING)
    {
        MVar1 = 1;
        goto LAB_6000e8c2;
    }
    g_stDispCtxContainTbl[0].stStr.enPreSuspendType = MVar3;
    if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_GOING)
    {
        g_stDispCtxContainTbl[0].stStr.u8bSuspendEn = 1;
        MVar1 = _DRV_DISP_IF_Presuspend(&stDispCtxCfg);
    }
    else
        MVar1 = 1;
    if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT)
    {
        if (((stDispCtxCfg.pstCtxContain)->stStr).u8bSuspendEn == 0)
            return 0;
        if (MVar1 != 0)
            goto LAB_6000e8a4;
    }
    else
    {
        if (MVar1 == 0)
            goto LAB_6000e8c2;
    LAB_6000e8a4:
        ((stDispCtxCfg.pstCtxContain)->stStr).enPreSuspendType = E_MI_DISP_PRESUSPEND_DONE;
        if (pCfg->enPreSuspendType != E_MI_DISP_PRESUSPEND_REPENT)
            goto LAB_6000e8c2;
    }
    ((stDispCtxCfg.pstCtxContain)->stStr).u8bSuspendEn = 0;
    ((stDispCtxCfg.pstCtxContain)->stStr).enPreSuspendType = E_MI_DISP_PRESUSPEND_IDLE;
    DRV_DISP_DEBUG_Str(&stDispCtxCfg,1);
LAB_6000e8c2:
    if (1 < pCfg->enPreSuspendType - E_MI_DISP_PRESUSPEND_DONE)
        return MVar1;
    if (pCfg->enPreSuspendType == E_MI_DISP_PRESUSPEND_DONE)
    {
        if (((stDispCtxCfg.pstCtxContain)->stStr).u8bSuspendEn == 0)
            return 0;
        if (((stDispCtxCfg.pstCtxContain)->stStr).enPreSuspendType != E_MI_DISP_PRESUSPEND_DONE)
            return 0;
    }
    else
        ((stDispCtxCfg.pstCtxContain)->stStr).u8bSuspendEn = 1;
    stQueryCfg.stInCfg.pInCfg = &(stDispCtxCfg.pstCtxContain)->stStr;
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_SUSPEND;
    stQueryCfg.stInCfg.u32CfgSize = 0xc;
    _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg,&stQueryCfg);
    MVar1 = DRV_DISP_IRQ_Str(&stDispCtxCfg,0);
    MVar2 = _DRV_DISP_IF_SetClkOff(&stDispCtxCfg);
    if (MVar2 == 0)
        return 0;
    if (MVar1 != 0)
    {
        ((stDispCtxCfg.pstCtxContain)->stStr).enPreSuspendType = E_MI_DISP_PRESUSPEND_IDLE;
        return MVar1;
    }
    return 0;
}

MI_U8 DRV_DISP_IF_Resume(void)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    CamOsMemset(&stDispCtxCfg, 0, sizeof(DRV_DISP_CTX_Config_t));
    stDispCtxCfg.pstCtxContain = g_stDispCtxContainTbl;
    if (_DRV_DISP_IF_SetClkOn(&stDispCtxCfg))
    {
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_RESUME;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(stDispCtxCfg.pstCtxContain->stStr);
        stQueryCfg.stInCfg.pInCfg = &stDispCtxCfg.pstCtxContain->stStr;
        bRet = _DRV_DISP_IF_ExecuteQuery(&stDispCtxCfg, &stQueryCfg);
        DRV_DISP_IRQ_Str(&stDispCtxCfg, 1);
        DRV_DISP_DEBUG_Str(&stDispCtxCfg, 1);
    }
    stDispCtxCfg.pstCtxContain->stStr.u8bSuspendEn = 0;
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlUnifiedParamConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t);
        stQueryCfg.stInCfg.pInCfg = pUdParamCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_GetPnlUnifiedParamConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pUdParamCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t);
        stQueryCfg.stInCfg.pInCfg = pUdParamCfg;
        if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
        {
            bRet = 1;
        }
        else
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlPowerConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlPowerConfig_t *pstPowerCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_POWER_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlPowerConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstPowerCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlMipiDsiWriteCmdConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlMipiDsiWriteCmdConfig_t *pstMipiDsiWriteCmdCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_WRITE;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlMipiDsiWriteCmdConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstMipiDsiWriteCmdCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_SetPnlMipiDsiReadCmdConfig(void *pDevCtx, MI_DISP_IMPL_MhalPnlMipiDsiReadCmdConfig_t *pstMipiDsiReadCmdCfg)
{
    MI_U8 bRet = 1;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    if (DRV_DISP_CTX_SetCurCtx((DRV_DISP_CTX_Config_t *)pDevCtx, ((DRV_DISP_CTX_Config_t *)pDevCtx)->u32ContainIdx))
    {
        CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_READ;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_DISP_IMPL_MhalPnlMipiDsiReadCmdConfig_t);
        stQueryCfg.stInCfg.pInCfg = pstMipiDsiReadCmdCfg;
        bRet = _DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IF_GetFpllLockStatus(void *pDevCtx, MI_U8 *pu8LockStatus)
{
    MI_U8 bRet = 1;
    MI_U8 u8LockStatus;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;

    HAL_DISP_IF_Init();
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_FPLL_LOCK_STATUS_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(MI_U8);
    stQueryCfg.stInCfg.pInCfg = &u8LockStatus;
    if (_DRV_DISP_IF_ExecuteQuery(pDevCtx, &stQueryCfg))
    {
        *pu8LockStatus = u8LockStatus;
        bRet = 1;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}
