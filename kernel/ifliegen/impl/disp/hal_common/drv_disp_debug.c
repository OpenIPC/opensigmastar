#include "drv_disp_debug.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_if.h"
#include "drv_disp_os.h"
#include "hal_disp_chip.h"
#include "hal_disp_if.h"
#include "hal_disp_irq.h"
#include "hal_disp_st.h"


DRV_DISP_DEBUG_ProcfsOps_t g_stDispProcfsApi = {
    .SetClk            = DRV_DISP_DEBUG_SetClk,
    .GetClk            = DRV_DISP_DEBUG_GetClk,
    .SetDbgmgFlag      = DRV_DISP_DEBUG_SetDbgmgFlag,
    .GetDbgmgFlag      = DRV_DISP_DEBUG_GetDbgmgFlag,
    .SetFunc           = DRV_DISP_DEBUG_SetFunc,
    .GetFunc           = DRV_DISP_DEBUG_GetFunc,
    .SetTurnDrv        = DRV_DISP_DEBUG_SetTurnDrv,
    .GetTurnDrv        = DRV_DISP_DEBUG_GetTurnDrv,
    .GetIrqHist        = DRV_DISP_DEBUG_GetIrqHist,
    .GetDeviceInstance = DRV_DISP_DEBUG_GetDeviceInstance,
};

MI_BOOL DRV_DISP_DEBUG_GetHalProcfsOps(DRV_DISP_DEBUG_ProcfsOps_t **ppProcfsOps)
{
    *ppProcfsOps = &g_stDispProcfsApi;
    return TRUE;
}

MI_U8 DRV_DISP_DEBUG_SetClk(MI_U8 *p8ClkName, MI_U32 u32Enable, MI_U32 u32ClkRate, MI_U32 *pu32ClkRate)
{
    MI_U32 u32idx;
    DRV_DISP_CTX_Config_t stDispCtx;
    MI_U8 *pbClkEn = NULL;
    MI_U32 u32i;
    MI_U8 bRet = 1;

    pbClkEn = CamOsMemAlloc(sizeof(MI_U8) * E_HAL_DISP_CLK_NUM);
    if (pbClkEn)
    {
        if (DRV_DISP_OS_StrCmp(p8ClkName, "clktree") == 0)
        {
            for (u32i = 0; u32i < E_HAL_DISP_CLK_NUM; u32i++)
            {
                pbClkEn[u32i] = 1;
            }
            if (u32Enable)
            {
                if (DRV_DISP_OS_SetClkOn(pbClkEn, pu32ClkRate, E_HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR(336, ", Set Clk On Fail\n");
                    bRet = 0;
                }
                else
                {
                    bRet = 1;
                }
            }
            else
            {
                if (DRV_DISP_OS_SetClkOff(E_HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR(348, ", Set Clk Off Fail\n");
                    bRet = 0;
                }
                else
                {
                    bRet = 1;
                }
            }
        }
        else
        {
            if (DRV_DISP_IF_GetClk(&stDispCtx, pbClkEn, pu32ClkRate, E_HAL_DISP_CLK_NUM) == 0)
            {
                DISP_ERR(357, ", Get Clk Fail\n");
                bRet = 0;
            }
            else
            {
                u32idx = DRV_DISP_OS_StrCmp(p8ClkName, "fclk") == 0           ? E_HAL_DISP_CLK_FCLK
                         : DRV_DISP_OS_StrCmp(p8ClkName, "disp_pixel_0") == 0 ? E_HAL_DISP_CLK_DISP_PIXEL_0
                         : DRV_DISP_OS_StrCmp(p8ClkName, "disppll") == 0      ? E_HAL_DISP_CLK_DISPPLL_CLK
                                                                              : E_HAL_DISP_CLK_NUM;
                if (u32idx < E_HAL_DISP_CLK_NUM)
                {
                    pbClkEn[u32idx] = u32Enable;
                    pu32ClkRate[u32idx] = u32ClkRate;
                    if (DRV_DISP_IF_SetClk(&stDispCtx, pbClkEn, pu32ClkRate, E_HAL_DISP_CLK_NUM) == 0)
                    {
                        DISP_ERR(369, ", Set Clk Fail\n");
                        bRet = 0;
                    }
                    else
                    {
                        bRet = 1;
                    }
                }
                else
                {
                    DISP_ERR(378, ", p8ClkName (%s) is not correct\n", p8ClkName);
                    bRet = 0;
                }
            }
        }
        CamOsMemRelease(pbClkEn);
    }
    else
    {
        DISP_ERR(387, ", pbClkEn malloc fail\n");
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_GetClk(MI_U8 *pbClkEn, MI_U32 *pu32ClkRate)
{
    DRV_DISP_CTX_Config_t stDispCtx;
    MI_U8 bRet = 1;

    if (DRV_DISP_IF_GetClk(&stDispCtx, pbClkEn, pu32ClkRate, E_HAL_DISP_CLK_NUM) == 0)
    {
        DISP_ERR(401, ", Get Clk Fail\n");
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_SetDbgmgFlag(MI_U32 u32Level)
{
    MI_U8 bRet = 1;

    DRV_DISP_IF_SetDbgLevel(&u32Level);
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_GetDbgmgFlag(void *m)
{
    MI_U8 bRet = 1;
    MI_U8 u8idx;
    void *pDevCtx;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DbgmgConfig_t stDbgmgCfg;

    for (u8idx = 0; u8idx < HAL_DISP_DEVICE_MAX; u8idx++)
    {
        DRV_DISP_IF_DeviceGetInstance(u8idx, &pDevCtx);
        if (pDevCtx)
        {
            CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
            CamOsMemset(&stDbgmgCfg, 0, sizeof(HAL_DISP_ST_DbgmgConfig_t));
            stDbgmgCfg.pData = m;
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DBGMG_GET;
            stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DbgmgConfig_t);
            stQueryCfg.stInCfg.pInCfg = &stDbgmgCfg;
            if (HAL_DISP_IF_Query(pDevCtx, &stQueryCfg))
            {
                if (stQueryCfg.stOutCfg.pSetFunc)
                {
                    stQueryCfg.stOutCfg.pSetFunc(pDevCtx, stQueryCfg.stInCfg.pInCfg);
                }
            }
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_SetFunc(MI_U8 *p8FuncType, MI_U32 u32val, MI_U32 u32DevId)
{
    MI_DISP_IMPL_MhalDeviceConfig_t stDevCfg;
    MI_U8 bRet = 1;

    CamOsMemset(&stDevCfg, 0, sizeof(MI_DISP_IMPL_MhalDeviceConfig_t));
    if (HAL_DISP_IF_ParseFunc(p8FuncType, &stDevCfg, u32val) == 0)
    {
        DRV_DISP_IF_SetDeviceConfig(u32DevId, &stDevCfg);
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_GetFunc(MI_U8 u8DevIdx, void *pstDevCfg)
{
    MI_U8 bRet = 1;

    bRet = DRV_DISP_IF_GetDeviceConfig(u8DevIdx, (MI_DISP_IMPL_MhalDeviceConfig_t *)pstDevCfg);
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_SetTurnDrv(MI_U32 u32Argc, MI_U8 *p8TrimName, MI_U16 *pu16Trim)
{
    DRV_DISP_CTX_Config_t stDispCtx;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DrvTurningConfig_t stDriTrimCfg;
    MI_U8 bRet = 1;

    CamOsMemset(&stDriTrimCfg, 0, sizeof(HAL_DISP_ST_DrvTurningConfig_t));
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    HAL_DISP_IF_Init();
    if (DRV_DISP_OS_StrCmp(p8TrimName, "vga_drv") == 0)
    {
        stDriTrimCfg.enType = E_HAL_DISP_ST_DRV_TURNING_RGB;
        if (u32Argc == 2)
        {
            pu16Trim[1] = pu16Trim[0];
            pu16Trim[2] = pu16Trim[0];
        }
    }
    else if (DRV_DISP_OS_StrCmp(p8TrimName, "cvbs_drv") == 0)
    {
        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DRVTURNING_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DrvTurningConfig_t);
        stQueryCfg.stInCfg.pInCfg = &stDriTrimCfg;
        stDriTrimCfg.enType = E_HAL_DISP_ST_DRV_TURNING_CVBS;
        if (HAL_DISP_IF_Query(&stDispCtx, &stQueryCfg))
        {
            if (stQueryCfg.stOutCfg.pSetFunc)
            {
                stQueryCfg.stOutCfg.pSetFunc(&stDispCtx, stQueryCfg.stInCfg.pInCfg);
            }
        }
    }
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DRVTURNING_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DrvTurningConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stDriTrimCfg;
    if (HAL_DISP_IF_Query(&stDispCtx, &stQueryCfg))
    {
        if (stQueryCfg.stOutCfg.pSetFunc)
        {
            stQueryCfg.stOutCfg.pSetFunc(&stDispCtx, stQueryCfg.stInCfg.pInCfg);
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_GetTurnDrv(void)
{
    DRV_DISP_CTX_Config_t stDispCtx;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DrvTurningConfig_t stDrivTrimCfg;
    MI_U8 bRet = 1;

    CamOsMemset(&stDrivTrimCfg, 0, sizeof(HAL_DISP_ST_DrvTurningConfig_t));
    CamOsMemset(&stQueryCfg, 0, sizeof(HAL_DISP_ST_QueryConfig_t));
    HAL_DISP_IF_Init();
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DRVTURNING_GET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HAL_DISP_ST_DrvTurningConfig_t);
    stQueryCfg.stInCfg.pInCfg = &stDrivTrimCfg;
    stDrivTrimCfg.enType = E_HAL_DISP_ST_DRV_TURNING_RGB;
    if (HAL_DISP_IF_Query(&stDispCtx, &stQueryCfg))
    {
        if (stQueryCfg.stOutCfg.pSetFunc)
        {
            stQueryCfg.stOutCfg.pSetFunc(&stDispCtx, stQueryCfg.stInCfg.pInCfg);
        }
    }
    CamOsMemset(&stDrivTrimCfg, 0, sizeof(HAL_DISP_ST_DrvTurningConfig_t));
    stDrivTrimCfg.enType = E_HAL_DISP_ST_DRV_TURNING_CVBS;
    if (HAL_DISP_IF_Query(&stDispCtx, &stQueryCfg))
    {
        if (stQueryCfg.stOutCfg.pSetFunc)
        {
            stQueryCfg.stOutCfg.pSetFunc(&stDispCtx, stQueryCfg.stInCfg.pInCfg);
        }
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_GetIrqHist(void *pstDispIrqHist)
{
    MI_U8 bRet = 1;

    if (pstDispIrqHist)
    {
        CamOsMemcpy(pstDispIrqHist, &g_stDispIrqHist, sizeof(HAL_DISP_IRQ_StatusHist_t));
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_DEBUG_GetDeviceInstance(MI_U32 u32DeviceId, void **ppstDevCtx)
{
    return DRV_DISP_IF_DeviceGetInstance(u32DeviceId, ppstDevCtx);
}

MI_U32 DRV_DISP_DEBUG_GetCrc16(MI_U32 u32DmaId, MI_U64 *p64Crc16)
{
    MI_U64 u64Val;

    u64Val = g_stDispIrqHist.stWorkingStatus.stDmaStatus[u32DmaId].u32CRC16[0];
    u64Val |= (MI_U64)g_stDispIrqHist.stWorkingStatus.stDmaStatus[u32DmaId].u32CRC16[1] << 32;
    *p64Crc16 = u64Val;
    return 0;
}

MI_U32 DRV_DISP_DEBUG_GetAffCnt(MI_U32 u32Dev, MI_U32 u32Vid, MI_U32 *p32Cnt)
{
    MI_U32 u32Val = 0;

    if (u32Dev < HAL_DISP_DEVICE_MAX && u32Vid < HAL_DISP_VIDLAYER_MAX)
    {
        u32Val = g_stDispIrqHist.stWorkingHist.stDevHist[u32Dev].stVidLayerHist[u32Vid].u32FifoFullCnt;
    }
    *p32Cnt = u32Val;
    return 0;
}

void DRV_DISP_DEBUG_Str(void *pstDispCtx, MI_U8 bResume) {}
