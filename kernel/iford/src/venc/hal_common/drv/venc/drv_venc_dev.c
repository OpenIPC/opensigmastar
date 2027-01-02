#include <linux/string.h>
#include "../../hal/iford/venc/inc/hal_venc50_firmware.h"
#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_dev.h"
#include "inc/drv_venc_ramlog.h"

#define VENC_FILE_NAME "drv_venc_dev.c"

#define DRV_VENC_DEV_MAX          1
#define DRV_VENC_MAX_WIDTH        2560
#define DRV_VENC_MAX_HEIGHT       1440
#define DRV_VENC_MAX_WIDTH_AV1    0
#define DRV_VENC_MAX_HEIGHT_AV1   0
#define DRV_VENC_REG_DUMMY_SIZE   528
#define DRV_VENC_REG_BUF_SIZE     0x2000
#define DRV_VENC_DUMP_REG_SIZE    0x300
#define DRV_VENC_FRAME_DUMP_SIZE  0x1000
#define DRV_VENC_CTRL_BUF_SIZE    0x1000
#define DRV_VENC_RAMLOG_BUF_SIZE  0x2000
#define DRV_VENC_ENTROPY_BUF_SIZE 0x20000
#define DRV_VENC_MIN_BUF_SIZE     0x2000
#define DRV_VENC_RISC_DEV_OFFSET  0x80
#define DRV_VENC_RISC_VER_OFFSET  4

#define DRV_VENC_BANK_VEN0       0xfd34c800
#define DRV_VENC_BANK_VEN1       0xfd34cc00
#define DRV_VENC_BANK_AV1        0xfd34d000
#define DRV_VENC_BANK_AVC        0xfd34d200
#define DRV_VENC_BANK_HEVC       0xfd34d300
#define DRV_VENC_BANK_UDMA       0xfd34e000
#define DRV_VENC_BANK_UDMA_CTRL  0xfd34e200
#define DRV_VENC_BANK_GPCTRL     0xfd2c5000
#define DRV_VENC_BANK_BRG_SECA2M 0xfd2c5200
#define DRV_VENC_BANK_SAD_FBCD   0xfd2d1400
#define DRV_VENC_BANK_SCDN       0xfd2d1800
#define DRV_VENC_BANK_CHIPTOP    0xfd203c00
#define DRV_VENC_BANK_MIU        0xfd202400

#define DRV_VENC_ALIGN_4K(size) (((size) + 0xfff) & ~0xfff)

#define DRV_VENC_FLUSH(pstDev, stBuf)                                                     \
    do                                                                                    \
    {                                                                                     \
        if ((pstDev)->stVencMmaCb.Flush != NULL)                                          \
        {                                                                                 \
            (pstDev)->stVencMmaCb.Flush((pstDev)->stBuf.pVirtAddr, (pstDev)->stBuf.u32Size); \
        }                                                                                 \
        else                                                                              \
        {                                                                                 \
            CamOsMemFlush((pstDev)->stBuf.pVirtAddr, (pstDev)->stBuf.u32Size);             \
        }                                                                                 \
    } while (0)

static ST_DrvVencDev *g_apstDrvVencDev[DRV_VENC_DEV_MAX];

static void *g_stDrvVencDev[1];

char _DrvVencDevCheckRegSize(void)
{
    char u8Dummy[728];

    CamOsMemset(u8Dummy,0,0x2d8);
    return u8Dummy[0];
}

ST_DrvVencDev *DrvVenc50AllocDev(uint32 u32DevId)
{
    void *apvVar1[1];

    if (u32DevId == 0)
    {
        if (g_stDrvVencDev[0] == NULL)
        {
            g_stDrvVencDev[0] = CamOsMemAlloc(0x810);
            if (g_stDrvVencDev[0] == NULL)
            {
                CamOsPrintf("[%s:%u] MemAlloc ERR\n","DrvVenc50AllocDev",0x36);
            }
            else
            {
                g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
                CamOsMemset(g_stDrvVencDev[0],0,0x810);
            }
            apvVar1[0] = g_stDrvVencDev[0];
            if (g_stDrvVencDev[0] == NULL)
                VenLogE("dev allocate fail [%s %d]\n","drv_venc_dev.c",0x39);
        }
        else
        {
            VenLogE("dev allocated [%s %d]\n","drv_venc_dev.c",0x3f);
            apvVar1[0] = g_stDrvVencDev[0];
        }
    }
    else
    {
        VenLogE("%s %d. DevId %u > maxId %u\n","drv_venc_dev.c",0x30,u32DevId,1);
        apvVar1[0] = NULL;
    }
    return apvVar1[0];
}

ST_DrvVencDev *DrvVenc50GetDev(uint32 u32DevId)
{
    void *apvVar1[1];

    apvVar1[0] = g_stDrvVencDev[0];
    if (u32DevId != 0)
    {
        VenLogE("%s %d. DevId %u > maxId %u\n","drv_venc_dev.c",0x49,u32DevId,1);
        apvVar1[0] = NULL;
    }
    return apvVar1[0];
}

void DrvVenc50ReleaseDev(uint32 u32DevId)
{
    void *p0[1];

    p0[0] = g_stDrvVencDev[0];
    if (u32DevId == 0)
    {
        if (g_stDrvVencDev[0] != NULL)
        {
            if (*(void **)((int)g_stDrvVencDev[0] + 0x7f8) != NULL)
            {
                CamOsMemRelease(*(void **)((int)g_stDrvVencDev[0] + 0x7f8));
                *(u32 *)((int)p0[0] + 0x7f8) = 0;
                g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
            }
            if (*(void **)((int)p0[0] + 0x800) != NULL)
            {
                CamOsMemRelease(*(void **)((int)p0[0] + 0x800));
                *(u32 *)((int)p0[0] + 0x800) = 0;
                g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
            }
            CamOsMemset(p0[0],0,0x810);
            CamOsMemRelease(p0[0]);
            g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
            g_stDrvVencDev[0] = NULL;
        }
    }
    else
        VenLogE("%s %d. DevId %u > maxId %u\n","drv_venc_dev.c",0x56,u32DevId,1);
}

uint32 DrvVencDevHandle2DevId(void *pDev)
{
    if (pDev != NULL && *(uint32 *)pDev != 0)
    {
        int i;

        for (i = 0; i < DRV_VENC_DEV_MAX; i++)
        {
            if (pDev == DrvVenc50GetDev(i))
            {
                return i;
            }
        }
        VenLogE("%s:%d error pDev=0x%px, default return u32DevId=0.\n", VENC_FILE_NAME, 128, pDev);
    }
    return 0;
}

E_CODEC_RET _DrvVencDevGetDefaultRegValue(ST_DrvVencDev *pstDrvVencDev)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    HalVencIosGetDefaultRegValue(pstVencIos, pstDrvVencDev->pstDefaultRegBuf);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencDevSetRiskInfo(ST_DrvVencDev *pstDrvVencDev)
{
    void *pvVar1;

    pvVar1 = pstDrvVencDev->stRiskDtcmBuf.pVirtAddr;
    CamOsMemset((void *)((int)pvVar1 + 0x80),0,0x10);
    *(u16 *)((int)pvVar1 + 0x80) = 0x101;
    *(u8 *)((int)pvVar1 + 0x82) = 1;
    *(uint16 *)((int)pvVar1 + 0x84) = pstDrvVencDev->u16RegisterNum;
    *(u32 *)((int)pvVar1 + 0x8c) = pstDrvVencDev->stDrvVencEnv.u32CurClockRate[1] / 1000;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencDevBankInit(ST_DrvVencDev *pstDrvVencDev)
{
    ST_HalVencIos *pSVar1;

    pSVar1 = pstDrvVencDev->pstVencIos;
    pSVar1->pVen0BankBase = (void *)0xfd34c800;
    pSVar1->pVen1BankBase = (void *)0xfd34cc00;
    pSVar1->pAv1BankBase = (void *)0xfd34d000;
    pSVar1->pAvcBankBase = (void *)0xfd34d200;
    pSVar1->pHevcBankBase = (void *)0xfd34d300;
    pSVar1->pEncGpCtrlBase = (void *)0xfd2c5000;
    pSVar1->pBrgSecA2mBase = (void *)0xfd2c5200;
    pSVar1->pVenSadFbcdRingBase = (void *)0xfd2d1400;
    pSVar1->pVenScndBase = (void *)0xfd2d1800;
    pSVar1->pChipTopBase = (void *)0xfd203c00;
    pSVar1->pMiuNormalWayBase = (void *)0xfd2cd200;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencDevEncGpCtrlInit(ST_DrvVencDev *pstDrvVencDev)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    HalVencIosEncGpCtrlInit(pstVencIos);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencDevEncGpCtrlDeInit(ST_DrvVencDev *pstDrvVencDev)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    HalVencIosEncGpCtrlDeInit(pstVencIos);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencDevFirmWareInit(ST_DrvVencDev *pstDrvVencDev)
{
    void *pvVar1;
    char *pcVar2;
    E_CODEC_RET EVar3;
    u32 uVar4;
    int32 (*p_Var5)(void *, uint32);
    char *v0;
    char pu8InterFaceVersion[32];

    if (((pstDrvVencDev->u64TraceDumpEvent != 0) || (pstDrvVencDev->u8TraceDumpBusEnable != 0)) || (pstDrvVencDev->u32DumpWrapEvent != 0))
        HalVencIosSetTraceDumpParams(pstDrvVencDev->pstVencIos,pstDrvVencDev->u8TraceDumpBusEnable, pstDrvVencDev->u64TraceDumpEvent,pstDrvVencDev->u32DumpWrapEvent, &pstDrvVencDev->stTraceDumpBusBuf,&pstDrvVencDev->stTraceDumpEventBuf, pstDrvVencDev->pstDefaultRegBuf);
    _DrvVencDevGetDefaultRegValue(pstDrvVencDev);
    CamOsMemcpy(pstDrvVencDev->stVencCtrlBuf.pVirtAddr,g_HalVenc50CtrlNormalBitcode,0x760);
    p_Var5 = pstDrvVencDev->stVencMmaCb.Flush;
    uVar4 = pstDrvVencDev->stVencCtrlBuf.u32Size;
    pvVar1 = pstDrvVencDev->stVencCtrlBuf.pVirtAddr;
    if (p_Var5 == NULL)
    {
        CamOsMemFlush(pvVar1,uVar4);
    }
    else
        (*p_Var5)(pvVar1,uVar4);
    CamOsMemcpy(pstDrvVencDev->stRiskItcmBuf.pVirtAddr,g_riskBitCode,0x5000);
    p_Var5 = pstDrvVencDev->stVencMmaCb.Flush;
    uVar4 = pstDrvVencDev->stRiskItcmBuf.u32Size;
    pvVar1 = pstDrvVencDev->stRiskItcmBuf.pVirtAddr;
    if (p_Var5 == NULL)
    {
        CamOsMemFlush(pvVar1,uVar4);
    }
    else
        (*p_Var5)(pvVar1,uVar4);
    CamOsMemcpy(pstDrvVencDev->stRiskDtcmBuf.pVirtAddr,g_riskBitCode + 0x3800,0x1800);
    _DrvVencDevSetRiskInfo(pstDrvVencDev);
    v0 = (char *)((int)pstDrvVencDev->stRiskDtcmBuf.pVirtAddr + 4);
    CamOsSprintf(pu8InterFaceVersion,"if ver[%s].","0001");
    VenLogOut("%s\n",v0);
    pcVar2 = CamOsStrstr(v0,pu8InterFaceVersion);
    if (pcVar2 == NULL)
    {
        VenLogE("!!!check_fw if version fail!!! %s vs %s\n",v0,pu8InterFaceVersion);
        EVar3 = E_CODEC_RET_FAIL;
    }
    else
    {
        p_Var5 = pstDrvVencDev->stVencMmaCb.Flush;
        pvVar1 = pstDrvVencDev->stRiskDtcmBuf.pVirtAddr;
        uVar4 = pstDrvVencDev->stRiskDtcmBuf.u32Size;
        if (p_Var5 == NULL)
        {
            CamOsMemFlush(pvVar1,uVar4);
        }
        else
            (*p_Var5)(pvVar1,uVar4);
        HalVencIosFirmWareInit(pstDrvVencDev->pstVencIos,&pstDrvVencDev->stVencCtrlBuf,&pstDrvVencDev->stRiskItcmBuf ,&pstDrvVencDev->stRiskDtcmBuf,&pstDrvVencDev->stRamLogBuf, pstDrvVencDev->pstDefaultRegBuf,0x76);
        EVar3 = E_CODEC_RET_SUCCESS;
    }
    return EVar3;
}

E_CODEC_RET _DrvVencDevCdfTableInit(ST_DrvVencDev *pstDrvVencDev)
{
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET _DrvVencDevFirmWareRelease(ST_DrvVencDev *pstDrvVencDev)
{
    return HalVencIosFirmWareDeInit(pstDrvVencDev->pstVencIos);
}

E_CODEC_RET DrvVencDevFire(ST_DrvVencDev *pstDrvVencDev, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    E_CODEC_RET eRet;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d]release with pstDrvVencDev = NULL\n", __FUNCTION__, 0x1d6);
        return E_CODEC_RET_FAIL;
    }
    CamOsMutexLock(&pstDrvVencDev->stDevHwMutex);
    eRet = HalVencIosFire(pstDrvVencDev->pstVencIos, pstSeqParam, pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
        VenLogE("[%s_%d]HalVencDevFire fail\n", __FUNCTION__, 0x1de);
    CamOsMutexUnlock(&pstDrvVencDev->stDevHwMutex);
    return eRet;
}

E_CODEC_RET DrvVencDevDone(ST_DrvVencDev *pstDrvVencDev, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    if (pstDrvVencDev == NULL)
    {
        VenLogE("%s %d. release with pstDrvVencDev = NULL\n", __FUNCTION__, 0x1f0);
        return E_CODEC_RET_FAIL;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencDevStreamOff(ST_DrvVencDev *pstDrvVencDev)
{
    E_CODEC_RET eRet;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("%s %d. release with pstDrvVencDev = NULL\n", __FUNCTION__, 0x200);
        return E_CODEC_RET_FAIL;
    }
    eRet = HalVencIosStreamOff(pstDrvVencDev->pstVencIos);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencIosStreamOff fail\n", __FUNCTION__, 0x207);
    }
    return eRet;
}

E_CODEC_RET DrvVencDev50Init(ST_DrvVencDev *pstDrvVencDev)
{
    _DrvVencDevBankInit(pstDrvVencDev);
    _DrvVencDevEncGpCtrlInit(pstDrvVencDev);
    _DrvVencDevFirmWareInit(pstDrvVencDev);
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET DrvVencDev50Release(ST_DrvVencDev *pstDrvVencDev)
{
    ST_VencMiuProtectAttr *pMmaHeapName;
    E_CODEC_RET EVar1;
    ST_VencBuf *pBuf;

    pMmaHeapName = DrvVenc50MmaGetST_VencMiuProtectAttr();
    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d]release with pstDrvVencDev = NULL\n","DrvVencDev50Release",0x221);
        EVar1 = E_CODEC_RET_FAIL;
    }
    else
    {
        pBuf = &pstDrvVencDev->stRegBuf;
        DrvVencRamlogUnRegist(pstDrvVencDev);
        _DrvVencDevEncGpCtrlDeInit(pstDrvVencDev);
        _DrvVencDevFirmWareRelease(pstDrvVencDev);
        if (pMmaHeapName->bMiuProtectHeapValid == 0)
        {
            DrvVenc50FreeBuf(pstDrvVencDev,0xffffffff,pBuf,NULL);
        }
        else
        {
            DrvVenc50FreeBuf(pstDrvVencDev,0xffffffff,pBuf,pMmaHeapName->u8MMAHeapName);
            DrvVenc50MmaMiuProtectDisable(&pstDrvVencDev->stVencMmaCb);
        }
        if (pstDrvVencDev->pstDefaultRegBuf == NULL)
        {
            CamOsPrintf("[%s:%u] MemFree ERR\n","DrvVencDev50Release",0x235);
        }
        else
        {
            CamOsMemRelease(pstDrvVencDev->pstDefaultRegBuf);
            g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
        }
        EVar1 = E_CODEC_RET_SUCCESS;
        pstDrvVencDev->pstDefaultRegBuf = NULL;
        CamOsMemset(pBuf,0,0x18);
        CamOsMemset(&pstDrvVencDev->stVencCtrlBuf,0,0x18);
        CamOsMemset(&pstDrvVencDev->stRiskItcmBuf,0,0x18);
        CamOsMemset(&pstDrvVencDev->stRiskDtcmBuf,0,0x18);
        CamOsMemset(&pstDrvVencDev->stEntropyBuf1,0,0x18);
        HalVencIosRelease(pstDrvVencDev->pstVencIos);
        pstDrvVencDev->pstVencIos = NULL;
        pstDrvVencDev->enNeedCmdq = E_VENC_CMDQ_OFF;
        CamOsMutexDestroy((void **)pstDrvVencDev);
        CamOsMutexDestroy(&pstDrvVencDev->stDevHwMutex);
    }
    return EVar1;
}

E_CODEC_RET DrvVencDevInit(ST_DrvVencDev *pstDrvVencDev, uint32 u32DevId)
{
    E_CODEC_RET EVar1;
    char *pu8Fmt;
    ST_VencMiuProtectAttr *pMmaHeapName;
    char *pcVar2;
    u32 uVar3;
    uint32 uVar4;
    void *pvVar5;
    u32 uVar6;
    uint32 uVar7;
    u32 uVar8;
    uint32 uVar9;
    int iVar10;
    u32 uVar11;
    u32 uVar12;
    ST_VencBuf stTempRegBuf;

    EVar1 = HalVencIosAcquire(&pstDrvVencDev->pstVencIos);
    if (EVar1 == E_CODEC_RET_SUCCESS)
    {
        CamOsMutexInit((void **)pstDrvVencDev);
        CamOsMutexInit(&pstDrvVencDev->stDevHwMutex);
        pstDrvVencDev->s8SliceDoneCtxId = -1;
        if ((pstDrvVencDev->u16MaxWidth[0] == 0) || (pstDrvVencDev->u16MaxHeight[0] == 0))
        {
            pstDrvVencDev->u16MaxWidth[0] = 0xf00;
            pstDrvVencDev->u16MaxHeight[0] = 0x880;
        }
        if ((pstDrvVencDev->u16MaxWidth[1] == 0) || (pstDrvVencDev->u16MaxHeight[1] == 0))
        {
            pstDrvVencDev->u16MaxWidth[1] = 0;
            pstDrvVencDev->u16MaxHeight[1] = 0;
        }
        pMmaHeapName = DrvVenc50MmaGetST_VencMiuProtectAttr();
        uVar3 = (u32)g_u16VenMiuPChn;
        pMmaHeapName->u32VencMaxMiuProtectChn = uVar3;
        uVar4 = uVar3 * 0x1000;
        pstDrvVencDev->stRegBuf.u32Size = uVar4;
        uVar7 = pMmaHeapName->u32VencMaxMiuProtectChn * 0x300;
        pstDrvVencDev->stDumpRegBuf.u32Size = uVar7;
        uVar9 = pMmaHeapName->u32VencMaxMiuProtectChn;
        pstDrvVencDev->stVencCtrlBuf.u32Size = 0x1000;
        pstDrvVencDev->stRiskItcmBuf.u32Size = 0x3800;
        uVar9 = uVar9 * 0x1000;
        pstDrvVencDev->stRiskDtcmBuf.u32Size = 0x1800;
        pstDrvVencDev->stFrameDumpBuf.u32Size = uVar9;
        stTempRegBuf.u32Size = (uVar7 + uVar4 + 0x28fff + uVar9) & 0xfffff000;
        pstDrvVencDev->stRamLogBuf.u32Size = 0x2000;
        pstDrvVencDev->stEntropyBuf1.u32Size = 0x20000;
        if (stTempRegBuf.u32Size < 0x2000)
            stTempRegBuf.u32Size = 0x2000;
        pMmaHeapName->u32MaxMiuProtectHeapSize = stTempRegBuf.u32Size;
        DrvVenc50MmaMiuProtectEnable(&pstDrvVencDev->stVencMmaCb);
        if (pMmaHeapName->bMiuProtectHeapValid == 0)
            pMmaHeapName = NULL;
        EVar1 = DrvVenc50AllocateBuf(pstDrvVencDev,0xffffffff,&stTempRegBuf,pMmaHeapName->u8MMAHeapName,"ven_id1", 1);
        if (EVar1 == E_CODEC_RET_SUCCESS)
        {
            CamOsMemset(stTempRegBuf.pVirtAddr,0,stTempRegBuf.u32Size);
            pstDrvVencDev->stRegBuf.pVirtAddr = stTempRegBuf.pVirtAddr;
            pstDrvVencDev->stRegBuf.u64PhyAddr = stTempRegBuf.u64PhyAddr;
            uVar11 = pstDrvVencDev->stRegBuf.u32Size;
            uVar3 = (u32)stTempRegBuf.u64PhyAddr + uVar11;
            pstDrvVencDev->stDumpRegBuf.pVirtAddr = (void *)((int)stTempRegBuf.pVirtAddr + uVar11);
            pstDrvVencDev->stRegBuf.u32Stride = stTempRegBuf.u32Stride;
            iVar10 = *(u32 *)((char *)&stTempRegBuf.u64PhyAddr + 4) + (u32)((u32)((u32)stTempRegBuf.u64PhyAddr) + (u32)(uVar11) < (u32)((u32)stTempRegBuf.u64PhyAddr));
            *(u32 *)&pstDrvVencDev->stDumpRegBuf.u64PhyAddr = uVar3;
            *(int *)((int)&pstDrvVencDev->stDumpRegBuf.u64PhyAddr + 4) = iVar10;
            uVar12 = pstDrvVencDev->stDumpRegBuf.u32Size;
            pstDrvVencDev->stDumpRegBuf.u32Stride = stTempRegBuf.u32Stride;
            uVar8 = uVar3 + uVar12;
            pvVar5 = (void *)((int)((int)stTempRegBuf.pVirtAddr + uVar11) + uVar12);
            pstDrvVencDev->stFrameDumpBuf.pVirtAddr = pvVar5;
            iVar10 = iVar10 + (u32)((u32)(uVar3) + (u32)(uVar12) < (u32)(uVar3));
            *(u32 *)&pstDrvVencDev->stFrameDumpBuf.u64PhyAddr = uVar8;
            *(int *)((int)&pstDrvVencDev->stFrameDumpBuf.u64PhyAddr + 4) = iVar10;
            uVar11 = pstDrvVencDev->stFrameDumpBuf.u32Size;
            pstDrvVencDev->stFrameDumpBuf.u32Stride = stTempRegBuf.u32Stride;
            uVar3 = uVar8 + uVar11;
            pvVar5 = (void *)((int)pvVar5 + uVar11);
            pstDrvVencDev->stVencCtrlBuf.pVirtAddr = pvVar5;
            iVar10 = iVar10 + (u32)((u32)(uVar8) + (u32)(uVar11) < (u32)(uVar8));
            *(u32 *)&pstDrvVencDev->stVencCtrlBuf.u64PhyAddr = uVar3;
            *(int *)((int)&pstDrvVencDev->stVencCtrlBuf.u64PhyAddr + 4) = iVar10;
            uVar11 = pstDrvVencDev->stVencCtrlBuf.u32Size;
            pstDrvVencDev->stVencCtrlBuf.u32Stride = stTempRegBuf.u32Stride;
            uVar8 = uVar3 + uVar11;
            pvVar5 = (void *)((int)pvVar5 + uVar11);
            pstDrvVencDev->stRiskItcmBuf.pVirtAddr = pvVar5;
            iVar10 = iVar10 + (u32)((u32)(uVar3) + (u32)(uVar11) < (u32)(uVar3));
            *(u32 *)&pstDrvVencDev->stRiskItcmBuf.u64PhyAddr = uVar8;
            *(int *)((int)&pstDrvVencDev->stRiskItcmBuf.u64PhyAddr + 4) = iVar10;
            uVar11 = pstDrvVencDev->stRiskItcmBuf.u32Size;
            pstDrvVencDev->stRiskItcmBuf.u32Stride = stTempRegBuf.u32Stride;
            uVar3 = uVar8 + uVar11;
            pvVar5 = (void *)((int)pvVar5 + uVar11);
            pstDrvVencDev->stRiskDtcmBuf.pVirtAddr = pvVar5;
            iVar10 = iVar10 + (u32)((u32)(uVar8) + (u32)(uVar11) < (u32)(uVar8));
            *(u32 *)&pstDrvVencDev->stRiskDtcmBuf.u64PhyAddr = uVar3;
            *(int *)((int)&pstDrvVencDev->stRiskDtcmBuf.u64PhyAddr + 4) = iVar10;
            uVar11 = pstDrvVencDev->stRiskDtcmBuf.u32Size;
            pstDrvVencDev->stRiskDtcmBuf.u32Stride = stTempRegBuf.u32Stride;
            uVar8 = uVar3 + uVar11;
            pvVar5 = (void *)((int)pvVar5 + uVar11);
            iVar10 = iVar10 + (u32)((u32)(uVar3) + (u32)(uVar11) < (u32)(uVar3));
            pstDrvVencDev->stRamLogBuf.pVirtAddr = pvVar5;
            *(u32 *)&pstDrvVencDev->stRamLogBuf.u64PhyAddr = uVar8;
            *(int *)((int)&pstDrvVencDev->stRamLogBuf.u64PhyAddr + 4) = iVar10;
            uVar3 = pstDrvVencDev->stRamLogBuf.u32Size;
            pstDrvVencDev->stRamLogBuf.u32Stride = stTempRegBuf.u32Stride;
            pstDrvVencDev->stEntropyBuf1.pVirtAddr = (void *)((int)pvVar5 + uVar3);
            *(u32 *)&pstDrvVencDev->stEntropyBuf1.u64PhyAddr = uVar8 + uVar3;
            *(u32 *)((int)&pstDrvVencDev->stEntropyBuf1.u64PhyAddr + 4) = iVar10 + (u32)((u32)(uVar8) + (u32)(uVar3) < (u32)(uVar8));
            pstDrvVencDev->stEntropyBuf1.u32Stride = stTempRegBuf.u32Stride;
            pvVar5 = CamOsMemCalloc(1,0x1000);
            pstDrvVencDev->pstDefaultRegBuf = pvVar5;
            if (pvVar5 == NULL)
            {
                CamOsPrintf("[%s:%u] MemAlloc ERR\n","DrvVencDevInit",0x2d2);
            }
            else
            {
                g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
                CamOsMemset(pvVar5,0,0x1000);
            }
            DrvVencRamlogRegist(pstDrvVencDev);
            return E_CODEC_RET_SUCCESS;
        }
        pcVar2 = "drv_venc_dev.c";
        uVar6 = 0x291;
        pu8Fmt = "%s %d. alloc reg buffer fail\n";
    }
    else
    {
        pcVar2 = "DrvVencDevInit";
        uVar6 = 0x25c;
        pu8Fmt = "[%s %d]HalVencIosAcquire fail\n";
    }
    VenLogE(pu8Fmt,pcVar2,uVar6);
    return EVar1;
}

E_CODEC_RET DrvVencDevSuspend(ST_DrvVencDev *pstDrvVencDev)
{
    DrvVencRamlogUnRegist(pstDrvVencDev);
    _DrvVencDevEncGpCtrlDeInit(pstDrvVencDev);
    _DrvVencDevFirmWareRelease(pstDrvVencDev);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencDevResume(ST_DrvVencDev *pstDrvVencDev)
{
    uint32 u32LoadVencCtrlLength = sizeof(g_HalVenc50CtrlNormalBitcode) >> 4;

    pstDrvVencDev->pstVencIos->u8WriteIdx = 0;
    CamOsMemset(pstDrvVencDev->stRamLogBuf.pVirtAddr, 0, pstDrvVencDev->stRamLogBuf.u32Size);
    DRV_VENC_FLUSH(pstDrvVencDev, stRamLogBuf);
    DrvVencRamlogRegist(pstDrvVencDev);
    _DrvVencDevEncGpCtrlInit(pstDrvVencDev);
    HalVencIosFirmWareInit(pstDrvVencDev->pstVencIos, &pstDrvVencDev->stVencCtrlBuf, &pstDrvVencDev->stRiskItcmBuf, &pstDrvVencDev->stRiskDtcmBuf, &pstDrvVencDev->stRamLogBuf, pstDrvVencDev->pstDefaultRegBuf, u32LoadVencCtrlLength);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencAddOutBuffer(ST_DrvVencDev *pstDrvVencDev, ST_VencBuf *pstBspBufferInfo)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    return HalVencIosAddOutBuffer(pstVencIos, pstBspBufferInfo);
}

E_CODEC_RET DrvVencPreReset(ST_DrvVencDev *pstDrvVencDev)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    _DrvVencDevEncGpCtrlDeInit(pstDrvVencDev);
    _DrvVencDevFirmWareRelease(pstDrvVencDev);
    return HalVencPreReset(pstVencIos);
}

E_CODEC_RET DrvVencAbortFrame(ST_DrvVencDev *pstDrvVencDev, uint8 u8AbortFrameId, ST_HalFrameParam *pstFrameParam)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    return HalVencIosAbortFrame(pstVencIos, u8AbortFrameId, pstFrameParam);
}

E_CODEC_RET DrvVencEnableHskMode(ST_DrvVencDev *pstDrvVencDev, uint8 u8EnableHskMode)
{
    if (pstDrvVencDev->pHwTimeoutInst != NULL || pstDrvVencDev->u8PreReset == 1)
    {
        VenLogW("dev reset call hsk reg will hang\n");
        return E_CODEC_RET_FAIL;
    }
    return HalVencIosEnableHskMode(pstDrvVencDev->pstVencIos, u8EnableHskMode);
}

E_CODEC_RET DrvVencDebugWriteDumpDbg(char *u8FileName, uint32 u32DumpLen, ST_DrvVencDev *pstVencDev, uint32 u32BaseValue)
{
    return HalVencIosDebugDumpDbgWriteFile(u8FileName, u32DumpLen, pstVencDev->pstVencIos, u32BaseValue);
}

E_CODEC_RET DrvVencDebugWriteDumpRiscReg(ST_DrvVencDev *pstVencDev)
{
    return HalVencIosDebugDumpRiscReg(pstVencDev->pstVencIos);
}

E_CODEC_RET DrvVencDebugWriteDumpDebugReg(ST_DrvVencDev *pstVencDev)
{
    return HalVencIosDebugDumpDebugReg(pstVencDev->pstVencIos);
}

E_CODEC_RET DrvVencSetTraceEventDump(ST_DrvVencDev *pstVencDev, uint64 u64DumpEvent, uint32 u32DumpWrapEvent, uint64 u64DumpBufSize)
{
    if ((u64DumpEvent == 0 && u32DumpWrapEvent == 0) || u64DumpBufSize == 0)
    {
        pstVencDev->u8TraceDumpBusEnable        = 0;
        pstVencDev->u64TraceDumpEvent           = 0;
        pstVencDev->u32DumpWrapEvent            = 0;
        pstVencDev->stTraceDumpBusBuf.u32Size   = 0;
        pstVencDev->stTraceDumpEventBuf.u32Size = 0;
        VenLogW("all event is 0, disable dump\n");
    }
    else
    {
        pstVencDev->u8TraceDumpBusEnable        = 1;
        pstVencDev->u64TraceDumpEvent           = u64DumpEvent;
        pstVencDev->u32DumpWrapEvent            = u32DumpWrapEvent;
        pstVencDev->stTraceDumpBusBuf.u32Size   = DRV_VENC_ALIGN_4K(u64DumpBufSize);
        pstVencDev->stTraceDumpEventBuf.u32Size = DRV_VENC_ALIGN_4K(u64DumpBufSize);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencDumpTraceToFile(ST_DrvVencDev *pstVencDev, uint8 *pu8DumpPath)
{
    char *pu8Fmt;
    char u8FileName[128];

    u8FileName[0] = 0;
    u8FileName[1] = 0;
    u8FileName[2] = 0;
    u8FileName[3] = 0;
    memset(u8FileName + 4,0,0x7c);
    if (pstVencDev->u8TraceDumpBusEnable == 0)
    {
        if (pstVencDev->u64TraceDumpEvent == 0)
        {
            pu8Fmt = "venc_trace isn\'t open, dump failed\n";
            goto LAB_600198e2;
        }
        if (pu8DumpPath != NULL)
            goto LAB_6001992e;
    }
    else if (pu8DumpPath != NULL)
    {
        CamOsMemset(u8FileName,0,0x80);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8DumpPath,"dump_bus.bin");
        HalVencIosDumpBufToFile(pstVencDev->pstVencIos,u8FileName,pstVencDev->stTraceDumpBusBuf.pVirtAddr, pstVencDev->stTraceDumpBusBuf.u32Size);
        if (pstVencDev->u64TraceDumpEvent == 0)
            goto LAB_6001995a;
    LAB_6001992e:
        CamOsMemset(u8FileName,0,0x80);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8DumpPath,"dump_event.bin");
        HalVencIosDumpBufToFile(pstVencDev->pstVencIos,u8FileName,pstVencDev->stTraceDumpEventBuf.pVirtAddr, pstVencDev->stTraceDumpEventBuf.u32Size);
    LAB_6001995a:
        CamOsMemset(u8FileName,0,0x80);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8DumpPath,"dump_info.txt");
        HalVencIosGetTraceDumpReg(pstVencDev->pstVencIos,u8FileName);
        return E_CODEC_RET_SUCCESS;
    }
    pu8Fmt = "invalid path\n";
LAB_600198e2:
    VenLogE(pu8Fmt);
    return E_CODEC_RET_FAIL;
}
