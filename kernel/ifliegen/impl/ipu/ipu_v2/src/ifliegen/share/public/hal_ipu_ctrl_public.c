#include "mi_module_define.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_ctrl.h"
#include "reg_ipu_global_ctrl.h"
#include "reg_ipu_l2mem_ctrl.h"
#include "ipu_macros.h"

void Hal_Ipu_CtrlInit(ipu_dev_param *pstDevParam)
{
    ipu_dev *pDev = _gpstDev;
    int      i, max;
    uint32_t u32DevId      = pstDevParam->dev_id;
    uint32_t u32SerialMode = pstDevParam->bSerialMode ? 1 : 0;

    max = (pstDevParam->work_mode != IPU_SINGLECORE_MODE) ? 2 : 1;
    for (i = 0; i < max; i++, u32DevId++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, 0);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_cmd_wr_prot, 1);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_mem_wr_prot, 0);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_serial_mode, u32SerialMode);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, ipu_ctrl_tg_serial_mode, u32SerialMode);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_mem0_cfg, inst_dec0_buf_mode, 1);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, 1);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec_misc_ctrl, inst_dec_misc_reserved, 2);
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_pingpong_pass_en, inst_dec0_pingpong_pass_en, 0x1000FF);
        if (u32DevId == 0)
        {
            HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], ipu_ctrl_thread_pri, ipu_ctrl_thread_pri_used, 1);
        }
    }
}

int Hal_Ipu_CtrlDec0Enable(int32_t u32DevId, int s32Enable)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, s32Enable);
    return 0;
}

int Hal_Ipu_CtrlDec0Sync(void *pInst, uint32_t u32Size)
{
    uint32_t i;
    ipu_dev *pDev     = _gpstDev;
    int32_t  u32DevId = 0;

    Hal_Ipu_CreateCmdqEntry(pInst, u32Size);
    for (i = 0; i < u32Size; i++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_mem0_cmd, inst_mem0_cmd, ((uint32_t *)pInst)[i]);
    }
    return 0;
}

int Hal_Ipu_CtrlDec0Int(void *pInst, uint32_t u32Size)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32DoneInt;
    uint32_t i, u32Timeout = 10000;
    int32_t  u32DevId = 0;

    Hal_Ipu_CreateCmdqEntry(pInst, u32Size);
    for (i = 0; i < u32Size; i++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_mem0_cmd, inst_mem0_cmd, ((uint32_t *)pInst)[i]);
    }
    do
    {
        u32DoneInt = HAL_IPU_GET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_status, inst_dec0_fsm);
        if (u32DoneInt == 1)
        {
            return 0;
        }
    } while (--u32Timeout);
    return -1;
}

void Hal_Ipu_ClearSwdispIrq(int core)
{
    ipu_dev *pDev = _gpstDev;

    if (core >= IPU_CORE_NUM)
    {
        return;
    }
    pDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_clr = 1;
}

int Hal_Ipu_GetSwdispIrqStatus(int core, uint32_t *pu32Status)
{
    ipu_dev *pDev = _gpstDev;

    if (core >= IPU_CORE_NUM)
    {
        return -1;
    }
    *pu32Status = HAL_IPU_GET(core, pDev->ipu_ctrl[core], inst_dec0_swdisp_irq_status, inst_dec0_swdisp_irq_status);
    if (*pu32Status & 0x1)
    {
        return 0;
    }
    return -1;
}

void Hal_Ipu_UnmaskSwdispIrq(int core)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32Mask;

    if (core >= IPU_CORE_NUM)
    {
        return;
    }
    u32Mask = HAL_IPU_GET(core, pDev->ipu_ctrl[core], inst_dec0_swdisp_irq_mask, inst_dec0_swdisp_irq_mask);
    u32Mask &= ~0x1;
    HAL_IPU_SET(core, pDev->ipu_ctrl[core], inst_dec0_swdisp_irq_mask, inst_dec0_swdisp_irq_mask, u32Mask);
}

void Hal_Ipu_MaskSwdispIrq(int core)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32Mask;

    if (core >= IPU_CORE_NUM)
    {
        return;
    }
    u32Mask = HAL_IPU_GET(core, pDev->ipu_ctrl[core], inst_dec0_swdisp_irq_mask, inst_dec0_swdisp_irq_mask);
    u32Mask |= 0x1;
    HAL_IPU_SET(core, pDev->ipu_ctrl[core], inst_dec0_swdisp_irq_mask, inst_dec0_swdisp_irq_mask, u32Mask);
}

int Hal_Ipu_GetSwdispTask(int core, uint32_t *pu32Task)
{
    ipu_dev *pDev = _gpstDev;

    if (core >= IPU_CORE_NUM)
    {
        return -1;
    }
    *pu32Task = HAL_IPU_GET(core, pDev->ipu_ctrl[core], inst_dec0_swdisp_task, inst_dec0_swdisp_task);
    return 0;
}

void Hal_Ipu_EnabePipoArb(int32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_pingpong_pass_en, inst_pipo_arb_en, 1);
}

void Hal_Ipu_EnableByPassComb(int32_t u32DevId, int enable)
{
    ipu_dev *pDev = _gpstDev;
    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, ipu_ctrl_vsetcomb_bypass_en, enable);
}

void Hal_Ipu_EnableIPUClkForceOn(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], clk_force, clk_force, 0xFFFFFFFF);
    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], ipu_top_clkgen_force_on, ipu_top_clkgen_force_on, 0xFFFFFFFF);
    HAL_IPU_SET(u32DevId, pDev->l2mem_ctrl[u32DevId], l2_clk_force_on, l2_clk_force_on, 0xFFFFFFFF);
}

void Hal_Ipu_ConfigFrameTimeoutIrq(uint32_t u32DevId, int mask)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], ipu_ctrl_timeout_irq_mask, ipu_frame_timeout_mask, mask);
}

void Hal_Ipu_ConfigDec0FsmTimeoutIrq(uint32_t u32DevId, int mask)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], ipu_ctrl_timeout_irq_mask, inst_dec0_fsm_timeout_mask, mask);
}

void Hal_Ipu_ClearFrameTimeoutIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_ctrl[u32DevId]->ipu_frame_timeout_clr = 1;
}

void Hal_Ipu_ClearDec0FsmTimeoutIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_ctrl[u32DevId]->inst_dec0_fsm_timeout_clr = 1;
}

int Hal_Ipu_GetFrameTimeoutIrqStatus(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->ipu_ctrl[u32DevId]->ipu_frame_timeout_status;
}

int Hal_Ipu_GetDec0FsmTimeoutIrqStatus(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->ipu_ctrl[u32DevId]->inst_dec0_fsm_timeout_status;
}

void Hal_Ipu_ConfigFrameTimeoutCnt(uint32_t u32DevId, uint32_t u32Cnt)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], ipu_frame_timeout_threshold, ipu_frame_timeout_threshold, u32Cnt);
}

void Hal_Ipu_ConfigDec0FsmTimeoutCnt(uint32_t u32DevId, uint32_t u32Cnt)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_timeout_threshold, inst_dec0_timeout_threshold, u32Cnt);
}

void Hal_Ipu_ConfigTimeout(ipu_dev_param *pstDevParam)
{
    if (pstDevParam->u32PerfTimeoutCnt)
    {
        Hal_Ipu_ConfigFrameTimeoutIrq(pstDevParam->dev_id, 0);
        Hal_Ipu_ConfigFrameTimeoutCnt(pstDevParam->dev_id, pstDevParam->u32PerfTimeoutCnt);
    }
    else
    {
        Hal_Ipu_ConfigFrameTimeoutIrq(pstDevParam->dev_id, 1);
    }
    if (pstDevParam->u32EngineTimeoutCnt)
    {
        Hal_Ipu_ConfigDec0FsmTimeoutIrq(pstDevParam->dev_id, 0);
        Hal_Ipu_ConfigDec0FsmTimeoutCnt(pstDevParam->dev_id, pstDevParam->u32EngineTimeoutCnt);
    }
    else
    {
        Hal_Ipu_ConfigDec0FsmTimeoutIrq(pstDevParam->dev_id, 1);
    }
}
