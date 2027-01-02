#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "mi_vdf_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_list.h"
#include "mi_assert.h"
#include "mi_md.h"
#include "mi_od.h"
#include "mi_shadow.h"
#include "mi_sys.h"
#include "mi_vdf.h"
#include "mi_vg.h"

#pragma weak MI_MD_CCL
#pragma weak MI_MD_ComputeImageSAD
#pragma weak MI_MD_GetLibVersion
#pragma weak MI_MD_GetMBResult
#pragma weak MI_MD_GetParam
#pragma weak MI_MD_Init
#pragma weak MI_MD_Run
#pragma weak MI_MD_SetParam
#pragma weak MI_MD_Uninit
#pragma weak MI_OD_GetAttr
#pragma weak MI_OD_GetLibVersion
#pragma weak MI_OD_GetWindowResult
#pragma weak MI_OD_Init
#pragma weak MI_OD_Run
#pragma weak MI_OD_SetAttr
#pragma weak MI_OD_Uninit
#pragma weak MI_VG_GetDebugInfo
#pragma weak MI_VG_GetResult
#pragma weak MI_VG_Init
#pragma weak MI_VG_Run
#pragma weak MI_VG_SetFunction
#pragma weak MI_VG_SetLineAndDir
#pragma weak MI_VG_SetLineNumber
#pragma weak MI_VG_SetObjSizeThd
#pragma weak MI_VG_SetRegionAndDir
#pragma weak MI_VG_SetScene
#pragma weak MI_VG_Uninit

extern MI_OD_RET MI_OD_AlarmReset(OD_HANDLE odHandle, MI_U8 enable, MI_U8 reset_duration) __attribute__((weak));

#define VDF_PRINT(level, color, tag, line, fmt, args...)                    \
    do                                                                      \
    {                                                                       \
        if (g_stVdfProcDebug.u32DebugLevel > (level))                       \
        {                                                                   \
            printf(color "[%s]:%s[%d]: ", tag, __FUNCTION__, line);         \
            printf(fmt, ##args);                                            \
            printf("\033[0m");                                              \
        }                                                                   \
    } while (0)

#define VDF_ERR(line, fmt, args...)   VDF_PRINT(0, "\033[0;31m", "VDF_ERROR", line, fmt, ##args)
#define VDF_WRN(line, fmt, args...)   VDF_PRINT(1, "\033[1;33m", "VDF_WARN", line, fmt, ##args)
#define VDF_INFO(line, fmt, args...)  VDF_PRINT(2, "\033[1;37m", "VDF_INFO", line, fmt, ##args)
#define VDF_DBG(line, fmt, args...)   VDF_PRINT(3, "\033[0;32m", "VDF_DEBUG", line, fmt, ##args)
#define VDF_ENTRY(line, fmt, args...) VDF_PRINT(4, "\033[0;36m", "VDF_ENTRY", line, fmt, ##args)

#define VDF_LOCKED(info, line)                                              \
    do                                                                      \
    {                                                                       \
        (info).u32semLine = line;                                           \
        (info).semfunc = __FUNCTION__;                                      \
        (info).u32GetCnt++;                                                 \
    } while (0)

#define VDF_UNLOCKED(info, line, text)                                      \
    do                                                                      \
    {                                                                       \
        (info).u32semLine = line;                                           \
        (info).semfunc = text;                                              \
    } while (0)

#define VDF_CHECK_ENUM(line, val, max)                                      \
    do                                                                      \
    {                                                                       \
        if ((val) >= (max))                                                 \
        {                                                                   \
            VDF_ERR(line, "emnu (%d) is invalid, assert!!!\n", val);        \
            __assert_fail("0", "vdf_api.c", line, __FUNCTION__);            \
        }                                                                   \
    } while (0)

#define VDF_STATUS_IS(line, chn, cond)                                      \
    (((chn).eStatus cond) ? (MI_U8)(({VDF_CHECK_ENUM(line, (chn).eStatus, E_MI_VDF_STATUS_MAX); 1;}) & 1) : (MI_U8)(({VDF_CHECK_ENUM(line, (chn).eStatus, E_MI_VDF_STATUS_MAX); 0;}) & 1))

#define VDF_STATUS_OR(line, chn, cond)                                      \
    (((chn).eStatus cond) ? 1 : ({VDF_CHECK_ENUM(line, (chn).eStatus, E_MI_VDF_STATUS_MAX); 0;}))

#define VDF_STATUS_AND(line, chn, cond)                                     \
    (((chn).eStatus cond) ? ({VDF_CHECK_ENUM(line, (chn).eStatus, E_MI_VDF_STATUS_MAX); 1;}) : 0)

typedef struct MI_VDF_IMG_s
{
    void *pu32PhyAddr;
    MI_U8 *pu8VirAddr;
} MI_VDF_IMG_t;

typedef struct MI_VDF_IMG_STL_s
{
    MI_VDF_IMG_t image;
    MI_U64 u64Pts;
    MI_SYS_BUF_HANDLE hInputBufHandle;
    struct CamOsListHead_t list;
} MI_VDF_IMG_STL_t;

typedef struct MI_SYS_BufferQueue_s
{
    struct CamOsListHead_t list;
    int queue_buf_count;
} MI_VDF_Queue_t;

typedef enum
{
    E_MI_VDF_STATUS_DESTROY,
    E_MI_VDF_STATUS_CREATED,
    E_MI_VDF_STATUS_START,
    E_MI_VDF_STATUS_STOP,
    E_MI_VDF_STATUS_MAX,
} MI_VDF_ChnStauts_e;

typedef struct MI_VDF_ChnInfo_s
{
    MI_VDF_ChnStauts_e eStatus;
    void *phandle;
    MI_U8 u8FrameCnt;
    MI_U8 u8FrameInterval;
    MI_U32 u32YImageSize;
    MI_U32 u32InGetCnt;
    MI_U32 u32InGetFailCnt;
    MI_U32 u32InDropCnt;
    MI_U32 u32InDoneCnt;
    MI_U32 u32InGetLastCnt;
    MI_FLOAT u32InFps;
    MI_U32 u32OutGetCnt;
    MI_U32 u32OutGetFailCnt;
    MI_U32 u32OutDropCnt;
    MI_U32 u32OutDoneCnt;
    MI_U32 u32OutGetLastCnt;
    MI_FLOAT u32OutFps;
    MI_U32 u32RstGetCnt;
    MI_U32 u32RstGetFailCnt;
    MI_U32 u32RstDropCnt;
    MI_U32 u32RstPutCnt;
    MI_VDF_Queue_t stImageQ;
    MI_VDF_ChnAttr_t stAttr;
} MI_VDF_ChnInfo_t;

typedef struct MI_VDF_SrcMgr_s
{
    MI_BOOL bInited;
    MI_BOOL bEnable[3];
    MI_BOOL bVdfGetYuvImageTaskExit;
    MI_BOOL bVdfClacRstTaskExit[3];
    MI_U32 u32MdVersion;
    MI_U32 u32OdVersion;
    MI_U32 u32VgVersion;
    MI_BOOL bHasImg[3];
    MI_VDF_ChnInfo_t stChnInfo[8];
    CamOsMutex_t mutexVDFChn[8];
    CamOsCondition_t condVDFAccessImg;
    MI_S8 version[64];
} MI_VDF_SrcMgr_t;

typedef struct MI_VDEC_DbgSemInfo_s
{
    const char *semfunc;
    MI_U32 u32semLine;
    MI_U32 u32GetCnt;
} MI_VDF_DbgSemInfo_t;

typedef struct MI_VDF_ProcDebug_s
{
    MI_U32 u32DebugLevel;
    MI_BOOL bEnCheckPoint;
    MI_BOOL bEnSelfChecking;
    MI_BOOL bEnLibsDebug;
    MI_VDF_DbgSemInfo_t stDevRdSemInfo;
    MI_VDF_DbgSemInfo_t stDevWrSemInfo;
    MI_VDF_DbgSemInfo_t stChnSemInfo[8];
    MI_U32 u32DumpImageNum[8];
    MI_S8 DumpImagePath[128];
    MI_U32 u32ChkPoint[5];
    MI_U32 u32RunCnt[5];
} MI_VDF_ProcDebug_t;

MI_HANDLE _hVDFDev;
CamOsRwsem_t g_mutexMoudleVDF;
MI_SHADOW_RegisterDevParams_t _stVDFRegDevInfo;
MI_VDF_SrcMgr_t g_stVdfSrcMgr;
MI_VDF_ProcDebug_t g_stVdfProcDebug;
static CamOsThread pthreadVdfGetYuvImage;
static CamOsThread pthreadVdfCalcRst[3];

static MI_U32 _MI_VDF_GetTimeInMs(void)
{
    CamOsTimespec_t t1;

    CamOsGetMonotonicTime((CamOsTimespec_t *)&t1.nSec);
    MI_U32 T = ((t1.nSec * 1000000) + (t1.nNanoSec / 1000)) / 1000;
    return T;
}

static MI_S32 _MI_VDF_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    return MI_SHADOW_GetInputPortBuf(hShadow, u32ChnId, u32PortId, pstBufInfo, phBufHandle);
}

static MI_S32 _MI_VDF_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    return MI_SHADOW_GetOutputPortBuf(hShadow, u32ChnId, u32PortId, pstBufConfig, pbBlockedByRateCtrl, pstBufInfo, phBufHandle);
}

static MI_S32 _MI_VDF_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    return MI_SHADOW_FinishBuf(hShadow, hBufHandle);
}

static MI_S32 _MI_VDF_FinishInputBuf_AndFree_ImageStl(MI_HANDLE hShadow, MI_VDF_IMG_STL_t **ppstImageSTL)
{
    MI_S32 ret;
    MI_VDF_IMG_STL_t *pstImageSTL = *ppstImageSTL;

    MI_ASSERT_FAIL("vdf_api.c", 501, pstImageSTL && pstImageSTL->hInputBufHandle);
    ret = _MI_VDF_FinishBuf(_hVDFDev, pstImageSTL->hInputBufHandle);
    free(pstImageSTL);
    *ppstImageSTL = NULL;
    return ret;
}

static MI_S32 _MI_VDF_ChnOutputPortGetBuf(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *bufHandle)
{
    MI_SYS_ChnPort_t stChnPort;

    stChnPort.eModId = E_MI_MODULE_ID_VDF;
    stChnPort.u32DevId = 0;
    stChnPort.u32ChnId = u32ChnId;
    stChnPort.u32PortId = 0;
    return MI_SYS_ChnOutputPortGetBuf(&stChnPort, pstBufInfo, bufHandle);
}

static MI_S32 _MI_VDF_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE hBufHandle)
{
    return MI_SYS_ChnOutputPortPutBuf(hBufHandle);
}

static void _MI_VDF_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MDMB_MODE_e mb_size, MI_SYS_FrameBufExtraConfig_t *pstBufExConf)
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
    }
    stBufExtraConf.bClearPadding = 0;
    MI_SHADOW_SetInputPortBufExtConf(hShadow, u32ChnId, u32PortId, &stBufExtraConf);
    if (pstBufExConf != NULL)
    {
        memcpy(pstBufExConf, &stBufExtraConf, sizeof(MI_SYS_FrameBufExtraConfig_t));
    }
}

static MI_S32 _MI_VDF_DebugDumpYuvImage(MI_U8 chnId, const MI_MD_IMG_t *pImage, MI_U32 size, MI_U32 seqNum)
{
    MI_S32 ret = MI_SUCCESS;
    MI_S8 filename[256] = {0};
    int wLen;
    int totalWLen;
    FILE *fp;

    VDF_ENTRY(589, "In\n");
    VDF_INFO(590, "chnId[%d]:size=%d pImage->pu8VirAddr=%p pImage->pu32PhyAddr=%p\n", chnId, size, pImage->pu8VirAddr, pImage->pu32PhyAddr);
    sprintf(filename, "/%s/vdf[%d]_image[%d]_%d.yuv", g_stVdfProcDebug.DumpImagePath, chnId, seqNum, _MI_VDF_GetTimeInMs());
    fp = fopen(filename, "w+");
    if (fp == NULL)
    {
        VDF_ERR(598, "open file :%s\n", filename);
        return 31;
    }
    for (totalWLen = 0; size > totalWLen; totalWLen += wLen)
    {
        wLen = fwrite(pImage->pu8VirAddr, 1, size, fp);
    }
    VDF_INFO(608, "write size:%d\n", totalWLen);
    fclose(fp);
    return ret;
}

static MI_S32 _MI_VDF_SelfChecking(char *strBuf)
{
    MI_U32 u32ChnId = 0;
    MI_U16 height;
    MI_U16 stride;
    MI_BOOL bEnable;
    MI_BOOL bChnEnable;
    MDMB_MODE_e mb_size;
    MI_U32 u32RunCntBak;
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_U32 wLen = 0;
    MI_U32 total = 0;
    MI_U32 i;

    MI_ASSERT_FAIL("vdf_api.c", 625, strBuf);
    VDF_ENTRY(626, "In\n");
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY)
        {
            switch (pstChnInfo->stAttr.enWorkMode)
            {
                case E_MI_VDF_WORK_MODE_MD:
                    stride = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.stride;
                    height = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.height;
                    mb_size = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.mb_size;
                    bEnable = g_stVdfSrcMgr.bEnable[0];
                    bChnEnable = pstChnInfo->stAttr.stMdAttr.u8Enable;
                    break;
                case E_MI_VDF_WORK_MODE_OD:
                    stride = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgStride;
                    height = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgH;
                    mb_size = MDMB_MODE_BUTT;
                    bEnable = g_stVdfSrcMgr.bEnable[1];
                    bChnEnable = pstChnInfo->stAttr.stOdAttr.u8Enable;
                    break;
                case E_MI_VDF_WORK_MODE_VG:
                    stride = pstChnInfo->stAttr.stVgAttr.stride;
                    height = pstChnInfo->stAttr.stVgAttr.height;
                    mb_size = MDMB_MODE_BUTT;
                    bEnable = g_stVdfSrcMgr.bEnable[2];
                    bChnEnable = pstChnInfo->stAttr.stVgAttr.u8Enable;
                    break;
                default:
                    __assert_fail("0", "vdf_api.c", 659, __FUNCTION__);
            }
            wLen = sprintf(&strBuf[total], "\033[0;36mInfo:[==u32ChnId:%d==]\n\033[0m", u32ChnId);
            total = (wLen + total) % 12288;
            if (pstChnInfo->u32YImageSize == (stride * height))
            {
                wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check YImageSize ok.(%d == %d * %d)\n\033[0m", pstChnInfo->u32YImageSize, stride, height);
            }
            else
            {
                wLen = sprintf(&strBuf[total], "\033[0;31mError:check YImageSize fail.(%d != %d * %d)\n\033[0m", pstChnInfo->u32YImageSize, stride, height);
            }
            total = (wLen + total) % 12288;
            _MI_VDF_SetInputPortBufExtConf(_hVDFDev, u32ChnId, 0, mb_size, &stBufExtraConf);
            if (((MI_U16)(stride % stBufExtraConf.u16BufHAlignment)) == 0 && stride >= height)
            {
                wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check stride and alignment ok.(%d [mod] %d == 0)\n\033[0m", stride, stBufExtraConf.u16BufHAlignment);
            }
            else
            {
                wLen = sprintf(&strBuf[total], "\033[0;31mError:check stride and alignment fail.(%d [mod] %d != 0)\n\033[0m", stride, stBufExtraConf.u16BufHAlignment);
            }
            total = (wLen + total) % 12288;
            if (bChnEnable == 0 || pstChnInfo->eStatus != E_MI_VDF_STATUS_START)
            {
                if (bChnEnable != 0) goto out;
                if (pstChnInfo->eStatus != E_MI_VDF_STATUS_STOP) goto out;
            }
            wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check Chn bEnable and eStatus match ok.(%d %d)\n\033[0m", bChnEnable, pstChnInfo->eStatus);
            goto out2;
out:
            wLen = sprintf(&strBuf[total], "\033[0;31mError:check Chn bEnable and eStatus match fail.(%d %d)\n\033[0m", bChnEnable, pstChnInfo->eStatus);
out2:
            total = (wLen + total) % 12288;
            if (bChnEnable != bEnable)
            {
                wLen = sprintf(&strBuf[total], "\033[1;33mWarn:check Chn bEnable and WorkMode bEnable match fail.(%d %d)\n\033[0m", bChnEnable, bEnable);
                total = (wLen + total) % 12288;
            }
            if (pstChnInfo->eStatus == E_MI_VDF_STATUS_START)
            {
                if (pstChnInfo->u32InFps >= pstChnInfo->u32OutFps)
                {
                    if ((pstChnInfo->u32InFps - pstChnInfo->u32OutFps) < (2.000000e+00f))
                    {
                        wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check Fps match ok.(%f %f)\n\033[0m", (double)pstChnInfo->u32InFps, (double)pstChnInfo->u32OutFps);
                    }
                    else
                    {
                        for (i = 0; i <= 2; i++)
                        {
                            if (g_stVdfSrcMgr.bEnable[i] != 0)
                            {
                                break;
                            }
                        }
                        if (i == 3)
                        {
                            wLen = sprintf(&strBuf[total], "\033[1;33mWarn:all WorkMode Task Stop, only get YImage.(%f %f)\n\033[0m", (double)pstChnInfo->u32InFps, (double)pstChnInfo->u32OutFps);
                        }
                        else
                        {
                            wLen = sprintf(&strBuf[total], "\033[0;31mError:check Fps match fail, InFps is mach bigger than OutFps.(%f %f)\n\033[0m", (double)pstChnInfo->u32InFps, (double)pstChnInfo->u32OutFps);
                        }
                    }
                    total = (wLen + total) % 12288;
                }
                else
                {
                    if ((pstChnInfo->u32OutFps - pstChnInfo->u32InFps) < (2.000000e+00f))
                    {
                        wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check Fps match ok.(%f %f)\n\033[0m", (double)pstChnInfo->u32InFps, (double)pstChnInfo->u32OutFps);
                    }
                    else
                    {
                        wLen = sprintf(&strBuf[total], "\033[0;31mError:check Fps match fail, OutFps is mach bigger than InFps.(%f %f)\n\033[0m", (double)pstChnInfo->u32InFps, (double)pstChnInfo->u32OutFps);
                    }
                    total = (wLen + total) % 12288;
                }
            }
            goto out3;
        }
out3:;
    }
    wLen = sprintf(&strBuf[total], "\033[0;36mInfo:[==Others Check==]\n\033[0m");
    total = (wLen + total) % 12288;
    for (i = 0; i <= 2; i++)
    {
        u32RunCntBak = g_stVdfProcDebug.u32RunCnt[i];
        CamOsMsSleep(100);
        if (g_stVdfSrcMgr.bEnable[i] != 0)
        {
            if (u32RunCntBak != g_stVdfProcDebug.u32RunCnt[i])
            {
                wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check Thread[%d] Run status ok.(%d != %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
            else
            {
                wLen = sprintf(&strBuf[total], "\033[0;31mError:check Thread[%d] Run status fail, maybe block!!!(%d == %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
            total = (wLen + total) % 12288;
        }
        else
        {
            if (u32RunCntBak == g_stVdfProcDebug.u32RunCnt[i])
            {
                wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check Thread[%d] Stop status ok.(%d == %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
            else
            {
                wLen = sprintf(&strBuf[total], "\033[0;31mError:check Thread[%d] Stop status fail, maybe block!!!(%d != %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
            }
            total = (wLen + total) % 12288;
        }
    }
    u32RunCntBak = g_stVdfProcDebug.u32RunCnt[3];
    CamOsMsSleep(100);
    if (u32RunCntBak != g_stVdfProcDebug.u32RunCnt[3])
    {
        wLen = sprintf(&strBuf[total], "\033[0;32mInfo:check Thread[%d] Run status ok.(%d != %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
    }
    else
    {
        wLen = sprintf(&strBuf[total], "\033[0;31mError:check Thread[%d] Run status fail, maybe block!!!(%d == %d)\n\033[0m", i, g_stVdfProcDebug.u32RunCnt[i], u32RunCntBak);
    }
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\033[0m\n\033[0m");
    total = (wLen + total) % 12288;
    VDF_ENTRY(820, "Exit\n");
    return total;
}

MI_S32 _MI_VDF_OnDumpVdfAllAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId = 0;
    char *strBuf;
    MI_U32 wLen = 0;
    MI_U32 total = 0;
    MI_U32 i;
    MI_VDF_ChnInfo_t *pstChnInfo;

    VDF_DBG(831, "u32DevId=%u\n", u32DevId);
    MI_ASSERT_FAIL("vdf_api.c", 832, pUsrData);
    strBuf = pUsrData;
    memset(strBuf, 0, 12288);
    wLen = sprintf(&strBuf[total], "\n------------------------------- ** Dump all private info for VDF ** ---------------------------------\n");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "%14s%25s\n", "VDF Verison:", g_stVdfSrcMgr.version);
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n------------------------------- Dump DEV info for VDF ---------------------------------------\n");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "bInited", "MDEnable", "ODEnable", "VGEnable", "YuvTaskExit", "MDTaskExit", "ODTaskExit", "VGTaskExit", "DbgLevel");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "%10d%15d%15d%15d%15d%15d%15d%15d%15d\n", g_stVdfSrcMgr.bInited, g_stVdfSrcMgr.bEnable[0], g_stVdfSrcMgr.bEnable[1], g_stVdfSrcMgr.bEnable[2], g_stVdfSrcMgr.bVdfGetYuvImageTaskExit, g_stVdfSrcMgr.bVdfClacRstTaskExit[0], g_stVdfSrcMgr.bVdfClacRstTaskExit[1], g_stVdfSrcMgr.bVdfClacRstTaskExit[2], g_stVdfProcDebug.u32DebugLevel);
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n--------------------- CHN common info for VDF only dump created chn -------------------------\n");
    total = (wLen + total) % 12288;
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY)
        {
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s\n", "ChnId", "eStatus", "phandle", "FrameCnt", "FrameInv", "YImgSize", "ImageQCnt");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10d%15d%15p%15d%15d%15d%15d\n", u32ChnId, pstChnInfo->eStatus, pstChnInfo->phandle, pstChnInfo->u8FrameCnt, pstChnInfo->u8FrameInterval, pstChnInfo->u32YImageSize, pstChnInfo->stImageQ.queue_buf_count);
            total = (wLen + total) % 12288;
        }
    }
    wLen = sprintf(&strBuf[total], "\n--------------------- Input Port info for VDF only dump created chn -------------------------\n");
    total = (wLen + total) % 12288;
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY)
        {
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s\n", "ChnId", "InGetCnt", "InGetFailCnt", "InDropCnt", "InDoneCnt", "InFps");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10d%15d%15d%15d%15d%15.2f\n", u32ChnId, pstChnInfo->u32InGetCnt, pstChnInfo->u32InGetFailCnt, pstChnInfo->u32InDropCnt, pstChnInfo->u32InDoneCnt, (double)pstChnInfo->u32InFps);
            total = (wLen + total) % 12288;
        }
    }
    wLen = sprintf(&strBuf[total], "\n--------------------- Output Port info for VDF only dump created chn ------------------------\n");
    total = (wLen + total) % 12288;
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY)
        {
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "ChnId", "OutGetCnt", "OutGetFailCnt", "OutDropCnt", "OutDoneCnt", "RstGetCnt", "RstGetFailCnt", "RstDropCnt", "RstPutCnt", "OutFps");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10d%15d%15d%15d%15d%15d%15d%15d%15d%15.2f\n", u32ChnId, pstChnInfo->u32OutGetCnt, pstChnInfo->u32OutGetFailCnt, pstChnInfo->u32OutDropCnt, pstChnInfo->u32OutDoneCnt, pstChnInfo->u32RstGetCnt, pstChnInfo->u32RstGetFailCnt, pstChnInfo->u32RstDropCnt, pstChnInfo->u32RstPutCnt, (double)pstChnInfo->u32OutFps);
            total = (wLen + total) % 12288;
        }
    }
    wLen = sprintf(&strBuf[total], "\n------------- MD Attr info for VDF only dump created chn [Ver:%10d] -------------------\n", g_stVdfSrcMgr.u32MdVersion);
    total = (wLen + total) % 12288;
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY && pstChnInfo->stAttr.enWorkMode == E_MI_VDF_WORK_MODE_MD)
        {
            wLen = sprintf(&strBuf[total], "[====chn:%d====]\n", u32ChnId);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "[c_param]:", "Enable", "MdBufCnt", "VDFIntvl", "RstBufSize", "SubRstObjLen", "SubRstSadLen", "SubRstStsLen", "ccl_InitArea", "ccl_Step");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d%15d%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stMdAttr.u8Enable, pstChnInfo->stAttr.stMdAttr.u8MdBufCnt, pstChnInfo->stAttr.stMdAttr.u8VDFIntvl, pstChnInfo->stAttr.stMdAttr.u16RstBufSize, pstChnInfo->stAttr.stMdAttr.stSubResultSize.u32RstObjLen, pstChnInfo->stAttr.stMdAttr.stSubResultSize.u32RstSadLen, pstChnInfo->stAttr.stMdAttr.stSubResultSize.u32RstStatusLen, pstChnInfo->stAttr.stMdAttr.ccl_ctrl.u16InitAreaThr, pstChnInfo->stAttr.stMdAttr.ccl_ctrl.u16Step);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "[s_param]:", "width", "height", "stride", "color", "mb_size", "sad_out_ctrl", "roi_md_num", "md_alg_mode");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.width, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.height, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.stride, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.color, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.mb_size, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.sad_out_ctrl, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%25s", "roi_md_num");
            total = (wLen + total) % 12288;
            for (i = 0; i < pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num; i++)
            {
                wLen = sprintf(&strBuf[total], "      (pnt[%d].x      pnt[%d].y)", i, i);
                total = (wLen + total) % 12288;
            }
            wLen = sprintf(&strBuf[total], "\n%25d", pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num);
            total = (wLen + total) % 12288;
            for (i = 0; i < pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.num; i++)
            {
                wLen = sprintf(&strBuf[total], "%15d%15d", pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[i].x, pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.roi_md.pnt[i].y);
                total = (wLen + total) % 12288;
            }
            wLen = sprintf(&strBuf[total], "\n%10s%15s%15s%15s%15s\n", "[d_param]:", "sensitivity", "learn_rate", "md_thr", "obj_num_max");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.sensitivity, pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.learn_rate, pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.md_thr, pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max);
            total = (wLen + total) % 12288;
        }
    }
    wLen = sprintf(&strBuf[total], "\n------------- OD Attr info for VDF only dump created chn [Ver:%10d] -------------------\n", g_stVdfSrcMgr.u32OdVersion);
    total = (wLen + total) % 12288;
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY && pstChnInfo->stAttr.enWorkMode == E_MI_VDF_WORK_MODE_OD)
        {
            wLen = sprintf(&strBuf[total], "[====chn:%d====]\n", u32ChnId);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s\n", "[c_param]:", "Enable", "OdBufCnt", "VDFIntvl", "RstBufSize");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stOdAttr.u8Enable, pstChnInfo->stAttr.stOdAttr.u8OdBufCnt, pstChnInfo->stAttr.stOdAttr.u8VDFIntvl, pstChnInfo->stAttr.stOdAttr.u16RstBufSize);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "[s_param]:", "inImgW", "inImgH", "inImgStride", "nClrType", "alpha", "div", "roi_od_num", "M", "MotionSensit");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d%15d%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgW, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgH, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgStride, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.nClrType, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.alpha, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.div, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num, (MI_U8)pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.M, (MI_U8)pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.MotionSensitivity);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%25s", "roi_od_num");
            total = (wLen + total) % 12288;
            for (i = 0; i < pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num; i++)
            {
                wLen = sprintf(&strBuf[total], "      (pnt[%d].x      pnt[%d].y)", i, i);
                total = (wLen + total) % 12288;
            }
            wLen = sprintf(&strBuf[total], "\n%25d", pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num);
            total = (wLen + total) % 12288;
            for (i = 0; i < pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.num; i++)
            {
                wLen = sprintf(&strBuf[total], "%15d%15d", pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.pnt[i].x, pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.roi_od.pnt[i].y);
                total = (wLen + total) % 12288;
            }
            wLen = sprintf(&strBuf[total], "\n%10s%15s%15s%15s\n", "[d_param]:", "thd_tamper", "tamper_blk_thd", "min_duration");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d\n", " ", pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn.thd_tamper, pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn.tamper_blk_thd, pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn.min_duration);
            total = (wLen + total) % 12288;
        }
    }
    wLen = sprintf(&strBuf[total], "\n------------- VG Attr info for VDF only dump created chn [Ver:%10d] -------------------\n", g_stVdfSrcMgr.u32VgVersion);
    total = (wLen + total) % 12288;
    for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY && pstChnInfo->stAttr.enWorkMode == E_MI_VDF_WORK_MODE_VG)
        {
            wLen = sprintf(&strBuf[total], "[====chn:%d====]\n", u32ChnId);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s\n", "[c_param]:", "Enable", "VgBufCnt", "VDFIntvl", "RstBufSize");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d\n", " ", pstChnInfo->stAttr.stVgAttr.u8Enable, pstChnInfo->stAttr.stVgAttr.u8VgBufCnt, pstChnInfo->stAttr.stVgAttr.u8VDFIntvl, pstChnInfo->stAttr.stVgAttr.u16RstBufSize);
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s%15s%15s\n", "[s_param]:", "width", "height", "stride", "obj_size_thd", "indoor", "func_state", "line_number");
            total = (wLen + total) % 12288;
            wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15f%15d%15d%15d\n", " ", pstChnInfo->stAttr.stVgAttr.width, pstChnInfo->stAttr.stVgAttr.height, pstChnInfo->stAttr.stVgAttr.stride, (double)pstChnInfo->stAttr.stVgAttr.object_size_thd, pstChnInfo->stAttr.stVgAttr.indoor, pstChnInfo->stAttr.stVgAttr.function_state, pstChnInfo->stAttr.stVgAttr.line_number);
            total = (wLen + total) % 12288;
            if (pstChnInfo->stAttr.stVgAttr.function_state == 2)
            {
                wLen = sprintf(&strBuf[total], "%25s", "line_number");
                total = (wLen + total) % 12288;
                for (i = 0; i < pstChnInfo->stAttr.stVgAttr.line_number; i++)
                {
                    wLen = sprintf(&strBuf[total], "        (p[%d].x         p[%d].y        pd[%d].x       pd[%d].y)", i, i, i, i);
                    total = (wLen + total) % 12288;
                }
                wLen = sprintf(&strBuf[total], "\n%25d", pstChnInfo->stAttr.stVgAttr.line_number);
                total = (wLen + total) % 12288;
                for (i = 0; i < pstChnInfo->stAttr.stVgAttr.line_number; i++)
                {
                    wLen = sprintf(&strBuf[total], "      %4d,%4d      %4d,%4d      %4d,%4d      %4d,%4d", pstChnInfo->stAttr.stVgAttr.line[i].px.x, pstChnInfo->stAttr.stVgAttr.line[i].px.y, pstChnInfo->stAttr.stVgAttr.line[i].py.x, pstChnInfo->stAttr.stVgAttr.line[i].py.y, pstChnInfo->stAttr.stVgAttr.line[i].pdx.x, pstChnInfo->stAttr.stVgAttr.line[i].pdx.y, pstChnInfo->stAttr.stVgAttr.line[i].pdy.x, pstChnInfo->stAttr.stVgAttr.line[i].pdy.y);
                    total = (wLen + total) % 12288;
                }
                wLen = sprintf(&strBuf[total], "\n");
                total = (wLen + total) % 12288;
            }
            else
            {
                wLen = sprintf(&strBuf[total], "%25s", "region_dir");
                total = (wLen + total) % 12288;
                for (i = 0; i <= 3; i++)
                {
                    wLen = sprintf(&strBuf[total], "      (pnt[%d].x      pnt[%d].y)", i, i);
                    total = (wLen + total) % 12288;
                }
                wLen = sprintf(&strBuf[total], "\n%25d", pstChnInfo->stAttr.stVgAttr.vg_region.region_dir);
                total = (wLen + total) % 12288;
                wLen = sprintf(&strBuf[total], "%15d%15d%15d%15d%15d%15d%15d%15d\n", pstChnInfo->stAttr.stVgAttr.vg_region.p_one.x, pstChnInfo->stAttr.stVgAttr.vg_region.p_one.y, pstChnInfo->stAttr.stVgAttr.vg_region.p_two.x, pstChnInfo->stAttr.stVgAttr.vg_region.p_two.y, pstChnInfo->stAttr.stVgAttr.vg_region.p_three.x, pstChnInfo->stAttr.stVgAttr.vg_region.p_three.y, pstChnInfo->stAttr.stVgAttr.vg_region.p_four.x, pstChnInfo->stAttr.stVgAttr.vg_region.p_four.y);
                total = (wLen + total) % 12288;
            }
        }
    }
    if (g_stVdfProcDebug.bEnCheckPoint != 0)
    {
        wLen = sprintf(&strBuf[total], "\n----------------- CheckPoint Debug info for VDF only dump created chn -----------------------\n");
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s\n", "[en_dbg]:", "DebugLevel", "EnCheckPoint", "EnSelfCheck", "EnLibsDebug");
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d\n", "", g_stVdfProcDebug.u32DebugLevel, g_stVdfProcDebug.bEnCheckPoint, g_stVdfProcDebug.bEnSelfChecking, g_stVdfProcDebug.bEnLibsDebug);
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s%15s\n", "[ck_pnt]:", "MDTaskChk", "ODTaskChk", "VGTaskChk", "YUVTaskChk", "FuncChk");
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d%15d\n", "", g_stVdfProcDebug.u32ChkPoint[0], g_stVdfProcDebug.u32ChkPoint[1], g_stVdfProcDebug.u32ChkPoint[2], g_stVdfProcDebug.u32ChkPoint[3], g_stVdfProcDebug.u32ChkPoint[4]);
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s\n", "[run_cnt]:", "MdTaskRun", "OdTaskRun", "VgTaskRun", "YuvTaskRun");
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d\n", "", g_stVdfProcDebug.u32RunCnt[0], g_stVdfProcDebug.u32RunCnt[1], g_stVdfProcDebug.u32RunCnt[2], g_stVdfProcDebug.u32RunCnt[3]);
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15s%15s%30s\n", "[dev_sem]:", "rdSemLine", "rdSemGetCnt", "rdSemfunc");
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15d%15d%30s\n", "", g_stVdfProcDebug.stDevRdSemInfo.u32semLine, g_stVdfProcDebug.stDevRdSemInfo.u32GetCnt, g_stVdfProcDebug.stDevRdSemInfo.semfunc);
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15s%15s%30s\n", "", "wrSemLine", "wrSemGetCnt", "wrSemfunc");
        total = (wLen + total) % 12288;
        wLen = sprintf(&strBuf[total], "%10s%15d%15d%30s\n", "", g_stVdfProcDebug.stDevWrSemInfo.u32semLine, g_stVdfProcDebug.stDevWrSemInfo.u32GetCnt, g_stVdfProcDebug.stDevWrSemInfo.semfunc);
        total = (wLen + total) % 12288;
        for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
        {
            pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
            if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY)
            {
                wLen = sprintf(&strBuf[total], "%10s%15s%15s%30s%15s\n", "[chn_sem]:", "SemLine", "SemGetCnt", "Semfunc", "ChnId");
                total = (wLen + total) % 12288;
                wLen = sprintf(&strBuf[total], "%10s%15d%15d%30s%15d\n", "", g_stVdfProcDebug.stChnSemInfo[u32ChnId].u32semLine, g_stVdfProcDebug.stChnSemInfo[u32ChnId].u32GetCnt, g_stVdfProcDebug.stChnSemInfo[u32ChnId].semfunc, u32ChnId);
                total = (wLen + total) % 12288;
            }
        }
    }
    if (g_stVdfProcDebug.bEnLibsDebug != 0)
    {
        MI_VDF_DebugInfo_t stDebugInfo;
        memset(&stDebugInfo, 0, sizeof(MI_VDF_DebugInfo_t));
        wLen = sprintf(&strBuf[total], "\n------------------- DepLibs Debug info for VDF only dump created chn ------------------------\n");
        total = (wLen + total) % 12288;
        for (u32ChnId = 0; u32ChnId <= 7; u32ChnId++)
        {
            pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
            if (pstChnInfo->eStatus != E_MI_VDF_STATUS_DESTROY)
            {
                MI_VDF_GetDebugInfo(u32ChnId, &stDebugInfo);
                wLen = sprintf(&strBuf[total], "[====chn:%d====]\n", u32ChnId);
                total = (wLen + total) % 12288;
                switch (stDebugInfo.enWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                        wLen = sprintf(&strBuf[total], "\n---------------------------------- MDLibs Debug info ---------------------------------------\n");
                        total = (wLen + total) % 12288;
                        wLen = sprintf(&strBuf[total], "%20s\n", "Libs no support.");
                        total = (wLen + total) % 12288;
                        break;
                    case E_MI_VDF_WORK_MODE_OD:
                        wLen = sprintf(&strBuf[total], "\n---------------------------------- ODLibs Debug info ---------------------------------------\n");
                        total = (wLen + total) % 12288;
                        wLen = sprintf(&strBuf[total], "%20s\n", "Libs no support.");
                        total = (wLen + total) % 12288;
                        break;
                    case E_MI_VDF_WORK_MODE_VG:
                        wLen = sprintf(&strBuf[total], "\n---------------------------------- VGLibs Debug info ---------------------------------------\n");
                        total = (wLen + total) % 12288;
                        wLen = sprintf(&strBuf[total], "%10s%15s%15s%15s%15s\n", "[c_param]:", "Version", "DbgState", "BgState", "DbgObjSize");
                        total = (wLen + total) % 12288;
                        wLen = sprintf(&strBuf[total], "%10s%15d%15d%15d%15d\n", "", stDebugInfo.stVgDebugInfo.version, stDebugInfo.stVgDebugInfo.debug_state, stDebugInfo.stVgDebugInfo.background_state, stDebugInfo.stVgDebugInfo.debug_object_size);
                        total = (wLen + total) % 12288;
                        wLen = sprintf(&strBuf[total], "%25s", "dfp_num");
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "      (dfp[%d].x      dfp[%d].y)", i, i);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25d", 4);
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "%15d%15d", stDebugInfo.stVgDebugInfo.dfp[i].x, stDebugInfo.stVgDebugInfo.dfp[i].x);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25s", "dsp_num");
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "      (dsp[%d].x      dsp[%d].y)", i, i);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25d", 4);
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "%15d%15d", stDebugInfo.stVgDebugInfo.dsp[i].x, stDebugInfo.stVgDebugInfo.dsp[i].x);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25s", "dfdp_num");
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "     (dfdp[%d].x     dfdp[%d].y)", i, i);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25d", 4);
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "%15d%15d", stDebugInfo.stVgDebugInfo.dfdp[i].x, stDebugInfo.stVgDebugInfo.dfdp[i].x);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25s", "dsdp_num");
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "     (dsdp[%d].x     dsdp[%d].y)", i, i);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n%25d", 4);
                        total = (wLen + total) % 12288;
                        for (i = 0; i <= 3; i++)
                        {
                            wLen = sprintf(&strBuf[total], "%15d%15d", stDebugInfo.stVgDebugInfo.dsdp[i].x, stDebugInfo.stVgDebugInfo.dsdp[i].x);
                            total = (wLen + total) % 12288;
                        }
                        wLen = sprintf(&strBuf[total], "\n");
                        total = (wLen + total) % 12288;
                        break;
                    default:
                        VDF_ERR(1448, "get the wrong WorkMode(%d)\n", stDebugInfo.enWorkMode);
                        break;
                }
            }
            continue;
        }
    }
    if (g_stVdfProcDebug.bEnSelfChecking != 0)
    {
        wLen = sprintf(&strBuf[total], "\n---------------- SelfChecking Debug info for VDF only dump created chn ----------------------\n");
        total = (wLen + total) % 12288;
        wLen = _MI_VDF_SelfChecking(&strBuf[total]);
        total = (wLen + total) % 12288;
    }
    return 0;
}

MI_S32 _MI_VDF_OnDumpDevAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG(1471, "u32DevId=%u\n", u32DevId);
    return 0;
}

MI_S32 _MI_VDF_OnDumpChannelAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG(1478, "u32DevId=%u\n", u32DevId);
    return 0;
}

MI_S32 _MI_VDF_OnDumpInputPortAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG(1485, "u32DevId=%u\n", u32DevId);
    return 0;
}

MI_S32 _MI_VDF_OnDumpOutPortAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    VDF_DBG(1492, "u32DevId=%u\n", u32DevId);
    return 0;
}

MI_S32 _MI_VDF_OnHelp(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData)
{
    char *strBuf;
    MI_U32 wLen = 0;
    MI_U32 total = 0;

    MI_ASSERT_FAIL("vdf_api.c", 1502, pUsrData);
    strBuf = pUsrData;
    VDF_INFO(1505, "u32DevId=%u\n", u32DevId);
    memset(strBuf, 0, 12288);
    wLen = sprintf(&strBuf[total], "\n--------------------------------- ** _MI_VDF_OnHelp start ** --------------------------------\n");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n", "CMD:   help", "   Sample: echo help > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n", "CMD:   log_level", "   Param1: [0-6] 0-CLOSE 1-FATAL 2-ERROR 3-WARN 4-INFO 5-DEBUG 6-TRACE", "   Sample: echo log_level 5 > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n", "CMD:   sem_check", "   Param1:[0-1] 0-disable 1-enable", "   Sample: echo sem_check 1 > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n%s\n", "CMD:   en_workmode", "   Param1: [md/od/vg]", "   Param2:[0-1] 0-disable 1-enable", "   Sample: echo en_workmode md 1 > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n%s\n", "CMD:   en_chn", "   Param1:[chnId] chnId 0-63", "   Param2:[0-1]  0-disable  1-enable", "   Sample: echo en_chn 0 1 > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n", "CMD:   auto_check", "   Param1:[0-1]  0-disable  1-enable", "   Sample: echo auto_check 1 > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n", "CMD:   dump_all", "   Param1:[0-1]  0-disable  1-enable", "   Sample: echo dump_all 1 > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n%s\n%s\n%s\n%s\n%s\n", "CMD:   dump_image", "   Param1:[chnId] chnId 0-63", "   Param2:[dumpNum]  0-xxxx", "   Param3:[dumpPath] yourPath", "   Sample: echo dump_image 0 10 /mnt > /proc/mi_modules/mi_shadow/mi_vdf0");
    total = (wLen + total) % 12288;
    wLen = sprintf(&strBuf[total], "\n---------------------------------- ** _MI_VDF_OnHelp end ** ---------------------------------\n");
    total = (wLen + total) % 12288;
    return 0;
}

MI_S32 _MI_VDF_CmdDebugLevel(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_U32 level;

    VDF_ENTRY(1573, "In\n");
    VDF_DBG(1574, "u32DevId=%u\n", u32DevId);
    if (argc > 1)
    {
        level = strtoul(argv[1], 0, 10);
        if (level <= 5)
        {
            g_stVdfProcDebug.u32DebugLevel = level;
        }
        else
        {
            VDF_WRN(1586, "VDF SetDebugLevel Attr: [0-6]\n");
            ret = 0;
        }
    }
    else
    {
        int i;
        VDF_WRN(1593, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1599, "VDF SetDebugLevel Attr: [0-6]\n");
        ret = 0;
    }
    VDF_ENTRY(1603, "Exit\n");
    return ret;
}

MI_S32 _MI_VDF_CmdCheckPoint(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_BOOL onOff;

    VDF_ENTRY(1612, "In\n");
    VDF_DBG(1613, "u32DevId=%u\n", u32DevId);
    if (argc > 1)
    {
        onOff = strtoul(argv[1], 0, 10);
        if (onOff == 0 || onOff == 1)
        {
            g_stVdfProcDebug.bEnCheckPoint = onOff;
        }
        else
        {
            VDF_WRN(1624, "VDF CheckPoint Attr: [0-1]\n");
            ret = 3;
        }
    }
    else
    {
        int i;
        VDF_WRN(1631, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1637, "VDF CheckPoint Attr: [0-1]\n");
        ret = 3;
    }
    VDF_ENTRY(1641, "Exit\n");
    return ret;
}

MI_S32 _MI_VDF_CmdSelfChecking(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_BOOL onOff;

    VDF_ENTRY(1650, "In\n");
    VDF_DBG(1651, "u32DevId=%u\n", u32DevId);
    if (argc > 1)
    {
        onOff = strtoul(argv[1], 0, 10);
        if (onOff == 0 || onOff == 1)
        {
            g_stVdfProcDebug.bEnSelfChecking = onOff;
        }
        else
        {
            VDF_WRN(1662, "VDF SelfChecking Attr: [0-1]\n");
            ret = 3;
        }
    }
    else
    {
        int i;
        VDF_WRN(1669, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1675, "VDF SelfChecking Attr: [0-1]\n");
        ret = 3;
    }
    VDF_ENTRY(1679, "Exit\n");
    return ret;
}

MI_S32 _MI_VDF_CmdWorkModeEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_BOOL onOff;

    VDF_ENTRY(1688, "In\n");
    VDF_DBG(1689, "u32DevId=%u\n", u32DevId);
    if (argc > 2)
    {
        onOff = strtoul(argv[2], 0, 10);
        if (onOff == 0 || onOff == 1)
        {
            if (memcmp(argv[1], "md", 2) == 0 || memcmp(argv[1], "MD", 2) == 0)
            {
                if (onOff != 0)
                {
                    MI_VDF_Run(E_MI_VDF_WORK_MODE_MD);
                }
                else
                {
                    MI_VDF_Stop(E_MI_VDF_WORK_MODE_MD);
                }
            }
            else if (memcmp(argv[1], "od", 2) == 0 || memcmp(argv[1], "OD", 2) == 0)
            {
                if (onOff != 0)
                {
                    MI_VDF_Run(E_MI_VDF_WORK_MODE_OD);
                }
                else
                {
                    MI_VDF_Stop(E_MI_VDF_WORK_MODE_OD);
                }
            }
            else if (memcmp(argv[1], "vg", 2) == 0 || memcmp(argv[1], "VG", 2) == 0)
            {
                if (onOff != 0)
                {
                    MI_VDF_Run(E_MI_VDF_WORK_MODE_VG);
                }
                else
                {
                    MI_VDF_Stop(E_MI_VDF_WORK_MODE_VG);
                    goto out;
                }
            }
        }
        else
        {
            VDF_WRN(1714, "VDF WorkModeEnable Attr: [0-1]\n");
            ret = 3;
        }
    }
    else
    {
        int i;
        VDF_WRN(1721, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1727, "VDF WorkModeEnable Attr: [md/od/vg] [0-1]\n");
        ret = 3;
        goto out2;
out:;
    }
out2:
    VDF_ENTRY(1731, "Exit\n");
    return ret;
}

MI_S32 _MI_VDF_CmdChnEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_BOOL onOff;
    MI_VDF_CHANNEL chnId;

    VDF_ENTRY(1742, "In\n");
    VDF_DBG(1743, "u32DevId=%u\n", u32DevId);
    if (argc > 2)
    {
        onOff = strtoul(argv[2], 0, 10);
        if (onOff == 0 || onOff == 1)
        {
            chnId = strtoul(argv[1], 0, 10);
            if (chnId <= 7U)
            {
                MI_VDF_EnableSubWindow(chnId, 0, 0, onOff);
            }
        }
        else
        {
            VDF_WRN(1758, "VDF ChnEnable Attr: [chnId] [0-1]\n");
            ret = 3;
        }
    }
    else
    {
        int i;
        VDF_WRN(1765, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1771, "VDF ChnEnable Attr: [chnId] [0-1]\n");
        ret = 3;
    }
    VDF_ENTRY(1775, "In\n");
    return ret;
}

MI_S32 _MI_VDF_CmdDumpAllEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_BOOL onOff;

    VDF_ENTRY(1784, "In\n");
    VDF_DBG(1785, "u32DevId=%u\n", u32DevId);
    if (argc > 1)
    {
        onOff = strtoul(argv[1], 0, 10);
        if (onOff == 0 || onOff == 1)
        {
            g_stVdfProcDebug.bEnLibsDebug = onOff;
            g_stVdfProcDebug.bEnCheckPoint = onOff;
            g_stVdfProcDebug.bEnSelfChecking = onOff;
        }
        else
        {
            VDF_WRN(1798, "VDF DumpAllEnable Attr: [0-1]\n");
            ret = 3;
        }
    }
    else
    {
        int i;
        VDF_WRN(1805, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1811, "VDF DumpAllEnable Attr: [0-1]\n");
        ret = 3;
    }
    VDF_ENTRY(1815, "Exit\n");
    return ret;
}

MI_S32 _MI_VDF_CmdDumpImage(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData)
{
    MI_U32 ret = 0;
    MI_U32 num;
    MI_VDF_CHANNEL chnId;

    VDF_ENTRY(1825, "In\n");
    VDF_DBG(1826, "u32DevId=%u\n", u32DevId);
    if (argc > 3)
    {
        if (argv[3] == NULL)
        {
            memcpy(g_stVdfProcDebug.DumpImagePath, "/mnt", 4);
        }
        else
        {
            memcpy(g_stVdfProcDebug.DumpImagePath, argv[3], strlen(argv[3]));
        }
        num = strtoul(argv[2], 0, 10);
        if (num != 0)
        {
            chnId = strtoul(argv[1], 0, 10);
            if (chnId <= 7U)
            {
                g_stVdfProcDebug.u32DumpImageNum[chnId] = num;
                VDF_DBG(1845, "VDF ChnEnable Attr: [%d] [%d] [%s]\n", chnId, num, argv[3]);
            }
        }
        else
        {
            VDF_WRN(1850, "VDF ChnEnable Attr: [chnId] [dumpNum] [dumpPath]\n");
            ret = 3;
        }
    }
    else
    {
        int i;
        VDF_WRN(1857, "Unsupport command count: %d.commond:", argc);
        for (i = 0; i < argc; i++)
        {
            CamOsPrintf(" %s", argv[i]);
        }
        CamOsPrintf("\n");
        VDF_WRN(1863, "VDF DumpImage Attr: [chnId] [dumpNum] [dumpPath]\n");
        ret = 3;
    }
    VDF_ENTRY(1867, "In\n");
    return ret;
}

static MI_S32 _MI_VDF_SetBufCnt(MI_VDF_CHANNEL VdfChn, MI_VDF_WorkMode_e mode, MI_U8 cnt)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 depth;
    MI_U32 max;

    stChnPort.eModId = E_MI_MODULE_ID_VDF;
    stChnPort.u32DevId = 0;
    stChnPort.u32ChnId = VdfChn;
    stChnPort.u32PortId = 0;
    if (mode == E_MI_VDF_WORK_MODE_OD)
    {
        max = 16;
    }
    max = 8;
    if (max < cnt)
    {
        VDF_WRN(1897, "The input MD Result Buffer Counter(%d) is out of range, set Default %d\n", cnt, max);
    }
    depth = cnt >= max ? max : cnt;
    return MI_SYS_SetChnOutputPortDepth(&stChnPort, depth, depth + 2);
}

static MI_S32 _MI_VDF_CreateChn_MD(MI_VDF_CHANNEL VdfChn, MI_VDF_MdAttr_t *pstMdAttr)
{
    MI_S32 ret = MI_SUCCESS;
    MD_HANDLE phandle = NULL;
    MI_S32 buffer_size;
    MI_S32 col;
    MI_S32 row;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    VDF_ENTRY(1910, "In, Chn=%d\n", VdfChn);
    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_MD, pstMdAttr->u8MdBufCnt);
    _MI_VDF_SetInputPortBufExtConf(_hVDFDev, VdfChn, 0, pstMdAttr->stMdStaticParamsIn.mb_size, &stBufExtraConf);
    if ((pstMdAttr->stMdStaticParamsIn.stride % stBufExtraConf.u16BufHAlignment) != 0)
    {
        VDF_ERR(1913, "stride(%d) not align up (%d), please check attr mb_size and stride!\n", pstMdAttr->stMdStaticParamsIn.stride, stBufExtraConf.u16BufHAlignment);
        __assert_fail("0", "vdf_api.c", 1913, __FUNCTION__);
    }
    phandle = MI_MD_Init((MI_MD_static_param_t *)&pstMdAttr->stMdStaticParamsIn.width, (MI_MD_param_t *)&pstMdAttr->stMdDynamicParamsIn.sensitivity);
    if (phandle == NULL)
    {
        VDF_ERR(1918, "do MD initial error\n");
        ret = 21;
        return ret;
    }
    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = phandle;
    g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval = pstMdAttr->u8VDFIntvl;
    col = pstMdAttr->stMdStaticParamsIn.width >> (pstMdAttr->stMdStaticParamsIn.mb_size + 2);
    row = pstMdAttr->stMdStaticParamsIn.height >> (pstMdAttr->stMdStaticParamsIn.mb_size + 2);
    buffer_size = (col * row) * (2 - pstMdAttr->stMdStaticParamsIn.sad_out_ctrl);
    switch (pstMdAttr->stMdStaticParamsIn.md_alg_mode)
    {
        case MDALG_MODE_FG:
            pstMdAttr->stSubResultSize.u32RstStatusLen = col * row;
            pstMdAttr->stSubResultSize.u32RstSadLen = 0;
            pstMdAttr->stSubResultSize.u32RstObjLen = 3060;
            pstMdAttr->u16RstBufSize = (((MI_U16)pstMdAttr->stSubResultSize.u32RstStatusLen + (MI_U16)pstMdAttr->stSubResultSize.u32RstObjLen)) + 64;
            pstMdAttr->u16RstBufSize = ((pstMdAttr->u16RstBufSize + 3)) & ~ 3;
            break;
        case MDALG_MODE_SAD:
            pstMdAttr->stSubResultSize.u32RstStatusLen = col * row;
            pstMdAttr->stSubResultSize.u32RstSadLen = buffer_size;
            pstMdAttr->stSubResultSize.u32RstObjLen = 3060;
            pstMdAttr->u16RstBufSize = (((((MI_U16)pstMdAttr->stSubResultSize.u32RstStatusLen + (MI_U16)pstMdAttr->stSubResultSize.u32RstSadLen)) + (MI_U16)pstMdAttr->stSubResultSize.u32RstObjLen)) + 76;
            pstMdAttr->u16RstBufSize = ((pstMdAttr->u16RstBufSize + 3)) & ~ 3;
            break;
        default:
            VDF_WRN(1957, "Input the wrong md_alg_mode(%d)\n", pstMdAttr->stMdStaticParamsIn.md_alg_mode);
            ret = 3;
    }
    VDF_ENTRY(1963, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_CreateChn_OD(MI_VDF_CHANNEL VdfChn, MI_VDF_OdAttr_t *pstOdAttr)
{
    MI_S32 ret = MI_SUCCESS;
    OD_HANDLE phandle = NULL;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    VDF_ENTRY(1973, "In, Chn=%d\n", VdfChn);
    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_OD, pstOdAttr->u8OdBufCnt);
    _MI_VDF_SetInputPortBufExtConf(_hVDFDev, VdfChn, 0, MDMB_MODE_BUTT, &stBufExtraConf);
    if ((pstOdAttr->stOdStaticParamsIn.inImgStride % stBufExtraConf.u16BufHAlignment) != 0)
    {
        VDF_ERR(1977, "stride(%d) not align up (%d), please check attr mb_size and stride!\n", pstOdAttr->stOdStaticParamsIn.inImgStride, stBufExtraConf.u16BufHAlignment);
        __assert_fail("0", "vdf_api.c", 1977, __FUNCTION__);
    }
    phandle = MI_OD_Init((MI_OD_static_param_t *)&pstOdAttr->stOdStaticParamsIn.inImgW, (MI_OD_param_t *)&pstOdAttr->stOdDynamicParamsIn.thd_tamper);
    if (phandle == NULL)
    {
        VDF_ERR(1981, "do OD initial error\n");
        ret = 21;
        return ret;
    }
    if (MI_OD_SetAttr(phandle, (MI_OD_param_t *)&pstOdAttr->stOdDynamicParamsIn.thd_tamper) != 0)
    {
        VDF_ERR(1988, "Set OD attribute error\n");
        ret = 21;
        return ret;
    }
    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = phandle;
    g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval = pstOdAttr->u8VDFIntvl;
    pstOdAttr->u16RstBufSize = 32;
    VDF_ENTRY(1997, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_SetAttr_VG(MI_VDF_VgAttr_t *pstVgAttr)
{
    MI_S32 ret = MI_SUCCESS;
    int i;

    if (((MI_U8)(((MI_U8)(pstVgAttr->object_size_thd >= 9.999999974752427e-07f)) ^ 1)) || (MI_U8)(((MI_U8)(pstVgAttr->object_size_thd <= 100.0f)) ^ 1))
    {
        VDF_ERR(2006, "float (%f) is invalid, assert!!!\n", (double)pstVgAttr->object_size_thd);
        __assert_fail("0", "vdf_api.c", 2006, __FUNCTION__);
    }
    if (pstVgAttr->indoor != 0 && pstVgAttr->indoor != 1)
    {
        VDF_ERR(2007, "bool (%d) is invalid, assert!!!\n", pstVgAttr->indoor);
        __assert_fail("0", "vdf_api.c", 2007, __FUNCTION__);
    }
    if (pstVgAttr->function_state > 3)
    {
        VDF_ERR(2008, "emnu (%d) is invalid, assert!!!\n", pstVgAttr->function_state);
        __assert_fail("0", "vdf_api.c", 2008, __FUNCTION__);
    }
    ret = MI_VG_SetObjSizeThd((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, pstVgAttr->object_size_thd);
    MI_ASSERT_FAIL("vdf_api.c", 2012, MI_VG_RET_SUCCESS == ret);
    ret = MI_VG_SetScene((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, pstVgAttr->indoor);
    MI_ASSERT_FAIL("vdf_api.c", 2016, MI_VG_RET_SUCCESS == ret);
    ret = MI_VG_SetFunction((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, pstVgAttr->function_state);
    MI_ASSERT_FAIL("vdf_api.c", 2020, MI_VG_RET_SUCCESS == ret);
    if (pstVgAttr->stVgParamsIn.function_state == 2)
    {
        if (pstVgAttr->line_number == 0 || pstVgAttr->line_number > 4)
        {
            VDF_ERR(2025, "unsigend (%d) is invalid, assert!!!\n", pstVgAttr->line_number);
            __assert_fail("0", "vdf_api.c", 2025, __FUNCTION__);
        }
        ret = MI_VG_SetLineNumber((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, pstVgAttr->line_number);
        MI_ASSERT_FAIL("vdf_api.c", 2027, MI_VG_RET_SUCCESS == ret);
        for (i = 0; i < pstVgAttr->line_number; i++)
        {
            ret = MI_VG_SetLineAndDir((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, (MI_VgLine_t *)&pstVgAttr->line[i].px.x, (MI_U16)((MI_U16)i + 1));
            MI_ASSERT_FAIL("vdf_api.c", 2032, MI_VG_RET_SUCCESS == ret);
        }
        goto out;
    }
    if (pstVgAttr->vg_region.region_dir > 2U)
    {
        VDF_ERR(2037, "emnu (%d) is invalid, assert!!!\n", pstVgAttr->vg_region.region_dir);
        __assert_fail("0", "vdf_api.c", 2037, __FUNCTION__);
    }
    ret = MI_VG_SetRegionAndDir((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, (MI_VgRegion_t *)&pstVgAttr->vg_region.p_one.x);
    MI_ASSERT_FAIL("vdf_api.c", 2040, MI_VG_RET_SUCCESS == ret);
out:
    return ret;
}

static MI_S32 _MI_VDF_CreateChn_VG(MI_VDF_CHANNEL VdfChn, MI_VDF_VgAttr_t *pstVgAttr)
{
    MI_S32 ret = MI_SUCCESS;
    OD_HANDLE phandle = NULL;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    VDF_ENTRY(2052, "In, Chn=%d\n", VdfChn);
    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_VG, pstVgAttr->u8VgBufCnt);
    _MI_VDF_SetInputPortBufExtConf(_hVDFDev, VdfChn, 0, MDMB_MODE_BUTT, &stBufExtraConf);
    if (((MI_U16)(pstVgAttr->stride % stBufExtraConf.u16BufHAlignment)) != 0)
    {
        VDF_ERR(2056, "stride(%d) not align up (%d), please check attr mb_size and stride!\n", pstVgAttr->stride, stBufExtraConf.u16BufHAlignment);
        __assert_fail("0", "vdf_api.c", 2056, __FUNCTION__);
    }
    if (_MI_VDF_SetAttr_VG(pstVgAttr) != 0)
    {
        VDF_ERR(2060, "Set VG attribute error\n");
        ret = 21;
        return ret;
    }
    phandle = MI_VG_Init((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, pstVgAttr->width, pstVgAttr->height);
    if (phandle == NULL)
    {
        VDF_ERR(2067, "do VG initial error\n");
        ret = 21;
        return ret;
    }
    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = phandle;
    g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval = pstVgAttr->u8VDFIntvl;
    pstVgAttr->u16RstBufSize = 340;
    VDF_ENTRY(2076, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 _MI_VDF_GetLibVersion(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VgDebug_t stVgDInfo;

    VDF_ENTRY(2085, "In, Chn=%d\n", VdfChn);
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
            MI_VG_GetDebugInfo(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (MI_VgDebug_t *)&stVgDInfo.background_state);
            *u32VDFVersion = stVgDInfo.version;
            break;
        default:
            VDF_ERR(2106, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
            ret = 3;
    }
    VDF_INFO(2111, "Version:%d\n", *u32VDFVersion);
    VDF_ENTRY(2113, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_Run_MD(MI_VDF_CHANNEL VdfChn, MD_HANDLE handle, const MI_MD_IMG_t *pImage)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(2121, "In, Chn=%d\n", VdfChn);
    VDF_DBG(2122, "[VdfChn=%d] phandle=%p pImage->pu8VirAddr=%p pImage->pu32PhyAddr=%p\n", VdfChn, handle, pImage->pu8VirAddr, pImage->pu32PhyAddr);
    ret = MI_MD_Run(handle, pImage);
    if (ret == -1)
    {
        VDF_ERR(2130, "VdfChn=[%d] Run MD error\n", VdfChn);
        return ret;
    }
    if (ret == MI_SUCCESS)
    {
        VDF_INFO(2140, "VdfChn=[%d] No MD detected!\n", VdfChn);
    }
    VDF_ENTRY(2144, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_SetReslut_MD(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_U32 u32Len, MD_HANDLE handle, MI_VDF_MdAttr_t *pstMdAttr, MI_VDF_IMG_STL_t *pstImgSTL)
{
    MI_S32 ret = MI_SUCCESS;
    const MI_MD_IMG_t *pImage;
    MI_MD_Result_t *pstCurMdResult = NULL;
    MDRST_STATUS_t *pstMdResultStatus = NULL;
    MDSAD_DATA_t *pstMdResultSad = NULL;
    MDOBJ_DATA_t *pstMdResultObj = NULL;
    MI_U32 u32Size;

    VDF_ENTRY(2160, "In, Chn=%d\n", VdfChn);
    MI_ASSERT_FAIL("vdf_api.c", 2161, pstImgSTL && handle && pstMdAttr && pRstBuf);
    MI_ASSERT_FAIL("vdf_api.c", 2162, u32Len == pstMdAttr->u16RstBufSize);
    pImage = (const MI_MD_IMG_t *)&pstImgSTL->image;
    if (pstMdAttr->stMdStaticParamsIn.md_alg_mode <= MDALG_MODE_SAD)
    {
        VDF_DBG(2173, "VdfChn[%d], curPst=%p\n", VdfChn, pRstBuf);
        pstCurMdResult = (MI_MD_Result_t *)pRstBuf;
        pRstBuf = (pRstBuf + 40);
        if (pstMdAttr->stMdStaticParamsIn.md_alg_mode == MDALG_MODE_SAD)
        {
            pstMdResultSad = (MDSAD_DATA_t *)pRstBuf;
            pRstBuf = (pRstBuf + 12);
            pstMdResultSad->paddr = pRstBuf;
            pRstBuf = &pRstBuf[pstMdAttr->stSubResultSize.u32RstSadLen];
            VDF_DBG(2188, "[VDF-MD][VdfChn=%d] pstMdResultSad=%p pstMdSadData->paddr=%p MdSadBufferSize=0x%x\n", VdfChn, pstMdResultSad, pstMdResultSad->paddr, pstMdAttr->u16RstBufSize);
            ret = MI_MD_ComputeImageSAD(handle, pImage, pstMdResultSad);
            if (ret != MI_SUCCESS)
            {
                VDF_ERR(2197, "Get MD SAD error(0x%x)!\n", ret);
                ret = 31;
                return ret;
            }
        }
        else
        {
            pstMdResultSad = NULL;
        }
        pstMdResultObj = (MDOBJ_DATA_t *)pRstBuf;
        pRstBuf = (pRstBuf + 20);
        pstMdResultObj->astRegion = (MDOBJ_t *)pRstBuf;
        pRstBuf = &pRstBuf[pstMdAttr->stSubResultSize.u32RstObjLen];
        ret = MI_MD_CCL(handle, (MDCCL_ctrl_t *)&pstMdAttr->ccl_ctrl.u16InitAreaThr, pstMdResultObj);
        if (ret != MI_SUCCESS)
        {
            VDF_ERR(2218, "call MI_MD_CCL() error(0x%x)!\n", ret);
            ret = 31;
            return ret;
        }
        pstMdResultStatus = (MDRST_STATUS_t *)pRstBuf;
        pRstBuf = (pRstBuf + 4);
        pstMdResultStatus->paddr = pRstBuf;
        pRstBuf = &pRstBuf[pstMdAttr->stSubResultSize.u32RstStatusLen];
        ret = MI_MD_GetMBResult(handle, pstMdResultStatus->paddr, &u32Size);
        MI_ASSERT_FAIL("vdf_api.c", 2232, u32Size <= pstMdAttr->stSubResultSize.u32RstStatusLen);
        if (ret != MI_SUCCESS)
        {
            VDF_ERR(2235, "call MI_MD_GetMBResult() error(0x%x)!\n", ret);
            ret = 31;
            return ret;
        }
    }
    else
    {
        VDF_WRN(2243, "Input the wrong md_alg_mode(%d)\n", pstMdAttr->stMdStaticParamsIn.md_alg_mode);
        ret = 3;
        return ret;
    }
    pstCurMdResult->u8Enable = 1;
    pstCurMdResult->u64Pts = pstImgSTL->u64Pts;
    memcpy(&pstCurMdResult->stSubResultSize, &pstMdAttr->stSubResultSize, sizeof(MI_MD_ResultSize_t));
    pstCurMdResult->pstMdResultObj = pstMdResultObj;
    pstCurMdResult->pstMdResultSad = pstMdResultSad;
    pstCurMdResult->pstMdResultStatus = pstMdResultStatus;
    VDF_DBG(2258, "[VdfChn=%d] image.pu8VirAddr=%p image.pu32PhyAddr=%p\n", VdfChn, pImage->pu8VirAddr, pImage->pu32PhyAddr);
    if (pstCurMdResult->pstMdResultSad != NULL)
    {
        VDF_INFO(2263, "[VDF-MD][VdfChn=%d], MDSadDataAddr=%p\n", VdfChn, pstCurMdResult->pstMdResultSad);
        VDF_DBG(2266, "[VDF-MD][VdfChn=%d] pstMdResultSad=%p pstMdResultSad->paddr=%p pstMdResultSad->stride=%d pstMdResultSad->enOutCtrl=%d\n", VdfChn, pstCurMdResult->pstMdResultSad, pstCurMdResult->pstMdResultSad->paddr, pstCurMdResult->pstMdResultSad->stride, pstCurMdResult->pstMdResultSad->enOutCtrl);
    }
    if (pstCurMdResult->pstMdResultObj != NULL)
    {
        VDF_INFO(2277, "[VDF-MD][VdfChn=%d], MDObjDataAddr=%p\n", VdfChn, pstCurMdResult->pstMdResultObj);
        VDF_INFO(2278, "RegionNum=0x%x indexofmaxobj=0x%x areaofmaxobj=0x%x areaoftotalobj=0x%x astRegion=%p\n", pstCurMdResult->pstMdResultObj->u8RegionNum, pstCurMdResult->pstMdResultObj->indexofmaxobj, pstCurMdResult->pstMdResultObj->areaofmaxobj, pstCurMdResult->pstMdResultObj->areaoftotalobj, pstCurMdResult->pstMdResultObj->astRegion);
    }
    if (pstCurMdResult->pstMdResultStatus != NULL)
    {
        VDF_INFO(2286, "[VDF-MD][VdfChn=%d], MDObjDataAddr=%p\n", VdfChn, pstCurMdResult->pstMdResultStatus);
        VDF_INFO(2287, "MD result status size=%d\n", u32Size);
    }
    VDF_ENTRY(2291, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_Run_OD(MI_VDF_CHANNEL VdfChn, OD_HANDLE handle, const MI_OD_IMG_t *pImage)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(2299, "In, Chn=%d\n", VdfChn);
    VDF_DBG(2300, "[VdfChn=%d] phandle=%p pImage->pu8VirAddr=%p pImage->pu32PhyAddr=%p\n", VdfChn, handle, pImage->pu8VirAddr, pImage->pu32PhyAddr);
    ret = MI_OD_Run(handle, pImage);
    if (ret == -1)
    {
        VDF_ERR(2308, "VdfChn=[%d] Run MD error\n", VdfChn);
        return ret;
    }
    if (ret == MI_SUCCESS)
    {
        VDF_INFO(2315, "VdfChn=[%d] No OD detected!\n", VdfChn);
    }
    VDF_ENTRY(2319, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_SetReslut_OD(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, OD_HANDLE handle, MI_VDF_OdAttr_t *pstOdAttr, MI_VDF_IMG_STL_t *pstImgSTL)
{
    MI_S32 ret = MI_SUCCESS;
    MI_OD_Result_t *pstCurOdResult = NULL;
    int i;
    int j;

    VDF_ENTRY(2330, "In, Chn=%d\n", VdfChn);
    MI_ASSERT_FAIL("vdf_api.c", 2331, pstImgSTL && handle && pstOdAttr && pRstBuf);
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
            VDF_ERR(2354, "VdfChn=0x%x Get the wrong window Divs(%d)\n", VdfChn, pstOdAttr->stOdStaticParamsIn.div);
            ret = 3;
            return ret;
    }
    for (i = 0; i < pstCurOdResult->u8HightDiv; i++)
    {
        for (j = 0; j < pstCurOdResult->u8WideDiv; j++)
        {
            pstCurOdResult->u8RgnAlarm[i][j] = MI_OD_GetWindowResult(handle, (MI_U8)i, (MI_U8)j);
        }
    }
    pstCurOdResult->u8Enable = 1;
    pstCurOdResult->u64Pts = pstImgSTL->u64Pts;
    VDF_INFO(2377, "VdfChn[%d].pstCurOdResult=%p, u64Pts=0x%llx\n", VdfChn, pstCurOdResult, pstCurOdResult->u64Pts);
    VDF_DBG(2381, "[VdfChn=0x%x, hdl=%p] pts=0x%llx DataLen=%d (%d, %d)] Get OD-Rst data:\n", VdfChn, handle, pstCurOdResult->u64Pts, pstCurOdResult->u8DataLen, pstCurOdResult->u8WideDiv, pstCurOdResult->u8HightDiv);
    VDF_DBG(2387, "{(%d %d %d) (%d %d %d) (%d %d %d)}\n", pstCurOdResult->u8RgnAlarm[0][0], pstCurOdResult->u8RgnAlarm[0][1], pstCurOdResult->u8RgnAlarm[0][2], pstCurOdResult->u8RgnAlarm[1][0], pstCurOdResult->u8RgnAlarm[1][1], pstCurOdResult->u8RgnAlarm[1][2], pstCurOdResult->u8RgnAlarm[2][0], pstCurOdResult->u8RgnAlarm[2][1], pstCurOdResult->u8RgnAlarm[2][2]);
    VDF_ENTRY(2394, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_Run_VG(MI_VDF_CHANNEL VdfChn, OD_HANDLE handle, const MI_OD_IMG_t *pImage)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(2402, "In, Chn=%d\n", VdfChn);
    VDF_DBG(2403, "[VdfChn=%d] phandle=%p pImage->pu8VirAddr=%p pImage->pu32PhyAddr=%p\n", VdfChn, handle, pImage->pu8VirAddr, pImage->pu32PhyAddr);
    ret = MI_VG_Run(handle, pImage->pu8VirAddr);
    if (ret != MI_SUCCESS)
    {
        VDF_ERR(2411, "VdfChn=[%d] Run VG error\n", VdfChn);
        return ret;
    }
    VDF_ENTRY(2417, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

static MI_S32 _MI_VDF_SetReslut_VG(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_VG_HANDLE handle, MI_VDF_VgAttr_t *pstVgAttr, MI_VDF_IMG_STL_t *pstImgSTL)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VG_Result_t *pstCurVgResult = NULL;

    VDF_ENTRY(2427, "In, Chn=%d\n", VdfChn);
    MI_ASSERT_FAIL("vdf_api.c", 2428, pstImgSTL && handle && pstVgAttr && pRstBuf);
    pstCurVgResult = (MI_VG_Result_t *)pRstBuf;
    VDF_INFO(2433, "VdfChn[%d].pstCurVgResult=%p\n", VdfChn, pstCurVgResult);
    ret = MI_VG_GetResult(handle, pstCurVgResult);
    if (ret != MI_SUCCESS)
    {
        VDF_ERR(2439, "Get VG alarm error(0x%x)!\n", ret);
        ret = 31;
        return ret;
    }
    VDF_DBG(2445, "[VdfChn=0x%x, hdl=%p] Get VG-Rst data:(%d %d %d %d)\n", VdfChn, handle, pstCurVgResult->alarm[0], pstCurVgResult->alarm[0], pstCurVgResult->alarm[0], pstCurVgResult->alarm[0]);
    VDF_ENTRY(2453, "Exit, Chn=%d\n", VdfChn);
    return 0;
}

void _MI_VDF_addToQueueTail(MI_VDF_IMG_STL_t *pstImageSTL, MI_VDF_Queue_t *pstQueue)
{
    MI_ASSERT_FAIL("vdf_api.c", 2459, pstQueue && pstImageSTL);
    MI_ASSERT_FAIL("vdf_api.c", 2460, CAM_OS_LIST_EMPTY(&pstImageSTL->list));
    CAM_OS_LIST_ADD_TAIL(&pstImageSTL->list, &pstQueue->list);
    pstQueue->queue_buf_count++;
    MI_ASSERT_FAIL("vdf_api.c", 2463, pstQueue->queue_buf_count > 0);
}

void _MI_VDF_addToQueueHead(MI_VDF_IMG_STL_t *pstImageSTL, MI_VDF_Queue_t *pstQueue)
{
    MI_ASSERT_FAIL("vdf_api.c", 2469, pstQueue && pstImageSTL);
    MI_ASSERT_FAIL("vdf_api.c", 2470, CAM_OS_LIST_EMPTY(&pstImageSTL->list));
    CAM_OS_LIST_ADD(&pstImageSTL->list, &pstQueue->list);
    pstQueue->queue_buf_count++;
    MI_ASSERT_FAIL("vdf_api.c", 2474, pstQueue->queue_buf_count > 0);
}

MI_VDF_IMG_STL_t *_MI_VDF_removeFromQueueHead(MI_VDF_Queue_t *pstQueue)
{
    MI_VDF_IMG_STL_t *pstImageSTL;

    MI_ASSERT_FAIL("vdf_api.c", 2481, pstQueue);
    if (CAM_OS_LIST_EMPTY(&pstQueue->list) != 0)
    {
        MI_ASSERT_FAIL("vdf_api.c", 2485, pstQueue->queue_buf_count == 0);
        pstImageSTL = NULL;
    }
    else
    {
        void *__mptr = pstQueue->list.pNext;
        pstImageSTL = __mptr - 20;
        CAM_OS_LIST_DEL(&pstImageSTL->list);
        CAM_OS_INIT_LIST_HEAD(&pstImageSTL->list);
        MI_ASSERT_FAIL("vdf_api.c", 2493, pstQueue->queue_buf_count > 0);
        pstQueue->queue_buf_count -= 1;
    }
    return pstImageSTL;
}

void *vdf_GetYuvImage_task(void *argu)
{
    MI_U32 u32CurTime = 0;
    MI_U32 u32TargetTime = 0;
    MI_U32 u32TimeInterval = 0;
    MI_U32 u32LastTimeInterval = 0;
    MI_BOOL bOneCount = 0;
    MI_BOOL bAllChnNotStarted = 1;
    MI_U8 VdfChn = 0;
    MI_S32 index = 0;
    MI_SYS_BufInfo_t stInputBufInfo;
    MI_SYS_BUF_HANDLE hInputBufHandle;

    VDF_ENTRY(2513, "In\n");
    VDF_INFO(2514, "vdf_GetYuvImage_task+\n");
    u32LastTimeInterval = 1;
    u32TimeInterval = u32LastTimeInterval;
    u32CurTime = _MI_VDF_GetTimeInMs();
    u32TargetTime = u32CurTime + 1000;
    while (1)
    {
        g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2523;
        CamOsRwsemDownRead(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2523);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2526;
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2526, "(WR_UNLOCK)");
            VDF_ERR(2527, "module vdf not inited!\n");
            break;
        }
        if (g_stVdfSrcMgr.bVdfGetYuvImageTaskExit == 1)
        {
            g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2532;
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2532, "(WR_UNLOCK)");
            VDF_DBG(2533, "module vdf bVdfClacMdRstTaskExit:%d!\n", g_stVdfSrcMgr.bVdfGetYuvImageTaskExit);
            break;
        }
        u32CurTime = _MI_VDF_GetTimeInMs();
        if ((int)(u32CurTime - u32TargetTime) >= 0)
        {
            u32TargetTime = (u32TimeInterval * 1000) + u32CurTime;
            bOneCount = 1;
        }
        else
        {
            bOneCount = 0;
        }
        g_stVdfProcDebug.u32ChkPoint[3] = 2547;
        g_stVdfProcDebug.u32RunCnt[3]++;
        for (VdfChn = 0; VdfChn <= 7; VdfChn++)
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2554;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2554);
            if (VDF_STATUS_AND(2556, g_stVdfSrcMgr.stChnInfo[VdfChn], != E_MI_VDF_STATUS_START))
            {
                g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2558;
                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2558, "(UNLOCK)");
            }
            else
            {
                bAllChnNotStarted = 0;
                if (bOneCount != 0)
                {
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32InFps = ((float)(g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt - g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetLastCnt)) / (float)u32LastTimeInterval;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetLastCnt = g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt;
                    u32LastTimeInterval = u32TimeInterval;
                    if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetLastCnt != 0)
                    {
                        u32TimeInterval = 3;
                    }
                }
                memset(&stInputBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
                if (_MI_VDF_GetInputPortBuf(_hVDFDev, VdfChn, 0, &stInputBufInfo, &hInputBufHandle) != 0)
                {
                    g_stVdfProcDebug.u32ChkPoint[3] = 2580;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetFailCnt++;
                    g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2582;
                    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                    VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2582, "(UNLOCK)");
                }
                else
                {
                    MI_VDF_IMG_STL_t *pstImageStl;
                    g_stVdfProcDebug.u32ChkPoint[3] = 2587;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32InGetCnt++;
                    pstImageStl = CamOsMemAlloc(32);
                    MI_ASSERT_FAIL("vdf_api.c", 2591, pstImageStl);
                    CAM_OS_INIT_LIST_HEAD(&pstImageStl->list);
                    pstImageStl->image.pu8VirAddr = stInputBufInfo.stFrameData.pVirAddr[0];
                    MI_ASSERT_FAIL("vdf_api.c", 2594, pstImageStl->image.pu8VirAddr);
                    pstImageStl->image.pu32PhyAddr = (void *)(MI_U32)stInputBufInfo.stFrameData.phyAddr[0];
                    pstImageStl->u64Pts = stInputBufInfo.u64Pts;
                    pstImageStl->hInputBufHandle = hInputBufHandle;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize = stInputBufInfo.stFrameData.u32Stride[0] * stInputBufInfo.stFrameData.u16Height;
                    VDF_DBG(2601, "[VdfChn=%d] image.stFrameData.pVirAddr[0]=%p stFrameData.phyAddr[0]=0x%llx\n", VdfChn, stInputBufInfo.stFrameData.pVirAddr[0], stInputBufInfo.stFrameData.phyAddr[0]);
                    VDF_DBG(2606, "[VdfChn=%d] image.pu8VirAddr=%p image.pu32PhyAddr=%p\n", VdfChn, pstImageStl->image.pu8VirAddr, pstImageStl->image.pu32PhyAddr);
                    if (g_stVdfSrcMgr.bEnable[g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode] == 0)
                    {
                        _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageStl);
                    }
                    else
                    {
                        _MI_VDF_addToQueueTail(pstImageStl, &g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                        for (index = 0; index <= 2; index++)
                        {
                            g_stVdfSrcMgr.bHasImg[index] = 1;
                        }
                        CamOsConditionWakeUpAll(&g_stVdfSrcMgr.condVDFAccessImg);
                    }
                    g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2630;
                    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                    VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2630, "(UNLOCK)");
                }
            }
        }
        g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2632;
        CamOsRwsemUpRead(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2632, "(WR_UNLOCK)");
        if (bAllChnNotStarted != 0)
        {
            CamOsMsSleep(10);
        }
        else
        {
            MI_SHADOW_WaitOnInputTaskAvailable(_hVDFDev, 10);
        }
        g_stVdfProcDebug.u32ChkPoint[3] = 2643;
    }
    VDF_INFO(2646, "vdf_GetYuvImage_task-\n");
    VDF_ENTRY(2647, "Exit\n");
    return NULL;
}

void *vdf_CalcRst_task(void *argu)
{
    MI_S32 s32Ret;
    MI_U32 u32CurTime = 0;
    MI_U32 u32TargetTime = 0;
    MI_U32 u32TimeInterval = 0;
    MI_U32 u32LastTimeInterval = 0;
    MI_BOOL bOneCount = 0;
    MI_U8 VdfChn;
    void *pVirAddr;
    MI_U8 cond = 1;
    MI_U16 u16RstBufSize = 0;
    MI_SYS_BufConf_t stBufCfg;
    MI_SYS_BufInfo_t stBufInfo;
    MI_VDF_WorkMode_e eWorkMode;
    MI_SYS_BUF_HANDLE hBufHandle = 0;
    MI_VDF_IMG_STL_t *pstImageStl;

    VDF_ENTRY(2668, "In\n");
    eWorkMode = (MI_VDF_WorkMode_e)argu;
    if (eWorkMode > E_MI_VDF_WORK_MODE_VG)
    {
        VDF_ERR(2670, "emnu (%d) is invalid, assert!!!\n", eWorkMode);
        __assert_fail("0", "vdf_api.c", 2670, __FUNCTION__);
    }
    u32LastTimeInterval = 1;
    u32TimeInterval = u32LastTimeInterval;
    u32CurTime = _MI_VDF_GetTimeInMs();
    u32TargetTime = u32CurTime + 1000;
    while (1)
    {
        g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2678;
        CamOsRwsemDownRead(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2678);
        g_stVdfSrcMgr.bHasImg[eWorkMode] = 0;
        if (g_stVdfSrcMgr.bInited == 0)
        {
            g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2682;
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2682, "(WR_UNLOCK)");
            VDF_ERR(2683, "module vdf not inited!\n");
            break;
        }
        if (g_stVdfSrcMgr.bVdfClacRstTaskExit[eWorkMode] == 1)
        {
            g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2689;
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2689, "(WR_UNLOCK)");
            VDF_DBG(2690, "module vdf bVdfClacRstTaskExit[%d]:%d!\n", eWorkMode, g_stVdfSrcMgr.bVdfClacRstTaskExit[eWorkMode]);
            break;
        }
        if (g_stVdfSrcMgr.bEnable[eWorkMode] == 0)
        {
            g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2696;
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2696, "(WR_UNLOCK)");
            VDF_DBG(2697, "module vdf bEnable[%d]:%d!\n", eWorkMode, g_stVdfSrcMgr.bEnable[eWorkMode]);
            u32TimeInterval = 1;
            CamOsMsSleep(10);
        }
        else
        {
            u32CurTime = _MI_VDF_GetTimeInMs();
            if ((int)(u32CurTime - u32TargetTime) >= 0)
            {
                u32TargetTime = (u32TimeInterval * 1000) + u32CurTime;
                bOneCount = 1;
            }
            else
            {
                bOneCount = 0;
            }
            g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2713;
            g_stVdfProcDebug.u32RunCnt[eWorkMode]++;
            for (VdfChn = 0; VdfChn <= 7; VdfChn++)
            {
                cond = 1;
                pstImageStl = NULL;
                g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2721;
                CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2721);
                if (eWorkMode != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2724;
                    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                    VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2724, "(UNLOCK)");
                }
                else
                {
                    if (VDF_STATUS_AND(2729, g_stVdfSrcMgr.stChnInfo[VdfChn], != E_MI_VDF_STATUS_START))
                    {
                        cond = 0;
                    }
                    else
                    {
                        if (bOneCount != 0)
                        {
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutFps = ((float)(g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt - g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetLastCnt)) / (float)u32LastTimeInterval;
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetLastCnt = g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt;
                            u32LastTimeInterval = u32TimeInterval;
                            if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetLastCnt != 0)
                            {
                                u32TimeInterval = 3;
                            }
                        }
                        pstImageStl = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                        if (pstImageStl == NULL || pstImageStl->hInputBufHandle == 0 || pstImageStl->image.pu8VirAddr == NULL || pstImageStl->image.pu32PhyAddr == NULL)
                        {
                            cond = 0;
                            VDF_DBG(2753, "g_stVdfSrcMgr.stChnInfo[%d].stImageQ is empty!\n", VdfChn);
                        }
                        else
                        {
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt++;
                            if (g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval == 0 || ((MI_U8)((g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt) % (g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval))) == 0)
                            {
                                g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt = 0;
                                g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2772;
                                if (eWorkMode == E_MI_VDF_WORK_MODE_MD) goto out;
                            }
                            else
                            {
                                cond = 0;
                                VDF_WRN(2767, "u8FrameInterval:%d, u8FrameCnt:%d\n", g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameInterval, g_stVdfSrcMgr.stChnInfo[VdfChn].u8FrameCnt);
                                goto out3;
out:
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable != 1)
                                {
                                    cond = 0;
                                    VDF_WRN(2779, "stChnInfo[%d].stAttr.stMdAttr.u8Enable:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable);
                                    goto out3;
                                }
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize == (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.height * g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.stride)) goto out3;
                                cond = 0;
                                VDF_WRN(2789, "u32YImageSize:%d, height:%d, stride:%d\n", g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.height, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.stride);
                                goto out3;
                            }
                            if (eWorkMode == E_MI_VDF_WORK_MODE_OD)
                            {
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable != 1)
                                {
                                    cond = 0;
                                    VDF_WRN(2801, "g_stVdfSrcMgr.stChnInfo[%d].stAttr.stOdAttr.u8Enable:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable);
                                    goto out3;
                                }
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize == (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgH * g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgStride)) goto out3;
                                cond = 0;
                                VDF_WRN(2811, "u32YImageSize:%d, height:%d, stride:%d\n", g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgH, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdStaticParamsIn.inImgStride);
                                goto out3;
                            }
                            if (eWorkMode != E_MI_VDF_WORK_MODE_VG) goto out3;
                            if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable != 1)
                            {
                                cond = 0;
                                VDF_WRN(2823, "g_stVdfSrcMgr.stChnInfo[%d].stAttr.stOdAttr.u8Enable:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable);
                                goto out3;
                            }
                            if (g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize == (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.height * g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.stride)) goto out3;
                            cond = 0;
                            VDF_WRN(2833, "u32YImageSize:%d, height:%d, stride:%d\n", g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.height, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.stride);
                            goto out2;
                        }
                        goto out3;
out2:;
                    }
out3:
                    if (cond != 0)
                    {
                        g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2844;
                        memset(&stBufCfg, 0, sizeof(MI_SYS_BufConf_t));
                        memset(&stBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
                        stBufCfg.eBufType = E_MI_SYS_BUFDATA_RAW;
                        stBufCfg.u64TargetPts = pstImageStl->u64Pts;
                        if (eWorkMode == E_MI_VDF_WORK_MODE_MD)
                        {
                            u16RstBufSize = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u16RstBufSize;
                        }
                        else if (eWorkMode == E_MI_VDF_WORK_MODE_OD)
                        {
                            u16RstBufSize = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u16RstBufSize;
                        }
                        else if (eWorkMode == E_MI_VDF_WORK_MODE_VG)
                        {
                            u16RstBufSize = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u16RstBufSize;
                        }
                        stBufCfg.stRawCfg.u32Size = u16RstBufSize;
                        if (stBufCfg.stRawCfg.u32Size == 0)
                        {
                            VDF_ERR(2860, "Something wrong in eWorkMode:%d, stBufCfg.stRawCfg.u32Size=%d\n", eWorkMode, u16RstBufSize);
                        }
                        s32Ret = _MI_VDF_GetOutputPortBuf(_hVDFDev, VdfChn, 0, &stBufCfg, NULL, &stBufInfo, &hBufHandle);
                        if (s32Ret != MI_SUCCESS)
                        {
                            g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2865;
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetFailCnt++;
                            if (s32Ret == 28)
                            {
                                _MI_VDF_addToQueueHead(pstImageStl, &g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ);
                                VDF_DBG(2871, "call _MI_VDF_addToQueueHead(), VdfChn=%d, hInputBufHandle=%d\n", VdfChn, pstImageStl->hInputBufHandle);
                                pstImageStl = NULL;
                                g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2874;
                                CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                                VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2874, "(UNLOCK)");
                                CamOsUsSleep(10000);
                                continue;
                            }
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDropCnt++;
                            VDF_DBG(2880, "call _MI_VDF_FinishBuf(), VdfChn=%d, hInputBufHandle=%d\n", VdfChn, pstImageStl->hInputBufHandle);
                            _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageStl);
                            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2884;
                            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2884, "(UNLOCK)");
                            continue;
                        }
                        g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2891;
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutGetCnt++;
                        if (stBufInfo.stRawData.pVirAddr == E_MI_SYS_FRAME_TILE_MODE_NONE || stBufInfo.stRawData.u32BufSize < u16RstBufSize)
                        {
                            VDF_ERR(2897, "pVirAddr:%p, u32BufSize:%d, u16RstBufSize:%d\n", stBufInfo.stRawData.pVirAddr, stBufInfo.stRawData.u32BufSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u16RstBufSize);
                            MI_ASSERT_FAIL("vdf_api.c", 2901, stBufInfo.stRawData.pVirAddr);
                            MI_ASSERT_FAIL("vdf_api.c", 2902, stBufInfo.stRawData.u32BufSize == u16RstBufSize);
                        }
                        pVirAddr = stBufInfo.stRawData.pVirAddr;
                        if (g_stVdfProcDebug.u32DumpImageNum[VdfChn] != 0)
                        {
                            _MI_VDF_DebugDumpYuvImage(VdfChn, (const MI_MD_IMG_t *)&pstImageStl->image, g_stVdfSrcMgr.stChnInfo[VdfChn].u32YImageSize, g_stVdfProcDebug.u32DumpImageNum[VdfChn]);
                            g_stVdfProcDebug.u32DumpImageNum[VdfChn] -= 1;
                        }
                        if (eWorkMode == E_MI_VDF_WORK_MODE_MD)
                        {
                            _MI_VDF_Run_MD(VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (const MI_MD_IMG_t *)&pstImageStl->image);
                            _MI_VDF_SetReslut_MD(VdfChn, pVirAddr, stBufInfo.stRawData.u32BufSize, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr, pstImageStl);
                            _MI_VDF_FinishBuf(_hVDFDev, hBufHandle);
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt++;
                            VDF_DBG(2923, "call _MI_VDF_FinishBuf(), VdfChn=%d, hBufHandle=%d\n", VdfChn, hBufHandle);
                        }
                        else
                        {
                            if (eWorkMode == E_MI_VDF_WORK_MODE_OD && _MI_VDF_Run_OD(VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (const MI_OD_IMG_t *)&pstImageStl->image) >= 0)
                            {
                                _MI_VDF_SetReslut_OD(VdfChn, pVirAddr, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr, pstImageStl);
                                _MI_VDF_FinishBuf(_hVDFDev, hBufHandle);
                                g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt++;
                                VDF_DBG(2932, "call _MI_VDF_FinishBuf(), VdfChn=%d, hBufHandle=%d\n", VdfChn, hBufHandle);
                            }
                            else
                            {
                                if (eWorkMode == E_MI_VDF_WORK_MODE_VG && _MI_VDF_Run_VG(VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (const MI_OD_IMG_t *)&pstImageStl->image) == 0)
                                {
                                    _MI_VDF_SetReslut_VG(VdfChn, pVirAddr, g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr, pstImageStl);
                                    _MI_VDF_FinishBuf(_hVDFDev, hBufHandle);
                                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDoneCnt++;
                                    VDF_DBG(2941, "call _MI_VDF_FinishBuf(), VdfChn=%d, hBufHandle=%d\n", VdfChn, hBufHandle);
                                    goto out4;
                                }
                                MI_SHADOW_RewindBuf(_hVDFDev, hBufHandle);
                                g_stVdfSrcMgr.stChnInfo[VdfChn].u32OutDropCnt++;
                                VDF_DBG(2947, "call MI_SHADOW_RewindBuf(), VdfChn=%d, hBufHandle=%d\n", VdfChn, hBufHandle);
                                goto out5;
                            }
                            goto out5;
out4:;
                        }
out5:
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDoneCnt++;
                        VDF_DBG(2951, "call _MI_VDF_FinishBuf(), VdfChn=%d, hInputBufHandle=%d\n", VdfChn, pstImageStl->hInputBufHandle);
                        VDF_DBG(2953, "image.pu32PhyAddr:%p, image.pu8VirAddr:%p!\n", pstImageStl->image.pu32PhyAddr, pstImageStl->image.pu8VirAddr);
                        _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageStl);
                        g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2957;
                        CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                        VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2957, "(UNLOCK)");
                    }
                    else
                    {
                        g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2962;
                        if (pstImageStl != NULL && pstImageStl->hInputBufHandle != 0)
                        {
                            g_stVdfSrcMgr.stChnInfo[VdfChn].u32InDropCnt++;
                            VDF_DBG(2967, "call _MI_VDF_FinishBuf(), VdfChn=%d, hInputBufHandle=%d\n", VdfChn, pstImageStl->hInputBufHandle);
                            VDF_DBG(2969, "image.pu32PhyAddr:%p, image.pu8VirAddr:%p!\n", pstImageStl->image.pu32PhyAddr, pstImageStl->image.pu8VirAddr);
                            _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageStl);
                        }
                        g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2975;
                        CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                        VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2975, "(UNLOCK)");
                    }
                    g_stVdfProcDebug.u32ChkPoint[eWorkMode] = 2978;
                }
            }
            for (VdfChn = 0; VdfChn <= 7; VdfChn++)
            {
                g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2985;
                CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2985);
                if (eWorkMode != g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2988;
                    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                    VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2988, "(UNLOCK)");
                }
                else
                {
                    if (g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ.queue_buf_count != 0)
                    {
                        g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2993;
                        CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                        VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2993, "(UNLOCK)");
                        break;
                    }
                    g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 2996;
                    CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
                    VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 2996, "(UNLOCK)");
                }
            }
            g_stVdfProcDebug.stDevRdSemInfo.u32semLine = 2998;
            CamOsRwsemUpRead(&g_mutexMoudleVDF);
            VDF_UNLOCKED(g_stVdfProcDebug.stDevRdSemInfo, 2998, "(WR_UNLOCK)");
            if (VdfChn == 8)
            {
                CamOsConditionTimedWait(&g_stVdfSrcMgr.condVDFAccessImg, g_stVdfSrcMgr.bHasImg[eWorkMode], 1000);
            }
        }
    }
    VDF_INFO(3008, "vdf_CalcRst_task[%d]-\n", eWorkMode);
    VDF_ENTRY(3009, "Exit\n");
    return NULL;
}

MI_S32 MI_VDF_Init(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_S32 index = 0;
    MI_S8 cmdbuff[32];

    VDF_ENTRY(3024, "In\n");
    g_stVdfProcDebug.u32ChkPoint[4] = 3025;
    if (g_stVdfSrcMgr.bInited != 0)
    {
        VDF_WRN(3029, "module vdf has inited!\n");
        return 22;
    }
    CamOsRwsemInit(&g_mutexMoudleVDF);
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3033;
    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3033);
    memset(&g_stVdfSrcMgr, 0, sizeof(MI_VDF_SrcMgr_t));
    memset(&g_stVdfProcDebug, 0, sizeof(MI_VDF_ProcDebug_t));
    g_stVdfProcDebug.u32DebugLevel = 2;
    CamOsPrintf("=======================================================================\n");
    CamOsPrintf("===== libmi_vdf.so is running on platform [:%s %s] =====\n", "Jun  7 2022", "09:42:10");
    CamOsPrintf("=======================================================================\n");
    sprintf(g_stVdfSrcMgr.version, "[%s %s]", "Jun  7 2022", "09:42:10");
    for (index = 0; index <= 7; index++)
    {
        CamOsMutexInit(&g_stVdfSrcMgr.mutexVDFChn[index]);
    }
    memset(&_stVDFRegDevInfo, 0, sizeof(MI_SHADOW_RegisterDevParams_t));
    _stVDFRegDevInfo.stModDevInfo.eModuleId = E_MI_MODULE_ID_VDF;
    _stVDFRegDevInfo.stModDevInfo.u32DevId = 0;
    _stVDFRegDevInfo.stModDevInfo.u32DevChnNum = 8;
    _stVDFRegDevInfo.stModDevInfo.u32InputPortNum = 1;
    _stVDFRegDevInfo.stModDevInfo.u32OutputPortNum = 1;
    _stVDFRegDevInfo.OnBindInputPort = NULL;
    _stVDFRegDevInfo.OnBindOutputPort = NULL;
    _stVDFRegDevInfo.OnUnBindInputPort = NULL;
    _stVDFRegDevInfo.OnUnBindOutputPort = NULL;
    _stVDFRegDevInfo.OnDumpDevAttr = &_MI_VDF_OnDumpVdfAllAttr;
    _stVDFRegDevInfo.OnDumpChannelAttr = NULL;
    _stVDFRegDevInfo.OnDumpInputPortAttr = NULL;
    _stVDFRegDevInfo.OnDumpOutPortAttr = NULL;
    _stVDFRegDevInfo.OnHelp = &_MI_VDF_OnHelp;
    _stVDFRegDevInfo.CmdDebugLevel = &_MI_VDF_CmdDebugLevel;
    _stVDFRegDevInfo.CmdCheckPoint = &_MI_VDF_CmdCheckPoint;
    _stVDFRegDevInfo.CmdSelfChecking = &_MI_VDF_CmdSelfChecking;
    _stVDFRegDevInfo.CmdWorkModeEnable = &_MI_VDF_CmdWorkModeEnable;
    _stVDFRegDevInfo.CmdChnEnable = &_MI_VDF_CmdChnEnable;
    _stVDFRegDevInfo.CmdDumpAllEnable = &_MI_VDF_CmdDumpAllEnable;
    _stVDFRegDevInfo.CmdDumpImage = &_MI_VDF_CmdDumpImage;
    _stVDFRegDevInfo.pDumpBuf = CamOsMemAlloc(12288);
    MI_ASSERT_FAIL("vdf_api.c", 3083, _stVDFRegDevInfo.pDumpBuf);
    ret = MI_SHADOW_RegisterDev(&_stVDFRegDevInfo, &_hVDFDev);
    if (ret != MI_SUCCESS)
    {
        VDF_ERR(3093, "call MI_SHADOW_RegisterDev() fail!\n");
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3094;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3094, "(RD_UNLOCK)");
        return ret;
    }
    g_stVdfSrcMgr.bVdfGetYuvImageTaskExit = 0;
    g_stVdfSrcMgr.bInited = 1;
    CamOsThreadCreate(&pthreadVdfGetYuvImage, 0, &vdf_GetYuvImage_task, 0);
    CamOsThreadSetName(pthreadVdfGetYuvImage, "vdf_GetYuvImage_task");
    for (index = 0; index <= 2; index++)
    {
        memset(cmdbuff, 0, 32);
        snprintf(cmdbuff, 32, "vdf_CalcRst_%u_task", index);
        g_stVdfSrcMgr.bVdfClacRstTaskExit[index] = 0;
        CamOsThreadCreate(&pthreadVdfCalcRst[index], 0, &vdf_CalcRst_task, (void *)index);
        CamOsThreadSetName(pthreadVdfCalcRst[index], &cmdbuff[0]);
    }
    {
        pthread_condattr_t cattr;
        pthread_condattr_init(&cattr);
        pthread_condattr_setclock(&cattr, 1);
        pthread_cond_init(&g_stVdfSrcMgr.condVDFAccessImg.tCondition, &cattr);
    }
    pthread_mutex_init(&g_stVdfSrcMgr.condVDFAccessImg.tMutex, 0);
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3113;
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
    VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3113, "(RD_UNLOCK)");
    g_stVdfProcDebug.u32ChkPoint[4] = 3114;
    VDF_ENTRY(3115, "Exit\n");
    return ret;
}

MI_S32 MI_VDF_Uninit(void)
{
    MI_S32 ret = MI_SUCCESS;
    MI_S32 index = 0;

    VDF_ENTRY(3124, "In\n");
    g_stVdfProcDebug.u32ChkPoint[4] = 3125;
    if (g_stVdfSrcMgr.bInited == 0)
    {
        VDF_WRN(3128, "module vdf not inited!\n");
        return 0;
    }
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3131;
    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3131);
    g_stVdfSrcMgr.bVdfGetYuvImageTaskExit = 1;
    for (index = 0; index <= 2; index++)
    {
        g_stVdfSrcMgr.bVdfClacRstTaskExit[index] = 1;
    }
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3140;
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
    VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3140, "(RD_UNLOCK)");
    CamOsThreadJoin(pthreadVdfGetYuvImage);
    for (index = 0; index <= 2; index++)
    {
        CamOsThreadJoin(pthreadVdfCalcRst[index]);
    }
    pthread_cond_destroy(&g_stVdfSrcMgr.condVDFAccessImg.tCondition);
    pthread_mutex_destroy(&g_stVdfSrcMgr.condVDFAccessImg.tMutex);
    for (index = 0; index <= 7; index++)
    {
        MI_VDF_DestroyChn(index);
    }
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3154;
    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3154);
    if (_stVDFRegDevInfo.pDumpBuf != NULL)
    {
        free(_stVDFRegDevInfo.pDumpBuf);
        _stVDFRegDevInfo.pDumpBuf = NULL;
    }
    for (index = 0; index <= 7; index++)
    {
        CamOsMutexDestroy(&g_stVdfSrcMgr.mutexVDFChn[index]);
    }
    MI_SHADOW_UnRegisterDev(_hVDFDev);
    g_stVdfSrcMgr.bInited = 0;
    memset(&g_stVdfSrcMgr, 0, sizeof(MI_VDF_SrcMgr_t));
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3172;
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
    VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3172, "(RD_UNLOCK)");
    CamOsRwsemDeinit(&g_mutexMoudleVDF);
    g_stVdfProcDebug.u32ChkPoint[4] = 3174;
    VDF_ENTRY(3175, "Exit\n");
    return ret;
}

MI_S32 MI_VDF_CreateChn(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(3183, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3184;
    if (VdfChn > 7U)
    {
        VDF_ERR(3185, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (pstAttr == NULL)
    {
        VDF_ERR(3186, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "pstAttr", pstAttr);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3188;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3188);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3189, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3191;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3191);
            if (VDF_STATUS_IS(3193, g_stVdfSrcMgr.stChnInfo[VdfChn], != E_MI_VDF_STATUS_DESTROY))
            {
                VDF_WRN(3195, "The VdfChn(%d) has created, eStatus:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus);
                ret = 18;
            }
            else
            {
                memset(&g_stVdfSrcMgr.stChnInfo[VdfChn], 0, sizeof(MI_VDF_ChnInfo_t));
                memcpy(&g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr, pstAttr, sizeof(MI_VDF_ChnAttr_t));
                CAM_OS_INIT_LIST_HEAD(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ.list);
                ret = MI_SHADOW_EnableInputPort(_hVDFDev, VdfChn, 0);
                if (ret == MI_SUCCESS)
                {
                    ret = MI_SHADOW_EnableOutputPort(_hVDFDev, VdfChn, 0);
                    if (ret == MI_SUCCESS)
                    {
                        ret = MI_SHADOW_EnableChannel(_hVDFDev, VdfChn);
                        if (ret == MI_SUCCESS) goto out;
                        MI_SHADOW_DisableOutputPort(_hVDFDev, VdfChn, 0);
                    }
                    MI_SHADOW_DisableInputPort(_hVDFDev, VdfChn, 0);
                }
                ret = 23;
                goto out3;
out:
                switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                        _MI_VDF_GetLibVersion(VdfChn, &g_stVdfSrcMgr.u32MdVersion);
                        break;
                    case E_MI_VDF_WORK_MODE_OD:
                        _MI_VDF_GetLibVersion(VdfChn, &g_stVdfSrcMgr.u32OdVersion);
                        break;
                    case E_MI_VDF_WORK_MODE_VG:
                        _MI_VDF_GetLibVersion(VdfChn, &g_stVdfSrcMgr.u32VgVersion);
                        break;
                    default:
                        VDF_ERR(3226, "WorkMode error:(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                        __assert_fail("0", "vdf_api.c", 3227, __FUNCTION__);
                }
                switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                        ret = _MI_VDF_CreateChn_MD(VdfChn, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr);
                        if (ret == MI_SUCCESS) goto out2;
                        VDF_ERR(3235, "call _MI_VDF_CreateChn_MD() error!, ret=0x%x\n", ret);
                        break;
                    case E_MI_VDF_WORK_MODE_OD:
                        ret = _MI_VDF_CreateChn_OD(VdfChn, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr);
                        if (ret != MI_SUCCESS)
                        {
                            VDF_ERR(3243, "call _MI_VDF_CreateChn_OD() error!, ret=0x%x\n", ret);
                            break;
                        }
                        MI_OD_AlarmReset(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, 1, 5);
                        goto out2;
                    case E_MI_VDF_WORK_MODE_VG:
                        ret = _MI_VDF_CreateChn_VG(VdfChn, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr);
                        if (ret == MI_SUCCESS) goto out2;
                        VDF_ERR(3256, "call _MI_VDF_CreateChn_VG() error!, ret=0x%x\n", ret);
                        break;
                    default:
                        VDF_WRN(3262, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                        ret = 3;
                        goto out2;
out2:
                        g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_CREATED;
                        break;
                }
                if (g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus != E_MI_VDF_STATUS_CREATED)
                {
                    /* only MD can fail with a handle: a wrong md_alg_mode */
                    if (g_stVdfSrcMgr.stChnInfo[VdfChn].phandle != NULL)
                    {
                        MI_MD_Uninit(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle);
                        g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = NULL;
                    }
                    MI_SHADOW_DisableChannel(_hVDFDev, VdfChn);
                    MI_SHADOW_DisableInputPort(_hVDFDev, VdfChn, 0);
                    MI_SHADOW_DisableOutputPort(_hVDFDev, VdfChn, 0);
                }
            }
out3:
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3270;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3270, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3272;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3272, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 3274;
    VDF_ENTRY(3275, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_DestroyChn(MI_VDF_CHANNEL VdfChn)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_IMG_STL_t *pstImageSTL;

    VDF_ENTRY(3284, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3285;
    if (VdfChn > 7U)
    {
        VDF_ERR(3286, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3288;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3288);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3289, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3291;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3291);
            if (VDF_STATUS_OR(3293, g_stVdfSrcMgr.stChnInfo[VdfChn], == E_MI_VDF_STATUS_DESTROY))
            {
                VDF_INFO(3295, "The VdfChn(%d) has destroyed \n", VdfChn);
                ret = 0;
            }
            else
            {
                ret = MI_SHADOW_DisableChannel(_hVDFDev, VdfChn);
                if (ret == MI_SUCCESS)
                {
                    ret = MI_SHADOW_DisableInputPort(_hVDFDev, VdfChn, 0);
                    if (ret == MI_SUCCESS)
                    {
                        ret = MI_SHADOW_DisableOutputPort(_hVDFDev, VdfChn, 0);
                        if (ret == MI_SUCCESS) goto out;
                    }
                }
                ret = 24;
                goto out2;
out:
                for (pstImageSTL = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ); pstImageSTL != NULL; pstImageSTL = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ))
                {
                    _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageSTL);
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
                        VDF_WRN(3334, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                        ret = 3;
                }
                g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_DESTROY;
            }
out2:
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3342;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3342, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3344;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3344, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 3346;
    VDF_ENTRY(3347, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_SetChnAttr(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(3355, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3356;
    if (VdfChn > 7U)
    {
        VDF_ERR(3357, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (pstAttr == NULL)
    {
        VDF_ERR(3358, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "pstAttr", pstAttr);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3360;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3360);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3361, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3363;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3363);
            if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode != pstAttr->enWorkMode)
            {
                VDF_ERR(3366, "the VdfChn[%d] has been created in enWorkMode(%d), but the pstAttr->enWorkMode is (%d), stop!!! \n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode, pstAttr->enWorkMode);
                ret = 3;
            }
            else
            {
                if (VDF_STATUS_OR(3372, g_stVdfSrcMgr.stChnInfo[VdfChn], == E_MI_VDF_STATUS_DESTROY))
                {
                    VDF_ERR(3374, "The VdfChn(%d) has destroyed \n", VdfChn);
                    ret = 21;
                }
                else
                {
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
                            if (MI_MD_SetParam(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (MI_MD_param_t *)&stMdDynamicParam.sensitivity) == 0)
                            {
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.sensitivity = pstAttr->stMdAttr.stMdDynamicParamsIn.sensitivity;
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.learn_rate = pstAttr->stMdAttr.stMdDynamicParamsIn.learn_rate;
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.md_thr = pstAttr->stMdAttr.stMdDynamicParamsIn.md_thr;
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max = pstAttr->stMdAttr.stMdDynamicParamsIn.obj_num_max;
                                break;
                            }
                            if (g_stVdfProcDebug.u32DebugLevel == 0)
                            {
                                break;
                            }
                            printf("\033[0;31m[%s]:%s[%d]: ", "VDF_ERROR", __FUNCTION__, 3404);
                            printf("Set MD param error! In: sensitivity=%u, learn_rate=%u, md_thr=%u, obj_num_max=%u\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.sensitivity, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.learn_rate, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.md_thr, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdDynamicParamsIn.obj_num_max);
                            printf("\033[0m");
                        }
                            break;
                        case E_MI_VDF_WORK_MODE_OD:
                        {
                            MI_OD_param_t stOdDynamicParamsIn;
                            stOdDynamicParamsIn.min_duration = pstAttr->stOdAttr.stOdDynamicParamsIn.min_duration;
                            stOdDynamicParamsIn.tamper_blk_thd = pstAttr->stOdAttr.stOdDynamicParamsIn.tamper_blk_thd;
                            stOdDynamicParamsIn.thd_tamper = pstAttr->stOdAttr.stOdDynamicParamsIn.thd_tamper;
                            if (MI_OD_SetAttr(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (MI_OD_param_t *)&stOdDynamicParamsIn.thd_tamper) == 0)
                            {
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.min_duration = stOdDynamicParamsIn.min_duration;
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.tamper_blk_thd = stOdDynamicParamsIn.tamper_blk_thd;
                                g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.thd_tamper = stOdDynamicParamsIn.thd_tamper;
                                break;
                            }
                            if (g_stVdfProcDebug.u32DebugLevel == 0)
                            {
                                break;
                            }
                            printf("\033[0;31m[%s]:%s[%d]: ", "VDF_ERROR", __FUNCTION__, 3431);
                            printf("Set OD param error! In: thd_tamper=%u, tamper_blk_thd=%u, min_duration=%u\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.thd_tamper, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.tamper_blk_thd, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.stOdDynamicParamsIn.min_duration);
                            printf("\033[0m");
                        }
                            break;
                        case E_MI_VDF_WORK_MODE_VG:
                            {
                                MI_VDF_VgAttr_t *pstVgAttr = &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr;
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].phandle != NULL)
                                {
                                    MI_VG_Uninit(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle);
                                    g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = NULL;
                                }
                                memcpy(pstVgAttr, &pstAttr->stVgAttr, sizeof(MI_VDF_VgAttr_t));
                                _MI_VDF_SetAttr_VG(pstVgAttr);
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].phandle != NULL)
                                {
                                    break;
                                }
                                g_stVdfSrcMgr.stChnInfo[VdfChn].phandle = MI_VG_Init((MI_VgSet_t *)&pstVgAttr->stVgParamsIn.object_size_thd, pstVgAttr->width, pstVgAttr->height);
                            }
                            if (g_stVdfSrcMgr.stChnInfo[VdfChn].phandle != NULL)
                            {
                                break;
                            }
                            VDF_ERR(3456, "do VG initial error\n");
                            ret = 21;
                            break;
                        default:
                            VDF_WRN(3465, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                            ret = 3;
                            break;
                    }
                }
            }
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3471;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3471, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3473;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3473, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 3475;
    VDF_ENTRY(3476, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_GetChnAttr(MI_VDF_CHANNEL VdfChn, MI_VDF_ChnAttr_t *pstAttr)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(3484, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3485;
    if (VdfChn > 7U)
    {
        VDF_ERR(3486, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (pstAttr == NULL)
    {
        VDF_ERR(3487, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "pstAttr", pstAttr);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3489;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3489);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3490, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3492;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3492);
            if (VDF_STATUS_OR(3494, g_stVdfSrcMgr.stChnInfo[VdfChn], == E_MI_VDF_STATUS_DESTROY))
            {
                VDF_ERR(3496, "The VdfChn(%d) has destroyed \n", VdfChn);
                ret = 21;
            }
            else
            {
                switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                    {
                        MI_MD_param_t stMdDynamicParam_tmp;
                        memset(&stMdDynamicParam_tmp, 0, sizeof(MI_MD_param_t));
                        if (MI_MD_GetParam(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (MI_MD_param_t *)&stMdDynamicParam_tmp.sensitivity) == 0)
                        {
                            pstAttr->stMdAttr.stMdDynamicParamsIn.sensitivity = stMdDynamicParam_tmp.sensitivity;
                            pstAttr->stMdAttr.stMdDynamicParamsIn.learn_rate = stMdDynamicParam_tmp.learn_rate;
                            pstAttr->stMdAttr.stMdDynamicParamsIn.md_thr = stMdDynamicParam_tmp.md_thr;
                            pstAttr->stMdAttr.stMdDynamicParamsIn.obj_num_max = stMdDynamicParam_tmp.obj_num_max;
                            break;
                        }
                        VDF_ERR(3517, "Get VdfChn(0x%x) Window Parames error!\n", VdfChn);
                        ret = -1;
                        break;
                    }
                    case E_MI_VDF_WORK_MODE_OD:
                    {
                        MI_OD_param_t stOdDynamicParam_tmp;
                        memset(&stOdDynamicParam_tmp, 0, sizeof(MI_OD_param_t));
                        if (MI_OD_GetAttr(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (MI_OD_param_t *)&stOdDynamicParam_tmp.thd_tamper) == 0)
                        {
                            pstAttr->stOdAttr.stOdDynamicParamsIn.thd_tamper = stOdDynamicParam_tmp.thd_tamper;
                            pstAttr->stOdAttr.stOdDynamicParamsIn.tamper_blk_thd = stOdDynamicParam_tmp.tamper_blk_thd;
                            pstAttr->stOdAttr.stOdDynamicParamsIn.min_duration = stOdDynamicParam_tmp.min_duration;
                            break;
                        }
                        VDF_ERR(3536, "Get VdfChn(0x%x) Parames error!\n", VdfChn);
                        ret = -1;
                        break;
                    }
                    case E_MI_VDF_WORK_MODE_VG:
                        memcpy(pstAttr, &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr, sizeof(MI_VDF_ChnAttr_t));
                        break;
                    default:
                        VDF_WRN(3563, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                        ret = 3;
                }
            }
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3570;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3570, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3572;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3572, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 3574;
    VDF_ENTRY(3575, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_EnableSubWindow(MI_VDF_CHANNEL VdfChn, MI_U8 u8Col, MI_U8 u8Row, MI_U8 u8Enable)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_IMG_STL_t *pstImageSTL = NULL;

    VDF_ENTRY(3584, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3585;
    if (VdfChn > 7U)
    {
        VDF_ERR(3586, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else
    {
        if (u8Enable != 0 && u8Enable != 1)
        {
            VDF_ERR(3587, "bool (%d) is invalid, assert!!!\n", u8Enable);
            __assert_fail("0", "vdf_api.c", 3587, __FUNCTION__);
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3589;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3589);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3590, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3592;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3592);
            if (VDF_STATUS_OR(3594, g_stVdfSrcMgr.stChnInfo[VdfChn], == E_MI_VDF_STATUS_DESTROY))
            {
                VDF_ERR(3596, "The VdfChn(%d) has destroyed \n", VdfChn);
                ret = 21;
            }
            else
            {
                switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                        if (g_stVdfSrcMgr.bEnable[0] == 0 && u8Enable != 0)
                        {
                            ret = 3;
                            VDF_WRN(3608, "MD bEnable = FALSE, cant set EnableSubWindow = %d, skip it!\n", u8Enable);
                            break;
                        }
                        g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u8Enable = u8Enable;
                        break;
                    case E_MI_VDF_WORK_MODE_OD:
                        if (g_stVdfSrcMgr.bEnable[1] == 0 && u8Enable != 0)
                        {
                            ret = 3;
                            VDF_WRN(3620, "OD bEnable = FALSE, cant set EnableSubWindow = %d, skip it!\n", u8Enable);
                            break;
                        }
                        g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u8Enable = u8Enable;
                        break;
                    case E_MI_VDF_WORK_MODE_VG:
                        if (g_stVdfSrcMgr.bEnable[2] == 0 && u8Enable != 0)
                        {
                            ret = 3;
                            VDF_WRN(3632, "VG bEnable = FALSE, cant set EnableSubWindow = %d, skip it!\n", u8Enable);
                            break;
                        }
                        g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u8Enable = u8Enable;
                        break;
                    default:
                        VDF_WRN(3642, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                        ret = 3;
                }
                if (ret == MI_SUCCESS && u8Enable == 1)
                {
                    ret = MI_SHADOW_EnableInputPort(_hVDFDev, VdfChn, 0);
                    if (ret == MI_SUCCESS)
                    {
                        ret = MI_SHADOW_EnableOutputPort(_hVDFDev, VdfChn, 0);
                        if (ret == MI_SUCCESS)
                        {
                            ret = MI_SHADOW_EnableChannel(_hVDFDev, VdfChn);
                            if (ret == MI_SUCCESS) goto out;
                        }
                    }
                    ret = 23;
                    goto out3;
out:
                    g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_START;
                }
                else if (ret == MI_SUCCESS && u8Enable == 0)
                {
                    ret = MI_SHADOW_DisableChannel(_hVDFDev, VdfChn);
                    if (ret == MI_SUCCESS)
                    {
                        ret = MI_SHADOW_DisableInputPort(_hVDFDev, VdfChn, 0);
                        if (ret == MI_SUCCESS)
                        {
                            ret = MI_SHADOW_DisableOutputPort(_hVDFDev, VdfChn, 0);
                            if (ret == MI_SUCCESS) goto out2;
                        }
                    }
                    ret = 24;
                    goto out3;
out2:
                    for (pstImageSTL = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ); pstImageSTL != NULL; pstImageSTL = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ))
                    {
                        _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageSTL);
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
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstPutCnt = 0;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstDropCnt = 0;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus = E_MI_VDF_STATUS_STOP;
                    goto out3;
                }
            }
out3:
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3697;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3697, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3699;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3699, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 3701;
    VDF_ENTRY(3702, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_Run(MI_VDF_WorkMode_e enWorkMode)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(3710, "In\n");
    g_stVdfProcDebug.u32ChkPoint[4] = 3711;
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3712;
    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3712);
    if (g_stVdfSrcMgr.bInited == 0)
    {
        VDF_ERR(3713, "module vdf not inited!\n");
        ret = 21;
    }
    else if (enWorkMode <= E_MI_VDF_WORK_MODE_VG)
    {
        g_stVdfSrcMgr.bEnable[enWorkMode] = 1;
    }
    else
    {
        VDF_WRN(3725, "get the wrong WorkMode(%d)\n", enWorkMode);
        ret = 3;
    }
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3731;
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
    VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3731, "(RD_UNLOCK)");
    g_stVdfProcDebug.u32ChkPoint[4] = 3733;
    VDF_ENTRY(3734, "Exit\n");
    return ret;
}

MI_S32 MI_VDF_Stop(MI_VDF_WorkMode_e enWorkMode)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VDF_CHANNEL VdfChn;
    MI_BOOL bClear = 0;
    MI_VDF_IMG_STL_t *pstImageSTL = NULL;

    VDF_ENTRY(3745, "In\n");
    g_stVdfProcDebug.u32ChkPoint[4] = 3746;
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3747;
    CamOsRwsemDownWrite(&g_mutexMoudleVDF);
    VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3747);
    if (g_stVdfSrcMgr.bInited == 0)
    {
        VDF_ERR(3748, "module vdf not inited!\n");
        ret = 21;
    }
    else
    {
        for (VdfChn = 0; VdfChn <= 7; VdfChn++)
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3752;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3752);
            if (enWorkMode == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
            {
                switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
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
                        VDF_WRN(3768, "get the wrong WorkMode(%d)\n", enWorkMode);
                }
                if (bClear != 0)
                {
                    for (pstImageSTL = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ); pstImageSTL != NULL; pstImageSTL = _MI_VDF_removeFromQueueHead(&g_stVdfSrcMgr.stChnInfo[VdfChn].stImageQ))
                    {
                        _MI_VDF_FinishInputBuf_AndFree_ImageStl(_hVDFDev, &pstImageSTL);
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
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstPutCnt = 0;
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstDropCnt = 0;
            }
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3800;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3800, "(UNLOCK)");
        }
        if (enWorkMode <= E_MI_VDF_WORK_MODE_VG)
        {
            g_stVdfSrcMgr.bEnable[enWorkMode] = 0;
        }
        else
        {
            VDF_WRN(3812, "get the wrong WorkMode(%d)\n", enWorkMode);
            ret = 3;
        }
    }
    g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3818;
    CamOsRwsemUpWrite(&g_mutexMoudleVDF);
    VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3818, "(RD_UNLOCK)");
    g_stVdfProcDebug.u32ChkPoint[4] = 3820;
    VDF_ENTRY(3821, "Exit\n");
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

    VDF_ENTRY(3834, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3835;
    if (VdfChn > 7U)
    {
        VDF_ERR(3836, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (pstVdfResult == NULL)
    {
        VDF_ERR(3837, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "pstVdfResult", pstVdfResult);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3839;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3839);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3840, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3842;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3842);
            if (VDF_STATUS_AND(3844, g_stVdfSrcMgr.stChnInfo[VdfChn], != E_MI_VDF_STATUS_START))
            {
                VDF_INFO(3846, "The VdfChn(%d) eStatus is not E_MI_VDF_STATUS_START, eStatus:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus);
                ret = 19;
            }
            else
            {
                ret = _MI_VDF_ChnOutputPortGetBuf(VdfChn, &stBufInfo, &hBufHandle);
                if (ret == MI_SUCCESS)
                {
                    pRstBuf = stBufInfo.stRawData.pVirAddr;
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetCnt++;
                    switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                    {
                        case E_MI_VDF_WORK_MODE_MD:
                            if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode <= MDALG_MODE_SAD)
                            {
                                pstMdResult = &pstVdfResult->stMdResult;
                                pstMdAttr = &g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr;
                                memcpy(pstMdResult, pRstBuf, sizeof(MI_MD_Result_t));
                                if (memcmp(&pstMdResult->stSubResultSize.u32RstStatusLen, &pstMdAttr->stSubResultSize.u32RstStatusLen, 12) != 0)
                                {
                                    VDF_ERR(3869, "stSubResultSize is not match\n");
                                    VDF_ERR(3870, "pstCurMdResult->stSubResultSize: (%d, %d, %d), pstMdAttr->stSubResultSize: (%d %d %d)\n", pstMdResult->stSubResultSize.u32RstObjLen, pstMdResult->stSubResultSize.u32RstSadLen, pstMdResult->stSubResultSize.u32RstStatusLen, pstMdAttr->stSubResultSize.u32RstObjLen, pstMdAttr->stSubResultSize.u32RstSadLen, pstMdAttr->stSubResultSize.u32RstStatusLen);
                                    memset(pstMdResult, 0, sizeof(MI_MD_Result_t));
                                    pstMdResult->u8Enable = 1;
                                    memcpy(&pstMdResult->stSubResultSize, &pstMdAttr->stSubResultSize, sizeof(MI_MD_ResultSize_t));
                                }
                                pRstBuf = (pRstBuf + 40);
                                if (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode == MDALG_MODE_SAD)
                                {
                                    pstMdResult->pstMdResultSad = (MDSAD_DATA_t *)pRstBuf;
                                    pRstBuf = (pRstBuf + 12);
                                    pstMdResult->pstMdResultSad->paddr = pRstBuf;
                                    pRstBuf = &pRstBuf[pstMdResult->stSubResultSize.u32RstSadLen];
                                }
                                else
                                {
                                    pstMdResult->pstMdResultSad = NULL;
                                }
                                pstMdResult->pstMdResultObj = (MDOBJ_DATA_t *)pRstBuf;
                                pRstBuf = (pRstBuf + 20);
                                pstMdResult->pstMdResultObj->astRegion = (MDOBJ_t *)pRstBuf;
                                pRstBuf = &pRstBuf[pstMdResult->stSubResultSize.u32RstObjLen];
                                pstMdResult->pstMdResultStatus = (MDRST_STATUS_t *)pRstBuf;
                                pRstBuf = (pRstBuf + 4);
                                pstMdResult->pstMdResultStatus->paddr = pRstBuf;
                                pRstBuf = &pRstBuf[pstMdResult->stSubResultSize.u32RstStatusLen];
                                if (stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u16RstBufSize)
                                {
                                    break;
                                }
                                VDF_ERR(3909, "stBufInfo.stRawData.u32BufSize:%d stMdAttr.u16RstBufSize：%d\n", stBufInfo.stRawData.u32BufSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u16RstBufSize);
                                if (stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u16RstBufSize)
                                {
                                    break;
                                }
                                __assert_fail("stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.u16RstBufSize", "vdf_api.c", 3912, __FUNCTION__);
                                break;
                            }
                            VDF_WRN(3916, "Input the wrong md_alg_mode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stMdAttr.stMdStaticParamsIn.md_alg_mode);
                            ret = 3;
                            break;
                        case E_MI_VDF_WORK_MODE_OD:
                            memcpy(&pstVdfResult->stOdResult, stBufInfo.stRawData.pVirAddr, sizeof(MI_OD_Result_t));
                            if (stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u16RstBufSize)
                            {
                                break;
                            }
                            VDF_ERR(3927, "stBufInfo.stRawData.u32BufSize:%d stOdAttr.u16RstBufSize：%d\n", stBufInfo.stRawData.u32BufSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u16RstBufSize);
                            if (stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u16RstBufSize)
                            {
                                break;
                            }
                            __assert_fail("stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stOdAttr.u16RstBufSize", "vdf_api.c", 3930, __FUNCTION__);
                            break;
                        case E_MI_VDF_WORK_MODE_VG:
                            memcpy(&pstVdfResult->stVgResult, stBufInfo.stRawData.pVirAddr, sizeof(MI_VG_Result_t));
                            if (stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u16RstBufSize)
                            {
                                break;
                            }
                            VDF_ERR(3939, "stBufInfo.stRawData.u32BufSize:%d stVgAttr.u16RstBufSize：%d\n", stBufInfo.stRawData.u32BufSize, g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u16RstBufSize);
                            if (stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u16RstBufSize)
                            {
                                break;
                            }
                            __assert_fail("stBufInfo.stRawData.u32BufSize == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.stVgAttr.u16RstBufSize", "vdf_api.c", 3942, __FUNCTION__);
                            break;
                        default:
                            VDF_WRN(3946, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                            ret = 3;
                            break;
                    }
                    if (ret == MI_SUCCESS)
                    {
                        pstVdfResult->handle = hBufHandle;
                        VDF_DBG(3954, "pstVdfResult->handle is %d!\n", pstVdfResult->handle);
                    }
                    else
                    {
                        VDF_WRN(3959, "MI_SYS_ChnOutputPortPutBuf(%d)!\n", hBufHandle);
                        _MI_VDF_ChnOutputPortPutBuf(hBufHandle);
                        g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstDropCnt++;
                    }
                }
                else
                {
                    g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstGetFailCnt++;
                    VDF_DBG(3967, "MI_SYS_ChnOutputPortGetBuf ret(0x%x)\n", ret);
                    goto out;
                }
            }
out:
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3971;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3971, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3973;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3973, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 3975;
    VDF_ENTRY(3976, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_PutResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(3984, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 3985;
    if (VdfChn > 7U)
    {
        VDF_ERR(3986, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (pstVdfResult == NULL)
    {
        VDF_ERR(3987, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "pstVdfResult", pstVdfResult);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 3989;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 3989);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(3990, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 3992;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 3992);
            if (VDF_STATUS_AND(3994, g_stVdfSrcMgr.stChnInfo[VdfChn], != E_MI_VDF_STATUS_START))
            {
                VDF_ERR(3996, "The VdfChn(%d) eStatus is not E_MI_VDF_STATUS_START, eStatus:%d\n", VdfChn, g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus);
                ret = 19;
            }
            else if (pstVdfResult->handle != 0)
            {
                VDF_DBG(4003, "pstVdfResult->handle is %d!\n", pstVdfResult->handle);
                _MI_VDF_ChnOutputPortPutBuf(pstVdfResult->handle);
                g_stVdfSrcMgr.stChnInfo[VdfChn].u32RstPutCnt++;
            }
            else
            {
                VDF_ERR(4009, "pstVdfResult->handle is NULL!\n");
                goto out;
            }
out:
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 4013;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 4013, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 4015;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 4015, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 4017;
    VDF_ENTRY(4018, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_GetLibVersion(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion)
{
    MI_S32 ret = MI_SUCCESS;

    VDF_ENTRY(4026, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 4027;
    if (VdfChn > 7U)
    {
        VDF_ERR(4028, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (u32VDFVersion == NULL)
    {
        VDF_ERR(4029, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "u32VDFVersion", u32VDFVersion);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 4031;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 4031);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(4032, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 4034;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 4034);
            if (VDF_STATUS_OR(4036, g_stVdfSrcMgr.stChnInfo[VdfChn], == E_MI_VDF_STATUS_DESTROY))
            {
                VDF_ERR(4038, "The VdfChn(%d) has destroyed \n", VdfChn);
                ret = 21;
            }
            else
            {
                _MI_VDF_GetLibVersion(VdfChn, u32VDFVersion);
            }
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 4046;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 4046, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 4048;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 4048, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 4050;
    VDF_ENTRY(4051, "Exit, Chn=%d\n", VdfChn);
    return ret;
}

MI_S32 MI_VDF_GetDebugInfo(MI_VDF_CHANNEL VdfChn, MI_VDF_DebugInfo_t *pstDebugInfo)
{
    MI_S32 ret = MI_SUCCESS;
    MI_VgDebug_t *pstVgDInfo = NULL;

    VDF_ENTRY(4060, "In, Chn=%d\n", VdfChn);
    g_stVdfProcDebug.u32ChkPoint[4] = 4061;
    if (VdfChn > 7U)
    {
        VDF_ERR(4062, "The VdfChn(%d) is invalid param\n", VdfChn);
        ret = 3;
    }
    else if (pstDebugInfo == NULL)
    {
        VDF_ERR(4063, "The VdfChn(%d) %s(%p) is invalid param\n", VdfChn, "pstDebugInfo", pstDebugInfo);
        ret = 3;
    }
    else
    {
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 4065;
        CamOsRwsemDownWrite(&g_mutexMoudleVDF);
        VDF_LOCKED(g_stVdfProcDebug.stDevWrSemInfo, 4065);
        if (g_stVdfSrcMgr.bInited == 0)
        {
            VDF_ERR(4066, "module vdf not inited!\n");
            ret = 21;
        }
        else
        {
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 4068;
            CamOsMutexLock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_LOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 4068);
            if (VDF_STATUS_OR(4069, g_stVdfSrcMgr.stChnInfo[VdfChn], == E_MI_VDF_STATUS_DESTROY))
            {
                VDF_ERR(4071, "The VdfChn(%d) has destroyed \n", VdfChn);
                ret = 21;
            }
            else
            {
                switch (g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode)
                {
                    case E_MI_VDF_WORK_MODE_MD:
                    case E_MI_VDF_WORK_MODE_OD:
                        memset(pstDebugInfo, 0, sizeof(MI_VDF_DebugInfo_t));
                        pstDebugInfo->enWorkMode = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode;
                        if (g_stVdfProcDebug.u32DebugLevel <= 2) break;
                        printf("\033[1;37m[%s]:%s[%d]: ", "VDF_INFO", __FUNCTION__, 4082);
                        puts("E_MI_VDF_WORK_MODE_(MD/OD) no support!");
                        printf("\033[0m");
                        break;
                    case E_MI_VDF_WORK_MODE_VG:
                        memset(pstDebugInfo, 0, sizeof(MI_VDF_DebugInfo_t));
                        pstDebugInfo->enWorkMode = g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode;
                        pstVgDInfo = &pstDebugInfo->stVgDebugInfo;
                        MI_VG_GetDebugInfo(g_stVdfSrcMgr.stChnInfo[VdfChn].phandle, (MI_VgDebug_t *)&pstDebugInfo->stVgDebugInfo.background_state);
                        break;
                    default:
                        VDF_ERR(4093, "get the wrong WorkMode(%d)\n", g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode);
                        ret = 3;
                        break;
                }
                if (pstVgDInfo != NULL)
                {
                    MI_U32 i;
                    VDF_INFO(4101, "DebugInfo:(%d %d %d %d)\n", pstVgDInfo->background_state, pstVgDInfo->version, pstVgDInfo->debug_object_size, pstVgDInfo->debug_state);
                    VDF_INFO(4105, "DebugInfo:dfp:");
                    for (i = 0; i <= 3; i++)
                    {
                        VDF_INFO(4107, "[%d](%d,%d)", i, pstVgDInfo->dfp[i].x, pstVgDInfo->dfp[i].y);
                    }
                    VDF_INFO(4108, ")\n");
                    VDF_INFO(4110, "DebugInfo:dsp:");
                    for (i = 0; i <= 3; i++)
                    {
                        VDF_INFO(4112, "[%d](%d,%d)", i, pstVgDInfo->dsp[i].x, pstVgDInfo->dsp[i].y);
                    }
                    VDF_INFO(4113, ")\n");
                    VDF_INFO(4115, "DebugInfo:dfdp:");
                    for (i = 0; i <= 3; i++)
                    {
                        VDF_INFO(4117, "[%d](%d,%d)", i, pstVgDInfo->dfdp[i].x, pstVgDInfo->dfdp[i].y);
                    }
                    VDF_INFO(4118, ")\n");
                    VDF_INFO(4120, "DebugInfo:dsdp:");
                    for (i = 0; i <= 3; i++)
                    {
                        VDF_INFO(4122, "[%d](%d,%d)", i, pstVgDInfo->dsdp[i].x, pstVgDInfo->dsdp[i].y);
                    }
                    VDF_INFO(4123, ")\n");
                    goto out;
                }
            }
out:
            g_stVdfProcDebug.stChnSemInfo[VdfChn].u32semLine = 4127;
            CamOsMutexUnlock(&g_stVdfSrcMgr.mutexVDFChn[VdfChn]);
            VDF_UNLOCKED(g_stVdfProcDebug.stChnSemInfo[VdfChn], 4127, "(UNLOCK)");
        }
        g_stVdfProcDebug.stDevWrSemInfo.u32semLine = 4129;
        CamOsRwsemUpWrite(&g_mutexMoudleVDF);
        VDF_UNLOCKED(g_stVdfProcDebug.stDevWrSemInfo, 4129, "(RD_UNLOCK)");
    }
    g_stVdfProcDebug.u32ChkPoint[4] = 4131;
    VDF_ENTRY(4132, "Exit, Chn=%d\n", VdfChn);
    return ret;
}
