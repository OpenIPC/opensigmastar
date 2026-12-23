#ifndef _IMPL_LDC_MI_LDC_DEBUG_H_
#define _IMPL_LDC_MI_LDC_DEBUG_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "inc/mi_ldc_bin_cfg.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_impl_datatype.h"

#define LDC_IMPL_ERR(line, fmt, args...)  MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_ldc, "", "", line, ##args)
#define LDC_IMPL_WARN(line, fmt, args...) MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_ldc, "", "", line, ##args)

#define LDC_IMPL_BUGON(line, cond)              \
    do                                          \
    {                                           \
        if (cond)                               \
        {                                       \
            CamOsPrintf("[%d] BUGON!\n", line); \
            BUG();                              \
        }                                       \
    } while (0)

#define LDC_CHN_TRACE_LOCK(pstChn) (((pstChn)->stDebug.u32TraceLevel & 0x12) == 0x10)

#define LDC_CHN_WLOCK(line, pstChn)                                       \
    do                                                                    \
    {                                                                     \
        if (pstChn)                                                       \
        {                                                                 \
            CamOsRwsemDownWrite(&(pstChn)->stChnRwLock);                  \
            LDC_IMPL_BUGON(line, (pstChn)->stDebug.s32WLockCnt != 0);     \
            (pstChn)->stDebug.s32WLockCnt++;                              \
        }                                                                 \
    } while (0)

#define LDC_CHN_WUNLOCK(line, pstChn)                                     \
    do                                                                    \
    {                                                                     \
        if (pstChn)                                                       \
        {                                                                 \
            LDC_IMPL_BUGON(line, --(pstChn)->stDebug.s32WLockCnt != 0);   \
            CamOsRwsemUpWrite(&(pstChn)->stChnRwLock);                    \
        }                                                                 \
    } while (0)

#define LDC_CHN_RLOCK(line, pstChn)                                                           \
    do                                                                                        \
    {                                                                                         \
        if (pstChn)                                                                           \
        {                                                                                     \
            CamOsRwsemDownRead(&(pstChn)->stChnRwLock);                                       \
            if (LDC_CHN_TRACE_LOCK(pstChn))                                                   \
            {                                                                                 \
                LDC_IMPL_BUGON(line, CamOsAtomicRead(&(pstChn)->stDebug.stAtomicLockCnt) < 0); \
                CamOsAtomicIncReturn(&(pstChn)->stDebug.stAtomicLockCnt);                     \
            }                                                                                 \
        }                                                                                     \
    } while (0)

#define LDC_CHN_RUNLOCK(line, pstChn)                                                         \
    do                                                                                        \
    {                                                                                         \
        if (pstChn)                                                                           \
        {                                                                                     \
            if (LDC_CHN_TRACE_LOCK(pstChn))                                                   \
            {                                                                                 \
                CamOsAtomicDecReturn(&(pstChn)->stDebug.stAtomicLockCnt);                     \
                LDC_IMPL_BUGON(line, CamOsAtomicRead(&(pstChn)->stDebug.stAtomicLockCnt) < 0); \
            }                                                                                 \
            CamOsRwsemUpRead(&(pstChn)->stChnRwLock);                                         \
        }                                                                                     \
    } while (0)

extern mi_sys_ModuleDevProcfsOps_t g_stModuleProcfsOps;

MI_BOOL MI_LDC_DEBUG_BlkIsBypass(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_BIN_Header_t *pstBinHead, MI_U32 u8ViewId, MI_U32 u32BlkId, MI_U32 *pu32NumRuns);

#endif
