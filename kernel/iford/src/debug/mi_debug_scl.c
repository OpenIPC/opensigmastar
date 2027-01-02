#include <linux/kernel.h>
#include <linux/umh.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../scl/hal_common/mhal_vpe.h"
#include "mi_scl_datatype.h"
#include "scl/mi_scl_internal_datatype.h"
#include "../scl/hal_common/iford/hal_scl_platform.h"
#include "../scl/hal_common/iford/hal_scl_utility.h"
#include "scl_init.h"
#include "../scl/mi_scl_impl_datatype.h"
#include "mi_rgn_datatype.h"
#include "hal_debug.h"

#define SCL_MAX_DEV_NUM 2
#define SCL_MAX_PORT_NUM 3
#define SCL_DEBUG_CMD_NUM 16
#define SCL_DUMP_NAME_LEN 128
#define SCL_DUMP_ALL_PORTS 0x7fffffff

#define SCL_DBGLV_BUF  0x1
#define SCL_DBGLV_DROP 0x2
#define SCL_DBGLV_PTS  0x4
#define SCL_DBGLV_TIME 0x10

#define SCL_DUMP_INFO_SIZE 0x1000

struct MI_DEBUG_SCL_DumpTask_s
{
    struct CamOsListHead_t DumpTaskList;
    CamOsTsem_t stDumpTask_semlock;
    CamOsThread hDumptaskThread;
};

typedef struct MI_DEBUG_SCL_DumpTask_s MI_DEBUG_SCL_DumpTask_t;

typedef struct
{
    struct CamOsListHead_t stList;
    MI_U8 au8FileName[SCL_DUMP_NAME_LEN];
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_SCL_DEV devId;
} MI_DEBUG_SCL_DumpFile_t;

MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;
static MI_DEBUG_SCL_DumpTask_t *gp_stDbgSclDumpTask;
static MI_BOOL bRegisterMoniter;

MI_SYS_DRV_HANDLE g_miSclDeBugHandle;

static __always_inline MI_U64 _MI_SCL_DEBUG_GetTimeUs(void)
{
    CamOsTimespec_t stTime;

    CamOsGetMonotonicTime(&stTime);
    return stTime.nSec * 1000000 + stTime.nNanoSec / 1000;
}

static __always_inline MI_U64 _MI_SCL_DEBUG_DiffUs(MI_U64 u64A, MI_U64 u64B)
{
    return u64A < u64B ? u64B - u64A : u64A - u64B;
}

static __always_inline MI_BOOL _MI_SCL_DEBUG_IsDevCreated(MI_SCL_DEV devId)
{
    return devId < ARRAY_SIZE((*g_pstSclModDbgParam)->pstSclModRes->stDevRes)
           && (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId].bCreate == TRUE;
}

static __always_inline MI_SCL_IMPL_ChnRes_t *_MI_SCL_DEBUG_GetChn(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    if (!_MI_SCL_DEBUG_IsDevCreated(devId) || chnId >= (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2)
    {
        return NULL;
    }
    pstChnRes = (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId].pstChnRes[chnId];
    return pstChnRes && pstChnRes->bCreate == TRUE ? pstChnRes : NULL;
}

static __always_inline void _MI_SCL_DEBUG_PrintCbStat(MI_SYS_DEBUG_HANDLE_t handle, char *szFmt, MI_SCL_IMPL_DbgCBFunc_t *pstStat)
{
    handle.OnPrintOut(handle, szFmt, pstStat->u64Cnt, pstStat->u64MaxIntervalEnterTime[0], pstStat->u64MinIntervalEnterTime[0]);
}

static MI_SCL_IMPL_ProcfsOps_t *MI_SCL_DEBUG_GetHalProcfsOps(void)
{
    if (!g_pstSclModDbgParam || !*g_pstSclModDbgParam || !(*g_pstSclModDbgParam)->pstSclProcfsOps)
    {
        DBG_WRN(92, "proc ops is NULL\n");
        return NULL;
    }
    return (*g_pstSclModDbgParam)->pstSclProcfsOps;
}

static MS_S32 _MI_SCL_DEBUG_MiSysAllocByDev(MI_SCL_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_SCL_IMPL_DevRes_t *   pstDevRes  = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDbgAttr = &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[devId];
    MS_S32                    s32Ret;

    MI_BUG_ON(148, !phyAddr);
    if (!pstDevRes->bCreate)
    {
        DBG_ERR(152, "Dev %d, not Create cannot alloc \n");
        return -1;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstDevRes->hMiDev, 0, NULL, pu8Name, u32Size, phyAddr, FALSE);
    if (pstDbgAttr->bProtectBuff == TRUE
        && !CamOsStrncmp((char *)pu8Name, (char *)pstDbgAttr->s8ProtectBuffName, CamOsStrlen((char *)pu8Name) + 1))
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
        DBG_ERR(192, "Dev %d, not Create cannot alloc \n");
        return -1;
    }
    if (pstDbgAttr->bProtectBuff == TRUE && phyAddr == pstDbgAttr->phyProtectBuff)
    {
        g_mi_sys_internal_apis.mi_sys_SetMiuProtect(0, 3, pstDbgAttr->s8IPClientId, (phyAddr + 0x1fff) & ~0x1fffULL,
                                                    (phyAddr + pstDbgAttr->u32ProtectBuffSize) & ~0x1fffULL, 0);
    }
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, 0, phyAddr);
}

static void *_MI_SCL_DEBUG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size)
{
    return g_mi_sys_internal_apis.mi_sys_Vmap(u64PhyAddr, u32Size, FALSE);
}

static void _MI_SCL_DEBUG_MiSysUnMap(void *pVirtAddr)
{
    MI_BUG_ON(220, !pVirtAddr);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
}

static void _MI_SCL_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    CamFsFd fd;

    if (CamFsOpen(&fd, (char *)pu8Name, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(232, "Open %s Faild\n", pu8Name);
        return;
    }
    CamFsSeek(fd, 0, CAM_FS_SEEK_SET);
    if (CamFsWrite(fd, pu8Buf, u32Len) != u32Len)
    {
        DBG_ERR(239, "fwrite %s fail\n", pu8Name);
    }
    else
    {
        DBG_WRN(243, "dump file %s ok len%d offset%d\n", pu8Name, u32Len, 0);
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
        DBG_ERR(265, "alloc fail \n");
        return;
    }
    CamOsMemset(pstFile, 0, sizeof(*pstFile));
    pstFile->u32Size = u32BuffSize;
    pstFile->devId   = DevId;
    u32Len           = CamOsStrlen((char *)pFileName);
    if (u32Len > SCL_DUMP_NAME_LEN)
    {
        DBG_ERR(280, "FileName[%s] Len[%d] overflow MAX_CHAR_NUM[%d]\n", pFileName, u32Len, SCL_DUMP_NAME_LEN);
        CamOsMemRelease(pstFile);
        return;
    }
    CamOsMemcpy(pstFile->au8FileName, pFileName, u32Len);
    if (_MI_SCL_DEBUG_MiSysAllocByDev(DevId, (MS_U8 *)("mi_scl_dumptaskbuffer"), u32BuffSize, &pstFile->phyAddr))
    {
        DBG_ERR(288, "alloc fail \n");
        CamOsMemRelease(pstFile);
        return;
    }
    g_mi_sys_internal_apis.mi_sys_MemcpyPa(pstFile->phyAddr, phyAddr, u32BuffSize);
    CamOsTsemDown(&pstTask->stDumpTask_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstFile->stList, &pstTask->DumpTaskList);
    CamOsTsemUp(&pstTask->stDumpTask_semlock);
}

#define SCL_DUMP_INFO(szBuf, fmt, ...) \
    CamOsSnprintf(szBuf + CamOsStrlen(szBuf), SCL_DUMP_INFO_SIZE - CamOsStrlen(szBuf), fmt, ##__VA_ARGS__)

static MI_S32 _MI_SCL_DEBUG_WriteMapConvert(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo)
{
    MI_SYS_FbcData_t *pstFbcData;
    MI_U64 u64Ts = _MI_SCL_DEBUG_GetTimeUs();
    MI_PHY phyBuffer = 0;
    MI_U32 u32RealBufHeight;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 *pu8FileName;
    char *pu8AddrInfo;
    char *pcPlane;
    MI_U32 i;

    pstFbcData       = &pstInputTask->pastInputPortBufInfo[0]->stFbcData;
    u32RealBufHeight = pstFbcData->ePhylayoutType == NORMAL_FRAME_DATA ? pstFbcData->u16Height : pstFbcData->u16RingHeapTotalLines;
    pu8FileName      = CamOsMemAlloc(SCL_DUMP_NAME_LEN);
    if (!pu8FileName)
    {
        DBG_ERR(324, "alloc  file name buffer %d fail \n", SCL_DUMP_NAME_LEN);
        return MI_ERR_SCL_NOMEM;
    }
    for (i = 0; i < 2; i++)
    {
        pcPlane = i ? "c" : "y";
        CamOsSprintf((char *)pu8FileName, "%s/scl_chn%dinport_map_comp_data_%s_%llu.yuv", pstChnDebugInfo->s8DumpFilePath, pstInputTask->u16ChnId, pcPlane, u64Ts);
        _MI_SCL_DEBUG_AddWriteFileList(devId, pu8FileName, u32RealBufHeight * pstFbcData->u32Stride[i], pstFbcData->phyAddr[i]);
        CamOsSprintf((char *)pu8FileName, "%s/scl_chn%dinport_map_offset_table_%s_%llu.bin", pstChnDebugInfo->s8DumpFilePath, pstInputTask->u16ChnId, pcPlane, u64Ts);
        _MI_SCL_DEBUG_AddWriteFileList(devId, pu8FileName, pstFbcData->u32FbcTableSize[i], pstFbcData->phyFbcTableAddr[i]);
    }
    if (_MI_SCL_DEBUG_MiSysAllocByDev(devId, (MS_U8 *)("mi_scl_dumpAddrInfo"), SCL_DUMP_INFO_SIZE, &phyBuffer))
    {
        DBG_ERR(349, "alloc mi_scl_dumpAddrInfo fail \n");
        s32Ret = MI_ERR_SCL_NOMEM;
        goto exit;
    }
    CamOsSprintf((char *)pu8FileName, "%s/scl_chn%dinport_addr_info_%llu.txt", pstChnDebugInfo->s8DumpFilePath, pstInputTask->u16ChnId, u64Ts);
    pu8AddrInfo = _MI_SCL_DEBUG_MiSysMap(phyBuffer, SCL_DUMP_INFO_SIZE);
    CamOsSnprintf(pu8AddrInfo, SCL_DUMP_INFO_SIZE, "ePhylayoutType: %d\n", pstFbcData->ePhylayoutType);
    SCL_DUMP_INFO(pu8AddrInfo, "width: %u\n", pstFbcData->u16Width);
    SCL_DUMP_INFO(pu8AddrInfo, "height: %u\n", pstFbcData->u16Height);
    SCL_DUMP_INFO(pu8AddrInfo, "stride: %u, %u\n", pstFbcData->u32Stride[0], pstFbcData->u32Stride[1]);
    SCL_DUMP_INFO(pu8AddrInfo, "bufSize: %u\n", pstFbcData->u32BufSize);
    SCL_DUMP_INFO(pu8AddrInfo, "data y c size: (%u, %u)\n", pstFbcData->u32Stride[0] * u32RealBufHeight, pstFbcData->u32Stride[1] * u32RealBufHeight);
    SCL_DUMP_INFO(pu8AddrInfo, "offset y c size: (%u, %u)\n", pstFbcData->u32FbcTableSize[0], pstFbcData->u32FbcTableSize[1]);
    SCL_DUMP_INFO(pu8AddrInfo, "u16RingBufStartLine: %u\n", pstFbcData->u16RingBufStartLine);
    SCL_DUMP_INFO(pu8AddrInfo, "u16RingBufEndLine: %u\n", pstFbcData->u16RingBufEndLine);
    SCL_DUMP_INFO(pu8AddrInfo, "u16RingHeapTotalLines: %u\n", pstFbcData->u16RingHeapTotalLines);
    _MI_SCL_DEBUG_AddWriteFileList(devId, pu8FileName, CamOsStrlen(pu8AddrInfo), phyBuffer);
    _MI_SCL_DEBUG_MiSysUnMap(pu8AddrInfo);
    _MI_SCL_DEBUG_MiSysFreeByDev(devId, phyBuffer);
exit:
    CamOsMemRelease(pu8FileName);
    return s32Ret;
}

static void _MI_SCL_DEBUG_WriteInTaskFile(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_ChnRes_t *   pstChnRes = pstModRes->stDevRes[pstModRes->stDevRes[devId].devId].pstChnRes[pstInputTask->u16ChnId];
    MI_SYS_BufInfo_t *       pstBuf;
    CamOsTimespec_t          stTime;
    MI_PHY                   phyAddr[8];
    MI_U32                   u32Planes, u32Stride, u32Height, u32Pixel, u32Size, i;
    MI_U64                   u64Time;
    MI_U8 *                  pu8Name;

    CamOsGetMonotonicTime(&stTime);
    pu8Name = CamOsMemAlloc(SCL_DUMP_NAME_LEN);
    if (!pu8Name)
    {
        DBG_ERR(409, "alloc  file name buffer %d fail \n", SCL_DUMP_NAME_LEN);
        goto EXIT;
    }
    pstBuf = pstInputTask->pastInputPortBufInfo[0];
    if (!pstBuf)
    {
        DBG_KMSG(416, "chn%d input0 buffer info %px \n", pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]);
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
            DBG_ERR(452, "buffer type %d not support \n", pstBuf->eBufType);
            goto RELEASE;
    }
    u64Time = stTime.nSec * 1000000 + stTime.nNanoSec / 1000;
    for (i = 0; i < u32Planes; i++)
    {
        CamOsSprintf((char *)pu8Name, "%s/scl_chn%dinport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnRes->stChnDbgInfo.s8DumpFilePath,
                     pstInputTask->u16ChnId, 0, i, u32Stride, u32Height, u32Pixel, pstInputTask->u16TaskFence, u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, pu8Name, u32Size, phyAddr[i]);
    }
RELEASE:
    CamOsMemRelease(pu8Name);
EXIT:
    pstChnRes->stChnDbgInfo.u16DumpTaskFileNum--;
}

#define SCL_DUMP_OUT_NAME(suffix)                                                                                                                  \
    CamOsSprintf((char *)u8FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_" suffix "%llu.yuv", pstChnDebugInfo->s8DumpFilePath,        \
                 pstChnTask->u16ChnId, u32PortId, u32Stride, u16Height, ePixel, pstOutputBufferInfo->eCompressMode, pstChnTask->u16TaskFence, u64Ts)

static void _MI_SCL_DEBUG_WriteOutTaskFile(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    MI_SCL_IMPL_ModuleRes_t *pstModRes             = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo              = pstModRes->stDevRes[pstModRes->stDevRes[devId].devId].pstChnRes[pstChnTask->u16ChnId];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo      = &pstChnnInfo->stChnDbgInfo;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBufferInfo;
    MI_SCL_IMPL_PortDebugInfo_t *pstOutputPortDebugInfo;
    MI_BOOL bDump = FALSE;
    MI_U32 u32PortId, u32BuffSize, u32Stride;
    MI_U16 u16Width, u16Height, u16RealHeight;
    MI_SYS_PixelFormat_e ePixel;
    MI_U64 u64Ts;

    pstOutputRes = CamOsMemAlloc(sizeof(*pstOutputRes) * SCL_MAX_PORT_NUM);
    if (!pstOutputRes)
    {
        DBG_WRN(484, "CamOsMemAlloc fail size %d \n", sizeof(*pstOutputRes) * SCL_MAX_PORT_NUM);
        goto exit;
    }
    CamOsMemset(pstOutputRes, 0, sizeof(*pstOutputRes) * SCL_MAX_PORT_NUM);
    u64Ts = _MI_SCL_DEBUG_GetTimeUs();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_TRANS_SysOutputTaskToCommonBufferInfo(pstChnnInfo, pstChnTask, pstOutputRes);
    for (u32PortId = 0; u32PortId < SCL_MAX_PORT_NUM; u32PortId++)
    {
        pstOutputBufferInfo = &pstOutputRes[u32PortId].stOutputBufferInfo;
        if (!pstChnTask->pastOutputPortBufInfo[u32PortId] || !pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[0]
            || pstOutputBufferInfo->ePhylayoutType == REALTIME_FRAME_DATA)
        {
            continue;
        }
        u32BuffSize            = pstOutputBufferInfo->u32BufSize;
        u32Stride              = pstOutputBufferInfo->stPlaneBuffInfo[0].u32Stride[0];
        u16Height              = pstOutputBufferInfo->stBufferRect.u16Height;
        u16Width               = pstOutputBufferInfo->stBufferRect.u16Width;
        ePixel                 = pstOutputBufferInfo->ePixelFormat;
        pstOutputPortDebugInfo = &pstChnnInfo->stOutputPortRes[u32PortId].stPortDebugInfo;
        u16RealHeight          = u16Height;
        if (pstOutputBufferInfo->ePhylayoutType == RINGBUF_FRAME_DATA && !pstModuleDbgAttr->bEnableMultiRing)
        {
            u16RealHeight = pstOutputBufferInfo->u16RingBufRealTotalHeight;
        }
        if (!pstChnDebugInfo->bOnlyDumpResChange || pstOutputPortDebugInfo->u16DumpLastW != u16Width || pstOutputPortDebugInfo->u16DumpLastH != u16RealHeight)
        {
            MI_U8 u8FileName[SCL_DUMP_NAME_LEN] = {0};

            if (pstChnDebugInfo->bDumpPort != SCL_DUMP_ALL_PORTS && pstChnDebugInfo->bDumpPort != u32PortId)
            {
                continue;
            }
            pstOutputPortDebugInfo->u16DumpLastW = u16Width;
            pstOutputPortDebugInfo->u16DumpLastH = u16RealHeight;
            if (pstOutputBufferInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                SCL_DUMP_OUT_NAME("");
                _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, u32BuffSize, pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[0]);
            }
            else if (pstOutputBufferInfo->eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                SCL_DUMP_OUT_NAME("Ydata_");
                _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, u32BuffSize * 2 / 3, pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[0]);
                SCL_DUMP_OUT_NAME("Cdata_");
                _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, u32BuffSize / 3, pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[1]);
                SCL_DUMP_OUT_NAME("YHeader_");
                _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, pstOutputBufferInfo->u32FbcTableSize[0], pstOutputBufferInfo->phyFbcTableAddr[0]);
                SCL_DUMP_OUT_NAME("CHeader_");
                _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, pstOutputBufferInfo->u32FbcTableSize[1], pstOutputBufferInfo->phyFbcTableAddr[1]);
            }
            bDump = TRUE;
        }
    }
exit:
    if (!pstOutputRes || bDump)
    {
        pstChnDebugInfo->u16DumpTaskFileNum--;
    }
    if (!pstChnDebugInfo->u16DumpTaskFileNum)
    {
        pstChnDebugInfo->bOnlyDumpResChange = FALSE;
        pstChnDebugInfo->bDumpPort          = SCL_DUMP_ALL_PORTS;
    }
    if (pstOutputRes)
    {
        CamOsMemRelease(pstOutputRes);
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
            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(614, "scl_FirstFrameDone");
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
            DBG_WRN(635, "chn%d, port %d, curfps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u16ChnId, i, pstDbg->u16PortFps,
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

MI_S32 MI_SCL_DEBUG_PrepareInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr      = &(*g_pstSclModDbgParam)->pstSclModRes->stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SYS_BufInfo_t *pstBufInfo;
    void *pBuffer;
    MI_U32 u32BuffSize;

    if (pstChnDebugInfo->bClearBindQ == TRUE)
    {
        if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s]:[%d]bClearBindQ %d Drop input\n", __FUNCTION__, 808, pstChnDebugInfo->bClearBindQ);
        }
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s]:[%d]Prepare CostTime %llu, Isr->Prepare time %llu \n", __FUNCTION__, 815,
                 _MI_SCL_DEBUG_DiffUs(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime, pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime),
                 _MI_SCL_DEBUG_DiffUs(pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime, pstSclIsrAttr->u64FrameDoneTime));
    }
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS && pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && pstChnDebugInfo->bClearInputBuffer == TRUE)
    {
        pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            u32BuffSize = pstBufInfo->stFrameData.u32BufSize;
            pBuffer     = g_mi_sys_internal_apis.mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], u32BuffSize, FALSE);
            CamOsMemset(pBuffer, 0, u32BuffSize);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pBuffer);
        }
    }
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s]:[%d]drop task cnt %llu \n", __FUNCTION__, 838, pstChnDebugInfo->u64DropTaskCnt);
        }
    }
    if (pstInputTask->pastInputPortBufInfo[0] && (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_PTS))
    {
        DBG_CONT("[%s]:[%d][SCL Input PTS] DevId = %d, ChnId= %d, PortId=%d, PTS = %llu\n", __FUNCTION__, 845, pstChnRes->devId, pstInputTask->u16ChnId, 0,
                 pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_PrepareOutTaskMetaInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                           mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s]:[%d]drop task cnt %llu \n", __FUNCTION__, 878, pstChnDebugInfo->u64DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_EnqueOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_TaskStatus_e eTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s]:[%d]enque %llu, Prepare->Enque time %llu \n", __FUNCTION__, 896,
                 _MI_SCL_DEBUG_DiffUs(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime, pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime),
                 _MI_SCL_DEBUG_DiffUs(pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime, pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime));
    }
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s]:[%d]drop task cnt %llu \n", __FUNCTION__, 903, pstChnDebugInfo->u64DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_BarrierInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    pstChnDbgInfo->stBarierFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstChnDbgInfo->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s]:[%d]Barrier CostTime %llu, Enque->Barrier time %llu \n", __FUNCTION__, 920,
                 _MI_SCL_DEBUG_DiffUs(pstChnDbgInfo->stBarierFuncDbg.u64DoneTime, pstChnDbgInfo->stBarierFuncDbg.u64EnterTime),
                 _MI_SCL_DEBUG_DiffUs(pstChnDbgInfo->stBarierFuncDbg.u64EnterTime, pstChnDbgInfo->stEnqueFuncDbg.u64DoneTime));
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DequeInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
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

MI_S32 MI_SCL_DEBUG_CheckOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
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
            DBG_CONT("[%s]:[%d]Drop task cnt %llu \n", __FUNCTION__, 971, pstChnRes->stChnDbgInfo.u64DropTaskCnt);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DequeOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U64 u64PtsInterval;
    MI_U32 u32PortId;

    _MI_SCL_DEBUG_GetBufCnt(pstChnRes, pstOutputTask);
    for (u32PortId = 0; u32PortId < SCL_MAX_PORT_NUM; u32PortId++)
    {
        pstBufInfo       = pstOutputTask->pastOutputPortBufInfo[u32PortId];
        pstPortDebugInfo = &pstChnRes->stOutputPortRes[u32PortId].stPortDebugInfo;
        if (!pstBufInfo || pstOutputTask->bRewindOutputPortBuf[u32PortId] || pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
        {
            continue;
        }
        u64PtsInterval = pstBufInfo->u64Pts - pstPortDebugInfo->u64LastPts;
        if ((pstPortDebugInfo->u64PtsIntervalMaxUs && u64PtsInterval > pstPortDebugInfo->u64PtsIntervalMaxUs)
            || u64PtsInterval < pstPortDebugInfo->u64PtsIntervalMinUs)
        {
            DBG_WRN(1006, "Dev %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstChnRes->devId, pstOutputTask->u16ChnId, u32PortId,
                    pstPortDebugInfo->u64PtsIntervalMaxUs, pstPortDebugInfo->u64PtsIntervalMinUs, u64PtsInterval);
        }
        pstPortDebugInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts;
        if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_PTS)
        {
            DBG_CONT("[%s]:[%d][SCL Output PTS] DevId = %d,ChnId = %d,PortId = %d, PTS = %llu\n", __FUNCTION__, 1012, pstChnRes->devId, pstOutputTask->u16ChnId,
                     u32PortId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts);
        }
        if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_BUF)
        {
            DBG_CONT("[%s]:[%d]scl realpass free port %d, addr[0x%llx, 0x%llx, 0x%llx] \n", __FUNCTION__, 1021, u32PortId, pstBufInfo->stFrameData.phyAddr[0],
                     pstBufInfo->stFrameData.phyAddr[1], pstBufInfo->stFrameData.phyAddr[2]);
        }
    }
    pstChnDebugInfo->stDequeFuncDbg.u64DoneTime = _MI_SCL_DEBUG_GetTimeUs();
    if (pstChnDebugInfo->u32Dbglev & SCL_DBGLV_TIME)
    {
        DBG_CONT("[%s]:[%d]deque output CostTime %llu, Barrier->Deque time %llu \n", __FUNCTION__, 1029,
                 _MI_SCL_DEBUG_DiffUs(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime, pstChnDebugInfo->stDequeFuncDbg.u64EnterTime),
                 _MI_SCL_DEBUG_DiffUs(pstChnDebugInfo->stDequeFuncDbg.u64EnterTime, pstChnDebugInfo->stBarierFuncDbg.u64DoneTime));
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DumpCmdqTimeOutInfo(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr           = &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_CallusermodeCfg_t *pstCmdqTimeoutDbgCfg = &pstDevDbgAttr->stCmdqTimeoutDbgCfg[0];
    MI_S32 s32Ret                                     = MI_SUCCESS;

    if (pstCmdqTimeoutDbgCfg->bEnable)
    {
        HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(pstDevRes);
    }
    if (pstCmdqTimeoutDbgCfg->bEnable == TRUE)
    {
        char s8TempKeyword[128] = {0};
        char s8TempCmdLine[128] = {0};
        char *argv[]            = {s8TempKeyword, "-c", s8TempCmdLine, NULL};
        char *envp[]            = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

        CamOsSnprintf(s8TempKeyword, sizeof(s8TempKeyword), "%s", "/bin/sh");
        CamOsSnprintf(s8TempCmdLine, sizeof(s8TempCmdLine), "%s %s %s %s", pstCmdqTimeoutDbgCfg->s8KeyWord, pstCmdqTimeoutDbgCfg->s8CmdLine, ">>",
                      pstCmdqTimeoutDbgCfg->s8DumpInfoPath);
        s8TempCmdLine[CamOsStrlen(s8TempCmdLine) + 1] = 0;
        s8TempKeyword[CamOsStrlen(s8TempKeyword) + 1] = 0;
        DBG_CONT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 1071, pstDevRes->devId, 0, argv[0], argv[1], argv[2]);
        s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
        DBG_CONT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 1076, pstDevRes->devId, 0, argv[0], argv[1], argv[2], s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    const char *szName;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            szName = "YUV422YUYV";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            szName = "YUV422UYVY";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            szName = "YUV422YVYU";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            szName = "YUV422VYUY";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            szName = "ARGB8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            szName = "ABGR8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            szName = "BGRA8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            szName = "RGB565";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            szName = "ARGB1555";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            szName = "ARGB4444";
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            szName = "I2";
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            szName = "I4";
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            szName = "I8";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            szName = "YUV422SP";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            szName = "YUV420SP";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            szName = "NV21";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            szName = "TILE420";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            szName = "YUV422P";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            szName = "YUV420P";
            break;
        case E_MI_SYS_PIXEL_FRAME_FBC_420:
            szName = "FBC420";
            break;
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            szName = "GRAY8";
            break;
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX:
            szName = "MAX";
            break;
        default:
            szName = "ERR";
            break;
    }
    CamOsSprintf(sPixel, "%s", szName);
    return MI_SUCCESS;
}

void MI_SCL_DEBUG_BindTypeToString(MI_SYS_BindType_e eBindType, char *sBindType)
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

MI_S32 MI_SCL_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbglAttr;
    MI_SCL_IMPL_ModuleRes_t *pstModuleRes;
    u32 u32Val;
    int v0_00;

    pstModuleRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_BUG_ON(1331, !handle.OnPrintOut);
    v0_00 = 0;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL module info --------------------------------\n" );
    handle.OnPrintOut(handle, "%9s%6s%9s%12s\n", "InitCnt", "chip", "version", "UseSclMask");
    handle.OnPrintOut(handle, "%9d", pstModuleRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModuleRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d", pstModuleRes->u32ChipRevision);
    handle.OnPrintOut(handle, "0x%10x\n", pstModuleRes->u32HaveUsedHWScl);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL module info --------------------------------\n" );
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%5s%10s%11s%7s%9s%8s%10s%12s%7s%9s%8s%7s%8s\n", "DevID", "refcnt", "src", "sclmask", "cmdq", "IrqEn", "IrqMode", "Irqnum", "VsyncCnt", "CrcFailCnt", "FDCnt", "DropCnt", "LdCnt", "DVCnt", "rstcnt");
    do
    {
        pstModuleRes = (*g_pstSclModDbgParam)->pstSclModRes;
        u32Val = pstModuleRes->stSclIsrAttr[v0_00].devId;
        if ((u32Val < 2) && (pstModuleRes->stDevRes[u32Val].bCreate == 1))
        {
            pstModuleDbglAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
            handle.OnPrintOut(handle, "%7d", u32Val);
            handle.OnPrintOut(handle, "%8d", pstModuleRes->stDevRes[u32Val].u32CreateRefCnt);
            handle.OnPrintOut(handle, "%5d", v0_00);
            handle.OnPrintOut(handle, "0x%7x", pstModuleRes->stDevRes[u32Val].stSclDevAttr.u32NeedUseHWOutPortMask);
            handle.OnPrintOut(handle, "%11px", pstModuleRes->stDevRes[u32Val].pstCmdQInf);
            handle.OnPrintOut(handle, "%7d", (u32)pstModuleRes->stSclIsrAttr[v0_00].stMhalIrqCfg.u8En);
            handle.OnPrintOut(handle, "%9d", pstModuleRes->stSclIsrAttr[v0_00].stMhalIrqCfg.enIrqMode);
            handle.OnPrintOut(handle, "%8d", pstModuleRes->stSclIsrAttr[v0_00].u32IrqNum);
            handle.OnPrintOut(handle, "%10d", pstModuleRes->stSclIsrAttr[v0_00].u32VsyncCnt);
            handle.OnPrintOut(handle, "%12d", pstModuleRes->stSclIsrAttr[v0_00].u32CrcFailCnt);
            handle.OnPrintOut(handle, "%7d", pstModuleRes->stSclIsrAttr[v0_00].u32FrameDoneCnt);
            handle.OnPrintOut(handle, "%9d", pstModuleRes->stSclIsrAttr[v0_00].u32FrameDropCnt);
            handle.OnPrintOut(handle, "%2d,%2d,%2d", pstModuleRes->stSclIsrAttr[v0_00].u32LowLatencyIsrCnt[0], pstModuleRes->stSclIsrAttr[v0_00].u32LowLatencyIsrCnt[1], pstModuleRes->stSclIsrAttr[v0_00].u32LowLatencyIsrCnt[2]);
            handle.OnPrintOut(handle, "%7d", pstModuleRes->stSclIsrAttr[v0_00].u32DoubleVsyncCnt);
            handle.OnPrintOut(handle, "%8d\n", pstModuleDbglAttr->stDevDbgAttr[u32Val].u32Resetcnt);
        }
        v0_00++;
    } while (v0_00 != 0xb);
    handle.OnPrintOut(handle, "-------------------------- End dump SCL dev %d info--------------------------------\n", u8DevId);
    return 0;
}

MI_S32 MI_SCL_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    char                  szPixel[128];
    MI_U32                i, j;

    CamOsMemset(szPixel, 0, sizeof(szPixel));
    MI_BUG_ON(1395, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%7s%21s%5s%11s%10s%10s%8s%6s%7s\n", "devId", "chnId", "start", "Crop", "rot", "Size", "pixel",
                      "compress", "Stride", "Atom", "Atom0");
    for (i = 0; i < ARRAY_SIZE((*g_pstSclModDbgParam)->pstSclModRes->stDevRes); i++)
    {
        pstDevRes = &(*g_pstSclModDbgParam)->pstSclModRes->stDevRes[i];
        MI_BUG_ON(1404, !pstDevRes);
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

MI_S32 MI_SCL_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ModuleRes_t *pstModuleRes;
    MI_SCL_IMPL_ModuleRes_t *pstModuleRes2;
    u32 u32Val;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MHalVpeDmaPort_e eMHalVpeDmaPort;
    u32 u32Val2;
    int v0_00;
    int v0_01;
    MI_S8 s8Pixel[128];
    MI_S8 s8BindMode[128];

    CamOsMemset(s8Pixel, 0, 0x80);
    CamOsMemset(s8BindMode, 0, 0x80);
    MI_BUG_ON(1519, !handle.OnPrintOut);
    v0_00 = 0;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump scl OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%8s%7s%9s%8s%11s%12s%10s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId", "sclid", "bindtype", "Enable", "Pixel", "bMirr/flip", "Compress", "PortCrop", "OutputW", "OutputH", "Histogram", "MatchLine", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    while ( 1 )
    {
        pstModuleRes = (*g_pstSclModDbgParam)->pstSclModRes;
        if (pstModuleRes->stDevRes[v0_00].bCreate == 1)
        {
            for (u32Val2 = 0; u32Val2 < (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2; u32Val2++)
            {
                u32Val = pstModuleRes->stDevRes[v0_00].devId;
                if ((((u32Val < 2) && (pstModuleRes2 = (*g_pstSclModDbgParam)->pstSclModRes, pstModuleRes2->stDevRes[u32Val].bCreate == 1)) && (pstChnRes = pstModuleRes2->stDevRes[u32Val].pstChnRes[u32Val2], pstChnRes != NULL)) && (pstChnRes->bCreate == 1))
                {
                    v0_01 = 0;
                    pstChnRes = pstModuleRes2->stDevRes[v0_00].pstChnRes[u32Val2];
                    pstOutputRes = pstChnRes->stOutputPortRes;
                    do
                    {
                        if (pstOutputRes->bEnable != 0)
                        {
                            eMHalVpeDmaPort = pstOutputRes->eMhalDmaPortId;
                            handle.OnPrintOut(handle, "%7d", v0_00);
                            handle.OnPrintOut(handle, "%7d", u32Val2);
                            handle.OnPrintOut(handle, "%8d", v0_01);
                            handle.OnPrintOut(handle, "%7d", pstOutputRes->eMhalDmaPortId);
                            MI_SCL_DEBUG_BindTypeToString((u32)pstOutputRes->stBindSetting.u16BindMode, (char *)s8BindMode);
                            handle.OnPrintOut(handle, "%9s", s8BindMode);
                            handle.OnPrintOut(handle, "%8d", pstOutputRes->bEnable);
                            MI_SCL_DEBUG_PixelToString(pstOutputRes->stOutPutParam.ePixelFormat, (char *)s8Pixel);
                            handle.OnPrintOut(handle, "%11s", s8Pixel);
                            handle.OnPrintOut(handle, "(%4d,%5d)", (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.bMirror, (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.bFlip);
                            handle.OnPrintOut(handle, "%10d", pstOutputRes->stOutPutParam.eCompressMode);
                            handle.OnPrintOut(handle, "%4d,%4d,%4d,%4d", (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.stPreCrop.u16X, (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.stPreCrop.u16Y, (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.stPreCrop.u16Width, (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.stPreCrop.u16Height);
                            handle.OnPrintOut(handle, "%9d", (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.stSize.u16Width);
                            handle.OnPrintOut(handle, "%9d", (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.stSize.u16Height);
                            handle.OnPrintOut(handle, "%11d", pstOutputRes->u32QpHistogram);
                            handle.OnPrintOut(handle, "%11d", (u32)pstChnRes->astHalPipeRes[eMHalVpeDmaPort].stAttr.u16MatchLine);
                            handle.OnPrintOut(handle, "%8d", pstOutputRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0]);
                            handle.OnPrintOut(handle, "%8llu", pstOutputRes->stPortDebugInfo.u64GetOutputBufferCnt);
                            handle.OnPrintOut(handle, "%9llu", pstOutputRes->stPortDebugInfo.u64GetOutputBuffFailCnt);
                            handle.OnPrintOut(handle, "%11llu", pstOutputRes->stPortDebugInfo.u64FinishOutputBufferCnt);
                            handle.OnPrintOut(handle, "%6d.%02d\n", (u32)pstOutputRes->stPortDebugInfo.u16PortFps, (u32)pstOutputRes->stPortDebugInfo.u16FloatFps);
                        }
                        v0_01++;
                        pstOutputRes++;
                    } while (v0_01 != 3);
                }
            }
        }
        if (v0_00 != 0)
        {
            break;
        }
        v0_00 = 1;
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL OUTPUT PORT info -------------------------\n");
    return 0;
}

MI_S32 MI_SCL_DEBUG_StopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;

    MI_BUG_ON(1636, !handle.OnPrintOut);
    if (!(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StopChannel
        || !(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StartChannel)
    {
        DBG_ERR(1642, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl stop chn ON/OFF \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "chn %d, not created \n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!CamOsStrncmp((char *)argv[2], "ON", 3))
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StopChannel(pstDevRes->devId, chnId);
    }
    else if (!CamOsStrncmp((char *)argv[2], "OFF", 4))
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_StartChannel(pstDevRes->devId, chnId);
    }
    handle.OnPrintOut(handle, "chnId %d set stop %s \r\n", chnId, argv[2]);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_U16                u16FileNum;

    MI_BUG_ON(1689, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL DumpTaskFile chnid  num filepath.\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u16FileNum = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (u16FileNum == 0 || u16FileNum == 0xffff)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16FileNum);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.u16DumpTaskFileNum = u16FileNum;
    if (CamOsStrlen((char *)argv[3]) > sizeof(pstChnRes->stChnDbgInfo.s8DumpFilePath))
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], sizeof(pstChnRes->stChnDbgInfo.s8DumpFilePath));
    }
    else
    {
        CamOsStrncpy((char *)pstChnRes->stChnDbgInfo.s8DumpFilePath, (char *)argv[3], CamOsStrlen((char *)argv[3]) + 1);
    }
    if (argc > 4)
    {
        pstChnRes->stChnDbgInfo.bOnlyDumpResChange = (MI_U16)CamOsStrtoul((char *)argv[4], NULL, 10) != 0;
        handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstChnRes->stChnDbgInfo.bOnlyDumpResChange);
    }
    if (argc > 5)
    {
        pstChnRes->stChnDbgInfo.bDumpPort = (MI_S16)CamOsStrtoul((char *)argv[5], NULL, 10);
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

MI_S32 MI_SCL_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;

    MI_BUG_ON(1771, !handle.OnPrintOut);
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
    pstDevRes->u8InitAtomValue = CamOsStrtoul((char *)argv[1], NULL, 10);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_ClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U8                 u8ChnId, u8PortId;
    MI_BOOL               bClearInput, bClearOutput;

    MI_BUG_ON(1809, !handle.OnPrintOut);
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
    u8ChnId      = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8PortId     = CamOsStrtoul((char *)argv[2], NULL, 10);
    bClearInput  = CamOsStrtoul((char *)argv[3], NULL, 10);
    bClearOutput = CamOsStrtoul((char *)argv[4], NULL, 10);

    pstChnRes->stChnDbgInfo.bClearInputBuffer = bClearInput;
    g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, u8ChnId, 0, u8PortId, bClearOutput);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_Level(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId;
    MI_U32 u32DbgLv;

    MI_BUG_ON(2011, !handle.OnPrintOut);
    if (argc > 2)
    {
        chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32DbgLv  = CamOsStrtoul((char *)argv[2], NULL, 10);
        pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
        if (!pstChnRes)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        pstChnRes->stChnDbgInfo.u32Dbglev = u32DbgLv;
        handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %d \r\n", chnId, u32DbgLv);
    }
    else if (argc == 2)
    {
        u32DbgLv = CamOsStrtoul((char *)argv[1], NULL, 10);
        pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev = u32DbgLv;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", u32DbgLv);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL set loglevel: chn, loglevel \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_EnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U16                u16Enable;

    MI_BUG_ON(2063, !handle.OnPrintOut);
    if (!(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_EnableOutputPort
        || !(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_IMPL_DisableOutputPort)
    {
        DBG_ERR(2068, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set portenable, channel port bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
    portId    = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
    u16Enable = CamOsStrtoul((char *)argv[3], NULL, 10);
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

MI_S32 MI_SCL_DEBUG_ClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_BOOL               bClear;

    MI_BUG_ON(2177, !handle.OnPrintOut);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set clear bindQ, channel port clientid bEnable\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    bClear    = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.bClearBindQ = bClear;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId;
    MI_U8 u8PortId, u8FpsFloatTh;
    MI_U16 u16FpsTh;

    MI_BUG_ON(2221, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set FpsThres, channel port fpsth FpsFloatTh\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId        = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8PortId     = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16FpsTh     = CamOsStrtoul((char *)argv[3], NULL, 10);
    u8FpsFloatTh = CamOsStrtoul((char *)argv[4], NULL, 10);
    pstChnRes    = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || u8PortId >= SCL_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stOutputPortRes[u8PortId].stPortDebugInfo.u16FpsTh      = u16FpsTh;
    pstChnRes->stOutputPortRes[u8PortId].stPortDebugInfo.u16FpsFloatTh = u8FpsFloatTh;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_CHANNEL        chnId;
    MI_SCL_PORT           portId;
    MI_U8                 u8Min, u8Max;

    MI_BUG_ON(2268, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set PtsThres, channel port ptsmin ptsmax\n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    portId    = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
    u8Min     = CamOsStrtoul((char *)argv[3], NULL, 10);
    u8Max     = CamOsStrtoul((char *)argv[4], NULL, 10);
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

MI_S32 MI_SCL_DEBUG_ResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    MI_SCL_IMPL_ProcfsOps_t *pstProcfsOps          = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId;

    if (!pstProcfsOps->OnSCL_IMPL_LockChn || !pstProcfsOps->OnSCL_IMPL_UnLockChn || !pstProcfsOps->OnMHalVpeSclReset)
    {
        DBG_ERR(2367, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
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
    pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Resetcnt++;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_CMDQDelay(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32DelayNs;

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 1);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u32DelayNs = CamOsStrtoul((char *)argv[1], NULL, 10);

    (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32CMDQDelayTimeNs = u32DelayNs;
    handle.OnPrintOut(handle, "scl cmdq delay enable, delay time %d ns\n", u32DelayNs);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_OutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps;
    MI_SCL_OutPortParam_t    stParam;
    MI_SCL_CHANNEL           chnId;
    MI_SCL_PORT              portId;

    MI_BUG_ON(2427, !handle.OnPrintOut);
    MI_BUG_ON(2428, !pUsrData);
    pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    if (!pstOps->OnSCL_IMPL_GetOutputPortParam || !pstOps->OnSCL_IMPL_DisableOutputPort || !pstOps->OnSCL_IMPL_SetOutputPortParam
        || !pstOps->OnSCL_IMPL_EnableOutputPort)
    {
        DBG_ERR(2439, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 3);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    CamOsMemset(&stParam, 0, sizeof(stParam));
    chnId  = CamOsStrtoul((char *)argv[2], NULL, 10);
    portId = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstOps->OnSCL_IMPL_GetOutputPortParam(pstDevRes->devId, chnId, portId, &stParam);
    if (!CamOsStrncmp("pixel", (char *)argv[1], 5) && argc > 4)
    {
        stParam.ePixelFormat = CamOsStrtoul((char *)argv[4], NULL, 10);
    }
    else if (!CamOsStrncmp("compress", (char *)argv[1], 8) && argc > 4)
    {
        stParam.eCompressMode = CamOsStrtoul((char *)argv[4], NULL, 10);
    }
    else if (!CamOsStrncmp("mirrorflip", (char *)argv[1], 10) && argc > 5)
    {
        stParam.bMirror = CamOsStrtoul((char *)argv[4], NULL, 10);
        stParam.bFlip   = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    else if (!CamOsStrncmp("crop", (char *)argv[1], 4) && argc > 7)
    {
        stParam.stSCLOutCropRect.u16X      = CamOsStrtoul((char *)argv[4], NULL, 10);
        stParam.stSCLOutCropRect.u16Y      = CamOsStrtoul((char *)argv[5], NULL, 10);
        stParam.stSCLOutCropRect.u16Width  = CamOsStrtoul((char *)argv[6], NULL, 10);
        stParam.stSCLOutCropRect.u16Height = CamOsStrtoul((char *)argv[7], NULL, 10);
    }
    else if (!CamOsStrncmp("size", (char *)argv[1], 4) && argc > 5)
    {
        stParam.stSCLOutputSize.u16Width  = CamOsStrtoul((char *)argv[4], NULL, 10);
        stParam.stSCLOutputSize.u16Height = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    else if (!CamOsStrncmp("all", (char *)argv[1], 3) && argc > 13)
    {
        stParam.ePixelFormat               = CamOsStrtoul((char *)argv[4], NULL, 10);
        stParam.eCompressMode              = CamOsStrtoul((char *)argv[5], NULL, 10);
        stParam.bMirror                    = CamOsStrtoul((char *)argv[6], NULL, 10);
        stParam.bFlip                      = CamOsStrtoul((char *)argv[7], NULL, 10);
        stParam.stSCLOutCropRect.u16X      = CamOsStrtoul((char *)argv[8], NULL, 10);
        stParam.stSCLOutCropRect.u16Y      = CamOsStrtoul((char *)argv[9], NULL, 10);
        stParam.stSCLOutCropRect.u16Width  = CamOsStrtoul((char *)argv[10], NULL, 10);
        stParam.stSCLOutCropRect.u16Height = CamOsStrtoul((char *)argv[11], NULL, 10);
        stParam.stSCLOutputSize.u16Width   = CamOsStrtoul((char *)argv[12], NULL, 10);
        stParam.stSCLOutputSize.u16Height  = CamOsStrtoul((char *)argv[13], NULL, 10);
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

MI_S32 MI_SCL_DEBUG_SetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId, u32PortId;
    MI_BOOL bCrcCheck;

    MI_BUG_ON(2524, !handle.OnPrintOut);
    MI_BUG_ON(2525, !pUsrData);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || u32PortId >= SCL_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, u32PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    bCrcCheck = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstChnRes->stOutputPortRes[u32PortId].stPortDebugInfo.bCrcCheck = bCrcCheck;
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", chnId, u32PortId, bCrcCheck);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetByteWrite(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId, u32PortId;
    MI_SCL_IMPL_ByteWriteInfo_t *pstByteWrite;

    MI_BUG_ON(2566, !handle.OnPrintOut);
    MI_BUG_ON(2567, !pUsrData);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || u32PortId >= SCL_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, u32PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstByteWrite           = &pstChnRes->stOutputPortRes[u32PortId].stPortDebugInfo.stByteWriteDbgInfo;
    pstByteWrite->u8Enable = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (pstByteWrite->u8Enable == TRUE)
    {
        pstByteWrite->u16PixelOffset = CamOsStrtoul((char *)argv[4], NULL, 10);
    }
    else
    {
        pstByteWrite->u16PixelOffset = 0;
    }
    handle.OnPrintOut(handle, "set chn %d, port %d, bytewrite(%d,%d)\n", chnId, u32PortId, pstByteWrite->u8Enable, pstByteWrite->u16PixelOffset);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DebugPatenGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *  pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *  pstChnRes;
    MI_SCL_CHANNEL          chnId;
    MHalVpeSclPatgenConfig_t stPatgenCfg;

    MI_BUG_ON(2618, !handle.OnPrintOut);
    MI_BUG_ON(2619, !pUsrData);
    if (!(*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_DRVCFG_PatgenConfig)
    {
        DBG_ERR(2626, "scl func pointer no register \n");
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    CamOsMemset(&stPatgenCfg, 0, sizeof(stPatgenCfg));
    stPatgenCfg.bEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
    stPatgenCfg.eType   = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (argc > 5)
    {
        stPatgenCfg.stSize.u16Width  = CamOsStrtoul((char *)argv[4], NULL, 10);
        stPatgenCfg.stSize.u16Height = CamOsStrtoul((char *)argv[5], NULL, 10);
    }
    handle.OnPrintOut(handle, "set chn %d,patenGen enable %d,eType %d size(%d,%d)\n", chnId, stPatgenCfg.bEnable, stPatgenCfg.eType,
                      stPatgenCfg.stSize.u16Width, stPatgenCfg.stSize.u16Height);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_DRVCFG_PatgenConfig(pstChnRes, &stPatgenCfg);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_CallusermodeCfg_t *pstCfg;

    MI_BUG_ON(2676, !handle.OnPrintOut);
    MI_BUG_ON(2677, !pUsrData);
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
    pstCfg->bEnable = CamOsStrtoul((char *)argv[1], NULL, 10);
    CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
    CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
    CamOsSnprintf(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), "%s", argv[4]);
    handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", pstDevRes->devId, pstCfg->bEnable,
                      pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetOutputFilterType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId, u32PortId;
    MHalVpeSclFilter_e eFilterType;

    MI_BUG_ON(2718, !handle.OnPrintOut);
    MI_BUG_ON(2719, !pUsrData);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || u32PortId >= SCL_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, u32PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    eFilterType = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstChnRes->stOutputPortRes[u32PortId].eMhalFilterType = eFilterType;
    handle.OnPrintOut(handle, "set chn %d, port %d, eMhalFilterType %d\n", chnId, u32PortId, eFilterType);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DoubleVsyncDrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    MI_SCL_IMPL_DevRes_t *pstDevRes                = pUsrData;
    MI_BOOL bEnable;

    MI_BUG_ON(2761, !handle.OnPrintOut);
    MI_BUG_ON(2762, !pUsrData);
    if (pstDevRes->devId >= SCL_MAX_DEV_NUM || (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[pstDevRes->devId].bCreate != TRUE)
    {
        handle.OnPrintOut(handle, "scl dev%d is not Supported or not Create.\n", pstDevRes->devId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    bEnable = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstModuleDbgAttr->stDevDbgAttr[u8DevId].bDoubleVsyncDrop = bEnable;
    handle.OnPrintOut(handle, "scl dev%d Double Vsync Drop benable %d \n", u8DevId, bEnable);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetOutbufFailRet(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId;
    MI_S32 s32OutbufFailRet;

    MI_BUG_ON(2790, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId            = CamOsStrtoul((char *)argv[1], NULL, 10);
    s32OutbufFailRet = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes        = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.s32OutbufFailRet = s32OutbufFailRet;
    handle.OnPrintOut(handle, "chn: %d, s32OutbufFailRet: %d\n", chnId, s32OutbufFailRet);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetRingLineCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 chnId, u32PortId;
    MI_U16 u16RingLineCnt;

    MI_BUG_ON(2826, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    chnId     = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, chnId);
    if (!pstChnRes || u32PortId >= SCL_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, u32PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u16RingLineCnt = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstChnRes->stOutputPortRes[u32PortId].u16RingLineCnt = u16RingLineCnt;
    handle.OnPrintOut(handle, "set chn %d, port %d, sclID %d RingLineCnt %d\n", chnId, u32PortId, pstChnRes->stOutputPortRes[u32PortId].u8SclId,
                      u16RingLineCnt);
    return MI_SUCCESS;
}

void MI_SCL_DEBUG_PrintMultringInfo(void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_SCL_IMPL_MultiRingInfoRes_t stMultRingInfo;
    CamOsTimespec_t stTime;
    MI_U64 u64Ms;
    MI_U32 u32Fence;

    CamOsMemset(&stMultRingInfo, 0, sizeof(stMultRingInfo));
    CamOsGetMonotonicTime(&stTime);
    u64Ms = (MI_U64)stTime.nNanoSec / 1000000;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_HAL_GetMultiRingHwInfo(&stMultRingInfo);
    u32Fence = pstDevInfo->pstCmdQInf ? (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_DRVCFG_ReadFence(pstDevInfo->pstCmdQInf) : 0xffff;
    DBG_CONT("\0017[%llu.%llu]SCL Dev%d, Hfs: %u, Lct: 0x%x, Fidx: 0x%x, MFidx: 0x%x, MChnId: 0x%x", (MI_U64)stTime.nSec, u64Ms, pstDevInfo->devId,
             u32Fence, stMultRingInfo.u16LineCnt, stMultRingInfo.u16FrameIdx, stMultRingInfo.u16MultiRingFrameIdx, stMultRingInfo.u16MultiRingChnIdx);
}

MI_S32 MI_SCL_DEBUG_MultiringDbgEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32  u32IntervalMs = 5;
    MI_BOOL bEnable;

    MI_BUG_ON(2894, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    bEnable = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (argc > 2)
    {
        u32IntervalMs = CamOsStrtoul((char *)argv[2], NULL, 10);
        if (!u32IntervalMs)
        {
            u32IntervalMs = 5;
        }
    }
    if (bEnable == FALSE && bRegisterMoniter == TRUE)
    {
        MI_DEBUG_UnRegisterMoniter(MI_SCL_DEBUG_PrintMultringInfo);
        bRegisterMoniter = FALSE;
        handle.OnPrintOut(handle, "UnRegisterMoniter!\n");
    }
    else if (bEnable == TRUE && bRegisterMoniter == FALSE)
    {
        if (MI_DEBUG_RegisterMoniter(MI_SCL_DEBUG_PrintMultringInfo, pUsrData, u32IntervalMs))
        {
            handle.OnPrintOut(handle, "RegisterMoniter FAIl !\n");
            return MI_SUCCESS;
        }
        bRegisterMoniter = TRUE;
        handle.OnPrintOut(handle, "intervalTime:%u\n", u32IntervalMs);
    }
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

MI_S32 MI_SCL_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_BUG_ON(1590, !handle.OnPrintOut);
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

MI_S32 MI_SCL_DEBUG_AvgMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

static mi_sys_ModuleDevProcDbgFsCmd_t g_astSclDbgFsCmds[22] = {
    {.pu8Cmd = "stopchnl", .fpExecCmd = MI_SCL_DEBUG_StopChnl},
    {.pu8Cmd = "dumptaskfile", .fpExecCmd = MI_SCL_DEBUG_DumpTaskFile},
    {.pu8Cmd = "setatom", .fpExecCmd = MI_SCL_DEBUG_SetInitAtom},
    {.pu8Cmd = "clearbuf", .fpExecCmd = MI_SCL_DEBUG_ClearBuf},
    {.pu8Cmd = "debuglv", .fpExecCmd = MI_SCL_DEBUG_Level},
    {.pu8Cmd = "enableport", .fpExecCmd = MI_SCL_DEBUG_EnablePort},
    {.pu8Cmd = "clearbindq", .fpExecCmd = MI_SCL_DEBUG_ClearBindQ},
    {.pu8Cmd = "fpsth", .fpExecCmd = MI_SCL_DEBUG_SetFpsThreshold},
    {.pu8Cmd = "ptsth", .fpExecCmd = MI_SCL_DEBUG_SetPtsThreshold},
    {.pu8Cmd = "resethw", .fpExecCmd = MI_SCL_DEBUG_ResetDev},
    {.pu8Cmd = "cmdqdelay", .fpExecCmd = MI_SCL_DEBUG_CMDQDelay},
    {.pu8Cmd = "outputparam", .fpExecCmd = MI_SCL_DEBUG_OutputParam},
    {.pu8Cmd = "crcmode", .fpExecCmd = MI_SCL_DEBUG_SetOutputCRCEn},
    {.pu8Cmd = "bytewrite", .fpExecCmd = MI_SCL_DEBUG_SetByteWrite},
    {.pu8Cmd = "patengen", .fpExecCmd = MI_SCL_DEBUG_DebugPatenGen},
    {.pu8Cmd = "cmdqtimeout", .fpExecCmd = MI_SCL_DEBUG_SetCmdqTimeOutInfo},
    {.pu8Cmd = "outputfilter", .fpExecCmd = MI_SCL_DEBUG_SetOutputFilterType},
    {.pu8Cmd = "doublevsyncdrop", .fpExecCmd = MI_SCL_DEBUG_DoubleVsyncDrop},
    {.pu8Cmd = "setoutbuffailret", .fpExecCmd = MI_SCL_DEBUG_SetOutbufFailRet},
    {.pu8Cmd = "ringlinecnt", .fpExecCmd = MI_SCL_DEBUG_SetRingLineCnt},
    {.pu8Cmd = "multiringdbg", .fpExecCmd = MI_SCL_DEBUG_MultiringDbgEn},
    {.pu8Cmd = "avgmode", .fpExecCmd = MI_SCL_DEBUG_AvgMode},
};

MI_S32 MI_SCL_DEBUG_AvgMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U8                 u8ChnId;

    MI_BUG_ON(2941, !handle.OnPrintOut);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    u8ChnId   = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnRes = _MI_SCL_DEBUG_GetChn(pstDevRes->devId, u8ChnId);
    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u8ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes->stChnDbgInfo.bAvgMode = CamOsStrtoul((char *)argv[2], NULL, 10);
    return MI_ERR_SCL_NOT_SUPPORT;
}

MI_S32 MI_SCL_DEBUG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstSclClkDescript)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_GetClkDescript(eClkType, ppstSclClkDescript);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astSclDbgFsCmds); i++)
    {
        if (g_astSclDbgFsCmds[i].fpExecCmd
            && !CamOsStrncmp((char *)argv[0], g_astSclDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astSclDbgFsCmds[i].pu8Cmd) + 1))
        {
            g_astSclDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(3013, "no parsed cmd\n");
    MI_SCL_DEBUG_OnHelp(handle, u8DevId, pUsrData);
    return MI_SUCCESS;
}

void *MI_SCL_DEBUG_DumpTaskThread(void *param)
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
                pVirt = _MI_SCL_DEBUG_MiSysMap(pstFile->phyAddr, pstFile->u32Size);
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

void MI_SCL_DEBUG_ReleaseFilterTbl(MI_U16 u16Port, MI_BOOL bH)
{
    MI_SCL_IMPL_ModDbgParams_t **ppstModDbgParams;
    u32 u32Val;
    u32 u32Val2;

    u32Val = u16Port;
    u32Val2 = u32Val;
    if (bH != 0)
    {
        u32Val2 = u32Val + 4;
    }
    if ((*g_pstSclModDbgParam)->pstSclModRes->apvFilterTbl[u32Val2] == NULL)
    {
        return;
    }
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    CamOsMemRelease((*g_pstSclModDbgParam)->pstSclModRes->apvFilterTbl[u32Val2]);
    ppstModDbgParams = g_pstSclModDbgParam;
    (*g_pstSclModDbgParam)->pstSclModRes->apvFilterTbl[u32Val2] = NULL;
    (*ppstModDbgParams)->pstSclModRes->au32FilterTblState[u32Val] = 9;
    (*ppstModDbgParams)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
}

MI_S32 MI_SCL_DEBUG_AllocFilterTbl(MI_U16 u16Port, MI_BOOL bH, MI_U32 u32TblSize, MI_U8 **ppvBuf)
{
    MI_SCL_IMPL_ModDbgParams_t **ppstModDbgParams;
    u32 u32Val;
    void *pVal;
    u32 u32Val2;
    MI_SCL_IMPL_ModuleRes_t *pstModuleRes;

    u32Val = u16Port;
    u32Val2 = u32Val;
    if (bH != 0)
    {
        u32Val2 = u32Val + 4;
    }
    if ((*g_pstSclModDbgParam)->pstSclModRes->apvFilterTbl[u32Val2] == NULL)
    {
        (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
        pstModuleRes = (*g_pstSclModDbgParam)->pstSclModRes;
        pVal = CamOsMemAlloc(u32TblSize);
        ppstModDbgParams = g_pstSclModDbgParam;
        pstModuleRes->apvFilterTbl[u32Val2] = pVal;
        (*ppstModDbgParams)->pstSclModRes->au32FilterTblState[u32Val] = 10;
        (*ppstModDbgParams)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    }
    *ppvBuf = (*g_pstSclModDbgParam)->pstSclModRes->apvFilterTbl[u32Val2];
    return 0;
}

MI_S32 MI_SCL_DEBUG_RemoveHvspFilterTbl(void)
{
    MI_U32 i;

    for (i = 0; i < 8; i++)
    {
        if ((*g_pstSclModDbgParam)->pstSclModRes->apvFilterTbl[i])
        {
            MI_SCL_DEBUG_ReleaseFilterTbl(i > 3 ? i - 4 : i, i > 3);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_LoadHvspFilterTbl(MI_U16 u16Port, MI_BOOL bUp, MI_U32 u32TblSize, MI_U8 *pu8FilterTblH, MI_U8 *pu8FilterTblV)
{
    MI_U8 *pu8HandleFilterTblV = NULL;
    MI_U8 *pu8HandleFilterTblH = NULL;

    MI_SCL_DEBUG_AllocFilterTbl(u16Port, TRUE, u32TblSize, &pu8HandleFilterTblH);
    if (!pu8HandleFilterTblH)
    {
        DBG_ERR(1163, "alloc fail\n");
        return MI_ERR_SCL_NOMEM;
    }
    MI_SCL_DEBUG_AllocFilterTbl(u16Port, FALSE, u32TblSize, &pu8HandleFilterTblV);
    if (!pu8HandleFilterTblV)
    {
        DBG_ERR(1171, "alloc fail\n");
        MI_SCL_DEBUG_ReleaseFilterTbl(u16Port, TRUE);
        return MI_ERR_SCL_NOMEM;
    }
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    CamOsMemcpy(pu8HandleFilterTblH, pu8FilterTblH, u32TblSize);
    CamOsMemcpy(pu8HandleFilterTblV, pu8FilterTblV, u32TblSize);
    (*g_pstSclModDbgParam)->pstSclModRes->au32FilterTblState[u16Port] = 0xe;
    (*g_pstSclModDbgParam)->pstSclModRes->abForceUp[u16Port]          = bUp;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg)
{
    MI_U32 u32Val;

    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    u32Val = (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_SetClkCfg(eClkType, pstSclClkCfg);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return u32Val;
}

MI_S32 MI_SCL_DEBUG_SetDbgReg(MI_U8 u8Dev, MI_BOOL bClear, MI_U16 u16bank, MI_U16 u16offset, MI_U16 u16Data, MI_U16 u16Mask)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCmdReg = (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8Dev].astDebugCmd;
    MI_U32 u32Addr;
    MI_U32 i;

    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    if (bClear)
    {
        CamOsMemset(pstCmdReg, 0, sizeof(*pstCmdReg) * SCL_DEBUG_CMD_NUM);
    }
    else
    {
        u32Addr = (u16bank << 8) | (u16offset << 1);
        for (i = 0; i < SCL_DEBUG_CMD_NUM; i++)
        {
            if (pstCmdReg[i].u32Addr == u32Addr || !pstCmdReg[i].u32Addr)
            {
                pstCmdReg[i].u32Addr = u32Addr;
                pstCmdReg[i].u16Data = u16Data;
                pstCmdReg[i].u16Mask = u16Mask;
                break;
            }
        }
    }
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetDoubleVsyncDrop(MI_SCL_DEV devId, MI_BOOL bDrop)
{
    MI_SCL_IMPL_ModDbgParams_t **ppstModDbgParams;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbglAttr;

    pstModuleDbglAttr = (*g_pstSclModDbgParam)->pstModuleDbgAttr;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    ppstModDbgParams = g_pstSclModDbgParam;
    pstModuleDbglAttr->stDevDbgAttr[devId].bDoubleVsyncDrop = bDrop;
    (*ppstModDbgParams)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return 0;
}

MI_S32 MI_SCL_DEBUG_GetDoubleVsyncDrop(MI_SCL_DEV devId, MI_BOOL *pbDrop)
{
    *pbDrop = (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[devId].bDoubleVsyncDrop;
    return 0;
}

MI_S32 MI_SCL_DEBUG_SetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_SCL_DEBUG_DumpTaskInit(void)
{
    CamOsThreadAttrb_t stAttr = {0};
    MI_S32             s32Ret = MI_ERR_SCL_NOTREADY;

    CamOsMemset(&stAttr, 0, sizeof(stAttr));
    if (gp_stDbgSclDumpTask)
    {
        DBG_ERR(3030, "has alloc mem DumpTaskHandle\n");
        goto FAIL;
    }
    gp_stDbgSclDumpTask = CamOsMemAlloc(sizeof(*gp_stDbgSclDumpTask));
    if (!gp_stDbgSclDumpTask)
    {
        DBG_ERR(3038, "fail to alloc mem DumpTaskHandle\n");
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
    DBG_ERR(3054, "create dumptask Thread Fail\n");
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
        DBG_ERR(3108, "fail to alloc mem\n");
        goto EXIT;
    }
    pstDebugOps = CamOsMemAlloc(sizeof(*pstDebugOps));
    if (!pstDebugOps)
    {
        DBG_ERR(3115, "fail to alloc mem pDebugCb\n");
        goto FREE_PROC_OPS;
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
        DBG_ERR(3144, "scl debug ops register fail\n");
        goto FREE_DEBUG_OPS;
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
    pstDebugOps->fpRemoveHvspFilterTbl    = MI_SCL_DEBUG_RemoveHvspFilterTbl;
    if (!MI_SCL_DEBUG_GetHalProcfsOps() || !MI_SCL_DEBUG_GetHalProcfsOps()->OnMI_SCL_RegisterDbgCb
        || MI_SCL_DEBUG_GetHalProcfsOps()->OnMI_SCL_RegisterDbgCb(pstDebugOps))
    {
        DBG_ERR(3162, "scl pDebugCb register fail\n");
        goto FREE_DEBUG_OPS;
    }
    if (_MI_SCL_DEBUG_DumpTaskInit())
    {
        DBG_ERR(3169, "scl DumpTaskInit fail\n");
    }
FREE_DEBUG_OPS:
    CamOsMemRelease(pstDebugOps);
FREE_PROC_OPS:
    CamOsMemRelease(pstProcOps);
EXIT:
    CamOsPrintf("mi scl debug init done\n");
}

void MI_DEBUG_Scl_DeInit(void)
{
    MI_SCL_IMPL_ProcfsOps_t *pstProcfsOps;

    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SCL, NULL, (void ***)&g_pstSclModDbgParam);
    if ((((g_pstSclModDbgParam) && (*g_pstSclModDbgParam != NULL)) && (MI_SCL_DEBUG_GetHalProcfsOps())) && (pstProcfsOps = MI_SCL_DEBUG_GetHalProcfsOps(), pstProcfsOps->OnMI_SCL_UnRegisterDbgCb != NULL))
    {
        pstProcfsOps = MI_SCL_DEBUG_GetHalProcfsOps();
        pstProcfsOps->OnMI_SCL_UnRegisterDbgCb();
    }
    _MI_SCL_DEBUG_DumpTaskDeInit();
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SCL);
    CamOsPrintf("mi scl debug deinit done\n");
}
