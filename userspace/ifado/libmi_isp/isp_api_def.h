#ifndef _ISP_API_DEF_H_
#define _ISP_API_DEF_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "isp_api_call.h"

#ifdef CHIP_IFORD
/* The driver takes no parameters whose type is empty */
#define MI_ISP_API_CHECK_TYPE(type, id)                                                        \
    if (sizeof(type) == 0)                                                                     \
    {                                                                                          \
        printf("[%s][%s] APIID:%d not support \n", __FILE__, __FUNCTION__, id);                \
        return MI_ERR_ISP_NOT_SUPPORT;                                                         \
    }
#else
#define MI_ISP_API_CHECK_TYPE(type, id)
#endif

#define MI_ISP_API_SET(func, type, id)                      \
    MI_S32 func(MI_U32 DevId, MI_U32 Channel, type *data)   \
    {                                                       \
        MI_ISP_API_CHECK_TYPE(type, id)                     \
        MI_SETAPI(DevId, Channel, id, type, data);          \
    }

#define MI_ISP_API_GET(func, type, id)                      \
    MI_S32 func(MI_U32 DevId, MI_U32 Channel, type *data)   \
    {                                                       \
        MI_ISP_API_CHECK_TYPE(type, id)                     \
        MI_GETAPI(DevId, Channel, id, type, data);          \
    }

#define MI_ISP_API_NONE(func, type, id)                     \
    MI_S32 func(MI_U32 DevId, MI_U32 Channel, type *data)   \
    {                                                       \
        printf("[%s] APIID:%d not support\n", #func, id);   \
        return MI_ERR_ISP_NOT_SUPPORT;                      \
    }

#define MI_ISP_API_CALLBACK(name, func, type)                                           \
    MI_S32 name(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)       \
    {                                                                                   \
        MI_S32 s32Ret;                                                                  \
        type * stParam = malloc(sizeof(type));                                          \
                                                                                        \
        if (!stParam)                                                                   \
        {                                                                               \
            printf("[%s] alloc %d error\n", #name, (int)sizeof(type));                  \
            return -1;                                                                  \
        }                                                                               \
        memcpy(stParam, param_ary[0], sizeof(type));                                    \
        s32Ret = func(DevId, Channel, stParam);                                         \
        free(stParam);                                                                  \
        return s32Ret;                                                                  \
    }

#define MI_ISP_API_CALLBACK_NONE(name)                                                  \
    MI_S32 name(MI_U32 DevId, MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num)       \
    {                                                                                   \
        printf("[%s] not support\n", #name);                                            \
        return MI_ERR_ISP_NOT_SUPPORT;                                                  \
    }

typedef MI_S32 (*MI_ISP_ApiFunc)(MI_U32 DevId, MI_U32 Channel, void *data);

typedef struct MI_ISP_ApiEntry_s
{
    MI_U16         u16ApiId;
    MI_BOOL        bAnyLen;
    MI_U32         u32Len;
    MI_ISP_ApiFunc fpFunc;
} MI_ISP_ApiEntry_t;

#define MI_ISP_API_ENTRY(id, func, type) {id, FALSE, sizeof(type), (MI_ISP_ApiFunc)func}

static inline const MI_ISP_ApiEntry_t *_MI_ISP_FindApi(const MI_ISP_ApiEntry_t *pstTable, MI_U32 u32Num, MI_U16 u16ApiId)
{
    MI_U32 i;

    for (i = 0; i < u32Num; i++)
    {
        if (pstTable[i].u16ApiId == u16ApiId)
        {
            return &pstTable[i];
        }
    }

    return NULL;
}

#endif
