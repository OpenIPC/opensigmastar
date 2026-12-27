/*
 * cam_os_struct.h- Sigmastar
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

#ifndef __CAM_OS_STRUCT_H__
#define __CAM_OS_STRUCT_H__

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include "cam_os_util.h"

#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdint.h>

#define CAM_OS_MUTEX_SIZE \
    CAM_OS_ALIGN_UP(sizeof(pthread_mutex_t) + sizeof(unsigned long), sizeof(unsigned long)) / sizeof(unsigned long)
#define CAM_OS_TSEM_SIZE \
    CAM_OS_ALIGN_UP(sizeof(sem_t) + sizeof(unsigned long), sizeof(unsigned long)) / sizeof(unsigned long)
#define CAM_OS_RWTSEM_SIZE \
    CAM_OS_ALIGN_UP(sizeof(pthread_rwlock_t) + sizeof(unsigned long), sizeof(unsigned long)) / sizeof(unsigned long)
#define CAM_OS_SPINLOCK_SIZE \
    CAM_OS_ALIGN_UP(sizeof(pthread_spinlock_t) + sizeof(unsigned long), sizeof(unsigned long)) / sizeof(unsigned long)
#define CAM_OS_RTMUTEX_SIZE \
    CAM_OS_ALIGN_UP(sizeof(pthread_mutex_t) + sizeof(unsigned long), sizeof(unsigned long)) / sizeof(unsigned long)
#define CAM_OS_TIMER_SIZE    CAM_OS_ALIGN_UP(sizeof(timer_t), sizeof(unsigned long)) / sizeof(unsigned long)
#define CAM_OS_MEMCACHE_SIZE 0
#define CAM_OS_IDR_SIZE                                                                                       \
    CAM_OS_ALIGN_UP(sizeof(void **) + sizeof(unsigned long *) + sizeof(unsigned long), sizeof(unsigned long)) \
        / sizeof(unsigned long)
#define CAM_OS_CPUMASK_SIZE CAM_OS_ALIGN_UP(sizeof(cpu_set_t), sizeof(unsigned long)) / sizeof(unsigned long)

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif //__CAM_OS_STRUCT_H__
