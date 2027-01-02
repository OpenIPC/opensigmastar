/*
 * mi_vdec: channels, buffers and tasks of the video decoder.
 *
 * AllocateDecFrameBuffer, ReleaseVideoMemory, CalcScaleDown, SequenceChange,
 * the sequence start (secondary AXI, scaler), FreeFrameBuffer(s) and the
 * flush in PrepareSkip follow Chips&Media's sample decoder (main_helper.c,
 * cnm_video_helper.c, component_dec_decoder.c, component_dec_renderer.c),
 * which has this licence:
 */
//SPDX-License-Identifier:  LGPL-2.1 OR BSD-3-Clause
/*
 * Copyright (c) 2019, Chips&Media
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "mi_sys_internal.h"
#include <linux/kernel.h>
#include "cam_os_util_list.h"
#include <asm/uaccess.h>
#include <linux/jiffies.h>
#include <linux/semaphore.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_internal.h"
#include "mi_vdec_datatype.h"
#include "mi_vdec_internal.h"
#include "mi_syscfg_datatype.h"
#include "vputypes.h"
#include "vdi/vdi.h"
#include "vdi/vdi_osal.h"
#include "vpuapi.h"
#include "vpuapifunc.h"
#include "wave/wave5_regdefine.h"
#include "vdi/reg_lock.h"
#include "product.h"
#include "mi_divp_datatype_internal.h"
#include "mi_print.h"
#include "mi_syscfg.h"
#include "debug/debug.h"
#include "imi_heap.h"
#include "mdrv_miu.h"
#include "mi_device.h"
#include "mi_vdec_res.h"
#include "mi_vdec_impl.h"

#define VDEC_FW_PATH_NORMAL     "/lib/firmware/chagall-normal.bin"
#define VDEC_FW_PATH_LATENCY    "/lib/firmware/chagall-latency.bin"
#define VDEC_FW_BUF_SIZE        (300 * 1024)
#define VDEC_VLC_BUF_SIZE       1024
#define VDEC_MMU_CLIENT_ID      0x2e
#define VDEC_CLOSE_LOOP_MAX     5000
#define VDEC_CLOSE_SPIN_MS      100
#define VDEC_CLOSE_TIMEOUT_MS   5000
#define VDEC_RECLOSE_TIMEOUT_MS 1000
#define VDEC_RESTART_CLK_OFF_MS 1000
#define VDEC_RESTART_RETRY_MS   60000
#define VDEC_TASK_TIMEOUT_MS    15000   /* a picture that does not end is dropped after 10 s */
#define VDEC_INTERRUPT_TIMEOUT  1000
#define VDEC_ERR_PRINT_INTERVAL 100
#define VDEC_ERR_INFO_NUM       32
#define VDEC_SRAM_SIZE_ROTATE   0x4000
#define VDEC_TASK_MAGIC_SCALING 0x53434c54  /* "SCLT" */
#define VDEC_INIT_SEQ_INTERVAL  5
#define VDEC_SEQ_CHANGE_TIMEOUT_MS  500
/* the core programs of 2022 name themselves here: VDEC30.<date>.<commit>. */
#define VDEC_FW_TAG_OFFSET      0x1000
#define VDEC_FW_TAG             "VDEC30."
#define VDEC_WAKEUP_INTERVAL_MS 30
#define VDEC_MAX_DISPLAYED_BUF  3       /* of frameBufDelay + 4: the core needs the others to reorder */
#define VDEC_ERR_WATCHDOG_VLC   0x00080000
#define VDEC_ERR_DROP_FRAME     0x00100000
#define VDEC_WARN_FRAME_NUM     0x00040000
#define VDEC_ERR_MB_PERCENT     30
#define VDEC_PORT_NUM           2
#define VDEC_TILE_ADDR_ALIGN    2048
#define VDEC_SIDEBAND_TILE_REQ  2
#define VDEC_SIDEBAND_TILE_DONE (1ULL << 60)
#define VDEC_ES_BUF_MIN_SIZE    (128 * 1024)
#define VDEC_MAX_VERTICAL_MV    256
#define VDEC_DUMP_NAME_SIZE     200
#define VDEC_H264_MIN_SIZE      32
#define VDEC_H265_MIN_SIZE      8
#define VDEC_SCALE_MIN_SIZE     8
#define VDEC_MAX_SIZE           8192
#define VDEC_SIZE_ALIGN         2
#define VDEC_MAX_REF_FRAME      16
/* which instances an interrupt is for, a bit each; the firmware's own words */
#define VDEC_W5_CMD_DONE_INST       (W5_REG_BASE + 0x1E8)
#define VDEC_W5_VLC_BUF_FULL_INST   (W5_REG_BASE + 0x1F0)
#define VDEC_W5_BS_EMPTY_INST       (W5_REG_BASE + 0x1F8)
#define VDEC_W5_OTHER_INST          (W5_REG_BASE + 0x1FC)
#define VDEC_REG_IRQ_MASK       (*(volatile MI_U16 *)0xFD226E88)
#define VDEC_REG_IRQ_STATUS     (*(volatile MI_U16 *)0xFD226E8C)
#define VDEC_REG_CLK_APB        (*(volatile MI_U8 *)0xFD207154)
#define VDEC_REG_CLK_AXI        (*(volatile MI_U8 *)0xFD207155)
#define VDEC_REG_CLK_BPU        (*(volatile MI_U8 *)0xFD2071F8)
#define VDEC_REG_CLK_VCE        (*(volatile MI_U8 *)0xFD2071F9)
#define VDEC_REG_TILE_MODE      (*(volatile MI_U16 *)0xFD226EC0)

#define MI_VDEC_MAX_CHN_NUM                     32
#define MI_VDEC_MAX_SIMUL_ENQUEUED_OUTBUF_CNT   1

/* what au8Inst2ChnMapping holds for an instance no channel uses */
#define MI_VDEC_INST_CHN_MAPPING_MAGIC_NUMBER   0xff

/* where a byte is in a picture of 128x32 tiles, each kept as four 128x8 pieces */
static inline MI_U32 _MI_VDEC_IMPL_TilePos(MI_U32 x, MI_U32 y, MI_U32 u32Stride)
{
    MI_U32 pos = 0;

    x &= 0xffff;
    y &= 0xffff;
    pos = ((x >> 7) << 12) | (x & 0x7f);
    pos += (y & 0x7) << 7;
    pos += (y & 0x8) << 8;
    pos += (y & 0x10) << 6;
    pos += (y >> 5) * u32Stride * 32;
    return pos;
}

/* the life of a channel, printed by "setprint" of the proc file */
#define VDEC_PRINT(_level, _head, _line, _fmt, ...)                                                             \
    do {                                                                                                        \
        if (_stVdecDbgInfo.stPrintDbgSetting.eMode == MI_VDEC_PRINT_OUTPUT_MODE_KMSG) {                         \
            if (_stVdecDbgInfo.stPrintDbgSetting.eLevel >= _level)                                              \
                printk(KERN_DEBUG _head _fmt "\x1b[0m", __func__, _line,                                        \
                       mi_sys_get_boot_time_in_ns() / 1000000, ##__VA_ARGS__);                                  \
        } else if (_stVdecDbgInfo.stPrintDbgSetting.eMode == MI_VDEC_PRINT_OUTPUT_MODE_SERIAL) {                \
            if (_stVdecDbgInfo.stPrintDbgSetting.eLevel >= _level)                                              \
                MI_SYS_LOG_IMPL_PrintLog(_head _fmt "\x1b[0m", __func__, _line,                                 \
                                         mi_sys_get_boot_time_in_ns() / 1000000, ##__VA_ARGS__);                \
        }                                                                                                       \
    } while (0)

#define VDEC_PRINT_ERR(_line, _fmt, ...)    VDEC_PRINT(MI_VDEC_PRINT_LEVEL_ERR, "\x1b[1;31m[ERR]: %s:%d pts:%llu ", _line, _fmt, ##__VA_ARGS__)
#define VDEC_PRINT_WRN(_line, _fmt, ...)    VDEC_PRINT(MI_VDEC_PRINT_LEVEL_WRN, "\x1b[1;33m[WRN]: %s:%d pts:%llu ", _line, _fmt, ##__VA_ARGS__)

#define DBG_KMSG(_line, _fmt, ...)  MI_DBG_PRINT(MI_DBG_API, _line, "\x1b[1;32m[MI INFO]: %s[%d]: " _fmt, ##__VA_ARGS__)

#define VDEC_BUG_ON(_line, _cond)                                                                       \
    do {                                                                                                \
        if (_cond) {                                                                                    \
            MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __FUNCTION__, _line, #_cond);                \
            BUG();                                                                                      \
        }                                                                                               \
    } while (0)

/* where each of the four task functions was last, for the proc file */
#define VDEC_FLOW_POINT(_i, _line)  (_stVdecDbgInfo.stDbgChkPoint.stFlowPoint[_i].u32Line = (_line))
#define VDEC_FIXED_POINT(_i, _line)                                             \
    do {                                                                        \
        _stVdecDbgInfo.stDbgChkPoint.stFixedPoint[_i].u32Line = (_line);        \
        _stVdecDbgInfo.stDbgChkPoint.stFixedPoint[_i].u32RunTime++;             \
    } while (0)

#define VDEC_STATE_TIME(_line, _i)                                                                                              \
    do {                                                                                                                        \
        if (_stVdecDbgInfo.bEnableAnalyzePerformance) {                                                                         \
            VDEC_BUG_ON(_line, pstChnRes->u32ChnId >= _u32MaxChnNum);                                                           \
            _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].as32StateMachineTime[_i] = mi_sys_get_boot_time_in_ns() / 1000000; \
        }                                                                                                                       \
    } while (0)

MI_VDEC_ModRes_t _stModRes;
static CamOsTsem_t _semModLock;
static CamOsTsem_t _semResetLock;       /* also keeps an instance and its au8Inst2ChnMapping together */
static CamOsAtomic_t _stLastFastChnId;  /* one number for each start of any channel, outlives _stModRes */
static MI_BOOL _bCoreLost;      /* a reset did not bring the core back, do not try one for each channel */
static DEFINE_SPINLOCK(_stInstLock);    /* done_inst and the like, set by the interrupt */
static struct semaphore _semVlcBufLock;
static struct timer_list _stWakeupTimer;
static MI_VDEC_DbgInfo_t _stVdecDbgInfo;
static MI_U32 _u32MaxChnNum = MI_VDEC_MAX_CHN_NUM;

static MI_S32 thread_priority = 99;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set vdec work thread priority");

/*
 * The [WRN] lines about each channel and its buffers follow this level, not
 * debug_level. It is read when an application opens the decoder; for one that
 * runs, with 0 for printk:
 *   echo setprint 0 1 > /proc/mi_modules/mi_vdec/mi_vdec0
 */
static unsigned int print_level;
module_param(print_level, uint, 0644);
MODULE_PARM_DESC(print_level, "print each decoder channel's life: 0 no (default), 1 yes");

/* the decoder's shared memory grows from 1.7 to 4 MB; taken over when the first channel is created */
static int enable_max_slice_number;
module_param(enable_max_slice_number, int, 0644);
MODULE_PARM_DESC(enable_max_slice_number, "room for pictures with the largest number of slices: 0 no (default), 1 yes");
int bSupportMaxSliceNum;

static void _MI_VDEC_IMPL_CloseDecoderInternal(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes);
static void _MI_VDEC_RestartCore(MI_VDEC_DevRes_t *pstDevRes);
void _MI_VDEC_IMPL_DebugDumpAppPushEs(MI_U32 u32Chn, MI_U8 *pu8EsData, MI_U32 u32Len, MI_VDEC_ChnRes_t *pstChnRes);
void _MI_VDEC_IMPL_DebugDumpBitStreamBuffer(MI_U32 u32Chn, MI_VDEC_ChnRes_t *pstChnRes);
void _MI_VDEC_IMPL_DebugDumpMetaFrmBuf(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *pdecOutputInfo, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bEnableTilemode);
void _MI_VDEC_IMPL_DebugDumpFrameBuffer(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *pdecOutputInfo, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bEnableTilemode);

/* a piece of stream the core has still to read: behind the read pointer, or at the start of the ring */
static MI_BOOL _MI_VDEC_IMPL_IsUnread(VPU_ChnInfo_t *pstChnInfo, MI_VDEC_PtsInfo_t *pstPtsInfo)
{
    if (pstPtsInfo->phyEndAddr > pstChnInfo->hw_rdPtr && pstPtsInfo->phyStartAddr < pstChnInfo->end_wrPtr)
        return TRUE;
    return pstPtsInfo->phyStartAddr < pstChnInfo->beg_wrPtr;
}

static MI_U32 _MI_VDEC_IMPL_GetLeftStreamFrames(MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_VDEC_PtsInfoNode_t *pstNode = NULL;
    MI_U32 u32Num = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstNode, &pstChnRes->stPtsList, stPtsList)
        u32Num += _MI_VDEC_IMPL_IsUnread(&pstChnRes->stVpuChnInfo, &pstNode->stPtsInfo);

    return u32Num;
}

static void _MI_VDEC_IMPL_GetPtsFromQueueHead(MI_VDEC_ChnRes_t *pstChnRes, MI_U64 *pu64Pts, PhysicalAddress phyStartAddr, PhysicalAddress phyEndAddr)
{
    MI_VDEC_PtsInfoNode_t *pstNode = NULL;
    MI_VDEC_PtsInfoNode_t *pstTmp = NULL;
    MI_VDEC_PtsInfoNode_t *pstFound = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstNode, &pstChnRes->stPtsList, stPtsList) {
        if (phyStartAddr >= pstNode->stPtsInfo.phyStartAddr && phyStartAddr < pstNode->stPtsInfo.phyEndAddr) {
            pstFound = pstNode;
            break;
        }
    }

    if (pstFound) {
        if (pu64Pts)
            pstChnRes->u64OldPts = pstFound->stPtsInfo.u64Pts;
    } else {
        DBG_KMSG(1181, "Use old PTS because not found matching address, phyStartAddr:%x, phyEndAddr:%x.\n", phyStartAddr, phyEndAddr);
    }
    if (pu64Pts)
        *pu64Pts = pstChnRes->u64OldPts;

    /* what is older than this picture goes; without a match, what the core has read */
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstNode, pstTmp, &pstChnRes->stPtsList, stPtsList) {
        if (pstNode == pstFound && phyEndAddr < pstNode->stPtsInfo.phyEndAddr)
            break;
        if (!pstFound && _MI_VDEC_IMPL_IsUnread(&pstChnRes->stVpuChnInfo, &pstNode->stPtsInfo))
            break;
        CAM_OS_LIST_DEL(&pstNode->stPtsList);
        CamOsMemRelease(pstNode);
        if (pstNode == pstFound)
            break;
    }
}

static void _MI_VDEC_IMPL_ClearPtsQueue(MI_VDEC_ChnRes_t *pstChnRes)
{
    struct CamOsListHead_t *pstPos = NULL;
    struct CamOsListHead_t *pstTmp = NULL;
    MI_VDEC_PtsInfoNode_t *pstPtsInfoNode = NULL;

    if (!CAM_OS_LIST_EMPTY(&pstChnRes->stPtsList)) {
        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstTmp, &pstChnRes->stPtsList) {
            pstPtsInfoNode = CAM_OS_LIST_ENTRY(pstPos, MI_VDEC_PtsInfoNode_t, stPtsList);
            CAM_OS_LIST_DEL(pstPos);
            CamOsMemRelease(pstPtsInfoNode);
        }
    }
}

static Uint32 CalcScaleDown(Uint32 origin, Uint32 scaledValue)
{
    Uint32 minScaleValue = 0;
    Uint32 retVal = 0;

    minScaleValue = VPU_ALIGN8(origin / 8);
    minScaleValue = (minScaleValue < 8) ? 8 : minScaleValue;
    if (scaledValue == 0) {
        retVal = origin;
    } else {
        if (scaledValue < origin) {
            retVal = VPU_ALIGN8(scaledValue);
            if (retVal < minScaleValue)
                retVal = minScaleValue;
        } else {
            retVal = origin;
        }
    }

    return retVal;
}

/* the scaler makes a picture up to 8 times smaller, never larger; a stream may change its size at any time */
static MI_U32 _MI_VDEC_IMPL_ScaledSize(MI_VDEC_ChnRes_t *pstChnRes, MI_U32 u32Want, MI_U32 u32Pic)
{
    /* DEC_SET_SCALER_INFO wants a multiple of 8, the size that goes with a picture one of 2 */
    MI_U32 u32Min = max_t(MI_U32, VPU_CEIL(u32Pic / 8, pstChnRes->stVpuChnInfo.bCustomDisableFlag ? 8 : 2), VDEC_SCALE_MIN_SIZE);
    MI_U32 u32Size = clamp_t(MI_U32, u32Want, u32Min, max(u32Pic, u32Min));

    if (u32Size != u32Want) {
        static unsigned long caller_jiffies = 0;

        if (printk_timed_ratelimit(&caller_jiffies, 1000))
            DBG_WRN(5191, "Chn %d cannot scale %d to %d, makes it %d.\n", pstChnRes->u32ChnId, u32Pic, u32Want, u32Size);
    }

    return u32Size;
}

static void _MI_VDEC_IMPL_UnVmap(MI_VDEC_MemBufInfo_t *pstMemInfo)
{
    if (pstMemInfo->pVirAddr) {
        mi_sys_UnVmap(pstMemInfo->pVirAddr);
        pstMemInfo->pVirAddr = NULL;
    }
}

MI_U64 _MI_VDEC_IMPL_Gettime(void)
{
    MI_U64 u64CurTime;
    struct timeval tv;

    do_gettimeofday(&tv);
    u64CurTime = (MI_S64)tv.tv_sec * 1000 + tv.tv_usec / 1000;

    return u64CurTime;
}

static MI_S32 _MI_VDEC_IMPL_LoadFirmware(MI_VDEC_Firmware_t *pstFirmwareInfo, MI_S8 *ps8Path)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 nread = 0;
    MI_U32 fileSize = 0;
    struct file *filp = NULL;
    static mm_segment_t fs;

    VDEC_PRINT_WRN(1277, "Load FW:%s\n", ps8Path);
    filp = filp_open(ps8Path, O_RDONLY, 0644);
    if (IS_ERR(filp)) {
        DBG_ERR(1282, "Open File Faild, PTR_ERR_filp=%ld\n", PTR_ERR(filp));
        return MI_ERR_VDEC_FAILED;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    fileSize = filp->f_op->llseek(filp, 0, SEEK_END);
    if (fileSize == 0 || fileSize > VDEC_FW_BUF_SIZE) {
        DBG_ERR(1293, "file size err.\n");
        s32Ret = MI_ERR_VDEC_FAILED;
        goto EXIT;
    }

    filp->f_op->llseek(filp, 0, SEEK_SET);
    nread = vfs_read(filp, pstFirmwareInfo->pu8Addr, fileSize, &filp->f_pos);
    if (nread != fileSize) {
        DBG_ERR(1306, "read file failed.\n");
        s32Ret = MI_ERR_VDEC_FAILED;
    }
    pstFirmwareInfo->u32Size = fileSize;

EXIT:
    set_fs(fs);
    filp_close(filp, NULL);
    return s32Ret;
}

static MI_S32 _MI_VDEC_VlcBufInit(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_S32 i = 0;

    osal_memset(pstDevRes->stVlcBuf, 0x00, sizeof(pstDevRes->stVlcBuf));
    for (i = 0; i < 1; i++) {
        pstDevRes->stVlcBuf[i].state = VLC_BUFFER_STATE_FREE;
        pstDevRes->stVlcBuf[i].vb.size = VDEC_VLC_BUF_SIZE;
        pstDevRes->stVlcBuf[i].vb.phys_addr = 0;
        if (vdi_allocate_dma_memory(0, &pstDevRes->stVlcBuf[i].vb, "vlc-buf") < 0) {
            DBG_ERR(1334, "Alloc vlc buffer failed.\n");
            return MI_ERR_VDEC_NOMEM;
        }
    }

    return MI_SUCCESS;
}

static void _MI_VDEC_ClearInst(MI_U32 *pu32Inst, MI_VDEC_ChnRes_t *pstChnRes)
{
    unsigned long flags;

    spin_lock_irqsave(&_stInstLock, flags);
    *pu32Inst &= ~(1 << pstChnRes->stVpuChnInfo.stHandle->instIndex);
    spin_unlock_irqrestore(&_stInstLock, flags);
}

static void _MI_VDEC_VlcBufDeInit(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_S32 i = 0;

    for (i = 0; i < 1; i++) {
        if (pstDevRes->stVlcBuf[i].vb.size) {
            vdi_free_dma_memory(0, &pstDevRes->stVlcBuf[i].vb);
            pstDevRes->stVlcBuf[i].vb.size = 0;
            pstDevRes->stVlcBuf[i].vb.phys_addr = 0;
        }
    }
}

static void _MI_VDEC_SetVlcBufferState(MI_VDEC_VlcBuffer_t *pstVlcBuf, VLC_BUFFER_STATE state)
{
    down(&_semVlcBufLock);
    if (pstVlcBuf->vb.size)
        pstVlcBuf->state = state;
    up(&_semVlcBufLock);
}

/* what a core program can do that the ones of 2020 cannot */
static void _MI_VDEC_IMPL_CheckFirmware(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_VDEC_Firmware_t *pstFirmwareInfo = &pstDevRes->stFirmwareInfo;

    memset(pstDevRes->au8FwTag, 0, sizeof(pstDevRes->au8FwTag));
    pstDevRes->bUpdateLinearInfo = FALSE;
    if (pstFirmwareInfo->u32Size < VDEC_FW_TAG_OFFSET + VDEC_FW_TAG_SIZE
        || memcmp(pstFirmwareInfo->pu8Addr + VDEC_FW_TAG_OFFSET, VDEC_FW_TAG, strlen(VDEC_FW_TAG)))
        return;
    memcpy(pstDevRes->au8FwTag, pstFirmwareInfo->pu8Addr + VDEC_FW_TAG_OFFSET, VDEC_FW_TAG_SIZE);
    pstDevRes->bUpdateLinearInfo = TRUE;
}

/* gives back the channel's buffer, never one that another channel has taken since */
static MI_BOOL _MI_VDEC_FreeVlcBuffer(MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_VDEC_VlcBuffer_t *pstVlcBuf = pstChnRes->stVpuChnInfo.pstVlcBuf;

    if (!pstVlcBuf)
        return FALSE;
    pstChnRes->stVpuChnInfo.pstVlcBuf = NULL;
    _MI_VDEC_SetVlcBufferState(pstVlcBuf, VLC_BUFFER_STATE_FREE);
    DBG_INFO(4676, "Vlc buffer marked as free %x.\n", pstVlcBuf->vb.phys_addr);
    return TRUE;
}

static MI_VDEC_VlcBuffer_t *_MI_VDEC_FindVlcBuffer(MI_VDEC_DevRes_t *pstDevRes, PhysicalAddress addr)
{
    MI_U32 i = 0;
    MI_VDEC_VlcBuffer_t *pstVlcBuf = NULL;

    down(&_semVlcBufLock);
    for (i = 0; i < 1; i++) {
        if (pstDevRes->stVlcBuf[i].vb.phys_addr == addr) {
            pstVlcBuf = &pstDevRes->stVlcBuf[i];
            break;
        }
    }
    up(&_semVlcBufLock);

    if (!pstVlcBuf)
        DBG_INFO(1430, "Not found address: %08x\n", addr);

    return pstVlcBuf;
}

static MI_BOOL _MI_VDEC_ResetFreeVlcBuffer(MI_U32 coreIdx, MI_VDEC_DevRes_t *pstDevRes, MI_U32 size)
{
    MI_U32 i;
    MI_VDEC_VlcBuffer_t *buf = NULL;

    for (i = 0; i < 1; i++) {
        buf = &pstDevRes->stVlcBuf[i];
        if (buf->state != VLC_BUFFER_STATE_FREE)
            buf->state = VLC_BUFFER_STATE_FREE;

        if (buf->vb.size != size) {
            vpu_buffer_t vb = {0};

            if (buf->vb.phys_addr != 0 && buf->vb.size != 0) {
                vdi_free_dma_memory(coreIdx, &buf->vb);
                buf->vb.size = 0;
                buf->vb.phys_addr = 0;
            }

            vb.size = size;
            vb.phys_addr = 0;
            if (vdi_allocate_dma_memory(coreIdx, &vb, "vlc-buf") < 0) {
                DBG_ERR(1468, "Failed to allocate memory(%d)\n", size);
                return FALSE;
            }
            buf->vb = vb;
        }
        DBG_INFO(1473, "Reset vlc buffer[%d] to addr %#08x, size:%#x.\n", i, buf->vb.phys_addr, buf->vb.size);
    }

    return TRUE;
}

static MI_BOOL _MI_VDEC_ReallocVlcBuffer(MI_U32 coreIdx, MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_VlcBuffer_t *buf, MI_U32 size)
{
    MI_U32 i = 0;

    if (buf->state != VLC_BUFFER_STATE_USING && buf->vb.size) {
        DBG_ERR(1485, "The state of the buffer is not VLC_BUFFER_STATE_USING.\n");
        return FALSE;
    }

    down(&_semVlcBufLock);
    for (i = 0; i < 1; i++) {
        if (&pstDevRes->stVlcBuf[i] == buf) {
            vpu_buffer_t vb = {0};

            if (buf->vb.size)
                vdi_free_dma_memory(coreIdx, &buf->vb);
            buf->vb.size = 0;
            buf->vb.phys_addr = 0;

            vb.size = size;
            vb.phys_addr = 0;
            if (vdi_allocate_dma_memory(coreIdx, &vb, "vlc-buf") < 0) {
                DBG_ERR(1508, "Failed to allocate memory(%d)\n", size);
                up(&_semVlcBufLock);
                return FALSE;
            }
            buf->vb = vb;
            break;
        }
    }
    up(&_semVlcBufLock);

    if (i == 1) {
        DBG_ERR(1520, "Not found buffer(buf:%p, addr: %p)\n", buf, (void *)buf->vb.phys_addr);
        return FALSE;
    }

    return TRUE;
}

static MI_BOOL _MI_VDEC_AllocateVlcBuffer(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes)
{
    VLCBufInfo info = {0};
    RetCode ret = RETCODE_SUCCESS;
    MI_VDEC_VlcBuffer_t *pvlcBuf = NULL;

    ret = VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_GET_VLC_INFO, &info);
    if (ret != RETCODE_SUCCESS) {
        DBG_ERR(1536, "Failed to get vlc info, ret: %08x\n", ret);
        goto FAILED;
    }
    DBG_INFO(1539, "<%s> VLC BUFFER : <%p, %d>\n", __func__, (void *)info.vlcBufBase, info.requiedVlcBufSize);

    pvlcBuf = _MI_VDEC_FindVlcBuffer(pstDevRes, info.vlcBufBase);
    if (!pvlcBuf) {
        DBG_ERR(1543, "chn%u cannot find vlc buffer:addr[0x%x] size[0x%x]\n", pstChnRes->u32ChnId, info.vlcBufBase, info.requiedVlcBufSize);
        if (info.requiedVlcBufSize <= VDEC_VLC_BUF_SIZE)
            goto FAILED;
        pvlcBuf = pstChnRes->stVpuChnInfo.pstVlcBuf;
    }
    if (!pvlcBuf || pvlcBuf != pstChnRes->stVpuChnInfo.pstVlcBuf) {
        DBG_ERR(1545, "chn%u has no vlc buffer\n", pstChnRes->u32ChnId);
        goto FAILED;
    }

    if (!_MI_VDEC_ReallocVlcBuffer(0, pstDevRes, pvlcBuf, info.requiedVlcBufSize)) {
        DBG_ERR(1552, "chn%u cannot realloc vlc buffer:addr[0x%x] size[0x%x]\n", pstChnRes->u32ChnId, info.vlcBufBase, info.requiedVlcBufSize);
        goto FAILED;
    }

    _MI_VDEC_SetVlcBufferState(pvlcBuf, VLC_BUFFER_STATE_USING);
    info.vlcBufBase = pvlcBuf->vb.phys_addr;
    info.requiedVlcBufSize = pvlcBuf->vb.size;
    ret = VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_UPDATE_VLC_INFO, &info);
    if (ret != RETCODE_SUCCESS) {
        DBG_ERR(1562, "Failed to DEC_UPDATE_VLC_INFO(err:%d)\n", ret);
        goto FAILED;
    }

    return TRUE;

FAILED:
    _MI_VDEC_IMPL_CloseDecoderInternal(pstDevRes, pstChnRes);
    return FALSE;
}

static void _MI_VDEC_IMPL_ReleaseVideoMemory(Uint32 coreIndex, vpu_buffer_t *memoryArr, Uint32 count)
{
    Uint32 idx;

    for (idx = 0; idx < count; idx++) {
        if (memoryArr[idx].size)
            vdi_free_dma_memory(coreIndex, &memoryArr[idx]);
    }
}

static void _MI_VDEC_IMPL_ReleaseDecFrameBuffers(MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_U32 totalFbCount;
    MI_U32 coreIndex = pstChnRes->stVpuChnInfo.stHandle->coreIdx;
    MI_U32 linearFbCount = pstChnRes->stVpuChnInfo.linearNum;
    MI_U32 tiledFbCount = pstChnRes->stVpuChnInfo.compressedNum;
    vpu_buffer_t *retFbAddrs = pstChnRes->stVpuChnInfo.stFbMem;

    if (pstChnRes->stVpuChnInfo.fbAllocated) {
        VDEC_PRINT_WRN(1645, "chn:%d, release MEM - FBC data, fbAllocated:%d, instIndex:%d\n", pstChnRes->u32ChnId,
                       pstChnRes->stVpuChnInfo.fbAllocated, pstChnRes->stVpuChnInfo.stHandle->instIndex);
        totalFbCount = linearFbCount + tiledFbCount;
        _MI_VDEC_IMPL_ReleaseVideoMemory(coreIndex, retFbAddrs, totalFbCount);
        pstChnRes->stVpuChnInfo.fbAllocated = FALSE;
    }
}

static MI_BOOL _MI_VDEC_IMPL_AllocateDecFrameBuffer(MI_VDEC_ChnRes_t *pstChnRes)
{
    Uint32 framebufSize;
    Uint32 totalFbCount, linearFbStartIdx;
    Uint32 coreIndex = pstChnRes->stVpuChnInfo.stHandle->coreIdx;
    Uint32 idx;
    FrameBufferFormat format = pstChnRes->stVpuChnInfo.wtlFormat;
    DecInitialInfo seqInfo;
    FrameBufferAllocInfo fbAllocInfo;
    RetCode ret;
    vpu_buffer_t *pvb = NULL;
    MI_U32 framebufStride;
    MI_U32 framebufHeight;
    Uint32 productId;
    DRAMConfig *pDramCfg = NULL;
    DRAMConfig dramCfg = {0};
    int height;
    int maxV;
    Uint32 scaleHeightAlign;
    VpuAttr *pAttr = &g_VpuCoreAttributes[coreIndex];
    MI_U32 linearFbCount = pstChnRes->stVpuChnInfo.linearNum;
    MI_U32 tiledFbCount = pstChnRes->stVpuChnInfo.compressedNum;
    FrameBuffer *retFbArray = pstChnRes->stVpuChnInfo.stFrame;
    vpu_buffer_t *retFbAddrs = pstChnRes->stVpuChnInfo.stFbMem;

    VDEC_PRINT_WRN(1677, "chn:%d, allocate fb, fbAllocated:%d, instIndex:%d\n", pstChnRes->u32ChnId,
                   pstChnRes->stVpuChnInfo.fbAllocated, pstChnRes->stVpuChnInfo.stHandle->instIndex);
    VDEC_BUG_ON(1678, pstChnRes->stVpuChnInfo.fbAllocated);
    memset(&seqInfo, 0, sizeof(seqInfo));

    scaleHeightAlign = (pAttr->support2AlignScaler == TRUE) ? 2 : 8;
    VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_GET_SEQ_INFO, &seqInfo);
    productId = pstChnRes->stVpuChnInfo.stHandle->productId;
    if (productId == PRODUCT_ID_960) {
        pDramCfg = &dramCfg;
        VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, GET_DRAM_CONFIG, pDramCfg);
    }

    height = seqInfo.picHeight;
    maxV = pstChnRes->stVpuChnInfo.maxVerticalMV;
    if (pstChnRes->stVpuChnInfo.eInPlaceBufMode)
        height += VPU_ALIGN4(maxV + 8);

    totalFbCount = tiledFbCount + linearFbCount;
    if (PRODUCT_ID_W_SERIES(productId))
        format = (seqInfo.lumaBitdepth > 8 || seqInfo.chromaBitdepth > 8) ? FORMAT_420_P10_16BIT_LSB : FORMAT_420;

    if (pstChnRes->stVpuChnInfo.bitFormat == STD_VP9) {
        framebufStride = CalcStride(VPU_ALIGN64(seqInfo.picWidth), height, format, pstChnRes->stVpuChnInfo.cbcrInterleave, COMPRESSED_FRAME_MAP, TRUE);
        framebufHeight = VPU_ALIGN64(height);
        framebufSize = VPU_GetFrameBufSize(pstChnRes->stVpuChnInfo.stHandle->coreIdx, framebufStride, framebufHeight,
                                           COMPRESSED_FRAME_MAP, format, pstChnRes->stVpuChnInfo.cbcrInterleave, NULL);
        pstChnRes->stVpuChnInfo.u32framebufStride = framebufStride;
    } else if (pstChnRes->stVpuChnInfo.bitFormat == STD_AVS2) {
        framebufStride = CalcStride(seqInfo.picWidth, height, format, pstChnRes->stVpuChnInfo.cbcrInterleave, COMPRESSED_FRAME_MAP, FALSE);
        framebufHeight = VPU_ALIGN8(height);
        framebufSize = VPU_GetFrameBufSize(pstChnRes->stVpuChnInfo.stHandle->coreIdx, framebufStride, framebufHeight,
                                           COMPRESSED_FRAME_MAP, format, pstChnRes->stVpuChnInfo.cbcrInterleave, pDramCfg);
        pstChnRes->stVpuChnInfo.u32framebufStride = framebufStride;
    } else {
        pstChnRes->stVpuChnInfo.u32framebufStride = VPU_ALIGN32(seqInfo.picWidth);
        framebufStride = CalcStride(seqInfo.picWidth, height, format, pstChnRes->stVpuChnInfo.cbcrInterleave, COMPRESSED_FRAME_MAP, FALSE);
        framebufHeight = VPU_ALIGN32(height);
        framebufSize = VPU_GetFrameBufSize(pstChnRes->stVpuChnInfo.stHandle->coreIdx, framebufStride, framebufHeight,
                                           COMPRESSED_FRAME_MAP, format, pstChnRes->stVpuChnInfo.cbcrInterleave, pDramCfg);
    }

    osal_memset(&fbAllocInfo, 0x00, sizeof(fbAllocInfo));
    osal_memset(retFbArray, 0x00, sizeof(FrameBuffer) * totalFbCount);
    fbAllocInfo.format = format;
    fbAllocInfo.cbcrInterleave = pstChnRes->stVpuChnInfo.cbcrInterleave;
    fbAllocInfo.mapType = COMPRESSED_FRAME_MAP;
    fbAllocInfo.stride = framebufStride;
    fbAllocInfo.height = framebufHeight;
    fbAllocInfo.size = framebufSize;
    fbAllocInfo.lumaBitDepth = seqInfo.lumaBitdepth;
    fbAllocInfo.chromaBitDepth = seqInfo.chromaBitdepth;
    fbAllocInfo.num = tiledFbCount;
    fbAllocInfo.endian = VDI_128BIT_LITTLE_ENDIAN;
    fbAllocInfo.type = FB_TYPE_CODEC;
    osal_memset(retFbAddrs, 0x00, sizeof(vpu_buffer_t) * totalFbCount);

    if (framebufSize == 0)
        return TRUE;

    for (idx = 0; idx < tiledFbCount; idx++) {
        pvb = &retFbAddrs[idx];
        pvb->size = framebufSize;
        if (vdi_allocate_dma_memory(coreIndex, pvb, "comprs-frm-buf") < 0) {
            DBG_ERR(1755, "Failed to allocate frame buffer\n");
            pvb->size = 0;
            goto FAILED;
        }
        retFbArray[idx].bufY = pvb->phys_addr;
        retFbArray[idx].bufCb = (PhysicalAddress)-1;
        retFbArray[idx].bufCr = (PhysicalAddress)-1;
        retFbArray[idx].updateFbInfo = TRUE;
        retFbArray[idx].size = framebufSize;
        retFbArray[idx].width = seqInfo.picWidth;
    }
    linearFbStartIdx = idx;

    if (tiledFbCount != 0) {
        ret = VPU_DecAllocateFrameBuffer(pstChnRes->stVpuChnInfo.stHandle, fbAllocInfo, retFbArray);
        if (ret != RETCODE_SUCCESS) {
            DBG_ERR(1774, "Failed to allocate frame buffer, ret: 0x%08x.\n", ret);
            goto FAILED;
        }
    }

    if (linearFbCount != 0) {
        MI_U32 linearStride;
        MI_U32 picWidth;
        MI_U32 picHeight;
        MI_U32 fbHeight;
        Uint32 mapType = LINEAR_FRAME_MAP;
        FrameBufferFormat outFormat = pstChnRes->stVpuChnInfo.wtlFormat;

        picWidth = seqInfo.picWidth;
        picHeight = seqInfo.picHeight;
        fbHeight = picHeight;
        if (pstChnRes->stVpuChnInfo.bitFormat == STD_VP9)
            fbHeight = VPU_ALIGN64(picHeight);
        else if (pstChnRes->stVpuChnInfo.bitFormat == STD_AVS2)
            fbHeight = VPU_ALIGN8(picHeight);
        else if (productId == PRODUCT_ID_960 || productId == PRODUCT_ID_980)
            fbHeight = VPU_ALIGN32(picHeight);

        if (pstChnRes->stOutputPortMode.u16Width || pstChnRes->stOutputPortMode.u16Height) {
            ScalerInfo sclInfo;

            VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_GET_SCALER_INFO, &sclInfo);
            if (sclInfo.enScaler == TRUE) {
                picWidth = sclInfo.scaleWidth;
                picHeight = sclInfo.scaleHeight;
                if (pstChnRes->stVpuChnInfo.bitFormat == STD_VP9)
                    fbHeight = VPU_ALIGN64(picHeight);
                else
                    fbHeight = VPU_CEIL(picHeight, scaleHeightAlign);
            }
        }

        if (pstChnRes->stVpuChnInfo.bitFormat == STD_VP9)
            linearStride = CalcStride(VPU_ALIGN64(picWidth), picHeight, outFormat, pstChnRes->stVpuChnInfo.cbcrInterleave, mapType, TRUE);
        else
            linearStride = CalcStride(picWidth, picHeight, outFormat, pstChnRes->stVpuChnInfo.cbcrInterleave, mapType, FALSE);
        framebufSize = VPU_GetFrameBufSize(coreIndex, linearStride, fbHeight, mapType, outFormat, pstChnRes->stVpuChnInfo.cbcrInterleave, pDramCfg);
        if (pstChnRes->stVpuChnInfo.bCustomDisableFlag && pstChnRes->pstDevRes->eBufTileMode != E_MI_VDEC_OUTBUF_LAYOUT_LINEAR) {
            /* tiles of 128x32, which the receiver of a picture can ask for at any time */
            linearStride = ALIGN(picWidth, 128);
            fbHeight = VPU_ALIGN32(fbHeight);
            framebufSize = linearStride * (fbHeight + VPU_ALIGN32(fbHeight / 2));
        }
        if (framebufSize == 0) {
            _MI_VDEC_IMPL_ReleaseVideoMemory(coreIndex, retFbAddrs, totalFbCount);
            return TRUE;
        }

        for (idx = linearFbStartIdx; idx < totalFbCount; idx++) {
            pvb = &retFbAddrs[idx];
            pvb->size = framebufSize;
            if (vdi_allocate_dma_memory(coreIndex, pvb, "linear-frm-buf") < 0) {
                DBG_ERR(1843, "Failed to allocate frame buffer\n");
                pvb->size = 0;
                goto FAILED;
            }
            retFbArray[idx].bufY = pvb->phys_addr;
            retFbArray[idx].bufCb = -1;
            retFbArray[idx].bufCr = -1;
            retFbArray[idx].updateFbInfo = TRUE;
            retFbArray[idx].size = framebufSize;
            retFbArray[idx].width = picWidth;
        }

        fbAllocInfo.nv21 = pstChnRes->stVpuChnInfo.nv21;
        fbAllocInfo.format = outFormat;
        fbAllocInfo.num = linearFbCount;
        fbAllocInfo.mapType = mapType;
        fbAllocInfo.stride = linearStride;
        fbAllocInfo.height = fbHeight;
        ret = VPU_DecAllocateFrameBuffer(pstChnRes->stVpuChnInfo.stHandle, fbAllocInfo, &retFbArray[linearFbStartIdx]);
        if (ret != RETCODE_SUCCESS) {
            DBG_ERR(1867, "Failed to allocate frame buffer, ret: 0x%08x.\n", ret);
            goto FAILED;
        }
    }

    pstChnRes->stVpuChnInfo.fbAllocated = TRUE;
    VDEC_PRINT_WRN(1874, "chn:%d, allocate fb, fbAllocated:%d, instIndex:%d\n", pstChnRes->u32ChnId,
                   pstChnRes->stVpuChnInfo.fbAllocated, pstChnRes->stVpuChnInfo.stHandle->instIndex);
    return TRUE;

FAILED:
    _MI_VDEC_IMPL_ReleaseVideoMemory(coreIndex, retFbAddrs, totalFbCount);
    return FALSE;
}

static MI_BOOL _MI_VDEC_IMPL_RegisterFrameBuffers(MI_VDEC_ChnRes_t *pstChnRes)
{
    FrameBuffer *pFrame = pstChnRes->stVpuChnInfo.stFrame;
    Uint32 framebufStride = 0;
    RetCode result;
    DecInitialInfo *codecInfo = &pstChnRes->stVpuChnInfo.initialInfo;
    Uint32 numLinearFb = 0;
    Uint32 numFbcFb = 0;

    framebufStride = pstChnRes->stVpuChnInfo.u32framebufStride;
    numLinearFb = pstChnRes->stVpuChnInfo.linearNum;
    numFbcFb = pstChnRes->stVpuChnInfo.compressedNum;

    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        VDEC_BUG_ON(2019, !numLinearFb);
        VDEC_BUG_ON(2020, !numFbcFb);
    } else {
        VDEC_BUG_ON(2024, numLinearFb || !numFbcFb);
    }
    VDEC_BUG_ON(2026, !pstChnRes->stVpuChnInfo.fbAllocated);

    DBG_INFO(2028, "COMPRESSED: %d, LINEAR: %d\n", numFbcFb, numLinearFb);
    result = VPU_DecRegisterFrameBufferEx(pstChnRes->stVpuChnInfo.stHandle, pFrame, numFbcFb, numLinearFb, framebufStride,
                                          codecInfo->picHeight, COMPRESSED_FRAME_MAP);
    if (result != RETCODE_SUCCESS) {
        DBG_ERR(2032, "Register Frame Buffers failed, ret: 0x%08x.\n", result);
        return FALSE;
    }

    return TRUE;
}

static void _MI_VDEC_IMPL_GetFrameBufferNum(MI_VDEC_ChnRes_t *pstChnRes)
{
    if (pstChnRes->stVpuChnInfo.eInPlaceBufMode) {
        pstChnRes->stVpuChnInfo.compressedNum = pstChnRes->stVpuChnInfo.eInPlaceBufMode;
        if (pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount > pstChnRes->stVpuChnInfo.eInPlaceBufMode + 1) {
            DBG_WRN(2047, "Chn %d inplace mode(%d) but minFrameBufferCount(%d), decoder may not work well.\n", pstChnRes->u32ChnId,
                    pstChnRes->stVpuChnInfo.eInPlaceBufMode, pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount);
        }
        pstChnRes->stVpuChnInfo.bDynamicFbAlloc = TRUE;
    } else {
        pstChnRes->stVpuChnInfo.compressedNum = min(pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount,
                                                    pstChnRes->stChnAttr.stVdecVideoAttr.u32RefFrameNum + 1);
        if (pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount > pstChnRes->stChnAttr.stVdecVideoAttr.u32RefFrameNum + 1) {
            DBG_WRN(2064, "Chn %d minFrameBufferCount(%d) too large, use the limit u32RefFrameNum(%d) instead.\n", pstChnRes->u32ChnId,
                    pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount, pstChnRes->stChnAttr.stVdecVideoAttr.u32RefFrameNum);
        }
        pstChnRes->stVpuChnInfo.bDynamicFbAlloc = pstChnRes->stVpuChnInfo.bCustomDisableFlag ? FALSE : TRUE;
    }

    if (pstChnRes->stVpuChnInfo.bWtlEnable == TRUE) {
        if (pstChnRes->stVpuChnInfo.bDynamicFbAlloc == TRUE)
            pstChnRes->stVpuChnInfo.linearNum = 0;
        else
            pstChnRes->stVpuChnInfo.linearNum = pstChnRes->stVpuChnInfo.initialInfo.frameBufDelay + 4;
    } else {
        pstChnRes->stVpuChnInfo.linearNum = 0;
    }
}

/* pointers that came from the core and are no place in the buffer: go on behind the stream that is in it */
static void _MI_VDEC_IMPL_CheckPtr(MI_VDEC_ChnRes_t *pstChnRes)
{
    VPU_ChnInfo_t *pstChnInfo = &pstChnRes->stVpuChnInfo;
    PhysicalAddress begin = pstChnInfo->stEsRingMemInfo.phyAddr;
    PhysicalAddress end = begin + pstChnInfo->stEsRingMemInfo.u32BufSize;

    if (pstChnInfo->hw_rdPtr >= begin && pstChnInfo->hw_rdPtr <= pstChnInfo->hw_wrPtr && pstChnInfo->hw_wrPtr <= end)
        return;

    DBG_ERR(2795, "Chn %d rdPtr:0x%x, wrPtr: 0x%x, es buffer[0x%x, 0x%x].\n", pstChnRes->u32ChnId, pstChnInfo->hw_rdPtr, pstChnInfo->hw_wrPtr,
            begin, end);
    VPU_DecSetRdPtr(pstChnInfo->stHandle, pstChnInfo->end_wrPtr, TRUE);
    pstChnInfo->hw_rdPtr = pstChnInfo->end_wrPtr;
    pstChnInfo->hw_wrPtr = pstChnInfo->end_wrPtr;
}

MI_S32 _MI_VDEC_IMPL_BackRdptrAndUpdateWrptr(MI_VDEC_ChnRes_t *pstChnRes)
{
    RetCode eVpuRet;
    MI_VDEC_MemBufInfo_t *pstEsRingMemInfo = &pstChnRes->stVpuChnInfo.stEsRingMemInfo;
    PhysicalAddress wrPtr = 0;

    _MI_VDEC_IMPL_CheckPtr(pstChnRes);
    wrPtr = pstChnRes->stVpuChnInfo.hw_wrPtr;

    if (pstChnRes->stVpuChnInfo.bEndBufAvailable) {
        if (pstChnRes->stVpuChnInfo.end_wrPtr > wrPtr) {
            VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.Old_rdPtr, FALSE);
            pstChnRes->stVpuChnInfo.hw_rdPtr = pstChnRes->stVpuChnInfo.Old_rdPtr;
            eVpuRet = VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.end_wrPtr - wrPtr);
            if (eVpuRet != RETCODE_SUCCESS) {
                DBG_ERR(2147, "Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                return MI_ERR_VDEC_FAILED;
            }
            pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.end_wrPtr;
        }
    } else {
        if (pstChnRes->stVpuChnInfo.end_wrPtr > wrPtr) {
            VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.Old_rdPtr, FALSE);
            pstChnRes->stVpuChnInfo.hw_rdPtr = pstChnRes->stVpuChnInfo.Old_rdPtr;
            eVpuRet = VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.end_wrPtr - wrPtr);
            if (eVpuRet != RETCODE_SUCCESS) {
                DBG_ERR(2164, "Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                return MI_ERR_VDEC_FAILED;
            }
            pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.end_wrPtr;
        } else {
            if (pstChnRes->stVpuChnInfo.beg_wrPtr > (MI_U32)pstEsRingMemInfo->phyAddr) {
                eVpuRet = VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstEsRingMemInfo->phyAddr, TRUE);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(2178, "Chn %d set read pointer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    return MI_ERR_VDEC_FAILED;
                }
                pstChnRes->stVpuChnInfo.hw_rdPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.hw_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.Old_rdPtr = pstEsRingMemInfo->phyAddr;
                eVpuRet = VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle,
                                                       pstChnRes->stVpuChnInfo.beg_wrPtr - pstEsRingMemInfo->phyAddr);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(2188, "Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    return MI_ERR_VDEC_FAILED;
                }
                pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.beg_wrPtr;
                pstChnRes->stVpuChnInfo.end_wrPtr = pstChnRes->stVpuChnInfo.beg_wrPtr;
                pstChnRes->stVpuChnInfo.beg_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.bEndBufAvailable = TRUE;
            } else {
                eVpuRet = VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstEsRingMemInfo->phyAddr, TRUE);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(2206, "Chn %d set read pointer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    return MI_ERR_VDEC_FAILED;
                }
                pstChnRes->stVpuChnInfo.hw_rdPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.hw_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.Old_rdPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.end_wrPtr = pstChnRes->stVpuChnInfo.beg_wrPtr;
                pstChnRes->stVpuChnInfo.beg_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.bEndBufAvailable = TRUE;
            }
        }
    }

    _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stInputInfo.u32LeftStrmBytes =
        pstChnRes->stVpuChnInfo.end_wrPtr + pstChnRes->stVpuChnInfo.beg_wrPtr - pstChnRes->stVpuChnInfo.hw_rdPtr - pstEsRingMemInfo->phyAddr;
    pstChnRes->stChnStatus.u32LeftStreamBytes =
        pstChnRes->stVpuChnInfo.end_wrPtr + pstChnRes->stVpuChnInfo.beg_wrPtr - pstChnRes->stVpuChnInfo.hw_rdPtr - pstEsRingMemInfo->phyAddr;

    return MI_SUCCESS;
}

/* the core does not answer: _MI_VDEC_RestartCore() is to start it again */
static void _MI_VDEC_RequestRestart(MI_VDEC_DevRes_t *pstDevRes)
{
    if (pstDevRes->restartFailJiffies && time_before(jiffies, pstDevRes->restartFailJiffies + msecs_to_jiffies(VDEC_RESTART_RETRY_MS)))
        return;
    pstDevRes->restartFailJiffies = 0;
    pstDevRes->bRestart = TRUE;
}

static MI_S32 _MI_VDEC_DoReset(MI_VDEC_ChnRes_t *pstChnRes)
{
    DBG_WRN(2236, "chn%u VPU_SWReset 2020-2-15\n", pstChnRes->u32ChnId);
    CamOsTsemDown(&_semResetLock);
    if (VPU_SWReset(pstChnRes->stVpuChnInfo.stHandle->coreIdx, SW_RESET_SAFETY, pstChnRes->stVpuChnInfo.stHandle) != RETCODE_SUCCESS) {
        DBG_ERR(2239, "Failed to VPU_SWReset()\n");
        CamOsTsemUp(&_semResetLock);
        return MI_ERR_VDEC_NOMEM;
    }
    CamOsTsemUp(&_semResetLock);

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_IMPL_OpenDecoder(MI_VDEC_ChnRes_t *pstChnRes)
{
    RetCode retCode;
    DecOpenParam pop;

    memset(&pop, 0, sizeof(DecOpenParam));
    switch (pstChnRes->stChnAttr.eCodecType) {
    case E_MI_VDEC_CODEC_TYPE_H264:
        pop.bitstreamFormat = STD_AVC;
        break;
    case E_MI_VDEC_CODEC_TYPE_H265:
        pop.bitstreamFormat = STD_HEVC;
        break;
    default:
        DBG_ERR(2425, "Chn %d Not support CodecType %d.\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.eCodecType);
        return MI_ERR_VDEC_NOT_SUPPORT;
    }

    pop.bitstreamBuffer = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pop.bitstreamBufferSize = pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize;
    pop.mp4DeblkEnable = 0;
    pop.avcExtension = 0;
    pop.mp4Class = 0;
    pop.tiled2LinearEnable = 0;
    pop.tiled2LinearMode = 0;
    pop.wtlEnable = pstChnRes->stVpuChnInfo.bWtlEnable;
    pop.wtlMode = FF_FRAME;
    pop.cbcrInterleave = TRUE;
    pop.nv21 = FALSE;
    pop.cbcrOrder = 0;
    pop.bwbEnable = FALSE;
    pop.frameEndian = VDI_128BIT_LITTLE_ENDIAN;
    pop.streamEndian = VDI_128BIT_LITTLE_ENDIAN;
    pop.bitstreamMode = BS_MODE_PIC_END;
    pop.coreIdx = 0;
    pop.virtAxiID = 0;
    pop.bwOptimization = 0;
    pop.inPlaceBufferMode = pstChnRes->stVpuChnInfo.eInPlaceBufMode;
    pop.maxVerticalMV = pstChnRes->stVpuChnInfo.maxVerticalMV;
    pop.customDisableFlag = pstChnRes->stVpuChnInfo.bCustomDisableFlag;

    CamOsTsemDown(&_semResetLock);
    retCode = VPU_DecOpen(&pstChnRes->stVpuChnInfo.stHandle, &pop);
    CamOsTsemUp(&_semResetLock);
    if (retCode != RETCODE_SUCCESS) {
        DBG_ERR(2460, "Failed to vpu open decoder, ret: 0x%08x.\n", retCode);
        return MI_ERR_VDEC_FAILED;
    }

    pstChnRes->stVpuChnInfo.beg_wrPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.end_wrPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.hw_rdPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.bEndBufAvailable = TRUE;
    pstChnRes->stVpuChnInfo.bRetryCopyData = FALSE;
    pstChnRes->stVpuChnInfo.Old_rdPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;

    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bEnVpuLog)
        VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, ENABLE_LOGGING, 0);
    else
        VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DISABLE_LOGGING, 0);

    if (!pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
        if (pstChnRes->stVpuChnInfo.bWtlEnable == TRUE)
            VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_DISABLE_REORDER, 0);
    }

    return MI_SUCCESS;
}

/* the channel's instance goes back: with _semResetLock held, or the next owner's entries would be hit */
static void _MI_VDEC_ForgetInst(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes)
{
    pstDevRes->au8Inst2ChnMapping[pstChnRes->stVpuChnInfo.stHandle->instIndex] = MI_VDEC_INST_CHN_MAPPING_MAGIC_NUMBER;
    _MI_VDEC_ClearInst(&pstDevRes->vlc_inst, pstChnRes);
    _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
}

static MI_BOOL _MI_VDEC_IMPL_CloseDecoder(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_BOOL success = TRUE;
    MI_U32 timeout = 0;
    RetCode eRet = RETCODE_SUCCESS;
    MI_U32 u32TimeOutMs = 40;
    MI_U32 u32GiveUpMs = VDEC_CLOSE_TIMEOUT_MS;
    MI_BOOL bReset = FALSE;
    unsigned long first, cur, last, start;

    first = last = start = jiffies;
    VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, 0);

    while (TRUE) {
        if (pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex)) {
            if (pstChnRes->stVpuChnInfo.eDecState < DEC_STATE_DECODING) {
                DecInitialInfo *initialInfo = &pstChnRes->stVpuChnInfo.initialInfo;

                DBG_WRN(2530, "it maybe seq int not get result before close chanel, get seq int\n");
                VPU_DecCompleteSeqInit(pstChnRes->stVpuChnInfo.stHandle, initialInfo);
            } else {
                DecOutputInfo decOutputInfo;

                DBG_WRN(2534, "it maybe dec int not get result before close chanel, get dec int\n");
                VLOG_INFO(2535, "VPU_DecClose() : CLEAR REMAIN INTERRUPT\n");
                VPU_DecGetOutputInfo(pstChnRes->stVpuChnInfo.stHandle, &decOutputInfo);
                if ((decOutputInfo.decodingSuccess & 0x01) == 0 && (decOutputInfo.errorReason & 0xf0000000)) {
                    DBG_WRN(2540, "VPU_DecClose chn%u SWRese, err code:0xf0000000\n", pstChnRes->u32ChnId);
                    _MI_VDEC_DoReset(pstChnRes);
                }
            }
            _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
        }

        CamOsTsemDown(&_semResetLock);
        eRet = VPU_DecClose(pstChnRes->stVpuChnInfo.stHandle);
        if (eRet == RETCODE_SUCCESS || eRet == RETCODE_INVALID_HANDLE)
            _MI_VDEC_ForgetInst(pstDevRes, pstChnRes);
        CamOsTsemUp(&_semResetLock);

        cur = jiffies;
        if (time_after(cur, last + msecs_to_jiffies(u32TimeOutMs))) {
            last = cur;
            VDEC_PRINT_ERR(2559, "timeout tick from %lu to %lu, total %ums\n", first, cur, jiffies_to_msecs(_mi_time_diff(first, cur)));
            msleep(1);
        }

        if (eRet == RETCODE_SUCCESS) {
            _bCoreLost = FALSE;
            break;
        }

        if (eRet == RETCODE_INVALID_HANDLE)
            break;

        if (time_after(cur, start + msecs_to_jiffies(u32GiveUpMs)) || (eRet == RETCODE_VPU_RESPONSE_TIMEOUT && _bCoreLost)) {
            if (!bReset && !_bCoreLost && _MI_VDEC_DoReset(pstChnRes) == MI_SUCCESS) {
                bReset = TRUE;
                u32GiveUpMs = VDEC_RECLOSE_TIMEOUT_MS;
                start = jiffies;
                continue;
            }
            DBG_ERR(2570, "Chn %d the core does not close the decoder, eRet:%d, reset:%d, give it up\n", pstChnRes->u32ChnId, eRet, bReset);
            _bCoreLost = TRUE;
            _MI_VDEC_RequestRestart(pstDevRes);
            CamOsTsemDown(&_semResetLock);
            _MI_VDEC_ForgetInst(pstDevRes, pstChnRes);
            VPU_DecAbandon(pstChnRes->stVpuChnInfo.stHandle, bReset);
            CamOsTsemUp(&_semResetLock);
            if (!bReset) {
                memset(pstChnRes->stVpuChnInfo.stFbMem, 0, sizeof(pstChnRes->stVpuChnInfo.stFbMem));
                pstChnRes->stVpuChnInfo.fbAllocated = FALSE;
            }
            success = FALSE;
            break;
        }
        if (time_after(cur, start + msecs_to_jiffies(VDEC_CLOSE_SPIN_MS)))
            msleep(10);

        DBG_WRN(2577, "Wait Close 20200211 u32ChnId:%d, eRet:%d... PC=0x%x, LR=0x%x\n", pstChnRes->u32ChnId, eRet,
                vdi_read_register(0, 4), vdi_read_register(0, 8));
        if (eRet == RETCODE_VPU_STILL_RUNNING) {
            int index = 0;

            if (pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex)) {
                DecOutputInfo decOutputInfo;

                _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
                VLOG_INFO(2584, "VPU_DecClose() : CLEAR REMAIN INTERRUPT\n");
                VPU_DecGetOutputInfo(pstChnRes->stVpuChnInfo.stHandle, &decOutputInfo);
                if ((decOutputInfo.decodingSuccess & 0x01) == 0 && (decOutputInfo.errorReason & 0xf0000000)) {
                    DBG_WRN(2589, "VPU_DecClose chn%u SWRese, err code:0xf0000000\n", pstChnRes->u32ChnId);
                    _MI_VDEC_DoReset(pstChnRes);
                }
                continue;
            }

            if (pstDevRes->vlc_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex)) {
                _MI_VDEC_ClearInst(&pstDevRes->vlc_inst, pstChnRes);
                VLOG_INFO(2596, "VPU_DecClose() : CLEAR vlc_inst\n");
                if (_MI_VDEC_AllocateVlcBuffer(pstDevRes, pstChnRes) != TRUE)
                    DBG_ERR(2599, "VPU_DecClose chn%u _MI_VDEC_AllocateVlcBuffer Faild\n", pstChnRes->u32ChnId);
                /* that has closed the decoder, and the instance may have a new owner */
                if (pstChnRes->bInternalForceClose)
                    return TRUE;
                continue;
            }

            if (pstDevRes->u32DecodeTimeoutChnBitmap & (1 << pstChnRes->u32ChnId)) {
                DBG_WRN(2603, "close u32ChnId:%d need reset\n", pstChnRes->u32ChnId);
                continue;
            }

            for (index = 0; index < 62; index++)
                VPU_DecClrDispFlag(pstChnRes->stVpuChnInfo.stHandle, index);

            if (timeout > VDEC_CLOSE_LOOP_MAX)
                DBG_ERR(2613, "Close decoder timeout.\n");
            timeout++;
        } else if (eRet == RETCODE_VPU_RESPONSE_TIMEOUT) {
            DBG_ERR(2626, "VPU_DecClose() Error, RETCODE_VPU_RESPONSE_TIMEOUT eRet:%d\n", eRet);
        }
    }

    if (eRet != RETCODE_SUCCESS)
        DBG_ERR(2631, "VPU_DecClose() Error eRet:%d\n", eRet);

    pstChnRes->stVpuChnInfo.beg_wrPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.end_wrPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.hw_rdPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.Old_rdPtr = pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr;
    pstChnRes->stVpuChnInfo.bEndBufAvailable = TRUE;
    pstChnRes->stVpuChnInfo.bRetryCopyData = FALSE;
    pstChnRes->bSeqChange = FALSE;
    pstChnRes->bWaitFb = FALSE;
    _MI_VDEC_IMPL_ReleaseDecFrameBuffers(pstChnRes);

    CamOsTsemDown(&_semResetLock);
    if (vdi_get_instance_num(0) == 0) {
        pstChnRes->stVpuChnInfo.pstVlcBuf = NULL;
        if (!_MI_VDEC_ResetFreeVlcBuffer(0, pstDevRes, VDEC_VLC_BUF_SIZE)) {
            DBG_ERR(2649, "Reset vlc buffer failed.\n");
            success = FALSE;
        }
    }
    CamOsTsemUp(&_semResetLock);

    DBG_INFO(2654, "DONE.\n");
    return success;
}

static void _MI_VDEC_IMPL_CloseDecoderInternal(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_U32 u32TempInst = pstChnRes->stVpuChnInfo.stHandle->instIndex;

    VDEC_BUG_ON(2668, u32TempInst >= MAX_NUM_INSTANCE);
    VDEC_BUG_ON(2669, pstDevRes->au8Inst2ChnMapping[u32TempInst] != pstChnRes->u32ChnId);
    if (!_MI_VDEC_IMPL_CloseDecoder(pstDevRes, pstChnRes))
        DBG_ERR(2663, "Chn %d close decoder failed.\n", pstChnRes->u32ChnId);
    /* closing may need a VLC buffer, and end up here again */
    if (pstChnRes->bInternalForceClose)
        return;
    pstChnRes->bInternalForceClose = TRUE;
    pstChnRes->bStart = FALSE;
    pstChnRes->stChnStatus.eErrCode = E_MI_VDEC_ERR_CODE_OUT_OF_MEMORY;
    DBG_ERR(2671, "chn%u oocur err due to shortage of memory, please stop/close this channel!\n", pstChnRes->u32ChnId);
}

static MI_BOOL _MI_VDEC_IMPL_ReRegisterFrameBuffer(MI_VDEC_ChnRes_t *pstChnRes)
{
    _MI_VDEC_IMPL_GetFrameBufferNum(pstChnRes);
    if (!_MI_VDEC_IMPL_AllocateDecFrameBuffer(pstChnRes)) {
        DBG_ERR(2452, "Failed to allocate Frame buffer for chn %d Init\n", pstChnRes->u32ChnId);
    } else if (!_MI_VDEC_IMPL_RegisterFrameBuffers(pstChnRes)) {
        DBG_ERR(2461, "Chn %d Register Frame Buffers failed\n", pstChnRes->u32ChnId);
    } else {
        return TRUE;
    }
    _MI_VDEC_IMPL_CloseDecoderInternal(pstChnRes->pstDevRes, pstChnRes);
    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_CLOSE;
    return FALSE;
}

static MI_S32 _MI_VDEC_IMPL_CreateDecoder(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bMmuMma;
    Uint32 coreIdx = 0;
    RetCode retCode;
    ProductInfo productInfo;

    bSupportMaxSliceNum = !!enable_max_slice_number;
    pstDevRes->stFirmwareInfo.pu8Addr = vmalloc(VDEC_FW_BUF_SIZE);
    if (!pstDevRes->stFirmwareInfo.pu8Addr) {
        DBG_ERR(2689, "Vmalloc for vdec temp firmware buffer failed.");
        return MI_ERR_VDEC_NOMEM;
    }

    s32Ret = _MI_VDEC_IMPL_LoadFirmware(&pstDevRes->stFirmwareInfo, !pstDevRes->bDisableLowLatency ? VDEC_FW_PATH_NORMAL : VDEC_FW_PATH_LATENCY);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(2697, "Load firmware failed.\n");
        goto FAILED;
    }

    _MI_VDEC_IMPL_CheckFirmware(pstDevRes);

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma) {
        MDrv_MMU_AddClientId(VDEC_MMU_CLIENT_ID);
        MDrv_MMU_Enable(TRUE);
    }

    retCode = VPU_InitWithBitcode(coreIdx, (const Uint16 *)pstDevRes->stFirmwareInfo.pu8Addr, (pstDevRes->stFirmwareInfo.u32Size + 1) / 2);
    if (retCode != RETCODE_SUCCESS && retCode != RETCODE_CALLED_BEFORE) {
        DBG_ERR(2716, "Failed to vpu init with bitcode, ret: 0x%08x.\n", retCode);
        goto FAILED;
    }
    vfree(pstDevRes->stFirmwareInfo.pu8Addr);

    s32Ret = _MI_VDEC_VlcBufInit(pstDevRes);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(2727, "Failed to init vlc buffer, ret: %#x.\n", s32Ret);
        return MI_ERR_VDEC_FAILED;
    }

    PrintVpuProductInfo(coreIdx, &productInfo);
    pstDevRes->u32fwVersion = productInfo.fwVersion;
    pstDevRes->cyclePerTick = 32768;
    if (productInfo.stdDef1 & (1 << 27))
        pstDevRes->cyclePerTick = 256;

    return MI_SUCCESS;

FAILED:
    vfree(pstDevRes->stFirmwareInfo.pu8Addr);
    return MI_ERR_VDEC_FAILED;
}

static MI_S32 _MI_VDEC_IMPL_DestroyDecoder(MI_VDEC_DevRes_t *pstDevRes)
{
    RetCode ret;
    Uint32 coreIdx = 0;
    MI_BOOL bMmuMma = FALSE;

    _MI_VDEC_VlcBufDeInit(pstDevRes);
    ret = VPU_SWReset(coreIdx, SW_RESET_ON_BOOT, NULL);
    if (ret != RETCODE_SUCCESS)
        DBG_ERR(2757, "VPU_SWReset, ret: 0x%08x.\n", ret);

    ret = VPU_DeInit(coreIdx);
    if (ret != RETCODE_SUCCESS) {
        DBG_ERR(2763, "Failed to vpu deinit, ret: 0x%08x.\n", ret);
        return MI_ERR_VDEC_FAILED;
    }

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma)
        MDrv_MMU_RemoveClientId(VDEC_MMU_CLIENT_ID);

    return MI_SUCCESS;
}

MI_S32 _MI_VDEC_IMPL_UpdateBitStreamBuffer(MI_VDEC_ChnRes_t *pstChnRes)
{
    RetCode eVpuRet;
    MI_VDEC_MemBufInfo_t *pstEsRingMemInfo = &pstChnRes->stVpuChnInfo.stEsRingMemInfo;
    PhysicalAddress rdPtr = 0;
    PhysicalAddress wrPtr = 0;

    _MI_VDEC_IMPL_CheckPtr(pstChnRes);
    rdPtr = pstChnRes->stVpuChnInfo.hw_rdPtr;
    wrPtr = pstChnRes->stVpuChnInfo.hw_wrPtr;

    if (pstChnRes->s32EnqueuedDecodeOutBufCnt > 0 || pstChnRes->bSeqChange)
        goto EXIT;

    if (pstChnRes->stVpuChnInfo.bEndBufAvailable) {
        if (pstChnRes->stVpuChnInfo.end_wrPtr > wrPtr) {
            eVpuRet = VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.end_wrPtr - wrPtr);
            if (eVpuRet != RETCODE_SUCCESS) {
                DBG_ERR(2826, "Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                return MI_ERR_VDEC_FAILED;
            }
            pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.end_wrPtr;
        }
    } else {
        if (pstChnRes->stVpuChnInfo.end_wrPtr > wrPtr) {
            eVpuRet = VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.end_wrPtr - wrPtr);
            if (eVpuRet != RETCODE_SUCCESS) {
                DBG_ERR(2840, "Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                return MI_ERR_VDEC_FAILED;
            }
            pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.end_wrPtr;
        } else if (wrPtr <= rdPtr) {
            if (pstChnRes->stVpuChnInfo.beg_wrPtr > (MI_U32)pstEsRingMemInfo->phyAddr) {
                eVpuRet = VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstEsRingMemInfo->phyAddr, TRUE);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(2860, "Chn %d set read pointer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    return MI_ERR_VDEC_FAILED;
                }
                pstChnRes->stVpuChnInfo.hw_rdPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.hw_wrPtr = pstEsRingMemInfo->phyAddr;
                eVpuRet = VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle,
                                                       pstChnRes->stVpuChnInfo.beg_wrPtr - pstEsRingMemInfo->phyAddr);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(2869, "Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    return MI_ERR_VDEC_FAILED;
                }
                pstChnRes->stVpuChnInfo.hw_wrPtr = pstChnRes->stVpuChnInfo.beg_wrPtr;
                pstChnRes->stVpuChnInfo.end_wrPtr = pstChnRes->stVpuChnInfo.beg_wrPtr;
                pstChnRes->stVpuChnInfo.beg_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.bEndBufAvailable = TRUE;
            } else {
                eVpuRet = VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstEsRingMemInfo->phyAddr, TRUE);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(2887, "Chn %d set read pointer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    return MI_ERR_VDEC_FAILED;
                }
                pstChnRes->stVpuChnInfo.hw_rdPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.hw_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.beg_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.end_wrPtr = pstEsRingMemInfo->phyAddr;
                pstChnRes->stVpuChnInfo.bEndBufAvailable = TRUE;
                pstChnRes->stVpuChnInfo.bRetryCopyData = TRUE;
            }
        }
    }

EXIT:
    _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stInputInfo.u32LeftStrmBytes =
        pstChnRes->stVpuChnInfo.end_wrPtr + pstChnRes->stVpuChnInfo.beg_wrPtr - pstChnRes->stVpuChnInfo.hw_rdPtr - pstEsRingMemInfo->phyAddr;
    pstChnRes->stChnStatus.u32LeftStreamBytes =
        pstChnRes->stVpuChnInfo.end_wrPtr + pstChnRes->stVpuChnInfo.beg_wrPtr - pstChnRes->stVpuChnInfo.hw_rdPtr - pstEsRingMemInfo->phyAddr;

    return MI_SUCCESS;
}

static void _MI_VDEC_IMPL_AddPtsToQueueTail(MI_VDEC_ChnRes_t *pstChnRes, MI_U64 u64Pts, PhysicalAddress phyStartAddr, PhysicalAddress phyEndAddr)
{
    MI_VDEC_PtsInfoNode_t *pPtsInfoNode = NULL;

    pPtsInfoNode = CamOsMemAlloc(sizeof(MI_VDEC_PtsInfoNode_t));
    if (!pPtsInfoNode) {
        DBG_ERR(1114, "Alloc buffer and add pts to queue failed.\n");
        return;
    }

    CAM_OS_INIT_LIST_HEAD(&pPtsInfoNode->stPtsList);
    pPtsInfoNode->stPtsInfo.u64Pts = u64Pts;
    pPtsInfoNode->stPtsInfo.phyStartAddr = phyStartAddr;
    pPtsInfoNode->stPtsInfo.phyEndAddr = phyEndAddr;
    CAM_OS_LIST_ADD_TAIL(&pPtsInfoNode->stPtsList, &pstChnRes->stPtsList);
}

static MI_BOOL _MI_VDEC_QueryFreeVlcBuffer(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_S32 i = 0;

    down(&_semVlcBufLock);
    for (i = 0; i < COMMAND_QUEUE_DEPTH; i++) {
        if (pstDevRes->stVlcBuf[i].state == VLC_BUFFER_STATE_FREE) {
            up(&_semVlcBufLock);
            return TRUE;
        }
    }
    up(&_semVlcBufLock);

    return FALSE;
}

static MI_VDEC_VlcBuffer_t *_MI_VDEC_GetFreeVlcBuffer(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_S32 i = 0;
    MI_VDEC_VlcBuffer_t *pvlcBuf = NULL;

    down(&_semVlcBufLock);
    for (i = 0; i < COMMAND_QUEUE_DEPTH; i++) {
        if (pstDevRes->stVlcBuf[i].state == VLC_BUFFER_STATE_FREE) {
            pvlcBuf = &pstDevRes->stVlcBuf[i];
            pvlcBuf->state = VLC_BUFFER_STATE_READY;
            break;
        }
    }
    up(&_semVlcBufLock);

    return pvlcBuf;
}

static MI_BOOL _MI_VDEC_IMPL_ResetSramMemory(MI_BOOL bEnableTilemode, MI_BOOL bEnableRotate, MI_VDEC_TileMode_Status_e *peTileModeStatus)
{
    unsigned long coreIdx = 0;

    if ((bEnableTilemode && *peTileModeStatus == E_MI_VDEC_TILEMODE_ON) || (!bEnableTilemode && *peTileModeStatus == E_MI_VDEC_TILEMODE_OFF))
        return FALSE;

    if (bEnableRotate) {
        vpu_buffer_t vb;

        memset(&vb, 0, sizeof(vpu_buffer_t));
        if (vdi_get_sram_memory(coreIdx, &vb) < 0)
            VDEC_BUG_ON(1591, 1);
        if (vb.size == VDEC_SRAM_SIZE_ROTATE)
            return FALSE;
        vdi_free_sram_memory(coreIdx);
        vdi_allocate_sram_memory(coreIdx, bEnableRotate);
    } else {
        vdi_free_sram_memory(coreIdx);
        vdi_allocate_sram_memory(coreIdx, bEnableTilemode);
        *peTileModeStatus = (*peTileModeStatus == E_MI_VDEC_TILEMODE_OFF) ? E_MI_VDEC_TILEMODE_ON : E_MI_VDEC_TILEMODE_OFF;
    }

    return TRUE;
}

static void _MI_VDEC_IMPL_FreeFrameBuffer(Uint32 coreIdx, Uint32 idx, SequenceMemInfo *info)
{
    if (info->pFbMem[idx].size > 0) {
        vdi_free_dma_memory(coreIdx, &info->pFbMem[idx]);
        osal_memset(&info->pFbMem[idx], 0x00, sizeof(vpu_buffer_t));
    }

    if (info->vbFbcYTbl[idx].size > 0) {
        vdi_free_dma_memory(coreIdx, &info->vbFbcYTbl[idx]);
        osal_memset(&info->vbFbcYTbl[idx], 0x00, sizeof(vpu_buffer_t));
    }

    if (info->vbFbcCTbl[idx].size > 0) {
        vdi_free_dma_memory(coreIdx, &info->vbFbcCTbl[idx]);
        osal_memset(&info->vbFbcCTbl[idx], 0x00, sizeof(vpu_buffer_t));
    }
}

static MI_BOOL _MI_VDEC_IMPL_FreeFrameBuffers(MI_VDEC_ChnRes_t *pstChnRes)
{
    Uint32 idx;
    Uint32 coreIdx = pstChnRes->stVpuChnInfo.stHandle->coreIdx;
    /* too big for the stack, and channels change their size at the same time */
    static DEFINE_MUTEX(lock);
    static SequenceMemInfo seqMem;
    static DecGetFramebufInfo curFbInfo;

    mutex_lock(&lock);
    memset(&seqMem, 0, sizeof(SequenceMemInfo));
    VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_GET_FRAMEBUF_INFO, &curFbInfo);
    osal_memcpy(seqMem.pFbMem, pstChnRes->stVpuChnInfo.stFbMem, sizeof(pstChnRes->stVpuChnInfo.stFbMem));
    osal_memcpy(seqMem.vbFbcYTbl, curFbInfo.vbFbcYTbl, sizeof(curFbInfo.vbFbcYTbl));
    osal_memcpy(seqMem.vbFbcCTbl, curFbInfo.vbFbcCTbl, sizeof(curFbInfo.vbFbcCTbl));

    for (idx = 0; idx < MAX_REG_FRAME; idx++) {
        _MI_VDEC_IMPL_FreeFrameBuffer(coreIdx, idx, &seqMem);
        if (curFbInfo.vbMvCol[idx].size > 0)
            vdi_free_dma_memory(coreIdx, &curFbInfo.vbMvCol[idx]);
    }
    mutex_unlock(&lock);

    pstChnRes->stVpuChnInfo.fbAllocated = FALSE;
    VDEC_PRINT_WRN(1924, "chn:%d, allocate fb, fbAllocated:%d, instIndex:%d\n", pstChnRes->u32ChnId, pstChnRes->stVpuChnInfo.fbAllocated,
                   pstChnRes->stVpuChnInfo.stHandle->instIndex);

    return TRUE;
}

static void _MI_VDEC_IMPL_ForgetFrameBuffers(MI_VDEC_ChnRes_t *pstChnRes)
{
    VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_RESET_FRAMEBUF_INFO, NULL);
    pstChnRes->stVpuChnInfo.linearNum = 0;
    pstChnRes->stVpuChnInfo.compressedNum = 0;
    osal_memset(pstChnRes->stVpuChnInfo.stFbMem, 0x00, sizeof(pstChnRes->stVpuChnInfo.stFbMem));
    osal_memset(pstChnRes->stVpuChnInfo.stFrame, 0x00, sizeof(pstChnRes->stVpuChnInfo.stFrame));
}

static MI_BOOL _MI_VDEC_IMPL_SequenceChange(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *outputInfo)
{
    Uint32 sequenceChangeFlag = outputInfo->sequenceChanged;
    ScalerInfo sclInfo = {0};

    VDEC_PRINT_WRN(1947, "chn:%d, bAllocete:%d, instIndex:%d ----- SEQUENCE CHANGED -----, seq:0x%x, seq2:0x%x\n", pstChnRes->u32ChnId,
                   pstChnRes->stVpuChnInfo.fbAllocated, pstChnRes->stVpuChnInfo.stHandle->instIndex, outputInfo->sequenceChanged, sequenceChangeFlag);
    VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_GET_SEQ_INFO, &pstChnRes->stVpuChnInfo.initialInfo);

    DBG_INFO(1952, "sequenceChanged : %x\n", sequenceChangeFlag);
    DBG_INFO(1953, "SEQUENCE NO     : %d\n", pstChnRes->stVpuChnInfo.initialInfo.sequenceNo);
    DBG_INFO(1954, "DPB COUNT       : %d\n", pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount);
    DBG_INFO(1955, "BITDEPTH        : LUMA(%d), CHROMA(%d)\n", pstChnRes->stVpuChnInfo.initialInfo.lumaBitdepth,
             pstChnRes->stVpuChnInfo.initialInfo.chromaBitdepth);
    DBG_INFO(1956, "SIZE            : WIDTH(%d), HEIGHT(%d)\n", pstChnRes->stVpuChnInfo.initialInfo.picWidth,
             pstChnRes->stVpuChnInfo.initialInfo.picHeight);

    _MI_VDEC_IMPL_FreeFrameBuffers(pstChnRes);
    VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_RESET_FRAMEBUF_INFO, NULL);

    sclInfo.scaleWidth = CalcScaleDown(pstChnRes->stVpuChnInfo.initialInfo.picWidth,
                                       pstChnRes->stOutputPortMode.u16Width ? pstChnRes->stOutputPortMode.u16Width
                                                                            : pstChnRes->stVpuChnInfo.initialInfo.picWidth);
    sclInfo.scaleHeight = CalcScaleDown(pstChnRes->stVpuChnInfo.initialInfo.picHeight,
                                        pstChnRes->stOutputPortMode.u16Height ? pstChnRes->stOutputPortMode.u16Height
                                                                              : pstChnRes->stVpuChnInfo.initialInfo.picHeight);
    DBG_INFO(1971, "[SCALE INFO] %dx%d to %dx%d\n", pstChnRes->stVpuChnInfo.initialInfo.picWidth, pstChnRes->stVpuChnInfo.initialInfo.picHeight,
             sclInfo.scaleWidth, sclInfo.scaleHeight);
    sclInfo.enScaler = TRUE;
    if (VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_SET_SCALER_INFO, &sclInfo) != RETCODE_SUCCESS) {
        DBG_ERR(1975, "Failed to vpu set scaler info.\n");

        sclInfo.scaleWidth = pstChnRes->stVpuChnInfo.initialInfo.picWidth;
        sclInfo.scaleHeight = pstChnRes->stVpuChnInfo.initialInfo.picHeight;
        sclInfo.enScaler = FALSE;
        if (VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_SET_SCALER_INFO, &sclInfo) != RETCODE_SUCCESS) {
            DBG_ERR(1982, "Failed to vpu set scaler info.\n");
            return FALSE;
        }
    }

    pstChnRes->stVpuChnInfo.linearNum = 0;
    pstChnRes->stVpuChnInfo.compressedNum = 0;
    osal_memset(pstChnRes->stVpuChnInfo.stFbMem, 0x00, sizeof(pstChnRes->stVpuChnInfo.stFbMem));
    osal_memset(pstChnRes->stVpuChnInfo.stFrame, 0x00, sizeof(pstChnRes->stVpuChnInfo.stFrame));
    DBG_INFO(1993, "----------------------------\n");

    return TRUE;
}

static MI_S32 _MI_VDEC_IMPL_GetAndCheckBitstrmBuf(MI_VDEC_ChnRes_t *pstChnRes, PhysicalAddress *prdPtr, PhysicalAddress *pwrPtr)
{
    RetCode eVpuRet;
    MI_VDEC_MemBufInfo_t *pstEsRingMemInfo = &pstChnRes->stVpuChnInfo.stEsRingMemInfo;
    Uint32 size = 0;

    eVpuRet = VPU_DecGetBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, prdPtr, pwrPtr, &size);
    if (eVpuRet != RETCODE_SUCCESS) {
        DBG_ERR(2100, "Chn %d get bit stream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
        return MI_ERR_VDEC_FAILED;
    }

    /* a pointer outside the buffer: that of before the header */
    if (*pwrPtr < (MI_U32)pstEsRingMemInfo->phyAddr || *pwrPtr > (MI_U32)pstEsRingMemInfo->phyAddr + pstEsRingMemInfo->u32BufSize) {
        DBG_ERR(2106, "Chn %d write ptr(0x%x) err.\n", pstChnRes->u32ChnId, *pwrPtr);
        *pwrPtr = pstChnRes->stVpuChnInfo.hw_wrPtr;
    }
    if (*prdPtr < (MI_U32)pstEsRingMemInfo->phyAddr || *prdPtr > (MI_U32)pstEsRingMemInfo->phyAddr + pstEsRingMemInfo->u32BufSize) {
        DBG_ERR(2105, "Chn %d read ptr(0x%x) err.\n", pstChnRes->u32ChnId, *prdPtr);
        *prdPtr = pstChnRes->stVpuChnInfo.hw_rdPtr;
    }
    if (*prdPtr > *pwrPtr) {
        DBG_ERR(2112, "Chn %d get ptr err, rdPtr:%#08x, wrPtr:%#08x, buf range[%#08x,%#08x].\n", pstChnRes->u32ChnId, *prdPtr, *pwrPtr,
                (MI_U32)pstEsRingMemInfo->phyAddr, (MI_U32)pstEsRingMemInfo->phyAddr + pstEsRingMemInfo->u32BufSize);
        *prdPtr = *pwrPtr;
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VDEC_IMPL_CheckDecodeHeaderDone(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes)
{
    RetCode ret;
    SecAxiUse secAxiUse;
    const MI_U32 secondaryAXI = 0;
    DecInitialInfo *initialInfo = &pstChnRes->stVpuChnInfo.initialInfo;

    if (!(pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex))) {
        unsigned long cur_jiffies = jiffies;

        if (_mi_time_diff(pstChnRes->u64StartTimeout, cur_jiffies) < VDEC_INTERRUPT_TIMEOUT)
            return FALSE;

        if ((unsigned long)pstChnRes->u64StartTimeout > cur_jiffies) {
            DBG_ERR(2271, "Chn %d wait interrupt timeout, first:%lu, cur:%lu, diff:%lu, timeout:%u\n", pstChnRes->u32ChnId,
                    (unsigned long)pstChnRes->u64StartTimeout, cur_jiffies, _mi_time_diff(pstChnRes->u64StartTimeout, cur_jiffies),
                    VDEC_INTERRUPT_TIMEOUT);
        }
        DBG_WRN(2275, "Chn %d wait interrupt for seq init timeout, done_inst:0x%x, vlc_inst:0x%x\n", pstChnRes->u32ChnId, pstDevRes->done_inst,
                pstDevRes->vlc_inst);
        if (pstDevRes->done_inst || pstDevRes->vlc_inst) {
            int i = 0;

            for (i = 0; i < pstDevRes->u32MaxChnNum; i++) {
                if ((pstDevRes->done_inst & (1 << i)) || (pstDevRes->vlc_inst & (1 << i))) {
                    MI_U32 u32Chn = pstDevRes->au8Inst2ChnMapping[i];

                    if (u32Chn >= MI_VDEC_MAX_CHN_NUM) {
                        DBG_WRN(2283, "Chn %d (u32Chn >= MI_VDEC_MAX_CHN_NUM)\n", u32Chn);
                        continue;
                    }
                    DBG_WRN(2291, "Chn %d , start:%d, create:%d, ensys:%d, state:%d\n", u32Chn, _stModRes.astChnRes[u32Chn].bStart,
                            _stModRes.astChnRes[u32Chn].bCreate, _stModRes.astChnRes[u32Chn].bEnableSys,
                            _stModRes.astChnRes[u32Chn].stVpuChnInfo.eDecState);
                }
            }
        }
        /* no word from the core, ask it; again after the next timeout */
        pstChnRes->u64StartTimeout = cur_jiffies;
        if (pstChnRes->bHeaderTimeout)
            _MI_VDEC_RequestRestart(pstDevRes);
        pstChnRes->bHeaderTimeout = TRUE;
    } else {
        pstChnRes->bHeaderTimeout = FALSE;
    }

    _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
    /* written only with a result: without one, that of the last try would count again */
    initialInfo->seqInitErrReason = 0;
    ret = VPU_DecCompleteSeqInit(pstChnRes->stVpuChnInfo.stHandle, initialInfo);
    if (ret != RETCODE_SUCCESS) {
        if (pstChnRes->stVpuChnInfo.initialInfo.seqInitErrReason == WAVE5_ETCERR_INIT_SEQ_SPS_NOT_FOUND) {
            DBG_KMSG(2309, "Chn %d not found sps, retry initialization, ret: 0x%08x, SEQERR: 0x%08x.\n", pstChnRes->u32ChnId, ret,
                     pstChnRes->stVpuChnInfo.initialInfo.seqInitErrReason);
        } else if (pstChnRes->stVpuChnInfo.initialInfo.seqInitErrReason != 0) {
            DBG_KMSG(2318, "Chn %d seq init failed, retry initialization, ret: 0x%08x, SEQERR: 0x%08x.\n", pstChnRes->u32ChnId, ret,
                     pstChnRes->stVpuChnInfo.initialInfo.seqInitErrReason);
        } else {
            if (ret == RETCODE_REPORT_NOT_READY)
                DBG_INFO(2327, "Chn %d init seq not ready, try again.\n", pstChnRes->u32ChnId, ret, pstChnRes->stVpuChnInfo.initialInfo.seqInitErrReason);
            else
                DBG_ERR(2331, "Chn %d Failed to complete seq init, ret: 0x%08x, SEQERR: 0x%08x.\n", pstChnRes->u32ChnId, ret,
                        pstChnRes->stVpuChnInfo.initialInfo.seqInitErrReason);
            return FALSE;
        }
        _MI_VDEC_IMPL_BackRdptrAndUpdateWrptr(pstChnRes);
        pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_INIT_SEQ;
        return FALSE;
    } else {
        PhysicalAddress rdPtr;
        PhysicalAddress wrPtr;

        if (_MI_VDEC_IMPL_GetAndCheckBitstrmBuf(pstChnRes, &rdPtr, &wrPtr) != MI_SUCCESS) {
            DBG_ERR(2342, "Chn %d get and check bit stream buffer failed.\n", pstChnRes->u32ChnId);
            return FALSE;
        }
        pstChnRes->stVpuChnInfo.hw_rdPtr = rdPtr;
        pstChnRes->stVpuChnInfo.hw_wrPtr = wrPtr;
        DBG_KMSG(2348, "Chn %d init seq success.\n", pstChnRes->u32ChnId);
    }

    if (pstChnRes->stVpuChnInfo.bWtlEnable == TRUE)
        VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_SET_WTL_FRAME_FORMAT, &pstChnRes->stVpuChnInfo.wtlFormat);

    secAxiUse.u.wave.useIpEnable = (secondaryAXI & 0x01) ? TRUE : FALSE;
    secAxiUse.u.wave.useLfRowEnable = (secondaryAXI & 0x02) ? TRUE : FALSE;
    secAxiUse.u.wave.useBitEnable = (secondaryAXI & 0x04) ? TRUE : FALSE;
    secAxiUse.u.wave.useSclEnable = (secondaryAXI & 0x08) ? TRUE : FALSE;
    VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, SET_SEC_AXI, &secAxiUse);

    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        if (pstChnRes->stOutputPortMode.bScaleEnable == TRUE) {
            ScalerInfo sclInfo = {0};

            sclInfo.enScaler = pstChnRes->stOutputPortMode.bScaleEnable;
            sclInfo.scaleWidth = _MI_VDEC_IMPL_ScaledSize(pstChnRes, pstChnRes->stOutputPortMode.u16Width, initialInfo->picWidth);
            sclInfo.scaleHeight = _MI_VDEC_IMPL_ScaledSize(pstChnRes, pstChnRes->stOutputPortMode.u16Height, initialInfo->picHeight);
            if (VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DEC_SET_SCALER_INFO, &sclInfo) != RETCODE_SUCCESS) {
                DBG_ERR(2377, "Failed to VPU_DecGiveCommand(DEC_SET_SCALER_INFO)\n");
                return FALSE;
            }
        }
    }

    return TRUE;
}

static MI_BOOL _MI_VDEC_IMPL_DecodeHeader(MI_VDEC_ChnRes_t *pstChnRes)
{
    RetCode ret;

    pstChnRes->stVpuChnInfo.Old_rdPtr = pstChnRes->stVpuChnInfo.hw_rdPtr;
    ret = VPU_DecIssueSeqInit(pstChnRes->stVpuChnInfo.stHandle);
    if (ret == RETCODE_QUEUEING_FAILURE) {
        DBG_KMSG(2394, "Chn %d decoder_issue_seqinit queue fail, ret: 0x%08x.\n", pstChnRes->u32ChnId, ret);
        return FALSE;
    } else if (ret != RETCODE_SUCCESS) {
        DBG_ERR(2399, "Chn %d Failed to dec issue seq init, ret: %#08x.\n", pstChnRes->u32ChnId, ret);
        if (ret == RETCODE_VPU_RESPONSE_TIMEOUT)
            _MI_VDEC_RequestRestart(pstChnRes->pstDevRes);
        return FALSE;
    }

    pstChnRes->u64StartTimeout = jiffies;
    return TRUE;
}

#define VDEC_ES_BYTE(_i)    (*((MI_U8 *)pstEsRingMemInfo->pVirAddr + (dumpPtr - (MI_U32)pstEsRingMemInfo->phyAddr) + (_i)))

MI_S32 MI_VDEC_IMPL_CopyEsbufferFromUser(MI_U32 VdecChn, MI_VDEC_BufConf_t *pstBufConf, MI_VDEC_BufInfo_t *pstBufInfo)
{
    MI_U32 u32LeftSize = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    MI_VDEC_MemBufInfo_t *pstEsRingMemInfo = NULL;
    PhysicalAddress dumpPtr = 0;
    PhysicalAddress rdPtr = 0;
    PhysicalAddress phyStartAddr = 0;
    PhysicalAddress phyEndAddr = 0;
    MI_BOOL bRetryPush = FALSE;

    DBG_ENTER(2926, "");
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(2927, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    VDEC_BUG_ON(2928, !pstBufConf);
    VDEC_BUG_ON(2929, !pstBufInfo);

    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart != TRUE) {
        DBG_INFO(2935, "Chn %d not start.\n", VdecChn);
        pstChnRes->u32InDropCnt++;
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_NOT_START;
    }

    if (pstBufConf->u32BufSize > _stModRes.astChnRes[VdecChn].stVpuChnInfo.stEsRingMemInfo.u32BufSize) {
        DBG_ERR(2944, "Chn(%d) input data larger than bitstream buffer, input:%u bytes, totalbuffer:%d bytes.\n", VdecChn, pstBufConf->u32BufSize,
                _stModRes.astChnRes[VdecChn].stVpuChnInfo.stEsRingMemInfo.u32BufSize);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    pstEsRingMemInfo = &pstChnRes->stVpuChnInfo.stEsRingMemInfo;

RETRY_PUSH:
    _MI_VDEC_IMPL_CheckPtr(pstChnRes);
    rdPtr = pstChnRes->stVpuChnInfo.hw_rdPtr;
    pstChnRes->stVpuChnInfo.bRetryCopyData = FALSE;

    if (pstChnRes->stVpuChnInfo.bEndBufAvailable
        && pstChnRes->stVpuChnInfo.end_wrPtr + pstBufConf->u32BufSize <= (MI_U32)pstEsRingMemInfo->phyAddr + pstEsRingMemInfo->u32BufSize) {
        u32LeftSize = copy_from_user(pstEsRingMemInfo->pVirAddr + (pstChnRes->stVpuChnInfo.end_wrPtr - (MI_U32)pstEsRingMemInfo->phyAddr),
                                     pstBufConf->pu8UsrAddr, pstBufConf->u32BufSize);
        if (u32LeftSize) {
            DBG_ERR(2967, "Chn %d copy bitstream buffer failed, leftsize: %u, totalsize: %u.\n", VdecChn, u32LeftSize, pstBufConf->u32BufSize);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VDEC_FAILED;
        }
        mi_sys_VFlushInvCache(pstEsRingMemInfo->pVirAddr + (pstChnRes->stVpuChnInfo.end_wrPtr - (MI_U32)pstEsRingMemInfo->phyAddr),
                              pstBufConf->u32BufSize);
        phyStartAddr = pstChnRes->stVpuChnInfo.end_wrPtr;
        dumpPtr = pstChnRes->stVpuChnInfo.end_wrPtr;
        pstChnRes->stVpuChnInfo.end_wrPtr += pstBufConf->u32BufSize;
        phyEndAddr = pstChnRes->stVpuChnInfo.end_wrPtr;
    } else {
        pstChnRes->stVpuChnInfo.bEndBufAvailable = FALSE;
        if (pstChnRes->stVpuChnInfo.beg_wrPtr + pstBufConf->u32BufSize <= rdPtr) {
            u32LeftSize = copy_from_user(pstEsRingMemInfo->pVirAddr + (pstChnRes->stVpuChnInfo.beg_wrPtr - (MI_U32)pstEsRingMemInfo->phyAddr),
                                         pstBufConf->pu8UsrAddr, pstBufConf->u32BufSize);
            if (u32LeftSize) {
                DBG_ERR(2985, "Chn %d copy bitstream buffer failed, leftsize: %u, totalsize: %u.\n", VdecChn, u32LeftSize, pstBufConf->u32BufSize);
                CamOsTsemUp(&pstChnRes->semLock);
                return MI_ERR_VDEC_FAILED;
            }
            mi_sys_VFlushInvCache(pstEsRingMemInfo->pVirAddr + (pstChnRes->stVpuChnInfo.beg_wrPtr - (MI_U32)pstEsRingMemInfo->phyAddr),
                                  pstBufConf->u32BufSize);
            phyStartAddr = pstChnRes->stVpuChnInfo.beg_wrPtr;
            dumpPtr = pstChnRes->stVpuChnInfo.beg_wrPtr;
            pstChnRes->stVpuChnInfo.beg_wrPtr += pstBufConf->u32BufSize;
            phyEndAddr = pstChnRes->stVpuChnInfo.beg_wrPtr;
        } else {
            _MI_VDEC_IMPL_UpdateBitStreamBuffer(pstChnRes);
            if (pstChnRes->stVpuChnInfo.bRetryCopyData && !bRetryPush) {
                VDEC_PRINT_WRN(3005, "Chn %d stream buf full, input(%d), available(%d), Left(%d), beg_wrPtr(0x%x), end_wrPtr(0x%x), "
                               "hw_rdPtr(0x%x), hw_wrPtr(0x%x), es phyAddr(0x%x), size(%u).\n",
                               VdecChn, pstBufConf->u32BufSize, rdPtr - pstChnRes->stVpuChnInfo.beg_wrPtr,
                               pstChnRes->stVpuChnInfo.end_wrPtr + pstChnRes->stVpuChnInfo.beg_wrPtr - pstChnRes->stVpuChnInfo.hw_rdPtr
                                   - (MI_U32)pstEsRingMemInfo->phyAddr,
                               pstChnRes->stVpuChnInfo.beg_wrPtr, pstChnRes->stVpuChnInfo.end_wrPtr, pstChnRes->stVpuChnInfo.hw_rdPtr,
                               pstChnRes->stVpuChnInfo.hw_wrPtr, (MI_U32)pstEsRingMemInfo->phyAddr, pstEsRingMemInfo->u32BufSize);
                bRetryPush = TRUE;
                goto RETRY_PUSH;
            }
            if (pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt == 0)
                mi_sys_NotifyWakeupISREventByChn(pstChnRes->pstDevRes->hMiDev, 0, pstChnRes->u32ChnId);
            CamOsTsemUp(&pstChnRes->semLock);
            return MI_ERR_VDEC_BUF_FULL;
        }
    }

    _MI_VDEC_IMPL_UpdateBitStreamBuffer(pstChnRes);
    _MI_VDEC_IMPL_AddPtsToQueueTail(pstChnRes, pstBufConf->u64TargetPts, phyStartAddr, phyEndAddr);
    pstChnRes->stChnStatus.u32RecvStreamFrames++;
    _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u32SendCnt++;
    _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u64SendStrmSize += pstBufConf->u32BufSize;

    if (_stVdecDbgInfo.bEnableAnalyzePerformance) {
        if (0 == dumpPtr || pstBufConf->u32BufSize < 5) {
            DBG_WRN(3047, "(0 == dumpPtr || pstBufConf->u32BufSize < 5)\n");
        } else {
            if (VDEC_ES_BYTE(0) == 0x00 && VDEC_ES_BYTE(1) == 0x00 && VDEC_ES_BYTE(2) == 0x00 && VDEC_ES_BYTE(3) == 0x01
                && (VDEC_ES_BYTE(4) == 0x65 || VDEC_ES_BYTE(4) == 0x26 || VDEC_ES_BYTE(4) == 0x41 || VDEC_ES_BYTE(4) == 0x21 || VDEC_ES_BYTE(4) == 0x61
                    || VDEC_ES_BYTE(4) == 0x02 || VDEC_ES_BYTE(4) == 0x00 || VDEC_ES_BYTE(4) == 0x01))
                _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stInputInfo.u16InputSendCnt++;
        }
    }

    if (_stVdecDbgInfo.stChnDbgInfo[VdecChn].bDumpBS) {
        DBG_INFO(3071, "Chn(%d) dump bitstream, Size:%d, (pa:%x, va_kern:%p)\n", VdecChn, pstBufConf->u32BufSize, dumpPtr,
                 pstEsRingMemInfo->pVirAddr + (dumpPtr - (MI_U32)pstEsRingMemInfo->phyAddr));
        _MI_VDEC_IMPL_DebugDumpAppPushEs(VdecChn, pstEsRingMemInfo->pVirAddr + (dumpPtr - (MI_U32)pstEsRingMemInfo->phyAddr),
                                         pstBufConf->u32BufSize, pstChnRes);
    }

    if (pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt == 0)
        mi_sys_NotifyWakeupISREventByChn(pstChnRes->pstDevRes->hMiDev, 0, pstChnRes->u32ChnId);
    CamOsTsemUp(&pstChnRes->semLock);

    return MI_SUCCESS;
}

int _DIVP_SCALING_ISR_CALLBK_FUNC(DIVP_Scaling_Task_t *pstSCLTask, MI_BOOL bSuccess)
{
    MI_VDEC_SclInfo_t *pstSclInfo = NULL;

    if (pstSCLTask) {
        pstSclInfo = container_of(pstSCLTask, MI_VDEC_SclInfo_t, stDVIPScalingTask);
        VDEC_BUG_ON(3698, pstSclInfo->eSCLTaskStatus != TASK_WORKING);
        if (bSuccess == TRUE)
            pstSclInfo->eSCLTaskStatus = TASK_SUCCESS;
        else
            pstSclInfo->eSCLTaskStatus = TASK_FAILED;

        if (pstSclInfo && pstSclInfo->bScalingTaskPending) {
            pstSclInfo->bScalingTaskPending = FALSE;
            mi_sys_NotifyWakeupISREventByChn(_stModRes.astDevRes[0].hMiDev, 0,
                                             container_of(pstSclInfo, MI_VDEC_ChnRes_t, stSclInfo)->u32ChnId);
        }
    }

    return 0;
}

static MI_S32 _MI_VDEC_EnqueueDIVPScalingTask(MI_VDEC_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret;
    MI_VDEC_SclInfo_t stTmpSclInfo;
    MI_SYS_FrameData_t *pstSrc = &pstOutputTask->pastOutputPortBufInfo[1]->stFrameData;
    MI_SYS_FrameData_t *pstDst = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;

    /* the whole picture is scaled: say where its visible part ends up */
    pstDst->stContentCropWindow.u16X = pstSrc->stContentCropWindow.u16X * pstDst->u16Width / pstSrc->u16Width;
    pstDst->stContentCropWindow.u16Y = pstSrc->stContentCropWindow.u16Y * pstDst->u16Height / pstSrc->u16Height;
    pstDst->stContentCropWindow.u16Width = pstSrc->stContentCropWindow.u16Width * pstDst->u16Width / pstSrc->u16Width;
    pstDst->stContentCropWindow.u16Height = pstSrc->stContentCropWindow.u16Height * pstDst->u16Height / pstSrc->u16Height;

    memcpy(&stTmpSclInfo, &pstChnRes->stSclInfo, sizeof(MI_VDEC_SclInfo_t));
    pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData = pstOutputTask;
    pstChnRes->stSclInfo.eSCLTaskStatus = TASK_WORKING;
    pstChnRes->stSclInfo.bScalingTaskPending = TRUE;
    pstChnRes->stSclInfo.stDVIPScalingTask.srcFrameData = *pstSrc;
    pstChnRes->stSclInfo.stDVIPScalingTask.dstFrameData = *pstDst;
    pstChnRes->stSclInfo.stDVIPScalingTask.finish_notifier_call = _DIVP_SCALING_ISR_CALLBK_FUNC;

    s32Ret = mi_divp_EnqueueSclTask(&pstChnRes->stSclInfo.stDVIPScalingTask);
    if (s32Ret != E_MI_SYS_TASK_RUNING) {
        memcpy(&pstChnRes->stSclInfo, &stTmpSclInfo, sizeof(MI_VDEC_SclInfo_t));
        if (s32Ret == E_MI_SYS_TASK_RETRY_LATER)
            s32Ret = E_MI_SYS_TASK_RUNING;
        else if (s32Ret != E_MI_SYS_TASK_DROP)
            VDEC_BUG_ON(3747, 1);
    }

    return s32Ret;
}

static void _MI_VDEC_CheckAndPrintDecErrReason(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *pstDecOutputInfo)
{
    MI_S32 i = 0;
    MI_S32 s32CurIndex = -1;

    for (i = 0; i < VDEC_ERR_INFO_NUM; i++) {
        if (pstChnRes->astPreErrInfo[i].u32ErrReason == 0) {
            pstChnRes->astPreErrInfo[i].u32ErrReason = pstDecOutputInfo->errorReason;
            pstChnRes->astPreErrInfo[i].lastJiffies = jiffies;
            pstChnRes->astPreErrInfo[i].u32Cnt++;
            s32CurIndex = i;
            break;
        } else if (pstChnRes->astPreErrInfo[i].u32ErrReason == pstDecOutputInfo->errorReason) {
            pstChnRes->astPreErrInfo[i].u32Cnt++;
            s32CurIndex = i;
            break;
        }
    }

    if (s32CurIndex == -1 || pstChnRes->astPreErrInfo[s32CurIndex].u32Cnt == 1) {
        DBG_WRN(3784, "Chn %d vpu get output info failed, error(0x%08x) reason(0x%08x), reasonExt(0x%08x),nalType: %d.\n", pstChnRes->u32ChnId,
                pstDecOutputInfo->decodingSuccess, pstDecOutputInfo->errorReason, pstDecOutputInfo->errorReasonExt, pstDecOutputInfo->nalType);
    } else if (_mi_time_diff(pstChnRes->astPreErrInfo[s32CurIndex].lastJiffies, jiffies) > VDEC_ERR_PRINT_INTERVAL) {
        pstChnRes->astPreErrInfo[s32CurIndex].lastJiffies = jiffies;
        DBG_WRN(3793, "Chn %d vpu get output info failed (%d)times, error(0x%08x) reason(0x%08x), reasonExt(0x%08x),nalType: %d.\n",
                pstChnRes->u32ChnId, pstChnRes->astPreErrInfo[s32CurIndex].u32Cnt, pstDecOutputInfo->decodingSuccess,
                pstDecOutputInfo->errorReason, pstDecOutputInfo->errorReasonExt, pstDecOutputInfo->nalType);
    }
}

static MI_S32 _MI_VDEC_IMPL_RleaseFrameCallBack(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurryPort, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    mi_vdec_DispFrame_t *pstDispFrm = NULL;

    VDEC_BUG_ON(3803, !pstChnCurryPort);
    if (pstChnCurryPort->u32ChnId >= _u32MaxChnNum) {
        DBG_EXIT_ERR(3804, "Chn Id(%d) is illegal.\n", pstChnCurryPort->u32ChnId);
        return E_MI_ERR_INVALID_CHNID;
    }

    pstChnRes = _stModRes.astChnRes + pstChnCurryPort->u32ChnId;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_SUCCESS;
    }
    if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_JPEG) {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_SUCCESS;
    }

    VDEC_BUG_ON(3822, !pstBufInfo);
    VDEC_BUG_ON(3823, pstChnCurryPort->eModId != E_MI_MODULE_ID_VDEC);
    VDEC_BUG_ON(3824, pstChnCurryPort->u32ChnId >= MI_VDEC_MAX_CHN_NUM);
    VDEC_BUG_ON(3825, pstChnCurryPort->u32PortId != 0);
    VDEC_BUG_ON(3826, pstBufInfo->eBufType != E_MI_SYS_BUFDATA_META);

    pstDispFrm = pstBufInfo->stMetaData.pVirAddr;
    VDEC_BUG_ON(3829, !pstDispFrm);
    if (pstChnRes->bStart && CamOsAtomicRead(&pstChnRes->u32FastChnId) == CamOsAtomicRead(&pstDispFrm->u32FastChnId)) {
        if (pstDispFrm->s32Idx < 0) {
            DBG_INFO(3836, "Chn %d ignore display buffer, index: %d.\n", pstChnCurryPort->u32ChnId, pstDispFrm->s32Idx);
        } else {
            pstChnRes->u32DisplayedBufCnt--;
            VPU_DecClrDispFlag(pstChnRes->stVpuChnInfo.stHandle, pstDispFrm->s32Idx);
            DBG_INFO(3842, "Chn %d clear display flag, index: %d.\n", pstChnCurryPort->u32ChnId, pstDispFrm->s32Idx);
        }
    } else {
        DBG_INFO(3847, "Chn(%d) fast id not match, ignore display buffer.\n", pstChnCurryPort->u32ChnId);
    }
    /* decoding may have stopped for want of this buffer, and then no interrupt comes */
    if (pstChnRes->bStart && pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt == 0)
        mi_sys_NotifyWakeupISREventByChn(pstChnRes->pstDevRes->hMiDev, 0, pstChnRes->u32ChnId);
    CamOsTsemUp(&pstChnRes->semLock);

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_IMPL_GetFrameInfo(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *pDecOutputInfo, mi_vdec_DispFrame_t *pstGetDispFrm)
{
    VpuRect *pstRect = &pstChnRes->stVpuChnInfo.initialInfo.picCropRect;

    DBG_INFO(3861, "bufY[%x], bufCb[%x], [%d %d %d].\n", pDecOutputInfo->dispFrame.bufY, pDecOutputInfo->dispFrame.bufCb,
             pDecOutputInfo->dispFrame.width, pDecOutputInfo->dispFrame.height, pDecOutputInfo->dispFrame.stride);
    pstGetDispFrm->stFrmInfo.phyLumaAddr = pDecOutputInfo->dispFrame.bufY;
    pstGetDispFrm->stFrmInfo.phyChromaAddr = pDecOutputInfo->dispFrame.bufCb;
    pstGetDispFrm->stFrmInfo.u16Width = pDecOutputInfo->dispPicWidth;
    pstGetDispFrm->stFrmInfo.u16Height = pDecOutputInfo->dispPicHeight;
    pstGetDispFrm->stFrmInfo.u16Stride = pDecOutputInfo->dispFrame.stride;
    pstGetDispFrm->s32Idx = pDecOutputInfo->indexFrameDisplay;
    CamOsAtomicSet(&pstGetDispFrm->u32FastChnId, CamOsAtomicRead(&pstChnRes->u32FastChnId));

    if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H264) {
        pstGetDispFrm->ePixelFmt = E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264;
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H265) {
        pstGetDispFrm->ePixelFmt = E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265;
    } else {
        pstGetDispFrm->ePixelFmt = E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264;
        DBG_WRN(3890, "Unknow Type, Force Set To H264\n");
    }

    DBG_INFO(3907, "Decode[%u %u %u %u], disp[%u %u %u %u], init[%u %u %u %u].\n", pDecOutputInfo->rcDecoded.left, pDecOutputInfo->rcDecoded.right,
             pDecOutputInfo->rcDecoded.top, pDecOutputInfo->rcDecoded.bottom, pDecOutputInfo->rcDisplay.left, pDecOutputInfo->rcDisplay.right,
             pDecOutputInfo->rcDisplay.top, pDecOutputInfo->rcDisplay.bottom, pstChnRes->stVpuChnInfo.initialInfo.picCropRect.left,
             pstChnRes->stVpuChnInfo.initialInfo.picCropRect.right, pstChnRes->stVpuChnInfo.initialInfo.picCropRect.top,
             pstChnRes->stVpuChnInfo.initialInfo.picCropRect.bottom);
    if (pstChnRes->stOutputPortMode.bScaleEnable && pDecOutputInfo->decPicWidth && pDecOutputInfo->decPicHeight) {
        pstGetDispFrm->stDispInfo.u16CropLeft = pstRect->left * pDecOutputInfo->dispPicWidth / pDecOutputInfo->decPicWidth;
        pstGetDispFrm->stDispInfo.u16CropRight = pstRect->right * pDecOutputInfo->dispPicWidth / pDecOutputInfo->decPicWidth;
        pstGetDispFrm->stDispInfo.u16CropTop = pstRect->top * pDecOutputInfo->dispPicHeight / pDecOutputInfo->decPicHeight;
        pstGetDispFrm->stDispInfo.u16CropBottom = pstRect->bottom * pDecOutputInfo->dispPicHeight / pDecOutputInfo->decPicHeight;
    } else {
        pstGetDispFrm->stDispInfo.u16CropLeft = pstRect->left;
        pstGetDispFrm->stDispInfo.u16CropRight = pstRect->right;
        pstGetDispFrm->stDispInfo.u16CropTop = pstRect->top;
        pstGetDispFrm->stDispInfo.u16CropBottom = pstRect->bottom;
    }
    pstGetDispFrm->stDispInfo.u16Stride = pDecOutputInfo->dispFrame.stride;

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_VDEC_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U32 u32ChnId = 0;
    MI_BOOL bSetFastChnId = FALSE;
    MI_BOOL bIgnoreDropCnt = FALSE;
    MI_S32 s32Ret = E_MI_SYS_TASK_DONE;
    RetCode retCode;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    DecOutputInfo decOutputInfo;
    MI_VDEC_DevRes_t *pstDevRes = pUsrData;
    MI_VDEC_VlcBuffer_t *pstVlcBuf = NULL;
    MI_SYS_BufInfo_t *pstBufInfo = NULL;
    mi_vdec_DispFrame_t *pstDispFrm = NULL;

    DBG_ENTER(3937, "");
    VDEC_FIXED_POINT(2, 3939);

    u32ChnId = pstOutputTask->u32ChnId;
    if (u32ChnId >= _u32MaxChnNum)
        VDEC_BUG_ON(3945, 1);

    VDEC_FLOW_POINT(2, 3948);
    pstChnRes = _stModRes.astChnRes + u32ChnId;
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart != TRUE) {
        DBG_WRN(3953, "Chn %d not start\n", u32ChnId);
        pstChnRes->u32OutDropCnt++;
        goto EXIT_DROP;
    }
    if (pstChnRes->bTaskLost || pstChnRes->stVpuChnInfo.eDecState < DEC_STATE_DECODING) {
        DBG_WRN(3960, "Chn %d eDecState: %d.\n", u32ChnId, pstChnRes->stVpuChnInfo.eDecState);
        goto EXIT_DROP;
    }

    VDEC_FLOW_POINT(2, 3964);
    if (pstOutputTask->pOutputTaskDrvPrivData == (void *)VDEC_TASK_MAGIC_SCALING) {
        if (pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData == pstOutputTask) {
            if (pstChnRes->stSclInfo.eSCLTaskStatus == TASK_SUCCESS || pstChnRes->stSclInfo.eSCLTaskStatus == TASK_FAILED) {
                if (pstChnRes->stSclInfo.eSCLTaskStatus == TASK_SUCCESS) {
                    s32Ret = E_MI_SYS_TASK_DONE;
                    DBG_INFO(3977, "divp scaling done\n");
                } else {
                    s32Ret = E_MI_SYS_TASK_DROP;
                }
                pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData = NULL;
                pstChnRes->stSclInfo.eSCLTaskStatus = TASK_NONE;
            } else {
                s32Ret = E_MI_SYS_TASK_RUNING;
            }
        } else if (pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData == NULL) {
            s32Ret = _MI_VDEC_EnqueueDIVPScalingTask(pstChnRes, pstOutputTask);
        }

        if (s32Ret == E_MI_SYS_TASK_DONE)
            goto EXIT_DONE;
        else if (s32Ret == E_MI_SYS_TASK_RUNING)
            goto EXIT_RUNNING;
        else if (s32Ret == E_MI_SYS_TASK_DROP)
            goto EXIT_DROP;
        else
            VDEC_BUG_ON(4012, 1);
    }

    VDEC_FLOW_POINT(2, 4015);
    if (pstDevRes->vlc_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex)) {
        _MI_VDEC_ClearInst(&pstDevRes->vlc_inst, pstChnRes);
        if (_MI_VDEC_AllocateVlcBuffer(pstDevRes, pstChnRes) != TRUE)
            goto EXIT_DROP;
        goto EXIT_RUNNING;
    }

    if (!(pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex))) {
        unsigned long cur_jiffies = jiffies;

        if (_mi_time_diff((unsigned long)pstOutputTask->pOutputTaskDrvPrivData, cur_jiffies) < VDEC_INTERRUPT_TIMEOUT)
            goto EXIT_RUNNING;

        if ((unsigned long)pstOutputTask->pOutputTaskDrvPrivData > cur_jiffies) {
            DBG_ERR(4045, "Chn %d wait interrupt timeout, first:%lu, cur:%lu, diff:%lu, timeout:%u\n", u32ChnId,
                    (unsigned long)pstOutputTask->pOutputTaskDrvPrivData, cur_jiffies,
                    _mi_time_diff((unsigned long)pstOutputTask->pOutputTaskDrvPrivData, cur_jiffies), VDEC_INTERRUPT_TIMEOUT);
            VDEC_BUG_ON(4046, (unsigned long)pstOutputTask->pOutputTaskDrvPrivData > cur_jiffies);
        }
        DBG_WRN(4052, "Chn %d wait interrupt timeout, first:%lu, cur:%lu, diff:%lu, timeout:%u\n", u32ChnId,
                (unsigned long)pstOutputTask->pOutputTaskDrvPrivData, cur_jiffies,
                _mi_time_diff((unsigned long)pstOutputTask->pOutputTaskDrvPrivData, cur_jiffies), VDEC_INTERRUPT_TIMEOUT);
        pstDevRes->u32DecodeTimeoutChnBitmap |= 1 << pstChnRes->u32ChnId;
        _MI_VDEC_RequestRestart(pstDevRes);
        DBG_WRN(4056, "Chn %d wait interrupt timeout, done_inst:0x%x, vlc_inst:0x%x, enq:%d\n", pstChnRes->u32ChnId, pstDevRes->done_inst,
                pstDevRes->vlc_inst, pstChnRes->s32EnqueuedDecodeOutBufCnt);
        if (pstDevRes->done_inst || pstDevRes->vlc_inst) {
            int i = 0;

            for (i = 0; i < pstDevRes->u32MaxChnNum; i++) {
                if ((pstDevRes->done_inst & (1 << i)) || (pstDevRes->vlc_inst & (1 << i))) {
                    MI_U32 u32Chn = pstDevRes->au8Inst2ChnMapping[i];

                    if (u32Chn >= MI_VDEC_MAX_CHN_NUM) {
                        DBG_WRN(4064, "Chn %d (u32Chn >= MI_VDEC_MAX_CHN_NUM)\n", u32Chn);
                        continue;
                    }
                    DBG_WRN(4072, "Chn %d , start:%d, create:%d, ensys:%d, state:%d\n", u32Chn, _stModRes.astChnRes[u32Chn].bStart,
                            _stModRes.astChnRes[u32Chn].bCreate, _stModRes.astChnRes[u32Chn].bEnableSys,
                            _stModRes.astChnRes[u32Chn].stVpuChnInfo.eDecState);
                }
            }
        }
        goto EXIT_DROP;
    }

    _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
    pstOutputTask->pOutputTaskDrvPrivData = (void *)jiffies;
    VDEC_FLOW_POINT(2, 4092);

    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[1] ? pstOutputTask->pastOutputPortBufInfo[1] : pstOutputTask->pastOutputPortBufInfo[0];
        if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_META) {
            DBG_ERR(4100, "Chn %d buffer type(%d) err, it should be %d.\n", u32ChnId, pstBufInfo->eBufType, E_MI_SYS_BUFDATA_META);
            VDEC_BUG_ON(4101, pstBufInfo->eBufType != E_MI_SYS_BUFDATA_META);
        }
        pstDispFrm = pstBufInfo->stMetaData.pVirAddr;
        VDEC_BUG_ON(4105, !pstDispFrm);
        if (pstBufInfo->stMetaData.u32Size < sizeof(mi_vdec_DispFrame_t)) {
            DBG_WRN(4109, "Get meta data buffer size(%d) less than needed.\n", pstBufInfo->stMetaData.u32Size);
            bSetFastChnId = TRUE;
            goto EXIT_DROP;
        }
        memset(pstDispFrm, 0, sizeof(mi_vdec_DispFrame_t));
    }

    retCode = VPU_DecGetOutputInfo(pstChnRes->stVpuChnInfo.stHandle, &decOutputInfo);
    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        if (decOutputInfo.indexFrameDisplay >= 0)
            pstChnRes->u32DisplayedBufCnt++;
    }

    if (decOutputInfo.rdPtr > decOutputInfo.wrPtr) {
        if (decOutputInfo.indexFrameDecoded < 0) {
            pstChnRes->stVpuChnInfo.hw_wrPtr = decOutputInfo.wrPtr;
            DBG_KMSG(4144, "Chn %d ignore read ptr err, indexFrameDecoded:%d, sequenceChanged:%d.\n", u32ChnId, decOutputInfo.indexFrameDecoded,
                     decOutputInfo.sequenceChanged);
        } else {
            DBG_ERR(4151, "Chn %d read ptr err, rdPtr:%#08x, wrPtr:%#08x, buf range[%#08x,%#08x].\n", u32ChnId, decOutputInfo.rdPtr,
                    decOutputInfo.wrPtr, (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr,
                    (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr + pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize);
            pstChnRes->stVpuChnInfo.hw_rdPtr = decOutputInfo.wrPtr;
            pstChnRes->stVpuChnInfo.hw_wrPtr = decOutputInfo.wrPtr;
        }
    } else {
        pstChnRes->stVpuChnInfo.hw_rdPtr = decOutputInfo.rdPtr;
        pstChnRes->stVpuChnInfo.hw_wrPtr = decOutputInfo.wrPtr;
    }

    if (decOutputInfo.wrPtr < (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr
        || decOutputInfo.wrPtr > (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr + pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize) {
        DBG_WRN(4172, "Chn %d write ptr(0x%x) err, es buffer[0x%x 0x%x], indexDec:%d, seqChg:%d.\n", u32ChnId, decOutputInfo.wrPtr,
                (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr,
                (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr + pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize,
                decOutputInfo.indexFrameDecoded, decOutputInfo.sequenceChanged);
    }
    if (decOutputInfo.rdPtr < (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr
        || decOutputInfo.rdPtr > (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr + pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize) {
        DBG_WRN(4183, "Chn %d read ptr(0x%x) err, es buffer[0x%x 0x%x], indexDec:%d, seqChg:%d.\n", u32ChnId, decOutputInfo.wrPtr,
                (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr,
                (MI_U32)pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr + pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize,
                decOutputInfo.indexFrameDecoded, decOutputInfo.sequenceChanged);
        pstChnRes->stVpuChnInfo.hw_rdPtr = decOutputInfo.wrPtr;
    }

    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        if (!decOutputInfo.sequenceChanged && decOutputInfo.indexFrameDecoded == -1) {
            if (decOutputInfo.rdPtr > decOutputInfo.wrPtr)
                pstChnRes->stVpuChnInfo.hw_rdPtr = decOutputInfo.bytePosFrameStart;
            else
                pstChnRes->stVpuChnInfo.hw_rdPtr = decOutputInfo.rdPtr;
            pstChnRes->stVpuChnInfo.hw_wrPtr = decOutputInfo.wrPtr;
            _MI_VDEC_IMPL_CheckPtr(pstChnRes);
            DBG_WRN(4203, "Chn %d no available frame buffer.\n", pstChnRes->u32ChnId);
            goto EXIT_RUNNING;
        }
    }
    _MI_VDEC_IMPL_CheckPtr(pstChnRes);

    if (decOutputInfo.sequenceChanged) {
        DBG_INFO(4214, "Chn %d sequence changed, not free vlc buffer.\n", pstChnRes->u32ChnId);
    } else {
        if (decOutputInfo.indexFrameDecoded >= 0 || decOutputInfo.indexFrameDecoded == -2) {
            pstVlcBuf = _MI_VDEC_FindVlcBuffer(pstDevRes, decOutputInfo.VLCOutBufBase);
            if (!pstVlcBuf) {
                DBG_INFO(4222, "Chn %d, not found the vlc buffer address %x.\n", u32ChnId, decOutputInfo.VLCOutBufBase);
                goto EXIT_RUNNING;
            }
        }
    }

    if (retCode == RETCODE_REPORT_NOT_READY) {
        DBG_ERR(4230, "Chn %d report not ready.\n", u32ChnId);
        goto EXIT_RUNNING;
    }
    if (retCode != RETCODE_SUCCESS) {
        DBG_ERR(4235, "Chn %d vpu get output info failed, ret: 0x%08x.\n", u32ChnId, retCode);
        goto EXIT_RUNNING;
    }

    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        if (decOutputInfo.indexFrameDecoded >= 0) {
            memcpy(&pstChnRes->stOutputInfo[decOutputInfo.indexFrameDecoded].decOutputInfo, &decOutputInfo, sizeof(DecOutputInfo));
            _MI_VDEC_IMPL_GetPtsFromQueueHead(pstChnRes, &pstChnRes->stOutputInfo[decOutputInfo.indexFrameDecoded].u64Pts,
                                              decOutputInfo.bytePosFrameStart, decOutputInfo.bytePosFrameEnd);
        }
        if (decOutputInfo.indexFrameDecoded >= 0 && decOutputInfo.indexFrameDisplay < 0) {
            DBG_INFO(4253, "Chn %d no output frame.\n", pstChnRes->u32ChnId);
            bSetFastChnId = TRUE;
            goto EXIT_DROP;
        }

        _MI_VDEC_IMPL_GetFrameInfo(pstChnRes, &decOutputInfo, pstDispFrm);
        pstBufInfo->stMetaData.eDataFromModule = E_MI_MODULE_ID_VDEC;
        pstBufInfo->stMetaData.u32Size = sizeof(mi_vdec_DispFrame_t);
        if (decOutputInfo.indexFrameDisplay >= 0)
            pstBufInfo->u64Pts = pstChnRes->stOutputInfo[decOutputInfo.indexFrameDisplay].u64Pts;
        else
            pstBufInfo->u64Pts = pstChnRes->u64OldPts;
    }

    if (!(decOutputInfo.decodingSuccess & 0x01)) {
        if (decOutputInfo.errorReason & 0xf0000000) {
            DBG_WRN(4283, "chn%u SWRese, err code:0xf0000000\n", pstChnRes->u32ChnId);
            _MI_VDEC_DoReset(pstChnRes);
            pstChnRes->stVpuChnInfo.doFlush = FALSE;
            /* the core still waits for the frame buffers */
            if (!pstDevRes->bUpdateLinearInfo || (!decOutputInfo.sequenceChanged && decOutputInfo.indexFrameDecoded != -1))
                goto EXIT_DROP;
        } else if (decOutputInfo.errorReason == WAVE5_ETCERR_DEC_PIC_VCL_NOT_FOUND) {
            DBG_INFO(4290, "Chn %d drop frame, reason(0x%08x), nalType: %d.\n", u32ChnId, decOutputInfo.errorReason, decOutputInfo.nalType);
            bIgnoreDropCnt = TRUE;
            goto EXIT_DROP_PTS;
        } else if (decOutputInfo.errorReason == VDEC_ERR_DROP_FRAME) {
            DBG_KMSG(4296, "Chn %d drop frame, reason(0x%08x), nalType: %d.\n", u32ChnId, decOutputInfo.errorReason, decOutputInfo.nalType);
            goto EXIT_DROP_PTS;
        } else {
            if (decOutputInfo.errorReason == WAVE5_SYSERR_WATCHDOG_TIMEOUT || decOutputInfo.errorReason == VDEC_ERR_WATCHDOG_VLC) {
                DBG_ERR(4304, "chn:%d, instIndex:%d,0x%x, VLCoutBufBase=0x%x, WAVE5_SYSERR_WATCHDOG_TIMEOUT WAVE5_SYSERR_WATCHDOG_TIMEOUT, errorReason:0x%x\n",
                        pstChnRes->u32ChnId, pstChnRes->stVpuChnInfo.stHandle->instIndex, pstChnRes->stVpuChnInfo.stHandle->instIndex,
                        decOutputInfo.VLCOutBufBase, decOutputInfo.errorReason);
                pstChnRes->stVpuChnInfo.doFlush = TRUE;
            }
            if (decOutputInfo.nalType == 0 || decOutputInfo.nalType == 1 || decOutputInfo.nalType == 5 || decOutputInfo.nalType == 19)
                pstChnRes->stVpuChnInfo.decParam.skipframeMode = 1;
            _MI_VDEC_CheckAndPrintDecErrReason(pstChnRes, &decOutputInfo);
            goto EXIT_DROP_PTS;
        }
    }

    if (!decOutputInfo.sequenceChanged) {
        if (decOutputInfo.indexFrameDecoded == -1 && pstDevRes->bUpdateLinearInfo && !pstChnRes->bWaitFb) {
            DBG_ERR(5048, "Chn %d waiting frame buffer, indexFrameDecoded: %d, refFlags: %d.\n", u32ChnId, decOutputInfo.indexFrameDecoded,
                    decOutputInfo.refFlags);
            pstChnRes->bWaitFb = TRUE;
            _MI_VDEC_IMPL_FreeFrameBuffers(pstChnRes);
            _MI_VDEC_IMPL_ForgetFrameBuffers(pstChnRes);
            if (!_MI_VDEC_IMPL_ReRegisterFrameBuffer(pstChnRes))
                goto EXIT_DROP_PTS;
            goto EXIT_RUNNING;
        }
        pstChnRes->bWaitFb = FALSE;
        if (decOutputInfo.indexFrameDecoded < 0) {
            if (decOutputInfo.indexFrameDecoded == -1)
                DBG_KMSG(4333, "Chn %d no available frame buffer, indexFrameDecoded: %d, refFlags: %d.\n", u32ChnId,
                         decOutputInfo.indexFrameDecoded, decOutputInfo.refFlags);
            else if (decOutputInfo.indexFrameDecoded == -2)
                DBG_KMSG(4337, "Chn %d enable skipframeMode to drop frame, indexFrameDecoded: %d, refFlags: %d.\n", u32ChnId,
                         decOutputInfo.indexFrameDecoded, decOutputInfo.refFlags);
            else
                DBG_ERR(4341, "Chn %d error value, indexFrameDecoded: %d, refFlags: %d.\n", u32ChnId, decOutputInfo.indexFrameDecoded,
                        decOutputInfo.refFlags);
            goto EXIT_DROP;
        }
        if (pstChnRes->stVpuChnInfo.decParam.skipframeMode == 1) {
            pstChnRes->stVpuChnInfo.decParam.skipframeMode = 0;
            DBG_KMSG(4348, "Chn %d disable skipframeMode, indexFrameDecoded: %d.\n", u32ChnId, decOutputInfo.indexFrameDecoded);
        }
    }

    if (_stVdecDbgInfo.bEnableAnalyzePerformance) {
        if (pstChnRes->stVpuChnInfo.stHandle->CodecInfo->decInfo.firstCycleCheck == FALSE) {
            _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.frameCycle =
                (decOutputInfo.decDecodeEndTick - decOutputInfo.decHostCmdTick) * pstChnRes->pstDevRes->cyclePerTick;
            pstChnRes->stVpuChnInfo.stHandle->CodecInfo->decInfo.firstCycleCheck = TRUE;
        } else {
            _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.frameCycle =
                (decOutputInfo.decDecodeEndTick - pstChnRes->stVpuChnInfo.stHandle->CodecInfo->decInfo.PrevDecodeEndTick)
                * pstChnRes->pstDevRes->cyclePerTick;
        }
        pstChnRes->stVpuChnInfo.stHandle->CodecInfo->decInfo.PrevDecodeEndTick = decOutputInfo.decDecodeEndTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decHostCmdTick = decOutputInfo.decHostCmdTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decSeekStartTick = decOutputInfo.decSeekStartTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decSeekEndTick = decOutputInfo.decSeekEndTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decParseStartTick = decOutputInfo.decParseStartTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decParseEndTick = decOutputInfo.decParseEndTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decDecodeStartTick = decOutputInfo.decDecodeStartTick;
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stOutputInfo.decDecodeEndTick = decOutputInfo.decDecodeEndTick;
    }
    VDEC_STATE_TIME(4377, 3);

    VDEC_FLOW_POINT(2, 4380);
    if (decOutputInfo.sequenceChanged) {
        if (!_MI_VDEC_IMPL_SequenceChange(pstChnRes, &decOutputInfo)) {
            DBG_ERR(4387, "Chn %d sequence change failed.\n", u32ChnId);
        } else {
            DBG_WRN(4391, "Chn %d sequence changed, fbAllocated:%d, instIndex:%d\n", u32ChnId, pstChnRes->stVpuChnInfo.fbAllocated,
                    pstChnRes->stVpuChnInfo.stHandle->instIndex);
            if (pstDevRes->bUpdateLinearInfo && !pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
                /* the picture waits in the core, with its VLC buffer, for an output buffer of the new size */
                pstChnRes->bSeqChange = TRUE;
                pstChnRes->seqChangeJiffies = jiffies;
                bIgnoreDropCnt = TRUE;
                _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].au32TotalCnt[4]++;
                goto EXIT_DROP;
            }
            if (!_MI_VDEC_IMPL_ReRegisterFrameBuffer(pstChnRes))
                goto EXIT_DROP_PTS;
        }
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].au32TotalCnt[4]++;
        goto EXIT_RUNNING;
    }

    if (decOutputInfo.numOfErrMBs) {
        if (decOutputInfo.numOfErrMBs > decOutputInfo.numOfTotMBs)
            DBG_ERR(4428, "Chn %d total MB(%d) err, it should not be less than error MB(%d).\n", u32ChnId, decOutputInfo.numOfTotMBs,
                    decOutputInfo.numOfErrMBs);
        if (decOutputInfo.numOfErrMBs * 100 > decOutputInfo.numOfTotMBs * pstChnRes->stErrHandlePolicy.u8ErrMBPercentThreshold) {
            if (decOutputInfo.nalType == 19 || decOutputInfo.nalType == 5)
                pstChnRes->stNalLostStrategy.bLostUntilNextIdr = TRUE;
            else
                pstChnRes->stNalLostStrategy.bLostErrMBs = TRUE;
            DBG_INFO(4444, "Chn %d found error MB, drop frame,(ErrMBs:%d, ErrMBsInDisp: %d), nalType: %d, refFlags: %u.\n", u32ChnId,
                     decOutputInfo.numOfErrMBs, decOutputInfo.numOfErrMBsInDisplay, decOutputInfo.nalType, decOutputInfo.refFlags);
            goto EXIT_DROP_PTS;
        }
    }

    if (pstChnRes->stNalLostStrategy.bLostUntilNextIdr) {
        if (decOutputInfo.nalType == 0 || decOutputInfo.nalType == 1) {
            pstChnRes->stNalLostStrategy.bLostErrMBs = FALSE;
            DBG_INFO(4458, "Chn %d lost frame, nalType: %d, refFlags: %u.\n", u32ChnId, decOutputInfo.nalType, decOutputInfo.refFlags);
            goto EXIT_DROP_PTS;
        }
        pstChnRes->stNalLostStrategy.bLostUntilNextIdr = FALSE;
    } else if (pstChnRes->stNalLostStrategy.bLostErrMBs) {
        if ((decOutputInfo.nalType == 0 || decOutputInfo.nalType == 1) && decOutputInfo.refFlags != 1) {
            DBG_INFO(4473, "Chn %d lost frame, nalType: %d, refFlags: %u.\n", u32ChnId, decOutputInfo.nalType, decOutputInfo.refFlags);
            goto EXIT_DROP_PTS;
        }
        pstChnRes->stNalLostStrategy.bLostErrMBs = FALSE;
    }

    if (decOutputInfo.warnInfo) {
        if (decOutputInfo.warnInfo == VDEC_WARN_FRAME_NUM) {
            DBG_KMSG(4491, "Chn %d frame has wrong frame number, warnInfo:%#08x, nalType: %d.\n", u32ChnId, decOutputInfo.warnInfo,
                     decOutputInfo.nalType);
        } else {
            DBG_KMSG(4495, "Chn %d reference nal lost, warnInfo:%#08x, nalType: %d.\n", u32ChnId, decOutputInfo.warnInfo, decOutputInfo.nalType);
            if (pstChnRes->stNalLostStrategy.eNalLostStrategy == E_MI_VDEC_NALLOST_STRATEGY_LOST)
                pstChnRes->stNalLostStrategy.bLostErrFrm = TRUE;
            goto EXIT_DROP_PTS;
        }
    }

    if (pstChnRes->stNalLostStrategy.bLostErrFrm) {
        if (decOutputInfo.nalType == 0 || decOutputInfo.nalType == 1) {
            DBG_INFO(4509, "Chn %d lost frame, nalType: %d.\n", u32ChnId, decOutputInfo.nalType);
            goto EXIT_DROP_PTS;
        }
        pstChnRes->stNalLostStrategy.bLostErrFrm = FALSE;
    }

    if (!pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
        MI_U16 u16CropWidth;
        MI_U16 u16CropHeight;
        Uint32 u32Left;
        Uint32 u32Top;

        if (pstOutputTask->pastOutputPortBufInfo[1]) {
            pstBufInfo = pstOutputTask->pastOutputPortBufInfo[1];
            if ((PhysicalAddress)pstBufInfo->stFrameData.phyAddr[0] != decOutputInfo.dispFrame.bufY) {
                DBG_ERR(4526, "Chn %d check Y buffer err, bufY: 0x%08x, stFrameData.phyAddr[1]: 0x%08x.\n", u32ChnId, decOutputInfo.dispFrame.bufY,
                        (MI_U32)pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.phyAddr[0]);
                goto EXIT_RUNNING;
            }
        } else {
            pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
            if ((PhysicalAddress)pstBufInfo->stFrameData.phyAddr[0] != decOutputInfo.dispFrame.bufY) {
                DBG_ERR(4536, "Chn %d check Y buffer err, bufY: 0x%08x, stFrameData.phyAddr[0]: 0x%08x.\n", u32ChnId, decOutputInfo.dispFrame.bufY,
                        (MI_U32)pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0]);
                goto EXIT_RUNNING;
            }
        }

        u16CropWidth = pstChnRes->stVpuChnInfo.initialInfo.picCropRect.right - pstChnRes->stVpuChnInfo.initialInfo.picCropRect.left;
        u16CropHeight = pstChnRes->stVpuChnInfo.initialInfo.picCropRect.bottom - pstChnRes->stVpuChnInfo.initialInfo.picCropRect.top;
        u32Left = pstChnRes->stVpuChnInfo.initialInfo.picCropRect.left;
        u32Top = pstChnRes->stVpuChnInfo.initialInfo.picCropRect.top;
        if (pstChnRes->stOutputPortMode.bScaleEnable) {
            pstBufInfo->stFrameData.stContentCropWindow.u16X = u32Left * decOutputInfo.dispPicWidth / decOutputInfo.decPicWidth;
            pstBufInfo->stFrameData.stContentCropWindow.u16Y = u32Top * decOutputInfo.dispPicHeight / decOutputInfo.decPicHeight;
            pstBufInfo->stFrameData.stContentCropWindow.u16Width = u16CropWidth * decOutputInfo.dispPicWidth / decOutputInfo.decPicWidth;
            pstBufInfo->stFrameData.stContentCropWindow.u16Height = u16CropHeight * decOutputInfo.dispPicHeight / decOutputInfo.decPicHeight;
        } else {
            pstBufInfo->stFrameData.stContentCropWindow.u16X = u32Left;
            pstBufInfo->stFrameData.stContentCropWindow.u16Y = u32Top;
            pstBufInfo->stFrameData.stContentCropWindow.u16Width = u16CropWidth;
            pstBufInfo->stFrameData.stContentCropWindow.u16Height = u16CropHeight;
        }
        _MI_VDEC_IMPL_GetPtsFromQueueHead(pstChnRes, &pstBufInfo->u64Pts, decOutputInfo.bytePosFrameStart, decOutputInfo.bytePosFrameEnd);
    }

    VDEC_FLOW_POINT(2, 4572);
    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE) {
        _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u16OutWidth = pstDispFrm->stFrmInfo.u16Width;
        _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u16OutHeight = pstDispFrm->stFrmInfo.u16Height;
        _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u32OutStride = pstDispFrm->stFrmInfo.u16Stride;
        _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.ePixelFormat = pstDispFrm->ePixelFmt;
    } else {
        if (pstOutputTask->pastOutputPortBufInfo[0]
            && decOutputInfo.dispFrame.bufY == (PhysicalAddress)pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0]) {
            _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u16OutWidth = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Width;
            _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u16OutHeight = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Height;
            _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u32OutStride = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32Stride[0];
            _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.ePixelFormat = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePixelFormat;
        }
    }
    _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.decPicWidth = decOutputInfo.decPicWidth;
    _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.decPicHeight = decOutputInfo.decPicHeight;
    _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.dispPicWidth = decOutputInfo.dispPicWidth;
    _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.dispPicHeight = decOutputInfo.dispPicHeight;

    if (_stVdecDbgInfo.stChnDbgInfo[u32ChnId].bDumpFB) {
        if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE)
            _MI_VDEC_IMPL_DebugDumpMetaFrmBuf(pstChnRes, &decOutputInfo, pstBufInfo, pstDevRes->bEnableTilemode);
        else
            _MI_VDEC_IMPL_DebugDumpFrameBuffer(pstChnRes, &decOutputInfo, pstBufInfo, pstDevRes->bEnableTilemode);
    }

    _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u16DecCnt++;
    _stVdecDbgInfo.stChnProcInfo[u32ChnId].stOutputInfo.u32TotalDecFrmCnt++;
    if (_stVdecDbgInfo.bDropOutBuf)
        goto EXIT_DROP_PTS;

    pstOutputTask->pOutputTaskDrvPrivData = (void *)VDEC_TASK_MAGIC_SCALING;
    if (pstOutputTask->pastOutputPortBufInfo[1] && pstOutputTask->pastOutputPortBufInfo[0]) {
        if (pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData) {
            VDEC_BUG_ON(4632, pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData==pstOutputTask);
            s32Ret = E_MI_SYS_TASK_RUNING;
        } else {
            s32Ret = _MI_VDEC_EnqueueDIVPScalingTask(pstChnRes, pstOutputTask);
        }
    } else {
        s32Ret = E_MI_SYS_TASK_DONE;
    }

    VDEC_FLOW_POINT(2, 4642);
    if (s32Ret == E_MI_SYS_TASK_DONE) {
        goto EXIT_DONE;
    } else if (s32Ret == E_MI_SYS_TASK_RUNING) {
        if (!_MI_VDEC_FreeVlcBuffer(pstChnRes))
            DBG_ERR(4659, "Chn %d, not found the vlc buffer address %x.\n", u32ChnId, decOutputInfo.VLCOutBufBase);
        goto EXIT_RUNNING;
    } else if (s32Ret == E_MI_SYS_TASK_DROP) {
        goto EXIT_DROP_PTS;
    } else {
        VDEC_BUG_ON(4668, 1);
    }

EXIT_DONE:
    _MI_VDEC_FreeVlcBuffer(pstChnRes);
    CamOsTsemUp(&pstChnRes->semLock);
    _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].au32TotalCnt[1]++;
    pstChnRes->stChnStatus.u32DecodeStreamFrames++;
    VDEC_FLOW_POINT(2, 4688);
    DBG_EXIT_OK(4689, "");
    return E_MI_SYS_TASK_DONE;

EXIT_RUNNING:
    CamOsTsemUp(&pstChnRes->semLock);
    _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].au32TotalCnt[3]++;
    VDEC_FLOW_POINT(2, 4699);
    return E_MI_SYS_TASK_RUNING;

EXIT_DROP_PTS:
    _MI_VDEC_IMPL_GetPtsFromQueueHead(pstChnRes, NULL, decOutputInfo.bytePosFrameStart, decOutputInfo.bytePosFrameEnd);

EXIT_DROP:
    if (!pstChnRes->bSeqChange)
        _MI_VDEC_FreeVlcBuffer(pstChnRes);
    if (bSetFastChnId && pstDispFrm)
        CamOsAtomicSet(&pstDispFrm->u32FastChnId, -1);
    CamOsTsemUp(&pstChnRes->semLock);
    if (!bIgnoreDropCnt)
        _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].au32TotalCnt[2]++;
    pstChnRes->stChnStatus.u32DropDecodeFrames++;
    VDEC_FLOW_POINT(2, 4729);
    return E_MI_SYS_TASK_DROP;
}

static mi_sys_TaskStatus_e _MI_VDEC_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u32ChnId = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(4737, "");
    VDEC_FIXED_POINT(3, 4740);

    u32ChnId = pstOutputTask->u32ChnId;
    if (u32ChnId >= _u32MaxChnNum)
        VDEC_BUG_ON(4746, 1);

    VDEC_FLOW_POINT(3, 4748);
    pstChnRes = _stModRes.astChnRes + u32ChnId;
    CamOsTsemDown(&pstChnRes->semLock);
    VDEC_FLOW_POINT(3, 4753);
    VDEC_STATE_TIME(4754, 4);
    VDEC_BUG_ON(4756, pstChnRes->s32EnqueuedDecodeOutBufCnt==0 || pstChnRes->s32EnqueuedDecodeOutBufCnt>MI_VDEC_MAX_SIMUL_ENQUEUED_OUTBUF_CNT);
    VDEC_BUG_ON(4757, pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt==0 || pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt>COMMAND_QUEUE_DEPTH);
    pstChnRes->s32EnqueuedDecodeOutBufCnt--;
    pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt--;
    pstChnRes->bTaskLost = FALSE;

    if (pstChnRes->bStart != TRUE) {
        DBG_WRN(4763, "Chn %d not start.\n", u32ChnId);
        CamOsTsemUp(&pstChnRes->semLock);
        VDEC_FLOW_POINT(3, 4765);
        return E_MI_SYS_TASK_DROP;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    VDEC_FLOW_POINT(3, 4778);
    DBG_EXIT_OK(4779, "");
    return E_MI_SYS_TASK_DONE;
}

static MI_BOOL _MI_VDEC_PrepareSkip(MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_VDEC_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (pstChnRes->stVpuChnInfo.doFlush == TRUE) {
        unsigned long end = jiffies + msecs_to_jiffies(VDEC_CLOSE_TIMEOUT_MS);
        MI_BOOL success = TRUE;
        PhysicalAddress curRdPtr, curWrPtr;
        DecOutputInfo outputInfo;
        int i = 0;

        DBG_INFO(4793, "========== FLUSH RENDERER           ========== \n");
        for (i = 0; i < MAX_REG_FRAME; i++)
            VPU_DecClrDispFlag(pstChnRes->stVpuChnInfo.stHandle, i);

        DBG_INFO(4800, "> EXPLICIT_END_SET_FLAG\n");
        VPU_DecUpdateBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, EXPLICIT_END_SET_FLAG);

        DBG_INFO(4804, "========== FLUSH FRAMEBUFFER & CMDs ========== \n");
        while (VPU_DecFrameBufferFlush(pstChnRes->stVpuChnInfo.stHandle, NULL, NULL) == RETCODE_VPU_STILL_RUNNING) {
            if (pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex)) {
                _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
                if (VPU_DecGetOutputInfo(pstChnRes->stVpuChnInfo.stHandle, &outputInfo) == RETCODE_SUCCESS) {
                    if ((outputInfo.decodingSuccess & 0x01) == 0 && (outputInfo.errorReason & 0xf0000000)) {
                        DBG_WRN(4814, "VPU_DecClose chn%u SWRese, err code:0xf0000000\n", pstChnRes->u32ChnId);
                        _MI_VDEC_DoReset(pstChnRes);
                    }
                }
                _MI_VDEC_FreeVlcBuffer(pstChnRes);
            }
            if (time_after(jiffies, end)) {
                DBG_ERR(4825, "NO RESPONSE FROM VPU_DecFrameBufferFlush()\n");
                _MI_VDEC_DoReset(pstChnRes);
                success = FALSE;
                break;
            }
            msleep(1);
        }

        DBG_INFO(4832, "========== FLUSH RENDERER end       ========== \n");
        VPU_DecGetBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, &curRdPtr, &curWrPtr, NULL);
        VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, curWrPtr, TRUE);
        pstChnRes->stVpuChnInfo.hw_rdPtr = curWrPtr;
        pstChnRes->stVpuChnInfo.hw_wrPtr = curWrPtr;
        pstChnRes->stVpuChnInfo.doFlush = FALSE;
        /* the header that was asked for is gone with the rest: ask again with the next stream */
        if (pstChnRes->stVpuChnInfo.eDecState == DEC_STATE_WAIT_INIT_SEQ_DONE || pstChnRes->bSeqChange) {
            _MI_VDEC_ClearInst(&pstDevRes->done_inst, pstChnRes);
            if (pstChnRes->bSeqChange)
                _MI_VDEC_FreeVlcBuffer(pstChnRes);
            pstChnRes->bSeqChange = FALSE;
            pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_INIT_SEQ;
        }
        return success;
    }

    return TRUE;
}

static MI_S32 _MI_VDEC_IMPL_SetOutputPortLayoutMode(MI_U32 u32ChnId, MI_VDEC_DevRes_t *pstDevRes, MI_SYS_BufInfo_t *pstOutBuf, MI_BOOL bCustomDisableFlag)
{
    switch (pstDevRes->eBufTileMode) {
    case E_MI_VDEC_OUTBUF_LAYOUT_LINEAR:
        pstDevRes->bEnableTilemode = FALSE;
        pstDevRes->bEnableRotate = FALSE;
        VDEC_REG_TILE_MODE = 0;
        break;
    case E_MI_VDEC_OUTBUF_LAYOUT_TILE:
        pstDevRes->bEnableTilemode = TRUE;
        pstDevRes->bEnableRotate = TRUE;
        if (!bCustomDisableFlag && (pstOutBuf->stFrameData.phyAddr[0] & (VDEC_TILE_ADDR_ALIGN - 1))) {
            DBG_ERR(4871, "Chn %d frame base address should align with (%d) if tilemode enable, but get (%llx).\n", u32ChnId, VDEC_TILE_ADDR_ALIGN,
                    pstOutBuf->stFrameData.phyAddr[0]);
            return MI_ERR_VDEC_FAILED;
        }
        VDEC_REG_TILE_MODE = 0x80;
        pstOutBuf->u64SidebandMsg |= VDEC_SIDEBAND_TILE_DONE;
        DBG_INFO(4878, "Chn %d checked band msg(%llu).\n", u32ChnId, pstOutBuf->u64SidebandMsg);
        break;
    case E_MI_VDEC_OUTBUF_LAYOUT_AUTO:
    default:
        if ((pstOutBuf->u64SidebandMsg >> 61) == VDEC_SIDEBAND_TILE_REQ) {
            pstDevRes->bEnableTilemode = TRUE;
            pstDevRes->bEnableRotate = TRUE;
            if (!bCustomDisableFlag && (pstOutBuf->stFrameData.phyAddr[0] & (VDEC_TILE_ADDR_ALIGN - 1))) {
                DBG_ERR(4899, "Chn %d frame base address should align with (%d) if tilemode enable, but get (%llx).\n", u32ChnId,
                        VDEC_TILE_ADDR_ALIGN, pstOutBuf->stFrameData.phyAddr[0]);
                return MI_ERR_VDEC_FAILED;
            }
            VDEC_REG_TILE_MODE = 0x80;
            pstOutBuf->u64SidebandMsg |= VDEC_SIDEBAND_TILE_DONE;
            DBG_INFO(4906, "Chn %d checked band msg(%llu).\n", u32ChnId, pstOutBuf->u64SidebandMsg);
        } else {
            pstDevRes->bEnableTilemode = FALSE;
            VDEC_REG_TILE_MODE = 0;
        }
        break;
    }

    return MI_SUCCESS;
}

/* not in the mi_sys of 2020 */
extern MI_S32 mi_sys_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE hDrv, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc) __weak;
/* a direct call to an address that is not there cannot be linked */
static typeof(mi_sys_SetOutputPortBufForceAlloc) *_pfnForceAlloc = mi_sys_SetOutputPortBufForceAlloc;

static MI_S32 _MI_VDEC_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                      MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VDEC_CHN_NO_CONTENT;
    MI_BOOL ret = FALSE;
    MI_VDEC_DevRes_t *pstDevRes = pUsrData;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32CurLoopCnt = 0;
    MI_U32 u32CurChnIdx = 0;
    MI_U8 u8PortIdx = 0;
    static MI_S32 s32LastLoopChnPos = -1;
    typeof(_pfnForceAlloc) pfnForceAlloc = READ_ONCE(_pfnForceAlloc);
    MI_U8 u8ValidPortNum = 0;
    MI_BOOL bSeqChange = FALSE;
    MI_BOOL bFree = FALSE;

    DBG_ENTER(4933, "");
    VDEC_BUG_ON(4934, !pstOutBufConfig);
    VDEC_FIXED_POINT(0, 4936);
    if (!pstDevRes->bInit)
        return MI_ERR_VDEC_NOT_CONFIG;

    _MI_VDEC_RestartCore(pstDevRes);

    if (pstDevRes->u32DecodeTimeoutChnBitmap)
        DBG_ERR(4947, "Decode Timeout... PC=0x%x, LR=0x%x\n", vdi_read_register(0, 4), vdi_read_register(0, 8));

    u32CurChnIdx = (s32LastLoopChnPos + 1) % _u32MaxChnNum;
    VDEC_FLOW_POINT(0, 4953);
    for (u32CurLoopCnt = 0; u32CurLoopCnt < _u32MaxChnNum; u32CurLoopCnt++, u32CurChnIdx = (u32CurChnIdx + 1) % _u32MaxChnNum) {
        pstChnRes = _stModRes.astChnRes + u32CurChnIdx;
        CamOsTsemDown(&pstChnRes->semLock);
        if (!pstChnRes->bStart || !pstChnRes->bEnableSys) {
            CamOsTsemUp(&pstChnRes->semLock);
            continue;
        }

        if (pstChnRes->bSeqChange) {
            if (!time_after(jiffies, pstChnRes->seqChangeJiffies + msecs_to_jiffies(VDEC_SEQ_CHANGE_TIMEOUT_MS))) {
                bSeqChange = TRUE;
                CamOsTsemUp(&pstChnRes->semLock);
                continue;
            }
            /* nobody takes this channel's pictures, and the others wait for its VLC buffer */
            DBG_ERR(4960, "Chn %d no output buffer of the new size, start again with the next header.\n", u32CurChnIdx);
            pstChnRes->stVpuChnInfo.doFlush = TRUE;
        }

        _MI_VDEC_PrepareSkip(pstChnRes);
        _MI_VDEC_IMPL_UpdateBitStreamBuffer(pstChnRes);
        if (pstChnRes->stVpuChnInfo.hw_wrPtr == pstChnRes->stVpuChnInfo.hw_rdPtr) {
            CamOsTsemUp(&pstChnRes->semLock);
            continue;
        }

        if (pstChnRes->stVpuChnInfo.eDecState < DEC_STATE_REGISTER_FB
            && !(pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex))) {
            if (_mi_time_diff(pstChnRes->lastInitSeqJiffies, jiffies) < VDEC_INIT_SEQ_INTERVAL) {
                CamOsTsemUp(&pstChnRes->semLock);
                continue;
            }
            pstChnRes->lastInitSeqJiffies = jiffies;
        }

        if (time_after(jiffies, _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stOutputInfo.u32Timeout)) {
            _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stInputInfo.u16InputFrmRate = _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stInputInfo.u16InputSendCnt;
            _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stInputInfo.u16InputSendCnt = 0;
            _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stOutputInfo.u16FrmRate = _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stOutputInfo.u16DecCnt;
            _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stOutputInfo.u16DecCnt = 0;
            _stVdecDbgInfo.stChnProcInfo[u32CurChnIdx].stOutputInfo.u32Timeout = jiffies + SSTAR_CONFIG_HZ;
        }

        if (!_MI_VDEC_IMPL_ResetSramMemory(pstDevRes->bEnableTilemode, pstDevRes->bEnableRotate, &pstDevRes->eTileModeStatus))
            DBG_INFO(5002, "No need to reset sram memory.\n");

        if (pstChnRes->stVpuChnInfo.eDecState < DEC_STATE_DECODING) {
            switch (pstChnRes->stVpuChnInfo.eDecState) {
            case DEC_STATE_INIT_SEQ:
                if (!(pstDevRes->done_inst & (1 << pstChnRes->stVpuChnInfo.stHandle->instIndex))) {
                    if (!_MI_VDEC_IMPL_DecodeHeader(pstChnRes))
                        break;
                }
                pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_WAIT_INIT_SEQ_DONE;
                /* fall through */
            case DEC_STATE_WAIT_INIT_SEQ_DONE:
                if (!_MI_VDEC_IMPL_CheckDecodeHeaderDone(pstDevRes, pstChnRes))
                    break;
                pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_REGISTER_FB;
                /* fall through */
            case DEC_STATE_REGISTER_FB:
                _MI_VDEC_IMPL_GetFrameBufferNum(pstChnRes);
                ret = _MI_VDEC_IMPL_AllocateDecFrameBuffer(pstChnRes);
                if (!ret) {
                    DBG_ERR(5047, "Failed to allocate Frame buffer for chn %d Init\n", u32CurChnIdx);
                    _MI_VDEC_IMPL_CloseDecoderInternal(pstDevRes, pstChnRes);
                    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_CLOSE;
                    break;
                }
                ret = _MI_VDEC_IMPL_RegisterFrameBuffers(pstChnRes);
                if (!ret) {
                    DBG_ERR(5056, "Chn %d Register Frame Buffers failed, ret: 0x%08x.\n", u32CurChnIdx, ret);
                    _MI_VDEC_IMPL_CloseDecoderInternal(pstDevRes, pstChnRes);
                    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_CLOSE;
                    break;
                }
                pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_DECODING;
                break;
            default:
                break;
            }
        }
        CamOsTsemUp(&pstChnRes->semLock);
    }

    VDEC_FLOW_POINT(0, 5068);
    bFree = _MI_VDEC_QueryFreeVlcBuffer(pstDevRes);
    if (!bFree && !bSeqChange)
        return MI_ERR_VDEC_NOBUF;

    u32CurChnIdx = (s32LastLoopChnPos + 1) % _u32MaxChnNum;
    for (u32CurLoopCnt = 0; u32CurLoopCnt < _u32MaxChnNum; u32CurLoopCnt++, u32CurChnIdx = (u32CurChnIdx + 1) % _u32MaxChnNum) {
        mi_sys_ChnBufInfo_t stChnBufInfo;

        pstChnRes = _stModRes.astChnRes + u32CurChnIdx;
        CamOsTsemDown(&pstChnRes->semLock);
        if (!pstChnRes->bStart || !pstChnRes->bEnableSys || pstChnRes->stVpuChnInfo.eDecState != DEC_STATE_DECODING) {
            CamOsTsemUp(&pstChnRes->semLock);
            continue;
        }

        if (!pstChnRes->bSeqChange) {
            _MI_VDEC_IMPL_CheckPtr(pstChnRes);
            if (!bFree || pstChnRes->stVpuChnInfo.hw_wrPtr == pstChnRes->stVpuChnInfo.hw_rdPtr) {
                CamOsTsemUp(&pstChnRes->semLock);
                continue;
            }

            VPU_DecSetRdPtr(pstChnRes->stVpuChnInfo.stHandle, pstChnRes->stVpuChnInfo.hw_rdPtr, FALSE);
        }
        if (pstChnRes->stVpuChnInfo.bCustomDisableFlag == TRUE && pstChnRes->u32DisplayedBufCnt > VDEC_MAX_DISPLAYED_BUF) {
            DBG_WRN(5113, "Chn %d no frame buffer, stop decoding and wait.\n", u32CurChnIdx);
            CamOsTsemUp(&pstChnRes->semLock);
            continue;
        }

        VDEC_BUG_ON(5119, pstChnRes->s32EnqueuedDecodeOutBufCnt<0 || pstChnRes->s32EnqueuedDecodeOutBufCnt>MI_VDEC_MAX_SIMUL_ENQUEUED_OUTBUF_CNT);
        if (pstChnRes->s32EnqueuedDecodeOutBufCnt == MI_VDEC_MAX_SIMUL_ENQUEUED_OUTBUF_CNT) {
            CamOsTsemUp(&pstChnRes->semLock);
            continue;
        }

        if (mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, &stChnBufInfo) == MI_SUCCESS) {
            pstChnRes->astPortRes[0].u16OutputPortBufInUsrFIFONum = stChnBufInfo.au16OutputPortBufInUsrFIFONum[0];
            pstChnRes->astPortRes[1].u16OutputPortBufInUsrFIFONum = stChnBufInfo.au16OutputPortBufInUsrFIFONum[1];
        }

        /* the stream piles up: decode also the pictures that the bind's frame rate leaves out */
        if (pfnForceAlloc
            && pstChnRes->stChnStatus.u32LeftStreamBytes > pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize / 3 * 2)
            pfnForceAlloc(pstDevRes->hMiDev, u32CurChnIdx, 0, TRUE);

        u8ValidPortNum = 0;
        for (u8PortIdx = 0; u8PortIdx < VDEC_PORT_NUM; u8PortIdx++) {
            if (!pstChnRes->astPortRes[u8PortIdx].bBind && !pstChnRes->astPortRes[u8PortIdx].u16OutputPortBufInUsrFIFONum)
                continue;

            if (pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
                pstOutBufConfig->u32ChnId = u32CurChnIdx;
                pstOutBufConfig->bNeedAllocOutputBuf[u8PortIdx] = TRUE;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].eBufType = E_MI_SYS_BUFDATA_META;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].u64TargetPts = -1;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].u32Flags = MI_SYS_MAP_VA;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stMetaCfg.u32Size = sizeof(mi_vdec_DispFrame_t);
            } else {
                pstOutBufConfig->u32ChnId = u32CurChnIdx;
                pstOutBufConfig->bNeedAllocOutputBuf[u8PortIdx] = TRUE;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].eBufType = E_MI_SYS_BUFDATA_FRAME;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].u32Flags = 0;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].u64TargetPts = -1;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.eFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.u16Width = pstChnRes->stVpuChnInfo.initialInfo.picWidth;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.u16Height = pstChnRes->stVpuChnInfo.initialInfo.picHeight;
                if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H264) {
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 16;
                } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H265) {
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 32;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 32;
                }
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufChromaAlignment =
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment;
            }

            if (u8PortIdx == 0 && pstChnRes->stOutputPortMode.bScaleEnable) {
                /* without the core's scaler a whole picture would go into the smaller buffer */
                if (!pstChnRes->stVpuChnInfo.bCustomDisableFlag && pstChnRes->stVpuChnInfo.stHandle->CodecInfo->decInfo.scalerEnable) {
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.u16Width =
                        _MI_VDEC_IMPL_ScaledSize(pstChnRes, pstChnRes->stOutputPortMode.u16Width, pstChnRes->stVpuChnInfo.initialInfo.picWidth);
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.u16Height =
                        _MI_VDEC_IMPL_ScaledSize(pstChnRes, pstChnRes->stOutputPortMode.u16Height, pstChnRes->stVpuChnInfo.initialInfo.picHeight);
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
                    pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 16;
                }
            }

            if (!pstChnRes->stVpuChnInfo.bCustomDisableFlag && pstDevRes->bEnableTilemode) {
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 128;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 32;
                pstOutBufConfig->astOutputPortPerfBufConfig[u8PortIdx].stFrameCfg.stFrameBufExtraConf.u16BufChromaAlignment = 32;
            }
            u8ValidPortNum++;
        }

        CamOsTsemUp(&pstChnRes->semLock);
        if (u8ValidPortNum > 0) {
            VDEC_STATE_TIME(5240, 0);
            s32Ret = MI_SUCCESS;
            s32LastLoopChnPos = u32CurChnIdx;
            break;
        }
    }

    VDEC_FLOW_POINT(0, 5247);
    DBG_EXIT_OK(5251, "");
    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VDEC_EnqueueAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u32ChnId = 0;
    RetCode result;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_DevRes_t *pstDevRes = pUsrData;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    MI_SYS_BufInfo_t *pstOutBuf = NULL;
    MI_SYS_BufInfo_t *pstOutBuf0 = NULL;
    MI_SYS_BufInfo_t *pstOutBuf1 = NULL;
    MI_VDEC_VlcBuffer_t *pVlcBuf = NULL;

    DBG_ENTER(5267, "");
    VDEC_BUG_ON(5268, !pstOutputTask);
    VDEC_FIXED_POINT(1, 5270);

    if (!pstDevRes->bInit) {
        DBG_INFO(5276, "Dev not init.\n");
        VDEC_FLOW_POINT(1, 5390);
        return E_MI_SYS_TASK_DROP;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    if (u32ChnId >= _u32MaxChnNum)
        VDEC_BUG_ON(5283, 1);

    VDEC_FLOW_POINT(1, 5285);
    pstChnRes = _stModRes.astChnRes + u32ChnId;
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart != TRUE) {
        DBG_WRN(5291, "Chn %d not start.\n", u32ChnId);
        goto EXIT_DROP;
    }

    VDEC_FLOW_POINT(1, 5294);
    if (pstChnRes->stVpuChnInfo.eDecState < DEC_STATE_DECODING)
        goto EXIT_DROP;
    if (!pstChnRes->bSeqChange && pstChnRes->stVpuChnInfo.hw_rdPtr == pstChnRes->stVpuChnInfo.hw_wrPtr) {
        DBG_INFO(5300, "Chn %d the stream for this picture has been flushed.\n", u32ChnId);
        goto EXIT_DROP;
    }

    pstOutBuf1 = pstOutputTask->pastOutputPortBufInfo[1];
    pstOutBuf0 = pstOutputTask->pastOutputPortBufInfo[0];
    if (!pstOutBuf1 && !pstOutBuf0)
        goto EXIT_DROP;
    pstOutBuf = pstOutBuf1 ? pstOutBuf1 : pstOutBuf0;

    VDEC_FLOW_POINT(1, 5318);
    s32Ret = _MI_VDEC_IMPL_SetOutputPortLayoutMode(u32ChnId, pstDevRes, pstOutBuf, pstChnRes->stVpuChnInfo.bCustomDisableFlag);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(5323, "Set output buf format failed, ret: %d.\n", s32Ret);
        goto EXIT_RETRY;
    }

    VDEC_FLOW_POINT(1, 5327);
    /* a stopped channel's picture can still be in work when its buffer is free */
    if (pstDevRes->s32TotalEnqueuedDecodeOutBufCnt >= COMMAND_QUEUE_DEPTH)
        goto EXIT_RETRY;
    if (!pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
        pstChnRes->stVpuChnInfo.decParam.addrLinearBufY = pstOutBuf->stFrameData.phyAddr[0];
        pstChnRes->stVpuChnInfo.decParam.addrLinearBufCb = pstOutBuf->stFrameData.phyAddr[1];
        pstChnRes->stVpuChnInfo.decParam.addrLinearBufCr = pstOutBuf->stFrameData.phyAddr[2];
        pstChnRes->stVpuChnInfo.decParam.linearLumaStride = pstOutBuf->stFrameData.u32Stride[0];
        pstChnRes->stVpuChnInfo.decParam.scaleWidth = pstOutBuf->stFrameData.u16Width;
        pstChnRes->stVpuChnInfo.decParam.scaleHeight = pstOutBuf->stFrameData.u16Height;
    }

    if (pstChnRes->bSeqChange) {
        result = VPU_UpdateLinearInfo(pstChnRes->stVpuChnInfo.stHandle, &pstChnRes->stVpuChnInfo.decParam);
        if (result != RETCODE_SUCCESS) {
            DBG_ERR(6225, "Chn %d update linear buffers failed, result: 0x%08x.\n", u32ChnId, result);
            if (result == RETCODE_FAILURE)
                pstDevRes->bUpdateLinearInfo = FALSE;
            pstChnRes->stVpuChnInfo.doFlush = TRUE;
            _MI_VDEC_PrepareSkip(pstChnRes);
            goto EXIT_DROP;
        }
        pstChnRes->bSeqChange = FALSE;
        if (!_MI_VDEC_IMPL_ReRegisterFrameBuffer(pstChnRes))
            goto EXIT_DROP;
        goto ENQUEUED;
    }

    pVlcBuf = _MI_VDEC_GetFreeVlcBuffer(pstDevRes);
    if (!pVlcBuf) {
        DBG_INFO(5332, "Failed to Get Free Vlc Buffer, Chn %d.\n", u32ChnId);
        goto EXIT_RETRY;
    }
    pstChnRes->stVpuChnInfo.pstVlcBuf = pVlcBuf;
    pstChnRes->stVpuChnInfo.decParam.addrVlcBuf = pVlcBuf->vb.phys_addr;
    pstChnRes->stVpuChnInfo.decParam.vlcBufSize = pVlcBuf->vb.size;

    result = VPU_DecStartOneFrame(pstChnRes->stVpuChnInfo.stHandle, &pstChnRes->stVpuChnInfo.decParam);
    if (result != RETCODE_SUCCESS) {
        DBG_INFO(5356, "Chn %d start one frame failed, result: 0x%08x.\n", u32ChnId, result);
        if (result == RETCODE_VPU_RESPONSE_TIMEOUT)
            _MI_VDEC_RequestRestart(pstDevRes);
        _MI_VDEC_FreeVlcBuffer(pstChnRes);
        goto EXIT_RETRY;
    }
    _MI_VDEC_SetVlcBufferState(pVlcBuf, VLC_BUFFER_STATE_USING);

ENQUEUED:
    VDEC_FLOW_POINT(1, 5361);
    VDEC_BUG_ON(5362, pstChnRes->s32EnqueuedDecodeOutBufCnt<0 || pstChnRes->s32EnqueuedDecodeOutBufCnt>MI_VDEC_MAX_SIMUL_ENQUEUED_OUTBUF_CNT-1);
    if (pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt < 0 || pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt > COMMAND_QUEUE_DEPTH - 1) {
        DBG_ERR(5366, "Chn %d Total Enqueued Decode OutBufCnt (%d) is out of range.\n", u32ChnId,
                pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt);
        VDEC_BUG_ON(5367, 1);
    }
    pstChnRes->s32EnqueuedDecodeOutBufCnt++;
    pstChnRes->pstDevRes->s32TotalEnqueuedDecodeOutBufCnt++;
    _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].au32TotalCnt[0]++;

    pstOutputTask->pOutputTaskDrvPrivData = (void *)jiffies;
    if (pstOutputTask->pOutputTaskDrvPrivData == (void *)VDEC_TASK_MAGIC_SCALING)
        pstOutputTask->pOutputTaskDrvPrivData = (void *)(VDEC_TASK_MAGIC_SCALING - 1);
    VDEC_STATE_TIME(5382, 1);
    CamOsTsemUp(&pstChnRes->semLock);

    VDEC_FLOW_POINT(1, 5385);
    DBG_EXIT_OK(5386, "");
    return E_MI_SYS_TASK_RUNING;

EXIT_DROP:
    CamOsTsemUp(&pstChnRes->semLock);
    VDEC_FLOW_POINT(1, 5395);
    return E_MI_SYS_TASK_DROP;

EXIT_RETRY:
    CamOsTsemUp(&pstChnRes->semLock);
    VDEC_FLOW_POINT(1, 5400);
    return E_MI_SYS_TASK_RETRY_LATER;
}

static MI_S32 _MI_VDEC_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    VDEC_BUG_ON(5421, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

static MI_BOOL _MI_VDEC_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return FALSE;
}

MI_S32 _MI_VDEC_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VDEC_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                         mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_VDEC_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                        mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    VDEC_BUG_ON(5450, !pstChnCurOutputPort);
    u32ChnId = pstChnCurOutputPort->u32ChnId;
    if (u32ChnId >= _u32MaxChnNum) {
        DBG_ERR(5455, "Invalid chn %d.\n", u32ChnId);
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    pstChnRes = _stModRes.astChnRes + u32ChnId;
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bCreate != TRUE) {
        DBG_ERR(5463, "Chn %d not create.\n", u32ChnId);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    DBG_INFO(5470, "SrcPort(%d %d %d %d), DstPort(%d %d %d %d).\n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId,
             pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
             pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PortId);
    if (++pstChnRes->astPortRes[pstChnCurOutputPort->u32PortId].s32BindCnt > 1) {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_SUCCESS;
    }
    if (pstChnCurOutputPort->u32PortId == 1) {
        s32Ret = mi_sys_EnableOutputPort(_stModRes.astDevRes[0].hMiDev, pstChnCurOutputPort->u32ChnId, 0, pstChnCurOutputPort->u32PortId);
        VDEC_BUG_ON(5475, MI_SUCCESS != s32Ret);
    }
    pstChnRes->astPortRes[pstChnCurOutputPort->u32PortId].bBind = TRUE;
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_SUCCESS;
}

MI_S32 _MI_VDEC_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                        mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    VDEC_BUG_ON(5489, !pstChnCurOutputPort);
    u32ChnId = pstChnCurOutputPort->u32ChnId;
    if (u32ChnId >= _u32MaxChnNum) {
        DBG_ERR(5494, "Invalid chn %d.\n", u32ChnId);
        return MI_ERR_VDEC_INVALID_CHNID;
    }

    pstChnRes = _stModRes.astChnRes + u32ChnId;
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bCreate != TRUE) {
        DBG_ERR(5502, "Chn %d not create.\n", u32ChnId);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    DBG_INFO(5509, "SrcPort(%d %d %d %d), DstPort(%d %d %d %d).\n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId,
             pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
             pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PortId);
    /* another input still takes pictures from this port */
    if (--pstChnRes->astPortRes[pstChnCurOutputPort->u32PortId].s32BindCnt > 0) {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_SUCCESS;
    }
    pstChnRes->astPortRes[pstChnCurOutputPort->u32PortId].s32BindCnt = 0;
    if (pstChnRes->bStart && pstChnCurOutputPort->u32PortId == 1) {
        s32Ret = mi_sys_DisableOutputPort(_stModRes.astDevRes[0].hMiDev, pstChnCurOutputPort->u32ChnId, 0, pstChnCurOutputPort->u32PortId);
        VDEC_BUG_ON(5514, MI_SUCCESS != s32Ret);
    }
    pstChnRes->astPortRes[pstChnCurOutputPort->u32PortId].bBind = FALSE;
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_SUCCESS;
}

/* a value that is no number leaves the variable as it is */
static inline void _MI_VDEC_ParseU32(const MI_U8 *pu8Str, MI_U32 *pu32Val)
{
    if (kstrtou32(pu8Str, 0, pu32Val))
        return;
}

MI_BOOL _MI_VDEC_OnSupportOutputTaskReorder(void)
{
    return TRUE;
}

static MI_S32 _MI_VDEC_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    int i = 0;
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes + u32DevId;

    handle.OnPrintOut(handle, "\n==================================Private Vdec%u Info====================================\n", u32DevId);
    handle.OnPrintOut(handle, "%15s\n", "fwVersion");
    handle.OnPrintOut(handle, "%15x\n", pstDevRes->u32fwVersion);
    if (pstDevRes->u32RestartCnt)
        handle.OnPrintOut(handle, "the core did not answer and was started again: %u\n", pstDevRes->u32RestartCnt);
    if (pstDevRes->au8FwTag[0])
        handle.OnPrintOut(handle, "%s\n", pstDevRes->au8FwTag);
    handle.OnPrintOut(handle, "\n----------------------------------VLC Buffer Status-------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%10s%10s%10s%10s%10s\n", "Idx", "State", "Base", "Phy", "Virt", "Size");
    for (i = 0; i < COMMAND_QUEUE_DEPTH; i++) {
        handle.OnPrintOut(handle, "%5x%10x%10lx%10lx%10lx%10x\n", i, pstDevRes->stVlcBuf[i].state, pstDevRes->stVlcBuf[i].vb.base,
                          pstDevRes->stVlcBuf[i].vb.phys_addr, pstDevRes->stVlcBuf[i].vb.virt_addr, pstDevRes->stVlcBuf[i].vb.size);
    }
    handle.OnPrintOut(handle, "\n----------------------------------device info-------------------------------------\n");
    handle.OnPrintOut(handle, "%16s%11s%20s%21s\n", "UUID", "MaxChnNum", "bDisableLowLatency", "bSupportMaxSliceNum");
    handle.OnPrintOut(handle, "%16llx%11d%20d%21d\n", pstDevRes->u64Uuid, pstDevRes->u32MaxChnNum, pstDevRes->bDisableLowLatency,
                      bSupportMaxSliceNum);
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 VdecChn = 0;
    MI_VDEC_ChnAttr_t *pstChnAttr = NULL;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    MI_VDEC_DevRes_t *pstDevRes = NULL;
    MI_U8 aCodecType[16] = "";
    MI_U8 aVideoMode[16] = "";
    MI_U8 aRefFrameNum[16] = "";
    MI_U8 aDisplayMode[16] = "";
    MI_U8 abChnStart[16] = "";
    MI_U8 aPixelFrm[16] = "";
    MI_U8 aDpbBufMode[16] = "";
    MI_U8 abScale[16] = "";
    MI_U8 abTile[16] = "";
    MI_U8 aTileFormat[16] = "";

    /* not while the core's clock is off */
    CamOsTsemDown(&_semResetLock);
    DBG_ERR(5573, "PC=0x%x, LR=0x%x\n", vdi_read_register(0, 4), vdi_read_register(0, 8));
    CamOsTsemUp(&_semResetLock);
    handle.OnPrintOut(handle, "\n------------------------------------CHN ATTR Info---------------------------------------\n");
    handle.OnPrintOut(handle, "%5s  %9s  %5s  %6s  %8s  %9s  %9s  %10s\n", "ChnID", "CodecType", "Width", "Height", "BufSize", "VideoMode", "RefFrmNum", "DpbBufMode");
    for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (pstChnRes->bCreate == TRUE) {
            pstChnAttr = &pstChnRes->stChnAttr;
            switch (pstChnAttr->eCodecType) {
            case E_MI_VDEC_CODEC_TYPE_H264:
                memcpy(aCodecType, "H264", sizeof("H264"));
                break;
            case E_MI_VDEC_CODEC_TYPE_H265:
                memcpy(aCodecType, "H265", sizeof("H265"));
                break;
            case E_MI_VDEC_CODEC_TYPE_JPEG:
                memcpy(aCodecType, "JPEG", sizeof("JPEG"));
                break;
            default:
                snprintf(aCodecType, sizeof(aCodecType) - 1, "%d", pstChnAttr->eCodecType);
                break;
            }
            if (pstChnAttr->eVideoMode == E_MI_VDEC_VIDEO_MODE_STREAM) {
                memcpy(aVideoMode, "STREAM", sizeof("STREAM"));
            } else if (pstChnAttr->eVideoMode == E_MI_VDEC_VIDEO_MODE_FRAME) {
                memcpy(aVideoMode, "FRAME", sizeof("FRAME"));
            } else {
                snprintf(aVideoMode, sizeof(aVideoMode) - 1, "%d", pstChnAttr->eVideoMode);
            }
            if (pstChnAttr->eCodecType == E_MI_VDEC_CODEC_TYPE_JPEG)
                memcpy(aRefFrameNum, "NA", sizeof("NA"));
            else
                snprintf(aRefFrameNum, sizeof(aRefFrameNum) - 1, "%d", pstChnAttr->stVdecVideoAttr.u32RefFrameNum);
            switch (pstChnAttr->eDpbBufMode) {
            case E_MI_VDEC_DPB_MODE_NORMAL:
                memcpy(aDpbBufMode, "NORMAL", sizeof("NORMAL"));
                break;
            case E_MI_VDEC_DPB_MODE_INPLACE_ONE_BUF:
                memcpy(aDpbBufMode, "INPLACE1", sizeof("INPLACE1"));
                break;
            case E_MI_VDEC_DPB_MODE_INPLACE_TWO_BUF:
                memcpy(aDpbBufMode, "INPLACE2", sizeof("INPLACE2"));
                break;
            default:
                memcpy(aDpbBufMode, "INVALID", sizeof("INVALID"));
                break;
            }
            handle.OnPrintOut(handle, "%5u  %9s  %5u  %6u  %8u  %9s  %9s  %10s\n", VdecChn, aCodecType, pstChnAttr->u32PicWidth, pstChnAttr->u32PicHeight, pstChnAttr->u32BufSize,
                              aVideoMode, aRefFrameNum, aDpbBufMode);
        }
    }
    handle.OnPrintOut(handle, "\n------------------------------------CHN PARAM Info--------------------------------------\n");
    handle.OnPrintOut(handle, "%5s  %6s  %6s  %6s  %11s  %12s\n", "ChnID", "bScale", "ScaleW", "ScaleH", "DisplayMode", "minFrmBufCnt");
    for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (pstChnRes->bCreate == TRUE) {
            if (pstChnRes->stOutputPortMode.bScaleEnable == TRUE) {
                memcpy(abScale, "Y", sizeof("Y"));
            } else if (pstChnRes->stOutputPortMode.bScaleEnable == FALSE) {
                memcpy(abScale, "N", sizeof("N"));
            } else {
                snprintf(abScale, sizeof(abScale) - 1, "%d", pstChnRes->stOutputPortMode.bScaleEnable);
            }
            if (pstChnRes->eDisplayMode == E_MI_VDEC_DISPLAY_MODE_PREVIEW) {
                memcpy(aDisplayMode, "PREVIEW", sizeof("PREVIEW"));
            } else if (pstChnRes->eDisplayMode == E_MI_VDEC_DISPLAY_MODE_PLAYBACK) {
                memcpy(aDisplayMode, "PLAYBACK", sizeof("PLAYBACK"));
            } else {
                snprintf(aDisplayMode, sizeof(aDisplayMode) - 1, "%d", pstChnRes->eDisplayMode);
            }
            handle.OnPrintOut(handle, "%5u  %6s  %6d  %6d  %11s  %12u\n", VdecChn, abScale, pstChnRes->stOutputPortMode.u16Width, pstChnRes->stOutputPortMode.u16Height,
                              aDisplayMode, pstChnRes->stVpuChnInfo.initialInfo.minFrameBufferCount);
        }
    }
    handle.OnPrintOut(handle, "\n------------------------------------Decode Frame Info-----------------------------------\n");
    handle.OnPrintOut(handle, "%5s  %4s  %4s  %5s  %5s\n", "ChnID", "DecW", "DecH", "DispW", "DispH");
    for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (pstChnRes->bCreate == TRUE) {
            handle.OnPrintOut(handle, "%5u  %4d  %4d  %5d  %5d\n", VdecChn, _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decPicWidth,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decPicHeight,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.dispPicWidth,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.dispPicHeight);
        }
    }
    handle.OnPrintOut(handle, "\n------------------------------------Output Frame Info-----------------------------------\n");
    handle.OnPrintOut(handle, "%5s  %9s  %10s  %5s  %6s  %6s  %8s\n", "ChnID", "bTileMode", "TileFormat", "Width", "Height", "Stride", "PixelFmt");
    pstDevRes = _stModRes.astDevRes + u32DevId;
    if (pstDevRes->bEnableTilemode == TRUE) {
        memcpy(abTile, "Y", sizeof("Y"));
        memcpy(aTileFormat, "128x32", sizeof("128x32"));
    } else if (pstDevRes->bEnableTilemode == FALSE) {
        memcpy(abTile, "N", sizeof("N"));
        memcpy(aTileFormat, "NA", sizeof("NA"));
    } else {
        snprintf(abTile, sizeof(abTile) - 1, "%d", pstDevRes->bEnableTilemode);
        memcpy(aTileFormat, "NA", sizeof("NA"));
    }
    for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (pstChnRes->bCreate == TRUE) {
            memcpy(aPixelFrm, "YUV420SP", sizeof("YUV420SP"));
            handle.OnPrintOut(handle, "%5u  %9s  %10s  %5d  %6d  %6d  %8s\n", VdecChn, abTile, aTileFormat, _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.u16OutWidth,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.u16OutHeight,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.u32OutStride, aPixelFrm);
        }
    }
    handle.OnPrintOut(handle, "\n------------------------------------CHN STATE-------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s  %6s  %8s  %10s  %12s  %13s  %11s  %5s\n", "ChnID", "bStart", "DecState", "SendCnt", "SendStrmSize", "LeftStrmBytes", "DecFrmCnt", "fps");
    for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (pstChnRes->bCreate == TRUE) {
            if (pstChnRes->bStart == TRUE) {
                memcpy(abChnStart, "Y", sizeof("Y"));
            } else if (pstChnRes->bStart == FALSE) {
                memcpy(abChnStart, "N", sizeof("N"));
            } else {
                snprintf(abChnStart, sizeof(abChnStart) - 1, "%d", pstChnRes->bStart);
            }
            handle.OnPrintOut(handle, "%5u  %6s  %8d  %10u  %12llu  %13u  %11u  %5d\n", VdecChn, abChnStart, pstChnRes->stVpuChnInfo.eDecState, _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u32SendCnt,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u64SendStrmSize,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u32LeftStrmBytes,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.u32TotalDecFrmCnt,
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.u16FrmRate);
        }
    }
    handle.OnPrintOut(handle, "\n%5s%12s%12s%12s%12s%12s%12s%12s%12s%12s\n", "ChnID", "startCnt", "getCnt", "dropCnt", "runCnt", "seqChgCnt", "initSeqCnt", "decPicCnt", "insuffiCnt", "emptyCnt");
    for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (pstChnRes->bCreate == TRUE && pstChnRes->bStart == TRUE) {
            handle.OnPrintOut(handle, "%5d%12d%12d%12d%12d%12d%12d%12d%12d%12d\n", VdecChn, _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[0],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[1],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[2],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[3],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[4],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[5],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[6],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[7],
                              _stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt[8]);
        }
    }

    if (_stVdecDbgInfo.bEnableAnalyzePerformance) {
        handle.OnPrintOut(handle, "%5s%7s%8s%8s%8s%8s%10s%10s%10s%10s%10s%10s%10s%10s%10s\n", "ChnID", "ifps", "bs_addr", "bs_size", "rdPtr", "wrPtr", "beg_wrPtr", "end_wrPtr", "leftTotal", "leftReal", "headFree", "headUsed", "tailFree", "tailUsed", "EnqueCnt");
        for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
            pstChnRes = _stModRes.astChnRes + VdecChn;
            if (pstChnRes->bCreate == TRUE) {
                RetCode eVpuRet = RETCODE_SUCCESS;
                MI_VDEC_MemBufInfo_t *pstEsRingMemInfo = &pstChnRes->stVpuChnInfo.stEsRingMemInfo;
                PhysicalAddress rdPtr, wrPtr;
                MI_U32 size;
                MI_U32 u32HeadFreeSize, u32HeadUsedSize;
                MI_U32 u32TailFreeSize, u32TailUsedSize;

                CamOsTsemDown(&pstChnRes->semLock);
                eVpuRet = VPU_DecGetBitstreamBuffer(pstChnRes->stVpuChnInfo.stHandle, &rdPtr, &wrPtr, &size);
                if (eVpuRet != RETCODE_SUCCESS) {
                    DBG_ERR(5839, "Chn %d get bitstream buffer failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, eVpuRet);
                    CamOsTsemUp(&pstChnRes->semLock);
                    return MI_ERR_VDEC_FAILED;
                }
                u32HeadFreeSize = rdPtr - pstChnRes->stVpuChnInfo.beg_wrPtr;
                u32HeadUsedSize = pstChnRes->stVpuChnInfo.beg_wrPtr - pstEsRingMemInfo->phyAddr;
                u32TailFreeSize = pstEsRingMemInfo->phyAddr + pstEsRingMemInfo->u32BufSize - pstChnRes->stVpuChnInfo.end_wrPtr;
                u32TailUsedSize = pstChnRes->stVpuChnInfo.end_wrPtr - wrPtr;
                handle.OnPrintOut(handle, "%5d%7d%8llx%8x%8x%8x%10x%10x%10x%10x%10x%10x%10x%10x%10d\n", VdecChn, _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u16InputFrmRate,
                                  pstEsRingMemInfo->phyAddr, pstEsRingMemInfo->u32BufSize, rdPtr, wrPtr,
                                  pstChnRes->stVpuChnInfo.beg_wrPtr, pstChnRes->stVpuChnInfo.end_wrPtr,
                                  _stVdecDbgInfo.stChnProcInfo[pstChnRes->u32ChnId].stInputInfo.u32LeftStrmBytes, wrPtr - rdPtr,
                                  u32HeadFreeSize, u32HeadUsedSize, u32TailFreeSize, u32TailUsedSize,
                                  pstChnRes->s32EnqueuedDecodeOutBufCnt);
                CamOsTsemUp(&pstChnRes->semLock);
            }
        }
        handle.OnPrintOut(handle, "%5s%12s%12s%12s%12s%12s%8s%8s%8s%8s%8s\n", "ChnID", "poll", "enque", "isr", "check", "dequeue", "p->e", "e->i", "i->c", "c->d", "p->d");
        for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
            pstChnRes = _stModRes.astChnRes + VdecChn;
            if (pstChnRes->bCreate == TRUE && pstChnRes->bStart == TRUE) {
                handle.OnPrintOut(handle, "%5d%12d%12d%12d%12d%12d%8d%8d%8d%8d%8d\n", VdecChn, _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[0],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[1],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[2],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[3],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[4],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[1] - _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[0],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[2] - _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[1],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[3] - _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[2],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[4] - _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[3],
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[4] - _stVdecDbgInfo.stChnProcInfo[VdecChn].as32StateMachineTime[0]);
            }
        }
        handle.OnPrintOut(handle, "%5s%13s%13s%14s%12s%13s%15s%13s%13s%16s%14s%13s%11s\n", "ChnID", "FrmCyc", "HostTick", "SeekTickStart", "SeekTickEnd", "seekCyc", "ParseTickStart", "ParseTickEnd", "ParseCyc", "DecodeTickStart", "DecodeTickEnd", "DecodeCyc", "cycPerTick");
        for (VdecChn = 0; VdecChn < _u32MaxChnNum; VdecChn++) {
            pstChnRes = _stModRes.astChnRes + VdecChn;
            if (pstChnRes->bCreate == TRUE && pstChnRes->bStart == TRUE) {
                handle.OnPrintOut(handle, "%5d%13d%13d%14d%12d%13d%15d%13d%13d%16d%14d%13d%11d\n", VdecChn, _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.frameCycle,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decHostCmdTick,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decSeekStartTick,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decSeekEndTick,
                                  (_stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decSeekEndTick - _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decSeekStartTick)
                                      * _stModRes.astDevRes[0].cyclePerTick,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decParseStartTick,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decParseEndTick,
                                  (_stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decParseEndTick - _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decParseStartTick)
                                      * _stModRes.astDevRes[0].cyclePerTick,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decDecodeStartTick,
                                  _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decDecodeEndTick,
                                  (_stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decDecodeEndTick - _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.decDecodeStartTick)
                                      * _stModRes.astDevRes[0].cyclePerTick,
                                  _stModRes.astDevRes[0].cyclePerTick);
            }
        }
    }

    if (_stVdecDbgInfo.bEnCheckPoint) {
        handle.OnPrintOut(handle, "\n------------------------------------FuncFlow Debug--------------------------------------\n");
        handle.OnPrintOut(handle, "%10s  %10s  %10s  %10s  %4s  %4s  %4s  %4s\n", "RUNTIME1", "RUNTIME2", "RUNTIME3", "RUNTIME4", "CP1", "CP2", "CP3", "CP4");
        handle.OnPrintOut(handle, "%10u", _stVdecDbgInfo.stDbgChkPoint.stFixedPoint[0].u32RunTime);
        handle.OnPrintOut(handle, "  %10u", _stVdecDbgInfo.stDbgChkPoint.stFixedPoint[1].u32RunTime);
        handle.OnPrintOut(handle, "  %10u", _stVdecDbgInfo.stDbgChkPoint.stFixedPoint[2].u32RunTime);
        handle.OnPrintOut(handle, "  %10u", _stVdecDbgInfo.stDbgChkPoint.stFixedPoint[3].u32RunTime);
        handle.OnPrintOut(handle, "  %4u", _stVdecDbgInfo.stDbgChkPoint.stFlowPoint[0].u32Line);
        handle.OnPrintOut(handle, "  %4u", _stVdecDbgInfo.stDbgChkPoint.stFlowPoint[1].u32Line);
        handle.OnPrintOut(handle, "  %4u", _stVdecDbgInfo.stDbgChkPoint.stFlowPoint[2].u32Line);
        handle.OnPrintOut(handle, "  %4u\n", _stVdecDbgInfo.stDbgChkPoint.stFlowPoint[3].u32Line);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "--------------------MI VDEC COMMAND HELP START--------------------\n");
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "set clock:       echo setclk [0/1] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "vpu log:         echo vpulog [chn] [on/off] [level] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "dump bitstream:  echo dumpbs [chn] [path] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "dump frame buf:  echo dumpfb [chn] [path] [frmcnt] [bDumpAll] [bDetile] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "dump bs buf:     echo dumpbsb [chn] [path] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "flow debug:      echo flowdbg [on/off] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "drop out buf:    echo dropoutbuf [on/off] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "analyze perf:    echo setperf [on/off] > /proc/mi_modules/mi_vdec/mi_vdec0 \n");
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "---------------------MI VDEC COMMAND HELP END---------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_Setclock(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U32 u32ClkSetting = 0;

    if (argc < 2) {
        handle.OnPrintOut(handle, "Enable debug set clock error!!!, argc < 2\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "setclk 0/1 \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    _MI_VDEC_ParseU32(args[1], &u32ClkSetting);
    if (u32ClkSetting > 1) {
        handle.OnPrintOut(handle, "Debug set clock value Error.\n");
        return MI_ERR_VDEC_FAILED;
    }

    if (u32ClkSetting == 0) {
        VDEC_REG_CLK_APB = 0;
        VDEC_REG_CLK_AXI = 0;
        VDEC_REG_CLK_BPU = 0;
        VDEC_REG_CLK_VCE = 0;
        handle.OnPrintOut(handle, "clock setting 0.\n");
        handle.OnPrintOut(handle, "clk_dec_pclk: APB AXI BPU VEC.\n");
        handle.OnPrintOut(handle, "clk_dec_pclk: 216 320 288 384.\n");
    } else {
        VDEC_REG_CLK_APB = 0;
        VDEC_REG_CLK_AXI = 4;
        VDEC_REG_CLK_BPU = 4;
        VDEC_REG_CLK_VCE = 4;
        handle.OnPrintOut(handle, "clock setting 1.\n");
        handle.OnPrintOut(handle, "clk_dec_pclk: APB AXI BPU VEC.\n");
        handle.OnPrintOut(handle, "clk_dec_pclk: 216 384 320 432.\n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_EnableVpuLog(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U32 VdecChn = 0;
    MI_U32 u32Level = 0;
    MI_U32 u32Mode = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    if (argc < 5) {
        handle.OnPrintOut(handle, "Enable vpu log error!!!, argc < 5\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "vpulog chn on/off level mode\r\n");
        return MI_ERR_VDEC_FAILED;
    }

    _MI_VDEC_ParseU32(args[1], &VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        handle.OnPrintOut(handle, "Debug Chn(%d) Error\n", VdecChn);
        return MI_ERR_VDEC_FAILED;
    }

    pstChnRes = _stModRes.astChnRes + VdecChn;
    _MI_VDEC_ParseU32(args[3], &u32Level);
    if (u32Level > MAX_LOG_LEVEL) {
        handle.OnPrintOut(handle, "Debug vpu log level(%d) Error\n", u32Level);
        return MI_ERR_VDEC_FAILED;
    }
    SetMaxLogLevel(u32Level);

    _MI_VDEC_ParseU32(args[4], &u32Mode);
    if (u32Mode >= 2) {
        handle.OnPrintOut(handle, "Debug vpu log mode(%d) Error\n", u32Mode);
        return MI_ERR_VDEC_FAILED;
    }
    SetLogOutputMode(u32Mode);
    DBG_WRN(6049, "level%u mode%u\n", u32Level, u32Mode);

    if (0 == strncasecmp(args[2], "off", 3)) {
        VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, DISABLE_LOGGING, 0);
        _stVdecDbgInfo.stChnDbgInfo[VdecChn].bEnVpuLog = FALSE;
        handle.OnPrintOut(handle, "Chn(%d) disable vpu log finished\n", VdecChn);
    } else if (0 == strncasecmp(args[2], "on", 2)) {
        VPU_DecGiveCommand(pstChnRes->stVpuChnInfo.stHandle, ENABLE_LOGGING, 0);
        _stVdecDbgInfo.stChnDbgInfo[VdecChn].bEnVpuLog = TRUE;
        handle.OnPrintOut(handle, "Chn(%d) enable vpu log finished\n", VdecChn);
    } else {
        handle.OnPrintOut(handle, "Chn(%d) input commad error: %s.\n", VdecChn, args[2]);
        return MI_ERR_VDEC_FAILED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_SetPrint(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U32 u32Mode;
    MI_U32 u32Level;

    if (argc < 3) {
        handle.OnPrintOut(handle, "Set print debug mode error!!!, argc < 3\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "SetPrint mode level \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    _MI_VDEC_ParseU32(args[1], &u32Mode);
    if (u32Mode >= MI_VDEC_PRINT_OUTPUT_MODE_MAX) {
        handle.OnPrintOut(handle, "Mode:%u Error\n", u32Mode);
        return MI_ERR_VDEC_FAILED;
    }
    _stVdecDbgInfo.stPrintDbgSetting.eMode = u32Mode;

    _MI_VDEC_ParseU32(args[2], &u32Level);
    if (u32Level >= MI_VDEC_PRINT_LEVEL_MAX) {
        handle.OnPrintOut(handle, "Level:%u Error\n", u32Level);
        return MI_ERR_VDEC_FAILED;
    }
    _stVdecDbgInfo.stPrintDbgSetting.eLevel = u32Level;
    DBG_WRN(6102, "print debug mode:%u level:%u\n", _stVdecDbgInfo.stPrintDbgSetting.eMode, _stVdecDbgInfo.stPrintDbgSetting.eLevel);
    return MI_SUCCESS;
}

static MI_BOOL _MI_VDEC_SetDumpPath(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 VdecChn, const MI_U8 *pu8Path)
{
    if (strlen(pu8Path) >= sizeof(_stVdecDbgInfo.stChnDbgInfo[VdecChn].au8DumpPath)) {
        handle.OnPrintOut(handle, "Chn(%d) path too long\n", VdecChn);
        return FALSE;
    }
    strcpy(_stVdecDbgInfo.stChnDbgInfo[VdecChn].au8DumpPath, pu8Path);
    return TRUE;
}

static MI_S32 _MI_VDEC_DumpBitstream(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U32 VdecChn = 0;

    if (argc < 3) {
        handle.OnPrintOut(handle, "Dump bitstream error!!!, argc < 3\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "dumpbs chn path \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    _MI_VDEC_ParseU32(args[1], &VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        handle.OnPrintOut(handle, "Debug Chn(%d) Error\n", VdecChn);
        return MI_ERR_VDEC_FAILED;
    }

    if (0 == strncasecmp(args[2], "off", 3)) {
        _stVdecDbgInfo.stChnDbgInfo[VdecChn].bDumpBS = FALSE;
        handle.OnPrintOut(handle, "Chn(%d) stop dump bitstream finished\n", VdecChn);
    } else {
        if (!_MI_VDEC_SetDumpPath(handle, VdecChn, args[2]))
            return MI_ERR_VDEC_FAILED;
        _stVdecDbgInfo.stChnDbgInfo[VdecChn].bDumpBS = TRUE;
        handle.OnPrintOut(handle, "Chn(%d) dump bitstream finished\n", VdecChn);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_DumpFrameBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U32 VdecChn = 0;
    MI_U32 u32DumpAll = 0;
    MI_U32 u32Detile = 0;

    if (argc < 6) {
        handle.OnPrintOut(handle, "Dump frame buffer error!!!, argc < 6\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "dumpfb chn path num bDumpAll bDetile\r\n");
        return MI_ERR_VDEC_FAILED;
    }

    _MI_VDEC_ParseU32(args[1], &VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        handle.OnPrintOut(handle, "Debug Chn(%d) Error\n", VdecChn);
        return MI_ERR_VDEC_FAILED;
    }

    if (0 == strncasecmp(args[2], "off", 3)) {
        _stVdecDbgInfo.stChnDbgInfo[VdecChn].bDumpFB = FALSE;
        handle.OnPrintOut(handle, "Chn(%d) dump framebuffer stop.\n", VdecChn);
    } else {
        if (!_MI_VDEC_SetDumpPath(handle, VdecChn, args[2]))
            return MI_ERR_VDEC_FAILED;
        _stVdecDbgInfo.stChnDbgInfo[VdecChn].bDumpFB = TRUE;
        if (args[3][0] != '\0')
            _MI_VDEC_ParseU32(args[3], &_stVdecDbgInfo.stChnDbgInfo[VdecChn].u32FrmNum);
        else
            _stVdecDbgInfo.stChnDbgInfo[VdecChn].u32FrmNum = 3;
        handle.OnPrintOut(handle, "Chn(%d) dump framebuffer start.\n", VdecChn);
    }

    _MI_VDEC_ParseU32(args[4], &u32DumpAll);
    _stVdecDbgInfo.stChnDbgInfo[VdecChn].bDumpAll = u32DumpAll;
    _MI_VDEC_ParseU32(args[5], &u32Detile);
    _stVdecDbgInfo.stChnDbgInfo[VdecChn].bDetile = u32Detile;

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_DumpStreamBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_U32 VdecChn = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    if (argc < 3) {
        handle.OnPrintOut(handle, "Dump stream buffer error!!!, argc < 3\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "dumpbsb chn path \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    _MI_VDEC_ParseU32(args[1], &VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        handle.OnPrintOut(handle, "Debug Chn(%d) Error\n", VdecChn);
        return MI_ERR_VDEC_FAILED;
    }

    if (args[2][0] != '\0') {
        pstChnRes = _stModRes.astChnRes + VdecChn;
        if (!_MI_VDEC_SetDumpPath(handle, VdecChn, args[2]))
            return MI_ERR_VDEC_FAILED;
        DBG_INFO(6222, "Chn(%d) dump es ring buffer, Size:%d, (pa:%llx, va_kern:%p)\n", VdecChn, pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize,
                 pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr, pstChnRes->stVpuChnInfo.stEsRingMemInfo.pVirAddr);
        _MI_VDEC_IMPL_DebugDumpBitStreamBuffer(VdecChn, pstChnRes);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_EnableFlowDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    if (argc < 2) {
        handle.OnPrintOut(handle, "Enable debug check point error!!!, argc < 2\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "flowdbg on/off \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    if (0 == strncasecmp(args[1], "off", 3)) {
        _stVdecDbgInfo.bEnCheckPoint = FALSE;
        handle.OnPrintOut(handle, "Dev(%d) disable debug check point finished\n", u32DevId);
    } else if (0 == strncasecmp(args[1], "on", 2)) {
        _stVdecDbgInfo.bEnCheckPoint = TRUE;
        handle.OnPrintOut(handle, "Dev(%d) enable debug check point finished\n", u32DevId);
    } else {
        handle.OnPrintOut(handle, "Dev(%d) input commad error: %s.\n", u32DevId, args[1]);
        return MI_ERR_VDEC_FAILED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_SetAnalyzePerf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    if (argc < 2) {
        handle.OnPrintOut(handle, "Enable analyze performance error!!!, argc < 2\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "setperf on/off \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    if (0 == strncasecmp(args[1], "off", 3)) {
        _stVdecDbgInfo.bEnableAnalyzePerformance = FALSE;
        handle.OnPrintOut(handle, "Dev(%d) disable analyze performance finished\n", u32DevId);
    } else if (0 == strncasecmp(args[1], "on", 2)) {
        _stVdecDbgInfo.bEnableAnalyzePerformance = TRUE;
        handle.OnPrintOut(handle, "Dev(%d) enable analyze performance finished\n", u32DevId);
    } else {
        handle.OnPrintOut(handle, "Dev(%d) input commad error: %s.\n", u32DevId, args[1]);
        return MI_ERR_VDEC_FAILED;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_DropOutputBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    if (argc < 2) {
        handle.OnPrintOut(handle, "Enable debug check point error!!!, argc < 2\n");
        handle.OnPrintOut(handle, "Usge:\n");
        handle.OnPrintOut(handle, "dropoutbuf on/off \r\n");
        return MI_ERR_VDEC_FAILED;
    }

    if (0 == strncasecmp(args[1], "off", 3)) {
        _stVdecDbgInfo.bDropOutBuf = FALSE;
        handle.OnPrintOut(handle, "Stop drop output buffer\n");
    } else if (0 == strncasecmp(args[1], "on", 2)) {
        _stVdecDbgInfo.bDropOutBuf = TRUE;
        handle.OnPrintOut(handle, "Start drop output buffer\n");
    } else {
        handle.OnPrintOut(handle, "Input commad error: %s.\n", args[1]);
        return MI_ERR_VDEC_FAILED;
    }

    return MI_SUCCESS;
}

static void _MI_VDEC_IMPL_SetDpbBufModeVal(MI_U32 VdecChn, MI_VDEC_DPB_BufMode_e eDpbBufMode, InplaceBufMode *peInPlaceBufMode)
{
    switch (eDpbBufMode) {
    case E_MI_VDEC_DPB_MODE_NORMAL:
        *peInPlaceBufMode = INPLACE_MODE_OFF;
        break;
    case E_MI_VDEC_DPB_MODE_INPLACE_ONE_BUF:
        *peInPlaceBufMode = INPLACE_MODE_SHORTTERM;
        break;
    case E_MI_VDEC_DPB_MODE_INPLACE_TWO_BUF:
        *peInPlaceBufMode = INPLACE_MODE_LONGTERM;
        break;
    default:
        DBG_ERR(6334, "Chn %d set DPB buffer mode(%d) err.", VdecChn, eDpbBufMode);
        VDEC_BUG_ON(6335, 1);
        break;
    }
}

static MI_S32 _MI_VDEC_IMPL_GetFreeInstanceId(MI_VDEC_DevRes_t *pstDevRes, MI_U32 VdecChn, MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_S32 i = 0;

    for (i = 0; i < _u32MaxChnNum; i++) {
        if (!pstDevRes->pastChnRes[i]) {
            pstDevRes->pastChnRes[i] = pstChnRes;
            return i;
        }
    }

    return MI_ERR_VDEC_FAILED;
}

static MI_S32 _MI_VDEC_IMPL_ReleaseInstanceId(MI_VDEC_DevRes_t *pstDevRes, MI_U32 VdecChn, MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_S32 i = 0;

    for (i = 0; i < _u32MaxChnNum; i++) {
        if (pstDevRes->pastChnRes[i] && pstDevRes->pastChnRes[i]->u32ChnId == VdecChn) {
            pstDevRes->pastChnRes[i] = NULL;
            break;
        }
    }

    return MI_SUCCESS;
}

static void _MI_VDEC_IMPL_InitVar(void)
{
    MI_U32 i = 0;

    memset(&_stModRes, 0, sizeof(MI_VDEC_ModRes_t));
    for (i = 0; i < _u32MaxChnNum; i++)
        CamOsTsemInit(&_stModRes.astChnRes[i].semLock, 1);
    sema_init(&_semVlcBufLock, 1);
}

MI_U32 _MI_VDEC_IMPL_GetMmapInfo(MI_U8 *pu8MmapName, MI_VDEC_MemBufInfo_t *pstMmapInfo)
{
    const MI_SYSCFG_MmapInfo_t *pstMmap = NULL;

    if (!MI_SYSCFG_GetMmapInfo(pu8MmapName, &pstMmap)) {
        DBG_ERR(6403, "Get Mmap(%s) Error\n", pu8MmapName);
        return E_MI_ERR_FAILED;
    }
    pstMmapInfo->phyAddr = pstMmap->u32Addr;
    pstMmapInfo->u32BufSize = pstMmap->u32Size;
    pstMmapInfo->u8Miu = pstMmap->u8MiuNo;
    DBG_INFO(6410, "Addr:0x%llx, Size:0x%x, Miu:%d\n", pstMmapInfo->phyAddr, pstMmapInfo->u32BufSize, pstMmapInfo->u8Miu);
    pstMmapInfo->pVirAddr = NULL;
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_GetIrqNum(void)
{
    struct device_node *pstNode = NULL;

    pstNode = of_find_compatible_node(NULL, NULL, "sstar,dec");
    if (!pstNode) {
        DBG_ERR(6423, "Vdec Get Device mode Fail!.\n");
        return 0;
    }

    return CamOfIrqToResource(pstNode, 0, NULL);
}

/* the instances the core names in a register, without those no channel uses */
static MI_U32 _MI_VDEC_GetIntInst(MI_VDEC_DevRes_t *pstDevRes, MI_U32 u32Reg, MI_U32 u32Cnt)
{
    MI_U32 u32Inst = vdi_read_register(0, u32Reg);
    MI_U32 i = 0;

    vdi_write_register(0, u32Reg, 0);
    for (i = 0; i < MAX_NUM_INSTANCE; i++) {
        MI_U32 u32Chn = pstDevRes->au8Inst2ChnMapping[i];

        if (!(u32Inst & (1 << i)))
            continue;
        if (u32Chn >= _u32MaxChnNum) {
            DBG_ERR(6462, "u32Chn:0x%x\n", u32Chn);
            u32Inst &= ~(1 << i);
            continue;
        }
        _stVdecDbgInfo.stChnProcInfo[u32Chn].au32TotalCnt[u32Cnt]++;
    }

    return u32Inst;
}

/*
 * With nothing in the core no interrupt wakes mi_sys's thread, and a stream that
 * waits for a free output buffer would be looked at only every 100 ms.
 */
static void _MI_VDEC_WakeupTimer(unsigned long data)
{
    MI_VDEC_DevRes_t *pstDevRes = (MI_VDEC_DevRes_t *)data;
    MI_U32 i = 0;

    for (i = 0; i < _u32MaxChnNum && !pstDevRes->s32TotalEnqueuedDecodeOutBufCnt; i++) {
        MI_VDEC_ChnRes_t *pstChnRes = &_stModRes.astChnRes[i];
        VPU_ChnInfo_t *pstChnInfo = &pstChnRes->stVpuChnInfo;

        if (!pstChnRes->bStart || !pstChnRes->bEnableSys)
            continue;
        if (pstChnInfo->end_wrPtr == pstChnInfo->hw_rdPtr && pstChnInfo->beg_wrPtr == (MI_U32)pstChnInfo->stEsRingMemInfo.phyAddr)
            continue;
        mi_sys_NotifyWakeupISREventByChn(pstDevRes->hMiDev, 0, i);
        break;
    }
    mod_timer(&_stWakeupTimer, jiffies + msecs_to_jiffies(VDEC_WAKEUP_INTERVAL_MS));
}

static irqreturn_t _MI_VDEC_Interrupt_Handler(int irq, void *param)
{
    MI_U32 coreIdx = 0;
    MI_VDEC_DevRes_t *pstDevRes = param;
    MI_U32 intr_reason = 0;
    MI_U16 u16Reg = 0;
    MI_U32 u32Chn = 0;
    MI_U32 i = 0;

    DBG_INFO(6480, "[VPUDRV][+]%s\n", __FUNCTION__);
    u16Reg = VDEC_REG_IRQ_STATUS;
    VDEC_REG_IRQ_STATUS = u16Reg | 0x0001;
    VDEC_REG_IRQ_STATUS = u16Reg & ~0x0001;

    if (vdi_read_register(coreIdx, W5_VPU_VPU_INT_STS)) {
        MI_U32 empty_inst = 0;
        MI_U32 vlc_inst = 0;
        MI_U32 done_inst = 0;
        MI_U32 other_inst = 0;

        intr_reason = vdi_read_register(coreIdx, W5_VPU_VINT_REASON);
        if (intr_reason & (1 << INT_WAVE5_BSBUF_EMPTY))
            empty_inst = _MI_VDEC_GetIntInst(pstDevRes, VDEC_W5_BS_EMPTY_INST, 8);
        if (intr_reason & (1 << INT_WAVE5_INSUFFICIENT_VLC_BUFFER))
            vlc_inst = _MI_VDEC_GetIntInst(pstDevRes, VDEC_W5_VLC_BUF_FULL_INST, 7);
        if (intr_reason & ((1 << INT_WAVE5_INIT_SEQ) | (1 << INT_WAVE5_DEC_PIC)))
            done_inst = _MI_VDEC_GetIntInst(pstDevRes, VDEC_W5_CMD_DONE_INST, (intr_reason & (1 << INT_WAVE5_DEC_PIC)) ? 6 : 5);
        if (intr_reason & (1 << INT_WAVE5_DEC_PIC))
            other_inst = vdi_read_register(coreIdx, VDEC_W5_OTHER_INST);

        vdi_write_register(coreIdx, W5_VPU_VINT_REASON_CLR, intr_reason);
        vdi_write_register(coreIdx, W5_VPU_VINT_CLEAR, 0x1);
        DBG_INFO(6568, "[VPUDRV] intr_reason: 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x\n\n", intr_reason, empty_inst, vlc_inst, done_inst, other_inst);

        spin_lock(&_stInstLock);
        pstDevRes->empty_inst |= empty_inst;
        pstDevRes->vlc_inst |= vlc_inst;
        pstDevRes->done_inst |= done_inst;
        pstDevRes->other_inst |= 1 << other_inst;
        spin_unlock(&_stInstLock);

        /* mi_sys looks only at the pictures of the channels named here */
        for (i = 0; i < MAX_NUM_INSTANCE; i++) {
            if (!((vlc_inst | done_inst) & (1 << i)))
                continue;
            u32Chn = pstDevRes->au8Inst2ChnMapping[i];
            if (u32Chn >= _u32MaxChnNum)
                continue;
            if (_stVdecDbgInfo.bEnableAnalyzePerformance && (done_inst & (1 << i)))
                _stVdecDbgInfo.stChnProcInfo[u32Chn].as32StateMachineTime[2] = mi_sys_get_boot_time_in_ns() / 1000000;
            mi_sys_NotifyWakeupISREventByChn(pstDevRes->hMiDev, 0, u32Chn);
        }
    }

    return IRQ_HANDLED;
}

static MI_S32 _MI_VDEC_CreateDevice(MI_U8 u8DevId)
{
    MI_BOOL bMmuMma = FALSE;
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;
    MI_VDEC_DevRes_t *pstDevRes = NULL;
    MI_VDEC_DevPassRes_t *pstDevPassRes = NULL;

    DBG_ENTER(6601, "Create Device.\n");
    pstDevRes = _stModRes.astDevRes + u8DevId;
    if (pstDevRes->bInit) {
        DBG_WRN(6605, "Already Init.\n");
        return MI_SUCCESS;
    }

    memset(pstDevRes, 0, sizeof(MI_VDEC_DevRes_t));
    memset(pstDevRes->au8Inst2ChnMapping, MI_VDEC_INST_CHN_MAPPING_MAGIC_NUMBER, sizeof(pstDevRes->au8Inst2ChnMapping));
    memset(&_stVdecDbgInfo, 0, sizeof(MI_VDEC_DbgInfo_t));
    _stVdecDbgInfo.stPrintDbgSetting.eLevel = print_level;

    pstDevRes->bInit = TRUE;
    pstDevRes->u8DevId = u8DevId;
    pstDevRes->bInitVpu = FALSE;
    pstDevRes->bDisableLowLatency = FALSE;
    pstDevRes->bEnableTilemode = TRUE;
    pstDevRes->bEnableRotate = FALSE;
    pstDevRes->eTileModeStatus = E_MI_VDEC_TILEMODE_ON;

    pstDevPassRes = &pstDevRes->stDevPassRes;
    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = NULL;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = NULL;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = NULL;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = NULL;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = NULL;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_VDEC_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_VDEC_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnPollingAsyncOutputTaskConfig = _MI_VDEC_OnPollingAsyncOutputTaskConfig;
    pstDevPassRes->stDevPassOpsInfo.EnqueueAsyncOutputTask = _MI_VDEC_EnqueueAsyncOutputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierAsyncOutputTask = _MI_VDEC_BarrierAsyncOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_VDEC_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_VDEC_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread = _MI_VDEC_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = _MI_VDEC_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = _MI_VDEC_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = _MI_VDEC_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = _MI_VDEC_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnSupportOutputTaskReorder = _MI_VDEC_OnSupportOutputTaskReorder;
    pstDevPassRes->stDevPassOpsInfo.OnOutputPortBufRelease = _MI_VDEC_IMPL_RleaseFrameCallBack;
    pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;
    pstDevPassRes->stDevPassOpsInfo.u16OutputTaskTimeoutMS = 10000;
    pstDevPassRes->pstDevRes = pstDevRes;

    /*
     * SigmaStar gives 4 channels when the chip's efuse UUID is set, 32 when it
     * is not. Every SSR621Q has one and decodes 16 cameras, so always 32.
     */
    _u32MaxChnNum = MI_VDEC_MAX_CHN_NUM;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_VDEC;
    stModInfo.u32DevId = u8DevId;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = VDEC_PORT_NUM;
    stModInfo.u32DevChnNum = _u32MaxChnNum;
    stModInfo.u32DevPassNum = 1;
    stModInfo.bEnableChnIsrCheck = TRUE;
    stModInfo.u32ThreadPriority = thread_priority;
    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma)
        stModInfo.bEnableMmu = TRUE;
    memcpy(&stModInfo.astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));

    memset(&stModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    stModuleProcfsOps.OnDumpDevAttr = _MI_VDEC_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VDEC_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = NULL;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VDEC_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VDEC_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!pstDevRes->hMiDev) {
        DBG_ERR(6740, "Fail to register dev[%d].", u8DevId);
        pstDevRes->bInit = FALSE;
        return MI_ERR_VDEC_NOT_CONFIG;
    }

    mi_sys_RegistCommand("vpulog", 5, _MI_VDEC_EnableVpuLog, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumpbs", 3, _MI_VDEC_DumpBitstream, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumpfb", 6, _MI_VDEC_DumpFrameBuffer, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumpbsb", 3, _MI_VDEC_DumpStreamBuffer, pstDevRes->hMiDev);
    mi_sys_RegistCommand("flowdbg", 1, _MI_VDEC_EnableFlowDebug, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dropoutbuf", 1, _MI_VDEC_DropOutputBuffer, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setclk", 1, _MI_VDEC_Setclock, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setperf", 2, _MI_VDEC_SetAnalyzePerf, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setprint", 3, _MI_VDEC_SetPrint, pstDevRes->hMiDev);

    pstDevRes->eBufTileMode = E_MI_VDEC_OUTBUF_LAYOUT_AUTO;
    pstDevRes->u64Uuid = 0;
    pstDevRes->u32MaxChnNum = _u32MaxChnNum;
    setup_timer(&_stWakeupTimer, _MI_VDEC_WakeupTimer, (unsigned long)pstDevRes);
    mod_timer(&_stWakeupTimer, jiffies + msecs_to_jiffies(VDEC_WAKEUP_INTERVAL_MS));
    DBG_EXIT_OK(6760, "");
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_IMPL_InitVpu(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsTsemDown(&_semModLock);
    if (pstDevRes->bInitVpu) {
        DBG_INFO(6781, "Vpu already Init.\n");
        CamOsTsemUp(&_semModLock);
        return MI_SUCCESS;
    }

    pstDevRes->bInitVpu = TRUE;
    s32Ret = _MI_VDEC_IMPL_CreateDecoder(pstDevRes);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(6792, "Create decoder failed.\n");
        goto INIT_FAIL;
    }

    pstDevRes->s_vpu_irq = _MI_VDEC_GetIrqNum();
    if (pstDevRes->s_vpu_irq == 0) {
        DBG_ERR(6802, "Can't Get VDEC_IRQ.\n");
        goto INIT_FAIL;
    }
    s32Ret = request_irq(pstDevRes->s_vpu_irq, _MI_VDEC_Interrupt_Handler, 0, "mi_vdec_isr", pstDevRes);
    if (s32Ret) {
        DBG_ERR(6810, "Fail to register interrupt handler(%d), err: %d\n", pstDevRes->s_vpu_irq, s32Ret);
        pstDevRes->s_vpu_irq = 0;
        goto INIT_FAIL;
    }
    VDEC_REG_IRQ_MASK = 0xfe;
    CamOsTsemUp(&_semModLock);
    DBG_EXIT_OK(6826, "");
    return MI_SUCCESS;

INIT_FAIL:
    _MI_VDEC_IMPL_DestroyDecoder(pstDevRes);
    pstDevRes->bInitVpu = FALSE;
    CamOsTsemUp(&_semModLock);
    DBG_EXIT_ERR(6835, "");
    return MI_ERR_VDEC_FAILED;
}

static MI_S32 _MI_VDEC_StopAllChn(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_U8 i = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    for (i = 0; i < _u32MaxChnNum; i++) {
        pstChnRes = pstDevRes->pastChnRes[i];
        if (pstChnRes && pstChnRes->bStart)
            MI_VDEC_IMPL_StopChn(pstChnRes->u32ChnId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_DestroyAllChn(MI_VDEC_DevRes_t *pstDevRes)
{
    MI_U8 i = 0;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    for (i = 0; i < _u32MaxChnNum; i++) {
        pstChnRes = pstDevRes->pastChnRes[i];
        if (pstChnRes && pstChnRes->bCreate)
            MI_VDEC_IMPL_DestroyChn(pstChnRes->u32ChnId);
    }

    return MI_SUCCESS;
}

static void _MI_VDEC_EnableClock(MI_BOOL bEnable)
{
    MI_U8 u8Val = bEnable ? 0 : 1;

    VDEC_REG_CLK_APB = u8Val;
    VDEC_REG_CLK_AXI = u8Val;
    VDEC_REG_CLK_BPU = u8Val;
    VDEC_REG_CLK_VCE = u8Val;
}

static MI_S32 _MI_VDEC_DestroyDevice(MI_U8 u8DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bCoreLost = FALSE;
    MI_U32 i = 0;
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes + u8DevId;

    if (!pstDevRes->hMiDev || !pstDevRes->bInit)
        return MI_SUCCESS;

    _MI_VDEC_StopAllChn(pstDevRes);
    _MI_VDEC_DestroyAllChn(pstDevRes);

    /* the timer and the interrupt handler wake the threads of the mi_sys device */
    del_timer_sync(&_stWakeupTimer);
    /* mi_sys's thread may be in _MI_VDEC_RestartCore(): let it finish; later it finds no interrupt and leaves */
    for (i = 0; i < _u32MaxChnNum; i++)
        CamOsTsemDown(&_stModRes.astChnRes[i].semLock);
    if (pstDevRes->s_vpu_irq) {
        free_irq(pstDevRes->s_vpu_irq, pstDevRes);
        pstDevRes->s_vpu_irq = 0;
    }
    bCoreLost = _bCoreLost || pstDevRes->bRestart || pstDevRes->restartFailJiffies;
    pstDevRes->bRestart = FALSE;
    for (i = _u32MaxChnNum; i > 0; i--)
        CamOsTsemUp(&_stModRes.astChnRes[i - 1].semLock);

    /* returns when the threads of the device have ended */
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(6888, "mi_sys_UnRegisterDev failed, DevId:%d, err:%#X.\n", u8DevId, s32Ret);
        s32Ret = MI_ERR_VDEC_INVALID_DEVID;
    }
    if (bCoreLost && pstDevRes->bInitVpu) {
        /* the restart that is not done any more, for the next program */
        VPU_SWReset(0, SW_RESET_ON_BOOT, NULL);
        _MI_VDEC_EnableClock(FALSE);
        msleep(VDEC_RESTART_CLK_OFF_MS);
        _MI_VDEC_EnableClock(TRUE);
    }
    _bCoreLost = FALSE;
    _MI_VDEC_IMPL_DestroyDecoder(pstDevRes);

    pstDevRes->eBufTileMode = E_MI_VDEC_OUTBUF_LAYOUT_AUTO;
    pstDevRes->bDisableLowLatency = FALSE;
    pstDevRes->bInitVpu = FALSE;
    pstDevRes->bInit = FALSE;
    return s32Ret;
}

static MI_S32 _MI_VDEC_IMPL_StartChn(MI_VDEC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_OPEN_DECODER;
    pstChnRes->stVpuChnInfo.maxVerticalMV = VDEC_MAX_VERTICAL_MV;
    pstChnRes->stVpuChnInfo.bWtlEnable = TRUE;
    s32Ret = _MI_VDEC_IMPL_OpenDecoder(pstChnRes);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(6931, "Chn %d open decoder failed, ret: 0x%08x.\n", pstChnRes->u32ChnId, s32Ret);
        pstChnRes->stChnStatus.eErrCode = E_MI_VDEC_ERR_CODE_OUT_OF_MEMORY;
        s32Ret = MI_ERR_VDEC_FAILED;
    }
    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_INIT_SEQ;
    pstChnRes->stVpuChnInfo.bDynamicFbAlloc = !pstChnRes->stVpuChnInfo.bCustomDisableFlag;
    pstChnRes->stVpuChnInfo.decParam.skipframeMode = 0;
    pstChnRes->s32EnqueuedDecodeOutBufCnt = 0;
    return s32Ret;
}

/* the core has lost the channel's decoder: open another, it starts at the next header in the stream */
static void _MI_VDEC_ReopenChn(MI_VDEC_DevRes_t *pstDevRes, MI_VDEC_ChnRes_t *pstChnRes)
{
    pstChnRes->bTaskLost = pstChnRes->s32EnqueuedDecodeOutBufCnt > 0;
    pstChnRes->bSeqChange = FALSE;
    pstChnRes->bWaitFb = FALSE;
    pstChnRes->bHeaderTimeout = FALSE;
    pstChnRes->stVpuChnInfo.doFlush = FALSE;
    pstChnRes->stVpuChnInfo.pstVlcBuf = NULL;
    pstChnRes->stVpuChnInfo.decParam.skipframeMode = 0;
    pstChnRes->stVpuChnInfo.linearNum = 0;
    pstChnRes->stVpuChnInfo.compressedNum = 0;
    pstChnRes->lastInitSeqJiffies = jiffies;
    pstChnRes->stChnStatus.u32LeftStreamBytes = 0;
    pstChnRes->u64OldPts = 0;
    _MI_VDEC_IMPL_ClearPtsQueue(pstChnRes);
    if (pstChnRes->stVpuChnInfo.bCustomDisableFlag) {
        pstChnRes->u32DisplayedBufCnt = 0;
        CamOsAtomicSet(&pstChnRes->u32FastChnId, CamOsAtomicIncReturn(&_stLastFastChnId));
    }

    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_INIT_SEQ;
    if (_MI_VDEC_IMPL_OpenDecoder(pstChnRes) != MI_SUCCESS) {
        pstChnRes->bStart = FALSE;
        pstChnRes->bInternalForceClose = TRUE;
        pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_CLOSE;
        pstChnRes->stChnStatus.eErrCode = E_MI_VDEC_ERR_CODE_OUT_OF_MEMORY;
        return;
    }
    pstDevRes->au8Inst2ChnMapping[pstChnRes->stVpuChnInfo.stHandle->instIndex] = pstChnRes->u32ChnId;
}

static void _MI_VDEC_RestartCore(MI_VDEC_DevRes_t *pstDevRes)
{
    RetCode eRet;
    MI_U32 u32Open = 0;
    MI_U32 i = 0;
    unsigned long flags;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    if (!pstDevRes->bRestart)
        return;

    for (i = 0; i < _u32MaxChnNum; i++)
        CamOsTsemDown(&_stModRes.astChnRes[i].semLock);
    if (!pstDevRes->bRestart || !pstDevRes->s_vpu_irq)
        goto EXIT;

    VDEC_PRINT_ERR(9100, "the decoder core does not answer, start it again\n");
    CamOsTsemDown(&_semResetLock);
    disable_irq(pstDevRes->s_vpu_irq);
    VPU_SWReset(0, SW_RESET_ON_BOOT, NULL);
    _MI_VDEC_EnableClock(FALSE);
    msleep(VDEC_RESTART_CLK_OFF_MS);
    _MI_VDEC_EnableClock(TRUE);
    eRet = VPU_Restart(0);
    if (eRet != RETCODE_SUCCESS) {
        VDEC_PRINT_ERR(9110, "the decoder core does not start, ret: 0x%08x\n", eRet);
        pstDevRes->restartFailJiffies = jiffies | 1;
        enable_irq(pstDevRes->s_vpu_irq);
        CamOsTsemUp(&_semResetLock);
        goto EXIT;
    }

    for (i = 0; i < _u32MaxChnNum; i++) {
        pstChnRes = _stModRes.astChnRes + i;
        if (!pstChnRes->bStart)
            continue;
        u32Open |= 1 << i;
        VPU_DecAbandon(pstChnRes->stVpuChnInfo.stHandle, FALSE);
        memset(pstChnRes->stVpuChnInfo.stFbMem, 0, sizeof(pstChnRes->stVpuChnInfo.stFbMem));
        pstChnRes->stVpuChnInfo.fbAllocated = FALSE;
    }
    /* also what a decoder that could not be closed had left to the core */
    vdi_free_other_memory(0, pstDevRes->stVlcBuf[0].vb.phys_addr);
    _MI_VDEC_ResetFreeVlcBuffer(0, pstDevRes, VDEC_VLC_BUF_SIZE);

    memset(pstDevRes->au8Inst2ChnMapping, MI_VDEC_INST_CHN_MAPPING_MAGIC_NUMBER, sizeof(pstDevRes->au8Inst2ChnMapping));
    spin_lock_irqsave(&_stInstLock, flags);
    pstDevRes->empty_inst = 0;
    pstDevRes->vlc_inst = 0;
    pstDevRes->done_inst = 0;
    pstDevRes->other_inst = 0;
    spin_unlock_irqrestore(&_stInstLock, flags);
    pstDevRes->u32DecodeTimeoutChnBitmap = 0;
    pstDevRes->u32RestartCnt++;
    _bCoreLost = FALSE;
    enable_irq(pstDevRes->s_vpu_irq);
    CamOsTsemUp(&_semResetLock);

    for (i = 0; i < _u32MaxChnNum; i++) {
        if (!(u32Open & (1 << i)))
            continue;
        _MI_VDEC_ReopenChn(pstDevRes, _stModRes.astChnRes + i);
        if (_stModRes.astChnRes[i].bTaskLost)
            mi_sys_NotifyWakeupISREventByChn(pstDevRes->hMiDev, 0, i);
    }

EXIT:
    pstDevRes->bRestart = FALSE;
    for (i = _u32MaxChnNum; i > 0; i--)
        CamOsTsemUp(&_stModRes.astChnRes[i - 1].semLock);
}

void MI_VDEC_IMPL_Insmod(void)
{
    CamOsTsemInit(&_semModLock, 1);
    CamOsTsemInit(&_semResetLock, 1);
    sema_init(&g_semIntReg, 1);
}

MI_BOOL MI_VDEC_IMPL_IsInited(void)
{
    return _stModRes.astDevRes[0].bInit;
}

MI_S32 MI_VDEC_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsTsemDown(&_semModLock);
    if (_stModRes.bInit) {
        DBG_WRN(6957, "Already Init\n");
        CamOsTsemUp(&_semModLock);
        return MI_SUCCESS;
    }

    _MI_VDEC_IMPL_InitVar();
    s32Ret = _MI_VDEC_CreateDevice(0);
    _stModRes.bInit = TRUE;
    CamOsTsemUp(&_semModLock);
    return s32Ret;
}

MI_S32 MI_VDEC_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(6976, "");
    CamOsTsemDown(&_semModLock);
    if (!_stModRes.bInit) {
        CamOsTsemUp(&_semModLock);
        DBG_WRN(6981, "Already DeInit\n");
        return MI_SUCCESS;
    }

    s32Ret = _MI_VDEC_DestroyDevice(0);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(6988, "Destroy Dev failed.\n");
    _stModRes.bInit = FALSE;
    CamOsTsemUp(&_semModLock);
    if (s32Ret == MI_SUCCESS)
        DBG_EXIT_OK(6995, "");
    else
        DBG_EXIT_ERR(6997, "err:0x%X\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDEC_IMPL_InitDev(MI_VDEC_InitParam_t *pstInitParam)
{
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;

    DBG_ENTER(7007, "Start Init Vdec Dev.\n");
    if (!pstInitParam) {
        DBG_ERR(7008, "Invalid param, NULL pointer!\n");
        return MI_ERR_VDEC_NULL_PTR;
    }
    DBG_INFO(7010, "bDisableLowLatency: %d.\n", pstInitParam->bDisableLowLatency);
    if (pstDevRes->bInitDev) {
        DBG_WRN(7015, "Device already init.\n");
        return MI_ERR_VDEC_INITED;
    }

    MI_VDEC_IMPL_Init();
    pstDevRes->bDisableLowLatency = pstInitParam->bDisableLowLatency;
    pstDevRes->bInitDev = TRUE;
    DBG_EXIT_OK(7024, "Finish Init Vdec Dev.\n");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_DeInitDev(void)
{
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;

    DBG_ENTER(7032, "Start DeInit Vdec Dev.\n");
    if (!pstDevRes->bInitDev) {
        DBG_WRN(7037, "Device already deinit.\n");
        return MI_ERR_VDEC_NOT_INIT;
    }

    MI_VDEC_IMPL_DeInit();
    pstDevRes->bInitDev = FALSE;
    pstDevRes->bDisableLowLatency = FALSE;
    DBG_EXIT_OK(7046, "Finish DeInit Vdec Dev.\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_ChkChnAttr(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr)
{
    switch (pstChnAttr->eCodecType) {
    case E_MI_VDEC_CODEC_TYPE_H264:
        if (pstChnAttr->u32PicWidth < VDEC_H264_MIN_SIZE || pstChnAttr->u32PicWidth > VDEC_MAX_SIZE) {
            DBG_ERR(977, "VdecChn(%d) h264 width should be [%d, %d], but set is %u\n", VdecChn, VDEC_H264_MIN_SIZE, VDEC_MAX_SIZE, pstChnAttr->u32PicWidth);
            return MI_ERR_VDEC_ILLEGAL_PARAM;
        }
        if (pstChnAttr->u32PicHeight < VDEC_H264_MIN_SIZE || pstChnAttr->u32PicHeight > VDEC_MAX_SIZE) {
            DBG_ERR(983, "VdecChn(%d) h264 height should be [%d, %d], but set is %u\n", VdecChn, VDEC_H264_MIN_SIZE, VDEC_MAX_SIZE, pstChnAttr->u32PicHeight);
            return MI_ERR_VDEC_ILLEGAL_PARAM;
        }
        break;
    case E_MI_VDEC_CODEC_TYPE_H265:
        if (pstChnAttr->u32PicWidth < VDEC_H265_MIN_SIZE || pstChnAttr->u32PicWidth > VDEC_MAX_SIZE) {
            DBG_ERR(992, "VdecChn(%d) h265 width should be [%d, %d], but set is %u\n", VdecChn, VDEC_H265_MIN_SIZE, VDEC_MAX_SIZE, pstChnAttr->u32PicWidth);
            return MI_ERR_VDEC_ILLEGAL_PARAM;
        }
        if (pstChnAttr->u32PicHeight < VDEC_H265_MIN_SIZE || pstChnAttr->u32PicHeight > VDEC_MAX_SIZE) {
            DBG_ERR(998, "VdecChn(%d) h265 height should be [%d, %d], but set is %u\n", VdecChn, VDEC_H265_MIN_SIZE, VDEC_MAX_SIZE, pstChnAttr->u32PicHeight);
            return MI_ERR_VDEC_ILLEGAL_PARAM;
        }
        break;
    default:
        DBG_EXIT_ERR(1004, "UnSupport Codec Type:%d\n", pstChnAttr->eCodecType);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }

    if ((pstChnAttr->u32PicWidth & (VDEC_SIZE_ALIGN - 1)) || (pstChnAttr->u32PicHeight & (VDEC_SIZE_ALIGN - 1))) {
        DBG_ERR(1012, "VdecChn(%d) w/h must align with (%d,%d), but set is (%d,%d).\n", VdecChn, VDEC_SIZE_ALIGN, VDEC_SIZE_ALIGN,
                pstChnAttr->u32PicWidth, pstChnAttr->u32PicHeight);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    if ((MI_U32)pstChnAttr->eDpbBufMode > E_MI_VDEC_DPB_MODE_INPLACE_TWO_BUF) {
        DBG_EXIT_ERR(1018, "VdecChn(%d) input param illegal, eDpbBufMode(%d).\n", VdecChn, pstChnAttr->eDpbBufMode);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    if (pstChnAttr->eDpbBufMode == E_MI_VDEC_DPB_MODE_NORMAL) {
        if (pstChnAttr->stVdecVideoAttr.u32RefFrameNum < 1 || pstChnAttr->stVdecVideoAttr.u32RefFrameNum > VDEC_MAX_REF_FRAME) {
            DBG_EXIT_ERR(1027, "VdecChn(%d) reference frame num should be [%d, %d] if DPB mode is normal.\n", VdecChn, 1, VDEC_MAX_REF_FRAME);
            return MI_ERR_VDEC_ILLEGAL_PARAM;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_ChkOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_VDEC_ChnRes_t *pstChnRes = _stModRes.astChnRes + VdecChn;

    if (pstOutputPortAttr->u16Width < VDEC_SCALE_MIN_SIZE || pstOutputPortAttr->u16Width > VDEC_MAX_SIZE) {
        DBG_ERR(1044, "VdecChn(%d) scale width should be [%d, %d], but set is %u\n", VdecChn, VDEC_SCALE_MIN_SIZE, VDEC_MAX_SIZE,
                pstOutputPortAttr->u16Width);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    if (pstOutputPortAttr->u16Height < VDEC_SCALE_MIN_SIZE || pstOutputPortAttr->u16Height > VDEC_MAX_SIZE) {
        DBG_ERR(1050, "VdecChn(%d) scale height should be [%d, %d], but set is %u\n", VdecChn, VDEC_SCALE_MIN_SIZE, VDEC_MAX_SIZE,
                pstOutputPortAttr->u16Height);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    if (pstOutputPortAttr->u16Width > pstChnRes->stChnAttr.u32PicWidth) {
        DBG_ERR(1058, "Chn(%d) scale width(%d) should not be larger than chnnel max width(%u).\n", VdecChn, pstOutputPortAttr->u16Width,
                pstChnRes->stChnAttr.u32PicWidth);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    if (pstOutputPortAttr->u16Height > pstChnRes->stChnAttr.u32PicHeight) {
        DBG_ERR(1064, "Chn(%d) scale height(%d) should not be larger than chnnel max height(%u).\n", VdecChn, pstOutputPortAttr->u16Height,
                pstChnRes->stChnAttr.u32PicHeight);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }
    if ((pstOutputPortAttr->u16Width & (VDEC_SIZE_ALIGN - 1)) || (pstOutputPortAttr->u16Height & (VDEC_SIZE_ALIGN - 1))) {
        DBG_ERR(1072, "VdecChn(%d) scale w/h must align with (%d,%d), but set is (%d,%d).\n", VdecChn, VDEC_SIZE_ALIGN, VDEC_SIZE_ALIGN,
                pstOutputPortAttr->u16Width, pstOutputPortAttr->u16Height);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_CreateChn(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr, MI_VDEC_ErrHandlePolicy_t *pstErrHandlePolicy)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bMmuMma = FALSE;
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    VDEC_PRINT_WRN(7057, "Create Vdec Chn %d.\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7058, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    if (!pstChnAttr) {
        DBG_ERR(7059, "Invalid param, NULL pointer!\n");
        return MI_ERR_VDEC_NULL_PTR;
    }
    if (MI_SUCCESS != _MI_VDEC_ChkChnAttr(VdecChn, pstChnAttr))
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    if (pstDevRes->u16CreateChnNum > _u32MaxChnNum) {
        DBG_EXIT_ERR(7063, "Max ChnNum limit %d.\n", _u32MaxChnNum);
        return MI_ERR_VDEC_NOT_SUPPORT;
    }
    DBG_INFO(7074, "VdecChn:%d, eCodecType:%d, eVideoMode:%d, eDpbBufMode: %d, u32RefFrameNum:%d, u32BufSize:%d, u32PicWidth:%d, u32PicHeight:%d, u32Priority:%d\n",
             VdecChn, pstChnAttr->eCodecType, pstChnAttr->eVideoMode, pstChnAttr->eDpbBufMode, pstChnAttr->stVdecVideoAttr.u32RefFrameNum,
             pstChnAttr->u32BufSize, pstChnAttr->u32PicWidth, pstChnAttr->u32PicHeight, pstChnAttr->u32Priority);
    if (pstDevRes->bDisableLowLatency) {
        if (pstChnAttr->eDpbBufMode != E_MI_VDEC_DPB_MODE_NORMAL) {
            DBG_ERR(7081, "Chn(%d) eDpbBufMode(%d) must be normal if bDisableLowLatency is true.\n", VdecChn, pstChnAttr->eDpbBufMode);
            return MI_ERR_VDEC_ILLEGAL_PARAM;
        }
    }

    s32Ret = _MI_VDEC_IMPL_InitVpu(pstDevRes);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(7090, "Init vpu failed, ret: %x\n", s32Ret);
        return s32Ret;
    }

    pstChnRes = &_stModRes.astChnRes[VdecChn];
    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bCreate) {
        DBG_ERR(7098, "Chn(%d) Already Create\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_EXIST;
    }

    memset(pstChnRes->astPreErrInfo, 0, sizeof(pstChnRes->astPreErrInfo));
    s32Ret = _MI_VDEC_IMPL_GetFreeInstanceId(pstDevRes, VdecChn, pstChnRes);
    if (s32Ret < 0) {
        DBG_ERR(7109, "Chn %d Not Found Free InstanceId, ret: %x\n", VdecChn, s32Ret);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_FAILED;
    }
    pstChnRes->u32ChnId = VdecChn;
    pstChnRes->u32InstanceId = s32Ret;
    pstChnRes->pstDevRes = pstDevRes;
    memcpy(&pstChnRes->stChnAttr, pstChnAttr, sizeof(MI_VDEC_ChnAttr_t));
    pstChnRes->stErrHandlePolicy.bUseCusPolicy = pstErrHandlePolicy && pstErrHandlePolicy->bUseCusPolicy;
    pstChnRes->stErrHandlePolicy.u8ErrMBPercentThreshold = VDEC_ERR_MB_PERCENT;
    if (pstChnRes->stErrHandlePolicy.bUseCusPolicy)
        pstChnRes->stErrHandlePolicy.u8ErrMBPercentThreshold = min_t(MI_U8, pstErrHandlePolicy->u8ErrMBPercentThreshold, 100);

    memset(&pstChnRes->stVpuChnInfo.stEsRingMemInfo, 0, sizeof(MI_VDEC_MemBufInfo_t));
    pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize = ALIGN(MAX(pstChnAttr->u32BufSize, VDEC_ES_BUF_MIN_SIZE), 4096);
    mi_sys_IsMmuMma(&bMmuMma);
    s32Ret = mi_sys_MMA_Alloc(bMmuMma ? "MMU_MMA" : NULL, "vdec-esBuf", pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize,
                              &pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(7130, "Get Bitstream Buffer Error\n");
        goto CREATE_FAIL;
    }
    pstChnRes->stVpuChnInfo.stEsRingMemInfo.pVirAddr = mi_sys_Vmap(pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr,
                                                                   pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize, FALSE);
    if (!pstChnRes->stVpuChnInfo.stEsRingMemInfo.pVirAddr) {
        DBG_ERR(7141, "Map Bitstream Buffer Error\n");
        mi_sys_MMA_Free(pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr);
        goto CREATE_FAIL;
    }

    _MI_VDEC_IMPL_SetDpbBufModeVal(VdecChn, pstChnAttr->eDpbBufMode, &pstChnRes->stVpuChnInfo.eInPlaceBufMode);
    pstChnRes->bCreate = TRUE;
    pstChnRes->stChnStatus.eErrCode = E_MI_VDEC_ERR_CODE_MAX;
    pstDevRes->u16CreateChnNum++;
    pstChnRes->stNalLostStrategy.eNalLostStrategy = E_MI_VDEC_NALLOST_STRATEGY_CONCEAL;
    if (pstChnRes->stSclInfo.eSCLTaskStatus != TASK_WORKING) {
        pstChnRes->stSclInfo.eSCLTaskStatus = TASK_NONE;
        pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData = NULL;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    VDEC_PRINT_WRN(7159, "Finish Create Vdec Chn %d.\n", VdecChn);
    return MI_SUCCESS;

CREATE_FAIL:
    _MI_VDEC_IMPL_ReleaseInstanceId(pstDevRes, VdecChn, pstChnRes);
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_ERR_VDEC_NOMEM;
}

MI_S32 MI_VDEC_IMPL_DestroyChn(MI_U32 VdecChn)
{
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(7177, "");
    VDEC_PRINT_WRN(7178, "Destroy Vdec Chn %d.\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7181, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    if (pstDevRes->u16CreateChnNum > _u32MaxChnNum) {
        DBG_EXIT_ERR(7182, "Max ChnNum limit %d.\n", _u32MaxChnNum);
        return MI_ERR_VDEC_NOT_SUPPORT;
    }

    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_ERR(7190, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }
    if (pstChnRes->bStart) {
        DBG_ERR(7197, "Chn %d should be stopped before destroy.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_NOT_STOP;
    }

    mi_sys_VFlushInvCache(pstChnRes->stVpuChnInfo.stEsRingMemInfo.pVirAddr, pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize);
    _MI_VDEC_IMPL_UnVmap(&pstChnRes->stVpuChnInfo.stEsRingMemInfo);
    mi_sys_MMA_Free(pstChnRes->stVpuChnInfo.stEsRingMemInfo.phyAddr);
    _MI_VDEC_IMPL_ReleaseInstanceId(pstDevRes, VdecChn, pstChnRes);
    pstChnRes->bCreate = FALSE;
    pstDevRes->u16CreateChnNum--;
    pstChnRes->eDisplayMode = E_MI_VDEC_DISPLAY_MODE_MAX;
    pstChnRes->u32InDropCnt = 0;
    pstChnRes->u32OutDropCnt = 0;
    pstChnRes->stNalLostStrategy.eNalLostStrategy = E_MI_VDEC_NALLOST_STRATEGY_CONCEAL;
    pstChnRes->u64StartTimeout = jiffies;

    memset(&pstChnRes->stChnAttr, 0, sizeof(MI_VDEC_ChnAttr_t));
    memset(&pstChnRes->stChnParam, 0, sizeof(MI_VDEC_ChnParam_t));
    memset(&pstChnRes->stVpuChnInfo, 0, sizeof(VPU_ChnInfo_t));
    memset(&pstChnRes->stOutputPortMode, 0, sizeof(MI_VDEC_OutPortMode_t));
    memset(pstChnRes->astPreErrInfo, 0, sizeof(pstChnRes->astPreErrInfo));
    memset(pstChnRes->astPortRes, 0, sizeof(pstChnRes->astPortRes));
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7232, "");
    VDEC_PRINT_WRN(7233, "Finish destroy Vdec Chn %d.\n", VdecChn);
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_GetChnAttr(MI_U32 VdecChn, MI_VDEC_ChnAttr_t *pstChnAttr, MI_VDEC_ErrHandlePolicy_t *pstErrHandlePolicy)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7242, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    if (!pstChnAttr) {
        DBG_ERR(7243, "Invalid param, NULL pointer!\n");
        return MI_ERR_VDEC_NULL_PTR;
    }
    DBG_INFO(7245, "Get Chn(%d) Attr:%p\n", VdecChn, pstChnAttr);
    pstChnRes = _stModRes.astChnRes + VdecChn;
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7248, "Chn %d not create.\n", VdecChn);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    memcpy(pstChnAttr, &pstChnRes->stChnAttr, sizeof(MI_VDEC_ChnAttr_t));
    if (pstErrHandlePolicy)
        *pstErrHandlePolicy = pstChnRes->stErrHandlePolicy;
    DBG_INFO(7259, "(%d) eCodecType:%d, eVideoMode:%d, u32RefFrameNum:%d, u32BufSize:%d, u32PicWidth:%d, u32PicHeight:%d, u32Priority:%d\n", VdecChn,
             pstChnAttr->eCodecType, pstChnAttr->eVideoMode, pstChnAttr->stVdecVideoAttr.u32RefFrameNum, pstChnAttr->u32BufSize,
             pstChnAttr->u32PicWidth, pstChnAttr->u32PicHeight, pstChnAttr->u32Priority);
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_StartChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    VDEC_PRINT_WRN(7270, "Start Chn(%d)\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7272, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    DBG_ENTER(7274, "");
    _MI_VDEC_RestartCore(pstDevRes);
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7281, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }
    if (pstChnRes->bStart || pstChnRes->bInternalForceClose) {
        DBG_ERR(7288, "Chn(%d) Already Start\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_NOT_STOP;
    }
    if (pstChnRes->s32EnqueuedDecodeOutBufCnt != 0 || pstChnRes->stSclInfo.eSCLTaskStatus == TASK_WORKING) {
        DBG_ERR(7290, "Chn(%d) a picture from before the last stop is still in work\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_BUSY;
    }
    pstChnRes->stSclInfo.eSCLTaskStatus = TASK_NONE;
    pstChnRes->stSclInfo.stDVIPScalingTask.pcallerPrivateData = NULL;

    pstChnRes->stVpuChnInfo.bCustomDisableFlag = pstDevRes->bDisableLowLatency;
    s32Ret = _MI_VDEC_IMPL_StartChn(pstChnRes);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(7297, "Chn(%d) Start Faild\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return s32Ret;
    }

    if (pstDevRes->hMiDev) {
        s32Ret = mi_sys_EnableOutputPort(pstDevRes->hMiDev, VdecChn, 0, 0);
        VDEC_BUG_ON(7308, MI_SUCCESS != s32Ret);
        s32Ret = mi_sys_EnableChannel(pstDevRes->hMiDev, VdecChn);
        VDEC_BUG_ON(7315, MI_SUCCESS != s32Ret);
        pstChnRes->bEnableSys = TRUE;
    }

    pstChnRes->bStart = TRUE;
    pstChnRes->bInternalForceClose = FALSE;
    pstChnRes->lastCheckJiffies = jiffies;
    pstChnRes->lastInitSeqJiffies = jiffies;
    if (pstDevRes->bDisableLowLatency) {
        pstChnRes->u32DisplayedBufCnt = 0;
        CamOsAtomicSet(&pstChnRes->u32FastChnId, CamOsAtomicIncReturn(&_stLastFastChnId));
    }
    pstChnRes->stNalLostStrategy.bLostErrFrm = FALSE;
    pstChnRes->stNalLostStrategy.bLostErrMBs = FALSE;
    pstChnRes->stNalLostStrategy.bLostUntilNextIdr = FALSE;

    VDEC_BUG_ON(7335, pstChnRes->stVpuChnInfo.stHandle->instIndex >= MAX_NUM_INSTANCE);
    VDEC_BUG_ON(7336, pstDevRes->au8Inst2ChnMapping[pstChnRes->stVpuChnInfo.stHandle->instIndex] != MI_VDEC_INST_CHN_MAPPING_MAGIC_NUMBER);
    pstDevRes->au8Inst2ChnMapping[pstChnRes->stVpuChnInfo.stHandle->instIndex] = pstChnRes->u32ChnId;
    VDEC_PRINT_WRN(7340, "Start Chn(%d) mapchn: %d, instIndex: %d.\n", VdecChn,
                   pstDevRes->au8Inst2ChnMapping[pstChnRes->stVpuChnInfo.stHandle->instIndex], pstChnRes->stVpuChnInfo.stHandle->instIndex);

    memset(&_stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo, 0, sizeof(MI_VDEC_Input_Info_t));
    memset(&_stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo, 0, sizeof(MI_VDEC_Output_Info_t));
    memset(_stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt, 0, sizeof(_stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt));
    _stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo.u32Timeout = jiffies;
    _stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo.u32InputTimeout = jiffies;
    memset(&pstChnRes->stChnStatus, 0, sizeof(MI_VDEC_ChnStatus_t));
    pstChnRes->stChnStatus.eErrCode = E_MI_VDEC_ERR_CODE_MAX;
    CAM_OS_INIT_LIST_HEAD(&pstChnRes->stPtsList);
    pstChnRes->u64OldPts = 0;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7356, "");
    VDEC_PRINT_WRN(7357, "Finish Start Chn(%d).\n", VdecChn);
    return MI_SUCCESS;
}

/* wait until mi_sys has no picture of the channel in work, and come back with the channel locked */
static MI_BOOL _MI_VDEC_WaitTasksAndLock(MI_VDEC_ChnRes_t *pstChnRes)
{
    unsigned long end = jiffies + msecs_to_jiffies(VDEC_TASK_TIMEOUT_MS);

    CamOsTsemDown(&pstChnRes->semLock);
    while (pstChnRes->s32EnqueuedDecodeOutBufCnt != 0) {
        if (time_after(jiffies, end)) {
            DBG_ERR(7423, "chn%u dequeue output task timeout\n", pstChnRes->u32ChnId);
            return FALSE;
        }
        CamOsTsemUp(&pstChnRes->semLock);
        msleep(1);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    return TRUE;
}

MI_S32 MI_VDEC_IMPL_StopChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bIdle = FALSE;
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32TempInst = 0;

    VDEC_PRINT_WRN(7370, "Stop Chn(%d)\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7371, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    DBG_ENTER(7373, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    if (!pstChnRes->bStart && !pstChnRes->bInternalForceClose) {
        DBG_ERR(7379, "Chn %d not start.\n", VdecChn);
        return MI_ERR_VDEC_CHN_NOT_START;
    }

    if (pstDevRes->hMiDev) {
        s32Ret = mi_sys_DisableChannel(pstDevRes->hMiDev, VdecChn);
        VDEC_BUG_ON(7386, MI_SUCCESS != s32Ret);
        s32Ret = mi_sys_DisableOutputPort(pstDevRes->hMiDev, VdecChn, 0, 0);
        VDEC_BUG_ON(7389, MI_SUCCESS != s32Ret);
        pstChnRes->bEnableSys = FALSE;
    }

    bIdle = _MI_VDEC_WaitTasksAndLock(pstChnRes);
    if (!pstChnRes->bStart && !pstChnRes->bInternalForceClose) {
        DBG_ERR(7430, "Chn %d not start.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_NOT_START;
    }

    /* whatever fails from here on, the channel ends up stopped and can be destroyed */
    s32Ret = bIdle ? MI_SUCCESS : MI_ERR_VDEC_FAILED;
    if (!pstChnRes->bInternalForceClose) {
        u32TempInst = pstChnRes->stVpuChnInfo.stHandle->instIndex;
        VDEC_BUG_ON(7441, u32TempInst >= MAX_NUM_INSTANCE);
        VDEC_BUG_ON(7442, pstDevRes->au8Inst2ChnMapping[u32TempInst] != pstChnRes->u32ChnId);
        if (!_MI_VDEC_IMPL_CloseDecoder(pstDevRes, pstChnRes)) {
            DBG_ERR(7446, "Chn %d close decoder failed.\n", VdecChn);
            s32Ret = MI_ERR_VDEC_FAILED;
        }
    }
    _MI_VDEC_FreeVlcBuffer(pstChnRes);

    pstChnRes->bStart = FALSE;
    pstChnRes->bInternalForceClose = FALSE;
    pstChnRes->stVpuChnInfo.decParam.skipframeMode = 0;
    pstChnRes->stVpuChnInfo.eDecState = DEC_STATE_CLOSE;
    if (pstDevRes->bDisableLowLatency)
        pstChnRes->u32DisplayedBufCnt = 0;
    pstChnRes->lastCheckJiffies = 0;
    pstChnRes->lastInitSeqJiffies = jiffies;
    pstChnRes->stNalLostStrategy.bLostErrFrm = FALSE;
    pstChnRes->stNalLostStrategy.bLostErrMBs = FALSE;
    pstChnRes->stNalLostStrategy.bLostUntilNextIdr = FALSE;
    memset(&_stVdecDbgInfo.stChnProcInfo[VdecChn].stInputInfo, 0, sizeof(MI_VDEC_Input_Info_t));
    memset(&_stVdecDbgInfo.stChnProcInfo[VdecChn].stOutputInfo, 0, sizeof(MI_VDEC_Output_Info_t));
    memset(_stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt, 0, sizeof(_stVdecDbgInfo.stChnProcInfo[VdecChn].au32TotalCnt));
    memset(&pstChnRes->stChnStatus, 0, sizeof(MI_VDEC_ChnStatus_t));
    pstChnRes->stChnStatus.eErrCode = E_MI_VDEC_ERR_CODE_MAX;
    pstDevRes->u32DecodeTimeoutChnBitmap &= ~(1 << pstChnRes->u32ChnId);
    pstChnRes->u64OldPts = 0;
    _MI_VDEC_IMPL_ClearPtsQueue(pstChnRes);
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7483, "");
    VDEC_PRINT_WRN(7484, "Finish Stop Chn(%d)\n", VdecChn);
    return s32Ret;
}

MI_S32 MI_VDEC_IMPL_GetChnStat(MI_U32 VdecChn, MI_VDEC_ChnStat_t *pstChnStat)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;
    mi_sys_ChnBufInfo_t stChnBufInfo;

    DBG_INFO(7493, "Get Chn(%d) Stat:%p\n", VdecChn, pstChnStat);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7494, "Chn Id(%d) is illegal.\n", VdecChn);
        return E_MI_ERR_INVALID_CHNID;
    }
    DBG_ENTER(7496, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_INFO(7503, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    pstChnStat->bChnStart = pstChnRes->bStart;
    pstChnStat->eCodecType = pstChnRes->stChnAttr.eCodecType;
    if (pstChnStat->bChnStart) {
        pstChnStat->u32LeftStreamBytes = pstChnRes->stChnStatus.u32LeftStreamBytes;
        pstChnStat->u32LeftStreamFrames = _MI_VDEC_IMPL_GetLeftStreamFrames(pstChnRes);
        pstChnStat->u32LeftPics = 0;
        if (mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VdecChn, 0, &stChnBufInfo) == MI_SUCCESS) {
            /* pictures that nobody has taken yet; a bound port's next input has one */
            pstChnStat->u32LeftPics = stChnBufInfo.au16OutputPortBufTotalInUsedNum[0] - stChnBufInfo.au16OutputPortBufUsrLockedNum[0];
            if (pstChnRes->astPortRes[0].bBind && pstChnStat->u32LeftPics)
                pstChnStat->u32LeftPics--;
        }
        pstChnStat->u32DecodeStreamFrames = pstChnRes->stChnStatus.u32DecodeStreamFrames;
        pstChnStat->u32RecvStreamFrames = pstChnRes->stChnStatus.u32RecvStreamFrames;
    } else {
        pstChnStat->u32LeftStreamBytes = 0;
        pstChnStat->u32LeftStreamFrames = 0;
        pstChnStat->u32LeftPics = 0;
        pstChnStat->u32DecodeStreamFrames = 0;
        pstChnStat->u32RecvStreamFrames = 0;
    }
    pstChnStat->eErrCode = pstChnRes->stChnStatus.eErrCode;
    DBG_INFO(7540, "(Exit Ok)Get Chn(%d) Stat, bChnStart:%d, eCodecType:%d, eErrCode:%d, u32DecodeStreamFrames:%d, u32LeftPics:%d, u32LeftStreamBytes:%d, u32LeftStreamFrames:%d, u32RecvStreamFrames:%d\n",
             VdecChn, pstChnStat->bChnStart, pstChnStat->eCodecType, pstChnStat->eErrCode, pstChnStat->u32DecodeStreamFrames,
             pstChnStat->u32LeftPics, pstChnStat->u32LeftStreamBytes, pstChnStat->u32LeftStreamFrames, pstChnStat->u32RecvStreamFrames);
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7543, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_FlushChn(MI_U32 VdecChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_INFO(7552, "Flush Chn(%d)\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7553, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    DBG_ENTER(7555, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7561, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }
    if (!pstChnRes->bStart) {
        DBG_ERR(7568, "Chn %d not start.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_NOT_STARTED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    if (!_MI_VDEC_WaitTasksAndLock(pstChnRes)) {
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_SYS_TIMEOUT;
    }
    if (!pstChnRes->bStart) {
        DBG_ERR(7592, "Chn %d not start.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_NOT_STARTED;
    }

    pstChnRes->stVpuChnInfo.doFlush = TRUE;
    if (!_MI_VDEC_PrepareSkip(pstChnRes))
        s32Ret = MI_ERR_VDEC_SYS_TIMEOUT;
    pstChnRes->u64OldPts = 0;
    _MI_VDEC_IMPL_ClearPtsQueue(pstChnRes);
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7605, "");
    return s32Ret;
}

MI_S32 MI_VDEC_IMPL_ResetChn(MI_U32 VdecChn)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_INFO(7617, "Reset Chn(%d)\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7618, "Chn Id(%d) is illegal.\n", VdecChn);
        return E_MI_ERR_INVALID_CHNID;
    }
    DBG_ENTER(7620, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7627, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }
    if (pstChnRes->bStart || pstChnRes->bInternalForceClose) {
        DBG_ERR(7634, "Chn %d should stop before reset.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_NOT_PERM;
    }
    /* stopping has closed the decoder and emptied the buffers, the next start opens a new one */
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7693, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_SetChnParam(MI_U32 VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    return MI_ERR_VDEC_NOT_SUPPORT;
}

MI_S32 MI_VDEC_IMPL_GetChnParam(MI_U32 VdecChn, MI_VDEC_ChnParam_t *pstChnParam)
{
    return MI_ERR_VDEC_NOT_SUPPORT;
}

MI_S32 MI_VDEC_IMPL_GetUserData(MI_U32 VdecChn, MI_VDEC_UserData_t *pstUserData, MI_S32 s32MilliSec)
{
    return MI_ERR_VDEC_NOT_SUPPORT;
}

MI_S32 MI_VDEC_IMPL_ReleaseUserData(MI_U32 VdecChn, MI_VDEC_UserData_t *pstUserData)
{
    return MI_ERR_VDEC_NOT_SUPPORT;
}

MI_S32 MI_VDEC_IMPL_SetDisplayMode(MI_U32 VdecChn, MI_VDEC_DisplayMode_e eDisplayMode)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_INFO(7729, "Chn(%d) set display mode.\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7730, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    DBG_ENTER(7732, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7738, "Chn %d not exist.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }
    if (eDisplayMode >= E_MI_VDEC_DISPLAY_MODE_MAX) {
        DBG_EXIT_ERR(7745, "Chn %d set displaymode(%d) error.\n", VdecChn, eDisplayMode);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }

    pstChnRes->eDisplayMode = eDisplayMode;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7753, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_GetDisplayMode(MI_U32 VdecChn, MI_VDEC_DisplayMode_e *peDisplayMode)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_INFO(7761, "Chn(%d) get display mode.\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7762, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    DBG_ENTER(7764, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7770, "Chn %d not exist.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    *peDisplayMode = pstChnRes->eDisplayMode;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7778, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_SetOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_INFO(7786, "Chn(%d) Set Output Port Attr.\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7787, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    if (!pstOutputPortAttr) {
        DBG_ERR(7788, "Invalid param, NULL pointer!\n");
        return MI_ERR_VDEC_NULL_PTR;
    }
    if (MI_SUCCESS != _MI_VDEC_ChkOutputPortAttr(VdecChn, pstOutputPortAttr))
        return MI_ERR_VDEC_ILLEGAL_PARAM;

    DBG_ENTER(7791, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7797, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    pstChnRes->stOutputPortMode.bScaleEnable = TRUE;
    pstChnRes->stOutputPortMode.u16Width = pstOutputPortAttr->u16Width;
    pstChnRes->stOutputPortMode.u16Height = pstOutputPortAttr->u16Height;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7807, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_GetOutputPortAttr(MI_U32 VdecChn, MI_VDEC_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_VDEC_ChnRes_t *pstChnRes = NULL;

    DBG_INFO(7815, "Chn(%d) Set Output Port Attr.\n", VdecChn);
    if (VdecChn >= _u32MaxChnNum) {
        DBG_EXIT_ERR(7816, "Chn Id(%d) is illegal.\n", VdecChn);
        return MI_ERR_VDEC_INVALID_CHNID;
    }
    if (!pstOutputPortAttr) {
        DBG_ERR(7817, "Invalid param, NULL pointer!\n");
        return MI_ERR_VDEC_NULL_PTR;
    }
    DBG_ENTER(7819, "");
    pstChnRes = _stModRes.astChnRes + VdecChn;
    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bCreate) {
        DBG_EXIT_ERR(7825, "Chn %d not create.\n", VdecChn);
        CamOsTsemUp(&pstChnRes->semLock);
        return MI_ERR_VDEC_CHN_UNEXIST;
    }

    pstOutputPortAttr->u16Width = pstChnRes->stOutputPortMode.u16Width;
    pstOutputPortAttr->u16Height = pstChnRes->stOutputPortMode.u16Height;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT_OK(7834, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_SetOutputPortLayoutMode(MI_VDEC_OutbufLayoutMode_e eBufTileMode)
{
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;

    DBG_INFO(7842, "Set output port layout mode.\n");
    DBG_ENTER(7844, "");
    if (!pstDevRes->bInit) {
        DBG_WRN(7848, "Dev not Init.\n");
        return MI_ERR_VDEC_NOT_INIT;
    }
    if (eBufTileMode >= E_MI_VDEC_OUTBUF_LAYOUT_MAX) {
        DBG_EXIT_ERR(7854, "Set output port layout mode(%d) error.\n", eBufTileMode);
        return MI_ERR_VDEC_ILLEGAL_PARAM;
    }

    pstDevRes->eBufTileMode = eBufTileMode;
    DBG_EXIT_OK(7859, "");
    return MI_SUCCESS;
}

MI_S32 MI_VDEC_IMPL_GetOutputPortLayoutMode(MI_VDEC_OutbufLayoutMode_e *peBufTileMode)
{
    MI_VDEC_DevRes_t *pstDevRes = _stModRes.astDevRes;

    DBG_INFO(7867, "Get output port layout mode.\n");
    DBG_ENTER(7869, "");
    if (!pstDevRes->bInit) {
        DBG_WRN(7873, "Dev not Init.\n");
        return MI_ERR_VDEC_NOT_INIT;
    }

    *peBufTileMode = pstDevRes->eBufTileMode;
    DBG_EXIT_OK(7879, "");
    return MI_SUCCESS;
}

MI_S32 _MI_VDEC_IMPL_DebugDetileYUV(MI_U8 *pDstBuf, MI_U8 *pSrcYBuf, MI_U8 *pSrcUVBuf, MI_U32 u32Width, MI_U32 u32Height, MI_U32 u32Stride,
                                           MI_VDEC_FrameTileMode_e eMode, MI_U32 u32YSize, MI_U32 u32UvSize)
{
    MI_S32 i = 0;
    MI_U32 cur_x = 0;
    MI_U32 cur_y = 0;
    MI_U32 stride = u32Stride;
    MI_U32 pos = 0;
    MI_U8 *pUvDstBuf = pDstBuf + u32YSize;

    for (i = 0; i < u32YSize; i++) {
        cur_x = i % stride;
        cur_y = div64_u64(i, stride);
        if (cur_x < u32Width && cur_y < u32Height) {
            pos = _MI_VDEC_IMPL_TilePos(cur_x, cur_y, stride);
            pDstBuf[i] = pSrcYBuf[pos];
        }
    }

    for (i = 0; i < u32UvSize; i++) {
        cur_x = i % stride;
        cur_y = div64_u64(i, stride);
        if (cur_x < u32Width && cur_y < (MI_U32)div64_u64(u32Height, 2)) {
            pos = _MI_VDEC_IMPL_TilePos(cur_x, cur_y, stride);
            if (pos < u32UvSize)
                pUvDstBuf[i] = pSrcUVBuf[pos];
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDEC_MapMemToFile(char *szFileName, void *pVir, MI_U32 u32Size)
{
    struct file *fp = NULL;
    mm_segment_t old_fs;
    int readSize = 0;
    ssize_t len;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pVir || !u32Size) {
        DBG_ERR(7970, "phyAddr[%p] size[%u]\n", pVir, u32Size);
        return E_MI_ERR_FAILED;
    }

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    fp = filp_open(szFileName, O_WRONLY | O_CREAT | O_APPEND | O_SYNC, 0644);
    if (IS_ERR(fp)) {
        DBG_ERR(7980, "Open File Faild PTR_ERR_fp=%ld\n", PTR_ERR(fp));
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    if (fp) {
        DBG_INFO(7986, "dump sz:%d\n", u32Size);
        do {
            len = vfs_write(fp, pVir + readSize, u32Size - readSize, &fp->f_pos);
            if (len <= 0) {
                DBG_ERR(7989, "write %s failed, ret:%d\n", szFileName, (int)len);
                filp_close(fp, NULL);
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }
            readSize += len;
        } while (readSize < u32Size);
        s32Ret = filp_close(fp, NULL);
        if (s32Ret)
            DBG_ERR(7995, "filp_close err s32Ret=%d\n", s32Ret);
    }

EXIT:
    set_fs(old_fs);
    return s32Ret;
}

static void _MI_VDEC_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8buf, MI_U32 u32Len)
{
    struct file *fp = NULL;
    mm_segment_t fs;

    fp = filp_open(pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp)) {
        DBG_ERR(8013, "Open File Faild  PTR_ERR_fp=%ld\n", PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, 0, SEEK_SET);
    if (vfs_write(fp, pu8buf, u32Len, &fp->f_pos) != u32Len) {
        DBG_ERR(8023, "vfs_write buffer failed, pu8buf: 0x%p, u32Len: %u.\n", pu8buf, u32Len);
    }
    set_fs(fs);
    filp_close(fp, NULL);
}

void _MI_VDEC_IMPL_DebugDumpMetaFrmBuf(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *pdecOutputInfo, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bEnableTilemode)
{
    static MI_U32 u32GetFrm[MI_VDEC_MAX_CHN_NUM];
    static MI_U8 au8Fileyuv[VDEC_DUMP_NAME_SIZE];
    static MI_U8 au8Filey[VDEC_DUMP_NAME_SIZE];
    static MI_U8 au8Fileuv[VDEC_DUMP_NAME_SIZE];
    mi_vdec_DispFrame_t *pstDispFrm = NULL;
    MI_U32 u32Stride = 0;
    MI_U32 u32Chn = pstChnRes->u32ChnId;
    MI_U32 u32Len;
    MI_U8 *pu8Ybuf = NULL;
    MI_U8 *pu8UVbuf = NULL;
    MI_U32 u32YSize;
    MI_U32 u32UvSize;

    if (!_stVdecDbgInfo.stChnDbgInfo[u32Chn].bDumpFB) {
        DBG_INFO(8082, "Dump frame return\n");
        u32GetFrm[u32Chn] = 0;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDetile = FALSE;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll = FALSE;
        return;
    }
    if (u32GetFrm[u32Chn] > _stVdecDbgInfo.stChnDbgInfo[u32Chn].u32FrmNum - 1) {
        DBG_INFO(8092, "Dump frame return\n");
        u32GetFrm[u32Chn] = 0;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpFB = FALSE;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDetile = FALSE;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll = FALSE;
        return;
    }

    pstDispFrm = pstBufInfo->stMetaData.pVirAddr;
    u32Stride = pstDispFrm->stFrmInfo.u16Stride;
    DBG_WRN(8109, "Chn %d bufY: 0x%08x, bufCb: 0x%08x, bufCr: 0x%08x, [%d, %d], [%d, %d], stride: %u.\n", u32Chn, pdecOutputInfo->dispFrame.bufY,
            pdecOutputInfo->dispFrame.bufCb, pdecOutputInfo->dispFrame.bufCr, pdecOutputInfo->decPicWidth, pdecOutputInfo->decPicHeight,
            pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride);
    memset(au8Fileyuv, 0, sizeof(au8Fileyuv));
    memset(au8Filey, 0, sizeof(au8Filey));
    memset(au8Fileuv, 0, sizeof(au8Fileuv));
    if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H264) {
        snprintf(au8Fileyuv, sizeof(au8Fileyuv), "%s/dump_chn%02d_%s_%d_%d_%d_%d.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn, "h264",
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H265) {
        snprintf(au8Fileyuv, sizeof(au8Fileyuv), "%s/dump_chn%02d_%s_%d_%d_%d_%d.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn, "h265",
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
    } else {
        return;
    }

    if (!pdecOutputInfo->dispFrame.bufY || !pdecOutputInfo->dispFrame.bufCb) {
        DBG_WRN(8144, "chn(%d) yuv address error.\n", u32Chn);
        return;
    }
    if (bEnableTilemode) {
        u32YSize = u32Stride * VPU_ALIGN32(pstDispFrm->stFrmInfo.u16Height);
        u32UvSize = u32Stride * VPU_ALIGN32(VPU_ALIGN32(pstDispFrm->stFrmInfo.u16Height) / 2);
    } else {
        u32YSize = pstDispFrm->stFrmInfo.phyChromaAddr - pstDispFrm->stFrmInfo.phyLumaAddr;
        u32UvSize = u32YSize / 2;
    }
    u32Len = u32YSize + u32UvSize;
    DBG_WRN(8152, "u32YSize: %u, u32UvSize: %u, u32Len: %u", u32YSize, u32UvSize, u32Len);
    pu8Ybuf = mi_sys_Vmap(pstDispFrm->stFrmInfo.phyLumaAddr, ALIGN(u32Len, 4096), FALSE);
    if (!pu8Ybuf) {
        DBG_ERR(8158, "chn(%d) Vmap frame buffer failed.\n", u32Chn);
        return;
    }

    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll) {
        snprintf(au8Filey, sizeof(au8Filey), "%s/dump_chn%02d_%d_%d_%d_%d_luma.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn,
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
        _MI_VDEC_IMPL_DebugWriteFile(au8Filey, pu8Ybuf, u32YSize);
        DBG_WRN(8170, "Chn %d dump luma ............ %s.\n", u32Chn, au8Filey);
    }
    pu8UVbuf = pu8Ybuf + u32YSize;
    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll) {
        snprintf(au8Fileuv, sizeof(au8Fileuv), "%s/dump_chn%02d_%d_%d_%d_%d_chroma.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn,
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
        _MI_VDEC_IMPL_DebugWriteFile(au8Fileuv, pu8UVbuf, u32UvSize);
        DBG_WRN(8186, "Chn %d dump chroma ............ %s.\n", u32Chn, au8Fileuv);
    }
    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDetile) {
        MI_U8 *pu8YUVbuf = vmalloc(u32Len);

        if (pu8YUVbuf) {
            _MI_VDEC_IMPL_DebugDetileYUV(pu8YUVbuf, pu8Ybuf, pu8UVbuf, pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride,
                                         E_MI_VDEC_FRAME_TILE_MODE_128x32, u32YSize, u32UvSize);
            _MI_VDEC_IMPL_DebugWriteFile(au8Fileyuv, pu8YUVbuf, u32Len);
            vfree(pu8YUVbuf);
        } else {
            DBG_ERR(8405, "chn(%d) vmalloc for yuv buffer failed.\n", u32Chn);
        }
    } else {
        _MI_VDEC_IMPL_DebugWriteFile(au8Fileyuv, pu8Ybuf, u32Len);
    }
    mi_sys_UnVmap(pu8Ybuf);
    DBG_WRN(8202, "Chn %d dump yuv ............ %s.\n", u32Chn, au8Fileyuv);
    u32GetFrm[u32Chn]++;
}

void _MI_VDEC_IMPL_DebugDumpFrameBuffer(MI_VDEC_ChnRes_t *pstChnRes, DecOutputInfo *pdecOutputInfo, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bEnableTilemode)
{
    static MI_U32 u32GetFrm[MI_VDEC_MAX_CHN_NUM];
    static MI_U8 au8Fileyuv[VDEC_DUMP_NAME_SIZE];
    static MI_U8 au8Filey[VDEC_DUMP_NAME_SIZE];
    static MI_U8 au8Fileuv[VDEC_DUMP_NAME_SIZE];
    MI_U32 u32Stride = 0;
    MI_U32 u32Chn = pstChnRes->u32ChnId;
    MI_U32 u32Len;
    MI_U8 *pu8Ybuf = NULL;
    MI_U8 *pu8UVbuf = NULL;
    MI_U32 u32YSize;
    MI_U32 u32UvSize;

    if (!_stVdecDbgInfo.stChnDbgInfo[u32Chn].bDumpFB) {
        DBG_INFO(8222, "Dump frame return\n");
        u32GetFrm[u32Chn] = 0;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDetile = FALSE;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll = FALSE;
        return;
    }
    if (u32GetFrm[u32Chn] > _stVdecDbgInfo.stChnDbgInfo[u32Chn].u32FrmNum - 1) {
        DBG_INFO(8232, "Dump frame return\n");
        u32GetFrm[u32Chn] = 0;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpFB = FALSE;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDetile = FALSE;
        _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll = FALSE;
        return;
    }

    u32Stride = pstBufInfo->stFrameData.u32Stride[0];
    DBG_WRN(8249, "Chn %d bufY: 0x%08x, bufCb: 0x%08x, bufCr: 0x%08x, [%d, %d], [%d, %d], stride: %u.\n", u32Chn, pdecOutputInfo->dispFrame.bufY,
            pdecOutputInfo->dispFrame.bufCb, pdecOutputInfo->dispFrame.bufCr, pdecOutputInfo->decPicWidth, pdecOutputInfo->decPicHeight,
            pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride);
    memset(au8Fileyuv, 0, sizeof(au8Fileyuv));
    memset(au8Filey, 0, sizeof(au8Filey));
    memset(au8Fileuv, 0, sizeof(au8Fileuv));
    if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H264) {
        snprintf(au8Fileyuv, sizeof(au8Fileyuv), "%s/dump_chn%02d_%s_%d_%d_%d_%d.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn, "h264",
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H265) {
        snprintf(au8Fileyuv, sizeof(au8Fileyuv), "%s/dump_chn%02d_%s_%d_%d_%d_%d.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn, "h265",
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
    } else {
        return;
    }

    if (!pdecOutputInfo->dispFrame.bufY || !pdecOutputInfo->dispFrame.bufCb) {
        DBG_WRN(8284, "chn(%d) yuv address error.\n", u32Chn);
        return;
    }
    pu8Ybuf = mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], ALIGN(pstBufInfo->stFrameData.u32BufSize, 4096), FALSE);
    if (!pu8Ybuf) {
        DBG_ERR(8292, "chn(%d) Vmap frame buffer failed.\n", u32Chn);
        return;
    }

    u32YSize = pstBufInfo->stFrameData.phyAddr[1] - pstBufInfo->stFrameData.phyAddr[0];
    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll) {
        snprintf(au8Filey, sizeof(au8Filey), "%s/dump_chn%02d_%d_%d_%d_%d_luma.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn,
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
        _MI_VDEC_IMPL_DebugWriteFile(au8Filey, pu8Ybuf, u32YSize);
        DBG_WRN(8305, "Chn %d dump luma ............ %s.\n", u32Chn, au8Filey);
    }
    if (bEnableTilemode)
        u32UvSize = pstBufInfo->stFrameData.phyAddr[0] + pstBufInfo->stFrameData.u32BufSize - pstBufInfo->stFrameData.phyAddr[1];
    else
        u32UvSize = u32YSize / 2;
    pu8UVbuf = pu8Ybuf + u32YSize;
    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDumpAll) {
        snprintf(au8Fileuv, sizeof(au8Fileuv), "%s/dump_chn%02d_%d_%d_%d_%d_chroma.yuv",
                 _stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].au8DumpPath, u32Chn,
                pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride, u32GetFrm[u32Chn]);
        _MI_VDEC_IMPL_DebugWriteFile(au8Fileuv, pu8UVbuf, u32UvSize);
        DBG_WRN(8324, "Chn %d dump chroma ............ %s.\n", u32Chn, au8Fileuv);
    }
    u32Len = pstBufInfo->stFrameData.u32BufSize;
    if (_stVdecDbgInfo.stChnDbgInfo[pstChnRes->u32ChnId].bDetile) {
        MI_U8 *pu8YUVbuf = vmalloc(u32Len);

        if (pu8YUVbuf) {
            _MI_VDEC_IMPL_DebugDetileYUV(pu8YUVbuf, pu8Ybuf, pu8UVbuf, pdecOutputInfo->dispPicWidth, pdecOutputInfo->dispPicHeight, u32Stride,
                                         E_MI_VDEC_FRAME_TILE_MODE_128x32, u32YSize, u32UvSize);
            _MI_VDEC_IMPL_DebugWriteFile(au8Fileyuv, pu8YUVbuf, u32Len);
            vfree(pu8YUVbuf);
        } else {
            DBG_ERR(8346, "chn(%d) vmalloc for yuv buffer failed.\n", u32Chn);
        }
    } else {
        _MI_VDEC_IMPL_DebugWriteFile(au8Fileyuv, pu8Ybuf, u32Len);
    }
    mi_sys_UnVmap(pu8Ybuf);
    DBG_WRN(8357, "Chn %d dump yuv ............ %s.\n", u32Chn, au8Fileyuv);
    u32GetFrm[u32Chn]++;
}

void _MI_VDEC_IMPL_DebugDumpAppPushEs(MI_U32 u32Chn, MI_U8 *pu8EsData, MI_U32 u32Len, MI_VDEC_ChnRes_t *pstChnRes)
{
    char name[VDEC_DUMP_NAME_SIZE] = {0};
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pu8EsData) {
        DBG_ERR(8370, "Chn(%d) stream buffer is Null.\n", u32Chn);
        return;
    }

    if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H264) {
        snprintf(name, sizeof(name), "%s/chn_%d_%s_dump_vdec.es", _stVdecDbgInfo.stChnDbgInfo[u32Chn].au8DumpPath, u32Chn, "h264");
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H265) {
        snprintf(name, sizeof(name), "%s/chn_%d_%s_dump_vdec.es", _stVdecDbgInfo.stChnDbgInfo[u32Chn].au8DumpPath, u32Chn, "h265");
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_JPEG) {
        snprintf(name, sizeof(name), "%s/chn_%d_%s_dump_vdec.es", _stVdecDbgInfo.stChnDbgInfo[u32Chn].au8DumpPath, u32Chn, "jpeg");
    } else {
        DBG_ERR(8388, "Error Code Type\n");
        return;
    }

    s32Ret = _MI_VDEC_MapMemToFile(name, pu8EsData, u32Len);
    if (s32Ret != MI_SUCCESS) {
        DBG_ERR(8395, "_MI_VDEC_MapMemToFile err s32Ret=%d\n", s32Ret);
        _stVdecDbgInfo.stChnDbgInfo[u32Chn].bDumpBS = FALSE;
    }
}

void _MI_VDEC_IMPL_DebugDumpBitStreamBuffer(MI_U32 u32Chn, MI_VDEC_ChnRes_t *pstChnRes)
{
    char name[VDEC_DUMP_NAME_SIZE] = {0};
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstChnRes->bStart) {
        DBG_ERR(8407, "Chn(%d) not start.\n", u32Chn);
        return;
    }
    if (!pstChnRes->stVpuChnInfo.stEsRingMemInfo.pVirAddr) {
        DBG_ERR(8413, "Chn(%d) es ring buffer is Null.\n", u32Chn);
        return;
    }

    if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H264) {
        snprintf(name, sizeof(name), "%s/chn_%d_dump_vdec_bitstream_buf.h264", _stVdecDbgInfo.stChnDbgInfo[u32Chn].au8DumpPath, u32Chn);
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_H265) {
        snprintf(name, sizeof(name), "%s/chn_%d_dump_vdec_bitstream_buf.h265", _stVdecDbgInfo.stChnDbgInfo[u32Chn].au8DumpPath, u32Chn);
    } else if (pstChnRes->stChnAttr.eCodecType == E_MI_VDEC_CODEC_TYPE_JPEG) {
        snprintf(name, sizeof(name), "%s/chn_%d_dump_vdec_bitstream_buf.jpeg", _stVdecDbgInfo.stChnDbgInfo[u32Chn].au8DumpPath, u32Chn);
    } else {
        DBG_ERR(8431, "Error codec type.\n");
        return;
    }

    s32Ret = _MI_VDEC_MapMemToFile(name, pstChnRes->stVpuChnInfo.stEsRingMemInfo.pVirAddr, pstChnRes->stVpuChnInfo.stEsRingMemInfo.u32BufSize);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(8438, "_MI_VDEC_MapMemToFile err s32Ret=%d\n", s32Ret);
}
