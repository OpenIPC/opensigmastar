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

#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/time.h>
#include <linux/vmalloc.h>
#include <linux/delay.h>
#include "vdi_osal.h"
#include "vputypes.h"

static int log_mode;
static int max_log_level = 5;

void LogMsgToSerial(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintk(format, args);
    va_end(args);
}

void SetMaxLogLevel(int level)
{
    max_log_level = level;
}

int GetMaxLogLevel(void)
{
    return max_log_level;
}

void SetLogOutputMode(int mode)
{
    log_mode = mode;
}

int GetLogOutputMode(void)
{
    return log_mode;
}

void *osal_memcpy(void *dst, const void *src, int count)
{
    return memcpy(dst, src, count);
}

int osal_memcmp(const void *src, const void *dst, int size)
{
    return memcmp(src, dst, size);
}

void *osal_memset(void *dst, int val, int count)
{
    return memset(dst, val, count);
}

void *osal_malloc(int size)
{
    return vmalloc(size);
}

void osal_free(void *p)
{
    vfree(p);
}

Uint64 osal_gettime(void)
{
    struct timeval tv;
    Uint64 u64CurTime;

    do_gettimeofday(&tv);
    u64CurTime = (Uint64)tv.tv_sec*1000 + tv.tv_usec/1000;

    return u64CurTime;
}
