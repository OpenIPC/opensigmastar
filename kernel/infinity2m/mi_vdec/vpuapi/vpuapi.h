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

#ifndef VPUAPI_H_INCLUDED
#define VPUAPI_H_INCLUDED

#include "vpuconfig.h"
#include "vputypes.h"
#include "../vdi/vdi.h"
#include "../vdi/vdi_osal.h"
#include "vpuerror.h"

#define PRODUCT_ID_W_SERIES(x)      ((x) == PRODUCT_ID_512 || (x) == PRODUCT_ID_520 || (x) == PRODUCT_ID_515 || (x) == PRODUCT_ID_525 || (x) == PRODUCT_ID_521 || (x) == PRODUCT_ID_511)
#define PRODUCT_ID_NOT_W_SERIES(x)  !PRODUCT_ID_W_SERIES(x)

#define MAX_GDI_IDX                             31
#define MAX_REG_FRAME                           MAX_GDI_IDX*2 // 2 for WTL
#define WAVE5_ENC_FBC50_LUMA_TABLE_SIZE(_w, _h)     (VPU_ALIGN2048(VPU_ALIGN32(_w))*VPU_ALIGN4(_h)/64)
#define WAVE5_ENC_FBC50_CHROMA_TABLE_SIZE(_w, _h)   (VPU_ALIGN2048(VPU_ALIGN32(_w)/2)*VPU_ALIGN4(_h)/128)
#define WAVE5_ENC_FBC50_LOSSLESS_LUMA_10BIT_FRAME_SIZE(_w, _h)    ((VPU_ALIGN32(_w)+127)/128*VPU_ALIGN4(_h)*160)
#define WAVE5_ENC_FBC50_LOSSLESS_LUMA_8BIT_FRAME_SIZE(_w, _h)     ((VPU_ALIGN32(_w)+127)/128*VPU_ALIGN4(_h)*128)
#define WAVE5_ENC_FBC50_LOSSLESS_CHROMA_10BIT_FRAME_SIZE(_w, _h)  ((VPU_ALIGN32(_w)/2+127)/128*VPU_ALIGN4(_h)/2*160)
#define WAVE5_ENC_FBC50_LOSSLESS_CHROMA_8BIT_FRAME_SIZE(_w, _h)   ((VPU_ALIGN32(_w)/2+127)/128*VPU_ALIGN4(_h)/2*128)
#define WAVE5_ENC_FBC50_LOSSY_LUMA_FRAME_SIZE(_w, _h, _tx)        ((VPU_ALIGN32(_w)+127)/128*VPU_ALIGN4(_h)*VPU_ALIGN32(_tx))
#define WAVE5_ENC_FBC50_LOSSY_CHROMA_FRAME_SIZE(_w, _h, _tx)      ((VPU_ALIGN32(_w)/2+127)/128*VPU_ALIGN4(_h)/2*VPU_ALIGN32(_tx))
#define WAVE5_ENC_FBC50_422_CHROMA_TABLE_SIZE(_w, _h)   (VPU_ALIGN2048(VPU_ALIGN32(_w)/2)*VPU_ALIGN4(_h)/128*2)
#define WAVE5_ENC_FBC50_LOSSLESS_422_CHROMA_10BIT_FRAME_SIZE(_w, _h)  ((VPU_ALIGN32(_w)/2+127)/128*VPU_ALIGN4(_h)*160)
#define WAVE5_ENC_FBC50_LOSSLESS_422_CHROMA_8BIT_FRAME_SIZE(_w, _h)   ((VPU_ALIGN32(_w)/2+127)/128*VPU_ALIGN4(_h)*128)
#define WAVE5_ENC_FBC50_LOSSY_422_CHROMA_FRAME_SIZE(_w, _h, _tx)      ((VPU_ALIGN32(_w)/2+127)/128*VPU_ALIGN4(_h)*VPU_ALIGN32(_tx))
#define WAVE5_DEC_HEVC_MVCOL_BUF_SIZE(_w, _h)       (((_w+63)/64)*((_h+63)/64)*256+ 64)
#define WAVE5_DEC_AVC_MVCOL_BUF_SIZE(_w, _h)        ((((VPU_ALIGN256(_w)/16)*(VPU_ALIGN16(_h)/16)) + 16)*80)
#define WAVE5_DEC_VP9_MVCOL_BUF_SIZE(_w, _h)        (((VPU_ALIGN64(_w)*VPU_ALIGN64(_h))>>2))
#define WAVE5_DEC_AVS2_MVCOL_BUF_SIZE(_w, _h)       (((VPU_ALIGN64(_w)*VPU_ALIGN64(_h))>>5))    // 1 CTU16 = 8bytes, VPU_ALIGN64(w)/16*VPU_ALIGN64(h)/16 * 8 = VPU_ALIGN64(w)*VPU_ALIGN64(h)/32
#define WAVE5_DEC_AV1_MVCOL_BUF_SIZE(_w, _h)        (((VPU_ALIGN64(_w)/64)*256 + (VPU_ALIGN256(_w)/64)*128)*(VPU_ALIGN64(_h)/64) + ((VPU_ALIGN64(_w)/64)*(VPU_ALIGN64(_h)/64)*96) + 41984 + 8192 + 4864)
#define WAVE5_DEC_SVAC_MVCOL_BUF_SIZE(_w, _h)       (((VPU_ALIGN128(_w)*VPU_ALIGN128(_h))>>2))
#define WAVE5_FBC_LUMA_TABLE_SIZE(_w, _h)           (VPU_ALIGN16(_h)*VPU_ALIGN256(_w)/32)
#define WAVE5_FBC_CHROMA_TABLE_SIZE(_w, _h)         (VPU_ALIGN16(_h)*VPU_ALIGN256(_w/2)/32)
#define WAVE5_ENC_AVC_MVCOL_BUF_SIZE(_w, _h)        (VPU_ALIGN64(_w)*VPU_ALIGN64(_h)/32)
#define WAVE5_ENC_HEVC_MVCOL_BUF_SIZE(_w, _h)       (VPU_ALIGN64(_w)/64*VPU_ALIGN64(_h)/64*128)
#define WAVE5_ENC_SVAC_MVCOL_0_BUF_SIZE(_w, _h)     (VPU_ALIGN64(_w)/64*VPU_ALIGN64(_h)/64*128)   // same as hevc enc.
#define WAVE5_ENC_SVAC_MVCOL_1_BUF_SIZE(_w, _h)     (VPU_ALIGN64(_w)/64*VPU_ALIGN64(_h)/64*512)   // 2nd col-mv buffer (fixed size)
#define MAX_FRAMEBUFFER_COUNT               31  /* The 32nd framebuffer is reserved for WTL */
#define HEVC_PROFILE_MAIN                   1
#define HEVC_PROFILE_MAIN10                 2
#define HEVC_PROFILE_STILLPICTURE           3
#define HEVC_PROFILE_MAIN10_STILLPICTURE    2
#define VP9_PROFILE_0                       0
#define VP9_PROFILE_1                       1
#define VP9_PROFILE_2                       2
#define VP9_PROFILE_3                       3
#define AVS2_PROFILE_MAIN_PICTURE           0x12
#define AVS2_PROFILE_MAIN                   0x20
#define AVS2_PROFILE_MAIN10                 0x22
#define HEVC_TIER_MAIN                      0
#define HEVC_TIER_HIGH                      1
#define HEVC_LEVEL(_Major, _Minor)          (_Major*10+_Minor)
#define H264_PROFILE_BP                     66
#define H264_PROFILE_MP                     77
#define H264_PROFILE_EXTENDED               88
#define H264_PROFILE_HP                     100
#define H264_PROFILE_HIGH10                 110
#define H264_PROFILE_HIGH10_INTRA           120
#define H264_PROFILE_HIGH422                122
#define H264_PROFILE_HIGH444                244
#define H264_PROFILE_CAVLC_444_INTRA        44
#define SVAC_PROFILE_BASE                   0x11
#define SVAC_PROFILE_ADVANCE                0x33
#define VPU_CEIL(_data, _align)     (((_data)+(_align-1))&~(_align-1))
#define VPU_ALIGN4(_x)              (((_x)+0x03)&~0x03)
#define VPU_ALIGN8(_x)              (((_x)+0x07)&~0x07)
#define VPU_ALIGN16(_x)             (((_x)+0x0f)&~0x0f)
#define VPU_ALIGN32(_x)             (((_x)+0x1f)&~0x1f)
#define VPU_ALIGN64(_x)             (((_x)+0x3f)&~0x3f)
#define VPU_ALIGN128(_x)            (((_x)+0x7f)&~0x7f)
#define VPU_ALIGN256(_x)            (((_x)+0xff)&~0xff)
#define VPU_ALIGN512(_x)            (((_x)+0x1ff)&~0x1ff)
#define VPU_ALIGN2048(_x)           (((_x)+0x7ff)&~0x7ff)
#define VPU_ALIGN4096(_x)           (((_x)+0xfff)&~0xfff)
#define VPU_ALIGN16384(_x)          (((_x)+0x3fff)&~0x3fff)
#define INTERRUPT_TIMEOUT_VALUE     (-1)
#define SEQ_CHANGE_ENABLE_PROFILE   (1<<5)
#define SEQ_CHANGE_ENABLE_SIZE      (1<<16)
#define SEQ_CHANGE_ENABLE_BITDEPTH  (1<<18)
#define SEQ_CHANGE_ENABLE_DPB_COUNT (1<<19)
#define SEQ_CHANGE_INTER_RES_CHANGE (1<<17)         /* VP9 */
#define SEQ_CHANGE_ENABLE_ALL_VP9      (SEQ_CHANGE_ENABLE_PROFILE    | \
                                        SEQ_CHANGE_ENABLE_SIZE       | \
                                        SEQ_CHANGE_INTER_RES_CHANGE | \
                                        SEQ_CHANGE_ENABLE_BITDEPTH   | \
                                        SEQ_CHANGE_ENABLE_DPB_COUNT)
#define SEQ_CHANGE_ENABLE_ALL_HEVC     (SEQ_CHANGE_ENABLE_PROFILE    | \
                                        SEQ_CHANGE_ENABLE_SIZE       | \
                                        SEQ_CHANGE_ENABLE_BITDEPTH   | \
                                        SEQ_CHANGE_ENABLE_DPB_COUNT)
#define SEQ_CHANGE_ENABLE_ALL_AVS2     (SEQ_CHANGE_ENABLE_PROFILE    | \
                                        SEQ_CHANGE_ENABLE_SIZE       | \
                                        SEQ_CHANGE_ENABLE_BITDEPTH   | \
                                        SEQ_CHANGE_ENABLE_DPB_COUNT)
#define SEQ_CHANGE_ENABLE_ALL_SVAC     (SEQ_CHANGE_ENABLE_PROFILE    | \
                                        SEQ_CHANGE_ENABLE_SIZE       | \
                                        SEQ_CHANGE_ENABLE_BITDEPTH   | \
                                        SEQ_CHANGE_ENABLE_DPB_COUNT)
#define SEQ_CHANGE_ENABLE_ALL_AVC      (SEQ_CHANGE_ENABLE_SIZE       | \
                                        SEQ_CHANGE_ENABLE_BITDEPTH   | \
                                        SEQ_CHANGE_ENABLE_DPB_COUNT)
#define DISPLAY_IDX_FLAG_SEQ_END     -1
#define DISPLAY_IDX_FLAG_NO_FB       -3
#define DECODED_IDX_FLAG_NO_FB       -1
#define DECODED_IDX_FLAG_SKIP        -2
#define DECODED_IDX_FLAG_UNSUPPORT   -4     // avc decoder in WAVE5
#define VPU_HANDLE_INSTANCE_NO(_handle)         (_handle->instIndex)
#define VPU_HANDLE_CORE_INDEX(_handle)          (((CodecInst*)_handle)->coreIdx)
#define VPU_HANDLE_PRODUCT_ID(_handle)          (((CodecInst*)_handle)->productId)
#define VPU_CONVERT_WTL_INDEX(_handle, _index)  ((((CodecInst*)_handle)->CodecInfo->decInfo).numFbsForDecoding+_index)
#define VPU_HANDLE_TO_DECINFO(_handle)          (&(((CodecInst*)_handle)->CodecInfo->decInfo))
#define VPU_HANDLE_TO_ENCINFO(_handle)          (&(((CodecInst*)_handle)->CodecInfo->encInfo))
/* options of INIT_SEQ and DEC_PIC */
enum {
    INIT_SEQ_NORMAL     = 0x01,
    INIT_SEQ_W_THUMBNAIL = 0x11,
};

enum {
    DEC_PIC_NORMAL      = 0x00,
    DEC_PIC_W_THUMBNAIL = 0x10,
    SKIP_NON_IRAP       = 0x11,
    SKIP_NON_RECOVERY   = 0x12,
    SKIP_NON_REF_PIC    = 0x13,
    SKIP_TEMPORAL_LAYER = 0x14,
    SKIP_SVAC_BL        = 0x20,
    SKIP_SVAC_EL        = 0x40,
};

#define WAVE_SKIPMODE_WAVE_NONE 0
#define WAVE_SKIPMODE_NON_IRAP  1
#define WAVE_SKIPMODE_NON_REF   2
#define SEL_SVAC_ALL_LAYER      0
#define SEL_SVAC_BL             1
#define SEL_SVAC_EL             2
#define MAX_NUM_TEMPORAL_LAYER          7
#define MAX_GOP_NUM                     8

typedef enum {
    CBCR_ORDER_NORMAL,
    CBCR_ORDER_REVERSED
} CbCrOrder;

typedef enum {
    INT_BIT_INIT = 0,
    INT_BIT_SEQ_INIT = 1,
    INT_BIT_SEQ_END = 2,
    INT_BIT_PIC_RUN = 3,
    INT_BIT_FRAMEBUF_SET = 4,
    INT_BIT_ENC_HEADER = 5,
    INT_BIT_DEC_PARA_SET = 7,
    INT_BIT_DEC_BUF_FLUSH = 8,
    INT_BIT_USERDATA = 9,
    INT_BIT_DEC_FIELD = 10,
    INT_BIT_DEC_MB_ROWS = 13,
    INT_BIT_BIT_BUF_EMPTY = 14,
    INT_BIT_BIT_BUF_FULL = 15
} InterruptBit;

typedef enum {
    INT_WAVE5_INIT_VPU = 0,
    INT_WAVE5_WAKEUP_VPU = 1,
    INT_WAVE5_SLEEP_VPU = 2,
    INT_WAVE5_CREATE_INSTANCE = 3,
    INT_WAVE5_FLUSH_INSTANCE = 4,
    INT_WAVE5_DESTORY_INSTANCE = 5,
    INT_WAVE5_INIT_SEQ = 6,
    INT_WAVE5_SET_FRAMEBUF = 7,
    INT_WAVE5_DEC_PIC = 8,
    INT_WAVE5_ENC_PIC = 8,
    INT_WAVE5_ENC_SET_PARAM = 9,
    INT_WAVE5_INSUFFICIENT_VLC_BUFFER = 11,
    INT_WAVE5_ENC_LOW_LATENCY = 13,
    INT_WAVE5_DEC_QUERY = 14,
    INT_WAVE5_BSBUF_EMPTY = 15,
    INT_WAVE5_BSBUF_FULL = 15,
} Wave5InterruptBit;

typedef enum {
    PIC_TYPE_I = 0,
    PIC_TYPE_KEY = 0,
    PIC_TYPE_P = 1,
    PIC_TYPE_INTER = 1,
    PIC_TYPE_B = 2,
    PIC_TYPE_REPEAT = 2,
    PIC_TYPE_AV1_INTRA = 2,
    PIC_TYPE_VC1_BI = 2,
    PIC_TYPE_VC1_B = 3,
    PIC_TYPE_D = 3,
    PIC_TYPE_S = 3,
    PIC_TYPE_AVS2_F = 3,
    PIC_TYPE_AV1_SWITCH = 3,
    PIC_TYPE_VC1_P_SKIP = 4,
    PIC_TYPE_MP4_P_SKIP_NOT_CODED = 4,
    PIC_TYPE_AVS2_S = 4,
    PIC_TYPE_IDR = 5,
    PIC_TYPE_AVS2_G = 5,
    PIC_TYPE_AVS2_GB = 6,
    PIC_TYPE_MAX
} PicType;

typedef enum {
    PAIRED_FIELD = 0,
    TOP_FIELD_MISSING = 1,
    BOT_FIELD_MISSING = 2,
} AvcNpfFieldInfo;

typedef enum {
    FF_NONE = 0,
    FF_FRAME = 1,
    FF_FIELD = 2,
} FrameFlag;

typedef enum
{
    STD_AVC = 0,
    STD_VC1 = 1,
    STD_MPEG2 = 2,
    STD_MPEG4 = 3,
    STD_H263 = 4,
    STD_DIV3 = 5,
    STD_RV = 6,
    STD_AVS = 7,
    STD_THO = 9,
    STD_VP3 = 10,
    STD_VP8 = 11,
    STD_HEVC = 12,
    STD_VP9 = 13,
    STD_AVS2 = 14,
    STD_SVAC = 15,
    STD_MAX = 16,
} CodStd;

typedef enum
{
    RETCODE_SUCCESS = 0,
    RETCODE_FAILURE = 1,
    RETCODE_INVALID_HANDLE = 2,
    RETCODE_INVALID_PARAM = 3,
    RETCODE_INVALID_COMMAND = 4,
    RETCODE_ROTATOR_OUTPUT_NOT_SET = 5,
    RETCODE_ROTATOR_STRIDE_NOT_SET = 6,
    RETCODE_FRAME_NOT_COMPLETE = 7,
    RETCODE_INVALID_FRAME_BUFFER = 8,
    RETCODE_INSUFFICIENT_FRAME_BUFFERS = 9,
    RETCODE_INVALID_STRIDE = 10,
    RETCODE_WRONG_CALL_SEQUENCE = 11,
    RETCODE_CALLED_BEFORE = 12,
    RETCODE_NOT_INITIALIZED = 13,
    RETCODE_USERDATA_BUF_NOT_SET = 14,
    RETCODE_MEMORY_ACCESS_VIOLATION = 15,
    RETCODE_VPU_RESPONSE_TIMEOUT = 16,
    RETCODE_INSUFFICIENT_RESOURCE = 17,
    RETCODE_NOT_FOUND_BITCODE_PATH = 18,
    RETCODE_NOT_SUPPORTED_FEATURE = 19,
    RETCODE_NOT_FOUND_VPU_DEVICE = 20,
    RETCODE_CP0_EXCEPTION = 21,
    RETCODE_STREAM_BUF_FULL = 22,
    RETCODE_ACCESS_VIOLATION_HW = 23,
    RETCODE_QUERY_FAILURE = 24,
    RETCODE_QUEUEING_FAILURE = 25,
    RETCODE_VPU_STILL_RUNNING = 26,
    RETCODE_REPORT_NOT_READY = 27,
    RETCODE_VLC_BUF_FULL = 28,
} RetCode;

typedef enum
{
    ENABLE_ROTATION = 0,
    DISABLE_ROTATION = 1,
    ENABLE_MIRRORING = 2,
    DISABLE_MIRRORING = 3,
    SET_MIRROR_DIRECTION = 4,
    SET_ROTATION_ANGLE = 5,
    SET_ROTATOR_OUTPUT = 6,
    SET_ROTATOR_STRIDE = 7,
    DEC_GET_SEQ_INFO = 8,
    DEC_SET_SPS_RBSP = 9,
    DEC_SET_PPS_RBSP = 10,
    DEC_SET_SEQ_CHANGE_MASK = 11,
    ENABLE_DERING = 12,
    DISABLE_DERING = 13,
    SET_SEC_AXI = 14,
    SET_DRAM_CONFIG = 15,
    GET_DRAM_CONFIG = 16,
    ENABLE_REP_USERDATA = 17,
    DISABLE_REP_USERDATA = 18,
    SET_ADDR_REP_USERDATA = 19,
    SET_VIRT_ADDR_REP_USERDATA = 20,
    SET_SIZE_REP_USERDATA = 21,
    SET_USERDATA_REPORT_MODE = 22,
    SET_CACHE_CONFIG = 23,
    GET_TILEDMAP_CONFIG = 24,
    SET_LOW_DELAY_CONFIG = 25,
    GET_LOW_DELAY_OUTPUT = 26,
    DEC_SET_FRAME_DELAY = 27,
    DEC_SET_WTL_FRAME_FORMAT = 28,
    DEC_GET_FIELD_PIC_TYPE = 29,
    DEC_GET_DISPLAY_OUTPUT_INFO = 30,
    DEC_ENABLE_REORDER = 31,
    DEC_DISABLE_REORDER = 32,
    DEC_SET_AVC_ERROR_CONCEAL_MODE = 33,
    DEC_FREE_FRAME_BUFFER = 34,
    DEC_GET_FRAMEBUF_INFO = 35,
    DEC_RESET_FRAMEBUF_INFO = 36,
    ENABLE_DEC_THUMBNAIL_MODE = 37,
    DEC_SET_DISPLAY_FLAG = 38,
    DEC_GET_SCALER_INFO = 39,
    DEC_SET_SCALER_INFO = 40,
    DEC_SET_TARGET_TEMPORAL_ID = 41,
    DEC_SET_BWB_CUR_FRAME_IDX = 42,
    DEC_SET_FBC_CUR_FRAME_IDX = 43,
    DEC_SET_INTER_RES_INFO_ON = 44,
    DEC_SET_INTER_RES_INFO_OFF = 45,
    DEC_FREE_FBC_TABLE_BUFFER = 46,
    DEC_FREE_MV_BUFFER = 47,
    DEC_ALLOC_FBC_Y_TABLE_BUFFER = 48,
    DEC_ALLOC_FBC_C_TABLE_BUFFER = 49,
    DEC_ALLOC_MV_BUFFER = 50,
    DEC_GET_VLC_INFO = 51,
    DEC_UPDATE_VLC_INFO = 52,
    ENABLE_LOGGING = 53,
    DISABLE_LOGGING = 54,
    DEC_GET_QUEUE_STATUS = 55,
    ENC_GET_QUEUE_STATUS = 56,
    GET_BANDWIDTH_REPORT = 57,
    ENC_WRPTR_SEL = 58,
    CMD_END = 59,
} CodecCommand;

typedef enum
{
    MIRDIR_NONE = 0,
    MIRDIR_VER = 1,
    MIRDIR_HOR = 2,
    MIRDIR_HOR_VER = 3,
} MirrorDirection;

typedef enum
{
    FORMAT_ERR = -1,
    FORMAT_420 = 0,
    FORMAT_422 = 1,
    FORMAT_224 = 2,
    FORMAT_444 = 3,
    FORMAT_400 = 4,
    FORMAT_420_P10_16BIT_MSB = 5,
    FORMAT_420_P10_16BIT_LSB = 6,
    FORMAT_420_P10_32BIT_MSB = 7,
    FORMAT_420_P10_32BIT_LSB = 8,
    FORMAT_422_P10_16BIT_MSB = 9,
    FORMAT_422_P10_16BIT_LSB = 10,
    FORMAT_422_P10_32BIT_MSB = 11,
    FORMAT_422_P10_32BIT_LSB = 12,
    FORMAT_YUYV = 13,
    FORMAT_YUYV_P10_16BIT_MSB = 14,
    FORMAT_YUYV_P10_16BIT_LSB = 15,
    FORMAT_YUYV_P10_32BIT_MSB = 16,
    FORMAT_YUYV_P10_32BIT_LSB = 17,
    FORMAT_YVYU = 18,
    FORMAT_YVYU_P10_16BIT_MSB = 19,
    FORMAT_YVYU_P10_16BIT_LSB = 20,
    FORMAT_YVYU_P10_32BIT_MSB = 21,
    FORMAT_YVYU_P10_32BIT_LSB = 22,
    FORMAT_UYVY = 23,
    FORMAT_UYVY_P10_16BIT_MSB = 24,
    FORMAT_UYVY_P10_16BIT_LSB = 25,
    FORMAT_UYVY_P10_32BIT_MSB = 26,
    FORMAT_UYVY_P10_32BIT_LSB = 27,
    FORMAT_VYUY = 28,
    FORMAT_VYUY_P10_16BIT_MSB = 29,
    FORMAT_VYUY_P10_16BIT_LSB = 30,
    FORMAT_VYUY_P10_32BIT_MSB = 31,
    FORMAT_VYUY_P10_32BIT_LSB = 32,
    FORMAT_MAX = 33,
} FrameBufferFormat;

typedef enum
{
    BS_MODE_INTERRUPT = 0,
    BS_MODE_RESERVED = 1,
    BS_MODE_PIC_END = 2,
} BitStreamMode;

typedef enum
{
    SW_RESET_SAFETY = 0,
    SW_RESET_FORCE = 1,
    SW_RESET_ON_BOOT = 2,
} SWResetMode;

typedef enum
{
    PRODUCT_ID_980 = 0,
    PRODUCT_ID_960 = 1,
    PRODUCT_ID_950 = 1,
    PRODUCT_ID_512 = 2,
    PRODUCT_ID_520 = 3,
    PRODUCT_ID_515 = 4,
    PRODUCT_ID_525 = 5,
    PRODUCT_ID_521 = 6,
    PRODUCT_ID_511 = 7,
    PRODUCT_ID_NONE = 8,
} ProductId;

typedef enum
{
    LINEAR_FRAME_MAP = 0,
    TILED_FRAME_V_MAP = 1,
    TILED_FRAME_H_MAP = 2,
    TILED_FIELD_V_MAP = 3,
    TILED_MIXED_V_MAP = 4,
    TILED_FRAME_MB_RASTER_MAP = 5,
    TILED_FIELD_MB_RASTER_MAP = 6,
    TILED_FRAME_NO_BANK_MAP = 7,
    TILED_FIELD_NO_BANK_MAP = 8,
    LINEAR_FIELD_MAP = 9,
    CODA_TILED_MAP_TYPE_MAX = 10,
    COMPRESSED_FRAME_MAP = 10,
    ARM_COMPRESSED_FRAME_MAP = 11,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT = 12,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_10BIT = 13,
    COMPRESSED_FRAME_MAP_V50_LOSSY = 14,
    COMPRESSED_FRAME_MAP_SVAC_SVC_BL = 15,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_8BIT = 16,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_10BIT = 17,
    COMPRESSED_FRAME_MAP_V50_LOSSY_422 = 18,
    TILED_MAP_TYPE_MAX = 19,
} TiledMapType;

typedef enum
{
    FB_TYPE_CODEC = 0,
    FB_TYPE_PPU = 1,
} FramebufferAllocType;

typedef struct
{
    Uint32 productId;
    Uint32 fwVersion;
    Uint32 productName;
    Uint32 productVersion;
    Uint32 customerId;
    Uint32 stdDef0;
    Uint32 stdDef1;
    Uint32 confFeature;
    Uint32 configDate;
    Uint32 configRevision;
    Uint32 configType;
    Uint32 configVcore[4];
} ProductInfo;

typedef struct
{
    int xy2axiLumMap[32];
    int xy2axiChrMap[32];
    int xy2axiConfig;
    int xy2caMap[16];
    int xy2baMap[16];
    int xy2raMap[16];
    int rbc2axiMap[32];
    int xy2rbcConfig;
    unsigned long tiledBaseAddr;
    int mapType;
    int productId;
    int tbSeparateMap;
    int topBotSplit;
    int tiledMap;
    int convLinear;
} TiledMapConfig;

typedef struct
{
    int rasBit;
    int casBit;
    int bankBit;
    int busBit;
    int tx16y;
    int tx16c;
} DRAMConfig;

typedef struct
{
    PhysicalAddress bufY;
    PhysicalAddress bufCb;
    PhysicalAddress bufCr;
    PhysicalAddress bufYBot;
    PhysicalAddress bufCbBot;
    PhysicalAddress bufCrBot;
    int cbcrInterleave;
    int nv21;
    int endian;
    int myIndex;
    TiledMapType mapType;
    int stride;
    int width;
    int height;
    int size;
    int lumaBitDepth;
    int chromaBitDepth;
    FrameBufferFormat format;
    int sourceLBurstEn;
    int sequenceNo;
    BOOL updateFbInfo;
} FrameBuffer;

typedef struct
{
    int mapType;
    int cbcrInterleave;
    int nv21;
    FrameBufferFormat format;
    int stride;
    int height;
    int size;
    int lumaBitDepth;
    int chromaBitDepth;
    int endian;
    int num;
    int type;
} FrameBufferAllocInfo;

typedef struct
{
    Uint32 left;
    Uint32 top;
    Uint32 right;
    Uint32 bottom;
} VpuRect;

typedef struct
{
    int frameWidth;
    int frameHeight;
    int picWidth;
    int picHeight;
    int picOffsetX;
    int picOffsetY;
} ThoScaleInfo;

typedef struct
{
    unsigned int hScaleFactor : 2;
    unsigned int vScaleFactor : 2;
    unsigned int picWidth : 14;
    unsigned int picHeight : 14;
} Vp8ScaleInfo;

typedef struct
{
    BOOL enScaler;
    Uint32 scaleWidth;
    Uint32 scaleHeight;
} ScalerInfo;

typedef struct
{
    int lowDelayEn;
    int numRows;
} LowDelayInfo;

typedef struct
{
    union
    {
        struct
        {
            int useBitEnable;
            int useIpEnable;
            int useDbkYEnable;
            int useDbkCEnable;
            int useOvlEnable;
            int useBtpEnable;
        } coda9;
        struct
        {
            int useSclEnable;
            int useBitEnable;
            int useIpEnable;
            int useLfRowEnable;
            int useEncImdEnable;
            int useEncLfEnable;
            int useEncRdoEnable;
        } wave;
    } u;
} SecAxiUse;

typedef struct
{
    unsigned int BufferSize : 8;
    unsigned int PageSizeX : 4;
    unsigned int PageSizeY : 4;
    unsigned int CacheSizeX : 4;
    unsigned int CacheSizeY : 4;
    unsigned int Reserved : 8;
} CacheSizeCfg;

typedef struct
{
    struct
    {
        union
        {
            Uint32 word;
            CacheSizeCfg cfg;
        } luma;
        union
        {
            Uint32 word;
            CacheSizeCfg cfg;
        } chroma;
        unsigned int Bypass : 1;
        unsigned int DualConf : 1;
        unsigned int PageMerge : 2;
    } type1;
    struct
    {
        unsigned int CacheMode;
    } type2;
} MaverickCacheConfig;

typedef struct
{
    Uint32 *paraSet;
    int size;
} DecParamSet;

typedef struct CodecInst *VpuHandle;

typedef struct CodecInst *DecHandle;

typedef struct
{
    int fixedFrameRateFlag;
    int timingInfoPresent;
    int chromaLocBotField;
    int chromaLocTopField;
    int chromaLocInfoPresent;
    int colorPrimaries;
    int colorDescPresent;
    int isExtSAR;
    int vidFullRange;
    int vidFormat;
    int vidSigTypePresent;
    int vuiParamPresent;
    int vuiPicStructPresent;
    int vuiPicStruct;
} AvcVuiInfo;

typedef struct
{
    int barLeft;
    int barRight;
    int barTop;
    int barBottom;
} MP2BarDataInfo;

typedef struct
{
    Uint32 offsetNum;
    Int16 horizontalOffset1;
    Int16 horizontalOffset2;
    Int16 horizontalOffset3;
    Int16 verticalOffset1;
    Int16 verticalOffset2;
    Int16 verticalOffset3;
} MP2PicDispExtInfo;

typedef struct
{
    CodStd bitstreamFormat;
    PhysicalAddress bitstreamBuffer;
    int bitstreamBufferSize;
    int mp4DeblkEnable;
    int avcExtension;
    int mp4Class;
    int tiled2LinearEnable;
    int tiled2LinearMode;
    int wtlEnable;
    int wtlMode;
    int cbcrInterleave;
    int nv21;
    int cbcrOrder;
    int bwbEnable;
    EndianMode frameEndian;
    EndianMode streamEndian;
    BitStreamMode bitstreamMode;
    Uint32 coreIdx;
    vpu_buffer_t vbWork;
    Uint32 virtAxiID;
    BOOL bwOptimization;
    Uint32 inPlaceBufferMode;
    Int32 maxVerticalMV;
    Uint32 customDisableFlag;
} DecOpenParam;

typedef struct
{
    Int32 picWidth;
    Int32 picHeight;
    Int32 fRateNumerator;
    Int32 fRateDenominator;
    VpuRect picCropRect;
    Int32 mp4DataPartitionEnable;
    Int32 mp4ReversibleVlcEnable;
    Int32 mp4ShortVideoHeader;
    Int32 h263AnnexJEnable;
    Int32 minFrameBufferCount;
    Int32 frameBufDelay;
    Int32 normalSliceSize;
    Int32 worstSliceSize;
    Int32 maxSubLayers;
    Int32 profile;
    Int32 level;
    Int32 tier;
    Int32 interlace;
    Int32 constraint_set_flag[4];
    Int32 direct8x8Flag;
    Int32 vc1Psf;
    Int32 isExtSAR;
    Int32 maxNumRefFrmFlag;
    Int32 maxNumRefFrm;
    Int32 aspectRateInfo;
    Int32 bitRate;
    ThoScaleInfo thoScaleInfo;
    Vp8ScaleInfo vp8ScaleInfo;
    Int32 mp2LowDelay;
    Int32 mp2DispVerSize;
    Int32 mp2DispHorSize;
    Uint32 userDataHeader;
    Int32 userDataNum;
    Int32 userDataSize;
    Int32 userDataBufFull;
    Int32 chromaFormatIDC;
    Int32 lumaBitdepth;
    Int32 chromaBitdepth;
    Uint32 seqInitErrReason;
    Int32 warnInfo;
    PhysicalAddress rdPtr;
    PhysicalAddress wrPtr;
    AvcVuiInfo avcVuiInfo;
    MP2BarDataInfo mp2BardataInfo;
    Uint32 sequenceNo;
    Int32 spatialSvcEnable;
    Int32 spatialSvcMode;
    Uint32 outputBitDepth;
} DecInitialInfo;

typedef enum
{
    INPLACE_MODE_OFF = 0,
    INPLACE_MODE_SHORTTERM = 1,
    INPLACE_MODE_LONGTERM = 2,
} InplaceBufMode;

typedef struct
{
    Int32 iframeSearchEnable;
    Int32 skipframeMode;
    Int32 selSvacLayer;
    union
    {
        Int32 mp2PicFlush;
        Int32 rvDbkMode;
    } DecStdParam;
    BOOL craAsBlaFlag;
    PhysicalAddress addrLinearBufY;
    PhysicalAddress addrLinearBufCb;
    PhysicalAddress addrLinearBufCr;
    Uint32 linearLumaStride;
    Uint32 scaleWidth;
    Uint32 scaleHeight;
    PhysicalAddress addrVlcBuf;
    Uint32 vlcBufSize;
} DecParam;

typedef struct
{
    Uint32 userDataHeader;
    Uint32 userDataNum;
    Uint32 userDataSize;
    Uint32 userDataBufFull;
    Uint32 activeFormat;
} DecOutputExtData;

typedef struct
{
    unsigned int showFrame : 1;
    unsigned int versionNumber : 3;
    unsigned int refIdxLast : 8;
    unsigned int refIdxAltr : 8;
    unsigned int refIdxGold : 8;
} Vp8PicInfo;

typedef struct
{
    int viewIdxDisplay;
    int viewIdxDecoded;
} MvcPicInfo;

typedef struct
{
    unsigned int exist;
    unsigned int framePackingArrangementId;
    unsigned int framePackingArrangementCancelFlag;
    unsigned int quincunxSamplingFlag;
    unsigned int spatialFlippingFlag;
    unsigned int frame0FlippedFlag;
    unsigned int fieldViewsFlag;
    unsigned int currentFrameIsFrame0Flag;
    unsigned int frame0SelfContainedFlag;
    unsigned int frame1SelfContainedFlag;
    unsigned int framePackingArrangementExtensionFlag;
    unsigned int framePackingArrangementType;
    unsigned int contentInterpretationType;
    unsigned int frame0GridPositionX;
    unsigned int frame0GridPositionY;
    unsigned int frame1GridPositionX;
    unsigned int frame1GridPositionY;
    unsigned int framePackingArrangementRepetitionPeriod;
} AvcFpaSei;

typedef struct
{
    int cpbMinus1;
    int vclHrdParamFlag;
    int nalHrdParamFlag;
} AvcHrdInfo;

typedef struct
{
    unsigned int exist;
    int recoveryFrameCnt;
    int exactMatchFlag;
    int brokenLinkFlag;
    int changingSliceGroupIdc;
} AvcRpSei;

typedef struct
{
    unsigned int exist;
    int recoveryPocCnt;
    int exactMatchFlag;
    int brokenLinkFlag;
} H265RpSei;

typedef struct
{
    int decodedPOC;
    int displayPOC;
    int temporalId;
} H265Info;

typedef struct
{
    int spatialSvcMode;
    int spatialSvcLayer;
    int temporalId;
    int spatialSvcFlag;
    int maxTemporalId;
} SvacInfo;

typedef struct
{
    int decodedPOI;
    int displayPOI;
    int temporalId;
} Avs2Info;

typedef struct
{
    int indexFrameDisplay;
    int indexFrameDisplayForTiled;
    int indexFrameDecoded;
    int indexInterFrameDecoded;
    int indexFrameDecodedForTiled;
    int nalType;
    int picType;
    int picTypeFirst;
    int numOfErrMBs;
    int numOfTotMBs;
    int numOfErrMBsInDisplay;
    int numOfTotMBsInDisplay;
    BOOL refMissingFrameFlag;
    int notSufficientSliceBuffer;
    int notSufficientPsBuffer;
    Uint32 decodingSuccess;
    int interlacedFrame;
    int chunkReuseRequired;
    VpuRect rcDisplay;
    int dispPicWidth;
    int dispPicHeight;
    VpuRect rcDecoded;
    int decPicWidth;
    int decPicHeight;
    int aspectRateInfo;
    int fRateNumerator;
    int fRateDenominator;
    Vp8ScaleInfo vp8ScaleInfo;
    Vp8PicInfo vp8PicInfo;
    MvcPicInfo mvcPicInfo;
    AvcFpaSei avcFpaSei;
    AvcHrdInfo avcHrdInfo;
    AvcVuiInfo avcVuiInfo;
    H265Info h265Info;
    SvacInfo svacInfo;
    Avs2Info avs2Info;
    int vc1NpfFieldInfo;
    int mp2DispVerSize;
    int mp2DispHorSize;
    int mp2NpfFieldInfo;
    MP2BarDataInfo mp2BardataInfo;
    MP2PicDispExtInfo mp2PicDispExtInfo;
    AvcRpSei avcRpSei;
    H265RpSei h265RpSei;
    int avcNpfFieldInfo;
    int avcPocPic;
    int avcPocTop;
    int avcPocBot;
    int pictureStructure;
    int topFieldFirst;
    int repeatFirstField;
    int progressiveFrame;
    int fieldSequence;
    int frameDct;
    int nalRefIdc;
    int decFrameInfo;
    int picStrPresent;
    int picTimingStruct;
    int progressiveSequence;
    int mp4TimeIncrement;
    int mp4ModuloTimeBase;
    DecOutputExtData decOutputExtData;
    int consumedByte;
    int rdPtr;
    int wrPtr;
    PhysicalAddress bytePosFrameStart;
    PhysicalAddress bytePosFrameEnd;
    FrameBuffer dispFrame;
    int frameDisplayFlag;
    int sequenceChanged;
    int streamEndFlag;
    int frameCycle;
    int errorReason;
    Uint32 errorReasonExt;
    int warnInfo;
    Uint32 sequenceNo;
    int rvTr;
    int rvTrB;
    int indexFramePrescan;
    Uint32 decHostCmdTick;
    Uint32 decSeekStartTick;
    Uint32 decSeekEndTick;
    Uint32 decParseStartTick;
    Uint32 decParseEndTick;
    Uint32 decDecodeStartTick;
    Uint32 decDecodeEndTick;
    Uint32 decPrevDecodeEndTick;
    Int32 ctuSize;
    Int32 outputFlag;
    PhysicalAddress VLCOutBufBase;
    PhysicalAddress inplaceBufY;
    PhysicalAddress inplaceBufC;
    Uint32 refFlags;
} DecOutputInfo;

typedef struct
{
    vpu_buffer_t vbFrame;
    vpu_buffer_t vbWTL;
    vpu_buffer_t vbFbcYTbl[62];
    vpu_buffer_t vbFbcCTbl[62];
    vpu_buffer_t vbMvCol[62];
    FrameBuffer framebufPool[64];
} DecGetFramebufInfo;

typedef struct
{
    Uint32 instanceQueueCount;
    Uint32 totalQueueCount;
} QueueStatusInfo;

RetCode VPU_InitWithBitcode(Uint32 coreIdx, const Uint16 *code, Uint32 size);

RetCode VPU_DeInit(Uint32 coreIdx);

RetCode VPU_SWReset(Uint32 coreIdx, SWResetMode resetMode, void *pendingInst);

RetCode VPU_Restart(Uint32 coreIdx);

int VPU_GetProductId(int coreIdx);

RetCode VPU_GetProductInfo(Uint32 coreIdx, ProductInfo *productInfo);

int VPU_GetFrameBufSize(int coreIdx, int stride, int height, int mapType, int format, int interleave, DRAMConfig *pDramCfg);

RetCode VPU_DecOpen(DecHandle *pHandle, DecOpenParam *pop);

RetCode VPU_DecClose(DecHandle handle);

RetCode VPU_DecAbandon(DecHandle handle, BOOL freeMemory);

RetCode VPU_DecIssueSeqInit(DecHandle handle);

RetCode VPU_DecCompleteSeqInit(DecHandle handle, DecInitialInfo *info);

RetCode VPU_DecRegisterFrameBufferEx(DecHandle handle, FrameBuffer *bufArray, int numOfDecFbs, int numOfDisplayFbs, int stride, int height, int mapType);

RetCode VPU_DecAllocateFrameBuffer(DecHandle handle, FrameBufferAllocInfo info, FrameBuffer *frameBuffer);

RetCode VPU_DecStartOneFrame(DecHandle handle, DecParam *param);

RetCode VPU_UpdateLinearInfo(DecHandle handle, DecParam *param);

RetCode VPU_DecGetOutputInfo(DecHandle handle, DecOutputInfo *info);

RetCode VPU_DecGiveCommand(DecHandle handle, CodecCommand cmd, void *param);

RetCode VPU_DecGetBitstreamBuffer(DecHandle handle, PhysicalAddress *prdPtr, PhysicalAddress *pwrPtr, Uint32 *size);

RetCode VPU_DecUpdateBitstreamBuffer(DecHandle handle, int size);

RetCode VPU_DecSetRdPtr(DecHandle handle, PhysicalAddress addr, int updateWrPtr);

RetCode VPU_DecFrameBufferFlush(DecHandle handle, DecOutputInfo *pRemainings, Uint32 *retNum);

RetCode VPU_DecClrDispFlag(DecHandle handle, int index);

#endif
