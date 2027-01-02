#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_defs.h"
#include "../inc/hal_jpe_ios.h"
#include "../inc/jpe_rc_util.h"
#include "../inc/jpe_enc_rc.h"
#include "../inc/hal_jpe_ops.h"
#include "../../../common/inc/hal_math.h"
#include "../inc/hal_jpe_marker.h"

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
#define JPE_IMI_C_ADDR      0x14800

#define JPE_MAX(a, b) (((a) > (b)) ? (a) : (b))

static void *_JpeJob(void *pJpeOpsHandle);
static int _OpsFree(void *pJpeOpsHandle);
static int _SetConf(void *pJpeOpsHandle, JpeCfg *pJpeSetCfg);
static int _GetConf(void *pJpeOpsHandle, JpeCfg *pJpeGetCfg);
static int _EncBuff(void *pJpeOpsHandle);
static int _EncConf(void *pJpeOpsHandle);
static int _EncDone(void *pJpeOpsHandle, JpeBitstreamInfo_t *pEncOutBuf);
JpeOpsCB_t *JpeOpsAcquire(int id);

u16 chrominanceQTable[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
};

u16 luminanceQTable[64] = {
    16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29,
    51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120,
    101, 72, 92, 95, 98, 112, 100, 103, 99,
};

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_OPS;

static int _JpeSetInBuf(JpeOps_t *pJpeOps)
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

                pInBufCfg->tCurInBufY.pVirAddr = 0;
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
                break;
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
    return (void *)((int)pJpeOpsHandle + 0x4f4);
}

static int _OpsFree(void *pJpeOpsHandle)
{
    if (*(void **)((int)pJpeOpsHandle + 0x4e8) != NULL)
    {
        CamOsMemRelease(*(void **)((int)pJpeOpsHandle + 0x4e8));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)pJpeOpsHandle + 0x4e8) = 0;
    }
    if (*(void **)((int)pJpeOpsHandle + 0x4fc) != NULL)
    {
        CamOsMemRelease(*(void **)((int)pJpeOpsHandle + 0x4fc));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)pJpeOpsHandle + 0x4fc) = 0;
    }
    if (*(void **)((int)pJpeOpsHandle + 0x34c) != NULL)
    {
        CamOsMemRelease(*(void **)((int)pJpeOpsHandle + 0x34c));
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
        *(u32 *)((int)pJpeOpsHandle + 0x34c) = 0;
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
    JpeOps_t *pJpeOps = pJpeOpsHandle;
    void *__src;
    size_t __n;
    uint32 uVar3;

    switch (pJpeGetCfg->type)
    {
        case JPE_CFG_INBUF:
            __n = 0x54;
            __src = (void *)((int)pJpeOpsHandle + 0x140);
            goto LAB_0007b078;
        case JPE_CFG_OUTBUF:
            pJpeGetCfg->args.tOutBufCfg = pJpeOps->tOutBufCfg;
            break;
        case JPE_CFG_CMDQ:
            *(u32 *)((int)pJpeOpsHandle + 0x1b4) = *(u32 *)((int)pJpeOpsHandle + 0x4fc);
            *(u32 *)((int)pJpeOpsHandle + 0x1b8) = *(u32 *)((int)pJpeOpsHandle + 0x500);
            *(u32 *)((int)pJpeOpsHandle + 0x1bc) = *(u32 *)((int)pJpeOpsHandle + 0x504);
            pJpeGetCfg->args.tCmdqCfg = pJpeOps->tCmdqCfg;
            break;
        case JPE_CFG_QUERY_INTERNALBUF:
            *(u32 *)((int)pJpeOpsHandle + 0x1c8) = 0;
            *(u32 *)((int)pJpeOpsHandle + 0x1c0) = 0;
            *(u32 *)((int)pJpeOpsHandle + 0x1c4) = 0;
            *(u32 *)((int)pJpeOpsHandle + 0x1d4) = 0x100;
            *(u32 *)((int)pJpeOpsHandle + 0x1e4) = 0x100;
            *(u32 *)((int)pJpeOpsHandle + 500) = 0x100;
            *(u32 *)((int)pJpeOpsHandle + 0x1c8) = *(int *)((int)pJpeOpsHandle + 0x1c8) + 0x12ffU & 0xfffff000;
            pJpeGetCfg->args.tInternalBufCfg = pJpeOps->tInternalBufCfg;
            break;
        case JPE_CFG_INTERNALBUF:
            pJpeGetCfg->args.tInternalBufCfg = pJpeOps->tInternalBufCfg;
            break;
        case JPE_CFG_RAWDATA:
            pJpeGetCfg->args.tRawDataCfg = pJpeOps->tRawDataCfg;
            break;
        case JPE_CFG_RC:
            __n = 0x124;
            __src = (void *)((int)pJpeOpsHandle + 0x214);
        LAB_0007b078:
            memcpy(&pJpeGetCfg->args,__src,__n);
            break;
        case JPE_CFG_FRAME:
            (pJpeGetCfg->args).tInBufCfg.eInBufMode = *(input_mode_e *)((int)pJpeOpsHandle + 0x338);
            uVar3 = *(uint32 *)((int)pJpeOpsHandle + 0x33c);
            goto LAB_0007b15a;
        case JPE_CFG_RST:
            (pJpeGetCfg->args).tInBufCfg.eInBufMode = *(input_mode_e *)((int)pJpeOpsHandle + 0x340);
            uVar3 = *(uint32 *)((int)pJpeOpsHandle + 0x344);
        LAB_0007b15a:
            (pJpeGetCfg->args).tInBufCfg.uMiuIdx = uVar3;
            break;
        case JPE_CFG_HEAD:
            (pJpeGetCfg->args).tCmdqCfg.bCmdqEnable = *(bool *)((int)pJpeOpsHandle + 0x348);
            break;
        default:
            if (0 < ven_log_filters[6].log_level)
            {
                CamOsPrintf("[ven-w][%s] unkonw getconfig type %d\n", ven_log_filters[6].tag_str);
                return -1;
            }
            return -1;
    }
    return 0;
}

static int _EncBuff(void *pJpeOpsHandle)
{
    u32 uVar1;
    u16 *puVar2;
    int iVar4;
    u16 uVar5;
    int iVar6;
    int iVar7;
    u32 uVar8;
    int iVar9;
    int iVar10;
    int iVar11;
    int iVar12;
    int iVar13;
    int iVar14;
    int local_28[2];
    u16 *puVar3;

    iVar6 = ven_log_filters[6].log_level;
    local_28[0] = 0;
    local_28[1] = 0;
    if (*(int *)((int)pJpeOpsHandle + 0x214) == 0)
    {
        iVar6 = *(int *)((int)pJpeOpsHandle + 0x318);
    LAB_0007bbce:
        *(int *)((int)pJpeOpsHandle + 0x360) = iVar6;
    }
    else if (*(int *)((int)pJpeOpsHandle + 0x214) == 1)
    {
        if (*(int *)((int)pJpeOpsHandle + 0x468) == 1)
        {
            iVar7 = *(int *)((int)pJpeOpsHandle + 0x324);
            iVar11 = 100 - *(int *)((int)pJpeOpsHandle + 800);
            iVar12 = *(int *)((int)pJpeOpsHandle + 0x318);
            iVar14 = *(int *)((int)pJpeOpsHandle + 0x204);
            iVar13 = *(int *)((int)pJpeOpsHandle + 0x208);
            iVar10 = 100 - *(int *)((int)pJpeOpsHandle + 0x31c);
            iVar4 = *(int *)((int)pJpeOpsHandle + 0x330);
            iVar9 = *(int *)((int)pJpeOpsHandle + 0x334);
            uVar8 = *(u32 *)((int)pJpeOpsHandle + 0x328);
            uVar1 = *(u32 *)((int)pJpeOpsHandle + 0x32c);
            if ((((((*(int *)((int)pJpeOpsHandle + 0x4d4) != iVar7) || (iVar12 != *(int *)((int)pJpeOpsHandle + 0x4d8))) || (*(int *)((int)pJpeOpsHandle + 0x4e0) != iVar11)) || ((*(int *)((int)pJpeOpsHandle + 0x4dc) != iVar10 || (*(int *)((int)pJpeOpsHandle + 0x470) != iVar9)))) || ((*(int *)((int)pJpeOpsHandle + 0x4d0) != iVar4 || ((*(int *)((int)pJpeOpsHandle + 0x4c4) != iVar14 || (*(int *)((int)pJpeOpsHandle + 0x4c8) != iVar13)))))) || ((*(u16 *)((int)pJpeOpsHandle + 0x4ce) != uVar1 || (*(u16 *)((int)pJpeOpsHandle + 0x4cc) != uVar8))))
            {
                *(int *)((int)pJpeOpsHandle + 0x4d0) = iVar4;
                *(int *)((int)pJpeOpsHandle + 0x470) = iVar9;
                *(int *)((int)pJpeOpsHandle + 0x4d4) = iVar7;
                *(int *)((int)pJpeOpsHandle + 0x4d8) = iVar12;
                *(int *)((int)pJpeOpsHandle + 0x4e0) = iVar11;
                *(int *)((int)pJpeOpsHandle + 0x4dc) = iVar10;
                *(int *)((int)pJpeOpsHandle + 0x4c4) = iVar14;
                *(int *)((int)pJpeOpsHandle + 0x4c8) = iVar13;
                *(short *)((int)pJpeOpsHandle + 0x4ce) = (short)uVar1;
                *(short *)((int)pJpeOpsHandle + 0x4cc) = (short)uVar8;
                if (2 < iVar6)
                    CamOsPrintf("[ven-i][%s] setcfg rc initial_delay:%d, bitrate:%d, qp:%d, maxqp:%d, minqp:%d, width:%d, height:%d, rate_den:%d, rate_num:%d buf_level:%d\n", ven_log_filters[6].tag_str, iVar4, iVar7, iVar12, iVar11, iVar10, iVar14, iVar13, uVar1 & 0xffff, uVar8 & 0xffff, iVar9);
                jpe_enc_rc_init((rc_pic_t *)((int)pJpeOpsHandle + 0x474));
                jpe_enc_rc_seq_init((rc_pic_t *)((int)pJpeOpsHandle + 0x474), (seq_t *)((int)pJpeOpsHandle + 0x4c4), *(int *)((int)pJpeOpsHandle + 0x470),4);
            }
            *(u32 *)((int)pJpeOpsHandle + 0x468) = 0;
        }
        jpe_enc_rc_pic_init((rc_pic_t *)((int)pJpeOpsHandle + 0x474),local_28,local_28 + 1);
        iVar6 = 100 - local_28[0];
        if (*(int *)((int)pJpeOpsHandle + 0x360) != iVar6)
        {
            *(u8 *)((int)pJpeOpsHandle + 0x358) = 1;
            goto LAB_0007bbce;
        }
    }
    if (2 < ven_log_filters[6].log_level)
        CamOsPrintf("[ven-i][%s] %s, rc_mode %d, qf %u\n", ven_log_filters[6].tag_str, __FUNCTION__, *(u32 *)((int)pJpeOpsHandle + 0x214), *(u32 *)((int)pJpeOpsHandle + 0x360));
    if (*(int *)((int)pJpeOpsHandle + 0x360) == 0)
        goto LAB_0007bc3a;
    if (*(int *)((int)pJpeOpsHandle + 0x338) != 0)
    {
        *(int *)((int)pJpeOpsHandle + 0x360) = *(int *)((int)pJpeOpsHandle + 0x360) - *(int *)((int)pJpeOpsHandle + 0x338);
        *(u32 *)((int)pJpeOpsHandle + 0x338) = 0;
        *(u8 *)((int)pJpeOpsHandle + 0x358) = 1;
    }
    iVar6 = iClip3(1,0x5a,*(int *)((int)pJpeOpsHandle + 0x360));
    *(int *)((int)pJpeOpsHandle + 0x360) = iVar6;
    if (iVar6 < 1)
    {
        iVar6 = 1;
    LAB_0007bc2e:
        iVar6 = ((int)(5000) / (int)(iVar6));
    }
    else
    {
        if (iVar6 >= 0x65)
        {
            iVar6 = 100;
        }
        else if (iVar6 < 0x32)
            goto LAB_0007bc2e;
        iVar6 = (100 - iVar6) * 2;
    }
    *(int *)((int)pJpeOpsHandle + 0x364) = iVar6;
LAB_0007bc3a:
    if ((*(s8 *)((int)pJpeOpsHandle + 0x348) == 0) || (*(s8 *)((int)pJpeOpsHandle + 0x358) != 0))
    {
        if (*(int *)((int)pJpeOpsHandle + 0x360) == 0)
        {
            memcpy((void *)((int)pJpeOpsHandle + 0x368),(u16 *)((int)pJpeOpsHandle + 0x218),0x80);
            memcpy((void *)((int)pJpeOpsHandle + 1000),(u16 *)((int)pJpeOpsHandle + 0x298),0x80);
        }
        else
        {
            iVar6 = *(int *)((int)pJpeOpsHandle + 0x364);
            puVar2 = (u16 *)((int)pJpeOpsHandle + 0x218);
            do
            {
                puVar3 = puVar2 + 1;
                uVar8 = ((u32)((u64)(iVar6 * (u32)*puVar2 + 0x32) * 0x51eb851f >> 0x20) & 0x1fffff) >> 5;
                if (0xfe < uVar8)
                    uVar8 = 0xff;
                uVar5 = (u16)uVar8;
                if (uVar8 == 0)
                    uVar5 = 1;
                puVar2[0xa8] = uVar5;
                uVar8 = ((u32)((u64)(iVar6 * (u32)puVar2[0x40] + 0x32) * 0x51eb851f >> 0x20) & 0x1fffff) >> 5;
                if (0xfe < uVar8)
                    uVar8 = 0xff;
                uVar5 = (u16)uVar8;
                if (uVar8 == 0)
                    uVar5 = 1;
                puVar2[0xe8] = uVar5;
                puVar2 = puVar3;
            } while ((u16 *)((int)pJpeOpsHandle + 0x298) != puVar3);
        }
        iVar6 = drv_jpegenc_encoder_HwJpegMarkerInit(pJpeOpsHandle);
        if (iVar6 != 0)
        {
            if (ven_log_filters[6].log_level >= 0)
            {
                CamOsPrintf("[ven-e][%s] drv_jpegenc_encoder_HwJpegMarkerInit fail\n", ven_log_filters[6].tag_str);
                return iVar6;
            }
            return iVar6;
        }
        *(u8 *)((int)pJpeOpsHandle + 0x358) = 0;
    }
    else
        *(u32 *)((int)pJpeOpsHandle + 0x4ec) = 0;
    iVar6 = *(int *)((int)pJpeOpsHandle + 0x4ec);
    *(int *)((int)pJpeOpsHandle + 0x1a0) = *(int *)((int)pJpeOpsHandle + 0x194) + iVar6;
    *(int *)((int)pJpeOpsHandle + 0x1a4) = *(int *)((int)pJpeOpsHandle + 0x198) + iVar6;
    *(int *)((int)pJpeOpsHandle + 0x1a8) = *(int *)((int)pJpeOpsHandle + 0x19c) - iVar6;
    return 0;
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
            pJpeOps->tEncQueue[num].uCtxId = 1 << pJpeOps->uCtxId;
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
    pJpeTable->uReg02.tReg02.reg_jpe_g_pic_height = bYuv422 ? ((pRawDataCfg->uCropH + 7) & ~7) : ((pRawDataCfg->uCropH + 15) & ~15);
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
        pJpeTable->uReg19.tReg19.reg_jpe_yuvldr_ring_start_mb_num = pInBufCfg->tRingBufInfo.uTotalMb - pInBufCfg->tRingBufInfo.uStartMb;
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
            {
                pJpeOps->tFlushCfg.pJpeFlushFunc(pInternalBufCfg->tDumpReg[num].tBuffer.pVirAddr, pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize);
            }
            else
                CamOsMemFlush(pInternalBufCfg->tDumpReg[num].tBuffer.pVirAddr, pInternalBufCfg->tDumpReg[num].tBuffer.uBufSize);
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
    pJpeTable->uReg63.tReg63.reg_jpe_padding_right_num = pJpeTable->uReg01.tReg01.reg_jpe_g_pic_width - pRawDataCfg->uCropW;
    pJpeTable->uReg63.tReg63.reg_jpe_padding_bottom_num = pJpeTable->uReg02.tReg02.reg_jpe_g_pic_height - pRawDataCfg->uCropH;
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
            pJpeTable->uReg19.tReg19.reg_jpe_yuvldr_ring_start_mb_num = pInBufCfg->tRingBufInfo.uTotalMb - pInBufCfg->tRingBufInfo.uStartMb;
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
    int real_pic_bit;
    int local_14;

    local_14 = 0;
    real_pic_bit = pEncOutBuf->uOutputSize << 3;
    if (*(int *)((int)pJpeOpsHandle + 0x214) == 1)
        jpe_enc_rc_pic_end((rc_pic_t *)((int)pJpeOpsHandle + 0x474), 100 - *(int *)((int)pJpeOpsHandle + 0x360),real_pic_bit,&local_14);
    *(int *)((int)pJpeOpsHandle + 0x46c) = real_pic_bit;
    *(u32 *)((int)pJpeOpsHandle + 0x350) = 0;
    *(int *)((int)pJpeOpsHandle + 0x35c) = *(int *)((int)pJpeOpsHandle + 0x35c) + 1;
    return 0;
}

JpeOpsCB_t *JpeOpsAcquire(int id)
{
    JpeOps_t *pJpeOps = NULL;

    pJpeOps = (JpeOps_t *)MEM_CALLOC(1, sizeof(JpeOps_t));
    if (pJpeOps)
    {
        memset(pJpeOps, 0, sizeof(JpeOps_t));
        (&pJpeOps->tOpsCB)->release = _OpsFree;
        (&pJpeOps->tOpsCB)->set_conf = _SetConf;
        (&pJpeOps->tOpsCB)->get_conf = _GetConf;
        (&pJpeOps->tOpsCB)->jpe_job = _JpeJob;
        (&pJpeOps->tOpsCB)->enc_buff = _EncBuff;
        (&pJpeOps->tOpsCB)->enc_done = _EncDone;
        (&pJpeOps->tOpsCB)->enc_conf = _EncConf;
        MEM_CALLOC_SET(pJpeOps->pJpeHeader, JPE_HEADER_BUF_SIZE);
        if (pJpeOps->pJpeHeader)
        {
            memset(pJpeOps->pJpeHeader, 0, JPE_HEADER_BUF_SIZE);
        }
        else
        {
            VEN_ERR("%s, allc header vir fial\n", __func__);
            if (pJpeOps->pJpeHeader)
            {
                MEM_FREE(pJpeOps->pJpeHeader);
                pJpeOps->pJpeHeader = NULL;
            }
            if (pJpeOps->tJpeReg.pCmdqBuf)
            {
                MEM_FREE(pJpeOps->tJpeReg.pCmdqBuf);
                pJpeOps->tJpeReg.pCmdqBuf = NULL;
                if (pJpeOps)
                {
                    MEM_FREE(pJpeOps);
                    pJpeOps = NULL;
                }
                return (JpeOpsCB_t *)pJpeOps;
            }
            if (pJpeOps)
            {
                MEM_FREE(pJpeOps);
                pJpeOps = NULL;
            }
            return (JpeOpsCB_t *)pJpeOps;
        }
        MEM_CALLOC_SET(pJpeOps->tJpeReg.pCmdqBuf, JPE_CMDQ_BUF_SIZE);
        if (pJpeOps->tJpeReg.pCmdqBuf)
        {
            memset(pJpeOps->tJpeReg.pCmdqBuf, 0, JPE_CMDQ_BUF_SIZE);
        }
        else
        {
            VEN_ERR("%s, allc cmdq vir fial\n", __func__);
            if (pJpeOps->pJpeHeader)
            {
                MEM_FREE(pJpeOps->pJpeHeader);
                pJpeOps->pJpeHeader = NULL;
            }
            if (pJpeOps->tJpeReg.pCmdqBuf)
            {
                MEM_FREE(pJpeOps->tJpeReg.pCmdqBuf);
                pJpeOps->tJpeReg.pCmdqBuf = NULL;
                if (pJpeOps)
                {
                    MEM_FREE(pJpeOps);
                    pJpeOps = NULL;
                }
                return (JpeOpsCB_t *)pJpeOps;
            }
            if (pJpeOps)
            {
                MEM_FREE(pJpeOps);
                pJpeOps = NULL;
            }
            return (JpeOpsCB_t *)pJpeOps;
        }
        pJpeOps->tJpeReg.tJpeTable.regs = &pJpeOps->tJpeReg;
        pJpeOps->uCtxId = id;
        (&pJpeOps->tRstCfg)->uRestartInterval = 0;
        (&pJpeOps->tHeadCfg)->bHeaderRemove = 0;
        pJpeOps->bHeaderEncodeFlag = 1;
        pJpeOps->uHeaderLen = 0;
        pJpeOps->uHeaderOffset = 0;
        (&pJpeOps->tRCCfg)->nInitialDelay = 1000;
        (&pJpeOps->tRCCfg)->nBufLevel = 8;
        (&pJpeOps->tRCCfg)->eRCMod = JPE_RCMOD_CQP;
        (&pJpeOps->tRCCfg)->uQFactor = 70;
        (&pJpeOps->tRCCfg)->uMaxQFactor = 90;
        (&pJpeOps->tRCCfg)->uMinQFactor = 1;
        (&pJpeOps->tRCCfg)->uBitRate = 20000000;
        (&pJpeOps->tRCCfg)->uFrmRateNum = 25;
        (&pJpeOps->tRCCfg)->uFrmRateDen = 1;
        memcpy((&pJpeOps->tRCCfg)->uYQTable, luminanceQTable, sizeof((&pJpeOps->tRCCfg)->uYQTable));
        memcpy((&pJpeOps->tRCCfg)->uCQTable, chrominanceQTable, sizeof((&pJpeOps->tRCCfg)->uCQTable));
        return (&pJpeOps->tOpsCB);
    }
    VEN_ERR("%s, allc pJpeOps fial\n", __func__);
    return NULL;
}
