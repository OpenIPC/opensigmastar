#include <linux/kernel.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/common/mi_common_process.h"
#include "mi_sys_mma.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_sram.h"
#include "mi_sys_common.h"

#define MI_SYS_SRAM_INVALID_PHY ((MI_PHY)-1)

MI_BOOL          g_bSramChange;
CamOsTsem_t      g_miSysGlobalSramInfo;
CamOsCondition_t g_miSysSramWaitCond;

static inline void _MI_SYS_Sram_Dump_SramInfo(void)
{
    MI_SYS_ModDev_t *       pstModDev;
    struct CamOsListHead_t *pos;
    MI_U8                   moduleName[24];

    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(42, !pstModDev);
        if (pstModDev->stDevSramInfo.phySramAddr != MI_SYS_SRAM_INVALID_PHY)
        {
            memset(moduleName, 0, sizeof(moduleName));
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, moduleName);
        }
    }
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(60, !pstModDev);
        if (pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != MI_SYS_SRAM_INVALID_PHY)
        {
            memset(moduleName, 0, sizeof(moduleName));
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, moduleName);
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
}

static MI_BOOL _MI_SYS_Sram_CheckDevHasJobs(MI_SYS_ModDev_t *pstCurModDev)
{
    MI_SYS_DevPass_t *pstDevPass = NULL;
    MI_U32            u32PassId;

    for (u32PassId = 0; u32PassId < pstCurModDev->u32DevPassNum; u32PassId++)
    {
        pstDevPass = &pstCurModDev->pstDevPasses[u32PassId];
        if (!CAM_OS_LIST_EMPTY(&pstDevPass->lazzy_rewind_inputtask_list)
            || !CAM_OS_LIST_EMPTY(&pstDevPass->input_working_tasklist)
            || !CAM_OS_LIST_EMPTY(&pstDevPass->output_working_tasklist)
            || !CAM_OS_LIST_EMPTY(&pstDevPass->output_finished_tasklist))
        {
            return TRUE;
        }
    }
    return FALSE;
}

static inline MI_S32 _MI_SYS_Sram_MmaAllocByDev(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize,
                                                MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private)
{
    MI_SYS_BufferAllocation_t *  tmp;
    MI_SYS_BufConf_t             pstBufConfig;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraConf = {0};

    MI_SYS_BUG_ON(104, !u32blkSize);
    memset(&pstBufConfig, 0, sizeof(pstBufConfig));
    pstBufConfig.eBufType          = E_MI_SYS_BUFDATA_RAW;
    pstBufConfig.stRawCfg.u32Size  = u32blkSize;
    tmp = MI_SYS_Mma_AllocFromMmaAllocators((const char *)u8MMAHeapName, (const char *)u8BufName, &pstBufConfig,
                                            &stFrameBufExtraConf, pstAllocInfo, v2Private);
    if (tmp)
    {
        MI_SYS_BUG_ON(114, tmp->stBufInfo.eBufType != E_MI_SYS_BUFDATA_RAW);
        MI_SYS_BUG_ON(115, CamOsAtomicRead(&tmp->ref_cnt) != 0);
        *phyAddr = tmp->stBufInfo.stRawData.phyAddr;
        return MI_SUCCESS;
    }
    DBG_WRN(120, "fail\n");
    return MI_ERR_SYS_NOMEM;
}

MI_S32 MI_SYS_Sram_FreeBuf(MI_SYS_ModDev_t *pCurModDev, MI_BOOL bLock)
{
    if (bLock)
    {
        CamOsTsemDown(&g_miSysGlobalSramInfo);
    }

    if (pCurModDev->stDevSramInfo.u32SramSize && pCurModDev->stDevSramInfo.phySramAddr != MI_SYS_SRAM_INVALID_PHY
        && pCurModDev->astModuleDevOps.onConfigSramBuf)
    {
        if (!pCurModDev->stDevSramInfo.bIsAllocDev)
        {
            goto exit;
        }
        MI_SYS_Mma_Free(pCurModDev->stDevSramInfo.phySramAddr);
        pCurModDev->stDevSramInfo.eSram       = E_MI_SYS_NONE;
        pCurModDev->stDevSramInfo.phySramAddr = MI_SYS_SRAM_INVALID_PHY;
        pCurModDev->stDevSramInfo.u32SramSize = 0;
        pCurModDev->stDevSramInfo.bIsAllocDev = FALSE;
    }
    else
    {
        MI_SYS_BUG_ON(173, pCurModDev->stDevSramInfo.eSram != E_MI_SYS_NONE);
    }

    if (pCurModDev->stDevSramInfo.pstShareSramDev)
    {
        pCurModDev->stDevSramInfo.pstShareSramDev->stDevSramInfo.pstShareSramDev = NULL;
        pCurModDev->stDevSramInfo.pstShareSramDev                                = NULL;
    }

exit:
    if (bLock)
    {
        CamOsTsemUp(&g_miSysGlobalSramInfo);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Sram_PreAllocBuf(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_BOOL bAllowPreemptionSram)
{
    MI_S32             s32Ret        = MI_SUCCESS;
    MI_BOOL            bNeedAllocBuf = TRUE;
    MI_PHY             phyAddr       = 0;
    MI_VIRTx2          v2BufInfo;
    MI_SYS_AllocInfo_t stAllocInfo;

    CamOsTsemDown(&pCurModDev->stDevSramInfo.stDevSramSemlock);
    if (pCurModDev->stDevSramInfo.u32SramSize && pCurModDev->stDevSramInfo.phySramAddr != MI_SYS_SRAM_INVALID_PHY)
    {
        if (pCurModDev->stDevSramInfo.u32SramSize == u32RamSize)
        {
            bNeedAllocBuf = FALSE;
        }
        else
        {
            if (!pCurModDev->stDevSramInfo.bIsAllocDev)
            {
                CamOsTsemUp(&pCurModDev->stDevSramInfo.stDevSramSemlock);
                return MI_ERR_SYS_FAILED;
            }
            if (pCurModDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_NONE)
            {
                DBG_WRN(217, "ModuleId:%d, DevId:%d Enter change sram size from 0x%x to 0x%x\n", pCurModDev->eModuleId,
                        pCurModDev->u32DevId, pCurModDev->stDevSramInfo.u32SramSize, u32RamSize);
                pCurModDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_CHANGE_BUF_SIZE;
            }
            if (_MI_SYS_Sram_CheckDevHasJobs(pCurModDev) == TRUE
                || (pCurModDev->stDevSramInfo.pstShareSramDev
                    && _MI_SYS_Sram_CheckDevHasJobs(pCurModDev->stDevSramInfo.pstShareSramDev) == TRUE))
            {
                CamOsTsemUp(&pCurModDev->stDevSramInfo.stDevSramSemlock);
                return MI_ERR_SYS_FAILED;
            }
            MI_SYS_Mma_Free(pCurModDev->stDevSramInfo.phySramAddr);
        }
    }

    if (bNeedAllocBuf)
    {
        MI_SYS_BufFieldInfo_t stBufFieldInfo;

        stBufFieldInfo.mMagicNum = 0x4d4e;
        stBufFieldInfo.mChnId    = 0;
        stBufFieldInfo.bChnBuf   = 0;
        stBufFieldInfo.mModDev   = (MI_VIRT)pCurModDev;
        memcpy(&v2BufInfo, &stBufFieldInfo, sizeof(v2BufInfo));
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = 0x100;

        s32Ret = _MI_SYS_Sram_MmaAllocByDev((MI_U8 *)"imi_mma_heap", (MI_U8 *)"SRAM", u32RamSize, &phyAddr,
                                            &stAllocInfo, v2BufInfo);
        if (s32Ret == MI_SUCCESS)
        {
            pCurModDev->stDevSramInfo.bIsAllocDev = TRUE;
            pCurModDev->stDevSramInfo.u32SramSize = u32RamSize;
            pCurModDev->stDevSramInfo.eSram       = E_MI_SYS_SRAM;
            pCurModDev->stDevSramInfo.phySramAddr = phyAddr;
        }
        else
        {
            pCurModDev->stDevSramInfo.bIsAllocDev = FALSE;
            pCurModDev->stDevSramInfo.u32SramSize = 0;
            pCurModDev->stDevSramInfo.eSram       = E_MI_SYS_NONE;
            pCurModDev->stDevSramInfo.phySramAddr = MI_SYS_SRAM_INVALID_PHY;
            DBG_WRN(255, "SRAM Alloc fail, ModId:%d, DevId:%d, Size:0x%x\n", pCurModDev->eModuleId,
                    pCurModDev->u32DevId, u32RamSize);
            _MI_SYS_Sram_Dump_SramInfo();
        }
    }

    if (pCurModDev->stDevSramInfo.eSramStatus == E_MI_SYS_SRAM_CHANGE_BUF_SIZE)
    {
        DBG_WRN(262, "ModuleId:%d, DevId:%d Enter change sram size to 0x%x done\n", pCurModDev->eModuleId,
                pCurModDev->u32DevId, u32RamSize);
        pCurModDev->stDevSramInfo.eSramStatus = E_MI_SYS_SRAM_NONE;
    }
    CamOsTsemUp(&pCurModDev->stDevSramInfo.stDevSramSemlock);
    return s32Ret;
}

void MI_SYS_Sram_TryFree(MI_SYS_ModDev_t *pstCurModDev)
{
    CamOsTsemDown(&g_miSysGlobalSramInfo);
    if (pstCurModDev->astModuleDevOps.onConfigSramBuf && mi_sys_IsSupportDynamicSram())
    {
        MI_BOOL bNeedSram = FALSE, bUsePreDevBuf = FALSE;
        MI_U32  u32SramSize = 0;

        pstCurModDev->astModuleDevOps.onConfigSramBuf(pstCurModDev, pstCurModDev->u32DevId, &bNeedSram, &u32SramSize,
                                                      &bUsePreDevBuf);
        if ((!bNeedSram || !u32SramSize) && pstCurModDev->stDevSramInfo.bIsAllocDev
            && (!pstCurModDev->stDevSramInfo.pstShareSramDev
                || !_MI_SYS_Sram_CheckDevHasJobs(pstCurModDev->stDevSramInfo.pstShareSramDev)))
        {
            MI_SYS_Sram_FreeBuf(pstCurModDev, FALSE);
        }
    }
    CamOsTsemUp(&g_miSysGlobalSramInfo);
}

MI_S32 MI_SYS_Sram_AllocBufByMod(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32RamSize, MI_PHY *phyAddr)
{
    MI_S32           s32Ret    = MI_SUCCESS;
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(304, !pstModDev);
    s32Ret = MI_SYS_Sram_PreAllocBuf(pstModDev, u32RamSize, FALSE);
    if (s32Ret == MI_SUCCESS)
    {
        *phyAddr = pstModDev->stDevSramInfo.phySramAddr;
    }
    return s32Ret;
}

MI_S32 MI_SYS_Sram_FreeBufByMod(MI_SYS_DRV_HANDLE miSysDrvHandle)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)miSysDrvHandle;

    MI_SYS_BUG_ON(317, !pstModDev);
    return MI_SYS_Sram_FreeBuf(pstModDev, TRUE);
}
