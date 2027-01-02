#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "mi_vdf_internal.h"

#pragma weak MI_MD_GetLibVersion
#pragma weak MI_MD_Init
#pragma weak MI_MD_Uninit
#pragma weak MI_MD_Run
#pragma weak MI_MD_Run64
#pragma weak MI_MD_SetParam
#pragma weak MI_MD_GetParam
#pragma weak MI_MD_GetMBResult
#pragma weak MI_MD_ComputeImageSAD
#pragma weak MI_MD_ComputeImageSAD64
#pragma weak MI_MD_CCL

#pragma weak MI_OD_GetLibVersion
#pragma weak MI_OD_Init
#pragma weak MI_OD_Run
#pragma weak MI_OD_Run64
#pragma weak MI_OD_GetWindowResult
#pragma weak MI_OD_SetAttr
#pragma weak MI_OD_GetAttr
#ifdef CHIP_IFORD
#pragma weak MI_OD_AlarmReset
#endif
#pragma weak MI_OD_Uninit

#pragma weak MI_VG_Init
#pragma weak MI_VG_Uninit
#pragma weak MI_VG_SetFunction
#pragma weak MI_VG_SetObjSizeThd
#pragma weak MI_VG_SetScene
#pragma weak MI_VG_SetLineNumber
#pragma weak MI_VG_SetLineAndDir
#pragma weak MI_VG_SetRegionAndDir
#pragma weak MI_VG_Run
#pragma weak MI_VG_GetResult
#pragma weak MI_VG_GetDebugInfo

#define VDF_DBG_ERR   1
#define VDF_DBG_WRN   2
#define VDF_DBG_INFO  3
#define VDF_DBG_DEBUG 4
#define VDF_DBG_ENTRY 5

#define VDF_PRINT(level, color, tag, fmt, args...)                      \
    do                                                                  \
    {                                                                   \
        if (g_stVdfProcDebug.u32DebugLevel >= (level))                  \
        {                                                               \
            printf(color "[%s]:%s[%d]: ", tag, __FUNCTION__, __LINE__); \
            printf(fmt, ##args);                                        \
            printf("\033[0m");                                          \
        }                                                               \
    } while (0)

#define VDF_ERR(fmt, args...)   VDF_PRINT(VDF_DBG_ERR, "\033[0;31m", "VDF_ERROR", fmt, ##args)
#define VDF_WRN(fmt, args...)   VDF_PRINT(VDF_DBG_WRN, "\033[1;33m", "VDF_WARN", fmt, ##args)
#define VDF_INFO(fmt, args...)  VDF_PRINT(VDF_DBG_INFO, "\033[1;37m", "VDF_INFO", fmt, ##args)
#define VDF_DBG(fmt, args...)   VDF_PRINT(VDF_DBG_DEBUG, "\033[0;32m", "VDF_DEBUG", fmt, ##args)
#define VDF_ENTRY(fmt, args...) VDF_PRINT(VDF_DBG_ENTRY, "\033[0;36m", "VDF_ENTRY", fmt, ##args)

#define VDF_CHECK_ENUM(val, max)                               \
    do                                                         \
    {                                                          \
        if (!((val) >= 0 && (val) < (max)))                    \
        {                                                      \
            VDF_ERR("emnu (%d) is invalid, assert!!!\n", val); \
            assert(0);                                         \
        }                                                      \
    } while (0)

#define VDF_CHECK_BOOL(val)                                    \
    do                                                         \
    {                                                          \
        if ((val) > TRUE)                                      \
        {                                                      \
            VDF_ERR("bool (%d) is invalid, assert!!!\n", val); \
            assert(0);                                         \
        }                                                      \
    } while (0)

#define VDF_CHECK_FLOAT(val, min, max)                          \
    do                                                          \
    {                                                           \
        if (!((val) >= (min) && (val) <= (max)))                \
        {                                                       \
            VDF_ERR("float (%f) is invalid, assert!!!\n", val); \
            assert(0);                                          \
        }                                                       \
    } while (0)

#define VDF_CHECK_UNSIGNED(val, min, max)                          \
    do                                                             \
    {                                                              \
        if (!((val) >= (min) && (val) <= (max)))                   \
        {                                                          \
            VDF_ERR("unsigend (%d) is invalid, assert!!!\n", val); \
            assert(0);                                             \
        }                                                          \
    } while (0)

#define VDF_CHECK_CHN(chn)                                 \
    if ((chn) < 0 || (chn) >= MI_VDF_CHANNEL_MAX)          \
    {                                                      \
        VDF_ERR("The VdfChn(%d) is invalid param\n", chn); \
        ret = MI_ERR_VDF_ILLEGAL_PARAM;                    \
        goto EXIT;                                         \
    }

#define VDF_CHECK_POINTER(chn, ptr)                                          \
    if (NULL == (ptr))                                                       \
    {                                                                        \
        VDF_ERR("The VdfChn(%d) %s(%p) is invalid param\n", chn, #ptr, ptr); \
        ret = MI_ERR_VDF_ILLEGAL_PARAM;                                      \
        goto EXIT;                                                           \
    }

#define VDF_CHECK_INITED()                   \
    if (FALSE == g_stVdfSrcMgr.bInited)      \
    {                                        \
        VDF_ERR("module vdf not inited!\n"); \
        ret = MI_ERR_VDF_NOT_INIT;           \
        goto EXIT_UNLOCK;                    \
    }

#define VDF_DUMP(fmt, args...)                               \
    do                                                       \
    {                                                        \
        wLen = sprintf(strBuf + total, fmt, ##args);         \
        total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE; \
    } while (0)

#define VDF_DUMP_STR(fmt, args...) wLen = sprintf(strBuf + total, fmt, ##args)

#ifdef CHIP_IFORD
#define VDF_BUILD "2024-09-24_16-42-44"
#else
#define VDF_BUILD_DATE "Jun 18 2024"
#define VDF_BUILD_TIME "15:25:12"
#endif

#define VDF_MD_OBJ_NUM_MAX 255

#ifdef CHIP_IFORD
#define VDF_RST_BUF_NUM_MAX(mode) \
    (E_MI_VDF_WORK_MODE_OD == (mode) ? MI_VDF_OD_RST_BUF_NUM_MAX : MI_VDF_MD_RST_BUF_NUM_MAX)
#else
#define VDF_RST_BUF_NUM_MAX(mode) MI_VDF_MD_RST_BUF_NUM_MAX
#endif

MI_HANDLE g_hVDFDev;
CamOsRwsem_t g_mutexMoudleVDF;
MI_SHADOW_RegisterDevParams_t g_stVDFRegDevInfo;

MI_VDF_SrcMgr_t g_stVdfSrcMgr;
MI_VDF_ProcDebug_t g_stVdfProcDebug;

static CamOsThread gp_threadVdfGetYuvImage;
static CamOsThread g_pthreadVdfCalcRst[3];

static inline MI_U32 _MI_VDF_GetTimeInMs(void)
{
    CamOsTimespec_t t1;

    CamOsGetMonotonicTime(&t1);
    MI_U32 T = (t1.nSec * 1000000 + t1.nNanoSec / 1000) / 1000;

    return T;
}

static inline MI_S32 _MI_VDF_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                             MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    return MI_SHADOW_GetInputPortBuf(hShadow, u32ChnId, u32PortId, pstBufInfo, phBufHandle);
}

static inline MI_S32 _MI_VDF_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                              MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl,
                                              MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    return MI_SHADOW_GetOutputPortBuf(hShadow, u32ChnId, u32PortId, pstBufConfig, pbBlockedByRateCtrl, pstBufInfo,
                                      phBufHandle);
}

static inline MI_S32 _MI_VDF_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    return MI_SHADOW_FinishBuf(hShadow, hBufHandle);
}

static inline MI_S32 _MI_VDF_FinishInputBufAndFreeImageStl(MI_HANDLE hShadow, MI_VDF_ImgStl_t **ppstImageSTL)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_ImgStl_t *pstImageSTL = *ppstImageSTL;

    assert(pstImageSTL && pstImageSTL->hInputBufHandle);

    ret = _MI_VDF_FinishBuf(g_hVDFDev, pstImageSTL->hInputBufHandle);
    CamOsMemRelease(pstImageSTL);
    *ppstImageSTL = NULL;
    return ret;
}

static inline MI_S32 _MI_VDF_ChnOutputPortGetBuf(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstBufInfo,
                                                 MI_SYS_BUF_HANDLE *bufHandle)
{
    MI_SYS_ChnPort_t stChnPort;

    stChnPort.eModId = E_MI_MODULE_ID_VDF;
    stChnPort.u32DevId = 0;
    stChnPort.u32ChnId = u32ChnId;
    stChnPort.u32PortId = 0;

    return MI_SYS_ChnOutputPortGetBuf(&stChnPort, pstBufInfo, bufHandle);
}

static inline MI_S32 _MI_VDF_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE hBufHandle)
{
    return MI_SYS_ChnOutputPortPutBuf(hBufHandle);
}

static inline void _MI_VDF_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                                  MDMB_MODE_e mb_size, MI_SYS_FrameBufExtraConfig_t *pstBufExConf)
{
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    memset(&stBufExtraConf, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    switch (mb_size)
    {
        case MDMB_MODE_MB_8x8:
            stBufExtraConf.u16BufHAlignment = 16;
            stBufExtraConf.u16BufVAlignment = 8;
            break;
        case MDMB_MODE_MB_16x16:
            stBufExtraConf.u16BufHAlignment = 16;
            stBufExtraConf.u16BufVAlignment = 16;
            break;
        default:
            stBufExtraConf.u16BufHAlignment = 16;
            stBufExtraConf.u16BufVAlignment = 4;
            break;
    }

    MI_SHADOW_SetInputPortBufExtConf(hShadow, u32ChnId, u32PortId, &stBufExtraConf);

    memcpy(pstBufExConf, &stBufExtraConf, sizeof(MI_SYS_FrameBufExtraConfig_t));
}

static inline MI_S32 _MI_VDF_DebugDumpYuvImage(MI_U8 chnId, const MI_VDF_MdImg_t *pImage, MI_U32 size, MI_U32 seqNum)
{
    MI_S32 ret = MI_SUCCESS;
    MI_S8 filename[256] = {0};
    int wLen = 0, totalWLen = 0;
    FILE *fp = NULL;

    VDF_ENTRY("In\n");
    VDF_INFO("chnId[%d]:size=%d pImage->pu8VirAddr=%p pImage->" VDF_PHY_NAME "=" VDF_PHY_FMT "\n",
             chnId, size, pImage->pu8VirAddr,
             VDF_PHY(*pImage));

    sprintf((char *)filename, "/%s/vdf[%d]_image[%d]_%d.yuv", g_stVdfProcDebug.DumpImagePath, chnId, seqNum,
            _MI_VDF_GetTimeInMs());

    fp = fopen((char *)filename, "w+");
    if (NULL == fp)
    {
        VDF_ERR("open file :%s\n", filename);
        return -1;
    }

    totalWLen = 0;
    while (totalWLen < size)
    {
        wLen = fwrite(pImage->pu8VirAddr + totalWLen, 1, size - totalWLen, fp);
        if (wLen <= 0)
        {
            VDF_ERR("write file :%s\n", filename);
            break;
        }
        totalWLen += wLen;
    }

    VDF_INFO("write size:%d\n", totalWLen);
    fclose(fp);

    return ret;
}

static inline MI_S32 _MI_VDF_SelfChecking(char *strBuf)
{
    MI_U32 u32ChnId = 0;
    MI_U16 height = 0, stride = 0;
    MI_BOOL bEnable = FALSE, bChnEnable = FALSE;
    MDMB_MODE_e mb_size = MDMB_MODE_BUTT;
    MI_U32 u32RunCntBak = 0;
    MI_VDF_ChnInfo_t *pstChnInfo = NULL;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_U32 wLen = 0, total = 0, i = 0;

    VDF_ENTRY("In\n");

    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
        {
            continue;
        }

        switch (pstChnInfo->stAttr.enWorkMode)
        {
            case E_MI_VDF_WORK_MODE_MD:
                stride = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.stride;
                height = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.height;
                mb_size = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.mb_size;
                bEnable = g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_MD];
                bChnEnable = pstChnInfo->stAttr.stMdAttr.u8Enable;
                break;
            case E_MI_VDF_WORK_MODE_OD:
                stride = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgStride;
                height = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgH;
                mb_size = MDMB_MODE_BUTT;
                bEnable = g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_OD];
                bChnEnable = pstChnInfo->stAttr.stOdAttr.u8Enable;
                break;
            case E_MI_VDF_WORK_MODE_VG:
                stride = pstChnInfo->stAttr.stVgAttr.stride;
                height = pstChnInfo->stAttr.stVgAttr.height;
                mb_size = MDMB_MODE_BUTT;
                bEnable = g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_VG];
                bChnEnable = pstChnInfo->stAttr.stVgAttr.u8Enable;
                break;
            default:
                assert(0);
        }

        VDF_DUMP_STR("\033[0;36mInfo:[==u32ChnId:%d==]\n\033[0m", u32ChnId);
        total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

        if (pstChnInfo->u32YImageSize == height * stride)
        {
            VDF_DUMP_STR("\033[0;32mInfo:check YImageSize ok.(%d == %d * %d)\n\033[0m", pstChnInfo->u32YImageSize, stride,
                     height);
        }
        else
        {
            VDF_DUMP_STR("\033[0;31mError:check YImageSize fail.(%d != %d * %d)\n\033[0m", pstChnInfo->u32YImageSize,
                     stride, height);
        }
        total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

        _MI_VDF_SetInputPortBufExtConf(g_hVDFDev, u32ChnId, 0, mb_size, &stBufExtraConf);
        if ((0 == stride % stBufExtraConf.u16BufHAlignment) && (stride >= height))
        {
            VDF_DUMP_STR("\033[0;32mInfo:check stride and alignment ok.(%d [mod] %d == 0)\n\033[0m", stride,
                     stBufExtraConf.u16BufHAlignment);
        }
        else
        {
            VDF_DUMP_STR("\033[0;31mError:check stride and alignment fail.(%d [mod] %d != 0)\n\033[0m", stride,
                     stBufExtraConf.u16BufHAlignment);
        }
        total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

        if ((bChnEnable && E_MI_VDF_STATUS_START == pstChnInfo->eStatus)
            || (!bChnEnable && E_MI_VDF_STATUS_STOP == pstChnInfo->eStatus))
        {
            VDF_DUMP_STR("\033[0;32mInfo:check Chn bEnable and eStatus match ok.(%d %d)\n\033[0m", bChnEnable,
                     pstChnInfo->eStatus);
        }
        else
        {
            VDF_DUMP_STR("\033[0;31mError:check Chn bEnable and eStatus match fail.(%d %d)\n\033[0m", bChnEnable,
                     pstChnInfo->eStatus);
        }
        total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

        if (bChnEnable != bEnable)
        {
            VDF_DUMP_STR("\033[1;33mWarn:check Chn bEnable and WorkMode bEnable match fail.(%d %d)\n\033[0m", bChnEnable,
                     bEnable);
            total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;
        }

        if (E_MI_VDF_STATUS_START == pstChnInfo->eStatus)
        {
            if (pstChnInfo->u32InFps >= pstChnInfo->u32OutFps)
            {
                if (pstChnInfo->u32InFps - pstChnInfo->u32OutFps < 2.0)
                {
                    VDF_DUMP_STR("\033[0;32mInfo:check Fps match ok.(%f %f)\n\033[0m", pstChnInfo->u32InFps,
                             pstChnInfo->u32OutFps);
                }
                else if (FALSE == g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_MD]
                         && FALSE == g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_OD]
                         && FALSE == g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_VG])
                {
                    VDF_DUMP_STR("\033[1;33mWarn:all WorkMode Task Stop, only get YImage.(%f %f)\n\033[0m",
                             pstChnInfo->u32InFps, pstChnInfo->u32OutFps);
                }
                else
                {
                    VDF_DUMP_STR("\033[0;31mError:check Fps match fail, InFps is mach bigger than OutFps.(%f %f)\n\033[0m",
                             pstChnInfo->u32InFps, pstChnInfo->u32OutFps);
                }
            }
            else
            {
                if (pstChnInfo->u32OutFps - pstChnInfo->u32InFps < 2.0)
                {
                    VDF_DUMP_STR("\033[0;32mInfo:check Fps match ok.(%f %f)\n\033[0m", pstChnInfo->u32InFps,
                             pstChnInfo->u32OutFps);
                }
                else
                {
                    VDF_DUMP_STR("\033[0;31mError:check Fps match fail, OutFps is mach bigger than InFps.(%f %f)\n\033[0m",
                             pstChnInfo->u32InFps, pstChnInfo->u32OutFps);
                }
            }
            total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;
        }
    }

    VDF_DUMP_STR("\033[0;36mInfo:[==Others Check==]\n\033[0m");
    total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

    for (i = 0; i < E_MI_VDF_WORK_MODE_MAX; i++)
    {
        u32RunCntBak = g_stVdfProcDebug.u32RunCnt[i];
        CamOsMsSleep(100);
        if (g_stVdfSrcMgr.bEnable[i])
        {
            if (u32RunCntBak != g_stVdfProcDebug.u32RunCnt[i])
            {
                VDF_DUMP_STR("\033[0;32mInfo:check Thread[%d] Run status ok.(%d != %d)\n\033[0m", i,
                         g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
            else
            {
                VDF_DUMP_STR("\033[0;31mError:check Thread[%d] Run status fail, maybe block!!!(%d == %d)\n\033[0m", i,
                         g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
        }
        else
        {
            if (u32RunCntBak == g_stVdfProcDebug.u32RunCnt[i])
            {
                VDF_DUMP_STR("\033[0;32mInfo:check Thread[%d] Stop status ok.(%d == %d)\n\033[0m", i,
                         g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
            else
            {
                VDF_DUMP_STR("\033[0;31mError:check Thread[%d] Stop status fail, maybe block!!!(%d != %d)\n\033[0m", i,
                         g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
        }
        total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;
    }

    u32RunCntBak = g_stVdfProcDebug.u32RunCnt[i];
    CamOsMsSleep(100);
    if (u32RunCntBak != g_stVdfProcDebug.u32RunCnt[i])
    {
        VDF_DUMP_STR("\033[0;32mInfo:check Thread[%d] Run status ok.(%d != %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i],
                 u32RunCntBak);
    }
    else
    {
        VDF_DUMP_STR("\033[0;31mError:check Thread[%d] Run status fail, maybe block!!!(%d == %d)\n\033[0m", i,
                 g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
    }
    total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

    VDF_DUMP_STR("\033[0m\n\033[0m");
    total = (total + wLen) % MI_SHADOW_DUMP_BUFFER_SIZE;

    VDF_ENTRY("Exit\n");

    return total;
}

MI_S32 MI_VDF_OnDumpVdfAllAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId = 0;
    char *strBuf = (char *)pUsrData;
    MI_U32 wLen = 0, total = 0, i = 0;
    MI_VDF_ChnInfo_t *pstChnInfo = NULL;

    VDF_DBG("u32DevId=%u\n", u32DevId);
    assert(pUsrData);

    memset(strBuf, 0, MI_SHADOW_DUMP_BUFFER_SIZE);

    VDF_DUMP("\n------------------------------- ** Dump all private info for VDF ** ---------------------------------\n");
    VDF_DUMP("%14s%25s\n", "VDF Verison:", g_stVdfSrcMgr.version);

    VDF_DUMP("\n------------------------------- Dump DEV info for VDF ---------------------------------------\n");
    VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "bInited", "MDEnable", "ODEnable", "VGEnable", "YuvTaskExit",
             "MDTaskExit", "ODTaskExit", "VGTaskExit", "DbgLevel");
    VDF_DUMP("%10d%15d%15d%15d%15d%15d%15d%15d%15d\n", g_stVdfSrcMgr.bInited,
             g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_MD], g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_OD],
             g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_VG], g_stVdfSrcMgr.bVdfGetYuvImageTaskExit,
             g_stVdfSrcMgr.bVdfClacRstTaskExit[E_MI_VDF_WORK_MODE_MD],
             g_stVdfSrcMgr.bVdfClacRstTaskExit[E_MI_VDF_WORK_MODE_OD],
             g_stVdfSrcMgr.bVdfClacRstTaskExit[E_MI_VDF_WORK_MODE_VG], g_stVdfProcDebug.u32DebugLevel);

    VDF_DUMP("\n--------------------- CHN common info for VDF only dump created chn -------------------------\n");
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
        {

        VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s\n", "ChnId", "eStatus", "phandle", "FrameCnt", "FrameInv", "YImgSize",
                 "ImageQCnt");
        VDF_DUMP("%10d%15d%15p%15d%15d%15d%15d\n", u32ChnId, pstChnInfo->eStatus, pstChnInfo->phandle,
                 pstChnInfo->u8FrameCnt, pstChnInfo->u8FrameInterval, pstChnInfo->u32YImageSize,
                 pstChnInfo->stImageQ.queue_buf_count);
        }
    }

    VDF_DUMP("\n--------------------- Input Port info for VDF only dump created chn -------------------------\n");
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
        {

        VDF_DUMP("%10s%15s%15s%15s%15s%15s\n", "ChnId", "InGetCnt", "InGetFailCnt", "InDropCnt", "InDoneCnt", "InFps");
        VDF_DUMP("%10d%15d%15d%15d%15d%15.2f\n", u32ChnId, pstChnInfo->u32InGetCnt, pstChnInfo->u32InGetFailCnt,
                 pstChnInfo->u32InDropCnt, pstChnInfo->u32InDoneCnt, pstChnInfo->u32InFps);
        }
    }

    VDF_DUMP("\n--------------------- Output Port info for VDF only dump created chn ------------------------\n");
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
        {

        VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "ChnId", "OutGetCnt", "OutGetFailCnt", "OutDropCnt",
                 "OutDoneCnt", "RstGetCnt", "RstGetFailCnt", "RstDropCnt", "RstPutCnt", "OutFps");
        VDF_DUMP("%10d%15d%15d%15d%15d%15d%15d%15d%15d%15.2f\n", u32ChnId, pstChnInfo->u32OutGetCnt,
                 pstChnInfo->u32OutGetFailCnt, pstChnInfo->u32OutDropCnt, pstChnInfo->u32OutDoneCnt,
                 pstChnInfo->u32RstGetCnt, pstChnInfo->u32RstGetFailCnt, pstChnInfo->u32RstDropCnt,
                 pstChnInfo->u32RstPutCnt, pstChnInfo->u32OutFps);
        }
    }

    VDF_DUMP("\n------------- MD Attr info for VDF only dump created chn [Ver:%10d] -------------------\n",
             g_stVdfSrcMgr.u32MdVersion);
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus && E_MI_VDF_WORK_MODE_MD == pstChnInfo->stAttr.enWorkMode)
        {

        VDF_DUMP("[====chn:%d====]\n", u32ChnId);
        VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "[c_param]:", "Enable", "MdBufCnt", "VDFIntvl",
                 "RstBufSize", "SubRstObjLen", "SubRstSadLen", "SubRstStsLen", "ccl_InitArea", "ccl_Step");
        VDF_DUMP("%10s%15d%15d%15d%15d%15d%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stMdAttr.u8Enable,
                 pstChnInfo->stAttr.stMdAttr.u8MdBufCnt, pstChnInfo->stAttr.stMdAttr.u8VDFIntvl,
                 pstChnInfo->stAttr.stMdAttr.u32RstBufSize, pstChnInfo->stAttr.stMdAttr.stSubResultSize.u32RstObjLen,
                 pstChnInfo->stAttr.stMdAttr.stSubResultSize.u32RstSadLen,
                 pstChnInfo->stAttr.stMdAttr.stSubResultSize.u32RstStatusLen,
                 pstChnInfo->stAttr.stMdAttr.ccl_ctrl.u16InitAreaThr, pstChnInfo->stAttr.stMdAttr.ccl_ctrl.u16Step);
        VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "[s_param]:", "width", "height", "stride", "color",
                 "mb_size", "sad_out_ctrl", "roi_md_num", "md_alg_mode");
        VDF_DUMP("%10s%15d%15d%15d%15d%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.width,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.height,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.stride,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.color,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.mb_size,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.sad_out_ctrl,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num,
                 pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode);
        VDF_DUMP("%25s", "roi_md_num");
        for (i = 0; i < pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num; i++)
        {
            VDF_DUMP("      (pnt[%d].x      pnt[%d].y)", i, i);
        }
        VDF_DUMP("\n%25d", pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num);
        for (i = 0; i < pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num; i++)
        {
            VDF_DUMP("%15d%15d", pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[i].x,
                     pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[i].y);
        }
        VDF_DUMP("\n%10s%15s%15s%15s%15s\n", "[d_param]:", "sensitivity", "learn_rate", "md_thr", "obj_num_max");
        VDF_DUMP("%10s%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.sensitivity,
                 pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.learn_rate,
                 pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.md_thr,
                 pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max);
        }
    }

    VDF_DUMP("\n------------- OD Attr info for VDF only dump created chn [Ver:%10d] -------------------\n",
             g_stVdfSrcMgr.u32OdVersion);
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus && E_MI_VDF_WORK_MODE_OD == pstChnInfo->stAttr.enWorkMode)
        {

        VDF_DUMP("[====chn:%d====]\n", u32ChnId);
        VDF_DUMP("%10s%15s%15s%15s%15s\n", "[c_param]:", "Enable", "OdBufCnt", "VDFIntvl", "RstBufSize");
        VDF_DUMP("%10s%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stOdAttr.u8Enable,
                 pstChnInfo->stAttr.stOdAttr.u8OdBufCnt, pstChnInfo->stAttr.stOdAttr.u8VDFIntvl,
                 pstChnInfo->stAttr.stOdAttr.u32RstBufSize);
        VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "[s_param]:", "inImgW", "inImgH", "inImgStride",
                 "nClrType", "alpha", "div", "roi_od_num", "M", "MotionSensit");
        VDF_DUMP("%10s%15d%15d%15d%15d%15d%15d%15d%15d%15d\n", " ",
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgW,
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgH,
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgStride,
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.nClrType,
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.alpha,
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.div,
                 pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num,
                 (MI_U8)pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.M,
                 (MI_U8)pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.MotionSensitivity);
        VDF_DUMP("%25s", "roi_od_num");
        for (i = 0; i < pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num; i++)
        {
            VDF_DUMP("      (pnt[%d].x      pnt[%d].y)", i, i);
        }
        VDF_DUMP("\n%25d", pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num);
        for (i = 0; i < pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num; i++)
        {
            VDF_DUMP("%15d%15d", pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.pnt[i].x,
                     pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.pnt[i].y);
        }
        VDF_DUMP("\n%10s%15s%15s%15s\n", "[d_param]:", "thd_tamper", "tamper_blk_thd", "min_duration");
        VDF_DUMP("%10s%15d%15d%15d\n", " ", pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn.thd_tamper,
                 pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn.tamper_blk_thd,
                 pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn.min_duration);
        }
    }

    VDF_DUMP("\n------------- VG Attr info for VDF only dump created chn [Ver:%10d] -------------------\n",
             g_stVdfSrcMgr.u32VgVersion);
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus && E_MI_VDF_WORK_MODE_VG == pstChnInfo->stAttr.enWorkMode)
        {

        VDF_DUMP("[====chn:%d====]\n", u32ChnId);
        VDF_DUMP("%10s%15s%15s%15s%15s\n", "[c_param]:", "Enable", "VgBufCnt", "VDFIntvl", "RstBufSize");
        VDF_DUMP("%10s%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stVgAttr.u8Enable,
                 pstChnInfo->stAttr.stVgAttr.u8VgBufCnt, pstChnInfo->stAttr.stVgAttr.u8VDFIntvl,
                 pstChnInfo->stAttr.stVgAttr.u32RstBufSize);
        VDF_DUMP("%10s%15s%15s%15s%15s%15s%15s%15s\n", "[s_param]:", "width", "height", "stride", "obj_size_thd",
                 "indoor", "func_state", "line_number");
        VDF_DUMP("%10s%15d%15d%15d%15f%15d%15d%15d\n", " ", pstChnInfo->stAttr.stVgAttr.width,
                 pstChnInfo->stAttr.stVgAttr.height, pstChnInfo->stAttr.stVgAttr.stride,
                 pstChnInfo->stAttr.stVgAttr.object_size_thd, pstChnInfo->stAttr.stVgAttr.indoor,
                 pstChnInfo->stAttr.stVgAttr.function_state, pstChnInfo->stAttr.stVgAttr.line_number);
        if (VG_VIRTUAL_GATE == pstChnInfo->stAttr.stVgAttr.function_state)
        {
            VDF_DUMP("%25s", "line_number");
            for (i = 0; i < pstChnInfo->stAttr.stVgAttr.line_number; i++)
            {
                VDF_DUMP("        (p[%d].x         p[%d].y        pd[%d].x       pd[%d].y)", i, i, i, i);
            }
            VDF_DUMP("\n%25d", pstChnInfo->stAttr.stVgAttr.line_number);
            for (i = 0; i < pstChnInfo->stAttr.stVgAttr.line_number; i++)
            {
                VDF_DUMP("      %4d,%4d      %4d,%4d      %4d,%4d      %4d,%4d", pstChnInfo->stAttr.stVgAttr.line[i].px.x,
                         pstChnInfo->stAttr.stVgAttr.line[i].px.y, pstChnInfo->stAttr.stVgAttr.line[i].py.x,
                         pstChnInfo->stAttr.stVgAttr.line[i].py.y, pstChnInfo->stAttr.stVgAttr.line[i].pdx.x,
                         pstChnInfo->stAttr.stVgAttr.line[i].pdx.y, pstChnInfo->stAttr.stVgAttr.line[i].pdy.x,
                         pstChnInfo->stAttr.stVgAttr.line[i].pdy.y);
            }
            VDF_DUMP("\n");
        }
        else
        {
            VDF_DUMP("%25s", "region_dir");
            for (i = 0; i < 4; i++)
            {
                VDF_DUMP("      (pnt[%d].x      pnt[%d].y)", i, i);
            }
            VDF_DUMP("\n%25d", pstChnInfo->stAttr.stVgAttr.vg_region.region_dir);
            VDF_DUMP("%15d%15d%15d%15d%15d%15d%15d%15d\n", pstChnInfo->stAttr.stVgAttr.vg_region.p_one.x,
                     pstChnInfo->stAttr.stVgAttr.vg_region.p_one.y, pstChnInfo->stAttr.stVgAttr.vg_region.p_two.x,
                     pstChnInfo->stAttr.stVgAttr.vg_region.p_two.y, pstChnInfo->stAttr.stVgAttr.vg_region.p_three.x,
                     pstChnInfo->stAttr.stVgAttr.vg_region.p_three.y, pstChnInfo->stAttr.stVgAttr.vg_region.p_four.x,
                     pstChnInfo->stAttr.stVgAttr.vg_region.p_four.y);
        }
        }
    }

    if (g_stVdfProcDebug.bEnCheckPoint)
    {
        VDF_DUMP("\n----------------- CheckPoint Debug info for VDF only dump created chn -----------------------\n");
        VDF_DUMP("%10s%15s%15s%15s%15s\n", "[en_dbg]:", "DebugLevel", "EnCheckPoint", "EnSelfCheck", "EnLibsDebug");
        VDF_DUMP("%10s%15d%15d%15d%15d\n", "", g_stVdfProcDebug.u32DebugLevel, g_stVdfProcDebug.bEnCheckPoint,
                 g_stVdfProcDebug.bEnSelfChecking, g_stVdfProcDebug.bEnLibsDebug);
        VDF_DUMP("%10s%15s%15s%15s%15s%15s\n", "[ck_pnt]:", "MDTaskChk", "ODTaskChk", "VGTaskChk", "YUVTaskChk",
                 "FuncChk");
        VDF_DUMP("%10s%15d%15d%15d%15d%15d\n", "", g_stVdfProcDebug.u32ChkPoint[0], g_stVdfProcDebug.u32ChkPoint[1],
                 g_stVdfProcDebug.u32ChkPoint[2], g_stVdfProcDebug.u32ChkPoint[3], g_stVdfProcDebug.u32ChkPoint[4]);
        VDF_DUMP("%10s%15s%15s%15s%15s\n", "[run_cnt]:", "MdTaskRun", "OdTaskRun", "VgTaskRun", "YuvTaskRun");
        VDF_DUMP("%10s%15d%15d%15d%15d\n", "", g_stVdfProcDebug.u32RunCnt[0], g_stVdfProcDebug.u32RunCnt[1],
                 g_stVdfProcDebug.u32RunCnt[2], g_stVdfProcDebug.u32RunCnt[3]);
    }

    if (g_stVdfProcDebug.bEnLibsDebug)
    {
        MI_VDF_DebugInfo_t stDebugInfo;

        memset(&stDebugInfo, 0, sizeof(MI_VDF_DebugInfo_t));
        VDF_DUMP("\n------------------- DepLibs Debug info for VDF only dump created chn ------------------------\n");
        for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
        {
            pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
            if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
            {
            MI_VDF_GetDebugInfo(u32ChnId, &stDebugInfo);
            VDF_DUMP("[====chn:%d====]\n", u32ChnId);
            switch (stDebugInfo.enWorkMode)
            {
                case E_MI_VDF_WORK_MODE_MD:
                    VDF_DUMP("\n---------------------------------- MDLibs Debug info ---------------------------------------\n");
                    VDF_DUMP("%20s\n", "Libs no support.");
                    break;
                case E_MI_VDF_WORK_MODE_OD:
                    VDF_DUMP("\n---------------------------------- ODLibs Debug info ---------------------------------------\n");
                    VDF_DUMP("%20s\n", "Libs no support.");
                    break;
                case E_MI_VDF_WORK_MODE_VG:
                    VDF_DUMP("\n---------------------------------- VGLibs Debug info ---------------------------------------\n");
                    VDF_DUMP("%10s%15s%15s%15s%15s\n", "[c_param]:", "Version", "DbgState", "BgState", "DbgObjSize");
                    VDF_DUMP("%10s%15d%15d%15d%15d\n", "", stDebugInfo.stVgDebugInfo.version,
                             stDebugInfo.stVgDebugInfo.debug_state, stDebugInfo.stVgDebugInfo.background_state,
                             stDebugInfo.stVgDebugInfo.debug_object_size);
                    VDF_DUMP("%25s", "dfp_num");
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dfp) / sizeof(stDebugInfo.stVgDebugInfo.dfp[0]); i++)
                    {
                        VDF_DUMP("      (dfp[%d].x      dfp[%d].y)", i, i);
                    }
                    VDF_DUMP("\n%25zu", sizeof(stDebugInfo.stVgDebugInfo.dfp) / sizeof(stDebugInfo.stVgDebugInfo.dfp[0]));
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dfp) / sizeof(stDebugInfo.stVgDebugInfo.dfp[0]); i++)
                    {
                        VDF_DUMP("%15d%15d", stDebugInfo.stVgDebugInfo.dfp[i].x, stDebugInfo.stVgDebugInfo.dfp[i].y);
                    }
                    VDF_DUMP("\n%25s", "dsp_num");
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dsp) / sizeof(stDebugInfo.stVgDebugInfo.dsp[0]); i++)
                    {
                        VDF_DUMP("      (dsp[%d].x      dsp[%d].y)", i, i);
                    }
                    VDF_DUMP("\n%25zu", sizeof(stDebugInfo.stVgDebugInfo.dsp) / sizeof(stDebugInfo.stVgDebugInfo.dsp[0]));
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dsp) / sizeof(stDebugInfo.stVgDebugInfo.dsp[0]); i++)
                    {
                        VDF_DUMP("%15d%15d", stDebugInfo.stVgDebugInfo.dsp[i].x, stDebugInfo.stVgDebugInfo.dsp[i].y);
                    }
                    VDF_DUMP("\n%25s", "dfdp_num");
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dfdp) / sizeof(stDebugInfo.stVgDebugInfo.dfdp[0]); i++)
                    {
                        VDF_DUMP("     (dfdp[%d].x     dfdp[%d].y)", i, i);
                    }
                    VDF_DUMP("\n%25zu", sizeof(stDebugInfo.stVgDebugInfo.dfdp) / sizeof(stDebugInfo.stVgDebugInfo.dfdp[0]));
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dfdp) / sizeof(stDebugInfo.stVgDebugInfo.dfdp[0]); i++)
                    {
                        VDF_DUMP("%15d%15d", stDebugInfo.stVgDebugInfo.dfdp[i].x, stDebugInfo.stVgDebugInfo.dfdp[i].y);
                    }
                    VDF_DUMP("\n%25s", "dsdp_num");
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dsdp) / sizeof(stDebugInfo.stVgDebugInfo.dsdp[0]); i++)
                    {
                        VDF_DUMP("     (dsdp[%d].x     dsdp[%d].y)", i, i);
                    }
                    VDF_DUMP("\n%25zu", sizeof(stDebugInfo.stVgDebugInfo.dsdp) / sizeof(stDebugInfo.stVgDebugInfo.dsdp[0]));
                    for (i = 0; i < sizeof(stDebugInfo.stVgDebugInfo.dsdp) / sizeof(stDebugInfo.stVgDebugInfo.dsdp[0]); i++)
                    {
                        VDF_DUMP("%15d%15d", stDebugInfo.stVgDebugInfo.dsdp[i].x, stDebugInfo.stVgDebugInfo.dsdp[i].y);
                    }
                    VDF_DUMP("\n");
                    break;
                default:
                    VDF_ERR("get the wrong WorkMode(%d)\n", stDebugInfo.enWorkMode);
                    break;
            }
            }
        }
    }

    if (g_stVdfProcDebug.bEnSelfChecking)
    {
        VDF_DUMP("\n---------------- SelfChecking Debug info for VDF only dump created chn ----------------------\n");
        _MI_VDF_SelfChecking(strBuf + total);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VDF_OnDumpDevAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG("u32DevId=%u\n", u32DevId);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_OnDumpChannelAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG("u32DevId=%u\n", u32DevId);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_OnDumpInputPortAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG("u32DevId=%u\n", u32DevId);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_OnDumpOutPortAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG("u32DevId=%u\n", u32DevId);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_OnHelp(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    char *strBuf = (char *)pUsrData;
    MI_U32 wLen = 0, total = 0;

    assert(pUsrData);

    VDF_INFO("u32DevId=%u\n", u32DevId);
    memset(strBuf, 0, MI_SHADOW_DUMP_BUFFER_SIZE);

    VDF_DUMP("\n--------------------------------- ** MI_VDF_OnHelp start ** --------------------------------\n");

    VDF_DUMP("\n%s\n%s\n", "CMD:   help", "   Sample: echo help > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n", "CMD:   log_level",
             "   Param1: [0-6] 0-CLOSE 1-FATAL 2-ERROR 3-WARN 4-INFO 5-DEBUG 6-TRACE",
             "   Sample: echo log_level 5 > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n", "CMD:   sem_check", "   Param1:[0-1] 0-disable 1-enable",
             "   Sample: echo sem_check 1 > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n%s\n", "CMD:   en_workmode", "   Param1: [md/od/vg]", "   Param2:[0-1] 0-disable 1-enable",
             "   Sample: echo en_workmode md 1 > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n%s\n", "CMD:   en_chn", "   Param1:[chnId] chnId 0-63",
             "   Param2:[0-1]  0-disable  1-enable", "   Sample: echo en_chn 0 1 > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n", "CMD:   auto_check", "   Param1:[0-1]  0-disable  1-enable",
             "   Sample: echo auto_check 1 > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n", "CMD:   dump_all", "   Param1:[0-1]  0-disable  1-enable",
             "   Sample: echo dump_all 1 > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n%s\n%s\n%s\n%s\n%s\n", "CMD:   dump_image", "   Param1:[chnId] chnId 0-63",
             "   Param2:[dumpNum]  0-xxxx", "   Param3:[dumpPath] yourPath",
             "   Sample: echo dump_image 0 10 /mnt > /proc/mi_modules/mi_shadow/mi_vdf0");

    VDF_DUMP("\n---------------------------------- ** MI_VDF_OnHelp end ** ---------------------------------\n");

    return MI_SUCCESS;
}

MI_S32 MI_VDF_CmdDebugLevel(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_U32 level = 0;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 1)
    {
        level = strtoul((char *)argv[1], NULL, 10);
        if (level <= 5)
        {
            g_stVdfProcDebug.u32DebugLevel = level;
        }
        else
        {
            VDF_WRN("VDF SetDebugLevel Attr: [0-6]\n");
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF SetDebugLevel Attr: [0-6]\n");
    }

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_CmdCheckPoint(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_BOOL onOff = FALSE;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 1)
    {
        onOff = strtoul((char *)argv[1], NULL, 10);
        if (onOff <= TRUE)
        {
            g_stVdfProcDebug.bEnCheckPoint = onOff;
        }
        else
        {
            VDF_WRN("VDF CheckPoint Attr: [0-1]\n");
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF CheckPoint Attr: [0-1]\n");
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_CmdSelfChecking(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_BOOL onOff = FALSE;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 1)
    {
        onOff = strtoul((char *)argv[1], NULL, 10);
        if (onOff <= TRUE)
        {
            g_stVdfProcDebug.bEnSelfChecking = onOff;
        }
        else
        {
            VDF_WRN("VDF SelfChecking Attr: [0-1]\n");
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF SelfChecking Attr: [0-1]\n");
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_CmdWorkModeEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_BOOL onOff = FALSE;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 2)
    {
        onOff = strtoul((char *)argv[2], NULL, 10);
        if (onOff <= TRUE)
        {
            if (0 == memcmp((char *)argv[1], "md", 2) || 0 == memcmp((char *)argv[1], "MD", 2))
            {
                if (onOff)
                {
                    MI_VDF_Run(E_MI_VDF_WORK_MODE_MD);
                }
                else
                {
                    MI_VDF_Stop(E_MI_VDF_WORK_MODE_MD);
                }
            }
            else if (0 == memcmp((char *)argv[1], "od", 2) || 0 == memcmp((char *)argv[1], "OD", 2))
            {
                if (onOff)
                {
                    MI_VDF_Run(E_MI_VDF_WORK_MODE_OD);
                }
                else
                {
                    MI_VDF_Stop(E_MI_VDF_WORK_MODE_OD);
                }
            }
            else if (0 == memcmp((char *)argv[1], "vg", 2) || 0 == memcmp((char *)argv[1], "VG", 2))
            {
                if (onOff)
                {
                    MI_VDF_Run(E_MI_VDF_WORK_MODE_VG);
                }
                else
                {
                    MI_VDF_Stop(E_MI_VDF_WORK_MODE_VG);
                }
            }
        }
        else
        {
            VDF_WRN("VDF WorkModeEnable Attr: [0-1]\n");
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF WorkModeEnable Attr: [md/od/vg] [0-1]\n");
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_CmdChnEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_BOOL onOff = FALSE;
    MI_VDF_CHANNEL chnId = 0;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 2)
    {
        onOff = strtoul((char *)argv[2], NULL, 10);
        if (onOff <= TRUE)
        {
            chnId = strtoul((char *)argv[1], NULL, 10);
            if (chnId >= 0 && chnId < MI_VDF_CHANNEL_MAX)
            {
                MI_VDF_EnableSubWindow(chnId, 0, 0, onOff);
            }
        }
        else
        {
            VDF_WRN("VDF ChnEnable Attr: [chnId] [0-1]\n");
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF ChnEnable Attr: [chnId] [0-1]\n");
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    VDF_ENTRY("In\n");

    return ret;
}

MI_S32 MI_VDF_CmdDumpAllEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_BOOL onOff = FALSE;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 1)
    {
        onOff = strtoul((char *)argv[1], NULL, 10);
        if (onOff <= TRUE)
        {
            g_stVdfProcDebug.bEnCheckPoint = onOff;
            g_stVdfProcDebug.bEnSelfChecking = onOff;
            g_stVdfProcDebug.bEnLibsDebug = onOff;
        }
        else
        {
            VDF_WRN("VDF DumpAllEnable Attr: [0-1]\n");
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF DumpAllEnable Attr: [0-1]\n");
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_CmdDumpImage(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = MI_SUCCESS;
    MI_U32 num = 0;
    MI_VDF_CHANNEL chnId = 0;

    VDF_ENTRY("In\n");
    VDF_DBG("u32DevId=%u\n", u32DevId);

    if (argc > 3)
    {
        snprintf((char *)g_stVdfProcDebug.DumpImagePath, sizeof(g_stVdfProcDebug.DumpImagePath), "%s",
                 argv[3] ? (char *)argv[3] : "/mnt");

        num = strtoul((char *)argv[2], NULL, 10);
        if (num > 0)
        {
            chnId = strtoul((char *)argv[1], NULL, 10);
            if (chnId >= 0 && chnId < MI_VDF_CHANNEL_MAX)
            {
                g_stVdfProcDebug.u32DumpImageNum[chnId] = num;
                VDF_DBG("VDF ChnEnable Attr: [%d] [%d] [%s]\n", chnId, num, argv[3]);
            }
        }
        else
        {
            VDF_WRN("VDF ChnEnable Attr: [chnId] [dumpNum] [dumpPath]\n");
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
        }
    }
    else
    {
        int i;

        VDF_WRN("Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN("VDF DumpImage Attr: [chnId] [dumpNum] [dumpPath]\n");
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    VDF_ENTRY("In\n");

    return ret;
}

static inline MI_S32 _MI_VDF_SetBufCnt(MI_VDF_CHANNEL VdfChn, MI_VDF_WorkMode_e mode, MI_U8 cnt)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 depth = 0;
    MI_U32 max = 0;

    stChnPort.eModId = E_MI_MODULE_ID_VDF;
    stChnPort.u32DevId = 0;
    stChnPort.u32ChnId = VdfChn;
    stChnPort.u32PortId = 0;

    if (cnt > VDF_RST_BUF_NUM_MAX(mode))
    {
        VDF_WRN("The input MD Result Buffer Counter(%d) is out of range, set Default %d\n", cnt,
                VDF_RST_BUF_NUM_MAX(mode));
    }

    depth = cnt < VDF_RST_BUF_NUM_MAX(mode) ? cnt : VDF_RST_BUF_NUM_MAX(mode);
    max = depth + 2;
    MI_SYS_SetChnOutputPortDepth(0, &stChnPort, depth, max);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VDF_CreateChnMd(MI_VDF_CHANNEL VdfChn, MI_VDF_MdAttr_t *pstMdAttr)
{
    MI_S32 ret = MI_SUCCESS;
    MD_HANDLE phandle = NULL;
    MI_S32 buffer_size = 0, col = 0, row = 0;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_MD, pstMdAttr->u8MdBufCnt);
    _MI_VDF_SetInputPortBufExtConf(g_hVDFDev, VdfChn, 0, pstMdAttr->stMdStaticParamsIn.mb_size, &stBufExtraConf);
    if (0 != pstMdAttr->stMdStaticParamsIn.stride % stBufExtraConf.u16BufHAlignment)
    {
        VDF_ERR("stride(%d) not align up (%d), please check attr mb_size and stride!\n",
                pstMdAttr->stMdStaticParamsIn.stride, stBufExtraConf.u16BufHAlignment);
        assert(0);
    }

    phandle = MI_MD_Init(&pstMdAttr->stMdStaticParamsIn, &pstMdAttr->stMdDynamicParamsIn);
    if (NULL == phandle)
    {
        VDF_ERR("do MD initial error\n");
        return MI_ERR_VDF_NOT_INIT;
    }

    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = phandle;
    g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval = pstMdAttr->u8VDFIntvl;

    col = pstMdAttr->stMdStaticParamsIn.width >> (pstMdAttr->stMdStaticParamsIn.mb_size + 2);
    row = pstMdAttr->stMdStaticParamsIn.height >> (pstMdAttr->stMdStaticParamsIn.mb_size + 2);
    buffer_size = col * row;

    switch (pstMdAttr->stMdStaticParamsIn.md_alg_mode)
    {
        case MDALG_MODE_FG:
            pstMdAttr->stSubResultSize.u32RstStatusLen = buffer_size;
            pstMdAttr->stSubResultSize.u32RstSadLen = 0;
            pstMdAttr->stSubResultSize.u32RstObjLen = VDF_MD_OBJ_NUM_MAX * sizeof(MDOBJ_t);
            pstMdAttr->u32RstBufSize = (sizeof(MI_MD_Result_t) + sizeof(MDRST_STATUS_t)
                                        + pstMdAttr->stSubResultSize.u32RstStatusLen + sizeof(MDOBJ_DATA_t)
                                        + pstMdAttr->stSubResultSize.u32RstObjLen + 3)
                                       & (~3);
            break;
        case MDALG_MODE_SAD:
        case MDALG_MODE_FRAMEDIFF:
            pstMdAttr->stSubResultSize.u32RstStatusLen = buffer_size;
            pstMdAttr->stSubResultSize.u32RstSadLen =
                buffer_size * (2 - pstMdAttr->stMdStaticParamsIn.sad_out_ctrl);
            pstMdAttr->stSubResultSize.u32RstObjLen = VDF_MD_OBJ_NUM_MAX * sizeof(MDOBJ_t);
            pstMdAttr->u32RstBufSize = (sizeof(MI_MD_Result_t) + sizeof(MDSAD_DATA_t)
                                        + pstMdAttr->stSubResultSize.u32RstSadLen + sizeof(MDRST_STATUS_t)
                                        + pstMdAttr->stSubResultSize.u32RstStatusLen + sizeof(MDOBJ_DATA_t)
                                        + pstMdAttr->stSubResultSize.u32RstObjLen + 3)
                                       & (~3);
            break;
        default:
            VDF_WRN("Input the wrong md_alg_mode(%d)\n", pstMdAttr->stMdStaticParamsIn.md_alg_mode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_CreateChnOd(MI_VDF_CHANNEL VdfChn, MI_VDF_OdAttr_t *pstOdAttr)
{
    MI_S32 ret = MI_SUCCESS;
    OD_HANDLE phandle = NULL;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_OD, pstOdAttr->u8OdBufCnt);
    _MI_VDF_SetInputPortBufExtConf(g_hVDFDev, VdfChn, 0, MDMB_MODE_BUTT, &stBufExtraConf);
    if (0 != pstOdAttr->stOdStaticParamsIn.inImgStride % stBufExtraConf.u16BufHAlignment)
    {
        VDF_ERR("stride(%d) not align up (%d), please check attr mb_size and stride!\n",
                pstOdAttr->stOdStaticParamsIn.inImgStride, stBufExtraConf.u16BufHAlignment);
        assert(0);
    }

    phandle = MI_OD_Init(&pstOdAttr->stOdStaticParamsIn, &pstOdAttr->stOdDynamicParamsIn);
    if (NULL == phandle)
    {
        VDF_ERR("do OD initial error\n");
        return MI_ERR_VDF_NOT_INIT;
    }

    ret = MI_OD_SetAttr(phandle, &pstOdAttr->stOdDynamicParamsIn);
    if (MI_SUCCESS != ret)
    {
        VDF_ERR("Set OD attribute error\n");
        MI_OD_Uninit(phandle);
        return MI_ERR_VDF_NOT_INIT;
    }

    pstOdAttr->u32RstBufSize = sizeof(MI_OD_Result_t);
    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = phandle;
    g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval = pstOdAttr->u8VDFIntvl;

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static MI_S32 _MI_VDF_SetAttrVg(MI_VDF_VgAttr_t *pstVgAttr)
{
    MI_S32 ret = MI_SUCCESS;
    int i = 0;

    VDF_CHECK_FLOAT(pstVgAttr->object_size_thd, 0.000001f, 100.0f);
    VDF_CHECK_BOOL(pstVgAttr->indoor);
    VDF_CHECK_ENUM(pstVgAttr->function_state, 4);

    ret = MI_VG_SetObjSizeThd(&pstVgAttr->stVgParamsIn, pstVgAttr->object_size_thd);
    assert(MI_VG_RET_SUCCESS == ret);

    ret = MI_VG_SetScene(&pstVgAttr->stVgParamsIn, pstVgAttr->indoor);
    assert(MI_VG_RET_SUCCESS == ret);

    ret = MI_VG_SetFunction(&pstVgAttr->stVgParamsIn, pstVgAttr->function_state);
    assert(MI_VG_RET_SUCCESS == ret);

    if (VG_VIRTUAL_GATE == pstVgAttr->stVgParamsIn.function_state)
    {
        VDF_CHECK_UNSIGNED(pstVgAttr->line_number, 1, 4);
        ret = MI_VG_SetLineNumber(&pstVgAttr->stVgParamsIn, pstVgAttr->line_number);
        assert(MI_VG_RET_SUCCESS == ret);

        for (i = 0; i < pstVgAttr->line_number; i++)
        {
            ret = MI_VG_SetLineAndDir(&pstVgAttr->stVgParamsIn, &pstVgAttr->line[i], i + 1);
            assert(MI_VG_RET_SUCCESS == ret);
        }
    }
    else
    {
        VDF_CHECK_ENUM(pstVgAttr->vg_region.region_dir, 3);
        ret = MI_VG_SetRegionAndDir(&pstVgAttr->stVgParamsIn, &pstVgAttr->vg_region);
        assert(MI_VG_RET_SUCCESS == ret);
    }

    return ret;
}

static inline MI_S32 _MI_VDF_CreateChnVg(MI_VDF_CHANNEL VdfChn, MI_VDF_VgAttr_t *pstVgAttr)
{
    MI_S32 ret = MI_SUCCESS;
    OD_HANDLE phandle = NULL;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_VG, pstVgAttr->u8VgBufCnt);
    _MI_VDF_SetInputPortBufExtConf(g_hVDFDev, VdfChn, 0, MDMB_MODE_BUTT, &stBufExtraConf);
    if (0 != pstVgAttr->stride % stBufExtraConf.u16BufHAlignment)
    {
        VDF_ERR("stride(%d) not align up (%d), please check attr mb_size and stride!\n", pstVgAttr->stride,
                stBufExtraConf.u16BufHAlignment);
        assert(0);
    }

    ret = _MI_VDF_SetAttrVg(pstVgAttr);
    if (MI_SUCCESS != ret)
    {
        VDF_ERR("Set VG attribute error\n");
        return MI_ERR_VDF_NOT_INIT;
    }

    phandle = MI_VG_Init(&pstVgAttr->stVgParamsIn, pstVgAttr->width, pstVgAttr->height);
    if (NULL == phandle)
    {
        VDF_ERR("do VG initial error\n");
        return MI_ERR_VDF_NOT_INIT;
    }

    pstVgAttr->u32RstBufSize = sizeof(MI_VG_Result_t);
    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = phandle;
    g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval = pstVgAttr->u8VDFIntvl;

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_GetLibVersionInternalCall(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VgDebug_t stVgDInfo;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    *u32VDFVersion = 0;
    memset(&stVgDInfo, 0, sizeof(MI_VgDebug_t));

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            *u32VDFVersion = MI_MD_GetLibVersion();
            break;
        case E_MI_VDF_WORK_MODE_OD:
            *u32VDFVersion = MI_OD_GetLibVersion();
            break;
        case E_MI_VDF_WORK_MODE_VG:
            MI_VG_GetDebugInfo(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &stVgDInfo);
            *u32VDFVersion = stVgDInfo.version;
            break;
        default:
            VDF_ERR("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

    VDF_INFO("Version:%d\n", *u32VDFVersion);
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_RunMd(MI_VDF_CHANNEL VdfChn, MD_HANDLE handle, const MI_VDF_MdImg_t *pImage)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);
    VDF_DBG("[VdfChn=%d] phandle=%p pImage->pu8VirAddr=%p pImage->" VDF_PHY_NAME "=" VDF_PHY_FMT "\n", VdfChn, handle,
            pImage->pu8VirAddr, VDF_PHY(*pImage));

    ret = VDF_MD_RUN(handle, pImage);
    if (-1 == ret)
    {
        VDF_ERR("VdfChn=[%d] Run MD error\n", VdfChn);
        return ret;
    }

    if (0 == ret)
    {
        VDF_INFO("VdfChn=[%d] No MD detected!\n", VdfChn);
    }

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_SetReslutMd(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_U32 u32Len, MD_HANDLE handle,
                                          MI_VDF_MdAttr_t *pstMdAttr, MI_VDF_ImgStl_t *pstImgSTL)
{
    MI_S32 ret = MI_SUCCESS;
    const MI_VDF_MdImg_t *pImage = (const MI_VDF_MdImg_t *)&pstImgSTL->image;
    MI_MD_Result_t *pstCurMdResult = NULL;
    MDRST_STATUS_t *pstMdResultStatus = NULL;
    MDSAD_DATA_t *pstMdResultSad = NULL;
    MDOBJ_DATA_t *pstMdResultObj = NULL;
    MI_U32 u32Size = 0;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);
    assert(pstImgSTL && handle && pstMdAttr && pRstBuf);
    assert(u32Len == pstMdAttr->u32RstBufSize);

    if (MDALG_MODE_BUTT > pstMdAttr->stMdStaticParamsIn.md_alg_mode)
    {
        pstCurMdResult = (MI_MD_Result_t *)pRstBuf;
        VDF_DBG("VdfChn[%d], curPst=%p\n", VdfChn, pstCurMdResult);

        if (MDALG_MODE_SAD == pstMdAttr->stMdStaticParamsIn.md_alg_mode
            || MDALG_MODE_FRAMEDIFF == pstMdAttr->stMdStaticParamsIn.md_alg_mode)
        {
            pstMdResultSad = (MDSAD_DATA_t *)(pRstBuf + sizeof(MI_MD_Result_t));
            pstMdResultSad->paddr = (MI_U8 *)pstMdResultSad + sizeof(MDSAD_DATA_t);
            pstMdResultObj = (MDOBJ_DATA_t *)((MI_U8 *)pstMdResultSad->paddr
                                              + pstMdAttr->stSubResultSize.u32RstSadLen);
            VDF_DBG("[VDF-MD][VdfChn=%d] pstMdResultSad=%p pstMdSadData->paddr=%p MdSadBufferSize=0x%x\n",
                    VdfChn, pstMdResultSad, pstMdResultSad->paddr, pstMdAttr->u32RstBufSize);

            ret = VDF_MD_SAD(handle, pImage, pstMdResultSad);
            if (MI_SUCCESS != ret)
            {
                VDF_ERR("Get MD SAD error(0x%x)!\n", ret);
                return ret;
            }
        }
        else
        {
            pstMdResultSad = NULL;
            pstMdResultObj = (MDOBJ_DATA_t *)(pRstBuf + sizeof(MI_MD_Result_t));
        }

        pstMdResultObj->astRegion = (MDOBJ_t *)((MI_U8 *)pstMdResultObj + sizeof(MDOBJ_DATA_t));
        pstMdResultStatus = (MDRST_STATUS_t *)((MI_U8 *)pstMdResultObj->astRegion
                                               + pstMdAttr->stSubResultSize.u32RstObjLen);
        ret = MI_MD_CCL(handle, &pstMdAttr->ccl_ctrl, pstMdResultObj);
        if (MI_SUCCESS != ret)
        {
            VDF_ERR("call MI_MD_CCL() error(0x%x)!\n", ret);
            return ret;
        }

        pstMdResultStatus->paddr = (MI_U8 *)pstMdResultStatus + sizeof(MDRST_STATUS_t);
        ret = MI_MD_GetMBResult(handle, pstMdResultStatus->paddr, &u32Size);
        assert(u32Size <= pstMdAttr->stSubResultSize.u32RstStatusLen);
        if (MI_SUCCESS != ret)
        {
            VDF_ERR("call MI_MD_GetMBResult() error(0x%x)!\n", ret);
            return ret;
        }
    }
    else
    {
        VDF_WRN("Input the wrong md_alg_mode(%d)\n", pstMdAttr->stMdStaticParamsIn.md_alg_mode);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    pstCurMdResult->u8Enable = TRUE;
    pstCurMdResult->u64Pts = pstImgSTL->u64Pts;
    pstCurMdResult->stSubResultSize = pstMdAttr->stSubResultSize;
    pstCurMdResult->pstMdResultObj = pstMdResultObj;
    pstCurMdResult->pstMdResultSad = pstMdResultSad;
    pstCurMdResult->pstMdResultStatus = pstMdResultStatus;

    VDF_DBG("[VdfChn=%d] image.pu8VirAddr=%p image." VDF_PHY_NAME "=" VDF_PHY_FMT "\n",
            VdfChn, pstImgSTL->image.pu8VirAddr,
            VDF_PHY(pstImgSTL->image));

    if (pstCurMdResult->pstMdResultSad)
    {
        VDF_INFO("[VDF-MD][VdfChn=%d], MDSadDataAddr=%p\n", VdfChn, pstCurMdResult->pstMdResultSad);
        VDF_DBG("[VDF-MD][VdfChn=%d] pstMdResultSad=%p pstMdResultSad->paddr=%p pstMdResultSad->stride=%d "
                "pstMdResultSad->enOutCtrl=%d\n",
                VdfChn, pstCurMdResult->pstMdResultSad, pstCurMdResult->pstMdResultSad->paddr,
                pstCurMdResult->pstMdResultSad->stride, pstCurMdResult->pstMdResultSad->enOutCtrl);
    }

    if (pstCurMdResult->pstMdResultObj)
    {
        VDF_INFO("[VDF-MD][VdfChn=%d], MDObjDataAddr=%p\n", VdfChn, pstCurMdResult->pstMdResultObj);
        VDF_INFO("RegionNum=0x%x indexofmaxobj=0x%x areaofmaxobj=0x%x areaoftotalobj=0x%x astRegion=%p\n",
                 pstCurMdResult->pstMdResultObj->u8RegionNum, pstCurMdResult->pstMdResultObj->indexofmaxobj,
                 pstCurMdResult->pstMdResultObj->areaofmaxobj, pstCurMdResult->pstMdResultObj->areaoftotalobj,
                 pstCurMdResult->pstMdResultObj->astRegion);
    }

    if (pstCurMdResult->pstMdResultStatus)
    {
        VDF_INFO("[VDF-MD][VdfChn=%d], MDObjDataAddr=%p\n", VdfChn, pstCurMdResult->pstMdResultStatus);
        VDF_INFO("MD result status size=%d\n", u32Size);
    }

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_ProcessMd(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_U32 u32Len, MD_HANDLE handle,
                                       MI_VDF_MdAttr_t *pstMdAttr, MI_VDF_ImgStl_t *pstImgSTL)
{
    MI_S32 ret = _MI_VDF_RunMd(VdfChn, handle, (const MI_VDF_MdImg_t *)&pstImgSTL->image);

    if (ret < 0 && MDALG_MODE_FG == pstMdAttr->stMdStaticParamsIn.md_alg_mode)
    {
        return ret;
    }

    return _MI_VDF_SetReslutMd(VdfChn, pRstBuf, u32Len, handle, pstMdAttr, pstImgSTL);
}

static inline MI_S32 _MI_VDF_RunOd(MI_VDF_CHANNEL VdfChn, OD_HANDLE handle, const MI_VDF_OdImg_t *pImage)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);
    VDF_DBG("[VdfChn=%d] phandle=%p pImage->pu8VirAddr=%p pImage->" VDF_PHY_NAME "=" VDF_PHY_FMT "\n", VdfChn, handle,
            pImage->pu8VirAddr, VDF_PHY(*pImage));

    ret = VDF_OD_RUN(handle, pImage);
    if (-1 == ret)
    {
        VDF_ERR("VdfChn=[%d] Run MD error\n", VdfChn);
        return ret;
    }

    if (0 == ret)
    {
        VDF_INFO("VdfChn=[%d] No OD detected!\n", VdfChn);
    }

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_SetReslutOd(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, OD_HANDLE handle,
                                          MI_VDF_OdAttr_t *pstOdAttr, MI_VDF_ImgStl_t *pstImgSTL,
                                          MI_S8 s8OdStatus)
{
    MI_S32 ret = MI_SUCCESS;
    MI_OD_Result_t *pstCurOdResult = NULL;
    int i = 0, j = 0;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);
    assert(pstImgSTL && handle && pstOdAttr && pRstBuf);

    pstCurOdResult = (MI_OD_Result_t *)pRstBuf;
    switch (pstOdAttr->stOdStaticParamsIn.div)
    {
        case OD_WINDOW_1X1:
            pstCurOdResult->u8WideDiv = 1;
            pstCurOdResult->u8HightDiv = 1;
            break;
        case OD_WINDOW_2X2:
            pstCurOdResult->u8WideDiv = 2;
            pstCurOdResult->u8HightDiv = 2;
            break;
        case OD_WINDOW_3X3:
            pstCurOdResult->u8WideDiv = 3;
            pstCurOdResult->u8HightDiv = 3;
            break;
        default:
            VDF_ERR("VdfChn=0x%x Get the wrong window Divs(%d)\n", VdfChn, pstOdAttr->stOdStaticParamsIn.div);
            return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    for (i = 0; i < pstCurOdResult->u8HightDiv; i++)
    {
        for (j = 0; j < pstCurOdResult->u8WideDiv; j++)
        {
#ifdef CHIP_IFORD
            pstCurOdResult->u8RgnAlarm[i][j] = MI_OD_GetWindowResult(handle, j, i);
#else
            pstCurOdResult->u8RgnAlarm[i][j] = MI_OD_GetWindowResult(handle, i, j);
#endif
        }
    }

    pstCurOdResult->u8Enable = TRUE;
    pstCurOdResult->u64Pts = pstImgSTL->u64Pts;
    pstCurOdResult->s8OdStatus = s8OdStatus;

    VDF_INFO("VdfChn[%d].pstCurOdResult=%p, u64Pts=0x%llx\n", VdfChn, pstCurOdResult, pstCurOdResult->u64Pts);
    VDF_DBG("[VdfChn=0x%x, hdl=%p] pts=0x%llx DataLen=%d (%d, %d)] Get OD-Rst data:\n", VdfChn, handle,
            pstCurOdResult->u64Pts, pstCurOdResult->u8DataLen, pstCurOdResult->u8WideDiv, pstCurOdResult->u8HightDiv);
    VDF_DBG("{(%d %d %d) (%d %d %d) (%d %d %d)}\n", pstCurOdResult->u8RgnAlarm[0][0],
            pstCurOdResult->u8RgnAlarm[0][1], pstCurOdResult->u8RgnAlarm[0][2], pstCurOdResult->u8RgnAlarm[1][0],
            pstCurOdResult->u8RgnAlarm[1][1], pstCurOdResult->u8RgnAlarm[1][2], pstCurOdResult->u8RgnAlarm[2][0],
            pstCurOdResult->u8RgnAlarm[2][1], pstCurOdResult->u8RgnAlarm[2][2]);

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_RunVg(MI_VDF_CHANNEL VdfChn, OD_HANDLE handle, const MI_VDF_OdImg_t *pImage)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);
    VDF_DBG("[VdfChn=%d] phandle=%p pImage->pu8VirAddr=%p pImage->" VDF_PHY_NAME "=" VDF_PHY_FMT "\n", VdfChn, handle,
            pImage->pu8VirAddr, VDF_PHY(*pImage));

    ret = MI_VG_Run(handle, pImage->pu8VirAddr);
    if (MI_SUCCESS != ret)
    {
        VDF_ERR("VdfChn=[%d] Run VG error\n", VdfChn);
        return ret;
    }

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

static inline MI_S32 _MI_VDF_SetReslutVg(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_VG_HANDLE handle,
                                          MI_VDF_VgAttr_t *pstVgAttr, MI_VDF_ImgStl_t *pstImgSTL)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VG_Result_t *pstCurVgResult = NULL;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);
    assert(pstImgSTL && handle && pstVgAttr && pRstBuf);

    pstCurVgResult = (MI_VG_Result_t *)pRstBuf;
    VDF_INFO("VdfChn[%d].pstCurVgResult=%p\n", VdfChn, pstCurVgResult);

    ret = MI_VG_GetResult(handle, pstCurVgResult);
    if (MI_SUCCESS != ret)
    {
        VDF_ERR("Get VG alarm error(0x%x)!\n", ret);
        return ret;
    }

    VDF_DBG("[VdfChn=0x%x, hdl=%p] Get VG-Rst data:(%d %d %d %d)\n", VdfChn, handle, pstCurVgResult->alarm[0],
            pstCurVgResult->alarm[0], pstCurVgResult->alarm[0], pstCurVgResult->alarm[0]);

    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

void MI_VDF_AddToQueueTail(MI_VDF_ImgStl_t *pstImageSTL, MI_VDF_BufferQueue_t *pstQueue)
{
    assert(pstQueue && pstImageSTL);
    assert(CAM_OS_LIST_EMPTY(&pstImageSTL->list));
    CAM_OS_LIST_ADD_TAIL(&pstImageSTL->list, &pstQueue->list);
    pstQueue->queue_buf_count++;
    assert(pstQueue->queue_buf_count > 0);
}

void MI_VDF_AddToQueueHead(MI_VDF_ImgStl_t *pstImageSTL, MI_VDF_BufferQueue_t *pstQueue)
{
    assert(pstQueue && pstImageSTL);
    assert(CAM_OS_LIST_EMPTY(&pstImageSTL->list));
    CAM_OS_LIST_ADD(&pstImageSTL->list, &pstQueue->list);
    pstQueue->queue_buf_count++;
    assert(pstQueue->queue_buf_count > 0);
}

MI_VDF_ImgStl_t *MI_VDF_RemoveFromQueueHead(MI_VDF_BufferQueue_t *pstQueue)
{
    MI_VDF_ImgStl_t *pstImageSTL = NULL;

    assert(pstQueue);

    if (CAM_OS_LIST_EMPTY(&pstQueue->list))
    {
        assert(pstQueue->queue_buf_count == 0);
        return NULL;
    }

    pstImageSTL = CAM_OS_LIST_FIRST_ENTRY(&pstQueue->list, MI_VDF_ImgStl_t, list);
    CAM_OS_LIST_DEL(&pstImageSTL->list);
    CAM_OS_INIT_LIST_HEAD(&pstImageSTL->list);
    assert(pstQueue->queue_buf_count > 0);
    pstQueue->queue_buf_count--;

    return pstImageSTL;
}

void *MI_VDF_GetYuvImageTask(void *argu)
{
    MI_U32 u32CurTime = 0;
    MI_U32 u32TargetTime = 0;
    MI_U32 u32TimeInterval;
    MI_U32 u32LastTimeInterval;
    MI_BOOL bOneCount;
    MI_BOOL bAllChnNotStarted = TRUE;
    MI_U8 VdfChn;
    MI_S32 index;
    MI_SYS_BufInfo_t stInputBufInfo;
    MI_SYS_BUF_HANDLE hInputBufHandle;

    VDF_ENTRY("In\n");
    VDF_INFO("MI_VDF_GetYuvImageTask+\n");

    u32LastTimeInterval = u32TimeInterval = 1;

    u32TargetTime = _MI_VDF_GetTimeInMs() + 1000;

    while (1)
    {
        CamOsRwsemDownRead(&g_mutexMoudleVDF);
        if (FALSE == g_stVdfSrcMgr.bInited)
        {
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_ERR("module vdf not inited!\n");
            break;
        }

        if (TRUE == g_stVdfSrcMgr.bVdfGetYuvImageTaskExit)
        {
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_DBG("module vdf bVdfClacMdRstTaskExit:%d!\n", g_stVdfSrcMgr.bVdfGetYuvImageTaskExit);
            break;
        }

        u32CurTime = _MI_VDF_GetTimeInMs();
        if ((MI_S32)(u32CurTime - u32TargetTime) >= 0)
        {
            u32TargetTime = u32CurTime + 1000 * u32TimeInterval;
            bOneCount = TRUE;
        }
        else
        {
            bOneCount = FALSE;
        }

        for (VdfChn = 0; VdfChn < MI_VDF_CHANNEL_MAX; VdfChn++)
        {
            MI_VDF_ImgStl_t *pstImageStl = NULL;

            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);

            if (E_MI_VDF_STATUS_START != g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
            {
                VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                continue;
            }

            bAllChnNotStarted = FALSE;

            if (bOneCount)
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32InFps =
                    (MI_FLOAT)(g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt - g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetLastCnt)
                    / u32LastTimeInterval;
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetLastCnt = g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt;
                u32LastTimeInterval = u32TimeInterval;
                if (0 != g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt)
                {
                    u32TimeInterval = 3;
                }
            }

            memset(&stInputBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
            if (MI_SUCCESS != _MI_VDF_GetInputPortBuf(g_hVDFDev, VdfChn, 0, &stInputBufInfo, &hInputBufHandle))
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetFailCnt++;
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                continue;
            }

            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt++;

            pstImageStl = (MI_VDF_ImgStl_t *)CamOsMemAlloc(sizeof(MI_VDF_ImgStl_t));
            assert(pstImageStl);
            CAM_OS_INIT_LIST_HEAD(&pstImageStl->list);
            pstImageStl->image.pu8VirAddr = stInputBufInfo.stFrameData.pVirAddr[0];
            assert(pstImageStl->image.pu8VirAddr);
            VDF_PHY(pstImageStl->image) = (MI_VDF_ImgPhy_t)(MI_VDF_ImgCast_t)stInputBufInfo.stFrameData.phyAddr[0];
            pstImageStl->u64Pts = stInputBufInfo.u64Pts;
            pstImageStl->hInputBufHandle = hInputBufHandle;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize =
                stInputBufInfo.stFrameData.u32Stride[0] * stInputBufInfo.stFrameData.u16Height;

            VDF_DBG("[VdfChn=%d] image.stFrameData.pVirAddr[0]=%p stFrameData.phyAddr[0]=0x%llx\n", VdfChn,
                    stInputBufInfo.stFrameData.pVirAddr[0], stInputBufInfo.stFrameData.phyAddr[0]);
            VDF_DBG("[VdfChn=%d] image.pu8VirAddr=%p image." VDF_IMG_NAME "=" VDF_PHY_FMT "\n", VdfChn,
                    pstImageStl->image.pu8VirAddr, VDF_PHY(pstImageStl->image));

            if (FALSE == g_stVdfSrcMgr.bEnable[g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode])
            {
                _MI_VDF_FinishInputBufAndFreeImageStl(g_hVDFDev, &pstImageStl);
            }
            else
            {
                MI_VDF_AddToQueueTail(pstImageStl, &g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                for (index = 0; index < E_MI_VDF_WORK_MODE_MAX; index++)
                    g_stVdfSrcMgr.bHasImg[index] = TRUE;
                CamOsConditionWakeUpAll(&g_stVdfSrcMgr.condVDFAccessImg);
            }

            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
        }
        CamOsRwsemUpRead(&g_mutexMoudleVDF);

        if (bAllChnNotStarted)
        {
            CamOsMsSleep(100);
        }
        else
        {
            MI_SHADOW_WaitOnInputTaskAvailable(g_hVDFDev, 10);
        }
    }

    VDF_INFO("MI_VDF_GetYuvImageTask-\n");
    VDF_ENTRY("Exit\n");

    return NULL;
}

void *MI_VDF_VdfCalcRstTask(void *argu)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CurTime = 0;
    MI_U32 u32TargetTime = 0;
    MI_U32 u32TimeInterval;
    MI_U32 u32LastTimeInterval;
    MI_BOOL bOneCount;
    MI_U8 VdfChn;
    void *pVirAddr;
    MI_U8 cond;
    MI_U32 u32RstBufSize = 0;
    MI_SYS_BufConf_t stBufCfg;
    MI_SYS_BufInfo_t stBufInfo;
    MI_VDF_WorkMode_e eWorkMode = (MI_VDF_WorkMode_e)argu;
    MI_SYS_BUF_HANDLE hBufHandle = 0;
    MI_S8 s8OdStatus = 0;

    VDF_ENTRY("In\n");
    VDF_CHECK_ENUM(eWorkMode, E_MI_VDF_WORK_MODE_MAX);

    u32LastTimeInterval = u32TimeInterval = 1;

    u32TargetTime = _MI_VDF_GetTimeInMs() + 1000;

    while (1)
    {
        CamOsRwsemDownRead(&g_mutexMoudleVDF);
        g_stVdfSrcMgr.bHasImg[eWorkMode] = FALSE;
        if (FALSE == g_stVdfSrcMgr.bInited)
        {
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_ERR("module vdf not inited!\n");
            break;
        }

        if (TRUE == g_stVdfSrcMgr.bVdfClacRstTaskExit[eWorkMode])
        {
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_DBG("module vdf bVdfClacRstTaskExit[%d]:%d!\n", eWorkMode,
                    g_stVdfSrcMgr.bVdfClacRstTaskExit[eWorkMode]);
            break;
        }

        if (FALSE == g_stVdfSrcMgr.bEnable[eWorkMode])
        {
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_DBG("module vdf bEnable[%d]:%d!\n", eWorkMode, g_stVdfSrcMgr.bEnable[eWorkMode]);
            u32TimeInterval = 1;
            CamOsMsSleep(100);
            continue;
        }

        u32CurTime = _MI_VDF_GetTimeInMs();
        if ((MI_S32)(u32CurTime - u32TargetTime) >= 0)
        {
            u32TargetTime = u32CurTime + 1000 * u32TimeInterval;
            bOneCount = TRUE;
        }
        else
        {
            bOneCount = FALSE;
        }

        for (VdfChn = 0; VdfChn < MI_VDF_CHANNEL_MAX; VdfChn++)
        {
            MI_VDF_ImgStl_t *pstImageStl = NULL;

            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            if (eWorkMode != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
            {
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                continue;
            }

            if (E_MI_VDF_STATUS_START != g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
            {
                VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                continue;
            }

            if (bOneCount)
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutFps =
                    (MI_FLOAT)(g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt - g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetLastCnt)
                    / u32LastTimeInterval;
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetLastCnt = g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt;
                u32LastTimeInterval = u32TimeInterval;
                if (0 != g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt)
                {
                    u32TimeInterval = 3;
                }
            }

            pstImageStl = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
            if (NULL == pstImageStl || 0 == pstImageStl->hInputBufHandle || NULL == pstImageStl->image.pu8VirAddr
                || NULL == VDF_PHY(pstImageStl->image))
            {
                VDF_DBG("g_stVdfSrcMgr.stChnInfo[%d].stImageQ is empty!\n", VdfChn);
                cond = FALSE;
                goto calc_with_cond;
            }

            g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt++;
            if (0 == g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval
                || 0 == (g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt % g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval))
            {
                cond = TRUE;
                g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt = 0;
            }
            else
            {
                cond = FALSE;
                VDF_WRN("u8FrameInterval:%d, u8FrameCnt:%d\n", g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval,
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt);
                goto calc_with_cond;
            }

            if (E_MI_VDF_WORK_MODE_MD == eWorkMode)
            {
                if (TRUE != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable)
                {
                    cond = FALSE;
                    VDF_WRN("stChnInfo[%d].stAttr.stMdAttr.u8Enable:%d\n", VdfChn,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable);
                    goto calc_with_cond;
                }

                if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize
                    != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.height
                           * g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.stride)
                {
                    cond = FALSE;
                    VDF_WRN("u32YImageSize:%d, height:%d, stride:%d\n",
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.height,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.stride);
                    goto calc_with_cond;
                }
            }
            else if (E_MI_VDF_WORK_MODE_OD == eWorkMode)
            {
                if (TRUE != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable)
                {
                    cond = FALSE;
                    VDF_WRN("g_stVdfSrcMgr.stChnInfo[%d].stAttr.stOdAttr.u8Enable:%d\n", VdfChn,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable);
                    goto calc_with_cond;
                }

                if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize
                    != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgH
                           * g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgStride)
                {
                    cond = FALSE;
                    VDF_WRN("u32YImageSize:%d, height:%d, stride:%d\n",
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgH,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgStride);
                    goto calc_with_cond;
                }
            }
            else if (E_MI_VDF_WORK_MODE_VG == eWorkMode)
            {
                if (TRUE != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable)
                {
                    cond = FALSE;
                    VDF_WRN("g_stVdfSrcMgr.stChnInfo[%d].stAttr.stOdAttr.u8Enable:%d\n", VdfChn,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable);
                    goto calc_with_cond;
                }

                if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize
                    != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.height
                           * g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.stride)
                {
                    cond = FALSE;
                    VDF_WRN("u32YImageSize:%d, height:%d, stride:%d\n",
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.height,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.stride);
                    goto calc_with_cond;
                }
            }

        calc_with_cond:
            if (TRUE == cond)
            {
                memset(&stBufCfg, 0, sizeof(MI_SYS_BufConf_t));
                memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
                stBufCfg.u64TargetPts = pstImageStl->u64Pts;
                switch (eWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                        u32RstBufSize = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u32RstBufSize;
                        break;
                    case E_MI_VDF_WORK_MODE_OD:
                        u32RstBufSize = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u32RstBufSize;
                        break;
                    case E_MI_VDF_WORK_MODE_VG:
                        u32RstBufSize = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u32RstBufSize;
                        break;
                    default:
                        break;
                }
                stBufCfg.eBufType = E_MI_SYS_BUFDATA_RAW;
                stBufCfg.stRawCfg.u32Size = u32RstBufSize;
                if (0 == u32RstBufSize)
                {
                    VDF_ERR("Something wrong in eWorkMode:%d, stBufCfg.stRawCfg.u32Size=%d\n", eWorkMode,
                            stBufCfg.stRawCfg.u32Size);
                }

                s32Ret = _MI_VDF_GetOutputPortBuf(g_hVDFDev, VdfChn, 0, &stBufCfg, NULL, &stBufInfo, &hBufHandle);
                if (MI_SUCCESS != s32Ret)
                {
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetFailCnt++;
                    if (E_MI_ERR_CHN_NO_CONTENT == (s32Ret & 0xFFF))
                    {
                        MI_VDF_AddToQueueHead(pstImageStl, &g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                        VDF_DBG("call MI_VDF_AddToQueueHead(), VdfChn=%d, hInputBufHandle=" VDF_BUF_FMT "\n", VdfChn,
                                pstImageStl->hInputBufHandle);
                        CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                        CamOsUsSleep(10000);
                        continue;
                    }

                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDropCnt++;
                    VDF_DBG("call _MI_VDF_FinishBuf(), VdfChn=%d, hInputBufHandle=" VDF_BUF_FMT "\n", VdfChn,
                            pstImageStl->hInputBufHandle);
                }
                else
                {
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt++;

                    if (NULL == stBufInfo.stRawData.pVirAddr || stBufInfo.stRawData.u32BufSize < u32RstBufSize)
                    {
                        VDF_ERR("pVirAddr:%p, u32BufSize:%d, u32RstBufSize:%d\n", stBufInfo.stRawData.pVirAddr,
                                stBufInfo.stRawData.u32BufSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u32RstBufSize);
                        assert(stBufInfo.stRawData.pVirAddr);
                        assert(stBufInfo.stRawData.u32BufSize == u32RstBufSize);
                    }
                    pVirAddr = stBufInfo.stRawData.pVirAddr;

                    if (g_stVdfProcDebug.u32DumpImageNum[VdfChn] > 0)
                    {
                        _MI_VDF_DebugDumpYuvImage(VdfChn, (const MI_VDF_MdImg_t *)&pstImageStl->image,
                                                  g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize,
                                                  g_stVdfProcDebug.u32DumpImageNum[VdfChn]);
                        g_stVdfProcDebug.u32DumpImageNum[VdfChn]--;
                    }

                    if (E_MI_VDF_WORK_MODE_MD == eWorkMode
                        && MI_SUCCESS == _MI_VDF_ProcessMd(VdfChn, (MI_U8 *)pVirAddr, stBufInfo.stRawData.u32BufSize,
                                                           g_stVdfSrcMgr.stChnInfo[VdfChn].phandle,
                                                           &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr,
                                                           pstImageStl))
                    {
                        _MI_VDF_FinishBuf(g_hVDFDev, hBufHandle);
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt++;
                        VDF_DBG("call _MI_VDF_FinishBuf(), vdfChn=%d, hBufHandle=" VDF_BUF_FMT "\n",
                                VdfChn, hBufHandle);
                    }
                    else if (E_MI_VDF_WORK_MODE_OD == eWorkMode
                             && 0 <= (s8OdStatus = _MI_VDF_RunOd(VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle,
                                                    (const MI_VDF_OdImg_t *)&pstImageStl->image)))
                    {
                        _MI_VDF_SetReslutOd(VdfChn, (MI_U8 *)pVirAddr, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle,
                                             &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr, pstImageStl, s8OdStatus);
                        _MI_VDF_FinishBuf(g_hVDFDev, hBufHandle);
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt++;
                        VDF_DBG("call _MI_VDF_FinishBuf(), VdfChn=%d, hBufHandle=" VDF_BUF_FMT "\n",
                                VdfChn, hBufHandle);
                    }
                    else if (E_MI_VDF_WORK_MODE_VG == eWorkMode
                             && MI_SUCCESS == _MI_VDF_RunVg(VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle,
                                                             (const MI_VDF_OdImg_t *)&pstImageStl->image))
                    {
                        _MI_VDF_SetReslutVg(VdfChn, (MI_U8 *)pVirAddr, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle,
                                             &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr, pstImageStl);
                        _MI_VDF_FinishBuf(g_hVDFDev, hBufHandle);
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt++;
                        VDF_DBG("call _MI_VDF_FinishBuf(), vdfChn=%d, hBufHandle=" VDF_BUF_FMT "\n",
                                VdfChn, hBufHandle);
                    }
                    else
                    {
                        MI_SHADOW_RewindBuf(g_hVDFDev, hBufHandle);
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDropCnt++;
                        VDF_DBG("call MI_SHADOW_RewindBuf(), vdfChn=%d, hBufHandle=" VDF_BUF_FMT "\n",
                                VdfChn, hBufHandle);
                    }

                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDoneCnt++;
                    VDF_DBG("call _MI_VDF_FinishBuf(), vdfChn=%d, hInputBufHandle=" VDF_BUF_FMT "\n", VdfChn,
                            pstImageStl->hInputBufHandle);
                    VDF_DBG("image." VDF_IMG_NAME ":" VDF_PHY_FMT ", image.pu8VirAddr:%p!\n",
                            VDF_PHY(pstImageStl->image),
                            pstImageStl->image.pu8VirAddr);
                }
                _MI_VDF_FinishInputBufAndFreeImageStl(g_hVDFDev, &pstImageStl);
            }

            if (pstImageStl && pstImageStl->hInputBufHandle)
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDropCnt++;
                VDF_DBG("call _MI_VDF_FinishBuf(), vdfChn=%d, hInputBufHandle=" VDF_BUF_FMT "\n", VdfChn,
                        pstImageStl->hInputBufHandle);
                VDF_DBG("image." VDF_IMG_NAME ":" VDF_PHY_FMT ", image.pu8VirAddr:%p!\n", VDF_PHY(pstImageStl->image),
                        pstImageStl->image.pu8VirAddr);
                _MI_VDF_FinishInputBufAndFreeImageStl(g_hVDFDev, &pstImageStl);
            }

            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
        }

        for (VdfChn = 0; VdfChn < MI_VDF_CHANNEL_MAX; VdfChn++)
        {
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            if (eWorkMode != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
            {
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                continue;
            }

            if (0 != g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ.queue_buf_count)
            {
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                break;
            }
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
        }
        CamOsRwsemUpRead(&g_mutexMoudleVDF);

        if (VdfChn < MI_VDF_CHANNEL_MAX)
        {
            continue;
        }

        s32Ret = CamOsConditionTimedWait(&g_stVdfSrcMgr.condVDFAccessImg, g_stVdfSrcMgr.bHasImg[eWorkMode], 1000);
    }

    VDF_INFO("MI_VDF_VdfCalcRstTask[%d]-\n", eWorkMode);
    VDF_ENTRY("Exit\n");

    return NULL;
}

MI_S32 MI_VDF_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_S32 index = 0;
    MI_S8 cmdbuff[32];

    VDF_ENTRY("In\n");

    if (g_stVdfSrcMgr.bInited)
    {
        VDF_WRN("module vdf has inited!\n");
        return MI_ERR_VDF_INITED;
    }

    CamOsRwsemInit(&g_mutexMoudleVDF);
    CamOsRwsemDownWrite(&g_mutexMoudleVDF);

    memset(&g_stVdfSrcMgr, 0, sizeof(MI_VDF_SrcMgr_t));
    memset(&g_stVdfProcDebug, 0, sizeof(MI_VDF_ProcDebug_t));
    g_stVdfProcDebug.u32DebugLevel = VDF_DBG_WRN;

    CamOsPrintf("=======================================================================\n");
#ifdef CHIP_IFORD
    CamOsPrintf("===== libmi_vdf.so is running on platform [%s] =====\n", VDF_BUILD);
#else
    CamOsPrintf("===== libmi_vdf.so is running on platform [:%s %s] =====\n", VDF_BUILD_DATE, VDF_BUILD_TIME);
#endif
    CamOsPrintf("=======================================================================\n");
#ifdef CHIP_IFORD
    sprintf((char *)g_stVdfSrcMgr.version, "[%s]", VDF_BUILD);
#else
    sprintf((char *)g_stVdfSrcMgr.version, "[%s %s]", VDF_BUILD_DATE, VDF_BUILD_TIME);
#endif

    for (index = 0; index < MI_VDF_CHANNEL_MAX; index++)
    {
        CamOsMutexInit(&g_stVdfSrcMgr.mutexVDFChn[index]);
    }

    memset(&g_stVDFRegDevInfo, 0, sizeof(MI_SHADOW_RegisterDevParams_t));
    g_stVDFRegDevInfo.stModDevInfo.eModuleId = E_MI_MODULE_ID_VDF;
    g_stVDFRegDevInfo.stModDevInfo.u32DevId = 0;
    g_stVDFRegDevInfo.stModDevInfo.u32InputPortNum = 1;
    g_stVDFRegDevInfo.stModDevInfo.u32OutputPortNum = 1;
    g_stVDFRegDevInfo.stModDevInfo.u32DevChnNum = MI_VDF_CHANNEL_MAX;
    g_stVDFRegDevInfo.OnDumpDevAttr = MI_VDF_OnDumpVdfAllAttr;
    g_stVDFRegDevInfo.OnHelp = MI_VDF_OnHelp;
    g_stVDFRegDevInfo.CmdDebugLevel = MI_VDF_CmdDebugLevel;
    g_stVDFRegDevInfo.CmdCheckPoint = MI_VDF_CmdCheckPoint;
    g_stVDFRegDevInfo.CmdSelfChecking = MI_VDF_CmdSelfChecking;
    g_stVDFRegDevInfo.CmdWorkModeEnable = MI_VDF_CmdWorkModeEnable;
    g_stVDFRegDevInfo.CmdChnEnable = MI_VDF_CmdChnEnable;
    g_stVDFRegDevInfo.CmdDumpAllEnable = MI_VDF_CmdDumpAllEnable;
    g_stVDFRegDevInfo.CmdDumpImage = MI_VDF_CmdDumpImage;
    g_stVDFRegDevInfo.pDumpBuf = (MI_U8 *)CamOsMemAlloc(MI_SHADOW_DUMP_BUFFER_SIZE);
    assert(g_stVDFRegDevInfo.pDumpBuf);

    ret = MI_SHADOW_RegisterDev(&g_stVDFRegDevInfo, &g_hVDFDev);
    if (MI_SUCCESS != ret)
    {
        VDF_ERR("call MI_SHADOW_RegisterDev() fail!\n");
        CamOsMemRelease(g_stVDFRegDevInfo.pDumpBuf);
        g_stVDFRegDevInfo.pDumpBuf = NULL;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        return ret;
    }

    g_stVdfSrcMgr.bVdfGetYuvImageTaskExit = FALSE;
    g_stVdfSrcMgr.bInited = TRUE;

    CamOsThreadCreate(&gp_threadVdfGetYuvImage, NULL, MI_VDF_GetYuvImageTask, NULL);
    CamOsThreadSetName(gp_threadVdfGetYuvImage, "MI_VDF_GetYuvImageTask");
    for (index = 0; index < E_MI_VDF_WORK_MODE_MAX; index++)
    {
        memset(cmdbuff, 0, sizeof(cmdbuff));
        snprintf((char *)cmdbuff, sizeof(cmdbuff), "vdf_CalcRst_%d_task", index);
        g_stVdfSrcMgr.bVdfClacRstTaskExit[index] = FALSE;
        CamOsThreadCreate(&g_pthreadVdfCalcRst[index], NULL, MI_VDF_VdfCalcRstTask, (void *)index);
        CamOsThreadSetName(g_pthreadVdfCalcRst[index], (char *)cmdbuff);
    }

    CamOsConditionInit(&g_stVdfSrcMgr.condVDFAccessImg);
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_Uninit(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_S32 index = 0;

    VDF_ENTRY("In\n");

    if (FALSE == g_stVdfSrcMgr.bInited)
    {
        VDF_WRN("module vdf not inited!\n");
        return MI_SUCCESS;
    }

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    g_stVdfSrcMgr.bVdfGetYuvImageTaskExit = TRUE;
    for (index = 0; index < E_MI_VDF_WORK_MODE_MAX; index++)
    {
        g_stVdfSrcMgr.bVdfClacRstTaskExit[index] = TRUE;
    }
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);

    CamOsThreadJoin(gp_threadVdfGetYuvImage);
    for (index = 0; index < E_MI_VDF_WORK_MODE_MAX; index++)
    {
        CamOsThreadJoin(g_pthreadVdfCalcRst[index]);
    }
    CamOsConditionDeinit(&g_stVdfSrcMgr.condVDFAccessImg);

    for (index = 0; index < MI_VDF_CHANNEL_MAX; index++)
    {
        MI_VDF_DestroyChn(index);
    }

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
#ifndef CHIP_IFORD
    if (NULL != g_stVDFRegDevInfo.pDumpBuf)
    {
        CamOsMemRelease(g_stVDFRegDevInfo.pDumpBuf);
        g_stVDFRegDevInfo.pDumpBuf = NULL;
    }
#endif

    for (index = 0; index < MI_VDF_CHANNEL_MAX; index++)
    {
        CamOsMutexDestroy(&g_stVdfSrcMgr.mutexVDFChn[index]);
    }

    MI_SHADOW_UnRegisterDev(g_hVDFDev);
#ifdef CHIP_IFORD
    if (NULL != g_stVDFRegDevInfo.pDumpBuf)
    {
        CamOsMemRelease(g_stVDFRegDevInfo.pDumpBuf);
        g_stVDFRegDevInfo.pDumpBuf = NULL;
    }
#endif

    memset(&g_stVdfSrcMgr, 0, sizeof(MI_VDF_SrcMgr_t));
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
    CamOsRwsemDeinit(&g_mutexMoudleVDF);

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_CreateChn(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, pstAttr);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY != g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);
        VDF_WRN("The VdfChn(%d) has created, eStatus:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus);
        ret = MI_ERR_VDF_BUSY;
        goto EXIT_UNLOCK_CHN;
    }

    memset(&g_stVdfSrcMgr.stChnInfo[VdfChn], 0, sizeof(MI_VDF_ChnInfo_t));
    memcpy(&g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr, pstAttr, sizeof(MI_VDF_ChnAttr_t));
    CAM_OS_INIT_LIST_HEAD(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ.list);

    if (MI_SUCCESS != MI_SHADOW_EnableInputPort(g_hVDFDev, VdfChn, 0)
        || MI_SUCCESS != MI_SHADOW_EnableOutputPort(g_hVDFDev, VdfChn, 0)
        || MI_SUCCESS != MI_SHADOW_EnableChannel(g_hVDFDev, VdfChn))
    {
        ret = MI_ERR_VDF_NOT_ENABLE;
        goto EXIT_UNLOCK_CHN;
    }

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            MI_VDF_GetLibVersionInternalCall(VdfChn, &g_stVdfSrcMgr.u32MdVersion);
            break;
        case E_MI_VDF_WORK_MODE_OD:
            MI_VDF_GetLibVersionInternalCall(VdfChn, &g_stVdfSrcMgr.u32OdVersion);
            break;
        case E_MI_VDF_WORK_MODE_VG:
            MI_VDF_GetLibVersionInternalCall(VdfChn, &g_stVdfSrcMgr.u32VgVersion);
            break;
        default:
            VDF_ERR("WorkMode error:(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            assert(0);
    }

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            ret = _MI_VDF_CreateChnMd(VdfChn, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr);
            if (MI_SUCCESS != ret)
            {
                VDF_ERR("call _MI_VDF_CreateChnMd() error!, ret=0x%x\n", ret);
                goto EXIT_UNLOCK_CHN;
            }
            break;
        case E_MI_VDF_WORK_MODE_OD:
            ret = _MI_VDF_CreateChnOd(VdfChn, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr);
            if (MI_SUCCESS != ret)
            {
                VDF_ERR("call _MI_VDF_CreateChnOd() error!, ret=0x%x\n", ret);
                goto EXIT_UNLOCK_CHN;
            }
#ifdef CHIP_IFORD
            MI_OD_AlarmReset(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, 1, 5);
#endif
            break;
        case E_MI_VDF_WORK_MODE_VG:
            ret = _MI_VDF_CreateChnVg(VdfChn, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr);
            if (MI_SUCCESS != ret)
            {
                VDF_ERR("call _MI_VDF_CreateChnVg() error!, ret=0x%x\n", ret);
                goto EXIT_UNLOCK_CHN;
            }
            break;
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

    g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_CREATED;

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_DestroyChn(MI_VDF_CHANNEL VdfChn)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_ImgStl_t *pstImageSTL = NULL;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_INFO("The VdfChn(%d) has destroyed \n", VdfChn);
        goto EXIT_UNLOCK_CHN;
    }
    VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);

    if (MI_SUCCESS != MI_SHADOW_DisableChannel(g_hVDFDev, VdfChn)
        || MI_SUCCESS != MI_SHADOW_DisableInputPort(g_hVDFDev, VdfChn, 0)
        || MI_SUCCESS != MI_SHADOW_DisableOutputPort(g_hVDFDev, VdfChn, 0))
    {
        ret = MI_ERR_VDF_NOT_DISABLE;
        goto EXIT_UNLOCK_CHN;
    }

    pstImageSTL = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
    while (pstImageSTL)
    {
        _MI_VDF_FinishInputBufAndFreeImageStl(g_hVDFDev, &pstImageSTL);
        pstImageSTL = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
    }

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            MI_MD_Uninit(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle);
            g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = NULL;
            break;
        case E_MI_VDF_WORK_MODE_OD:
            MI_OD_Uninit(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle);
            g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = NULL;
            break;
        case E_MI_VDF_WORK_MODE_VG:
            MI_VG_Uninit(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle);
            g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = NULL;
            break;
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

    g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_DESTROY;

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_SetChnAttr(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, pstAttr);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode != pstAttr->enWorkMode)
    {
        VDF_ERR("the VdfChn[%d] has been created in enWorkMode(%d), but the pstAttr->enWorkMode is (%d), stop!!! \n",
                VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode, pstAttr->enWorkMode);
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
        goto EXIT_UNLOCK_CHN;
    }

    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_ERR("The VdfChn(%d) has destroyed \n", VdfChn);
        ret = MI_ERR_VDF_NOT_INIT;
        goto EXIT_UNLOCK_CHN;
    }
    VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        {
            MI_MD_param_t stMdDynamicParam;

            memset(&stMdDynamicParam, 0, sizeof(MI_MD_param_t));
            stMdDynamicParam.sensitivity = pstAttr->stMdAttr.stMdDynamicParamsIn.sensitivity;
            stMdDynamicParam.learn_rate = pstAttr->stMdAttr.stMdDynamicParamsIn.learn_rate;
            stMdDynamicParam.md_thr = pstAttr->stMdAttr.stMdDynamicParamsIn.md_thr;
            stMdDynamicParam.obj_num_max = pstAttr->stMdAttr.stMdDynamicParamsIn.obj_num_max;

            if (MI_SUCCESS == MI_MD_SetParam(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &stMdDynamicParam))
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.sensitivity =
                    pstAttr->stMdAttr.stMdDynamicParamsIn.sensitivity;
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.learn_rate =
                    pstAttr->stMdAttr.stMdDynamicParamsIn.learn_rate;
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.md_thr =
                    pstAttr->stMdAttr.stMdDynamicParamsIn.md_thr;
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max =
                    pstAttr->stMdAttr.stMdDynamicParamsIn.obj_num_max;
            }
            else
            {
                VDF_ERR("Set MD param error! In: sensitivity=%u, learn_rate=%u, md_thr=%u, obj_num_max=%u\n",
                        pstAttr->stMdAttr.stMdDynamicParamsIn.sensitivity,
                        pstAttr->stMdAttr.stMdDynamicParamsIn.learn_rate,
                        pstAttr->stMdAttr.stMdDynamicParamsIn.md_thr,
                        pstAttr->stMdAttr.stMdDynamicParamsIn.obj_num_max);
                ret = MI_ERR_VDF_ILLEGAL_PARAM;
            }
            break;
        }
        case E_MI_VDF_WORK_MODE_OD:
        {
            MI_OD_param_t stOdDynamicParamsIn;

            stOdDynamicParamsIn.thd_tamper = pstAttr->stOdAttr.stOdDynamicParamsIn.thd_tamper;
            stOdDynamicParamsIn.tamper_blk_thd = pstAttr->stOdAttr.stOdDynamicParamsIn.tamper_blk_thd;
            stOdDynamicParamsIn.min_duration = pstAttr->stOdAttr.stOdDynamicParamsIn.min_duration;

            if (MI_SUCCESS == MI_OD_SetAttr(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &stOdDynamicParamsIn))
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.min_duration =
                    stOdDynamicParamsIn.min_duration;
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.thd_tamper =
                    stOdDynamicParamsIn.thd_tamper;
                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.tamper_blk_thd =
                    stOdDynamicParamsIn.tamper_blk_thd;
            }
            else
            {
                VDF_ERR("Set OD param error! In: thd_tamper=%u, tamper_blk_thd=%u, min_duration=%u\n",
                        pstAttr->stOdAttr.stOdDynamicParamsIn.thd_tamper,
                        pstAttr->stOdAttr.stOdDynamicParamsIn.tamper_blk_thd,
                        pstAttr->stOdAttr.stOdDynamicParamsIn.min_duration);
                ret = MI_ERR_VDF_ILLEGAL_PARAM;
            }
            break;
        }
        case E_MI_VDF_WORK_MODE_VG:
        {
            MI_VDF_VgAttr_t *pstVgAttr = &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr;

            if (g_stVdfSrcMgr.stChnInfo[VdfChn].phandle)
            {
                MI_VG_Uninit(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle);
                g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = NULL;
            }

            memcpy(pstVgAttr, &pstAttr->stVgAttr, sizeof(MI_VDF_VgAttr_t));
            pstVgAttr->u32RstBufSize = sizeof(MI_VG_Result_t);
            _MI_VDF_SetAttrVg(pstVgAttr);

            if (NULL == g_stVdfSrcMgr.stChnInfo[VdfChn].phandle)
            {
                g_stVdfSrcMgr.stChnInfo[VdfChn].phandle =
                    MI_VG_Init(&pstVgAttr->stVgParamsIn, pstVgAttr->width, pstVgAttr->height);
                if (NULL == g_stVdfSrcMgr.stChnInfo[VdfChn].phandle)
                {
                    VDF_ERR("do VG initial error\n");
                    ret = E_MI_ERR_NOT_INIT;
                    goto EXIT_UNLOCK_CHN;
                }
            }
            break;
        }
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_GetChnAttr(MI_VDF_CHANNEL VdfChn, MI_VDF_ChnAttr_t *pstAttr)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, pstAttr);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_ERR("The VdfChn(%d) has destroyed \n", VdfChn);
        ret = MI_ERR_VDF_NOT_INIT;
        goto EXIT_UNLOCK_CHN;
    }
    VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        {
            MI_MD_param_t stMdDynamicParamTmp;

            memset(&stMdDynamicParamTmp, 0, sizeof(MI_MD_param_t));
            if (MI_SUCCESS == MI_MD_GetParam(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &stMdDynamicParamTmp))
            {
                pstAttr->enWorkMode = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode;
                pstAttr->stMdAttr.stMdDynamicParamsIn.sensitivity = stMdDynamicParamTmp.sensitivity;
                pstAttr->stMdAttr.stMdDynamicParamsIn.learn_rate = stMdDynamicParamTmp.learn_rate;
                pstAttr->stMdAttr.stMdDynamicParamsIn.md_thr = stMdDynamicParamTmp.md_thr;
                pstAttr->stMdAttr.stMdDynamicParamsIn.obj_num_max = stMdDynamicParamTmp.obj_num_max;
            }
            else
            {
                VDF_ERR("Get VdfChn(0x%x) Window Parames error!\n", VdfChn);
                ret = -1;
            }
            break;
        }
        case E_MI_VDF_WORK_MODE_OD:
        {
            MI_OD_param_t stOdDynamicParamTmp;

            memset(&stOdDynamicParamTmp, 0, sizeof(MI_OD_param_t));
            if (MI_SUCCESS == MI_OD_GetAttr(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &stOdDynamicParamTmp))
            {
                pstAttr->enWorkMode = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode;
                pstAttr->stOdAttr.stOdDynamicParamsIn.thd_tamper = stOdDynamicParamTmp.thd_tamper;
                pstAttr->stOdAttr.stOdDynamicParamsIn.tamper_blk_thd = stOdDynamicParamTmp.tamper_blk_thd;
                pstAttr->stOdAttr.stOdDynamicParamsIn.min_duration = stOdDynamicParamTmp.min_duration;
            }
            else
            {
                VDF_ERR("Get VdfChn(0x%x) Parames error!\n", VdfChn);
                ret = -1;
            }
            break;
        }
        case E_MI_VDF_WORK_MODE_VG:
            memcpy(pstAttr, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr, sizeof(MI_VDF_ChnAttr_t));
            break;
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_EnableSubWindow(MI_VDF_CHANNEL VdfChn, MI_U8 u8Col, MI_U8 u8Row, MI_U8 u8Enable)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_ImgStl_t *pstImageSTL = NULL;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_BOOL(u8Enable);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_ERR("The VdfChn(%d) has destroyed \n", VdfChn);
        ret = MI_ERR_VDF_NOT_INIT;
        goto EXIT_UNLOCK_CHN;
    }
    VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            if (FALSE == g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_MD] && TRUE == u8Enable)
            {
                VDF_WRN("MD bEnable = FALSE, cant set EnableSubWindow = %d, skip it!\n", u8Enable);
                ret = MI_ERR_VDF_ILLEGAL_PARAM;
                break;
            }
            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable = u8Enable;
            break;
        case E_MI_VDF_WORK_MODE_OD:
            if (FALSE == g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_OD] && TRUE == u8Enable)
            {
                VDF_WRN("OD bEnable = FALSE, cant set EnableSubWindow = %d, skip it!\n", u8Enable);
                ret = MI_ERR_VDF_ILLEGAL_PARAM;
                break;
            }
            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable = u8Enable;
            break;
        case E_MI_VDF_WORK_MODE_VG:
            if (FALSE == g_stVdfSrcMgr.bEnable[E_MI_VDF_WORK_MODE_VG] && TRUE == u8Enable)
            {
                VDF_WRN("VG bEnable = FALSE, cant set EnableSubWindow = %d, skip it!\n", u8Enable);
                ret = MI_ERR_VDF_ILLEGAL_PARAM;
                break;
            }
            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable = u8Enable;
            break;
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

    if (MI_SUCCESS == ret && u8Enable)
    {
        if (MI_SUCCESS != MI_SHADOW_EnableInputPort(g_hVDFDev, VdfChn, 0)
            || MI_SUCCESS != MI_SHADOW_EnableOutputPort(g_hVDFDev, VdfChn, 0)
            || MI_SUCCESS != MI_SHADOW_EnableChannel(g_hVDFDev, VdfChn))
        {
            ret = MI_ERR_VDF_NOT_ENABLE;
            goto EXIT_UNLOCK_CHN;
        }

        g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_START;
    }
    else if (MI_SUCCESS == ret && !u8Enable)
    {
        if (MI_SUCCESS != MI_SHADOW_DisableChannel(g_hVDFDev, VdfChn)
            || MI_SUCCESS != MI_SHADOW_DisableInputPort(g_hVDFDev, VdfChn, 0)
            || MI_SUCCESS != MI_SHADOW_DisableOutputPort(g_hVDFDev, VdfChn, 0))
        {
            ret = MI_ERR_VDF_NOT_DISABLE;
            goto EXIT_UNLOCK_CHN;
        }

        pstImageSTL = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
        while (pstImageSTL)
        {
            _MI_VDF_FinishInputBufAndFreeImageStl(g_hVDFDev, &pstImageSTL);
            pstImageSTL = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
        }

        g_stVdfSrcMgr.stChnInfo[VdfChn].u32InFps = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDropCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDoneCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetFailCnt = 0;

        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutFps = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDropCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetFailCnt = 0;

        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetFailCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstDropCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstPutCnt = 0;
        g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_STOP;
    }

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_Run(MI_VDF_WorkMode_e enWorkMode)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In\n");

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    switch (enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        case E_MI_VDF_WORK_MODE_OD:
        case E_MI_VDF_WORK_MODE_VG:
            g_stVdfSrcMgr.bEnable[enWorkMode] = TRUE;
            break;
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_Stop(MI_VDF_WorkMode_e enWorkMode)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_CHANNEL VdfChn = 0;
    MI_BOOL bClear = FALSE;
    MI_VDF_ImgStl_t *pstImageSTL = NULL;

    VDF_ENTRY("In\n");

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    for (VdfChn = 0; VdfChn < MI_VDF_CHANNEL_MAX; VdfChn++)
    {
        CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
        if (enWorkMode == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
        {
            switch (enWorkMode)
            {
                case E_MI_VDF_WORK_MODE_MD:
                    bClear = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable;
                    break;
                case E_MI_VDF_WORK_MODE_OD:
                    bClear = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable;
                    break;
                case E_MI_VDF_WORK_MODE_VG:
                    bClear = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable;
                    break;
                default:
                    VDF_WRN("get the wrong WorkMode(%d)\n", enWorkMode);
                    break;
            }

            if (bClear)
            {
                pstImageSTL = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                while (pstImageSTL)
                {
                    _MI_VDF_FinishInputBufAndFreeImageStl(g_hVDFDev, &pstImageSTL);
                    pstImageSTL = MI_VDF_RemoveFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                }
            }

            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InFps = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDropCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDoneCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetFailCnt = 0;

            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutFps = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDropCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetFailCnt = 0;

            g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetFailCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstDropCnt = 0;
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstPutCnt = 0;
        }
        CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    }

    switch (enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        case E_MI_VDF_WORK_MODE_OD:
        case E_MI_VDF_WORK_MODE_VG:
            g_stVdfSrcMgr.bEnable[enWorkMode] = FALSE;
            break;
        default:
            VDF_WRN("get the wrong WorkMode(%d)\n", enWorkMode);
            ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);

    VDF_ENTRY("Exit\n");

    return ret;
}

MI_S32 MI_VDF_GetResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult, MI_S32 s32MilliSec)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE hBufHandle = 0;
    MI_U8 *pRstBuf = NULL;
    MI_VDF_MdAttr_t *pstMdAttr = NULL;
    MI_MD_Result_t *pstMdResult = NULL;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, pstVdfResult);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_START != g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);
        VDF_INFO("The VdfChn(%d) eStatus is not E_MI_VDF_STATUS_START, eStatus:%d\n", VdfChn,
                 g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus);
        ret = MI_ERR_VDF_CHN_NOT_STARTED;
        goto EXIT_UNLOCK_CHN;
    }

    ret = _MI_VDF_ChnOutputPortGetBuf(VdfChn, &stBufInfo, &hBufHandle);
    if (MI_VG_RET_SUCCESS == ret)
    {
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetCnt++;
        pRstBuf = (MI_U8 *)stBufInfo.stRawData.pVirAddr;

        switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
        {
            case E_MI_VDF_WORK_MODE_MD:
                pstMdAttr = &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr;
                if (MDALG_MODE_BUTT > pstMdAttr->stMdStaticParamsIn.md_alg_mode)
                {
                    pstMdResult = &pstVdfResult->stMdResult;
                    memcpy(pstMdResult, pRstBuf, sizeof(MI_MD_Result_t));
                    if (memcmp(&pstMdResult->stSubResultSize, &pstMdAttr->stSubResultSize, sizeof(MI_MD_ResultSize_t)))
                    {
                        VDF_ERR("stSubResultSize is not match\n");
                        VDF_ERR("pstCurMdResult->stSubResultSize: (%d, %d, %d), pstMdAttr->stSubResultSize: (%d %d "
                                "%d)\n",
                                pstMdResult->stSubResultSize.u32RstObjLen, pstMdResult->stSubResultSize.u32RstSadLen,
                                pstMdResult->stSubResultSize.u32RstStatusLen, pstMdAttr->stSubResultSize.u32RstObjLen,
                                pstMdAttr->stSubResultSize.u32RstSadLen, pstMdAttr->stSubResultSize.u32RstStatusLen);
                        memset(pstMdResult, 0, sizeof(MI_MD_Result_t));
                        pstMdResult->u8Enable = TRUE;
                        memcpy(&pstMdResult->stSubResultSize, &pstMdAttr->stSubResultSize, sizeof(MI_MD_ResultSize_t));
                    }

                    pRstBuf += sizeof(MI_MD_Result_t);
                    if (MDALG_MODE_SAD == pstMdAttr->stMdStaticParamsIn.md_alg_mode
                        || MDALG_MODE_FRAMEDIFF == pstMdAttr->stMdStaticParamsIn.md_alg_mode)
                    {
                        pstMdResult->pstMdResultSad = (MDSAD_DATA_t *)pRstBuf;
                        pRstBuf += sizeof(MDSAD_DATA_t);
                        pstMdResult->pstMdResultSad->paddr = pRstBuf;
                        pRstBuf += pstMdResult->stSubResultSize.u32RstSadLen;
                    }
                    else
                    {
                        pstMdResult->pstMdResultSad = NULL;
                    }

                    pstMdResult->pstMdResultObj = (MDOBJ_DATA_t *)pRstBuf;
                    pRstBuf += sizeof(MDOBJ_DATA_t);
                    pstMdResult->pstMdResultObj->astRegion = (MDOBJ_t *)pRstBuf;
                    pRstBuf += pstMdResult->stSubResultSize.u32RstObjLen;
                    pstMdResult->pstMdResultStatus = (MDRST_STATUS_t *)pRstBuf;
                    pRstBuf += sizeof(MDRST_STATUS_t);
                    pstMdResult->pstMdResultStatus->paddr = pRstBuf;

                    if (stBufInfo.stRawData.u32BufSize
                        != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u32RstBufSize)
                    {
                        VDF_ERR("stBufInfo.stRawData.u32BufSize:%d stMdAttr.u32RstBufSize：%d\n",
                                stBufInfo.stRawData.u32BufSize,
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u32RstBufSize);
                        assert(stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u32RstBufSize);
                    }
                }
                else
                {
                    VDF_WRN("Input the wrong md_alg_mode(%d)\n", pstMdAttr->stMdStaticParamsIn.md_alg_mode);
                    ret = MI_ERR_VDF_ILLEGAL_PARAM;
                }
                break;
            case E_MI_VDF_WORK_MODE_OD:
                memcpy(&pstVdfResult->stOdResult, pRstBuf, sizeof(MI_OD_Result_t));
                if (stBufInfo.stRawData.u32BufSize != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u32RstBufSize)
                {
                    VDF_ERR("stBufInfo.stRawData.u32BufSize:%d stOdAttr.u32RstBufSize：%d\n",
                            stBufInfo.stRawData.u32BufSize,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u32RstBufSize);
                    assert(stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u32RstBufSize);
                }
                break;
            case E_MI_VDF_WORK_MODE_VG:
                memcpy(&pstVdfResult->stVgResult, pRstBuf, sizeof(MI_VG_Result_t));
                if (stBufInfo.stRawData.u32BufSize != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u32RstBufSize)
                {
                    VDF_ERR("stBufInfo.stRawData.u32BufSize:%d stVgAttr.u32RstBufSize：%d\n",
                            stBufInfo.stRawData.u32BufSize,
                            g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u32RstBufSize);
                    assert(stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u32RstBufSize);
                }
                break;
            default:
                VDF_WRN("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                ret = MI_ERR_VDF_ILLEGAL_PARAM;
                break;
        }

        if (MI_VG_RET_SUCCESS == ret)
        {
            pstVdfResult->handle = hBufHandle;
            VDF_DBG("pstVdfResult->handle is %d!\n", pstVdfResult->handle);
        }
        else
        {
            VDF_WRN("MI_SYS_ChnOutputPortPutBuf(" VDF_BUF_FMT ")!\n", hBufHandle);
            _MI_VDF_ChnOutputPortPutBuf(hBufHandle);
            g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstDropCnt++;
        }
    }
    else
    {
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetFailCnt++;
        VDF_DBG("MI_SYS_ChnOutputPortGetBuf ret(0x%x)\n", ret);
    }

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_PutResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, pstVdfResult);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_START != g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);
        VDF_ERR("The VdfChn(%d) eStatus is not E_MI_VDF_STATUS_START, eStatus:%d\n", VdfChn,
                g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus);
        ret = MI_ERR_VDF_CHN_NOT_STARTED;
        goto EXIT_UNLOCK_CHN;
    }

    if (0 != pstVdfResult->handle)
    {
        VDF_DBG("pstVdfResult->handle is %d!\n", pstVdfResult->handle);
        _MI_VDF_ChnOutputPortPutBuf(pstVdfResult->handle);
        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstPutCnt++;
    }
    else
    {
        VDF_ERR("pstVdfResult->handle is NULL!\n");
    }

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_GetLibVersion(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, u32VDFVersion);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_ERR("The VdfChn(%d) has destroyed \n", VdfChn);
        ret = MI_ERR_VDF_NOT_INIT;
        goto EXIT_UNLOCK_CHN;
    }
    VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);

    MI_VDF_GetLibVersionInternalCall(VdfChn, u32VDFVersion);

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}

MI_S32 MI_VDF_GetDebugInfo(MI_VDF_CHANNEL VdfChn, MI_VDF_DebugInfo_t *pstDebugInfo)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VgDebug_t *pstVgDInfo = NULL;
    MI_U32 i = 0;

    VDF_ENTRY("In, Chn=%d\n", VdfChn);

    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(VdfChn, pstDebugInfo);

    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_CHECK_INITED();

    CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        VDF_ERR("The VdfChn(%d) has destroyed \n", VdfChn);
        ret = MI_ERR_VDF_NOT_INIT;
        goto EXIT_UNLOCK_CHN;
    }
    VDF_CHECK_ENUM(g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus, E_MI_VDF_STATUS_MAX);

    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        case E_MI_VDF_WORK_MODE_OD:
        memset(pstDebugInfo, 0, sizeof(MI_VDF_DebugInfo_t));
        pstDebugInfo->enWorkMode = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode;
        VDF_INFO("E_MI_VDF_WORK_MODE_(MD/OD) no support!\n");
            break;
        case E_MI_VDF_WORK_MODE_VG:

        memset(pstDebugInfo, 0, sizeof(MI_VDF_DebugInfo_t));
        pstDebugInfo->enWorkMode = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode;
        pstVgDInfo = &pstDebugInfo->stVgDebugInfo;
        MI_VG_GetDebugInfo(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, pstVgDInfo);

        VDF_INFO("DebugInfo:(%d %d %d %d)\n", pstVgDInfo->background_state, pstVgDInfo->version,
                 pstVgDInfo->debug_object_size, pstVgDInfo->debug_state);
        VDF_INFO("DebugInfo:dfp:");
        for (i = 0; i < 4; i++)
        {
            VDF_INFO("[%d](%d,%d)", i, pstVgDInfo->dfp[i].x, pstVgDInfo->dfp[i].y);
        }
        VDF_INFO(")\n");
        VDF_INFO("DebugInfo:dsp:");
        for (i = 0; i < 4; i++)
        {
            VDF_INFO("[%d](%d,%d)", i, pstVgDInfo->dsp[i].x, pstVgDInfo->dsp[i].y);
        }
        VDF_INFO(")\n");
        VDF_INFO("DebugInfo:dfdp:");
        for (i = 0; i < 4; i++)
        {
            VDF_INFO("[%d](%d,%d)", i, pstVgDInfo->dfdp[i].x, pstVgDInfo->dfdp[i].y);
        }
        VDF_INFO(")\n");
        VDF_INFO("DebugInfo:dsdp:");
        for (i = 0; i < 4; i++)
        {
            VDF_INFO("[%d](%d,%d)", i, pstVgDInfo->dsdp[i].x, pstVgDInfo->dsdp[i].y);
        }
        VDF_INFO(")\n");
            break;
        default:
        VDF_ERR("get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
        ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT_UNLOCK_CHN:
    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
EXIT_UNLOCK:
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
EXIT:
    VDF_ENTRY("Exit, Chn=%d\n", VdfChn);

    return ret;
}
