#include "cam_os_wrapper.h"
#include "drv_venc50_common.h"
#include "drv_venc_ctx.h"
#include "drv_venc_dev.h"
#include "drv_venc_ramlog.h"
#include "drv_venc_top_risc_host.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "drv_venc_dev.c"

#define DRV_VENC_DEV_MAX             1
#define DRV_VENC_MAX_WIDTH           3840
#define DRV_VENC_MAX_HEIGHT          3840
#define DRV_VENC_MAX_WIDTH_AV1       0
#define DRV_VENC_MAX_HEIGHT_AV1      0
#define DRV_VENC_REG_DUMMY_SIZE      800
#define DRV_VENC_REG_BUF_SIZE        0x860
#define DRV_VENC_DUMP_REG_SIZE       0x300
#define DRV_VENC_FRAME_DUMP_SIZE     0x1000
#define DRV_VENC_TOP_RISC_BUF_SIZE   0x36000
#define DRV_VENC_CTRL_BUF_SIZE       0x1000
#define DRV_VENC_ITCM_SIZE           0x4800
#define DRV_VENC_DTCM_SIZE           0x2000
#define DRV_VENC_RAMLOG_BUF_SIZE     0x2000
#define DRV_VENC_TRACE_BUF_SIZE      0x1000
#define DRV_VENC_ENTROPY_BUF_SIZE    0x40000
#define DRV_VENC_CMD_BUF_SIZE        0xa380
#define DRV_VENC_INIT_CMD_BUF_SIZE   0x1b40
#define DRV_VENC_WORK_BUF_SIZE       0x1840
#define DRV_VENC_WORK_BUF_CHN_SIZE   0x3940
#define DRV_VENC_DUMP_LOG_BUF_SIZE   0x4000
#define DRV_VENC_RC_PARAM_BUF_SIZE   0x1900
#define DRV_VENC_ALG_LUT_BUF_SIZE    0x400
#define DRV_VENC_TIMEOUT_LOG_SIZE    0x8000
#define DRV_VENC_MIN_BUF_SIZE        0x2000
#define DRV_VENC_MBX_REG_NUM         16
#define DRV_VENC_TOP_RISC_CMD_NUM    6
#define DRV_VENC_TOP_RISC_MAGIC      0xf1f2f3fa
#define DRV_VENC_AXI_RETRY           1000
#define DRV_VENC_FLUSH_RETRY         10

#define DRV_VENC_BANK_CHIPTOP   0x101e
#define DRV_VENC_BANK_IMI       0x1121
#define DRV_VENC_BANK_CMU       0x1140
#define DRV_VENC_BANK_GPCTRL    0x162b
#define DRV_VENC_BANK_GPCTRL1   0x162f
#define DRV_VENC_BANK_VEN0      0x1a64
#define DRV_VENC_BANK_VEN2      0x1a71
#define DRV_VENC_BANK_VEN2_CTRL 0x1a72

#define VENC_ALIGN_UP(val, align) (((val) + (align) - 1) & ~((align) - 1))

static void *g_stDrvVencDev[DRV_VENC_DEV_MAX];

char DRV_VENC_DEV_CheckRegSize(void)
{
    char u8Dummy[DRV_VENC_REG_DUMMY_SIZE];

    CamOsMemset(u8Dummy, 0, sizeof(u8Dummy));
    return u8Dummy[0];
}

static int _DRV_VENC_DEV_TopRiscInit(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    int                     i;
    ST_TOP_RISC_INIT_PARAM *pstInitParam = &pstDrvVencDev->stInitParam;
    void *                  pAddr        = pstInitParam->stTopRiscCmdBuf.pVirtAddr;

    for (i = 0; i < DRV_VENC_MBX_REG_NUM; i++)
    {
        VENC_REG_WRITE(DRV_VENC_BANK_VEN0, i, 0);
    }
    pstDrvVencDev->u8TopRiscWrPtr = 0;
    pstInitParam->u32MagicNum     = DRV_VENC_TOP_RISC_MAGIC;
    pstInitParam->u32RiscClkRate  = pstDrvVencDev->stDrvVencEnv.u32CurClockRate[0];
    CamOsMemcpy(pAddr, pstInitParam, sizeof(ST_TOP_RISC_INIT_PARAM));
    VENC_MEM_FLUSH(pstDrvVencDev, pAddr, sizeof(ST_TOP_RISC_INIT_PARAM));
    VENC_REG_WRITE(DRV_VENC_BANK_VEN0, 0x01, (uint32)pstInitParam->stTopRiscCmdBuf.u64PhyAddr);
    return 0;
}

int DRV_VENC_DEV_TriggerIsr(void)
{
    DRV_VENC_TOP_RiscHostSendMbx();
    return 0;
}

int DRV_VENC_DEV_CheckCmdNextWrPtrValid(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    uint32 u32RdPtr;
    uint8  u8Ret;

    u32RdPtr = VENC_REG_READ(DRV_VENC_BANK_VEN0, 0x02);
    if (pstDrvVencDev->u8TopRiscWrPtr != u32RdPtr)
    {
        u8Ret = pstDrvVencDev->u8TopRiscWrPtr % DRV_VENC_TOP_RISC_CMD_NUM;
        if (u32RdPtr % DRV_VENC_TOP_RISC_CMD_NUM == u8Ret)
        {
            HAL_VCODEC_COMMON_VenLogW("cmd buffer no valid entry rdPtr:0x%x wrPtr:0x%x!\n", u32RdPtr, pstDrvVencDev->u8TopRiscWrPtr);
            return 0;
        }
    }
    return 1;
}

int DRV_VENC_DEV_UpdateCmdWrPtr(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    pstDrvVencDev->u8TopRiscWrPtr++;
    if (pstDrvVencDev->u8TopRiscWrPtr == DRV_VENC_TOP_RISC_CMD_NUM * 2)
    {
        pstDrvVencDev->u8TopRiscWrPtr = 0;
    }
    VENC_REG_WRITE(DRV_VENC_BANK_VEN0, 0x01, pstDrvVencDev->u8TopRiscWrPtr);
    return 0;
}

DRV_VENC_DEV_S_t *DRV_VENC_DEV_AllocDev(uint32 u32DevId)
{
    if (u32DevId >= DRV_VENC_DEV_MAX)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. DevId %u > maxId %u\n", VENC_FILE_NAME, 127, u32DevId, DRV_VENC_DEV_MAX);
        return NULL;
    }
    if (g_stDrvVencDev[u32DevId] == NULL)
    {
        JPE_MEM_ALLOC(g_stDrvVencDev[u32DevId], sizeof(DRV_VENC_DEV_S_t), 133);
        if (g_stDrvVencDev[u32DevId] == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("dev allocate fail [%s %d]\n", VENC_FILE_NAME, 136);
            return NULL;
        }
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("dev allocated [%s %d]\n", VENC_FILE_NAME, 142);
    }
    return g_stDrvVencDev[u32DevId];
}

DRV_VENC_DEV_S_t *DRV_VENC_DEV_GetDev(uint32 u32DevId)
{
    if (u32DevId >= DRV_VENC_DEV_MAX)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. DevId %u > maxId %u\n", VENC_FILE_NAME, 152, u32DevId, DRV_VENC_DEV_MAX);
        return NULL;
    }
    return g_stDrvVencDev[u32DevId];
}

void DRV_VENC_DEV_ReleaseDev(uint32 u32DevId)
{
    DRV_VENC_DEV_S_t *pstVencDev;

    if (u32DevId >= DRV_VENC_DEV_MAX)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. DevId %u > maxId %u\n", VENC_FILE_NAME, 164, u32DevId, DRV_VENC_DEV_MAX);
        return;
    }
    pstVencDev = g_stDrvVencDev[u32DevId];
    if (pstVencDev != NULL)
    {
        CamOsMemset(pstVencDev, 0, sizeof(DRV_VENC_DEV_S_t));
        VEN_MEM_FREE(pstVencDev, 102);
        g_stDrvVencDev[u32DevId] = NULL;
    }
}

uint32 DRV_VENC_DEV_Handle2DevId(void *pDev)
{
    if (pDev != NULL && *(uint32 *)pDev != 0)
    {
        int i;

        for (i = 0; i < DRV_VENC_DEV_MAX; i++)
        {
            if (pDev == DRV_VENC_DEV_GetDev(i))
            {
                return i;
            }
        }
        HAL_VCODEC_COMMON_VenLogE("%s:%d error pDev=0x%px, default return u32DevId=0.\n", VENC_FILE_NAME, 207, pDev);
    }
    return 0;
}

static E_CODEC_RET _DRV_VENC_DEV_ImiSwitch(u8 u8ImiTopToVenc)
{
    uint16 u16ergVal;
    u32    u32TimeoutRetry = DRV_VENC_AXI_RETRY;

    if (u8ImiTopToVenc)
    {
        u16ergVal = VENC_REG_READ(DRV_VENC_BANK_IMI, 0x37);
        u16ergVal |= 0x4;
        VENC_REG_WRITE(DRV_VENC_BANK_IMI, 0x37, u16ergVal);
        while (u32TimeoutRetry)
        {
            u16ergVal = VENC_REG_READ(DRV_VENC_BANK_IMI, 0x38);
            if ((u16ergVal & 0xf) == 0x3)
            {
                break;
            }
            CamOsMsDelay(1);
            u32TimeoutRetry--;
        }
        if (u32TimeoutRetry == 0)
        {
            HAL_VCODEC_COMMON_VenLogE("reg_imi_axi_status check timeout.\n");
            return E_CODEC_RET_FAIL;
        }
        u16ergVal = VENC_REG_READ(DRV_VENC_BANK_IMI, 0x37);
        u16ergVal |= 0x2;
        VENC_REG_WRITE(DRV_VENC_BANK_IMI, 0x37, u16ergVal);
        u16ergVal = VENC_REG_READ(DRV_VENC_BANK_IMI, 0x37);
        u16ergVal &= 0xfffb;
        VENC_REG_WRITE(DRV_VENC_BANK_IMI, 0x37, u16ergVal);
        u16ergVal = VENC_REG_READ(DRV_VENC_BANK_CHIPTOP, 0x28);
        u16ergVal &= 0xfffe;
        VENC_REG_WRITE(DRV_VENC_BANK_CHIPTOP, 0x28, u16ergVal);
    }
    else
    {
        u16ergVal = VENC_REG_READ(DRV_VENC_BANK_CHIPTOP, 0x28);
        u16ergVal |= 0x1;
        VENC_REG_WRITE(DRV_VENC_BANK_CHIPTOP, 0x28, u16ergVal);
        u16ergVal = VENC_REG_READ(DRV_VENC_BANK_IMI, 0x37);
        u16ergVal &= 0xfffd;
        VENC_REG_WRITE(DRV_VENC_BANK_IMI, 0x37, u16ergVal);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_DEV_ImiShareCheck(void)
{
    if ((VENC_REG_READ(DRV_VENC_BANK_VEN2_CTRL, 0x01) & 0x18000000) != 0x10000000)
    {
        HAL_VCODEC_COMMON_VenLogOut("_HalVencIosImiShareCheck 22 28=0x%x 29=0x%x imi=0x%x.\n", VENC_REG_READ(DRV_VENC_BANK_CHIPTOP, 0x28),
                                    VENC_REG_READ(DRV_VENC_BANK_GPCTRL, 0x29), VENC_REG_READ(DRV_VENC_BANK_GPCTRL, 0x09));
        HAL_VCODEC_COMMON_VenLogE("%s %d. check miu imi sel error-0x%x\n", VENC_FILE_NAME, 280, VENC_REG_READ(DRV_VENC_BANK_GPCTRL, 0x09));
        CamOsPrintf("[%ps][%d] BUGON!\n", __builtin_return_address(0), 281);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_DEV_GpCtrlInit(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    uint16 u16RegVal;
    uint32 u32RegVal;

    if (_DRV_VENC_DEV_ImiSwitch(1) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }
    if (DRV_VENC_DEV_ImiShareCheck() == E_CODEC_RET_FAIL)
    {
        return E_CODEC_RET_FAIL;
    }
    VENC_REG_WRITE16(DRV_VENC_BANK_CMU, 0x00, 0x1f1);
    u16RegVal = VENC_REG_READ(DRV_VENC_BANK_CHIPTOP, 0x1f);
    u16RegVal |= 0x800;
    VENC_REG_WRITE(DRV_VENC_BANK_CHIPTOP, 0x1f, u16RegVal);
    VENC_REG_WRITE(DRV_VENC_BANK_GPCTRL1, 0x00, 0x3ff);
    CamOsUsDelay(10);
    VENC_REG_WRITE(DRV_VENC_BANK_GPCTRL1, 0x00, 0);
    VENC_REG_WRITE16(DRV_VENC_BANK_CMU, 0x00, 0xf0);
    u32RegVal = VENC_REG_READ(DRV_VENC_BANK_VEN2, 0x01);
    VENC_REG_WRITE(DRV_VENC_BANK_VEN2, 0x01, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(DRV_VENC_BANK_VEN2_CTRL, 0x08);
    u32RegVal = (u32RegVal & ~0xff000000) | 0xfe000000;
    VENC_REG_WRITE(DRV_VENC_BANK_VEN2_CTRL, 0x08, u32RegVal);
    u32RegVal = VENC_REG_READ(DRV_VENC_BANK_VEN2, 0x02);
    u32RegVal = (u32RegVal & ~0xff0000) | 0x800000;
    VENC_REG_WRITE(DRV_VENC_BANK_VEN2, 0x02, u32RegVal);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_DEV_GpCtrlDeInit(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    uint32 u32RegVal;

    u32RegVal = VENC_REG_READ(DRV_VENC_BANK_VEN2_CTRL, 0x08);
    VENC_REG_WRITE(DRV_VENC_BANK_VEN2_CTRL, 0x08, u32RegVal | 0xff000000);
    _DRV_VENC_DEV_ImiSwitch(0);
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_DEV_ReadRcCfg(DRV_VENC_DEV_S_t *pstDrvVencDev, uint8 *pu8CfgPath)
{
    E_CODEC_RET             eRet;
    ST_TOP_RISC_INIT_PARAM *pstInitParam = &pstDrvVencDev->stInitParam;

    eRet = DRV_VENC_CTX_ReadRcCfg(pstDrvVencDev, -1, &pstInitParam->stRcCfgBuf, pu8CfgPath);
    return eRet;
}

E_CODEC_RET DRV_VENC_DEV_Init(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    E_CODEC_RET eRet;

    eRet = _DRV_VENC_DEV_ReadRcCfg(pstDrvVencDev, g_u8VenParaCfgPath);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d read rc cfg fail.\n", __FUNCTION__, 407);
    }
    if (DRV_VENC_DEV_GpCtrlInit(pstDrvVencDev) != E_CODEC_RET_SUCCESS)
    {
        eRet = E_CODEC_RET_FAIL;
    }
    else
    {
        _DRV_VENC_DEV_TopRiscInit(pstDrvVencDev);
        if (DRV_VENC_TOP_RiscHostFwInit(pstDrvVencDev, 0) != E_CODEC_RET_SUCCESS)
        {
            eRet = E_CODEC_RET_FAIL;
        }
    }
    if (pstDrvVencDev->stInitParam.stRcCfgBuf.u64PhyAddr)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, -1, &pstDrvVencDev->stInitParam.stRcCfgBuf, NULL);
        CamOsMemset(&pstDrvVencDev->stInitParam.stRcCfgBuf, 0, sizeof(ST_VENC_BUF));
    }
    return eRet;
}

E_CODEC_RET DRV_VENC_DEV_Release(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    E_CODEC_RET                         eRet         = E_CODEC_RET_SUCCESS;
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstAttr      = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();
    ST_TOP_RISC_INIT_PARAM *            pstInitParam = &pstDrvVencDev->stInitParam;

    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d]release with pstDrvVencDev = NULL\n", __FUNCTION__, 444);
        return E_CODEC_RET_FAIL;
    }
    DRV_VENC_TOP_RiscHostFwDeInit();
    DRV_VENC_RAMLOG_UnRegist(pstDrvVencDev);
    DRV_VENC_RAMLOG_DumplogDeInit();
    DRV_VENC_DEV_GpCtrlDeInit(pstDrvVencDev);
    if (pstAttr->bMiuProtectHeapValid)
    {
        DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, -1, &pstDrvVencDev->stCommonBuf, pstAttr->u8MMAHeapName);
    }
    else
    {
        DRV_VENC50_COMMON_50FreeBuf(pstDrvVencDev, -1, &pstDrvVencDev->stCommonBuf, NULL);
    }
    DRV_VENC50_COMMON_MmaMiuProtectDisable(&pstDrvVencDev->stVencMmaCb);
    CamOsMemset(&pstDrvVencDev->stCommonBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stRegBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stVencCtrlBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stRiskItcmBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stRiskDtcmBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTraceBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stEntropyBuf1, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stDumpRegBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stFrameDumpBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stRamLogBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscCmdBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscInitCmdBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscDumpRegBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscWorkBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscDumpLogBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stRcParamBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stAlgLutBuf, 0, sizeof(ST_VENC_BUF));
    CamOsMemset(&pstInitParam->stTopRiscProcTimeoutLogBuf, 0, sizeof(ST_VENC_BUF));
    CamOsWorkQueueDestroy(pstDrvVencDev->stWorkQueue);
    CamOsMutexDestroy(&pstDrvVencDev->stDevUserMutex);
    return eRet;
}

E_CODEC_RET DRV_VENC_DEV_DevInit(DRV_VENC_DEV_S_t *pstDrvVencDev, uint32 u32DevId, int32 s32VenMiuPChn)
{
    E_CODEC_RET                         eRet;
    u8 *                                pu8HeapName;
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstAttr;
    char *                              pVirAddr;
    uint64                              u64PhyAddr;
    ST_TOP_RISC_INIT_PARAM *            pstInitParam = &pstDrvVencDev->stInitParam;

    CamOsMutexInit(&pstDrvVencDev->stDevUserMutex);
    CamOsWorkQueueCreate(&pstDrvVencDev->stWorkQueue, "venc_queue", 2);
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
    pstAttr                          = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();
    pstAttr->u32VencMaxMiuProtectChn = s32VenMiuPChn;

    pstDrvVencDev->stCommonBuf.u32Size = 0;
    pstInitParam->stRegBuf.u32Size     = VENC_ALIGN_UP(pstAttr->u32VencMaxMiuProtectChn * (pstInitParam->u32RgnBufSize + DRV_VENC_REG_BUF_SIZE) * 2, 64);
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stRegBuf.u32Size;
    pstInitParam->stDumpRegBuf.u32Size = pstAttr->u32VencMaxMiuProtectChn * DRV_VENC_DUMP_REG_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stDumpRegBuf.u32Size;
    pstInitParam->stFrameDumpBuf.u32Size = pstAttr->u32VencMaxMiuProtectChn * DRV_VENC_FRAME_DUMP_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stFrameDumpBuf.u32Size;
    pstInitParam->stTopRiscBuf.u32Size = DRV_VENC_TOP_RISC_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscBuf.u32Size;
    pstInitParam->stVencCtrlBuf.u32Size = DRV_VENC_CTRL_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stVencCtrlBuf.u32Size;
    pstInitParam->stRiskItcmBuf.u32Size = DRV_VENC_ITCM_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stRiskItcmBuf.u32Size;
    pstInitParam->stRiskDtcmBuf.u32Size = DRV_VENC_DTCM_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stRiskDtcmBuf.u32Size;
    pstInitParam->stRamLogBuf.u32Size = DRV_VENC_RAMLOG_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stRamLogBuf.u32Size;
    pstInitParam->stTraceBuf.u32Size = DRV_VENC_TRACE_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTraceBuf.u32Size;
    pstInitParam->stEntropyBuf1.u32Size = DRV_VENC_ENTROPY_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stEntropyBuf1.u32Size;
    pstInitParam->stTopRiscCmdBuf.u32Size = DRV_VENC_CMD_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscCmdBuf.u32Size;
    pstInitParam->stTopRiscInitCmdBuf.u32Size = DRV_VENC_INIT_CMD_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscInitCmdBuf.u32Size;
    pstInitParam->stTopRiscDumpRegBuf.u32Size = pstAttr->u32VencMaxMiuProtectChn * DRV_VENC_DUMP_REG_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscDumpRegBuf.u32Size;
    pstInitParam->u32WorkBufSizePerChn = DRV_VENC_WORK_BUF_CHN_SIZE;
    pstInitParam->stTopRiscWorkBuf.u32Size = VENC_ALIGN_UP(DRV_VENC_WORK_BUF_SIZE + pstAttr->u32VencMaxMiuProtectChn * pstInitParam->u32WorkBufSizePerChn, 64);
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscWorkBuf.u32Size;
    pstInitParam->stTopRiscDumpLogBuf.u32Size = DRV_VENC_DUMP_LOG_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscDumpLogBuf.u32Size;
    pstInitParam->stRcParamBuf.u32Size = DRV_VENC_RC_PARAM_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stRcParamBuf.u32Size;
    pstInitParam->stAlgLutBuf.u32Size = DRV_VENC_ALG_LUT_BUF_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stAlgLutBuf.u32Size;
    pstDrvVencDev->stCommonBuf.u32Size = VENC_ALIGN_UP(pstDrvVencDev->stCommonBuf.u32Size, 0x1000);
    if (pstDrvVencDev->stCommonBuf.u32Size < DRV_VENC_MIN_BUF_SIZE)
    {
        pstDrvVencDev->stCommonBuf.u32Size = DRV_VENC_MIN_BUF_SIZE;
    }
    pstInitParam->stTopRiscProcTimeoutLogBuf.u32Size = DRV_VENC_TIMEOUT_LOG_SIZE;
    pstDrvVencDev->stCommonBuf.u32Size += pstInitParam->stTopRiscProcTimeoutLogBuf.u32Size;

    pstAttr->u32MaxMiuProtectHeapSize = pstDrvVencDev->stCommonBuf.u32Size;
    DRV_VENC50_COMMON_MmaMiuProtectEnable(&pstDrvVencDev->stVencMmaCb);
    pu8HeapName = pstAttr->bMiuProtectHeapValid ? pstAttr->u8MMAHeapName : NULL;
    eRet        = DRV_VENC50_COMMON_50AllocateBuf(pstDrvVencDev, -1, &pstDrvVencDev->stCommonBuf, pu8HeapName, "ven_id1", 1);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. alloc reg buffer fail\n", VENC_FILE_NAME, 603);
        CamOsMemset(&pstDrvVencDev->stCommonBuf, 0, sizeof(ST_VENC_BUF));
        DRV_VENC50_COMMON_MmaMiuProtectDisable(&pstDrvVencDev->stVencMmaCb);
        CamOsWorkQueueDestroy(pstDrvVencDev->stWorkQueue);
        CamOsMutexDestroy(&pstDrvVencDev->stDevUserMutex);
        return eRet;
    }
    CamOsMemset(pstDrvVencDev->stCommonBuf.pVirtAddr, 0, pstDrvVencDev->stCommonBuf.u32Size);
    pVirAddr   = pstDrvVencDev->stCommonBuf.pVirtAddr;
    u64PhyAddr = pstDrvVencDev->stCommonBuf.u64PhyAddr;

    pstInitParam->stRegBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stRegBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stRegBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stRegBuf.u32Size;
    pVirAddr += pstInitParam->stRegBuf.u32Size;
    pstInitParam->stDumpRegBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stDumpRegBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stDumpRegBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stDumpRegBuf.u32Size;
    pVirAddr += pstInitParam->stDumpRegBuf.u32Size;
    pstInitParam->stFrameDumpBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stFrameDumpBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stFrameDumpBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stFrameDumpBuf.u32Size;
    pVirAddr += pstInitParam->stFrameDumpBuf.u32Size;
    pstInitParam->stTopRiscBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTopRiscBuf.u32Size;
    pVirAddr += pstInitParam->stTopRiscBuf.u32Size;
    pstInitParam->stVencCtrlBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stVencCtrlBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stVencCtrlBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stVencCtrlBuf.u32Size;
    pVirAddr += pstInitParam->stVencCtrlBuf.u32Size;
    pstInitParam->stRiskItcmBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stRiskItcmBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stRiskItcmBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stRiskItcmBuf.u32Size;
    pVirAddr += pstInitParam->stRiskItcmBuf.u32Size;
    pstInitParam->stRiskDtcmBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stRiskDtcmBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stRiskDtcmBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stRiskDtcmBuf.u32Size;
    pVirAddr += pstInitParam->stRiskDtcmBuf.u32Size;
    pstInitParam->stRamLogBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stRamLogBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stRamLogBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stRamLogBuf.u32Size;
    pVirAddr += pstInitParam->stRamLogBuf.u32Size;
    pstInitParam->stTraceBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTraceBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTraceBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTraceBuf.u32Size;
    pVirAddr += pstInitParam->stTraceBuf.u32Size;
    pstInitParam->stEntropyBuf1.pVirtAddr  = pVirAddr;
    pstInitParam->stEntropyBuf1.u64PhyAddr = u64PhyAddr;
    pstInitParam->stEntropyBuf1.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stEntropyBuf1.u32Size;
    pVirAddr += pstInitParam->stEntropyBuf1.u32Size;
    pstInitParam->stTopRiscCmdBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscCmdBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscCmdBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTopRiscCmdBuf.u32Size;
    pVirAddr += pstInitParam->stTopRiscCmdBuf.u32Size;
    pstInitParam->stTopRiscInitCmdBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscInitCmdBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscInitCmdBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTopRiscInitCmdBuf.u32Size;
    pVirAddr += pstInitParam->stTopRiscInitCmdBuf.u32Size;
    pstInitParam->stTopRiscDumpRegBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscDumpRegBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscDumpRegBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTopRiscDumpRegBuf.u32Size;
    pVirAddr += pstInitParam->stTopRiscDumpRegBuf.u32Size;
    pstInitParam->stTopRiscWorkBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscWorkBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscWorkBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTopRiscWorkBuf.u32Size;
    pVirAddr += pstInitParam->stTopRiscWorkBuf.u32Size;
    pstInitParam->stTopRiscDumpLogBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscDumpLogBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscDumpLogBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stTopRiscDumpLogBuf.u32Size;
    pVirAddr += pstInitParam->stTopRiscDumpLogBuf.u32Size;
    pstInitParam->stRcParamBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stRcParamBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stRcParamBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stRcParamBuf.u32Size;
    pVirAddr += pstInitParam->stRcParamBuf.u32Size;
    pstInitParam->stAlgLutBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stAlgLutBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stAlgLutBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;
    u64PhyAddr += pstInitParam->stAlgLutBuf.u32Size;
    pVirAddr += pstInitParam->stAlgLutBuf.u32Size;
    pstInitParam->stTopRiscProcTimeoutLogBuf.pVirtAddr  = pVirAddr;
    pstInitParam->stTopRiscProcTimeoutLogBuf.u64PhyAddr = u64PhyAddr;
    pstInitParam->stTopRiscProcTimeoutLogBuf.u32Stride  = pstDrvVencDev->stCommonBuf.u32Stride;

    DRV_VENC_RAMLOG_Regist(pstDrvVencDev);
    DRV_VENC_RAMLOG_DumplogInit(pstDrvVencDev, &pstInitParam->stTopRiscDumpLogBuf);
    return eRet;
}

E_CODEC_RET DRV_VENC_DEV_EnableHskMode(DRV_VENC_DEV_S_t *pstDrvVencDev, uint8 u8EnableHskMode)
{
    E_CODEC_RET eRet = E_CODEC_RET_SUCCESS;
    uint32      u32Data;

    if (pstDrvVencDev == NULL || !pstDrvVencDev->u8DevInited)
    {
        return E_CODEC_RET_FAIL;
    }
    if (pstDrvVencDev->pHwTimeoutInst != NULL || pstDrvVencDev->u8ResetFlag == 1)
    {
        HAL_VCODEC_COMMON_VenLogW("dev reset call hsk reg will hang\n");
        return E_CODEC_RET_FAIL;
    }
    if (!u8EnableHskMode)
    {
        u32Data = VENC_REG_READ(DRV_VENC_BANK_VEN2_CTRL, 0x20);
        VENC_REG_WRITE(DRV_VENC_BANK_VEN2_CTRL, 0x20, u32Data & ~0x2);
    }
    return eRet;
}

E_CODEC_RET DRV_VENC_DEV_TrigHwTimeOut(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    pstDrvVencDev->u32SmallResetFromCmdqPassCnt++;
    VENC_REG_WRITE(DRV_VENC_BANK_VEN0, 0x19, 0x10001);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_DEV_FlushAllTask(DRV_VENC_DEV_S_t *pstDrvVencDev)
{
    int                                s32CheckTimes = 0;
    ST_TOP_RISC_DEV_EXTRA_CMD_WITH_ARM stDevExtraCmd;

    while (1)
    {
        stDevExtraCmd.u32Val = VENC_REG_READ(DRV_VENC_BANK_VEN0, 0x07);
        if (!stDevExtraCmd.u8DevExtraCmdVaild)
        {
            break;
        }
        if (++s32CheckTimes >= DRV_VENC_FLUSH_RETRY)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d; dev cmd wait timeout 1\n", __FUNCTION__, 785);
            break;
        }
        CamOsMsSleep(20);
    }
    stDevExtraCmd.eDevExtraCmdTpye   = E_TOP_RISC_DEV_EXTRA_CMD_FLUSH_ALL_TASK;
    stDevExtraCmd.u8DevExtraCmdVaild = 1;
    VENC_REG_WRITE(DRV_VENC_BANK_VEN0, 0x07, stDevExtraCmd.u32Val);
    while (stDevExtraCmd.u8DevExtraCmdVaild)
    {
        if (++s32CheckTimes >= DRV_VENC_FLUSH_RETRY)
        {
            HAL_VCODEC_COMMON_VenLogW("%s %d; dev cmd wait timeout 2\n", __FUNCTION__, 803);
            return E_CODEC_RET_FAIL;
        }
        CamOsMsSleep(20);
        stDevExtraCmd.u32Val = VENC_REG_READ(DRV_VENC_BANK_VEN0, 0x07);
    }
    return E_CODEC_RET_SUCCESS;
}
