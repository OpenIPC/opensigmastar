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

#define DRV_DISP_IRQ_DMA_TYPE                                                              \
    (E_HAL_DISP_IRQ_TYPE_DMA_REALDONE | E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON \
     | E_HAL_DISP_IRQ_TYPE_DMA_FIFOFULL | E_HAL_DISP_IRQ_TYPE_DMA_REGSETFAIL)

#define DISP_DBG_LEVEL_IRQ          0x00000020
#define HAL_DISP_DEVICE_MAX    1
#define DISP_DBG_LEVEL_DMA          0x00000800

typedef struct
{
    MI_U32 u32IrqNum;
    MI_U8 bInit;
    void *pvMetaDate;
} DRV_DISP_IRQ_Config_t;


DRV_DISP_IRQ_Config_t g_stDispIrqCfg[1];


HAL_DISP_IRQ_StatusHist_t g_stDispIrqHist;

void DRV_DISP_IRQ_Init(void)
{
    CamOsMemset(&g_stDispIrqHist,0,0x40);
    HAL_DISP_IRQ_Init();
}

void DRV_DISP_IRQ_SetIsrNum(MI_U32 u32DevId, MI_U32 u32IsrNum)
{
    if (u32DevId == 0)
    {
        DRV_DISP_IRQ_Init();
        g_stDispIrqCfg[0].bInit = 1;
        g_stDispIrqCfg[0].u32IrqNum = u32IsrNum;
    }
}

MI_U8 DRV_DISP_IRQ_GetIsrNumByDevId(MI_U32 u32DevId, MI_U32 *pu32IsrNum)
{
    MI_BOOL bVar1;
    DRV_DISP_CTX_DeviceContain_t *p0_00;
    MI_U8 u8Idx;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    DRV_DISP_CTX_Contain_t stDispCtxContain;

    stDispCtxCfg.enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.pstCtxContain = &stDispCtxContain;
    stDispCtxCfg.u32ContainIdx = u32DevId;
    p0_00 = CamOsMemAlloc(0x398);
    p0_00->u32DevId = u32DevId;
    stDispCtxContain.pstDevContain[u32DevId] = p0_00;
    stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
    stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
    stIrqIoctlCfg.pDispCtx = &stDispCtxCfg;
    stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
    stIrqIoctlCfg.pParam = &u8Idx;
    HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    bVar1 = g_stDispIrqCfg[u8Idx].bInit != 0;
    if (bVar1)
        *(MI_U32 *)pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
    CamOsMemRelease(p0_00);
    return bVar1;
}

MI_U8 DRV_DISP_IRQ_GetIsrNum(void *pDevCtx, MI_U32 *pu32IsrNum)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    MI_U8 u8Idx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u8Idx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        if (g_stDispIrqCfg[u8Idx].bInit)
        {
            *pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
        }
        else
        {
            bRet = 0;
        }
    }
    else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u8Idx;
        if (HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg) == 0)
        {
            *pu32IsrNum = 0;
        }
        else
        {
            if (g_stDispIrqCfg[u8Idx].bInit)
            {
                *pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
            }
            else
            {
                bRet = 0;
            }
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_Enable(void *pDevCtx, MI_U32 u32DevIrq, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;
    MI_U8 u8Idx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u8Idx;
        if (HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg))
        {
            if (g_stDispIrqCfg[u8Idx].u32IrqNum == u32DevIrq)
            {
                stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_ENABLE;
                stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC;
                stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
                stIrqIoctlCfg.pDispCtx = pstDispCtx;
                stIrqIoctlCfg.pParam = &bEnable;
                if (pstDispCtx->pstCtxContain->stStr.u8bSuspendEn == 0)
                {
                    g_stDispIrqCfg[u8Idx].pvMetaDate = bEnable ? pstDispCtx : NULL;
                }
                HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
            }
            else
            {
                bRet = 0;
            }
        }
    }
    else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u8Idx;
        if (HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg))
        {
            if (g_stDispIrqCfg[u8Idx].u32IrqNum == u32DevIrq)
            {
                stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE;
                stIrqIoctlCfg.enIrqType = DRV_DISP_IRQ_DMA_TYPE;
                stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
                stIrqIoctlCfg.pDispCtx = pstDispCtx;
                stIrqIoctlCfg.pParam = &bEnable;
                HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
                if (pstDispCtx->pstCtxContain->stStr.u8bSuspendEn == 0)
                {
                    g_stDispIrqCfg[u8Idx].pvMetaDate = bEnable ? pstDispCtx : NULL;
                }
            }
            else
            {
                bRet = 0;
            }
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_GetFlag(void *pDevCtx, MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag)
{
    MI_U32 MVar1;
    MI_U32 u32IrqFlag;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = pDevCtx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        MVar1 = 1;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_FLAG;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC;
    }
    else
    {
        if (pstDispCtx->enCtxType != E_DRV_DISP_CTX_TYPE_DMA)
            return 0;
        MVar1 = 0x17000000;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_DMA_REALDONE|E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON| E_HAL_DISP_IRQ_TYPE_DMA_FIFOFULL|E_HAL_DISP_IRQ_TYPE_DMA_REGSETFAIL;
    }
    stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
    stIrqIoctlCfg.pParam = &u32IrqFlag;
    stIrqIoctlCfg.pDispCtx = pstDispCtx;
    HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    pstIrqFlag->u32IrqMask = MVar1;
    pstIrqFlag->u32IrqFlag = u32IrqFlag;
    return 1;
}

MI_U8 DRV_DISP_IRQ_Clear(void *pDevCtx, void *pData)
{
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;

    if (*(int *)pDevCtx == 0)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_CLEAR;
        stIrqIoctlCfg.enIrqType = *(HAL_DISP_IRQ_Type_e *)((int)pData + 4) & *(HAL_DISP_IRQ_Type_e *)pData;
    }
    else
    {
        if (*(int *)pDevCtx != 3)
            return 0;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR;
        stIrqIoctlCfg.enIrqType = *(HAL_DISP_IRQ_Type_e *)((int)pData + 4) & *(HAL_DISP_IRQ_Type_e *)pData;
    }
    stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
    stIrqIoctlCfg.pDispCtx = pDevCtx;
    stIrqIoctlCfg.pParam = (void *)stIrqIoctlCfg.enLcdIrqType;
    HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    return 1;
}

MI_U8 DRV_DISP_IRQ_GetLcdIsrNum(void *pDevCtx, MI_U32 *pu32IsrNum)
{
    MI_U8 u8Idx;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;

    stIrqIoctlCfg.enIrqType = *(HAL_DISP_IRQ_Type_e *)pDevCtx;
    if (((DRV_DISP_CTX_Config_t *)pDevCtx)->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID;
        stIrqIoctlCfg.pParam = &u8Idx;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pDevCtx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        if (g_stDispIrqCfg[u8Idx].bInit != 0)
        {
            *pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
            return 1;
        }
    }
    return 0;
}

MI_U8 DRV_DISP_IRQ_EnableLcd(void *pDevCtx, MI_U32 u32DevIrq, MI_U8 bEnable)
{
    MI_U8 bRet = 1;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;
    MI_U8 u8Idx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u8Idx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        if (g_stDispIrqCfg[u8Idx].u32IrqNum == u32DevIrq)
        {
            stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_ENABLE;
            stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
            stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_FRM_END | E_HAL_DISP_IRQ_TYPE_LCD_FLM;
            stIrqIoctlCfg.pDispCtx = pstDispCtx;
            stIrqIoctlCfg.pParam = &bEnable;
            HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
            if (pstDispCtx->pstCtxContain->stStr.u8bSuspendEn == 0)
            {
                g_stDispIrqCfg[u8Idx].pvMetaDate = bEnable ? pstDispCtx : NULL;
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

MI_U8 DRV_DISP_IRQ_GetLcdFlag(void *pDevCtx, MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag)
{
    MI_BOOL bVar1;
    MI_U32 u32IrqFlag;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = pDevCtx;

    stIrqIoctlCfg.enIrqType = pstDispCtx->enCtxType;
    bVar1 = pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE;
    if (bVar1)
    {
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_FRM_END;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG;
        stIrqIoctlCfg.pParam = &u32IrqFlag;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        pstIrqFlag->u32IrqMask = 1;
        pstIrqFlag->u32IrqFlag = u32IrqFlag;
    }
    return bVar1;
}

MI_U8 DRV_DISP_IRQ_ClearLcd(void *pDevCtx, void *pData)
{
    MI_BOOL bVar1;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = pDevCtx;
    MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag = pData;

    stIrqIoctlCfg.enIrqType = pstDispCtx->enCtxType;
    bVar1 = (void *)stIrqIoctlCfg.enIrqType == NULL;
    if (bVar1)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR;
        stIrqIoctlCfg.enLcdIrqType = pstIrqFlag->u32IrqFlag & pstIrqFlag->u32IrqMask;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = (void *)stIrqIoctlCfg.enIrqType;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    }
    return bVar1;
}

static MI_U8 _DRV_DISP_IRQ_CreateTimeZoneIsr(void)
{
    return 1;
}

MI_U8 DRV_DISP_IRQ_CreateInternalIsr(void *pDispCtx)
{
    u8 bVar1;

    bVar1 = _DRV_DISP_IRQ_CreateTimeZoneIsr();
    return bVar1 & 1;
}

MI_U8 DRV_DISP_IRQ_DestroyInternalIsr(void *pDispCtx)
{
    return DRV_DISP_IRQ_CreateInternalIsr(pDispCtx);
}


MI_U8 DRV_DISP_IRQ_Str(DRV_DISP_CTX_Config_t *pCtx, MI_U8 bResume)
{
    pCtx->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    pCtx->u32ContainIdx = 0;
    if (g_stDispIrqCfg[0].pvMetaDate != NULL)
    {
        DRV_DISP_IRQ_Enable(g_stDispIrqCfg[0].pvMetaDate,g_stDispIrqCfg[0].u32IrqNum,bResume);
        DRV_DISP_IRQ_EnableLcd(g_stDispIrqCfg[0].pvMetaDate,g_stDispIrqCfg[0].u32IrqNum,bResume);
    }
    return 1;
}

MI_U16 DRV_DISP_IRQ_GetIrqCount(void)
{
    return 1;
}
