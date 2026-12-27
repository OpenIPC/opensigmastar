#ifndef _ISP_MACROS_H_
#define _ISP_MACROS_H_

#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_util_hash.h"
#include "cam_os_condition.h"
#include "cam_proc_wrapper.h"
#include "cam_device_wrapper.h"
#include "drv_clock.h"
#include "drv_miu.h"
#include "tsensor.h"
#include <linux/kmod.h>
#include "isp_init.h"
#include "isp_poll.h"
#include "cam_device_wrapper.h"
#include "cam_fs_wrapper.h"
#include <linux/string.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_process.h"
#include "mi_common_modparam.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_isp_datatype.h"
#include "mi_isp_internal.h"
#include "mi_isp_iq.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_sensor_internal.h"
#include "mi_vif_internal.h"
#include "mi_isp_impl.h"
#include "mi_isp_impl_datatype.h"
#include "hal_isp_interface.h"
#include "hal_isp_isr.h"
#include "hal_isp_mload.h"
#include "hal_isp_reg_rw.h"
#include "drv_isp_interface.h"
#include "drv_isp_flow.h"
#include "drv_isp_iq.h"
#include "drv_isp_shadow.h"
#include "drv_isp_log.h"
#include "drv_isp_rely.h"
#include "drv_isp_clk.h"
#include "isp_sys_interface.h"
#include "isp_3a_if.h"
#include "iq_utility.h"
#include "drv_ms_rwcfg.h"
#include "iq_api.h"
#include "iq_apiset.h"
#include "iq_regset.h"
#include "iq_shadow.h"
#include "iq_struct.h"
#include "iq_reg_map.h"
#include "calibration_api.h"
#include "dbg_buf.h"
#include "dbg_id.h"

#define MI_ERR_ISP_INVALID_CHNID  (0xA0078001)
#define MI_ERR_ISP_INVALID_PORTID (0xA0078002)
#define MI_ERR_ISP_ILLEGAL_PARAM  (0xA0078003)
#define MI_ERR_ISP_EXIST          (0xA0078004)
#define MI_ERR_ISP_UNEXIST        (0xA0078005)
#define MI_ERR_ISP_NULL_PTR       (0xA0078006)
#define MI_ERR_ISP_NOT_SUPPORT    (0xA0078008)
#define MI_ERR_ISP_NOT_PERM       (0xA0078009)
#define MI_ERR_ISP_NOMEM          (0xA007800C)
#define MI_ERR_ISP_NOBUF          (0xA007800D)
#define MI_ERR_ISP_BUF_EMPTY      (0xA007800E)
#define MI_ERR_ISP_NOTREADY       (0xA0078010)
#define MI_ERR_ISP_BUSY           (0xA0078012)

#define MI_ISP_IQ_ERR_NOT_SUPPORT                  (0xA0212201)
#define MI_ISP_IQ_ERR_NULL_POINTER                 (0xA0212202)
#define MI_ISP_IQ_ERR_EMPTY_VARIABLE               (0xA0212206)
#define MI_ISP_IQ_ERR_API_STRUCTURE_SIZE_NOT_MATCH (0xA0212208)
#define MI_ISP_IQ_ERR_API_NOT_FOUND                (0xA0212209)

#define ISP_ISR_RESULT_FRAME_START   (1 << 0)
#define ISP_ISR_RESULT_FRAME_DONE    (1 << 1)
#define ISP_ISR_RESULT_P0_FIFO_FULL  (1 << 22)
#define ISP_ISR_RESULT_P1_FIFO_FULL  (1 << 23)
#define ISP_ISR_RESULT_P2_FIFO_FULL  (1 << 24)
#define ISP_ISR_RESULT_P3_FIFO_FULL  (1 << 25)
#define ISP_ISR_RESULT_SKIP_FRAME    (1 << 27)
#define ISP_ISR_RESULT_WAIT_FRAME    (1 << 28)
#define ISP_ISR_RESULT_OVERFLOW      (1 << 29)
#define ISP_ISR_RESULT_BE_FRAME_DONE (1 << 30)

MI_BOOL IS_PRINT_MATCH_isp(unsigned int level, const char *file, const char *func);

#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_PROC_Print(level, logv, prefix, color, fmt, IS_PRINT_MATCH_isp, __FILE__, MI_SYS_PROC_FuncName(), line, ##args)
#define DBG_ERR(line, fmt, args...)     MI_PRINT(1, 1, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)     MI_PRINT(2, 2, "", "\x1b[1;33m", line, fmt, ##args)
#define DBG_KMSG(line, fmt, args...)    MI_PRINT(4, 4, "", "\x1b[0;37m", line, fmt, ##args)
#define DBG_INFO(line, fmt, args...)    MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_ENTER(line, fmt, args...)   MI_PRINT(3, 8, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_PRINT(3, 9, "", "\x1b[1;36m", line, fmt, ##args)

#define MI_DEBUG_NAME_LEN 256

#define MI_ISP_IQ_API_DATA_SIZE 0x14000

#define MI_ISP_PASS_PORT_VALID(pstBindPort, maxPort)                                                  \
    ((pstBindPort)->u8DevId < 1 && g_stIspModRes.stDevRes[(pstBindPort)->u8DevId].bCreate == 1        \
     && (pstBindPort)->u16ChnId < 4                                                                    \
     && g_stIspModRes.stDevRes[(pstBindPort)->u8DevId].pstChnRes[(pstBindPort)->u16ChnId] != NULL      \
     && g_stIspModRes.stDevRes[(pstBindPort)->u8DevId].pstChnRes[(pstBindPort)->u16ChnId]->bCreate == 1 \
     && (pstBindPort)->u8PortId < (maxPort))
#define MI_BUG_ON(line, exp)         \
    do                               \
    {                                \
        if (exp)                     \
        {                            \
            MI_SYS_PROC_BugOn(line); \
        }                            \
    } while (0)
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
    static void (*mod##__Insmod)(char *name) = insmod;                                                                  \
    static void (*mod##__Rmmod)(char *name)  = rmmod;                                                                   \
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

#define ISP_DBG_PRINT(line, fmt, args...) \
    MI_SYS_PROC_Print(4, 0, "\001c" "\0017", NULL, "[%s]:[%d]" fmt, IS_PRINT_MATCH_isp, "", "", "", __FUNCTION__, line, ##args)

#define ISP_PROC_PRINT(fmt, args...) \
    MI_SYS_PROC_Print(4, 0, "\001c" "\0017", NULL, fmt, IS_PRINT_MATCH_isp, "", "", "", ##args)

extern int g_ispLogLevel;

#define ISP_ERR(line, fmt, args...) \
    do \
    { \
        if (g_ispLogLevel > 0) \
            CamOsPrintf("[ISP ERR] %s [%d]: " fmt, __FUNCTION__, line, ##args); \
    } while (0)
#define ISP_WRN(line, fmt, args...) \
    do \
    { \
        if (g_ispLogLevel > 1) \
            CamOsPrintf("[ISP WRN] %s [%d]: " fmt, __FUNCTION__, line, ##args); \
    } while (0)
#define ISP_INF(line, fmt, args...) \
    do \
    { \
        if (g_ispLogLevel > 2) \
            CamOsPrintf("\0016[ISP INF] %s [%d]: " fmt, __FUNCTION__, line, ##args); \
    } while (0)

#include "isp_enums.h"
#include "iq_cfg_ofs.h"

#define IQ_MIN(a, b) ((a) < (b) ? (a) : (b))
#define IQ_MAX(a, b) ((a) > (b) ? (a) : (b))
#define IQ_ABS_DIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))
#define IQ_CLIP(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))

#endif
