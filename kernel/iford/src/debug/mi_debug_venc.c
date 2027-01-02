#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal.h"
#include "mi_venc_datatype.h"
#include "venc/mi_venc_internal.h"
#include "../venc/mi_venc_impl.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "../venc/inc/mi_venc_modparam.h"
#include "../venc/mi_venc_core.h"
#include "../venc/mi_venc_debug.h"
#include "../venc/hal_common/hal/iford/venc/inc/fwRiscvIf.h"
#include "hal_debug.h"

#define VENC_DBG_PATH_LEN 0x80

#define VENC_DBG_REG_ADDR(bank, reg) (0xFD000000 + (bank) * 0x200 + (reg) * 4)
#define VENC_DBG_REG16(bank, reg)    (*(volatile MI_U16 *)VENC_DBG_REG_ADDR(bank, reg))
#define VENC_DBG_REG32(bank, reg)    (*(volatile MI_U32 *)VENC_DBG_REG_ADDR(bank, reg))

#define BANK_SCL_STATUS   0x1213
#define BANK_SCL_LINE     0x1215
#define BANK_SCL_RING     0x122F
#define BANK_VEN_PAYLOAD  0x168B
#define BANK_VEN_RING     0x168C
#define BANK_VEN_DMA_ADDR 0x168D

typedef enum
{
    E_VENC_DBG_RC_FIXQP,
    E_VENC_DBG_RC_CBR,
    E_VENC_DBG_RC_VBR,
    E_VENC_DBG_RC_JPEG_FIXQP,
    E_VENC_DBG_RC_JPEG_CBR,
    E_VENC_DBG_RC_AVBR,
    E_VENC_DBG_RC_JPEG_VBR,
    E_VENC_DBG_RC_UBR,
    E_VENC_DBG_RC_CVBR,
    E_VENC_DBG_RC_MAX,
    E_VENC_DBG_RC_NONE = 100,
} VENC_DBG_RcGroup_e;

MI_VENC_DEBUG_ModuleParam_t **g_ppstVencModuleParam;

mi_sys_ModuleDevProcfsOps_t *g_pstVencDevProcfsOps;

static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDumpIn;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDumpInBig;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDumpOut;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcShowAll;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDropOut;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDropIn;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDbgSupFrm;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDbgFrmLost;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcDumpCustMap;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcEnableRunShellScirpt;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcEnableRecover;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcShowOutInfo;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcFlowStat;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcForceReset;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcUseRingRef;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stProcLoadModParam;
static MI_VENC_DEBUG_DbgFsCmd_t *gp_stOutDebugReg;

static MI_VENC_IMPL_FlowInfo_t g_astFlowInfo[35] = {
    {.szName = "MI_VENC_IMPL_StartRecvPic"},
    {.eFlowId = E_MI_VENC_FLOW_ID_STOP, .szName = "MI_VENC_IMPL_StopRecvPic"},
    {.eFlowId = E_MI_VENC_FLOW_ID_QUERY, .szName = "MI_VENC_IMPL_Query"},
    {.eFlowId = E_MI_VENC_FLOW_ID_GET_STREAM, .szName = "MI_VENC_IMPL_GetStream"},
    {.eFlowId = E_MI_VENC_FLOW_ID_RELEASE_STREAM, .szName = "MI_VENC_IMPL_ReleaseStream"},
    {.eFlowId = E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN, .szName = "START_TO_FIRST_FRAME_IN"},
    {.eFlowId = E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT, .szName = "START_TO_FIRST_FRAME_OUT"},
    {.eFlowId = E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY, .szName = "START_TO_FIRST_FRAME_QUERY"},
    {
        .eFlowId = E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM,
        .szName = "START_TO_FIRST_FRAME_GET_STREAM",
    },
    {
        .eFlowId = E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM,
        .szName = "START_TO_FIRST_FRAME_RELEASE_STREAM",
    },
    {.eFlowId = E_MI_VENC_FLOW_ID_START_TO_STOP, .szName = "START_TO_STOP"},
    {.eFlowId = E_MI_VENC_FLOW_ID_STOP_TO_START, .szName = "STOP_TO_START"},
    {.eFlowId = E_MI_VENC_FLOW_ID_START_TO_START, .szName = "START_TO_START"},
    {.eFlowId = E_MI_VENC_FLOW_ID_STOP_TO_STOP, .szName = "STOP_TO_STOP"},
    {.eFlowId = E_MI_VENC_FLOW_ID_QUERY_TO_QUERY, .szName = "QUERY_TO_QUERY"},
    {.eFlowId = E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM, .szName = "GET_STREAM_TO_GET_STREAM"},
    {
        .eFlowId = E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM,
        .szName = "RELEASE_STREAM_TO_RELEASE_STREAM",
    },
    {.eFlowId = E_MI_VENC_FLOW_ID_PREPARE, .szName = "PREPARE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_ENQUEUE, .szName = "ENQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_BARRIER, .szName = "BARRIER"},
    {.eFlowId = E_MI_VENC_FLOW_ID_CHECK, .szName = "CHECK"},
    {.eFlowId = E_MI_VENC_FLOW_ID_DEQUEUE, .szName = "DEQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE, .szName = "PREPARE_TO_ENQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER, .szName = "ENQUEUE_TO_BARRIER"},
    {.eFlowId = E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK, .szName = "BARRIER_TO_CHECK"},
    {.eFlowId = E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE, .szName = "CHECK_TO_DEQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE, .szName = "DEQUEUE_TO_PREPARE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE, .szName = "PREPARE_TO_DEQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE, .szName = "PREPARE_TO_PREPARE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE, .szName = "ENQUEUE_TO_ENQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER, .szName = "BARRIER_TO_BARRIER"},
    {.eFlowId = E_MI_VENC_FLOW_ID_CHECK_TO_CHECK, .szName = "CHECK_TO_CHECK"},
    {.eFlowId = E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE, .szName = "DEQUEUE_TO_DEQUEUE"},
    {.eFlowId = E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE, .szName = "ENQUEUE_TO_DEQUEUE"},
};

static MI_VENC_IMPL_DbgFsGlobalInfo_t g_stDbgFsGlobal = {.s32ShowAllDev = 1};

static __always_inline MI_VENC_CORE_DevRes_t *_MI_VENC_DEBUG_GetDevRes(MI_U32 u32DevId)
{
    return (*g_ppstVencModuleParam)->pstVencModuleRes->pastDevRes[u32DevId];
}

static __always_inline MI_VENC_CORE_ChnRes_t *_MI_VENC_DEBUG_LockChn(MI_VENC_CORE_DevRes_t *pstDevRes, MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = _MI_VENC_DEBUG_GetDevRes(u32DevId)->pastChnRes[u32ChnId];

    if (pstChnRes == NULL || !pstChnRes->bCreate || pstChnRes->pstDevRes == NULL)
    {
        return NULL;
    }
    if (!g_stDbgFsGlobal.s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
    {
        return NULL;
    }
    CamOsTsemDown(&pstChnRes->semLock);
    return pstChnRes;
}

static __always_inline void _MI_VENC_DEBUG_UnlockChn(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsTsemUp(&pstChnRes->semLock);
}

static __always_inline MI_VENC_DEBUG_DbgFsChnInfo_t *_MI_VENC_DEBUG_GetChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    return (*g_ppstVencModuleParam)->pstDbgFsChnInfo[u32DevId][u32ChnId];
}

static __always_inline VENC_DBG_RcGroup_e _MI_VENC_DEBUG_GetRcGroup(MI_VENC_RcMode_e eRcMode)
{
    switch (eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
            return E_VENC_DBG_RC_FIXQP;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
            return E_VENC_DBG_RC_CBR;
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
            return E_VENC_DBG_RC_VBR;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            return E_VENC_DBG_RC_JPEG_FIXQP;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            return E_VENC_DBG_RC_JPEG_CBR;
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
            return E_VENC_DBG_RC_AVBR;
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            return E_VENC_DBG_RC_JPEG_VBR;
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_UBR:
            return E_VENC_DBG_RC_UBR;
        case E_MI_VENC_RC_MODE_CVBR:
            return E_VENC_DBG_RC_CVBR;
        default:
            return E_VENC_DBG_RC_NONE;
    }
}

static void _MI_VENC_DEBUG_MultiRingDebugRegOutput(void *pData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(0);
    CamOsTimespec_t stTime;
    MI_U64 u64Ms;
    MI_U16 u16Line;
    MI_U16 u16FrameIdx;
    MI_U16 u16Ring66;
    MI_U16 u16Ring67;
    MI_U16 u16Ring68;
    MI_U16 u16Ring69;
    MI_U16 u16Ring70;
    MI_U16 u16Ring71;
    MI_U32 u32REntry;
    MI_U32 u32WEntry;
    MI_U32 u32YSafety;
    MI_U32 u32CSafety;
    MI_U32 u32YEnda;
    MI_U32 u32YBufSize;
    MI_U32 u32CEnda;
    MI_U32 u32CBufSize;
    MI_U32 u32WdmaY;
    MI_U32 u32RdmaY;
    MI_U32 u32WdmaC;
    MI_U32 u32RdmaC;

    if (pstDevRes == NULL || !pstDevRes->bInit)
    {
        DBG_WRN(1365, "ven dev isn't create \n");
        return;
    }
    u16Line = VENC_DBG_REG16(BANK_SCL_LINE, 0x20);
    u16FrameIdx = VENC_DBG_REG16(BANK_SCL_STATUS, 0x3D);
    u16Ring66 = VENC_DBG_REG16(BANK_SCL_RING, 0x66);
    u16Ring67 = VENC_DBG_REG16(BANK_SCL_RING, 0x67);
    u16Ring68 = VENC_DBG_REG16(BANK_SCL_RING, 0x68);
    u16Ring69 = VENC_DBG_REG16(BANK_SCL_RING, 0x69);
    u16Ring70 = VENC_DBG_REG16(BANK_SCL_RING, 0x70);
    u16Ring71 = VENC_DBG_REG16(BANK_SCL_RING, 0x71);
    u32REntry = VENC_DBG_REG32(BANK_VEN_RING, 0x40);
    u32WEntry = VENC_DBG_REG32(BANK_VEN_RING, 0x40);
    u32YSafety = VENC_DBG_REG32(BANK_VEN_RING, 0x38);
    u32CSafety = VENC_DBG_REG32(BANK_VEN_RING, 0x3C);
    u32YEnda = VENC_DBG_REG32(BANK_VEN_PAYLOAD, 8);
    u32YBufSize = VENC_DBG_REG32(BANK_VEN_PAYLOAD, 0x10);
    u32CEnda = VENC_DBG_REG32(BANK_VEN_PAYLOAD, 0x28);
    u32CBufSize = VENC_DBG_REG32(BANK_VEN_PAYLOAD, 0x30);
    u32WdmaY = VENC_DBG_REG32(BANK_VEN_DMA_ADDR, 0x10);
    u32RdmaY = VENC_DBG_REG32(BANK_VEN_DMA_ADDR, 0x18);
    u32WdmaC = VENC_DBG_REG32(BANK_VEN_DMA_ADDR, 0x20);
    u32RdmaC = VENC_DBG_REG32(BANK_VEN_DMA_ADDR, 0x28);
    CamOsGetMonotonicTime(&stTime);
    u64Ms = stTime.nNanoSec / 1000000;

#define RING_OUT(fmt, val) CamOsPrintf(KERN_DEBUG "[%llu.%llu]" fmt "\n", stTime.nSec, u64Ms, val)
    RING_OUT("scl line(0x1215:0x20) %d", u16Line);
    RING_OUT("scl frameidx(0x1213:0x3d) %d", u16FrameIdx);
    RING_OUT("scl 0x122f 66  0x%x", u16Ring66);
    RING_OUT("scl 0x122f 67  0x%x", u16Ring67);
    RING_OUT("scl 0x122f 68  0x%x", u16Ring68);
    RING_OUT("scl 0x122f 69  0x%x", u16Ring69);
    RING_OUT("scl 0x122f 70  0x%x", u16Ring70);
    RING_OUT("scl 0x122f 71  0x%x", u16Ring71);
    RING_OUT("r_entryidx 0x%x", (u32REntry >> 4) & 0x3);
    RING_OUT("w_entryidx 0x%x", (u32WEntry >> 6) & 0x3);
    RING_OUT("ypayload safety 0x%x", u32YSafety & 0xFFF);
    RING_OUT("cpayload safety 0x%x", u32CSafety & 0xFFF);
    RING_OUT("reg_payload_yenda_used 0x%x", u32YEnda);
    RING_OUT("reg_payload_ybufsize_used 0x%x", u32YBufSize);
    RING_OUT("reg_payload_cenda_used 0x%x", u32CEnda);
    RING_OUT("reg_payload_cbufsize_used 0x%x", u32CBufSize);
    RING_OUT("wdma_curr_yaddr 0x%x", u32WdmaY);
    RING_OUT("rdma_curr_yaddr 0x%x", u32RdmaY);
    RING_OUT("wdma_curr_caddr 0x%x", u32WdmaC);
    RING_OUT("rdma_curr_caddr 0x%x", u32RdmaC);
#undef RING_OUT
}

static const char *_MI_VENC_IMPL_ActionName(void)
{
    return "GetStream";
}

static const char *_MI_VENC_IMPL_GetFlowNameById(MI_VENC_DEBUG_FlowId_e eFlowId)
{
    if (eFlowId >= ARRAY_SIZE(g_astFlowInfo))
    {
        DBG_ERR(136, "invalid flow id:%d\n", eFlowId);
        MI_SYS_Proc_BugOn(137);
        return NULL;
    }
    return g_astFlowInfo[eFlowId].szName;
}

static MI_S32 _MI_VENC_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_U32 u32MinDevId = u8DevId;
    MI_U32 u32MaxDevId = u8DevId;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL bUsed[MI_VENC_DEBUG_DEV_NUM];
    MI_U32 u32ChnNum;
    MI_U32 i;

    for (i = 0; i < MI_VENC_DEBUG_DEV_NUM; i++)
    {
        bUsed[i] = FALSE;
        if (!g_stDbgFsGlobal.s32ShowAllDev)
        {
            continue;
        }
        pstDevRes = _MI_VENC_DEBUG_GetDevRes(i);
        if (!pstDevRes)
        {
            continue;
        }
        for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
        {
            pstChnRes = pstDevRes->pastChnRes[u32ChnNum];
            if (pstChnRes && pstChnRes->bCreate && pstChnRes->pstDevRes)
            {
                bUsed[i] = TRUE;
            }
        }
    }
    if (g_stDbgFsGlobal.s32ShowAllDev)
    {
        handle.OnPrintOut(handle, "\n------------------------------ All VENC Dev info ------------------------------");
        u32MinDevId = 0;
        u32MaxDevId = MI_VENC_DEBUG_DEV_NUM - 1;
    }

    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d Dev info -------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%7s%12s%15s%15s%16s%15s%12s%15s%21s%12s\n", "DevId", "IsrTotalCnt", "IsrFrmDoneCnt", "IsrBufFullCnt", "IsrSliceDoneCnt",
                      "IsrRingFullCnt", "IsrReEncCnt", "IsrTimeoutCnt", "IsrDuringJpeResetCnt", "IsrOtherCnt");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i] || !(pstDevRes = _MI_VENC_DEBUG_GetDevRes(i)))
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d", pstDevRes->u32DevId);
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32IsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32FrmDoneIsrCnt);
        handle.OnPrintOut(handle, "%9d", pstDevRes->u32BufFullIsrCnt);
        handle.OnPrintOut(handle, "%16d", pstDevRes->u32SliceDoneIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32RingFullIsrCnt);
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32ReEncIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32HwTimeoutIsrCnt);
        handle.OnPrintOut(handle, "%21d", pstDevRes->u32DuringJpeResetIsrCnt);
        handle.OnPrintOut(handle, "%12d\n", pstDevRes->u32OtherIsrCnt);
    }

    handle.OnPrintOut(handle, "%7s%12s%18s%13s\n", "DevId", "MaxTaskCnt", "WorkingTaskCnt", "MaxChnNum");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i] || !(pstDevRes = _MI_VENC_DEBUG_GetDevRes(i)))
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%12d%18d%13u\n", pstDevRes->u32DevId, pstDevRes->u8MaxTaskCnt, CamOsAtomicRead(&pstDevRes->stAtomTaskCnt),
                          pstDevRes->u32MaxChnNum);
    }

    handle.OnPrintOut(handle, "%7s%13s%17s%12s%13s%14s%11s%10s%6s%6s%13s\n", "DevId", "SupportRing", "SupportRealtime", "CmdqHandle", "CmdqBufSize",
                      "CmdqResetCnt", "ResetTime", "ResetCnt", "MaxW", "MaxH", "StopEnqueue");
    for (i = u32MinDevId; i <= u32MaxDevId; i++)
    {
        if (!bUsed[i] || !(pstDevRes = _MI_VENC_DEBUG_GetDevRes(i)))
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%13d%17d%12p%13x%14d%11d%5d,%4d%6d%6d%13d\n", pstDevRes->u32DevId, pstDevRes->stExtraCaps.bInputRingSupport,
                          pstDevRes->stExtraCaps.bInputRealtimeSupport, pstDevRes->pstCmdq, pstDevRes->u32CmdqBufSize, pstDevRes->u32CmdqResetCount,
                          pstDevRes->u32LastResetTime, pstDevRes->u32SmallResetCount, pstDevRes->u32BigResetCount, pstDevRes->u32DevMaxWidth,
                          pstDevRes->u32DevMaxHeight, pstDevRes->bStopEnqueue);
    }
    return MI_SUCCESS;
}

static __always_inline void _MI_VENC_DEBUG_DumpRc(MI_SYS_DEBUG_HANDLE_t handle, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U32 u32ChnNum, MI_BOOL bPrintHeader)
{
    MI_VENC_RcAttr_t *pstRcAttr = &pstChnRes->stChnAttr.stRcAttr;
    MI_VENC_RcParam_t stRcParam;
    MI_S32 s32Ret;
    MI_U32 u32Gop;
    MI_U32 u32IQp;
    MI_U32 u32PQp;
    MI_U32 u32BitRate;
    MI_VENC_UbrMode_e eUbrMode;
    MI_U8 u8FrameQp;
    MI_BOOL bDropCurrentFrame;
    MI_U32 u32MaxQp;
    MI_U32 u32MinQp;
    MI_U32 u32TargetBits;
    MI_BOOL bForceSkip;
    MI_U32 u32LongTermMinBitRate;
    MI_U32 u32ShortTermStatsTime;
    MI_U32 u32LongTermStatsTime;
    MI_U32 u32LongTermMaxBitRate;
    MI_U32 u32Qfactor;

    switch (pstRcAttr->eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            break;
        default:
            s32Ret = (*g_ppstVencModuleParam)->pstVencProcfsOps->mi_venc_impl_GetParamRcAdvance(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                                                                                pstRcAttr->eRcMode, &stRcParam);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(563, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            break;
    }

    switch (pstRcAttr->eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
            u32Gop = pstRcAttr->stAttrFixQp.u32Gop;
            u32IQp = pstRcAttr->stAttrFixQp.u32IQp;
            u32PQp = pstRcAttr->stAttrFixQp.u32PQp;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%5s%6s%6s\n", "ChnId", "RateCtl", "GOP", "QP.I", "QP.P");
            }
            handle.OnPrintOut(handle, "%5d%8s%5d%6d%6d\n", u32ChnNum, "FixQP", u32Gop, u32IQp, u32PQp);
            break;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_CBR:
            u32Gop = pstRcAttr->stAttrCbr.u32Gop;
            u32BitRate = pstRcAttr->stAttrCbr.u32BitRate;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%10s%10s%10s\n", "ChnId", "RateCtl", "GOP", "Bitrate", "IPQPDelta", "MaxQp", "MinQp",
                                  "MaxIQp", "MinIQp", "MaxISize", "MaxPSize", "MaxIPProp");
            }
            handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%10d%10d%10d\n", u32ChnNum, "CBR", u32Gop, u32BitRate / 1000,
                              stRcParam.stParamCbr.s32IPQPDelta, stRcParam.stParamCbr.u32MaxQp, stRcParam.stParamCbr.u32MinQp,
                              stRcParam.stParamCbr.u32MaxIQp, stRcParam.stParamCbr.u32MinIQp, stRcParam.stParamCbr.u32MaxISize,
                              stRcParam.stParamCbr.u32MaxPSize, stRcParam.stParamCbr.u32MaxIPProp);
            break;
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_VBR:
            u32Gop = pstRcAttr->stAttrVbr.u32Gop;
            u32BitRate = pstRcAttr->stAttrVbr.u32MaxBitRate;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%10s%10s%10s%11s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate", "IPQPDelta", "MaxPQp",
                                  "MinPQp", "MaxIQp", "MinIQp", "MaxISize", "MaxPSize", "MaxIPProp", "ChangePos");
            }
            handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%10d%10d%10d%11d\n", u32ChnNum, "VBR", u32Gop, u32BitRate / 1000,
                              stRcParam.stParamVBR.s32IPQPDelta, stRcParam.stParamVBR.u32MaxQp, stRcParam.stParamVBR.u32MinQp,
                              stRcParam.stParamVBR.u32MaxIQp, stRcParam.stParamVBR.u32MinIQp, stRcParam.stParamVBR.u32MaxISize,
                              stRcParam.stParamVBR.u32MaxPSize, stRcParam.stParamVBR.u32MaxIPProp, stRcParam.stParamVBR.s32ChangePos);
            break;
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_AVBR:
            u32Gop = pstRcAttr->stAttrAvbr.u32Gop;
            u32BitRate = pstRcAttr->stAttrAvbr.u32MaxBitRate;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%10s%12s%12s%9s%9s%10s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate", "IPQPDelta",
                                  "MaxPQp", "MinPQp", "MaxIQp", "MinIQp", "ChangePos", "MinStPct", "MaxStillQp", "MotionSens", "MaxISize", "MaxPSize",
                                  "MaxIPProp");
            }
            handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%11d%10d%12d%12d%9d%9d%10d\n", u32ChnNum, "AVBR", u32Gop, u32BitRate / 1000,
                              stRcParam.stParamAvbr.s32IPQPDelta, stRcParam.stParamAvbr.u32MaxQp, stRcParam.stParamAvbr.u32MinQp,
                              stRcParam.stParamAvbr.u32MaxIQp, stRcParam.stParamAvbr.u32MinIQp, stRcParam.stParamAvbr.s32ChangePos,
                              stRcParam.stParamAvbr.u32MinStillPercent, stRcParam.stParamAvbr.u32MaxStillQp, stRcParam.stParamAvbr.u32MotionSensitivity,
                              stRcParam.stParamAvbr.u32MaxISize, stRcParam.stParamAvbr.u32MaxPSize, stRcParam.stParamAvbr.u32MaxIPProp);
            break;
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_UBR:
            u32Gop = pstRcAttr->stAttrUbr.u32Gop;
            u32BitRate = pstRcAttr->stAttrUbr.u32MaxBitRate;
            eUbrMode = pstRcAttr->stAttrUbr.eUbrMode;
            u8FrameQp = pstChnRes->stUserEncParam.u8FrameQp;
            bDropCurrentFrame = pstChnRes->stUserEncParam.bDropCurrentFrame;
            u32MaxQp = pstRcAttr->stAttrUbr.u32MaxQp;
            u32MinQp = pstRcAttr->stAttrUbr.u32MinQp;
            u32TargetBits = pstChnRes->stUserEncParam.u32PicTargetBits;
            bForceSkip = pstChnRes->stUserEncParam.bForceSkip;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%5s%11s%7s%7s%9s%9s%12s%19s%12s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate", "MaxQp", "MinQp", "UbrMode",
                                  "FrameQp", "TargetBits", "bDropCurrentFrame", "bForceSkip");
            }
            handle.OnPrintOut(handle, "%5d%8s%5d%10dK%7d%7d%9d%9d%12d%19d%12d\n", u32ChnNum, "UBR", u32Gop, u32BitRate / 1000, u32MaxQp, u32MinQp, eUbrMode,
                              u8FrameQp, u32TargetBits, bDropCurrentFrame, bForceSkip);
            break;
        case E_MI_VENC_RC_MODE_CVBR:
            u32Gop = pstRcAttr->stAttrCvbr.u32Gop;
            u32BitRate = pstRcAttr->stAttrCvbr.u32MaxBitRate;
            u32LongTermMinBitRate = pstRcAttr->stAttrCvbr.u32LongTermMinBitRate;
            u32ShortTermStatsTime = pstRcAttr->stAttrCvbr.u32ShortTermStatsTime;
            u32LongTermStatsTime = pstRcAttr->stAttrCvbr.u32LongTermStatsTime;
            u32LongTermMaxBitRate = pstRcAttr->stAttrCvbr.u32LongTermMaxBitRate;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%10s%12s%12s%9s%9s%10s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate", "IPQPDelta",
                                  "MaxPQp", "MinPQp", "MaxIQp", "MinIQp", "STTime", "LTTime", "LTMaxBitrate", "LTMinBitrate", "MaxISize", "MaxPSize",
                                  "MaxIPProp");
            }
            handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%11d%10d%12d%12d%9d%9d%10d\n", u32ChnNum, "CVBR", u32Gop, u32BitRate / 1000,
                              stRcParam.stParamCvbr.s32IPQPDelta, stRcParam.stParamCvbr.u32MaxQp, stRcParam.stParamCvbr.u32MinQp,
                              stRcParam.stParamCvbr.u32MaxIQp, stRcParam.stParamCvbr.u32MinIQp, u32ShortTermStatsTime, u32LongTermStatsTime,
                              u32LongTermMaxBitRate, u32LongTermMinBitRate, stRcParam.stParamCvbr.u32MaxISize, stRcParam.stParamCvbr.u32MaxPSize,
                              stRcParam.stParamCvbr.u32MaxIPProp);
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            u32Qfactor = pstChnRes->stJpeUserParams.stJpeRcParams.u8QFactor;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%9s\n", "ChnId", "RateCtl", "Qfactor");
            }
            handle.OnPrintOut(handle, "%5d%8s%9d\n", u32ChnNum, "FixQP", u32Qfactor);
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            u32BitRate = pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%9s%12s%12s\n", "ChnId", "RateCtl", "Bitrate", "MaxQfactor", "MinQfactor");
            }
            handle.OnPrintOut(handle, "%5d%8s%8dK%12d%12d\n", u32ChnNum, "CBR", u32BitRate / 1000, stRcParam.stParamMjpegCbr.u32MaxQfactor,
                              stRcParam.stParamMjpegCbr.u32MinQfactor);
            break;
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            u32BitRate = pstChnRes->stJpeUserParams.stJpeRcParams.u32BitRate;
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%8s%9s%12s%12s%11s\n", "ChnId", "RateCtl", "Bitrate", "MaxQfactor", "MinQfactor", "ChangePos");
            }
            handle.OnPrintOut(handle, "%5d%8s%8dK%12d%12d%11d\n", u32ChnNum, "VBR", u32BitRate / 1000, stRcParam.stParamMjpegVbr.u32MaxQfactor,
                              stRcParam.stParamMjpegVbr.u32MinQfactor, stRcParam.stParamMjpegVbr.s32ChangePos);
            break;
        default:
            break;
    }
}

static MI_S32 _MI_VENC_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_U32 u32Profile;
    MI_U32 u32SrcFrmRateNum;
    MI_U32 u32SrcFrmRateDen;
    MI_U32 u32EncWidth;
    MI_U32 u32EncHeight;
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_RoiCfg_t *pstRoi;
    MI_VENC_DEBUG_FlowId_e eFlowId;
    MI_BOOL bPrintHeader;
    const char *szType;
    MI_U32 u32ChnNum;
    MI_U32 u32RoiNum;
    MI_U32 u32Grp;

    if (!pstDevRes)
    {
        DBG_ERR(283, "dev%u is not created.\n", u8DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d CHN info -------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%5s%7s%7s%15s%16s%13s%15s%17s\n", "ChnId", "DevId", "Start", "IsrBufFullCnt", "IsrSliceDoneCnt", "IsrReEncCnt",
                      "UseReceiveCnt", "ReceiveFrameCnt");
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%7d%7d%15d%16d%13d%15d%17d\n", u32ChnNum, pstChnRes->pstDevRes->u32DevId, pstChnRes->bStart,
                          pstChnRes->u32BufFullIsrCnt, pstChnRes->u32SliceDoneIsrCnt, pstChnRes->u32ReEncIsrCnt, pstChnRes->bUseReceiveFrameCnt,
                          pstChnRes->u32ReceiveFrameCnt);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    handle.OnPrintOut(handle, "%5s%8s%6s%9s%13s%8s%9s%9s%9s%9s%8s%8s", "ChnId", "EnPred", "Base", "Enhance", "MaxStreamCnt", "Fps1s", "Fps10s", "Kbps1s",
                      "Kbps10s", "KbpsGop", "lastQp", "Except");
    handle.OnPrintOut(handle, "\n");
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%8d%6d%9d%13d%5d.%02d%6d.%02d%9d%9d%9d%8u%8x", u32ChnNum, pstChnRes->stRefParam.bEnablePred,
                          pstChnRes->stRefParam.u32Base, pstChnRes->stRefParam.u32Enhance, pstChnRes->u32MaxStrmCnt, pstChnRes->stStat1s.u16Fps,
                          pstChnRes->stStat1s.u16FpsFrac, pstChnRes->stStat10s.u16Fps, pstChnRes->stStat10s.u16FpsFrac, pstChnRes->stStat1s.u32Kbps,
                          pstChnRes->stStat10s.u32Kbps, pstChnRes->stStatGop.u32Kbps, pstChnRes->u8LastQp, pstChnRes->u32ExceptionFlag);
        handle.OnPrintOut(handle, "\n");
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    handle.OnPrintOut(handle, "%5s%7s%9s%11s%12s%11s%5s%5s%7s%7s%9s%10s\n", "ChnId", "CODEC", "Profile", "Width-User", "Height-User", "SrcFrmRate", "MaxW",
                      "MaxH", "QpMap", "AbsQp", "ModeMap", "DeBreath");
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        u32Profile = 0;
        u32SrcFrmRateNum = 0;
        u32SrcFrmRateDen = 0;
        if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable)
        {
            u32EncWidth = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width;
            u32EncHeight = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height;
        }
        else
        {
            u32EncWidth = pstChnRes->stUserDynamicParam.u32SourceW;
            u32EncHeight = pstChnRes->stUserDynamicParam.u32SourceH;
        }
        switch (pstChnRes->stChnAttr.stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                szType = "H264";
                u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
                u32SrcFrmRateNum = pstChnRes->stVencRcParam.u32SrcFrmRateNum;
                u32SrcFrmRateDen = pstChnRes->stVencRcParam.u32SrcFrmRateDen;
                break;
            case E_MI_VENC_MODTYPE_H265E:
                szType = "H265";
                u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32Profile;
                u32SrcFrmRateNum = pstChnRes->stVencRcParam.u32SrcFrmRateNum;
                u32SrcFrmRateDen = pstChnRes->stVencRcParam.u32SrcFrmRateDen;
                break;
            case E_MI_VENC_MODTYPE_JPEGE:
                szType = "JPEG";
                u32SrcFrmRateNum = pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum;
                u32SrcFrmRateDen = pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen;
                break;
            default:
                szType = "????";
                break;
        }
        handle.OnPrintOut(handle, "%5d%7s%9d%11d%12d%5d/%-5d%5d%5d%7d%7d%9d%5d/%1d/%-2d\n", u32ChnNum, szType, u32Profile, u32EncWidth, u32EncHeight,
                          u32SrcFrmRateNum, u32SrcFrmRateDen, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH, pstChnRes->stAdvCustRcAttr.bEnableQPMap,
                          pstChnRes->stAdvCustRcAttr.bAbsQP, pstChnRes->stAdvCustRcAttr.bEnableModeMap,
                          pstChnRes->stVencDeflicker.bEnable, pstChnRes->stVencDeflicker.u8Strength0, pstChnRes->stVencDeflicker.u8Strength1);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    for (u32Grp = 0; u32Grp < E_VENC_DBG_RC_MAX; u32Grp++)
    {
        bPrintHeader = TRUE;
        for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
        {
            pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
            if (!pstChnRes)
            {
                continue;
            }
            if (_MI_VENC_DEBUG_GetRcGroup(pstChnRes->stChnAttr.stRcAttr.eRcMode) == u32Grp)
            {
                _MI_VENC_DEBUG_DumpRc(handle, pstChnRes, u32ChnNum, bPrintHeader);
                bPrintHeader = FALSE;
            }
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    bPrintHeader = TRUE;
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        if (bPrintHeader)
        {
            handle.OnPrintOut(handle, "%5s%14s%15s%15s\n", "ChnId", "SuperFrmMode", "SuperIBitsThr", "SuperPBitsThr");
            bPrintHeader = FALSE;
        }
        handle.OnPrintOut(handle, "%5d%14d%15d%15d\n", u32ChnNum, pstChnRes->stSuperFrame.eSuperFrmMode, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
                          pstChnRes->stSuperFrame.u32SuperPFrmBitsThr);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    bPrintHeader = TRUE;
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        for (u32RoiNum = 0; u32RoiNum < ARRAY_SIZE(pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg); u32RoiNum++)
        {
            pstRoi = &pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[u32RoiNum];
            if (pstRoi->bEnable != TRUE || !pstRoi->stRect.u32Width)
            {
                continue;
            }
            if (bPrintHeader)
            {
                handle.OnPrintOut(handle, "%5s%10s%10s%10s%10s%10s\n", "ChnId", "RoiIdx", "RoiX", "RoiY", "RoiW", "RoiH");
                bPrintHeader = FALSE;
            }
            handle.OnPrintOut(handle, "%5d%10d%10d%10d%10d%10d\n", u32ChnNum, u32RoiNum, pstRoi->stRect.u32Left, pstRoi->stRect.u32Top,
                              pstRoi->stRect.u32Width, pstRoi->stRect.u32Height);
        }
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnNum)->bEnableFlowStat)
        {
            handle.OnPrintOut(handle, "----------------------------chn%u pipeline delay in us----------------------------\n", u32ChnNum);
            handle.OnPrintOut(handle, "%20s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
            szType = _MI_VENC_IMPL_ActionName();
            pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnNum);
            handle.OnPrintOut(handle, "%20s%15lld%15lld%15lld%15lld\n", szType, pstChnInfo->astContentPipeDelayInUS[0].u64MinTimeInUS,
                              pstChnInfo->astContentPipeDelayInUS[0].u64MaxTimeInUS, pstChnInfo->astContentPipeDelayInUS[0].u64AvgTimeInUS,
                              pstChnInfo->astContentPipeDelayInUS[0].u64DiffTimeInUS);
        }
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnNum)->bEnableFlowStat)
        {
            handle.OnPrintOut(handle, "------------------chn%d flow stat time interval in us---------------------\n", pstChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%50s%13s%13s%13s%13s%13s\n", "Flow", "Min", "Max", "Avg", "Cur", "StatCnt");
            for (eFlowId = E_MI_VENC_FLOW_ID_START; eFlowId < E_MI_VENC_FLOW_ID_MAX; eFlowId++)
            {
                szType = _MI_VENC_IMPL_GetFlowNameById(eFlowId);
                pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnNum);
                handle.OnPrintOut(handle, "%50s%13lld%13lld%13lld%13lld%13lld\n", szType, pstChnInfo->astFlowStatTimeIntvl[eFlowId].u64MinTimeInUS,
                                  pstChnInfo->astFlowStatTimeIntvl[eFlowId].u64MaxTimeInUS, pstChnInfo->astFlowStatTimeIntvl[eFlowId].u64AvgTimeInUS,
                                  pstChnInfo->astFlowStatTimeIntvl[eFlowId].u64DiffTimeInUS, pstChnInfo->astFlowStatTimeIntvl[eFlowId].u64StatCnt);
            }
        }
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }
    return MI_SUCCESS;
}

static __always_inline const char *_MI_VENC_DEBUG_GetPixelName(MI_SYS_PixelFormat_e ePixel)
{
    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            return "YUYV";
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            return "YVYU";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return "NV12";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            return "NV21";
        default:
            return "unknow";
    }
}

static MI_S32 _MI_VENC_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 i;

    if (pstDevRes == NULL)
    {
        DBG_ERR(970, "dev%u is not created.\n", u8DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "\n----------------------------- InputPort of dev:%2d -----------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%5s%7s%7s%8s%7s%7s%7s%10s%10s%11s%8s%10s%10s%10s\n", "ChnId", "FrmIdx", "Width", "Height", "BufW", "BufH",
                      "Stride", "ContentW", "ContentH", "RingHeight", "Format", "YBufSize", "BufSize", "Gradient");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes == NULL)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%7d%7d%8d%7d%7d%7d%10d%10d%11d%8s%10d%10d%10d\n", i, pstChnRes->stInputBufInfo.u16FrameIdx,
                          pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH, pstChnRes->stInputBufInfo.u16Width,
                          pstChnRes->stInputBufInfo.u16Height, pstChnRes->stInputBufInfo.u32Stride[0],
                          pstChnRes->stInputBufInfo.stContentCropWindow.u16Width,
                          pstChnRes->stInputBufInfo.stContentCropWindow.u16Height, pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight,
                          _MI_VENC_DEBUG_GetPixelName(pstChnRes->eInputFormat), pstChnRes->stInputBufInfo.u32YBufSize,
                          pstChnRes->stInputBufInfo.u32BufSize, pstChnRes->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    handle.OnPrintOut(handle, "%5s%9s%7s%9s%8s%9s%8s%9s%10s%8s%8s%12s%13s%10s%9s%12s\n", "ChnId", "FrameCnt", "YuvCnt", "TotalCnt",
                      "DropCnt", "UserDrop", "DrvDrop", "TaskDrop", "OflowDrop", "BufDrop", "FrcDrop", "FrcDropNoEs", "FrcDropNoYuv",
                      "DebugDrop", "BlockCnt", "Drop/ReWPos");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes == NULL)
        {
            continue;
        }
        if (pstChnRes->stChnAttr.stVeAttr.eType > E_MI_VENC_MODTYPE_AV1)
        {
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        handle.OnPrintOut(handle, "%5d%9d%7d%9d%8u%9u%8u%9u%10u%8u%8u%12u%13u%10u%9u%5u/%3u\n", i, pstChnRes->u32InFrameCnt,
                          pstChnRes->u32InYuvCnt, pstChnRes->u32InTotalCnt, pstChnRes->u32InDropCnt, pstChnRes->u32DropForUserFlow,
                          pstChnRes->u32DropForDrvFlow, pstChnRes->u32DropForTaskInfo, pstChnRes->u32DropForOflow,
                          pstChnRes->u32DropForBufFull, pstChnRes->u32DropForFrc, pstChnRes->u32DropForNoYuv, pstChnRes->u32DropForNoEs,
                          pstChnRes->u32DropForDebug, pstChnRes->u32InBlockCnt, pstChnRes->u8ProcDropInputPos,
                          pstChnRes->u8ProcRewindPos);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);
    MI_SYS_RingPool_Record_t stTotalSpace;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32 u32ChnNum;
    MI_BOOL bByFrame;

    if (!pstDevRes)
    {
        DBG_ERR(1085, "dev%u is not created.\n", u8DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "\n---------------------------- OutputPort of dev:%2d -----------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%5s%8s%9s%15s%15s%15s%15s%19s\n", "ChnId", "Port0En", "QueryCnt", "GetStreamCnt", "RlsStreamCnt", "PollReadyCnt",
                      "PollFailCnt", "InternalRlsCnt");
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%8d%9d%15d%15d%15d%15d%19d\n", u32ChnNum, pstChnRes->bOutPortEn, pstChnRes->u32QueryCnt, pstChnRes->u32GetStreamCnt,
                          pstChnRes->u32RlsStreamCnt, pstChnRes->u32PollReadyCnt, pstChnRes->u32PollFailCnt, pstChnRes->u32InternalRlsCnt);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    handle.OnPrintOut(handle, "%5s%9s%13s%10s%10s%8s%10s%9s%9s%10s%11s%10s%15s\n", "ChnId", "BufSize", "MinAllocSize", "bByFrame", "FrameCnt", "YuvCnt",
                      "TotalCnt", "DropCnt", "DropPos", "ReEncCnt", "UnreadCnt", "TotalCnt", "UsrLockedCnt");
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_DEBUG_CHN_NUM; u32ChnNum++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, u32ChnNum);
        if (!pstChnRes)
        {
            continue;
        }
        bByFrame = pstChnRes->stCtx.bByFrame;
        CamOsMemset(&stTotalSpace, 0, sizeof(stTotalSpace));
        if (pstChnRes->hRingPoolHandle)
        {
            g_mi_sys_internal_apis.mi_sys_RingPool_GetRingPoolTotalSpace(pstChnRes->hRingPoolHandle, &stTotalSpace);
            g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, 0, &pstChnRes->u32RingBufUnreadCount);
            g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, 0, &pstChnRes->u32RingBufTotalCount);
        }
        handle.OnPrintOut(handle, "%5d%9d%13d%10d%10d%8d%10d%9d%9d%10d%11d%10d%15d\n", u32ChnNum, stTotalSpace.u32Length, pstChnRes->u32MinAllocSize, bByFrame,
                          pstChnRes->u32OutFrameCnt, pstChnRes->u32OutYuvCnt, pstChnRes->u32OutTotalCnt, pstChnRes->u32OutDropCnt,
                          pstChnRes->u8ProcDropOutputPos, pstChnRes->u32ReEncCnt, pstChnRes->u32RingBufUnreadCount, pstChnRes->u32RingBufTotalCount,
                          CamOsAtomicRead(&pstChnRes->StreamRefCnt));
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_VENC_DEBUG_IsHelp(MI_U8 *szArg1)
{
    if (szArg1 == NULL)
    {
        return FALSE;
    }
    return CamOsStrncmp("-h", (char *)szArg1, 3) == 0 || CamOsStrncmp("help", (char *)szArg1, 5) == 0;
}

static __always_inline MI_VENC_DEBUG_DbgFsDevInfo_t *_MI_VENC_DEBUG_GetDevInfo(MI_U32 u32DevId)
{
    return (*g_ppstVencModuleParam)->pstDbgFsDevInfo[u32DevId];
}

static __always_inline MI_VENC_DEBUG_ProcfsOps_t *_MI_VENC_DEBUG_GetOps(void)
{
    return (*g_ppstVencModuleParam)->pstVencProcfsOps;
}

static __always_inline MI_BOOL _MI_VENC_DEBUG_NeedHelp(MI_VENC_DEBUG_DbgFsCmd_t *pstCmd, MI_U8 u8OptArgc, MI_U8 argc, MI_U8 **argv)
{
    MI_U8 u8MaxArgc = pstCmd != NULL ? pstCmd->u8MaxArgc : 1;

    if (argc != u8MaxArgc && argc != u8MaxArgc - u8OptArgc)
    {
        return TRUE;
    }
    return argc > 1 && _MI_VENC_DEBUG_IsHelp(argv[1]);
}

static __always_inline MI_S32 _MI_VENC_DEBUG_ParseChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 *szArg, MI_BOOL bPrintDev, MI_U32 *pu32ChnId,
                                      MI_VENC_CORE_ChnRes_t **ppstChnRes)
{
    CamOsSscanf((char *)szArg, "%d", pu32ChnId);
    if (*pu32ChnId >= MI_VENC_DEBUG_CHN_NUM)
    {
        if (bPrintDev)
        {
            handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d error\n", u8DevId, *pu32ChnId);
        }
        else
        {
            handle.OnPrintOut(handle, "[ERROR] chn:%d error\n", *pu32ChnId);
        }
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    *ppstChnRes = _MI_VENC_DEBUG_GetDevRes(u8DevId)->pastChnRes[*pu32ChnId];
    if (*ppstChnRes == NULL || !(*ppstChnRes)->bCreate)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d not created error\n", u8DevId, *pu32ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpIn, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\ndump input buffer\n"
                                  "param:dump_in $channel_num $frame_num $dump_path\n"
                                  "For example:\n"
                                  "echo dump_in 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsSscanf((char *)argv[2], "%d", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpIn);
    if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpIn > 0)
    {
        CamOsPrintf("[%s %d]dump chn%d %d input frames\n", __FUNCTION__, 1281, u32ChnId, _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpIn);
    }
    CamOsMemset(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpInPath, 0, VENC_DBG_PATH_LEN);
    CamOsSnprintf(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpInPath, VENC_DBG_PATH_LEN, "%s", argv[3]);
    CamOsPrintf("[%s %d]dump dev%d chn%d output path[%s]\n", __FUNCTION__, 1286, u8DevId, u32ChnId,
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpInPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpInBig, 1, argc, argv))
    {
        handle.OnPrintOut(handle, "\nparam:dump_in_big $channel_num $frame_num $dump_path [$enc_size_threshold]\n"
                                  "For example:\n"
                                  "echo dump_in_big 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "or echo dump_in_big 0 10 /mnt 100000 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    if (argc > 1)
    {
        s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    if (argc > 2)
    {
        CamOsSscanf((char *)argv[2], "%d", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpBigIn);
        if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpBigIn > 0)
        {
            CamOsPrintf("[%s %d]dump chn%d %d big input frames\n", __FUNCTION__, 1597, u32ChnId,
                        _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpBigIn);
        }
    }
    if (argc > 3)
    {
        CamOsMemset(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpBigInPath, 0, VENC_DBG_PATH_LEN);
        CamOsSnprintf(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpBigInPath, VENC_DBG_PATH_LEN, "%s", argv[3]);
        CamOsPrintf("[%s %d]dump chn%d output path:%s\n", __FUNCTION__, 1605, u32ChnId,
                    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpBigInPath);
    }
    if (argc > 4)
    {
        CamOsSscanf((char *)argv[4], "%d", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->u32DumpBigInEncSize);
        CamOsPrintf("[%s %d]dump chn%d big input enc size:%d\n", __FUNCTION__, 1611, u32ChnId,
                    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->u32DumpBigInEncSize);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U64                 u64Pts       = 0;
    MI_BOOL                bDumpFromIdr = FALSE;
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpOut, 1, argc, argv))
    {
        handle.OnPrintOut(handle, "\ndump output stream\n"
                                  "param:dump_out $channel_num $frame_num $dump_path [$dump_from_idr]\n"
                                  "For example:\n"
                                  "h264/h265:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "jpeg:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc8\n"
                                  "h264/h265 dump from IDR:echo dump_out 0 100 /mnt 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsSscanf((char *)argv[2], "%d", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpOut);
    if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpOut > 0)
    {
        DBG_WRN(1517, "dev%u chn%d dump %d output frames\n", u8DevId, u32ChnId, _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpOut);
    }
    CamOsMemset(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpOutPath, 0, VENC_DBG_PATH_LEN);
    g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
    if (_MI_VENC_DEBUG_GetOps()->mi_venc_impl_IsH26xDevice(u8DevId))
    {
        CamOsSnprintf(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpOutPath, VENC_DBG_PATH_LEN,
                      "%s/output_dev%dchn%02d_fmt%u_pts%llu.es", argv[3], u8DevId, u32ChnId, pstChnRes->eInputFormat, u64Pts);
    }
    else
    {
        CamOsSnprintf(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpOutPath, VENC_DBG_PATH_LEN, "%s/output_dev%dchn%02d_fmt%u_pts",
                      argv[3], u8DevId, u32ChnId, pstChnRes->eInputFormat);
    }
    CamOsPrintf("[%s %d]dev%u chn%d dump output path:%s\n", __FUNCTION__, 1534, u8DevId, u32ChnId,
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpOutPath);
    if (argc > 4)
    {
        CamOsSscanf((char *)argv[4], "%hhd", &bDumpFromIdr);
    }
    if (bDumpFromIdr)
    {
        CamOsPrintf("[%s %d]dev%u chn%u start to dump output until meet IDR\n", __FUNCTION__, 1543, u8DevId, u32ChnId);
        return MI_SUCCESS;
    }
    CamOsPrintf("[%s %d]dev%u chn%u start to dump output now\n", __FUNCTION__, 1547, u8DevId, u32ChnId);
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bStartDumpOut = TRUE;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId;
    MI_S32                 s32DumpCnt;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpCustMap, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nparam:dump_map $channel_num $dump_times $dump_path\n"
                                  "For example:\n"
                                  "echo dump_map 0 1 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], TRUE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!_MI_VENC_DEBUG_GetOps()->mi_venc_impl_IsH26xDevice(u8DevId))
    {
        handle.OnPrintOut(handle, "[ERROR] u32DevId:%d is not support QpMap\n", u8DevId);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsSscanf((char *)argv[2], "%d", &s32DumpCnt);
    if (s32DumpCnt <= 0)
    {
        handle.OnPrintOut(handle, "[ERROR] s32DumpCnt:%d is not support for dump QpMap\n", s32DumpCnt);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsSnprintf(_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpCustMapPath, VENC_DBG_PATH_LEN, "%s", argv[3]);
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DumpCustMap = s32DumpCnt;
    CamOsPrintf("[%s %d]dump chn[%u] QpMap path[%s], times:%d\n", __FUNCTION__, 1667, u32ChnId,
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->szDumpCustMapPath, s32DumpCnt);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL                bDrop;
    MI_U32                 u32ChnId = 0;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDropOut, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\ndrop the corresponding channel output task: drop_stream $channel_num d\n"
                                  "For example:echo drop_out 0 d > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "\n"
                                  "release the corresponding channel output task: drop_out $channel_num r\n"
                                  "For example:echo drop_out 0 r > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "\n"
                                  "drop the whole channel output task: drop_out a d\n"
                                  "For example:echo drop_out a d > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "\n"
                                  "release the whole channel output task: drop_out a r\n"
                                  "For example:echo drop_out a r > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    bDrop = argv[2][0] == 'd';
    if (CamOsStrncmp("a", (char *)argv[1], 1) == 0)
    {
        MI_S32 i;

        for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_DEBUG_GetDevRes(u8DevId)->pastChnRes[i];
            if (pstChnRes != NULL && pstChnRes->bCreate)
            {
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, i)->bDropOutputTask = bDrop;
            }
        }
        CamOsPrintf("[%s %d]All channel stream %s \n", __FUNCTION__, 1717, bDrop ? "droped" : "released");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bDropOutputTask = bDrop;
    CamOsPrintf("[%s %d]chn%d stream %s \n", __FUNCTION__, 1736, u32ChnId, bDrop ? "droped" : "released");
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL                bDrop;
    MI_U32                 u32ChnId = 0;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDropIn, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\ndrop the corresponding channel input task: drop_in $channel_num d\n"
                                  "For example:echo drop_in 0 d > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "\n"
                                  "release the corresponding channel input task: drop_in $channel_num r\n"
                                  "For example:echo drop_in 0 r > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "\n"
                                  "drop the whole channel input task: drop_in a d\n"
                                  "For example:echo drop_in a d > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "\n"
                                  "release the whole channel input task: drop_in a r\n"
                                  "For example:echo drop_in a r > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    bDrop = argv[2][0] == 'd';
    if (CamOsStrncmp("a", (char *)argv[1], 1) == 0)
    {
        MI_S32 i;

        for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_DEBUG_GetDevRes(u8DevId)->pastChnRes[i];
            if (pstChnRes != NULL && pstChnRes->bCreate)
            {
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, i)->bDropInputTask = bDrop;
            }
        }
        CamOsPrintf("[%s %d]All channel input %s\n", __FUNCTION__, 1786, bDrop ? "droped" : "released");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bDropInputTask = bDrop;
    CamOsPrintf("[%s %d]chn%d stream %s \n", __FUNCTION__, 1805, u32ChnId, bDrop ? "droped" : "released");
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId = 0;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDbgSupFrm, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nSet debug level for super frame flow\n"
                                  "param: dbg_supfrm $channel_num $debug_level\n"
                                  "$debug_level range:0.none 1.warn 2.info\n"
                                  "For example:\n"
                                  "echo dbg_supfrm 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsSscanf((char *)argv[2], "%d", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DbgSupFrm);
    CamOsPrintf("[%s %d]chn%d set super frame debug level: %d\n", __FUNCTION__, 1848, u32ChnId, _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DbgSupFrm);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId = 0;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDbgFrmLost, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nSet debug level for frame lost flow\n"
                                  "param: dbg_frmlost $channel_num $debug_level\n"
                                  "$debug_level range:0.none 1.warn 2.info\n"
                                  "For example:\n"
                                  "echo dbg_frmlost 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsSscanf((char *)argv[2], "%d", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DbgFrmLost);
    CamOsPrintf("[%s %d]chn%d set frame lost debug level: %d\n", __FUNCTION__, 1890, u32ChnId, _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->s32DbgFrmLost);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcEnableRunShellScirpt, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nEnable to run shell scripts when hang\n"
                                  "param: run_sh $is_enable $sh_path\n"
                                  "For example:\n"
                                  "enable:echo run_sh 1 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo run_sh 0 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    CamOsSscanf((char *)argv[1], "%d", &_MI_VENC_DEBUG_GetDevInfo(u8DevId)->s32EnableRunShellScriptWhenHang);
    CamOsPrintf("[%s %d]s32EnableRunShellScriptWhenHang[%u]\n", __FUNCTION__, 1919,
                _MI_VENC_DEBUG_GetDevInfo(u8DevId)->s32EnableRunShellScriptWhenHang);
    if (_MI_VENC_DEBUG_GetDevInfo(u8DevId)->s32EnableRunShellScriptWhenHang)
    {
        CamOsSnprintf(_MI_VENC_DEBUG_GetDevInfo(u8DevId)->szShellScriptAbsolutePath, VENC_DBG_PATH_LEN, "%s", argv[2]);
        CamOsPrintf("[%s %d]shell script absolute path[%s]\n", __FUNCTION__, 1924, _MI_VENC_DEBUG_GetDevInfo(u8DevId)->szShellScriptAbsolutePath);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Value = 0;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcEnableRecover, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nEnable to recover when hang\n"
                                  "param: en_recover $is_enable\n"
                                  "For example:\n"
                                  "enable:echo en_recover 1 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo en_recover 0 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "show:echo en_recover 2 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    CamOsSscanf((char *)argv[1], "%d", &s32Value);
    if (s32Value < 2)
    {
        _MI_VENC_DEBUG_GetDevInfo(u8DevId)->s32EnableRecover = s32Value;
    }
    CamOsPrintf("[%s %d]s32EnableRecover[%u]\n", __FUNCTION__, 1960, _MI_VENC_DEBUG_GetDevInfo(u8DevId)->s32EnableRecover);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcForceReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId = 0;
    MI_S32                 s32Value;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcForceReset, 1, argc, argv))
    {
        handle.OnPrintOut(handle, "\nforce to reset for trigger mi timeout reset flow each specified frame count\n"
                                  "param: force_reset $channel $enable $frame_cnt\n"
                                  "For example:\n"
                                  "enable:echo force_reset 0 1 30 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo force_reset 0 0 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    if (argc > 1)
    {
        s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], TRUE, &u32ChnId, &pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    if (argc > 2)
    {
        CamOsSscanf((char *)argv[2], "%d", &s32Value);
        if (s32Value < 2)
        {
            _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bForceReset = s32Value;
        }
        CamOsPrintf("[%s %d]dev%u chn%u force_reset:%u\n", __FUNCTION__, 2013, u8DevId, pstChnRes->u32ChnId,
                    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bForceReset);
    }
    if (argc > 3)
    {
        CamOsSscanf((char *)argv[3], "%d", &s32Value);
        _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->u32ForceResetCriticalCount = s32Value > 0 ? s32Value : 30;
        CamOsPrintf("[%s %d]dev%u chn%u frame_cnt:%u\n", __FUNCTION__, 2025, u8DevId, pstChnRes->u32ChnId,
                    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->u32ForceResetCriticalCount);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcUseRingRef(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_ModuleParam_t *pstModParam;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcUseRingRef, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nuse to set on/off mhal inplace mode\n"
                                  "param: use_ring_ref on/off\n"
                                  "For example:\n"
                                  "enable:echo use_ring_ref on > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "disable:echo use_ring_ref off > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    pstModParam = _MI_VENC_DEBUG_GetOps()->mi_venc_impl_ModuleParamGetHandle();
    if (argc > 1)
    {
        if (CamOsStrncmp("on", (char *)argv[1], 3) == 0)
        {
            pstModParam->use_ring_ref = 1;
        }
        else if (CamOsStrncmp("off", (char *)argv[1], 4) == 0)
        {
            pstModParam->use_ring_ref = 0;
        }
        else
        {
            handle.OnPrintOut(handle, "[ERROR] unsupport use_ring_ref param:%s\n", argv[1]);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcLoadModParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcLoadModParam, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\nuse to load module params\n");
        return MI_SUCCESS;
    }
    _MI_VENC_DEBUG_GetOps()->mi_venc_impl_ModuleParamInit();
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcShowOutInfo, 1, argc, argv))
    {
        handle.OnPrintOut(handle, "\nshow output stream info\n"
                                  "param:show_out $channel_num [$enable]\n"
                                  "For example:\n"
                                  "echo show_out 0 > /proc/mi_modules/mi_venc/mi_venc0\n"
                                  "echo show_out 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (argc > 2)
    {
        CamOsSscanf((char *)argv[2], "%hhd", &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bEnableDumpRecordInfo);
    }
    CamOsPrintf("[%s %d]show dev%u chn%u bEnableDumpRecordInfo:%u output stream info\n", __FUNCTION__, 2157, u8DevId, pstChnRes->u32ChnId,
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bEnableDumpRecordInfo);
    g_mi_sys_internal_apis.mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32ChnId = 0;
    MI_S32                 s32EnableFlowStat;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcFlowStat, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\ncontrol channel function stat info\n"
                                  "param: flow_stat $channel_num $enable\n"
                                  "$enable range:0->disable 1->enable\n"
                                  "For example:\n"
                                  "echo flow_stat 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], FALSE, &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsSscanf((char *)argv[2], "%d", &s32EnableFlowStat);
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bEnableFlowStat = s32EnableFlowStat;
    CamOsPrintf("[%s %d]chn%d set flow stat:%d\n", __FUNCTION__, 2204, u32ChnId, _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bEnableFlowStat);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgfsInt(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, MI_VENC_DEBUG_DbgFsCmd_t *const pstDbgFsCmd,
                                          MI_S32 *ps32Value, MI_S32 s32Min, MI_S32 s32Max, char *szHelp)
{
    MI_S32 s32;
    int cnt;

    if (!pstDbgFsCmd)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstDbgFsCmd->u8MaxArgc != argc || (argc > 1 && _MI_VENC_DEBUG_IsHelp(argv[1])))
    {
        handle.OnPrintOut(handle, "\n%s %s", pstDbgFsCmd->szName, szHelp);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (CamOsStrncmp("-g", (char *)argv[1], sizeof("-g")) == 0 || CamOsStrncmp("get", (char *)argv[1], sizeof("get")) == 0)
    {
        handle.OnPrintOut(handle, "dev:%d %s=%d\n", u8DevId, pstDbgFsCmd->szName, *ps32Value);
        return 0;
    }
    cnt = CamOsSscanf((char *)argv[1], "%d", &s32);
    if (cnt == 1)
    {
        if (s32 < s32Min)
        {
            s32 = s32Min;
        }
        else if (s32 > s32Max)
        {
            s32 = s32Max;
        }
        *ps32Value = s32;
        handle.OnPrintOut(handle, "dev:%d set %s to %d\n", u8DevId, pstDbgFsCmd->szName, *ps32Value);
    }
    else
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d argc:%d, argument error\n", u8DevId, argc);
    }
    return 0;
}

static MI_S32 _MI_VENC_DEBUG_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_VENC_DEBUG_ProcDbgfsInt(handle, u8DevId, argc, argv, gp_stProcShowAll, &g_stDbgFsGlobal.s32ShowAllDev, 0, 1,
                                       "param:show_all [0-1]\n"
                                       "\t 0:Show only requested device info.\n"
                                       "\t 1:Show all used device info. (with created channels)\n"
                                       "For example:\n"
                                       "echo show_all 1 > /proc/mi_modules/mi_venc/mi_venc0\n");
}

static MI_S32 _MI_VENC_DEBUG_OutputDebugReg(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bVal;
    u8 u8Val;
    MI_S32 s32TaskId;
    MI_S32 s32IntervalMs;

    if (!gp_stOutDebugReg)
    {
        u8Val = 1;
    }
    else
    {
        u8Val = gp_stOutDebugReg->u8MaxArgc;
    }
    if (u8Val < argc)
    {
        bVal = _MI_VENC_DEBUG_IsHelp(argv[1]);
        if (bVal == 0)
        {
            CamOsSscanf((char *)argv[1], "%d", (int)&s32TaskId);
            CamOsSscanf((char *)argv[2], "%d", (int)&s32IntervalMs);
            if (s32TaskId == 0)
            {
                MI_DEBUG_UnRegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput);
            }
            else if (s32TaskId == 1)
            {
                MI_DEBUG_RegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput, NULL, s32IntervalMs);
            }
            else
            {
                DBG_ERR(1468, " invalid task id %d\n", s32TaskId);
            }
            goto exit;
        }
    }
    handle.OnPrintOut(handle, "\n output debug reg will create a thread loop output cowork register value\nparam:loop_output_reg $num $ms_interval\n$num = 0 means stop all monitor\n$num = 1 means multi ring\n$num = ? TODO\nFor example:\necho loop_output_reg 1 300 > /proc/mi_modules/mi_venc/mi_venc0\n" );
exit:
    return 0;
}

static MI_VENC_DEBUG_DbgFsCmd_t g_astDbgFsCmds[17] = {
    {
        .szName = "dump_in",
        .u8MaxArgc = 4,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDumpIn,
        .ppstSelf = &gp_stProcDumpIn,
    },
    {
        .szName = "dump_in_big",
        .u8MaxArgc = 5,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDumpInBig,
        .ppstSelf = &gp_stProcDumpInBig,
    },
    {
        .szName = "dump_out",
        .u8MaxArgc = 5,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDumpOut,
        .ppstSelf = &gp_stProcDumpOut,
    },
    {
        .szName = "show_all",
        .u8MaxArgc = 2,
        .fpExecCmd = _MI_VENC_DEBUG_ProcShowAll,
        .ppstSelf = &gp_stProcShowAll,
    },
    {
        .szName = "drop_out",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDropOut,
        .ppstSelf = &gp_stProcDropOut,
    },
    {
        .szName = "drop_in",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDropIn,
        .ppstSelf = &gp_stProcDropIn,
    },
    {
        .szName = "dbg_supfrm",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDbgSupFrm,
        .ppstSelf = &gp_stProcDbgSupFrm,
    },
    {
        .szName = "dbg_frmlost",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDbgFrmLost,
        .ppstSelf = &gp_stProcDbgFrmLost,
    },
    {
        .szName = "dump_map",
        .u8MaxArgc = 4,
        .fpExecCmd = _MI_VENC_DEBUG_ProcDumpCustMap,
        .ppstSelf = &gp_stProcDumpCustMap,
    },
    {
        .szName = "run_sh",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcEnableRunSh,
        .ppstSelf = &gp_stProcEnableRunShellScirpt,
    },
    {
        .szName = "en_recover",
        .u8MaxArgc = 2,
        .fpExecCmd = _MI_VENC_DEBUG_ProcEnableRecover,
        .ppstSelf = &gp_stProcEnableRecover,
    },
    {
        .szName = "show_out",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcShowOutInfo,
        .ppstSelf = &gp_stProcShowOutInfo,
    },
    {
        .szName = "flow_stat",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_ProcFlowStat,
        .ppstSelf = &gp_stProcFlowStat,
    },
    {
        .szName = "force_reset",
        .u8MaxArgc = 4,
        .fpExecCmd = _MI_VENC_DEBUG_ProcForceReset,
        .ppstSelf = &gp_stProcForceReset,
    },
    {
        .szName = "use_ring_ref",
        .u8MaxArgc = 2,
        .fpExecCmd = _MI_VENC_DEBUG_ProcUseRingRef,
        .ppstSelf = &gp_stProcUseRingRef,
    },
    {
        .szName = "load_modparam",
        .u8MaxArgc = 1,
        .fpExecCmd = _MI_VENC_DEBUG_ProcLoadModParam,
        .ppstSelf = &gp_stProcLoadModParam,
    },
    {
        .szName = "loop_output_reg",
        .u8MaxArgc = 3,
        .fpExecCmd = _MI_VENC_DEBUG_OutputDebugReg,
        .ppstSelf = &gp_stOutDebugReg,
    },
};

static MI_S32 _MI_VENC_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_U8 *argv[4] = {NULL, (MI_U8 *)"-h"};
    MI_U32 i;

    handle.OnPrintOut(handle, "\n====================== MI_VENC Help =====================\n");
    for (i = 0; i < ARRAY_SIZE(g_astDbgFsCmds); i++)
    {
        if (!g_astDbgFsCmds[i].fpExecCmd)
        {
            continue;
        }
        argv[0] = (MI_U8 *)g_astDbgFsCmds[i].szName;
        handle.OnPrintOut(handle, "\n\x1b[1;33m%s\x1b[0m usage: ", argv[0]);
        g_astDbgFsCmds[i].fpExecCmd(handle, u8DevId, ARRAY_SIZE(argv), argv, pUsrData);
    }
    return 0;
}

static MI_S32 _MI_VENC_DEBUG_ExecDbgCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = (*g_ppstVencModuleParam)->pstVencModuleRes->pastDevRes[u8DevId];
    MI_U32 i;

    MI_BUG_ON(2259, !pstDevRes);
    for (i = 0; i < ARRAY_SIZE(g_astDbgFsCmds); i++)
    {
        if (pstDevRes->bInit && CamOsStrncmp((char *)argv[0], g_astDbgFsCmds[i].szName, CamOsStrlen((char *)argv[0]) + 1) == 0)
        {
            if (g_astDbgFsCmds[i].ppstSelf)
            {
                *g_astDbgFsCmds[i].ppstSelf = &g_astDbgFsCmds[i];
            }
            if (g_astDbgFsCmds[i].fpExecCmd)
            {
                g_astDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            }
            return 0;
        }
    }
    DBG_ERR(2282, "no parsed cmd\n");
    _MI_VENC_DEBUG_OnHelp(handle, u8DevId, pUsrData);
    return 0;
}

void MI_DEBUG_Venc_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));

    if (pstOps == NULL)
    {
        DBG_ERR(2296, "fail to alloc mem\n");
        return;
    }
    g_pstVencDevProcfsOps = pstOps;
    CamOsMemset(pstOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstOps->OnDumpDevAttr       = _MI_VENC_DEBUG_OnDumpDevAttr;
    pstOps->OnDumpChannelAttr   = _MI_VENC_DEBUG_OnDumpChannelAttr;
    pstOps->OnDumpInputPortAttr = _MI_VENC_DEBUG_OnDumpInputPortAttr;
    pstOps->OnDumpOutPortAttr   = _MI_VENC_DEBUG_OnDumpOutPortAttr;
    pstOps->OnExecCmd           = _MI_VENC_DEBUG_ExecDbgCmd;
    pstOps->OnDbgHalInit        = HalVencProcInit;
    pstOps->OnDbgHalDeInit      = HalVencProcDeInit;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VENC, pstOps, (void ***)&g_ppstVencModuleParam) != MI_SUCCESS)
    {
        CamOsMemRelease(pstOps);
        g_pstVencDevProcfsOps = NULL;
        DBG_ERR(2326, "shadow debug ops register fail\n");
        return;
    }
    CamOsPrintf("mi venc debug init success\n");
}

void MI_DEBUG_Venc_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VENC);
    if (g_pstVencDevProcfsOps != NULL)
    {
        CamOsMemRelease(g_pstVencDevProcfsOps);
        g_pstVencDevProcfsOps = NULL;
    }
    CamOsPrintf("mi venc debug deinit success\n");
}
