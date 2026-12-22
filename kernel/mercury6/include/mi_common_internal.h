#ifndef _MI_COMMON_INTERNAL_H_
#define _MI_COMMON_INTERNAL_H_

#include "cam_os_wrapper.h"

struct MI_DEVICE_Object_s;

typedef enum
{
    E_MI_COMMON_CALL_FROM_API = 0,
    E_MI_COMMON_CALL_FROM_IOCTL = 1,
} MI_COMMON_CallFrom_e;

struct MI_COMMON_Client_s
{
    struct MI_DEVICE_Object_s *pstDevice;
    int pid;
    int tid;
    void *private;
};

typedef struct MI_COMMON_Client_s MI_COMMON_Client_t;

struct MI_DEVICE_Context_s
{
    const char *strModuleName;
    MI_COMMON_CallFrom_e eFrom;
    CamOsMutex_t *pstMutex;
    MI_COMMON_Client_t *pstClient;
    unsigned int u32Cmd;
};

typedef struct MI_DEVICE_Context_s MI_DEVICE_Context_t;

#endif
