#ifndef _SCL_MACROS_H_
#define _SCL_MACROS_H_

#include "mi_common_datatype.h"
#include "mi_print.h"

MI_BOOL IS_PRINT_MATCH_scl(unsigned int level, const char *file, const char *func);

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
#define DBG_EXIT_OK(line, fmt, args...)  MI_PRINT(3, 9, "", "\x1b[1;36m", line, fmt, ##args)
#define DBG_INFO(line, fmt, args...)     MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_KMSG(line, fmt, args...)     MI_PRINT(4, 4, "", "\x1b[0;37m", line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)      MI_PRINT(2, 2, "", "\x1b[1;33m", line, fmt, ##args)
#define HAL_SCL_DBG(line, lv, fmt, args...)                                                                     \
    do                                                                                                          \
    {                                                                                                           \
        if (gp_stSclModDbgParams->pstModuleDbgAttr->u32DbgMsgLv & (lv))                                         \
        {                                                                                                       \
            MI_SYS_PROC_Print(4, 0, "\001" "c" "\001" "7", NULL, "[%s %d]" fmt, IS_PRINT_MATCH_scl, "", "", "", \
                              __FUNCTION__, line, ##args);                                                      \
        }                                                                                                       \
    } while (0)
#define HAL_SCL_DBG_LV_CFG  0x2
#define HAL_SCL_DBG_LV_IRQ  0x8
#define HAL_SCL_UTILITY_RIU(u32Reg) (*(volatile MI_U16 *)(HAL_SCL_UTILITY_RIU_BASE + ((u32Reg) << 1)))
#define HAL_SCL_UTILITY_RIU_BASE     0xFD000000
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
#ifndef MI_PRINT_MATCH
#define MI_PRINT_MATCH IS_PRINT_MATCH_scl
#endif
#define MI_MODULE_VERSION_STRING "OpenIPC ifliegen"
#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_PROC_Print(level, logv, prefix, color, fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_PROC_FuncName(), line, ##args)


#define MI_SCL_DEV_MAX_NUM         3
#define MI_SCL_USER_CHN_NUM        (gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum)
#define MI_SCL_EXTERN_CHN_NUM      2
#define MI_SCL_CHN_MAX_NUM         (MI_SCL_USER_CHN_NUM + MI_SCL_EXTERN_CHN_NUM)
#define MI_SCL_EXTERN_CHN_DEV_ID   1
#define MI_SCL_INPUT_PORT_MAX_NUM  1
#define MI_SCL_OUTPUT_PORT_MAX_NUM 3
#define MI_SCL_HWSCL_MAX_NUM       3
#define MI_SCL_ISR_SRC_MAX_NUM     11
#define MI_SCL_DROP_FENCE_MAX_NUM  8
#define MI_SCL_INVALID_SCL_ID      0xffffffff
#define MI_SCL_VENC_JPE_DEV_ID     8
#define MI_SCL_STOP_RETRY_NUM      50
#define MI_SCL_ADDR_ALIGN          16
#define MI_SCL_FAKE_ADDR           0x46414b45ULL
#define MI_SCL_SUPPORT_SRC_MASK    ((1 << E_MI_SCL_SRC_FROM_ISP_REALTIME) | (1 << E_MI_SCL_SRC_FROM_RDMA0) | (1 << E_MI_SCL_SRC_FROM_YUV_REALTIME))

#define MI_SCL_DEV_DBG_FLOW 0x2
#define MI_SCL_DEV_DBG_ISR  0x4
#define MI_SCL_DEV_DBG_RING 0x8

#define MI_SCL_MULTI_RING_ENTRY_NUM 4
#define MI_SCL_FILTER_TABLE_NUM      1
#define MI_SCL_FILTER_TABLE_MAX_NUM  18

#define MI_SCL_CHN_DBG_BUFFER    0x1
#define MI_SCL_CHN_DBG_LOOP      0x2
#define MI_SCL_CHN_DBG_PTS       0x4
#define MI_SCL_CHN_DBG_FENCE     0x8
#define MI_SCL_CHN_DBG_FUNC_TIME 0x10
#define MI_SCL_CHN_DBG_SIDEBAND  0x20
#define MI_SCL_VIRTUAL_DEV_ID 255
#define MI_SCL_CHN_DBG_BLOCKBASE  0x40
#define MI_SCL_CHN_DBG_TASK_TIME 0x80
#define MI_SCL_CHN_DBG_HISTOGRAM 0x100

#define MI_SCL_DBG(line, u32Dbglev, mask, fmt, args...)                                                           \
    do                                                                                                            \
    {                                                                                                             \
        if ((u32Dbglev) & (mask))                                                                                 \
        {                                                                                                         \
            MI_SYS_PROC_Print(4, 0, "\001" "c" "\001" "7", NULL, "[%s %d]" fmt, IS_PRINT_MATCH_scl, "", "", "",   \
                              __FUNCTION__, line, ##args);                                                        \
        }                                                                                                         \
    } while (0)

#define ALIGN_UP_DIV(x, a)   (((x) + (a)-1) / (a) * (a))
#define ALIGN_DOWN_DIV(x, a) ((x) / (a) * (a))

#define MI_SCL_GET_HAL_INMODE(enInputMode, enInputDevNum)                                                                            \
    ((enInputMode) == E_MHAL_SCL_INPUT_MODE_ISP                                                                                      \
         ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0 ? E_HAL_SCL_COMMON_INMODE_ISP : E_HAL_SCL_COMMON_INMODE_MAX)                 \
         : (enInputMode) == E_MHAL_SCL_INPUT_MODE_VIF                                                                                \
               ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0 ? E_HAL_SCL_COMMON_INMODE_VIF : E_HAL_SCL_COMMON_INMODE_MAX)           \
               : (enInputMode) == E_MHAL_SCL_INPUT_MODE_RDMA                                                                         \
                     ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0                                                                 \
                            ? E_HAL_SCL_COMMON_INMODE_RDMA                                                                           \
                            : (enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_1 ? E_HAL_SCL_COMMON_INMODE_RDMA1 : E_HAL_SCL_COMMON_INMODE_MAX) \
                     : (enInputMode) == E_MHAL_SCL_INPUT_MODE_ROT                                                                    \
                           ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0 ? E_HAL_SCL_COMMON_INMODE_ROT : E_HAL_SCL_COMMON_INMODE_MAX) \
                           : (enInputMode) == E_MHAL_SCL_INPUT_MODE_VDEC                                                             \
                                 ? ((enInputDevNum) == E_MHAL_SCL_INPUT_DEVICE_0 ? E_HAL_SCL_COMMON_INMODE_VDEC : E_HAL_SCL_COMMON_INMODE_MAX) \
                                 : E_HAL_SCL_COMMON_INMODE_MAX)

#define MI_SCL_DEV_CREATED(DevId)      ((DevId) < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[DevId].bCreate == TRUE)
#define MI_SCL_MAIN_DEV_CREATED(DevId) (MI_SCL_DEV_CREATED(DevId) && g_stSclModRes.stDevRes[DevId].mainDevId == (DevId))
#define MI_SCL_CHN_CREATED(DevId, ChnId)                                                          \
    ((ChnId) < MI_SCL_CHN_MAX_NUM && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL       \
     && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)

#endif
