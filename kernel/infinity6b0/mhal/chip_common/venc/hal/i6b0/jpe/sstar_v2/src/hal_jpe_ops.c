#include <linux/string.h>
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_defs.h"
#include "../inc/hal_jpe_ios.h"
#include "../inc/jpe_rc_util.h"
#include "../inc/jpe_enc_rc.h"
#include "../inc/hal_jpe_ops.h"
#include "cam_os_wrapper.h"
#include "../../../common/inc/hal_math.h"
#include "../inc/hal_jpe_marker.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"

void drv_jpegenc_marker_release(struct CamOsListHead_t *head);
void drv_jpegenc_marker_init(struct CamOsListHead_t *head);

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define MEM_CALLOC(n, s)            \
    ({                              \
        ven_mem_allc_release_cnt++; \
        CamOsMemCalloc(n, s);       \
    })

#define MEM_CALLOC_SET(p, s)               \
    do                                     \
    {                                      \
        ven_mem_allc_release_cnt++;        \
        (p) = CamOsMemCalloc(1, s);        \
    } while (0)

#define MEM_FREE(p)                 \
    do                              \
    {                               \
        CamOsMemRelease(p);         \
        ven_mem_allc_release_cnt--; \
    } while (0)

#define JPE_HEADER_BUF_SIZE 0x400
#define JPE_CMDQ_BUF_SIZE   0x2000
#define JPE_USER_DATA_SIZE  0x804
#define JPE_DUMP_REG_SIZE   0x100
#define JPE_IMI_C_ADDR      0xe000

#define JPE_MAX(a, b) (((a) > (b)) ? (a) : (b))

static inline int _JpeSetInBuf(JpeOps_t *pJpeOps);
static void *_JpeJob(void *pJpeOpsHandle);
static int _OpsFree(void *pJpeOpsHandle);
static int _SetConf(void *pJpeOpsHandle, JpeCfg *pJpeSetCfg);
static int _GetConf(void *pJpeOpsHandle, JpeCfg *pJpeGetCfg);
static int _EncBuff(void *pJpeOpsHandle);
static int _EncConf(void *pJpeOpsHandle);
static int _EncDone(void *pJpeOpsHandle, JpeBitstreamInfo_t *pEncOutBuf);
JpeOpsCB_t *JpeOpsAcquire(int id);

short unsigned int chrominanceQTable[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
};

short unsigned int luminanceQTable[64] = {
    16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29,
    51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120,
    101, 72, 92, 95, 98, 112, 100, 103, 99,
};

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_OPS;

static inline int _JpeSetInBuf(JpeOps_t *pJpeOps)
{
    int error = 0;
    JpeInBufCfg_t *pInBufCfg = &pJpeOps->tInBufCfg;
    JpeRawData_t *pRawDataCfg = &pJpeOps->tRawDataCfg;

    if (pRawDataCfg->eRawFormat == JPE_RAW_YUYV || pRawDataCfg->eRawFormat == JPE_RAW_YVYU)
    {
        pInBufCfg->uPitchWidth = JPE_MAX(pInBufCfg->uPitchWidth >> 1, pRawDataCfg->uWidth);

        switch (pInBufCfg->eInBufMode)
        {
            case VENC_INPUT_NORMAL:
                pInBufCfg->tCurInBufY.uMiuAddr =
                    pInBufCfg->tInBufY.uMiuAddr
                    + (pRawDataCfg->uCropOffsetY * pInBufCfg->uPitchWidth + pRawDataCfg->uCropOffsetX) * 2;
                pInBufCfg->tCurInBufY.uBufSize = pRawDataCfg->uHeight * pInBufCfg->uPitchWidth * 2;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = 0;
                pInBufCfg->tCurInBufC.uBufSize = 0;
                pInBufCfg->uRingBufStartline = 0;
                pInBufCfg->uRingBufHeight = 0;
                pInBufCfg->tCurInBufY.pVirAddr = 0;
                break;

            case VENC_INPUT_HANDSHAKE:
            case VENC_INPUT_RING:
            {
                u8 mb_unit = 8;

                pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr;
                pInBufCfg->tCurInBufY.uBufSize = 0;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = 0;
                pInBufCfg->tCurInBufC.uBufSize = 0;

                pInBufCfg->tRingBufInfo.uTotalMb = pInBufCfg->uRingBufHeight / mb_unit - 1;
                pInBufCfg->tRingBufInfo.uStartMb = pInBufCfg->uRingBufStartline / mb_unit;
                pInBufCfg->tRingBufInfo.uStartYMiuAddr =
                    pInBufCfg->tInBufY.uMiuAddr + pInBufCfg->tRingBufInfo.uStartMb * pInBufCfg->uPitchWidth * mb_unit;
                pInBufCfg->tRingBufInfo.uStartCMiuAddr = 0;
            }
            case VENC_INPUT_IMI:
                                pInBufCfg->tCurInBufY.pVirAddr = 0;
                pInBufCfg->tCurInBufY.uMiuAddr = 0;
                pInBufCfg->tCurInBufY.uBufSize = 0;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = 0;
                pInBufCfg->tCurInBufC.uBufSize = 0;
                pInBufCfg->uRingBufStartline = 0;
                pInBufCfg->uRingBufHeight = 0;
                break;

            case VENC_INPUT_EMI:
                pInBufCfg->uPitchWidth = JPE_MAX(pInBufCfg->uPitchWidth >> 1, pRawDataCfg->uWidth);
                pInBufCfg->tCurInBufY.pVirAddr = 0;
                pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr;
                pInBufCfg->tCurInBufY.uBufSize = 0;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = 0;
                pInBufCfg->tCurInBufC.uBufSize = 0;
                pInBufCfg->uRingBufStartline = 0;
                pInBufCfg->uRingBufHeight = 0;
                break;

            default:
                break;
        }
    }
    else if (pRawDataCfg->eRawFormat == JPE_RAW_NV12 || pRawDataCfg->eRawFormat == JPE_RAW_NV21)
    {
        pInBufCfg->uPitchWidth = JPE_MAX(pInBufCfg->uPitchWidth, pRawDataCfg->uWidth);

        switch (pInBufCfg->eInBufMode)
        {
            case VENC_INPUT_NORMAL:
                pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr + pRawDataCfg->uCropOffsetX
                                                 + pRawDataCfg->uCropOffsetY * pInBufCfg->uPitchWidth;
                pInBufCfg->tCurInBufY.uBufSize = pInBufCfg->uPitchWidth * pRawDataCfg->uHeight;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = pInBufCfg->tInBufC.uMiuAddr + pRawDataCfg->uCropOffsetX
                                                 + pRawDataCfg->uCropOffsetY * pInBufCfg->uPitchWidth / 2;
                pInBufCfg->tCurInBufC.uBufSize = pInBufCfg->uPitchWidth * pRawDataCfg->uHeight / 2;
                pInBufCfg->uRingBufStartline = 0;
                pInBufCfg->uRingBufHeight = 0;
                pInBufCfg->tCurInBufY.pVirAddr = 0;
                break;

            case VENC_INPUT_HANDSHAKE:
            case VENC_INPUT_RING:
            {
                u8 mb_unit = 16;

                pInBufCfg->tCurInBufY.pVirAddr = 0;
                pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr;
                pInBufCfg->tCurInBufY.uBufSize = 0;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = pInBufCfg->tInBufC.uMiuAddr;
                pInBufCfg->tCurInBufC.uBufSize = 0;

                pInBufCfg->tRingBufInfo.uTotalMb = pInBufCfg->uRingBufHeight / mb_unit - 1;
                pInBufCfg->tRingBufInfo.uStartMb = pInBufCfg->uRingBufStartline / mb_unit;
                pInBufCfg->tRingBufInfo.uStartYMiuAddr =
                    pInBufCfg->tInBufY.uMiuAddr + pInBufCfg->tRingBufInfo.uStartMb * pInBufCfg->uPitchWidth * mb_unit;
                pInBufCfg->tRingBufInfo.uStartCMiuAddr =
                    pInBufCfg->tInBufC.uMiuAddr
                    + pInBufCfg->tRingBufInfo.uStartMb * pInBufCfg->uPitchWidth * mb_unit / 2;
                break;
            }

            case VENC_INPUT_IMI:
                                pInBufCfg->tCurInBufY.pVirAddr = 0;
                pInBufCfg->tCurInBufY.uMiuAddr = 0;
                pInBufCfg->tCurInBufY.uBufSize = 0;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = JPE_IMI_C_ADDR;
                pInBufCfg->tCurInBufC.uBufSize = 0;
                pInBufCfg->uRingBufStartline = 0;
                pInBufCfg->uRingBufHeight = 0;
                break;

            case VENC_INPUT_EMI:
                pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr;
                pInBufCfg->tCurInBufY.uBufSize = 0;
                pInBufCfg->tCurInBufC.pVirAddr = 0;
                pInBufCfg->tCurInBufC.uMiuAddr = pInBufCfg->tInBufC.uMiuAddr;
                pInBufCfg->tCurInBufC.uBufSize = 0;
                pInBufCfg->uRingBufStartline = 0;
                pInBufCfg->uRingBufHeight = 0;
                pInBufCfg->tCurInBufY.pVirAddr = 0;
                break;

            default:
                break;
        }
    }

    return error;
}

static void *_JpeJob(void *pJpeOpsHandle)
{
    return (void *)((int)pJpeOpsHandle + 0x450);
}

static int _OpsFree(void *pJpeOpsHandle)
{
    if (*(void **)((int)pJpeOpsHandle + 0x444) != NULL)
    {
        CamOsMemRelease(*(void **)((int)pJpeOpsHandle + 0x444));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)pJpeOpsHandle + 0x444) = 0;
    }
    if (*(void **)((int)pJpeOpsHandle + 0x458) != NULL)
    {
        CamOsMemRelease(*(void **)((int)pJpeOpsHandle + 0x458));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)pJpeOpsHandle + 0x458) = 0;
    }
    if (*(void **)((int)pJpeOpsHandle + 0x2a8) != NULL)
    {
        CamOsMemRelease(*(void **)((int)pJpeOpsHandle + 0x2a8));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)pJpeOpsHandle + 0x2a8) = 0;
    }
    CamOsMemRelease(pJpeOpsHandle);
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    return 0;
}

static int _SetConf(void *pJpeOpsHandle, JpeCfg *pJpeSetCfg)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;
    JpeRCEncParam *pRCEncParams = &pJpeOps->tRCEncParam;
    int error = 0;

    switch (pJpeSetCfg->type)
    {
        case JPE_CFG_INBUF:
            pJpeOps->tInBufCfg = pJpeSetCfg->args.tInBufCfg;
            error = _JpeSetInBuf(pJpeOps);
            break;
        case JPE_CFG_OUTBUF:
            pJpeOps->tOutBufCfg = pJpeSetCfg->args.tOutBufCfg;
            break;
        case JPE_CFG_CMDQ:
            pJpeOps->tCmdqCfg = pJpeSetCfg->args.tCmdqCfg;
            break;
        case JPE_CFG_INTERNALBUF:
            {
                int num;
                JpeBuffer_t tTempBuf;
                JpeInternalBuf *pInternalBufCfg = &pJpeOps->tInternalBufCfg;
                JpeBuffer_t *pDumpRegBuf;
                JpeBuffer_t *pInputStaticBuf;
                if (pJpeSetCfg->args.tInternalBufCfg.tTotalBuf.uBufSize == 0)
                {
                    memset(pInternalBufCfg, 0, sizeof(JpeInternalBuf));
                    break;
                }
                pInternalBufCfg->tTotalBuf = pJpeSetCfg->args.tInternalBufCfg.tTotalBuf;
                tTempBuf = pInternalBufCfg->tTotalBuf;
                for (num = 0; num < 1; num++)
                {
                    if (tTempBuf.uMiuAddr & 0xF)
                    {
                        VEN_ERR("Dump buf(%x) need %d align\n", tTempBuf.uMiuAddr, 16);
                        error = -1;
                        break;
                    }
                    pDumpRegBuf = &pInternalBufCfg->tDumpReg[num].tBuffer;
                    pDumpRegBuf->pVirAddr = tTempBuf.pVirAddr;
                    pDumpRegBuf->uMiuAddr = tTempBuf.uMiuAddr;
                    pInternalBufCfg->tDumpReg[num].bUsed = 0;
                    tTempBuf.pVirAddr += pDumpRegBuf->uBufSize;
                    tTempBuf.uMiuAddr += pDumpRegBuf->uBufSize;
                    if (tTempBuf.pVirAddr > pJpeSetCfg->args.tInternalBufCfg.tTotalBuf.pVirAddr + pJpeSetCfg->args.tInternalBufCfg.tTotalBuf.uBufSize)
                    {
                        VEN_ERR("internal buf not enough\n");
                        error = -1;
                        break;
                    }
                }
                if (tTempBuf.uMiuAddr & 0xFF)
                {
                    VEN_ERR("Dump buf(%x) need %d align\n", tTempBuf.uMiuAddr, 256);
                    error = -1;
                    break;
                }
                pInputStaticBuf = &pInternalBufCfg->tInputStaticBuf.tBuffer;
                pInputStaticBuf->pVirAddr = tTempBuf.pVirAddr;
                pInputStaticBuf->uMiuAddr = tTempBuf.uMiuAddr;
                tTempBuf.pVirAddr += pInputStaticBuf->uBufSize;
                if (tTempBuf.pVirAddr <= pInternalBufCfg->tTotalBuf.pVirAddr + pInternalBufCfg->tTotalBuf.uBufSize)
                    break;
                VEN_ERR("internal buf not enough\n");
                error = -1;
                break;
            }
        case JPE_CFG_RAWDATA:
            pJpeOps->tRawDataCfg = pJpeSetCfg->args.tRawDataCfg;
            pJpeOps->bHeaderEncodeFlag = 1;
            pRCEncParams->nChangeRcParams = 1;
            break;
        case JPE_CFG_RC:
            pJpeOps->tRCCfg = pJpeSetCfg->args.tRCCfg;
            pJpeOps->bHeaderEncodeFlag = 1;
            pRCEncParams->nChangeRcParams = 1;
            break;
        case JPE_CFG_FRAME:
            pJpeOps->tFrameCfg = pJpeSetCfg->args.tFrameCfg;
            break;
        case JPE_CFG_RST:
            pJpeOps->tRstCfg = pJpeSetCfg->args.tRstCfg;
            pJpeOps->bHeaderEncodeFlag = 1;
            break;
        case JPE_CFG_HEAD:
            pJpeOps->tHeadCfg = pJpeSetCfg->args.tHeadCfg;
            pJpeOps->bHeaderEncodeFlag = 1;
            break;
        case JPE_CFG_FLUSH_CACHE:
            pJpeOps->tFlushCfg = pJpeSetCfg->args.tFlushCfg;
            break;
        case JPE_CFG_USER_DATA:
            {
                int idx;
                int realSize;
                uint8 *pInUserData;
                uint8 *pOpsUserData;
                if (pJpeOps->tUserDataCfg.pUserData == NULL)
                {
                    MEM_CALLOC_SET(pJpeOps->tUserDataCfg.pUserData, JPE_USER_DATA_SIZE);
                    if (pJpeOps->tUserDataCfg.pUserData == NULL)
                    {
                        VEN_ERR("user data memory alloc fail \n");
                        break;
                    }
                }
                pInUserData = pJpeSetCfg->args.tUserData.pUserData;
                pOpsUserData = pJpeOps->tUserDataCfg.pUserData;
                pOpsUserData[0] = 0xFF;
                pOpsUserData[1] = 0xFE;
                pOpsUserData[2] = 0;
                pOpsUserData[3] = 0;
                for (idx = 0, realSize = 4; idx < pJpeSetCfg->args.tUserData.uUserDataSize; idx++)
                {
                    if (pInUserData[idx] == 0xFF)
                    {
                        pOpsUserData[realSize++] = pInUserData[idx];
                        pOpsUserData[realSize++] = 0;
                    }
                    else
                        pOpsUserData[realSize++] = pInUserData[idx];
                }
                pJpeOps->tUserDataCfg.uUserDataSize = realSize;
                realSize -= 2;
                pOpsUserData[2] = realSize >> 8;
                pOpsUserData[3] = realSize & 0xFF;
                break;
            }
        default:
            VEN_WRN("unkonw setconfig type %d\n", pJpeSetCfg->type);
            error = -1;
            break;
    }
    return error;
}

static int _GetConf(void *pJpeOpsHandle, JpeCfg *pJpeGetCfg)
{
    int iVar1;
    input_mode_e *piVar2;
    size_t __n;
    input_mode_e *piVar3;
    uint32 uVar4;

    switch(pJpeGetCfg->type)
    {
        case JPE_CFG_INBUF:
        iVar1 = 0xac;
        __n = 0x54;
        goto LAB_00071d58;
        case JPE_CFG_OUTBUF:
        piVar2 = (input_mode_e *)((int)pJpeOpsHandle + 0x100);
        do
        {
            pJpeGetCfg = (JpeCfg *)&pJpeGetCfg->args;
            piVar3 = piVar2 + 1;
            ((JpeInBufCfg_t *)pJpeGetCfg)->eInBufMode = *piVar2;
            piVar2 = piVar3;
        } while (piVar3 != (input_mode_e *)((int)pJpeOpsHandle + 0x118));
        break;
        case JPE_CFG_CMDQ:
        *(u32 *)((int)pJpeOpsHandle + 0x120) = *(u32 *)((int)pJpeOpsHandle + 0x458);
        *(u32 *)((int)pJpeOpsHandle + 0x124) = *(u32 *)((int)pJpeOpsHandle + 0x45c);
        *(u32 *)((int)pJpeOpsHandle + 0x128) = *(u32 *)((int)pJpeOpsHandle + 0x460);
        piVar2 = (input_mode_e *)((int)pJpeOpsHandle + 0x118);
        do
        {
            pJpeGetCfg = (JpeCfg *)&pJpeGetCfg->args;
            piVar3 = piVar2 + 1;
            ((JpeInBufCfg_t *)pJpeGetCfg)->eInBufMode = *piVar2;
            piVar2 = piVar3;
        } while (piVar3 != (input_mode_e *)((int)pJpeOpsHandle + 300));
        break;
        case JPE_CFG_QUERY_INTERNALBUF:
        __memzero((input_mode_e *)((int)pJpeOpsHandle + 300),0xc);
        *(u32 *)((int)pJpeOpsHandle + 0x140) = 0;
        *(u32 *)((int)pJpeOpsHandle + 0x150) = 0x100;
        *(u32 *)((int)pJpeOpsHandle + 0x134) = *(int *)((int)pJpeOpsHandle + 0x134) + 0x10ffU & 0xfffff000;
        piVar2 = (input_mode_e *)((int)pJpeOpsHandle + 300);
        do
        {
            pJpeGetCfg = (JpeCfg *)&pJpeGetCfg->args;
            piVar3 = piVar2 + 1;
            ((JpeInBufCfg_t *)pJpeGetCfg)->eInBufMode = *piVar2;
            piVar2 = piVar3;
        } while (piVar3 != (input_mode_e *)((int)pJpeOpsHandle + 0x154));
        break;
        case JPE_CFG_INTERNALBUF:
        piVar2 = (input_mode_e *)((int)pJpeOpsHandle + 300);
        do
        {
            pJpeGetCfg = (JpeCfg *)&pJpeGetCfg->args;
            piVar3 = piVar2 + 1;
            ((JpeInBufCfg_t *)pJpeGetCfg)->eInBufMode = *piVar2;
            piVar2 = piVar3;
        } while (piVar3 != (input_mode_e *)((int)pJpeOpsHandle + 0x154));
        break;
        case JPE_CFG_RAWDATA:
        piVar2 = (input_mode_e *)((int)pJpeOpsHandle + 0x154);
        do
        {
            pJpeGetCfg = (JpeCfg *)&pJpeGetCfg->args;
            piVar3 = piVar2 + 1;
            ((JpeInBufCfg_t *)pJpeGetCfg)->eInBufMode = *piVar2;
            piVar2 = piVar3;
        } while (piVar3 != (input_mode_e *)((int)pJpeOpsHandle + 0x170));
        break;
        case JPE_CFG_RC:
        iVar1 = 0x170;
        __n = 0x124;
LAB_00071d58:
        memcpy(&pJpeGetCfg->args,(void *)((int)pJpeOpsHandle + iVar1),__n);
        break;
        case JPE_CFG_FRAME:
        (pJpeGetCfg->args).tInBufCfg.eInBufMode = *(input_mode_e *)((int)pJpeOpsHandle + 0x294);
        uVar4 = *(uint32 *)((int)pJpeOpsHandle + 0x298);
        goto LAB_00071d74;
        case JPE_CFG_RST:
        (pJpeGetCfg->args).tInBufCfg.eInBufMode = *(input_mode_e *)((int)pJpeOpsHandle + 0x29c);
        uVar4 = *(uint32 *)((int)pJpeOpsHandle + 0x2a0);
LAB_00071d74:
        (pJpeGetCfg->args).tInBufCfg.uMiuIdx = uVar4;
        break;
        case JPE_CFG_HEAD:
        (pJpeGetCfg->args).tCmdqCfg.bCmdqEnable = *(bool *)((int)pJpeOpsHandle + 0x2a4);
        break;
        default:
        if (0 < ven_log_filters[6].log_level)
        {
            CamOsPrintf("[ven-w][%s] unkonw getconfig type %d\n",ven_log_filters[6].tag_str, pJpeGetCfg->type);
        }
        return -1;
    }
    return 0;
}

static int _EncBuff(void *pJpeOpsHandle)
{
    void *pvVar1;
    u16 uVar2;
    int iVar3;
    u32 uVar4;
    int a6;
    int a5;
    int iVar5;
    int local_28;
    int picTargetBit;

    iVar3 = ven_log_filters[6].log_level;
    local_28 = 0;
    picTargetBit = 0;
    if (*(int *)((int)pJpeOpsHandle + 0x170) == 0)
    {
        iVar3 = *(int *)((int)pJpeOpsHandle + 0x274);
LAB_0007241c:
        *(int *)((int)pJpeOpsHandle + 700) = iVar3;
    }
    else if (*(int *)((int)pJpeOpsHandle + 0x170) == 1)
    {
        if (*(int *)((int)pJpeOpsHandle + 0x3c4) == 1)
        {
            iVar5 = *(int *)((int)pJpeOpsHandle + 0x280);
            if ((((((*(int *)((int)pJpeOpsHandle + 0x430) != iVar5) || (*(int *)((int)pJpeOpsHandle + 0x434) != *(int *)((int)pJpeOpsHandle + 0x274))) || (*(int *)((int)pJpeOpsHandle + 0x43c) != 100 - *(int *)((int)pJpeOpsHandle + 0x27c))) || ((*(int *)((int)pJpeOpsHandle + 0x438) != 100 - *(int *)((int)pJpeOpsHandle + 0x278) || (*(int *)((int)pJpeOpsHandle + 0x3cc) != *(int *)((int)pJpeOpsHandle + 0x290))))) || ((*(int *)((int)pJpeOpsHandle + 0x42c) != *(int *)((int)pJpeOpsHandle + 0x28c) || ((*(int *)((int)pJpeOpsHandle + 0x420) != *(int *)((int)pJpeOpsHandle + 0x160) || (*(int *)((int)pJpeOpsHandle + 0x424) != *(int *)((int)pJpeOpsHandle + 0x164))))))) || (((u32)*(u16 *)((int)pJpeOpsHandle + 0x42a) != *(u32 *)((int)pJpeOpsHandle + 0x288) || ((u32)*(u16 *)((int)pJpeOpsHandle + 0x428) != *(u32 *)((int)pJpeOpsHandle + 0x284)))) )
            {
                a5 = 100 - *(int *)((int)pJpeOpsHandle + 0x27c);
                *(int *)((int)pJpeOpsHandle + 0x42c) = *(int *)((int)pJpeOpsHandle + 0x28c);
                a6 = 100 - *(int *)((int)pJpeOpsHandle + 0x278);
                *(int *)((int)pJpeOpsHandle + 0x3cc) = *(int *)((int)pJpeOpsHandle + 0x290);
                *(int *)((int)pJpeOpsHandle + 0x430) = iVar5;
                *(int *)((int)pJpeOpsHandle + 0x434) = *(int *)((int)pJpeOpsHandle + 0x274);
                *(int *)((int)pJpeOpsHandle + 0x43c) = a5;
                *(int *)((int)pJpeOpsHandle + 0x438) = a6;
                *(int *)((int)pJpeOpsHandle + 0x420) = *(int *)((int)pJpeOpsHandle + 0x160);
                *(int *)((int)pJpeOpsHandle + 0x424) = *(int *)((int)pJpeOpsHandle + 0x164);
                *(short *)((int)pJpeOpsHandle + 0x42a) = (short)*(u32 *)((int)pJpeOpsHandle + 0x288);
                *(short *)((int)pJpeOpsHandle + 0x428) = (short)*(u32 *)((int)pJpeOpsHandle + 0x284);
                if (2 < iVar3)
                {
                    CamOsPrintf("[ven-i][%s] setcfg rc initial_delay:%d, bitrate:%d, qp:%d, maxqp:%d, minqp:%d, width:%d, height:%d, rate_den:%d, rate_num:%d buf_level:%d\n" ,ven_log_filters[6].tag_str,*(int *)((int)pJpeOpsHandle + 0x28c),iVar5, *(int *)((int)pJpeOpsHandle + 0x274),a5,a6, *(int *)((int)pJpeOpsHandle + 0x160),*(int *)((int)pJpeOpsHandle + 0x164), *(u32 *)((int)pJpeOpsHandle + 0x288) & 0xffff, *(u32 *)((int)pJpeOpsHandle + 0x284) & 0xffff, *(int *)((int)pJpeOpsHandle + 0x290));
                }
                jpe_enc_rc_init((rc_pic_t *)((int)pJpeOpsHandle + 0x3d0));
                jpe_enc_rc_seq_init((rc_pic_t *)((int)pJpeOpsHandle + 0x3d0), (seq_t *)((int)pJpeOpsHandle + 0x420), *(int *)((int)pJpeOpsHandle + 0x3cc),4);
            }
            *(u32 *)((int)pJpeOpsHandle + 0x3c4) = 0;
        }
        jpe_enc_rc_pic_init((rc_pic_t *)((int)pJpeOpsHandle + 0x3d0),&local_28,&picTargetBit);
        iVar3 = 100 - local_28;
        if (*(int *)((int)pJpeOpsHandle + 700) != iVar3)
        {
            *(u8 *)((int)pJpeOpsHandle + 0x2b4) = 1;
            goto LAB_0007241c;
        }
    }
    if (2 < ven_log_filters[6].log_level)
    {
        CamOsPrintf("[ven-i][%s] %s, rc_mode %d, qf %u\n",ven_log_filters[6].tag_str,__func__, *(int *)((int)pJpeOpsHandle + 0x170),*(u32 *)((int)pJpeOpsHandle + 700));
    }
    if (*(int *)((int)pJpeOpsHandle + 700) == 0) goto LAB_00072492;
    if (*(int *)((int)pJpeOpsHandle + 0x294) != 0)
    {
        *(int *)((int)pJpeOpsHandle + 700) = *(int *)((int)pJpeOpsHandle + 700) - *(int *)((int)pJpeOpsHandle + 0x294);
        *(u32 *)((int)pJpeOpsHandle + 0x294) = 0;
        *(u8 *)((int)pJpeOpsHandle + 0x2b4) = 1;
    }
    iVar3 = iClip3(1,0x5a,*(int *)((int)pJpeOpsHandle + 700));
    *(int *)((int)pJpeOpsHandle + 700) = iVar3;
    if (iVar3 < 1)
    {
        iVar3 = 1;
LAB_0007247c:
        iVar3 = ((int)(5000) / (int)(iVar3));
    }
    else
    {
        if (iVar3 < 0x65)
        {
            if (iVar3 < 0x32) goto LAB_0007247c;
        }
        else
        {
            iVar3 = 100;
        }
        iVar3 = (100 - iVar3) * 2;
    }
    *(int *)((int)pJpeOpsHandle + 0x2c0) = iVar3;
LAB_00072492:
    if ((*(char *)((int)pJpeOpsHandle + 0x2a4) == 0) || (*(char *)((int)pJpeOpsHandle + 0x2b4) != 0))
    {
        if (*(int *)((int)pJpeOpsHandle + 700) == 0)
        {
            memcpy((void *)((int)pJpeOpsHandle + 0x2c4),(void *)((int)pJpeOpsHandle + 0x174),0x80);
            memcpy((void *)((int)pJpeOpsHandle + 0x344),(void *)((int)pJpeOpsHandle + 500),0x80);
        }
        else
        {
            iVar5 = *(int *)((int)pJpeOpsHandle + 0x2c0);
            iVar3 = 0;
            pvVar1 = pJpeOpsHandle;
            do
            {
                iVar3 = iVar3 + 1;
                uVar4 = ((u32)((u64)(iVar5 * (u32)*(u16 *)((int)pvVar1 + 0x174) + 0x32) * 0x51eb851f >> 0x20) & 0x1fffff) >> 5;
                if (0xfe < uVar4)
                {
                    uVar4 = 0xff;
                }
                uVar2 = (u16)uVar4;
                if (uVar4 == 0)
                {
                    uVar2 = 1;
                }
                *(u16 *)((int)pvVar1 + 0x2c4) = uVar2;
                uVar4 = ((u32)((u64)(iVar5 * (u32)*(u16 *)((int)pvVar1 + 500) + 0x32) * 0x51eb851f >> 0x20) & 0x1fffff) >> 5;
                if (0xfe < uVar4)
                {
                    uVar4 = 0xff;
                }
                uVar2 = (u16)uVar4;
                if (uVar4 == 0)
                {
                    uVar2 = 1;
                }
                *(u16 *)((int)pvVar1 + 0x344) = uVar2;
                pvVar1 = (void *)((int)pvVar1 + 2);
            } while (iVar3 != 0x40);
        }
        iVar3 = drv_jpegenc_encoder_HwJpegMarkerInit(pJpeOpsHandle);
        if (iVar3 != 0)
        {
            if (ven_log_filters[6].log_level < 0)
            {
                return iVar3;
            }
            CamOsPrintf("[ven-e][%s] drv_jpegenc_encoder_HwJpegMarkerInit fail\n", ven_log_filters[6].tag_str);
            return iVar3;
        }
        *(u8 *)((int)pJpeOpsHandle + 0x2b4) = 0;
    }
    else
    {
        *(u32 *)((int)pJpeOpsHandle + 0x448) = 0;
    }
    iVar3 = *(int *)((int)pJpeOpsHandle + 0x448);
    *(int *)((int)pJpeOpsHandle + 0x10c) = *(int *)((int)pJpeOpsHandle + 0x100) + iVar3;
    *(int *)((int)pJpeOpsHandle + 0x110) = *(int *)((int)pJpeOpsHandle + 0x104) + iVar3;
    *(int *)((int)pJpeOpsHandle + 0x114) = *(int *)((int)pJpeOpsHandle + 0x108) - iVar3;
    return 0;
}

static int _EncConf(void *pJpeOpsHandle)
{
    u8 uVar1;
    short sVar2;
    char *pcVar3;
    u16 uVar4;
    u32 *puVar5;
    u8 bVar6;
    u16 uVar7;
    u16 uVar8;
    u32 *puVar9;
    u32 uVar11;
    u32 *puVar10;

    uVar11 = *(u32 *)((int)pJpeOpsHandle + 0x154);
    if (*(char *)((int)pJpeOpsHandle + 0x28) != 0)
    {
        if (ven_log_filters[6].log_level < 0)
        {
            return -1;
        }
        pcVar3 = "[ven-e][%s] EncQueue not enough\n";
        goto LAB_000719da;
    }
    *(int *)((int)pJpeOpsHandle + 0x450) = (int)pJpeOpsHandle + 0x20;
    *(u8 *)((int)pJpeOpsHandle + 0x28) = 1;
    *(int *)((int)pJpeOpsHandle + 0x2c) = 1 << (*(u32 *)((int)pJpeOpsHandle + 0x1c) & 0xff);
    memcpy((void *)((int)pJpeOpsHandle + 0x30),(void *)((int)pJpeOpsHandle + 0xac),0x54);
    puVar5 = (u32 *)((int)pJpeOpsHandle + 0x84);
    puVar9 = (u32 *)((int)pJpeOpsHandle + 0x100);
    do
    {
        puVar10 = puVar9 + 1;
        *puVar5 = *puVar9;
        puVar5 = puVar5 + 1;
        puVar9 = puVar10;
    } while (puVar10 != (u32 *)((int)pJpeOpsHandle + 0x118));
    *(int *)((int)pJpeOpsHandle + 0xa0) = (int)pJpeOpsHandle + 0x148;
    *(u8 *)((int)pJpeOpsHandle + 0x29) = *(u8 *)((int)pJpeOpsHandle + 0x118);
    *(u8 *)((int)pJpeOpsHandle + 0x454) = *(u8 *)((int)pJpeOpsHandle + 0x118);
    *(int *)((int)pJpeOpsHandle + 0x464) = (int)pJpeOpsHandle + 0x2c4;
    *(int *)((int)pJpeOpsHandle + 0x468) = (int)pJpeOpsHandle + 0x344;
    *(u32 *)((int)pJpeOpsHandle + 0xa8) = *(u32 *)((int)pJpeOpsHandle + 0x448);
    *(u32 *)((int)pJpeOpsHandle + 0xa4) = 0;
    *(u8 *)((int)pJpeOpsHandle + 0x2a) = 0;
    *(u32 *)((int)pJpeOpsHandle + 0x45c) = 0;
    *(u32 *)((int)pJpeOpsHandle + 0x460) = 0;
    *(u8 *)((int)pJpeOpsHandle + 0x474) = *(u8 *)((int)pJpeOpsHandle + 0x474) & 0xf8;
    switch(uVar11)
    {
        case 0:
        bVar6 = *(u8 *)((int)pJpeOpsHandle + 0x474) | 8;
        break;
        case 1:
        bVar6 = *(u8 *)((int)pJpeOpsHandle + 0x474) | 8;
        goto LAB_00071a18;
        default:
        goto LAB_00071a28;
        case 3:
        bVar6 = *(u8 *)((int)pJpeOpsHandle + 0x474) & 0xf7;
        break;
        case 4:
        bVar6 = *(u8 *)((int)pJpeOpsHandle + 0x474) & 0xf7;
LAB_00071a18:
        *(u8 *)((int)pJpeOpsHandle + 0x474) = bVar6;
        bVar6 = *(u8 *)((int)pJpeOpsHandle + 0x4e7) | 0x80;
        goto LAB_00071a24;
    }
    *(u8 *)((int)pJpeOpsHandle + 0x474) = bVar6;
    bVar6 = *(u8 *)((int)pJpeOpsHandle + 0x4e7) & 0x7f;
LAB_00071a24:
    *(u8 *)((int)pJpeOpsHandle + 0x4e7) = bVar6;
LAB_00071a28:
    *(u8 *)((int)pJpeOpsHandle + 0x474) = *(u8 *)((int)pJpeOpsHandle + 0x474) & 0xf;
    *(u8 *)((int)pJpeOpsHandle + 0x475) = 0;
    *(u16 *)((int)pJpeOpsHandle + 0x476) = *(u16 *)((int)pJpeOpsHandle + 0x476) & 0xc000 | (short)*(u32 *)((int)pJpeOpsHandle + 0x160) + 0xfU & 0x3ff0;
    sVar2 = (short)*(u32 *)((int)pJpeOpsHandle + 0x164);
    if (uVar11 < 2)
    {
        uVar4 = sVar2 + 7;
        uVar7 = 0x3ff8;
    }
    else
    {
        uVar4 = sVar2 + 0xf;
        uVar7 = 0x3ff0;
    }
    *(u16 *)((int)pJpeOpsHandle + 0x478) = *(u16 *)((int)pJpeOpsHandle + 0x478) & 0xc000 | uVar7 & uVar4;
    *(char *)((int)pJpeOpsHandle + 0x47e) = (char)((u32)*(u32 *)((int)pJpeOpsHandle + 0xdc) >> 0x18);
    *(short *)((int)pJpeOpsHandle + 0x47c) = (short)((u32)*(u32 *)((int)pJpeOpsHandle + 0xdc) >> 8);
    *(u16 *)((int)pJpeOpsHandle + 0x480) = 0;
    *(char *)((int)pJpeOpsHandle + 0x486) = (char)((u32)*(u32 *)((int)pJpeOpsHandle + 0xe8) >> 0x18);
    *(short *)((int)pJpeOpsHandle + 0x484) = (short)((u32)*(u32 *)((int)pJpeOpsHandle + 0xe8) >> 8);
    *(u8 *)((int)pJpeOpsHandle + 0x490) = *(u8 *)((int)pJpeOpsHandle + 0x490) | 0x3f;
    *(u8 *)((int)pJpeOpsHandle + 0x482) = 0;
    *(u8 *)((int)pJpeOpsHandle + 0x492) = *(u8 *)((int)pJpeOpsHandle + 0x492) | 4;
    *(u16 *)((int)pJpeOpsHandle + 0x488) = 0;
    uVar11 = *(u16 *)((int)pJpeOpsHandle + 0x492) & 0xfffffe07;
    *(u16 *)((int)pJpeOpsHandle + 0x492) = (u16)uVar11 | 0xf8;
    *(u8 *)((int)pJpeOpsHandle + 0x48a) = 0;
    *(u8 *)((int)pJpeOpsHandle + 0x493) = (u8)(uVar11 >> 8) & 0xf9 | 0x80;
    uVar11 = *(u32 *)((int)pJpeOpsHandle + 0x29c);
    *(u8 *)((int)pJpeOpsHandle + 0x49e) = *(u8 *)((int)pJpeOpsHandle + 0x49e) & 0xf8;
    if (uVar11 == 0)
    {
        *(u8 *)((int)pJpeOpsHandle + 0x4b6) = *(u8 *)((int)pJpeOpsHandle + 0x4b6) & 0xfe;
        *(u16 *)((int)pJpeOpsHandle + 0x4b6) = *(u16 *)((int)pJpeOpsHandle + 0x4b6) & 1;
        uVar4 = 0;
    }
    else
    {
        *(u8 *)((int)pJpeOpsHandle + 0x4b6) = *(u8 *)((int)pJpeOpsHandle + 0x4b6) | 1;
        uVar4 = (u16)(uVar11 >> 0xf);
        *(u16 *)((int)pJpeOpsHandle + 0x4b6) = *(u16 *)((int)pJpeOpsHandle + 0x4b6) & 1 | (u16)((uVar11 & 0x7fff) << 1);
    }
    *(u16 *)((int)pJpeOpsHandle + 0x4b8) = *(u16 *)((int)pJpeOpsHandle + 0x4b8) & 0xf800 | uVar4 & 0x7ff;
    *(u8 *)((int)pJpeOpsHandle + 0x4e6) = *(u8 *)((int)pJpeOpsHandle + 0x4e6) & 0xf0 | 4;
    uVar11 = *(u16 *)((int)pJpeOpsHandle + 0x4e6) & 0xffffe03f | 0x100;
    *(short *)((int)pJpeOpsHandle + 0x4e6) = (short)uVar11;
    uVar1 = (u8)((u32)(*(int *)((int)pJpeOpsHandle + 0xb4) << 0x14) >> 0x18);
    *(u8 *)((int)pJpeOpsHandle + 0x4e4) = uVar1;
    *(u8 *)((int)pJpeOpsHandle + 0x4e5) = uVar1;
    *(u8 *)((int)pJpeOpsHandle + 0x4e7) = (u8)(uVar11 >> 8) & 0xbf;
    bVar6 = (u8)((u32)(*(int *)((int)pJpeOpsHandle + 0xb4) << 0x12) >> 0x18);
    *(u8 *)((int)pJpeOpsHandle + 0x4ec) = *(u8 *)((int)pJpeOpsHandle + 0x4ec) & 0xfc | bVar6 >> 6;
    *(u8 *)((int)pJpeOpsHandle + 0x4ed) = *(u8 *)((int)pJpeOpsHandle + 0x4ed) & 0xfc | bVar6 >> 6;
    uVar11 = *(u16 *)((int)pJpeOpsHandle + 0x4ea) & 0xfffff800;
    *(u16 *)((int)pJpeOpsHandle + 0x4ea) = (u16)uVar11 | 1;
    *(u8 *)((int)pJpeOpsHandle + 0x4f0) = *(u8 *)((int)pJpeOpsHandle + 0x4f0) & 0xc0;
    *(u16 *)((int)pJpeOpsHandle + 0x518) = 0x8000;
    *(u8 *)((int)pJpeOpsHandle + 0x4eb) = (u8)(uVar11 >> 8) & 0x3f | 0x80;
    uVar11 = *(u32 *)((int)pJpeOpsHandle + 0xac);
    *(u8 *)((int)pJpeOpsHandle + 0x4f1) = *(u8 *)((int)pJpeOpsHandle + 0x4f1) | 0x3f;
    if (uVar11 != 4)
    {
        if (4 < uVar11)
        {
            if ((uVar11 == 8) || (uVar11 == 0x10))
            {
                *(u8 *)((int)pJpeOpsHandle + 0x4eb) = *(u8 *)((int)pJpeOpsHandle + 0x4eb) & 0x3f;
                *(u8 *)((int)pJpeOpsHandle + 0x474) = *(u8 *)((int)pJpeOpsHandle + 0x474) & 0xf | (u8)((*(u32 *)((int)pJpeOpsHandle + 0xd0) & 0xf) << 4);
                *(u8 *)((int)pJpeOpsHandle + 0x4e7) = *(u8 *)((int)pJpeOpsHandle + 0x4e7) | 0x40;
                *(u8 *)((int)pJpeOpsHandle + 0x4f0) = *(u8 *)((int)pJpeOpsHandle + 0x4f0) | 0x20;
                switch(*(u32 *)((int)pJpeOpsHandle + 0x154))
                {
                    case 0:
                    case 1:
                    uVar8 = 0;
                    break;
                    default:
                    goto LAB_00071c58;
                    case 3:
                    case 4:
                    uVar8 = 1;
                }
                *(u16 *)((int)pJpeOpsHandle + 0x518) = uVar8;
            }
LAB_00071c58:
            return 0;
        }
        if (uVar11 != 2)
        {
            return 0;
        }
    }
    *(u8 *)((int)pJpeOpsHandle + 0x474) = *(u8 *)((int)pJpeOpsHandle + 0x474) & 0xf | (u8)((*(u32 *)((int)pJpeOpsHandle + 0xd0) & 0xf) << 4);
    *(u8 *)((int)pJpeOpsHandle + 0x4eb) = *(u8 *)((int)pJpeOpsHandle + 0x4eb) & 0x3f;
    if (-1 < ven_log_filters[6].log_level)
    {
        pcVar3 = "[ven-e][%s] not support ring mod\n";
LAB_000719da:
        CamOsPrintf(pcVar3,ven_log_filters[6].tag_str);
    }
    return -1;
}

static int _EncDone(void *pJpeOpsHandle, JpeBitstreamInfo_t *pEncOutBuf)
{
    int real_pic_bit;
    int32 filler_bytes_size;

    filler_bytes_size = 0;
    real_pic_bit = pEncOutBuf->uOutputSize << 3;
    if (*(int *)((int)pJpeOpsHandle + 0x170) == 1)
    {
        jpe_enc_rc_pic_end((rc_pic_t *)((int)pJpeOpsHandle + 0x3d0), 100 - *(int *)((int)pJpeOpsHandle + 700),real_pic_bit,&filler_bytes_size);
    }
    *(int *)((int)pJpeOpsHandle + 0x3c8) = real_pic_bit;
    *(u32 *)((int)pJpeOpsHandle + 0x2ac) = 0;
    *(int *)((int)pJpeOpsHandle + 0x2b8) = *(int *)((int)pJpeOpsHandle + 0x2b8) + 1;
    return 0;
}

JpeOpsCB_t *JpeOpsAcquire(int id)
{
    JpeOpsCB_t *p0;
    int (*p0_00)();
    int (*p0_01)();
    char *a0;

    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    p0 = CamOsMemCalloc(1,0x520);
    if (p0 == NULL)
    {
        if (ven_log_filters[6].log_level < 0) goto LAB_00072694;
        a0 = "[ven-e][%s] %s, allc pJpeOps fial\n";
    }
    else
    {
        __memzero(p0,0x520);
        p0->release = _OpsFree;
        p0->set_conf = _SetConf;
        p0->get_conf = _GetConf;
        p0->jpe_job = _JpeJob;
        p0->enc_buff = _EncBuff;
        p0->enc_done = _EncDone;
        p0->enc_conf = _EncConf;
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
        p0_00 = CamOsMemCalloc(1,0x400);
        p0[0x27].jpe_job = p0_00;
        if (p0_00 == NULL)
        {
            if (ven_log_filters[6].log_level < 0) goto LAB_00072694;
            a0 = "[ven-e][%s] %s, allc header vir fial\n";
        }
        else
        {
            __memzero(p0_00,0x400);
            ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
            p0_01 = CamOsMemCalloc(1,0x2000);
            p0[0x27].release = p0_01;
            if (p0_01 != NULL)
            {
                __memzero(p0_01,0x2000);
                p0[0x17].enc_conf = NULL;
                *(u8 *)&p0[0x18].set_conf = 0;
                p0[0xd].set_conf = NULL;
                p0[0x16].enc_buff = (void *)0x46;
                p0[0x16].enc_done = (void *)0x5a;
                p0[0x28].enc_done = (void *)&p0[0x27].enc_buff;
                p0[0x17].get_conf = (void *)0x3e8;
                *(u8 *)&p0[0x18].release = 1;
                p0[0x17].enc_buff = (void *)0x8;
                p0[0x16].release = (void *)0x1;
                p0[0x16].enc_conf = (void *)0x1312d00;
                p0[0x17].set_conf = (void *)0x1;
                p0[0x17].jpe_job = (void *)0x19;
                p0[1].jpe_job = (void *)id;
                memcpy(&p0[0xd].get_conf,luminanceQTable,0x80);
                memcpy(&p0[0x11].enc_conf,chrominanceQTable,0x80);
                return p0;
            }
            if (ven_log_filters[6].log_level < 0) goto LAB_00072694;
            a0 = "[ven-e][%s] %s, allc cmdq vir fial\n";
        }
    }
    CamOsPrintf(a0,ven_log_filters[6].tag_str,(char *)ven_log_filters[6].log_level);
LAB_00072694:
    if (p0[0x27].jpe_job != NULL)
    {
        CamOsMemRelease(p0[0x27].jpe_job);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        p0[0x27].jpe_job = NULL;
    }
    if (p0[0x27].release != NULL)
    {
        CamOsMemRelease(p0[0x27].release);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        p0[0x27].release = NULL;
    }
    if (p0 != NULL)
    {
        CamOsMemRelease(p0);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        return NULL;
    }
    return NULL;
}
