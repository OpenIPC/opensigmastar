#define MI_MODULE_NAME "vdf"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_vdf_internal.h"
#include "vdf_ioctl.h"
#include "cam_fs_wrapper.h"
#include "mi_print.h"
#include "mi_syscall.h"

#pragma weak MI_MD_GetLibVersion
#pragma weak MI_MD_Init
#pragma weak MI_MD_Uninit
#pragma weak MI_MD_Run64
#pragma weak MI_MD_SetParam
#pragma weak MI_MD_GetParam
#pragma weak MI_MD_GetMBResult
#pragma weak MI_MD_ComputeImageSAD64
#pragma weak MI_MD_CCL

#pragma weak MI_OD_GetLibVersion
#pragma weak MI_OD_Init
#pragma weak MI_OD_Run64
#pragma weak MI_OD_GetWindowResult
#pragma weak MI_OD_SetAttr
#pragma weak MI_OD_GetAttr
#pragma weak MI_OD_AlarmReset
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

#define MI_VDF_REGISTER_DEV     _IOWR('i', 0, MI_VDF_RegisterDev_t)
#define MI_VDF_UNREGISTER_DEV   _IOW('i', 1, MI_VDF_UnRegisterDev_t)
#define MI_VDF_CREATE_CHN       _IOWR('i', 2, MI_VDF_CreateChn_t)
#define MI_VDF_MAP_BUF_TO_USER  _IOWR('i', 3, MI_VDF_MapBufToUser_t)
#define MI_VDF_UNMAP_BUF        _IOWR('i', 4, MI_VDF_UnMapBufToUser_t)
#define MI_VDF_START_CHN        _IOWR('i', 5, MI_VDF_StartChn_t)
#define MI_VDF_STOP_CHN         _IOWR('i', 6, MI_VDF_StopChn_t)
#define MI_VDF_DESTROY_CHN      _IOWR('i', 7, MI_VDF_DestroyChn_t)
#define MI_VDF_DROP_BUF         _IOWR('i', 8, MI_VDF_DropBuf_t)

#ifndef VDF_BUILD_TIME
#define VDF_BUILD_TIME "2025-12-30_11-19-24"
#endif

#define VDF_MD_OBJ_NUM_MAX 255

#define VDF_CHECK_INITED()               \
    if (!g_stVdfSrcMgr.bInited)          \
    {                                    \
        DBG_ERR("Vdf is not inited!\n"); \
        return MI_ERR_VDF_NOT_INIT;      \
    }

#define VDF_CHECK_CHN(chn)                        \
    if ((chn) < 0 || (chn) >= MI_VDF_CHANNEL_MAX) \
    {                                             \
        DBG_ERR("Chn %d is invalid!\n", chn);     \
        return MI_ERR_VDF_INVALID_CHNID;          \
    }

#define VDF_CHECK_POINTER(ptr)           \
    if (!(ptr))                          \
    {                                    \
        return MI_ERR_VDF_ILLEGAL_PARAM; \
    }

#define VDF_DUMP(fmt, args...) total = MI_VDF_SafeAppend(strBuf, total, fmt, ##args)

MI_MODULE_DEFINE()

MI_VDF_SrcMgr_t    g_stVdfSrcMgr;
MI_VDF_ProcDebug_t g_stVdfProcDebug;

static volatile MI_BOOL gs_bProcThreadExit;

static inline MI_U64 _MI_VDF_GetTimeInMs(void)
{
    CamOsTimespec_t stTime;

    CamOsGetMonotonicTime(&stTime);

    return (stTime.nSec * 1000000 + stTime.nNanoSec / 1000) / 1000;
}

static MI_S32 _MI_VDF_SetBufCnt(MI_VDF_CHANNEL VdfChn, MI_VDF_WorkMode_e mode, MI_U8 cnt)
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 u32Max = E_MI_VDF_WORK_MODE_OD == mode ? MI_VDF_OD_RST_BUF_NUM_MAX : MI_VDF_MD_RST_BUF_NUM_MAX;
    MI_U32 u32Depth = cnt;

    stChnPort.eModId = E_MI_MODULE_ID_VDF;
    stChnPort.u32DevId = 0;
    stChnPort.u32ChnId = VdfChn;
    stChnPort.u32PortId = 0;

    if (u32Depth > u32Max)
    {
        DBG_WRN("The input MD Result Buffer Counter(%d) is out of range, set Default %d\n", cnt, u32Max);
        u32Depth = u32Max;
    }

    return MI_SYS_SetChnOutputPortDepth(0, &stChnPort, u32Depth, u32Depth + 2);
}

static void _MI_VDF_SetInputPortBufExtConf(MDMB_MODE_e mb_size, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    memset(pstBufExtraConf, 0, sizeof(*pstBufExtraConf));
    pstBufExtraConf->u16BufHAlignment = 16;
    switch (mb_size)
    {
        case MDMB_MODE_MB_8x8:
            pstBufExtraConf->u16BufVAlignment = 8;
            break;
        case MDMB_MODE_MB_16x16:
            pstBufExtraConf->u16BufVAlignment = 16;
            break;
        default:
            pstBufExtraConf->u16BufVAlignment = 4;
            break;
    }
}

static MI_S32 _MI_VDF_DebugDumpYuvImage(MI_U8 chnId, const MI_VDF_IMG64_t *pImage, MI_U32 stride, MI_U32 height,
                                        MI_U32 seqNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Size = stride * height * 3 / 2;
    MI_U32 u32Len;
    CamFsFd fd;
    char filename[256] = {0};

    DBG_INFO("chn= %d, size=%d phy= 0x%llx, Va= %p\n", chnId, u32Size, pImage->u64PhyAddr, pImage->pu8VirAddr);

    u32Len = CamOsSnprintf(filename, sizeof(filename), "/%s/Vdf[%d]_Img[%d]_%dx%d_%lld.yuv",
                           g_stVdfProcDebug.DumpImagePath, chnId, seqNum, stride, height, _MI_VDF_GetTimeInMs());
    if (u32Len >= sizeof(filename))
    {
        DBG_WRN("Need %d bytes, but the buffer only has %zu bytes\n", u32Len, sizeof(filename));
    }

    if (CAM_FS_OK != CamFsOpen(&fd, filename, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777))
    {
        DBG_ERR("fail to open file[%s]\n", filename);
        return MI_ERR_VDF_FAILED;
    }

    if (u32Size != CamFsWrite(fd, pImage->pu8VirAddr, u32Size))
    {
        DBG_ERR("CamFsWrite %s failed\n", filename);
        s32Ret = MI_ERR_VDF_FAILED;
    }
    else
    {
        DBG_WRN("dump image[%s] success!\n", filename);
    }
    CamFsClose(fd);

    return s32Ret;
}

void MI_VDF_ComputeFps(MI_U32 CurCnt, MI_FLOAT *Fps, MI_U32 *LastCnt, MI_U64 *DueTime)
{
    MI_U64 u64Now = _MI_VDF_GetTimeInMs();

    if (u64Now >= *DueTime)
    {
        *Fps = (MI_FLOAT)((CurCnt - *LastCnt) * 1000) / (MI_FLOAT)(u64Now - *DueTime + 1000);
        *LastCnt = CurCnt;
        *DueTime = _MI_VDF_GetTimeInMs() + 1000;
    }
}

MI_U32 MI_VDF_SafeAppend(char *str, MI_U32 count, const char *format, ...)
{
    va_list args;
    int len;

    va_start(args, format);
    len = vsnprintf(NULL, 0, format, args);
    va_end(args);
    if (len <= 0)
    {
        DBG_ERR("Formatting error\n");
        return count;
    }

    if (count + len + 1 >= VDF_DUMP_BUFFER_SIZE)
    {
        DBG_WRN("Need %u bytes, but the buffer only has %u bytes\n", count + len + 1, VDF_DUMP_BUFFER_SIZE);
        if (count + 1 >= VDF_DUMP_BUFFER_SIZE)
        {
            return count;
        }
        if (count + len + 1 > VDF_DUMP_BUFFER_SIZE)
        {
            len = VDF_DUMP_BUFFER_SIZE - count - 1;
        }
    }

    va_start(args, format);
    if (vsnprintf(str + count, len + 1, format, args) < 0)
    {
        DBG_ERR("data format is abnormal\n");
    }
    va_end(args);

    return count + len;
}

MI_S32 MI_VDF_OnDumpVdfAllAttr(MI_U32 u32DevId, void *pUsrData)
{
    char *strBuf = (char *)pUsrData;
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_U32 u32ChnId, i;
    MI_U32 total = 0;

    assert(pUsrData);
    memset(strBuf, 0, VDF_DUMP_BUFFER_SIZE);

    VDF_DUMP("\n------------------------------- ** Dump all private info for VDF ** ---------------------------------\n");
    VDF_DUMP("%14s%25s\n", "VDF Verison:", g_stVdfSrcMgr.version);

    VDF_DUMP("\n------------------------------- Dump DEV info for VDF ---------------------------------------\n");
    VDF_DUMP("%10s%15s%15s%15s\n", "bInited", "MDEnable", "ODEnable", "VGEnable");
    VDF_DUMP("%10d%15d%15d%15d\n", g_stVdfSrcMgr.bInited, g_stVdfSrcMgr.bRunMode[E_MI_VDF_WORK_MODE_MD],
             g_stVdfSrcMgr.bRunMode[E_MI_VDF_WORK_MODE_OD], g_stVdfSrcMgr.bRunMode[E_MI_VDF_WORK_MODE_VG]);

    VDF_DUMP("\n--------------------- CHN common info for VDF only dump created chn -------------------------\n");
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
        {
            VDF_DUMP("%10s%15s%15s%15s%15s%15s\n", "ChnId", "eStatus", "phandle", "FrameCnt", "FrameInv", "YImgSize");
            VDF_DUMP("%8d%15d%15p%15d%15d%15d\n", u32ChnId, pstChnInfo->eStatus, pstChnInfo->phandle,
                     pstChnInfo->u8FrameCnt, pstChnInfo->u8FrameInterval, pstChnInfo->u32YImageSize);
        }
    }

    VDF_DUMP("\n--------------------- Calc info for VDF only dump created chn -------------------------\n");
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
        {
            VDF_DUMP("%10s%15s%18s%15s%15s%9s%15s\n", "ChnId", "CalcGetCnt", "CalcGetFailCnt", "CalcDropCnt",
                     "CalcDoneCnt", "Fps", "AlgoTime");
            VDF_DUMP("%8d%13d%16d%16d%15d%15.2f%10lld\n", u32ChnId, pstChnInfo->stCalcCntInfo.u32CalcGetCnt,
                     pstChnInfo->stCalcCntInfo.u32CalcGetFailCnt, pstChnInfo->stCalcCntInfo.u32CalcDropCnt,
                     pstChnInfo->stCalcCntInfo.u32CalcDoneCnt, pstChnInfo->stCalcCntInfo.u32CalcFps,
                     pstChnInfo->stCalcCntInfo.u64AlgoTime);
        }
    }

    VDF_DUMP("\n--------------------- Rst info for VDF only dump created chn -------------------------\n");
    for (u32ChnId = 0; u32ChnId < MI_VDF_CHANNEL_MAX; u32ChnId++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[u32ChnId];
        if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
        {
            VDF_DUMP("%10s%15s%18s%15s%15s\n", "ChnId", "RstGetCnt", "RstGetFailCnt", "RstDropCnt", "RstPutCnt");
            VDF_DUMP("%8d%13d%15d%17d%16d\n", u32ChnId, pstChnInfo->stRstCntInfo.u32RstGetCnt,
                     pstChnInfo->stRstCntInfo.u32RstGetFailCnt, pstChnInfo->stRstCntInfo.u32RstDropCnt,
                     pstChnInfo->stRstCntInfo.u32RstPutCnt);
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

    return MI_SUCCESS;
}

MI_S32 MI_VDF_OnHelp(MI_U32 u32DevId, void *pUsrData)
{
    char *strBuf = (char *)pUsrData;
    MI_U32 total = 0;

    assert(pUsrData);
    memset(strBuf, 0, VDF_DUMP_BUFFER_SIZE);

    VDF_DUMP("\n--------------------------------- ** MI_VDF_OnHelp start ** --------------------------------\n");
    VDF_DUMP("\n%s\n%s\n", "CMD:   help", "   Sample: echo help > /proc/mi_modules/mi_vdf/mi_vdf0");
    VDF_DUMP("\n%s\n%s\n%s\n%s\n", "CMD:   en_workmode", "   Param1: [md/od/vg]", "   Param2:[0-1] 0-disable 1-enable",
             "   Sample: echo en_workmode md 1 > /proc/mi_modules/mi_vdf/mi_vdf0");
    VDF_DUMP("\n%s\n%s\n%s\n%s\n", "CMD:   en_chn", "   Param1:[chnId] chnId 0-15", "   Param2:[0-1]  0-disable  1-enable",
             "   Sample: echo en_chn 0 1 > /proc/mi_modules/mi_vdf/mi_vdf0");
    VDF_DUMP("\n%s\n%s\n%s\n%s\n%s\n", "CMD:   dump_image", "   Param1:[chnId] chnId 0-15",
             "   Param2:[dumpNum]  0-xxxx", "   Param3:[dumpPath] yourPath",
             "   Sample: echo dump_image 0 10 /mnt > /proc/mi_modules/mi_vdf/mi_vdf0");
    VDF_DUMP("\n---------------------------------- ** MI_VDF_OnHelp end ** ---------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_PrintBadCommand(const char *name, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN])
{
    MI_U8 i;

    CamOsPrintf("Unsupport command. count: %d, %s: [", argc, name);
    for (i = 0; i < argc; i++)
    {
        CamOsPrintf(" %s", argv[i]);
    }
    CamOsPrintf("]\n");

    return MI_ERR_VDF_ILLEGAL_PARAM;
}

MI_S32 MI_VDF_CmdWorkModeEnable(MI_U32 u32DevId, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN])
{
    MI_VDF_WorkMode_e enWorkMode = E_MI_VDF_WORK_MODE_MAX;
    MI_VDF_CHANNEL VdfChn;
    MI_BOOL bEnable;

    if (3 != argc)
    {
        return _MI_VDF_PrintBadCommand("commond", argc, argv);
    }

    bEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (!memcmp(argv[1], "md", 2) || !memcmp(argv[1], "MD", 2))
    {
        enWorkMode = E_MI_VDF_WORK_MODE_MD;
    }
    else if (!memcmp(argv[1], "od", 2) || !memcmp(argv[1], "OD", 2))
    {
        enWorkMode = E_MI_VDF_WORK_MODE_OD;
    }
    else if (!memcmp(argv[1], "vg", 2) || !memcmp(argv[1], "VG", 2))
    {
        enWorkMode = E_MI_VDF_WORK_MODE_VG;
    }

    if (!bEnable)
    {
        MI_VDF_Stop(enWorkMode);
        return MI_SUCCESS;
    }

    MI_VDF_Run(enWorkMode);
    for (VdfChn = 0; VdfChn < MI_VDF_CHANNEL_MAX; VdfChn++)
    {
        if (enWorkMode == g_stVdfSrcMgr.stChnInfo[VdfChn].stAttr.enWorkMode
            && E_MI_VDF_STATUS_STOP == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
        {
            MI_VDF_EnableSubWindow(VdfChn, 0, 0, TRUE);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VDF_CmdChnEnable(MI_U32 u32DevId, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN])
{
    MI_VDF_CHANNEL VdfChn;
    MI_U8 u8Enable;

    if (3 != argc)
    {
        return _MI_VDF_PrintBadCommand("commond", argc, argv);
    }

    u8Enable = CamOsStrtoul((char *)argv[2], NULL, 10);
    VdfChn = CamOsStrtoul((char *)argv[1], NULL, 10);
    MI_VDF_EnableSubWindow(VdfChn, 0, 0, u8Enable);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_CmdDumpImage(MI_U32 u32DevId, MI_U8 argc, MI_S8 (*argv)[VDF_CMD_MAX_LEN])
{
    size_t len;
    MI_U32 u32Num, u32ChnId;

    if (4 != argc)
    {
        return _MI_VDF_PrintBadCommand("Commond", argc, argv);
    }

    len = strlen((char *)argv[3]);
    if (len < sizeof(g_stVdfProcDebug.DumpImagePath))
    {
        memcpy(g_stVdfProcDebug.DumpImagePath, argv[3], len + 1);
    }

    u32Num = strtoul((char *)argv[2], NULL, 10);
    if (0 == u32Num)
    {
        return MI_SUCCESS;
    }

    u32ChnId = strtoul((char *)argv[1], NULL, 10);
    if (u32ChnId >= MI_VDF_CHANNEL_MAX)
    {
        DBG_ERR("Chn %d is invalid!\n", u32ChnId);
        return MI_ERR_VDF_INVALID_CHNID;
    }
    g_stVdfProcDebug.u32DumpImageNum[u32ChnId] = u32Num;

    return MI_SUCCESS;
}

static void *_MI_VDF_WaitCallbackThread(void *argu)
{
    MI_VDF_ProcInfo_t *pstProcInfo = (MI_VDF_ProcInfo_t *)argu;
    MI_VDF_Mma_t *pstShareMma = &pstProcInfo->stDebugShareMma;
    volatile MI_VDF_DebugShareInfo_t *pstShareInfo;
    MI_VDF_Mma_t *pstDumpBuf;
    MI_U32 u32DevId = pstProcInfo->u32DevId;
    MI_S32 s32Ret;
    MI_S8 (*argv)[VDF_CMD_MAX_LEN];

    if (MI_SUCCESS != MI_SYS_Mmap(pstShareMma->phyAddr, pstShareMma->u32BufSize, &pstShareMma->pUsrVirAddr, FALSE))
    {
        DBG_ERR("fail to map share mem, phy= %llx!\n", pstShareMma->phyAddr);
        goto EXIT;
    }

    pstShareInfo = (volatile MI_VDF_DebugShareInfo_t *)pstShareMma->pUsrVirAddr;
    pstDumpBuf = (MI_VDF_Mma_t *)&pstShareInfo->stDumpBuf;
    argv = (MI_S8(*)[VDF_CMD_MAX_LEN])pstShareInfo->as8Cmd;
    if (MI_SUCCESS != MI_SYS_Mmap(pstDumpBuf->phyAddr, pstDumpBuf->u32BufSize, &pstDumpBuf->pUsrVirAddr, FALSE))
    {
        DBG_ERR("fail to map dump mem, phy= %llx!\n", pstDumpBuf->phyAddr);
        goto EXIT_UNMAP_DUMP;
    }

    pstShareInfo->bCreate = TRUE;
    do
    {
        if (E_MI_VDF_DBG_STATUS_RUNNING != pstShareInfo->eStatus)
        {
            CamOsMsSleep(20);
            continue;
        }

        switch (pstShareInfo->eEvent)
        {
            case E_MI_VDF_CALLBACK_EVENT_ON_DUMP_DEVATTR:
                s32Ret = MI_VDF_OnDumpVdfAllAttr(u32DevId, pstDumpBuf->pUsrVirAddr);
                break;
            case E_MI_VDF_CALLBACK_EVENT_ONHELP:
                s32Ret = MI_VDF_OnHelp(u32DevId, pstDumpBuf->pUsrVirAddr);
                break;
            case E_MI_VDF_CALLBACK_EVENT_CMDWORKMODEENABLE:
                s32Ret = MI_VDF_CmdWorkModeEnable(u32DevId, pstShareInfo->u8Stringcnt, argv);
                break;
            case E_MI_VDF_CALLBACK_EVENT_CMDCHNENABLE:
                s32Ret = MI_VDF_CmdChnEnable(u32DevId, pstShareInfo->u8Stringcnt, argv);
                break;
            case E_MI_VDF_CALLBACK_EVENT_CMDDUMPIMAGE:
                s32Ret = MI_VDF_CmdDumpImage(u32DevId, pstShareInfo->u8Stringcnt, argv);
                break;
            default:
                DBG_ERR("cmd error!\n");
                s32Ret = MI_ERR_VDF_FAILED;
                break;
        }

        pstShareInfo->eStatus = MI_SUCCESS == s32Ret ? E_MI_VDF_DBG_STATUS_DONE : E_MI_VDF_DBG_STATUS_DROP;
    } while (pstShareInfo->bCreate && !gs_bProcThreadExit);
    pstShareInfo->bCreate = FALSE;

EXIT_UNMAP_DUMP:
    if (pstDumpBuf->pUsrVirAddr)
    {
        MI_SYS_Munmap(pstDumpBuf->pUsrVirAddr, pstDumpBuf->u32BufSize);
    }
EXIT:
    if (pstShareMma->pUsrVirAddr)
    {
        MI_SYS_Munmap(pstShareMma->pUsrVirAddr, pstShareMma->u32BufSize);
    }

    return NULL;
}

static MI_S32 _MI_VDF_SetAttrVg(MI_VDF_VgAttr_t *pstVgAttr)
{
    MI_S32 s32Ret;
    MI_U16 i;

    if ((MI_U32)(MI_S32)pstVgAttr->object_size_thd > 4)
    {
        DBG_ERR("size thd %f is error\n", pstVgAttr->object_size_thd);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    if (pstVgAttr->indoor > 1)
    {
        DBG_ERR("indoor %d is error\n", pstVgAttr->indoor);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    if (VG_VIRTUAL_GATE != pstVgAttr->function_state && VG_REGION_INVASION != pstVgAttr->function_state)
    {
        DBG_ERR("function_state %d is error\n", pstVgAttr->function_state);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    s32Ret = MI_VG_SetObjSizeThd(&pstVgAttr->stVgParamsIn, pstVgAttr->object_size_thd);
    assert(MI_VG_RET_SUCCESS == s32Ret);

    s32Ret = MI_VG_SetScene(&pstVgAttr->stVgParamsIn, pstVgAttr->indoor);
    assert(MI_VG_RET_SUCCESS == s32Ret);

    s32Ret = MI_VG_SetFunction(&pstVgAttr->stVgParamsIn, pstVgAttr->function_state);
    assert(MI_VG_RET_SUCCESS == s32Ret);

    if (VG_VIRTUAL_GATE == pstVgAttr->stVgParamsIn.function_state)
    {
        if (pstVgAttr->line_number < 1 || pstVgAttr->line_number > 4)
        {
            DBG_ERR("line_number %d is error\n", pstVgAttr->line_number);
            return MI_ERR_VDF_ILLEGAL_PARAM;
        }

        s32Ret = MI_VG_SetLineNumber(&pstVgAttr->stVgParamsIn, pstVgAttr->line_number);
        assert(MI_VG_RET_SUCCESS == s32Ret);

        for (i = 0; i < pstVgAttr->line_number; i++)
        {
            s32Ret = MI_VG_SetLineAndDir(&pstVgAttr->stVgParamsIn, &pstVgAttr->line[i], i + 1);
            assert(MI_VG_RET_SUCCESS == s32Ret);
        }
    }
    else
    {
        if ((MI_U32)pstVgAttr->vg_region.region_dir > 2)
        {
            DBG_ERR("region_dir %d is error\n", pstVgAttr->vg_region.region_dir);
            return MI_ERR_VDF_ILLEGAL_PARAM;
        }

        s32Ret = MI_VG_SetRegionAndDir(&pstVgAttr->stVgParamsIn, &pstVgAttr->vg_region);
        assert(MI_VG_RET_SUCCESS == s32Ret);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_SetReslutMd(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_U32 u32Len, MD_HANDLE handle,
                                  MI_VDF_MdAttr_t *pstMdAttr, MI_VDF_ImgStl_t *pstImgSTL)
{
    MI_MD_Result_t *pstMdResult = (MI_MD_Result_t *)pRstBuf;
    MDRST_STATUS_t *pstMdResultStatus;
    MDSAD_DATA_t *pstMdResultSad = NULL;
    MDOBJ_DATA_t *pstMdResultObj;
    MI_U8 *pNext;
    MI_U32 u32Size = 0;
    MI_S32 s32Ret;

    assert(pstImgSTL && handle && pstMdAttr && pRstBuf);
    assert(u32Len == pstMdAttr->u32RstBufSize);

    if (pstMdAttr->stMdStaticParamsIn.md_alg_mode >= MDALG_MODE_BUTT)
    {
        DBG_ERR("work mode %d is error\n", pstMdAttr->stMdStaticParamsIn.md_alg_mode);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    DBG_INFO("Chn= %d, Out_buf= %p\n", VdfChn, pRstBuf);

    pNext = (MI_U8 *)(pstMdResult + 1);
    if (MDALG_MODE_FG != pstMdAttr->stMdStaticParamsIn.md_alg_mode)
    {
        pstMdResultSad = (MDSAD_DATA_t *)pNext;
        pstMdResultSad->paddr = pstMdResultSad + 1;
        pNext = (MI_U8 *)pstMdResultSad->paddr + pstMdAttr->stSubResultSize.u32RstSadLen;

        s32Ret = MI_MD_ComputeImageSAD64(handle, (const MI_MD_IMG64_t *)&pstImgSTL->image, pstMdResultSad);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("Compute SAD error, Chn= %d, ret= %x!\n", VdfChn, s32Ret);
            return MI_ERR_VDF_FAILED;
        }
    }

    pstMdResultObj = (MDOBJ_DATA_t *)pNext;
    pstMdResultObj->astRegion = (MDOBJ_t *)(pstMdResultObj + 1);
    pstMdResultStatus =
        (MDRST_STATUS_t *)((MI_U8 *)pstMdResultObj->astRegion + pstMdAttr->stSubResultSize.u32RstObjLen);

    s32Ret = MI_MD_CCL(handle, &pstMdAttr->ccl_ctrl, pstMdResultObj);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("Compute CCL error, Chn= %d, ret= %x!\n", VdfChn, s32Ret);
        return MI_ERR_VDF_FAILED;
    }

    pstMdResultStatus->paddr = (MI_U8 *)(pstMdResultStatus + 1);
    s32Ret = MI_MD_GetMBResult(handle, pstMdResultStatus->paddr, &u32Size);
    assert(u32Size <= pstMdAttr->stSubResultSize.u32RstStatusLen);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("Get Result error, Chn= %d, ret= %x!\n", VdfChn, s32Ret);
        return MI_ERR_VDF_FAILED;
    }

    pstMdResult->u8Enable = TRUE;
    pstMdResult->u64Pts = pstImgSTL->u64Pts;
    pstMdResult->stSubResultSize = pstMdAttr->stSubResultSize;
    pstMdResult->pstMdResultObj = pstMdResultObj;
    pstMdResult->pstMdResultSad = pstMdResultSad;
    pstMdResult->pstMdResultStatus = pstMdResultStatus;

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_SetReslutOd(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, OD_HANDLE handle,
                                  MI_VDF_OdAttr_t *pstOdAttr, MI_VDF_ImgStl_t *pstImgSTL, MI_S8 s8OdStatus)
{
    MI_OD_Result_t *pstOdResult = (MI_OD_Result_t *)pRstBuf;
    MI_U8 u8Div, i, j;

    assert(pstImgSTL && handle && pstOdAttr && pRstBuf);

    DBG_INFO("Chn= %d, Out_buf= %p\n", VdfChn, pRstBuf);

    switch (pstOdAttr->stOdStaticParamsIn.div)
    {
        case OD_WINDOW_1X1:
            u8Div = 1;
            break;
        case OD_WINDOW_2X2:
            u8Div = 2;
            break;
        case OD_WINDOW_3X3:
            u8Div = 3;
            break;
        default:
            DBG_ERR("Chn= %d, window div %d is error\n", VdfChn, pstOdAttr->stOdStaticParamsIn.div);
            return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    pstOdResult->u8WideDiv = u8Div;
    pstOdResult->u8HightDiv = u8Div;
    for (i = 0; i < u8Div; i++)
    {
        for (j = 0; j < u8Div; j++)
        {
            pstOdResult->u8RgnAlarm[i][j] = MI_OD_GetWindowResult(handle, j, i);
        }
    }

    pstOdResult->u8Enable = TRUE;
    pstOdResult->u64Pts = pstImgSTL->u64Pts;
    pstOdResult->s8OdStatus = s8OdStatus;

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_SetReslutVg(MI_VDF_CHANNEL VdfChn, MI_U8 *pRstBuf, MI_VG_HANDLE handle,
                                  MI_VDF_VgAttr_t *pstVgAttr, MI_VDF_ImgStl_t *pstImgSTL)
{
    MI_S32 s32Ret;

    assert(pstImgSTL && handle && pstVgAttr && pRstBuf);

    DBG_INFO("Chn= %d, Out_buf= %p\n", VdfChn, pRstBuf);

    s32Ret = MI_VG_GetResult(handle, (MI_VG_Result_t *)pRstBuf);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("Get vg result error, Chn= %d, ret= %x!\n", VdfChn, s32Ret);
        return MI_ERR_VDF_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VDF_GetLibVersionInternalCall(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion)
{
    MI_VDF_ChnInfo_t *pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    MI_VgDebug_t stVgDInfo;

    *u32VDFVersion = 0;
    memset(&stVgDInfo, 0, sizeof(stVgDInfo));

    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            *u32VDFVersion = MI_MD_GetLibVersion();
            break;
        case E_MI_VDF_WORK_MODE_OD:
            *u32VDFVersion = MI_OD_GetLibVersion();
            break;
        case E_MI_VDF_WORK_MODE_VG:
            MI_VG_GetDebugInfo(pstChnInfo->phandle, &stVgDInfo);
            *u32VDFVersion = stVgDInfo.version;
            break;
        default:
            DBG_ERR("work mode %d is error!\n", pstChnInfo->stAttr.enWorkMode);
            return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_RunMd(MI_VDF_CHANNEL VdfChn, MD_HANDLE handle, const MI_VDF_IMG64_t *pImage)
{
    DBG_INFO("Chn= %d, handle= %p, In_phy= %llx, In_Va= %p\n", VdfChn, handle, pImage->u64PhyAddr, pImage->pu8VirAddr);

    if (-1 == MI_MD_Run64(handle, (const MI_MD_IMG64_t *)pImage))
    {
        DBG_ERR("Run MD error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_RunOd(MI_VDF_CHANNEL VdfChn, OD_HANDLE handle, const MI_VDF_IMG64_t *pImage, MI_S8 *ps8OdStatus)
{
    MI_S32 s32Ret;

    DBG_INFO("Chn= %d, handle= %p, In_Va= %p, In_phy= %llx\n", VdfChn, handle, pImage->pu8VirAddr, pImage->u64PhyAddr);

    s32Ret = MI_OD_Run64(handle, (const MI_OD_IMG64_t *)pImage);
    if (-1 == s32Ret)
    {
        DBG_ERR("Run OD error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }
    *ps8OdStatus = s32Ret;

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_RunVg(MI_VDF_CHANNEL VdfChn, MI_VG_HANDLE handle, const MI_VDF_IMG64_t *pImage)
{
    MI_S32 s32Ret;

    DBG_INFO("Chn= %d, handle=%p, In_Va= %p, In_phy= %llx\n", VdfChn, handle, pImage->pu8VirAddr, pImage->u64PhyAddr);

    s32Ret = MI_VG_Run(handle, pImage->pu8VirAddr);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("Run VG error, Chn= %d\n", VdfChn);
    }

    return s32Ret;
}

static MI_S32 _MI_VDF_CreateChnMd(MI_VDF_CHANNEL VdfChn, MI_VDF_MdAttr_t *pstMdAttr)
{
    MI_VDF_ChnInfo_t *pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    MI_MD_static_param_t *pstStatic = &pstMdAttr->stMdStaticParamsIn;
    MI_MD_ResultSize_t *pstSize = &pstMdAttr->stSubResultSize;
    MD_HANDLE phandle;
    MI_U32 u32BlockNum;

    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_MD, pstMdAttr->u8MdBufCnt);
    _MI_VDF_SetInputPortBufExtConf(pstStatic->mb_size, &pstChnInfo->stBufExtraConf);
    if (0 != pstStatic->stride % pstChnInfo->stBufExtraConf.u16BufHAlignment)
    {
        DBG_ERR("stride %d is not align up %d", pstStatic->stride, pstChnInfo->stBufExtraConf.u16BufHAlignment);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    phandle = MI_MD_Init(pstStatic, &pstMdAttr->stMdDynamicParamsIn);
    if (!phandle)
    {
        DBG_ERR("MD initial error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo->phandle = phandle;
    pstChnInfo->u8FrameInterval = pstMdAttr->u8VDFIntvl;

    u32BlockNum = (pstStatic->width >> (pstStatic->mb_size + 2)) * (pstStatic->height >> (pstStatic->mb_size + 2));
    switch (pstStatic->md_alg_mode)
    {
        case MDALG_MODE_FG:
            pstSize->u32RstStatusLen = u32BlockNum;
            pstSize->u32RstSadLen = 0;
            pstSize->u32RstObjLen = VDF_MD_OBJ_NUM_MAX * sizeof(MDOBJ_t);
            pstMdAttr->u32RstBufSize = (sizeof(MI_MD_Result_t) + sizeof(MDRST_STATUS_t) + pstSize->u32RstStatusLen
                                        + sizeof(MDOBJ_DATA_t) + pstSize->u32RstObjLen + 3)
                                       & ~3;
            break;
        case MDALG_MODE_SAD:
        case MDALG_MODE_FRAMEDIFF:
            pstSize->u32RstStatusLen = u32BlockNum;
            pstSize->u32RstSadLen = u32BlockNum * (2 - pstStatic->sad_out_ctrl);
            pstSize->u32RstObjLen = VDF_MD_OBJ_NUM_MAX * sizeof(MDOBJ_t);
            pstMdAttr->u32RstBufSize = (sizeof(MI_MD_Result_t) + sizeof(MDSAD_DATA_t) + pstSize->u32RstSadLen
                                        + sizeof(MDRST_STATUS_t) + pstSize->u32RstStatusLen + sizeof(MDOBJ_DATA_t)
                                        + pstSize->u32RstObjLen + 3)
                                       & ~3;
            break;
        default:
            DBG_ERR("work mode %d is error!\n", pstStatic->md_alg_mode);
            return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_CreateChnOd(MI_VDF_CHANNEL VdfChn, MI_VDF_OdAttr_t *pstOdAttr)
{
    MI_VDF_ChnInfo_t *pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    OD_HANDLE phandle;

    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_OD, pstOdAttr->u8OdBufCnt);
    _MI_VDF_SetInputPortBufExtConf(MDMB_MODE_BUTT, &pstChnInfo->stBufExtraConf);
    if (0 != pstOdAttr->stOdStaticParamsIn.inImgStride % pstChnInfo->stBufExtraConf.u16BufHAlignment)
    {
        DBG_ERR("stride %d is not align up %d", pstOdAttr->stOdStaticParamsIn.inImgStride,
                pstChnInfo->stBufExtraConf.u16BufHAlignment);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    phandle = MI_OD_Init(&pstOdAttr->stOdStaticParamsIn, &pstOdAttr->stOdDynamicParamsIn);
    if (!phandle)
    {
        DBG_ERR("OD initial error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo->phandle = phandle;

    if (MI_SUCCESS != MI_OD_SetAttr(phandle, &pstOdAttr->stOdDynamicParamsIn))
    {
        DBG_ERR("Set OD attribute error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }

    pstOdAttr->u32RstBufSize = sizeof(MI_OD_Result_t);
    pstChnInfo->u8FrameInterval = pstOdAttr->u8VDFIntvl;
    MI_OD_AlarmReset(phandle, 1, 5);

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_CreateChnVg(MI_VDF_CHANNEL VdfChn, MI_VDF_VgAttr_t *pstVgAttr)
{
    MI_VDF_ChnInfo_t *pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    MI_VG_HANDLE phandle;

    _MI_VDF_SetBufCnt(VdfChn, E_MI_VDF_WORK_MODE_VG, pstVgAttr->u8VgBufCnt);
    _MI_VDF_SetInputPortBufExtConf(MDMB_MODE_BUTT, &pstChnInfo->stBufExtraConf);
    if (0 != pstVgAttr->stride % pstChnInfo->stBufExtraConf.u16BufHAlignment)
    {
        DBG_ERR("stride %d is not align up %d", pstVgAttr->stride, pstChnInfo->stBufExtraConf.u16BufHAlignment);
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    if (MI_SUCCESS != _MI_VDF_SetAttrVg(pstVgAttr))
    {
        DBG_ERR("Set VG attribute error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }

    phandle = MI_VG_Init(&pstVgAttr->stVgParamsIn, pstVgAttr->width, pstVgAttr->height);
    if (!phandle)
    {
        DBG_ERR("VG initial error, Chn= %d\n", VdfChn);
        return MI_ERR_VDF_FAILED;
    }

    pstVgAttr->u32RstBufSize = sizeof(MI_VG_Result_t);
    pstChnInfo->phandle = phandle;
    pstChnInfo->u8FrameInterval = pstVgAttr->u8VDFIntvl;

    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_ReleaseAlgo(MI_VDF_ChnInfo_t *pstChnInfo)
{
    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            MI_MD_Uninit(pstChnInfo->phandle);
            break;
        case E_MI_VDF_WORK_MODE_OD:
            MI_OD_Uninit(pstChnInfo->phandle);
            break;
        case E_MI_VDF_WORK_MODE_VG:
            MI_VG_Uninit(pstChnInfo->phandle);
            break;
        default:
            DBG_WRN("work mode %d is error\n", pstChnInfo->stAttr.enWorkMode);
            return MI_ERR_VDF_ILLEGAL_PARAM;
    }
    pstChnInfo->phandle = NULL;

    return MI_SUCCESS;
}

MI_S32 MI_VDF_DropBuf(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_VDF_DropBuf_t stDropBuf;

    stDropBuf.u32DevId = u32DevId;
    stDropBuf.u32ChnId = u32ChnId;

    return MI_SYSCALL(0, MI_VDF_DROP_BUF, &stDropBuf);
}

MI_S32 MI_VDF_MapBuf(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBufInfo,
                     MI_SYS_BufInfo_t *pstOutBufInfo)
{
    MI_VDF_MapBufToUser_t stMapBufToUser;
    MI_S32 s32Ret;

    if (!pstInBufInfo || !pstOutBufInfo)
    {
        return MI_ERR_VDF_FAILED;
    }

    stMapBufToUser.u32DevId = u32DevId;
    stMapBufToUser.u32ChnId = u32ChnId;
    s32Ret = MI_SYSCALL(0, MI_VDF_MAP_BUF_TO_USER, &stMapBufToUser);
    if (MI_SUCCESS == s32Ret)
    {
        memcpy(pstInBufInfo, &stMapBufToUser.stInBufInfo, sizeof(*pstInBufInfo));
        memcpy(pstOutBufInfo, &stMapBufToUser.stOutBufInfo, sizeof(*pstOutBufInfo));
    }

    return s32Ret;
}

MI_S32 MI_VDF_UnMapBuf(MI_U32 u32DevId, MI_U32 u32ChnId, MI_BOOL bDrop)
{
    MI_VDF_UnMapBufToUser_t stUnMapBufToUser;

    stUnMapBufToUser.u32DevId = u32DevId;
    stUnMapBufToUser.u32ChnId = u32ChnId;
    stUnMapBufToUser.bDrop = bDrop;

    return MI_SYSCALL(0, MI_VDF_UNMAP_BUF, &stUnMapBufToUser);
}

static MI_S32 _MI_VDF_CalcFrame(MI_VDF_ChnInfo_t *pstChnInfo, MI_VDF_ImgStl_t *pstImgStl, MI_U8 *pRstBuf,
                                MI_U32 u32Len)
{
    MI_VDF_CHANNEL VdfChn = pstChnInfo->u32ChnId;
    MI_VDF_ChnAttr_t *pstAttr = &pstChnInfo->stAttr;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S8 s8OdStatus = 0;

    switch (pstAttr->enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            s32Ret = _MI_VDF_RunMd(VdfChn, pstChnInfo->phandle, &pstImgStl->image);
            if (MI_SUCCESS != s32Ret && MDALG_MODE_FG == pstAttr->stMdAttr.stMdStaticParamsIn.md_alg_mode)
            {
                break;
            }
            s32Ret = _MI_VDF_SetReslutMd(VdfChn, pRstBuf, u32Len, pstChnInfo->phandle, &pstAttr->stMdAttr, pstImgStl);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("set md result error\n");
            }
            break;
        case E_MI_VDF_WORK_MODE_OD:
            s32Ret = _MI_VDF_RunOd(VdfChn, pstChnInfo->phandle, &pstImgStl->image, &s8OdStatus);
            if (MI_SUCCESS != s32Ret)
            {
                break;
            }
            s32Ret =
                _MI_VDF_SetReslutOd(VdfChn, pRstBuf, pstChnInfo->phandle, &pstAttr->stOdAttr, pstImgStl, s8OdStatus);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("set od result error\n");
            }
            break;
        case E_MI_VDF_WORK_MODE_VG:
            s32Ret = _MI_VDF_RunVg(VdfChn, pstChnInfo->phandle, &pstImgStl->image);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("run vg error\n");
                break;
            }
            s32Ret = _MI_VDF_SetReslutVg(VdfChn, pRstBuf, pstChnInfo->phandle, &pstAttr->stVgAttr, pstImgStl);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("set vg result error\n");
            }
            break;
        default:
            DBG_ERR("work mode %d error\n", pstAttr->enWorkMode);
            break;
    }

    return s32Ret;
}

void *MI_VDF_CalcRstTask(void *argu)
{
    MI_VDF_ChnInfo_t *pstChnInfo = (MI_VDF_ChnInfo_t *)argu;
    MI_VDF_CalcCntInfo_t *pstCnt = &pstChnInfo->stCalcCntInfo;
    MI_U32 u32ChnId = pstChnInfo->u32ChnId;
    MI_U32 u32Stride = 0, u32Height = 0, u32RstBufSize = 0;
    MI_U32 u32LastCnt = 0;
    MI_U64 u64DueTime, u64BeginTime;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDF_ImgStl_t stImageStl;
    MI_SYS_BufInfo_t stInputBufInfo;
    MI_SYS_BufInfo_t stOutputBufInfo;

    memset(&stImageStl, 0, sizeof(stImageStl));
    memset(&stInputBufInfo, 0, sizeof(stInputBufInfo));
    memset(&stOutputBufInfo, 0, sizeof(stOutputBufInfo));

    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            u32Height = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.height;
            u32Stride = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.stride;
            u32RstBufSize = pstChnInfo->stAttr.stMdAttr.u32RstBufSize;
            break;
        case E_MI_VDF_WORK_MODE_OD:
            u32Height = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgH;
            u32Stride = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgStride;
            u32RstBufSize = pstChnInfo->stAttr.stOdAttr.u32RstBufSize;
            break;
        case E_MI_VDF_WORK_MODE_VG:
            u32Height = pstChnInfo->stAttr.stVgAttr.height;
            u32Stride = pstChnInfo->stAttr.stVgAttr.stride;
            u32RstBufSize = pstChnInfo->stAttr.stVgAttr.u32RstBufSize;
            break;
        default:
            DBG_ERR("work mode error\n");
            break;
    }

    pstChnInfo->u32YImageSize = u32Stride * u32Height;
    if (0 == u32RstBufSize)
    {
        DBG_ERR("output size %d is error\n", u32RstBufSize);
        return NULL;
    }

    u64DueTime = _MI_VDF_GetTimeInMs() + 1000;
    while (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
    {
        while (E_MI_VDF_STATUS_START == pstChnInfo->eStatus && g_stVdfSrcMgr.bRunMode[pstChnInfo->stAttr.enWorkMode])
        {
            MI_VDF_ComputeFps(pstCnt->u32CalcGetCnt, &pstCnt->u32CalcFps, &u32LastCnt, &u64DueTime);

            pstChnInfo->u8FrameCnt++;
            if (pstChnInfo->u8FrameInterval)
            {
                if (0 != pstChnInfo->u8FrameCnt % (pstChnInfo->u8FrameInterval + 1))
                {
                    MI_VDF_DropBuf(pstChnInfo->u32DevId, u32ChnId);
                    pstCnt->u32CalcDropCnt++;
                    CamOsMsSleep(2);
                    continue;
                }
                pstChnInfo->u8FrameCnt = 0;
            }

            s32Ret = MI_VDF_MapBuf(pstChnInfo->u32DevId, u32ChnId, &stInputBufInfo, &stOutputBufInfo);
            if (MI_SUCCESS != s32Ret)
            {
                if (MI_ERR_VDF_FAILED == s32Ret)
                {
                    DBG_WRN("chn %d fail to map buf to user!\n", u32ChnId);
                    pstCnt->u32CalcDropCnt++;
                }
                else
                {
                    CamOsMsSleep(10);
                }
                pstCnt->u32CalcGetFailCnt++;
                continue;
            }
            pstCnt->u32CalcGetCnt++;

            DBG_INFO("starting calc, chn= %d, seqNum= %d, In_phy= %llx, In_Vpa= %p, Out_phy= %llx, Out_Vpa= %p\n",
                     u32ChnId, stInputBufInfo.u32SequenceNumber, stInputBufInfo.stFrameData.phyAddr[0],
                     stInputBufInfo.stFrameData.pVirAddr[0], stOutputBufInfo.stRawData.phyAddr,
                     stOutputBufInfo.stRawData.pVirAddr);

            stImageStl.image.pu8VirAddr = stInputBufInfo.stFrameData.pVirAddr[0];
            assert(stImageStl.image.pu8VirAddr);
            stImageStl.image.u64PhyAddr = stInputBufInfo.stFrameData.phyAddr[0];
            stImageStl.u64Pts = stInputBufInfo.u64Pts;

            if (g_stVdfProcDebug.u32DumpImageNum[u32ChnId])
            {
                _MI_VDF_DebugDumpYuvImage(u32ChnId, &stImageStl.image, u32Stride, u32Height,
                                          g_stVdfProcDebug.u32DumpImageNum[u32ChnId]);
                g_stVdfProcDebug.u32DumpImageNum[u32ChnId]--;
            }

            CamOsMutexLock(&g_stVdfSrcMgr.astVdfChnAttrMutex[u32ChnId]);
            u64BeginTime = _MI_VDF_GetTimeInMs();
            s32Ret = _MI_VDF_CalcFrame(pstChnInfo, &stImageStl, stOutputBufInfo.stRawData.pVirAddr,
                                       stOutputBufInfo.stRawData.u32BufSize);
            pstCnt->u64AlgoTime = _MI_VDF_GetTimeInMs() - u64BeginTime;
            CamOsMutexUnlock(&g_stVdfSrcMgr.astVdfChnAttrMutex[u32ChnId]);

            MI_SYS_FlushInvCache(stOutputBufInfo.stRawData.pVirAddr, stOutputBufInfo.stRawData.u32BufSize);
            if (MI_SUCCESS != s32Ret)
            {
                pstCnt->u32CalcDropCnt++;
                MI_VDF_UnMapBuf(pstChnInfo->u32DevId, u32ChnId, TRUE);
                continue;
            }
            pstCnt->u32CalcDoneCnt++;
            MI_VDF_UnMapBuf(pstChnInfo->u32DevId, u32ChnId, FALSE);
        }

        if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
        {
            break;
        }
        CamOsMsSleep(10);
    }

    DBG_INFO("Function Exit, s32Ret= %x\n", s32Ret);

    return NULL;
}

MI_S32 MI_VDF_Init(void)
{
    MI_VDF_RegisterDev_t stRegisterDev;
    MI_S32 s32Ret;
    MI_U32 i;

    if (g_stVdfSrcMgr.bInited)
    {
        DBG_WRN("Vdf had been inited!\n");
        return MI_SUCCESS;
    }

    DBG_INFO("Function In\n");

    CamOsMutexInit(&g_stVdfSrcMgr.stVdfMutex);
    CamOsMutexLock(&g_stVdfSrcMgr.stVdfMutex);
    for (i = 0; i < MI_VDF_CHANNEL_MAX; i++)
    {
        CamOsTsemInit(&g_stVdfSrcMgr.astChnLock[i], 1);
        CamOsMutexInit(&g_stVdfSrcMgr.astVdfChnAttrMutex[i]);
    }
    memset(&g_stVdfProcDebug, 0, sizeof(g_stVdfProcDebug));

    CamOsPrintf("=======================================================================\n");
    CamOsPrintf("===== libmi_vdf.so is running on platform [%s] =====\n", VDF_BUILD_TIME);
    CamOsPrintf("=======================================================================\n");
    CamOsSnprintf((char *)g_stVdfSrcMgr.version, sizeof(g_stVdfSrcMgr.version), "[%s]", VDF_BUILD_TIME);

    memset(&stRegisterDev, 0, sizeof(stRegisterDev));
    stRegisterDev.u32DevId = 0;
    s32Ret = MI_SYSCALL(0, MI_VDF_REGISTER_DEV, &stRegisterDev);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("fail to register dev!\n");
        goto EXIT;
    }

    g_stVdfSrcMgr.stProcInfo.u32DevId = 0;
    memcpy(&g_stVdfSrcMgr.stProcInfo.stDebugShareMma, &stRegisterDev.stDebugShareMma,
           sizeof(g_stVdfSrcMgr.stProcInfo.stDebugShareMma));
    gs_bProcThreadExit = FALSE;
    CamOsThreadCreate(&g_stVdfSrcMgr.stProcInfo.stProcRst, NULL, _MI_VDF_WaitCallbackThread,
                      &g_stVdfSrcMgr.stProcInfo);
    CamOsThreadSetName(g_stVdfSrcMgr.stProcInfo.stProcRst, "vdf_proc_thread");
    g_stVdfSrcMgr.bInited = TRUE;

EXIT:
    CamOsMutexUnlock(&g_stVdfSrcMgr.stVdfMutex);
    DBG_INFO("Function Exit, s32Ret= %x\n", s32Ret);

    return s32Ret;
}

MI_S32 MI_VDF_Uninit(void)
{
    MI_VDF_UnRegisterDev_t stUnRegDev;
    MI_VDF_DebugShareInfo_t *pstShareInfo;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    DBG_INFO("Function In\n");

    if (!g_stVdfSrcMgr.bInited)
    {
        DBG_WRN("Vdf is not inited!\n");
        return MI_SUCCESS;
    }

    CamOsMutexLock(&g_stVdfSrcMgr.stVdfMutex);
    for (i = 0; i < MI_VDF_CHANNEL_MAX; i++)
    {
        s32Ret = MI_VDF_DestroyChn(i);
        if (MI_SUCCESS != s32Ret)
        {
            goto EXIT;
        }
    }
    CamOsMutexUnlock(&g_stVdfSrcMgr.stVdfMutex);

    if (g_stVdfSrcMgr.stProcInfo.stProcRst)
    {
        gs_bProcThreadExit = TRUE;
        pstShareInfo = g_stVdfSrcMgr.stProcInfo.stDebugShareMma.pUsrVirAddr;
        if (pstShareInfo)
        {
            pstShareInfo->bCreate = FALSE;
        }
        CamOsThreadJoin(g_stVdfSrcMgr.stProcInfo.stProcRst);
    }

    CamOsMutexLock(&g_stVdfSrcMgr.stVdfMutex);
    for (i = 0; i < MI_VDF_CHANNEL_MAX; i++)
    {
        CamOsTsemDeinit(&g_stVdfSrcMgr.astChnLock[i]);
        CamOsMutexDestroy(&g_stVdfSrcMgr.astVdfChnAttrMutex[i]);
    }

    stUnRegDev.u32DevId = 0;
    s32Ret = MI_SYSCALL(0, MI_VDF_UNREGISTER_DEV, &stUnRegDev);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("fail to unregister dev!\n");
        goto EXIT;
    }

    g_stVdfSrcMgr.bInited = FALSE;
    CamOsMutexUnlock(&g_stVdfSrcMgr.stVdfMutex);
    CamOsMutexDestroy(&g_stVdfSrcMgr.stVdfMutex);
    memset(&g_stVdfSrcMgr, 0, sizeof(g_stVdfSrcMgr));

    return MI_SUCCESS;

EXIT:
    DBG_INFO("Function Exit, s32Ret= %x\n", s32Ret);
    CamOsMutexUnlock(&g_stVdfSrcMgr.stVdfMutex);

    return s32Ret;
}

MI_S32 MI_VDF_CreateChn(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_VDF_CreateChn_t stCreateChn;
    MI_S32 s32Ret = MI_SUCCESS;
    char as8Name[32] = {0};

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(pstAttr);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    memset(&stCreateChn, 0, sizeof(stCreateChn));
    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY != pstChnInfo->eStatus)
    {
        DBG_WRN("Chn %d has been created, eStatus:%d\n", VdfChn, pstChnInfo->eStatus);
        goto EXIT;
    }

    memset(pstChnInfo, 0, sizeof(*pstChnInfo));
    pstChnInfo->u32DevId = 0;
    pstChnInfo->u32ChnId = VdfChn;
    memcpy(&pstChnInfo->stAttr, pstAttr, sizeof(pstChnInfo->stAttr));

    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            s32Ret = _MI_VDF_CreateChnMd(VdfChn, &pstChnInfo->stAttr.stMdAttr);
            if (MI_SUCCESS != s32Ret)
            {
                goto EXIT_FAIL;
            }
            stCreateChn.stInputPortAttr.u32Width = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.width;
            stCreateChn.stInputPortAttr.u32Height = pstChnInfo->stAttr.stMdAttr.stMdStaticParamsIn.height;
            stCreateChn.stOutputPortAttr.u32Size = pstChnInfo->stAttr.stMdAttr.u32RstBufSize;
            MI_VDF_GetLibVersionInternalCall(VdfChn, &g_stVdfSrcMgr.u32MdVersion);
            break;
        case E_MI_VDF_WORK_MODE_OD:
            s32Ret = _MI_VDF_CreateChnOd(VdfChn, &pstChnInfo->stAttr.stOdAttr);
            if (MI_SUCCESS != s32Ret)
            {
                goto EXIT_FAIL;
            }
            stCreateChn.stInputPortAttr.u32Width = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgW;
            stCreateChn.stInputPortAttr.u32Height = pstChnInfo->stAttr.stOdAttr.stOdStaticParamsIn.inImgH;
            stCreateChn.stOutputPortAttr.u32Size = pstChnInfo->stAttr.stOdAttr.u32RstBufSize;
            MI_VDF_GetLibVersionInternalCall(VdfChn, &g_stVdfSrcMgr.u32OdVersion);
            break;
        case E_MI_VDF_WORK_MODE_VG:
            s32Ret = _MI_VDF_CreateChnVg(VdfChn, &pstChnInfo->stAttr.stVgAttr);
            if (MI_SUCCESS != s32Ret)
            {
                goto EXIT_FAIL;
            }
            stCreateChn.stInputPortAttr.u32Width = pstChnInfo->stAttr.stVgAttr.width;
            stCreateChn.stInputPortAttr.u32Height = pstChnInfo->stAttr.stVgAttr.height;
            stCreateChn.stOutputPortAttr.u32Size = pstChnInfo->stAttr.stVgAttr.u32RstBufSize;
            MI_VDF_GetLibVersionInternalCall(VdfChn, &g_stVdfSrcMgr.u32VgVersion);
            break;
        default:
            DBG_ERR("work mode %d is error!\n", pstChnInfo->stAttr.enWorkMode);
            s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
            goto EXIT_FAIL;
    }

    stCreateChn.u32DevId = pstChnInfo->u32DevId;
    stCreateChn.u32ChnId = pstChnInfo->u32ChnId;
    stCreateChn.stOutputPortAttr.eBufType = E_MI_SYS_BUFDATA_RAW;
    s32Ret = MI_SYSCALL(0, MI_VDF_CREATE_CHN, &stCreateChn);
    if (MI_SUCCESS != s32Ret)
    {
        goto EXIT_FAIL;
    }

    pstChnInfo->eStatus = E_MI_VDF_STATUS_CREATED;
    CamOsSnprintf(as8Name, sizeof(as8Name), "Chn%d_VdfCalcRst", VdfChn);
    CamOsThreadCreate(&g_stVdfSrcMgr.stVdfCalcRst[VdfChn], NULL, MI_VDF_CalcRstTask, pstChnInfo);
    CamOsThreadSetName(g_stVdfSrcMgr.stVdfCalcRst[VdfChn], as8Name);
    goto EXIT;

EXIT_FAIL:
    DBG_ERR("fail to create chn %d\n", VdfChn);
    if (pstChnInfo->phandle)
    {
        _MI_VDF_ReleaseAlgo(pstChnInfo);
    }
EXIT:
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);

    return s32Ret;
}

MI_S32 MI_VDF_DestroyChn(MI_VDF_CHANNEL VdfChn)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_VDF_DestroyChn_t stDestroyChn;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
    {
        CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);
        return MI_SUCCESS;
    }

    if (E_MI_VDF_STATUS_START == pstChnInfo->eStatus)
    {
        DBG_ERR("chn %d is starting, stop first please!\n", VdfChn);
        s32Ret = MI_ERR_VDF_CHN_NOT_STOPED;
        goto EXIT;
    }

    pstChnInfo->eStatus = E_MI_VDF_STATUS_DESTROY;
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    CamOsThreadJoin(g_stVdfSrcMgr.stVdfCalcRst[VdfChn]);
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);

    if (pstChnInfo->pstPortBufRes)
    {
        MI_SYS_Munmap(pstChnInfo->pstPortBufRes, sizeof(*pstChnInfo->pstPortBufRes));
    }

    stDestroyChn.u32DevId = pstChnInfo->u32DevId;
    stDestroyChn.u32ChnId = VdfChn;
    s32Ret = MI_SYSCALL(0, MI_VDF_DESTROY_CHN, &stDestroyChn);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_ERR("fail to destroy chn %d\n", VdfChn);
        goto EXIT;
    }

    s32Ret = _MI_VDF_ReleaseAlgo(pstChnInfo);

EXIT:
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDF_SetChnAttr(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(pstAttr);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (pstChnInfo->stAttr.enWorkMode != pstAttr->enWorkMode)
    {
        DBG_ERR("Chn %d has been created in enWorkMode(%d), but the pstAttr->enWorkMode is (%d), stop!!! \n", VdfChn,
                pstChnInfo->stAttr.enWorkMode, pstAttr->enWorkMode);
        s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
    {
        DBG_ERR("chn %d has been destroyed!\n", VdfChn);
        s32Ret = MI_ERR_VDF_FAILED;
        goto EXIT;
    }

    CamOsMutexLock(&g_stVdfSrcMgr.astVdfChnAttrMutex[VdfChn]);
    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        {
            MI_MD_param_t stMdDynamicParam = pstAttr->stMdAttr.stMdDynamicParamsIn;

            if (MI_SUCCESS != MI_MD_SetParam(pstChnInfo->phandle, &stMdDynamicParam))
            {
                DBG_ERR("Set MD param error! In: sensitivity=%u, learn_rate=%u, md_thr=%u, obj_num_max=%u\n",
                        stMdDynamicParam.sensitivity, stMdDynamicParam.learn_rate, stMdDynamicParam.md_thr,
                        stMdDynamicParam.obj_num_max);
                s32Ret = MI_ERR_VDF_FAILED;
                break;
            }
            pstChnInfo->stAttr.stMdAttr.stMdDynamicParamsIn = pstAttr->stMdAttr.stMdDynamicParamsIn;
            break;
        }
        case E_MI_VDF_WORK_MODE_OD:
        {
            MI_OD_param_t stOdDynamicParam = pstAttr->stOdAttr.stOdDynamicParamsIn;

            if (MI_SUCCESS != MI_OD_SetAttr(pstChnInfo->phandle, &stOdDynamicParam))
            {
                DBG_ERR("Set OD param error! In: thd_tamper=%u, tamper_blk_thd=%u, min_duration=%u\n",
                        stOdDynamicParam.thd_tamper, stOdDynamicParam.tamper_blk_thd, stOdDynamicParam.min_duration);
                s32Ret = MI_ERR_VDF_FAILED;
                break;
            }
            pstChnInfo->stAttr.stOdAttr.stOdDynamicParamsIn = pstAttr->stOdAttr.stOdDynamicParamsIn;
            break;
        }
        case E_MI_VDF_WORK_MODE_VG:
        {
            MI_VDF_VgAttr_t stVgAttr = pstAttr->stVgAttr;
            MI_VG_HANDLE phandle;

            s32Ret = _MI_VDF_SetAttrVg(&stVgAttr);
            if (MI_SUCCESS != s32Ret)
            {
                DBG_ERR("Set VG attribute error, Chn= %d\n", VdfChn);
                break;
            }

            phandle = MI_VG_Init(&stVgAttr.stVgParamsIn, stVgAttr.width, stVgAttr.height);
            if (!phandle)
            {
                DBG_ERR("VG initial error\n");
                s32Ret = MI_ERR_VDF_FAILED;
                break;
            }

            MI_VG_Uninit(pstChnInfo->phandle);
            pstChnInfo->phandle = phandle;
            stVgAttr.u32RstBufSize = sizeof(MI_VG_Result_t);
            pstChnInfo->stAttr.stVgAttr = stVgAttr;
            break;
        }
        default:
            DBG_WRN("work mode %d is error!\n", pstChnInfo->stAttr.enWorkMode);
            s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }
    CamOsMutexUnlock(&g_stVdfSrcMgr.astVdfChnAttrMutex[VdfChn]);

EXIT:
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDF_GetChnAttr(MI_VDF_CHANNEL VdfChn, MI_VDF_ChnAttr_t *pstAttr)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(pstAttr);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
    {
        DBG_ERR("chn %d has been destroyed!\n", VdfChn);
        s32Ret = MI_ERR_VDF_FAILED;
        goto EXIT;
    }

    CamOsMutexLock(&g_stVdfSrcMgr.astVdfChnAttrMutex[VdfChn]);
    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        {
            MI_MD_param_t stMdDynamicParam;

            memset(&stMdDynamicParam, 0, sizeof(stMdDynamicParam));
            if (MI_SUCCESS != MI_MD_GetParam(pstChnInfo->phandle, &stMdDynamicParam))
            {
                DBG_ERR("fail to get Chn %d Parames!\n", VdfChn);
                s32Ret = MI_ERR_VDF_FAILED;
                break;
            }
            pstAttr->enWorkMode = pstChnInfo->stAttr.enWorkMode;
            pstAttr->stMdAttr.stMdDynamicParamsIn = stMdDynamicParam;
            break;
        }
        case E_MI_VDF_WORK_MODE_OD:
        {
            MI_OD_param_t stOdDynamicParam;

            memset(&stOdDynamicParam, 0, sizeof(stOdDynamicParam));
            if (MI_SUCCESS != MI_OD_GetAttr(pstChnInfo->phandle, &stOdDynamicParam))
            {
                DBG_ERR("fail to get Chn %d Parames!\n", VdfChn);
                s32Ret = MI_ERR_VDF_FAILED;
                break;
            }
            pstAttr->enWorkMode = pstChnInfo->stAttr.enWorkMode;
            pstAttr->stOdAttr.stOdDynamicParamsIn = stOdDynamicParam;
            break;
        }
        case E_MI_VDF_WORK_MODE_VG:
            memcpy(pstAttr, &pstChnInfo->stAttr, sizeof(*pstAttr));
            break;
        default:
            DBG_ERR("work mode %d is error\n", pstChnInfo->stAttr.enWorkMode);
            s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }
    CamOsMutexUnlock(&g_stVdfSrcMgr.astVdfChnAttrMutex[VdfChn]);

EXIT:
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDF_EnableSubWindow(MI_VDF_CHANNEL VdfChn, MI_U8 u8Col, MI_U8 u8Row, MI_U8 u8Enable)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_VDF_StartChn_t stStartChn;
    MI_VDF_StopChn_t stStopChn;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
    {
        DBG_ERR("chn %d has been destroyed!\n", VdfChn);
        s32Ret = MI_ERR_VDF_FAILED;
        goto EXIT;
    }

    if (!g_stVdfSrcMgr.bRunMode[pstChnInfo->stAttr.enWorkMode])
    {
        DBG_ERR("mode %d is not run, chn= %d\n", pstChnInfo->stAttr.enWorkMode, VdfChn);
        s32Ret = MI_ERR_VDF_FAILED;
        goto EXIT;
    }

    if (u8Enable)
    {
        stStartChn.u32DevId = 0;
        stStartChn.u32ChnId = VdfChn;
        stStartChn.stBufExtraConf = pstChnInfo->stBufExtraConf;
        if (MI_SUCCESS != MI_SYSCALL(0, MI_VDF_START_CHN, &stStartChn))
        {
            DBG_ERR("fail to start chn %d\n", VdfChn);
            s32Ret = MI_ERR_VDF_FAILED;
            goto EXIT;
        }
        pstChnInfo->eStatus = E_MI_VDF_STATUS_START;
    }
    else
    {
        stStopChn.u32DevId = 0;
        stStopChn.u32ChnId = VdfChn;
        if (MI_SUCCESS != MI_SYSCALL(0, MI_VDF_STOP_CHN, &stStopChn))
        {
            DBG_ERR("fail to disbale chn %d\n", VdfChn);
            s32Ret = MI_ERR_VDF_FAILED;
            goto EXIT;
        }
        pstChnInfo->eStatus = E_MI_VDF_STATUS_STOP;
        memset(&pstChnInfo->stCalcCntInfo, 0, sizeof(pstChnInfo->stCalcCntInfo));
    }

    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            pstChnInfo->stAttr.stMdAttr.u8Enable = u8Enable;
            break;
        case E_MI_VDF_WORK_MODE_OD:
            pstChnInfo->stAttr.stOdAttr.u8Enable = u8Enable;
            break;
        case E_MI_VDF_WORK_MODE_VG:
            pstChnInfo->stAttr.stVgAttr.u8Enable = u8Enable;
            break;
        default:
            DBG_ERR(" WorkMode %d is error!\n", pstChnInfo->stAttr.enWorkMode);
            s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT:
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDF_Run(MI_VDF_WorkMode_e enWorkMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    DBG_INFO("Function In\n");

    CamOsMutexLock(&g_stVdfSrcMgr.stVdfMutex);
    if (enWorkMode < E_MI_VDF_WORK_MODE_MAX)
    {
        g_stVdfSrcMgr.bRunMode[enWorkMode] = TRUE;
    }
    else
    {
        DBG_ERR("work mode %d is error\n", enWorkMode);
        s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

    DBG_INFO("Function Exit, s32Ret= %x\n", s32Ret);
    CamOsMutexUnlock(&g_stVdfSrcMgr.stVdfMutex);

    return s32Ret;
}

MI_S32 MI_VDF_Stop(MI_VDF_WorkMode_e enWorkMode)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_VDF_CHANNEL VdfChn;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    DBG_INFO("Function In\n");

    CamOsMutexLock(&g_stVdfSrcMgr.stVdfMutex);
    for (VdfChn = 0; VdfChn < MI_VDF_CHANNEL_MAX; VdfChn++)
    {
        pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
        if (enWorkMode != pstChnInfo->stAttr.enWorkMode || E_MI_VDF_STATUS_START != pstChnInfo->eStatus)
        {
            continue;
        }

        s32Ret = MI_VDF_EnableSubWindow(VdfChn, 0, 0, FALSE);
        if (MI_SUCCESS != s32Ret)
        {
            DBG_ERR("fail to disable chn %d\n", VdfChn);
            goto EXIT;
        }
        pstChnInfo->eStatus = E_MI_VDF_STATUS_STOP;
    }

    if (enWorkMode < E_MI_VDF_WORK_MODE_MAX)
    {
        g_stVdfSrcMgr.bRunMode[enWorkMode] = FALSE;
    }
    else
    {
        DBG_ERR("work mode %d is error\n", enWorkMode);
        s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
    }

EXIT:
    DBG_INFO("Function Exit, s32Ret= %x\n", s32Ret);
    CamOsMutexUnlock(&g_stVdfSrcMgr.stVdfMutex);

    return s32Ret;
}

static MI_S32 _MI_VDF_GetResultMd(MI_MD_Result_t *pstMdResult, const MI_SYS_RawData_t *pstRawData,
                                  const MI_VDF_MdAttr_t *pstMdAttr)
{
    MI_U8 *pRstBuf = pstRawData->pVirAddr;

    if (pstRawData->u32BufSize != pstMdAttr->u32RstBufSize)
    {
        DBG_ERR("size is not equal, out= %d, algo= %d\n", pstRawData->u32BufSize, pstMdAttr->u32RstBufSize);
        return MI_ERR_VDF_FAILED;
    }

    if (pstMdAttr->stMdStaticParamsIn.md_alg_mode >= MDALG_MODE_BUTT)
    {
        return MI_ERR_VDF_ILLEGAL_PARAM;
    }

    memcpy(pstMdResult, pRstBuf, sizeof(*pstMdResult));
    if (memcmp(&pstMdResult->stSubResultSize, &pstMdAttr->stSubResultSize, sizeof(pstMdResult->stSubResultSize)))
    {
        DBG_ERR("size is not equal,  out= (%d, %d, %d), algo= (%d, %d, %d)\n",
                pstMdResult->stSubResultSize.u32RstObjLen, pstMdResult->stSubResultSize.u32RstSadLen,
                pstMdResult->stSubResultSize.u32RstStatusLen, pstMdAttr->stSubResultSize.u32RstObjLen,
                pstMdAttr->stSubResultSize.u32RstSadLen, pstMdAttr->stSubResultSize.u32RstStatusLen);
        memset(pstMdResult, 0, sizeof(*pstMdResult));
        return MI_ERR_VDF_FAILED;
    }

    pRstBuf += sizeof(MI_MD_Result_t);
    if (MDALG_MODE_FG != pstMdAttr->stMdStaticParamsIn.md_alg_mode)
    {
        pstMdResult->pstMdResultSad = (MDSAD_DATA_t *)pRstBuf;
        pstMdResult->pstMdResultSad->paddr = pstMdResult->pstMdResultSad + 1;
        pRstBuf += sizeof(MDSAD_DATA_t) + pstMdResult->stSubResultSize.u32RstSadLen;
    }
    else
    {
        pstMdResult->pstMdResultSad = NULL;
    }

    pstMdResult->pstMdResultObj = (MDOBJ_DATA_t *)pRstBuf;
    pstMdResult->pstMdResultObj->astRegion = (MDOBJ_t *)(pstMdResult->pstMdResultObj + 1);
    pRstBuf += sizeof(MDOBJ_DATA_t) + pstMdResult->stSubResultSize.u32RstObjLen;
    pstMdResult->pstMdResultStatus = (MDRST_STATUS_t *)pRstBuf;
    pstMdResult->pstMdResultStatus->paddr = pRstBuf + sizeof(MDRST_STATUS_t);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_GetResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult, MI_S32 s32MilliSec)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_RawData_t *pstRawData = &stBufInfo.stRawData;
    MI_SYS_BUF_HANDLE hBufHandle = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(pstVdfResult);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_START != pstChnInfo->eStatus)
    {
        DBG_INFO("Chn %d is not started, status= %d\n", VdfChn, pstChnInfo->eStatus);
        s32Ret = MI_ERR_VDF_CHN_NOT_STARTED;
        goto EXIT;
    }

    stChnPort.eModId = E_MI_MODULE_ID_VDF;
    stChnPort.u32DevId = pstChnInfo->u32DevId;
    stChnPort.u32ChnId = VdfChn;
    stChnPort.u32PortId = 0;
    s32Ret = MI_SYS_ChnOutputPortGetBuf(&stChnPort, &stBufInfo, &hBufHandle);
    if (MI_SUCCESS != s32Ret)
    {
        DBG_INFO("fail to get output buf\n");
        pstChnInfo->stRstCntInfo.u32RstGetFailCnt++;
        goto EXIT;
    }
    pstChnInfo->stRstCntInfo.u32RstGetCnt++;

    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
            s32Ret = _MI_VDF_GetResultMd(&pstVdfResult->stMdResult, pstRawData, &pstChnInfo->stAttr.stMdAttr);
            break;
        case E_MI_VDF_WORK_MODE_OD:
            if (pstRawData->u32BufSize != pstChnInfo->stAttr.stOdAttr.u32RstBufSize)
            {
                DBG_ERR("size is not equal, out= %d, algo= %d\n", pstRawData->u32BufSize,
                        pstChnInfo->stAttr.stOdAttr.u32RstBufSize);
                s32Ret = MI_ERR_VDF_FAILED;
            }
            memcpy(&pstVdfResult->stOdResult, pstRawData->pVirAddr, sizeof(pstVdfResult->stOdResult));
            break;
        case E_MI_VDF_WORK_MODE_VG:
            if (pstRawData->u32BufSize != pstChnInfo->stAttr.stVgAttr.u32RstBufSize)
            {
                DBG_ERR("size is not equal, out= %d, algo= %d\n", pstRawData->u32BufSize,
                        pstChnInfo->stAttr.stVgAttr.u32RstBufSize);
                s32Ret = MI_ERR_VDF_FAILED;
            }
            memcpy(&pstVdfResult->stVgResult, pstRawData->pVirAddr, sizeof(pstVdfResult->stVgResult));
            break;
        default:
            DBG_ERR("work mode %d is error!\n", pstChnInfo->stAttr.enWorkMode);
            s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

    if (MI_SUCCESS == s32Ret)
    {
        pstVdfResult->handle = hBufHandle;
    }
    else
    {
        MI_SYS_ChnOutputPortPutBuf(hBufHandle);
        pstChnInfo->stRstCntInfo.u32RstDropCnt++;
    }

EXIT:
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);

    return s32Ret;
}

MI_S32 MI_VDF_PutResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult)
{
    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(pstVdfResult);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (pstVdfResult->handle)
    {
        MI_SYS_ChnOutputPortPutBuf(pstVdfResult->handle);
        g_stVdfSrcMgr.stChnInfo[VdfChn].stRstCntInfo.u32RstPutCnt++;
    }
    else
    {
        DBG_ERR("Result handle is NULL!\n");
    }

    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, MI_SUCCESS);
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);

    return MI_SUCCESS;
}

MI_S32 MI_VDF_GetLibVersion(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion)
{
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(u32VDFVersion);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == g_stVdfSrcMgr.stChnInfo[VdfChn].eStatus)
    {
        DBG_ERR("Chn %d had been destroyed\n", VdfChn);
        s32Ret = MI_ERR_VDF_FAILED;
    }
    else
    {
        MI_VDF_GetLibVersionInternalCall(VdfChn, u32VDFVersion);
    }

    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);

    return s32Ret;
}

static void _MI_VDF_PrintPoints(const char *name, const MI_VG_Point_t *pstPoint)
{
    MI_U32 i;

    DBG_INFO("DebugInfo:%s:", name);
    for (i = 0; i < 4; i++)
    {
        DBG_INFO("[%d](%d,%d)", i, pstPoint[i].x, pstPoint[i].y);
    }
    DBG_INFO(")\n");
}

MI_S32 MI_VDF_GetDebugInfo(MI_VDF_CHANNEL VdfChn, MI_VDF_DebugInfo_t *pstDebugInfo)
{
    MI_VDF_ChnInfo_t *pstChnInfo;
    MI_VgDebug_t *pstVgDInfo;
    MI_S32 s32Ret = MI_SUCCESS;

    VDF_CHECK_INITED();
    VDF_CHECK_CHN(VdfChn);
    VDF_CHECK_POINTER(pstDebugInfo);
    DBG_INFO("Function In, Chn= %d\n", VdfChn);

    pstChnInfo = &g_stVdfSrcMgr.stChnInfo[VdfChn];
    CamOsTsemDown(&g_stVdfSrcMgr.astChnLock[VdfChn]);
    if (E_MI_VDF_STATUS_DESTROY == pstChnInfo->eStatus)
    {
        DBG_ERR("Chn %d had been destroyed\n", VdfChn);
        s32Ret = MI_ERR_VDF_FAILED;
        goto EXIT;
    }

    switch (pstChnInfo->stAttr.enWorkMode)
    {
        case E_MI_VDF_WORK_MODE_MD:
        case E_MI_VDF_WORK_MODE_OD:
            memset(pstDebugInfo, 0, sizeof(*pstDebugInfo));
            pstDebugInfo->enWorkMode = pstChnInfo->stAttr.enWorkMode;
            DBG_WRN("E_MI_VDF_WORK_MODE_(MD/OD) no support!\n");
            break;
        case E_MI_VDF_WORK_MODE_VG:
            memset(pstDebugInfo, 0, sizeof(*pstDebugInfo));
            pstDebugInfo->enWorkMode = pstChnInfo->stAttr.enWorkMode;
            pstVgDInfo = &pstDebugInfo->stVgDebugInfo;
            MI_VG_GetDebugInfo(pstChnInfo->phandle, pstVgDInfo);

            DBG_INFO("DebugInfo:(%d %d %d %d)\n", pstVgDInfo->background_state, pstVgDInfo->version,
                     pstVgDInfo->debug_object_size, pstVgDInfo->debug_state);
            _MI_VDF_PrintPoints("dfp", pstVgDInfo->dfp);
            _MI_VDF_PrintPoints("dsp", pstVgDInfo->dsp);
            _MI_VDF_PrintPoints("dfdp", pstVgDInfo->dfdp);
            _MI_VDF_PrintPoints("dsdp", pstVgDInfo->dsdp);
            break;
        default:
            DBG_ERR("work mode %d is error!\n", pstChnInfo->stAttr.enWorkMode);
            s32Ret = MI_ERR_VDF_ILLEGAL_PARAM;
            break;
    }

EXIT:
    DBG_INFO("FunctionExit, Chn= %d, s32Ret= %x\n", VdfChn, s32Ret);
    CamOsTsemUp(&g_stVdfSrcMgr.astChnLock[VdfChn]);

    return s32Ret;
}
