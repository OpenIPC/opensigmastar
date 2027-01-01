#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_gfx_datatype.h"
#include "gfx_ioctl.h"
#include "mi_print.h"
#include "mi_gfx_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        mutex_lock(&mutex);                  \
        _env->pstMutex = &mutex;             \
    } while (0)

extern void mi_gfx_init_gfx_callback(void);
extern void mi_gfx_deinit_gfx_callback(void);

static DEFINE_MUTEX(mutex);

static MI_S32 MI_GFX_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_Open();
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_Close();
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_PendingDone(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U16 *arg = (MI_U16 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_PendingDone(*arg);
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_WaitAllDone(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_GFX_WaitAllDone_t *arg = (MI_GFX_WaitAllDone_t *)ptr;
    MI_BOOL bWaitAllDone = arg->bWaitAllDone;
    MI_U16 u16TargetFence = arg->u16TargetFence;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_WaitAllDone(bWaitAllDone, u16TargetFence, &mutex);
    return s32Ret;
}

MI_S32 MI_GFX_IOCTL_QuickFill(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_GFX_QuickFill_t *arg = (MI_GFX_QuickFill_t *)ptr;
    MI_GFX_Surface_t *pstDst = &arg->stDst;
    MI_GFX_Rect_t *pstDstRect = &arg->stDstRect;
    MI_U32 u32ColorVal = arg->u32ColorVal;
    MI_U16 *pu16Fence = &arg->u16Fence;
    MI_U16 u16Fence = 0;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_QuickFill(pstDst, pstDstRect, u32ColorVal, &u16Fence);
    if (s32Ret == MI_SUCCESS)
        *pu16Fence = u16Fence;
    return s32Ret;
}

MI_S32 MI_GFX_IOCTL_GetAlphaThresholdValue(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U8 *pu8ThresholdValue = (MI_U8 *)ptr;
    MI_U8 u8ThresholdValue = 1;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_GetAlphaThresholdValue(&u8ThresholdValue);
    if (s32Ret == MI_SUCCESS)
        *pu8ThresholdValue = u8ThresholdValue;
    return s32Ret;
}

MI_S32 MI_GFX_IOCTL_SetAlphaThresholdValue(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U8 *pu8ThresholdValue = (MI_U8 *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_SetAlphaThresholdValue(*pu8ThresholdValue);
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_BitBlit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_GFX_BitBlit_t *arg = (MI_GFX_BitBlit_t *)ptr;
    MI_GFX_Surface_t *pstSrc = &arg->stSrc;
    MI_GFX_Rect_t *pstSrcRect = &arg->stSrcRect;
    MI_GFX_Surface_t *pstDst = &arg->stDst;
    MI_GFX_Rect_t *pstDstRect = &arg->stDstRect;
    MI_GFX_Opt_t *pstOpt = &arg->stOpt;
    MI_U16 *pu16Fence = &arg->u16Fence;
    MI_U16 u16Fence = 0;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_BitBlit(pstSrc, pstSrcRect, pstDst, pstDstRect, pstOpt, FALSE, &u16Fence);
    if (s32Ret == MI_SUCCESS)
        *pu16Fence = u16Fence;
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_BitBlitMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_GFX_BitBlitMode_t *arg = (MI_GFX_BitBlitMode_t *)ptr;
    MI_GFX_Opt_t stOpt;
    MI_U16 u16Fence = 0;

    memcpy(&stOpt, &arg->stOpt, offsetof(MI_GFX_Opt_t, u32GlobalSrcConstColor));
    stOpt.u32GlobalSrcConstColor = arg->stOpt.u32GlobalSrcConstColor;
    stOpt.u32GlobalDstConstColor = arg->stOpt.u32GlobalDstConstColor;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_BitBlit(&arg->stSrc, &arg->stSrcRect, &arg->stDst, &arg->stDstRect, &stOpt,
                                 arg->stOpt.u32Nearest == 1, &u16Fence);
    if (s32Ret == MI_SUCCESS)
        arg->u16Fence = u16Fence;
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_DrawLine(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_GFX_DrawLine_t *arg = (MI_GFX_DrawLine_t *)ptr;
    MI_U16 u16Fence = 0;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_DrawLine(&arg->stDst, &arg->stLine, &u16Fence);
    if (s32Ret == MI_SUCCESS)
        arg->u16Fence = u16Fence;
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_SetPalette(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_GFX_SetPalette_t *arg = (MI_GFX_SetPalette_t *)ptr;

    AUTO_LOCK(env, mutex);
    return MI_GFX_IMPL_SetPalette(arg->eColorFmt, arg->stPalette.aunPalette, arg->stPalette.u16PalStart, arg->stPalette.u16PalEnd);
}

static MI_S32 MI_GFX_IOCTL_GetARGB1555AlphaValue(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U8 value = 1;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_GetARGB1555AlphaValue(&value);
    if (s32Ret == MI_SUCCESS)
        *(MI_U8 *)ptr = value;
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_SetARGB1555AlphaValue(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    return MI_GFX_IMPL_SetARGB1555AlphaValue(*(MI_U8 *)ptr);
}

static MI_S32 MI_GFX_IOCTL_GetScalingCoefficient(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_U16 value = 500;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_GFX_IMPL_GetScalingCoefficient(&value);
    if (s32Ret == MI_SUCCESS)
        *(MI_U16 *)ptr = value;
    return s32Ret;
}

static MI_S32 MI_GFX_IOCTL_SetScalingCoefficient(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mutex);
    return MI_GFX_IMPL_SetScalingCoefficient(*(MI_U16 *)ptr);
}

/*
 * The full command, or 0. SigmaStar's own mi_common does not hand it over: what
 * stands there then is not a command, and the numbers mean what they meant in 2020-03.
 */
static unsigned int MI_GFX_GetCmd(MI_DEVICE_Context_t *env, unsigned int nr)
{
    static const unsigned int known[] = {
        MI_GFX_GET_ALPHA_THRESHOLD_VALUE, MI_GFX_SET_ALPHA_THRESHOLD_VALUE, MI_GFX_BITBLIT,
        MI_GFX_DRAW_LINE, MI_GFX_GET_ALPHA_THRESHOLD_VALUE_2020, MI_GFX_SET_ALPHA_THRESHOLD_VALUE_2020,
        MI_GFX_BITBLIT_2020, MI_GFX_BITBLIT_2022, MI_GFX_SET_PALETTE,
        MI_GFX_GET_ARGB1555_ALPHA_VALUE, MI_GFX_SET_ARGB1555_ALPHA_VALUE,
        MI_GFX_GET_SCALING_COEFFICIENT, MI_GFX_SET_SCALING_COEFFICIENT,
    };
    unsigned int cmd = READ_ONCE(((MI_GFX_Context_t *)env)->u32Cmd);
    int i;

    for (i = 0; i < ARRAY_SIZE(known); i++)
        if (known[i] == cmd && _IOC_NR(cmd) == nr)
            return cmd;
    return 0;
}

static MI_S32 MI_GFX_IOCTL_5(MI_DEVICE_Context_t *env, void *ptr)
{
    if (MI_GFX_GetCmd(env, 5) == MI_GFX_DRAW_LINE)
        return MI_GFX_IOCTL_DrawLine(env, ptr);
    return MI_GFX_IOCTL_GetAlphaThresholdValue(env, ptr);
}

static MI_S32 MI_GFX_IOCTL_6(MI_DEVICE_Context_t *env, void *ptr)
{
    if (MI_GFX_GetCmd(env, 6) == MI_GFX_GET_ALPHA_THRESHOLD_VALUE_2020)
        return MI_GFX_IOCTL_GetAlphaThresholdValue(env, ptr);
    return MI_GFX_IOCTL_SetAlphaThresholdValue(env, ptr);
}

static MI_S32 MI_GFX_IOCTL_7(MI_DEVICE_Context_t *env, void *ptr)
{
    if (MI_GFX_GetCmd(env, 7) == MI_GFX_SET_ALPHA_THRESHOLD_VALUE_2020)
        return MI_GFX_IOCTL_SetAlphaThresholdValue(env, ptr);
    return MI_GFX_IOCTL_BitBlit(env, ptr);
}

static MI_S32 MI_GFX_IOCTL_8(MI_DEVICE_Context_t *env, void *ptr)
{
    switch (MI_GFX_GetCmd(env, 8))
    {
        case MI_GFX_BITBLIT_2020:
            return MI_GFX_IOCTL_BitBlit(env, ptr);
        case MI_GFX_BITBLIT_2022:
            return MI_GFX_IOCTL_BitBlitMode(env, ptr);
        default:
            return -EIO;
    }
}

/* 9 and up did not exist in 2020-03: without a known command the size of the argument is unknown */
#define MI_GFX_IOCTL_ONLY(nr, cmd, func)                              \
    static MI_S32 MI_GFX_IOCTL_##nr(MI_DEVICE_Context_t *env, void *ptr) \
    {                                                                 \
        return MI_GFX_GetCmd(env, nr) == (cmd) ? func(env, ptr) : -EIO; \
    }

MI_GFX_IOCTL_ONLY(9, MI_GFX_SET_PALETTE, MI_GFX_IOCTL_SetPalette)
MI_GFX_IOCTL_ONLY(10, MI_GFX_GET_ARGB1555_ALPHA_VALUE, MI_GFX_IOCTL_GetARGB1555AlphaValue)
MI_GFX_IOCTL_ONLY(11, MI_GFX_SET_ARGB1555_ALPHA_VALUE, MI_GFX_IOCTL_SetARGB1555AlphaValue)
MI_GFX_IOCTL_ONLY(12, MI_GFX_GET_SCALING_COEFFICIENT, MI_GFX_IOCTL_GetScalingCoefficient)
MI_GFX_IOCTL_ONLY(13, MI_GFX_SET_SCALING_COEFFICIENT, MI_GFX_IOCTL_SetScalingCoefficient)

static MI_DEVICE_WrapperFunction_t ioctl_table[E_MI_GFX_CMD_MAX] = {
    [E_MI_GFX_CMD_OPEN_DEVICE] = MI_GFX_IOCTL_Open,
    [E_MI_GFX_CMD_CLOSE_DEVICE] = MI_GFX_IOCTL_Close,
    [E_MI_GFX_CMD_PENDING_DONE] = MI_GFX_IOCTL_PendingDone,
    [E_MI_GFX_CMD_WAIT_ALL_DONE] = MI_GFX_IOCTL_WaitAllDone,
    [E_MI_GFX_CMD_QUICK_FILL] = MI_GFX_IOCTL_QuickFill,
    [E_MI_GFX_CMD_GET_ALPHA_THRESHOLD_VALUE] = MI_GFX_IOCTL_5,
    [E_MI_GFX_CMD_SET_ALPHA_THRESHOLD_VALUE] = MI_GFX_IOCTL_6,
    [E_MI_GFX_CMD_BITBLIT] = MI_GFX_IOCTL_7,
    [E_MI_GFX_CMD_BITBLIT_2020] = MI_GFX_IOCTL_8,
    [E_MI_GFX_CMD_SET_PALETTE] = MI_GFX_IOCTL_9,
    [E_MI_GFX_CMD_GET_ARGB1555_ALPHA_VALUE] = MI_GFX_IOCTL_10,
    [E_MI_GFX_CMD_SET_ARGB1555_ALPHA_VALUE] = MI_GFX_IOCTL_11,
    [E_MI_GFX_CMD_GET_SCALING_COEFFICIENT] = MI_GFX_IOCTL_12,
    [E_MI_GFX_CMD_SET_SCALING_COEFFICIENT] = MI_GFX_IOCTL_13,
};

#define MI_GFX_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static inline void mi_gfx_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    mi_gfx_init_gfx_callback();
    MI_GFX_IMPL_Open();
}

static void mi_gfx_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_gfx_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "gfx",
    .minor = 0,
    .ioctl_table = ioctl_table,
    .table_size = MI_GFX_IOCTL_NUM,
    .connected = mi_gfx_process_init,
    .disconnected = mi_gfx_process_exit,
};

static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;
static char debug_file[256];
static char debug_func[256];
module_param(debug_level, uint, 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);

static struct proc_dir_entry *debug_level_file;
static struct proc_dir_entry *debug_file_file;
static struct proc_dir_entry *debug_func_file;
static struct proc_dir_entry *module_version_file;

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < MI_GFX_IOCTL_NUM)
        return ioctl_table[nr];
    return NULL;
}

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)
{
    const char *p;

    if (!debug_file[0])
        return FALSE;
    p = strrchr(str, '/');
    if (p)
        str = p + 1;
    return strstr(debug_file, str) ? TRUE : FALSE;
}

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)
{
    if (!debug_func[0])
        return FALSE;
    return strstr(debug_func, str) ? TRUE : FALSE;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_gfx", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module version: project_commit.63bd14f sdk_commit.e39ce17 build_time.20200312151953");
    mi_gfx_insmod("gfx");
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit EXTRA_MODULE_NAME__module_exit(void)
{
    mi_gfx_deinit_gfx_callback();
    MI_GFX_IMPL_DeInit();
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(EXTRA_MODULE_NAME__module_init);
module_exit(EXTRA_MODULE_NAME__module_exit);
