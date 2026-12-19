#define _DRV_DISP_IRQ_C_

#include <linux/interrupt.h>
#include "../../../hal/pub/hal_disp_st.h"
#include "../../../hal/pub/hal_disp_irq.h"
#include "../../../hal/mercury6/pub/hal_disp.h"
#include "../../../hal/pub/disp_debug.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/disp/mhal_disp_datatype.h"
#include "../inc/drv_disp_ctx.h"
#include "../inc/drv_disp_irq.h"
#include "cam_os_wrapper.h"

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_MAX  2
#define HAL_DISP_IRQ_ID_MAX  5

typedef struct
{
    long unsigned int u32IrqNum;
    unsigned char     bInit;
} DrvDispIrqConfig_t;

void DrvDispIrqSetIsrNum(long unsigned int u32DevId, long unsigned int u32IsrNum);
unsigned char DrvDispIrqGetIsrNumByDevId(long unsigned int u32DevId, long unsigned int *pu32IsrNum);
unsigned char DrvDispIrqGetIsrNum(void *pDevCtx, long unsigned int *pu32IsrNum);
unsigned char DrvDispIrqEnable(void *pDevCtx, long unsigned int u32DevIrq, unsigned char bEnable);
unsigned char DrvDispIrqGetFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);
unsigned char DrvDispIrqClear(void *pDevCtx, void *pData);
static irqreturn_t _DrvDispIrqTimeZoneCb(int eIntNum, void *pstDevParam);
unsigned char _DrvDispCreateTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx);
inline unsigned char _DrvDispIrqCreateVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx);
inline unsigned char _DrvDispIrqDestroyTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx);
inline unsigned char _DrvDispIrqDestroyVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx);
unsigned char DrvDispIrqCreateInternalIsr(void *pDispCtx);
unsigned char DrvDispIrqDestroyInternalIsr(void *pDispCtx);
short unsigned int DrvDispIrqGetIrqCount(void);

DrvDispIrqConfig_t gstDispIrqCfg[HAL_DISP_IRQ_ID_MAX];

unsigned char gbDispIrqInit;

void DrvDispIrqSetIsrNum(long unsigned int u32DevId, long unsigned int u32IsrNum)
{
    if (u32DevId >= HAL_DISP_IRQ_ID_MAX)
    {
        DISP_ERR("%s %d, DevId too big: %ld\n", __FUNCTION__, 65, u32DevId);
        return;
    }

    gstDispIrqCfg[u32DevId].u32IrqNum = u32IsrNum;
    gstDispIrqCfg[u32DevId].bInit     = 1;
}

unsigned char DrvDispIrqGetIsrNumByDevId(long unsigned int u32DevId, long unsigned int *pu32IsrNum)
{
    unsigned char             bRet = 1;
    HalDispIrqIoctlConfig_t   stIrqIoctlCfg;
    DrvDispCtxConfig_t        stDispCtxCfg;
    DrvDispCtxContain_t       stDispCtxContain;
    DrvDispCtxDeviceContain_t stDevContain;
    unsigned char             u8Idx;

    stDispCtxCfg.enCtxType                   = E_DISP_CTX_TYPE_DEVICE;
    stDispCtxCfg.u32Idx                      = u32DevId;
    stDispCtxCfg.pstCtxContain               = &stDispCtxContain;
    stDispCtxContain.pstDevContain[u32DevId] = &stDevContain;
    stDevContain.u32DevId                    = u32DevId;

    stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
    stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
    stIrqIoctlCfg.pDispCtx    = &stDispCtxCfg;
    stIrqIoctlCfg.pParam      = (void *)&u8Idx;
    HalDispIrqIoCtl(&stIrqIoctlCfg);

    if (gstDispIrqCfg[u8Idx].bInit)
    {
        *pu32IsrNum = gstDispIrqCfg[u8Idx].u32IrqNum;
        DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, DevId:%ld, Idx:%d, IrqNum=%ld\n", __FUNCTION__, 97, u32DevId, u8Idx,
                 *pu32IsrNum);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Irq Idx %d, not init\n", __FUNCTION__, 106, u8Idx);
    }
    return bRet;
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
            DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, CtxId=%ld, DevId:%ld, Idx:%d, IrqNum=%ld\n", __FUNCTION__, 129,
                     pstDispCtx->u32Idx, pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId, u8Idx,
                     *pu32IsrNum);
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, Irq Idx %d, not init\n", __FUNCTION__, 139, u8Idx);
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
            DISP_ERR("%s %d, Irq Ioctl(%d) Fail\n", __FUNCTION__, 151, stIrqIoctlCfg.enIoctlType);
            *pu32IsrNum = 0;
        }
        else
        {
            if (gstDispIrqCfg[u8Idx].bInit)
            {
                *pu32IsrNum = gstDispIrqCfg[u8Idx].u32IrqNum;
                DISP_DBG(DISP_DBG_LEVEL_IRQ_DMA, "%s %d, CtxId=%ld, DmaId:%ld, Idx:%d, IrqNum=%ld\n", __FUNCTION__,
                         159, pstDispCtx->u32Idx,
                         pstDispCtx->pstCtxContain->pstDmaContain[pstDispCtx->u32Idx]->u32DmaId, u8Idx, *pu32IsrNum);
            }
            else
            {
                bRet = 0;
                DISP_ERR("%s %d, Irq Idx %d, not init\n", __FUNCTION__, 169, u8Idx);
            }
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 176, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

unsigned char DrvDispIrqEnable(void *pDevCtx, long unsigned int u32DevIrq, unsigned char bEnable)
{
    unsigned char              bRet = 1;
    HalDispIrqIoctlConfig_t    stIrqIoctlCfg;
    DrvDispCtxConfig_t *       pstDispCtx    = (DrvDispCtxConfig_t *)pDevCtx;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    unsigned char              u8Idx;

    DISP_DBG_VAL(pstDevContain);
    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstDevContain             = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = pDevCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8Idx;
        if (HalDispIrqIoCtl(&stIrqIoctlCfg) == 0)
        {
            return 0;
        }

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
            DISP_ERR("%s %d, IrqNum not match %ld != %ld\n", __FUNCTION__, 211, u32DevIrq,
                     gstDispIrqCfg[pstDevContain->u32DevId].u32IrqNum);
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
            return 0;
        }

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
            DISP_ERR("%s %d, IrqNum not match %ld != %ld\n", __FUNCTION__, 234, u32DevIrq,
                     gstDispIrqCfg[u8Idx].u32IrqNum);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 241, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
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
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 277, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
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
        DISP_ERR("%s %d, CtxType=%s, Wrong\n", __FUNCTION__, 310, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

static irqreturn_t _DrvDispIrqTimeZoneCb(int eIntNum, void *pstDevParam)
{
    long unsigned int          u32Flag[HAL_DISP_DEVICE_MAX];
    HalDispIrqIoctlConfig_t    stIrqIoctlCfg[HAL_DISP_DEVICE_MAX];
    DrvDispCtxConfig_t *       pstDispCtxCfg = (DrvDispCtxConfig_t *)pstDevParam;
    DrvDispCtxDeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    long unsigned int          u32DevId      = pstDevContain->u32DevId;

    stIrqIoctlCfg[u32DevId].enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG;
    stIrqIoctlCfg[u32DevId].enIrqType   = E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
    stIrqIoctlCfg[u32DevId].pDispCtx    = pstDevParam;
    stIrqIoctlCfg[u32DevId].pParam      = (void *)&u32Flag[u32DevId];
    HalDispIrqIoCtl(&stIrqIoctlCfg[u32DevId]);

    stIrqIoctlCfg[u32DevId].enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR;
    stIrqIoctlCfg[u32DevId].enIrqType   = u32Flag[u32DevId];
    stIrqIoctlCfg[u32DevId].pDispCtx    = pstDevParam;
    stIrqIoctlCfg[u32DevId].pParam      = NULL;
    HalDispIrqIoCtl(&stIrqIoctlCfg[u32DevId]);

    return IRQ_HANDLED;
}

unsigned char _DrvDispCreateTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx)
{
    long int                   s32IrqRet;
    long unsigned int          u32IrqNum;
    unsigned char              bSupported;
    HalDispIrqIoctlConfig_t    stIrqIoctlCfg;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED;
    stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
    stIrqIoctlCfg.pDispCtx    = (void *)pDispCtx;
    stIrqIoctlCfg.pParam      = (void *)&bSupported;
    HalDispIrqIoCtl(&stIrqIoctlCfg);

    if (bSupported)
    {
        unsigned char u8DeviceIdx;
        unsigned char bEnable;

        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = (void *)pDispCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8DeviceIdx;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
        u32IrqNum = gstDispIrqCfg[u8DeviceIdx].u32IrqNum;

        pstDevContain = pDispCtx->pstCtxContain->pstDevContain[pDispCtx->u32Idx];

        s32IrqRet = request_irq(u32IrqNum, _DrvDispIrqTimeZoneCb, (IRQF_ONESHOT | IRQF_SHARED),
                                (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_0) ? "mdisp_interisr0" : "mdisp_interisr1",
                                (void *)pDispCtx);
        if (0 == s32IrqRet)
        {
            DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, "%s %d, IrqNum=%d\n", __FUNCTION__, 470, u32IrqNum);
        }
        else
        {
            DISP_ERR("Attach Irq Fail\n");
            return 0;
        }

        disable_irq(u32IrqNum);
        enable_irq(u32IrqNum);

        bEnable                   = 1;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
        stIrqIoctlCfg.pDispCtx    = (void *)pDispCtx;
        stIrqIoctlCfg.pParam      = (void *)&bEnable;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
    }
    else
    {
        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, "%s %d, Not Support\n", __FUNCTION__, 486);
    }

    return 1;
}

inline unsigned char _DrvDispIrqCreateVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx)
{
    return 1;
}

inline unsigned char _DrvDispIrqDestroyTimeZoneIsr(DrvDispCtxConfig_t *pDispCtx)
{
    long unsigned int       u32IrqNum;
    unsigned char           bSupported;
    HalDispIrqIoctlConfig_t stIrqIoctlCfg;

    stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED;
    stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
    stIrqIoctlCfg.pDispCtx    = (void *)pDispCtx;
    stIrqIoctlCfg.pParam      = (void *)&bSupported;
    HalDispIrqIoCtl(&stIrqIoctlCfg);

    if (bSupported)
    {
        unsigned char u8DeviceIdx;
        unsigned char bEnable;

        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_NONE;
        stIrqIoctlCfg.pDispCtx    = (void *)pDispCtx;
        stIrqIoctlCfg.pParam      = (void *)&u8DeviceIdx;
        HalDispIrqIoCtl(&stIrqIoctlCfg);

        u32IrqNum = gstDispIrqCfg[u8DeviceIdx].u32IrqNum;
        disable_irq(u32IrqNum);
        free_irq(u32IrqNum, (void *)pDispCtx);

        bEnable                   = 0;
        stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE;
        stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
        stIrqIoctlCfg.pDispCtx    = (void *)pDispCtx;
        stIrqIoctlCfg.pParam      = (void *)&bEnable;
        HalDispIrqIoCtl(&stIrqIoctlCfg);
    }
    else
    {
        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, "%s %d, Not Support\n", __FUNCTION__, 615);
    }
    return 1;
}

inline unsigned char _DrvDispIrqDestroyVgaHpdIsr(DrvDispCtxConfig_t *pDispCtx)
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
    unsigned char bRet = 1;

    bRet &= _DrvDispIrqDestroyTimeZoneIsr((DrvDispCtxConfig_t *)pDispCtx);
    bRet &= _DrvDispIrqDestroyVgaHpdIsr((DrvDispCtxConfig_t *)pDispCtx);
    return bRet;
}

short unsigned int DrvDispIrqGetIrqCount(void)
{
    return HAL_DISP_IRQ_ID_MAX;
}
