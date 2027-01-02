#ifndef _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_MODULE_IOCTL_H_
#define _INTERFACE_INCLUDE_INTERNAL_KERNEL_MI_MODULE_IOCTL_H_

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"

#define MI_DEBUG_NAME_LEN 256

#ifndef MI_MODULE_VERSION_STRING
#define MI_MODULE_VERSION_STRING "OpenIPC iford"
#endif

void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);

void AddUTIoctlTable(void);

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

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
    static MI_MODULE_Insmod mod##__Insmod = insmod;                                                                           \
    static MI_MODULE_Rmmod  mod##__Rmmod  = rmmod;                                                                            \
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
            if (CamOsStrrchr(file, '/'))                                                                                      \
                file = CamOsStrrchr(file, '/') + 1;                                                                           \
            if (!CamOsStrstr(mod##_debug_file, file))                                                                         \
                return FALSE;                                                                                                 \
        }                                                                                                                     \
        if (!mod##_debug_func[0])                                                                                             \
            return TRUE;                                                                                                      \
        return CamOsStrstr(mod##_debug_func, func) != NULL;                                                                   \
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
        CamProcCreate("debug_level", mod##__midevice.dir, number_show, number_write, &mod##_debug_level);                     \
        CamProcCreate("debug_file", mod##__midevice.dir, debug_show, debug_write, mod##_debug_file);                          \
        CamProcCreate("debug_func", mod##__midevice.dir, debug_show, debug_write, mod##_debug_func);                          \
        CamProcCreate("module_version_file", mod##__midevice.dir, version_show, NULL, MI_MODULE_VERSION_STRING);              \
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

#endif
