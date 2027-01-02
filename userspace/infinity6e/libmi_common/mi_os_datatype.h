#ifndef _MI_OS_DATATYPE_H_
#define _MI_OS_DATATYPE_H_

#include "mi_common_datatype.h"

struct MI_OS_Mutex_s
{
    MI_U8 au8Priv[44];
};

typedef struct MI_OS_Mutex_s MI_OS_Mutex_t;

struct MI_OS_Semaphore_s
{
    MI_U8 au8Priv[80];
};

typedef struct MI_OS_Semaphore_s MI_OS_Semaphore_t;

struct MI_OS_WaitCond_s
{
    MI_U8 au8Priv[80];
};

typedef struct MI_OS_WaitCond_s MI_OS_WaitCond_t;

struct MI_OS_TimeSpec_s
{
    MI_U32 u32Sec;
    MI_U32 u32NanoSec;
};

typedef struct MI_OS_TimeSpec_s MI_OS_TimeSpec_t;

struct MI_OS_ThreadAttr_s
{
    MI_U16 u16Priority;
    MI_U16 u16StackSize;
};

typedef struct MI_OS_ThreadAttr_s MI_OS_ThreadAttr_t;

struct MI_OS_Atomic_s
{
    union
    {
        MI_U32 u32Counter;
        MI_S32 s32Counter;
    };
};

typedef struct MI_OS_Atomic_s MI_OS_Atomic_t;

typedef void *MI_OS_Thread_t;

#endif
