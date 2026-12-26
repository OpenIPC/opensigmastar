#ifndef _VENC_MACROS_H_
#define _VENC_MACROS_H_

#include "mi_common_internal.h"
#include "mi_common_datatype.h"
#include "mi_print.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)
#define DBG_ERR(line, fmt, args...)      MI_PRINT(1, 1, "", "\x1b[1;31m", line, fmt, ##args)
#define DBG_INFO(line, fmt, args...)     MI_PRINT(5, 5, "", "\x1b[1;32m", line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)      MI_PRINT(2, 2, "", "\x1b[1;33m", line, fmt, ##args)
#define DRV_VENC_RAMLOG_USER_MAX 1
#define JPE_IOS_READ(base, reg)                                                \
    ({                                                                         \
        u16 val = *(volatile u16 *)((unsigned long)(base) + ((reg) << 2));     \
        val;                                                                   \
    })
#define JPE_IOS_WRITE(base, reg, value) (*(volatile u16 *)((unsigned long)(base) + ((reg) << 2)) = (value))
#define JPE_MEM_ALLOC(ptr, size, line)                                       \
    do                                                                       \
    {                                                                        \
        (ptr) = CamOsMemAlloc(size);                                         \
        if ((ptr) != NULL)                                                   \
        {                                                                    \
            g_s32VenMemAllcReleaseCnt++;                                     \
            CamOsMemset((ptr), 0, (size));                                   \
        }                                                                    \
        else                                                                 \
        {                                                                    \
            CamOsPrintf("[%s:%u] MemAlloc ERR\n", __FUNCTION__, (line));     \
        }                                                                    \
    } while (0)
#define JPE_PARAMS_FRAME_CFG     (1 << 3)
#define JPE_PARAMS_RC            (1 << 2)
#define JPE_PARAMS_RESOLUTION    (1 << 1)
#define JPE_PARAMS_RST_INTERVAL  (1 << 4)
#define JPE_PARAMS_USER_DATA     (1 << 7)
#define JPE_PARAMS_ROI           (1 << 9)
#define JPE_PARAMS_IFBC          (1 << 10)
#define MI_DEBUG_NAME_LEN 256
#define MI_MODULE_IOCTL_DEFINE(mod, modid, lock, table, fconn, fdisc, insmod, rmmod, fres, fsus, frese, fsusl)               \
    MI_DEVICE_Object_t mod##__midevice = {                                                                                   \
        .name          = #mod,                                                                                               \
        .module_id     = modid,                                                                                              \
        .ioctl_table   = table,                                                                                              \
        .table_size    = sizeof(table) / sizeof(table[0]),                                                                   \
        .connected     = fconn,                                                                                              \
        .disconnected  = fdisc,                                                                                              \
        .resume        = fres,                                                                                               \
        .suspend       = fsus,                                                                                               \
        .resume_early  = frese,                                                                                              \
        .suspend_late  = fsusl,                                                                                              \
        .pstRwsem      = &lock,                                                                                              \
    };                                                                                                                       \
    MI_DBG_LEVEL_e              mod##_debug_level = 2;                                                                       \
    char                        mod##_debug_file[MI_DEBUG_NAME_LEN];                                                         \
    char                        mod##_debug_func[MI_DEBUG_NAME_LEN];                                                         \
    static void (*mod##__Insmod)(const char *name) = insmod;                                                                 \
    static void (*mod##__Rmmod)(const char *name)  = rmmod;                                                                  \
    int                         mod##__module_init(void);                                                                    \
    void                        mod##__module_exit(void);                                                                    \
    CamProcEntry_t *            MI_DEVICE_GetSelfDir_##mod(void);                                                            \
    MI_DEVICE_Object_t *        MI_DEVICE_Instance_##mod(void);                                                              \
    MI_BOOL                     IS_PRINT_MATCH_##mod(int level, const char *file, const char *func);                         \
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd);                                                    \
    void mod##__module_exit(void)                                                                                            \
    {                                                                                                                        \
        MI_DEVICE_Unregister(&mod##__midevice);                                                                              \
        if (mod##__Rmmod)                                                                                                    \
            mod##__Rmmod(#mod);                                                                                              \
        CamProcRemoveEntry("debug_hal", mod##__midevice.dir);                                                                \
        CamProcRemoveEntry("debug_level", mod##__midevice.dir);                                                              \
        CamProcRemoveEntry("debug_file", mod##__midevice.dir);                                                               \
        CamProcRemoveEntry("debug_func", mod##__midevice.dir);                                                               \
        CamProcRemoveEntry("module_version_file", mod##__midevice.dir);                                                      \
        CamProcRemoveEntry("mi_" #mod, MI_DEVICE_GetProcModuleDir());                                                        \
        CamOsRwsemDeinit(&lock);                                                                                             \
    }                                                                                                                        \
    int mod##__module_init(void)                                                                                             \
    {                                                                                                                        \
        CamProcEntry_t *pEntry;                                                                                              \
        CAM_OS_INIT_LIST_HEAD(&mod##__midevice.list);                                                                        \
        CamOsRwsemInit(&lock);                                                                                               \
        mod##__midevice.dir = CamProcMkdir("mi_" #mod, MI_DEVICE_GetProcModuleDir());                                        \
        CamProcCreate("debug_level", mod##__midevice.dir, MI_DEVICE_NumberShow, MI_DEVICE_NumberWrite, &mod##_debug_level);  \
        CamProcCreate("debug_file", mod##__midevice.dir, MI_DEVICE_DebugShow, MI_DEVICE_DebugWrite, mod##_debug_file);       \
        CamProcCreate("debug_func", mod##__midevice.dir, MI_DEVICE_DebugShow, MI_DEVICE_DebugWrite, mod##_debug_func);       \
        CamProcCreate("module_version_file", mod##__midevice.dir, MI_DEVICE_VersionShow, NULL, MI_MODULE_VERSION_STRING);    \
        pEntry = CamProcMkdir("debug_hal", mod##__midevice.dir);                                                             \
        MI_DEVICE_SetProcHalDir_Tag(modid, pEntry);                                                                          \
        AddUTIoctlTable();                                                                                                   \
        if (mod##__Insmod)                                                                                                   \
            mod##__Insmod(#mod);                                                                                             \
        return MI_DEVICE_Register(&mod##__midevice);                                                                         \
    }                                                                                                                        \
    __attribute__((weak)) void AddUTIoctlTable(void)                                                                         \
    {                                                                                                                        \
    }                                                                                                                        \
    CamProcEntry_t *MI_DEVICE_GetSelfDir_##mod(void)                                                                         \
    {                                                                                                                        \
        return mod##__midevice.dir;                                                                                          \
    }                                                                                                                        \
    MI_DEVICE_Object_t *MI_DEVICE_Instance_##mod(void)                                                                       \
    {                                                                                                                        \
        return &mod##__midevice;                                                                                             \
    }                                                                                                                        \
    MI_BOOL IS_PRINT_MATCH_##mod(int level, const char *file, const char *func)                                              \
    {                                                                                                                        \
        if ((MI_U32)level > mod##_debug_level)                                                                               \
            return FALSE;                                                                                                    \
        if (mod##_debug_file[0])                                                                                             \
        {                                                                                                                    \
            char *p;                                                                                                         \
            if (!file)                                                                                                       \
                return FALSE;                                                                                                \
            p = CamOsStrrchr(file, '/');                                                                                     \
            if (p)                                                                                                           \
                file = p + 1;                                                                                                \
            if (!CamOsStrstr(mod##_debug_file, file))                                                                        \
                return FALSE;                                                                                                \
        }                                                                                                                    \
        if (!mod##_debug_func[0])                                                                                            \
            return TRUE;                                                                                                     \
        if (!func)                                                                                                           \
            return FALSE;                                                                                                    \
        return CamOsStrstr(mod##_debug_func, func) != NULL;                                                                  \
    }                                                                                                                        \
    MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_##mod(int cmd)                                                     \
    {                                                                                                                        \
        int nr = cmd & 0xff;                                                                                                      \
        if (nr < (int)(sizeof(table) / sizeof(table[0])))                                                                           \
            return table[nr].ioctl_func;                                                                                     \
        return NULL;                                                                                                         \
    }
#define MI_MODULE_VERSION_STRING "OpenIPC ifliegen"
#define MI_PRINT(level, logv, prefix, color, line, fmt, args...) \
    MI_SYS_PROC_Print(level, logv, prefix, color, fmt, MI_PRINT_MATCH, __FILE__, MI_SYS_PROC_FuncName(), line, ##args)
#define MI_VENC_INFO(line, fmt, args...) MI_PRINT(5, 5, KERN_DEBUG, "", line, fmt, ##args)
#define MI_VENC_KMSG(line, fmt, args...) MI_PRINT(4, 4, KERN_DEBUG, "", line, fmt, ##args)
#define MI_VENC_KMSG_WRN(line, fmt, args...) MI_PRINT(2, 2, KERN_DEBUG, "", line, fmt, ##args)
#define MI_VENC_PARAM_STREAM           (1 << 0)
#define MI_VENC_PARAM_RESOLUTION       (1 << 1)
#define MI_VENC_PARAM_H264_PROFILE     (1 << 2)
#define MI_VENC_PARAM_RESTART_INTERVAL (1 << 3)
#define MI_VENC_PARAM_REF_PARAM        (1 << 4)
#define MI_VENC_PARAM_CROP             (1 << 5)
#define MI_VENC_PARAM_VUI              (1 << 6)
#define MI_VENC_PARAM_DBLK             (1 << 7)
#define MI_VENC_PARAM_RC_ATTR          (1 << 8)
#define MI_VENC_PARAM_RC_PARAM         (1 << 9)
#define MI_VENC_PARAM_JPEG_PARAM       (1 << 10)
#define MI_VENC_PARAM_INTRA_REFRESH    (1 << 11)
#define MI_VENC_PARAM_H264_TRANS       (1 << 12)
#define MI_VENC_PARAM_H265_TRANS       (1 << 13)
#define MI_VENC_PARAM_SPLIT            (1 << 14)
#define MI_VENC_PARAM_DEFLICKER        (1 << 15)
#define MI_VENC_PARAM_USER_DATA        (1 << 16)
#define MI_VENC_PARAM_INPUT_COMPRESS   (1 << 17)
#define MI_VENC_PARAM_IFBC             (1 << 18)
#define MI_VENC_PARAM_ROI              (1 << 19)
#define MI_VENC_PARAM_COMP_RATIO       (1 << 20)
#define VEN_MEM_ALLOC(ptr, size, line)                                       \
    do                                                                       \
    {                                                                        \
        (ptr) = CamOsMemCalloc(1, (size));                                   \
        if ((ptr) != NULL)                                                   \
        {                                                                    \
            g_s32VenMemAllcReleaseCnt++;                                     \
            CamOsMemset((ptr), 0, (size));                                   \
        }                                                                    \
        else                                                                 \
        {                                                                    \
            CamOsPrintf("[%s:%u] MemAlloc ERR\n", __FUNCTION__, (line));     \
        }                                                                    \
    } while (0)
#define VEN_MEM_FREE(ptr, line)                                              \
    do                                                                       \
    {                                                                        \
        if ((ptr) != NULL)                                                   \
        {                                                                    \
            CamOsMemRelease(ptr);                                            \
            (ptr) = NULL;                                                    \
            g_s32VenMemAllcReleaseCnt--;                                     \
        }                                                                    \
        else                                                                 \
        {                                                                    \
            CamOsPrintf("[%s:%u] MemFree ERR\n", __FUNCTION__, (line));      \
        }                                                                    \
    } while (0)

void MI_COMMON_MODPARAM_GETVALUE(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, void *pval);
void MI_COMMON_MODPARAM_GETSTRING(const char *pModuleId, const char *pname, MI_U16 u16Size, void *pval);

#define VENC_MEM_FLUSH(pstDev, pAddr, u32Len)                          \
    do                                                                 \
    {                                                                  \
        if ((pstDev)->stVencMmaCb.Flush != NULL)                       \
        {                                                              \
            (pstDev)->stVencMmaCb.Flush(pAddr, u32Len);                \
        }                                                              \
        else                                                           \
        {                                                              \
            CamOsMemFlush(pAddr, u32Len);                              \
        }                                                              \
    } while (0)

extern unsigned int g_u32VenLogLevel;

#define VENC_REG_ADDR(bank, reg) (0xfd000000 + ((bank) << 9) + ((reg) << 2))
#define VENC_REG_READ(bank, reg)                                    \
    ({                                                              \
        u32 u32Vaule = *(volatile u32 *)VENC_REG_ADDR(bank, reg);   \
        u32Vaule;                                                   \
    })
#define VENC_REG_WRITE(bank, reg, value)   (*(volatile u32 *)VENC_REG_ADDR(bank, reg) = (value))
#define VENC_REG_WRITE16(bank, reg, value) (*(volatile u16 *)VENC_REG_ADDR(bank, reg) = (value))

extern unsigned char g_u8VenParaCfgPath[128];

#define MI_VENC_CORE_IsJpegDevice(eDevId) ((eDevId) == E_MI_VENC_DEV_ID_JPEG)
#define mi_venc_impl_IsH26xDevice(eDevId) ((eDevId) == E_MI_VENC_DEV_ID_H26X)

static __attribute__((unused)) MI_S64 _mi_sys_GetBootTimeInNs(void)
{
    CamOsTimespec_t ts;
    MI_U64          u64CurrentBootNs;

    CamOsGetMonotonicTime(&ts);
    u64CurrentBootNs = (MI_S64)ts.nSec * 1000000000 + ts.nNanoSec;
    return u64CurrentBootNs;
}

#define MI_VENC_BOOT_TIME_MS() (_mi_sys_GetBootTimeInNs() / 1000000)

#define MI_VENC_DEV_LOCK(pstDevRes)                      \
    do                                                   \
    {                                                    \
        if (pstDevRes)                                   \
        {                                                \
            CamOsMutexLock(&(pstDevRes)->stMutexLock);   \
        }                                                \
    } while (0)

#define MI_VENC_DEV_UNLOCK(pstDevRes)                    \
    do                                                   \
    {                                                    \
        if (pstDevRes)                                   \
        {                                                \
            CamOsMutexUnlock(&(pstDevRes)->stMutexLock); \
        }                                                \
    } while (0)

#endif
