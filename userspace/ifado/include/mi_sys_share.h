#ifndef _MI_SYS_SHARE_H_
#define _MI_SYS_SHARE_H_

#include <string.h>

#include "mi_sys.h"
#include "mi_sys_env.h"

/*
 * With an RTOS beside Linux the drivers run on the other side and cannot read
 * the memory of a Linux process. Data that a command only points to has to go
 * through a physical buffer then. mi.ko without RTOS reports Linux alone, and
 * the answer is asked for once in a process.
 */
static inline MI_BOOL MI_SYS_IsBesideRtos(void)
{
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    return MI_SYS_GetRunEnvOnce(0, &eRunEnv) == MI_SUCCESS && eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE;
}

typedef enum
{
    E_MI_SYS_SHARE_OK,
    E_MI_SYS_SHARE_NO_MEMORY,
    E_MI_SYS_SHARE_NO_MAPPING,
} MI_SYS_ShareResult_e;

typedef struct MI_SYS_Share_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_U32 u32Size;
} MI_SYS_Share_t;

/* Copy pData to a physical buffer, written back to memory for the other side. */
static inline MI_SYS_ShareResult_e MI_SYS_ShareData(MI_SYS_Share_t *pstShare, const void *pData, MI_U32 u32Size)
{
    pstShare->u32Size = (u32Size + 63) & ~63u;
    if (MI_SYS_MMA_Alloc(0, NULL, pstShare->u32Size, &pstShare->phyAddr) != MI_SUCCESS)
        return E_MI_SYS_SHARE_NO_MEMORY;

    if (MI_SYS_Mmap(pstShare->phyAddr, pstShare->u32Size, &pstShare->pVirAddr, TRUE) != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, pstShare->phyAddr);
        return E_MI_SYS_SHARE_NO_MAPPING;
    }

    memcpy(pstShare->pVirAddr, pData, u32Size);
    MI_SYS_FlushInvCache(pstShare->pVirAddr, pstShare->u32Size);

    return E_MI_SYS_SHARE_OK;
}

static inline void MI_SYS_UnshareData(MI_SYS_Share_t *pstShare)
{
    MI_SYS_Munmap(pstShare->pVirAddr, pstShare->u32Size);
    MI_SYS_MMA_Free(0, pstShare->phyAddr);
}

#endif
