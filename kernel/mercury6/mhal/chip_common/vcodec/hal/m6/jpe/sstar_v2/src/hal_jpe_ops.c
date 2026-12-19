#include "cam_os_wrapper.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_defs.h"
#include "../inc/hal_jpe_ios.h"
#include "../inc/jpe_rc_util.h"
#include "../inc/jpe_enc_rc.h"
#include "../inc/hal_jpe_ops.h"
#include "../inc/hal_jpe_marker.h"
#include "../../../../common/inc/hal_math.h"
#include <linux/string.h>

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
        if (p)                             \
            memset(p, 0, s);               \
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
#define JPE_IMI_C_ADDR      0x14800

#define JPE_MAX(a, b) (((a) > (b)) ? (a) : (b))

static inline int JpegQFactor2Scale(int QFactor);
static inline int _JpeSetInBuf(JpeOps_t *pJpeOps);
static inline int _JpeSetQTable(JpeOps_t *pJpeOps);
static void *_JpeJob(void *pJpeOpsHandle);
static int _OpsFree(void *pJpeOpsHandle);
static int _SetConf(void *pJpeOpsHandle, JpeCfg *pJpeSetCfg);
static inline uint8 checkRCParamsChanged(JpeOps_t *pJpeOps);
static inline void setEncRcParams(JpeOps_t *pJpeOps);
static int _GetConf(void *pJpeOpsHandle, JpeCfg *pJpeGetCfg);
static int _EncBuff(void *pJpeOpsHandle);
static int _EncConf(void *pJpeOpsHandle);
static int _EncDone(void *pJpeOpsHandle, JpeBitstreamInfo_t *pEncOutBuf);
JpeOpsCB_t *JpeOpsAcquire(int id);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_OPS;

u8 luminanceQTable[64] = {16, 11, 10, 16, 24,  40,  51,  61,  12, 12, 14, 19, 26,  58,  60,  55,
                          14, 13, 16, 24, 40,  57,  69,  56,  14, 17, 22, 29, 51,  87,  80,  62,
                          18, 22, 37, 56, 68,  109, 103, 77,  24, 35, 55, 64, 81,  104, 113, 92,
                          49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};

u8 chrominanceQTable[64] = {17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99,
                            24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
                            99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
                            99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};

static inline int JpegQFactor2Scale(int QFactor)
{
    int scale;

    if (QFactor <= 0)
        QFactor = 1;

    if (QFactor > 100)
        QFactor = 100;

    if (QFactor < 50)
        scale = 5000 / QFactor;
    else
        scale = 200 - QFactor * 2;

    return scale;
}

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
                if (pInBufCfg->bDynamicImiEnable)
                {
                    pInBufCfg->tCurInBufY.pVirAddr = 0;
                    pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr;
                }
                else
                {
                    pInBufCfg->tCurInBufY.pVirAddr = 0;
                    pInBufCfg->tCurInBufY.uMiuAddr = 0;
                }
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
                if (pInBufCfg->bDynamicImiEnable)
                {
                    pInBufCfg->tCurInBufY.pVirAddr = 0;
                    pInBufCfg->tCurInBufY.uMiuAddr = pInBufCfg->tInBufY.uMiuAddr;
                    pInBufCfg->tCurInBufY.uBufSize = 0;
                    pInBufCfg->tCurInBufC.pVirAddr = 0;
                    pInBufCfg->tCurInBufC.uMiuAddr = pInBufCfg->tInBufC.uMiuAddr;
                    pInBufCfg->tCurInBufC.uBufSize = 0;
                }
                else
                {
                    pInBufCfg->tCurInBufY.pVirAddr = 0;
                    pInBufCfg->tCurInBufY.uMiuAddr = 0;
                    pInBufCfg->tCurInBufY.uBufSize = 0;
                    pInBufCfg->tCurInBufC.pVirAddr = 0;
                    pInBufCfg->tCurInBufC.uMiuAddr = JPE_IMI_C_ADDR;
                    pInBufCfg->tCurInBufC.uBufSize = 0;
                }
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

static inline int _JpeSetQTable(JpeOps_t *pJpeOps)
{
    int i;
    JpeRC_t *pJpeRC = &pJpeOps->tRCCfg;
    JpeRCEncParam *pRCEncParam = &pJpeOps->tRCEncParam;
    int tempQTable;

    if (pRCEncParam->uFrameQf == 0)
    {
        memcpy(pRCEncParam->uYQTable, pJpeRC->uYQTable, sizeof(pRCEncParam->uYQTable));
        memcpy(pRCEncParam->uCQTable, pJpeRC->uCQTable, sizeof(pRCEncParam->uCQTable));
    }
    else
    {
        for (i = 0; i < 64; i++)
        {
            tempQTable = (pRCEncParam->uQScale * pJpeRC->uYQTable[i] + 50) / 100;
            pRCEncParam->uYQTable[i] = (tempQTable <= 0) ? 1 : ((tempQTable > 255) ? 255 : tempQTable);
            tempQTable = (pRCEncParam->uQScale * pJpeRC->uCQTable[i] + 50) / 100;
            pRCEncParam->uCQTable[i] = (tempQTable <= 0) ? 1 : ((tempQTable > 255) ? 255 : tempQTable);
        }
    }

    return 0;
}

static void *_JpeJob(void *pJpeOpsHandle)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;

    return &pJpeOps->tJpeReg;
}

static int _OpsFree(void *pJpeOpsHandle)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;

    if (pJpeOps->pJpeHeader)
    {
        drv_jpegenc_marker_release(pJpeOps);
        MEM_FREE(pJpeOps->pJpeHeader);
        pJpeOps->pJpeHeader = NULL;
    }

    if (pJpeOps->tJpeReg.pCmdqBuf)
    {
        MEM_FREE(pJpeOps->tJpeReg.pCmdqBuf);
        pJpeOps->tJpeReg.pCmdqBuf = NULL;
    }

    if (pJpeOps->tUserDataCfg.pUserData)
    {
        MEM_FREE(pJpeOps->tUserDataCfg.pUserData);
        pJpeOps->tUserDataCfg.pUserData = NULL;
    }

    MEM_FREE(pJpeOps);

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

            for (num = 0; num < 2; num++)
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
                if (tTempBuf.pVirAddr > pJpeSetCfg->args.tInternalBufCfg.tTotalBuf.pVirAddr
                                            + pJpeSetCfg->args.tInternalBufCfg.tTotalBuf.uBufSize)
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

            if (tTempBuf.pVirAddr > pInternalBufCfg->tTotalBuf.pVirAddr + pInternalBufCfg->tTotalBuf.uBufSize)
            {
                VEN_ERR("internal buf not enough\n");
                error = -1;
                break;
            }
            break;
        }

        case JPE_CFG_RAWDATA:
            pJpeOps->tRawDataCfg = pJpeSetCfg->args.tRawDataCfg;
            pJpeOps->bHeaderEncodeFlag = 1;
            pRCEncParams->nChangeRcParams = 1;
            break;

        case JPE_CFG_RC:
            pJpeOps->tRCCfg = pJpeSetCfg->args.tRCCfg;

            if (pJpeOps->tRCCfg.eRCMod == JPE_RCMOD_CBR)
                pJpeOps->tRCCfg.uQFactor = 0;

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
                {
                    pOpsUserData[realSize++] = pInUserData[idx];
                }
            }

            pJpeOps->tUserDataCfg.uUserDataSize = realSize;
            realSize -= 2;
            pOpsUserData[2] = realSize >> 8;
            pOpsUserData[3] = realSize & 0xFF;
            pJpeOps->bHeaderEncodeFlag = 1;
            break;
        }

        default:
            VEN_WRN("unkonw setconfig type %d\n", pJpeSetCfg->type);
            error = -1;
            break;
    }

    return error;
}

static inline uint8 checkRCParamsChanged(JpeOps_t *pJpeOps)
{
    JpeRCEncParam *pRCEncParams = &pJpeOps->tRCEncParam;
    JpeRC_t *pJpeRC = &pJpeOps->tRCCfg;
    JpeRawData_t *pRawDataCfg = &pJpeOps->tRawDataCfg;

    if (pRCEncParams->tSeq.target_rate != pJpeRC->uBitRate || pRCEncParams->tSeq.rc_init_qp != pJpeRC->uQFactor
        || pRCEncParams->tSeq.max_qp != 100 - pJpeRC->uMinQFactor
        || pRCEncParams->tSeq.min_qp != 100 - pJpeRC->uMaxQFactor
        || pRCEncParams->nBufLevel != pJpeRC->nBufLevel
        || pRCEncParams->tSeq.initial_delay != pJpeRC->nInitialDelay
        || pRCEncParams->tSeq.pic_width != pRawDataCfg->uCropW
        || pRCEncParams->tSeq.pic_height != pRawDataCfg->uCropH
        || pRCEncParams->tSeq.frame_rate_v2.frame_rate_den != pJpeRC->uFrmRateDen
        || pRCEncParams->tSeq.frame_rate_v2.frame_rate_num != pJpeRC->uFrmRateNum)
        return 1;

    return 0;
}

static inline void setEncRcParams(JpeOps_t *pJpeOps)
{
    JpeRCEncParam *pRCEncParams = &pJpeOps->tRCEncParam;
    JpeRawData_t *pRawDataCfg = &pJpeOps->tRawDataCfg;

    pRCEncParams->tSeq.initial_delay = pJpeOps->tRCCfg.nInitialDelay;
    pRCEncParams->nBufLevel = pJpeOps->tRCCfg.nBufLevel;
    pRCEncParams->tSeq.target_rate = pJpeOps->tRCCfg.uBitRate;
    pRCEncParams->tSeq.rc_init_qp = pJpeOps->tRCCfg.uQFactor;
    pRCEncParams->tSeq.max_qp = 100 - pJpeOps->tRCCfg.uMinQFactor;
    pRCEncParams->tSeq.min_qp = 100 - pJpeOps->tRCCfg.uMaxQFactor;
    pRCEncParams->tSeq.pic_width = pRawDataCfg->uCropW;
    pRCEncParams->tSeq.pic_height = pRawDataCfg->uCropH;
    pRCEncParams->tSeq.frame_rate_v2.frame_rate_den = pJpeOps->tRCCfg.uFrmRateDen;
    pRCEncParams->tSeq.frame_rate_v2.frame_rate_num = pJpeOps->tRCCfg.uFrmRateNum;
    VEN_INFO(
        "setcfg rc initial_delay:%d, bitrate:%d, qp:%d, maxqp:%d, minqp:%d, width:%d, height:%d, rate_den:%d, rate_num:%d "
        "buf_level:%d\n",
        pRCEncParams->tSeq.initial_delay, pRCEncParams->tSeq.target_rate, pRCEncParams->tSeq.rc_init_qp,
        pRCEncParams->tSeq.max_qp, pRCEncParams->tSeq.min_qp, pRCEncParams->tSeq.pic_width,
        pRCEncParams->tSeq.pic_height, pRCEncParams->tSeq.frame_rate_v2.frame_rate_den,
        pRCEncParams->tSeq.frame_rate_v2.frame_rate_num, pRCEncParams->nBufLevel);
}

static int _GetConf(void *pJpeOpsHandle, JpeCfg *pJpeGetCfg)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;
    int error = 0;
    JpeCmdqCfg_t *pCmdqCfg;

    switch (pJpeGetCfg->type)
    {
        case JPE_CFG_INBUF:
            pJpeGetCfg->args.tInBufCfg = pJpeOps->tInBufCfg;
            break;

        case JPE_CFG_OUTBUF:
            pJpeGetCfg->args.tOutBufCfg = pJpeOps->tOutBufCfg;
            break;

        case JPE_CFG_CMDQ:
            pCmdqCfg = &pJpeOps->tCmdqCfg;
            pCmdqCfg->pCmdq = pJpeOps->tJpeReg.pCmdqBuf;
            pCmdqCfg->uCount = pJpeOps->tJpeReg.uCmdqCount;
            pCmdqCfg->uMutiCount = pJpeOps->tJpeReg.uCmdqMutiCount;
            pJpeGetCfg->args.tCmdqCfg = *pCmdqCfg;
            break;

        case JPE_CFG_QUERY_INTERNALBUF:
        {
            int num;
            JpeInternalBuf *pInternalBufCfg = &pJpeOps->tInternalBufCfg;

            memset(&pInternalBufCfg->tTotalBuf, 0, sizeof(JpeBuffer_t));
            for (num = 0; num < 2; num++)
            {
                pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize = JPE_DUMP_REG_SIZE;
                pInternalBufCfg->tTotalBuf.uBufSize += pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize;
            }
            pInternalBufCfg->tInputStaticBuf.tBuffer.uBufSize = JPE_DUMP_REG_SIZE;
            pInternalBufCfg->tTotalBuf.uBufSize += pInternalBufCfg->tInputStaticBuf.tBuffer.uBufSize;

            pInternalBufCfg->tTotalBuf.uBufSize = (pInternalBufCfg->tTotalBuf.uBufSize + 0xFFF) & ~0xFFF;
            pJpeGetCfg->args.tInternalBufCfg = *pInternalBufCfg;
            break;
        }

        case JPE_CFG_INTERNALBUF:
            pJpeGetCfg->args.tInternalBufCfg = pJpeOps->tInternalBufCfg;
            break;

        case JPE_CFG_RAWDATA:
            pJpeGetCfg->args.tRawDataCfg = pJpeOps->tRawDataCfg;
            break;

        case JPE_CFG_RC:
            pJpeGetCfg->args.tRCCfg = pJpeOps->tRCCfg;
            break;

        case JPE_CFG_FRAME:
            pJpeGetCfg->args.tFrameCfg = pJpeOps->tFrameCfg;
            break;

        case JPE_CFG_RST:
            pJpeGetCfg->args.tRstCfg = pJpeOps->tRstCfg;
            break;

        case JPE_CFG_HEAD:
            pJpeGetCfg->args.tHeadCfg = pJpeOps->tHeadCfg;
            break;

        default:
            VEN_WRN("unkonw getconfig type %d\n", pJpeGetCfg->type);
            error = -1;
            break;
    }

    return error;
}

static int _EncBuff(void *pJpeOpsHandle)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    int ret = 0;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;
    int iTargetQFactor = 0;
    int picTargetBit = 0;
    JpeRC_t *pRCCfg = &pJpeOps->tRCCfg;
    JpeRCEncParam *pRCEncParams = &pJpeOps->tRCEncParam;
    JpeHeaderRemove_t *pHeadCfg = &pJpeOps->tHeadCfg;
    JpeOutBufCfg_t *pOutBufCfg = &pJpeOps->tOutBufCfg;
    JpeFrameCfg_t *pFrameCfg = &pJpeOps->tFrameCfg;

    JpeBuffer_t *pCurOutBuf = &pOutBufCfg->tCurOutBuf;
    JpeBuffer_t *pOutBuf = &pOutBufCfg->tOutBuf;

    if (pRCCfg->eRCMod == JPE_RCMOD_CQP)
    {
        pRCEncParams->uFrameQf = pRCCfg->uQFactor;
    }
    else if (pRCCfg->eRCMod == JPE_RCMOD_CBR)
    {
        if (pRCEncParams->nChangeRcParams == 1)
        {
            if (checkRCParamsChanged(pJpeOps))
            {
                setEncRcParams(pJpeOps);
                jpe_enc_rc_init(&pRCEncParams->tRc);
                jpe_enc_rc_seq_init(&pRCEncParams->tRc, &pRCEncParams->tSeq, pRCEncParams->nBufLevel, 4);
            }

            pRCEncParams->nChangeRcParams = 0;
        }

        jpe_enc_rc_pic_init(&pRCEncParams->tRc, &iTargetQFactor, &picTargetBit);
        if (pRCEncParams->uFrameQf != 100 - iTargetQFactor)
        {
            pJpeOps->bHeaderEncodeFlag = 1;
            pRCEncParams->uFrameQf = 100 - iTargetQFactor;
        }
    }

    if (pRCEncParams->uFrameQf)
    {
        if (pFrameCfg->iQfOffset)
        {
            pRCEncParams->uFrameQf -= pFrameCfg->iQfOffset;
            pFrameCfg->iQfOffset = 0;
            pJpeOps->bHeaderEncodeFlag = 1;
        }

        pRCEncParams->uFrameQf = iClip3(1, 90, pRCEncParams->uFrameQf);
        pRCEncParams->uQScale = JpegQFactor2Scale(pRCEncParams->uFrameQf);
    }

    if (!pHeadCfg->bHeaderRemove || pJpeOps->bHeaderEncodeFlag)
    {
        _JpeSetQTable(pJpeOps);

        ret = drv_jpegenc_encoder_HwJpegMarkerInit(pJpeOps, pRCEncParams->uFrameQf);
        if (ret != 0)
        {
            VEN_ERR("drv_jpegenc_encoder_HwJpegMarkerInit fail\n");
            return ret;
        }

        pJpeOps->bHeaderEncodeFlag = 0;
    }
    else
    {
        pJpeOps->uHeaderLen = 0;
    }

    pCurOutBuf->pVirAddr = pOutBuf->pVirAddr + pJpeOps->uHeaderLen;
    pCurOutBuf->uMiuAddr = pOutBuf->uMiuAddr + pJpeOps->uHeaderLen;
    pCurOutBuf->uBufSize = pOutBuf->uBufSize - pJpeOps->uHeaderLen;

    return ret;
}

static int _EncConf(void *pJpeOpsHandle)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    int num;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;
    JpeReg_t *pJpeReg = &pJpeOps->tJpeReg;
    JpeTable_t *pJpeTable = &pJpeReg->tJpeTable;

    JpeRCEncParam *pRCEncParams = &pJpeOps->tRCEncParam;
    JpeRawData_t *pRawDataCfg = &pJpeOps->tRawDataCfg;

    JpeInBufCfg_t *pInBufCfg = &pJpeOps->tInBufCfg;
    JpeOutBufCfg_t *pOutBufCfg = &pJpeOps->tOutBufCfg;
    JpeRestartInterval_t *pRstCfg = &pJpeOps->tRstCfg;
    JpeInternalBuf *pInternalBufCfg = &pJpeOps->tInternalBufCfg;
    JpeCmdqCfg_t *pCmdqCfg = &pJpeOps->tCmdqCfg;

    uint8 bYuv422 = (pRawDataCfg->eRawFormat == JPE_RAW_YUYV || pRawDataCfg->eRawFormat == JPE_RAW_YVYU);

    for (num = 0; num < 2; num++)
    {
        if (!pJpeOps->tEncQueue[num].bUsed)
        {
            pJpeReg->pEncQ = &pJpeOps->tEncQueue[num];
            pJpeOps->tEncQueue[num].bUsed = 1;
            pJpeOps->tEncQueue[num].uCtxId = pJpeOps->uCtxId;
            pJpeOps->tEncQueue[num].tInBufCfg = *pInBufCfg;
            pJpeReg->pEncQ->tOutBufCfg = *pOutBufCfg;
            pJpeReg->pEncQ->uHeaderLen = pJpeOps->uHeaderLen;
            pJpeReg->pEncQ->uTotalEncodeSize = 0;
            pJpeReg->pEncQ->bDroped = 0;
            pJpeReg->pEncQ->bCmdqEnable = pCmdqCfg->bCmdqEnable;
            pJpeReg->pEncQ->pInputStaticBuf = &pInternalBufCfg->tInputStaticBuf;
            pJpeReg->pEncQ->pJpeFlushFunc = pJpeOps->tFlushCfg.pJpeFlushFunc;
            break;
        }
    }

    if (num == 2)
    {
        VEN_ERR("EncQueue not enough\n");
        return -1;
    }

    pJpeReg->bCmdqEnable = pCmdqCfg->bCmdqEnable;
    pJpeReg->uCmdqCount = 0;
    pJpeReg->uCmdqMutiCount = 0;

    pJpeReg->pYQTable = pRCEncParams->uYQTable;
    pJpeReg->pCQTable = pRCEncParams->uCQTable;

    pJpeTable->uReg00.tReg00.reg_jpe_g_frame_start_sw = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_enc_mode = 0;

    switch (pRawDataCfg->eRawFormat)
    {
        case JPE_RAW_YUYV:
            pJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 1;
            pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_c_swap = 0;
            break;

        case JPE_RAW_YVYU:
            pJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 1;
            pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_c_swap = 1;
            break;

        case JPE_RAW_NV12:
            pJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 0;
            pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_c_swap = 0;
            break;

        case JPE_RAW_NV21:
            pJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 0;
            pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_c_swap = 1;
            break;

        default:
            break;
    }

    pJpeTable->uReg00.tReg00.reg_jpe_g_frame_idx = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_qscale = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_mreq = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_dct_only_en = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_mode = 0;

    pJpeTable->uReg01.tReg01.reg_jpe_g_pic_width = (pRawDataCfg->uCropW + 15) & ~15;
    pJpeTable->uReg02.tReg02.reg_jpe_g_pic_height =
        bYuv422 ? ((pRawDataCfg->uCropH + 7) & ~7) : ((pRawDataCfg->uCropH + 15) & ~15);

    pJpeTable->uReg03.tReg03.reg_jpe_g_dct_turbo_en = 1;

    pJpeTable->uReg06.tReg06.reg_jpe_g_buf_y_adr0_low = pInBufCfg->tCurInBufY.uMiuAddr >> 8;
    pJpeTable->uReg07.tReg07.reg_jpe_g_buf_y_adr0_high = pInBufCfg->tCurInBufY.uMiuAddr >> 24;
    pJpeTable->uReg08.tReg08.reg_jpe_g_buf_y_adr1_low = 0;
    pJpeTable->uReg09.tReg09.reg_jpe_g_buf_y_adr1_high = 0;
    pJpeTable->uReg0a.tReg0a.reg_jpe_g_buf_c_adr0_low = pInBufCfg->tCurInBufC.uMiuAddr >> 8;
    pJpeTable->uReg0b.tReg0b.reg_jpe_g_buf_c_adr0_high = pInBufCfg->tCurInBufC.uMiuAddr >> 24;
    pJpeTable->uReg0c.tReg0c.reg_jpe_g_buf_c_adr1_low = 0;
    pJpeTable->uReg0d.tReg0d.reg_jpe_g_buf_c_adr1_high = 0;

    if (pInBufCfg->eInBufMode == VENC_INPUT_HANDSHAKE || pInBufCfg->eInBufMode == VENC_INPUT_RING)
    {
        pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en_new = 0;
        pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_emi_ring_en = 1;

        pJpeTable->uReg12.tReg12.reg_jpe_yuvldr_ring_y_st_adr_low = pInBufCfg->tRingBufInfo.uStartYMiuAddr >> 8;
        pJpeTable->uReg13.tReg13.reg_jpe_yuvldr_ring_y_st_adr_high = pInBufCfg->tRingBufInfo.uStartYMiuAddr >> 24;
        pJpeTable->uReg14.tReg14.reg_jpe_yuvldr_ring_c_st_adr_low = pInBufCfg->tRingBufInfo.uStartCMiuAddr >> 8;
        pJpeTable->uReg15.tReg15.reg_jpe_yuvldr_ring_c_st_adr_high = pInBufCfg->tRingBufInfo.uStartCMiuAddr >> 24;
        pJpeTable->uReg19.tReg19.reg_jpe_yuvldr_ring_start_mb_num =
            pInBufCfg->tRingBufInfo.uTotalMb - pInBufCfg->tRingBufInfo.uStartMb;
        pJpeTable->uReg1a.tReg1a.reg_jpe_yuvldr_ring_total_mb_num = pInBufCfg->tRingBufInfo.uTotalMb;
    }
    else
    {
        pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en_new = 0;
        pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_emi_ring_en = 0;

        pJpeTable->uReg12.tReg12.reg_jpe_yuvldr_ring_y_st_adr_low = 0;
        pJpeTable->uReg13.tReg13.reg_jpe_yuvldr_ring_y_st_adr_high = 0;
        pJpeTable->uReg14.tReg14.reg_jpe_yuvldr_ring_c_st_adr_low = 0;
        pJpeTable->uReg15.tReg15.reg_jpe_yuvldr_ring_c_st_adr_high = 0;
        pJpeTable->uReg19.tReg19.reg_jpe_yuvldr_ring_start_mb_num = 1;
        pJpeTable->uReg1a.tReg1a.reg_jpe_yuvldr_ring_total_mb_num = 1;
    }

    pJpeTable->uReg16.tReg16.reg_jpe_g_clk_en = 0x1F;
    pJpeTable->uReg16.tReg16.reg_jpe_g_sram_gate_en = 1;
    pJpeTable->uReg16.tReg16.reg_jpe_g_soft_hsk_rstz = 1;
    pJpeTable->uReg16.tReg16.reg_jpe_dynamic_jclk_ctrl_en = 1;
    pJpeTable->uReg16.tReg16.reg_jpe_dynamic_mclk_ctrl_en = 1;

    pJpeTable->uReg18.tReg18.reg_jpe_g_jpe_buffer_mode = 1;
    pJpeTable->uReg18.tReg18.reg_jpe_s_auto_rst_wait_cnt = 0x1F;
    pJpeTable->uReg18.tReg18.reg_jpe_g_jpe_fsvs_mode = 0;
    pJpeTable->uReg18.tReg18.reg_jpe_g_viu_soft_rstz = 1;

    pJpeTable->uReg21.tReg21.reg_jpe_g_sram_sd_en = 0;

    if (pRstCfg->uRestartInterval)
    {
        pJpeTable->uReg37.tReg37.reg_jpe_s_rst_en = 1;
        pJpeTable->uReg37.tReg37.reg_jpe_s_rst_mcu_cnt_low = pRstCfg->uRestartInterval & 0x7FFF;
        pJpeTable->uReg38.tReg38.reg_jpe_s_rst_mcu_cnt_high = pRstCfg->uRestartInterval >> 15;
        pJpeTable->uReg38.tReg38.reg_jpe_s_rst_irq_en = pRstCfg->bRstIrqEnable ? 1 : 0;
    }
    else
    {
        pJpeTable->uReg37.tReg37.reg_jpe_s_rst_en = 0;
        pJpeTable->uReg37.tReg37.reg_jpe_s_rst_mcu_cnt_low = 0;
        pJpeTable->uReg38.tReg38.reg_jpe_s_rst_mcu_cnt_high = 0;
        pJpeTable->uReg38.tReg38.reg_jpe_s_rst_irq_en = 0;
    }

    pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_rlast_thd = 4;
    pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_mrpriority_thd = 4;

    pJpeTable->uReg5e.tReg5e.reg_jpe_g_y_pitch = pInBufCfg->uPitchWidth >> 4;
    pJpeTable->uReg5e.tReg5e.reg_jpe_g_c_pitch = pInBufCfg->uPitchWidth >> 4;
    pJpeTable->uReg62.tReg62.reg_jpe_g_y_pitch_msb = pInBufCfg->uPitchWidth >> 12;
    pJpeTable->uReg62.tReg62.reg_jpe_g_c_pitch_msb = pInBufCfg->uPitchWidth >> 12;

    for (num = 0; num < 2; num++)
    {
        if (!pInternalBufCfg->tDumpReg[num].bUsed && pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize)
        {
            memset(pInternalBufCfg->tDumpReg[num].tBuffer.pVirAddr, 0, pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize);
            if (pJpeOps->tFlushCfg.pJpeFlushFunc)
                pJpeOps->tFlushCfg.pJpeFlushFunc(pInternalBufCfg->tDumpReg[num].tBuffer.pVirAddr,
                                                 pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize);
            else
                CamOsMemFlush(pInternalBufCfg->tDumpReg[num].tBuffer.pVirAddr,
                              pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize);
            pJpeTable->uReg52.tReg52.reg_dump_reg_sadr_low = pInternalBufCfg->tDumpReg[num].tBuffer.uMiuAddr >> 4;
            pJpeTable->uReg53.tReg53.reg_dump_reg_sadr_high = pInternalBufCfg->tDumpReg[num].tBuffer.uMiuAddr >> 20;
            pJpeTable->uReg53.tReg53.reg_dump_reg_destination = 0;
            pJpeTable->uReg53.tReg53.reg_dump_reg_en = 1;

            pInternalBufCfg->tDumpReg[num].bUsed = 1;
            pJpeReg->pEncQ->pDumpReg = &pInternalBufCfg->tDumpReg[num];
            break;
        }
    }

    if (num == 2)
    {
        VEN_ERR("dump reg buf not enough\n");
        return -1;
    }

    pJpeTable->uReg63.tReg63.reg_jpe_padding_right_num =
        pJpeTable->uReg01.tReg01.reg_jpe_g_pic_width - pRawDataCfg->uCropW;
    pJpeTable->uReg63.tReg63.reg_jpe_padding_bottom_num =
        pJpeTable->uReg02.tReg02.reg_jpe_g_pic_height - pRawDataCfg->uCropH;

    pJpeTable->uReg7c.tReg7c.reg_jpe_miu_sel = pInBufCfg->uMiuIdx;

    pJpeTable->uReg61.tReg61.reg_jpe_s_yuvldr_imi_bound = 1;
    pJpeTable->uReg61.tReg61.nRegJpeSYuvldrHskSel = 2;
    pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_imi_en = 0;

    pJpeTable->uReg6a.tReg6a.reg_auto_md = 0;
    pJpeTable->uReg6a.tReg6a.reg_auto_fst_md = 0;
    pJpeTable->uReg6a.tReg6a.reg_auto_1st_fst_tg = 0;
    pJpeTable->uReg6a.tReg6a.reg_db_buf_md = 0;
    pJpeTable->uReg6a.tReg6a.reg_ring_buf_md = 0;
    pJpeTable->uReg6a.tReg6a.reg_imi_emi_sw = 0;
    pJpeTable->uReg6a.tReg6a.reg_auto_rst_cnt = 0x3F;

    pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en_new = 0;
    pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_emi_ring_en = 0;

    pJpeTable->uReg12.tReg12.reg_jpe_yuvldr_ring_y_st_adr_low = 0;
    pJpeTable->uReg13.tReg13.reg_jpe_yuvldr_ring_y_st_adr_high = 0;
    pJpeTable->uReg14.tReg14.reg_jpe_yuvldr_ring_c_st_adr_low = 0;
    pJpeTable->uReg15.tReg15.reg_jpe_yuvldr_ring_c_st_adr_high = 0;
    pJpeTable->uReg19.tReg19.reg_jpe_yuvldr_ring_start_mb_num = 1;
    pJpeTable->uReg1a.tReg1a.reg_jpe_yuvldr_ring_total_mb_num = 1;

    switch (pInBufCfg->eInBufMode)
    {
        case VENC_INPUT_HANDSHAKE:
        case VENC_INPUT_RING:
            pJpeTable->uReg00.tReg00.reg_jpe_g_frame_idx = pInBufCfg->uFrameIdx;
            pJpeTable->uReg61.tReg61.nRegJpeSYuvldrHskSel = 0;

            pJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en_new = 1;

            pJpeTable->uReg6a.tReg6a.reg_imi_emi_sw = 1;

            pJpeTable->uReg12.tReg12.reg_jpe_yuvldr_ring_y_st_adr_low = pInBufCfg->tRingBufInfo.uStartYMiuAddr >> 8;
            pJpeTable->uReg13.tReg13.reg_jpe_yuvldr_ring_y_st_adr_high = pInBufCfg->tRingBufInfo.uStartYMiuAddr >> 24;
            pJpeTable->uReg14.tReg14.reg_jpe_yuvldr_ring_c_st_adr_low = pInBufCfg->tRingBufInfo.uStartCMiuAddr >> 8;
            pJpeTable->uReg15.tReg15.reg_jpe_yuvldr_ring_c_st_adr_high = pInBufCfg->tRingBufInfo.uStartCMiuAddr >> 24;
            pJpeTable->uReg19.tReg19.reg_jpe_yuvldr_ring_start_mb_num =
                pInBufCfg->tRingBufInfo.uTotalMb - pInBufCfg->tRingBufInfo.uStartMb;
            pJpeTable->uReg1a.tReg1a.reg_jpe_yuvldr_ring_total_mb_num = pInBufCfg->tRingBufInfo.uTotalMb;
            break;

        case VENC_INPUT_IMI:
            pJpeTable->uReg61.tReg61.nRegJpeSYuvldrHskSel = 0;
            pJpeTable->uReg00.tReg00.reg_jpe_g_frame_idx = pInBufCfg->uFrameIdx;
            pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_imi_en = 1;
            break;

        case VENC_INPUT_EMI:
            VEN_ERR("not support EMI mod, plz use ring mod\n");
            return -1;

        default:
            break;
    }

    return 0;
}

static int _EncDone(void *pJpeOpsHandle, JpeBitstreamInfo_t *pEncOutBuf)
{
    JpeOpsCB_t *pJpeOpsCB = (JpeOpsCB_t *)pJpeOpsHandle;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;
    JpeRCEncParam *pRcEncParam = &pJpeOps->tRCEncParam;
    JpeUserData_t *pUserDataCfg = &pJpeOps->tUserDataCfg;
    int32 filler_bytes_size = 0;
    uint32 encbit = pEncOutBuf->uOutputSize * 8;

    if (pJpeOps->tRCCfg.eRCMod == JPE_RCMOD_CBR)
    {
        jpe_enc_rc_pic_end(&pRcEncParam->tRc, 100 - pRcEncParam->uFrameQf, encbit, &filler_bytes_size);
    }

    pRcEncParam->uEncBit = encbit;
    pRcEncParam->uFrameNum++;

    if (pUserDataCfg->uUserDataSize)
    {
        pJpeOps->bHeaderEncodeFlag = 1;
        pUserDataCfg->uUserDataSize = 0;
    }

    return 0;
}

JpeOpsCB_t *JpeOpsAcquire(int id)
{
    JpeOpsCB_t *pJpeOpsCB;
    JpeOps_t *pJpeOps = NULL;
    JpeRC_t *pJpeRc;
    JpeRestartInterval_t *pRstCfg;
    JpeHeaderRemove_t *pHeadCfg;

    pJpeOps = (JpeOps_t *)MEM_CALLOC(1, sizeof(JpeOps_t));

    if (pJpeOps)
    {
        memset(pJpeOps, 0, sizeof(JpeOps_t));

        pJpeOpsCB = &pJpeOps->tOpsCB;
        pJpeOpsCB->release = _OpsFree;
        pJpeOpsCB->set_conf = _SetConf;
        pJpeOpsCB->get_conf = _GetConf;
        pJpeOpsCB->jpe_job = _JpeJob;
        pJpeOpsCB->enc_buff = _EncBuff;
        pJpeOpsCB->enc_done = _EncDone;
        pJpeOpsCB->enc_conf = _EncConf;

        MEM_CALLOC_SET(pJpeOps->pJpeHeader, JPE_HEADER_BUF_SIZE);
        if (pJpeOps->pJpeHeader)
            memset(pJpeOps->pJpeHeader, 0, JPE_HEADER_BUF_SIZE);
        else
        {
            VEN_ERR("%s, allc header vir fial\n");
            goto ACQUIRE_FAIL;
        }

        MEM_CALLOC_SET(pJpeOps->tJpeReg.pCmdqBuf, JPE_CMDQ_BUF_SIZE);
        if (pJpeOps->tJpeReg.pCmdqBuf)
            memset(pJpeOps->tJpeReg.pCmdqBuf, 0, JPE_CMDQ_BUF_SIZE);
        else
        {
            VEN_ERR("%s, allc cmdq vir fial\n");
            goto ACQUIRE_FAIL;
        }

        pJpeRc = &pJpeOps->tRCCfg;
        pRstCfg = &pJpeOps->tRstCfg;
        pHeadCfg = &pJpeOps->tHeadCfg;

        pJpeOps->tJpeReg.tJpeTable.regs = &pJpeOps->tJpeReg;

        pJpeOps->uCtxId = id;

        pRstCfg->uRestartInterval = 0;
        pHeadCfg->bHeaderRemove = 0;
        pJpeOps->bHeaderEncodeFlag = 1;

        pJpeOps->uHeaderLen = 0;
        pJpeOps->uHeaderOffset = 0;
        drv_jpegenc_marker_init(&pJpeOps->head);

        pJpeRc->nInitialDelay = 1000;
        pJpeRc->nBufLevel = 8;
        pJpeRc->eRCMod = JPE_RCMOD_CQP;
        pJpeRc->uQFactor = 70;
        pJpeRc->uMaxQFactor = 90;
        pJpeRc->uMinQFactor = 1;
        pJpeRc->uBitRate = 20000000;
        pJpeRc->uFrmRateNum = 0;
        pJpeRc->uFrmRateDen = 1;
        memcpy(pJpeRc->uYQTable, luminanceQTable, sizeof(pJpeRc->uYQTable));
        memcpy(pJpeRc->uCQTable, chrominanceQTable, sizeof(pJpeRc->uCQTable));

        return pJpeOpsCB;
    }
    else
    {
        VEN_ERR("%s, allc pJpeOps fial\n");
    }

ACQUIRE_FAIL:
    if (pJpeOps->pJpeHeader)
    {
        MEM_FREE(pJpeOps->pJpeHeader);
        pJpeOps->pJpeHeader = NULL;
    }

    if (pJpeOps->tJpeReg.pCmdqBuf)
    {
        MEM_FREE(pJpeOps->tJpeReg.pCmdqBuf);
        pJpeOps->tJpeReg.pCmdqBuf = NULL;
    }

    if (pJpeOps)
    {
        MEM_FREE(pJpeOps);
        pJpeOps = NULL;
    }

    return (JpeOpsCB_t *)pJpeOps;
}
