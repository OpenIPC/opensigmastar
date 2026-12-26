/*
 * Copyright (c) [2019~2025] Sgs Technology Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License version 2 for more details.
 *
 *
 */

///////////////////////////////////////////////////////////////////////////////
/// @file      cam_os_wrapper.c
/// @brief     Cam OS Wrapper Source File for
///            1. RTK OS
///            2. Linux User Space
///            3. Linux Kernel Space
///////////////////////////////////////////////////////////////////////////////


#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/time.h>
#ifndef NO_MDRV_MSYS
#include <mdrv_msys_io.h>
#include <mdrv_msys_io_st.h>
#include "mdrv_verchk.h"
#endif
#include <sys/mman.h>
#include <unistd.h>
#include <asm/unistd.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <stdarg.h>
#include <time.h>
#include <execinfo.h>
#include "cam_os_wrapper.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_util_bitmap.h"

#define OS_NAME "LINUX USER"

typedef void *CamOsThreadEntry_t(void *);

typedef struct
{
    struct CamOsListHead_t tList;
    pthread_t              tThreadHandle;
    CamOsThreadEntry_t *   pfnEntry;
    void *                 pArg;
    s32                    nPid;
    u32                    nShouldStop;
    CamOsTsem_t            tEntryIn;
} CamOsThreadHandleLinuxUser_t, *pCamOsThreadHandleLinuxUser;

typedef struct
{
    pthread_mutex_t tMutex;
    unsigned long   nInited;
} CamOsMutexLU_t, *pCamOsMutexLU;

typedef struct
{
    sem_t         tSem;
    unsigned long nInited;
} CamOsTsemLU_t, *pCamOsTsemLU;

typedef struct
{
    pthread_rwlock_t tRwsem;
    unsigned long    nInited;
} CamOsRwsemLU_t, *pCamOsRwsemLU;

typedef struct
{
    pthread_spinlock_t tLock;
    unsigned long      nInited;
} CamOsSpinlockLU_t, *pCamOsSpinlockLU;

typedef struct
{
    timer_t tTimerID;
} CamOsTimerLU_t, *pCamOsTimerLU;

typedef struct
{
    void **        ppEntryPtr;
    unsigned long *pBitmap;
    unsigned long  entry_num;
} CamOsInformalIdr_t, *pCamOsInformalIdr;

#define _CAM_OS_MEM_ALLOC(nSize)               CamOsMemAlloc(nSize)
#define _CAM_OS_MEM_ALLOC_ATOMIC(nSize)        CamOsMemAllocAtomic(nSize)
#define _CAM_OS_MEM_CALLOC(nNum, nSize)        CamOsMemCalloc(nNum, nSize)
#define _CAM_OS_MEM_CALLOC_ATOMIC(nNum, nSize) CamOsMemCallocAtomic(nNum, nSize)
#define _CAM_OS_MEM_RELEASE(pPtr)              CamOsMemRelease(pPtr)

static pthread_mutex_t _gtMemLock        = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t _gtThreadListLock = PTHREAD_MUTEX_INITIALIZER;
CAM_OS_LIST_HEAD(_gtThreadList);

_Static_assert(sizeof(__builtin_va_list) == sizeof(va_list), "__builtin_va_list and va_list are defined differently!");


#define TO_STR_NATIVE(e)   #e
#define MACRO_TO_STRING(e) TO_STR_NATIVE(e)
char cam_os_wrapper_version_string[] = MACRO_TO_STRING(SGS_MODULE_VERSION) " wrapper." CAM_OS_WRAPPER_VERSION;

#define ASSIGN_POINTER_VALUE(a, b) \
    do                             \
    {                              \
        if ((a))                   \
            *(a) = (b)             \
    } while (0)

#define INIT_MAGIC_NUM 0x55AA5AA5

#define CAM_OS_MAX_LIST_LENGTH_BITS 20

#define CAM_OS_WARN_TRACE_LR
#ifdef CAM_OS_WARN_TRACE_LR
#define CAM_OS_WARN(x) CamOsPrintf("%s " x ", LR:%p\n", __FUNCTION__, __builtin_return_address(0))
#else
#define CAM_OS_WARN(x) CamOsPrintf("%s " x "\n", __FUNCTION__)
#endif

typedef struct ContMemoryList_t
{
    struct CamOsListHead_t tList;
    ss_phys_addr_t         tPhysAddr;
    MSYS_DMEM_INFO *pMemifoPtr;
} ContMemoryList_t;

static ContMemoryList_t _gtContMemList;
static s32              _gnContMemListInited = 0;
static u32              _gnContMemReqCnt     = 0;

typedef enum
{
    CAM_OS_WORKQUEUE_AVAILABLE = 0,
    CAM_OS_WORKQUEUE_WAIT,
    CAM_OS_WORKQUEUE_WAIT_DELAY,
    CAM_OS_WORKQUEUE_EXECUTING,
} CamOsWorkStatus_e;

typedef struct
{
    void *pWorkQueue;
    void (*pfnFunc)(void *);
    void *            pData;
    CamOsWorkStatus_e eStatus;
    u64               nWorkSerialNum;
    CamOsTimer_t      tTimer;
} CamOsWork_t;

typedef struct
{
    CamOsTsem_t     tTsem;
    CamOsThread     tThread;
    CamOsWork_t *   tWorks;
    u32             nMax;
    u64             nWorkSerialNumMax;
    CamOsSpinlock_t tLock;
    CamOsAtomic_t   tReady;
} CamOsWorkQueuePriv_t;

typedef struct
{
    struct CamOsListHead_t list;
    void *                 data;
} CamOsMsg_t;

typedef struct
{
    CamOsSpinlock_t  lock;
    CamOsMsg_t       usedEntry;
    CamOsMsg_t       unusedEntry;
    CamOsMsg_t *     resource;
    CamOsAtomic_t    usedCnt;
    CamOsAtomic_t    unusedCnt;
    CamOsCondition_t waitUsed;
    CamOsCondition_t waitUnused;
} CamOsMsgQueuePriv_t;

char *CamOsVersion(void)
{
    return CAM_OS_WRAPPER_VERSION;
}

void CamOsPrintf(const char *szFmt, ...)
{
    va_list         tArgs;

    va_start(tArgs, szFmt);
    vfprintf(stderr, szFmt, tArgs);
    va_end(tArgs);
}

void CamOsPrintString(const char *szStr)
{
    printf("%s", szStr);
}

static s32 _CamOsGetString(char *szBuf, s32 nMaxLen, s32 nEcho)
{
    s32         nLen;
    static char ch = '\0';

    nLen = 0;
    while (1)
    {
        szBuf[nLen] = getchar();

        // To ignore one for (\r,\n) or (\n, \r) pair
        if ((szBuf[nLen] == '\n' && ch == '\r') || (szBuf[nLen] == '\r' && ch == '\n'))
        {
            ch = '\0';
            continue;
        }
        ch = szBuf[nLen];
        if (ch == '\n' || ch == '\r')
        {
            if (nEcho)
                CamOsPrintf("\n");
            break;
        }
        if (nLen < (nMaxLen - 1))
        {
            if (ch == '\b')
            {
                /* Backspace? */
                if (nLen <= 0)
                    CamOsPrintf("\007");
                else
                {
                    CamOsPrintf("\b \b");
                    nLen--;
                }
                continue;
            }
            nLen++;
        }
        if (nEcho)
            CamOsPrintf("%c", ch);
    }
    szBuf[nLen] = '\0';
    return nLen;
}


s32 CamOsScanf(const char *szFmt, ...)
{
    s32     nCount = 0;
    va_list tArgp;

    va_start(tArgp, szFmt);
    nCount = vfscanf(stdin, szFmt, tArgp);
    va_end(tArgp);
    return nCount;
}

s32 CamOsSscanf(const char *buf, const char *fmt, ...)
{
    va_list args;
    int     i;

    va_start(args, fmt);
    i = vsscanf(buf, fmt, args);
    va_end(args);

    if (i < 0)
        CamOsPrintf("CamOsSscanf return %d\n", i);

    return i;
}

static const char *_CamOsSkipSpace(const char *pBuf, const char *pBufEnd)
{
    const char *pNewBuf = pBuf;

    /* Skip white space */
    while (pNewBuf < pBufEnd)
    {
        if ((*pNewBuf != ' ') && (*pNewBuf != '\t') && (*pNewBuf != '\n') && (*pNewBuf != '\r') && (*pNewBuf != '\v')
            && (*pNewBuf != '\f'))
        {
            break;
        }
        pNewBuf++;
    }

    return pNewBuf;
}

static const char *_CamOsSkipString(const char *pBuf, const char *pBufEnd)
{
    const char *pNewBuf = pBuf;

    /* Skip non-white space */
    while (pNewBuf < pBufEnd)
    {
        if ((*pNewBuf == '%') || (*pNewBuf == ' ') || (*pNewBuf == '\t') || (*pNewBuf == '\n') || (*pNewBuf == '\r')
            || (*pNewBuf == '\v') || (*pNewBuf == '\f'))
        {
            break;
        }
        pNewBuf++;
    }

    return pNewBuf;
}

s32 CamOsExtractDataFromBuf(const char *szBuf, const char *szFmt, CamOsExtractData_t *pDataArray, int nOutParamNum)
{
    const char *pFmt, *pFmtEnd = szFmt + CamOsStrlen(szFmt);
    const char *pBuf, *pBufEnd = szBuf + CamOsStrlen(szBuf);
    const char *pToken;
    char *      pEndPtr;
    int         jumpLen, wrongFmtLen, strCopyLen;
    int         outBufIdx = 0;

    pBuf = _CamOsSkipSpace(szBuf, pBufEnd);
    pFmt = _CamOsSkipSpace(szFmt, pFmtEnd);

    while (pFmt < pFmtEnd && pBuf < pBufEnd && outBufIdx < nOutParamNum)
    {
        jumpLen = 0;
        pEndPtr = NULL;
        switch (*pFmt)
        {
            case '%':
                switch (*(pFmt + 1))
                {
                    case 'l':
                        switch (*(pFmt + 2))
                        {
                            case 'l':
                                switch (*(pFmt + 3))
                                {
                                    case 'd': // lld
                                        *((s64 *)pDataArray[outBufIdx++].pData) = (s64)CamOsStrtoll(pBuf, &pEndPtr, 10);
                                        jumpLen                                 = 4;
                                        break;
                                    case 'i': // lli
                                        *((s64 *)pDataArray[outBufIdx++].pData) = (s64)CamOsStrtoll(pBuf, &pEndPtr, 0);
                                        jumpLen                                 = 4;
                                        break;
                                    case 'u': // llu
                                        *((u64 *)pDataArray[outBufIdx++].pData) =
                                            (u64)CamOsStrtoull(pBuf, &pEndPtr, 10);
                                        jumpLen = 4;
                                        break;
                                    case 'x': // llx
                                    case 'X': // llX
                                        *((u64 *)pDataArray[outBufIdx++].pData) =
                                            (u64)CamOsStrtoull(pBuf, &pEndPtr, 16);
                                        jumpLen = 4;
                                        break;
                                    default:
                                        wrongFmtLen = 4;
                                        break;
                                }
                                break;
                            case 'd': // ld
                                *((s32 *)pDataArray[outBufIdx++].pData) = (s32)CamOsStrtol(pBuf, &pEndPtr, 10);
                                jumpLen                                 = 3;
                                break;
                            case 'i': // li
                                *((s32 *)pDataArray[outBufIdx++].pData) = (s32)CamOsStrtol(pBuf, &pEndPtr, 0);
                                jumpLen                                 = 3;
                                break;
                            case 'u': // lu
                                *((u32 *)pDataArray[outBufIdx++].pData) = (u32)CamOsStrtoul(pBuf, &pEndPtr, 10);
                                jumpLen                                 = 3;
                                break;
                            case 'x': // lx
                            case 'X': // lX
                                *((u32 *)pDataArray[outBufIdx++].pData) = (u32)CamOsStrtoull(pBuf, &pEndPtr, 16);
                                jumpLen                                 = 3;
                                break;
                            default:
                                wrongFmtLen = 3;
                                break;
                        }
                        break;
                    case 'h':
                        switch (*(pFmt + 2))
                        {
                            case 'h':
                                switch (*(pFmt + 3))
                                {
                                    case 'd': // hhd
                                        *((s8 *)pDataArray[outBufIdx++].pData) = (s8)CamOsStrtol(pBuf, &pEndPtr, 10);
                                        jumpLen                                = 4;
                                        break;
                                    case 'i': // hhi
                                        *((s8 *)pDataArray[outBufIdx++].pData) = (s8)CamOsStrtol(pBuf, &pEndPtr, 0);
                                        jumpLen                                = 4;
                                        break;
                                    case 'u': // hhu
                                        *((u8 *)pDataArray[outBufIdx++].pData) = (u8)CamOsStrtoul(pBuf, &pEndPtr, 10);
                                        jumpLen                                = 4;
                                        break;
                                    case 'x': // hhx
                                    case 'X': // hhX
                                        *((u8 *)pDataArray[outBufIdx++].pData) = (u8)CamOsStrtoul(pBuf, &pEndPtr, 16);
                                        jumpLen                                = 4;
                                        break;
                                    default:
                                        wrongFmtLen = 4;
                                        break;
                                }
                                break;
                            case 'd': // hd
                                *((s16 *)pDataArray[outBufIdx++].pData) = (s16)CamOsStrtol(pBuf, &pEndPtr, 10);
                                jumpLen                                 = 3;
                                break;
                            case 'i': // hi
                                *((s16 *)pDataArray[outBufIdx++].pData) = (s16)CamOsStrtol(pBuf, &pEndPtr, 0);
                                jumpLen                                 = 3;
                                break;
                            case 'u': // hu
                                *((u16 *)pDataArray[outBufIdx++].pData) = (u16)CamOsStrtoul(pBuf, &pEndPtr, 10);
                                jumpLen                                 = 3;
                                break;
                            case 'x': // hx
                            case 'X': // hX
                                *((u16 *)pDataArray[outBufIdx++].pData) = (u16)CamOsStrtoul(pBuf, &pEndPtr, 16);
                                jumpLen                                 = 3;
                                break;
                            default:
                                wrongFmtLen = 3;
                                break;
                        }
                        break;
                    case 'd':
                        *((s32 *)pDataArray[outBufIdx++].pData) = (s32)CamOsStrtol(pBuf, &pEndPtr, 10);
                        jumpLen                                 = 2;
                        break;
                    case 'i':
                        *((s32 *)pDataArray[outBufIdx++].pData) = (s32)CamOsStrtol(pBuf, &pEndPtr, 0);
                        jumpLen                                 = 2;
                        break;
                    case 'x':
                    case 'X':
                        *((u32 *)pDataArray[outBufIdx++].pData) = (u32)CamOsStrtoul(pBuf, &pEndPtr, 16);
                        jumpLen                                 = 2;
                        break;
                    case 'o':
                        *((s32 *)pDataArray[outBufIdx++].pData) = (s32)CamOsStrtol(pBuf, &pEndPtr, 8);
                        jumpLen                                 = 2;
                        break;
                    case 'u':
                        *((u32 *)pDataArray[outBufIdx++].pData) = (u32)CamOsStrtoul(pBuf, &pEndPtr, 10);
                        jumpLen                                 = 2;
                        break;
                    case 'f':
                        if (pDataArray[outBufIdx].nSize == sizeof(double))
                        {
                            *((double *)pDataArray[outBufIdx++].pData) = strtod(pBuf, &pEndPtr);
                        }
                        else
                        {
                            *((float *)pDataArray[outBufIdx++].pData) = strtof(pBuf, &pEndPtr);
                        }
                        jumpLen = 2;
                        break;
                    case 'c':
                        *((char *)pDataArray[outBufIdx++].pData) = *pBuf;
                        pBuf++;
                        jumpLen = 2;
                        break;
                    case 's':
                        pToken = pBuf;
                        pBuf   = _CamOsSkipString(pBuf, pBufEnd);
                        if (pDataArray[outBufIdx].nSize <= (pBuf - pToken))
                        {
                            strCopyLen = (pDataArray[outBufIdx].nSize - 1);
                        }
                        else
                        {
                            strCopyLen = (pBuf - pToken);
                        }
                        strncpy((char *)pDataArray[outBufIdx].pData, pToken, strCopyLen);
                        *((char *)pDataArray[outBufIdx].pData + strCopyLen) = '\0';
                        outBufIdx++;
                        jumpLen = 2;
                        break;
                    case '*':
                        pBuf    = _CamOsSkipString(pBuf, pBufEnd);
                        jumpLen = 2;
                        break;
                    default:
                        wrongFmtLen = 2;
                        break;
                }

                if (jumpLen == 0)
                {
                    switch (wrongFmtLen)
                    {
                        case 2:
                            CamOsPrintf("%s: Not Support format: %c%c\n", __FUNCTION__, *pFmt, *(pFmt + 1));
                            break;
                        case 3:
                            CamOsPrintf("%s: Not Support format: %c%c%c\n", __FUNCTION__, *pFmt, *(pFmt + 1),
                                        *(pFmt + 2));
                            break;
                        case 4:
                            CamOsPrintf("%s: Not Support format: %c%c%c%c\n", __FUNCTION__, *pFmt, *(pFmt + 1),
                                        *(pFmt + 2), *(pFmt + 3));
                            break;
                        default:
                            break;
                    }
                    return outBufIdx;
                }
                if (pEndPtr)
                {
                    pBuf = (const char *)pEndPtr;
                }
                pFmt += jumpLen;
                pBuf = _CamOsSkipSpace(pBuf, pBufEnd);
                break;
            case ' ':
            case '\n':
            case '\r':
            case '\v':
            case '\f':
                pFmt = _CamOsSkipSpace(pFmt, pFmtEnd);
                break;
            default:
                pToken = pFmt;
                pFmt   = _CamOsSkipString(pFmt + 1, pFmtEnd);
                if (strncmp(pBuf, pToken, pFmt - pToken))
                {
                    return outBufIdx;
                }
                else
                {
                    pBuf += (pFmt - pToken);
                    pBuf = _CamOsSkipSpace(pBuf, pBufEnd);
                }
                break;
        }
    }

    return outBufIdx;
}

s32 CamOsExtractDataFromStdin(const char *szFmt, CamOsExtractData_t *pDataArray, int nOutParamNum)
{
    char szCommandBuf[128];

    _CamOsGetString(szCommandBuf, sizeof(szCommandBuf), 1);
    return CamOsExtractDataFromBuf(szCommandBuf, szFmt, pDataArray, nOutParamNum);
}

s32 CamOsGetChar(void)
{
    return getchar();
}

s32 CamOsSprintf(char *szBuf, const char *szFmt, ...)
{
    va_list tArgs;
    s32     i;

    va_start(tArgs, szFmt);
    i = vsprintf(szBuf, szFmt, tArgs);
    va_end(tArgs);

    if (i < 0)
        CamOsPrintf("CamOsSscanf return %d\n", i);

    return i;
}

s32 CamOsSnprintf(char *szBuf, u32 nSize, const char *szFmt, ...)
{
    va_list tArgs;
    s32     i;

    va_start(tArgs, szFmt);
    i = vsnprintf(szBuf, nSize, szFmt, tArgs);
    va_end(tArgs);

    if (i < 0)
        CamOsPrintf("CamOsSscanf return %d\n", i);

    return i;
}

s32 CamOsVsnprintf(char *szBuf, u32 nSize, const char *szFmt, __builtin_va_list tArgp)
{
    return vsnprintf(szBuf, nSize, szFmt, tArgp);
}

void CamOsHexdump(void *pPtr, u32 nSize)
{
    unsigned long i;
    int           cx         = 0;
    char          szLine[96] = {0};
    unsigned long scan_start = 0;
    unsigned long scan_end   = 0;

    scan_start = CAM_OS_ALIGN_DOWN((unsigned long)pPtr, 16);
    scan_end   = CAM_OS_ALIGN_UP((unsigned long)pPtr + nSize, 16);

#if (__SIZEOF_POINTER__ == 8)
#define HEXDUMP_GLYPH_OFFSET 71
    CamOsPrintf(
        "\n      Address       00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F\n"
        "--------------------------------------------------------------------\n");
#else
#define HEXDUMP_GLYPH_OFFSET 63
    CamOsPrintf(
        "\n  Address   00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F\n"
        "------------------------------------------------------------\n");
#endif

    for (i = scan_start; i < scan_end; i++)
    {
        if (i % 16 == 0)
        {
            cx = 0;
#if (__SIZEOF_POINTER__ == 8)
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, "0x%016llX ", (u64)(uintptr_t)i);
#else
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, "0x%08X ", (u32)(uintptr_t)i);
#endif
        }
        if (i % 8 == 0)
        {
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, " ");
        }

        if (i >= (unsigned long)pPtr && i < (unsigned long)pPtr + nSize)
        {
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, "%02X ", *(unsigned char *)i);

            if (*(unsigned char *)i >= ' ' && *(unsigned char *)i <= '~')
            {
                szLine[i % 16 + HEXDUMP_GLYPH_OFFSET] = *(unsigned char *)i;
            }
            else
            {
                szLine[i % 16 + HEXDUMP_GLYPH_OFFSET] = '.';
            }
        }
        else
        {
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, "   ");
            szLine[i % 16 + HEXDUMP_GLYPH_OFFSET] = ' ';
        }

        if (i % 16 == 15)
        {
            szLine[HEXDUMP_GLYPH_OFFSET - 3]  = ' ';
            szLine[HEXDUMP_GLYPH_OFFSET - 2]  = ' ';
            szLine[HEXDUMP_GLYPH_OFFSET - 1]  = '|';
            szLine[HEXDUMP_GLYPH_OFFSET + 16] = '|';
            szLine[HEXDUMP_GLYPH_OFFSET + 17] = 0;
            CamOsPrintf("%s\n", szLine);
        }
    }
    CamOsPrintf("\n");
}

void CamOsMsSleep(u32 nMsec)
{
#define DIV_ROUND_UP(n, d) (((n) + (d)-1) / (d))
#define MS_SLEEP_ACCURACY  10
    usleep((useconds_t)DIV_ROUND_UP(nMsec, MS_SLEEP_ACCURACY) * MS_SLEEP_ACCURACY * 1000);
}

u32 CamOsMsSleepInterruptible(u32 nMsec)
{
#define DIV_ROUND_UP(n, d) (((n) + (d)-1) / (d))
#define MS_SLEEP_ACCURACY  10
    usleep((useconds_t)DIV_ROUND_UP(nMsec, MS_SLEEP_ACCURACY) * MS_SLEEP_ACCURACY * 1000);
    return 0;
}

void CamOsUsSleep(u32 nUsec)
{
    usleep((useconds_t)nUsec);
}

void CamOsMsDelay(u32 nMsec)
{
    CamOsTimespec_t tTvStart = {0}, tTvEnd = {0};
    CamOsGetMonotonicTime(&tTvStart);
    do
    {
        CamOsGetMonotonicTime(&tTvEnd);
    } while (CamOsTimeDiff(&tTvStart, &tTvEnd, CAM_OS_TIME_DIFF_MS) < nMsec);
}

void CamOsUsDelay(u32 nUsec)
{
    CamOsTimespec_t tTvStart = {0}, tTvEnd = {0};
    CamOsGetMonotonicTime(&tTvStart);
    do
    {
        CamOsGetMonotonicTime(&tTvEnd);
    } while (CamOsTimeDiff(&tTvStart, &tTvEnd, CAM_OS_TIME_DIFF_US) < nUsec);
}

void CamOsGetTimeOfDay(CamOsTimespec_t *ptRes)
{
    struct timeval tTV;
    if (ptRes)
    {
        gettimeofday(&tTV, NULL);
        ptRes->nSec     = tTV.tv_sec;
        ptRes->nNanoSec = tTV.tv_usec * 1000;
    }
}

void CamOsSetTimeOfDay(const CamOsTimespec_t *ptRes)
{
    struct timeval tTV;
    if (ptRes)
    {
        tTV.tv_sec  = ptRes->nSec;
        tTV.tv_usec = ptRes->nNanoSec / 1000;
        settimeofday(&tTV, NULL);
    }
}

void CamOsGetMonotonicTime(CamOsTimespec_t *ptRes)
{
    struct timespec tTs;
    if (ptRes)
    {
        clock_gettime(CLOCK_MONOTONIC, &tTs);
        ptRes->nSec     = tTs.tv_sec;
        ptRes->nNanoSec = tTs.tv_nsec;
    }
}

u64 CamOsGetTaskSchedRunTime(void)
{
    struct timespec tTs;

    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &tTs);
    return (u64)tTs.tv_sec * 1000000000 + tTs.tv_nsec;
}

s64 CamOsTimeDiff(CamOsTimespec_t *ptStart, CamOsTimespec_t *ptEnd, CamOsTimeDiffUnit_e eUnit)
{
    if (ptStart && ptEnd)
    {
        switch (eUnit)
        {
            case CAM_OS_TIME_DIFF_SEC:
                return (s64)ptEnd->nSec - ptStart->nSec;
            case CAM_OS_TIME_DIFF_MS:
                return ((s64)ptEnd->nSec - ptStart->nSec) * 1000 + ((s64)ptEnd->nNanoSec - ptStart->nNanoSec) / 1000000;
            case CAM_OS_TIME_DIFF_US:
                return ((s64)ptEnd->nSec - ptStart->nSec) * 1000000 + ((s64)ptEnd->nNanoSec - ptStart->nNanoSec) / 1000;
            case CAM_OS_TIME_DIFF_NS:
                return ((s64)ptEnd->nSec - ptStart->nSec) * 1000000000 + ((s64)ptEnd->nNanoSec - ptStart->nNanoSec);
            default:
                return 0;
        }
    }
    else
        return 0;
}

u64 CamOsGetTimeInMs(void)
{
    struct timespec tTime;
    clock_gettime(CLOCK_MONOTONIC, &tTime);
    return (u64)tTime.tv_sec * 1000 + CamOsMathDivU64((u64)tTime.tv_nsec, 1000000, NULL);
}

u64 CamOsGetTimeInUs(void)
{
    struct timespec tTime;
    clock_gettime(CLOCK_MONOTONIC, &tTime);
    return (u64)tTime.tv_sec * 1000000 + CamOsMathDivU64((u64)tTime.tv_nsec, 1000, NULL);
}

u64 CamOsGetJiffies(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u32 CamOsGetHz(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u64 CamOsJiffiesToMs(u64 nJiffies)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u64 CamOsJiffiesToNs(u64 nJiffies)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u64 CamOsMsToJiffies(u64 nMsec)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u64 CamOsNsToJiffies(u64 nNsec)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u64 CamOsJiffiesDiff(u64 nStart, u64 nEnd)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

static void _CamOsThreadEntry(void *pEntryData)
{
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)pEntryData;

    ptTaskHandle->nPid = CamOsThreadGetID();
    pthread_mutex_lock(&_gtThreadListLock);
    CAM_OS_LIST_ADD_TAIL(&(ptTaskHandle->tList), &_gtThreadList);
    pthread_mutex_unlock(&_gtThreadListLock);
    CamOsTsemUp(&ptTaskHandle->tEntryIn);

    if (ptTaskHandle->pfnEntry)
    {
        ptTaskHandle->pfnEntry(ptTaskHandle->pArg);
    }
}

CamOsRet_e CamOsThreadCreate(CamOsThread *ptThread, CamOsThreadAttrb_t *ptAttrb, void *(*pfnStartRoutine)(void *),
                             void *pArg)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = NULL;
    struct sched_param            tSched;
    pthread_attr_t                tAttr;
    s32                           nNiceVal = 0;

    *ptThread = NULL;
    do
    {
        ptTaskHandle = _CAM_OS_MEM_CALLOC(sizeof(CamOsThreadHandleLinuxUser_t), 1);
        if (!ptTaskHandle)
        {
            CAM_OS_WARN("alloc handle fail");
            eRet = CAM_OS_ALLOCMEM_FAIL;
            break;
        }

        CAM_OS_INIT_LIST_HEAD(&ptTaskHandle->tList);
        ptTaskHandle->pfnEntry    = pfnStartRoutine;
        ptTaskHandle->pArg        = pArg;
        ptTaskHandle->nPid        = 0;
        ptTaskHandle->nShouldStop = 0;
        CamOsTsemInit(&ptTaskHandle->tEntryIn, 0);

        if (ptAttrb != NULL)
        {
            do
            {
                pthread_attr_init(&tAttr);

                // Set SCHED_RR priority before thread created.
                if ((ptAttrb->nPriority > 70) && (ptAttrb->nPriority <= 100))
                {
                    pthread_attr_getschedparam(&tAttr, &tSched);
                    pthread_attr_setinheritsched(&tAttr, PTHREAD_EXPLICIT_SCHED);
                    pthread_attr_setschedpolicy(&tAttr, SCHED_RR);
                    if (ptAttrb->nPriority < 95) // nPriority 71~94 mapping to Linux PrioRT 1~94
                        tSched.sched_priority = (ptAttrb->nPriority - 71) * 93 / 23 + 1;
                    else // nPriority 95~99 mapping to Linux PrioRT 95~99
                        tSched.sched_priority = (ptAttrb->nPriority < 100) ? ptAttrb->nPriority : 99;
                    if (0 != pthread_attr_setschedparam(&tAttr, &tSched))
                    {
                        CAM_OS_WARN("set priority fail");
                        eRet = CAM_OS_FAIL;
                        break;
                    }
                }

                if (0 != ptAttrb->nStackSize)
                {
                    if (0 != pthread_attr_setstacksize(&tAttr, (size_t)ptAttrb->nStackSize))
                    {
                        eRet = CAM_OS_FAIL;
                        CAM_OS_WARN("set stack size fail");
                        break;
                    }
                }
                if (0 != pthread_create(&ptTaskHandle->tThreadHandle, &tAttr, (void *)_CamOsThreadEntry, ptTaskHandle))
                {
                    eRet = CAM_OS_FAIL;
                    CAM_OS_WARN("create thread fail");
                }
            } while (0);
            pthread_attr_destroy(&tAttr);
        }
        else
        {
            if (0 != pthread_create(&ptTaskHandle->tThreadHandle, NULL, (void *)_CamOsThreadEntry, ptTaskHandle))
            {
                eRet = CAM_OS_FAIL;
                CAM_OS_WARN("create thread fail");
            }
        }

        if (eRet != CAM_OS_OK)
        {
            break;
        }

        if (ptAttrb && ptAttrb->szName)
        {
            CamOsThreadSetName((CamOsThread *)ptTaskHandle, ptAttrb->szName);
        }

        // Set SCHED_OTHER priority after thread created.
        if (ptAttrb && (ptAttrb->nPriority > 0) && (ptAttrb->nPriority <= 70))
        {
            if (CamOsTsemTimedDown(&ptTaskHandle->tEntryIn, 1000) == CAM_OS_OK && ptTaskHandle->nPid != 0)
            {
                if (ptAttrb->nPriority <= 50)
                {
                    nNiceVal = 19 - ptAttrb->nPriority * 19 / 50;
                }
                else
                {
                    nNiceVal = 50 - ptAttrb->nPriority;
                }

                setpriority(PRIO_PROCESS, ptTaskHandle->nPid, nNiceVal);
            }
            else
            {
                CAM_OS_WARN("set priority fail");
            }
        }

        *ptThread = (CamOsThread *)ptTaskHandle;
    } while (0);

    if (!*ptThread)
    {
        if (ptTaskHandle)
        {
            _CAM_OS_MEM_RELEASE(ptTaskHandle);
        }
    }

    // coverity[leaked_storage]
    return eRet;
}

CamOsRet_e CamOsThreadChangePriority(CamOsThread tThread, u32 nPriority)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)tThread;
    struct sched_param            tSched       = {.sched_priority = 0};
    s32                           nNiceVal     = 0;

    if (ptTaskHandle && (nPriority >= 0) && (nPriority <= 70))
    {
        nPriority = nPriority ? nPriority : 50;
        if (nPriority <= 50)
        {
            nNiceVal = 19 - nPriority * 19 / 50;
        }
        else
        {
            nNiceVal = 50 - nPriority;
        }

        setpriority(PRIO_PROCESS, ptTaskHandle->nPid, nNiceVal);
        tSched.sched_priority = 0;
        if (pthread_setschedparam(ptTaskHandle->tThreadHandle, SCHED_OTHER, &tSched) != 0)
        {
            CAM_OS_WARN("set priority fail");
            eRet = CAM_OS_FAIL;
        }
    }
    else if (ptTaskHandle && (nPriority > 70) && (nPriority <= 100))
    {
        if (nPriority < 95) // nPriority 71~94 mapping to Linux PrioRT 1~94
            tSched.sched_priority = (nPriority - 71) * 93 / 23 + 1;
        else // nPriority 95~99 mapping to Linux PrioRT 95~99
            tSched.sched_priority = (nPriority < 100) ? nPriority : 99;
        if (pthread_setschedparam(ptTaskHandle->tThreadHandle, SCHED_RR, &tSched) != 0)
        {
            CAM_OS_WARN("set priority fail");
            eRet = CAM_OS_FAIL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsThreadChangePriorityByPid(u32 pid, u32 nPriority)
{
    CamOsRet_e eRet = CAM_OS_OK;
    struct sched_param tSched   = {.sched_priority = 0};
    s32                nNiceVal = 0;

    if (nPriority >= 0 && nPriority <= 70)
    {
        nPriority = nPriority ? nPriority : 50;
        if (nPriority <= 50)
        {
            nNiceVal = 19 - nPriority * 19 / 50;
        }
        else
        {
            nNiceVal = 50 - nPriority;
        }

        setpriority(PRIO_PROCESS, pid, nNiceVal);
        tSched.sched_priority = 0;
        if (sched_setscheduler(pid, SCHED_OTHER, &tSched) != 0)
        {
            CAM_OS_WARN("set priority fail");
            eRet = CAM_OS_FAIL;
        }
    }
    else if (nPriority > 70 && nPriority <= 100)
    {
        if (nPriority < 95) // nPriority 71~94 mapping to Linux PrioRT 1~94
            tSched.sched_priority = (nPriority - 71) * 93 / 23 + 1;
        else // nPriority 95~99 mapping to Linux PrioRT 95~99
            tSched.sched_priority = (nPriority < 100) ? nPriority : 99;
        if (sched_setscheduler(pid, SCHED_RR, &tSched) != 0)
        {
            CAM_OS_WARN("set priority fail");
            eRet = CAM_OS_FAIL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsThreadSetAffinity(CamOsThread tThread, const CamOsCpuMask_t *ptMask)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)tThread;
    cpu_set_t                     mask;
    int                           i = 0;
    int                           syscallres;

    if (ptTaskHandle)
    {
        CPU_ZERO(&mask);

        for (i = 0; i < (sizeof(CamOsCpuMask_t) * 8); i++)
        {
            if (CAM_OS_TEST_BIT(i, (unsigned long *)ptMask))
            {
                CPU_SET(i, &mask);
            }
        }
        syscallres = syscall(__NR_sched_setaffinity, ptTaskHandle->nPid, sizeof(mask), &mask);
        if (syscallres)
        {
            CAM_OS_WARN("set affinity fail");
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsThreadSetAffinityByPid(u32 pid, const CamOsCpuMask_t *ptMask)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("no implement!\n");
    return eRet;
}

CamOsRet_e CamOsThreadSchedule(u8 bInterruptible, u32 nMsec)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    eRet = CAM_OS_FAIL;
    return eRet;
}

CamOsRet_e CamOsThreadWakeUp(CamOsThread tThread)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    eRet                                       = CAM_OS_FAIL;
    return eRet;
}

CamOsRet_e CamOsThreadJoin(CamOsThread tThread)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)tThread;
    if (ptTaskHandle)
    {
        ptTaskHandle->nShouldStop = 1;
        if (ptTaskHandle->tThreadHandle)
        {
            pthread_join(ptTaskHandle->tThreadHandle, NULL);
        }
        pthread_mutex_lock(&_gtThreadListLock);
        CAM_OS_LIST_DEL(&ptTaskHandle->tList);
        pthread_mutex_unlock(&_gtThreadListLock);
        CamOsTsemDeinit(&ptTaskHandle->tEntryIn);
        _CAM_OS_MEM_RELEASE(ptTaskHandle);
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsThreadStop(CamOsThread tThread)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadJoin(tThread);
    return eRet;
}

CamOsRet_e CamOsThreadShouldStop(void)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle;
    struct CamOsListHead_t *      ptPos, *ptQ;
    s32                           nCurPid = syscall(__NR_gettid);

    pthread_mutex_lock(&_gtThreadListLock);
    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtThreadList)
    {
        ptTaskHandle = CAM_OS_LIST_ENTRY(ptPos, CamOsThreadHandleLinuxUser_t, tList);

        if (ptTaskHandle->nPid == nCurPid)
        {
            if (!ptTaskHandle->nShouldStop)
                eRet = CAM_OS_FAIL;
            break;
        }
    }
    pthread_mutex_unlock(&_gtThreadListLock);
    return eRet;
}

CamOsRet_e CamOsThreadSetName(CamOsThread tThread, const char *szName)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)tThread;
    if (ptTaskHandle && ptTaskHandle->tThreadHandle)
    {
        if (strlen(szName) >= 16) // Linux limitation
            return CAM_OS_PARAM_ERR;
#if   defined(__GLIBC__) && defined(__GLIBC_PREREQ) && __GLIBC_PREREQ(2, 12)
        if (pthread_setname_np(ptTaskHandle->tThreadHandle, szName) != 0)
        {
            eRet = CAM_OS_PARAM_ERR;
        }
#else
        if (ptTaskHandle->tThreadHandle == pthread_self())
        {
            if (prctl(PR_SET_NAME, szName) != 0)
                eRet = CAM_OS_PARAM_ERR;
        }
        else
        {
            CAM_OS_WARN("not support set by other thread (in uclibc?)");
        }
#endif
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }

    return eRet;
}

CamOsRet_e CamOsThreadGetName(CamOsThread tThread, char *szName, u32 nLen)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)tThread;
    if (szName)
    {
        if (nLen < 16) // Linux limitation
            return CAM_OS_PARAM_ERR;
        if (ptTaskHandle && ptTaskHandle->tThreadHandle)
        {
            if (pthread_getname_np(ptTaskHandle->tThreadHandle, szName, nLen) != 0)
            {
                eRet = CAM_OS_PARAM_ERR;
            }
        }
        else
        {
            if (pthread_getname_np(pthread_self(), szName, nLen) != 0)
            {
                eRet = CAM_OS_PARAM_ERR;
            }
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

s32 CamOsThreadGetID(void)
{
    return syscall(__NR_gettid);
}

s32 CamOsThreadGetPID(void)
{
    return syscall(__NR_getpid);
}

void CamOsCpumaskSetCpu(unsigned int cpu, CamOsCpuMask_t *mask)
{
    CAM_OS_SET_BIT(cpu, mask);
}

void CamOsCpumaskSetAll(CamOsCpuMask_t *mask)
{
    memset(mask, 0xFF, sizeof(CamOsCpuMask_t));
}

void CamOsCpumaskClearCpu(int cpu, CamOsCpuMask_t *mask)
{
    CAM_OS_CLEAR_BIT(cpu, mask);
}

void CamOsCpumaskClearAll(CamOsCpuMask_t *mask)
{
    memset(mask, 0, sizeof(CamOsCpuMask_t));
}

CamOsRet_e CamOsCpumaskGetOnline(CamOsCpuMask_t *mask)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    eRet                     = CAM_OS_FAIL;
    return eRet;
}


CamOsRet_e CamOsMutexInit(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsMutexLU_t *ptHandle = _CAM_OS_MEM_CALLOC_ATOMIC(sizeof(CamOsMutexLU_t), 1);
    if (ptHandle)
    {
        if (0 != pthread_mutex_init(&ptHandle->tMutex, NULL))
        {
            CAM_OS_WARN("init fail");
            _CAM_OS_MEM_RELEASE(ptHandle);
            *ptMutex = NULL;
            eRet     = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
            *ptMutex          = ptHandle;
        }
    }
    else
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsMutexDestroy(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)*ptMutex;
    if (ptHandle)
    {
        if (0 != pthread_mutex_destroy(&ptHandle->tMutex))
        {
            CAM_OS_WARN("destroy fail");
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = 0;
            _CAM_OS_MEM_RELEASE(*ptMutex);
            *ptMutex = NULL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsMutexLock(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)*ptMutex;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Mutex may not initialized before use\n");
    }

    if (0 != pthread_mutex_lock(&ptHandle->tMutex))
    {
        CAM_OS_WARN("lock fail");
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsMutexTryLock(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    s32             nErr     = 0;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)*ptMutex;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Mutex may not initialized before use\n");
    }

    nErr = pthread_mutex_trylock(&ptHandle->tMutex);
    if (0 != nErr)
    {
        if (nErr == EBUSY)
        {
            eRet = CAM_OS_RESOURCE_BUSY;
        }
        else
        {
            CAM_OS_WARN("trylock fail");
            eRet = CAM_OS_FAIL;
        }
    }
    return eRet;
}

CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)*ptMutex;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Mutex may not initialized before use\n");
    }

    if (0 != pthread_mutex_unlock(&ptHandle->tMutex))
    {
        CAM_OS_WARN("unlock fail");
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsTsemInit(CamOsTsem_t *ptTsem, u32 nVal)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = _CAM_OS_MEM_CALLOC_ATOMIC(sizeof(CamOsTsemLU_t), 1);
    if (ptHandle)
    {
        if (0 != sem_init(&ptHandle->tSem, 1, nVal))
        {
            CAM_OS_WARN("init fail");
            CamOsPrintf("err: %d\n", errno);
            _CAM_OS_MEM_RELEASE(ptHandle);
            *ptTsem = NULL;
            eRet    = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
            *ptTsem           = ptHandle;
        }
    }
    else
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsTsemDeinit(CamOsTsem_t *ptTsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)*ptTsem;
    if (ptHandle)
    {
        if (0 != sem_destroy(&ptHandle->tSem))
        {
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = 0;
            _CAM_OS_MEM_RELEASE(*ptTsem);
            *ptTsem = NULL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

void CamOsTsemUp(CamOsTsem_t *ptTsem)
{
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)*ptTsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Semaphore may not initialized before use\n");
    }
    sem_post(&ptHandle->tSem);
}

void CamOsTsemDown(CamOsTsem_t *ptTsem)
{
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)*ptTsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Semaphore may not initialized before use\n");
    }
    while (0 != sem_wait(&ptHandle->tSem) && errno == EINTR)
    {
    }
}

CamOsRet_e CamOsTsemDownInterruptible(CamOsTsem_t *ptTsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)*ptTsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Semaphore may not initialized before use\n");
    }

    if (0 != sem_wait(&ptHandle->tSem))
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsTsemTimedDown(CamOsTsem_t *ptTsem, u32 nMsec)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t * ptHandle = (CamOsTsemLU_t *)*ptTsem;
    struct timespec tFinalTime;
    s64             nNanoDelay = 0;
    s32             nRet       = 0;

    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Semaphore may not initialized before use\n");
    }

    if (clock_gettime(CLOCK_REALTIME, &tFinalTime) == -1)
        CAM_OS_WARN("clock_gettime fail");

    nNanoDelay = (nMsec * 1000000LL) + tFinalTime.tv_nsec;
    tFinalTime.tv_sec += (nNanoDelay / 1000000000LL);
    tFinalTime.tv_nsec = nNanoDelay % 1000000000LL;

    do
    {
        nRet = sem_timedwait(&ptHandle->tSem, &tFinalTime);
    } while (0 != nRet && errno == EINTR);

    if (0 != nRet)
    {
        if (errno == ETIMEDOUT)
        {
            eRet = CAM_OS_TIMEOUT;
        }
        else
        {
            CAM_OS_WARN("down fail");
            eRet = CAM_OS_FAIL;
        }
    }
    return eRet;
}

CamOsRet_e CamOsTsemTryDown(CamOsTsem_t *ptTsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)*ptTsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Semaphore may not initialized before use\n");
    }

    if (0 != sem_trywait(&ptHandle->tSem))
    {
        if (errno == EAGAIN)
        {
            eRet = CAM_OS_RESOURCE_BUSY;
        }
        else
        {
            CAM_OS_WARN("down fail");
            eRet = CAM_OS_FAIL;
        }
    }
    return eRet;
}

CamOsRet_e CamOsRwsemInit(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = _CAM_OS_MEM_CALLOC_ATOMIC(sizeof(CamOsRwsemLU_t), 1);
    if (ptHandle)
    {
        if (0 != pthread_rwlock_init(&ptHandle->tRwsem, NULL))
        {
            CAM_OS_WARN("init fail");
            _CAM_OS_MEM_RELEASE(ptHandle);
            *ptRwsem = NULL;
            eRet     = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
            *ptRwsem          = ptHandle;
        }
    }
    else
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsRwsemDeinit(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    if (ptHandle)
    {
        if (0 != pthread_rwlock_destroy(&ptHandle->tRwsem))
        {
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = 0;
            _CAM_OS_MEM_RELEASE(*ptRwsem);
            *ptRwsem = NULL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

void CamOsRwsemUpRead(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("RW_Semaphore may not initialized before use\n");
    }
    pthread_rwlock_unlock(&ptHandle->tRwsem);
}

void CamOsRwsemUpWrite(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("RW_Semaphore may not initialized before use\n");
    }
    pthread_rwlock_unlock(&ptHandle->tRwsem);
}

void CamOsRwsemDownRead(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("RW_Semaphore may not initialized before use\n");
    }
    pthread_rwlock_rdlock(&ptHandle->tRwsem);
}

void CamOsRwsemDownWrite(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("RW_Semaphore may not initialized before use\n");
    }
    pthread_rwlock_wrlock(&ptHandle->tRwsem);
}

CamOsRet_e CamOsRwsemTryDownRead(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    s32             nErr;

    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("RW_Semaphore may not initialized before use\n");
    }

    nErr = pthread_rwlock_tryrdlock(&ptHandle->tRwsem);
    if (0 != nErr)
    {
        if (nErr == EBUSY)
        {
            eRet = CAM_OS_RESOURCE_BUSY;
        }
        else
        {
            CAM_OS_WARN("lock fail");
            eRet = CAM_OS_FAIL;
        }
    }
    return eRet;
}

CamOsRet_e CamOsRwsemTryDownWrite(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)*ptRwsem;
    s32             nErr;

    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("RW_Semaphore may not initialized before use\n");
    }

    nErr = pthread_rwlock_trywrlock(&ptHandle->tRwsem);
    if (0 != nErr)
    {
        if (nErr == EBUSY)
        {
            eRet = CAM_OS_RESOURCE_BUSY;
        }
        else
        {
            CAM_OS_WARN("lock fail");
            eRet = CAM_OS_FAIL;
        }
    }
    return eRet;
}

CamOsRet_e CamOsSpinInit(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = _CAM_OS_MEM_CALLOC_ATOMIC(sizeof(CamOsSpinlockLU_t), 1);
    if (ptHandle)
    {
        if (0 != pthread_spin_init(&ptHandle->tLock, 0))
        {
            _CAM_OS_MEM_RELEASE(ptHandle);
            *ptSpinlock = NULL;
            eRet        = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
            *ptSpinlock       = ptHandle;
        }
    }
    else
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsSpinDeinit(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)*ptSpinlock;
    if (ptHandle)
    {
        pthread_spin_destroy(&ptHandle->tLock);
        ptHandle->nInited = 0;
        _CAM_OS_MEM_RELEASE(*ptSpinlock);
        *ptSpinlock = NULL;
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsSpinLock(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)*ptSpinlock;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Spinlock may not initialized before use\n");
    }

    if (0 != pthread_spin_lock(&ptHandle->tLock))
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsSpinUnlock(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)*ptSpinlock;
    if (!ptHandle || ptHandle->nInited != INIT_MAGIC_NUM)
    {
        CamOsCallStack();
        CamOsPanic("Spinlock may not initialized before use\n");
    }

    if (0 != pthread_spin_unlock(&ptHandle->tLock))
    {
        eRet = CAM_OS_FAIL;
    }
    return eRet;
}

CamOsRet_e CamOsSpinLockIrqSave(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    return CamOsSpinLock(ptSpinlock);
    return eRet;
}

CamOsRet_e CamOsSpinUnlockIrqRestore(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    return CamOsSpinUnlock(ptSpinlock);
    return eRet;
}

static CamOsWork_t *_CamOsWorkDeQueue(CamOsWorkQueuePriv_t *ptWorkQueuePriv)
{
    u32          i          = 0;
    u64          serial_max = 0xFFFFFFFFFFFFFFFF;
    CamOsWork_t *ptWork     = NULL;

    // Find oldest immediately work
    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
    for (i = 0; i < ptWorkQueuePriv->nMax; i++)
    {
        if (ptWorkQueuePriv->tWorks[i].eStatus == CAM_OS_WORKQUEUE_WAIT)
        {
            if (ptWorkQueuePriv->tWorks[i].nWorkSerialNum < serial_max)
            {
                serial_max = ptWorkQueuePriv->tWorks[i].nWorkSerialNum;
                ptWork     = &ptWorkQueuePriv->tWorks[i];
            }
        }
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    return ptWork;
}

static void _CmaOsWorkQurueDelayCb(void *nDataAddr)
{
    CamOsWork_t *         tWork           = (CamOsWork_t *)nDataAddr;
    CamOsWorkQueuePriv_t *ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)tWork->pWorkQueue;

    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
    if (tWork->eStatus == CAM_OS_WORKQUEUE_WAIT_DELAY)
    {
        tWork->eStatus = CAM_OS_WORKQUEUE_WAIT;
        ptWorkQueuePriv->nWorkSerialNumMax++;
        tWork->nWorkSerialNum = ptWorkQueuePriv->nWorkSerialNumMax;
    }
    else
    {
        tWork->pfnFunc = NULL;
        CamOsPrintf("%s: work status error (%d)\n", __FUNCTION__, tWork->eStatus);
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    CamOsTimerDelete(&tWork->tTimer);
    CamOsTsemUp(&ptWorkQueuePriv->tTsem);

    return;
}

static void *_CamOsWorkQueueProcThread(void *pArg)
{
    CamOsWork_t *         tWork           = NULL;
    CamOsWorkQueuePriv_t *ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)pArg;

    while (1)
    {
        CamOsRet_e eRet = CamOsTsemTimedDown(&ptWorkQueuePriv->tTsem, 1000);

        if (CamOsAtomicRead(&ptWorkQueuePriv->tReady) == 0)
            break;

        if (eRet == CAM_OS_OK || eRet == CAM_OS_TIMEOUT)
        {
            while (1)
            {
                tWork = _CamOsWorkDeQueue(ptWorkQueuePriv);
                if (tWork)
                {
                    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
                    if (tWork->eStatus == CAM_OS_WORKQUEUE_WAIT)
                    {
                        tWork->eStatus = CAM_OS_WORKQUEUE_EXECUTING;
                    }
                    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

                    if (tWork->pfnFunc)
                    {
                        tWork->pfnFunc(tWork->pData);
                    }

                    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
                    tWork->pfnFunc = NULL;
                    tWork->eStatus = CAM_OS_WORKQUEUE_AVAILABLE;
                    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);
                }
                else
                {
                    break;
                }
            }
        }
        else
        {
            // CamOsPrintf("Wait Unknown\n");
            break;
        }
    }
    return NULL;
}

CamOsRet_e CamOsWorkQueueCreate(CamOsWorkQueue *ptWorkQueue, const char *szName, u32 nMax)
{
    CamOsWorkQueuePriv_t *ptWorkQueuePriv;
    CamOsThreadAttrb_t    tAttr = {0};
    u32                   i     = 0;

    ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)_CAM_OS_MEM_CALLOC(1, sizeof(CamOsWorkQueuePriv_t));
    if (!ptWorkQueuePriv)
    {
        return CAM_OS_ALLOCMEM_FAIL;
    }

    CamOsSpinInit(&ptWorkQueuePriv->tLock);

    // Initialize works
    ptWorkQueuePriv->tWorks = (CamOsWork_t *)_CAM_OS_MEM_CALLOC(1, nMax * sizeof(CamOsWork_t));
    if (!ptWorkQueuePriv->tWorks)
    {
        CamOsSpinDeinit(&ptWorkQueuePriv->tLock);
        _CAM_OS_MEM_RELEASE(ptWorkQueuePriv);
        return CAM_OS_ALLOCMEM_FAIL;
    }

    for (i = 0; i < nMax; i++)
    {
        ptWorkQueuePriv->tWorks[i].pWorkQueue     = ptWorkQueuePriv;
        ptWorkQueuePriv->tWorks[i].nWorkSerialNum = 0;
        ptWorkQueuePriv->tWorks[i].pfnFunc        = NULL;
        ptWorkQueuePriv->tWorks[i].eStatus        = CAM_OS_WORKQUEUE_AVAILABLE;
    }

    ptWorkQueuePriv->nMax              = nMax;
    ptWorkQueuePriv->nWorkSerialNumMax = 0;

    /* Initialize condition wait object*/
    CamOsTsemInit(&ptWorkQueuePriv->tTsem, 0);

    /* Create thread */
    tAttr.szName = (char *)szName;

    CamOsThreadCreate(&(ptWorkQueuePriv->tThread), &tAttr, (void *)_CamOsWorkQueueProcThread, ptWorkQueuePriv);

    CamOsAtomicSet(&ptWorkQueuePriv->tReady, 1);

    *ptWorkQueue = (void *)ptWorkQueuePriv;

    return CAM_OS_OK;
}

CamOsRet_e CamOsWorkQueueCreateExt(CamOsWorkQueue *ptWorkQueue, CamOsThreadAttrb_t *ptAttrb, u32 nMax)
{
    CamOsWorkQueuePriv_t *ptWorkQueuePriv;
    u32                   i = 0;

    ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)_CAM_OS_MEM_CALLOC(1, sizeof(CamOsWorkQueuePriv_t));
    if (!ptWorkQueuePriv)
    {
        return CAM_OS_ALLOCMEM_FAIL;
    }

    CamOsSpinInit(&ptWorkQueuePriv->tLock);

    // Initialize works
    ptWorkQueuePriv->tWorks = (CamOsWork_t *)_CAM_OS_MEM_CALLOC(1, nMax * sizeof(CamOsWork_t));
    if (!ptWorkQueuePriv->tWorks)
    {
        CamOsSpinDeinit(&ptWorkQueuePriv->tLock);
        _CAM_OS_MEM_RELEASE(ptWorkQueuePriv);
        return CAM_OS_ALLOCMEM_FAIL;
    }

    for (i = 0; i < nMax; i++)
    {
        ptWorkQueuePriv->tWorks[i].pWorkQueue     = ptWorkQueuePriv;
        ptWorkQueuePriv->tWorks[i].nWorkSerialNum = 0;
        ptWorkQueuePriv->tWorks[i].pfnFunc        = NULL;
        ptWorkQueuePriv->tWorks[i].eStatus        = CAM_OS_WORKQUEUE_AVAILABLE;
    }

    ptWorkQueuePriv->nMax              = nMax;
    ptWorkQueuePriv->nWorkSerialNumMax = 0;

    /* Initialize condition wait object*/
    CamOsTsemInit(&ptWorkQueuePriv->tTsem, 0);

    CamOsThreadCreate(&(ptWorkQueuePriv->tThread), ptAttrb, (void *)_CamOsWorkQueueProcThread, ptWorkQueuePriv);

    CamOsAtomicSet(&ptWorkQueuePriv->tReady, 1);

    *ptWorkQueue = (void *)ptWorkQueuePriv;

    return CAM_OS_OK;
}

CamOsRet_e CamOsWorkQueueDestroy(CamOsWorkQueue ptWorkQueue)
{
    CamOsWorkQueuePriv_t *ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)ptWorkQueue;
    u32                   i               = 0;

    if (ptWorkQueuePriv)
    {
        CamOsAtomicSet(&ptWorkQueuePriv->tReady, 0);
        CamOsTsemUp(&ptWorkQueuePriv->tTsem);

        CamOsThreadJoin(ptWorkQueuePriv->tThread);

        CamOsTsemDeinit(&ptWorkQueuePriv->tTsem);
        for (i = 0; i < ptWorkQueuePriv->nMax; i++)
        {
            if (ptWorkQueuePriv->tWorks[i].eStatus == CAM_OS_WORKQUEUE_WAIT_DELAY)
            {
                CamOsTimerDeleteSync(&ptWorkQueuePriv->tWorks[i].tTimer);
            }
        }

        CamOsSpinDeinit(&ptWorkQueuePriv->tLock);

        _CAM_OS_MEM_RELEASE(ptWorkQueuePriv->tWorks);
        _CAM_OS_MEM_RELEASE(ptWorkQueuePriv);

        return CAM_OS_OK;
    }
    else
    {
        return CAM_OS_FAIL;
    }
}

CamOsRet_e CamOsWorkQueueAdd(CamOsWorkQueue ptWorkQueue, void (*pfnFunc)(void *), void *pData, u32 nDelay)
{
    CamOsWorkQueuePriv_t *ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)ptWorkQueue;
    CamOsWork_t *         ptWork          = NULL;
    u32                   i               = 0;

    if (!CamOsAtomicRead(&ptWorkQueuePriv->tReady))
        return CAM_OS_FAIL;

    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
    for (i = 0; i < ptWorkQueuePriv->nMax; i++)
    {
        if (ptWorkQueuePriv->tWorks[i].eStatus == CAM_OS_WORKQUEUE_AVAILABLE)
        {
            ptWork = &ptWorkQueuePriv->tWorks[i];
            break;
        }
    }

    if (ptWork)
    {
        ptWork->pfnFunc = pfnFunc;
        ptWork->pData   = pData;

        if (!nDelay)
        {
            ptWork->eStatus = CAM_OS_WORKQUEUE_WAIT;
            ptWorkQueuePriv->nWorkSerialNumMax++;
            ptWork->nWorkSerialNum = ptWorkQueuePriv->nWorkSerialNumMax;
            CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);
            CamOsTsemUp(&ptWorkQueuePriv->tTsem);
        }
        else
        {
            ptWork->eStatus = CAM_OS_WORKQUEUE_WAIT_DELAY;
            CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);
            CamOsTimerInit(&ptWork->tTimer);
            CamOsTimerAdd(&ptWork->tTimer, nDelay, ptWork, _CmaOsWorkQurueDelayCb);
        }

        return CAM_OS_OK;
    }
    else
    {
        CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);
        CamOsPrintf("%s: work exceed max num %d\n", __FUNCTION__, ptWorkQueuePriv->nMax);
        return CAM_OS_FAIL;
    }
}

CamOsRet_e CamOsWorkQueueCancel(CamOsWorkQueue ptWorkQueue, void *pData)
{
    CamOsWorkQueuePriv_t *ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)ptWorkQueue;
    u32                   i               = 0;

    if (!CamOsAtomicRead(&ptWorkQueuePriv->tReady))
        return CAM_OS_FAIL;

    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
    for (i = 0; i < ptWorkQueuePriv->nMax; i++)
    {
        if (ptWorkQueuePriv->tWorks[i].pData == pData && ptWorkQueuePriv->tWorks[i].eStatus == CAM_OS_WORKQUEUE_WAIT)
        {
            ptWorkQueuePriv->tWorks[i].pfnFunc = NULL;
            ptWorkQueuePriv->tWorks[i].eStatus = CAM_OS_WORKQUEUE_AVAILABLE;
        }

        if (ptWorkQueuePriv->tWorks[i].pData == pData
            && ptWorkQueuePriv->tWorks[i].eStatus == CAM_OS_WORKQUEUE_WAIT_DELAY)
        {
            CamOsTimerDeleteSync(&ptWorkQueuePriv->tWorks[i].tTimer);
            ptWorkQueuePriv->tWorks[i].pfnFunc = NULL;
            ptWorkQueuePriv->tWorks[i].eStatus = CAM_OS_WORKQUEUE_AVAILABLE;
        }
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    return CAM_OS_OK;
}

CamOsRet_e CamOsMsgQueueCreate(CamOsMsgQueue *ptMsgQueue, u32 depth)
{
    CamOsMsgQueuePriv_t *ptMsgQueuePriv = NULL;
    u32                  i              = 0;
    CamOsRet_e           eRet           = CAM_OS_OK;

    if (!depth)
    {
        CamOsPrintf("CamOsMsgQueueCreate Error: invalidate depth\n");
        eRet = CAM_OS_PARAM_ERR;
        goto CamOsMsgQueueCreateErr;
    }

    ptMsgQueuePriv = (CamOsMsgQueuePriv_t *)_CAM_OS_MEM_CALLOC(1, sizeof(CamOsMsgQueuePriv_t));
    if (NULL == ptMsgQueuePriv)
    {
        eRet = CAM_OS_FAIL;
        goto CamOsMsgQueueCreateErr;
    }

    CamOsSpinInit(&ptMsgQueuePriv->lock);
    CamOsConditionInit(&ptMsgQueuePriv->waitUsed);
    CamOsConditionInit(&ptMsgQueuePriv->waitUnused);

    CAM_OS_INIT_LIST_HEAD(&ptMsgQueuePriv->unusedEntry.list);
    CAM_OS_INIT_LIST_HEAD(&ptMsgQueuePriv->usedEntry.list);

    ptMsgQueuePriv->resource = (CamOsMsg_t *)_CAM_OS_MEM_CALLOC(1, depth * sizeof(CamOsMsg_t));
    if (NULL == ptMsgQueuePriv->resource)
    {
        eRet = CAM_OS_FAIL;
        goto CamOsMsgQueueCreateErr;
    }

    for (i = 0; i < depth; i++)
    {
        CAM_OS_LIST_ADD_TAIL(&(ptMsgQueuePriv->resource[i].list), &ptMsgQueuePriv->unusedEntry.list);
    }

    CamOsAtomicSet(&ptMsgQueuePriv->unusedCnt, depth);
    CamOsAtomicSet(&ptMsgQueuePriv->usedCnt, 0);

    *ptMsgQueue = (void *)ptMsgQueuePriv;

    return eRet;

CamOsMsgQueueCreateErr:
    if (ptMsgQueuePriv)
    {
        CamOsSpinDeinit(&ptMsgQueuePriv->lock);
        CamOsConditionDeinit(&ptMsgQueuePriv->waitUsed);
        CamOsConditionDeinit(&ptMsgQueuePriv->waitUnused);
        if (ptMsgQueuePriv->resource)
        {
            _CAM_OS_MEM_RELEASE(ptMsgQueuePriv->resource);
            ptMsgQueuePriv->resource = NULL;
        }
        _CAM_OS_MEM_RELEASE(ptMsgQueuePriv);
    }

    return eRet;
}

CamOsRet_e CamOsMsgQueueDestroy(CamOsMsgQueue ptMsgQueue)
{
    CamOsMsgQueuePriv_t *ptMsgQueuePriv = (CamOsMsgQueuePriv_t *)ptMsgQueue;

    if (ptMsgQueuePriv)
    {
        CamOsSpinDeinit(&ptMsgQueuePriv->lock);
        CamOsConditionDeinit(&ptMsgQueuePriv->waitUsed);
        CamOsConditionDeinit(&ptMsgQueuePriv->waitUnused);
        if (ptMsgQueuePriv->resource)
        {
            _CAM_OS_MEM_RELEASE(ptMsgQueuePriv->resource);
            ptMsgQueuePriv->resource = NULL;
        }
        _CAM_OS_MEM_RELEASE(ptMsgQueuePriv);

        return CAM_OS_OK;
    }
    else
    {
        return CAM_OS_FAIL;
    }
}

CamOsRet_e CamOsMsgQueueEnqueue(CamOsMsgQueue ptMsgQueue, void *msg, u32 timeout)
{
    CamOsMsgQueuePriv_t *   ptMsgQueuePriv = (CamOsMsgQueuePriv_t *)ptMsgQueue;
    struct CamOsListHead_t *pos, *q;
    CamOsMsg_t *            msgTmp     = NULL;
    u64                     targetTime = CamOsGetTimeInMs() + timeout;
    u64                     currTime   = 0;
    CamOsRet_e              eRet       = CAM_OS_OK;

    if (CamOsInInterrupt() == CAM_OS_OK && timeout)
    {
        CamOsPanic("Msg Enqueue with timeout in ISR\n");
    }

    while (1)
    {
        if (CamOsAtomicRead(&ptMsgQueuePriv->unusedCnt))
        {
            // have unused entry

            CamOsSpinLockIrqSave(&ptMsgQueuePriv->lock);
            if (CAM_OS_LIST_EMPTY(&ptMsgQueuePriv->unusedEntry.list))
            {
                CamOsPanic("CamOsMsgQueueDequeue Error: unused list is empty\n");
            }
            else
            {
                CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &ptMsgQueuePriv->unusedEntry.list)
                {
                    msgTmp = CAM_OS_LIST_ENTRY(pos, CamOsMsg_t, list);
                    CAM_OS_LIST_DEL(&msgTmp->list);
                    break;
                }

                msgTmp->data = msg;
                CAM_OS_LIST_ADD_TAIL(&msgTmp->list, &ptMsgQueuePriv->usedEntry.list);
                CamOsAtomicSubReturn(&ptMsgQueuePriv->unusedCnt, 1);
                CamOsAtomicAddReturn(&ptMsgQueuePriv->usedCnt, 1);
                CamOsConditionWakeUpAll(&ptMsgQueuePriv->waitUsed);
            }
            CamOsSpinUnlockIrqRestore(&ptMsgQueuePriv->lock);
            eRet = CAM_OS_OK;
            break;
        }
        else
        {
            // no unused entry

            if (timeout == 0)
            {
                eRet = CAM_OS_TIMEOUT;
                break;
            }
            else if (timeout == CAM_OS_INDEFINITE_TIMEOUT)
            {
                CamOsConditionWait(&ptMsgQueuePriv->waitUnused, CamOsAtomicRead(&ptMsgQueuePriv->unusedCnt));
            }
            else
            {
                currTime = CamOsGetTimeInMs();
                if (currTime < targetTime)
                {
                    CamOsConditionTimedWait(&ptMsgQueuePriv->waitUnused, CamOsAtomicRead(&ptMsgQueuePriv->unusedCnt),
                                            (targetTime - currTime));
                }
                else
                {
                    eRet = CAM_OS_TIMEOUT;
                    break;
                }
            }
        }
    }

    return eRet;
}

CamOsRet_e CamOsMsgQueueDequeue(CamOsMsgQueue ptMsgQueue, void **msg, u32 timeout)
{
    CamOsMsgQueuePriv_t *   ptMsgQueuePriv = (CamOsMsgQueuePriv_t *)ptMsgQueue;
    struct CamOsListHead_t *pos, *q;
    CamOsMsg_t *            msgTmp     = NULL;
    u64                     targetTime = CamOsGetTimeInMs() + timeout;
    u64                     currTime   = 0;
    CamOsRet_e              eRet       = CAM_OS_OK;

    if (CamOsInInterrupt() == CAM_OS_OK && timeout)
    {
        CamOsPanic("Msg Dequeue with timeout in ISR\n");
    }

    while (1)
    {
        if (CamOsAtomicRead(&ptMsgQueuePriv->usedCnt))
        {
            // have used entry

            CamOsSpinLockIrqSave(&ptMsgQueuePriv->lock);
            if (CAM_OS_LIST_EMPTY(&ptMsgQueuePriv->usedEntry.list))
            {
                CamOsPanic("CamOsMsgQueueDequeue Error: used list is empty\n");
            }
            else
            {
                CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &ptMsgQueuePriv->usedEntry.list)
                {
                    msgTmp = CAM_OS_LIST_ENTRY(pos, CamOsMsg_t, list);
                    CAM_OS_LIST_DEL(&msgTmp->list);
                    break;
                }
                *msg = msgTmp->data;
                CAM_OS_LIST_ADD_TAIL(&msgTmp->list, &ptMsgQueuePriv->unusedEntry.list);
                CamOsAtomicAddReturn(&ptMsgQueuePriv->unusedCnt, 1);
                CamOsAtomicSubReturn(&ptMsgQueuePriv->usedCnt, 1);
                CamOsConditionWakeUpAll(&ptMsgQueuePriv->waitUnused);
            }
            CamOsSpinUnlockIrqRestore(&ptMsgQueuePriv->lock);
            eRet = CAM_OS_OK;
            break;
        }
        else
        {
            // no used entry

            if (timeout == 0)
            {
                eRet = CAM_OS_TIMEOUT;
                break;
            }
            else if (timeout == CAM_OS_INDEFINITE_TIMEOUT)
            {
                CamOsConditionWait(&ptMsgQueuePriv->waitUsed, CamOsAtomicRead(&ptMsgQueuePriv->usedCnt));
            }
            else
            {
                currTime = CamOsGetTimeInMs();
                if (currTime < targetTime)
                {
                    CamOsConditionTimedWait(&ptMsgQueuePriv->waitUsed, CamOsAtomicRead(&ptMsgQueuePriv->usedCnt),
                                            (targetTime - currTime));
                }
                else
                {
                    eRet = CAM_OS_TIMEOUT;
                    break;
                }
            }
        }
    }

    return eRet;
}

u32 CamOsMsgQueueAvailable(CamOsMsgQueue ptMsgQueue)
{
    CamOsMsgQueuePriv_t *ptMsgQueuePriv = (CamOsMsgQueuePriv_t *)ptMsgQueue;
    u32                  ret;

    CamOsSpinLockIrqSave(&ptMsgQueuePriv->lock);
    ret = CamOsAtomicRead(&ptMsgQueuePriv->unusedCnt);
    CamOsSpinUnlockIrqRestore(&ptMsgQueuePriv->lock);

    return ret;
}

void *CamOsMemAlloc(u32 nSize)
{
    return malloc(nSize);
}

void *CamOsMemAllocAtomic(u32 nSize)
{
    return malloc(nSize);
}

void *CamOsMemCalloc(u32 nNum, u32 nSize)
{
    return calloc(nNum, nSize);
}

void *CamOsMemCallocAtomic(u32 nNum, u32 nSize)
{
    return calloc(nNum, nSize);
}

void CamOsMemRelease(void *pPtr)
{
    if (pPtr)
    {
        free(pPtr);
    }
}

void CamOsMemFlush(void *pPtr, u32 nSize)
{
    msync(pPtr, nSize, MS_SYNC);
}

void CamOsMemFlushExt(void *pVa, ss_phys_addr_t pPa, u32 nSize)
{
    // TODO: implement cache flush in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
}

void CamOsMemInvalidate(void *pPtr, u32 nSize)
{
    msync(pPtr, nSize, MS_INVALIDATE);
}

void CamOsMiuPipeFlush(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

static s32 _CamOsCheckContMemInfoListInited(void)
{
    pthread_mutex_lock(&_gtMemLock);
    if (!_gnContMemListInited)
    {
        memset(&_gtContMemList, 0, sizeof(ContMemoryList_t));
        CAM_OS_INIT_LIST_HEAD(&_gtContMemList.tList);

        _gnContMemListInited = 1;
    }
    pthread_mutex_unlock(&_gtMemLock);

    return 0;
}

ss_phys_addr_t CamOsContiguousMemAlloc(u32 nSize)
{
#ifndef NO_MDRV_MSYS
    CamOsRet_e      eRet      = CAM_OS_OK;
    s32             nMsysFd   = -1;
    MSYS_DMEM_INFO *ptMsysMem = NULL;
    ss_phys_addr_t  tPhysAddr = 0;

    do
    {
        _CamOsCheckContMemInfoListInited();

        nMsysFd = open("/dev/msys", O_RDWR | O_SYNC);
        if (0 > nMsysFd)
        {
            fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
            eRet = CAM_OS_FAIL;
            break;
        }

        ptMsysMem = (MSYS_DMEM_INFO *)malloc(sizeof(MSYS_DMEM_INFO));
        memset(ptMsysMem, 0, sizeof(MSYS_DMEM_INFO));

        MSYS_ADDR_TRANSLATION_INFO tAddrInfo;
        memset(&tAddrInfo, 0, sizeof(MSYS_ADDR_TRANSLATION_INFO));
        FILL_VERCHK_TYPE(tAddrInfo, tAddrInfo.VerChk_Version, tAddrInfo.VerChk_Size, IOCTL_MSYS_VERSION);
        FILL_VERCHK_TYPE(*ptMsysMem, ptMsysMem->VerChk_Version, ptMsysMem->VerChk_Size, IOCTL_MSYS_VERSION);

        ptMsysMem->length = nSize;
        snprintf(ptMsysMem->name, sizeof(ptMsysMem->name), "CamOs%d", _gnContMemReqCnt++);

        if (ioctl(nMsysFd, IOCTL_MSYS_REQUEST_DMEM, ptMsysMem))
        {
            ptMsysMem->length = 0;
            fprintf(stderr, "%s [%d]Request Direct Memory Failed!!\n", __FUNCTION__, nSize);
            free(ptMsysMem);
            eRet = CAM_OS_FAIL;
            break;
        }

        if (ptMsysMem->length < nSize)
        {
            ioctl(nMsysFd, IOCTL_MSYS_RELEASE_DMEM, ptMsysMem);
            fprintf(stderr, "%s Request Direct Memory Failed!! because dmem size <%d>smaller than <%d>\n", __FUNCTION__,
                    ptMsysMem->length, nSize);
            free(ptMsysMem);
            eRet = CAM_OS_FAIL;
            break;
        }

        tPhysAddr = ptMsysMem->phys;

        // fprintf(stderr, "%s physAddr<0x%llx> size<%d>\n", __FUNCTION__, ptMsysMem->phys, ptMsysMem->length);

        pthread_mutex_lock(&_gtMemLock);
        ContMemoryList_t *ptNewEntry = (ContMemoryList_t *)malloc(sizeof(ContMemoryList_t));
        ptNewEntry->tPhysAddr        = tPhysAddr;
        ptNewEntry->pMemifoPtr       = ptMsysMem;
        CAM_OS_LIST_ADD_TAIL(&(ptNewEntry->tList), &_gtContMemList.tList);
        pthread_mutex_unlock(&_gtMemLock);
    } while (0);

    if (nMsysFd >= 0)
    {
        close(nMsysFd);
    }

    if (eRet == CAM_OS_FAIL)
        return 0;

    return tPhysAddr;
#else
    _CamOsCheckContMemInfoListInited();
    return 0;
#endif
}

CamOsRet_e CamOsContiguousMemRelease(ss_phys_addr_t tPhysAddr)
{
    CamOsRet_e eRet = CAM_OS_OK;
#ifndef NO_MDRV_MSYS
    struct CamOsListHead_t *ptPos, *ptQ;
    ContMemoryList_t *      ptTmp;
    s32                     nMsysfd  = -1;
    MSYS_DMEM_INFO *        pMsysMem = NULL;

    if (tPhysAddr)
    {
        do
        {
            nMsysfd = open("/dev/msys", O_RDWR | O_SYNC);
            if (0 > nMsysfd)
            {
                fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
                eRet = CAM_OS_FAIL;
                break;
            }

            _CamOsCheckContMemInfoListInited();

            pthread_mutex_lock(&_gtMemLock);
            CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtContMemList.tList)
            {
                ptTmp = CAM_OS_LIST_ENTRY(ptPos, ContMemoryList_t, tList);

                if (ptTmp->tPhysAddr == tPhysAddr)
                {
                    pMsysMem = ptTmp->pMemifoPtr;
                    break;
                }
            }
            pthread_mutex_unlock(&_gtMemLock);
            if (pMsysMem == NULL)
            {
                fprintf(stderr, "%s find Msys_DMEM_Info node failed!! <0x%08llX>\n", __FUNCTION__, tPhysAddr);
                eRet = CAM_OS_FAIL;
                break;
            }

            if (ioctl(nMsysfd, IOCTL_MSYS_RELEASE_DMEM, pMsysMem))
            {
                fprintf(stderr, "%s : IOCTL_MSYS_RELEASE_DMEM error physAddr<0x%llx>\n", __FUNCTION__, pMsysMem->phys);
                eRet = CAM_OS_FAIL;
                break;
            }
            if (pMsysMem)
            {
                free(pMsysMem);
                pMsysMem = NULL;
            }
            pthread_mutex_lock(&_gtMemLock);
            CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtContMemList.tList)
            {
                ptTmp = CAM_OS_LIST_ENTRY(ptPos, ContMemoryList_t, tList);

                if (ptTmp->tPhysAddr == tPhysAddr)
                {
                    CAM_OS_LIST_DEL(ptPos);
                    free(ptTmp);
                }
            }
            pthread_mutex_unlock(&_gtMemLock);
        } while (0);

        if (nMsysfd >= 0)
        {
            close(nMsysfd);
        }
    }
#endif
    return eRet;
}

CamOsRet_e CamOsContiguousMemStat(void)
{
    CamOsRet_e eRet = CAM_OS_OK;
#ifndef NO_MDRV_MSYS
    struct CamOsListHead_t *ptPos, *ptQ;
    ContMemoryList_t *      ptTmp;

    _CamOsCheckContMemInfoListInited();

    pthread_mutex_lock(&_gtMemLock);
    CAM_OS_LIST_FOR_EACH_SAFE(ptPos, ptQ, &_gtContMemList.tList)
    {
        ptTmp = CAM_OS_LIST_ENTRY(ptPos, ContMemoryList_t, tList);

        if (ptTmp->tPhysAddr)
        {
            fprintf(stderr, "%s memory allocated %llu\n", __FUNCTION__, ptTmp->tPhysAddr);
        }
    }
    pthread_mutex_unlock(&_gtMemLock);
#endif
    return eRet;
}

ss_miu_addr_t CamOsMemPhysToMiu(ss_phys_addr_t pPtr)
{
    ss_miu_addr_t              nMiuAddr = 0;
#ifndef NO_MDRV_MSYS
    s32                        nMsysFd  = -1;
    MSYS_ADDR_TRANSLATION_INFO tAddrInfo;

    do
    {
        nMsysFd = open("/dev/msys", O_RDWR | O_SYNC);
        if (0 > nMsysFd)
        {
            fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
            break;
        }

        memset(&tAddrInfo, 0, sizeof(MSYS_ADDR_TRANSLATION_INFO));
        FILL_VERCHK_TYPE(tAddrInfo, tAddrInfo.VerChk_Version, tAddrInfo.VerChk_Size, IOCTL_MSYS_VERSION);

        tAddrInfo.addr = pPtr;
        if (ioctl(nMsysFd, IOCTL_MSYS_PHYS_TO_MIU, &tAddrInfo))
        {
            fprintf(stderr, "%s IOCTL_MSYS_PHYS_TO_MIU Failed!!\n", __FUNCTION__);
            break;
        }
        nMiuAddr = tAddrInfo.addr;
    } while (0);

    if (nMsysFd >= 0)
    {
        close(nMsysFd);
    }
#endif
    return nMiuAddr;
}

ss_phys_addr_t CamOsMemMiuToPhys(ss_miu_addr_t pPtr)
{
    ss_phys_addr_t             nPhysAddr = 0;
#ifndef NO_MDRV_MSYS
    s32                        nMsysFd   = -1;
    MSYS_ADDR_TRANSLATION_INFO tAddrInfo;

    do
    {
        nMsysFd = open("/dev/msys", O_RDWR | O_SYNC);
        if (0 > nMsysFd)
        {
            fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
            break;
        }

        memset(&tAddrInfo, 0, sizeof(MSYS_ADDR_TRANSLATION_INFO));
        FILL_VERCHK_TYPE(tAddrInfo, tAddrInfo.VerChk_Version, tAddrInfo.VerChk_Size, IOCTL_MSYS_VERSION);

        tAddrInfo.addr = pPtr;
        if (ioctl(nMsysFd, IOCTL_MSYS_MIU_TO_PHYS, &tAddrInfo))
        {
            fprintf(stderr, "%s IOCTL_MSYS_MIU_TO_PHYS Failed!!\n", __FUNCTION__);
            break;
        }
        nPhysAddr = tAddrInfo.addr;
    } while (0);

    if (nMsysFd >= 0)
    {
        close(nMsysFd);
    }
#endif
    return nPhysAddr;
}

ss_phys_addr_t CamOsMemVirtToPhys(void *pPtr)
{
    // TODO: implement VirtToPhys in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

int CamOsAccessOk(void *addr, u32 size)
{
    CAM_OS_WARN("This function is not implemented!");
    return 0;
}

void *CamOsIoremap(ss_phys_addr_t pPhyPtr, u32 nSize)
{
    CAM_OS_WARN("This function is not implemented!");
    return NULL;
}

void *CamOsMemMap(ss_phys_addr_t pPhyPtr, u32 nSize, u8 bCache)
{
    void *pMmapPtr = NULL;
    s32   nMemFd   = -1;

    if (!bCache)
    {
        fprintf(stderr, "%s not support noncache mapping in user space!!\n", __FUNCTION__);
        return NULL;
    }

    nMemFd = open("/dev/mem", O_RDWR | O_SYNC);
    if (0 > nMemFd)
    {
        fprintf(stderr, "%s open /dev/mem failed!!\n", __FUNCTION__);
        return NULL;
    }

    pMmapPtr = mmap(0, nSize, PROT_READ | PROT_WRITE, MAP_SHARED, nMemFd, pPhyPtr);

    if (nMemFd >= 0)
        close(nMemFd);

    if (pMmapPtr == (void *)-1)
        return NULL;

    return pMmapPtr;
}

void CamOsMemUnmap(void *pVirtPtr, u32 nSize)
{
    s32 nErr;

    nErr = munmap(pVirtPtr, nSize);
    if (0 != nErr)
    {
        fprintf(stderr, "%s munmap failed!! <%p> size<%d> err<%d> errno<%d, %s>\n", __FUNCTION__, pVirtPtr, nSize, nErr,
                errno, strerror(errno));
    }
}

void *CamOsMemFromUserModeMap(ss_phys_addr_t pPhyPtr, u32 nSize, u8 bCache)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

void CamOsMemFromUserModeUnmap(void *pVirtPtr, u32 nSize)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return;
}

CamOsRet_e CamOsMemIsUserSpace(void *pVirtPtr)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return CAM_OS_FAIL;
}

CamOsRet_e CamOsMemCacheCreate(CamOsMemCache_t *ptMemCache, char *szName, u32 nSize, u8 bHwCacheAlign)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    eRet = CAM_OS_FAIL;
    return eRet;
}

void CamOsMemCacheDestroy(CamOsMemCache_t *ptMemCache)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

void *CamOsMemCacheAlloc(CamOsMemCache_t *ptMemCache)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return NULL;
}

void *CamOsMemCacheAllocAtomic(CamOsMemCache_t *ptMemCache)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return NULL;
}

void CamOsMemCacheFree(CamOsMemCache_t *ptMemCache, void *pObjPtr)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

void CamOsMemTraceSort(int (*pfnSortFunc)(CamOsMemTraceInfo_t *, void *), void (*pfnDumpFunc)(void *), void *pData)
{
    // CAM_OS_WARN("not support in " OS_NAME);
}

u64 CamOsMathDivU64(u64 nDividend, u64 nDivisor, u64 *pRemainder)
{
    if (pRemainder)
        *pRemainder = nDividend % nDivisor;
    return nDividend / nDivisor;
}

s64 CamOsMathDivS64(s64 nDividend, s64 nDivisor, s64 *pRemainder)
{
    if (pRemainder)
        *pRemainder = nDividend % nDivisor;
    return nDividend / nDivisor;
}

u32 CamOsCopyFromUpperLayer(void *pTo, const void *pFrom, u32 nLen)
{
    memcpy(pTo, pFrom, nLen);
    return 0;
}

u32 CamOsCopyToUpperLayer(void *pTo, const void *pFrom, u32 nLen)
{
    memcpy(pTo, pFrom, nLen);
    return 0;
}


CamOsRet_e CamOsTimerInit(CamOsTimer_t *ptTimer)
{
    CamOsRet_e eRet = CAM_OS_OK;
    // TODO: implement timer in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    eRet = CAM_OS_FAIL;
    return eRet;
}

CamOsRet_e CamOsTimerDeinit(CamOsTimer_t *ptTimer)
{
    CamOsRet_e eRet = CAM_OS_OK;
    // TODO: implement timer in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    eRet = CAM_OS_FAIL;
    return eRet;
}

u32 CamOsTimerDelete(CamOsTimer_t *ptTimer)
{
    // TODO: implement timer in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u32 CamOsTimerDeleteSync(CamOsTimer_t *ptTimer)
{
    // TODO: implement timer in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

CamOsRet_e CamOsTimerAdd(CamOsTimer_t *ptTimer, u32 nMsec, void *pDataPtr, CamOsTimerCallback pfnFunc)
{
    CamOsRet_e eRet = CAM_OS_OK;
    // TODO: implement timer in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    eRet = CAM_OS_FAIL;
    return eRet;
}

CamOsRet_e CamOsTimerModify(CamOsTimer_t *ptTimer, u32 nMsec)
{
    CamOsRet_e eRet = CAM_OS_OK;
    // TODO: implement timer in linux user space.
    CAM_OS_WARN("not support in " OS_NAME);
    eRet                   = CAM_OS_FAIL;
    return eRet;
}

s32 CamOsAtomicRead(CamOsAtomic_t *ptAtomic)
{
    return ptAtomic->nCounter;
}

void CamOsAtomicSet(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    ptAtomic->nCounter = nValue;
}

s32 CamOsAtomicAddReturn(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_add_and_fetch(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicSubReturn(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_sub_and_fetch(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicSubAndTest(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return !(__sync_sub_and_fetch(&ptAtomic->nCounter, nValue));
}

s32 CamOsAtomicIncReturn(CamOsAtomic_t *ptAtomic)
{
    return __sync_add_and_fetch(&ptAtomic->nCounter, 1);
}

s32 CamOsAtomicDecReturn(CamOsAtomic_t *ptAtomic)
{
    return __sync_sub_and_fetch(&ptAtomic->nCounter, 1);
}

s32 CamOsAtomicIncAndTest(CamOsAtomic_t *ptAtomic)
{
    return !(__sync_add_and_fetch(&ptAtomic->nCounter, 1));
}

s32 CamOsAtomicDecAndTest(CamOsAtomic_t *ptAtomic)
{
    return !(__sync_sub_and_fetch(&ptAtomic->nCounter, 1));
}

s32 CamOsAtomicAddNegative(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return (__sync_add_and_fetch(&ptAtomic->nCounter, nValue) < 0);
}

s32 CamOsAtomicCompareAndSwap(CamOsAtomic_t *ptAtomic, s32 nCmpVal, s32 nExchVal)
{
    return __sync_val_compare_and_swap(&ptAtomic->nCounter, nCmpVal, nExchVal);
}

s32 CamOsAtomicAndFetch(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_and_and_fetch(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicFetchAnd(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_fetch_and_and(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicNandFetch(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_nand_and_fetch(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicFetchNand(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_fetch_and_nand(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicOrFetch(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_or_and_fetch(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicFetchOr(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_fetch_and_or(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicXorFetch(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_xor_and_fetch(&ptAtomic->nCounter, nValue);
}

s32 CamOsAtomicFetchXor(CamOsAtomic_t *ptAtomic, s32 nValue)
{
    return __sync_fetch_and_xor(&ptAtomic->nCounter, nValue);
}

s64 CamOsAtomic64Read(CamOsAtomic64_t *ptAtomic64)
{
    return ptAtomic64->nCounter;
}

void CamOsAtomic64Set(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    ptAtomic64->nCounter = nValue;
}

s64 CamOsAtomic64AddReturn(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_add_and_fetch(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64SubReturn(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_sub_and_fetch(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64SubAndTest(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return !(__sync_sub_and_fetch(&ptAtomic64->nCounter, nValue));
}

s64 CamOsAtomic64IncReturn(CamOsAtomic64_t *ptAtomic64)
{
    return __sync_add_and_fetch(&ptAtomic64->nCounter, 1);
}

s64 CamOsAtomic64DecReturn(CamOsAtomic64_t *ptAtomic64)
{
    return __sync_sub_and_fetch(&ptAtomic64->nCounter, 1);
}

s64 CamOsAtomic64IncAndTest(CamOsAtomic64_t *ptAtomic64)
{
    return !(__sync_add_and_fetch(&ptAtomic64->nCounter, 1));
}

s64 CamOsAtomic64DecAndTest(CamOsAtomic64_t *ptAtomic64)
{
    return !(__sync_sub_and_fetch(&ptAtomic64->nCounter, 1));
}

s64 CamOsAtomic64AddNegative(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return (__sync_add_and_fetch(&ptAtomic64->nCounter, nValue) < 0);
}

s64 CamOsAtomic64CompareAndSwap(CamOsAtomic64_t *ptAtomic64, s64 nCmpVal, s64 nExchVal)
{
    return __sync_val_compare_and_swap(&ptAtomic64->nCounter, nCmpVal, nExchVal);
}

s64 CamOsAtomic64AndFetch(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_and_and_fetch(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64FetchAnd(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_fetch_and_and(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64NandFetch(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_nand_and_fetch(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64FetchNand(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_fetch_and_nand(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64OrFetch(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_or_and_fetch(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64FetchOr(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_fetch_and_or(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64XorFetch(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_xor_and_fetch(&ptAtomic64->nCounter, nValue);
}

s64 CamOsAtomic64FetchXor(CamOsAtomic64_t *ptAtomic64, s64 nValue)
{
    return __sync_fetch_and_xor(&ptAtomic64->nCounter, nValue);
}

extern CamOsRet_e _CamOsIdrInit(CamOsIdr_t *ptIdr, u32 nEntryNum);
extern void       _CamOsIdrDestroy(CamOsIdr_t *ptIdr);
extern s32        _CamOsIdrAlloc(CamOsIdr_t *ptIdr, void *pPtr, s32 nStart, s32 nEnd);
extern s32        _CamOsIdrAllocCyclic(CamOsIdr_t *ptIdr, void *pPtr, s32 nStart, s32 nEnd);
extern void       _CamOsIdrRemove(CamOsIdr_t *ptIdr, s32 nId);
extern void *     _CamOsIdrFind(CamOsIdr_t *ptIdr, s32 nId);

CamOsRet_e CamOsIdrInit(CamOsIdr_t *ptIdr)
{
    CamOsRet_e eRet = CAM_OS_OK;
    eRet = _CamOsIdrInit(ptIdr, 0);
    return eRet;
}

CamOsRet_e CamOsIdrInitEx(CamOsIdr_t *ptIdr, u32 nEntryNum)
{
    CamOsRet_e eRet = CAM_OS_OK;
    eRet = _CamOsIdrInit(ptIdr, nEntryNum);
    return eRet;
}

void CamOsIdrDestroy(CamOsIdr_t *ptIdr)
{
    _CamOsIdrDestroy(ptIdr);
}

s32 CamOsIdrAlloc(CamOsIdr_t *ptIdr, void *pPtr, s32 nStart, s32 nEnd)
{
    return _CamOsIdrAlloc(ptIdr, pPtr, nStart, nEnd);
}

s32 CamOsIdrAllocCyclic(CamOsIdr_t *ptIdr, void *pPtr, s32 nStart, s32 nEnd)
{
    return _CamOsIdrAllocCyclic(ptIdr, pPtr, nStart, nEnd);
}

void CamOsIdrRemove(CamOsIdr_t *ptIdr, s32 nId)
{
    _CamOsIdrRemove(ptIdr, nId);
}

void *CamOsIdrFind(CamOsIdr_t *ptIdr, s32 nId)
{
    return _CamOsIdrFind(ptIdr, nId);
}

CamOsMemSize_e CamOsPhysMemSize(void)
{
    CamOsDramInfo_t tInfo      = {0};
    u32             i          = 0;
    u32             nMegaBytes = 0;

    CamOsDramInfo(&tInfo);
    nMegaBytes = tInfo.nBytes >> 20;
    while (nMegaBytes >>= 1)
        ++i;

    return i;
}

CamOsRet_e CamOsDramInfo(CamOsDramInfo_t *ptInfo)
{
    CamOsRet_e eRet = CAM_OS_OK;
    int  fd;
    char buf[512];
    int  dram_freq, miupll_freq;

    if (ptInfo)
    {
        fd = open("/sys/devices/system/miu/miu0/dram_info", O_RDONLY);
        if (fd >= 0)
        {
            read(fd, buf, sizeof(buf));
            sscanf(buf,
                   "DRAM Type:   DDR%hd\n"
                   "DRAM Size:   %lldMB\n"
                   "DRAM Freq:   %dMHz\n"
                   "MIUPLL Freq: %dMHz\n"
                   "Data Rate:   %hdX\n"
                   "Bus Width:   %hdbit",
                   &ptInfo->nType, &ptInfo->nBytes, &dram_freq, &miupll_freq, &ptInfo->nDataRate, &ptInfo->nBusWidth);
            close(fd);

            ptInfo->nBytes = (ptInfo->nBytes << 20);
        }
        else
        {
            eRet = CAM_OS_FAIL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

s32 CamOsChipId(void)
{
    int  fd;
    char buf[32];
    s32  id = 0;

    fd = open("/sys/devices/virtual/sgs/msys/CHIP_ID", O_RDONLY);
    if (fd >= 0)
    {
        read(fd, buf, sizeof(buf));
        sscanf(buf, "Chip_ID: 0x%X", &id);
        close(fd);
    }

    return id;
}

u32 CamOsChipRevision(void)
{
    int  fd;
    char buf[32];
    u32  rev = 0;

    fd = open("/sys/devices/virtual/sgs/msys/CHIP_VERSION", O_RDONLY);
    if (fd >= 0)
    {
        read(fd, buf, sizeof(buf));
        sscanf(buf, "Chip_Version: %u", &rev);
        rev += 1; // 1:U01, 2:U02 ...
        close(fd);
    }

    return rev;
}

CamOsRet_e CamOsIrqRequest(u32 nIrq, CamOsIrqHandler pfnHandler, const char *szName, void *pDevId)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    return eRet;
}

CamOsRet_e CamOsIrqSetAffinityHint(u32 nIrq, const CamOsCpuMask_t *ptMask)
{
    CamOsRet_e eRet = CAM_OS_FAIL;
    CAM_OS_WARN("not support in " OS_NAME);
    return eRet;
}

void CamOsIrqFree(u32 nIrq, void *pDevId)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

void CamOsIrqEnable(u32 nIrq)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

void CamOsIrqDisable(u32 nIrq)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

CamOsRet_e __attribute__((always_inline)) inline CamOsInInterrupt(void)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    return eRet;
}

u32 CamOsGetCacheLineSize(void)
{
    int        fd;
    char       buf[32];
    static u32 size = 0;

    if (!size)
    {
        fd = open("/sys/devices/virtual/sgs/msys/CACHE_ALIGNMENT", O_RDONLY);
        if (fd >= 0)
        {
            read(fd, buf, sizeof(buf));
            sscanf(buf, "Cache_Alignment: %u", &size);
            close(fd);
        }
    }

    return size;
}

void __attribute__((always_inline)) inline CamOsMemoryBarrier(void)
{
    asm volatile("" : : : "memory");
}

void __attribute__((always_inline)) inline CamOsSmpMemoryBarrier(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
}


char *CamOsStrError(s32 nErrNo)
{
    return strerror(nErrNo);
}

void CamOsPanic(const char *szMessage)
{
    CamOsPrintf("%s: %s\n", __FUNCTION__, szMessage);
    abort();
}

void CamOsCallStack(void)
{
    int    j, nptrs;
#define LINUX_USER_BT_BUF_SIZE 64
    void * buffer[LINUX_USER_BT_BUF_SIZE];
    char **strings;

    nptrs = backtrace(buffer, LINUX_USER_BT_BUF_SIZE);
    printf("backtrace() returned %d addresses\n", nptrs);

    /* The call backtrace_symbols_fd(buffer, nptrs, STDOUT_FILENO)
      would produce similar output to the following: */

    strings = backtrace_symbols(buffer, nptrs);
    if (strings == NULL)
    {
        perror("backtrace_symbols");
        exit(EXIT_FAILURE);
    }

    for (j = 0; j < nptrs; j++)
        printf("%s\n", strings[j]);

    free(strings);
}

unsigned long _CamOsFindFirstZeroBit(unsigned long *pAddr, unsigned long nSize, unsigned long nOffset)
{
    unsigned long *pLongBitmap = pAddr + (nOffset / CAM_OS_BITS_PER_LONG);
    unsigned long  nResult     = nOffset & ~(CAM_OS_BITS_PER_LONG - 1), nTemp;

    if (nOffset >= nSize)
        return nSize;

    nSize -= nResult;
    nOffset %= CAM_OS_BITS_PER_LONG;
    if (nOffset)
    {
        nTemp = *(pLongBitmap++);
        nTemp |= ~0UL >> (CAM_OS_BITS_PER_LONG - nOffset);
        if (nSize < CAM_OS_BITS_PER_LONG)
            goto IN_FIRST_BIT;

        if (~nTemp)
            goto IN_OTHER_BIT;

        nSize -= CAM_OS_BITS_PER_LONG;
        nResult += CAM_OS_BITS_PER_LONG;
    }

    // while (nSize > CAM_OS_BITS_PER_LONG)
    while (nSize & ~(CAM_OS_BITS_PER_LONG - 1))
    {
        nTemp = *pLongBitmap;
        if (~nTemp)
            goto IN_OTHER_BIT;

        nResult += CAM_OS_BITS_PER_LONG;
        nSize -= CAM_OS_BITS_PER_LONG;
        pLongBitmap++;
    }

    if (!nSize)
        return nResult;

    nTemp = *pLongBitmap;

IN_FIRST_BIT:
    nTemp |= ~0UL << nSize;
    if (nTemp == ~0UL)
        return nResult + nSize;

IN_OTHER_BIT:
    return nResult + CAM_OS_FFZ(nTemp);
}

static struct CamOsListHead_t *
_CamOsListMerge(void *priv, int (*cmp)(void *priv, struct CamOsListHead_t *a, struct CamOsListHead_t *b),
                struct CamOsListHead_t *a, struct CamOsListHead_t *b)
{
    struct CamOsListHead_t head, *tail = &head;

    while (a && b)
    {
        /* if equal, take 'a' -- important for sort stability */
        if ((*cmp)(priv, a, b) <= 0)
        {
            tail->pNext = a;
            a           = a->pNext;
        }
        else
        {
            tail->pNext = b;
            b           = b->pNext;
        }
        tail = tail->pNext;
    }
    tail->pNext = a ?: b;
    return head.pNext;
}

static void
_CamOsListMergeAndRestoreBackLinks(void *priv,
                                   int (*cmp)(void *priv, struct CamOsListHead_t *a, struct CamOsListHead_t *b),
                                   struct CamOsListHead_t *head, struct CamOsListHead_t *a, struct CamOsListHead_t *b)
{
    struct CamOsListHead_t *tail  = head;
    u8                      count = 0;

    while (a && b)
    {
        /* if equal, take 'a' -- important for sort stability */
        if ((*cmp)(priv, a, b) <= 0)
        {
            tail->pNext = a;
            a->pPrev    = tail;
            a           = a->pNext;
        }
        else
        {
            tail->pNext = b;
            b->pPrev    = tail;
            b           = b->pNext;
        }
        tail = tail->pNext;
    }
    tail->pNext = a ?: b;

    do
    {
        /*
         * In worst cases this loop may run many iterations.
         * Continue callbacks to the client even though no
         * element comparison is needed, so the client's cmp()
         * routine can invoke cond_resched() periodically.
         */
        if (!(++count))
            (*cmp)(priv, tail->pNext, tail->pNext);

        tail->pNext->pPrev = tail;
        tail               = tail->pNext;
    } while (tail->pNext);

    tail->pNext = head;
    head->pPrev = tail;
}

void CamOsListSort(void *priv, struct CamOsListHead_t *head,
                   int (*cmp)(void *priv, struct CamOsListHead_t *a, struct CamOsListHead_t *b))
{
    struct CamOsListHead_t *part[CAM_OS_MAX_LIST_LENGTH_BITS + 1]; /* sorted partial lists
                        -- last slot is a sentinel */
    unsigned int            lev;                                   /* index into part[] */
    unsigned int            max_lev = 0;
    struct CamOsListHead_t *list;

    if (CAM_OS_LIST_EMPTY(head))
        return;

    memset(part, 0, sizeof(part));

    head->pPrev->pNext = NULL;
    list               = head->pNext;

    while (list)
    {
        struct CamOsListHead_t *cur = list;
        list                        = list->pNext;
        cur->pNext                  = NULL;

        for (lev = 0; part[lev]; lev++)
        {
            cur       = _CamOsListMerge(priv, cmp, part[lev], cur);
            part[lev] = NULL;
        }
        if (lev > max_lev)
        {
            if (lev >= CAM_OS_ARRAY_SIZE(part) - 1)
            {
                CAM_OS_WARN("list too long");
                lev--;
            }
            max_lev = lev;
        }
        part[lev] = cur;
    }

    for (lev = 0; lev < max_lev; lev++)
        if (part[lev])
            list = _CamOsListMerge(priv, cmp, part[lev], list);

    _CamOsListMergeAndRestoreBackLinks(priv, cmp, head, part[max_lev], list);
}

void CamOsQsort(void *base, u32 nitems, u32 size, s32 (*compar)(const void *, const void *))
{
    qsort(base, nitems, size, compar);
}
