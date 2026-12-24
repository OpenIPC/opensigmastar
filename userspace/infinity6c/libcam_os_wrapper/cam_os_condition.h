/*
 * cam_os_condition.h- Sigmastar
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

#ifndef __CAM_OS_CONDITION_H__
#define __CAM_OS_CONDITION_H__

#include "cam_os_wrapper.h"

#include "pthread.h"
typedef struct
{
    pthread_mutex_t tMutex;
    pthread_cond_t  tCondition;
} CamOsCondition_t;

#define CamOsConditionInit(ptCondition)                         \
    (                                                           \
        {                                                       \
            pthread_condattr_t cattr;                           \
            pthread_condattr_init(&cattr);                      \
            pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC); \
            pthread_cond_init(ptCondition.tCondition, &cattr);  \
            pthread_mutex_init(ptCondition.tMutex, NULL);       \
        })

#define CamOsConditionDeinit(ptCondition)                 \
    (                                                     \
        {                                                 \
            pthread_cond_destroy(ptCondition.tCondition); \
            pthread_mutex_destroy(ptCondition.tMutex);    \
        })

#define CamOsConditionWakeUpAll(ptCondition)                \
    (                                                       \
        {                                                   \
            pthread_mutex_lock(ptCondition.tMutex);         \
            pthread_cond_broadcast(ptCondition.tCondition); \
            pthread_mutex_unlock(ptCondition.tMutex);       \
        })

#define CamOsConditionWait(ptCondition, condition)                             \
    (                                                                          \
        {                                                                      \
            CamOsRet_e __eRet = CAM_OS_OK;                                     \
            pthread_mutex_lock(ptCondition.tMutex);                            \
            while (!(condition))                                               \
                pthread_cond_wait(ptCondition.tCondition, ptCondition.tMutex); \
            pthread_mutex_unlock(ptCondition.tMutex);                          \
            __eRet;                                                            \
        })

#define __CamOsConditionTimedWait(ptCondition, condition, timeout_ms)                                   \
    (                                                                                                   \
        {                                                                                               \
            int             __ret = 1;                                                                  \
            struct timespec max_wait;                                                                   \
            s64             nano_sec = 0;                                                               \
            clock_gettime(CLOCK_MONOTONIC, &max_wait);                                                  \
            nano_sec = (timeout_ms * 1000000LL) + max_wait.tv_nsec;                                     \
            max_wait.tv_sec += (nano_sec / 1000000000LL);                                               \
            max_wait.tv_nsec = nano_sec % 1000000000LL;                                                 \
            pthread_mutex_lock(ptCondition.tMutex);                                                     \
            while (!(condition))                                                                        \
            {                                                                                           \
                if (0 != pthread_cond_timedwait(ptCondition.tCondition, ptCondition.tMutex, &max_wait)) \
                {                                                                                       \
                    __ret = (condition);                                                                \
                    break;                                                                              \
                }                                                                                       \
            }                                                                                           \
            pthread_mutex_unlock(ptCondition.tMutex);                                                   \
            __ret;                                                                                      \
        })

#define CamOsConditionTimedWait(ptCondition, condition, nMsec)             \
    (                                                                      \
        {                                                                  \
            CamOsRet_e __eRet = CAM_OS_OK;                                 \
            if (!__CamOsConditionTimedWait(ptCondition, condition, nMsec)) \
            {                                                              \
                __eRet = CAM_OS_TIMEOUT;                                   \
            }                                                              \
            __eRet;                                                        \
        })

#endif //__CAM_OS_CONDITION_H__
