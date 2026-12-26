#ifndef _RGN_MACROS_H_
#define _RGN_MACROS_H_

#include "mi_common_datatype.h"
#include "mi_print.h"

MI_BOOL IS_PRINT_MATCH_rgn(unsigned int level, const char *file, const char *func);

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)
#define DBG_ENTER(line, fmt, args...)    MI_PRINT(3, 8, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_ERR(line, fmt, args...)      MI_PRINT(1, 1, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_PRINT(1, 10, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_INFO(line, fmt, args...)     MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_TRACE(line, fmt, args...)    MI_PRINT(7, 7, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)      MI_PRINT(2, 2, "", "\x1b[1;33m", line, fmt, ##args)
#define MI_BUG_ON(line, exp)         \
    do                               \
    {                                \
        if (exp)                     \
        {                            \
            MI_SYS_PROC_BugOn(line); \
        }                            \
    } while (0)
#define MI_DEBUG_NAME_LEN 256
#define MI_MODULE_IOCTL_DEFINE(mod, modid, lock, table, fconn, fdisc, insmod, rmmod, fres, fsus, frese, fsusl)                \
    MI_DBG_LEVEL_e mod##_debug_level = 2;                                                                                     \
    char           mod##_debug_file[MI_DEBUG_NAME_LEN];                                                                       \
    char           mod##_debug_func[MI_DEBUG_NAME_LEN];                                                                       \
    static MI_DEVICE_Object_t mod##__midevice = {                                                                             \
        .name          = #mod,                                                                                                \
        .module_id     = modid,                                                                                               \
        .ioctl_table   = table,                                                                                               \
        .table_size    = sizeof(table) / sizeof(table[0]),                                                                    \
        .connected     = fconn,                                                                                               \
        .disconnected  = fdisc,                                                                                               \
        .resume        = fres,                                                                                                \
        .suspend       = fsus,                                                                                                \
        .resume_early  = frese,                                                                                               \
        .suspend_late  = fsusl,                                                                                               \
        .pstRwsem      = &lock,                                                                                               \
    };                                                                                                                        \
    static void (*mod##__Insmod)(const char *name) = insmod;                                                                  \
    static void (*mod##__Rmmod)(const char *name)  = rmmod;                                                                   \
    int                         mod##__module_init(void);                                                                     \
    void                        mod##__module_exit(void);                                                                     \
    CamProcEntry_t *            MI_DEVICE_GetSelfDir_##mod(void);                                                             \
    MI_DEVICE_Object_t *        MI_DEVICE_Instance_##mod(void);                                                               \
    MI_BOOL                     IS_PRINT_MATCH_##mod(unsigned int level, const char *file, const char *func);                 \
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd);                                                     \
    MI_BOOL IS_PRINT_MATCH_##mod(unsigned int level, const char *file, const char *func)                                      \
    {                                                                                                                         \
        char *p;                                                                                                              \
        if (mod##_debug_level < level)                                                                                        \
            return FALSE;                                                                                                     \
        if (mod##_debug_file[0])                                                                                              \
        {                                                                                                                     \
            if (!file)                                                                                                        \
                return FALSE;                                                                                                 \
            p = CamOsStrrchr(file, '/');                                                                                      \
            if (p)                                                                                                            \
                file = p + 1;                                                                                                 \
            if (!CamOsStrstr(mod##_debug_file, file))                                                                         \
                return FALSE;                                                                                                 \
        }                                                                                                                     \
        if (!mod##_debug_func[0])                                                                                             \
            return TRUE;                                                                                                      \
        return func && CamOsStrstr(mod##_debug_func, func) != NULL;                                                           \
    }                                                                                                                         \
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd)                                                      \
    {                                                                                                                         \
        if ((cmd & 0xff) < sizeof(table) / sizeof(table[0]))                                                                  \
            return table[cmd & 0xff].ioctl_func;                                                                              \
        return NULL;                                                                                                          \
    }                                                                                                                         \
    MI_DEVICE_Object_t *MI_DEVICE_Instance_##mod(void)                                                                        \
    {                                                                                                                         \
        return &mod##__midevice;                                                                                              \
    }                                                                                                                         \
    CamProcEntry_t *MI_DEVICE_GetSelfDir_##mod(void)                                                                          \
    {                                                                                                                         \
        return mod##__midevice.dir;                                                                                           \
    }                                                                                                                         \
    __attribute__((weak)) void AddUTIoctlTable(void)                                                                          \
    {                                                                                                                         \
    }                                                                                                                         \
    int mod##__module_init(void)                                                                                              \
    {                                                                                                                         \
        CAM_OS_INIT_LIST_HEAD(&mod##__midevice.list);                                                                         \
        CamOsRwsemInit(&lock);                                                                                                \
        mod##__midevice.dir = CamProcMkdir("mi_" #mod, MI_DEVICE_GetProcModuleDir());                                         \
        CamProcCreate("debug_level", mod##__midevice.dir, MI_DEVICE_NumberShow, MI_DEVICE_NumberWrite, &mod##_debug_level);   \
        CamProcCreate("debug_file", mod##__midevice.dir, MI_DEVICE_DebugShow, MI_DEVICE_DebugWrite, mod##_debug_file);        \
        CamProcCreate("debug_func", mod##__midevice.dir, MI_DEVICE_DebugShow, MI_DEVICE_DebugWrite, mod##_debug_func);        \
        CamProcCreate("module_version_file", mod##__midevice.dir, MI_DEVICE_VersionShow, NULL, MI_MODULE_VERSION_STRING);     \
        MI_DEVICE_SetProcHalDir_Tag(modid, CamProcMkdir("debug_hal", mod##__midevice.dir));                                   \
        AddUTIoctlTable();                                                                                                    \
        if (mod##__Insmod)                                                                                                    \
            mod##__Insmod(#mod);                                                                                              \
        return MI_DEVICE_Register(&mod##__midevice);                                                                          \
    }                                                                                                                         \
    void mod##__module_exit(void)                                                                                             \
    {                                                                                                                         \
        MI_DEVICE_Unregister(&mod##__midevice);                                                                               \
        if (mod##__Rmmod)                                                                                                     \
            mod##__Rmmod(#mod);                                                                                               \
        CamProcRemoveEntry("debug_hal", mod##__midevice.dir);                                                                 \
        CamProcRemoveEntry("debug_level", mod##__midevice.dir);                                                               \
        CamProcRemoveEntry("debug_file", mod##__midevice.dir);                                                                \
        CamProcRemoveEntry("debug_func", mod##__midevice.dir);                                                                \
        CamProcRemoveEntry("module_version_file", mod##__midevice.dir);                                                       \
        CamProcRemoveEntry("mi_" #mod, MI_DEVICE_GetProcModuleDir());                                                         \
        CamOsRwsemDeinit(&lock);                                                                                              \
    }
#define MI_MODULE_VERSION_STRING "OpenIPC ifliegen"
#ifndef MI_PRINT_MATCH
#define MI_PRINT_MATCH IS_PRINT_MATCH_rgn
#endif
#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_PROC_Print(level, logv, prefix, color, fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_PROC_FuncName(), line, ##args)
#define MI_RGN_ALIGN_DOWN(x, a) ((x) / (a) * (a))
#define MI_RGN_ALIGN_UP(x, a)   (((x) + (a) - 1) / (a) * (a))
#define MI_RGN_CHECK_POINTER_BUG(line, ptr)                                                              \
    do                                                                                                   \
    {                                                                                                    \
        if (NULL == (ptr))                                                                               \
        {                                                                                                \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, line);     \
            MI_SYS_PROC_BugOn(line);                                                                     \
        }                                                                                                \
    } while (0)
#define MI_RGN_CHECK_POINTER_RET(line, ptr, ret)                                                         \
    do                                                                                                   \
    {                                                                                                    \
        if (NULL == (ptr))                                                                               \
        {                                                                                                \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, line);     \
            return ret;                                                                                  \
        }                                                                                                \
    } while (0)
#define MI_RGN_CLIP_RECT(pstRect, pstSize)                                                                               \
    do                                                                                                                   \
    {                                                                                                                    \
        (pstRect)->s32X = MI_RGN_MAX(MI_RGN_MIN((pstRect)->s32X, (MI_S32)(pstSize)->u32Width), 0);                       \
        (pstRect)->s32Y = MI_RGN_MAX(MI_RGN_MIN((pstRect)->s32Y, (MI_S32)(pstSize)->u32Height), 0);                      \
        if ((MI_S32)(pstSize)->u32Width < (MI_S32)((pstRect)->u32Width + (pstRect)->s32X))                               \
        {                                                                                                                \
            (pstRect)->u32Width = (pstSize)->u32Width - (pstRect)->s32X;                                                 \
        }                                                                                                                \
        (pstRect)->u32Width = MI_RGN_MAX((MI_S32)(pstRect)->u32Width, 0);                                                \
        if ((MI_S32)(pstSize)->u32Height < (MI_S32)((pstRect)->u32Height + (pstRect)->s32Y))                             \
        {                                                                                                                \
            (pstRect)->u32Height = (pstSize)->u32Height - (pstRect)->s32Y;                                               \
        }                                                                                                                \
        (pstRect)->u32Height = MI_RGN_MAX((MI_S32)(pstRect)->u32Height, 0);                                              \
    } while (0)
#define MI_RGN_CONVERT_BUF_FORMAT(fmt, buffmt)          \
    do                                                  \
    {                                                   \
        switch (fmt)                                    \
        {                                               \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:        \
                buffmt = E_MI_RGN_BUF_FMT_ARGB1555;     \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:        \
                buffmt = E_MI_RGN_BUF_FMT_ARGB4444;     \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_I2:              \
                buffmt = E_MI_RGN_BUF_FMT_2BPP;         \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_I4:              \
                buffmt = E_MI_RGN_BUF_FMT_4BPP;         \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_I8:              \
                buffmt = E_MI_RGN_BUF_FMT_8BPP;         \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:          \
                buffmt = E_MI_RGN_BUF_FMT_RGB565;       \
                break;                                  \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:        \
                buffmt = E_MI_RGN_BUF_FMT_ARGB8888;     \
                break;                                  \
            default:                                    \
                buffmt = E_MI_RGN_BUF_FMT_MAX;          \
                break;                                  \
        }                                               \
    } while (0)
#define MI_RGN_DEV_CNT_DEC(pData)                                              \
    do                                                                         \
    {                                                                          \
        MI_RGN_HAL_DevCntData_t *pstCntData = (MI_RGN_HAL_DevCntData_t *)(pData); \
        if (pstCntData && pstCntData->u16CurCnt)                               \
        {                                                                      \
            pstCntData->u16CurCnt--;                                           \
        }                                                                      \
    } while (0)
#define MI_RGN_DEV_CNT_GET(pData)      ((pData) ? ((MI_RGN_HAL_DevCntData_t *)(pData))->u16CurCnt : 0)
#define MI_RGN_DEV_CNT_INC(pData)                                              \
    do                                                                         \
    {                                                                          \
        MI_RGN_HAL_DevCntData_t *pstCntData = (MI_RGN_HAL_DevCntData_t *)(pData); \
        if (pstCntData && pstCntData->u16CurCnt < pstCntData->u16MaxCnt)       \
        {                                                                      \
            pstCntData->u16CurCnt++;                                           \
        }                                                                      \
    } while (0)
#define MI_RGN_DEV_CNT_IS_FULL(pData)                                                     \
    ((pData) == NULL                                                                      \
     || ((MI_RGN_HAL_DevCntData_t *)(pData))->u16CurCnt == ((MI_RGN_HAL_DevCntData_t *)(pData))->u16MaxCnt)
#define MI_RGN_DEV_MAX_CNT_GET(pData)  ((pData) ? ((MI_RGN_HAL_DevCntData_t *)(pData))->u16MaxCnt : 0)
#define MI_RGN_DEV_POLY_CNT_GET(pData) ((pData) ? ((MI_RGN_HAL_DevCntData_t *)(pData))->u16PolyCnt : 0)
#define MI_RGN_HEAD_CHNPORT(head) \
    (&CAM_OS_CONTAINER_OF(head, MI_RGN_COMMON_HashMapHeadData_t, stChnPortHeadData)->stChnPort)
#define MI_RGN_INSERT_BY_LAYER(pstLd, pstListHead, member)                                                     \
    do                                                                                                       \
    {                                                                                                        \
        MI_RGN_COMBINE_ChnPortListData_t *__pos_add_order;                                                   \
        CAM_OS_LIST_FOR_EACH_ENTRY(__pos_add_order, pstListHead, member)                                     \
        {                                                                                                    \
            if (__pos_add_order->stAttachedChnPortPara.u32Layer > (pstLd)->stAttachedChnPortPara.u32Layer)   \
            {                                                                                                \
                break;                                                                                       \
            }                                                                                                \
        }                                                                                                    \
        CAM_OS_LIST_ADD_TAIL(&(pstLd)->member, &__pos_add_order->member);                                    \
    } while (0)
#define MI_RGN_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_RGN_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MI_RGN_SCALE_POS(pos, size) ((MI_S32)((pos) * (size)) / 8192)
#define MI_RGN_SCALE_RECT(pstDst, pstSrc, pstSize, u32HAlign, u32VAlign)                                                 \
    do                                                                                                                   \
    {                                                                                                                    \
        (pstDst)->s32X = MI_RGN_ALIGN_DOWN(MI_RGN_SCALE_POS((pstSrc)->s32X, (pstSize)->u32Width), u32HAlign);            \
        (pstDst)->s32Y = MI_RGN_ALIGN_DOWN(MI_RGN_SCALE_POS((pstSrc)->s32Y, (pstSize)->u32Height), u32VAlign);           \
        (pstDst)->u32Width =                                                                                             \
            MI_RGN_ALIGN_UP(MI_RGN_SCALE_POS((pstSrc)->s32X + (pstSrc)->u32Width, (pstSize)->u32Width), u32HAlign)       \
            - (pstDst)->s32X;                                                                                            \
        (pstDst)->u32Height =                                                                                            \
            MI_RGN_ALIGN_UP(MI_RGN_SCALE_POS((pstSrc)->s32Y + (pstSrc)->u32Height, (pstSize)->u32Height), u32VAlign)     \
            - (pstDst)->s32Y;                                                                                            \
    } while (0)
#define MI_RGN_STATE_CHECKOUT(line, state, from, to)                            \
    do                                                                          \
    {                                                                           \
        if (!((state) & ((from) | (to))))                                       \
        {                                                                       \
            DBG_ERR(line, "State checkout Fail %x -> %x\n", state, to);         \
            MI_SYS_PROC_BugOn(line);                                            \
        }                                                                       \
        (state) &= ~E_MI_RGN_STATE_MASK;                                        \
        (state) |= (to);                                                        \
    } while (0)
#define E_MI_RGN_STATE_HOLD (E_MI_RGN_STATE_MASK + 1)
#define MI_RGN_STATE_HOLD(line, state)                                \
    do                                                                \
    {                                                                 \
        if (!((state) & MI_RGN_STATE_HOLD_SOURCE))                    \
        {                                                             \
            DBG_ERR(line, "State hold mask Fail %x\n", state);        \
            MI_SYS_PROC_BugOn(line);                                  \
        }                                                             \
        (state) |= E_MI_RGN_STATE_HOLD;                               \
    } while (0)
#define MI_RGN_STATE_HOLD_SOURCE (E_MI_RGN_STATE_HW_MODE | E_MI_RGN_STATE_SW_MODE | E_MI_RGN_STATE_PENDING)
#define MI_RGN_STATE_TO_REBUILD(line, state) MI_RGN_STATE_CHECKOUT(line, state, MI_RGN_STATE_HOLD_SOURCE, E_MI_RGN_STATE_REBUILD)
#define MI_RGN_STATE_UNHOLD(line, state)                              \
    do                                                                \
    {                                                                 \
        if (!((state) & MI_RGN_STATE_HOLD_SOURCE))                    \
        {                                                             \
            DBG_ERR(line, "State hold unmask Fail %x\n", state);      \
            MI_SYS_PROC_BugOn(line);                                  \
        }                                                             \
        (state) &= E_MI_RGN_STATE_MASK;                               \
    } while (0)
#define MI_RGN_TIME_CNT_UPDATE(pstFifo, start_time, stEndTime)                                                        \
    do                                                                                                                 \
    {                                                                                                                  \
        MI_S64 s64Diff;                                                                                                \
        if ((pstFifo)->u8Rear == (pstFifo)->u8Front)                                                                   \
        {                                                                                                              \
            (pstFifo)->u8Front = (pstFifo)->u8Rear + 1;                                                                \
        }                                                                                                              \
        if ((pstFifo)->u8Front > 9)                                                                                    \
        {                                                                                                              \
            (pstFifo)->u8Front = 0;                                                                                    \
        }                                                                                                              \
        s64Diff = CamOsTimeDiff(&(start_time), &(stEndTime), CAM_OS_TIME_DIFF_US);                                    \
        (pstFifo)->s64CostMax = MI_RGN_MAX((pstFifo)->s64CostMax, s64Diff);                                            \
        (pstFifo)->s64CostMin = (pstFifo)->s64CostMin ? MI_RGN_MIN((pstFifo)->s64CostMin, s64Diff) : s64Diff;          \
        (pstFifo)->astTimeCnt[(pstFifo)->u8Rear].stStart = start_time;                                                \
        (pstFifo)->astTimeCnt[(pstFifo)->u8Rear].stEnd = stEndTime;                                                    \
        if ((pstFifo)->u8Rear != (pstFifo)->u8Last)                                                                    \
        {                                                                                                              \
            s64Diff = CamOsTimeDiff(&(pstFifo)->astTimeCnt[(pstFifo)->u8Last].stEnd,                                   \
                                    &(pstFifo)->astTimeCnt[(pstFifo)->u8Rear].stStart, CAM_OS_TIME_DIFF_MS);           \
            (pstFifo)->s64FpsMax = MI_RGN_MAX((pstFifo)->s64FpsMax, s64Diff);                                          \
            (pstFifo)->s64FpsMin = (pstFifo)->s64FpsMin ? MI_RGN_MIN((pstFifo)->s64FpsMin, s64Diff) : s64Diff;         \
        }                                                                                                              \
        (pstFifo)->u8Last = (pstFifo)->u8Rear;                                                                         \
        (pstFifo)->u8Rear++;                                                                                           \
        if ((pstFifo)->u8Rear > 9)                                                                                     \
        {                                                                                                              \
            (pstFifo)->u8Rear = 0;                                                                                     \
        }                                                                                                              \
        (pstFifo)->u32Cnt++;                                                                                           \
    } while (0)
#define RGN_DBG(mask, line, fmt, args...)                                                  \
    do                                                                                     \
    {                                                                                      \
        if (g_u32DebugLevel & (mask))                                                      \
        {                                                                                  \
            CamOsPrintf("[RGN_DBG] [%s, %d] > " fmt "\n", __FUNCTION__, line, ##args);     \
        }                                                                                  \
    } while (0)
#define RGN_DBG_CMDQ 0x80
#define RGN_DBG_GOP 0x4
#define RGN_DBG_IF 0x2
#define RGN_DBG_INFO 0x1
#define RGN_DBG_MFF 0x8
#define RGN_ERR(line, fmt, args...) CamOsPrintf("\x1b[1;31mRGN_ERR[%s, %d] > " fmt "\x1b[m\n", __FUNCTION__, line, ##args)
#define RGN_INFO(line, fmt, args...)                                                               \
    do                                                                                             \
    {                                                                                              \
        if (g_u32DebugLevel & RGN_DBG_IF)                                                          \
        {                                                                                          \
            CamOsPrintf("\x1b[1;32mRGN_INFO[%s, %d] > " fmt "\x1b[m\n", __FUNCTION__, line, ##args); \
        }                                                                                          \
    } while (0)

#endif
