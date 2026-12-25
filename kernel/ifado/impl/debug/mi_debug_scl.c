#include <linux/kernel.h>
#include <linux/umh.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../scl/hal_common/mhal_vpe.h"
#include "mi_scl_datatype.h"
#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "../scl/hal_common/ifado/hal_scl_platform.h"
#include "../scl/hal_common/ifado/hal_scl_utility.h"
#include "../../linux/init/scl/scl_init.h"
#include "../scl/mi_scl_impl_datatype.h"
#include "mi_rgn_datatype.h"
#include "hal_debug.h"

struct MI_DEBUG_SCL_DumpTask_s
{
    struct CamOsListHead_t DumpTaskList;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
};

typedef struct MI_DEBUG_SCL_DumpTask_s MI_DEBUG_SCL_DumpTask_t;

#define SCL_DUMP_NAME_LEN 128
#define SCL_DUMP_ALL_PORTS 0x7fffffff

typedef struct
{
    struct CamOsListHead_t stList;
    MI_U8 au8FileName[SCL_DUMP_NAME_LEN];
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_SCL_DEV devId;
} MI_DEBUG_SCL_DumpFile_t;

#define SCL_DBGLV_BUF  0x1
#define SCL_DBGLV_DROP 0x2
#define SCL_DBGLV_PTS  0x4
#define SCL_DBGLV_TIME 0x10

MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;
static MI_DEBUG_SCL_DumpTask_t *gp_stDbgSclDumpTask;
static MI_BOOL g_bMultiringMoniter;

static inline MI_U64 _MI_SCL_DEBUG_GetTimeUs(void)
{
    CamOsTimespec_t stTime;

    CamOsGetMonotonicTime(&stTime);
    return stTime.nSec * 1000000 + stTime.nNanoSec / 1000;
}

static inline MI_U64 _MI_SCL_DEBUG_DiffUs(MI_U64 u64A, MI_U64 u64B)
{
    return u64A < u64B ? u64B - u64A : u64A - u64B;
}

static inline MI_BOOL _MI_SCL_DEBUG_IsDevCreated(MI_SCL_DEV devId)
{
    return devId < ARRAY_SIZE((*g_pstSclModDbgParam)->pstSclModRes->stDevRes)
           && (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId].bCreate == TRUE;
}

static inline MI_SCL_IMPL_ChnRes_t *_MI_SCL_DEBUG_GetChn(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    if (!_MI_SCL_DEBUG_IsDevCreated(devId) || chnId >= (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2)
    {
        return NULL;
    }
    pstChnRes = (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId].pstChnRes[chnId];
    return pstChnRes && pstChnRes->bCreate == TRUE ? pstChnRes : NULL;
}

static MI_SCL_IMPL_ProcfsOps_t *MI_SCL_DEBUG_GetHalProcfsOps(void)
{
    if (!g_pstSclModDbgParam || !*g_pstSclModDbgParam || !(*g_pstSclModDbgParam)->pstSclProcfsOps)
    {
        DBG_WRN(95, "proc ops is NULL\n");
        return NULL;
    }
    return (*g_pstSclModDbgParam)->pstSclProcfsOps;
}

static MS_S32 _MI_SCL_DEBUG_MiSysAllocByDev(MI_SCL_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_SCL_IMPL_DevRes_t *   pstDevRes  = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDbgAttr = &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[devId];
    MS_S32                    s32Ret;

    MI_BUG_ON(112, !phyAddr);
    if (!pstDevRes->bCreate)
    {
        DBG_ERR(116, "Dev %d, not Create cannot alloc \n", devId);
        return -1;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstDevRes->hMiDev, 0, NULL, pu8Name, u32Size, phyAddr, FALSE);
    if (pstDbgAttr->bProtectBuff == TRUE
        && !CamOsStrncmp(pu8Name, pstDbgAttr->s8ProtectBuffName, CamOsStrlen(pu8Name) + 1))
    {
        g_mi_sys_internal_apis.mi_sys_SetMiuProtect(0, 3, pstDbgAttr->s8IPClientId, (*phyAddr + 0x1fff) & ~0x1fffULL,
                                                    (*phyAddr + u32Size) & ~0x1fffULL, 1);
        pstDbgAttr->u32ProtectBuffSize = u32Size;
        pstDbgAttr->phyProtectBuff     = *phyAddr;
    }
    return s32Ret;
}

static MS_S32 _MI_SCL_DEBUG_MiSysFreeByDev(MI_SCL_DEV devId, MS_PHYADDR phyAddr)
{
    MI_SCL_IMPL_DevRes_t *   pstDevRes  = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDbgAttr = &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[devId];

    if (!pstDevRes->bCreate)
    {
        DBG_ERR(157, "Dev %d, not Create cannot alloc \n", devId);
        return -1;
    }
    if (pstDbgAttr->bProtectBuff == TRUE && phyAddr == pstDbgAttr->phyProtectBuff)
    {
        g_mi_sys_internal_apis.mi_sys_SetMiuProtect(0, 3, pstDbgAttr->s8IPClientId, (phyAddr + 0x1fff) & ~0x1fffULL,
                                                    (phyAddr + pstDbgAttr->u32ProtectBuffSize) & ~0x1fffULL, 0);
    }
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, 0, phyAddr);
}

static void *_MI_SCL_DEBUG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_mi_sys_internal_apis.mi_sys_Vmap(u64PhyAddr, u32Size, FALSE);
}

static void _MI_SCL_DEBUG_MiSysUnMap(void *pVirtAddr)
{
    MI_BUG_ON(185, !pVirtAddr);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
}

static void _MI_SCL_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    CamFsFd fd;

    if (CamFsOpen(&fd, pu8Name, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(197, "Open %s Faild\n", pu8Name);
        return;
    }
    CamFsSeek(fd, 0, CAM_FS_SEEK_SET);
    if (CamFsWrite(fd, pu8Buf, u32Len) != u32Len)
    {
        DBG_ERR(204, "fwrite %s fail\n", pu8Name);
    }
    else
    {
        DBG_WRN(208, "dump file %s ok len%d offset%d\n", pu8Name, u32Len, 0);
    }
    CamFsClose(fd);
}

static void _MI_SCL_DEBUG_AddWriteFileList(MI_SCL_DEV DevId, MI_U8 *pFileName, MI_U32 u32BuffSize, MI_PHY phyAddr)
{
    MI_DEBUG_SCL_DumpFile_t *pstFile = CamOsMemAlloc(sizeof(*pstFile));
    MI_DEBUG_SCL_DumpTask_t *pstTask = gp_stDbgSclDumpTask;
    MI_U32                   u32Len;

    if (!pstFile)
    {
        DBG_ERR(230, "alloc fail \n");
        return;
    }
    CamOsMemset(pstFile, 0, sizeof(*pstFile));
    pstFile->u32Size = u32BuffSize;
    pstFile->devId   = DevId;
    u32Len           = CamOsStrlen(pFileName);
    if (u32Len > SCL_DUMP_NAME_LEN)
    {
        DBG_ERR(245, "FileName[%s] Len[%d] overflow MAX_CHAR_NUM[%d]\n", pFileName, u32Len, SCL_DUMP_NAME_LEN);
        CamOsMemRelease(pstFile);
        return;
    }
    CamOsMemcpy(pstFile->au8FileName, pFileName, u32Len);
    if (_MI_SCL_DEBUG_MiSysAllocByDev(DevId, "mi_scl_dumptaskbuffer", u32BuffSize, &pstFile->phyAddr))
    {
        DBG_ERR(253, "alloc fail \n");
        CamOsMemRelease(pstFile);
        return;
    }
    g_mi_sys_internal_apis.mi_sys_MemcpyPa(pstFile->phyAddr, phyAddr, u32BuffSize);
    CamOsTsemDown(&pstTask->stDumpTask_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstFile->stList, &pstTask->DumpTaskList);
    CamOsTsemUp(&pstTask->stDumpTask_semlock);
}

#define SCL_DUMP_INFO_SIZE 0x1000
#define SCL_DUMP_INFO(szBuf, fmt, ...) \
    CamOsSnprintf(szBuf + CamOsStrlen(szBuf), SCL_DUMP_INFO_SIZE - CamOsStrlen(szBuf), fmt, ##__VA_ARGS__)

static MI_S32 _MI_SCL_DEBUG_WriteMapConvert(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                            MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo)
{
    MI_PHY             phyInfo = 0;
    MI_U64             u64Time = _MI_SCL_DEBUG_GetTimeUs();
    MI_SYS_FbcData_t * pstFbc  = &pstInputTask->pastInputPortBufInfo[0]->stFbcData;
    MI_U32             u32Lines;
    MI_U8 *            pu8Name;
    char *             szBuf;
    int                i;

    u32Lines = pstFbc->ePhylayoutType == NORMAL_FRAME_DATA ? pstFbc->u16Height : pstFbc->u16RingHeapTotalLines;
    pu8Name  = CamOsMemAlloc(SCL_DUMP_NAME_LEN);
    if (!pu8Name)
    {
        DBG_ERR(288, "alloc  file name buffer %d fail \n", SCL_DUMP_NAME_LEN);
        return MI_ERR_SCL_NOMEM;
    }
    for (i = 0; i < 2; i++)
    {
        CamOsSprintf(pu8Name, "%s/scl_chn%dinport_map_comp_data_%s_%llu.yuv", pstChnDebugInfo->s8DumpFilePath,
                     pstInputTask->u16ChnId, i ? "c" : "y", u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, pu8Name, u32Lines * pstFbc->u32Stride[i], pstFbc->phyAddr[i]);
        CamOsSprintf(pu8Name, "%s/scl_chn%dinport_map_offset_table_%s_%llu.bin", pstChnDebugInfo->s8DumpFilePath,
                     pstInputTask->u16ChnId, i ? "c" : "y", u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, pu8Name, pstFbc->u32FbcTableSize[i], pstFbc->phyFbcTableAddr[i]);
    }
    if (_MI_SCL_DEBUG_MiSysAllocByDev(devId, "mi_scl_dumpAddrInfo", SCL_DUMP_INFO_SIZE, &phyInfo))
    {
        DBG_ERR(313, "alloc mi_scl_dumpAddrInfo fail \n");
        CamOsMemRelease(pu8Name);
        return MI_ERR_SCL_NOMEM;
    }
    CamOsSprintf(pu8Name, "%s/scl_chn%dinport_addr_info_%llu.txt", pstChnDebugInfo->s8DumpFilePath, pstInputTask->u16ChnId,
                 u64Time);
    szBuf = _MI_SCL_DEBUG_MiSysMap(phyInfo, SCL_DUMP_INFO_SIZE, FALSE);
    CamOsSnprintf(szBuf, SCL_DUMP_INFO_SIZE, "ePhylayoutType: %d\n", pstFbc->ePhylayoutType);
    SCL_DUMP_INFO(szBuf, "width: %u\n", pstFbc->u16Width);
    SCL_DUMP_INFO(szBuf, "height: %u\n", pstFbc->u16Height);
    SCL_DUMP_INFO(szBuf, "stride: %u, %u\n", pstFbc->u32Stride[0], pstFbc->u32Stride[1]);
    SCL_DUMP_INFO(szBuf, "bufSize: %u\n", pstFbc->u32BufSize);
    SCL_DUMP_INFO(szBuf, "data y c size: (%u, %u)\n", pstFbc->u32Stride[0] * u32Lines, pstFbc->u32Stride[1] * u32Lines);
    SCL_DUMP_INFO(szBuf, "offset y c size: (%u, %u)\n", pstFbc->u32FbcTableSize[0], pstFbc->u32FbcTableSize[1]);
    SCL_DUMP_INFO(szBuf, "u16RingBufStartLine: %u\n", pstFbc->u16RingBufStartLine);
    SCL_DUMP_INFO(szBuf, "u16RingBufEndLine: %u\n", pstFbc->u16RingBufEndLine);
    SCL_DUMP_INFO(szBuf, "u16RingHeapTotalLines: %u\n", pstFbc->u16RingHeapTotalLines);
    _MI_SCL_DEBUG_AddWriteFileList(devId, pu8Name, CamOsStrlen(szBuf), phyInfo);
    _MI_SCL_DEBUG_MiSysUnMap(szBuf);
    _MI_SCL_DEBUG_MiSysFreeByDev(devId, phyInfo);
    CamOsMemRelease(pu8Name);
    return MI_SUCCESS;
}

static void _MI_SCL_DEBUG_WriteInTaskFile(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_ChnRes_t *   pstChnRes = pstModRes->stDevRes[pstModRes->stDevRes[devId].devId].pstChnRes[pstInputTask->u16ChnId];
    MI_SYS_BufInfo_t *       pstBuf;
    CamOsTimespec_t          stTime;
    MI_PHY                   phyAddr[2];
    MI_U32                   u32Planes, u32Stride, u32Height, u32Pixel, u32Size, i;
    MI_U64                   u64Time;
    MI_U8 *                  pu8Name;

    CamOsGetMonotonicTime(&stTime);
    pu8Name = CamOsMemAlloc(SCL_DUMP_NAME_LEN);
    if (!pu8Name)
    {
        DBG_ERR(372, "alloc  file name buffer %d fail \n", SCL_DUMP_NAME_LEN);
        goto EXIT;
    }
    pstBuf = pstInputTask->pastInputPortBufInfo[0];
    if (!pstBuf)
    {
        DBG_KMSG(379, "chn%d input0 buffer info %px \n", pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]);
        goto RELEASE;
    }
    switch (pstBuf->eBufType)
    {
        case E_MI_SYS_BUFDATA_FRAME:
            u32Planes  = 1;
            u32Height  = pstBuf->stFrameData.u16Height;
            u32Pixel   = pstBuf->stFrameData.ePixelFormat;
            u32Size    = pstBuf->stFrameData.u32BufSize;
            u32Stride  = pstBuf->stFrameData.u32Stride[0];
            phyAddr[0] = pstBuf->stFrameData.phyAddr[0];
            break;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            u32Planes = pstBuf->stFrameDataMultiPlane.u8SubPlaneNum;
            u32Height = pstBuf->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
            u32Pixel  = pstBuf->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
            u32Size   = pstBuf->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            u32Stride = pstBuf->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
            for (i = 0; i < u32Planes; i++)
            {
                phyAddr[i] = pstBuf->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
            }
            break;
        case E_MI_SYS_BUFDATA_FBC:
            _MI_SCL_DEBUG_WriteMapConvert(devId, pstInputTask, &pstChnRes->stChnDbgInfo);
            goto RELEASE;
        default:
            DBG_ERR(415, "buffer type %d not support \n", pstBuf->eBufType);
            goto RELEASE;
    }
    u64Time = stTime.nSec * 1000000 + stTime.nNanoSec / 1000;
    for (i = 0; i < u32Planes; i++)
    {
        CamOsSprintf(pu8Name, "%s/scl_chn%dinport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnRes->stChnDbgInfo.s8DumpFilePath,
                     pstInputTask->u16ChnId, 0, i, u32Stride, u32Height, u32Pixel, pstInputTask->u16TaskFence, u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, pu8Name, u32Size, phyAddr[i]);
    }
RELEASE:
    CamOsMemRelease(pu8Name);
EXIT:
    pstChnRes->stChnDbgInfo.u16DumpTaskFileNum--;
}

static void _MI_SCL_DEBUG_WriteOutTaskFile(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstDbgAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    MI_SCL_IMPL_ModuleRes_t *     pstModRes  = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_ChnRes_t *        pstChnRes  = pstModRes->stDevRes[pstModRes->stDevRes[devId].devId].pstChnRes[pstChnTask->u16ChnId];
    MI_SCL_IMPL_ChnDbgInfo_t *    pstDbgInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_OutputRes_t *     pstOutRes;
    MI_BOOL                       bDumped = FALSE;
    MI_U64                        u64Time;
    MI_U32                        i, j;

    pstOutRes = CamOsMemAlloc(sizeof(pstChnRes->stOutputPortRes));
    if (!pstOutRes)
    {
        DBG_WRN(446, "CamOsMemAlloc fail size %d \n", sizeof(pstChnRes->stOutputPortRes));
        bDumped = TRUE;
        goto EXIT;
    }
    CamOsMemset(pstOutRes, 0, sizeof(pstChnRes->stOutputPortRes));
    for (i = 0; i < ARRAY_SIZE(pstChnRes->stOutputPortRes); i++)
    {
        if (pstChnTask->pastOutputPortBufInfo[i])
        {
            pstOutRes[i].stBindSetting.u16BindMode = pstChnRes->stOutputPortRes[i].stBindSetting.u16BindMode;
            pstOutRes[i].stBindModeInfo            = pstChnRes->stOutputPortRes[i].stBindModeInfo;
        }
    }
    u64Time = _MI_SCL_DEBUG_GetTimeUs();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes, pstChnTask, pstOutRes);
    for (i = 0; i < ARRAY_SIZE(pstChnRes->stOutputPortRes); i++)
    {
        MI_SCL_IMPL_CommonBuffInfo_t *pstBuf         = &pstOutRes[i].stOutputBufferInfo;
        MI_SCL_IMPL_PortDebugInfo_t * pstPortDbg     = &pstChnRes->stOutputPortRes[i].stPortDebugInfo;
        MI_BOOL                       bRealtime      = pstBuf->ePhylayoutType == REALTIME_FRAME_DATA;
        MI_U16                        u16Height      = pstBuf->stBufferRect.u16Height;
        char                          szName[SCL_DUMP_NAME_LEN] = {0};
        static const char *const      aszPart[]      = {"Ydata", "Cdata", "YHeader", "CHeader"};
        MI_U32                        au32Size[4];
        MI_PHY                        aphyAddr[4];

        if ((!pstChnTask->pastOutputPortBufInfo[i] || !pstBuf->stPlaneBuffInfo[0].phyAddr[0]) && !bRealtime)
        {
            continue;
        }
        if (bRealtime && pstBuf->eRam != E_MI_SYS_DRAM)
        {
            continue;
        }
        if (pstBuf->ePhylayoutType == RINGBUF_FRAME_DATA && !pstDbgAttr->bEnableMultiRing)
        {
            u16Height = pstBuf->u16RingBufRealTotalHeight;
        }
        if (pstDbgInfo->bOnlyDumpResChange && pstPortDbg->u16DumpLastW == pstBuf->stBufferRect.u16Width
            && pstPortDbg->u16DumpLastH == u16Height)
        {
            continue;
        }
        if (pstDbgInfo->bDumpPort != SCL_DUMP_ALL_PORTS && pstDbgInfo->bDumpPort != i)
        {
            continue;
        }
        pstPortDbg->u16DumpLastW = pstBuf->stBufferRect.u16Width;
        pstPortDbg->u16DumpLastH = u16Height;
        if (pstBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            CamOsSprintf(szName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_%llu.yuv", pstDbgInfo->s8DumpFilePath,
                         pstChnTask->u16ChnId, i, pstBuf->stPlaneBuffInfo[0].u32Stride[0], pstBuf->stBufferRect.u16Height,
                         pstBuf->ePixelFormat, pstBuf->eCompressMode, pstChnTask->u16TaskFence, u64Time);
            _MI_SCL_DEBUG_AddWriteFileList(devId, szName, pstBuf->u32BufSize, pstBuf->stPlaneBuffInfo[0].phyAddr[0]);
        }
        else if (pstBuf->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            au32Size[0] = pstBuf->u32BufSize * 2 / 3;
            au32Size[1] = pstBuf->u32BufSize / 3;
            au32Size[2] = pstBuf->u32FbcTableSize[0];
            au32Size[3] = pstBuf->u32FbcTableSize[1];
            aphyAddr[0] = pstBuf->stPlaneBuffInfo[0].phyAddr[0];
            aphyAddr[1] = pstBuf->stPlaneBuffInfo[0].phyAddr[1];
            aphyAddr[2] = pstBuf->phyFbcTableAddr[0];
            aphyAddr[3] = pstBuf->phyFbcTableAddr[1];
            for (j = 0; j < ARRAY_SIZE(aszPart); j++)
            {
                CamOsSprintf(szName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_%s_%llu.yuv",
                             pstDbgInfo->s8DumpFilePath, pstChnTask->u16ChnId, i, pstBuf->stPlaneBuffInfo[0].u32Stride[0],
                             pstBuf->stBufferRect.u16Height, pstBuf->ePixelFormat, pstBuf->eCompressMode,
                             pstChnTask->u16TaskFence, aszPart[j], u64Time);
                _MI_SCL_DEBUG_AddWriteFileList(devId, szName, au32Size[j], aphyAddr[j]);
            }
        }
        bDumped = TRUE;
    }
EXIT:
    if (bDumped)
    {
        pstDbgInfo->u16DumpTaskFileNum--;
    }
    if (!pstDbgInfo->u16DumpTaskFileNum)
    {
        pstDbgInfo->bOnlyDumpResChange = FALSE;
        pstDbgInfo->bDumpPort          = SCL_DUMP_ALL_PORTS;
    }
    if (pstOutRes)
    {
        CamOsMemRelease(pstOutRes);
    }
}

static void _MI_SCL_DEBUG_GetBufCnt(MI_SCL_IMPL_ChnRes_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_SCL_IMPL_PortDebugInfo_t *pstDbg;
    MI_U64                       u64Interval;
    MI_U32                       u32Cnt;
    MI_U32                       i;

    for (i = 0; i < ARRAY_SIZE(pstChnInfo->stOutputPortRes); i++)
    {
        pstDbg = &pstChnInfo->stOutputPortRes[i].stPortDebugInfo;
        if (!pstChnTask->pastOutputPortBufInfo[i])
        {
            continue;
        }
        if (++pstDbg->u64FinishOutputBufferCnt == 1)
        {
            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(586, "scl_FirstFrameDone");
        }
        pstDbg->u32FrameCntpers++;
        pstDbg->u64DoneFramePts = _MI_SCL_DEBUG_GetTimeUs();
        if (CamOsJiffiesDiff(pstDbg->u64PerFramePts, pstDbg->u64DoneFramePts) <= 1000000)
        {
            continue;
        }
        u32Cnt                  = pstDbg->u32FrameCntpers * 1000000;
        u64Interval             = pstDbg->u64DoneFramePts - pstDbg->u64PerFramePts;
        pstDbg->u64PerFramePts  = pstDbg->u64DoneFramePts;
        pstDbg->u16PortFps      = (MI_U64)u32Cnt / u64Interval;
        pstDbg->u16FloatFps     = (u32Cnt - pstDbg->u16PortFps * u64Interval) * 100 / u64Interval;
        pstDbg->u32FrameCntpers = 0;
        if (pstDbg->u16PortFps * 1000 + pstDbg->u16FloatFps < pstDbg->u16FpsTh * 1000 + pstDbg->u16FpsFloatTh)
        {
            DBG_WRN(607, "chn%d, port %d, curfps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u16ChnId, i, pstDbg->u16PortFps,
                    pstDbg->u16FloatFps, pstDbg->u16FpsTh, pstDbg->u16FpsFloatTh);
        }
    }
}

MI_S32 MI_SCL_DEBUG_CallBackEnterFuncDbg(MI_SCL_IMPL_DbgCBFunc_t *pstPerfStatInfo)
{
    pstPerfStatInfo->u64Cnt++;
    if (!pstPerfStatInfo->u64CntJiffiesLast)
    {
        pstPerfStatInfo->u64CntJiffiesLast         = CamOsGetJiffies();
        pstPerfStatInfo->u64LastEnterTime          = _MI_SCL_DEBUG_GetTimeUs();
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
        return MI_SUCCESS;
    }
    pstPerfStatInfo->u64EnterTime               = _MI_SCL_DEBUG_GetTimeUs();
    pstPerfStatInfo->u64MinIntervalEnterTime[1] = pstPerfStatInfo->u64EnterTime - pstPerfStatInfo->u64LastEnterTime;
    pstPerfStatInfo->u64MaxIntervalEnterTime[1] =
        max(pstPerfStatInfo->u64MaxIntervalEnterTime[1], pstPerfStatInfo->u64MinIntervalEnterTime[1]);
    pstPerfStatInfo->u64LastEnterTime = pstPerfStatInfo->u64EnterTime;
    if (CamOsJiffiesDiff(pstPerfStatInfo->u64CntJiffiesLast, CamOsGetJiffies()) >= CamOsGetHz())
    {
        pstPerfStatInfo->u64CntJiffiesLast          = CamOsGetJiffies();
        pstPerfStatInfo->u64MinIntervalEnterTime[0] = pstPerfStatInfo->u64MinIntervalEnterTime[1];
        pstPerfStatInfo->u64MaxIntervalEnterTime[0] = pstPerfStatInfo->u64MaxIntervalEnterTime[1];
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_PrepareInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                            mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstDbg = &pstChnRes->stChnDbgInfo;
    MI_SYS_BufInfo_t *        pstBuf;
    void *                    pVirt;

    if (pstDbg->bClearBindQ == TRUE)
    {
        if (pstDbg->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s %d]bClearBindQ %d Drop input\n", __FUNCTION__, 777, 1);
        }
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstDbg->stPrePareFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstDbg->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s %d]Prepare CostTime %llu, Isr->Prepare time %llu \n", __FUNCTION__, 784,
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stPrePareFuncDbg.u64EnterTime, pstDbg->stPrePareFuncDbg.u64DoneTime),
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stPrePareFuncDbg.u64EnterTime,
                                      (*g_pstSclModDbgParam)->pstSclModRes->stSclIsrAttr[pstChnRes->eSrcSelect].u64FrameDoneTime));
    }
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        pstBuf = pstInputTask->pastInputPortBufInfo[0];
        if (pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
            && pstDbg->bClearInputBuffer == TRUE && pstBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pVirt = g_mi_sys_internal_apis.mi_sys_Vmap(pstBuf->stFrameData.phyAddr[0], pstBuf->stFrameData.u32BufSize, FALSE);
            CamOsMemset(pVirt, 0, pstBuf->stFrameData.u32BufSize);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirt);
        }
    }
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstDbg->u64DropTaskCnt++;
        if (pstDbg->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s %d]drop task cnt %llu \n", __FUNCTION__, 807, pstDbg->u64DropTaskCnt);
        }
    }
    pstBuf = pstInputTask->pastInputPortBufInfo[0];
    if (pstBuf && pstDbg->u32Dbglev & SCL_DBGLV_PTS)
    {
        DBG_CONT("[%s %d][SCL Input PTS] DevId = %d, ChnId= %d, PortId=%d, PTS = %llu\n", __FUNCTION__, 814, pstChnRes->devId,
                 pstInputTask->u16ChnId, 0, pstBuf->u64Pts);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_PrepareOutTaskMetaInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                  mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnRes->stChnDbgInfo.u64DropTaskCnt++;
        if (pstChnRes->stChnDbgInfo.u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s %d]drop task cnt %llu \n", __FUNCTION__, 846, pstChnRes->stChnDbgInfo.u64DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_EnqueOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_TaskStatus_e eTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstDbg = &pstChnRes->stChnDbgInfo;

    pstDbg->stEnqueFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstDbg->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s %d]enque %llu, Prepare->Enque time %llu \n", __FUNCTION__, 863,
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stEnqueFuncDbg.u64EnterTime, pstDbg->stEnqueFuncDbg.u64DoneTime),
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stEnqueFuncDbg.u64EnterTime, pstDbg->stPrePareFuncDbg.u64DoneTime));
    }
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstDbg->u64DropTaskCnt++;
        if (pstDbg->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s %d]drop task cnt %llu \n", __FUNCTION__, 870, pstDbg->u64DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_BarrierInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstDbg = &pstChnRes->stChnDbgInfo;

    pstDbg->stBarierFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstDbg->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s %d]Barrier CostTime %llu, Enque->Barrier time %llu \n", __FUNCTION__, 887,
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stBarierFuncDbg.u64EnterTime, pstDbg->stBarierFuncDbg.u64DoneTime),
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stBarierFuncDbg.u64EnterTime, pstDbg->stEnqueFuncDbg.u64DoneTime));
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DequeInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U16 u16BindMode = pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode;

    if ((u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE || u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
         || u16BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstChnRes->stChnDbgInfo.u16DumpTaskFileNum)
    {
        _MI_SCL_DEBUG_WriteInTaskFile(pstChnRes->devId, pstInputTask);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_CheckOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                           mi_sys_TaskStatus_e eStatus)
{
    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        if (pstChnRes->stChnDbgInfo.u16DumpTaskFileNum)
        {
            _MI_SCL_DEBUG_WriteOutTaskFile(pstChnRes->devId, pstOutputTask);
        }
    }
    else if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnRes->stChnDbgInfo.u64DropTaskCnt++;
        if (pstChnRes->stChnDbgInfo.u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s %d]Drop task cnt %llu \n", __FUNCTION__, 938, pstChnRes->stChnDbgInfo.u64DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DequeOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_ChnDbgInfo_t *   pstDbg = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbg;
    MI_SYS_BufInfo_t *           pstBuf;
    MI_U64                       u64Interval;
    MI_U32                       i;

    _MI_SCL_DEBUG_GetBufCnt(pstChnRes, pstOutputTask);
    for (i = 0; i < ARRAY_SIZE(pstChnRes->stOutputPortRes); i++)
    {
        pstPortDbg = &pstChnRes->stOutputPortRes[i].stPortDebugInfo;
        pstBuf     = pstOutputTask->pastOutputPortBufInfo[i];
        if (!pstBuf || pstOutputTask->bRewindOutputPortBuf[i] || pstBuf->eBufType != E_MI_SYS_BUFDATA_FRAME)
        {
            continue;
        }
        u64Interval = pstBuf->u64Pts - pstPortDbg->u64LastPts;
        if ((pstPortDbg->u64PtsIntervalMaxUs && u64Interval > pstPortDbg->u64PtsIntervalMaxUs)
            || u64Interval < pstPortDbg->u64PtsIntervalMinUs)
        {
            DBG_WRN(974, "Dev %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstChnRes->devId,
                    pstOutputTask->u16ChnId, i, pstPortDbg->u64PtsIntervalMaxUs, pstPortDbg->u64PtsIntervalMinUs, u64Interval);
        }
        pstPortDbg->u64LastPts = pstBuf->u64Pts;
        if (pstDbg->u32Dbglev & SCL_DBGLV_PTS)
        {
            DBG_CONT("[%s %d][SCL Output PTS] DevId = %d,ChnId = %d,PortId = %d, PTS = %llu\n", __FUNCTION__, 980,
                     pstChnRes->devId, pstOutputTask->u16ChnId, i, pstBuf->u64Pts);
        }
        if (pstDbg->u32Dbglev & SCL_DBGLV_BUF)
        {
            DBG_CONT("[%s %d]scl realpass free port %d, addr[0x%llx, 0x%llx, 0x%llx] \n", __FUNCTION__, 989, i,
                     pstBuf->stFrameData.phyAddr[0], pstBuf->stFrameData.phyAddr[1], pstBuf->stFrameData.phyAddr[2]);
        }
    }
    pstDbg->stDequeFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstDbg->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s %d]deque output CostTime %llu, Barrier->Deque time %llu \n", __FUNCTION__, 997,
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stDequeFuncDbg.u64EnterTime, pstDbg->stDequeFuncDbg.u64DoneTime),
                 _MI_SCL_DEBUG_DiffUs(pstDbg->stDequeFuncDbg.u64EnterTime, pstDbg->stBarierFuncDbg.u64DoneTime));
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DumpCmdqTimeOutInfo(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_IMPL_CallusermodeCfg_t *pstCfg =
        &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].stCmdqTimeoutDbgCfg[0];
    char  szShell[128] = {0};
    char  szCmd[128]   = {0};
    char *argv[]       = {szShell, "-c", szCmd, NULL};
    char *envp[]       = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};
    int   s32Ret;

    if (pstCfg->bEnable != TRUE)
    {
        return MI_SUCCESS;
    }
    CamOsSnprintf(szShell, sizeof(szShell), "%s", "/bin/sh");
    CamOsSnprintf(szCmd, sizeof(szCmd), "%s %s %s %s", pstCfg->s8KeyWord, pstCfg->s8CmdLine, ">>", pstCfg->s8DumpInfoPath);
    DBG_CONT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 1032, pstDevRes->devId, 0, argv[0], argv[1],
             argv[2]);
    s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
    DBG_CONT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 1037, pstDevRes->devId, 0, argv[0],
             argv[1], argv[2], s32Ret);
    return s32Ret;
}

static const char *_MI_SCL_DEBUG_GetPixelName(MI_SYS_PixelFormat_e ePixel)
{
    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            return "YUV422YUYV";
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            return "YUV422UYVY";
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            return "YUV422YVYU";
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            return "YUV422VYUY";
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            return "ARGB8888";
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            return "ABGR8888";
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            return "BGRA8888";
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            return "RGB565";
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            return "ARGB1555";
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            return "ARGB4444";
        case E_MI_SYS_PIXEL_FRAME_I2:
            return "I2";
        case E_MI_SYS_PIXEL_FRAME_I4:
            return "I4";
        case E_MI_SYS_PIXEL_FRAME_I8:
            return "I8";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            return "YUV422SP";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return "YUV420SP";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            return "NV21";
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            return "TILE420";
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            return "YUV422P";
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            return "YUV420P";
        case E_MI_SYS_PIXEL_FRAME_FBC_420:
            return "FBC420";
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            return "GRAY8";
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX:
            return "MAX";
        default:
            return "ERR";
    }
}

static void MI_SCL_DEBUG_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    CamOsSprintf(sPixel, "%s", _MI_SCL_DEBUG_GetPixelName(ePixel));
}

static void MI_SCL_DEBUG_BindTypeToString(MI_SYS_BindType_e eBindType, char *sBindType)
{
    const char *szName;

    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_REALTIME:
            szName = "Real";
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            szName = "Ring";
            break;
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            szName = "Frame";
            break;
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            szName = "HWASYNC";
            break;
        default:
            szName = "ERROR";
            break;
    }
    CamOsSprintf(sBindType, "%s", szName);
}

static MI_S32 MI_SCL_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_DevRes_t *   pstDevRes;
    MI_U32                   i;

    MI_BUG_ON(1182, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s%12s\n", "InitCnt", "chip", "version", "UseSclMask");
    handle.OnPrintOut(handle, "%9d", pstModRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d", pstModRes->u32ChipRevision);
    handle.OnPrintOut(handle, "0x%10x\n", pstModRes->u32HaveUsedHWScl);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL module info --------------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%5s%10s%11s%7s%9s%8s%10s%12s%7s%9s%8s%7s%8s\n", "DevID", "refcnt", "src", "sclmask", "cmdq",
                      "IrqEn", "IrqMode", "Irqnum", "VsyncCnt", "CrcFailCnt", "FDCnt", "DropCnt", "LdCnt", "DVCnt", "rstcnt");
    for (i = 0; i < ARRAY_SIZE(pstModRes->stSclIsrAttr); i++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstIsr = &pstModRes->stSclIsrAttr[i];

        if (!_MI_SCL_DEBUG_IsDevCreated(pstIsr->devId))
        {
            continue;
        }
        pstDevRes = &pstModRes->stDevRes[pstIsr->devId];
        handle.OnPrintOut(handle, "%7d", pstIsr->devId);
        handle.OnPrintOut(handle, "%8d", pstDevRes->u32CreateRefCnt);
        handle.OnPrintOut(handle, "%5d", i);
        handle.OnPrintOut(handle, "0x%7x", pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask);
        handle.OnPrintOut(handle, "%11px", pstDevRes->pstCmdQInf);
        handle.OnPrintOut(handle, "%7d", pstIsr->stMhalIrqCfg.u8En);
        handle.OnPrintOut(handle, "%9d", pstIsr->stMhalIrqCfg.enIrqMode);
        handle.OnPrintOut(handle, "%8d", pstIsr->u32IrqNum);
        handle.OnPrintOut(handle, "%10d", pstIsr->u32VsyncCnt);
        handle.OnPrintOut(handle, "%12d", pstIsr->u32CrcFailCnt);
        handle.OnPrintOut(handle, "%7d", pstIsr->u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%9d", pstIsr->u32FrameDropCnt);
        handle.OnPrintOut(handle, "%2d,%2d,%2d", pstIsr->u32LowLatencyIsrCnt[0], pstIsr->u32LowLatencyIsrCnt[1],
                          pstIsr->u32LowLatencyIsrCnt[2]);
        handle.OnPrintOut(handle, "%7d", pstIsr->u32DoubleVsyncCnt);
        handle.OnPrintOut(handle, "%8d\n", (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[pstIsr->devId].u32Resetcnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL dev %d info--------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

static void _MI_SCL_DEBUG_PrintCbStat(MI_SYS_DEBUG_HANDLE_t handle, char *szFmt, MI_SCL_IMPL_DbgCBFunc_t *pstStat)
{
    handle.OnPrintOut(handle, szFmt, pstStat->u64Cnt, pstStat->u64MaxIntervalEnterTime[0], pstStat->u64MinIntervalEnterTime[0]);
}

static MI_S32 MI_SCL_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    char                  szPixel[128];
    MI_U32                i, j;

    CamOsMemset(szPixel, 0, sizeof(szPixel));
    MI_BUG_ON(1246, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%7s%21s%5s%11s%10s%10s%8s%6s%7s\n", "devId", "chnId", "start", "Crop", "rot", "Size", "pixel",
                      "compress", "Stride", "Atom", "Atom0");
    for (i = 0; i < ARRAY_SIZE((*g_pstSclModDbgParam)->pstSclModRes->stDevRes); i++)
    {
        pstDevRes = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[i];
        MI_BUG_ON(1255, !pstDevRes);
        for (j = 0; pstDevRes->bCreate == TRUE && j < (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2; j++)
        {
            MHalVpeSclOutputBufferConfig_t *pstBufCfg;
            MI_SCL_IMPL_PipeAttr_t *        pstAttr;

            pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, j);
            if (!pstChnRes)
            {
                continue;
            }
            pstAttr   = &pstChnRes->astHalPipeRes[10].stAttr;
            pstBufCfg = pstChnRes->pstSclOutBuffConfig;
            MI_SCL_DEBUG_PixelToString(pstAttr->eFormat == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX ? 0 : pstAttr->eFormat, szPixel);
            handle.OnPrintOut(handle, "%7d", i);
            handle.OnPrintOut(handle, "%7d", j);
            handle.OnPrintOut(handle, "%7d", pstChnRes->bStart);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstChnRes->stInputPortRes[0].stInputRect.u16X,
                              pstChnRes->stInputPortRes[0].stInputRect.u16Y, pstChnRes->stInputPortRes[0].stInputRect.u16Width,
                              pstChnRes->stInputPortRes[0].stInputRect.u16Height);
            handle.OnPrintOut(handle, "%5d", pstChnRes->stSclChnParam.eRot);
            handle.OnPrintOut(handle, "(%4d,%4d)", pstAttr->stSize.u16Width, pstAttr->stSize.u16Height);
            handle.OnPrintOut(handle, "%10s", szPixel);
            handle.OnPrintOut(handle, "%10d", pstAttr->eCompress);
            handle.OnPrintOut(handle, "%8d", pstBufCfg->stCfg[10].stBufferInfo.u32Stride[0]);
            handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnRes->stAtomTask));
            handle.OnPrintOut(handle, "%7d\n", pstChnRes->stChnDbgInfo.u32Atom0Cnt);
        }
    }
    handle.OnPrintOut(handle, "\r\n %7s%7s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "devId", "chnId", "PTMax/Cur",
                      "PreCnt/MaxIv/MinIv", "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv",
                      "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
    for (i = 0; i < ARRAY_SIZE((*g_pstSclModDbgParam)->pstSclModRes->stDevRes); i++)
    {
        pstDevRes = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[i];
        for (j = 0; pstDevRes->bCreate == TRUE && j < (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2; j++)
        {
            MI_SCL_IMPL_ChnDbgInfo_t *pstDbg;

            pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, j);
            if (!pstChnRes)
            {
                continue;
            }
            pstDbg = &pstChnRes->stChnDbgInfo;
            handle.OnPrintOut(handle, "%7d", i);
            handle.OnPrintOut(handle, "%7d", j);
            handle.OnPrintOut(handle, "%5llu/%4llu", pstDbg->u64SclProcessMaxTime, pstDbg->u64SclProcessCurTime);
            _MI_SCL_DEBUG_PrintCbStat(handle, "%6llu/%6llu/%6llu", &pstDbg->stPrePareFuncDbg);
            _MI_SCL_DEBUG_PrintCbStat(handle, "%6llu/%6llu/%6llu", &pstDbg->stEnqueFuncDbg);
            _MI_SCL_DEBUG_PrintCbStat(handle, "%6llu/%6llu/%6llu", &pstDbg->stBarierFuncDbg);
            _MI_SCL_DEBUG_PrintCbStat(handle, "%7llu/%6llu/%6llu", &pstDbg->stCheckInFuncDbg);
            _MI_SCL_DEBUG_PrintCbStat(handle, "%8llu/%6llu/%6llu", &pstDbg->stCheckOutFuncDbg);
            _MI_SCL_DEBUG_PrintCbStat(handle, "%6llu/%6llu/%6llu", &pstDbg->stDequeFuncDbg);
            handle.OnPrintOut(handle, "%9llu", pstDbg->u64DropTaskCnt);
            handle.OnPrintOut(handle, "%11d\n", pstDbg->u32EnqueOutTaskNullCnt);
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL CHN info -------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    char                  szPixel[128];
    char                  szBind[128];
    MI_U32                i, j, k;

    CamOsMemset(szPixel, 0, sizeof(szPixel));
    CamOsMemset(szBind, 0, sizeof(szBind));
    MI_BUG_ON(1370, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump scl OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%8s%7s%9s%8s%11s%12s%10s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId", "sclid",
                      "bindtype", "Enable", "Pixel", "bMirr/flip", "Compress", "PortCrop", "OutputW", "OutputH", "Histogram",
                      "MatchLine", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (i = 0; i < ARRAY_SIZE((*g_pstSclModDbgParam)->pstSclModRes->stDevRes); i++)
    {
        pstDevRes = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[i];
        for (j = 0; pstDevRes->bCreate == TRUE && j < (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2; j++)
        {
            if (!_MI_SCL_DEBUG_GetChn(pstDevRes->devId, j))
            {
                continue;
            }
            pstChnRes = pstDevRes->pstChnRes[j];
            for (k = 0; k < ARRAY_SIZE(pstChnRes->stOutputPortRes); k++)
            {
                MI_SCL_IMPL_OutputRes_t *pstPort = &pstChnRes->stOutputPortRes[k];
                MI_SCL_IMPL_PipeAttr_t * pstAttr;

                if (!pstPort->bEnable)
                {
                    continue;
                }
                pstAttr = &pstChnRes->astHalPipeRes[pstPort->eMhalDmaPortId].stAttr;
                handle.OnPrintOut(handle, "%7d", i);
                handle.OnPrintOut(handle, "%7d", j);
                handle.OnPrintOut(handle, "%8d", k);
                handle.OnPrintOut(handle, "%7d", pstPort->eMhalDmaPortId);
                MI_SCL_DEBUG_BindTypeToString(pstPort->stBindSetting.u16BindMode, szBind);
                handle.OnPrintOut(handle, "%9s", szBind);
                handle.OnPrintOut(handle, "%8d", pstPort->bEnable);
                MI_SCL_DEBUG_PixelToString(pstPort->stOutPutParam.ePixelFormat, szPixel);
                handle.OnPrintOut(handle, "%11s", szPixel);
                handle.OnPrintOut(handle, "(%4d,%5d)", pstAttr->bMirror, pstAttr->bFlip);
                handle.OnPrintOut(handle, "%10d", pstPort->stOutPutParam.eCompressMode);
                handle.OnPrintOut(handle, "%4d,%4d,%4d,%4d", pstAttr->stPreCrop.u16X, pstAttr->stPreCrop.u16Y,
                                  pstAttr->stPreCrop.u16Width, pstAttr->stPreCrop.u16Height);
                handle.OnPrintOut(handle, "%9d", pstAttr->stSize.u16Width);
                handle.OnPrintOut(handle, "%9d", pstAttr->stSize.u16Height);
                handle.OnPrintOut(handle, "%11d", pstPort->u32QpHistogram);
                handle.OnPrintOut(handle, "%11d", pstAttr->u16MatchLine);
                handle.OnPrintOut(handle, "%8d", pstPort->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0]);
                handle.OnPrintOut(handle, "%8llu", pstPort->stPortDebugInfo.u64GetOutputBufferCnt);
                handle.OnPrintOut(handle, "%9llu", pstPort->stPortDebugInfo.u64GetOutputBuffFailCnt);
                handle.OnPrintOut(handle, "%11llu", pstPort->stPortDebugInfo.u64FinishOutputBufferCnt);
                handle.OnPrintOut(handle, "%6d.%02d\n", pstPort->stPortDebugInfo.u16PortFps, pstPort->stPortDebugInfo.u16FloatFps);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_StopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;

    MI_BUG_ON(1486, !handle.OnPrintOut);
    if (!(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StopChannel
        || !(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StartChannel)
    {
        DBG_ERR(1492, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl stop chn ON/OFF \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "chn %d, not created \n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!CamOsStrncmp(argv[2], "ON", 3))
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StopChannel(pstDevRes->devId, chnId);
    }
    else if (!CamOsStrncmp(argv[2], "OFF", 4))
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StartChannel(pstDevRes->devId, chnId);
    }
    handle.OnPrintOut(handle, "chnId %d set stop %s \r\n", chnId, argv[2]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_U16                u16FileNum;

    MI_BUG_ON(1539, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL DumpTaskFile chnid  num filepath.\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u16FileNum = CamOsStrtoul(argv[2], NULL, 10);
    if (u16FileNum == 0 || u16FileNum == 0xffff)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16FileNum);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.u16DumpTaskFileNum = u16FileNum;
    if (CamOsStrlen(argv[3]) > sizeof(pstChnRes->stChnDbgInfo.s8DumpFilePath))
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], sizeof(pstChnRes->stChnDbgInfo.s8DumpFilePath));
    }
    else
    {
        CamOsStrncpy(pstChnRes->stChnDbgInfo.s8DumpFilePath, argv[3], CamOsStrlen(argv[3]) + 1);
    }
    if (argc > 4)
    {
        pstChnRes->stChnDbgInfo.bOnlyDumpResChange = (MI_U16)CamOsStrtoul(argv[4], NULL, 10) != 0;
        handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstChnRes->stChnDbgInfo.bOnlyDumpResChange);
    }
    if (argc > 5)
    {
        pstChnRes->stChnDbgInfo.bDumpPort = (MI_S16)CamOsStrtoul(argv[5], NULL, 10);
        handle.OnPrintOut(handle, "bDumpPort = %d\n", pstChnRes->stChnDbgInfo.bDumpPort);
    }
    else
    {
        pstChnRes->stChnDbgInfo.bDumpPort = SCL_DUMP_ALL_PORTS;
    }
    handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chnId, u16FileNum,
                      pstChnRes->stChnDbgInfo.s8DumpFilePath);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;

    MI_BUG_ON(1621, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_IsDevCreated(pstDevRes->devId))
    {
        handle.OnPrintOut(handle, "Dev%d is not Supported or not Create.\n", pstDevRes->devId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstDevRes->u8InitAtomValue = CamOsStrtoul(argv[1], NULL, 10);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_ClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U8                 u8ChnId, u8PortId;
    MI_BOOL               bClearInput, bClearOutput;

    MI_BUG_ON(1659, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, 0);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", 0);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u8ChnId      = CamOsStrtoul(argv[1], NULL, 10);
    u8PortId     = CamOsStrtoul(argv[2], NULL, 10);
    bClearInput  = CamOsStrtoul(argv[3], NULL, 10);
    bClearOutput = CamOsStrtoul(argv[4], NULL, 10);

    pstChnRes->stChnDbgInfo.bClearInputBuffer = bClearInput;
    g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, u8ChnId, 0, u8PortId, bClearOutput);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_Level(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_U32                u32Level;

    MI_BUG_ON(1861, !handle.OnPrintOut);
    if (argc == 2)
    {
        u32Level = CamOsStrtoul(argv[1], NULL, 10);

        (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev = u32Level;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", u32Level);
        return MI_SUCCESS;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL set loglevel: chn, loglevel \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    u32Level  = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.u32Dbglev = u32Level;
    handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %d \r\n", chnId, u32Level);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_EnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U16                u16Enable;

    MI_BUG_ON(1913, !handle.OnPrintOut);
    if (!(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_EnableOutputPort
        || !(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_DisableOutputPort)
    {
        DBG_ERR(1918, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set portenable, channel port bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
    portId    = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    u16Enable = CamOsStrtoul(argv[3], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (u16Enable == 1)
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_EnableOutputPort(pstDevRes->devId, chnId, portId);
    }
    else
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_DisableOutputPort(pstDevRes->devId, chnId, portId);
    }
    handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", chnId, portId, pstChnRes->stOutputPortRes[portId].bEnable);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_ClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_BOOL               bClear;

    MI_BUG_ON(2027, !handle.OnPrintOut);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set clear bindQ, channel port clientid bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    bClear    = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.bClearBindQ = bClear;
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U16                u16Fps;
    MI_U8                 u8FpsFloat;

    MI_BUG_ON(2071, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set FpsThres, channel port fpsth FpsFloatTh\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId      = CamOsStrtoul(argv[1], NULL, 10);
    portId     = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    u16Fps     = CamOsStrtoul(argv[3], NULL, 10);
    u8FpsFloat = CamOsStrtoul(argv[4], NULL, 10);
    pstChnRes  = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stOutputPortRes[portId].stPortDebugInfo.u16FpsTh      = u16Fps;
    pstChnRes->stOutputPortRes[portId].stPortDebugInfo.u16FpsFloatTh = u8FpsFloat;
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U8                 u8Min, u8Max;

    MI_BUG_ON(2118, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set PtsThres, channel port ptsmin ptsmax\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    portId    = (MI_U8)CamOsStrtoul(argv[2], NULL, 10);
    u8Min     = CamOsStrtoul(argv[3], NULL, 10);
    u8Max     = CamOsStrtoul(argv[4], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stOutputPortRes[portId].stPortDebugInfo.u64PtsIntervalMinUs = u8Min;
    pstChnRes->stOutputPortRes[portId].stPortDebugInfo.u64PtsIntervalMaxUs = u8Max;
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_ResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;

    if (!(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_LockChn || !(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_UnLockChn
        || !(*g_pstSclModDbgParam)->pstSclProcfsOps->OnMHalVpeSclReset)
    {
        DBG_ERR(2217, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    handle.OnPrintOut(handle, "scl channelID[%d] resethw.\n", chnId);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_LockChn(pstChnRes);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMHalVpeSclReset(pstChnRes);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_UnLockChn(pstChnRes);
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Resetcnt++;
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_CMDQDelay(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32DelayNs;

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 1);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u32DelayNs = CamOsStrtoul(argv[1], NULL, 10);

    (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32CMDQDelayTimeNs = u32DelayNs;
    handle.OnPrintOut(handle, "scl cmdq delay enable, delay time %d ns\n", u32DelayNs);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps;
    MI_SCL_OutPortParam_t    stParam;
    MI_SCL_CHANNEL           chnId;
    MI_SCL_PORT              portId;

    MI_BUG_ON(2277, !handle.OnPrintOut);
    MI_BUG_ON(2278, !pUsrData);
    pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    if (!pstOps->OnSCL_IMPL_GetOutputPortParam || !pstOps->OnSCL_IMPL_DisableOutputPort || !pstOps->OnSCL_IMPL_SetOutputPortParam
        || !pstOps->OnSCL_IMPL_EnableOutputPort)
    {
        DBG_ERR(2289, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 3);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    CamOsMemset(&stParam, 0, sizeof(stParam));
    chnId  = CamOsStrtoul(argv[2], NULL, 10);
    portId = CamOsStrtoul(argv[3], NULL, 10);
    pstOps->OnSCL_IMPL_GetOutputPortParam(pstDevRes->devId, chnId, portId, &stParam);
    if (!CamOsStrncmp("pixel", argv[1], 5) && argc > 4)
    {
        stParam.ePixelFormat = CamOsStrtoul(argv[4], NULL, 10);
    }
    else if (!CamOsStrncmp("compress", argv[1], 8) && argc > 4)
    {
        stParam.eCompressMode = CamOsStrtoul(argv[4], NULL, 10);
    }
    else if (!CamOsStrncmp("mirrorflip", argv[1], 10) && argc > 5)
    {
        stParam.bMirror = CamOsStrtoul(argv[4], NULL, 10);
        stParam.bFlip   = CamOsStrtoul(argv[5], NULL, 10);
    }
    else if (!CamOsStrncmp("crop", argv[1], 4) && argc > 7)
    {
        stParam.stSCLOutCropRect.u16X      = CamOsStrtoul(argv[4], NULL, 10);
        stParam.stSCLOutCropRect.u16Y      = CamOsStrtoul(argv[5], NULL, 10);
        stParam.stSCLOutCropRect.u16Width  = CamOsStrtoul(argv[6], NULL, 10);
        stParam.stSCLOutCropRect.u16Height = CamOsStrtoul(argv[7], NULL, 10);
    }
    else if (!CamOsStrncmp("size", argv[1], 4) && argc > 5)
    {
        stParam.stSCLOutputSize.u16Width  = CamOsStrtoul(argv[4], NULL, 10);
        stParam.stSCLOutputSize.u16Height = CamOsStrtoul(argv[5], NULL, 10);
    }
    else if (!CamOsStrncmp("all", argv[1], 3) && argc > 13)
    {
        stParam.ePixelFormat               = CamOsStrtoul(argv[4], NULL, 10);
        stParam.eCompressMode              = CamOsStrtoul(argv[5], NULL, 10);
        stParam.bMirror                    = CamOsStrtoul(argv[6], NULL, 10);
        stParam.bFlip                      = CamOsStrtoul(argv[7], NULL, 10);
        stParam.stSCLOutCropRect.u16X      = CamOsStrtoul(argv[8], NULL, 10);
        stParam.stSCLOutCropRect.u16Y      = CamOsStrtoul(argv[9], NULL, 10);
        stParam.stSCLOutCropRect.u16Width  = CamOsStrtoul(argv[10], NULL, 10);
        stParam.stSCLOutCropRect.u16Height = CamOsStrtoul(argv[11], NULL, 10);
        stParam.stSCLOutputSize.u16Width   = CamOsStrtoul(argv[12], NULL, 10);
        stParam.stSCLOutputSize.u16Height  = CamOsStrtoul(argv[13], NULL, 10);
    }
    else
    {
        handle.OnPrintOut(handle,
                          "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/mirrorflip/crop/size/all.\n", argc,
                          argv[1]);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstOps->OnSCL_IMPL_DisableOutputPort(pstDevRes->devId, chnId, portId);
    pstOps->OnSCL_IMPL_SetOutputPortParam(pstDevRes->devId, chnId, portId, &stParam);
    pstOps->OnSCL_IMPL_EnableOutputPort(pstDevRes->devId, chnId, portId);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_BOOL               bCrc;

    MI_BUG_ON(2374, !handle.OnPrintOut);
    MI_BUG_ON(2375, !pUsrData);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    portId    = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, portId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    bCrc = CamOsStrtoul(argv[3], NULL, 10);

    pstChnRes->stOutputPortRes[portId].stPortDebugInfo.bCrcCheck = bCrc;
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", chnId, portId, bCrc);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetByteWrite(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_SCL_IMPL_ByteWriteInfo_t *pstInfo;

    MI_BUG_ON(2416, !handle.OnPrintOut);
    MI_BUG_ON(2417, !pUsrData);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    portId    = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, portId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstInfo                 = &pstChnRes->stOutputPortRes[portId].stPortDebugInfo.stByteWriteDbgInfo;
    pstInfo->u8Enable       = CamOsStrtoul(argv[3], NULL, 10);
    pstInfo->u16PixelOffset = pstInfo->u8Enable == 1 ? CamOsStrtoul(argv[4], NULL, 10) : 0;
    handle.OnPrintOut(handle, "set chn %d, port %d, bytewrite(%d,%d)\n", chnId, portId, pstInfo->u8Enable, pstInfo->u16PixelOffset);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DebugPatenGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;

    MI_BUG_ON(2468, !handle.OnPrintOut);
    MI_BUG_ON(2469, !pUsrData);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stHalTopRes.stPatCfg.bEnable = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes->stHalTopRes.stPatCfg.eType   = CamOsStrtoul(argv[3], NULL, 10);
    pstChnRes->stHalTopRes.bPatChange       = TRUE;
    handle.OnPrintOut(handle, "set chn %d,patenGen enable %d,eType %d\n", chnId, pstChnRes->stHalTopRes.stPatCfg.bEnable,
                      pstChnRes->stHalTopRes.stPatCfg.eType);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_CallusermodeCfg_t *pstCfg;

    MI_BUG_ON(2511, !handle.OnPrintOut);
    MI_BUG_ON(2512, !pUsrData);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_IsDevCreated(pstDevRes->devId))
    {
        handle.OnPrintOut(handle, "devID[%d] is not Supported or not Create.\n", pstDevRes->devId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstCfg          = &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8DevId].stCmdqTimeoutDbgCfg[0];
    pstCfg->bEnable = CamOsStrtoul(argv[1], NULL, 10);
    CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
    CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
    CamOsSnprintf(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), "%s", argv[4]);
    handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", pstDevRes->devId, pstCfg->bEnable,
                      pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetOutputFilterType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U32                u32Type;

    MI_BUG_ON(2553, !handle.OnPrintOut);
    MI_BUG_ON(2554, !pUsrData);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    portId    = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, portId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u32Type = CamOsStrtoul(argv[3], NULL, 10);

    pstChnRes->stOutputPortRes[portId].eMhalFilterType = u32Type;
    handle.OnPrintOut(handle, "set chn %d, port %d, eMhalFilterType %d\n", chnId, portId, u32Type);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DoubleVsyncDrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_BOOL               bEnable;

    MI_BUG_ON(2596, !handle.OnPrintOut);
    MI_BUG_ON(2597, !pUsrData);
    if (!_MI_SCL_DEBUG_IsDevCreated(pstDevRes->devId))
    {
        handle.OnPrintOut(handle, "scl dev%d is not Supported or not Create.\n", pstDevRes->devId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    bEnable = CamOsStrtoul(argv[1], NULL, 10);

    (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8DevId].bDoubleVsyncDrop = bEnable;
    handle.OnPrintOut(handle, "scl dev%d Double Vsync Drop benable %d \n", u8DevId, bEnable);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetOutbufFailRet(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_S32                s32Ret;

    MI_BUG_ON(2625, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    s32Ret    = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.s32OutbufFailRet = s32Ret;
    handle.OnPrintOut(handle, "chn: %d, s32OutbufFailRet: %d\n", chnId, s32Ret);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetRingLineCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U16                u16LineCnt;

    MI_BUG_ON(2661, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul(argv[1], NULL, 10);
    portId    = CamOsStrtoul(argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || portId >= ARRAY_SIZE(pstChnRes->stOutputPortRes))
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, portId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u16LineCnt = CamOsStrtoul(argv[3], NULL, 10);

    pstChnRes->stOutputPortRes[portId].u16RingLineCnt = u16LineCnt;
    handle.OnPrintOut(handle, "set chn %d, port %d, sclID %d RingLineCnt %d\n", chnId, portId,
                      pstChnRes->stOutputPortRes[portId].u8SclId, u16LineCnt);
    return MI_SUCCESS;
}

static void MI_SCL_DEBUG_PrintMultringInfo(void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *         pstDevRes = pUsrData;
    MI_SCL_IMPL_MultiRingInfoRes_t stInfo;
    CamOsTimespec_t                stTime;
    MI_U64                         u64Ms;
    MI_U32                         u32Fence;

    CamOsMemset(&stInfo, 0, sizeof(stInfo));
    CamOsGetMonotonicTime(&stTime);
    u64Ms = (MI_U64)stTime.nNanoSec / 1000000;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_HAL_GetMultiRingHwInfo(&stInfo);
    u32Fence = pstDevRes->pstCmdQInf ? (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_DRVCFG_ReadFence(pstDevRes->pstCmdQInf) : 0xffff;
    if (stInfo.bValid == TRUE)
    {
        CamOsPrintf(KERN_DEBUG KERN_DEBUG
                    "[%llu.%llu]SCL Dev%d, Fence %u, entryIdx %d, chnIdx 0x%x, FrmIdx 0x%x, Status 0x%x, CurYAddr 0x%x, CurCAddr 0x%x, "
                    "CurYStart 0x%x, CurYSize 0x%x, CurCStart 0x%x, CurCSize 0x%x, LineCnt %d",
                    stTime.nSec, u64Ms, pstDevRes->devId, u32Fence, stInfo.u32EntryIdx, stInfo.u32ChnIdx, stInfo.u32FrmIdx,
                    stInfo.u32Status, stInfo.u32YAddr, stInfo.u32CAddr, stInfo.u32YStart, stInfo.u32YSize, stInfo.u32CStart,
                    stInfo.u32CSize, stInfo.u16LineCnt);
    }
    else
    {
        CamOsPrintf(KERN_DEBUG KERN_DEBUG "[%llu.%llu]SCL Dev%d, Fence %u, Lct: 0x%x, MFidx: 0x%x, MChnId: 0x%x", stTime.nSec, u64Ms,
                    pstDevRes->devId, u32Fence, stInfo.u16LineCnt, stInfo.u32FrmIdx, stInfo.u32ChnIdx);
    }
}

static MI_S32 MI_SCL_DEBUG_MultiringDbgEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32  u32IntervalMs = 5;
    MI_BOOL bEnable;

    MI_BUG_ON(2739, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    bEnable = CamOsStrtoul(argv[1], NULL, 10);
    if (argc > 2)
    {
        u32IntervalMs = CamOsStrtoul(argv[2], NULL, 10);
        if (!u32IntervalMs)
        {
            u32IntervalMs = 5;
        }
    }
    if (bEnable == FALSE && g_bMultiringMoniter == TRUE)
    {
        MI_DEBUG_UnRegisterMoniter(MI_SCL_DEBUG_PrintMultringInfo);
        g_bMultiringMoniter = FALSE;
        handle.OnPrintOut(handle, "UnRegisterMoniter!\n");
    }
    else if (bEnable == TRUE && g_bMultiringMoniter == FALSE)
    {
        if (MI_DEBUG_RegisterMoniter(MI_SCL_DEBUG_PrintMultringInfo, pUsrData, u32IntervalMs))
        {
            handle.OnPrintOut(handle, "RegisterMoniter FAIl !\n");
            return MI_SUCCESS;
        }
        g_bMultiringMoniter = TRUE;
        handle.OnPrintOut(handle, "intervalTime:%u\n", u32IntervalMs);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_MultiringPatch(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_U8                 u8PatchId;

    MI_BUG_ON(2785, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_IsDevCreated(pstDevRes->devId))
    {
        handle.OnPrintOut(handle, "dev%d is not supported or not create.\n", pstDevRes->devId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u8PatchId = CamOsStrtoul(argv[1], NULL, 10);

    (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32MultiringPatchID = u8PatchId;
    handle.OnPrintOut(handle, "set dev %d, use multiring patch id %d \n", pstDevRes->devId, u8PatchId);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnHAL_SCL_CHIP_GetProcessCnt(enHalInMode, pu16ProcessCnt);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_S32 MI_SCL_DEBUG_GetIrqStat(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_SCL_IMPL_IrqStat_t **ppstIrqStat)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    *ppstIrqStat = &(*g_pstSclModDbgParam)->pstSclModRes->astIrqInfo[enHalInMode].stIrqSt;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_S32 MI_SCL_DEBUG_GetFuncVal(MI_SCL_IMPL_FuncType_e eFuncType, MI_U8 *pu8FuncVal)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    *pu8FuncVal = (*g_pstSclModDbgParam)->pstModuleDbgAttr->au8Func[eFuncType];
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_S32 MI_SCL_DEBUG_GetDbgMsgLv(MI_U32 *pu32DbgMsgLv)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    *pu32DbgMsgLv = (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32DbgMsgLv;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_S32 MI_SCL_DEBUG_GetLimitRange(MI_BOOL *pbLimitRangeEn)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    *pbLimitRangeEn = (*g_pstSclModDbgParam)->pstModuleDbgAttr->bLimitRangeEn;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_S32 MI_SCL_DEBUG_SetFuncVal(MI_SCL_IMPL_FuncType_e eFuncType, MI_U8 u8FuncVal)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->au8Func[eFuncType] = u8FuncVal;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetDbgMsgLv(MI_U32 u32DbgMsgLv)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32DbgMsgLv = u32DbgMsgLv;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetLimitRange(MI_BOOL bLimitRangeEn)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->bLimitRangeEn = bLimitRangeEn;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetClk(MI_SCL_IMPL_ClkType_e eClkType, MI_U32 u32ClkIdx)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_SetClkGear(eClkType, u32ClkIdx);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t **ppstClkCfg)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    *ppstClkCfg = (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_GetClkCfg(eClkType);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_BUG_ON(1440, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid, ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid, Cnt, /path/, bOnlyDumpResChange, bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid, portid, bClearInput, bclearoutput, bcleardonebuff];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "\r\n\t\t\t [chnid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid, portid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid bclear];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid portid fpsint fpsfloat];\n");
    handle.OnPrintOut(handle, "\r\n ptsth            [chnid portid minptsinterval maxptsinterval];\n");
    handle.OnPrintOut(handle, "\r\n resethw          [chnid ];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [pixel chnid portid pixelmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [compress chnid portid compressmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [mirrorflip chnid portid bmirror bflip];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [crop chnid portid cropX cropY cropW cropH];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [size chnid portid sizeW sizeH];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [all chnid portid pixelmode compressmode bmirror bflip cropX cropY cropW cropH sizeW sizeH];\n");
    handle.OnPrintOut(handle, "\r\n crcmode          [chnid portid crcmode](0:not used, 1: used);\n");
    handle.OnPrintOut(handle, "\r\n bytewrite        [chnid portid En pixeloffset];\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t En:0:disable, 1:enable, 2:use internal calculation\n");
    handle.OnPrintOut(handle, "\r\n patengen         [chnid bEn patengenmode];\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t bEn: 0:disable 1:enable\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t patengenmode: 0:static 1:dynamic\n");
    handle.OnPrintOut(handle, "\r\n cmdqtimeout      [bEn keyword cmdline dumppath];\n");
    handle.OnPrintOut(handle, "\r\n outputfilter     [chnid portid filtertype];\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t filtertype: 0:auto 1:Bilinear 2:Bicubic\n");
    handle.OnPrintOut(handle, "\r\n cmdqdelay        [delaytimes(ns)];\n");
    handle.OnPrintOut(handle, "\r\n doublevsyncdrop  [bEnable];\n");
    handle.OnPrintOut(handle, "\r\n ringlinecnt      [chnid portid ringlinecnt];\n");
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcDbgFsCmd_t g_astSclDbgFsCmds[] = {
    {"stopchnl", MI_SCL_DEBUG_StopChnl},
    {"dumptaskfile", MI_SCL_DEBUG_DumpTaskFile},
    {"setatom", MI_SCL_DEBUG_SetInitAtom},
    {"clearbuf", MI_SCL_DEBUG_ClearBuf},
    {"debuglv", MI_SCL_DEBUG_Level},
    {"enableport", MI_SCL_DEBUG_EnablePort},
    {"clearbindq", MI_SCL_DEBUG_ClearBindQ},
    {"fpsth", MI_SCL_DEBUG_SetFpsThreshold},
    {"ptsth", MI_SCL_DEBUG_SetPtsThreshold},
    {"resethw", MI_SCL_DEBUG_ResetDev},
    {"cmdqdelay", MI_SCL_DEBUG_CMDQDelay},
    {"outputparam", MI_SCL_DEBUG_OutputParam},
    {"crcmode", MI_SCL_DEBUG_SetOutputCRCEn},
    {"bytewrite", MI_SCL_DEBUG_SetByteWrite},
    {"patengen", MI_SCL_DEBUG_DebugPatenGen},
    {"cmdqtimeout", MI_SCL_DEBUG_SetCmdqTimeOutInfo},
    {"outputfilter", MI_SCL_DEBUG_SetOutputFilterType},
    {"doublevsyncdrop", MI_SCL_DEBUG_DoubleVsyncDrop},
    {"setoutbuffailret", MI_SCL_DEBUG_SetOutbufFailRet},
    {"ringlinecnt", MI_SCL_DEBUG_SetRingLineCnt},
    {"multiringdbg", MI_SCL_DEBUG_MultiringDbgEn},
    {"multiringpatch", MI_SCL_DEBUG_MultiringPatch},
};

static MI_S32 MI_SCL_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astSclDbgFsCmds); i++)
    {
        if (g_astSclDbgFsCmds[i].fpExecCmd
            && !CamOsStrncmp(argv[0], g_astSclDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astSclDbgFsCmds[i].pu8Cmd) + 1))
        {
            g_astSclDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(2853, "no parsed cmd\n");
    MI_SCL_DEBUG_OnHelp(handle, u8DevId, pUsrData);
    return MI_SUCCESS;
}

static void *MI_SCL_DEBUG_DumpTaskThread(void *param)
{
    MI_DEBUG_SCL_DumpTask_t *pstTask = gp_stDbgSclDumpTask;
    MI_DEBUG_SCL_DumpFile_t *pstFile, *pstNext;
    void *                   pVirt;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (!CAM_OS_LIST_EMPTY(&pstTask->DumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFile, pstNext, &pstTask->DumpTaskList, stList)
            {
                pVirt = _MI_SCL_DEBUG_MiSysMap(pstFile->phyAddr, pstFile->u32Size, FALSE);
                _MI_SCL_DEBUG_WriteFile(pstFile->au8FileName, pVirt, pstFile->u32Size, 0);
                _MI_SCL_DEBUG_MiSysUnMap(pVirt);
                CamOsTsemDown(&pstTask->stDumpTask_semlock);
                CAM_OS_LIST_DEL(&pstFile->stList);
                CamOsTsemUp(&pstTask->stDumpTask_semlock);
                _MI_SCL_DEBUG_MiSysFreeByDev(pstFile->devId, pstFile->phyAddr);
                CamOsMemRelease(pstFile);
            }
        }
        CamOsMsSleepInterruptible(100);
    }
    return NULL;
}

static MI_S32 _MI_SCL_DEBUG_DumpTaskInit(void)
{
    CamOsThreadAttrb_t stAttr = {0};
    MI_S32             s32Ret = MI_ERR_SCL_NOTREADY;

    CamOsMemset(&stAttr, 0, sizeof(stAttr));
    if (gp_stDbgSclDumpTask)
    {
        DBG_ERR(2870, "has alloc mem DumpTaskHandle\n");
        goto FAIL;
    }
    gp_stDbgSclDumpTask = CamOsMemAlloc(sizeof(*gp_stDbgSclDumpTask));
    if (!gp_stDbgSclDumpTask)
    {
        DBG_ERR(2878, "fail to alloc mem DumpTaskHandle\n");
        s32Ret = MI_ERR_SCL_NOMEM;
        goto FAIL;
    }
    CamOsTsemInit(&gp_stDbgSclDumpTask->stDumpTask_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&gp_stDbgSclDumpTask->DumpTaskList);
    stAttr.szName     = "SCL_DumpTaskThread";
    stAttr.nPriority  = 30;
    stAttr.nStackSize = 0x800;
    if (CamOsThreadCreate(&gp_stDbgSclDumpTask->hDumptaskThread, &stAttr, MI_SCL_DEBUG_DumpTaskThread, NULL) == CAM_OS_OK)
    {
        return MI_SUCCESS;
    }
    DBG_ERR(2894, "create dumptask Thread Fail\n");
FAIL:
    if (gp_stDbgSclDumpTask)
    {
        CamOsMemRelease(gp_stDbgSclDumpTask);
        gp_stDbgSclDumpTask = NULL;
    }
    return s32Ret;
}

static MI_S32 _MI_SCL_DEBUG_DumpTaskDeInit(void)
{
    MI_DEBUG_SCL_DumpFile_t *pstFile, *pstNext;

    if (!gp_stDbgSclDumpTask)
    {
        return MI_SUCCESS;
    }
    CamOsThreadStop(gp_stDbgSclDumpTask->hDumptaskThread);
    if (!CAM_OS_LIST_EMPTY(&gp_stDbgSclDumpTask->DumpTaskList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFile, pstNext, &gp_stDbgSclDumpTask->DumpTaskList, stList)
        {
            CAM_OS_LIST_DEL(&pstFile->stList);
            _MI_SCL_DEBUG_MiSysFreeByDev(pstFile->devId, pstFile->phyAddr);
            CamOsMemRelease(pstFile);
        }
    }
    CamOsTsemDeinit(&gp_stDbgSclDumpTask->stDumpTask_semlock);
    CamOsMemRelease(gp_stDbgSclDumpTask);
    gp_stDbgSclDumpTask = NULL;
    return MI_SUCCESS;
}

void MI_DEBUG_Scl_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstProcOps;
    MI_SCL_IMPL_DebugfsOps_t *   pstDebugOps;

    pstProcOps = CamOsMemAlloc(sizeof(*pstProcOps));
    if (!pstProcOps)
    {
        DBG_ERR(2948, "fail to alloc mem\n");
        return;
    }
    pstDebugOps = CamOsMemAlloc(sizeof(*pstDebugOps));
    if (!pstDebugOps)
    {
        CamOsMemRelease(pstProcOps);
        DBG_ERR(2956, "fail to alloc mem pDebugCb\n");
        return;
    }
    CamOsMemset(pstProcOps, 0, sizeof(*pstProcOps));
    pstProcOps->OnDumpDevAttr       = MI_SCL_DEBUG_OnDumpDevAttr;
    pstProcOps->OnDumpChannelAttr   = MI_SCL_DEBUG_OnDumpChannelAttr;
    pstProcOps->OnDumpInputPortAttr = MI_SCL_DEBUG_OnDumpInputPortAttr;
    pstProcOps->OnDumpOutPortAttr   = MI_SCL_DEBUG_OnDumpOutPortAttr;
    pstProcOps->OnExecCmd           = MI_SCL_DEBUG_ProcOnExecCmd;
    pstProcOps->OnDbgHalInit        = HAL_SCL_DEBUG_Init;
    pstProcOps->OnDbgHalDeInit      = HAL_SCL_DEBUG_DeInit;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SCL, pstProcOps, (void ***)&g_pstSclModDbgParam) || !MI_SCL_DEBUG_GetHalProcfsOps())
    {
        DBG_ERR(2986, "scl debug ops register fail\n");
        goto EXIT;
    }
    pstDebugOps->fpPrepareInputTask       = MI_SCL_DEBUG_PrepareInputTask;
    pstDebugOps->fpPrepareOutTaskMetaInfo = MI_SCL_DEBUG_PrepareOutTaskMetaInfo;
    pstDebugOps->fpEnqueOutputTask        = MI_SCL_DEBUG_EnqueOutputTask;
    pstDebugOps->fpBarrierInputTask       = MI_SCL_DEBUG_BarrierInputTask;
    pstDebugOps->fpDequeInputTask         = MI_SCL_DEBUG_DequeInputTask;
    pstDebugOps->fpCheckOutputTask        = MI_SCL_DEBUG_CheckOutputTask;
    pstDebugOps->fpDequeOutputTask        = MI_SCL_DEBUG_DequeOutputTask;
    pstDebugOps->fpDumpCmdqTimeOutInfo    = MI_SCL_DEBUG_DumpCmdqTimeOutInfo;
    pstDebugOps->fpCallBackEnterFuncDbg   = MI_SCL_DEBUG_CallBackEnterFuncDbg;
    if (!MI_SCL_DEBUG_GetHalProcfsOps() || !MI_SCL_DEBUG_GetHalProcfsOps()->OnMI_SCL_RegisterDbgCb
        || MI_SCL_DEBUG_GetHalProcfsOps()->OnMI_SCL_RegisterDbgCb(pstDebugOps))
    {
        DBG_ERR(3003, "scl pDebugCb register fail\n");
        goto EXIT;
    }
    if (_MI_SCL_DEBUG_DumpTaskInit())
    {
        DBG_ERR(3010, "scl DumpTaskInit fail\n");
    }
EXIT:
    CamOsMemRelease(pstProcOps);
    CamOsMemRelease(pstDebugOps);
    CamOsPrintf("mi scl debug init success\n");
}

void MI_DEBUG_Scl_DeInit(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SCL, NULL, (void ***)&g_pstSclModDbgParam);
    if (g_pstSclModDbgParam && *g_pstSclModDbgParam && MI_SCL_DEBUG_GetHalProcfsOps()
        && MI_SCL_DEBUG_GetHalProcfsOps()->OnMI_SCL_UnRegisterDbgCb)
    {
        MI_SCL_DEBUG_GetHalProcfsOps()->OnMI_SCL_UnRegisterDbgCb();
    }
    _MI_SCL_DEBUG_DumpTaskDeInit();
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SCL);
    CamOsPrintf("mi scl debug deinit success\n");
}
