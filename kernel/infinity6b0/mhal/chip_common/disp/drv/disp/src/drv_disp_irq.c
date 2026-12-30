#include <linux/interrupt.h>
#include "../../../hal/pub/hal_disp_st.h"
#include "../../../hal/pub/hal_disp_irq.h"
#include "../../../hal/infinity6b0/pub/hal_disp.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/disp/mhal_disp_datatype.h"
#include "../inc/drv_disp_ctx.h"
#include "../../../hal/pub/disp_debug.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_disp_irq.h"
#define _DRV_DISP_IRQ_C_

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_IRQ_ID_MAX  5

typedef struct
{
    long unsigned int u32IrqNum;
    unsigned char     bInit;
} DrvDispIrqConfig_t;

void DrvDispIrqSetIsrNum(long unsigned int u32DevId, long unsigned int u32IsrNum);
unsigned char DrvDispIrqGetIsrNum(void *pDevCtx, long unsigned int *pu32IsrNum);
unsigned char DrvDispIrqEnable(void *pDevCtx, long unsigned int u32DevIrq, unsigned char bEnable);
unsigned char DrvDispIrqGetFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);
unsigned char DrvDispIrqClear(void *pDevCtx, void *pData);
inline unsigned char _DrvDispCreateTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx);
unsigned char _DrvDispIrqCreateVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx);
inline unsigned char _DrvDispIrqDestroyTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx);
unsigned char _DrvDispIrqDestroyVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx);
unsigned char DrvDispIrqCreateInternalIsr(void *pDispCtx);
unsigned char DrvDispIrqDestroyInternalIsr(void *pDispCtx);
short unsigned int DrvDispIrqGetIrqCount(void);

DrvDispIrqConfig_t gstDispIrqCfg[1];

unsigned char gbDispIrqInit;

void DrvDispIrqSetIsrNum(long unsigned int u32DevId, long unsigned int u32IsrNum)
{
    if (u32DevId != 0)
    {
        CamOsPrintf("\x1b[1;31m%s %d, DevId too big: %ld\n\x1b[m",__FUNCTION__,0x41,u32DevId);
        return;
    }
    gstDispIrqCfg[0].bInit = 1;
    gstDispIrqCfg[0].u32IrqNum = u32IsrNum;
}

unsigned char DrvDispIrqGetIsrNum(void *pDevCtx, long unsigned int *pu32IsrNum)
{
    unsigned char           bRet       = 1;
    DrvDispCtxConfig_t *    pstDispCtx = (DrvDispCtxConfig_t *)pDevCtx;
    HalDispIrqIoctlConfig_t stIrqIoctlCfg;
    unsigned char           u8Idx;
    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8Idx;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
        if (gstDispIrqCfg[u8Idx].bInit)
        {
            *pu32IsrNum = gstDispIrqCfg[u8Idx].u32IrqNum;
            DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, CtxId=%ld, DevId:%ld, Idx:%d, IrqNum=%ld\n", __FUNCTION__, 95, pstDispCtx->u32Idx, pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId, u8Idx, *pu32IsrNum);
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Irq Idx %d, not init\n", __FUNCTION__, 100, u8Idx);
        }
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8Idx;
        if (HalDispIrqIoCtl(&stIrqIoctlCfg) == 0)
        {
            DISP_ERR("%s %d, Irq Ioctl(%d) Fail\n", __FUNCTION__, 112, stIrqIoctlCfg.enIoctlType);
            *pu32IsrNum = 0;
        }
        else if (gstDispIrqCfg[u8Idx].bInit)
        {
            *pu32IsrNum = gstDispIrqCfg[u8Idx].u32IrqNum;
            DISP_DBG(DISP_DBG_LEVEL_IRQ_DMA, "%s %d, CtxId=%ld, DmaId:%ld, Idx:%d, IrqNum=%ld\n", __FUNCTION__, 125, pstDispCtx->u32Idx, pstDispCtx->pstCtxContain->pstDmaContain[pstDispCtx->u32Idx]->u32DmaId, u8Idx, *pu32IsrNum);
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Irq Idx %d, not init\n", __FUNCTION__, 130, u8Idx);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 138, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

unsigned char DrvDispIrqEnable(void *pDevCtx, long unsigned int u32DevIrq, unsigned char bEnable)
{
    unsigned char              bRet = 1;
    HalDispIrqIoctlConfig_t    stIrqIoctlCfg;
    DrvDispCtxConfig_t *       pstDispCtx = (DrvDispCtxConfig_t *)pDevCtx;
    unsigned char              u8Idx;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DrvDispCtxDeviceContain_t *pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];

        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8Idx;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
        if (gstDispIrqCfg[u8Idx].u32IrqNum == u32DevIrq)
        {
            stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_ENABLE;
            stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_VSYNC;
            stIrqIoctlCfg.pDispCtx    = pDevCtx;
            stIrqIoctlCfg.pParam      = (void *)&bEnable;
            HalDispIrqIoCtl(&stIrqIoctlCfg);
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, DevId:%d, IrqNum not match %ld != %ld\n", __FUNCTION__, 174, pstDevContain->u32DevId, u32DevIrq, gstDispIrqCfg[u8Idx].u32IrqNum);
        }
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        DrvDispCtxDmaContain_t *pstDmaContain = pstDispCtx->pstCtxContain->pstDmaContain[pstDispCtx->u32Idx];

        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8Idx;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
        if (gstDispIrqCfg[u8Idx].u32IrqNum == u32DevIrq)
        {
            stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE;
            stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF;
            stIrqIoctlCfg.pDispCtx    = pDevCtx;
            stIrqIoctlCfg.pParam      = (void *)&bEnable;
            HalDispIrqIoCtl(&stIrqIoctlCfg);
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, DamId:%d, IrqNum not match %ld != %ld\n", __FUNCTION__, 198, pstDmaContain->u32DmaId, u32DevIrq, gstDispIrqCfg[u8Idx].u32IrqNum);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 205, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

unsigned char DrvDispIrqGetFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag)
{
    unsigned char           bRet = 1;
    long unsigned int       u32IrqFlag;
    HalDispIrqIoctlConfig_t stIrqIoctlCfg;
    DrvDispCtxConfig_t *    pstDispCtx = (DrvDispCtxConfig_t *)pDevCtx;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_FLAG;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_VSYNC;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u32IrqFlag;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
        pstIrqFlag->u32IrqFlag = u32IrqFlag;
        pstIrqFlag->u32IrqMask = E_HAL_DISP_IRQ_TYPE_VSYNC;
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u32IrqFlag;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
        pstIrqFlag->u32IrqFlag = u32IrqFlag;
        pstIrqFlag->u32IrqMask = E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF;
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 241, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

unsigned char DrvDispIrqClear(void *pDevCtx, void *pData)
{
    unsigned char           bRet = 1;
    HalDispIrqIoctlConfig_t stIrqIoctlCfg;
    MHAL_DISP_IRQFlag_t *   pstIrqFlag = (MHAL_DISP_IRQFlag_t *)pData;
    DrvDispCtxConfig_t *    pstDispCtx = (DrvDispCtxConfig_t *)pDevCtx;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_CLEAR;
        stIrqIoctlCfg.enIrqType   = pstIrqFlag->u32IrqFlag & pstIrqFlag->u32IrqMask;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = NULL;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR;
        stIrqIoctlCfg.enIrqType   = pstIrqFlag->u32IrqFlag & pstIrqFlag->u32IrqMask;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = NULL;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 274, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

inline unsigned char _DrvDispCreateTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx)
{
    return 1;
}

unsigned char _DrvDispIrqCreateVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx)
{
    return 1;
}

inline unsigned char _DrvDispIrqDestroyTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx)
{
    return 1;
}

unsigned char _DrvDispIrqDestroyVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx)
{
    return 1;
}

unsigned char DrvDispIrqCreateInternalIsr(void *pDispCtx)
{
    unsigned char bRet = 1;

    bRet &= _DrvDispCreateTimeZoneIsr((DrvDispCtxConfig_t *)pDispCtx);
    bRet &= _DrvDispIrqCreateVgaHpdIsr((DrvDispCtxConfig_t *)pDispCtx);
    return bRet;
}

unsigned char DrvDispIrqDestroyInternalIsr(void *pDispCtx)
{
    return 1;
}

short unsigned int DrvDispIrqGetIrqCount(void)
{
    return 1;
}
