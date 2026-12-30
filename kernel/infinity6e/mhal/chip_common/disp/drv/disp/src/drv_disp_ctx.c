#include <linux/string.h>
#include "../../../hal/pub/hal_disp_st.h"
#include "../../../hal/infinity6e/inc/hal_disp_util.h"
#include "../../../hal/infinity6e/pub/hal_disp.h"
#include "../../../hal/pub/disp_debug.h"
#include "../inc/drv_disp_ctx.h"
#include "cam_os_wrapper.h"
#include "../../../hal/pub/hal_disp_if.h"
#include "../inc/drv_disp_os.h"

unsigned char __DrvDispCtxBindInputPortWidthVidLayer(DrvDispCtxConfig_t *pstVidLayerCtx, short unsigned int u16InputPortCtxId, short unsigned int u16InputPortId);
unsigned char __DrvDispCtxUnBindInputPortWidthVidLayer(DrvDispCtxConfig_t *pstInputPortCtx);
unsigned char _DrvDispCtxInitDeviceContain(DrvDispCtxContain_t *pDispContain);
void _DrvDispCtxDeInitDeviceContain(DrvDispCtxContain_t *pDispContain);
unsigned char _DrvDispCtxInitVidLayerContain(DrvDispCtxContain_t *pDispContain);
void _DrvDispCtxDeInitVidLayerContain(DrvDispCtxContain_t *pDispContain);
unsigned char _DrvDispCtxInitInputPortContain(DrvDispCtxContain_t *pstDispContain);
void _DrvDispCtxDeInitInputPortContain(DrvDispCtxContain_t *pstDispCtxContain);
unsigned char _DrvDispCtxInitDmaContain(DrvDispCtxContain_t *pDispContain);
void _DrvDispCtxDeInitDmaContain(DrvDispCtxContain_t *pDispCtxContain);
unsigned char _DrvDispCtxInitHalHwContain(DrvDispCtxContain_t *pDispContain);
void _DrvDispCtxDeInitHalHwContain(DrvDispCtxContain_t *pDispCtxContain);
unsigned char _DrvDispCtxAllocDevContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx);
unsigned char _DrvDispCtxFreeDevContain(DrvDispCtxConfig_t *pCtx);
unsigned char _DrvDispCtxAllocVidLayerContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx);
unsigned char _DrvDispCtxFreeVidLayerContain(DrvDispCtxConfig_t *pCtx);
unsigned char _DrvDispCtxAllocInputPortContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx);
unsigned char _DrvDispCtxFreeInputPortContain(DrvDispCtxConfig_t *pCtx);
unsigned char _DrvDispCtxAllocDmaContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx);
unsigned char _DrvDispCtxFreeDmaContain(DrvDispCtxConfig_t *pCtx);
unsigned char DrvDispCtxInit(void);
unsigned char DrvDispCtxDeInit(void);
unsigned char DrvDispCtxAllocate(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx);
unsigned char DrvDispCtxFree(DrvDispCtxConfig_t *pCtx);
unsigned char DrvDispCtxIsAllFree(void);
unsigned char DrvDispCtxSetCurCtx(DrvDispCtxConfig_t *pCtx, long unsigned int u32Idx);
unsigned char DrvDispCtxGetCurCtx(DrvDispCtxType_e enCtxType, long unsigned int u32Idx, DrvDispCtxConfig_t **pCtx);
#define _DRV_DISP_CTX_C_

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define HAL_DISP_CTX_MAX_INST  1
#define HAL_DISP_DEVICE_MAX    1
#define HAL_DISP_VIDLAYER_MAX  1
#define HAL_DISP_INPUTPORT_MAX 1
#define HAL_DISP_DMA_MAX       1

DrvDispCtxContain_t gstDispCtxContainTbl[2];
unsigned char gbDispCtxInit = 0;

DrvDispCtxConfig_t *pgstCurDispDevCtx[1];
DrvDispCtxConfig_t *pgstCurVidLayerCtx[1];
DrvDispCtxConfig_t *pgstCurInputPortCtx[1];
DrvDispCtxConfig_t *pgstCurDmaCtx[0];

unsigned char __DrvDispCtxBindInputPortWidthVidLayer(DrvDispCtxConfig_t *pstVidLayerCtx, short unsigned int u16InputPortCtxId, short unsigned int u16InputPortId)
{
    DrvDispCtxVideoLayerContain_t *pDVar2;
    char *pcVar3;
    DrvDispCtxInputPortContain_t *pDVar5;
    int iVar6;

    if (pstVidLayerCtx->enCtxType == E_DISP_CTX_TYPE_VIDLAYER)
    {
        if (((u16InputPortCtxId) != 1) && (u16InputPortId == 0))
        {
            pDVar2 = pstVidLayerCtx->pstCtxContain->pstVidLayerContain[pstVidLayerCtx->u32Idx];
            pDVar5 = pstVidLayerCtx->pstCtxContain->pstInputPortContain[(u16InputPortCtxId)];
            iVar6 = _gu32DispDbgLevel << 0x1c;
            pDVar2->pstInputPortContain[0] = pDVar5;
            pDVar5->pstVidLayerContain = pDVar2;
            if (iVar6 >= 0)
                return 1;
            CamOsPrintf("\0017%s %d, VideCtxId=%ld, VideId=%ld,(%p), InputPortCtxId:%d, InputPortId:%d,(%p)\n", __FUNCTION__, 0x48, pstVidLayerCtx->u32Idx, pDVar2->u32VidLayerId, pDVar2, (u16InputPortCtxId), 0, pDVar5);
            return 1;
        }
        pcVar3 = "VIDLAYER";
    }
    else if (pstVidLayerCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pcVar3 = "DEVICE";
    }
    else if (pstVidLayerCtx->enCtxType != E_DISP_CTX_TYPE_INPUTPORT)
    {
        pcVar3 = "DMA";
        if (pstVidLayerCtx->enCtxType != E_DISP_CTX_TYPE_DMA)
            pcVar3 = "UNKNOWN";
    }
    else
        pcVar3 = "INPUTPORT";
    CamOsPrintf("\x1b[1;31m%s %d, Ctx Type is Err %s, \n\x1b[m", __FUNCTION__, 0x50, pcVar3);
    return 0;
}

unsigned char __DrvDispCtxUnBindInputPortWidthVidLayer(DrvDispCtxConfig_t *pstInputPortCtx)
{
    unsigned char bRet = TRUE;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    DrvDispCtxInputPortContain_t *pstInputPortContain;

    if (pstInputPortCtx->enCtxType == E_DISP_CTX_TYPE_INPUTPORT)
    {
        pstInputPortContain = pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32Idx];
        pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
        pstVidLayerContain->pstInputPortContain[pstInputPortContain->u32PortId] = NULL;
        pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32Idx]->pstVidLayerContain = NULL;
        DISP_DBG(DISP_DBG_LEVEL_CTX, "%s %d, VideLayerId=%ld, InputPortCtxId:%d, InputPortId:%ld\n", __FUNCTION__, 101, pstVidLayerContain->u32VidLayerId, pstInputPortCtx->u32Idx, pstInputPortContain->u32PortId);
    }
    else
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Ctx Type is Err %s, \n", __FUNCTION__, 110, PARSING_CTX_TYPE(pstInputPortCtx->enCtxType));
    }
    return bRet;
}

unsigned char _DrvDispCtxInitDeviceContain(DrvDispCtxContain_t *pDispContain)
{
    DrvDispCtxDeviceContain_t *pDVar1;

    pDispContain->bDevUsed[0] = 0;
    pDVar1 = DrvDispOsMemAlloc(0xc0);
    pDispContain->pstDevContain[0] = pDVar1;
    if (pDVar1 != NULL)
        return pDVar1 != NULL;
    CamOsPrintf("\x1b[1;31m%s %d, Alloc Device Contain Fail\n\x1b[m", __FUNCTION__, 0x81);
    return pDVar1 != NULL;
}

void _DrvDispCtxDeInitDeviceContain(DrvDispCtxContain_t *pDispContain)
{
    if (pDispContain->pstDevContain[0] != NULL)
    {
        DrvDispOsMemRelease(pDispContain->pstDevContain[0]);
        pDispContain->pstDevContain[0] = NULL;
        pDispContain->bDevUsed[0] = 0;
    }
}

unsigned char _DrvDispCtxInitVidLayerContain(DrvDispCtxContain_t *pDispContain)
{
    DrvDispCtxVideoLayerContain_t *pDVar1;

    pDispContain->bVidLayerUsed[0] = 0;
    pDVar1 = DrvDispOsMemAlloc(0x2c);
    pDispContain->pstVidLayerContain[0] = pDVar1;
    if (pDVar1 != NULL)
        return pDVar1 != NULL;
    CamOsPrintf("\x1b[1;31m%s %d, Alloc VidLayer Contain Fail\n\x1b[m", __FUNCTION__, 0xa3);
    return pDVar1 != NULL;
}

void _DrvDispCtxDeInitVidLayerContain(DrvDispCtxContain_t *pDispContain)
{
    if (pDispContain->pstVidLayerContain[0] != NULL)
    {
        DrvDispOsMemRelease(pDispContain->pstVidLayerContain[0]);
        pDispContain->pstVidLayerContain[0] = NULL;
        pDispContain->bVidLayerUsed[0] = 0;
    }
}

unsigned char _DrvDispCtxInitInputPortContain(DrvDispCtxContain_t *pstDispContain)
{
    DrvDispCtxInputPortContain_t *pDVar1;

    pstDispContain->bInputPortUsed[0] = 0;
    pDVar1 = DrvDispOsMemAlloc(0x78);
    pstDispContain->pstInputPortContain[0] = pDVar1;
    if (pDVar1 != NULL)
        return pDVar1 != NULL;
    CamOsPrintf("\x1b[1;31m%s %d, Alloc InputPort Contain Fail\n\x1b[m", __FUNCTION__, 0xc4);
    return pDVar1 != NULL;
}

void _DrvDispCtxDeInitInputPortContain(DrvDispCtxContain_t *pstDispCtxContain)
{
    if (pstDispCtxContain->pstInputPortContain[0] != NULL)
    {
        DrvDispOsMemRelease(pstDispCtxContain->pstInputPortContain[0]);
        pstDispCtxContain->pstInputPortContain[0] = NULL;
        pstDispCtxContain->bInputPortUsed[0] = 0;
    }
}

unsigned char _DrvDispCtxInitDmaContain(DrvDispCtxContain_t *pDispContain)
{
    return TRUE;
}


void _DrvDispCtxDeInitDmaContain(DrvDispCtxContain_t *pDispCtxContain)
{
}


unsigned char _DrvDispCtxInitHalHwContain(DrvDispCtxContain_t *pDispContain)
{
    return TRUE;
}


void _DrvDispCtxDeInitHalHwContain(DrvDispCtxContain_t *pDispCtxContain)
{
    if (pDispCtxContain->pstHalHwContain)
    {
        DrvDispOsMemRelease(pDispCtxContain->pstHalHwContain);
        pDispCtxContain->pstHalHwContain = NULL;
    }
}

unsigned char _DrvDispCtxAllocDevContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx)
{
    DrvDispCtxConfig_t *pDVar1;
    u8 *puVar2;
    u32 uVar3;
    int iVar4;

    iVar4 = (gstDispCtxContainTbl[0].bDevUsed[0] == 0) ? 0 : 2;
    if (gstDispCtxContainTbl[1].bDevUsed[0] == 0)
    {
        iVar4 = 1;
    }
    else if ((iVar4 == 2) || (gstDispCtxContainTbl[0].bDevUsed[0] != 0))
    {
        puVar2 = "\x1b[1;31m%s %d, Alloc Dev Contain Fail\n\x1b[m";
        uVar3 = 0x149;
        *pCtx = NULL;
        CamOsPrintf(puVar2,__FUNCTION__,uVar3);
        return 0;
    }
    pDVar1 = DrvDispOsMemAlloc(0xc);
    if (pDVar1 != NULL)
    {
        pDVar1->enCtxType = E_DISP_CTX_TYPE_DEVICE;
        pDVar1->u32Idx = 0;
        pDVar1->pstCtxContain = gstDispCtxContainTbl + iVar4;
        memset(gstDispCtxContainTbl[iVar4].pstDevContain[0],0,0xc0);
        pDVar1->pstCtxContain->bDevUsed[0] = 1;
        pDVar1->pstCtxContain->pstDevContain[0]->u32DevId = pstAllocCfg->u32Id;
        (pDVar1->pstCtxContain->stMemAllcCfg).alloc = (pstAllocCfg->stMemAllcCfg).alloc;
        (pDVar1->pstCtxContain->stMemAllcCfg).free = (pstAllocCfg->stMemAllcCfg).free;
        *pCtx = pDVar1;
        return 1;
    }
    *pCtx = NULL;
    uVar3 = 0x142;
    puVar2 = "\x1b[1;31m%s %d, Alloc Ctx Fail\n\x1b[m";
    CamOsPrintf(puVar2,__FUNCTION__,uVar3);
    return 0;
}

unsigned char _DrvDispCtxFreeDevContain(DrvDispCtxConfig_t *pCtx)
{
    char *pcVar2;
    DrvDispCtxType_e DVar3;

    DVar3 = pCtx->enCtxType;
    if (DVar3 == E_DISP_CTX_TYPE_DEVICE)
    {
        memset(pCtx->pstCtxContain->pstDevContain[pCtx->u32Idx],0,0xc0);
        pCtx->pstCtxContain->bDevUsed[pCtx->u32Idx] = 0;
        DrvDispOsMemRelease(pCtx);
        return 1;
    }
    if (DVar3 == E_DISP_CTX_TYPE_VIDLAYER)
    {
        pcVar2 = "VIDLAYER";
    }
    else if (DVar3 == E_DISP_CTX_TYPE_INPUTPORT)
    {
        pcVar2 = "INPUTPORT";
    }
    else
    {
        pcVar2 = "DMA";
        if (DVar3 != E_DISP_CTX_TYPE_DMA)
            pcVar2 = "UNKNOWN";
    }
    CamOsPrintf("\033[1;31m%s %d, Ctx Type Err, %s\n\033[m", __FUNCTION__, 0x15e, pcVar2);
    return 0;
}

unsigned char _DrvDispCtxAllocVidLayerContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx)
{
    DrvDispCtxConfig_t *pDVar1;
    u8 *puVar2;
    u32 uVar3;
    int iVar4;

    iVar4 = (gstDispCtxContainTbl[0].bVidLayerUsed[0] == 0) ? 0 : 2;
    if (gstDispCtxContainTbl[1].bVidLayerUsed[0] == 0)
    {
        iVar4 = 1;
    }
    else if ((iVar4 == 2) || (gstDispCtxContainTbl[0].bVidLayerUsed[0] != 0))
    {
        puVar2 = "\x1b[1;31m%s %d, Alloc VidLayer Contain Fail\n\x1b[m";
        uVar3 = 0x194;
        *pCtx = NULL;
        CamOsPrintf(puVar2,__FUNCTION__,uVar3);
        return 0;
    }
    pDVar1 = DrvDispOsMemAlloc(0xc);
    if (pDVar1 != NULL)
    {
        pDVar1->enCtxType = E_DISP_CTX_TYPE_VIDLAYER;
        pDVar1->u32Idx = 0;
        pDVar1->pstCtxContain = gstDispCtxContainTbl + iVar4;
        memset(gstDispCtxContainTbl[iVar4].pstVidLayerContain[0],0,0x2c);
        pDVar1->pstCtxContain->bVidLayerUsed[0] = 1;
        pDVar1->pstCtxContain->pstVidLayerContain[0]->u32VidLayerId = pstAllocCfg->u32Id;
        *pCtx = pDVar1;
        return 1;
    }
    *pCtx = NULL;
    uVar3 = 0x18d;
    puVar2 = "\x1b[1;31m%s %d, Alloc Ctx Fail\n\x1b[m";
    CamOsPrintf(puVar2,__FUNCTION__,uVar3);
    return 0;
}

unsigned char _DrvDispCtxFreeVidLayerContain(DrvDispCtxConfig_t *pCtx)
{
    char *pcVar2;
    DrvDispCtxType_e DVar3;

    DVar3 = pCtx->enCtxType;
    if (DVar3 == E_DISP_CTX_TYPE_VIDLAYER)
    {
        memset(pCtx->pstCtxContain->pstVidLayerContain[pCtx->u32Idx],0,0x2c);
        pCtx->pstCtxContain->bVidLayerUsed[pCtx->u32Idx] = 0;
        DrvDispOsMemRelease(pCtx);
        return 1;
    }
    if (DVar3 == E_DISP_CTX_TYPE_DEVICE)
    {
        pcVar2 = "DEVICE";
    }
    else if (DVar3 == E_DISP_CTX_TYPE_INPUTPORT)
    {
        pcVar2 = "INPUTPORT";
    }
    else
    {
        pcVar2 = "DMA";
        if (DVar3 != E_DISP_CTX_TYPE_DMA)
            pcVar2 = "UNKNOWN";
    }
    CamOsPrintf("\033[1;31m%s %d, Ctx Type Err, %s\n\033[m", __FUNCTION__, 0x1a9, pcVar2);
    return 0;
}

unsigned char _DrvDispCtxAllocInputPortContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx)
{
    DrvDispCtxConfig_t *pPtr;
    u8 *puVar2;
    u32 uVar3;
    int iVar4;

    iVar4 = (gstDispCtxContainTbl[0].bInputPortUsed[0] == 0) ? 0 : 2;
    if (gstDispCtxContainTbl[1].bInputPortUsed[0] == 0)
    {
        iVar4 = 1;
    }
    else if ((iVar4 == 2) || (gstDispCtxContainTbl[0].bInputPortUsed[0] != 0))
    {
        puVar2 = "\x1b[1;31m%s %d, Alloc InputPort Contain Fail\n\x1b[m";
        uVar3 = 0x1ea;
        *pCtx = NULL;
        CamOsPrintf(puVar2,"_DrvDispCtxAllocInputPortContain",uVar3);
        return 0;
    }
    pPtr = DrvDispOsMemAlloc(0xc);
    if (pPtr != NULL)
    {
        pPtr->enCtxType = E_DISP_CTX_TYPE_INPUTPORT;
        pPtr->u32Idx = 0;
        pPtr->pstCtxContain = gstDispCtxContainTbl + iVar4;
        memset(gstDispCtxContainTbl[iVar4].pstInputPortContain[0],0,0x78);
        if ((__DrvDispCtxBindInputPortWidthVidLayer (pstAllocCfg->pstBindCtx,0,pstAllocCfg->u32Id)) != 0)
        {
            pPtr->pstCtxContain->bInputPortUsed[0] = 1;
            pPtr->pstCtxContain->pstInputPortContain[0]->u32PortId = pstAllocCfg->u32Id;
            *pCtx = pPtr;
            return 1;
        }
        DrvDispOsMemRelease(pPtr);
        uVar3 = 0x1dc;
        puVar2 = "\x1b[1;31m%s %d, Bind Fail\n\x1b[m";
        *pCtx = NULL;
        CamOsPrintf(puVar2,"_DrvDispCtxAllocInputPortContain",uVar3);
        return 0;
    }
    *pCtx = NULL;
    CamOsPrintf("\x1b[1;31m%s %d, Alloc Ctx Fail\n\x1b[m", __FUNCTION__, 0x1e3);
    return 0;
}

unsigned char _DrvDispCtxFreeInputPortContain(DrvDispCtxConfig_t *pCtx)
{
    u8 uVar1;
    DrvDispCtxType_e DVar2;
    char *pcVar3;

    DVar2 = pCtx->enCtxType;
    if (DVar2 == E_DISP_CTX_TYPE_INPUTPORT)
    {
        uVar1 = __DrvDispCtxUnBindInputPortWidthVidLayer(pCtx);
        if (uVar1 != 0)
        {
            uVar1 = 1;
            memset(pCtx->pstCtxContain->pstInputPortContain[pCtx->u32Idx],0,0x78);
            pCtx->pstCtxContain->bInputPortUsed[pCtx->u32Idx] = 0;
            DrvDispOsMemRelease(pCtx);
        }
        else
        {
            CamOsPrintf("\033[1;31m%s %d, UnBind Fail\n\033[m", __FUNCTION__, 0x202);
            uVar1 = 0;
        }
    }
    else
    {
        if (DVar2 == E_DISP_CTX_TYPE_DEVICE)
        {
            pcVar3 = "DEVICE";
        }
        else if (DVar2 == E_DISP_CTX_TYPE_VIDLAYER)
        {
            pcVar3 = "VIDLAYER";
        }
        else
        {
            pcVar3 = "DMA";
            if (DVar2 != E_DISP_CTX_TYPE_DMA)
                pcVar3 = "UNKNOWN";
        }
        uVar1 = 0;
        CamOsPrintf("\033[1;31m%s %d, Ctx Type Err, %s\n\033[m", __FUNCTION__, 0x208, pcVar3);
    }
    return uVar1;
}

unsigned char _DrvDispCtxAllocDmaContain(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx)
{
    *pCtx = NULL;
    CamOsPrintf("\033[1;31m%s %d, Alloc Dma Contain Fail\n\033[m", __FUNCTION__, 0x23f);
    return 0;
}

unsigned char _DrvDispCtxFreeDmaContain(DrvDispCtxConfig_t *pCtx)
{
    unsigned char bRet = TRUE;

    if (pCtx->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        memset(pCtx->pstCtxContain->pstDmaContain[pCtx->u32Idx], 0, sizeof(DrvDispCtxDmaContain_t));
        pCtx->pstCtxContain->bDmaUsed[pCtx->u32Idx] = FALSE;
        DrvDispOsMemRelease(pCtx);
    }
    else
    {
        bRet = FALSE;
        DISP_ERR("%s %d, Ctx Type Err, %s\n", __FUNCTION__, 595, PARSING_CTX_TYPE(pCtx->enCtxType));
    }
    return bRet;
}

unsigned char DrvDispCtxInit(void)
{
    u8 uVar1;
    DrvDispCtxContain_t *pstDispCtxContain;

    pstDispCtxContain = gstDispCtxContainTbl;
    if (gbDispCtxInit == 1)
        return 1;
    HalDispIfInit();
    uVar1 = _DrvDispCtxInitDeviceContain(gstDispCtxContainTbl);
    if (uVar1 == 0)
    {
        pstDispCtxContain = gstDispCtxContainTbl;
        goto LAB_00048eec;
    }
    uVar1 = _DrvDispCtxInitVidLayerContain(gstDispCtxContainTbl);
    if (uVar1 != 0)
    {
        uVar1 = _DrvDispCtxInitInputPortContain(gstDispCtxContainTbl);
        if (uVar1 != 0)
        {
            gstDispCtxContainTbl[0].stMemAllcCfg.alloc = (pDispCtxMemAlloc)0x0;
            gstDispCtxContainTbl[0].stMemAllcCfg.free = (pDispCtxMemFree)0x0;
            uVar1 = _DrvDispCtxInitDeviceContain(gstDispCtxContainTbl + 1);
            if (uVar1 == 0)
            {
                pstDispCtxContain = gstDispCtxContainTbl + 1;
                goto LAB_00048eec;
            }
            uVar1 = _DrvDispCtxInitVidLayerContain(gstDispCtxContainTbl + 1);
            if (uVar1 == 0)
            {
                pstDispCtxContain = gstDispCtxContainTbl + 1;
                goto LAB_00048f0c;
            }
            uVar1 = _DrvDispCtxInitInputPortContain(gstDispCtxContainTbl + 1);
            if (uVar1 != 0)
            {
                gstDispCtxContainTbl[1].stMemAllcCfg.alloc = (pDispCtxMemAlloc)0x0;
                gstDispCtxContainTbl[1].stMemAllcCfg.free = (pDispCtxMemFree)0x0;
                gbDispCtxInit = 1;
                return 1;
            }
            pstDispCtxContain = gstDispCtxContainTbl + 1;
        }
        _DrvDispCtxDeInitInputPortContain(pstDispCtxContain);
    }
LAB_00048f0c:
    _DrvDispCtxDeInitVidLayerContain(pstDispCtxContain);
LAB_00048eec:
    _DrvDispCtxDeInitDeviceContain(pstDispCtxContain);
    gbDispCtxInit = 1;
    return 0;
}

unsigned char DrvDispCtxDeInit(void)
{
    bool bVar1;

    bVar1 = gbDispCtxInit == 0;
    if (!bVar1)
    {
        _DrvDispCtxDeInitHalHwContain(gstDispCtxContainTbl);
        _DrvDispCtxDeInitInputPortContain(gstDispCtxContainTbl);
        _DrvDispCtxDeInitVidLayerContain(gstDispCtxContainTbl);
        _DrvDispCtxDeInitDeviceContain(gstDispCtxContainTbl);
        gstDispCtxContainTbl[0].stMemAllcCfg.alloc = (pDispCtxMemAlloc)0x0;
        gstDispCtxContainTbl[0].stMemAllcCfg.free = (pDispCtxMemFree)0x0;
        _DrvDispCtxDeInitHalHwContain(gstDispCtxContainTbl + 1);
        _DrvDispCtxDeInitInputPortContain(gstDispCtxContainTbl + 1);
        _DrvDispCtxDeInitVidLayerContain(gstDispCtxContainTbl + 1);
        _DrvDispCtxDeInitDeviceContain(gstDispCtxContainTbl + 1);
        gstDispCtxContainTbl[1].stMemAllcCfg.alloc = (pDispCtxMemAlloc)0x0;
        gstDispCtxContainTbl[1].stMemAllcCfg.free = (pDispCtxMemFree)0x0;
        pgstCurDispDevCtx[0] = NULL;
        pgstCurVidLayerCtx[0] = NULL;
        pgstCurInputPortCtx[0] = NULL;
        HalDispIfDeInit();
        gbDispCtxInit = 0;
    }
    else
        CamOsPrintf("\033[1;31m%s %d, Ctx not Init\n\033[m", __FUNCTION__, 0x2ad);
    return !bVar1;
}

unsigned char DrvDispCtxAllocate(DrvDispCtxAllocConfig_t *pstAllocCfg, DrvDispCtxConfig_t **pCtx)
{
    DrvDispCtxType_e DVar2;

    DVar2 = pstAllocCfg->enType;
    if (DVar2 == E_DISP_CTX_TYPE_DEVICE)
        return _DrvDispCtxAllocDevContain(pstAllocCfg,pCtx);
    if (DVar2 == E_DISP_CTX_TYPE_VIDLAYER)
        return _DrvDispCtxAllocVidLayerContain(pstAllocCfg,pCtx);
    if (DVar2 == E_DISP_CTX_TYPE_INPUTPORT)
        return _DrvDispCtxAllocInputPortContain(pstAllocCfg,pCtx);
    if (DVar2 == E_DISP_CTX_TYPE_DMA)
        return _DrvDispCtxAllocDmaContain(pstAllocCfg,pCtx);
    CamOsPrintf("\033[1;31m%s %d, Alloc Type is Err %s\n\033[m", __FUNCTION__, 0x2ef, "UNKNOWN");
    return 0;
}

unsigned char DrvDispCtxFree(DrvDispCtxConfig_t *pCtx)
{
    DrvDispCtxType_e DVar2;

    DVar2 = pCtx->enCtxType;
    if (DVar2 == E_DISP_CTX_TYPE_DEVICE)
        return _DrvDispCtxFreeDevContain(pCtx);
    if (DVar2 == E_DISP_CTX_TYPE_VIDLAYER)
        return _DrvDispCtxFreeVidLayerContain(pCtx);
    if (DVar2 == E_DISP_CTX_TYPE_INPUTPORT)
        return _DrvDispCtxFreeInputPortContain(pCtx);
    if (DVar2 == E_DISP_CTX_TYPE_DMA)
        return _DrvDispCtxFreeDmaContain(pCtx);
    CamOsPrintf("\033[1;31m%s %d, Alloc Type is Err %s\n\033[m", __FUNCTION__, 0x30e, "UNKNOWN");
    return 0;
}

unsigned char DrvDispCtxIsAllFree(void)
{
    u8 auVar1;

    auVar1 = gstDispCtxContainTbl[0].bDevUsed[0];
    if ((gstDispCtxContainTbl[0].bInputPortUsed[0] == 0 && (gstDispCtxContainTbl[0].bVidLayerUsed[0] == 0 && gstDispCtxContainTbl[0].bDevUsed[0] == 0)) && ((gstDispCtxContainTbl[1].bDevUsed[0] == 0 && gstDispCtxContainTbl[1].bVidLayerUsed[0] == 0) && gstDispCtxContainTbl[1].bInputPortUsed[0] == 0))
        auVar1 = 1;
    if (gstDispCtxContainTbl[0].bInputPortUsed[0] == 0 && gstDispCtxContainTbl[0].bVidLayerUsed[0] == 0 && gstDispCtxContainTbl[0].bDevUsed[0] == 0 && gstDispCtxContainTbl[1].bDevUsed[0] == 0 && gstDispCtxContainTbl[1].bVidLayerUsed[0] == 0 && gstDispCtxContainTbl[1].bInputPortUsed[0] == 0)
        return auVar1;
    return 0;
}

unsigned char DrvDispCtxSetCurCtx(DrvDispCtxConfig_t *pCtx, long unsigned int u32Idx)
{
    char *pcVar2;

    if (pCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        if (u32Idx == 0)
        {
            pgstCurDispDevCtx[0] = pCtx;
            return 1;
        }
        pcVar2 = "DEVICE";
    }
    else if (pCtx->enCtxType == E_DISP_CTX_TYPE_VIDLAYER)
    {
        if (u32Idx == 0)
        {
            pgstCurVidLayerCtx[0] = pCtx;
            return 1;
        }
        pcVar2 = "VIDLAYER";
    }
    else if (pCtx->enCtxType == E_DISP_CTX_TYPE_INPUTPORT)
    {
        if (u32Idx == 0)
        {
            pgstCurInputPortCtx[0] = pCtx;
            return 1;
        }
        pcVar2 = "INPUTPORT";
    }
    else
    {
        pcVar2 = "DMA";
        if (pCtx->enCtxType != E_DISP_CTX_TYPE_DMA)
            pcVar2 = "UNKNOWN";
    }
    CamOsPrintf("\033[1;31m%s %d, SetCurCtx Type is Err %s\n\033[m", __FUNCTION__, 0x34b, pcVar2);
    return 0;
}

unsigned char DrvDispCtxGetCurCtx(DrvDispCtxType_e enCtxType, long unsigned int u32Idx, DrvDispCtxConfig_t **pCtx)
{
    bool bRet = TRUE;

    if (enCtxType == E_DISP_CTX_TYPE_DEVICE && u32Idx < HAL_DISP_DEVICE_MAX)
    {
        *pCtx = pgstCurDispDevCtx[u32Idx];
    }
    else if (enCtxType == E_DISP_CTX_TYPE_VIDLAYER && u32Idx < HAL_DISP_VIDLAYER_MAX)
    {
        *pCtx = pgstCurVidLayerCtx[u32Idx];
    }
    else if (enCtxType == E_DISP_CTX_TYPE_INPUTPORT && u32Idx < HAL_DISP_INPUTPORT_MAX)
    {
        *pCtx = pgstCurInputPortCtx[u32Idx];
    }
    else
    {
        bRet = FALSE;
        *pCtx = NULL;
        DISP_ERR("%s %d, GetCurCtx Fail, Type=%s, Idx=%ld\n", __FUNCTION__, 875, PARSING_CTX_TYPE(enCtxType), u32Idx);
    }
    return bRet;
}
