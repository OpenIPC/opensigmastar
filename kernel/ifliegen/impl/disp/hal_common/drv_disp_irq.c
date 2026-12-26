#include "drv_disp_irq.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp.h"
#include "hal_disp_irq.h"

#define DRV_DISP_IRQ_MAX 2

#define DRV_DISP_IRQ_DMA_TYPE                                                              \
    (E_HAL_DISP_IRQ_TYPE_DMA_REALDONE | E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON \
     | E_HAL_DISP_IRQ_TYPE_DMA_FIFOFULL | E_HAL_DISP_IRQ_TYPE_DMA_REGSETFAIL)

typedef struct
{
    MI_U32 u32IrqNum;
    MI_U8 bInit;
    void *pvMetaDate;
} DRV_DISP_IRQ_Config_t;

HAL_DISP_IRQ_StatusHist_t g_stDispIrqHist;
DRV_DISP_IRQ_Config_t g_stDispIrqCfg[DRV_DISP_IRQ_MAX];

void DRV_DISP_IRQ_Init(void)
{
    CamOsMemset(&g_stDispIrqHist, 0, sizeof(HAL_DISP_IRQ_StatusHist_t));
    HAL_DISP_IRQ_Init();
}

void DRV_DISP_IRQ_SetIsrNum(MI_U32 u32DevId, MI_U32 u32IsrNum)
{
    if (u32DevId >= DRV_DISP_IRQ_MAX)
    {
        DISP_ERR(66, ", DevId too big: %d\n", u32DevId);
        return;
    }
    DRV_DISP_IRQ_Init();
    g_stDispIrqCfg[u32DevId].u32IrqNum = u32IsrNum;
    g_stDispIrqCfg[u32DevId].bInit = 1;
    DISP_DBG(72, DISP_DBG_LEVEL_HAL, ", DevId:%d, bInit:%d, IrqNum=%d\n", u32DevId, g_stDispIrqCfg[u32DevId].bInit,
             g_stDispIrqCfg[u32DevId].u32IrqNum);
}

MI_U8 DRV_DISP_IRQ_GetIsrNumByDevId(MI_U32 u32DevId, MI_U32 *pu32IsrNum)
{
    MI_U8 bRet = 1;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t stDispCtxCfg;
    DRV_DISP_CTX_Contain_t stDispCtxContain;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = NULL;
    MI_U8 u8Idx;
    MI_U32 u32NewDevId = u32DevId < HAL_DISP_DEVICE_MAX ? u32DevId : HAL_DISP_DEVICE_MAX;

    stDispCtxCfg.enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.u32ContainIdx = u32NewDevId;
    stDispCtxCfg.pstCtxContain = &stDispCtxContain;
    pstDevContain = CamOsMemAlloc(sizeof(DRV_DISP_CTX_DeviceContain_t));
    if (pstDevContain)
    {
        if (u32NewDevId >= HAL_DISP_DEVICE_MAX)
        {
            bRet = 0;
            DISP_ERR(98, ", DevId:%d, out of bounds\n", u32NewDevId);
        }
        else
        {
            pstDevContain->u32DevId = u32NewDevId;
            stDispCtxContain.pstDevContain[u32NewDevId] = pstDevContain;
            stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
            stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
            stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
            stIrqIoctlCfg.pDispCtx = &stDispCtxCfg;
            stIrqIoctlCfg.pParam = &u8Idx;
            HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
            if (g_stDispIrqCfg[u8Idx].bInit)
            {
                *pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
                DISP_DBG(114, DISP_DBG_LEVEL_IRQ, ", DevId:%d, Idx:%d, IrqNum=%d\n", u32NewDevId, u8Idx, *pu32IsrNum);
            }
            else
            {
                bRet = 0;
                DISP_ERR(120, ", Irq Idx %d, not init\n", u8Idx);
            }
        }
        CamOsMemRelease(pstDevContain);
    }
    else
    {
        bRet = 0;
        DISP_ERR(128, ", pstDevContain malloc fail\n");
    }
    return bRet;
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
            DISP_DBG(153, DISP_DBG_LEVEL_IRQ, ", ContainId=%d, DevId:%d, Idx:%d, IrqNum=%d\n", pstDispCtx->u32ContainIdx,
                     HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Idx, *pu32IsrNum);
        }
        else
        {
            bRet = 0;
            DISP_ERR(159, ", Irq Idx %d, not init\n", u8Idx);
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
            DISP_ERR(172, ", Irq Ioctl(%d) Fail\n", stIrqIoctlCfg.enIoctlType);
            *pu32IsrNum = 0;
        }
        else
        {
            if (g_stDispIrqCfg[u8Idx].bInit)
            {
                *pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
                DISP_DBG(180, DISP_DBG_LEVEL_DMA, ", ContainId=%d, DmaId:%d, Idx:%d, IrqNum=%d\n",
                         pstDispCtx->u32ContainIdx,
                         pstDispCtx->pstCtxContain->pstDmaContain[pstDispCtx->u32ContainIdx]->u32DmaId, u8Idx, *pu32IsrNum);
            }
            else
            {
                bRet = 0;
                DISP_ERR(188, ", Irq Idx %d, not init\n", u8Idx);
            }
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(195, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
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
                DISP_DBG(234, DISP_DBG_LEVEL_IRQ, ", IrqNum not match %d != %d\n", u32DevIrq,
                         g_stDispIrqCfg[u8Idx].u32IrqNum);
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
                DISP_DBG(264, DISP_DBG_LEVEL_IRQ, ", IrqNum not match %d != %d\n", u32DevIrq,
                         g_stDispIrqCfg[u8Idx].u32IrqNum);
            }
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(272, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_GetFlag(void *pDevCtx, MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag)
{
    MI_U8 bRet = 1;
    MI_U32 u32IrqFlag;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        DRV_DISP_CTX_DeviceContain_t *pstDevContain =
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
        HAL_DISP_IRQ_Type_e enIrqType =
            pstDevContain->bTopIrqChange ? E_HAL_DISP_IRQ_TYPE_VS1_BY_FIELD : E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC;

        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_FLAG;
        stIrqIoctlCfg.enIrqType = enIrqType;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u32IrqFlag;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        pstIrqFlag->u32IrqFlag = u32IrqFlag;
        pstIrqFlag->u32IrqMask = enIrqType;
    }
    else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG;
        stIrqIoctlCfg.enIrqType = DRV_DISP_IRQ_DMA_TYPE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u32IrqFlag;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        pstIrqFlag->u32IrqFlag = u32IrqFlag;
        pstIrqFlag->u32IrqMask = DRV_DISP_IRQ_DMA_TYPE;
    }
    else
    {
        bRet = 0;
        DISP_ERR(321, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_Clear(void *pDevCtx, void *pData)
{
    MI_U8 bRet = 1;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag = (MI_DISP_IMPL_MhalIRQFlag_t *)pData;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;

    CamOsMemset(&stIrqIoctlCfg, 0, sizeof(HAL_DISP_IRQ_IoctlConfig_t));
    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_CLEAR;
        stIrqIoctlCfg.enIrqType = pstIrqFlag->u32IrqFlag & pstIrqFlag->u32IrqMask;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    }
    else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR;
        stIrqIoctlCfg.enIrqType = pstIrqFlag->u32IrqFlag & pstIrqFlag->u32IrqMask;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    }
    else
    {
        bRet = 0;
        DISP_ERR(354, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_GetLcdIsrNum(void *pDevCtx, MI_U32 *pu32IsrNum)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    MI_U8 u8Idx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_NONE;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u8Idx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        if (g_stDispIrqCfg[u8Idx].bInit)
        {
            *pu32IsrNum = g_stDispIrqCfg[u8Idx].u32IrqNum;
            DISP_DBG(378, DISP_DBG_LEVEL_IRQ, ", ContainId=%d, DevId:%d, Idx:%d, IrqNum=%d\n", pstDispCtx->u32ContainIdx,
                     HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Idx, *pu32IsrNum);
        }
        else
        {
            bRet = 0;
            DISP_ERR(384, ", Irq Idx %d, not init\n", u8Idx);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR(390, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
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
            stIrqIoctlCfg.enLcdIrqType = E_HAL_DISP_IRQ_TYPE_LCD_FRM_END;
            stIrqIoctlCfg.pDispCtx = pstDispCtx;
            stIrqIoctlCfg.pParam = &bEnable;
            HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
            if (pstDispCtx->pstCtxContain->stStr.u8bSuspendEn == 0)
            {
                g_stDispIrqCfg[u8Idx].pvMetaDate = bEnable ? pstDispCtx : NULL;
            }
            DISP_DBG(426, DISP_DBG_LEVEL_IRQ, ", ContainId=%d, DevId:%d, En_Idx:%d\n", pstDispCtx->u32ContainIdx,
                     HAL_DISP_GetDeviceId(pstDispCtx, 0), u8Idx);
        }
        else
        {
            bRet = 0;
            DISP_DBG(432, DISP_DBG_LEVEL_IRQ, ", IrqNum not match %d != %d\n", u32DevIrq, g_stDispIrqCfg[u8Idx].u32IrqNum);
        }
    }
    else
    {
        bRet = 0;
        DISP_DBG(439, DISP_DBG_LEVEL_IRQ, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_GetLcdFlag(void *pDevCtx, MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag)
{
    MI_U8 bRet = 1;
    MI_U32 u32IrqFlag;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    HAL_DISP_IRQ_LcdIrqType_e enLcdIrqType;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        enLcdIrqType = 0x10;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = enLcdIrqType;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        stIrqIoctlCfg.pParam = &u32IrqFlag;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
        pstIrqFlag->u32IrqFlag = u32IrqFlag;
        pstIrqFlag->u32IrqMask = enLcdIrqType;
    }
    else
    {
        bRet = 0;
        DISP_ERR(476, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

MI_U8 DRV_DISP_IRQ_ClearLcd(void *pDevCtx, void *pData)
{
    MI_U8 bRet = 1;
    HAL_DISP_IRQ_IoctlConfig_t stIrqIoctlCfg;
    MI_DISP_IMPL_MhalIRQFlag_t *pstIrqFlag = (MI_DISP_IMPL_MhalIRQFlag_t *)pData;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pDevCtx;

    CamOsMemset(&stIrqIoctlCfg, 0, sizeof(HAL_DISP_IRQ_IoctlConfig_t));
    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR;
        stIrqIoctlCfg.enIrqType = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.enLcdIrqType = pstIrqFlag->u32IrqFlag & pstIrqFlag->u32IrqMask;
        stIrqIoctlCfg.pDispCtx = pstDispCtx;
        HAL_DISP_IRQ_IoCtl(&stIrqIoctlCfg);
    }
    else
    {
        bRet = 0;
        DISP_ERR(502, ", CtxType=%s, Wrong\n", PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

static MI_U8 _DRV_DISP_IRQ_CreateTimeZoneIsr(DRV_DISP_CTX_Config_t *pDispCtx)
{
    return 1;
}

static MI_U8 _DRV_DISP_IRQ_CreateVgaHpdIsr(DRV_DISP_CTX_Config_t *pDispCtx)
{
    return 1;
}

static MI_U8 _DRV_DISP_IRQ_DestroyTimeZoneIsr(DRV_DISP_CTX_Config_t *pDispCtx)
{
    return 1;
}

static MI_U8 _DRV_DISP_IRQ_DestroyVgaHpdIsr(DRV_DISP_CTX_Config_t *pDispCtx)
{
    return 1;
}

MI_U8 DRV_DISP_IRQ_CreateInternalIsr(void *pDispCtx)
{
    MI_U8 bRet = 1;

    bRet = _DRV_DISP_IRQ_CreateTimeZoneIsr((DRV_DISP_CTX_Config_t *)pDispCtx);
    bRet &= _DRV_DISP_IRQ_CreateVgaHpdIsr((DRV_DISP_CTX_Config_t *)pDispCtx);
    return bRet;
}

MI_U8 DRV_DISP_IRQ_DestroyInternalIsr(void *pDispCtx)
{
    MI_U8 bRet = 1;

    bRet = _DRV_DISP_IRQ_DestroyTimeZoneIsr((DRV_DISP_CTX_Config_t *)pDispCtx);
    bRet &= _DRV_DISP_IRQ_DestroyVgaHpdIsr((DRV_DISP_CTX_Config_t *)pDispCtx);
    return bRet;
}

MI_U8 DRV_DISP_IRQ_Str(DRV_DISP_CTX_Config_t *pCtx, MI_U8 bResume)
{
    MI_U8 bRet = 1;
    MI_U32 u32DevId;
    MI_U8 u8Idx;

    for (u32DevId = 0; u32DevId < HAL_DISP_DEVICE_MAX; u32DevId++)
    {
        pCtx->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
        pCtx->u32ContainIdx = u32DevId;
        DISP_DBG(846, DISP_DBG_LEVEL_IO, ", IRQ Handle:%d DevId:%d\n", bResume, u32DevId);
    }
    for (u8Idx = 0; u8Idx < DRV_DISP_IRQ_MAX; u8Idx++)
    {
        if (g_stDispIrqCfg[u8Idx].pvMetaDate)
        {
            DRV_DISP_IRQ_Enable(g_stDispIrqCfg[u8Idx].pvMetaDate, g_stDispIrqCfg[u8Idx].u32IrqNum, bResume);
            DRV_DISP_IRQ_EnableLcd(g_stDispIrqCfg[u8Idx].pvMetaDate, g_stDispIrqCfg[u8Idx].u32IrqNum, bResume);
        }
    }
    return bRet;
}

MI_U16 DRV_DISP_IRQ_GetIrqCount(void)
{
    return DRV_DISP_IRQ_MAX;
}
