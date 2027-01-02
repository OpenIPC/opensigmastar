#ifndef _MI_SYS_SHARE_H_
#define _MI_SYS_SHARE_H_

#include "mi_sys.h"
#include "mi_sys_env.h"
#include "cam_os_wrapper.h"

/*
 * With an RTOS beside Linux the drivers run on the other side and cannot read
 * the memory of a Linux process: data that a command only points to has to go
 * through a physical buffer then.
 */
#define MI_SYS_ENV_NEEDS_SHARE(eRunEnv) ((eRunEnv) < E_MI_SYS_RUN_ON_LINUX_USER_SIDE)

typedef struct MI_SYS_Share_s
{
    MI_PHY phyAddr;
    void *pVirAddr;
    MI_U32 u32Size;
} MI_SYS_Share_t;

static inline MI_S32 _MI_SYS_ShareData(MI_SYS_Share_t *pstShare, const void *pData, MI_U32 u32Size, MI_BOOL bCache)
{
    MI_S32 s32Ret;

    pstShare->pVirAddr = NULL;
    pstShare->phyAddr = 0;
    pstShare->u32Size = u32Size;
    s32Ret = MI_SYS_MMA_Alloc(0, NULL, u32Size, &pstShare->phyAddr);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = MI_SYS_Mmap(pstShare->phyAddr, u32Size, &pstShare->pVirAddr, bCache);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, pstShare->phyAddr);
        return s32Ret;
    }

    CamOsMemcpy(pstShare->pVirAddr, pData, u32Size);
    if (bCache)
        MI_SYS_FlushInvCache(pstShare->pVirAddr, u32Size);

    return MI_SUCCESS;
}

static inline MI_S32 MI_SYS_ShareData(MI_SYS_Share_t *pstShare, const void *pData, MI_U32 u32Size)
{
    return _MI_SYS_ShareData(pstShare, pData, u32Size, TRUE);
}

static inline MI_S32 MI_SYS_ShareUncached(MI_SYS_Share_t *pstShare, const void *pData, MI_U32 u32Size)
{
    return _MI_SYS_ShareData(pstShare, pData, u32Size, FALSE);
}

static inline void MI_SYS_UnshareData(MI_SYS_Share_t *pstShare)
{
    if (!pstShare->phyAddr)
        return;

    MI_SYS_Munmap(pstShare->pVirAddr, pstShare->u32Size);
    MI_SYS_MMA_Free(0, pstShare->phyAddr);
}

#endif
