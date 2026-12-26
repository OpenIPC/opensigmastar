/*
 * cam_os_wrapper.c- Sigmastar
 *
 * Copyright (c) [2019~2020] SigmaStar Technology.
 *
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
 */

///////////////////////////////////////////////////////////////////////////////
/// @file      cam_os_wrapper.c
/// @brief     Cam OS Wrapper Source File for
///            1. RTK OS
///            2. Linux User Space
///            3. Linux Kernel Space
///////////////////////////////////////////////////////////////////////////////

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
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
#if defined(__GLIBC__) || defined(__UCLIBC__)
#include <execinfo.h>
#else
#include <unwind.h>
static void *_CamOsMmap(void *pAddr, size_t nLen, int nProt, int nFlags, int nFd, off_t nOffset)
{
    return (void *)syscall(__NR_mmap2, pAddr, nLen, nProt, nFlags, nFd, (unsigned long)nOffset >> 12);
}
#define mmap _CamOsMmap
#endif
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
    u32                    nPid;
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
    struct CamOsListHead_t tList;
    CamOsTimer_t *         ptTimer;
    CamOsTimerCallback     pfnFunc;
    void *                 pDataPtr;
    s64                    nExpireNs;
    u8                     bPending;
} CamOsTimerEntry_t;

typedef struct
{
    void **        ppEntryPtr;
    unsigned long *pBitmap;
    unsigned long  entry_num;
} CamOsInformalIdr_t, *pCamOsInformalIdr;

static pthread_mutex_t _gtMemLock        = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t _gtThreadListLock = PTHREAD_MUTEX_INITIALIZER;
CAM_OS_LIST_HEAD(_gtThreadList);

static pthread_mutex_t _gtTimerLock   = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t  _gtTimerOnce   = PTHREAD_ONCE_INIT;
static pthread_cond_t  _gtTimerWakeUp;
static pthread_cond_t  _gtTimerDone   = PTHREAD_COND_INITIALIZER;
static pthread_t       _gtTimerThread;
static u8              _gbTimerThreadRun;
static CamOsTimer_t *  _gptTimerRunning;
static CAM_OS_LIST_HEAD(_gtTimerList);

_Static_assert(sizeof(CamOsMutex_t) >= sizeof(CamOsMutexLU_t), "CamOsMutex_t size define not enough!");
_Static_assert(sizeof(CamOsTsem_t) >= sizeof(CamOsTsemLU_t), "CamOsTsem_t size define not enough!");
_Static_assert(sizeof(CamOsRwsem_t) >= sizeof(CamOsRwsemLU_t), "CamOsRwsem_t size define not enough!");
_Static_assert(sizeof(CamOsSpinlock_t) >= sizeof(CamOsSpinlockLU_t), "CamOsSpinlock_t size define not enough!");
_Static_assert(sizeof(CamOsTimer_t) >= sizeof(CamOsTimerLU_t), "CamOsTimer_t size define not enough!");
_Static_assert(sizeof(CamOsIdr_t) >= sizeof(CamOsInformalIdr_t), "CamOsIdr_t size define not enough!");

#define TO_STR_NATIVE(e)   #e
#define MACRO_TO_STRING(e) TO_STR_NATIVE(e)
char cam_os_wrapper_version_string[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION) " wrapper." CAM_OS_WRAPPER_VERSION;

#define ASSIGN_POINTER_VALUE(a, b) \
    if ((a))                       \
    *(a) = (b)

#define INIT_MAGIC_NUM 0x55AA5AA5

#define CAM_OS_MAX_LIST_LENGTH_BITS 20

#define CAM_OS_WARN_TRACE_LR
#ifdef CAM_OS_WARN_TRACE_LR
#define CAM_OS_WARN(x) CamOsPrintf("%s " x ", LR:0x%08X\n", __FUNCTION__, __builtin_return_address(0))
#else
#define CAM_OS_WARN(x) CamOsPrintf("%s " x "\n", __FUNCTION__)
#endif

#define PAGEMAP_PRESENT  (1ULL << 63)
#define PAGEMAP_PFN_MASK ((1ULL << 55) - 1)

typedef struct ContMemoryList_t
{
    struct CamOsListHead_t tList;
    ss_phys_addr_t         tPhysAddr;
    MSYS_DMEM_INFO *       pMemifoPtr;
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

char *CamOsVersion(void)
{
    return CAM_OS_WRAPPER_VERSION;
}

void CamOsPrintf(const char *szFmt, ...)
{
    va_list tArgs;

    va_start(tArgs, szFmt);
    vfprintf(stderr, szFmt, tArgs);
    va_end(tArgs);
}

void CamOsPrintString(const char *szStr)
{
    fputs(szStr, stdout);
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

s32 CamOsGetChar(void)
{
    return getchar();
}

s32 CamOsSnprintf(char *szBuf, u32 nSize, const char *szFmt, ...)
{
    va_list tArgs;
    s32     i;

    va_start(tArgs, szFmt);
    i = vsnprintf(szBuf, nSize, szFmt, tArgs);
    va_end(tArgs);

    return i;
}

void CamOsHexdump(char *szBuf, u32 nSize)
{
    int  i, j;
    int  cx         = 0;
    char szLine[80] = {0};

    CamOsPrintf(
        "\nOffset(h)  00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F\n"
        "-----------------------------------------------------------\n");

    if ((uintptr_t)szBuf % 16)
    {
        cx = 0;
        cx += snprintf(szLine + cx, sizeof(szLine) - cx, "%016llX  ", ((u64)(uintptr_t)szBuf >> 4) << 4);

        for (i = 0; i < (uintptr_t)szBuf % 16; i++)
        {
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, "   ");
            szLine[i + 62] = ' ';
            if (i % 8 == 0)
            {
                cx += snprintf(szLine + cx, sizeof(szLine) - cx, " ");
            }
        }
    }

    for (i = 0; i < nSize; i++)
    {
        if ((i + (uintptr_t)szBuf) % 16 == 0)
        {
            cx = 0;
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, "%016llXX  ", (u64)(uintptr_t)szBuf + i);
        }
        if ((i + (uintptr_t)szBuf) % 8 == 0)
        {
            cx += snprintf(szLine + cx, sizeof(szLine) - cx, " ");
        }

        cx += snprintf(szLine + cx, sizeof(szLine) - cx, "%02X ", szBuf[i]);

        if (((unsigned char *)szBuf)[i] >= ' ' && ((unsigned char *)szBuf)[i] <= '~')
        {
            szLine[(i + (uintptr_t)szBuf) % 16 + 62] = ((unsigned char *)szBuf)[i];
        }
        else
        {
            szLine[(i + (uintptr_t)szBuf) % 16 + 62] = '.';
        }

        if ((i + (uintptr_t)szBuf) % 16 == 15)
        {
            szLine[59] = ' ';
            szLine[60] = ' ';
            szLine[61] = '|';
            szLine[78] = '|';
            szLine[79] = 0;
            CamOsPrintf("%s\n", szLine);
        }
        else if (i == nSize - 1)
        {
            for (j = ((i + (uintptr_t)szBuf) + 1) % 16; j < 16; j++)
            {
                cx += snprintf(szLine + cx, sizeof(szLine) - cx, "   ");
                szLine[j + 62] = ' ';
            }
            if (((i + (uintptr_t)szBuf) + 1) % 16 <= 8)
            {
                cx += snprintf(szLine + cx, sizeof(szLine) - cx, " ");
            }
            szLine[59] = ' ';
            szLine[60] = ' ';
            szLine[61] = '|';
            szLine[78] = '|';
            szLine[79] = 0;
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

unsigned long CamOsGetJiffies(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u32 CamOsGetHz(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

u32 CamOsJiffiesToMs(unsigned long nJiffies)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

unsigned long CamOsMsToJiffies(u32 nMsec)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

unsigned long CamOsJiffiesDiff(unsigned long nStart, unsigned long nEnd)
{
    CAM_OS_WARN("not support in " OS_NAME);
    return 0;
}

static void _CamOSThreadEntry(void *pEntryData)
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
        if (!(ptTaskHandle = CamOsMemCalloc(sizeof(CamOsThreadHandleLinuxUser_t), 1)))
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
                if (0 != pthread_create(&ptTaskHandle->tThreadHandle, &tAttr, (void *)_CamOSThreadEntry, ptTaskHandle))
                {
                    eRet = CAM_OS_FAIL;
                    CAM_OS_WARN("create thread fail");
                }
            } while (0);
            pthread_attr_destroy(&tAttr);
        }
        else
        {
            if (0 != pthread_create(&ptTaskHandle->tThreadHandle, NULL, (void *)_CamOSThreadEntry, ptTaskHandle))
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
            CamOsMemRelease(ptTaskHandle);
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

CamOsRet_e CamOsThreadSetAffinity(CamOsThread tThread, const CamOsCpuMask_t *ptMask)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsThreadHandleLinuxUser_t *ptTaskHandle = (CamOsThreadHandleLinuxUser_t *)tThread;
    cpu_set_t                     mask;
    int                           i = 0;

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
        pthread_setaffinity_np(ptTaskHandle->tThreadHandle, sizeof(mask), &mask);
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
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
        CamOsMemRelease(ptTaskHandle);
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
    u32                           nCurPid = (u32)syscall(__NR_gettid);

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
#ifndef __UCLIBC__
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

u32 CamOsThreadGetID()
{
    return (u32)syscall(__NR_gettid);
}

void CamOsCpumaskSetCpu(unsigned int cpu, CamOsCpuMask_t *mask)
{
    CAM_OS_SET_BIT(cpu, mask->nPriv);
}

void CamOsCpumaskSetAll(CamOsCpuMask_t *mask)
{
    memset(&mask[0], 0xFF, sizeof(CamOsCpuMask_t));
}

void CamOsCpumaskClearCpu(int cpu, CamOsCpuMask_t *mask)
{
    CAM_OS_CLEAR_BIT(cpu, mask->nPriv);
}

void CamOsCpumaskClearAll(CamOsCpuMask_t *mask)
{
    memset(&mask[0], 0, sizeof(CamOsCpuMask_t));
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
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)ptMutex;
    if (ptHandle)
    {
        if (0 != pthread_mutex_init(&ptHandle->tMutex, NULL))
        {
            CAM_OS_WARN("init fail");
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsMutexDestroy(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)ptMutex;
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
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)ptMutex;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Mutex is not initialized before lock\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != pthread_mutex_lock(&ptHandle->tMutex))
        {
            CAM_OS_WARN("lock fail");
            eRet = CAM_OS_FAIL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsMutexTryLock(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    s32             nErr     = 0;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)ptMutex;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Mutex is not initialized before try_lock\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != (nErr = pthread_mutex_trylock(&ptHandle->tMutex)))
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
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsMutexLU_t *ptHandle = (CamOsMutexLU_t *)ptMutex;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Mutex is not initialized before unlock\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != pthread_mutex_unlock(&ptHandle->tMutex))
        {
            CAM_OS_WARN("unlock fail");
            eRet = CAM_OS_FAIL;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsTsemInit(CamOsTsem_t *ptTsem, u32 nVal)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)ptTsem;
    if (ptHandle)
    {
        if (0 != sem_init(&ptHandle->tSem, 1, nVal))
        {
            CAM_OS_WARN("init fail");
            CamOsPrintf("err: %d\n", errno);
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsTsemDeinit(CamOsTsem_t *ptTsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)ptTsem;
    if (ptHandle)
    {
        if (0 != sem_destroy(&ptHandle->tSem))
        {
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = 0;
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
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)ptTsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Semaphore is not initialized before up\n");
            CamOsCallStack();
        }

        sem_post(&ptHandle->tSem);
    }
}

void CamOsTsemDown(CamOsTsem_t *ptTsem)
{
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)ptTsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Semaphore is not initialized before down\n");
            CamOsCallStack();
        }

        while (0 != sem_wait(&ptHandle->tSem) && errno == EINTR)
        {
        }
    }
}

CamOsRet_e CamOsTsemDownInterruptible(CamOsTsem_t *ptTsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)ptTsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Semaphore is not initialized before down_interruptible\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != sem_wait(&ptHandle->tSem))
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

CamOsRet_e CamOsTsemTimedDown(CamOsTsem_t *ptTsem, u32 nMsec)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t * ptHandle = (CamOsTsemLU_t *)ptTsem;
    struct timespec tFinalTime;
    s64             nNanoDelay = 0;
    s32             nRet       = 0;

    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Semaphore is not initialized before timed_down\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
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
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsTsemTryDown(CamOsTsem_t *ptTsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsTsemLU_t *ptHandle = (CamOsTsemLU_t *)ptTsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Semaphore is not initialized before try_down\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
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
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsRwsemInit(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    if (ptHandle)
    {
        if (0 != pthread_rwlock_init(&ptHandle->tRwsem, NULL))
        {
            CAM_OS_WARN("init fail");
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsRwsemDeinit(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    if (ptHandle)
    {
        if (0 != pthread_rwlock_destroy(&ptHandle->tRwsem))
        {
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = 0;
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
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: RW_Semaphore is not initialized before up_read\n");
            CamOsCallStack();
        }

        pthread_rwlock_unlock(&ptHandle->tRwsem);
    }
}

void CamOsRwsemUpWrite(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: RW_Semaphore is not initialized before up_write\n");
            CamOsCallStack();
        }

        pthread_rwlock_unlock(&ptHandle->tRwsem);
    }
}

void CamOsRwsemDownRead(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: RW_Semaphore is not initialized before down_read\n");
            CamOsCallStack();
        }

        pthread_rwlock_rdlock(&ptHandle->tRwsem);
    }
}

void CamOsRwsemDownWrite(CamOsRwsem_t *ptRwsem)
{
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: RW_Semaphore is not initialized before down_write\n");
            CamOsCallStack();
        }

        pthread_rwlock_wrlock(&ptHandle->tRwsem);
    }
}

CamOsRet_e CamOsRwsemTryDownRead(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    s32             nErr;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: RW_Semaphore is not initialized before try_down_read\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != (nErr = pthread_rwlock_tryrdlock(&ptHandle->tRwsem)))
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
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsRwsemTryDownWrite(CamOsRwsem_t *ptRwsem)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsRwsemLU_t *ptHandle = (CamOsRwsemLU_t *)ptRwsem;
    s32             nErr;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: RW_Semaphore is not initialized before try_down_write\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != (nErr = pthread_rwlock_trywrlock(&ptHandle->tRwsem)))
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
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsSpinInit(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)ptSpinlock;
    if (ptHandle)
    {
        if (0 != pthread_spin_init(&ptHandle->tLock, 0))
        {
            eRet = CAM_OS_FAIL;
        }
        else
        {
            ptHandle->nInited = INIT_MAGIC_NUM;
        }
    }
    else
    {
        eRet = CAM_OS_PARAM_ERR;
    }
    return eRet;
}

CamOsRet_e CamOsSpinDeinit(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)ptSpinlock;
    if (ptHandle)
    {
        pthread_spin_destroy(&ptHandle->tLock);
        ptHandle->nInited = 0;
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
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)ptSpinlock;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Spinlock is not initialized before lock\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != pthread_spin_lock(&ptHandle->tLock))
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

CamOsRet_e CamOsSpinUnlock(CamOsSpinlock_t *ptSpinlock)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CamOsSpinlockLU_t *ptHandle = (CamOsSpinlockLU_t *)ptSpinlock;
    if (ptHandle)
    {
        if (ptHandle->nInited != INIT_MAGIC_NUM)
        {
            CamOsPrintf("WARNING: Spinlock is not initialized before unlock\n");
            CamOsCallStack();
            eRet = CAM_OS_FAIL;
        }

        if (0 != pthread_spin_unlock(&ptHandle->tLock))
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

CamOsRet_e CamOsSpinLockIrqSave(CamOsSpinlock_t *ptSpinlock)
{
    return CamOsSpinLock(ptSpinlock);
}

CamOsRet_e CamOsSpinUnlockIrqRestore(CamOsSpinlock_t *ptSpinlock)
{
    return CamOsSpinUnlock(ptSpinlock);
}

CamOsRet_e CamOsRtMutexInit(CamOsRtMutex_t *ptRtMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;

    return eRet;
}

CamOsRet_e CamOsRtMutexDestroy(CamOsRtMutex_t *ptRtMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;

    return eRet;
}

CamOsRet_e CamOsRtMutexLock(CamOsRtMutex_t *ptRtMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;

    return eRet;
}

CamOsRet_e CamOsRtMutexUnlock(CamOsRtMutex_t *ptRtMutex)
{
    CamOsRet_e eRet = CAM_OS_OK;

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
    if (ptWork)
    {
        ptWork->eStatus = CAM_OS_WORKQUEUE_EXECUTING;
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    return ptWork;
}

static void _CmaOsWorkQurueDelayCb(void *nDataAddr)
{
    CamOsWork_t *         tWork           = (CamOsWork_t *)nDataAddr;
    CamOsWorkQueuePriv_t *ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)tWork->pWorkQueue;

    CamOsTimerDelete(&tWork->tTimer);

    CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
    if (tWork->eStatus == CAM_OS_WORKQUEUE_WAIT_DELAY)
    {
        ptWorkQueuePriv->nWorkSerialNumMax++;
        tWork->nWorkSerialNum = ptWorkQueuePriv->nWorkSerialNumMax;
        tWork->eStatus        = CAM_OS_WORKQUEUE_WAIT;
    }
    else
    {
        tWork->pfnFunc = NULL;
        CamOsPrintf("%s: work status error (%d)\n", __FUNCTION__, tWork->eStatus);
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    CamOsTsemUp(&ptWorkQueuePriv->tTsem);

    return;
}

static s32 _CamOsWorkQueueProcThread(void *pArg)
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
    return 0;
}

CamOsRet_e CamOsWorkQueueCreate(CamOsWorkQueue *ptWorkQueue, const char *szName, u32 nMax)
{
    CamOsWorkQueuePriv_t *ptWorkQueuePriv;
    CamOsThreadAttrb_t    tAttr = {0};
    CamOsRet_e            eRet  = CAM_OS_OK;
    u32                   i     = 0;

    *ptWorkQueue = NULL;

    ptWorkQueuePriv = (CamOsWorkQueuePriv_t *)CamOsMemCalloc(1, sizeof(CamOsWorkQueuePriv_t));
    if (!ptWorkQueuePriv)
    {
        return CAM_OS_ALLOCMEM_FAIL;
    }

    CamOsSpinInit(&ptWorkQueuePriv->tLock);

    // Initialize works
    ptWorkQueuePriv->tWorks = (CamOsWork_t *)CamOsMemCalloc(1, nMax * sizeof(CamOsWork_t));
    if (!ptWorkQueuePriv->tWorks)
    {
        CamOsSpinDeinit(&ptWorkQueuePriv->tLock);
        CamOsMemRelease(ptWorkQueuePriv);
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
    tAttr.nPriority  = 50;
    tAttr.nStackSize = 0;
    tAttr.szName     = (char *)szName;

    CamOsAtomicSet(&ptWorkQueuePriv->tReady, 1);

    eRet = CamOsThreadCreate(&(ptWorkQueuePriv->tThread), &tAttr, (void *)_CamOsWorkQueueProcThread, ptWorkQueuePriv);
    if (eRet != CAM_OS_OK)
    {
        CamOsTsemDeinit(&ptWorkQueuePriv->tTsem);
        CamOsSpinDeinit(&ptWorkQueuePriv->tLock);
        CamOsMemRelease(ptWorkQueuePriv->tWorks);
        CamOsMemRelease(ptWorkQueuePriv);
        return eRet;
    }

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
        for (i = 0; i < ptWorkQueuePriv->nMax; i++)
        {
            CamOsTimerDeleteSync(&ptWorkQueuePriv->tWorks[i].tTimer);
        }

        CamOsTsemDeinit(&ptWorkQueuePriv->tTsem);
        CamOsSpinDeinit(&ptWorkQueuePriv->tLock);

        CamOsMemRelease(ptWorkQueuePriv->tWorks);
        CamOsMemRelease(ptWorkQueuePriv);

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
            ptWork          = &ptWorkQueuePriv->tWorks[i];
            ptWork->pfnFunc = pfnFunc;
            ptWork->pData   = pData;
            if (!nDelay)
            {
                ptWorkQueuePriv->nWorkSerialNumMax++;
                ptWork->nWorkSerialNum = ptWorkQueuePriv->nWorkSerialNumMax;
                ptWork->eStatus        = CAM_OS_WORKQUEUE_WAIT;
            }
            else
            {
                ptWork->eStatus = CAM_OS_WORKQUEUE_WAIT_DELAY;
            }
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    if (ptWork)
    {
        if (!nDelay)
        {
            CamOsTsemUp(&ptWorkQueuePriv->tTsem);
        }
        else
        {
            CamOsTimerInit(&ptWork->tTimer);
            if (CamOsTimerAdd(&ptWork->tTimer, nDelay, ptWork, _CmaOsWorkQurueDelayCb) != CAM_OS_OK)
            {
                CamOsSpinLockIrqSave(&ptWorkQueuePriv->tLock);
                ptWork->pfnFunc = NULL;
                ptWork->eStatus = CAM_OS_WORKQUEUE_AVAILABLE;
                CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);
                return CAM_OS_FAIL;
            }
        }

        return CAM_OS_OK;
    }
    else
    {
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
            ptWorkQueuePriv->tWorks[i].pfnFunc = NULL;
            if (CamOsTimerDelete(&ptWorkQueuePriv->tWorks[i].tTimer))
            {
                ptWorkQueuePriv->tWorks[i].eStatus = CAM_OS_WORKQUEUE_AVAILABLE;
            }
        }
    }
    CamOsSpinUnlockIrqRestore(&ptWorkQueuePriv->tLock);

    return CAM_OS_OK;
}

#if defined(CONFIG_TRACE_CAM_OS_MEM)
static void _CamOSTraceInfoAlloc(unsigned long nPtr, u32 nSize, CamOsMemTrace_e eTraceType, unsigned long nTraceCaller)
{
    CamOsMemTraceInfo_t *pstMemInfo = NULL;
    unsigned long        flags      = 0;

    pstMemInfo = (CamOsMemTraceInfo_t *)kzalloc(sizeof(CamOsMemTraceInfo_t), in_interrupt() ? GFP_ATOMIC : GFP_KERNEL);
    if (!pstMemInfo)
    {
        printk(KERN_WARNING "%s alloc TRACE_MEM INFO fail\n", __FUNCTION__);
        return;
    }
    memset(pstMemInfo, 0, sizeof(CamOsMemTraceInfo_t));
    pstMemInfo->nVirAddr   = nPtr;
    pstMemInfo->nSize      = nSize;
    pstMemInfo->nTraceFunc = nTraceCaller;
    spin_lock_irqsave(&_gtCamOsMemTracelock, flags);
    CAM_OS_HASH_ADD(_gtCamOsMemTraceHash, &pstMemInfo->tHList, eTraceType);
    spin_unlock_irqrestore(&_gtCamOsMemTracelock, flags);
}

static void _CamOSTraceInfoFree(unsigned long nPtr, CamOsMemTrace_e eTraceType)
{
    CamOsMemTraceInfo_t *    pstMemInfo = NULL;
    struct CamOsHListNode_t *pos        = NULL;
    unsigned long            flags      = 0;

    spin_lock_irqsave(&_gtCamOsMemTracelock, flags);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(_gtCamOsMemTraceHash, pstMemInfo, pos, tHList, eTraceType)
    {
        if (pstMemInfo && (pstMemInfo->nVirAddr == nPtr))
        {
            CAM_OS_HASH_DEL(&pstMemInfo->tHList);
            spin_unlock_irqrestore(&_gtCamOsMemTracelock, flags);
            kfree((void *)pstMemInfo);
            return;
        }
    }
    spin_unlock_irqrestore(&_gtCamOsMemTracelock, flags);
}

#endif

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

extern s32 MI_SYS_FlushInvCache(void *pVirtualAddress, u32 u32Length) __attribute__((weak));

static void _CamOsMemFlushInv(void *pPtr, u32 nSize)
{
    if (!MI_SYS_FlushInvCache)
    {
        CAM_OS_WARN("needs libmi_sys");
        return;
    }

    if (MI_SYS_FlushInvCache(pPtr, nSize) != 0)
    {
        CAM_OS_WARN("fail");
    }
}

void CamOsMemFlush(void *pPtr, u32 nSize)
{
    _CamOsMemFlushInv(pPtr, nSize);
}

void CamOsMemFlushExt(void *pVa, ss_phys_addr_t pPa, u32 nSize)
{
    _CamOsMemFlushInv(pVa, nSize);
}

void CamOSMemTraceSort(int (*pfnFunc)(CamOsMemTraceInfo_t *, void *), void *pData)
{
#if defined(CONFIG_TRACE_CAM_OS_MEM)
    CamOsMemTrace_e      eMemType   = 0;
    unsigned long        flags      = 0;
    CamOsMemTraceInfo_t *pstMemInfo = NULL;

    if (!pfnFunc)
        return;
    spin_lock_irqsave(&_gtCamOsMemTracelock, flags);
    for (eMemType = CAM_OS_MEM_TRACE_ALLOC; eMemType < CAM_OS_MEM_TRACE_MAX; eMemType++)
    {
        CAM_OS_HASH_FOR_EACH_POSSIBLE(_gtCamOsMemTraceHash, pstMemInfo, tHList, eMemType)
        {
            pfnFunc(pstMemInfo, pData);
        }
    }
    spin_unlock_irqrestore(&_gtCamOsMemTracelock, flags);
#else
    CAM_OS_WARN("not set CONFIG_TRACE_CAM_OS_MEM in " OS_NAME);
#endif
}

void CamOsMemInvalidate(void *pPtr, u32 nSize)
{
    _CamOsMemFlushInv(pPtr, nSize);
}

void CamOsMiuPipeFlush(void)
{
    CAM_OS_WARN("not support in " OS_NAME);
}

static s32 _CheckContMemInfoListInited(void)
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
    CamOsRet_e eRet = CAM_OS_OK;
#ifndef NO_MDRV_MSYS
    s32             nMsysFd   = -1;
    MSYS_DMEM_INFO *ptMsysMem = NULL;
    ss_phys_addr_t  tPhysAddr = 0;

    do
    {
        _CheckContMemInfoListInited();

        if (0 > (nMsysFd = open("/dev/msys", O_RDWR | O_SYNC)))
        {
            fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
            eRet = CAM_OS_FAIL;
            break;
        }

        ptMsysMem = (MSYS_DMEM_INFO *)malloc(sizeof(MSYS_DMEM_INFO));
        MSYS_ADDR_TRANSLATION_INFO tAddrInfo;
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

        fprintf(stderr, "%s physAddr<0x%llx> size<%d>\n", __FUNCTION__, ptMsysMem->phys, ptMsysMem->length);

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

    return tPhysAddr;
#else
    _CheckContMemInfoListInited();
#endif
    return eRet;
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
            if (0 > (nMsysfd = open("/dev/msys", O_RDWR | O_SYNC)))
            {
                fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
                eRet = CAM_OS_FAIL;
                break;
            }

            _CheckContMemInfoListInited();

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

    _CheckContMemInfoListInited();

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
        if (0 > (nMsysFd = open("/dev/msys", O_RDWR | O_SYNC)))
        {
            fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
            break;
        }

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
        if (0 > (nMsysFd = open("/dev/msys", O_RDWR | O_SYNC)))
        {
            fprintf(stderr, "%s open /dev/msys failed!!\n", __FUNCTION__);
            break;
        }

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
    unsigned long  nAddr     = (unsigned long)pPtr;
    unsigned long  nPageSize = sysconf(_SC_PAGESIZE);
    u64            nEntry    = 0;
    u64            nPfn      = 0;
    ss_phys_addr_t nPhys     = 0;
    s32            nFd       = open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC);

    if (nFd < 0)
    {
        CAM_OS_WARN("open pagemap fail");
        return 0;
    }

    if (pread(nFd, &nEntry, sizeof(nEntry), (off_t)(nAddr / nPageSize) * sizeof(nEntry)) == sizeof(nEntry))
    {
        nPfn = nEntry & PAGEMAP_PFN_MASK;
        if ((nEntry & PAGEMAP_PRESENT) && nPfn)
        {
            nPhys = nPfn * nPageSize + nAddr % nPageSize;
        }
    }
    close(nFd);

    return nPhys;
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

    if (0 > (nMemFd = open("/dev/mem", O_RDWR | O_SYNC)))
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

static s64 _CamOsTimerNow(void)
{
    struct timespec tNow = {0};

    clock_gettime(CLOCK_MONOTONIC, &tNow);

    return tNow.tv_sec * 1000000000LL + tNow.tv_nsec;
}

static void _CamOsTimerOnce(void)
{
    pthread_condattr_t tAttr;

    pthread_condattr_init(&tAttr);
    pthread_condattr_setclock(&tAttr, CLOCK_MONOTONIC);
    pthread_cond_init(&_gtTimerWakeUp, &tAttr);
    pthread_condattr_destroy(&tAttr);
}

static CamOsTimerEntry_t *_CamOsTimerFind(CamOsTimer_t *ptTimer)
{
    CamOsTimerEntry_t *ptEntry = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(ptEntry, &_gtTimerList, tList)
    {
        if (ptEntry->ptTimer == ptTimer)
        {
            return ptEntry;
        }
    }

    return NULL;
}

static u32 _CamOsTimerRemove(CamOsTimer_t *ptTimer)
{
    CamOsTimerEntry_t *ptEntry = _CamOsTimerFind(ptTimer);
    u32                nPending = 0;

    if (ptEntry)
    {
        nPending = ptEntry->bPending;
        CAM_OS_LIST_DEL(&ptEntry->tList);
        free(ptEntry);
    }

    return nPending;
}

static void *_CamOsTimerProcThread(void *pArg)
{
    CamOsTimerEntry_t *ptEntry  = NULL;
    CamOsTimerEntry_t *ptNext   = NULL;
    CamOsTimerCallback pfnFunc  = NULL;
    void *             pDataPtr = NULL;
    struct timespec    tExpire;

    pthread_mutex_lock(&_gtTimerLock);
    while (1)
    {
        ptNext = NULL;
        CAM_OS_LIST_FOR_EACH_ENTRY(ptEntry, &_gtTimerList, tList)
        {
            if (ptEntry->bPending && (!ptNext || ptEntry->nExpireNs < ptNext->nExpireNs))
            {
                ptNext = ptEntry;
            }
        }

        if (!ptNext)
        {
            pthread_cond_wait(&_gtTimerWakeUp, &_gtTimerLock);
        }
        else if (ptNext->nExpireNs > _CamOsTimerNow())
        {
            tExpire.tv_sec  = ptNext->nExpireNs / 1000000000LL;
            tExpire.tv_nsec = ptNext->nExpireNs % 1000000000LL;
            pthread_cond_timedwait(&_gtTimerWakeUp, &_gtTimerLock, &tExpire);
        }
        else
        {
            ptNext->bPending = 0;
            pfnFunc          = ptNext->pfnFunc;
            pDataPtr         = ptNext->pDataPtr;
            _gptTimerRunning = ptNext->ptTimer;
            pthread_mutex_unlock(&_gtTimerLock);

            pfnFunc(pDataPtr);

            pthread_mutex_lock(&_gtTimerLock);
            _gptTimerRunning = NULL;
            pthread_cond_broadcast(&_gtTimerDone);
        }
    }

    return NULL;
}

static CamOsRet_e _CamOsTimerStart(CamOsTimerEntry_t *ptEntry, u32 nMsec)
{
    pthread_attr_t tAttr;
    sigset_t       tAll, tOld;

    if (!_gbTimerThreadRun)
    {
        pthread_once(&_gtTimerOnce, _CamOsTimerOnce);
        pthread_attr_init(&tAttr);
        pthread_attr_setdetachstate(&tAttr, PTHREAD_CREATE_DETACHED);
        sigfillset(&tAll);
        pthread_sigmask(SIG_SETMASK, &tAll, &tOld);
        _gbTimerThreadRun = (0 == pthread_create(&_gtTimerThread, &tAttr, _CamOsTimerProcThread, NULL));
        pthread_sigmask(SIG_SETMASK, &tOld, NULL);
        pthread_attr_destroy(&tAttr);
        if (!_gbTimerThreadRun)
        {
            CAM_OS_WARN("create thread fail");
            return CAM_OS_FAIL;
        }
    }

    CAM_OS_LIST_DEL(&ptEntry->tList);
    CAM_OS_LIST_ADD_TAIL(&ptEntry->tList, &_gtTimerList);
    ptEntry->nExpireNs = _CamOsTimerNow() + nMsec * 1000000LL;
    ptEntry->bPending  = 1;
    pthread_cond_signal(&_gtTimerWakeUp);

    return CAM_OS_OK;
}

CamOsRet_e CamOsTimerInit(CamOsTimer_t *ptTimer)
{
    if (!ptTimer)
    {
        return CAM_OS_PARAM_ERR;
    }

    pthread_mutex_lock(&_gtTimerLock);
    _CamOsTimerRemove(ptTimer);
    pthread_mutex_unlock(&_gtTimerLock);
    memset(ptTimer, 0, sizeof(CamOsTimer_t));

    return CAM_OS_OK;
}

u32 CamOsTimerDelete(CamOsTimer_t *ptTimer)
{
    u32 nPending = 0;

    if (ptTimer)
    {
        pthread_mutex_lock(&_gtTimerLock);
        nPending = _CamOsTimerRemove(ptTimer);
        pthread_mutex_unlock(&_gtTimerLock);
    }

    return nPending;
}

u32 CamOsTimerDeleteSync(CamOsTimer_t *ptTimer)
{
    u32 nPending = 0;

    if (ptTimer)
    {
        pthread_mutex_lock(&_gtTimerLock);
        nPending = _CamOsTimerRemove(ptTimer);
        while (_gptTimerRunning == ptTimer && !pthread_equal(pthread_self(), _gtTimerThread))
        {
            pthread_cond_wait(&_gtTimerDone, &_gtTimerLock);
            nPending |= _CamOsTimerRemove(ptTimer);
        }
        pthread_mutex_unlock(&_gtTimerLock);
    }

    return nPending;
}

CamOsRet_e CamOsTimerAdd(CamOsTimer_t *ptTimer, u32 nMsec, void *pDataPtr, CamOsTimerCallback pfnFunc)
{
    CamOsRet_e         eRet    = CAM_OS_OK;
    CamOsTimerEntry_t *ptEntry = NULL;

    if (!ptTimer || !pfnFunc)
    {
        return CAM_OS_PARAM_ERR;
    }

    pthread_mutex_lock(&_gtTimerLock);
    ptEntry = _CamOsTimerFind(ptTimer);
    if (!ptEntry)
    {
        ptEntry = calloc(1, sizeof(CamOsTimerEntry_t));
        if (ptEntry)
        {
            ptEntry->ptTimer = ptTimer;
            CAM_OS_LIST_ADD_TAIL(&ptEntry->tList, &_gtTimerList);
        }
    }

    if (ptEntry)
    {
        ptEntry->pfnFunc  = pfnFunc;
        ptEntry->pDataPtr = pDataPtr;
        eRet              = _CamOsTimerStart(ptEntry, nMsec);
        if (eRet != CAM_OS_OK)
        {
            _CamOsTimerRemove(ptTimer);
        }
    }
    else
    {
        eRet = CAM_OS_ALLOCMEM_FAIL;
    }
    pthread_mutex_unlock(&_gtTimerLock);

    return eRet;
}

CamOsRet_e CamOsTimerModify(CamOsTimer_t *ptTimer, u32 nMsec)
{
    CamOsRet_e         eRet    = CAM_OS_FAIL;
    CamOsTimerEntry_t *ptEntry = NULL;

    if (!ptTimer)
    {
        return CAM_OS_PARAM_ERR;
    }

    pthread_mutex_lock(&_gtTimerLock);
    ptEntry = _CamOsTimerFind(ptTimer);
    if (ptEntry)
    {
        eRet = _CamOsTimerStart(ptEntry, nMsec);
    }
    pthread_mutex_unlock(&_gtTimerLock);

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
        fd = open("/sys/devices/system/miu/miu_bw0/dram_info", O_RDONLY);
        if (fd >= 0)
        {
            read(fd, buf, sizeof(buf));
            sscanf(buf,
                   "DRAM Type:   DDR%hd\n"
                   "DRAM Size:   %lldMB\n"
                   "DRAM Freq:   %dMHz\n"
                   "MIUPLL Freq: %dMHz\n"
                   "Bus Width:   %hdbit",
                   &ptInfo->nType, &ptInfo->nBytes, &dram_freq, &miupll_freq, &ptInfo->nBusWidth);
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

u32 CamOsChipId(void)
{
    int  fd;
    char buf[32];
    u32  id = 0;

    fd = open("/sys/devices/virtual/mstar/msys/CHIP_ID", O_RDONLY);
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

    fd = open("/sys/devices/virtual/mstar/msys/CHIP_VERSION", O_RDONLY);
    if (fd >= 0)
    {
        read(fd, buf, sizeof(buf));
        sscanf(buf, "Chip_Version: %u", &rev);
        rev += 1; // 1:U01, 2:U02 ...
        close(fd);
    }

    return rev;
}

CamOsRet_e CamOsGetCpuOnline(CamOsCpuMask_t *ptMask)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    eRet = CAM_OS_FAIL;
    return eRet;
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

CamOsRet_e FORCE_INLINE CamOsInInterrupt(void)
{
    CamOsRet_e eRet = CAM_OS_OK;
    CAM_OS_WARN("not support in " OS_NAME);
    return eRet;
}

void FORCE_INLINE CamOsMemoryBarrier(void)
{
    asm volatile("" : : : "memory");
}

void FORCE_INLINE CamOsSmpMemoryBarrier(void)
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

#if !defined(__GLIBC__) && !defined(__UCLIBC__)
static _Unwind_Reason_Code _CamOsPrintFrame(struct _Unwind_Context *pContext, void *pArg)
{
    Dl_info       tInfo;
    unsigned long nPc = _Unwind_GetIP(pContext);

    if (dladdr((void *)nPc, &tInfo) && tInfo.dli_fname)
        printf("%s(%s+0x%lx) [0x%lx]\n", tInfo.dli_fname, tInfo.dli_sname ? tInfo.dli_sname : "",
               nPc - (unsigned long)(tInfo.dli_sname ? tInfo.dli_saddr : tInfo.dli_fbase), nPc);
    else
        printf("[0x%lx]\n", nPc);
    return ++*(int *)pArg < 64 ? _URC_NO_REASON : _URC_END_OF_STACK;
}

void CamOsCallStack(void)
{
    int nFrames = 0;

    _Unwind_Backtrace(_CamOsPrintFrame, &nFrames);
}
#else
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
#endif

long CamOsStrtol(const char *szStr, char **szEndptr, s32 nBase)
{
    return strtol(szStr, szEndptr, nBase);
}

unsigned long CamOsStrtoul(const char *szStr, char **szEndptr, s32 nBase)
{
    return strtoul(szStr, szEndptr, nBase);
}

unsigned long long CamOsStrtoull(const char *szStr, char **szEndptr, s32 nBase)
{
    return strtoull(szStr, szEndptr, nBase);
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
        if (~(nTemp = *pLongBitmap))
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
    int                     lev;                                   /* index into part[] */
    int                     max_lev = 0;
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
