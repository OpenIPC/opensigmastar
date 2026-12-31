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

#ifndef _VDI_OSAL_H_
#define _VDI_OSAL_H_

#include <linux/bug.h>
#include <linux/printk.h>
#include "vputypes.h"

enum { NONE = 0, ERR, WARN, INFO, TRACE, MAX_LOG_LEVEL };

#define VLOG_PRINT(_level, _head, _line, _fmt, ...)                                             \
    do {                                                                                        \
        if (GetLogOutputMode() == 0) {                                                          \
            if (GetMaxLogLevel() >= _level)                                                     \
                printk(KERN_DEBUG _head _fmt "\x1b[0m", __func__, _line, ##__VA_ARGS__);         \
        } else if (GetLogOutputMode() == 1) {                                                   \
            if (GetMaxLogLevel() >= _level)                                                     \
                LogMsgToSerial(_head _fmt "\x1b[0m", __func__, _line, ##__VA_ARGS__);            \
        }                                                                                       \
    } while (0)
#define VLOG_ERR(_line, _fmt, ...)      VLOG_PRINT(ERR, "\x1b[1;31m[VPU ERR]: %s:%d:", _line, _fmt, ##__VA_ARGS__)
#define VLOG_WARN(_line, _fmt, ...)     VLOG_PRINT(WARN, "\x1b[1;33m[VPU WARN]: %s:%d:", _line, _fmt, ##__VA_ARGS__)
#define VLOG_TRACE(_line, _fmt, ...)                                                            \
    do {                                                                                        \
        if (GetLogOutputMode() == 0) {                                                          \
            if (GetMaxLogLevel() >= TRACE)                                                      \
                printk(KERN_DEBUG "[VPU TRACE]: %s:%d:" _fmt, __func__, _line, ##__VA_ARGS__);     \
        } else if (GetLogOutputMode() == 1) {                                                   \
            if (GetMaxLogLevel() >= TRACE)                                                      \
                LogMsgToSerial("[VPU TRACE]: %s:%d:" _fmt, __func__, _line, ##__VA_ARGS__);        \
        }                                                                                       \
    } while (0)
#define VLOG_INFO(_line, _fmt, ...)     VLOG_PRINT(INFO, "\x1b[1;32m[VPU INFO]: %s:%d:", _line, _fmt, ##__VA_ARGS__)

#define VPU_BUG_ON(_line, _cond)                                                                \
    do {                                                                                        \
        if (_cond) {                                                                            \
            MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __FUNCTION__, _line, #_cond);            \
            BUG();                                                                              \
        }                                                                                       \
    } while (0)

#define MAX_PRINT_LENGTH 512

int MI_COMMON_Print(const char *fmt, ...);

void LogMsgToSerial(const char *format, ...);

void SetMaxLogLevel(int level);

int GetMaxLogLevel(void);

void SetLogOutputMode(int mode);

int GetLogOutputMode(void);

void *osal_memcpy(void *dst, const void *src, int count);

void *osal_memset(void *dst, int val, int count);

void *osal_malloc(int size);

void osal_free(void *p);

#endif
