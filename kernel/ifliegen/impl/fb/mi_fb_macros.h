#ifndef _MI_FB_MACROS_H_
#define _MI_FB_MACROS_H_

#include "mi_module_define.h"

#define MI_FB_INVALID_BPP 0xFFFF

#define MI_FB_ALIGN_UP(x, align) (((x) + ((align)-1)) / (align) * (align))

#define MI_FB_CHECK_POINTER(line, ptr, ret)                       \
    do                                                            \
    {                                                             \
        if ((ptr) == NULL)                                        \
        {                                                         \
            DBG_EXIT_ERR(line, "parameter pointer is null.\n");   \
            return ret;                                           \
        }                                                         \
    } while (0)

#define MI_FB_CHECK_OPEN(line, pstDevice)                                              \
    do                                                                                 \
    {                                                                                  \
        if ((pstDevice)->u32RefCnt == 0)                                               \
        {                                                                              \
            DBG_EXIT_ERR(line, "FB did not open\n", MI_SYS_PROC_FuncName(), line);     \
            return MI_ERR_FB_BUSY;                                                     \
        }                                                                              \
    } while (0)

#define MI_FB_GET_BPP(eColorFmt)               \
    ({                                         \
        MI_U16 u16Bpp;                         \
        switch (eColorFmt)                     \
        {                                      \
            case E_MI_FB_COLOR_FMT_ARGB8888:   \
                u16Bpp = 32;                   \
                break;                         \
            case E_MI_FB_COLOR_FMT_RGB565:     \
            case E_MI_FB_COLOR_FMT_ARGB4444:   \
            case E_MI_FB_COLOR_FMT_ARGB1555:   \
            case E_MI_FB_COLOR_FMT_YUV422:     \
                u16Bpp = 16;                   \
                break;                         \
            case E_MI_FB_COLOR_FMT_I8:         \
                u16Bpp = 8;                    \
                break;                         \
            case E_MI_FB_COLOR_FMT_I4:         \
                u16Bpp = 4;                    \
                break;                         \
            case E_MI_FB_COLOR_FMT_I2:         \
                u16Bpp = 2;                    \
                break;                         \
            default:                           \
                u16Bpp = MI_FB_INVALID_BPP;    \
                break;                         \
        }                                      \
        u16Bpp;                                \
    })

#define MI_FB_GET_JSON_INT(pJson, key, def)                               \
    ({                                                                    \
        MI_S32 val        = def;                                          \
        cJSON *pJsonValue = MI_COMMON_CJSON_GetObjectItem(pJson, key);    \
        if (pJsonValue)                                                   \
        {                                                                 \
            val = pJsonValue->valueint;                                   \
        }                                                                 \
        val;                                                              \
    })

#endif
