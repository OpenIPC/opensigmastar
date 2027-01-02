#ifndef _MI_MODULE_H_
#define _MI_MODULE_H_

#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include "mi_device.h"
#include "mi_print.h"

#define AUTO_LOCK(env, mutex)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        mutex_lock(&mutex);              \
        _env->pstMutex = &mutex;         \
    } while (0)

#define MI_MODULE_VERSION "project_commit.63bd14f sdk_commit.e39ce17 build_time.20200312151935"

/* what a module gives back at its exit, when it is no MI device */
#ifndef MI_MODULE_EXIT_HOOK
#define MI_MODULE_EXIT_HOOK() do { } while (0)
#endif

/* the character device, the proc files and the debug parameters every MI module has */
#define MI_MODULE_DECLARE(mod, ioctls, count, insmod, process_init, process_exit)                                       \
static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice =                                                                  \
{                                                                                                                        \
    .name = #mod,                                                                                                        \
    .minor = MI_DEVICE_EVERY_CLIENT,                                                                                     \
    .ioctl_table = ioctls,                                                                                               \
    .table_size = count,                                                                                                 \
    .connected = process_init,                                                                                           \
    .disconnected = process_exit,                                                                                        \
};                                                                                                                       \
static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;                                                                          \
static char debug_file[256];                                                                                             \
static char debug_func[256];                                                                                             \
module_param(debug_level, uint, 0644);                                                                                   \
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);                                                   \
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);                                                   \
static struct proc_dir_entry *debug_level_file;                                                                          \
static struct proc_dir_entry *debug_file_file;                                                                           \
static struct proc_dir_entry *debug_func_file;                                                                           \
static struct proc_dir_entry *module_version_file;                                                                       \
MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)                                                           \
{                                                                                                                        \
    int nr = _IOC_NR(cmd);                                                                                               \
    if (nr < count)                                                                                                      \
        return ioctls[nr];                                                                                               \
    return NULL;                                                                                                         \
}                                                                                                                        \
MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)                                                                             \
{                                                                                                                        \
    return debug_level;                                                                                                  \
}                                                                                                                        \
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)                                                                      \
{                                                                                                                        \
    const char *p;                                                                                                       \
    if (!debug_file[0])                                                                                                  \
        return FALSE;                                                                                                    \
    p = strrchr(str, '/');                                                                                               \
    if (p)                                                                                                               \
        str = p + 1;                                                                                                     \
    return strstr(debug_file, str) ? TRUE : FALSE;                                                                       \
}                                                                                                                        \
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)                                                                      \
{                                                                                                                        \
    return debug_func[0] && strstr(debug_func, str);                                                                      \
}                                                                                                                        \
MI_DEVICE_Object_t *MI_DEVICE_Instance(void)                                                                             \
{                                                                                                                        \
    return &EXTRA_MODULE_NAME__midevice;                                                                                 \
}                                                                                                                        \
inline struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)                                                                 \
{                                                                                                                        \
    return EXTRA_MODULE_NAME__midevice.dir;                                                                              \
}                                                                                                                        \
static int __init EXTRA_MODULE_NAME__module_init(void)                                                                   \
{                                                                                                                        \
    int err;                                                                                                             \
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);                                                                   \
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_" #mod, MI_DEVICE_GetProcModuleDir());                              \
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);       \
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);       \
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);       \
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,          \
                                           "Sigmastar Module version: " MI_MODULE_VERSION);            \
    insmod(#mod);                                                                                                         \
    err = MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);                                                              \
    if (err == 0)                                                                                                        \
        return 0;                                                                                                        \
    /* the module goes, its files too */                                                                                 \
    MI_MODULE_EXIT_HOOK();                                                                                               \
    proc_remove(debug_level_file);                                                                                       \
    proc_remove(debug_file_file);                                                                                        \
    proc_remove(debug_func_file);                                                                                        \
    proc_remove(module_version_file);                                                                                    \
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);                                                                        \
    return err;                                                                                                          \
}                                                                                                                        \
static void __exit EXTRA_MODULE_NAME__module_exit(void)                                                                  \
{                                                                                                                        \
    MI_MODULE_EXIT_HOOK();                                                                                               \
    proc_remove(debug_level_file);                                                                                       \
    proc_remove(debug_file_file);                                                                                        \
    proc_remove(debug_func_file);                                                                                        \
    proc_remove(module_version_file);                                                                                    \
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);                                                                        \
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);                                                                  \
}                                                                                                                        \
module_init(EXTRA_MODULE_NAME__module_init);                                                                             \
module_exit(EXTRA_MODULE_NAME__module_exit)

#endif
