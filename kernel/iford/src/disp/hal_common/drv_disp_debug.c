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
#include "disp_debug.h"
#include "drv_disp_ctx.h"
#include "drv_disp_if.h"
#include "hal_disp_if.h"
#include "drv_disp_os.h"

#define HAL_DISP_DEVICE_MAX    1

MI_U8 DRV_DISP_DEBUG_SetClk(MI_U8 *p8ClkName, MI_U32 u32Enable, MI_U32 u32ClkRate, MI_U32 *pu32ClkRate);
MI_U8 DRV_DISP_DEBUG_GetClk(MI_U8 *pbClkEn, MI_U32 *pu32ClkRate);
MI_U8 DRV_DISP_DEBUG_SetDbgmgFlag(MI_U32 u32Level);
MI_U8 DRV_DISP_DEBUG_GetDbgmgFlag(void *m);
MI_U8 DRV_DISP_DEBUG_SetFunc(MI_U8 *p8FuncType, MI_U32 u32val, MI_U32 u32DevId);
MI_U8 DRV_DISP_DEBUG_GetFunc(MI_U8 u8DevIdx, void *pstDevCfg);
MI_U8 DRV_DISP_DEBUG_SetTurnDrv(MI_U32 u32Argc, MI_U8 *p8TrimName, MI_U16 *pu16Trim);
MI_U8 DRV_DISP_DEBUG_GetTurnDrv(MI_U16 *pu16VgaTrim, MI_U16 *pu16CvbsTrim);
MI_U8 DRV_DISP_DEBUG_GetIrqHist(void *pstDispIrqHist);
MI_U8 DRV_DISP_DEBUG_GetDeviceInstance(MI_U32 u32DeviceId, void **ppstDevCtx);




DRV_DISP_DEBUG_ProcfsOps_t g_stDispProcfsApi = {
    .SetClk = DRV_DISP_DEBUG_SetClk,
    .GetClk = DRV_DISP_DEBUG_GetClk,
    .SetDbgmgFlag = DRV_DISP_DEBUG_SetDbgmgFlag,
    .GetDbgmgFlag = DRV_DISP_DEBUG_GetDbgmgFlag,
    .SetFunc = DRV_DISP_DEBUG_SetFunc,
    .GetFunc = DRV_DISP_DEBUG_GetFunc,
    .SetTurnDrv = DRV_DISP_DEBUG_SetTurnDrv,
    .GetTurnDrv = DRV_DISP_DEBUG_GetTurnDrv,
    .GetIrqHist = DRV_DISP_DEBUG_GetIrqHist,
    .GetDeviceInstance = DRV_DISP_DEBUG_GetDeviceInstance,
};

MI_BOOL DRV_DISP_DEBUG_GetHalProcfsOps(DRV_DISP_DEBUG_ProcfsOps_t **ppProcfsOps)
{
    *ppProcfsOps = &g_stDispProcfsApi;
    return 1;
}

MI_U8 DRV_DISP_DEBUG_SetClk(MI_U8 *p8ClkName, MI_U32 u32Enable, MI_U32 u32ClkRate, MI_U32 *pu32ClkRate)
{
    u8 uVar1;
    MI_U8 MVar2;
    MI_U8 *pbEn;
    MI_S32 MVar3;
    int iVar4;
    MI_BOOL bVar5;
    DRV_DISP_CTX_Config_t stDispCtx;

    pbEn = CamOsMemAlloc(3);
    MVar3 = DRV_DISP_OS_StrCmp(p8ClkName,"clktree");
    if (MVar3 == 0)
    {
        if (u32Enable == 0)
        {
            *pbEn = 1;
            pbEn[1] = 1;
            pbEn[2] = 1;
            uVar1 = DRV_DISP_OS_SetClkOff(pbEn,pu32ClkRate,3);
        }
        else
        {
            *pbEn = 0;
            pbEn[1] = 0;
            pbEn[2] = 0;
            uVar1 = DRV_DISP_OS_SetClkOn(pbEn,pu32ClkRate,3);
        }
    }
    else
    {
        MVar2 = DRV_DISP_IF_GetClk(&stDispCtx,pbEn,pu32ClkRate,3);
        if (MVar2 == 0)
        {
        LAB_6000f65a:
            bVar5 = 0;
            goto LAB_6000f65c;
        }
        MVar3 = DRV_DISP_OS_StrCmp(p8ClkName,"fclk");
        iVar4 = 0;
        if (MVar3 != 0)
        {
            MVar3 = DRV_DISP_OS_StrCmp(p8ClkName,"disp_pixel_0");
            if (MVar3 == 0)
            {
                iVar4 = 1;
            }
            else
            {
                MVar3 = DRV_DISP_OS_StrCmp(p8ClkName,"disppll");
                if (MVar3 != 0)
                    goto LAB_6000f65a;
                iVar4 = 2;
            }
        }
        pbEn[iVar4] = (MI_U8)u32Enable;
        pu32ClkRate[iVar4] = u32ClkRate;
        uVar1 = DRV_DISP_IF_SetClk(&stDispCtx,pbEn,pu32ClkRate,3);
    }
    bVar5 = uVar1 != 0;
LAB_6000f65c:
    if (pbEn != NULL)
        CamOsMemRelease(pbEn);
    return bVar5;
}

MI_U8 DRV_DISP_DEBUG_GetClk(MI_U8 *pbClkEn, MI_U32 *pu32ClkRate)
{
    DRV_DISP_CTX_Config_t stDispCtx;
    MI_U8 bRet = 1;

    if (DRV_DISP_IF_GetClk(&stDispCtx, pbClkEn, pu32ClkRate, E_HAL_DISP_CLK_NUM) == 0)
    {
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

MI_U8 DRV_DISP_DEBUG_GetTurnDrv(MI_U16 *pu16VgaTrim, MI_U16 *pu16CvbsTrim)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Config_t stDispCtx;
    HAL_DISP_ST_QueryConfig_t stQueryCfg;
    HAL_DISP_ST_DrvTurningConfig_t stDrivTrimCfg;

    CamOsMemset(&stDrivTrimCfg,0,0xc);
    CamOsMemset(&stQueryCfg,0,0x14);
    HAL_DISP_IF_Init();
    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_ST_QUERY_DRVTURNING_GET;
    stQueryCfg.stInCfg.u32CfgSize = 0xc;
    stDrivTrimCfg.enType = E_HAL_DISP_ST_DRV_TURNING_RGB;
    stQueryCfg.stInCfg.pInCfg = &stDrivTrimCfg;
    MVar1 = HAL_DISP_IF_Query(&stDispCtx,&stQueryCfg);
    if ((MVar1 != 0) && (stQueryCfg.stOutCfg.pSetFunc != NULL))
        (*stQueryCfg.stOutCfg.pSetFunc)(&stDispCtx,stQueryCfg.stInCfg.pInCfg);
    CamOsMemset(&stDrivTrimCfg,0,0xc);
    stDrivTrimCfg.enType = E_HAL_DISP_ST_DRV_TURNING_CVBS;
    MVar1 = HAL_DISP_IF_Query(&stDispCtx,&stQueryCfg);
    if ((MVar1 != 0) && (stQueryCfg.stOutCfg.pSetFunc != NULL))
        (*stQueryCfg.stOutCfg.pSetFunc)(&stDispCtx,stQueryCfg.stInCfg.pInCfg);
    return 1;
}

MI_U8 DRV_DISP_DEBUG_GetIrqHist(void *pstDispIrqHist)
{
    if (pstDispIrqHist != NULL)
        CamOsMemcpy(pstDispIrqHist,&g_stDispIrqHist,0x40);
    return pstDispIrqHist != NULL;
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
    *p32Cnt = 0;
    return 0;
}

void DRV_DISP_DEBUG_Str(void *pstDispCtx, MI_U8 bResume)
{
}
