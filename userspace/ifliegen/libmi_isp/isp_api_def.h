#ifndef _ISP_API_DEF_H_
#define _ISP_API_DEF_H_

#include <stdio.h>
#include <string.h>

#include "mi_isp_general.h"

#define MI_ISP_API_SET(func, type, id)                    \
    MI_S32 func(MI_U32 DevId, MI_U32 Channel, type *data) \
    {                                                     \
        MI_SETAPI(DevId, Channel, id, type, data);        \
    }

#define MI_ISP_API_GET(func, type, id)                    \
    MI_S32 func(MI_U32 DevId, MI_U32 Channel, type *data) \
    {                                                     \
        MI_GETAPI(DevId, Channel, id, type, data);        \
    }

#define MI_ISP_API_CALLBACK(name, func, type)                                                                    \
    MI_S32 name(MI_U32 DevId, MI_U32 Channel, MI_U8 *param_ary[], MI_U8 param_num)                               \
    {                                                                                                            \
        MI_S32 s32Ret;                                                                                           \
        type * stParam = CamOsMemCalloc(1, sizeof(type));                                                        \
                                                                                                                 \
        if (!stParam)                                                                                            \
        {                                                                                                        \
            CamOsPrintf("[%s][%s] alloc %d error\n", MI_ISP_FILE_NAME, __FUNCTION__, (int)sizeof(type));         \
            return -1;                                                                                           \
        }                                                                                                        \
        CamOsMemcpy(stParam, param_ary[0], sizeof(type));                                                        \
        s32Ret = func(DevId, Channel, stParam);                                                                  \
        CamOsMemRelease(stParam);                                                                                \
        return s32Ret;                                                                                           \
    }

typedef MI_S32 (*MI_ISP_ApiFunc)(MI_U32 DevId, MI_U32 Channel, void *data);

typedef struct MI_ISP_ApiEntry_s
{
    MI_U32         u32ApiId;
    MI_U32         u32Len;
    MI_ISP_ApiFunc fpFunc;
} MI_ISP_ApiEntry_t;

#define MI_ISP_API_ENTRY(id, func, type) {id, sizeof(type), (MI_ISP_ApiFunc)func}
#define MI_ISP_FIND_API(table, id)       _MI_ISP_FindApi(table, sizeof(table) / sizeof((table)[0]), id)

static inline const MI_ISP_ApiEntry_t *_MI_ISP_FindApi(const MI_ISP_ApiEntry_t *pstTable, MI_U32 u32Num,
                                                       MI_U32 u32ApiId)
{
    MI_U32 i;

    for (i = 0; i < u32Num; i++)
    {
        if (pstTable[i].u32ApiId == u32ApiId)
            return &pstTable[i];
    }

    return NULL;
}

#endif
