#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "hal_ive_common.h"
#include "ifado/hal_ive_reg.h"
#include "ifado/hal_ive.h"
#include "mi_common_datatype.h"
#include "drv_ive_datatype.h"
#include "mi_ive_datatype.h"
#include "../mi_ive_debug.h"
#include "drv_ive.h"

ive_file_data *drv_ive_extract_request(ive_drv_handle *handle)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;
    struct CamOsListHead_t *    head      = &handle->request_list[0];
    ive_file_data *             file_data = NULL;
    ive_request_data *          request;

    if (!CAM_OS_LIST_EMPTY_CAREFUL(head))
    {
        request = CAM_OS_LIST_FIRST_ENTRY(head, ive_request_data, list);
        if (request && (request->file_data->state == IVE_FILE_STATE_READY || request->file_data->state == IVE_FILE_STATE_DONE))
        {
            CAM_OS_LIST_DEL(&request->list);
            file_data = request->file_data;
            CamOsMemRelease(request);

            pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
            if (pstDbgParam)
            {
                pstDbgParam->stDbgStat.u32TaskCnt--;
            }
        }
    }
    return file_data;
}

void drv_ive_extract_request_by_chn(ive_drv_handle *handle, ive_file_data *file_data)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;
    struct CamOsListHead_t *    head = &handle->request_list[0];
    struct CamOsListHead_t *    pos;
    ive_request_data *          request;

    if (CAM_OS_LIST_EMPTY_CAREFUL(head))
    {
        return;
    }

    CAM_OS_LIST_FOR_EACH(pos, head)
    {
        request = CAM_OS_LIST_ENTRY(pos, ive_request_data, list);
        if (request->file_data == file_data)
        {
            CAM_OS_LIST_DEL(&request->list);
            CamOsMemRelease(request);

            pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
            if (pstDbgParam)
            {
                pstDbgParam->stDbgStat.u32TaskCnt--;
            }
            return;
        }
    }
    IVE_MSG(IVE_MSG_WRN, "can't find indicated request:%p \n", file_data);
}

ive_file_data *drv_ive_get_request(ive_drv_handle *handle)
{
    struct CamOsListHead_t *head = &handle->request_list[0];
    ive_request_data *      request;

    if (!head || CAM_OS_LIST_EMPTY_CAREFUL(head))
    {
        return NULL;
    }

    request = CAM_OS_LIST_FIRST_ENTRY(head, ive_request_data, list);
    return request ? request->file_data : NULL;
}

static int drv_ive_add_request(ive_drv_handle *handle, ive_file_data *file_data)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;
    ive_request_data *          request;

    request = CamOsMemCalloc(1, sizeof(ive_request_data));
    if (!request)
    {
        IVE_MSG(IVE_MSG_ERR, "%s:can't create list data\n", __FUNCTION__);
        return -1;
    }

    request->file_data = file_data;
    CAM_OS_LIST_ADD_TAIL(&request->list, &handle->request_list[0]);

    pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
    if (pstDbgParam)
    {
        pstDbgParam->stDbgStat.u32TaskCnt++;
    }
    return 0;
}

static IVE_IOC_ERROR drv_ive_check_config(ive_ioc_config *config)
{
    IVE_CONFIG_WH_CHECK_E eCheckFlag = IVE_CONFIG_WH_CHECK_NONE;
    u16                   u16MaxW    = 0;
    u16                   u16MaxH    = 0;
    u16                   u16MinW    = 0;
    u16                   u16MinH    = 0;

    if (ive_hal_get_check_params(config->op_type, &eCheckFlag, &u16MaxW, &u16MaxH, &u16MinW, &u16MinH) != IVE_HAL_SUCCESS)
    {
        return IVE_IOC_ERROR_PROC_CONFIG;
    }

    if ((eCheckFlag & IVE_CONFIG_WH_CHECK_MATCH) && (config->input.width != config->output.width || config->input.height != config->output.height))
    {
        IVE_MSG(IVE_MSG_ERR, "op:%d, w/h mismatch, in(%d/%d) out(%d/%d).\n", config->op_type, config->input.width, config->input.height,
                config->output.width, config->output.height);
        return IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT;
    }

    if (eCheckFlag & IVE_CONFIG_WH_CHECK_INPUT)
    {
        if (u16MaxW && u16MaxH && (config->input.width > u16MaxW || config->input.height > u16MaxH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d invalid w/h (%d/%d), max %d/%d\n", config->op_type, config->input.width, config->input.height, u16MaxW, u16MaxH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
        if (u16MinW && u16MinH && (config->input.width < u16MinW || config->input.height < u16MinH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d invalid w/h (%d/%d), min %d/%d\n", config->op_type, config->input.width, config->input.height, u16MinW, u16MinH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
    }

    if (eCheckFlag & IVE_CONFIG_WH_CHECK_OUTPUT)
    {
        if (u16MaxW && u16MaxH && (config->output.width > u16MaxW || config->output.height > u16MaxH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d invalid w/h (%d/%d), max %d/%d\n", config->op_type, config->output.width, config->output.height, u16MaxW, u16MaxH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
        if (u16MinW && u16MinH && (config->output.width < u16MinW || config->output.height < u16MinH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d invalid w/h (%d/%d), min %d/%d\n", config->op_type, config->output.width, config->output.height, u16MinW, u16MinH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
    }
    return IVE_IOC_ERROR_NONE;
}

static void ive_drv_set_images(ive_drv_handle *handle, ive_ioc_config *config)
{
    ive_hal_set_images(&handle->hal_handle, config);
}

IVE_DRV_STATE ive_drv_isr_handler(int irq, ive_drv_handle *handle)
{
    IVE_HAL_IRQ_MASK mask = ive_hal_get_irq_check(&handle->hal_handle, IVE_HAL_IRQ_MASK_FRAME_DONE);

    if (mask)
    {
        ive_hal_clear_irq(&handle->hal_handle, mask);
        CamOsAtomicSet(&handle->dev_state, IVE_DRV_STATE_DONE);
    }
    return CamOsAtomicRead(&handle->dev_state);
}

int ive_drv_init(ive_drv_handle *handle, ss_phys_addr_t *u64BankBase)
{
    CamOsMemset(handle, 0, sizeof(ive_drv_handle));
    ive_hal_init(&handle->hal_handle, u64BankBase);
    CAM_OS_INIT_LIST_HEAD(&handle->request_list[0]);
    CamOsAtomicSet(&handle->dev_state, IVE_DRV_STATE_READY);
    return 0;
}

void ive_drv_release(ive_drv_handle *handle)
{
}

static void ive_drv_start(ive_drv_handle *handle, ive_ioc_config *config)
{
    ive_hal_sw_reset(&handle->hal_handle, 0);
    ive_hal_set_operation(&handle->hal_handle, config->op_type);
    ive_drv_set_images(handle, config);
    ive_hal_set_burst(&handle->hal_handle);
    ive_hal_set_op_params(&handle->hal_handle, config);
    ive_hal_clear_irq(&handle->hal_handle, IVE_HAL_IRQ_MASK_ALL);
    ive_hal_set_irq_mask(&handle->hal_handle, IVE_HAL_IRQ_MASK_FRAME_DONE);
    ive_hal_padding_mode_set(&handle->hal_handle, 2);
    ive_hal_mcm_busy_on_off(&handle->hal_handle, 1);
    ive_hal_start(&handle->hal_handle);
}

IVE_IOC_ERROR ive_drv_process(ive_drv_handle *handle, ive_file_data *file_data)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;
    ive_dev_data *              dev_data = file_data->dev_data;
    ive_file_data *             cur_file;
    IVE_IOC_ERROR               ret;
    u8                          bIdle = 0;

    ret = drv_ive_check_config(&file_data->ioc_config);
    if (ret != IVE_IOC_ERROR_NONE)
    {
        return ret;
    }

    CamOsMutexLock(&dev_data->mutex);
    if (CamOsAtomicRead(&handle->dev_state) == IVE_DRV_STATE_READY)
    {
        bIdle = 1;
        drv_ive_extract_request(&file_data->dev_data->drv_handle);
    }

    if (drv_ive_add_request(handle, file_data))
    {
        IVE_MSG(IVE_MSG_ERR, "Add request fail, file_data:0x%p!\n", file_data);
        ret = IVE_IOC_ERROR_MEMROY_FAILURE;
        goto EXIT;
    }
    file_data->state = IVE_FILE_STATE_IN_QUEUE;

    if (bIdle)
    {
        cur_file = drv_ive_get_request(handle);
        if (!cur_file || cur_file->state != IVE_FILE_STATE_IN_QUEUE)
        {
            IVE_MSG(IVE_MSG_ERR, "do not have IN_QUEUE request in list head\n");
            ret = IVE_IOC_ERROR_MEMROY_FAILURE;
            goto EXIT;
        }

        cur_file->state = IVE_FILE_STATE_PROCESSING;
        CamOsAtomicSet(&handle->dev_state, IVE_DRV_STATE_PROCESSING);
        ive_drv_start(handle, &cur_file->ioc_config);

        pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
        if (pstDbgParam)
        {
            pstDbgParam->stDbgStat.u32FireCnt++;
        }
    }

EXIT:
    CamOsMutexUnlock(&dev_data->mutex);
    return ret;
}

void ive_drv_post_process(ive_drv_handle *handle)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;
    ive_file_data *             file_data;

    if (CamOsAtomicRead(&handle->dev_state) != IVE_DRV_STATE_READY)
    {
        return;
    }

    drv_ive_extract_request(handle);
    file_data = drv_ive_get_request(handle);
    if (!file_data || file_data->state != IVE_FILE_STATE_IN_QUEUE)
    {
        return;
    }

    file_data->state       = IVE_FILE_STATE_PROCESSING;
    file_data->eTaskResult = E_IVE_TASK_INIT;
    CamOsAtomicSet(&handle->dev_state, IVE_DRV_STATE_PROCESSING);
    ive_drv_start(handle, &file_data->ioc_config);

    pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
    if (pstDbgParam)
    {
        pstDbgParam->stDbgStat.u32FireCnt++;
    }
}

ive_file_data *ive_drv_pre_process(ive_drv_handle *handle)
{
    ive_file_data *file_data = drv_ive_get_request(handle);

    if (file_data)
    {
        if (CamOsAtomicRead(&handle->dev_state) == IVE_DRV_STATE_DONE)
        {
            file_data->state       = IVE_FILE_STATE_DONE;
            file_data->eTaskResult = E_IVE_TASK_SUCCESS;
        }
        else
        {
            file_data->eTaskResult = E_IVE_TASK_FAILED;
        }
    }
    return file_data;
}

void ive_drv_reset(ive_drv_handle *handle)
{
    ive_hal_set_irq_mask(&handle->hal_handle, 0);
    ive_hal_sw_reset(&handle->hal_handle, 0);
}
