#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/kmod.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "hal_scl_debug.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_scl.h"
#include "mi_debug_util.h"
#include "mi_scl_datatype.h"
#include "mi_scl_debug.h"
#include "mi_scl_impl_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define SCL_DEV_NUM  ARRAY_SIZE(((MI_SCL_IMPL_ModuleRes_t *)0)->stDevRes)
#define SCL_CHN_NUM  ARRAY_SIZE(((MI_SCL_IMPL_DevRes_t *)0)->pstChnRes)
#define SCL_CHN_MAX  (SCL_CHN_NUM - 1)
#define SCL_PORT_NUM ARRAY_SIZE(((MI_SCL_IMPL_ChnRes_t *)0)->stOutputPortRes)
#define SCL_PORT_MAX (SCL_PORT_NUM - 1)
#define SCL_ROT_PIPE 10

#define SCL_DUMP_NAME_LEN 128
#define SCL_DUMP_ALL_PORTS 0x7fffffff

typedef struct
{
    struct CamOsListHead_t stList;
    char szFileName[SCL_DUMP_NAME_LEN];
    MI_PHY phyAddr;
    MI_U32 u32Size;
    MI_SCL_DEV devId;
} MI_DEBUG_SCL_DumpFile_t;

#define SCL_CMDQ_DELAY_NS_MAX 10000000
#define SCL_MONITER_MS_MAX    10000
#define SCL_PREPARE_RET_MAX   E_MI_SYS_TASK_PREPARE_DROP

#define SCL_DBGLV_BUF  0x1
#define SCL_DBGLV_DROP 0x2
#define SCL_DBGLV_PTS  0x4
#define SCL_DBGLV_TIME 0x10

MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;
MI_DEBUG_SCL_DumpTask_t *gp_stDbgSclDumpTask;
static MI_BOOL g_bMultiringMoniter;

static inline MI_U64 _MI_SCL_DEBUG_GetTimeUs(void)
{
    CamOsTimespec_t time;

    CamOsGetMonotonicTime(&time);
    return time.nSec * 1000000 + time.nNanoSec / 1000;
}

static inline MI_U64 _MI_SCL_DEBUG_DiffUs(MI_U64 u64A, MI_U64 u64B)
{
    return u64A < u64B ? u64B - u64A : u64A - u64B;
}

static MI_SCL_IMPL_DevRes_t *_MI_SCL_DEBUG_GetDev(MI_SCL_DEV devId)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;

    return devId < SCL_DEV_NUM && pstModRes->stDevRes[devId].bCreate == TRUE ? &pstModRes->stDevRes[devId] : NULL;
}

void MI_SCL_DEBUG_UnlockChn(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId)
{
    CamOsRwsemUpRead((*g_pstSclModDbgParam)->pstSclModRes->stDevRes[devId].pstChnnRwMutex[chnId]);
}

MI_SCL_IMPL_ChnRes_t *MI_SCL_DEBUG_LockChn(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId)
{
    MI_SCL_IMPL_DevRes_t *pstDev = _MI_SCL_DEBUG_GetDev(devId);
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    if (!pstDev || chnId >= SCL_CHN_NUM || !pstDev->pstChnnRwMutex[chnId])
    {
        return NULL;
    }
    CamOsRwsemDownRead(pstDev->pstChnnRwMutex[chnId]);
    pstChnRes = pstDev->pstChnRes[chnId];
    if (pstChnRes && pstChnRes->bCreate == TRUE)
    {
        return pstChnRes;
    }
    MI_SCL_DEBUG_UnlockChn(devId, chnId);
    return NULL;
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
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pstDevRes->hMiDev, 0, NULL, pu8Name, u32Size, phyAddr, FALSE);
    if (pstDbgAttr->bProtectBuff == TRUE
        && !CamOsStrncmp(pu8Name, pstDbgAttr->s8ProtectBuffName, CamOsStrlen(pu8Name) + 1))
    {
        g_miSysInternalApis.mi_sys_SetMiuProtect(0, 3, pstDbgAttr->s8IPClientId, (*phyAddr + 0x1fff) & ~0x1fffULL,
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
        g_miSysInternalApis.mi_sys_SetMiuProtect(0, 3, pstDbgAttr->s8IPClientId, (phyAddr + 0x1fff) & ~0x1fffULL,
                                                    (phyAddr + pstDbgAttr->u32ProtectBuffSize) & ~0x1fffULL, 0);
    }
    return g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, 0, phyAddr);
}

static void *_MI_SCL_DEBUG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_miSysInternalApis.mi_sys_Vmap(u64PhyAddr, u32Size, FALSE);
}

static void _MI_SCL_DEBUG_MiSysUnMap(void *pVirtAddr)
{
    MI_BUG_ON(185, !pVirtAddr);
    g_miSysInternalApis.mi_sys_UnVmap(pVirtAddr);
}

static void _MI_SCL_DEBUG_WriteFile(char *szName, void *pBuf, MI_U32 u32Len)
{
    CamFsFd fd;

    if (CamFsOpen(&fd, szName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0600) != CAM_FS_OK)
    {
        DBG_ERR(197, "Open %s Faild\n", szName);
        return;
    }
    if (CamFsWrite(fd, pBuf, u32Len) != u32Len)
    {
        DBG_ERR(204, "fwrite %s fail\n", szName);
    }
    else
    {
        DBG_WRN(208, "dump file %s ok len%d\n", szName, u32Len);
    }
    CamFsClose(fd);
}

static void _MI_SCL_DEBUG_AddWriteFileList(MI_SCL_DEV DevId, const char *szName, MI_U32 u32BuffSize, MI_PHY phyAddr)
{
    MI_DEBUG_SCL_DumpTask_t *pstTask = gp_stDbgSclDumpTask;
    MI_DEBUG_SCL_DumpFile_t *pstFile;

    if (!pstTask || !phyAddr || !u32BuffSize)
    {
        return;
    }
    pstFile = CamOsMemCalloc(1, sizeof(*pstFile));
    if (!pstFile)
    {
        DBG_ERR(230, "alloc fail \n");
        return;
    }
    pstFile->u32Size = u32BuffSize;
    pstFile->devId   = DevId;
    CamOsSnprintf(pstFile->szFileName, sizeof(pstFile->szFileName), "%s", szName);
    if (_MI_SCL_DEBUG_MiSysAllocByDev(DevId, "mi_scl_dumptaskbuffer", u32BuffSize, &pstFile->phyAddr))
    {
        DBG_ERR(253, "alloc fail \n");
        CamOsMemRelease(pstFile);
        return;
    }
    g_miSysInternalApis.mi_sys_MemcpyPa(pstFile->phyAddr, phyAddr, u32BuffSize);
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
    char *             szName;
    char *             szBuf;
    int                i;

    u32Lines = pstFbc->ePhylayoutType == NORMAL_FRAME_DATA ? pstFbc->u16Height : pstFbc->u16RingHeapTotalLines;
    szName  = CamOsMemAlloc(SCL_DUMP_NAME_LEN);
    if (!szName)
    {
        DBG_ERR(288, "alloc  file name buffer %d fail \n", SCL_DUMP_NAME_LEN);
        return MI_ERR_SYS_NOBUF;
    }
    for (i = 0; i < 2; i++)
    {
        CamOsSnprintf(szName, SCL_DUMP_NAME_LEN, "%s/scl_chn%dinport_map_comp_data_%s_%llu.yuv", pstChnDebugInfo->s8DumpFilePath,
                     pstInputTask->u16ChnId, i ? "c" : "y", u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, szName, u32Lines * pstFbc->u32Stride[i], pstFbc->phyAddr[i]);
        CamOsSnprintf(szName, SCL_DUMP_NAME_LEN, "%s/scl_chn%dinport_map_offset_table_%s_%llu.bin", pstChnDebugInfo->s8DumpFilePath,
                     pstInputTask->u16ChnId, i ? "c" : "y", u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, szName, pstFbc->u32FbcTableSize[i], pstFbc->phyFbcTableAddr[i]);
    }
    if (_MI_SCL_DEBUG_MiSysAllocByDev(devId, "mi_scl_dumpAddrInfo", SCL_DUMP_INFO_SIZE, &phyInfo))
    {
        DBG_ERR(313, "alloc mi_scl_dumpAddrInfo fail \n");
        CamOsMemRelease(szName);
        return MI_ERR_SYS_NOBUF;
    }
    CamOsSnprintf(szName, SCL_DUMP_NAME_LEN, "%s/scl_chn%dinport_addr_info_%llu.txt", pstChnDebugInfo->s8DumpFilePath, pstInputTask->u16ChnId,
                 u64Time);
    szBuf = _MI_SCL_DEBUG_MiSysMap(phyInfo, SCL_DUMP_INFO_SIZE, FALSE);
    if (!szBuf)
    {
        _MI_SCL_DEBUG_MiSysFreeByDev(devId, phyInfo);
        CamOsMemRelease(szName);
        return MI_ERR_SYS_NOBUF;
    }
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
    _MI_SCL_DEBUG_AddWriteFileList(devId, szName, CamOsStrlen(szBuf), phyInfo);
    _MI_SCL_DEBUG_MiSysUnMap(szBuf);
    _MI_SCL_DEBUG_MiSysFreeByDev(devId, phyInfo);
    CamOsMemRelease(szName);
    return MI_SUCCESS;
}

static void _MI_SCL_DEBUG_WriteInTaskFile(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_ChnRes_t *   pstChnRes = pstModRes->stDevRes[pstModRes->stDevRes[devId].devId].pstChnRes[pstInputTask->u16ChnId];
    MI_SYS_BufInfo_t *       pstBuf;
    CamOsTimespec_t          time;
    MI_PHY                   phyAddr[2];
    MI_U32                   u32Planes, u32Stride, u32Height, u32Pixel, u32Size, i;
    MI_U64                   u64Time;
    char *                   szName;

    CamOsGetMonotonicTime(&time);
    szName = CamOsMemAlloc(SCL_DUMP_NAME_LEN);
    if (!szName)
    {
        DBG_ERR(372, "alloc  file name buffer %d fail \n", SCL_DUMP_NAME_LEN);
        goto EXIT;
    }
    pstBuf = pstInputTask->pastInputPortBufInfo[0];
    if (!pstBuf)
    {
        DBG_KMSG(379, "chn%d has no input buffer\n", pstInputTask->u16ChnId);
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
            u32Planes = min_t(MI_U32, pstBuf->stFrameDataMultiPlane.u8SubPlaneNum, ARRAY_SIZE(phyAddr));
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
    u64Time = time.nSec * 1000000 + time.nNanoSec / 1000;
    for (i = 0; i < u32Planes; i++)
    {
        CamOsSnprintf(szName, SCL_DUMP_NAME_LEN, "%s/scl_chn%dinport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnRes->stChnDbgInfo.s8DumpFilePath,
                     pstInputTask->u16ChnId, 0, i, u32Stride, u32Height, u32Pixel, pstInputTask->u16TaskFence, u64Time);
        _MI_SCL_DEBUG_AddWriteFileList(devId, szName, u32Size, phyAddr[i]);
    }
RELEASE:
    CamOsMemRelease(szName);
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
        if (bRealtime && (*g_pstSclModDbgParam)->pstSclProcfsOps->OnHAL_SCL_PlATFORM_SupportEmiImi() != E_HAL_SCL_RAM_TYPE_EMI)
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
        if (pstDbgInfo->s32DumpPort != SCL_DUMP_ALL_PORTS && pstDbgInfo->s32DumpPort != i)
        {
            continue;
        }
        pstPortDbg->u16DumpLastW = pstBuf->stBufferRect.u16Width;
        pstPortDbg->u16DumpLastH = u16Height;
        if (pstBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            CamOsSnprintf(szName, sizeof(szName), "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_%llu.yuv", pstDbgInfo->s8DumpFilePath,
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
                CamOsSnprintf(szName, sizeof(szName), "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_%s_%llu.yuv",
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
        pstDbgInfo->s32DumpPort        = SCL_DUMP_ALL_PORTS;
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
            g_miSysInternalApis.mi_sys_RecodeTimeStamp(586, "scl_FirstFrameDone");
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
            pVirt = g_miSysInternalApis.mi_sys_Vmap(pstBuf->stFrameData.phyAddr[0], pstBuf->stFrameData.u32BufSize, FALSE);
            CamOsMemset(pVirt, 0, pstBuf->stFrameData.u32BufSize);
            g_miSysInternalApis.mi_sys_UnVmap(pVirt);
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

static MI_BOOL _MI_SCL_DEBUG_NeedDump(MI_SCL_IMPL_ChnDbgInfo_t *pstDbg, mi_sys_TaskStatus_e eStatus)
{
    return pstDbg->u16DumpTaskFileNum && (eStatus == E_MI_SYS_TASK_DONE || pstDbg->bForce == TRUE);
}

static MI_S32 MI_SCL_DEBUG_CheckInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                          mi_sys_TaskStatus_e *peStatus)
{
    MI_U16 u16BindMode = pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode;

    if ((u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE || u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
         || u16BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
        && _MI_SCL_DEBUG_NeedDump(&pstChnRes->stChnDbgInfo, *peStatus))
    {
        _MI_SCL_DEBUG_WriteInTaskFile(pstChnRes->devId, pstInputTask);
        if (pstChnRes->stChnDbgInfo.bForce == TRUE)
        {
            *peStatus = E_MI_SYS_TASK_DROP;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_CheckOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                           mi_sys_TaskStatus_e eStatus)
{
    if (_MI_SCL_DEBUG_NeedDump(&pstChnRes->stChnDbgInfo, eStatus))
    {
        _MI_SCL_DEBUG_WriteOutTaskFile(pstChnRes->devId, pstOutputTask);
    }
    if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnRes->stChnDbgInfo.u64DropTaskCnt++;
        if (pstChnRes->stChnDbgInfo.u32Dbglev & SCL_DBGLV_DROP)
        {
            DBG_CONT("[%s %d]Drop task cnt %llu \n", __FUNCTION__, 890, pstChnRes->stChnDbgInfo.u64DropTaskCnt);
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
    HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(pstDevRes);
    CamOsSnprintf(szShell, sizeof(szShell), "%s", "/bin/sh");
    if (CamOsSnprintf(szCmd, sizeof(szCmd), "%s %s >> %s", pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath) >= sizeof(szCmd))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    DBG_CONT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 1032, pstDevRes->devId, 0, argv[0], argv[1],
             argv[2]);
    s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
    DBG_CONT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 1037, pstDevRes->devId, 0, argv[0],
             argv[1], argv[2], s32Ret);
    return s32Ret;
}

static MI_S32 MI_SCL_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = (*g_pstSclModDbgParam)->pstSclModRes;
    MI_SCL_IMPL_DevRes_t *   pstDevRes;
    MI_U32                   i;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s%12s%13s%15s\n", "InitCnt", "chip", "version", "UseSclMask", "RingIdleCnt", "RingDisConCnt");
    handle.OnPrintOut(handle, "%9d", pstModRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d", pstModRes->u32ChipRevision);
    handle.OnPrintOut(handle, "0x%10x", pstModRes->u32HaveUsedHWScl);
    handle.OnPrintOut(handle, "%13d", pstModRes->u32MultiRingIdleNum);
    handle.OnPrintOut(handle, "%15d\n", pstModRes->u32MultiRingDisContinuos);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL module info --------------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%5s%10s%18s%7s%9s%8s%10s%12s%7s%9s%11s%7s%8s\n", "DevID", "refcnt", "src", "sclmask", "cmdq",
                      "IrqEn", "IrqMode", "Irqnum", "VsyncCnt", "CrcFailCnt", "FDCnt", "DropCnt", "LdCnt", "DVCnt", "rstcnt");
    for (i = 0; i < ARRAY_SIZE(pstModRes->stSclIsrAttr); i++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstIsr = &pstModRes->stSclIsrAttr[i];

        pstDevRes = _MI_SCL_DEBUG_GetDev(pstIsr->devId);
        if (!pstDevRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d", pstIsr->devId);
        handle.OnPrintOut(handle, "%8d", pstDevRes->u32CreateRefCnt);
        handle.OnPrintOut(handle, "%5d", i);
        handle.OnPrintOut(handle, "0x%7x", pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask);
        handle.OnPrintOut(handle, "%18s", pstDevRes->pstCmdQInf ? "yes" : "no");
        handle.OnPrintOut(handle, "%7d", pstIsr->stMhalIrqCfg.u8En);
        handle.OnPrintOut(handle, "%9d", pstIsr->stMhalIrqCfg.enIrqMode);
        handle.OnPrintOut(handle, "%8d", pstIsr->u32IrqNum);
        handle.OnPrintOut(handle, "%10d", pstIsr->u32VsyncCnt);
        handle.OnPrintOut(handle, "%12d", pstIsr->u32CrcFailCnt);
        handle.OnPrintOut(handle, "%7d", pstIsr->u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%9d [%3d,%3d,%3d] %7d", pstIsr->u32FrameDropCnt, pstIsr->u32LowLatencyIsrCnt[0],
                          pstIsr->u32LowLatencyIsrCnt[1], pstIsr->u32LowLatencyIsrCnt[2], pstIsr->u32DoubleVsyncCnt);
        handle.OnPrintOut(handle, "%8d\n", (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[pstIsr->devId].u32Resetcnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL dev %d info--------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

static void _MI_SCL_DEBUG_PrintCbStat(mi_sys_DebugHandle_t handle, char *szFmt, MI_SCL_IMPL_DbgCBFunc_t *pstStat)
{
    handle.OnPrintOut(handle, szFmt, pstStat->u64Cnt, pstStat->u64MaxIntervalEnterTime[0], pstStat->u64MinIntervalEnterTime[0]);
}

static MI_S32 MI_SCL_DEBUG_OnDumpChannelAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    char                  szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    MI_U32                i, j;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%7s%21s%5s%11s%10s%10s%8s%6s%7s%11s\n", "devId", "chnId", "start", "Crop", "rot", "Size", "pixel",
                      "compress", "Stride", "Atom", "Atom0", "blockmode");
    for (i = 0; i < SCL_DEV_NUM; i++)
    {
        for (j = 0; j < SCL_CHN_NUM; j++)
        {
            MHalSclOutputBufferConfig_t *pstBufCfg;
            MI_SCL_IMPL_PipeAttr_t *    pstAttr;

            pstChnRes = MI_SCL_DEBUG_LockChn(i, j);
            if (!pstChnRes)
            {
                continue;
            }
            pstAttr   = &pstChnRes->astHalPipeRes[SCL_ROT_PIPE].stAttr;
            pstBufCfg = pstChnRes->pstSclOutBuffConfig;
            MI_DEBUG_PixelName(pstAttr->eFormat == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX ? 0 : pstAttr->eFormat, szPixel);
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
            handle.OnPrintOut(handle, "%8d", pstBufCfg ? pstBufCfg->stCfg[SCL_ROT_PIPE].stBufferInfo.u32Stride[0] : 0);
            handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnRes->stAtomTask));
            handle.OnPrintOut(handle, "%7d", pstChnRes->stChnDbgInfo.u32Atom0Cnt);
            handle.OnPrintOut(handle, "%11d\n", pstChnRes->bBlockBase);
            MI_SCL_DEBUG_UnlockChn(i, j);
        }
    }
    handle.OnPrintOut(handle, "\r\n %7s%7s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "devId", "chnId", "PTMax/Cur",
                      "PreCnt/MaxIv/MinIv", "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv",
                      "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
    for (i = 0; i < SCL_DEV_NUM; i++)
    {
        for (j = 0; j < SCL_CHN_NUM; j++)
        {
            MI_SCL_IMPL_ChnDbgInfo_t *pstDbg;

            pstChnRes = MI_SCL_DEBUG_LockChn(i, j);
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
            MI_SCL_DEBUG_UnlockChn(i, j);
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL CHN info -------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnDumpInputPortAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_OnDumpOutPortAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    char                  szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    MI_U32                i, j, k;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump scl OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%8s%7s%9s%8s%11s%12s%10s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId", "sclid",
                      "bindtype", "Enable", "Pixel", "bMirr/flip", "Compress", "PortCrop", "OutputW", "OutputH", "Histogram",
                      "MatchLine", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (i = 0; i < SCL_DEV_NUM; i++)
    {
        for (j = 0; j < SCL_CHN_NUM; j++)
        {
            pstChnRes = MI_SCL_DEBUG_LockChn(i, j);
            for (k = 0; pstChnRes && k < SCL_PORT_NUM; k++)
            {
                MI_SCL_IMPL_OutputRes_t *pstPort = &pstChnRes->stOutputPortRes[k];
                MI_SCL_IMPL_PipeAttr_t * pstAttr;

                if (!pstPort->bEnable || pstPort->eMhalDmaPortId >= E_MHAL_SCL_PORT_MAX)
                {
                    continue;
                }
                pstAttr = &pstChnRes->astHalPipeRes[pstPort->eMhalDmaPortId].stAttr;
                handle.OnPrintOut(handle, "%7d", i);
                handle.OnPrintOut(handle, "%7d", j);
                handle.OnPrintOut(handle, "%8d", k);
                handle.OnPrintOut(handle, "%7d", pstPort->eMhalDmaPortId);
                handle.OnPrintOut(handle, "%9s", MI_DEBUG_BindTypeName(pstPort->stBindSetting.u16BindMode));
                handle.OnPrintOut(handle, "%8d", pstPort->bEnable);
                MI_DEBUG_PixelName(pstPort->stOutPutParam.ePixelFormat, szPixel);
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
            if (pstChnRes)
            {
                MI_SCL_DEBUG_UnlockChn(i, j);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_DEBUG_CheckDev(mi_sys_DebugHandle_t handle, MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    if (pstDevRes && _MI_SCL_DEBUG_GetDev(pstDevRes->devId))
    {
        return TRUE;
    }
    handle.OnPrintOut(handle, "this device is not Supported or not Create.\n");
    return FALSE;
}

static MI_SCL_IMPL_ChnRes_t *_MI_SCL_DEBUG_FindChn(mi_sys_DebugHandle_t handle, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_U32 u32Chn)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = MI_SCL_DEBUG_LockChn(pstDevRes->devId, u32Chn);

    if (!pstChnRes)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Chn);
    }
    return pstChnRes;
}

static MI_BOOL _MI_SCL_DEBUG_CheckChn(mi_sys_DebugHandle_t handle, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_U32 u32Chn)
{
    if (!_MI_SCL_DEBUG_FindChn(handle, pstDevRes, u32Chn))
    {
        return FALSE;
    }
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, u32Chn);
    return TRUE;
}

static MI_SCL_IMPL_DevDbgAttr_t *_MI_SCL_DEBUG_GetDevDbg(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    return &(*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
}

static MI_S32 MI_SCL_DEBUG_StopChnl(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_BOOL bOff                    = !strcmp((char *)argv[2], "OFF");
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], SCL_CHN_MAX, &u32Chn) || (!bOff && strcmp((char *)argv[2], "ON")))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnSCL_IMPL_StopChannel || !pstOps->OnSCL_IMPL_StartChannel)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_CheckChn(handle, pstDevRes, u32Chn))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "chnId %d set stop %s \r\n", u32Chn, argv[2]);
    return bOff ? pstOps->OnSCL_IMPL_StartChannel(pstDevRes->devId, u32Chn) : pstOps->OnSCL_IMPL_StopChannel(pstDevRes->devId, u32Chn);
}

static MI_S32 MI_SCL_DEBUG_DumpTaskFile(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, U16_MAX - 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_S32 s32Port                  = -1;
    MI_U32 u32OnlyChange            = 0;
    MI_U32 u32Force                 = 0;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnDbgInfo_t *pstDbg;
    MI_BOOL bOk;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val) || !au32Val[1]
        || (argc > 4 && !MI_DEBUG_ParseNum((char *)argv[4], 1, &u32OnlyChange))
        || (argc > 5 && !MI_DEBUG_ParseInt((char *)argv[5], -1, SCL_PORT_MAX, &s32Port))
        || (argc > 6 && !MI_DEBUG_ParseNum((char *)argv[6], 1, &u32Force)))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstDbg                     = &pstChnRes->stChnDbgInfo;
    pstDbg->u16DumpTaskFileNum = 0;
    bOk = MI_DEBUG_CopyPath((char *)pstDbg->s8DumpFilePath, sizeof(pstDbg->s8DumpFilePath), (char *)argv[3]);
    if (bOk)
    {
        if (argc > 4)
        {
            pstDbg->bOnlyDumpResChange = u32OnlyChange;
            handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", u32OnlyChange);
        }
        if (argc > 6)
        {
            pstDbg->bForce = u32Force;
            handle.OnPrintOut(handle, "bForce = %d\n", u32Force);
        }
        pstDbg->s32DumpPort        = s32Port < 0 ? SCL_DUMP_ALL_PORTS : s32Port;
        pstDbg->u16DumpTaskFileNum = au32Val[1];
        handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", au32Val[0], au32Val[1], pstDbg->s8DumpFilePath);
    }
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return bOk ? MI_SUCCESS : MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 MI_SCL_DEBUG_SetInitAtom(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_U32 u32Atom;

    if (!MI_DEBUG_ParseNum((char *)argv[1], U8_MAX, &u32Atom) || !u32Atom)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevRes->u8InitAtomValue = u32Atom;
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_ClearBuf(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, 1, 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stChnDbgInfo.bClearInputBuffer = au32Val[2];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return g_miSysInternalApis.mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, au32Val[0], 0, au32Val[1], au32Val[3]);
}

static MI_S32 MI_SCL_DEBUG_Level(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32Level;
    MI_U32 u32Chn;

    if (argc == 2)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[1], U32_MAX, &u32Level))
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        _MI_SCL_DEBUG_GetDevDbg(pstDevRes)->u32Dbglev = u32Level;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", u32Level);
        return MI_SUCCESS;
    }
    if (!MI_DEBUG_ParseNum((char *)argv[1], SCL_CHN_MAX, &u32Chn) || !MI_DEBUG_ParseNum((char *)argv[2], U32_MAX, &u32Level))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, u32Chn);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stChnDbgInfo.u32Dbglev = u32Level;
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, u32Chn);
    handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %d \r\n", u32Chn, u32Level);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_EnablePort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnSCL_IMPL_EnableOutputPort || !pstOps->OnSCL_IMPL_DisableOutputPort)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_CheckChn(handle, pstDevRes, au32Val[0]))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    s32Ret = au32Val[2] ? pstOps->OnSCL_IMPL_EnableOutputPort(pstDevRes->devId, au32Val[0], au32Val[1])
                        : pstOps->OnSCL_IMPL_DisableOutputPort(pstDevRes->devId, au32Val[0], au32Val[1]);
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (pstChnRes)
    {
        handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", au32Val[0], au32Val[1],
                          pstChnRes->stOutputPortRes[au32Val[1]].bEnable);
        MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    }
    return s32Ret;
}

static MI_S32 MI_SCL_DEBUG_ClearBindQ(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stChnDbgInfo.bClearBindQ = au32Val[1];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetFpsThreshold(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, U16_MAX, 99};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stOutputPortRes[au32Val[1]].stPortDebugInfo.u16FpsTh      = au32Val[2];
    pstChnRes->stOutputPortRes[au32Val[1]].stPortDebugInfo.u16FpsFloatTh = au32Val[3];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetPtsThreshold(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, U32_MAX, U32_MAX};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stOutputPortRes[au32Val[1]].stPortDebugInfo.u64PtsIntervalMinUs = au32Val[2];
    pstChnRes->stOutputPortRes[au32Val[1]].stPortDebugInfo.u64PtsIntervalMaxUs = au32Val[3];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_ResetDev(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], SCL_CHN_MAX, &u32Chn))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnMHalSclReset)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_CheckChn(handle, pstDevRes, u32Chn))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    CamOsRwsemDownWrite(pstDevRes->pstChnnRwMutex[u32Chn]);
    pstChnRes = pstDevRes->pstChnRes[u32Chn];
    if (pstChnRes && pstChnRes->bCreate == TRUE)
    {
        handle.OnPrintOut(handle, "scl channelID[%d] resethw.\n", u32Chn);
        pstOps->OnMHalSclReset(pstChnRes);
        _MI_SCL_DEBUG_GetDevDbg(pstDevRes)->u32Resetcnt++;
    }
    CamOsRwsemUpWrite(pstDevRes->pstChnnRwMutex[u32Chn]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_CMDQDelay(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32DelayNs;

    if (!MI_DEBUG_ParseNum((char *)argv[1], SCL_CMDQ_DELAY_NS_MAX, &u32DelayNs))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32CMDQDelayTimeNs = u32DelayNs;
    handle.OnPrintOut(handle, "scl cmdq delay enable, delay time %d ns\n", u32DelayNs);
    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_DEBUG_ParseOutput(MI_U8 argc, MI_U8 **argv, MI_SCL_OutPortParam_t *pstParam)
{
    enum
    {
        PIXEL,
        COMPRESS,
        MIRROR,
        FLIP,
        CROP_X,
        CROP_Y,
        CROP_W,
        CROP_H,
        SIZE_W,
        SIZE_H,
        TABLE_ID,
        TABLE_EN,
        VAL_NUM,
    };
    static const MI_U32 au32Max[VAL_NUM] = {
        E_MI_SYS_PIXEL_FRAME_FORMAT_MAX - 1, E_MI_SYS_COMPRESS_MODE_BUTT - 1, 1, 1, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX,
        U8_MAX, 1,
    };
    static const struct
    {
        const char *szName;
        MI_U32 u32First;
        MI_U32 u32Num;
    } astGroup[] = {
        {"pixel", PIXEL, 1}, {"compress", COMPRESS, 1}, {"mirrorflip", MIRROR, 2}, {"crop", CROP_X, 4},
        {"size", SIZE_W, 2}, {"ftbl", TABLE_ID, 2},     {"all", PIXEL, SIZE_H + 1},
    };
    MI_U32 au32Val[VAL_NUM] = {
        pstParam->ePixelFormat,
        pstParam->eCompressMode,
        pstParam->bMirror,
        pstParam->bFlip,
        pstParam->stSCLOutCropRect.u16X,
        pstParam->stSCLOutCropRect.u16Y,
        pstParam->stSCLOutCropRect.u16Width,
        pstParam->stSCLOutCropRect.u16Height,
        pstParam->stSCLOutputSize.u16Width,
        pstParam->stSCLOutputSize.u16Height,
        pstParam->stFilterTableAttr.u8TableId,
        pstParam->stFilterTableAttr.bEnable,
    };
    MI_U32 u32Num;
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(astGroup) && strcmp((char *)argv[1], astGroup[i].szName); i++)
    {
    }
    if (i == ARRAY_SIZE(astGroup))
    {
        return FALSE;
    }
    u32Num = astGroup[i].u32Num;
    if (astGroup[i].u32First == PIXEL && u32Num > 1 && argc >= 4 + VAL_NUM)
    {
        u32Num = VAL_NUM;
    }
    if (argc < 4 + u32Num
        || !MI_DEBUG_ParseNums(&argv[4], u32Num, &au32Max[astGroup[i].u32First], &au32Val[astGroup[i].u32First]))
    {
        return FALSE;
    }
    pstParam->ePixelFormat                = au32Val[PIXEL];
    pstParam->eCompressMode               = au32Val[COMPRESS];
    pstParam->bMirror                     = au32Val[MIRROR];
    pstParam->bFlip                       = au32Val[FLIP];
    pstParam->stSCLOutCropRect.u16X       = au32Val[CROP_X];
    pstParam->stSCLOutCropRect.u16Y       = au32Val[CROP_Y];
    pstParam->stSCLOutCropRect.u16Width   = au32Val[CROP_W];
    pstParam->stSCLOutCropRect.u16Height  = au32Val[CROP_H];
    pstParam->stSCLOutputSize.u16Width    = au32Val[SIZE_W];
    pstParam->stSCLOutputSize.u16Height   = au32Val[SIZE_H];
    pstParam->stFilterTableAttr.u8TableId = au32Val[TABLE_ID];
    pstParam->stFilterTableAttr.bEnable   = au32Val[TABLE_EN];
    return TRUE;
}

static MI_S32 MI_SCL_DEBUG_OutputParam(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_SCL_OutPortParam_t stParam;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnSCL_IMPL_GetOutputPortParam || !pstOps->OnSCL_IMPL_DisableOutputPort || !pstOps->OnSCL_IMPL_SetOutputPortParam
        || !pstOps->OnSCL_IMPL_EnableOutputPort)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    if (!_MI_SCL_DEBUG_CheckChn(handle, pstDevRes, au32Val[0]))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    CamOsMemset(&stParam, 0, sizeof(stParam));
    s32Ret = pstOps->OnSCL_IMPL_GetOutputPortParam(pstDevRes->devId, au32Val[0], au32Val[1], &stParam);
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "chn %d port %d is not configured\n", au32Val[0], au32Val[1]);
        return s32Ret;
    }
    if (!_MI_SCL_DEBUG_ParseOutput(argc, argv, &stParam))
    {
        handle.OnPrintOut(handle, "need pixel/compress/mirrorflip/crop/size/ftbl/all and all its values\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOps->OnSCL_IMPL_DisableOutputPort(pstDevRes->devId, au32Val[0], au32Val[1]);
    s32Ret = pstOps->OnSCL_IMPL_SetOutputPortParam(pstDevRes->devId, au32Val[0], au32Val[1], &stParam);
    pstOps->OnSCL_IMPL_EnableOutputPort(pstDevRes->devId, au32Val[0], au32Val[1]);
    return s32Ret;
}

static MI_S32 MI_SCL_DEBUG_SetOutputCRCEn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stOutputPortRes[au32Val[1]].stPortDebugInfo.bCrcCheck = au32Val[2];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", au32Val[0], au32Val[1], au32Val[2]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetByteWrite(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, 2, U16_MAX};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ByteWriteInfo_t *pstInfo;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstInfo                 = &pstChnRes->stOutputPortRes[au32Val[1]].stPortDebugInfo.stByteWriteDbgInfo;
    pstInfo->u8Enable       = au32Val[2];
    pstInfo->u16PixelOffset = au32Val[2] == 1 ? au32Val[3] : 0;
    handle.OnPrintOut(handle, "set chn %d, port %d, bytewrite(%d,%d)\n", au32Val[0], au32Val[1], pstInfo->u8Enable,
                      pstInfo->u16PixelOffset);
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DebugPatenGen(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, 1, E_MHAL_SCL_PATGEN_TYPE - 1, U16_MAX, U16_MAX};
    MI_U32 au32Val[]                = {0, 0, 0, 0, 0};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MHalSclPatgenConfig_t stCfg;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    if (!MI_DEBUG_ParseNums(&argv[1], argc > 5 ? 5 : 3, au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnSCL_DRVCFG_PatgenConfig)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    CamOsMemset(&stCfg, 0, sizeof(stCfg));
    stCfg.bEnable          = au32Val[1];
    stCfg.eType            = au32Val[2];
    stCfg.stSize.u16Width  = au32Val[3];
    stCfg.stSize.u16Height = au32Val[4];
    handle.OnPrintOut(handle, "set chn %d,patenGen enable %d,eType %d size(%d,%d)\n", au32Val[0], stCfg.bEnable, stCfg.eType,
                      stCfg.stSize.u16Width, stCfg.stSize.u16Height);
    pstOps->OnSCL_DRVCFG_PatgenConfig(pstChnRes, &stCfg);
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetCmdqTimeOutInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes       = pUsrData;
    MI_SCL_IMPL_CallusermodeCfg_t *pstCfg = &_MI_SCL_DEBUG_GetDevDbg(pstDevRes)->stCmdqTimeoutDbgCfg[0];
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable) || strlen((char *)argv[2]) >= sizeof(pstCfg->s8KeyWord)
        || strlen((char *)argv[3]) >= sizeof(pstCfg->s8CmdLine))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstCfg->bEnable = FALSE;
    if (!MI_DEBUG_CopyPath(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), (char *)argv[4]))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
    CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
    pstCfg->bEnable = u32Enable;
    handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", pstDevRes->devId, pstCfg->bEnable,
                      pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetOutputFilterType(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PORT_MAX, E_MHAL_SCL_FILTER_SELFDEFINED};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stOutputPortRes[au32Val[1]].eMhalFilterType = au32Val[2];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    handle.OnPrintOut(handle, "set chn %d, port %d, eMhalFilterType %d\n", au32Val[0], au32Val[1], au32Val[2]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_DoubleVsyncDrop(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    _MI_SCL_DEBUG_GetDevDbg(pstDevRes)->bDoubleVsyncDrop = u32Enable;
    handle.OnPrintOut(handle, "scl dev%d Double Vsync Drop benable %d \n", pstDevRes->devId, u32Enable);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_SetOutbufFailRet(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, SCL_PREPARE_RET_MAX};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stChnDbgInfo.s32OutbufFailRet = au32Val[1];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    handle.OnPrintOut(handle, "chn: %d, s32OutbufFailRet: %d\n", au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static void MI_SCL_DEBUG_PrintMultringInfo(void *pUsrData)
{
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_U32 u32Fence                 = U16_MAX;
    CamOsTimespec_t time;

    CamOsGetMonotonicTime(&time);
    pstOps->OnSCL_HAL_GetMultiRingHwInfo(pstDevRes->devId);
    if (pstDevRes->pstCmdQInf)
    {
        u32Fence = pstOps->OnSCL_DRVCFG_ReadFence(pstDevRes->pstCmdQInf);
    }
    DBG_CONT(KERN_DEBUG "[%llu.%llu]SCL Dev%d, Hfs: %u \n", time.nSec, (MI_U64)time.nNanoSec / 1000000, pstDevRes->devId, u32Fence);
}

static void _MI_SCL_DEBUG_StopMoniter(void)
{
    if (g_bMultiringMoniter)
    {
        MI_DEBUG_UnRegisterMoniter(MI_SCL_DEBUG_PrintMultringInfo);
        g_bMultiringMoniter = FALSE;
    }
}

static MI_S32 MI_SCL_DEBUG_MultiringDbgEn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {1, SCL_MONITER_MS_MAX};
    MI_U32 au32Val[]                = {0, 5};
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;

    if (!MI_DEBUG_ParseNums(&argv[1], min_t(MI_U32, argc - 1, ARRAY_SIZE(au32Max)), au32Max, au32Val) || !au32Val[1])
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnSCL_HAL_GetMultiRingHwInfo || !pstOps->OnSCL_DRVCFG_ReadFence)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    _MI_SCL_DEBUG_StopMoniter();
    if (!au32Val[0])
    {
        handle.OnPrintOut(handle, "UnRegisterMoniter!\n");
        return MI_SUCCESS;
    }
    if (MI_DEBUG_RegisterMoniter(MI_SCL_DEBUG_PrintMultringInfo, pUsrData, au32Val[1]))
    {
        handle.OnPrintOut(handle, "RegisterMoniter FAIl !\n");
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    g_bMultiringMoniter = TRUE;
    handle.OnPrintOut(handle, "intervalTime:%u\n", au32Val[1]);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetPipeDbg(MI_SCL_IMPL_ChnRes_t *pstCtx, MHalSclDmaPort_e enPortId, MI_BOOL bEn)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnHAL_SCL_MODULE_SetPipeDbg(pstCtx, enPortId, bEn);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetPtsEnable(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_BOOL bEn)
{
    return (*g_pstSclModDbgParam)->pstSclProcfsOps->OnSCL_DRVCFG_SetPtsEnable(pstCtx, bEn);
}

static MI_S32 MI_SCL_DEBUG_PtsEn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    MI_SCL_DEBUG_SetPtsEnable(pstChnRes, au32Val[1]);
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_PipeDbgEn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, E_MHAL_SCL_PORT_MAX - 1, 1};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    MI_SCL_DEBUG_SetPipeDbg(pstChnRes, au32Val[1], au32Val[2]);
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_AvgMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {SCL_CHN_MAX, U8_MAX};
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnRes = _MI_SCL_DEBUG_FindChn(handle, pstDevRes, au32Val[0]);
    if (!pstChnRes)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstChnRes->stChnDbgInfo.bAvgMode = au32Val[1];
    MI_SCL_DEBUG_UnlockChn(pstDevRes->devId, au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 MI_SCL_DEBUG_GopDoctor(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {U8_MAX, 1, E_MHAL_SCL_GOP_DOCTOR_CUR_CNT};
    MI_U32 au32Val[]                = {0, 0, E_MHAL_SCL_GOP_DOCTOR_MAX_CNT};
    MI_SCL_IMPL_ProcfsOps_t *pstOps = (*g_pstSclModDbgParam)->pstSclProcfsOps;
    MI_SCL_IMPL_GopDoctorCfg_t stCfg;

    if (!MI_DEBUG_ParseNums(&argv[1], argc > 3 ? 3 : 2, au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstOps->OnSCL_DRVCFG_GopDoctorConfig)
    {
        return MI_ERR_SYS_NOT_SUPPORT;
    }
    CamOsMemset(&stCfg, 0, sizeof(stCfg));
    stCfg.u8GopDevId  = au32Val[0];
    stCfg.bClear      = au32Val[1];
    stCfg.eSelectMode = au32Val[2];
    if (argc > 3)
    {
        handle.OnPrintOut(handle, "set gopDev %d  %s  ,cnt selectMode %d\n", stCfg.u8GopDevId, stCfg.bClear ? "clear" : "",
                          stCfg.eSelectMode);
    }
    else
    {
        handle.OnPrintOut(handle, "set gopDev %d  %s\n", stCfg.u8GopDevId, stCfg.bClear ? "clear" : "");
    }
    pstOps->OnSCL_DRVCFG_GopDoctorConfig(&stCfg);
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnHAL_SCL_CHIP_GetProcessCnt(enHalInMode, pu16ProcessCnt);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetIrqStat(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_SCL_IMPL_IrqStat_t **ppstIrqStat)
{
    *ppstIrqStat = &(*g_pstSclModDbgParam)->pstSclModRes->astIrqInfo[enHalInMode].stIrqSt;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetFuncVal(MI_SCL_IMPL_FuncType_e eFuncType, MI_U8 *pu8FuncVal)
{
    *pu8FuncVal = (*g_pstSclModDbgParam)->pstModuleDbgAttr->au8Func[eFuncType];
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetFuncVal(MI_SCL_IMPL_FuncType_e eFuncType, MI_U8 u8FuncVal)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->au8Func[eFuncType] = u8FuncVal;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetDbgMsgLv(MI_U32 *pu32DbgMsgLv)
{
    *pu32DbgMsgLv = (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32DbgMsgLv;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetDbgMsgLv(MI_U32 u32DbgMsgLv)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32DbgMsgLv = u32DbgMsgLv;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetLimitRange(MI_BOOL *pbLimitRangeEn)
{
    *pbLimitRangeEn = (*g_pstSclModDbgParam)->pstModuleDbgAttr->bLimitRangeEn;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetLimitRange(MI_BOOL bLimitRangeEn)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->bLimitRangeEn = bLimitRangeEn;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_GetDoubleVsyncDrop(MI_SCL_DEV devId, MI_BOOL *pbDrop)
{
    *pbDrop = (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[devId].bDoubleVsyncDrop;
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetDoubleVsyncDrop(MI_SCL_DEV devId, MI_BOOL bDrop)
{
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[devId].bDoubleVsyncDrop = bDrop;
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg)
{
    MI_S32 s32Ret;

    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    s32Ret = (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_SetClkCfg(eClkType, pstSclClkCfg);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstSclClkDescript)
{
    MI_S32 s32Ret;

    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    s32Ret = (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_GetClkDescript(eClkType, ppstSclClkDescript);
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetDbgReg(MI_U8 u8Dev, MI_BOOL bClear, MI_U16 u16bank, MI_U16 u16offset, MI_U16 u16Data, MI_U16 u16Mask)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCmd = (*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8Dev].astDebugCmd;
    MI_U32 u32Addr                   = (u16bank << 8) | (u16offset << 1);
    MI_S32 s32Ret                    = MI_ERR_SYS_BUF_FULL;
    MI_U32 i;

    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown();
    if (bClear)
    {
        CamOsMemset(pstCmd, 0, sizeof((*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8Dev].astDebugCmd));
        s32Ret = MI_SUCCESS;
    }
    for (i = 0; !bClear && i < ARRAY_SIZE((*g_pstSclModDbgParam)->pstModuleDbgAttr->stDevDbgAttr[u8Dev].astDebugCmd); i++)
    {
        if (pstCmd[i].u32Addr && pstCmd[i].u32Addr != u32Addr)
        {
            continue;
        }
        pstCmd[i].u32Addr = u32Addr;
        pstCmd[i].u16Data = u16Data;
        pstCmd[i].u16Mask = u16Mask;
        s32Ret            = MI_SUCCESS;
        break;
    }
    (*g_pstSclModDbgParam)->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp();
    return s32Ret;
}

static const MI_DEBUG_Cmd_t g_astSclCmd[] = {
    {"stopchnl", "[chnid ON/OFF]", 2, MI_SCL_DEBUG_StopChnl},
    {"dumptaskfile", "[chnid Cnt /path bOnlyDumpResChange dumpport(-1:all) bForce(1:also tasks that were not done, drops the input)]", 3,
     MI_SCL_DEBUG_DumpTaskFile},
    {"setatom", "[AtomValue](1 or more)", 1, MI_SCL_DEBUG_SetInitAtom},
    {"clearbuf", "[chnid portid bClearInput bclearoutput]", 4, MI_SCL_DEBUG_ClearBuf},
    {"debuglv", "[level](2:flow,4:irq done) or [chnid level](1:buffer,2:drop,4:frame pts,8:fence done,16:func time,32:sidebandmsg)", 1,
     MI_SCL_DEBUG_Level},
    {"enableport", "[chnid portid bEn]", 3, MI_SCL_DEBUG_EnablePort},
    {"clearbindq", "[chnid bclear]", 2, MI_SCL_DEBUG_ClearBindQ},
    {"fpsth", "[chnid portid fpsint fpsfloat]", 4, MI_SCL_DEBUG_SetFpsThreshold},
    {"ptsth", "[chnid portid minptsinterval maxptsinterval](us)", 4, MI_SCL_DEBUG_SetPtsThreshold},
    {"resethw", "[chnid]", 1, MI_SCL_DEBUG_ResetDev},
    {"cmdqdelay", "[delaytimes(ns)]", 1, MI_SCL_DEBUG_CMDQDelay},
    {"outputparam",
     "[pixel chnid portid pixelmode] [compress chnid portid compressmode] [mirrorflip chnid portid bmirror bflip] "
     "[crop chnid portid X Y W H] [size chnid portid W H] [ftbl chnid portid tableId bEn] "
     "[all chnid portid pixel compress mirror flip cropX cropY cropW cropH W H (tableId bEn)]",
     4, MI_SCL_DEBUG_OutputParam},
    {"crcmode", "[chnid portid crcmode](0:not used, 1:used)", 3, MI_SCL_DEBUG_SetOutputCRCEn},
    {"bytewrite", "[chnid portid En pixeloffset](0:disable, 1:enable, 2:use internal calculation)", 4, MI_SCL_DEBUG_SetByteWrite},
    {"patengen", "[chnid bEn patengenmode (W H)](0:static 1:dynamic 2:static timegen 3:dynamic timegen)", 3, MI_SCL_DEBUG_DebugPatenGen},
    {"cmdqtimeout", "[bEn keyword cmdline dumppath]", 4, MI_SCL_DEBUG_SetCmdqTimeOutInfo},
    {"outputfilter", "[chnid portid filtertype](0:auto 1:Bilinear 2:Bicubic 3:own table)", 3, MI_SCL_DEBUG_SetOutputFilterType},
    {"doublevsyncdrop", "[bEnable]", 1, MI_SCL_DEBUG_DoubleVsyncDrop},
    {"setoutbuffailret", "[chnid ret]", 2, MI_SCL_DEBUG_SetOutbufFailRet},
    {"multiringdbg", "[bEnable interval(ms)]", 1, MI_SCL_DEBUG_MultiringDbgEn},
    {"ptsen", "[chnid bEn]", 2, MI_SCL_DEBUG_PtsEn},
    {"pipedbg", "[chnid pipeid(0-10) bEn]", 3, MI_SCL_DEBUG_PipeDbgEn},
    {"avgmode", "[chnid mode]", 2, MI_SCL_DEBUG_AvgMode},
    {"gopdoctor", "[gopDevId bClear (selectMode)](0:largest count 1:current count)", 2, MI_SCL_DEBUG_GopDoctor},
};

static MI_S32 MI_SCL_DEBUG_ProcOnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (!_MI_SCL_DEBUG_CheckDev(handle, pUsrData))
    {
        return MI_ERR_SYS_INVALID_DEVID;
    }
    return MI_DEBUG_RunCmd(g_astSclCmd, ARRAY_SIZE(g_astSclCmd), handle, u8DevId, argc, argv, pUsrData);
}

static MI_DEBUG_SCL_DumpFile_t *_MI_SCL_DEBUG_TakeFile(MI_DEBUG_SCL_DumpTask_t *pstTask)
{
    MI_DEBUG_SCL_DumpFile_t *pstFile = NULL;

    CamOsTsemDown(&pstTask->stDumpTask_semlock);
    if (!CAM_OS_LIST_EMPTY(&pstTask->DumpTaskList))
    {
        pstFile = CAM_OS_CONTAINER_OF(pstTask->DumpTaskList.pNext, MI_DEBUG_SCL_DumpFile_t, stList);
        CAM_OS_LIST_DEL(&pstFile->stList);
    }
    CamOsTsemUp(&pstTask->stDumpTask_semlock);
    return pstFile;
}

static void _MI_SCL_DEBUG_FreeFile(MI_DEBUG_SCL_DumpFile_t *pstFile)
{
    _MI_SCL_DEBUG_MiSysFreeByDev(pstFile->devId, pstFile->phyAddr);
    CamOsMemRelease(pstFile);
}

static void *MI_SCL_DEBUG_DumpTaskThread(void *param)
{
    MI_DEBUG_SCL_DumpTask_t *pstTask = param;
    MI_DEBUG_SCL_DumpFile_t *pstFile;
    void *                   pVirt;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        pstFile = _MI_SCL_DEBUG_TakeFile(pstTask);
        if (!pstFile)
        {
            CamOsMsSleepInterruptible(100);
            continue;
        }
        pVirt = _MI_SCL_DEBUG_MiSysMap(pstFile->phyAddr, pstFile->u32Size, FALSE);
        if (pVirt)
        {
            _MI_SCL_DEBUG_WriteFile(pstFile->szFileName, pVirt, pstFile->u32Size);
            _MI_SCL_DEBUG_MiSysUnMap(pVirt);
        }
        _MI_SCL_DEBUG_FreeFile(pstFile);
    }
    return NULL;
}

static MI_S32 _MI_SCL_DEBUG_DumpTaskInit(void)
{
    MI_DEBUG_SCL_DumpTask_t *pstTask;
    CamOsThreadAttrb_t stAttr = {
        .szName     = "SCL_DumpTaskThread",
        .nPriority  = 30,
        .nStackSize = 0x800,
    };

    pstTask = CamOsMemCalloc(1, sizeof(*pstTask));
    if (!pstTask)
    {
        return MI_ERR_SYS_NOBUF;
    }
    CamOsTsemInit(&pstTask->stDumpTask_semlock, 1);
    CAM_OS_INIT_LIST_HEAD(&pstTask->DumpTaskList);
    if (CamOsThreadCreate(&pstTask->hDumptaskThread, &stAttr, MI_SCL_DEBUG_DumpTaskThread, pstTask) != CAM_OS_OK)
    {
        CamOsTsemDeinit(&pstTask->stDumpTask_semlock);
        CamOsMemRelease(pstTask);
        return MI_ERR_SYS_NOT_INIT;
    }
    gp_stDbgSclDumpTask = pstTask;
    return MI_SUCCESS;
}

static void _MI_SCL_DEBUG_DumpTaskDeInit(void)
{
    MI_DEBUG_SCL_DumpTask_t *pstTask = gp_stDbgSclDumpTask;
    MI_DEBUG_SCL_DumpFile_t *pstFile;

    if (!pstTask)
    {
        return;
    }
    gp_stDbgSclDumpTask = NULL;
    CamOsThreadStop(pstTask->hDumptaskThread);
    while ((pstFile = _MI_SCL_DEBUG_TakeFile(pstTask)) != NULL)
    {
        _MI_SCL_DEBUG_FreeFile(pstFile);
    }
    CamOsTsemDeinit(&pstTask->stDumpTask_semlock);
    CamOsMemRelease(pstTask);
}

static const mi_sys_ModuleDevProcfsOps_t g_stSclOps = {
    .OnDumpDevAttr       = MI_SCL_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr   = MI_SCL_DEBUG_OnDumpChannelAttr,
    .OnDumpInputPortAttr = MI_SCL_DEBUG_OnDumpInputPortAttr,
    .OnDumpOutPortAttr   = MI_SCL_DEBUG_OnDumpOutPortAttr,
    .OnExecCmd           = MI_SCL_DEBUG_ProcOnExecCmd,
    .OnDbgHalInit        = HAL_SCL_DEBUG_Init,
    .OnDbgHalDeInit      = HAL_SCL_DEBUG_DeInit,
};

void MI_DEBUG_Scl_Init(void)
{
    MI_SCL_IMPL_DebugfsOps_t stDebugOps = {
        .fpPrepareInputTask       = MI_SCL_DEBUG_PrepareInputTask,
        .fpPrepareOutTaskMetaInfo = MI_SCL_DEBUG_PrepareOutTaskMetaInfo,
        .fpEnqueOutputTask        = MI_SCL_DEBUG_EnqueOutputTask,
        .fpBarrierInputTask       = MI_SCL_DEBUG_BarrierInputTask,
        .fpCheckInputTask         = MI_SCL_DEBUG_CheckInputTask,
        .fpCheckOutputTask        = MI_SCL_DEBUG_CheckOutputTask,
        .fpDequeOutputTask        = MI_SCL_DEBUG_DequeOutputTask,
        .fpDumpCmdqTimeOutInfo    = MI_SCL_DEBUG_DumpCmdqTimeOutInfo,
        .fpCallBackEnterFuncDbg   = MI_SCL_DEBUG_CallBackEnterFuncDbg,
    };
    MI_SCL_IMPL_ProcfsOps_t *pstOps;

    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_SCL, "scl", &g_stSclOps, (void ***)&g_pstSclModDbgParam);
    pstOps = MI_SCL_DEBUG_GetHalProcfsOps();
    if (!pstOps || !pstOps->OnMI_SCL_RegisterDbgCb)
    {
        return;
    }
    if (_MI_SCL_DEBUG_DumpTaskInit())
    {
        DBG_ERR(3010, "scl DumpTaskInit fail\n");
    }
    if (pstOps->OnMI_SCL_RegisterDbgCb(&stDebugOps))
    {
        DBG_ERR(3003, "scl pDebugCb register fail\n");
    }
}

void MI_DEBUG_Scl_DeInit(void)
{
    MI_SCL_IMPL_ProcfsOps_t *pstOps = MI_SCL_DEBUG_GetHalProcfsOps();

    _MI_SCL_DEBUG_StopMoniter();
    if (pstOps && pstOps->OnMI_SCL_UnRegisterDbgCb)
    {
        pstOps->OnMI_SCL_UnRegisterDbgCb();
    }
    _MI_SCL_DEBUG_DumpTaskDeInit();
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SCL);
    CamOsPrintf("mi scl debug deinit success\n");
}
