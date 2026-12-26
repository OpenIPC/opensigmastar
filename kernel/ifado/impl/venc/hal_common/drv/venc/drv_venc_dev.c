#include "../../hal/ifado/venc/inc/hal_venc50_firmware.h"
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

char _DrvVencDevCheckRegSize(void)
{
    char u8Dummy[DRV_VENC_REG_DUMMY_SIZE];

    CamOsMemset(u8Dummy, 0, sizeof(u8Dummy));
    return u8Dummy[0];
}

ST_DrvVencDev *DrvVenc50AllocDev(uint32 u32DevId)
{
    if (u32DevId >= DRV_VENC_DEV_MAX)
    {
        VenLogE("%s %d. DevId %u > maxId %u\n", VENC_FILE_NAME, 48, u32DevId, DRV_VENC_DEV_MAX);
        return NULL;
    }
    if (g_apstDrvVencDev[u32DevId] == NULL)
    {
        g_apstDrvVencDev[u32DevId] = CamOsMemAlloc(sizeof(ST_DrvVencDev));
        if (g_apstDrvVencDev[u32DevId] == NULL)
        {
            CamOsPrintf("[%s:%u] MemAlloc ERR\n", __FUNCTION__, 54);
        }
        else
        {
            g_s32VenMemAllcReleaseCnt++;
            CamOsMemset(g_apstDrvVencDev[u32DevId], 0, sizeof(ST_DrvVencDev));
        }
        if (g_apstDrvVencDev[u32DevId] == NULL)
        {
            VenLogE("dev allocate fail [%s %d]\n", VENC_FILE_NAME, 57);
            return NULL;
        }
    }
    else
    {
        VenLogE("dev allocated [%s %d]\n", VENC_FILE_NAME, 63);
    }
    return g_apstDrvVencDev[u32DevId];
}

ST_DrvVencDev *DrvVenc50GetDev(uint32 u32DevId)
{
    if (u32DevId >= DRV_VENC_DEV_MAX)
    {
        VenLogE("%s %d. DevId %u > maxId %u\n", VENC_FILE_NAME, 73, u32DevId, DRV_VENC_DEV_MAX);
        return NULL;
    }
    return g_apstDrvVencDev[u32DevId];
}

void DrvVenc50ReleaseDev(uint32 u32DevId)
{
    ST_DrvVencDev *venc_dev;
    int            i;

    if (u32DevId >= DRV_VENC_DEV_MAX)
    {
        VenLogE("%s %d. DevId %u > maxId %u\n", VENC_FILE_NAME, 86, u32DevId, DRV_VENC_DEV_MAX);
        return;
    }
    venc_dev = g_apstDrvVencDev[u32DevId];
    if (venc_dev != NULL)
    {
        for (i = 0; i < 2; i++)
        {
            if (venc_dev->pau8VencHvsdFilterTable[i][0] != NULL)
            {
                VEN_MEM_FREE(venc_dev->pau8VencHvsdFilterTable[i][0], 96);
            }
        }
        CamOsMemset(venc_dev, 0, sizeof(ST_DrvVencDev));
        VEN_MEM_FREE(venc_dev, 102);
        g_apstDrvVencDev[u32DevId] = NULL;
    }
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
    ST_FwRiscvDev *pstFwRiskvDev = (ST_FwRiscvDev *)(pstDrvVencDev->stRiskDtcmBuf.pVirtAddr + DRV_VENC_RISC_DEV_OFFSET);

    CamOsMemset(pstFwRiskvDev, 0, sizeof(ST_FwRiscvDev));
    pstFwRiskvDev->u8UserInited            = 1;
    pstFwRiskvDev->u8MutiCmdEnable         = 1;
    pstFwRiskvDev->u8RamlogEnable          = 1;
    pstFwRiskvDev->u16RegisterNum          = pstDrvVencDev->u16RegisterNum;
    pstFwRiskvDev->u32CmdqRegBase          = pstDrvVencDev->u32CmdqRegBase << 8;
    pstFwRiskvDev->u32RiscvClk             = pstDrvVencDev->stDrvVencEnv.u32CurClockRate[0] / 1000;
    pstFwRiskvDev->u8OnlyRingChnSetBlockScl = pstDrvVencDev->u8RiscvLogEnable;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencDevBankInit(ST_DrvVencDev *pstDrvVencDev)
{
    ST_HalVencIos *pstVencIos = pstDrvVencDev->pstVencIos;

    pstVencIos->pVen0BankBase       = (void *)DRV_VENC_BANK_VEN0;
    pstVencIos->pVen1BankBase       = (void *)DRV_VENC_BANK_VEN1;
    pstVencIos->pAv1BankBase        = (void *)DRV_VENC_BANK_AV1;
    pstVencIos->pAvcBankBase        = (void *)DRV_VENC_BANK_AVC;
    pstVencIos->pHevcBankBase       = (void *)DRV_VENC_BANK_HEVC;
    pstVencIos->pVenUdmaBase        = (void *)DRV_VENC_BANK_UDMA;
    pstVencIos->pVenUdmaCtrlBase    = (void *)DRV_VENC_BANK_UDMA_CTRL;
    pstVencIos->pEncGpCtrlBase      = (void *)DRV_VENC_BANK_GPCTRL;
    pstVencIos->pBrgSecA2mBase      = (void *)DRV_VENC_BANK_BRG_SECA2M;
    pstVencIos->pVenSadFbcdRingBase = (void *)DRV_VENC_BANK_SAD_FBCD;
    pstVencIos->pVenScndBase        = (void *)DRV_VENC_BANK_SCDN;
    pstVencIos->pChipTopBase        = (void *)DRV_VENC_BANK_CHIPTOP;
    pstVencIos->pMiuNormalWayBase   = (void *)DRV_VENC_BANK_MIU;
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
    char * pu8RiscVersion;
    char   pu8InterFaceVersion[32];
    uint32 u32LoadVencCtrlLength = sizeof(g_vencCtrlBitCode) >> 4;

    _DrvVencDevGetDefaultRegValue(pstDrvVencDev);
    CamOsMemcpy(pstDrvVencDev->stVencCtrlBuf.pVirtAddr, g_vencCtrlBitCode, sizeof(g_vencCtrlBitCode));
    DRV_VENC_FLUSH(pstDrvVencDev, stVencCtrlBuf);
    CamOsMemcpy(pstDrvVencDev->stRiskItcmBuf.pVirtAddr, g_riskBitCode, sizeof(g_riskBitCode));
    DRV_VENC_FLUSH(pstDrvVencDev, stRiskItcmBuf);
    CamOsMemcpy(pstDrvVencDev->stRiskDtcmBuf.pVirtAddr, g_riskBitCode + VENC_RISC_ITCM_SIZE, VENC_RISC_DTCM_SIZE);
    _DrvVencDevSetRiskInfo(pstDrvVencDev);
    pu8RiscVersion = pstDrvVencDev->stRiskDtcmBuf.pVirtAddr + DRV_VENC_RISC_VER_OFFSET;
    CamOsSprintf(pu8InterFaceVersion, "if ver[%s].", VENC_RISC_INTERFACE_VERSION);
    VenLogOut("%s\n", pu8RiscVersion);
    if (CamOsStrstr(pu8RiscVersion, pu8InterFaceVersion) == NULL)
    {
        VenLogE("!!!check_fw if version fail!!! %s vs %s\n", pu8RiscVersion, pu8InterFaceVersion);
        return E_CODEC_RET_FAIL;
    }
    DRV_VENC_FLUSH(pstDrvVencDev, stRiskDtcmBuf);
    return HalVencIosFirmWareInit(pstDrvVencDev->pstVencIos, &pstDrvVencDev->stVencCtrlBuf, &pstDrvVencDev->stRiskItcmBuf, &pstDrvVencDev->stRiskDtcmBuf, &pstDrvVencDev->stRamLogBuf, pstDrvVencDev->pstDefaultRegBuf, u32LoadVencCtrlLength);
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
        VenLogE("[%s %d]release with pstDrvVencDev = NULL\n", __FUNCTION__, 488);
        return E_CODEC_RET_FAIL;
    }
    CamOsMutexLock(&pstDrvVencDev->stDevHwMutex);
    eRet = HalVencIosFire(pstDrvVencDev->pstVencIos, pstSeqParam, pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s_%d]HalVencDevFire fail\n", __FUNCTION__, 496);
    }
    CamOsMutexUnlock(&pstDrvVencDev->stDevHwMutex);
    return eRet;
}

E_CODEC_RET DrvVencDevDone(ST_DrvVencDev *pstDrvVencDev, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    if (pstDrvVencDev == NULL)
    {
        VenLogE("%s %d. release with pstDrvVencDev = NULL\n", __FUNCTION__, 514);
        return E_CODEC_RET_FAIL;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencDevStreamOff(ST_DrvVencDev *pstDrvVencDev)
{
    E_CODEC_RET eRet;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("%s %d. release with pstDrvVencDev = NULL\n", __FUNCTION__, 530);
        return E_CODEC_RET_FAIL;
    }
    eRet = HalVencIosStreamOff(pstDrvVencDev->pstVencIos);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencIosStreamOff fail\n", __FUNCTION__, 537);
    }
    return eRet;
}

E_CODEC_RET DrvVencDev50Init(ST_DrvVencDev *pstDrvVencDev)
{
    _DrvVencDevBankInit(pstDrvVencDev);
    _DrvVencDevEncGpCtrlInit(pstDrvVencDev);
    return _DrvVencDevFirmWareInit(pstDrvVencDev);
}

E_CODEC_RET DrvVencDev50Release(ST_DrvVencDev *pstDrvVencDev)
{
    ST_VencMiuProtectAttr *pstAttr = DrvVenc50MmaGetST_VencMiuProtectAttr();

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d]release with pstDrvVencDev = NULL\n", __FUNCTION__, 563);
        return E_CODEC_RET_FAIL;
    }
    DrvVencRamlogUnRegist(pstDrvVencDev);
    _DrvVencDevEncGpCtrlDeInit(pstDrvVencDev);
    _DrvVencDevFirmWareRelease(pstDrvVencDev);
    if (pstAttr->bMiuProtectHeapValid)
    {
        DrvVenc50FreeBuf(pstDrvVencDev, -1, &pstDrvVencDev->stDevMixBuf, pstAttr->u8MMAHeapName);
    }
    else
    {
        DrvVenc50FreeBuf(pstDrvVencDev, -1, &pstDrvVencDev->stDevMixBuf, NULL);
    }
    DrvVenc50MmaMiuProtectDisable(&pstDrvVencDev->stVencMmaCb);
    VEN_MEM_FREE(pstDrvVencDev->pstDefaultRegBuf, 583);
    CamOsMemset(&pstDrvVencDev->stDevMixBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstDrvVencDev->stRegBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstDrvVencDev->stVencCtrlBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstDrvVencDev->stRiskItcmBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstDrvVencDev->stRiskDtcmBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstDrvVencDev->stEntropyBuf1, 0, sizeof(ST_VencBuf));
    HalVencIosRelease(pstDrvVencDev->pstVencIos);
    pstDrvVencDev->pstVencIos = NULL;
    pstDrvVencDev->enNeedCmdq = E_VENC_CMDQ_OFF;
    CamOsMutexDestroy(&pstDrvVencDev->stDevUserMutex);
    CamOsMutexDestroy(&pstDrvVencDev->stDevHwMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencDevInit(ST_DrvVencDev *pstDrvVencDev, uint32 u32DevId)
{
    E_CODEC_RET            eRet;
    u8 *                   pu8HeapName;
    ST_VencMiuProtectAttr *pstAttr;
    ST_VencBuf             stTempRegBuf;
    char *                 pVirAddr;
    uint64                 u64PhyAddr;

    eRet = HalVencIosAcquire(&pstDrvVencDev->pstVencIos);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d]HalVencIosAcquire fail\n", __FUNCTION__, 622);
        return eRet;
    }
    CamOsMutexInit(&pstDrvVencDev->stDevUserMutex);
    CamOsMutexInit(&pstDrvVencDev->stDevHwMutex);
    pstDrvVencDev->s8SliceDoneCtxId = -1;
    if (pstDrvVencDev->u16MaxWidth[0] == 0 || pstDrvVencDev->u16MaxHeight[0] == 0)
    {
        pstDrvVencDev->u16MaxWidth[0]  = DRV_VENC_MAX_WIDTH;
        pstDrvVencDev->u16MaxHeight[0] = DRV_VENC_MAX_HEIGHT;
    }
    if (pstDrvVencDev->u16MaxWidth[1] == 0 || pstDrvVencDev->u16MaxHeight[1] == 0)
    {
        pstDrvVencDev->u16MaxWidth[1]  = DRV_VENC_MAX_WIDTH_AV1;
        pstDrvVencDev->u16MaxHeight[1] = DRV_VENC_MAX_HEIGHT_AV1;
    }

    pstAttr                         = DrvVenc50MmaGetST_VencMiuProtectAttr();
    pstAttr->u32VencMaxMiuProtectChn = g_u16VenMiuPChn;

    pstDrvVencDev->stDevMixBuf.u32Size    = 0;
    pstDrvVencDev->stRegBuf.u32Size       = pstAttr->u32VencMaxMiuProtectChn * DRV_VENC_REG_BUF_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stRegBuf.u32Size;
    pstDrvVencDev->stDumpRegBuf.u32Size   = pstAttr->u32VencMaxMiuProtectChn * DRV_VENC_DUMP_REG_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stDumpRegBuf.u32Size;
    pstDrvVencDev->stFrameDumpBuf.u32Size = pstAttr->u32VencMaxMiuProtectChn * DRV_VENC_FRAME_DUMP_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stFrameDumpBuf.u32Size;
    pstDrvVencDev->stVencCtrlBuf.u32Size  = DRV_VENC_CTRL_BUF_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stVencCtrlBuf.u32Size;
    pstDrvVencDev->stRiskItcmBuf.u32Size  = VENC_RISC_ITCM_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stRiskItcmBuf.u32Size;
    pstDrvVencDev->stRiskDtcmBuf.u32Size  = VENC_RISC_DTCM_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stRiskDtcmBuf.u32Size;
    pstDrvVencDev->stRamLogBuf.u32Size    = DRV_VENC_RAMLOG_BUF_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stRamLogBuf.u32Size;
    pstDrvVencDev->stEntropyBuf1.u32Size  = DRV_VENC_ENTROPY_BUF_SIZE;
    pstDrvVencDev->stDevMixBuf.u32Size   += pstDrvVencDev->stEntropyBuf1.u32Size;
    pstDrvVencDev->stDevMixBuf.u32Size    = DRV_VENC_ALIGN_4K(pstDrvVencDev->stDevMixBuf.u32Size);
    if (pstDrvVencDev->stDevMixBuf.u32Size < DRV_VENC_MIN_BUF_SIZE)
    {
        pstDrvVencDev->stDevMixBuf.u32Size = DRV_VENC_MIN_BUF_SIZE;
    }

    pstAttr->u32MaxMiuProtectHeapSize = pstDrvVencDev->stDevMixBuf.u32Size;
    DrvVenc50MmaMiuProtectEnable(&pstDrvVencDev->stVencMmaCb);
    pu8HeapName = pstAttr->bMiuProtectHeapValid ? pstAttr->u8MMAHeapName : NULL;
    eRet        = DrvVenc50AllocateBuf(pstDrvVencDev, -1, &pstDrvVencDev->stDevMixBuf, pu8HeapName, "ven_id1", 1);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. alloc reg buffer fail\n", VENC_FILE_NAME, 682);
        goto RELEASE_IOS;
    }
    VEN_MEM_ALLOC(pstDrvVencDev->pstDefaultRegBuf, DRV_VENC_REG_BUF_SIZE, 739);
    if (pstDrvVencDev->pstDefaultRegBuf == NULL)
    {
        eRet = E_CODEC_RET_FAIL;
        DrvVenc50FreeBuf(pstDrvVencDev, -1, &pstDrvVencDev->stDevMixBuf, pu8HeapName);
        goto RELEASE_IOS;
    }
    stTempRegBuf = pstDrvVencDev->stDevMixBuf;
    CamOsMemset(stTempRegBuf.pVirtAddr, 0, stTempRegBuf.u32Size);
    pVirAddr   = pstDrvVencDev->stDevMixBuf.pVirtAddr;
    u64PhyAddr = pstDrvVencDev->stDevMixBuf.u64PhyAddr;

    pstDrvVencDev->stRegBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stRegBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stRegBuf.u32Size;
    pVirAddr += pstDrvVencDev->stRegBuf.u32Size;
    pstDrvVencDev->stDumpRegBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stDumpRegBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stDumpRegBuf.u32Size;
    pVirAddr += pstDrvVencDev->stDumpRegBuf.u32Size;
    pstDrvVencDev->stFrameDumpBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stFrameDumpBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stFrameDumpBuf.u32Size;
    pVirAddr += pstDrvVencDev->stFrameDumpBuf.u32Size;
    pstDrvVencDev->stVencCtrlBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stVencCtrlBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stVencCtrlBuf.u32Size;
    pVirAddr += pstDrvVencDev->stVencCtrlBuf.u32Size;
    pstDrvVencDev->stRiskItcmBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stRiskItcmBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stRiskItcmBuf.u32Size;
    pVirAddr += pstDrvVencDev->stRiskItcmBuf.u32Size;
    pstDrvVencDev->stRiskDtcmBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stRiskDtcmBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stRiskDtcmBuf.u32Size;
    pVirAddr += pstDrvVencDev->stRiskDtcmBuf.u32Size;
    pstDrvVencDev->stRamLogBuf.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stRamLogBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstDrvVencDev->stRamLogBuf.u32Size;
    pVirAddr += pstDrvVencDev->stRamLogBuf.u32Size;
    pstDrvVencDev->stEntropyBuf1.u64PhyAddr = u64PhyAddr;
    pstDrvVencDev->stEntropyBuf1.pVirtAddr  = pVirAddr;

    DrvVencRamlogRegist(pstDrvVencDev);
    return eRet;

RELEASE_IOS:
    DrvVenc50MmaMiuProtectDisable(&pstDrvVencDev->stVencMmaCb);
    HalVencIosRelease(pstDrvVencDev->pstVencIos);
    pstDrvVencDev->pstVencIos = NULL;
    CamOsMutexDestroy(&pstDrvVencDev->stDevUserMutex);
    CamOsMutexDestroy(&pstDrvVencDev->stDevHwMutex);
    return eRet;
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
    uint32 u32LoadVencCtrlLength = sizeof(g_vencCtrlBitCode) >> 4;

    pstDrvVencDev->pstVencIos->u8WriteIdx = 0;
    CamOsMemset(pstDrvVencDev->stRamLogBuf.pVirtAddr, 0, pstDrvVencDev->stRamLogBuf.u32Size);
    DRV_VENC_FLUSH(pstDrvVencDev, stRamLogBuf);
    DrvVencRamlogRegist(pstDrvVencDev);
    _DrvVencDevEncGpCtrlInit(pstDrvVencDev);
    return HalVencIosFirmWareInit(pstDrvVencDev->pstVencIos, &pstDrvVencDev->stVencCtrlBuf, &pstDrvVencDev->stRiskItcmBuf, &pstDrvVencDev->stRiskDtcmBuf, &pstDrvVencDev->stRamLogBuf, pstDrvVencDev->pstDefaultRegBuf, u32LoadVencCtrlLength);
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
    if (pstDrvVencDev == NULL || pstDrvVencDev->pstVencIos == NULL)
    {
        return E_CODEC_RET_FAIL;
    }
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
    VenLogW("not support trace\n");
    return E_CODEC_RET_SUCCESS;
}
