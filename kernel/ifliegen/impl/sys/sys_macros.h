#include "mi_common_datatype.h"
#include "mi_print.h"

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)
#define CMDQ_DBG(line, lvl, fmt, args...)  \
    do                                     \
    {                                      \
        if (DRV_CMDQ_LogGet() & (lvl))        \
        {                                  \
            DBG_DEBUG(line, fmt, ##args);  \
        }                                  \
    } while (0)
#define CMDQ_DBG_LVL_BUF 0x2
#define CMDQ_DBG_LVL_CMD 0x1
#define CMDQ_DBG_LVL_IRQ 0x4
#define DBG_DEBUG(line, fmt, args...)    MI_PRINT(6, 6, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_ENTER(line, fmt, args...)    MI_PRINT(3, 8, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_ERR(line, fmt, args...)      MI_PRINT(1, 1, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_PRINT(1, 10, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_EXIT_OK(line, fmt, args...)  MI_PRINT(3, 9, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_INFO(line, fmt, args...)     MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_KMSG(line, fmt, args...)     MI_PRINT(4, 4, "", "\x1b[0;37m", line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)      MI_PRINT(2, 2, "", "\x1b[1;33m", line, fmt, ##args)
#define DRVCMDQSTAT_HIST_MAX 10
#define DRVCMDQ_IP_MAX 8
#define HAL_CMDQ_GROUP_MAX    2
#define HAL_CMDQ_IP_MAX       8
#define HAL_CMDQ_IP_PER_GROUP 4
#define HAL_CMDQ_TRIG_BUS_MAX 16
#define HAL_CMDQ_TRIG_EVT_MAX 14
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
    static void (*const mod##__Insmod)(const char *name) = insmod;                                                          \
    static void (*const mod##__Rmmod)(const char *name)  = rmmod;                                                           \
    int                         mod##__module_init(void);                                                                     \
    void                        mod##__module_exit(void);                                                                     \
    CamProcEntry_t *            MI_DEVICE_GetSelfDir_##mod(void);                                                             \
    MI_DEVICE_Object_t *        MI_DEVICE_Instance_##mod(void);                                                               \
    MI_BOOL                     IS_PRINT_MATCH_##mod(int level, const char *file, const char *func);                          \
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd);                                                     \
    MI_BOOL IS_PRINT_MATCH_##mod(int level, const char *file, const char *func)                                               \
    {                                                                                                                         \
        if (level > mod##_debug_level)                                                                                        \
            return FALSE;                                                                                                     \
        if (mod##_debug_file[0])                                                                                              \
        {                                                                                                                     \
            if (!file)                                                                                                        \
                return FALSE;                                                                                                 \
            if (CamOsStrrchr(file, '/'))                                                                                      \
                file = CamOsStrrchr(file, '/') + 1;                                                                           \
            if (!CamOsStrstr(mod##_debug_file, file))                                                                         \
                return FALSE;                                                                                                 \
        }                                                                                                                     \
        if (!mod##_debug_func[0])                                                                                             \
            return TRUE;                                                                                                      \
        return func && CamOsStrstr(mod##_debug_func, func) != NULL;                                                           \
    }                                                                                                                         \
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd)                                                      \
    {                                                                                                                         \
        MI_U8 nr = cmd;                                                                                                       \
        if (nr < sizeof(table) / sizeof(table[0]))                                                                            \
            return table[nr].ioctl_func;                                                                                      \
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
        CamProcCreate("debug_level", mod##__midevice.dir, MI_DEVICE_NumberShow, MI_DEVICE_NumberWrite, &mod##_debug_level);                     \
        CamProcCreate("debug_file", mod##__midevice.dir, MI_DEVICE_DebugShow, MI_DEVICE_DebugWrite, mod##_debug_file);                          \
        CamProcCreate("debug_func", mod##__midevice.dir, MI_DEVICE_DebugShow, MI_DEVICE_DebugWrite, mod##_debug_func);                          \
        CamProcCreate("module_version_file", mod##__midevice.dir, MI_DEVICE_VersionShow, NULL, MI_MODULE_VERSION_STRING);              \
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
#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_PROC_Print(level, logv, prefix, color, fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_PROC_FuncName(), line, ##args)
#define MI_PRINT_MATCH             IS_PRINT_MATCH_sys
#define MI_SYS_ASSERT(line, exp) MI_BUG_ON(line, !(exp))
#define MI_SYS_BUFINFO_MAGIC(x)      ((MI_U16)(x))
#define MI_SYS_BUFINFO_MODDEV(x)     ((MI_SYS_IMPL_ModDev_t *)(MI_U32)((x) >> 32))
#define MI_SYS_BUG(line)         MI_SYS_PROC_BugOn(line)
#define MI_SYS_BUG_ON(line, exp) MI_BUG_ON(line, exp)
#define MI_SYS_CHECK_MAGIC(line, ptr, num) MI_BUG_ON(line, (ptr)->s32Magic != (num))
#define REG32_W(reg, value)             \
    do                                  \
    {                                   \
        (reg)->H = ((value) >> 16);     \
        (reg)->L = ((value) & 0xFFFF);  \
    } while (0)
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43
#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e
#define __MI_SYS_BUF_REF_MAGIC_NUM__   0x42554652
#define __MI_SYS_CHNPASS_MAGIC_NUM__   0x4d434153
#define __MI_SYS_CHUNK_MAGIC_NUM__     0x48454150
#define __MI_SYS_CMDQ_MAGIC_NUM__      0x434d4451
#define __MI_SYS_DEVCHN_MAGIC_NUM__    0x4d43484e
#define __MI_SYS_DEVPASS_MAGIC_NUM__   0x4d504153
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e
#define __MI_SYS_MAGIC_NUM__           0x4d535953
#define __MI_SYS_OUTPORT_MAGIC_NUM__   0x4d4f5554
