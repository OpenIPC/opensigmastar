#ifndef _MI_LDC_IMPL_H_
#define _MI_LDC_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_internal.h"
#include "mi_ldc_impl_datatype.h"

#include "mi_sys_debug.h"

#define ALIGN_UP(val, alignment) (((val) + (alignment) - 1) / (alignment) * (alignment))

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

#define __MI_LDC_MOD_MAGIC__ 0x56566666
#define __MI_LDC_MOD_EXT_MAGIC__ 0x56533333
#define __MI_LDC_DEV_MAGIC__ 0x56577724
#define __MI_LDC_CHN_MAGIC__ 0x56588888

#define MI_LDC_MAX_DEVICE_NUM 1
#define MI_LDC_MAX_CHN_NUM 16
#define MI_LDC_MAX_INPUTPORT_NUM 1
#define MI_LDC_MAX_OUTPUTPORT_NUM 1
#define MI_LDC_VIEW_RES_NUM 2

#define LDC_PRINT(level, tag, line, fmt, args...)                                                          \
    do                                                                                                      \
    {                                                                                                       \
        if (MI_DEVICE_GetDebugLevel() >= (level) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__)                \
            || MI_DEVICE_IsDebugFileMatch(__FILE__))                                                        \
            CamOsPrintf(KERN_DEBUG "\033[1;32m[LDC %s]:%s[%d] ms[%lld] " fmt "\033[0m", tag, __FUNCTION__, \
                        line, mi_sys_get_boot_time_in_ns() / 1000000, ##args);                              \
    } while (0)

#define LDC_ENTER(line, fmt, args...) LDC_PRINT(MI_DBG_API, "Enter", line, fmt, ##args)
#define LDC_EXIT(line, fmt, args...) LDC_PRINT(MI_DBG_API, "Exit", line, fmt, ##args)
#define LDC_KMSG(line, fmt, args...) LDC_PRINT(MI_DBG_KMSG, "KMSG", line, fmt, ##args)
#define LDC_INFO(line, fmt, args...) LDC_PRINT(MI_DBG_INFO, "INFO", line, fmt, ##args)
#define LDC_DEBUG(line, fmt, args...) LDC_PRINT(MI_DBG_DEBUG, "DEBUG", line, fmt, ##args)
#define LDC_FLOW(line, fmt, args...) LDC_PRINT(MI_DBG_TRACE, "FLOW", line, fmt, ##args)

#define LDC_TRACE_LOCK_W 0x20
#define LDC_TRACE_LOCK_R 0x10
#define LDC_TRACE_LOCK_V 0x08
#define LDC_TRACE_VIEW_RES 0x04
#define LDC_TRACE_OFF 0x02

#define LDC_TRACE(p, mask, tag, line, fmt, args...)                                            \
    do                                                                                          \
    {                                                                                           \
        if (((p)->stDebug.u32TraceLevel & ((mask) | LDC_TRACE_OFF)) == (mask))                  \
            LDC_PRINT(MI_DBG_NONE, tag, line, fmt, ##args);                                     \
    } while (0)

#define LDC_CHN_WLOCK(line, p)                                                                         \
    do                                                                                                  \
    {                                                                                                   \
        if (!(p))                                                                                       \
            break;                                                                                      \
        CamOsRwsemDownWrite(&(p)->stChnRwLock);                                                         \
        MI_SYS_BUG_ON(line, p->stDebug.s32WLockCnt != 0);                                             \
        (p)->stDebug.s32WLockCnt++;                                                                     \
        LDC_TRACE(p, LDC_TRACE_LOCK_W, "trace", line, "Chn%d wdlock:%d", (p)->u32ChnId, (p)->stDebug.s32WLockCnt); \
    } while (0)

#define LDC_CHN_WUNLOCK(line, p)                                                                       \
    do                                                                                                  \
    {                                                                                                   \
        if (!(p))                                                                                       \
            break;                                                                                      \
        (p)->stDebug.s32WLockCnt--;                                                                     \
        LDC_TRACE(p, LDC_TRACE_LOCK_W, "trace", line, "Chn%d wulock:%d", (p)->u32ChnId, (p)->stDebug.s32WLockCnt); \
        MI_SYS_BUG_ON(line, p->stDebug.s32WLockCnt != 0);                                             \
        CamOsRwsemUpWrite(&(p)->stChnRwLock);                                                           \
    } while (0)

#define LDC_CHN_RLOCK(line, p)                                                                         \
    do                                                                                                  \
    {                                                                                                   \
        if (!(p))                                                                                       \
            break;                                                                                      \
        CamOsRwsemDownRead(&(p)->stChnRwLock);                                                          \
        if (((p)->stDebug.u32TraceLevel & (LDC_TRACE_LOCK_R | LDC_TRACE_OFF)) == LDC_TRACE_LOCK_R)      \
        {                                                                                               \
            MI_SYS_BUG_ON(line, CamOsAtomicRead(&p->stDebug.stAtomicLockCnt) < 0);                    \
            CamOsAtomicIncReturn(&(p)->stDebug.stAtomicLockCnt);                                        \
            LDC_PRINT(MI_DBG_NONE, "Trace", line, "Chn%d rdlock:%d", (p)->u32ChnId,                     \
                      (p)->stDebug.stAtomicLockCnt.nCounter);                                           \
        }                                                                                               \
    } while (0)

#define LDC_CHN_RUNLOCK(line, p)                                                                       \
    do                                                                                                  \
    {                                                                                                   \
        if (!(p))                                                                                       \
            break;                                                                                      \
        if (((p)->stDebug.u32TraceLevel & (LDC_TRACE_LOCK_R | LDC_TRACE_OFF)) == LDC_TRACE_LOCK_R)      \
        {                                                                                               \
            CamOsAtomicDecReturn(&(p)->stDebug.stAtomicLockCnt);                                        \
            LDC_PRINT(MI_DBG_NONE, "Trace", line, " Chn%d rulock:%d", (p)->u32ChnId,                    \
                      (p)->stDebug.stAtomicLockCnt.nCounter);                                           \
            MI_SYS_BUG_ON(line, CamOsAtomicRead(&p->stDebug.stAtomicLockCnt) < 0);                    \
        }                                                                                               \
        CamOsRwsemUpRead(&(p)->stChnRwLock);                                                            \
    } while (0)

#define LDC_CHN_VLOCK(line, p)                                                                         \
    do                                                                                                  \
    {                                                                                                   \
        if (!(p))                                                                                       \
            break;                                                                                      \
        CamOsTsemDown(&(p)->stViewResMutex);                                                            \
        MI_SYS_BUG_ON(line, p->stDebug.s32VLockCnt != 0);                                             \
        (p)->stDebug.s32VLockCnt++;                                                                     \
        LDC_TRACE(p, LDC_TRACE_LOCK_V, "trace", line, "Chn%d vdlock cnt:%d", (p)->u32ChnId, (p)->stDebug.s32VLockCnt); \
    } while (0)

#define LDC_CHN_VUNLOCK(line, p)                                                                       \
    do                                                                                                  \
    {                                                                                                   \
        if (!(p))                                                                                       \
            break;                                                                                      \
        (p)->stDebug.s32VLockCnt--;                                                                     \
        LDC_TRACE(p, LDC_TRACE_LOCK_V, "trace", line, "Chn%d vulock cnt:%d", (p)->u32ChnId, (p)->stDebug.s32VLockCnt); \
        MI_SYS_BUG_ON(line, p->stDebug.s32VLockCnt != 0);                                             \
        CamOsTsemUp(&(p)->stViewResMutex);                                                              \
    } while (0)

#define MVE_SAFE_CALL(x)        \
    do                          \
    {                           \
        kernel_neon_begin();    \
        x;                      \
        kernel_neon_end();      \
    } while (0)

MI_S32 mi_ldc_Memcpy(void *pdst, void *psrc, MI_U32 u32Length);

MI_S32 mi_Ldc_MiSysMemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, void *pVirAddr, MI_PHY phyAddr, MI_U32 u32Size, MI_BOOL bCache);

MI_S32 mi_Ldc_MiSysMemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, void **ppVirAddr, MI_PHY *phyAddr, MI_U32 u32Size, MI_BOOL bCache);

MI_S32 mi_ldc_MiSysFlushCache(void *pVirtAddr, MI_U32 u32Size);

void mi_ldc_trace_time(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd);

MI_S32 LDC_DBG_DEBUGGetFileSize(char *pName);

MI_S32 LDC_DBG_DEBUGReadFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset);

MI_S32 LDC_DBG_DEBUGWriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset);

MI_S32 MI_LDC_IMPL_Init(void);

MI_S32 MI_LDC_IMPL_DeInit(void);

MI_S32 MI_LDC_IMPL_Init_External(void);

MI_S32 MI_LDC_IMPL_DeInit_External(void);

MI_S32 MI_LDC_IMPL_CreateChannel_V3(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr);

MI_S32 MI_LDC_IMPL_CreateChannel_V3_WRAP(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr, MI_BOOL bExternal);

MI_S32 MI_LDC_IMPL_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t stLutTask);

MI_S32 MI_LDC_IMPL_GetInternalParam(MI_LDC_IMPL_IsrCallBk_t *pstParam);

#endif
