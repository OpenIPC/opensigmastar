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

#ifndef __WAVE5_FUNCTION_H__
#define __WAVE5_FUNCTION_H__

#include "vpuapi.h"
#include "product.h"

/* common mem = | codebuf(512K) | tempbuf(394K) | taskbuf(808K, or 3232K) | */
#define WAVE5_TEMPBUF_OFFSET                (512*1024)
#define WAVE5_TEMPBUF_SIZE                  (394*1024)
#define WAVE5_TASK_BUF_OFFSET               (WAVE5_TEMPBUF_OFFSET + WAVE5_TEMPBUF_SIZE)
#define WAVE5_SUBSAMPLED_ONE_SIZE(_w, _h)       ((((_w/4)+15)&~15)*(((_h/4)+7)&~7))
#define WAVE5_AVC_SUBSAMPLED_ONE_SIZE(_w, _h)   ((((_w/4)+31)&~31)*(((_h/4)+3)&~3))
#define BSOPTION_ENABLE_EXPLICIT_END        (1<<0)
#define WTL_RIGHT_JUSTIFIED          0
#define WTL_LEFT_JUSTIFIED           1
#define WTL_PIXEL_8BIT               0
#define WTL_PIXEL_16BIT              1
#define WTL_PIXEL_32BIT              2

Uint32 Wave5VpuIsInit(Uint32 coreIdx);

Int32 Wave5VpuIsBusy(Uint32 coreIdx);

RetCode Wave5VpuGetVersion(Uint32 coreIdx, Uint32 *versionInfo, Uint32 *revision);

RetCode Wave5VpuInit(Uint32 coreIdx, void *firmware, Uint32 size);

RetCode Wave5VpuSleepWake(Uint32 coreIdx, int iSleepWake, const Uint16 *code, Uint32 size, BOOL bInitVpu);

RetCode Wave5VpuReset(Uint32 coreIdx, SWResetMode resetMode);

RetCode Wave5VpuBuildUpDecParam(CodecInst *instance, DecOpenParam *param);

RetCode Wave5VpuDecSetBitstreamFlag(CodecInst *instance, BOOL running, BOOL eos, BOOL explictEnd);

RetCode Wave5VpuDecRegisterFramebuffer(CodecInst *inst, FrameBuffer *fbArr, TiledMapType mapType, Uint32 count);

RetCode Wave5VpuDecUpdateFramebuffer(CodecInst *inst, FrameBuffer *fbcFb, FrameBuffer *linearFb, Int32 mvIndex, Int32 picWidth, Int32 picHeight);

RetCode Wave5VpuDecGetVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo);

RetCode Wave5VpuDecUpdateVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo);

RetCode Wave5VpuDecFlush(CodecInst *instance, FramebufferIndex *framebufferIndexes, Uint32 size);

RetCode Wave5VpuReInit(Uint32 coreIdx, void *firmware, Uint32 size);

RetCode Wave5VpuDecInitSeq(CodecInst *instance);

RetCode Wave5VpuDecGetSeqInfo(CodecInst *instance, DecInitialInfo *info);

RetCode Wave5VpuDecode(CodecInst *instance, DecParam *option);

RetCode Wave5UpdateLinearInfo(CodecInst *instance, DecParam *option);

RetCode Wave5VpuDecGetResult(CodecInst *instance, DecOutputInfo *result);

RetCode Wave5VpuDecFiniSeq(CodecInst *instance);

RetCode Wave5DecClrDispFlag(CodecInst *instance, Uint32 index);

RetCode Wave5DecSetDispFlag(CodecInst *instance, Uint32 index);

Int32 Wave5VpuWaitInterrupt(CodecInst *instance, Int32 timeout, BOOL pending);

RetCode Wave5VpuClearInterrupt(Uint32 coreIdx, Uint32 flags);

RetCode Wave5VpuGetProductInfo(Uint32 coreIdx, ProductInfo *productInfo);

RetCode Wave5VpuDecGetRdPtr(CodecInst *instance, PhysicalAddress *rdPtr);

RetCode Wave5VpuDecSetRdPtr(CodecInst *instance, PhysicalAddress rdPtr);

RetCode Wave5VpuGetBwReport(CodecInst *instance, VPUBWData *bwMon);

Int32 WaveVpuGetProductId(Uint32 coreIdx);

#endif
