#include "cam_os_wrapper.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "mi_sys_mma.h"
#include "mi_sys_local.h"

CamOsTsem_t g_miSysGlobalSramInfo;

static MI_BOOL _MI_SYS_Sram_CheckDevHasJobs(MI_SYS_ModDev_t *pstCurModDev)
{
    MI_SYS_DevPass_t *pstDevPass = NULL;
    MI_U8             u8PassId;

    for (u8PassId = 0; u8PassId < pstCurModDev->u8DevPassNum; u8PassId++)
    {
        pstDevPass = &pstCurModDev->pstDevPasses[u8PassId];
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

MI_S32 MI_SYS_Sram_PreAllocBuf(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_SYS_RamTypeConf_e eRamTypeCfg)
{
    MI_S32             s32Ret  = MI_SUCCESS;
    MI_PHY             phyAddr = 0;
    MI_SYS_AllocInfo_t stAllocInfo;

    CamOsTsemDown(&pCurModDev->stDevRamInfo.stDevRamSemlock);
    if (pCurModDev->stDevRamInfo.u32RamSize && pCurModDev->stDevRamInfo.phyRamAddr != (MI_PHY)-1)
    {
        if (pCurModDev->stDevRamInfo.u32RamSize == u32RamSize)
        {
            goto EXIT;
        }
        if (!pCurModDev->stDevRamInfo.bIsAllocDev)
        {
            CamOsTsemUp(&pCurModDev->stDevRamInfo.stDevRamSemlock);
            return MI_ERR_SYS_FAILED;
        }
        if (pCurModDev->stDevRamInfo.eRamStatus == E_MI_SYS_RAM_NONE)
        {
            DBG_WRN(68, "ModuleId:%d, DevId:%d Enter change sram size from 0x%x to 0x%x\n", pCurModDev->eModuleId,
                    pCurModDev->u8DevId, pCurModDev->stDevRamInfo.u32RamSize, u32RamSize);
            pCurModDev->stDevRamInfo.eRamStatus = E_MI_SYS_RAM_CHANGE_BUF_SIZE;
        }
        if (_MI_SYS_Sram_CheckDevHasJobs(pCurModDev) == TRUE
            || (pCurModDev->stDevRamInfo.pstShareRamDev
                && _MI_SYS_Sram_CheckDevHasJobs(pCurModDev->stDevRamInfo.pstShareRamDev) == TRUE))
        {
            CamOsTsemUp(&pCurModDev->stDevRamInfo.stDevRamSemlock);
            return MI_ERR_SYS_FAILED;
        }
        MI_SYS_Mma_Free(pCurModDev->stDevRamInfo.phyRamAddr);
        pCurModDev->stDevRamInfo.eRam        = E_MI_SYS_NONE;
        pCurModDev->stDevRamInfo.phyRamAddr  = (MI_PHY)-1;
        pCurModDev->stDevRamInfo.u32RamSize  = 0;
        pCurModDev->stDevRamInfo.bIsAllocDev = FALSE;
    }

    if (eRamTypeCfg == E_MI_SYS_NEND_DRAM)
    {
        stAllocInfo.bTail    = FALSE;
        stAllocInfo.u32Align = 0x100;
        s32Ret = MI_SYS_Mma_AllocByChn(NULL, (MI_U8 *)"SRAM", u32RamSize, &phyAddr, &stAllocInfo, 0);
        if (s32Ret == MI_SUCCESS)
        {
            pCurModDev->stDevRamInfo.u32RamSize  = u32RamSize;
            pCurModDev->stDevRamInfo.bIsAllocDev = TRUE;
            pCurModDev->stDevRamInfo.phyRamAddr  = phyAddr;
            pCurModDev->stDevRamInfo.eRam        = E_MI_SYS_DRAM;
        }
        else
        {
            DBG_ERR(101, "DRAM alloc error\n");
        }
    }
    else
    {
        DBG_ERR(107, "%s Not Support E_MI_SYS_NEND_SRAM!!!\n", mi_sys_GetPlatformName());
    }

EXIT:
    if (pCurModDev->stDevRamInfo.eRamStatus == E_MI_SYS_RAM_CHANGE_BUF_SIZE)
    {
        DBG_WRN(141, "ModuleId:%d, DevId:%d Enter change sram size to 0x%x done\n", pCurModDev->eModuleId,
                pCurModDev->u8DevId, u32RamSize);
        pCurModDev->stDevRamInfo.eRamStatus = E_MI_SYS_RAM_NONE;
    }
    CamOsTsemUp(&pCurModDev->stDevRamInfo.stDevRamSemlock);
    return s32Ret;
}

MI_S32 MI_SYS_Sram_FreeBuf(MI_SYS_ModDev_t *pCurModDev, MI_BOOL bLock)
{
    DBG_INFO(152, "%d, %d %px\n", pCurModDev->eModuleId, pCurModDev->u8DevId, pCurModDev);
    DBG_INFO(153, "%d, %llx, %px\n", pCurModDev->stDevRamInfo.u32RamSize, pCurModDev->stDevRamInfo.phyRamAddr,
             pCurModDev->astModuleDevOps.onConfigRamBuf);
    if (bLock)
    {
        CamOsTsemDown(&g_miSysGlobalSramInfo);
    }

    if (pCurModDev->stDevRamInfo.u32RamSize && pCurModDev->stDevRamInfo.phyRamAddr != (MI_PHY)-1
        && pCurModDev->astModuleDevOps.onConfigRamBuf)
    {
        if (!pCurModDev->stDevRamInfo.bIsAllocDev)
        {
            goto EXIT;
        }
        MI_SYS_Mma_Free(pCurModDev->stDevRamInfo.phyRamAddr);
        pCurModDev->stDevRamInfo.eRam        = E_MI_SYS_NONE;
        pCurModDev->stDevRamInfo.phyRamAddr  = (MI_PHY)-1;
        pCurModDev->stDevRamInfo.u32RamSize  = 0;
        pCurModDev->stDevRamInfo.bIsAllocDev = FALSE;
        if (pCurModDev->stDevRamInfo.pstShareRamDev)
        {
            DBG_INFO(176, "%d, %d %px\n", pCurModDev->eModuleId, pCurModDev->u8DevId, pCurModDev);
            DBG_INFO(177, "%d, %d %px\n", pCurModDev->stDevRamInfo.pstShareRamDev->eModuleId,
                     pCurModDev->stDevRamInfo.pstShareRamDev->u8DevId, pCurModDev->stDevRamInfo.pstShareRamDev);
            pCurModDev->stDevRamInfo.pstShareRamDev->stDevRamInfo.pstShareRamDev = NULL;
            pCurModDev->stDevRamInfo.pstShareRamDev                              = NULL;
        }
    }
    else
    {
        MI_SYS_BUG_ON(200, pCurModDev->stDevRamInfo.eRam != E_MI_SYS_NONE);
        if (pCurModDev->stDevRamInfo.pstShareRamDev)
        {
            DBG_INFO(204, "%d, %d %px\n", pCurModDev->eModuleId, pCurModDev->u8DevId, pCurModDev);
            DBG_INFO(205, "%d, %d %px\n", pCurModDev->stDevRamInfo.pstShareRamDev->eModuleId,
                     pCurModDev->stDevRamInfo.pstShareRamDev->u8DevId, pCurModDev->stDevRamInfo.pstShareRamDev);
            pCurModDev->stDevRamInfo.pstShareRamDev->stDevRamInfo.pstShareRamDev = NULL;
            pCurModDev->stDevRamInfo.pstShareRamDev                              = NULL;
        }
    }

EXIT:
    if (bLock)
    {
        CamOsTsemUp(&g_miSysGlobalSramInfo);
    }
    return MI_SUCCESS;
}
