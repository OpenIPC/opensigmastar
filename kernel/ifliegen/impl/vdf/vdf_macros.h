#ifndef _VDF_MACROS_H_
#define _VDF_MACROS_H_

#include "mi_common_datatype.h"
#include "mi_print.h"

MI_BOOL IS_PRINT_MATCH_vdf(unsigned int level, const char *file, const char *func);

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
#define DBG_INFO(line, fmt, args...)     MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_KMSG(line, fmt, args...)     MI_PRINT(4, 4, "", "\x1b[0;37m", line, fmt, ##args)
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
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd)                                                      \
    {                                                                                                                         \
        if ((cmd & 0xff) < (int)(sizeof(table) / sizeof(table[0])))                                                                  \
            return table[cmd & 0xff].ioctl_func;                                                                              \
        return NULL;                                                                                                          \
    }                                                                                                                         \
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
        if (mod##_debug_func[0])                                                                                              \
        {                                                                                                                     \
            if (!func)                                                                                                        \
                return FALSE;                                                                                                 \
            return CamOsStrstr(mod##_debug_func, func) != NULL;                                                               \
        }                                                                                                                     \
        return TRUE;                                                                                                          \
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
#define MI_PRINT_MATCH IS_PRINT_MATCH_vdf
#endif
#define MI_ERR_VDF_NOMEM           MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOMEM)
#define MI_ERR_VDF_CHN_NOT_STARTED MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NOT_STARTED)
#define MI_ERR_VDF_CHN_NOT_STOPED  MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NOT_STOPED)
#define MI_ERR_VDF_CHN_NO_CONTENT  MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_CHN_NO_CONTENT)
#define MI_ERR_VDF_BUSY            MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUSY)
#define MI_ERR_VDF_FAILED          MI_DEF_ERR(E_MI_MODULE_ID_VDF, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_PROC_Print(level, logv, prefix, color, fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_PROC_FuncName(), line, ##args)

#endif
