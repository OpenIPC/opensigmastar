#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_venc_datatype.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "../venc/mi_venc_impl.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../venc/inc/mi_venc_modparam.h"
#include "../venc/mi_venc_core.h"
#include "../venc/mi_venc_debug.h"
#include "../venc/hal_common/hal/ifado/venc/inc/fwRiscvIf.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define VENC_DBG_PATH_LEN 0x80

#define VENC_DBG_REG_ADDR(bank, reg) (0xFD000000 + (bank) * 0x200 + (reg) * 4)
#define VENC_DBG_REG16(bank, reg)    (*(volatile MI_U16 *)VENC_DBG_REG_ADDR(bank, reg))
#define VENC_DBG_REG32(bank, reg)    (*(volatile MI_U32 *)VENC_DBG_REG_ADDR(bank, reg))

#define BANK_SCL_STATUS 0x1213
#define BANK_SCL_LINE   0x1215
#define BANK_SCL_RING   0x122F
#define BANK_VEN_RING0  0x1A70
#define BANK_VEN_RING1  0x1A71

#define REG_RING_ENTRY_CTRL   0x02
#define REG_RING_ENTRY_STATUS 0x03

#define RING_ENTRY_NUM 4
#define RING_POLL_MAX  1000

#define VENC_MONITER_MS_MAX  10000
#define VENC_FORCE_RESET_CNT 30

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
    E_VENC_DBG_RC_NUM,
    E_VENC_DBG_RC_NONE = 100,
} VENC_DBG_RcGroup_e;

static MI_S32 g_s32ShowAllDev = 1;

MI_VENC_DEBUG_ModuleParam_t **g_ppstVencModuleParam;

static const MI_VENC_IMPL_FlowInfo_t g_astFlowInfo[] = {
    {E_MI_VENC_FLOW_ID_START, "MI_VENC_IMPL_StartRecvPic"},
    {E_MI_VENC_FLOW_ID_STOP, "MI_VENC_IMPL_StopRecvPic"},
    {E_MI_VENC_FLOW_ID_QUERY, "MI_VENC_IMPL_Query"},
    {E_MI_VENC_FLOW_ID_GET_STREAM, "MI_VENC_IMPL_GetStream"},
    {E_MI_VENC_FLOW_ID_RELEASE_STREAM, "MI_VENC_IMPL_ReleaseStream"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN, "START_TO_FIRST_FRAME_IN"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT, "START_TO_FIRST_FRAME_OUT"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY, "START_TO_FIRST_FRAME_QUERY"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM, "START_TO_FIRST_FRAME_GET_STREAM"},
    {E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM, "START_TO_FIRST_FRAME_RELEASE_STREAM"},
    {E_MI_VENC_FLOW_ID_START_TO_STOP, "START_TO_STOP"},
    {E_MI_VENC_FLOW_ID_STOP_TO_START, "STOP_TO_START"},
    {E_MI_VENC_FLOW_ID_START_TO_START, "START_TO_START"},
    {E_MI_VENC_FLOW_ID_STOP_TO_STOP, "STOP_TO_STOP"},
    {E_MI_VENC_FLOW_ID_QUERY_TO_QUERY, "QUERY_TO_QUERY"},
    {E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM, "GET_STREAM_TO_GET_STREAM"},
    {E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM, "RELEASE_STREAM_TO_RELEASE_STREAM"},
    {E_MI_VENC_FLOW_ID_PREPARE, "PREPARE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE, "ENQUEUE"},
    {E_MI_VENC_FLOW_ID_BARRIER, "BARRIER"},
    {E_MI_VENC_FLOW_ID_CHECK, "CHECK"},
    {E_MI_VENC_FLOW_ID_DEQUEUE, "DEQUEUE"},
    {E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE, "PREPARE_TO_ENQUEUE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER, "ENQUEUE_TO_BARRIER"},
    {E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK, "BARRIER_TO_CHECK"},
    {E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE, "CHECK_TO_DEQUEUE"},
    {E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE, "DEQUEUE_TO_PREPARE"},
    {E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE, "PREPARE_TO_DEQUEUE"},
    {E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE, "PREPARE_TO_PREPARE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE, "ENQUEUE_TO_ENQUEUE"},
    {E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER, "BARRIER_TO_BARRIER"},
    {E_MI_VENC_FLOW_ID_CHECK_TO_CHECK, "CHECK_TO_CHECK"},
    {E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE, "DEQUEUE_TO_DEQUEUE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE, "ENQUEUE_TO_DEQUEUE"},
    {E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR, "ENQUEUE_TO_ISR"},
};

static const MI_U8 g_au8RcGroup[E_MI_VENC_RC_MODE_MAX] = {
    [E_MI_VENC_RC_MODE_H264CBR] = E_VENC_DBG_RC_CBR,           [E_MI_VENC_RC_MODE_H264VBR] = E_VENC_DBG_RC_VBR,
    [E_MI_VENC_RC_MODE_H264FIXQP] = E_VENC_DBG_RC_FIXQP,       [E_MI_VENC_RC_MODE_H264AVBR] = E_VENC_DBG_RC_AVBR,
    [E_MI_VENC_RC_MODE_H264UBR] = E_VENC_DBG_RC_UBR,           [E_MI_VENC_RC_MODE_MJPEGCBR] = E_VENC_DBG_RC_JPEG_CBR,
    [E_MI_VENC_RC_MODE_MJPEGVBR] = E_VENC_DBG_RC_JPEG_VBR,     [E_MI_VENC_RC_MODE_MJPEGFIXQP] = E_VENC_DBG_RC_JPEG_FIXQP,
    [E_MI_VENC_RC_MODE_H265CBR] = E_VENC_DBG_RC_CBR,           [E_MI_VENC_RC_MODE_H265VBR] = E_VENC_DBG_RC_VBR,
    [E_MI_VENC_RC_MODE_H265FIXQP] = E_VENC_DBG_RC_FIXQP,       [E_MI_VENC_RC_MODE_H265AVBR] = E_VENC_DBG_RC_AVBR,
    [E_MI_VENC_RC_MODE_H265UBR] = E_VENC_DBG_RC_UBR,           [E_MI_VENC_RC_MODE_AV1CBR] = E_VENC_DBG_RC_NONE,
    [E_MI_VENC_RC_MODE_AV1VBR] = E_VENC_DBG_RC_NONE,           [E_MI_VENC_RC_MODE_AV1FIXQP] = E_VENC_DBG_RC_NONE,
    [E_MI_VENC_RC_MODE_AV1AVBR] = E_VENC_DBG_RC_NONE,          [E_MI_VENC_RC_MODE_AV1UBR] = E_VENC_DBG_RC_NONE,
    [E_MI_VENC_RC_MODE_CBR] = E_VENC_DBG_RC_CBR,               [E_MI_VENC_RC_MODE_VBR] = E_VENC_DBG_RC_VBR,
    [E_MI_VENC_RC_MODE_AVBR] = E_VENC_DBG_RC_AVBR,             [E_MI_VENC_RC_MODE_UBR] = E_VENC_DBG_RC_UBR,
    [E_MI_VENC_RC_MODE_CVBR] = E_VENC_DBG_RC_CVBR,             [E_MI_VENC_RC_MODE_FIXQP] = E_VENC_DBG_RC_FIXQP,
};

static MI_VENC_CORE_DevRes_t *_MI_VENC_DEBUG_GetDevRes(MI_U32 u32DevId)
{
    return u32DevId < MI_VENC_DEBUG_DEV_NUM ? (*g_ppstVencModuleParam)->pstVencModuleRes->pastDevRes[u32DevId] : NULL;
}

static MI_VENC_DEBUG_DbgFsDevInfo_t *_MI_VENC_DEBUG_GetDevInfo(MI_U32 u32DevId)
{
    return (*g_ppstVencModuleParam)->pstDbgFsDevInfo[u32DevId];
}

static MI_VENC_DEBUG_DbgFsChnInfo_t *_MI_VENC_DEBUG_GetChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    return (*g_ppstVencModuleParam)->pstDbgFsChnInfo[u32DevId][u32ChnId];
}

static MI_VENC_DEBUG_ProcfsOps_t *_MI_VENC_DEBUG_GetOps(void)
{
    return (*g_ppstVencModuleParam)->pstVencProcfsOps;
}

static MI_VENC_CORE_ChnRes_t *_MI_VENC_DEBUG_LockChn(MI_VENC_CORE_DevRes_t *pstDevRes, MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = _MI_VENC_DEBUG_GetDevRes(u32DevId)->pastChnRes[u32ChnId];

    if (pstChnRes == NULL || !pstChnRes->bCreate || pstChnRes->pstDevRes == NULL)
    {
        return NULL;
    }
    if (!g_s32ShowAllDev && pstChnRes->pstDevRes != pstDevRes)
    {
        return NULL;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    return pstChnRes;
}

static void _MI_VENC_DEBUG_UnlockChn(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    CamOsMutexUnlock(&pstChnRes->semLock);
}

static MI_U32 _MI_VENC_DEBUG_MultiRingWaitIdle(void)
{
    U_RING_ENTRY_STATUS_REG uStatus;
    MI_U32                  i;

    for (i = 0; i < RING_POLL_MAX; i++)
    {
        uStatus.u32Value = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_STATUS);
        if (!uStatus.reg_wdma_cnt_done)
        {
            break;
        }
        CamOsUsDelay(1);
    }
    return uStatus.u32Value;
}

static void _MI_VENC_DEBUG_MultiRingSelectEntry(MI_U32 u32Entry)
{
    U_RING_ENTRY_CTRL_REG uCtrl;

    uCtrl.u32Value              = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL);
    uCtrl.reg_ring_entry_sel    = u32Entry;
    uCtrl.reg_wdma_cnt_done_clr = 1;
    VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL) = uCtrl.u32Value;

    uCtrl.u32Value          = _MI_VENC_DEBUG_MultiRingWaitIdle();
    uCtrl.reg_wdma_cnt_trig = 1;
    VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL) = uCtrl.u32Value;
    _MI_VENC_DEBUG_MultiRingWaitIdle();
}

static void _MI_VENC_DEBUG_MultiRingDumpWdma(MI_U32 u32Reg)
{
    MI_U32 u32YStart = VENC_DBG_REG32(BANK_VEN_RING1, u32Reg);
    MI_U32 u32YSize  = VENC_DBG_REG32(BANK_VEN_RING1, u32Reg + 1);
    MI_U32 u32CStart = VENC_DBG_REG32(BANK_VEN_RING1, u32Reg + 2);
    MI_U32 u32CSize  = VENC_DBG_REG32(BANK_VEN_RING1, u32Reg + 3);

    CamOsPrintf(KERN_DEBUG "wdma_y_start=0x%x wdma_y_size=0x%x \n wdma_c_start=0x%x wdma_c_size=0x%x \n", u32YStart, u32YSize,
                u32CStart, u32CSize);
}

static void _MI_VENC_DEBUG_MultiRingDumpEntry(void)
{
    U_RING_ENTRY_CTRL_REG   uCtrl;
    U_RING_ENTRY_STATUS_REG uStatus;
    MI_U32                  i;

    for (i = 0; i < RING_ENTRY_NUM; i++)
    {
        _MI_VENC_DEBUG_MultiRingSelectEntry(i);
        uCtrl.u32Value = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL);
        CamOsPrintf(KERN_DEBUG "-----------------Entry[%d]\n", i);
        CamOsPrintf(KERN_DEBUG "(0x2)=0x%x  \n reg_wdma_cnt_done_clr=0x%x  reg_wdma_cnt_mode=0x%x \n "
                               "reg_dma_curr_read_sel=0x%x  reg_wdma_cnt_trig=0x%x \n"
                               "                reg_ven_block_scl_en=0x%x  reg_ring_entry_sel=0x%x\n",
                    uCtrl.u32Value, uCtrl.reg_wdma_cnt_done_clr, uCtrl.reg_wdma_cnt_mode, uCtrl.reg_dma_curr_read_sel,
                    uCtrl.reg_wdma_cnt_trig, uCtrl.reg_ven_block_scl_en, uCtrl.reg_ring_entry_sel, uCtrl.reg_entry_curr_r_idx,
                    uCtrl.reg_ring_entry_mode, uCtrl.reg_overflow_chk_en, uCtrl.reg_overflow_chk_rst, uCtrl.reg_scdn_frame_start);
        CamOsPrintf(KERN_DEBUG "reg_entry_curr_r_idx=0x%x  reg_ring_entry_mode=0x%x \n reg_overflow_chk_en=0x%x  "
                               "               reg_overflow_chk_rst=0x%x \n reg_scdn_frame_start=0x%x\n\n",
                    uCtrl.reg_entry_curr_r_idx, uCtrl.reg_ring_entry_mode, uCtrl.reg_overflow_chk_en, uCtrl.reg_overflow_chk_rst,
                    uCtrl.reg_scdn_frame_start);
        uStatus.u32Value = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_STATUS);
        CamOsPrintf(KERN_DEBUG "(0x3)=0x%x  \n reg_ro_wdma_frame_idx=0x%x  reg_ro_wdma_chn_idx=0x%x \n "
                               "reg_ro_overflow_status=0x%x  reg_ro_wdma_status=0x%x  \n"
                               "                 reg_ro_entry_curr_w_idx=0x%x  reg_ro_same_frame=0x%x\n "
                               "reg_wdma_cnt_done=0x%x\n\n",
                    uStatus.u32Value, uStatus.reg_ro_wdma_frame_idx, uStatus.reg_ro_wdma_chn_idx, uStatus.reg_ro_overflow_status,
                    uStatus.reg_ro_wdma_status, uStatus.reg_ro_entry_curr_w_idx, uStatus.reg_ro_same_frame,
                    uStatus.reg_wdma_cnt_done);
        _MI_VENC_DEBUG_MultiRingDumpWdma(0x04);
    }
    _MI_VENC_DEBUG_MultiRingDumpWdma(0x0C);
}

static void _MI_VENC_DEBUG_MultiRingDebugRegOutput(void *pData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(0);
    CamOsTimespec_t        stTime;
    MI_S64                 s64Ms;
    MI_U16                 u16Line;
    MI_U16                 u16FrameIdx;
    MI_U16                 au16Scl[6];
    MI_U32                 au32Entry[2];
    MI_U32                 u32RIdx;
    MI_U32                 u32WIdx;
    MI_U32                 u32Header;
    MI_U32                 u32Payload;
    MI_U32                 u32YEnda;
    MI_U32                 u32YBufSize;
    MI_U32                 u32CEnda;
    MI_U32                 u32CBufSize;
    MI_U32                 u32WdmaY;
    MI_U32                 u32RdmaY;
    MI_U32                 u32WdmaC;
    MI_U32                 u32RdmaC;

    if (pstDevRes == NULL || !pstDevRes->bInit)
    {
        DBG_WRN(1387, "ven dev isn't create \n");
        return;
    }

    u16Line      = VENC_DBG_REG16(BANK_SCL_LINE, 0x20);
    u16FrameIdx  = VENC_DBG_REG16(BANK_SCL_STATUS, 0x3D);
    au16Scl[0]   = VENC_DBG_REG16(BANK_SCL_RING, 0x66);
    au16Scl[1]   = VENC_DBG_REG16(BANK_SCL_RING, 0x67);
    au16Scl[2]   = VENC_DBG_REG16(BANK_SCL_RING, 0x68);
    au16Scl[3]   = VENC_DBG_REG16(BANK_SCL_RING, 0x69);
    au16Scl[4]   = VENC_DBG_REG16(BANK_SCL_RING, 0x70);
    au16Scl[5]   = VENC_DBG_REG16(BANK_SCL_RING, 0x71);
    au32Entry[0] = VENC_DBG_REG32(BANK_VEN_RING1, 0x08);
    au32Entry[1] = VENC_DBG_REG32(BANK_VEN_RING1, 0x0C);
    u32RIdx      = VENC_DBG_REG32(BANK_VEN_RING1, 0x08);
    u32WIdx      = VENC_DBG_REG32(BANK_VEN_RING1, 0x0C);
    u32Header    = VENC_DBG_REG32(BANK_VEN_RING1, 0x00);
    u32Payload   = VENC_DBG_REG32(BANK_VEN_RING1, 0x04);
    u32YEnda     = VENC_DBG_REG32(BANK_VEN_RING0, 0x20);
    u32YBufSize  = VENC_DBG_REG32(BANK_VEN_RING0, 0x24);
    u32CEnda     = VENC_DBG_REG32(BANK_VEN_RING0, 0x2C);
    u32CBufSize  = VENC_DBG_REG32(BANK_VEN_RING0, 0x30);
    u32WdmaY     = VENC_DBG_REG32(BANK_VEN_RING1, 0x30);
    u32RdmaY     = VENC_DBG_REG32(BANK_VEN_RING1, 0x34);
    u32WdmaC     = VENC_DBG_REG32(BANK_VEN_RING1, 0x38);
    u32RdmaC     = VENC_DBG_REG32(BANK_VEN_RING1, 0x3C);

    CamOsGetMonotonicTime(&stTime);
    s64Ms = (MI_S64)stTime.nNanoSec / 1000000;

#define RING_OUT(fmt, val) CamOsPrintf(KERN_DEBUG "[%llu.%llu]" fmt "\n", (MI_U64)stTime.nSec, (MI_U64)s64Ms, val)
    RING_OUT("scl line(0x1215:0x20) %d", u16Line);
    RING_OUT("scl frameidx(0x1213:0x3d) %d", u16FrameIdx);
    RING_OUT("scl 0x122f 66  0x%x", au16Scl[0]);
    RING_OUT("scl 0x122f 67  0x%x", au16Scl[1]);
    RING_OUT("scl 0x122f 68  0x%x", au16Scl[2]);
    RING_OUT("scl 0x122f 69  0x%x", au16Scl[3]);
    RING_OUT("scl 0x122f 70  0x%x", au16Scl[4]);
    RING_OUT("scl 0x122f 71  0x%x", au16Scl[5]);
    RING_OUT("0x1a71 0x2= 0x%x", au32Entry[0]);
    RING_OUT("0x1a71 0x3= 0x%x", au32Entry[1]);
    RING_OUT("r_entryidx 0x%x", (u32RIdx >> 22) & 0x3);
    RING_OUT("w_entryidx 0x%x", (u32WIdx >> 22) & 0x3);
    RING_OUT("yheader safety 0x%x", u32Header & 0xFFF);
    RING_OUT("cheader safety 0x%x", (u32Header >> 12) & 0xFFF);
    RING_OUT("ypayload safety 0x%x", u32Payload & 0xFFF);
    RING_OUT("cpayload safety 0x%x", (u32Payload >> 12) & 0xFFF);
    RING_OUT("reg_payload_yenda_used 0x%x", u32YEnda);
    RING_OUT("reg_payload_ybufsize_used 0x%x", u32YBufSize & 0xFFFFFF);
    RING_OUT("reg_payload_cenda_used 0x%x", u32CEnda);
    RING_OUT("reg_payload_cbufsize_used 0x%x", u32CBufSize & 0xFFFFFF);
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
    return eFlowId < ARRAY_SIZE(g_astFlowInfo) ? g_astFlowInfo[eFlowId].szName : "ERROR";
}

static MI_S32 _MI_VENC_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL                abUsed[MI_VENC_DEBUG_DEV_NUM];
    MI_U32                 u32First = u8DevId;
    MI_U32                 u32Last  = u8DevId;
    MI_U32                 i;
    MI_U32                 j;

    for (i = 0; i < MI_VENC_DEBUG_DEV_NUM; i++)
    {
        abUsed[i] = FALSE;
        if (!g_s32ShowAllDev)
        {
            abUsed[i] = i == u8DevId;
            continue;
        }
        pstDevRes = _MI_VENC_DEBUG_GetDevRes(i);
        for (j = 0; pstDevRes != NULL && j < MI_VENC_DEBUG_CHN_NUM; j++)
        {
            pstChnRes = pstDevRes->pastChnRes[j];
            if (pstChnRes != NULL && pstChnRes->bCreate && pstChnRes->pstDevRes != NULL)
            {
                abUsed[i] = TRUE;
            }
        }
    }

    if (g_s32ShowAllDev)
    {
        handle.OnPrintOut(handle, "\n------------------------------ All VENC Dev info ------------------------------");
        u32First = 0;
        u32Last  = MI_VENC_DEBUG_DEV_NUM - 1;
    }
    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d Dev info -------------------------------\n", u8DevId);

    handle.OnPrintOut(handle, "%7s%12s%15s%15s%16s%15s%12s%15s%21s%12s\n", "DevId", "IsrTotalCnt", "IsrFrmDoneCnt",
                      "IsrBufFullCnt", "IsrSliceDoneCnt", "IsrRingFullCnt", "IsrReEncCnt", "IsrTimeoutCnt",
                      "IsrDuringJpeResetCnt", "IsrOtherCnt");
    for (i = u32First; i <= u32Last; i++)
    {
        pstDevRes = abUsed[i] ? _MI_VENC_DEBUG_GetDevRes(i) : NULL;
        if (pstDevRes == NULL)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d", pstDevRes->u32DevId);
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32IsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32FrmDoneIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32BufFullIsrCnt);
        handle.OnPrintOut(handle, "%16d", pstDevRes->u32SliceDoneIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32RingFullIsrCnt);
        handle.OnPrintOut(handle, "%12d", pstDevRes->u32ReEncIsrCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->u32HwTimeoutIsrCnt);
        handle.OnPrintOut(handle, "%21d", pstDevRes->u32DuringJpeResetIsrCnt);
        handle.OnPrintOut(handle, "%12d\n", pstDevRes->u32OtherIsrCnt);
    }

    handle.OnPrintOut(handle, "%7s%12s%18s%13s%18s\n", "DevId", "MaxTaskCnt", "WorkingTaskCnt", "MaxChnNum", "NonParallelEnqCnt");
    for (i = u32First; i <= u32Last; i++)
    {
        pstDevRes = abUsed[i] ? _MI_VENC_DEBUG_GetDevRes(i) : NULL;
        if (pstDevRes == NULL)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%12d%18d%13u%18d\n", pstDevRes->u32DevId, pstDevRes->u8MaxTaskCnt,
                          CamOsAtomicRead(&pstDevRes->stAtomTaskCnt), pstDevRes->u32MaxChnNum, pstDevRes->u32ContinuousEnqCnt);
    }

    handle.OnPrintOut(handle, "%7s%13s%17s%12s%13s%14s%11s%10s%6s%6s%13s\n", "DevId", "SupportRing", "SupportRealtime",
                      "CmdqHandle", "CmdqBufSize", "CmdqResetCnt", "ResetTime", "ResetCnt", "MaxW", "MaxH", "StopEnqueue");
    for (i = u32First; i <= u32Last; i++)
    {
        pstDevRes = abUsed[i] ? _MI_VENC_DEBUG_GetDevRes(i) : NULL;
        if (pstDevRes == NULL)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%13d%17d%12p%13x%14d%11d%5d,%4d%6d%6d%13d\n", pstDevRes->u32DevId,
                          pstDevRes->stExtraCaps.bInputRingSupport, pstDevRes->stExtraCaps.bInputRealtimeSupport,
                          pstDevRes->pstCmdq, pstDevRes->u32CmdqBufSize, pstDevRes->u32BigResetCount, pstDevRes->u32LastResetTime,
                          pstDevRes->u32SmallResetCount, pstDevRes->u32PreResetCount, pstDevRes->u32DevMaxWidth,
                          pstDevRes->u32DevMaxHeight, pstDevRes->bStopEnqueue);
    }
    return MI_SUCCESS;
}

static void _MI_VENC_DEBUG_DumpChnIsr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    handle.OnPrintOut(handle, "%5d%7d%7d%15d%16d%13d%15d%17d\n", u32ChnId, pstChnRes->pstDevRes->u32DevId, pstChnRes->bStart,
                      pstChnRes->u32BufFullIsrCnt, pstChnRes->u32SliceDoneIsrCnt, pstChnRes->u32ReEncIsrCnt,
                      pstChnRes->bUseReceiveFrameCnt, pstChnRes->u32ReceiveFrameCnt);
}

static void _MI_VENC_DEBUG_DumpChnStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    handle.OnPrintOut(handle, "%5d%8d%6d%9d%13d%5d.%02d%6d.%02d%9d%9d%9d%8u%8x", u32ChnId, pstChnRes->stRefParam.bEnablePred,
                      pstChnRes->stRefParam.u32Base, pstChnRes->stRefParam.u32Enhance, pstChnRes->u32MaxStrmCnt,
                      pstChnRes->stStat1s.u16Fps, pstChnRes->stStat1s.u16FpsFrac, pstChnRes->stStat10s.u16Fps,
                      pstChnRes->stStat10s.u16FpsFrac, pstChnRes->stStat1s.u32Kbps, pstChnRes->stStat10s.u32Kbps,
                      pstChnRes->stStatGop.u32Kbps, pstChnRes->u8LastQp, pstChnRes->u32ExceptionFlag);
    handle.OnPrintOut(handle, "\n");
}

static void _MI_VENC_DEBUG_DumpChnAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    const char *szCodec     = "????";
    MI_U32      u32Profile  = 0;
    MI_U32      u32FrmNum   = 0;
    MI_U32      u32FrmDen   = 0;
    MI_U32      u32Width    = pstChnRes->stUserDynamicParam.u32SourceW;
    MI_U32      u32Height   = pstChnRes->stUserDynamicParam.u32SourceH;

    if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable)
    {
        u32Width  = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width;
        u32Height = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height;
    }
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            szCodec    = "H264";
            u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
            u32FrmNum  = pstChnRes->stVencRcParam.u32SrcFrmRateNum;
            u32FrmDen  = pstChnRes->stVencRcParam.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            szCodec    = "H265";
            u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32Profile;
            u32FrmNum  = pstChnRes->stVencRcParam.u32SrcFrmRateNum;
            u32FrmDen  = pstChnRes->stVencRcParam.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            szCodec   = "JPEG";
            u32FrmNum = pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateNum;
            u32FrmDen = pstChnRes->stJpeUserParams.stJpeRcParams.u32FrmRateDen;
            break;
        default:
            break;
    }
    handle.OnPrintOut(handle, "%5d%7s%9d%11d%12d%5d/%-5d%5d%5d%7d%7d%9d%5d/%1d/%-2d\n", u32ChnId, szCodec, u32Profile, u32Width,
                      u32Height, u32FrmNum, u32FrmDen, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH,
                      pstChnRes->stAdvCustRcAttr.bEnableQPMap, pstChnRes->stAdvCustRcAttr.bAbsQP,
                      pstChnRes->stAdvCustRcAttr.bEnableModeMap, pstChnRes->stVencDeflicker.bEnable,
                      pstChnRes->stVencDeflicker.u8Strength0, pstChnRes->stVencDeflicker.u8Strength1);
}

static void _MI_VENC_DEBUG_DumpFixQp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_RcAttr_t *pstRcAttr, MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%5s%6s%6s\n", "ChnId", "RateCtl", "GOP", "QP.I", "QP.P");
    }
    handle.OnPrintOut(handle, "%5d%8s%5d%6d%6d\n", u32ChnId, "FixQP", pstRcAttr->stAttrFixQp.u32Gop, pstRcAttr->stAttrFixQp.u32IQp,
                      pstRcAttr->stAttrFixQp.u32PQp);
}

static void _MI_VENC_DEBUG_DumpCbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_RcAttr_t *pstRcAttr, MI_VENC_ParamCbr_t *pstParam,
                                   MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%10s%10s%10s\n", "ChnId", "RateCtl", "GOP", "Bitrate", "IPQPDelta",
                          "MaxQp", "MinQp", "MaxIQp", "MinIQp", "MaxISize", "MaxPSize", "MaxIPProp");
    }
    handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%10d%10d%10d\n", u32ChnId, "CBR", pstRcAttr->stAttrCbr.u32Gop,
                      pstRcAttr->stAttrCbr.u32BitRate / 1000, pstParam->s32IPQPDelta, pstParam->u32MaxQp, pstParam->u32MinQp,
                      pstParam->u32MaxIQp, pstParam->u32MinIQp, pstParam->u32MaxISize, pstParam->u32MaxPSize, pstParam->u32MaxIPProp);
}

static void _MI_VENC_DEBUG_DumpVbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_RcAttr_t *pstRcAttr, MI_VENC_ParamVbr_t *pstParam,
                                   MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%10s%10s%10s%11s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate",
                          "IPQPDelta", "MaxPQp", "MinPQp", "MaxIQp", "MinIQp", "MaxISize", "MaxPSize", "MaxIPProp", "ChangePos");
    }
    handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%10d%10d%10d%11d\n", u32ChnId, "VBR", pstRcAttr->stAttrVbr.u32Gop,
                      pstRcAttr->stAttrVbr.u32MaxBitRate / 1000, pstParam->s32IPQPDelta, pstParam->u32MaxQp, pstParam->u32MinQp,
                      pstParam->u32MaxIQp, pstParam->u32MinIQp, pstParam->u32MaxISize, pstParam->u32MaxPSize, pstParam->u32MaxIPProp,
                      pstParam->s32ChangePos);
}

static void _MI_VENC_DEBUG_DumpAvbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_RcAttr_t *pstRcAttr, MI_VENC_ParamAvbr_t *pstParam,
                                    MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%10s%12s%12s%9s%9s%10s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate",
                          "IPQPDelta", "MaxPQp", "MinPQp", "MaxIQp", "MinIQp", "ChangePos", "MinStPct", "MaxStillQp", "MotionSens",
                          "MaxISize", "MaxPSize", "MaxIPProp");
    }
    handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%11d%10d%12d%12d%9d%9d%10d\n", u32ChnId, "AVBR",
                      pstRcAttr->stAttrAvbr.u32Gop, pstRcAttr->stAttrAvbr.u32MaxBitRate / 1000, pstParam->s32IPQPDelta, pstParam->u32MaxQp,
                      pstParam->u32MinQp, pstParam->u32MaxIQp, pstParam->u32MinIQp, pstParam->s32ChangePos, pstParam->u32MinStillPercent,
                      pstParam->u32MaxStillQp, pstParam->u32MotionSensitivity, pstParam->u32MaxISize, pstParam->u32MaxPSize,
                      pstParam->u32MaxIPProp);
}

static void _MI_VENC_DEBUG_DumpCvbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_RcAttr_t *pstRcAttr, MI_VENC_ParamCvbr_t *pstParam,
                                    MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%5s%11s%11s%7s%7s%8s%8s%11s%10s%12s%12s%9s%9s%10s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate",
                          "IPQPDelta", "MaxPQp", "MinPQp", "MaxIQp", "MinIQp", "STTime", "LTTime", "LTMaxBitrate", "LTMinBitrate",
                          "MaxISize", "MaxPSize", "MaxIPProp");
    }
    handle.OnPrintOut(handle, "%5d%8s%5d%10dK%11d%7d%7d%8d%8d%11d%10d%12d%12d%9d%9d%10d\n", u32ChnId, "CVBR",
                      pstRcAttr->stAttrCvbr.u32Gop, pstRcAttr->stAttrCvbr.u32MaxBitRate / 1000, pstParam->s32IPQPDelta, pstParam->u32MaxQp,
                      pstParam->u32MinQp, pstParam->u32MaxIQp, pstParam->u32MinIQp, pstRcAttr->stAttrCvbr.u32ShortTermStatsTime,
                      pstRcAttr->stAttrCvbr.u32LongTermStatsTime, pstRcAttr->stAttrCvbr.u32LongTermMaxBitRate,
                      pstRcAttr->stAttrCvbr.u32LongTermMinBitRate, pstParam->u32MaxISize, pstParam->u32MaxPSize, pstParam->u32MaxIPProp);
}

static void _MI_VENC_DEBUG_DumpUbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_BOOL bHead)
{
    MI_VENC_AttrUbr_t *         pstUbr = &pstChnRes->stChnAttr.stRcAttr.stAttrUbr;
    MI_VENC_UserRcEncParam_t *pstEnc = &pstChnRes->stUserEncParam;

    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%5s%11s%7s%7s%9s%9s%12s%19s%12s\n", "ChnId", "RateCtl", "GOP", "MaxBitrate", "MaxQp", "MinQp",
                          "UbrMode", "FrameQp", "TargetBits", "bDropCurrentFrame", "bForceSkip");
    }
    handle.OnPrintOut(handle, "%5d%8s%5d%10dK%7d%7d%9d%9d%12d%19d%12d\n", u32ChnId, "UBR", pstUbr->u32Gop, pstUbr->u32MaxBitRate / 1000,
                      pstUbr->u32MaxQp, pstUbr->u32MinQp, pstUbr->eUbrMode, pstEnc->u8FrameQp, pstEnc->u32PicTargetBits,
                      pstEnc->bDropCurrentFrame, pstEnc->bForceSkip);
}

static void _MI_VENC_DEBUG_DumpJpegFixQp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, ST_JpeRcParams *pstRc, MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%9s\n", "ChnId", "RateCtl", "Qfactor");
    }
    handle.OnPrintOut(handle, "%5d%8s%9d\n", u32ChnId, "FixQP", pstRc->u8QFactor);
}

static void _MI_VENC_DEBUG_DumpJpegCbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, ST_JpeRcParams *pstRc, MI_VENC_ParamMjpegCbr_t *pstParam,
                                       MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%9s%12s%12s\n", "ChnId", "RateCtl", "Bitrate", "MaxQfactor", "MinQfactor");
    }
    handle.OnPrintOut(handle, "%5d%8s%8dK%12d%12d\n", u32ChnId, "CBR", pstRc->u32BitRate / 1000, pstParam->u32MaxQfactor,
                      pstParam->u32MinQfactor);
}

static void _MI_VENC_DEBUG_DumpJpegVbr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, ST_JpeRcParams *pstRc, MI_VENC_ParamMjpegVbr_t *pstParam,
                                       MI_BOOL bHead)
{
    if (bHead)
    {
        handle.OnPrintOut(handle, "%5s%8s%9s%12s%12s%11s\n", "ChnId", "RateCtl", "Bitrate", "MaxQfactor", "MinQfactor", "ChangePos");
    }
    handle.OnPrintOut(handle, "%5d%8s%8dK%12d%12d%11d\n", u32ChnId, "VBR", pstRc->u32BitRate / 1000, pstParam->u32MaxQfactor,
                      pstParam->u32MinQfactor, pstParam->s32ChangePos);
}

static VENC_DBG_RcGroup_e _MI_VENC_DEBUG_GetRcGroup(MI_VENC_RcMode_e eRcMode)
{
    if (eRcMode < E_MI_VENC_RC_MODE_H264CBR || eRcMode >= E_MI_VENC_RC_MODE_MAX)
    {
        return E_VENC_DBG_RC_NONE;
    }
    return g_au8RcGroup[eRcMode];
}

static void _MI_VENC_DEBUG_DumpChnRc(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes,
                                     VENC_DBG_RcGroup_e eGroup, MI_BOOL bHead)
{
    MI_VENC_RcAttr_t *pstRcAttr = &pstChnRes->stChnAttr.stRcAttr;
    ST_JpeRcParams *  pstJpeRc  = &pstChnRes->stJpeUserParams.stJpeRcParams;
    MI_VENC_RcParam_t stRcParam;
    MI_S32            s32Ret;

    CamOsMemset(&stRcParam, 0, sizeof(stRcParam));
    if (eGroup == E_VENC_DBG_RC_FIXQP)
    {
        _MI_VENC_DEBUG_DumpFixQp(handle, u32ChnId, pstRcAttr, bHead);
        return;
    }
    if (eGroup == E_VENC_DBG_RC_JPEG_FIXQP)
    {
        _MI_VENC_DEBUG_DumpJpegFixQp(handle, u32ChnId, pstJpeRc, bHead);
        return;
    }

    s32Ret = _MI_VENC_DEBUG_GetOps()->mi_venc_impl_GetParamRcAdvance(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                                                     pstRcAttr->eRcMode, &stRcParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(547, "dev%u chn%u get param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    }
    switch (eGroup)
    {
        case E_VENC_DBG_RC_CBR:
            _MI_VENC_DEBUG_DumpCbr(handle, u32ChnId, pstRcAttr, &stRcParam.stParamCbr, bHead);
            break;
        case E_VENC_DBG_RC_VBR:
            _MI_VENC_DEBUG_DumpVbr(handle, u32ChnId, pstRcAttr, &stRcParam.stParamVBR, bHead);
            break;
        case E_VENC_DBG_RC_AVBR:
            _MI_VENC_DEBUG_DumpAvbr(handle, u32ChnId, pstRcAttr, &stRcParam.stParamAvbr, bHead);
            break;
        case E_VENC_DBG_RC_CVBR:
            _MI_VENC_DEBUG_DumpCvbr(handle, u32ChnId, pstRcAttr, &stRcParam.stParamCvbr, bHead);
            break;
        case E_VENC_DBG_RC_UBR:
            _MI_VENC_DEBUG_DumpUbr(handle, u32ChnId, pstChnRes, bHead);
            break;
        case E_VENC_DBG_RC_JPEG_CBR:
            _MI_VENC_DEBUG_DumpJpegCbr(handle, u32ChnId, pstJpeRc, &stRcParam.stParamMjpegCbr, bHead);
            break;
        case E_VENC_DBG_RC_JPEG_VBR:
            _MI_VENC_DEBUG_DumpJpegVbr(handle, u32ChnId, pstJpeRc, &stRcParam.stParamMjpegVbr, bHead);
            break;
        default:
            break;
    }
}

static MI_BOOL _MI_VENC_DEBUG_DumpChnRoi(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_BOOL bHead)
{
    MI_VENC_RoiCfg_t *pstRoi = pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg;
    MI_U32            i;

    for (i = 0; i < ARRAY_SIZE(pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg); i++, pstRoi++)
    {
        if (pstRoi->bEnable != TRUE || pstRoi->stRect.u32Width == 0)
        {
            continue;
        }
        if (bHead)
        {
            handle.OnPrintOut(handle, "%5s%10s%10s%10s%10s%10s\n", "ChnId", "RoiIdx", "RoiX", "RoiY", "RoiW", "RoiH");
            bHead = FALSE;
        }
        handle.OnPrintOut(handle, "%5d%10d%10d%10d%10d%10d\n", u32ChnId, i, pstRoi->stRect.u32Left, pstRoi->stRect.u32Top,
                          pstRoi->stRect.u32Width, pstRoi->stRect.u32Height);
    }
    return bHead;
}

static void _MI_VENC_DEBUG_DumpChnDelay(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U32 u32ChnId)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstDelay;

    handle.OnPrintOut(handle, "----------------------------chn%u pipeline delay in us----------------------------\n", u32ChnId);
    handle.OnPrintOut(handle, "%20s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
    pstDelay = &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->astContentPipeDelayInUS[0];
    handle.OnPrintOut(handle, "%20s%15lld%15lld%15lld%15lld\n", _MI_VENC_IMPL_ActionName(), pstDelay->u64MinTimeInUS,
                      pstDelay->u64MaxTimeInUS, pstDelay->u64AvgTimeInUS, pstDelay->u64DiffTimeInUS);
}

static void _MI_VENC_DEBUG_DumpChnFlow(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U32 u32ChnId, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstIntvl;
    const char *                  szName;
    MI_U32                        i;

    handle.OnPrintOut(handle, "------------------chn%d flow stat time interval in us---------------------\n", pstChnRes->u32ChnId);
    handle.OnPrintOut(handle, "%50s%13s%13s%13s%13s%13s\n", "Flow", "Min", "Max", "Avg", "Cur", "StatCnt");
    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        szName   = _MI_VENC_IMPL_GetFlowNameById(i);
        pstIntvl = &_MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->astFlowStatTimeIntvl[i];
        handle.OnPrintOut(handle, "%50s%13lld%13lld%13lld%13lld%13lld\n", szName, pstIntvl->u64MinTimeInUS, pstIntvl->u64MaxTimeInUS,
                          pstIntvl->u64AvgTimeInUS, pstIntvl->u64DiffTimeInUS, pstIntvl->u64StatCnt);
    }
}

static MI_S32 _MI_VENC_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 i;
    MI_U32                 eGroup;
    MI_BOOL                bHead;

    if (pstDevRes == NULL)
    {
        DBG_ERR(267, "dev%u is not created.\n", u8DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "\n------------------------------- VENC%2d CHN info -------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%5s%7s%7s%15s%16s%13s%15s%17s\n", "ChnId", "DevId", "Start", "IsrBufFullCnt", "IsrSliceDoneCnt",
                      "IsrReEncCnt", "UseReceiveCnt", "ReceiveFrameCnt");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes != NULL)
        {
            _MI_VENC_DEBUG_DumpChnIsr(handle, i, pstChnRes);
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    handle.OnPrintOut(handle, "%5s%8s%6s%9s%13s%8s%9s%9s%9s%9s%8s%8s", "ChnId", "EnPred", "Base", "Enhance", "MaxStreamCnt", "Fps1s",
                      "Fps10s", "Kbps1s", "Kbps10s", "KbpsGop", "lastQp", "Except");
    handle.OnPrintOut(handle, "\n");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes != NULL)
        {
            _MI_VENC_DEBUG_DumpChnStat(handle, i, pstChnRes);
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    handle.OnPrintOut(handle, "%5s%7s%9s%11s%12s%11s%5s%5s%7s%7s%9s%10s\n", "ChnId", "CODEC", "Profile", "Width-User", "Height-User",
                      "SrcFrmRate", "MaxW", "MaxH", "QpMap", "AbsQp", "ModeMap", "DeBreath");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes != NULL)
        {
            _MI_VENC_DEBUG_DumpChnAttr(handle, i, pstChnRes);
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    for (eGroup = 0; eGroup < E_VENC_DBG_RC_NUM; eGroup++)
    {
        bHead = TRUE;
        for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
        {
            pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
            if (pstChnRes == NULL)
            {
                continue;
            }
            if (_MI_VENC_DEBUG_GetRcGroup(pstChnRes->stChnAttr.stRcAttr.eRcMode) == eGroup)
            {
                _MI_VENC_DEBUG_DumpChnRc(handle, i, pstChnRes, eGroup, bHead);
                bHead = FALSE;
            }
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    bHead = TRUE;
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes == NULL)
        {
            continue;
        }
        if (bHead)
        {
            handle.OnPrintOut(handle, "%5s%14s%15s%15s\n", "ChnId", "SuperFrmMode", "SuperIBitsThr", "SuperPBitsThr");
            bHead = FALSE;
        }
        handle.OnPrintOut(handle, "%5d%14d%15d%15d\n", i, pstChnRes->stSuperFrame.eSuperFrmMode,
                          pstChnRes->stSuperFrame.u32SuperIFrmBitsThr, pstChnRes->stSuperFrame.u32SuperPFrmBitsThr);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    bHead = TRUE;
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes != NULL)
        {
            bHead = _MI_VENC_DEBUG_DumpChnRoi(handle, i, pstChnRes, bHead);
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes != NULL)
        {
            if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, i)->bEnableFlowStat)
            {
                _MI_VENC_DEBUG_DumpChnDelay(handle, u8DevId, i);
            }
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }

    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes != NULL)
        {
            if (_MI_VENC_DEBUG_GetChnInfo(u8DevId, i)->bEnableFlowStat)
            {
                _MI_VENC_DEBUG_DumpChnFlow(handle, u8DevId, i, pstChnRes);
            }
            _MI_VENC_DEBUG_UnlockChn(pstChnRes);
        }
    }
    return MI_SUCCESS;
}

static const char *_MI_VENC_DEBUG_GetPixelName(MI_SYS_PixelFormat_e ePixel)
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
        DBG_ERR(953, "dev%u is not created.\n", u8DevId);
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
                          pstChnRes->u32DropForBufFull, pstChnRes->u32DropForFrc, pstChnRes->u32DropForNoEs, pstChnRes->u32DropForNoYuv,
                          pstChnRes->u32DropForDebug, pstChnRes->u32InBlockCnt, pstChnRes->u8ProcDropOutputPos,
                          pstChnRes->u8ProcBlockPos);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *  pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_SYS_RingPool_Record_t stRecord;
    MI_U32                   i;

    if (pstDevRes == NULL)
    {
        DBG_ERR(1068, "dev%u is not created.\n", u8DevId);
        return MI_ERR_VENC_UNEXIST;
    }

    handle.OnPrintOut(handle, "\n---------------------------- OutputPort of dev:%2d -----------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%5s%8s%7s%7s%9s%15s%15s%15s%15s%19s\n", "ChnId", "Port0En", "YuvW", "YuvH", "QueryCnt", "GetStreamCnt",
                      "RlsStreamCnt", "PollReadyCnt", "PollFailCnt", "InternalRlsCnt");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes == NULL)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%8d%7d%7d%9d%15d%15d%15d%15d%19d\n", i, pstChnRes->bOutPortEn, pstChnRes->stOutPortParam.u32Width,
                          pstChnRes->stOutPortParam.u32Height, pstChnRes->u32QueryCnt, pstChnRes->u32GetStreamCnt,
                          pstChnRes->u32RlsStreamCnt, pstChnRes->u32PollReadyCnt, pstChnRes->u32PollFailCnt, pstChnRes->u32InternalRlsCnt);
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }

    handle.OnPrintOut(handle, "%5s%9s%13s%10s%10s%8s%10s%9s%9s%10s%11s%10s%15s\n", "ChnId", "BufSize", "MinAllocSize", "bByFrame",
                      "FrameCnt", "YuvCnt", "TotalCnt", "DropCnt", "DropPos", "ReEncCnt", "UnreadCnt", "TotalCnt", "UsrLockedCnt");
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_DEBUG_LockChn(pstDevRes, u8DevId, i);
        if (pstChnRes == NULL)
        {
            continue;
        }
        CamOsMemset(&stRecord, 0, sizeof(stRecord));
        if (pstChnRes->hRingPoolHandle != NULL)
        {
            g_mi_sys_internal_apis.mi_sys_RingPool_GetRingPoolTotalSpace(pstChnRes->hRingPoolHandle, &stRecord);
            g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, 0,
                                                                      &pstChnRes->u32RingBufUnreadCount);
            g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, 0,
                                                                     &pstChnRes->u32RingBufTotalCount);
        }
        handle.OnPrintOut(handle, "%5d%9d%13d%10d%10d%8d%10d%9d%9d%10d%11d%10d%15d\n", i, stRecord.u32Length, pstChnRes->u32MinAllocSize,
                          pstChnRes->stCtx.bByFrame, pstChnRes->u32OutFrameCnt, pstChnRes->u32OutYuvCnt, pstChnRes->u32OutTotalCnt,
                          pstChnRes->u32OutDropCnt, pstChnRes->u8ProcRewindPos, pstChnRes->u32ReEncCnt, pstChnRes->u32RingBufUnreadCount,
                          pstChnRes->u32RingBufTotalCount, CamOsAtomicRead(&pstChnRes->StreamRefCnt));
        _MI_VENC_DEBUG_UnlockChn(pstChnRes);
    }
    return MI_SUCCESS;
}

static MI_VENC_CORE_ChnRes_t *_MI_VENC_DEBUG_ArgChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 *pu8Arg)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = NULL;
    MI_U32                 u32ChnId;

    if (MI_DEBUG_ParseNum((char *)pu8Arg, MI_VENC_DEBUG_CHN_NUM - 1, &u32ChnId))
    {
        pstChnRes = _MI_VENC_DEBUG_GetDevRes(u8DevId)->pastChnRes[u32ChnId];
    }
    if (pstChnRes == NULL || !pstChnRes->bCreate || _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId) == NULL)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%s not created error\n", u8DevId, pu8Arg);
        return NULL;
    }
    return pstChnRes;
}

static MI_VENC_DEBUG_DbgFsChnInfo_t *_MI_VENC_DEBUG_ArgChnInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 *pu8Arg)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = _MI_VENC_DEBUG_ArgChn(handle, u8DevId, pu8Arg);

    return pstChnRes != NULL ? _MI_VENC_DEBUG_GetChnInfo(u8DevId, pstChnRes->u32ChnId) : NULL;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32Num;

    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], S32_MAX, &u32Num))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DumpIn = 0;
    if (!MI_DEBUG_CopyPath(pstChnInfo->szDumpInPath, VENC_DBG_PATH_LEN, (char *)argv[3]))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DumpIn = u32Num;
    CamOsPrintf("dump dev%d chn%s %d input frames to %s\n", u8DevId, argv[1], u32Num, pstChnInfo->szDumpInPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32EncSize = 0;
    MI_U32 u32Num;

    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], S32_MAX, &u32Num)
        || (argc > 4 && !MI_DEBUG_ParseNum((char *)argv[4], U32_MAX, &u32EncSize)))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DumpBigIn = 0;
    if (!MI_DEBUG_CopyPath(pstChnInfo->szDumpBigInPath, VENC_DBG_PATH_LEN, (char *)argv[3]))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (argc > 4)
    {
        pstChnInfo->u32DumpBigInEncSize = u32EncSize;
    }
    pstChnInfo->s32DumpBigIn = u32Num;
    CamOsPrintf("dump dev%d chn%s %d input frames with more than %d encoded bytes to %s\n", u8DevId, argv[1], u32Num,
                pstChnInfo->u32DumpBigInEncSize, pstChnInfo->szDumpBigInPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *       pstChnRes = _MI_VENC_DEBUG_ArgChn(handle, u8DevId, argv[1]);
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_U64                        u64Pts     = 0;
    MI_U32                        u32FromIdr = 1;
    MI_U32                        u32Num;
    MI_S32                        s32Len;

    if (pstChnRes == NULL || argv[3][0] != '/' || !MI_DEBUG_ParseNum((char *)argv[2], S32_MAX, &u32Num)
        || (argc > 4 && !MI_DEBUG_ParseNum((char *)argv[4], 1, &u32FromIdr)))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo             = _MI_VENC_DEBUG_GetChnInfo(u8DevId, pstChnRes->u32ChnId);
    pstChnInfo->s32DumpOut = 0;
    s32Len = CamOsSnprintf(pstChnInfo->szDumpOutPath, VENC_DBG_PATH_LEN, "%s/output_dev%dchn%02d_fmt%u_pts", argv[3], u8DevId,
                           pstChnRes->u32ChnId, pstChnRes->eInputFormat);
    if (s32Len < VENC_DBG_PATH_LEN && _MI_VENC_DEBUG_GetOps()->mi_venc_impl_IsH26xDevice(u8DevId))
    {
        g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
        s32Len += CamOsSnprintf(&pstChnInfo->szDumpOutPath[s32Len], VENC_DBG_PATH_LEN - s32Len, "%llu.es", u64Pts);
    }
    if (s32Len >= VENC_DBG_PATH_LEN)
    {
        handle.OnPrintOut(handle, "[ERROR] the path is too long\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->bStartDumpOut = !u32FromIdr;
    pstChnInfo->s32DumpOut    = u32Num;
    CamOsPrintf("dump dev%d chn%d %d output frames %s to %s\n", u8DevId, pstChnRes->u32ChnId, u32Num, u32FromIdr ? "from the next IDR" : "now",
                pstChnInfo->szDumpOutPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32Num;

    if (!_MI_VENC_DEBUG_GetOps()->mi_venc_impl_IsH26xDevice(u8DevId))
    {
        handle.OnPrintOut(handle, "[ERROR] u32DevId:%d is not support QpMap\n", u8DevId);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], S32_MAX, &u32Num))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DumpCustMap = 0;
    if (!MI_DEBUG_CopyPath(pstChnInfo->szDumpCustMapPath, VENC_DBG_PATH_LEN, (char *)argv[3]))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DumpCustMap = u32Num;
    CamOsPrintf("dump dev%d chn%s QpMap path[%s], times:%d\n", u8DevId, argv[1], pstChnInfo->szDumpCustMapPath, u32Num);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_SetDrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 **argv, MI_BOOL bInput)
{
    MI_BOOL                       bAll  = !strcmp((char *)argv[1], "a");
    MI_BOOL                       bDrop = !strcmp((char *)argv[2], "d");
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        i;

    if (!bDrop && strcmp((char *)argv[2], "r"))
    {
        handle.OnPrintOut(handle, "[ERROR] [%s] is not d (drop) or r (release)\n", argv[2]);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes = bAll ? NULL : _MI_VENC_DEBUG_ArgChn(handle, u8DevId, argv[1]);
    if (!bAll && pstChnRes == NULL)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    for (i = 0; i < MI_VENC_DEBUG_CHN_NUM; i++)
    {
        pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, i);
        if (pstChnInfo == NULL || (!bAll && i != pstChnRes->u32ChnId))
        {
            continue;
        }
        if (bInput)
        {
            pstChnInfo->bDropInputTask = bDrop;
        }
        else
        {
            pstChnInfo->bDropOutputTask = bDrop;
        }
    }
    CamOsPrintf("dev%d chn[%s] %s %s\n", u8DevId, argv[1], bInput ? "input" : "stream", bDrop ? "droped" : "released");
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_VENC_DEBUG_SetDrop(handle, u8DevId, argv, FALSE);
}

static MI_S32 _MI_VENC_DEBUG_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_VENC_DEBUG_SetDrop(handle, u8DevId, argv, TRUE);
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32Level;

    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], 2, &u32Level))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DbgSupFrm = u32Level;
    CamOsPrintf("chn%s set super frame debug level: %d\n", argv[1], u32Level);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32Level;

    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], 2, &u32Level))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->s32DbgFrmLost = u32Level;
    CamOsPrintf("chn%s set frame lost debug level: %d\n", argv[1], u32Level);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsDevInfo_t *pstDevInfo = _MI_VENC_DEBUG_GetDevInfo(u8DevId);
    MI_U32 u32Enable;

    if (pstDevInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable) || (u32Enable && argc < 3))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstDevInfo->s32EnableRunShellScriptWhenHang = 0;
    if (u32Enable && !MI_DEBUG_CopyPath(pstDevInfo->szShellScriptAbsolutePath, VENC_DBG_PATH_LEN, (char *)argv[2]))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstDevInfo->s32EnableRunShellScriptWhenHang = u32Enable;
    CamOsPrintf("s32EnableRunShellScriptWhenHang[%u] path[%s]\n", u32Enable, pstDevInfo->szShellScriptAbsolutePath);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsDevInfo_t *pstDevInfo = _MI_VENC_DEBUG_GetDevInfo(u8DevId);
    MI_U32 u32Enable;

    if (pstDevInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[1], 2, &u32Enable))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (u32Enable < 2)
    {
        pstDevInfo->s32EnableRecover = u32Enable;
    }
    CamOsPrintf("s32EnableRecover[%u]\n", pstDevInfo->s32EnableRecover);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcForceReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32Count = VENC_FORCE_RESET_CNT;
    MI_U32 u32Enable;

    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], 1, &u32Enable)
        || (argc > 3 && (!MI_DEBUG_ParseNum((char *)argv[3], S32_MAX, &u32Count) || !u32Count)))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (argc > 3 || !pstChnInfo->u32ForceResetCriticalCount)
    {
        pstChnInfo->u32ForceResetCriticalCount = u32Count;
    }
    pstChnInfo->bForceReset = u32Enable;
    CamOsPrintf("dev%u chn%s force_reset:%u frame_cnt:%u\n", u8DevId, argv[1], u32Enable, pstChnInfo->u32ForceResetCriticalCount);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcUseRingRef(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_ModuleParam_t *pstModParam = _MI_VENC_DEBUG_GetOps()->mi_venc_impl_ModuleParamGetHandle();
    MI_BOOL                bOn         = FALSE;

    if (!MI_DEBUG_ParseOnOff((char *)argv[1], &bOn))
    {
        handle.OnPrintOut(handle, "[ERROR] unsupport use_ring_ref param:%s\n", argv[1]);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstModParam->use_ring_ref = bOn;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcLoadModParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_VENC_DEBUG_GetOps()->mi_venc_impl_ModuleParamInit();
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *       pstChnRes = _MI_VENC_DEBUG_ArgChn(handle, u8DevId, argv[1]);
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_U32                        u32Enable;

    if (pstChnRes == NULL || (argc > 2 && !MI_DEBUG_ParseNum((char *)argv[2], 1, &u32Enable)))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, pstChnRes->u32ChnId);
    if (argc > 2)
    {
        pstChnInfo->bEnableDumpRecordInfo = u32Enable;
    }
    CamOsPrintf("show dev%u chn%u bEnableDumpRecordInfo:%u output stream info\n", u8DevId, pstChnRes->u32ChnId,
                pstChnInfo->bEnableDumpRecordInfo);
    if (pstChnRes->hRingPoolHandle != NULL)
    {
        g_mi_sys_internal_apis.mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo = _MI_VENC_DEBUG_ArgChnInfo(handle, u8DevId, argv[1]);
    MI_U32 u32Enable;

    if (pstChnInfo == NULL || !MI_DEBUG_ParseNum((char *)argv[2], 1, &u32Enable))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnInfo->bEnableFlowStat = u32Enable;
    CamOsPrintf("chn%s set flow stat:%d\n", argv[1], u32Enable);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Value;

    if (!strcmp("-g", (char *)argv[1]) || !strcmp("get", (char *)argv[1]))
    {
        handle.OnPrintOut(handle, "dev:%d show_all=%d\n", u8DevId, g_s32ShowAllDev);
        return MI_SUCCESS;
    }
    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Value))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    g_s32ShowAllDev = u32Value;
    handle.OnPrintOut(handle, "dev:%d set show_all to %d\n", u8DevId, g_s32ShowAllDev);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_OutputDebugReg(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32    au32Max[] = {2, VENC_MONITER_MS_MAX};
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(0);
    MI_U32                 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32                 i;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (au32Val[0] && (pstDevRes == NULL || !pstDevRes->bInit))
    {
        handle.OnPrintOut(handle, "[ERROR] dev:0 not created error\n");
        return MI_ERR_VENC_UNEXIST;
    }
    if (au32Val[0] == 2)
    {
        _MI_VENC_DEBUG_GetOps()->VencResetFirmware(pstDevRes->hHalDev);
        for (i = 1; i <= 4; i++)
        {
            CamOsPrintf(KERN_DEBUG "%d times\n", i);
            _MI_VENC_DEBUG_MultiRingDumpEntry();
        }
        return MI_SUCCESS;
    }
    MI_DEBUG_UnRegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput);
    if (au32Val[0] && MI_DEBUG_RegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput, NULL, au32Val[1]))
    {
        handle.OnPrintOut(handle, "[ERROR] the monitor did not start\n");
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    _MI_VENC_DEBUG_GetOps()->VencProcWriteMultiRingEntryLog(NULL, au32Val[0]);
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astVencCmd[] = {
    {"dump_in", "[chn] [frame_num] [path]", 3, _MI_VENC_DEBUG_ProcDumpIn},
    {"dump_in_big", "[chn] [frame_num] [path] [enc_size_threshold]", 3, _MI_VENC_DEBUG_ProcDumpInBig},
    {"dump_out", "[chn] [frame_num] [path] [from_idr]", 3, _MI_VENC_DEBUG_ProcDumpOut},
    {"show_all", "[0/1/get](0:only this device, 1:all devices)", 1, _MI_VENC_DEBUG_ProcShowAll},
    {"drop_out", "[chn, or a for all] [d(drop)/r(release)]", 2, _MI_VENC_DEBUG_ProcDropOut},
    {"drop_in", "[chn, or a for all] [d(drop)/r(release)]", 2, _MI_VENC_DEBUG_ProcDropIn},
    {"dbg_supfrm", "[chn] [level](0:none 1:warn 2:info)", 2, _MI_VENC_DEBUG_ProcDbgSupFrm},
    {"dbg_frmlost", "[chn] [level](0:none 1:warn 2:info)", 2, _MI_VENC_DEBUG_ProcDbgFrmLost},
    {"dump_map", "[chn] [times] [path]", 3, _MI_VENC_DEBUG_ProcDumpCustMap},
    {"run_sh", "[enable] [script path](run the script when the encoder hangs)", 1, _MI_VENC_DEBUG_ProcEnableRunSh},
    {"en_recover", "[0/1, 2 to show](recover when the encoder hangs)", 1, _MI_VENC_DEBUG_ProcEnableRecover},
    {"show_out", "[chn] [enable]", 1, _MI_VENC_DEBUG_ProcShowOutInfo},
    {"flow_stat", "[chn] [enable]", 2, _MI_VENC_DEBUG_ProcFlowStat},
    {"force_reset", "[chn] [enable] [frame_cnt]", 2, _MI_VENC_DEBUG_ProcForceReset},
    {"use_ring_ref", "[on/off]", 1, _MI_VENC_DEBUG_ProcUseRingRef},
    {"load_modparam", "", 0, _MI_VENC_DEBUG_ProcLoadModParam},
    {"loop_output_reg", "[0:stop 1:multi ring 2:stop riscv and show the entries] [interval ms]", 2, _MI_VENC_DEBUG_OutputDebugReg},
};

static MI_S32 _MI_VENC_DEBUG_ExecDbgCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);

    if (pstDevRes == NULL || !pstDevRes->bInit)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d not created error\n", u8DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    return MI_DEBUG_RunCmd(g_astVencCmd, ARRAY_SIZE(g_astVencCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stVencOps = {
    .OnDumpDevAttr       = _MI_VENC_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr   = _MI_VENC_DEBUG_OnDumpChannelAttr,
    .OnDumpInputPortAttr = _MI_VENC_DEBUG_OnDumpInputPortAttr,
    .OnDumpOutPortAttr   = _MI_VENC_DEBUG_OnDumpOutPortAttr,
    .OnExecCmd           = _MI_VENC_DEBUG_ExecDbgCmd,
    .OnDbgHalInit        = HalVencProcInit,
    .OnDbgHalDeInit      = HalVencProcDeInit,
};

void MI_DEBUG_Venc_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_VENC, "venc", &g_stVencOps, (void ***)&g_ppstVencModuleParam);
}

void MI_DEBUG_Venc_DeInit(void)
{
    MI_DEBUG_UnRegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput);
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VENC);
    CamOsPrintf("mi venc debug deinit success\n");
}
