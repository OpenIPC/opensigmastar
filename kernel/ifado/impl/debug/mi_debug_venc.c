#include "cam_os_wrapper.h"
#include "mi_debug.h"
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

static mi_sys_ModuleDevProcfsOps_t *g_pstVencDevProcfsOps;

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
    {E_MI_VENC_FLOW_ID_START, NULL},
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

static const char g_szHelpLoadModParam[] =
    "\nuse to load module params\n";

static const char g_szHelpUseRingRef[] =
    "\nuse to set on/off mhal inplace mode\n"
    "param: use_ring_ref on/off\n"
    "For example:\n"
    "enable:echo use_ring_ref on > /proc/mi_modules/mi_venc/mi_venc0\n"
    "disable:echo use_ring_ref off > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpOutReg[] =
    "\n output debug reg will create a thread loop output cowork register value\n"
    "param:loop_output_reg $num $ms_interval\n"
    "$num = 0 means stop all monitor\n"
    "$num = 1 means multi ring\n"
    "$num = 2 means riscv stop then output entry info\n"
    "$num = ? TODO\n"
    "For example:\n"
    "echo loop_output_reg 1 300 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpForceReset[] =
    "\nforce to reset for trigger mi timeout reset flow each specified frame count\n"
    "param: force_reset $channel $enable $frame_cnt\n"
    "For example:\n"
    "enable:echo force_reset 0 1 30 > /proc/mi_modules/mi_venc/mi_venc0\n"
    "disable:echo force_reset 0 0 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpFlowStat[] =
    "\ncontrol channel function stat info\n"
    "param: flow_stat $channel_num $enable\n"
    "$enable range:0->disable 1->enable\n"
    "For example:\n"
    "echo flow_stat 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpShowOut[] =
    "\nshow output stream info\n"
    "param:show_out $channel_num [$enable]\n"
    "For example:\n"
    "echo show_out 0 > /proc/mi_modules/mi_venc/mi_venc0\n"
    "echo show_out 0 1 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpRecover[] =
    "\nEnable to recover when hang\n"
    "param: en_recover $is_enable\n"
    "For example:\n"
    "enable:echo en_recover 1 > /proc/mi_modules/mi_venc/mi_venc0\n"
    "disable:echo en_recover 0 > /proc/mi_modules/mi_venc/mi_venc0\n"
    "show:echo en_recover 2 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpFrmLost[] =
    "\nSet debug level for frame lost flow\n"
    "param: dbg_frmlost $channel_num $debug_level\n"
    "$debug_level range:0.none 1.warn 2.info\n"
    "For example:\n"
    "echo dbg_frmlost 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpSupFrm[] =
    "\nSet debug level for super frame flow\n"
    "param: dbg_supfrm $channel_num $debug_level\n"
    "$debug_level range:0.none 1.warn 2.info\n"
    "For example:\n"
    "echo dbg_supfrm 0 2 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpDropIn[] =
    "\ndrop the corresponding channel input task: drop_in $channel_num d\n"
    "For example:echo drop_in 0 d > /proc/mi_modules/mi_venc/mi_venc0\n"
    "\nrelease the corresponding channel input task: drop_in $channel_num r\n"
    "For example:echo drop_in 0 r > /proc/mi_modules/mi_venc/mi_venc0\n"
    "\ndrop the whole channel input task: drop_in a d\n"
    "For example:echo drop_in a d > /proc/mi_modules/mi_venc/mi_venc0\n"
    "\nrelease the whole channel input task: drop_in a r\n"
    "For example:echo drop_in a r > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpDropOut[] =
    "\ndrop the corresponding channel output task: drop_stream $channel_num d\n"
    "For example:echo drop_out 0 d > /proc/mi_modules/mi_venc/mi_venc0\n"
    "\nrelease the corresponding channel output task: drop_out $channel_num r\n"
    "For example:echo drop_out 0 r > /proc/mi_modules/mi_venc/mi_venc0\n"
    "\ndrop the whole channel output task: drop_out a d\n"
    "For example:echo drop_out a d > /proc/mi_modules/mi_venc/mi_venc0\n"
    "\nrelease the whole channel output task: drop_out a r\n"
    "For example:echo drop_out a r > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpRunSh[] =
    "\nEnable to run shell scripts when hang\n"
    "param: run_sh $is_enable $sh_path\n"
    "For example:\n"
    "enable:echo run_sh 1 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n"
    "disable:echo run_sh 0 /mnt/dump_mhal_venc_status_hook.sh > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpCustMap[] =
    "\nparam:dump_map $channel_num $dump_times $dump_path\n"
    "For example:\n"
    "echo dump_map 0 1 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpDumpIn[] =
    "\ndump input buffer\n"
    "param:dump_in $channel_num $frame_num $dump_path\n"
    "For example:\n"
    "echo dump_in 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpDumpOut[] =
    "\ndump output stream\n"
    "param:dump_out $channel_num $frame_num $dump_path [$dump_from_idr]\n"
    "For example:\n"
    "h264/h265:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n"
    "jpeg:echo dump_out 0 100 /mnt > /proc/mi_modules/mi_venc/mi_venc8\n";

static const char g_szHelpDumpInBig[] =
    "\nparam:dump_in_big $channel_num $frame_num $dump_path [$enc_size_threshold]\n"
    "For example:\n"
    "echo dump_in_big 0 10 /mnt > /proc/mi_modules/mi_venc/mi_venc0\n"
    "or echo dump_in_big 0 10 /mnt 100000 > /proc/mi_modules/mi_venc/mi_venc0\n";

static const char g_szHelpShowAll[] =
    "param:show_all [0-1]\n"
    "\t 0:Show only requested device info.\n"
    "\t 1:Show all used device info. (with created channels)\n"
    "For example:\n"
    "echo show_all 1 > /proc/mi_modules/mi_venc/mi_venc0\n";

static MI_VENC_CORE_DevRes_t *_MI_VENC_DEBUG_GetDevRes(MI_U32 u32DevId)
{
    return (*g_ppstVencModuleParam)->pstVencModuleRes->pastDevRes[u32DevId];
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

static void _MI_VENC_DEBUG_MultiRingSelectEntry(MI_U32 u32Entry)
{
    U_RING_ENTRY_CTRL_REG   uCtrl;
    U_RING_ENTRY_STATUS_REG uStatus;

    uCtrl.u32Value              = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL);
    uCtrl.reg_ring_entry_sel    = u32Entry;
    uCtrl.reg_wdma_cnt_done_clr = 1;
    VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL) = uCtrl.u32Value;
    do
    {
        uStatus.u32Value = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_STATUS);
    } while (uStatus.reg_wdma_cnt_done);

    uCtrl.u32Value          = uStatus.u32Value;
    uCtrl.reg_wdma_cnt_trig = 1;
    VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_CTRL) = uCtrl.u32Value;
    do
    {
        uStatus.u32Value = VENC_DBG_REG32(BANK_VEN_RING1, REG_RING_ENTRY_STATUS);
    } while (uStatus.reg_wdma_cnt_done);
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
    if (eFlowId >= ARRAY_SIZE(g_astFlowInfo))
    {
        DBG_ERR(120, "invalid flow id:%d\n", eFlowId);
        MI_SYS_Proc_BugOn(121);
        return NULL;
    }
    return g_astFlowInfo[eFlowId].szName;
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
        handle.OnPrintOut(handle, "%9d", pstDevRes->u32BufFullIsrCnt);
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
                          pstChnRes->u32DropForBufFull, pstChnRes->u32DropForFrc, pstChnRes->u32DropForNoYuv, pstChnRes->u32DropForNoEs,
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

static MI_BOOL _MI_VENC_DEBUG_IsHelp(MI_U8 *szArg1)
{
    if (szArg1 == NULL)
    {
        return FALSE;
    }
    return CamOsStrncmp("-h", (char *)szArg1, 3) == 0 || CamOsStrncmp("help", (char *)szArg1, 5) == 0;
}

static MI_BOOL _MI_VENC_DEBUG_NeedHelp(MI_VENC_DEBUG_DbgFsCmd_t *pstCmd, MI_U8 u8OptArgc, MI_U8 argc, MI_U8 **argv)
{
    MI_U8 u8MaxArgc = pstCmd != NULL ? pstCmd->u8MaxArgc : 1;

    if (argc != u8MaxArgc && argc != u8MaxArgc - u8OptArgc)
    {
        return TRUE;
    }
    return argc > 1 && _MI_VENC_DEBUG_IsHelp(argv[1]);
}

static MI_S32 _MI_VENC_DEBUG_ParseChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 *szArg, MI_U32 *pu32ChnId,
                                      MI_VENC_CORE_ChnRes_t **ppstChnRes)
{
    CamOsSscanf((char *)szArg, "%d", pu32ChnId);
    if (*pu32ChnId >= MI_VENC_DEBUG_CHN_NUM)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d chn:%d error\n", u8DevId, *pu32ChnId);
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
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpIn, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpDumpIn);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSscanf((char *)argv[2], "%d", &pstChnInfo->s32DumpIn);
    if (pstChnInfo->s32DumpIn > 0)
    {
        CamOsPrintf("[%s %d]dump chn%d %d input frames\n", __FUNCTION__, 1283, u32ChnId, pstChnInfo->s32DumpIn);
    }
    CamOsMemset(pstChnInfo->szDumpInPath, 0, VENC_DBG_PATH_LEN);
    CamOsSnprintf(pstChnInfo->szDumpInPath, VENC_DBG_PATH_LEN, "%s", argv[3]);
    CamOsPrintf("[%s %d]dump dev%d chn%d output path[%s]\n", __FUNCTION__, 1288, u8DevId, u32ChnId, pstChnInfo->szDumpInPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpInBig(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpInBig, 1, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpDumpInBig);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSscanf((char *)argv[2], "%d", &pstChnInfo->s32DumpBigIn);
    if (pstChnInfo->s32DumpBigIn > 0)
    {
        CamOsPrintf("[%s %d]dump chn%d %d big input frames\n", __FUNCTION__, 1704, u32ChnId, pstChnInfo->s32DumpBigIn);
    }
    CamOsMemset(pstChnInfo->szDumpBigInPath, 0, VENC_DBG_PATH_LEN);
    CamOsSnprintf(pstChnInfo->szDumpBigInPath, VENC_DBG_PATH_LEN, "%s", argv[3]);
    CamOsPrintf("[%s %d]dump chn%d output path:%s\n", __FUNCTION__, 1712, u32ChnId, pstChnInfo->szDumpBigInPath);
    if (argc > 4)
    {
        CamOsSscanf((char *)argv[4], "%d", &pstChnInfo->u32DumpBigInEncSize);
        CamOsPrintf("[%s %d]dump chn%d big input enc size:%d\n", __FUNCTION__, 1718, u32ChnId, pstChnInfo->u32DumpBigInEncSize);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U8                         u8FromIdr = 1;
    MI_U64                        u64Pts    = 0;
    MI_U32                        u32ChnId;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpOut, 1, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpDumpOut);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSscanf((char *)argv[2], "%d", &pstChnInfo->s32DumpOut);
    if (pstChnInfo->s32DumpOut > 0)
    {
        DBG_WRN(1624, "dev%u chn%d dump %d output frames\n", u8DevId, u32ChnId, pstChnInfo->s32DumpOut);
    }
    CamOsMemset(pstChnInfo->szDumpOutPath, 0, VENC_DBG_PATH_LEN);
    g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
    if (_MI_VENC_DEBUG_GetOps()->mi_venc_impl_IsH26xDevice(u8DevId))
    {
        CamOsSnprintf(pstChnInfo->szDumpOutPath, VENC_DBG_PATH_LEN, "%s/output_dev%dchn%02d_fmt%u_pts%llu.es", argv[3], u8DevId, u32ChnId,
                      pstChnRes->eInputFormat, u64Pts);
    }
    else
    {
        CamOsSnprintf(pstChnInfo->szDumpOutPath, VENC_DBG_PATH_LEN, "%s/output_dev%dchn%02d_fmt%u_pts", argv[3], u8DevId, u32ChnId,
                      pstChnRes->eInputFormat);
    }
    CamOsPrintf("[%s %d]dev%u chn%d dump output path:%s\n", __FUNCTION__, 1641, u8DevId, u32ChnId, pstChnInfo->szDumpOutPath);
    if (argc > 4)
    {
        CamOsSscanf((char *)argv[4], "%hhd", &u8FromIdr);
    }
    if (u8FromIdr)
    {
        CamOsPrintf("[%s %d]dev%u chn%u start to dump output until meet IDR\n", __FUNCTION__, 1650, u8DevId, u32ChnId);
        return MI_SUCCESS;
    }
    CamOsPrintf("[%s %d]dev%u chn%u start to dump output now\n", __FUNCTION__, 1654, u8DevId, u32ChnId);
    pstChnInfo->bStartDumpOut = TRUE;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDumpCustMap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId;
    MI_S32                        s32DumpCnt;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDumpCustMap, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpCustMap);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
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
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSnprintf(pstChnInfo->szDumpCustMapPath, VENC_DBG_PATH_LEN, "%s", argv[3]);
    pstChnInfo->s32DumpCustMap = s32DumpCnt;
    CamOsPrintf("[%s %d]dump chn[%u] QpMap path[%s], times:%d\n", __FUNCTION__, 1774, u32ChnId, pstChnInfo->szDumpCustMapPath, s32DumpCnt);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDropOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL                bDrop;
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDropOut, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpDropOut);
        return MI_SUCCESS;
    }
    bDrop = argv[2][0] == 'd';
    if (CamOsStrncmp("a", (char *)argv[1], 1) == 0)
    {
        for (u32ChnId = 0; u32ChnId < MI_VENC_DEBUG_CHN_NUM; u32ChnId++)
        {
            pstChnRes = _MI_VENC_DEBUG_GetDevRes(u8DevId)->pastChnRes[u32ChnId];
            if (pstChnRes != NULL && pstChnRes->bCreate)
            {
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bDropOutputTask = bDrop;
            }
        }
        CamOsPrintf("[%s %d]All channel stream %s \n", __FUNCTION__, 1824, bDrop ? "droped" : "released");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bDropOutputTask = bDrop;
    CamOsPrintf("[%s %d]chn%d stream %s \n", __FUNCTION__, 1843, u32ChnId, bDrop ? "droped" : "released");
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDropIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL                bDrop;
    MI_U32                 u32ChnId;
    MI_S32                 s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDropIn, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpDropIn);
        return MI_SUCCESS;
    }
    bDrop = argv[2][0] == 'd';
    if (CamOsStrncmp("a", (char *)argv[1], 1) == 0)
    {
        for (u32ChnId = 0; u32ChnId < MI_VENC_DEBUG_CHN_NUM; u32ChnId++)
        {
            pstChnRes = _MI_VENC_DEBUG_GetDevRes(u8DevId)->pastChnRes[u32ChnId];
            if (pstChnRes != NULL && pstChnRes->bCreate)
            {
                _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bDropInputTask = bDrop;
            }
        }
        CamOsPrintf("[%s %d]All channel input %s\n", __FUNCTION__, 1893, bDrop ? "droped" : "released");
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId)->bDropInputTask = bDrop;
    CamOsPrintf("[%s %d]chn%d stream %s \n", __FUNCTION__, 1912, u32ChnId, bDrop ? "droped" : "released");
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgSupFrm(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDbgSupFrm, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpSupFrm);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSscanf((char *)argv[2], "%d", &pstChnInfo->s32DbgSupFrm);
    CamOsPrintf("[%s %d]chn%d set super frame debug level: %d\n", __FUNCTION__, 1955, u32ChnId, pstChnInfo->s32DbgSupFrm);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcDbgFrmLost(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcDbgFrmLost, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpFrmLost);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSscanf((char *)argv[2], "%d", &pstChnInfo->s32DbgFrmLost);
    CamOsPrintf("[%s %d]chn%d set frame lost debug level: %d\n", __FUNCTION__, 1997, u32ChnId, pstChnInfo->s32DbgFrmLost);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcEnableRunSh(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsDevInfo_t *pstDevInfo;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcEnableRunShellScirpt, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpRunSh);
        return MI_SUCCESS;
    }
    pstDevInfo = _MI_VENC_DEBUG_GetDevInfo(u8DevId);
    CamOsSscanf((char *)argv[1], "%d", &pstDevInfo->s32EnableRunShellScriptWhenHang);
    CamOsPrintf("[%s %d]s32EnableRunShellScriptWhenHang[%u]\n", __FUNCTION__, 2026, pstDevInfo->s32EnableRunShellScriptWhenHang);
    if (pstDevInfo->s32EnableRunShellScriptWhenHang)
    {
        CamOsSnprintf(pstDevInfo->szShellScriptAbsolutePath, VENC_DBG_PATH_LEN, "%s", argv[2]);
        CamOsPrintf("[%s %d]shell script absolute path[%s]\n", __FUNCTION__, 2031, pstDevInfo->szShellScriptAbsolutePath);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcEnableRecover(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsDevInfo_t *pstDevInfo;
    MI_S32                        s32Enable = 0;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcEnableRecover, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpRecover);
        return MI_SUCCESS;
    }
    CamOsSscanf((char *)argv[1], "%d", &s32Enable);
    pstDevInfo = _MI_VENC_DEBUG_GetDevInfo(u8DevId);
    if (s32Enable < 2)
    {
        pstDevInfo->s32EnableRecover = s32Enable;
    }
    CamOsPrintf("[%s %d]s32EnableRecover[%u]\n", __FUNCTION__, 2067, pstDevInfo->s32EnableRecover);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcForceReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId = 0;
    MI_S32                        s32Value;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcForceReset, 1, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpForceReset);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    CamOsSscanf((char *)argv[2], "%d", &s32Value);
    if (s32Value < 2)
    {
        pstChnInfo->bForceReset = s32Value;
    }
    CamOsPrintf("[%s %d]dev%u chn%u force_reset:%u\n", __FUNCTION__, 2120, u8DevId, pstChnRes->u32ChnId, pstChnInfo->bForceReset);
    if (argc > 3)
    {
        CamOsSscanf((char *)argv[3], "%d", &s32Value);
        pstChnInfo->u32ForceResetCriticalCount = s32Value > 0 ? s32Value : 30;
        CamOsPrintf("[%s %d]dev%u chn%u frame_cnt:%u\n", __FUNCTION__, 2132, u8DevId, pstChnRes->u32ChnId,
                    pstChnInfo->u32ForceResetCriticalCount);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcUseRingRef(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_ModuleParam_t *pstModParam;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcUseRingRef, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpUseRingRef);
        return MI_SUCCESS;
    }
    pstModParam = _MI_VENC_DEBUG_GetOps()->mi_venc_impl_ModuleParamGetHandle();
    if (CamOsStrncmp("on", (char *)argv[1], 3) == 0)
    {
        pstModParam->use_ring_ref = 1;
        return MI_SUCCESS;
    }
    if (CamOsStrncmp("off", (char *)argv[1], 4) == 0)
    {
        pstModParam->use_ring_ref = 0;
        return MI_SUCCESS;
    }
    handle.OnPrintOut(handle, "[ERROR] unsupport use_ring_ref param:%s\n", argv[1]);
    return MI_ERR_VENC_ILLEGAL_PARAM;
}

static MI_S32 _MI_VENC_DEBUG_ProcLoadModParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcLoadModParam, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpLoadModParam);
        return MI_SUCCESS;
    }
    _MI_VENC_DEBUG_GetOps()->mi_venc_impl_ModuleParamInit();
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcShowOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcShowOutInfo, 1, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpShowOut);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstChnInfo = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    if (argc > 2)
    {
        CamOsSscanf((char *)argv[2], "%hhd", &pstChnInfo->bEnableDumpRecordInfo);
    }
    CamOsPrintf("[%s %d]show dev%u chn%u bEnableDumpRecordInfo:%u output stream info\n", __FUNCTION__, 2264, u8DevId, pstChnRes->u32ChnId,
                pstChnInfo->bEnableDumpRecordInfo);
    g_mi_sys_internal_apis.mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcFlowStat(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pstChnInfo;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_U32                        u32ChnId = 0;
    MI_S32                        s32Enable;
    MI_S32                        s32Ret;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stProcFlowStat, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpFlowStat);
        return MI_SUCCESS;
    }
    s32Ret = _MI_VENC_DEBUG_ParseChn(handle, u8DevId, argv[1], &u32ChnId, &pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsSscanf((char *)argv[2], "%d", &s32Enable);
    pstChnInfo                  = _MI_VENC_DEBUG_GetChnInfo(u8DevId, u32ChnId);
    pstChnInfo->bEnableFlowStat = s32Enable;
    CamOsPrintf("[%s %d]chn%d set flow stat:%d\n", __FUNCTION__, 2311, u32ChnId, pstChnInfo->bEnableFlowStat);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ProcShowAll(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_DEBUG_DbgFsCmd_t *pstCmd = gp_stProcShowAll;
    MI_S32                    s32Value;

    if (pstCmd == NULL)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (_MI_VENC_DEBUG_NeedHelp(pstCmd, 0, argc, argv))
    {
        handle.OnPrintOut(handle, "\n%s %s", pstCmd->szName, g_szHelpShowAll);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (CamOsStrncmp("-g", (char *)argv[1], 3) == 0 || CamOsStrncmp("get", (char *)argv[1], 4) == 0)
    {
        handle.OnPrintOut(handle, "dev:%d %s=%d\n", u8DevId, pstCmd->szName, g_s32ShowAllDev);
        return MI_SUCCESS;
    }
    if (CamOsSscanf((char *)argv[1], "%d", &s32Value) != 1)
    {
        handle.OnPrintOut(handle, "[ERROR] dev:%d argc:%d, argument error\n", u8DevId, argc);
        return MI_SUCCESS;
    }
    g_s32ShowAllDev = s32Value > 0;
    handle.OnPrintOut(handle, "dev:%d set %s to %d\n", u8DevId, pstCmd->szName, g_s32ShowAllDev);
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_OutputDebugReg(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Task;
    MI_U32 u32Msec;
    MI_U32 i;

    if (_MI_VENC_DEBUG_NeedHelp(gp_stOutDebugReg, 0, argc, argv))
    {
        handle.OnPrintOut(handle, g_szHelpOutReg);
        return MI_SUCCESS;
    }
    CamOsSscanf((char *)argv[1], "%d", &u32Task);
    CamOsSscanf((char *)argv[2], "%d", &u32Msec);
    switch (u32Task)
    {
        case 0:
            MI_DEBUG_UnRegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput);
            break;
        case 1:
            MI_DEBUG_RegisterMoniter(_MI_VENC_DEBUG_MultiRingDebugRegOutput, NULL, u32Msec);
            break;
        case 2:
            _MI_VENC_DEBUG_GetOps()->VencResetFirmware(_MI_VENC_DEBUG_GetDevRes(0)->hHalDev);
            for (i = 1; i <= 4; i++)
            {
                CamOsPrintf(KERN_DEBUG "%d times\n", i);
                _MI_VENC_DEBUG_MultiRingDumpEntry();
            }
            return MI_SUCCESS;
        default:
            DBG_ERR(1576, " invalid task id %d\n", u32Task);
            return MI_SUCCESS;
    }
    _MI_VENC_DEBUG_GetOps()->VencProcWriteMultiRingEntryLog(NULL, u32Task);
    return MI_SUCCESS;
}

static MI_VENC_DEBUG_DbgFsCmd_t g_astDbgFsCmds[] = {
    {"dump_in", 4, _MI_VENC_DEBUG_ProcDumpIn, &gp_stProcDumpIn},
    {"dump_in_big", 5, _MI_VENC_DEBUG_ProcDumpInBig, &gp_stProcDumpInBig},
    {"dump_out", 5, _MI_VENC_DEBUG_ProcDumpOut, &gp_stProcDumpOut},
    {"show_all", 2, _MI_VENC_DEBUG_ProcShowAll, &gp_stProcShowAll},
    {"drop_out", 3, _MI_VENC_DEBUG_ProcDropOut, &gp_stProcDropOut},
    {"drop_in", 3, _MI_VENC_DEBUG_ProcDropIn, &gp_stProcDropIn},
    {"dbg_supfrm", 3, _MI_VENC_DEBUG_ProcDbgSupFrm, &gp_stProcDbgSupFrm},
    {"dbg_frmlost", 3, _MI_VENC_DEBUG_ProcDbgFrmLost, &gp_stProcDbgFrmLost},
    {"dump_map", 4, _MI_VENC_DEBUG_ProcDumpCustMap, &gp_stProcDumpCustMap},
    {"run_sh", 3, _MI_VENC_DEBUG_ProcEnableRunSh, &gp_stProcEnableRunShellScirpt},
    {"en_recover", 2, _MI_VENC_DEBUG_ProcEnableRecover, &gp_stProcEnableRecover},
    {"show_out", 3, _MI_VENC_DEBUG_ProcShowOutInfo, &gp_stProcShowOutInfo},
    {"flow_stat", 3, _MI_VENC_DEBUG_ProcFlowStat, &gp_stProcFlowStat},
    {"force_reset", 4, _MI_VENC_DEBUG_ProcForceReset, &gp_stProcForceReset},
    {"use_ring_ref", 2, _MI_VENC_DEBUG_ProcUseRingRef, &gp_stProcUseRingRef},
    {"load_modparam", 1, _MI_VENC_DEBUG_ProcLoadModParam, &gp_stProcLoadModParam},
    {"loop_output_reg", 3, _MI_VENC_DEBUG_OutputDebugReg, &gp_stOutDebugReg},
};

static MI_S32 _MI_VENC_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 *apszArgv[4] = {NULL, (MI_U8 *)"-h", NULL, NULL};
    MI_U32 i;

    handle.OnPrintOut(handle, "\n====================== MI_VENC Help =====================\n");
    for (i = 0; i < ARRAY_SIZE(g_astDbgFsCmds); i++)
    {
        apszArgv[0] = (MI_U8 *)g_astDbgFsCmds[i].szName;
        handle.OnPrintOut(handle, "\n\x1b[1;33m%s\x1b[0m usage: ", g_astDbgFsCmds[i].szName);
        g_astDbgFsCmds[i].fpExecCmd(handle, u8DevId, ARRAY_SIZE(apszArgv), apszArgv, pUsrData);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_DEBUG_ExecDbgCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = _MI_VENC_DEBUG_GetDevRes(u8DevId);
    MI_U32                 i;

    MI_BUG_ON(2366, pstDevRes == NULL);
    for (i = 0; i < ARRAY_SIZE(g_astDbgFsCmds); i++)
    {
        if (!pstDevRes->bInit || CamOsStrncmp((char *)argv[0], g_astDbgFsCmds[i].szName, CamOsStrlen((char *)argv[0]) + 1) != 0)
        {
            continue;
        }
        if (g_astDbgFsCmds[i].ppstSelf != NULL)
        {
            *g_astDbgFsCmds[i].ppstSelf = &g_astDbgFsCmds[i];
        }
        if (g_astDbgFsCmds[i].fpExecCmd != NULL)
        {
            g_astDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
        }
        return MI_SUCCESS;
    }
    DBG_ERR(2389, "no parsed cmd\n");
    _MI_VENC_DEBUG_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}

void MI_DEBUG_Venc_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));

    if (pstOps == NULL)
    {
        DBG_ERR(2403, "fail to alloc mem\n");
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
        DBG_ERR(2433, "shadow debug ops register fail\n");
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
