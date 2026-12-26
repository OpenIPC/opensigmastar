#include "cam_os_wrapper.h"
#include "drv_ive.h"
#include "drv_ive_common.h"
#include "drv_ive_datatype.h"
#include "drv_ive_st.h"
#include "ive_macros.h"
#include "mi_common_datatype.h"
#include "mi_ive_datatype.h"
#include "mi_ive_debug.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_proc_fs_internal.h"

static void _DRV_IVE_COMMON_IsrPostProc(void *pDevData)
{
    DRV_IVE_DEV_DATA *          pstDevData = pDevData;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    CamOsMutexLock(&pstDevData->mutex);
    CamOsAtomicDecReturn(&pstDevData->stWorkCnt);

    pstPtr = MI_IVE_DEBUG_GetModDbgParam();
    if (pstPtr)
    {
        CamOsAtomicDecReturn(&pstPtr->stDbgStat.stWorkCnt);
    }

    DRV_IVE_PostProcess(&pstDevData->drv_handle);
    CamOsMutexUnlock(&pstDevData->mutex);
}

static void _DRV_IVE_COMMON_IsrPreProc(DRV_IVE_DEV_DATA *dev_data)
{
    DRV_IVE_FILE_DATA *pstFileData = DRV_IVE_PreProcess(&dev_data->drv_handle);

    if (!pstFileData)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL req\n");
        CamOsAtomicSet(&dev_data->drv_handle.dev_state, E_DRV_IVE_STATE_READY);
        return;
    }

    CamOsSmpMemoryBarrier();
    CamOsAtomicSet(&dev_data->drv_handle.dev_state, E_DRV_IVE_STATE_READY);

    if (pstFileData->bUseMiPoll)
    {
        MI_COMMON_WakeUpClient(&pstFileData->pstPollFile);
    }
    else
    {
        CamOsConditionWakeUpAll(&pstFileData->wait_queue);
    }
}

void DRV_IVE_COMMON_TryAddWork(DRV_IVE_DEV_DATA *dev_data)
{
    if (CamOsAtomicRead(&dev_data->stWorkCnt) <= 0)
    {
        if (!CamOsWorkQueueAdd(dev_data->work_queue, _DRV_IVE_COMMON_IsrPostProc, dev_data, 0))
        {
            MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

            CamOsAtomicAddReturn(&dev_data->stWorkCnt, 1);
            pstPtr = MI_IVE_DEBUG_GetModDbgParam();
            if (pstPtr)
            {
                CamOsAtomicIncReturn(&pstPtr->stDbgStat.stWorkCnt);
            }
        }
        else
        {
            CamOsPrintf("add work failed, work cnt=%d\n", CamOsAtomicRead(&dev_data->stWorkCnt));
        }
    }
}

void DRV_IVE_COMMON_Isr(u32 irq, void *data)
{
    DRV_IVE_DEV_DATA *          pstDevData = data;
    DRV_IVE_STATE_e             state      = DRV_IVE_IsrHandler(irq, &pstDevData->drv_handle);
    MI_IVE_IsrType_e            eIsrType;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    if (state == E_DRV_IVE_STATE_DONE)
    {
        _DRV_IVE_COMMON_IsrPreProc(pstDevData);
        DRV_IVE_COMMON_TryAddWork(pstDevData);
        eIsrType = E_MI_IVE_ISR_DONE;
    }
    else
    {
        eIsrType = E_MI_IVE_ISR_OTHER;
    }

    pstPtr = MI_IVE_DEBUG_GetModDbgParam();
    if (pstPtr)
    {
        pstPtr->stDbgStat.u32IsrCnt[eIsrType]++;
    }
}

void DRV_IVE_COMMON_DrvIveResetStatus(DRV_IVE_FILE_DATA *file_data)
{
    DRV_IVE_DEV_DATA *pstDevData = file_data->dev_data;
    DRV_IVE_HANDLE *  handle     = &pstDevData->drv_handle;

    IVE_MSG(IVE_MSG_WRN, "Reset HW, req %p, handle:%d\n", file_data, file_data->ive_handle);

    CamOsMutexLock(&pstDevData->mutex);
    if (file_data->state == E_DRV_IVE_FILE_STATE_IN_QUEUE)
    {
        DRV_IVE_ExtractRequestByChn(handle, file_data);
    }
    else if (file_data->state == E_DRV_IVE_FILE_STATE_PROCESSING)
    {
        DRV_IVE_Reset(handle);
        CamOsAtomicSet(&handle->dev_state, E_DRV_IVE_STATE_READY);
        DRV_IVE_ExtractRequest(handle);
    }

    file_data->state       = E_DRV_IVE_FILE_STATE_READY;
    file_data->eTaskResult = E_DRV_IVE_TASK_INIT;
    DRV_IVE_PostProcess(handle);
    CamOsMutexUnlock(&pstDevData->mutex);
}
