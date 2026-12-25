#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "ifado/hal_ive_reg.h"
#include "ifado/hal_ive.h"
#include "hal_ive_common.h"
#include "mi_common_datatype.h"
#include "../../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "drv_ive_datatype.h"
#include "mi_ive_datatype.h"
#include "../mi_ive_debug.h"
#include "drv_ive.h"
#include "drv_ive_common.h"

void drv_ive_isr_post_proc(void *pDevData)
{
    ive_dev_data *dev_data = (ive_dev_data *)pDevData;

    CamOsMutexLock(&dev_data->mutex);
    ive_drv_post_process(&dev_data->drv_handle);
    CamOsMutexUnlock(&dev_data->mutex);
}

void drv_ive_isr_pre_proc(ive_dev_data *dev_data)
{
    ive_file_data *file_data = ive_drv_pre_process(&dev_data->drv_handle);

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "isr post process get NULL of file_data!!\n");
        return;
    }

    if (file_data->bUseMiPoll)
    {
        MI_COMMON_WakeUpClient(&file_data->pstPollFile);
    }
    else
    {
        CamOsConditionWakeUpAll(&file_data->wait_queue);
    }
}

void drv_ive_isr(u32 irq, void *data)
{
    ive_dev_data *                dev_data = (ive_dev_data *)data;
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;

    if (ive_drv_isr_handler(irq, &dev_data->drv_handle) == IVE_DRV_STATE_DONE)
    {
        drv_ive_isr_pre_proc(dev_data);
        CamOsAtomicSet(&dev_data->drv_handle.dev_state, IVE_DRV_STATE_READY);
        CamOsWorkQueueAdd(dev_data->work_queue, drv_ive_isr_post_proc, dev_data, 0);

        pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
        if (pstDbgParam)
        {
            pstDbgParam->stDbgStat.u32IsrCnt[E_MI_IVE_ISR_DONE]++;
        }
    }
    else
    {
        pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
        if (pstDbgParam)
        {
            pstDbgParam->stDbgStat.u32IsrCnt[E_MI_IVE_ISR_OTHER]++;
        }
    }
}

void drv_ive_reset_status(ive_file_data *file_data)
{
    ive_dev_data *dev_data = file_data->dev_data;

    IVE_MSG(IVE_MSG_WRN, "Reset HW and request %p\n", file_data);

    CamOsMutexLock(&dev_data->mutex);
    if (file_data->state == IVE_FILE_STATE_IN_QUEUE)
    {
        drv_ive_extract_request_by_chn(&dev_data->drv_handle, file_data);
    }
    else if (file_data->state == IVE_FILE_STATE_PROCESSING)
    {
        ive_drv_reset(&dev_data->drv_handle);
        CamOsAtomicSet(&dev_data->drv_handle.dev_state, IVE_DRV_STATE_READY);
        drv_ive_extract_request(&dev_data->drv_handle);
    }
    file_data->state       = IVE_FILE_STATE_READY;
    file_data->eTaskResult = E_IVE_TASK_INIT;
    ive_drv_post_process(&dev_data->drv_handle);
    CamOsMutexUnlock(&dev_data->mutex);
}
