#include "mi_module_define.h"
#include "mi_ipu_internal_datatype.h"
#include "ipu_common_datatype.h"
#include "ipu_ccif_datatype.h"
#include "ipu_datatype_internal.h"
#include "hal_ipu_public.h"
#include "hal_ipu_private.h"
#include "mi_ipu_task.h"
#include "mi_ipu_irq.h"
#include "ipu_init.h"
#include "ipu_macros.h"

static ipu_dev_t *        gp_stIpuDev;
static IPU_Task_Struct_t *g_pastTaskStruct[IPU_CORE_NUM];
static lfw_ccif_dev_t *   g_pastLfwCcifDev[IPU_CORE_NUM];
static MI_BOOL            g_abIrqRequested[IPU_CORE_NUM];

extern MI_BOOL g_bTimeout;

static void _MI_IPU_IRQ_IsrHandle(unsigned int irq, void *dev_id)
{
    IPU_DevInfo_t *pstDevInfo = *(IPU_DevInfo_t **)dev_id;
    MI_U32         u32Devid   = pstDevInfo->stDevInfo.u32DevId;
    uint32_t       u32Status;

    if (Hal_Ipu_GetIpuDoneIrqStat(u32Devid))
    {
        MI_IPU_TASK_IpuDoneIsrHandle(u32Devid);
    }
    else if (!Hal_Ipu_GetSwdispIrqStatus(u32Devid, &u32Status))
    {
        MI_IPU_TASK_SwdispIsrHandle(u32Devid);
    }
    else if (Hal_Ipu_GetEndTaskIrqStat(u32Devid))
    {
        MI_IPU_TASK_CancelTaskDone(u32Devid);
    }
    else if (Hal_Ipu_GetDec0FsmTimeoutIrqStatus(u32Devid))
    {
        g_bTimeout = TRUE;
        Hal_Ipu_ClearDec0FsmTimeoutIrq(u32Devid);
    }
    else if (Hal_Ipu_GetFrameTimeoutIrqStatus(u32Devid))
    {
        Hal_Ipu_ClearFrameTimeoutIrq(u32Devid);
    }
    else if (Hal_Ipu_GetCmdqIpuDoneStatus())
    {
        g_bTimeout = FALSE;
        MI_IPU_TASK_CmdqIpuDoneIsrHandle(u32Devid);
    }
    else if (u32Devid == 0 && Hal_Ipu_RingGetSkipFrameSts(0))
    {
        MI_IPU_TASK_RingSkipFrameIrqHandle(0);
    }
    else if (u32Devid == 0 && Hal_Ipu_RingGetSkipFrameSts(1))
    {
        MI_IPU_TASK_RingSkipFrameIrqHandle(1);
    }
    else if (u32Devid == 0 && Hal_Ipu_RingGetWaitFrameSts(0))
    {
        MI_IPU_TASK_RingWaitFrameIrqHandle(0);
    }
    else if (u32Devid == 0 && Hal_Ipu_RingGetWaitFrameSts(1))
    {
        MI_IPU_TASK_RingWaitFrameIrqHandle(1);
    }
    else if (u32Devid == 0 && Hal_Ipu_RingGetOverFlowSts(0))
    {
        MI_IPU_TASK_RingOverFlowIrqHandle(0);
    }
    else if (u32Devid == 0 && Hal_Ipu_RingGetOverFlowSts(1))
    {
        MI_IPU_TASK_RingOverFlowIrqHandle(1);
    }
    else
    {
        CamOsPrintf("unknown irq, dev=%u\n", u32Devid);
    }
}

static int _MI_IPU_IRQ_ParseVirq(unsigned int *pu32Virq)
{
    int s32DevId = MI_IPU_ParseIrq(pu32Virq, IPU_CORE_NUM);

    return s32DevId;
}

static MI_S32 _MI_IPU_IRQ_Request(MI_U32 u32DevId, MI_IPU_drv_struct_t *pstDrvStruct, MI_U32 u32Virq)
{
    MI_S32 s32Ret;

    Hal_Ipu_MaskDlaIrq(u32DevId, (ulong)pstDrvStruct->pChipTopSpace);
    s32Ret = CamOsIrqRequest(u32Virq, _MI_IPU_IRQ_IsrHandle, "ipu", &g_pastTaskStruct[u32DevId]);
    if (s32Ret)
    {
        CamOsPrintf("request_irq failed\n");
    }
    return s32Ret;
}

int MI_IPU_IRQ_Init(ipu_dev_t *pstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct_t *pstDrvStruct)
{
    MI_S32 s32Ret;
    MI_U32 u32DevId;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        g_pastTaskStruct[u32DevId] = ppastTaskStruct[u32DevId];
    }
    s32Ret = _MI_IPU_IRQ_ParseVirq(pstIpuDev->au32Virq);
    if (s32Ret)
    {
        return s32Ret;
    }
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (_MI_IPU_IRQ_Request(u32DevId, pstDrvStruct, pstIpuDev->au32Virq[u32DevId]))
        {
            s32Ret = E_IPU_ERR_FAILED;
            continue;
        }
        g_abIrqRequested[u32DevId] = TRUE;
    }
    return s32Ret;
}

int MI_IPU_IRQ_Deinit(ipu_dev_t *pstIpuDev)
{
    MI_U32 u32DevId;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (g_abIrqRequested[u32DevId])
        {
            CamOsIrqFree(pstIpuDev->au32Virq[u32DevId], &g_pastTaskStruct[u32DevId]);
            g_abIrqRequested[u32DevId] = FALSE;
        }
    }
    return 0;
}
