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

#ifndef VPUAPI_UTIL_H_INCLUDED
#define VPUAPI_UTIL_H_INCLUDED

#include "vpuapi.h"

#define MAX(a, b)       (((a) > (b)) ? (a) : (b))
#define MIN(a,b)            (((a) < (b)) ? (a) : (b))
#define HEVC_MAX_SUB_LAYER_ID   6
#define AVS2_MAX_SUB_LAYER_ID   7
#define SVAC_MAX_SUB_LAYER_ID   3
#define DECODE_ALL_TEMPORAL_LAYERS  -1

enum {
    AVC_DEC = 0,
    VC1_DEC = 1,
    MP2_DEC = 2,
    MP4_DEC = 3,
    DV3_DEC = 3,
    RV_DEC = 4,
    AVS_DEC = 5,
    VPX_DEC = 7,
    MAX_DEC = 7,
    AVC_ENC = 8,
    MP4_ENC = 11,
    MAX_CODECS,
};

enum {
    W_HEVC_DEC = 0x00,
    W_HEVC_ENC = 0x01,
    W_AVC_DEC = 0x02,
    W_AVC_ENC = 0x03,
    W_VP9_DEC = 0x16,
    W_AVS2_DEC = 0x18,
    W_SVAC_DEC = 0x20,
    W_SVAC_ENC = 0x21,
    W_AV1_DEC = 0x1A,
    STD_UNKNOWN = 0xFF
};

enum {
    MP4_AUX_MPEG4 = 0,
    MP4_AUX_DIVX3 = 1
};

enum {
    VPX_AUX_THO = 0,
    VPX_AUX_VP6 = 1,
    VPX_AUX_VP8 = 2,
    VPX_AUX_NUM
};

enum {
    AVC_AUX_AVC = 0,
    AVC_AUX_MVC = 1
};

enum {
    DEC_SEQ_INIT = 1,
    ENC_SEQ_INIT = 1,
    DEC_SEQ_END = 2,
    ENC_SEQ_END = 2,
    PIC_RUN = 3,
    SET_FRAME_BUF = 4,
    ENCODE_HEADER = 5,
    ENC_PARA_SET = 6,
    DEC_PARA_SET = 7,
    DEC_BUF_FLUSH = 8,
    RC_CHANGE_PARAMETER = 9,
    VPU_SLEEP = 10,
    VPU_WAKE = 11,
    ENC_ROI_INIT = 12,
    FIRMWARE_GET = 0xf
};

#define APIDPRINT(_fmt, ...)            do { } while (0)

typedef enum
{
    AUX_BUF_TYPE_MVCOL = 0,
    AUX_BUF_TYPE_FBC_Y_OFFSET = 1,
    AUX_BUF_TYPE_FBC_C_OFFSET = 2,
} AUX_BUF_TYPE;

extern Uint32 __VPU_BUSY_TIMEOUT;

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
            PhysicalAddress bufBitUse;
            PhysicalAddress bufIpAcDcUse;
            PhysicalAddress bufDbkYUse;
            PhysicalAddress bufDbkCUse;
            PhysicalAddress bufOvlUse;
            PhysicalAddress bufBtpUse;
        } coda9;
        struct
        {
            int useIpEnable;
            int useSclEnable;
            int useLfRowEnable;
            int useBitEnable;
            PhysicalAddress bufIp;
            PhysicalAddress bufLfRow;
            PhysicalAddress bufBit;
            PhysicalAddress bufScaler;
            PhysicalAddress bufScalerPackedData;
        } wave;
    } u;
    int bufSize;
    PhysicalAddress bufBase;
} SecAxiInfo;

typedef struct
{
    DecOpenParam openParam;
    DecInitialInfo initialInfo;
    DecInitialInfo newSeqInfo;
    PhysicalAddress streamWrPtr;
    PhysicalAddress streamRdPtr;
    Int32 streamBufFull;
    int streamEndflag;
    int frameDisplayFlag;
    int clearDisplayIndexes;
    int setDisplayIndexes;
    PhysicalAddress streamRdPtrRegAddr;
    PhysicalAddress streamWrPtrRegAddr;
    PhysicalAddress streamBufStartAddr;
    PhysicalAddress streamBufEndAddr;
    PhysicalAddress frameDisplayFlagRegAddr;
    PhysicalAddress currentPC;
    PhysicalAddress busyFlagAddr;
    int streamBufSize;
    FrameBuffer frameBufPool[62];
    vpu_buffer_t vbFrame;
    vpu_buffer_t vbWTL;
    vpu_buffer_t vbPPU;
    vpu_buffer_t vbMV[62];
    vpu_buffer_t vbFbcYTbl[62];
    vpu_buffer_t vbFbcCTbl[62];
    int chBwbFrameIdx;
    int chFbcFrameIdx;
    BOOL interResChange;
    int frameAllocExt;
    int ppuAllocExt;
    int numFrameBuffers;
    int numFbsForDecoding;
    int numFbsForWTL;
    int stride;
    int frameBufferHeight;
    int rotationEnable;
    int mirrorEnable;
    int deringEnable;
    MirrorDirection mirrorDirection;
    int rotationAngle;
    FrameBuffer rotatorOutput;
    int rotatorStride;
    int rotatorOutputValid;
    int initialInfoObtained;
    int vc1BframeDisplayValid;
    int mapType;
    int tiled2LinearEnable;
    int tiled2LinearMode;
    int wtlEnable;
    int wtlMode;
    FrameBufferFormat wtlFormat;
    SecAxiInfo secAxiInfo;
    MaverickCacheConfig cacheConfig;
    int chunkSize;
    int seqInitEscape;
    PhysicalAddress userDataBufAddr;
    vpu_buffer_t vbUserData;
    Uint32 userDataEnable;
    int userDataBufSize;
    int userDataReportMode;
    LowDelayInfo lowDelayInfo;
    int frameStartPos;
    int frameEndPos;
    int frameDelay;
    vpu_buffer_t vbSlice;
    vpu_buffer_t vbWork;
    vpu_buffer_t vbTemp;
    vpu_buffer_t vbReport;
    int workBufferAllocExt;
    DecOutputInfo decOutInfo[31];
    TiledMapConfig mapCfg;
    int reorderEnable;
    Uint32 avcErrorConcealMode;
    DRAMConfig dramCfg;
    int thumbnailMode;
    int seqChangeMask;
    BOOL scalerEnable;
    Uint32 scaleWidth;
    Uint32 scaleHeight;
    Int32 targetSubLayerId;
    Int32 instanceQueueCount;
    Int32 totalQueueCount;
    Uint32 firstCycleCheck;
    Uint32 PrevDecodeEndTick;
    BOOL customDisableFlag;
} DecInfo;

struct CodecInst
{
    Int32 inUse;
    Int32 instIndex;
    Int32 coreIdx;
    Int32 codecMode;
    Int32 codecModeAux;
    Int32 productId;
    Int32 loggingEnable;
    Uint32 isDecoder;
    union
    {
        DecInfo decInfo;
    } *CodecInfo;
};

typedef struct CodecInst CodecInst;

RetCode InitCodecInstancePool(Uint32 coreIdx);

RetCode GetCodecInstance(Uint32 coreIdx, CodecInst **ppInst);

void FreeCodecInstance(CodecInst *pCodecInst);

int DecBitstreamBufEmpty(DecInfo *pDecInfo);

RetCode SetParaSet(DecHandle handle, int paraSetType, DecParamSet *para);

RetCode CheckInstanceValidity(CodecInst *pCodecInst);

Int32 ConfigSecAXICoda9(Uint32 coreIdx, Int32 codecMode, SecAxiInfo *sa, Uint32 width, Uint32 height, Uint32 profile);

Int32 ConfigSecAXIWave(Uint32 coreIdx, Int32 codecMode, SecAxiInfo *sa, Uint32 width, Uint32 height, Uint32 profile, Uint32 levelIdc);

RetCode UpdateFrameBufferAddr(TiledMapType mapType, FrameBuffer *fbArr, Uint32 numOfFrameBuffers, Uint32 sizeLuma, Uint32 sizeChroma);

RetCode AllocateTiledFrameBufferGdiV1(TiledMapType mapType, PhysicalAddress tiledBaseAddr, FrameBuffer *fbArr, Uint32 numOfFrameBuffers, Uint32 sizeLuma, Uint32 sizeChroma, DRAMConfig *pDramCfg);

RetCode AllocateTiledFrameBufferGdiV2(TiledMapType mapType, FrameBuffer *fbArr, Uint32 numOfFrameBuffers, Uint32 sizeLuma, Uint32 sizeChroma);

RetCode EnterLock(Uint32 coreIdx);

RetCode LeaveLock(Uint32 coreIdx);

RetCode SetClockGate(Uint32 coreIdx, Uint32 on);

RetCode EnterDispFlagLock(Uint32 coreIdx);

RetCode LeaveDispFlagLock(Uint32 coreIdx);

void SetPendingInst(Uint32 coreIdx, CodecInst *inst);

void ClearPendingInst(Uint32 coreIdx);

CodecInst *GetPendingInst(Uint32 coreIdx);

int SetTiledMapType(Uint32 coreIdx, TiledMapConfig *pMapCfg, int mapType, int stride, int interleave, DRAMConfig *pDramCfg);

int GetLowDelayOutput(CodecInst *pCodecInst, DecOutputInfo *info);

void SetTiledFrameBase(Uint32 coreIdx, PhysicalAddress baseAddr);

PhysicalAddress GetTiledFrameBase(Uint32 coreIdx, FrameBuffer *frame, int num);

Int32 CalcStride(Uint32 width, Uint32 height, FrameBufferFormat format, BOOL cbcrInterleave, TiledMapType mapType, BOOL isVP9);

Int32 CalcLumaSize(Int32 productId, Int32 stride, Int32 height, FrameBufferFormat format, BOOL cbcrIntl, TiledMapType mapType, DRAMConfig *pDramCfg);

Int32 CalcChromaSize(Int32 productId, Int32 stride, Int32 height, FrameBufferFormat format, BOOL cbcrIntl, TiledMapType mapType, DRAMConfig *pDramCfg);

typedef struct
{
    Uint32 prpBwRead;
    Uint32 prpBwWrite;
    Uint32 fbdYRead;
    Uint32 fbcYWrite;
    Uint32 fbdCRead;
    Uint32 fbcCWrite;
    Uint32 priBwRead;
    Uint32 priBwWrite;
    Uint32 secBwRead;
    Uint32 secBwWrite;
    Uint32 procBwRead;
    Uint32 procBwWrite;
} VPUBWData;

typedef struct
{
    PhysicalAddress vlcBufBase;
    Uint32 requiedVlcBufSize;
} VLCBufInfo;

CodecInst *GetPendingInst(Uint32 coreIdx);

int GetPendingInstIdx(Uint32 coreIdx);

void DecSetHostParaAddr(Uint32 coreIdx, PhysicalAddress baseAddr, PhysicalAddress paraBuffer);

#endif
