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

#ifndef _DEBUG_H_
#define _DEBUG_H_

#include "../vpuapi/vpuapi.h"

void InitializeDebugEnv(Uint32 option);

void ReleaseDebugEnv(void);

void PrintVpuProductInfo(Uint32 coreIdx, ProductInfo *productInfo);

Uint32 ReadRegVCE(Uint32 coreIdx, Uint32 vce_core_idx, Uint32 vce_addr);

void WriteRegVCE(Uint32 coreIdx, Uint32 vce_core_idx, Uint32 vce_addr, Uint32 udata);

void PrintWave5xxDecSppStatus(Uint32 coreIdx);

void PrintVpuStatus(Uint32 coreIdx, Uint32 productId);

void PrintDecVpuStatus(DecHandle handle);

void HandleDecoderError(DecHandle handle, Uint32 frameIdx, DecOutputInfo *outputInfo);

void PrintMemoryAccessViolationReason(Uint32 coreIdx, void *outp);

Int32 HandleDecInitSequenceError(DecHandle handle, Uint32 productId, DecOpenParam *openParam, DecInitialInfo *seqInfo, RetCode apiErrorCode);

void vdi_make_log(unsigned long coreIdx, const char *str, int step);

void vdi_log(unsigned long coreIdx, int cmd, int step);

void vdi_print_vpu_status(unsigned long coreIdx);

#endif
