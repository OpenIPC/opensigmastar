#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "hal_ive_common.h"
#include "iford/hal_ive_reg.h"
#include "iford/hal_ive.h"
#include "mi_common_datatype.h"
#include "drv_ive_datatype.h"
#include "mi_ive_datatype.h"
#include "../mi_ive_debug.h"
#include "drv_ive.h"

static void ive_drv_start(ive_drv_handle *handle, ive_ioc_config *config);

u32 g_u32BurstOutstanding;

void drv_ive_extract_request(ive_drv_handle *handle)
{
    int iVar1;
    void *pvVar2;
    IVE_IOC_TASK_PRIORITY_E IVar3;
    struct CamOsListHead_t *pEntry;

    IVar3 = handle->eDrvPriority;
    if (IVar3 != IVE_IOC_TASK_PRIORITY_MAX)
    {
        iVar1 = CAM_OS_LIST_EMPTY_CAREFUL(handle->request_list + IVar3);
        if (((iVar1 == 0) && (pEntry = handle->request_list[IVar3].pNext, pEntry != NULL)) && (((u32)pEntry[1].pNext[0x4f].pNext & 0xfffffffd) == 0))
        {
            CAM_OS_LIST_DEL(pEntry);
            CamOsMemRelease(pEntry);
            handle->eDrvPriority = IVE_IOC_TASK_PRIORITY_MAX;
            pvVar2 = MI_IVE_DEBUG_GetModDbgParam();
            if (pvVar2 != NULL)
                *(int *)((int)pvVar2 + 0x10) = *(int *)((int)pvVar2 + 0x10) + -1;
        }
    }
}

void drv_ive_extract_request_by_chn(ive_drv_handle *handle, ive_file_data *file_data)
{
    int iVar1;
    void *pvVar2;
    IVE_IOC_TASK_PRIORITY_E IVar3;
    struct CamOsListHead_t *pEntry;

    IVar3 = file_data->ioc_config.eTaskPriority;
    iVar1 = CAM_OS_LIST_EMPTY_CAREFUL(handle->request_list + IVar3);
    if (iVar1 == 0)
    {
        pEntry = handle->request_list[IVar3].pNext;
        while ( 1 )
        {
            if (pEntry == handle->request_list + IVar3)
            {
                CamOsPrintf("[%s, %s] can\'t find req:%p \n","(4)","drv_ive_extract_request_by_chn", file_data);
                return;
            }
            if ((ive_file_data *)pEntry[1].pNext == file_data)
                break;
            pEntry = pEntry->pNext;
        }
        CAM_OS_LIST_DEL(pEntry);
        CamOsMemRelease(pEntry);
        pvVar2 = MI_IVE_DEBUG_GetModDbgParam();
        if (pvVar2 != NULL)
            *(int *)((int)pvVar2 + 0x10) = *(int *)((int)pvVar2 + 0x10) + -1;
    }
}

ive_file_data *drv_ive_get_request(ive_drv_handle *handle)
{
    int iVar1;
    ive_file_data *piVar2;
    struct CamOsListHead_t *head;

    if (handle->eDrvPriority == IVE_IOC_TASK_PRIORITY_MAX)
    {
        head = handle->request_list + 1;
        iVar1 = CAM_OS_LIST_EMPTY_CAREFUL(head);
        if (iVar1 != 0)
        {
            head = handle->request_list;
            iVar1 = CAM_OS_LIST_EMPTY_CAREFUL(head);
            if (iVar1 != 0)
                return NULL;
        }
        if (head == NULL)
            return NULL;
    }
    else
    {
        head = handle->request_list + handle->eDrvPriority;
        if (head == NULL)
            return NULL;
        iVar1 = CAM_OS_LIST_EMPTY_CAREFUL(head);
        if (iVar1 != 0)
            return NULL;
    }
    piVar2 = NULL;
    if (head->pNext != NULL)
        piVar2 = (ive_file_data *)head->pNext[1].pNext;
    return piVar2;
}

static int drv_ive_add_request(ive_drv_handle *handle, ive_file_data *file_data)
{
    struct CamOsListHead_t *pNew;
    int iVar1;
    void *pvVar2;

    pNew = CamOsMemCalloc(1,0xc);
    if (pNew == NULL)
    {
        CamOsPrintf("[%s, %s] alloc req data fail\n","(3)","drv_ive_add_request");
        iVar1 = -1;
    }
    else
    {
        pNew[1].pNext = (struct CamOsListHead_t *)file_data;
        CAM_OS_LIST_ADD_TAIL(pNew,handle->request_list + file_data->ioc_config.eTaskPriority);
        pvVar2 = MI_IVE_DEBUG_GetModDbgParam();
        iVar1 = 0;
        if (pvVar2 != NULL)
        {
            *(int *)((int)pvVar2 + 0x10) = *(int *)((int)pvVar2 + 0x10) + 1;
            iVar1 = 0;
        }
    }
    return iVar1;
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
        IVE_MSG(IVE_MSG_ERR, "op:%d, err w/h, in(%d/%d) out(%d/%d).\n", config->op_type, config->input.width, config->input.height,
                config->output.width, config->output.height);
        return IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT;
    }

    if (eCheckFlag & IVE_CONFIG_WH_CHECK_INPUT)
    {
        if (u16MaxW && u16MaxH && (config->input.width > u16MaxW || config->input.height > u16MaxH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d err w/h (%d/%d), max %d/%d\n", config->op_type, config->input.width, config->input.height, u16MaxW, u16MaxH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
        if (u16MinW && u16MinH && (config->input.width < u16MinW || config->input.height < u16MinH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d err w/h (%d/%d), min %d/%d\n", config->op_type, config->input.width, config->input.height, u16MinW, u16MinH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
    }

    if (eCheckFlag & IVE_CONFIG_WH_CHECK_OUTPUT)
    {
        if (u16MaxW && u16MaxH && (config->output.width > u16MaxW || config->output.height > u16MaxH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d err w/h (%d/%d), max %d/%d\n", config->op_type, config->output.width, config->output.height, u16MaxW, u16MaxH);
            return IVE_IOC_ERROR_WRONG_SIZE;
        }
        if (u16MinW && u16MinH && (config->output.width < u16MinW || config->output.height < u16MinH))
        {
            IVE_MSG(IVE_MSG_ERR, "op:%d err w/h (%d/%d), min %d/%d\n", config->op_type, config->output.width, config->output.height, u16MinW, u16MinH);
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
    IVE_HAL_IRQ_MASK IVar1;
    IVE_DRV_STATE IVar2;

    IVar1 = ive_hal_get_bgblur_irq_check(&handle->hal_handle,IVE_HAL_IRQ_MASK_Y_CNT_HIT_0|IVE_HAL_IRQ_MASK_FRAME_DONE);
    if (IVar1 == 0)
    {
        IVar1 = ive_hal_get_irq_check(&handle->hal_handle,IVE_HAL_IRQ_MASK_FRAME_DONE);
        if (IVar1 == 0)
            goto LAB_600037b4;
        ive_hal_clear_irq(&handle->hal_handle,IVar1);
    }
    else
        ive_hal_clear_bgblur_irq(&handle->hal_handle,IVar1);
    CamOsAtomicSet(&handle->dev_state,2);
LAB_600037b4:
    IVar2 = CamOsAtomicRead(&handle->dev_state);
    return IVar2;
}

void ive_drv_init(ive_drv_handle *handle, ss_phys_addr_t *u64BankBase)
{
    CamOsMemset(handle,0,0x1c0);
    ive_hal_init(&handle->hal_handle,u64BankBase);
    handle->eDrvPriority = IVE_IOC_TASK_PRIORITY_MAX;
    CAM_OS_INIT_LIST_HEAD(handle->request_list);
    CAM_OS_INIT_LIST_HEAD(handle->request_list + 1);
    CamOsAtomicSet(&handle->dev_state,0);
}

void ive_drv_release(ive_drv_handle *handle)
{
}

static void ive_drv_start(ive_drv_handle *handle, ive_ioc_config *config)
{
    ive_hal_sw_reset(&handle->hal_handle);
    ive_hal_set_operation(&handle->hal_handle,config->op_type);
    ive_drv_set_images(handle,config);
    ive_hal_set_burst(&handle->hal_handle);
    ive_hal_set_op_params(&handle->hal_handle,config);
    ive_hal_clear_irq(&handle->hal_handle,IVE_HAL_IRQ_MASK_ALL);
    ive_hal_set_irq_mask(&handle->hal_handle,IVE_HAL_IRQ_MASK_FRAME_DONE);
    ive_hal_padding_mode_set(&handle->hal_handle,2);
    ive_hal_mcm_busy_on_off(&handle->hal_handle,1);
    ive_hal_start(&handle->hal_handle);
}

static void ive_drv_start_bgblur(ive_drv_handle *handle, ive_ioc_config *config)
{
    ive_hal_sw_reset(&handle->hal_handle);
    ive_hal_set_bgblur_images(&handle->hal_handle,config);
    ive_hal_set_burst(&handle->hal_handle);
    ive_hal_set_coeff_bgblur(&handle->hal_handle,&config->coeff_bgblur);
    ive_hal_clear_bgblur_irq(&handle->hal_handle,IVE_HAL_IRQ_MASK_Y_CNT_HIT_0|IVE_HAL_IRQ_MASK_FRAME_DONE);
    ive_hal_set_bgblur_irq_mask(&handle->hal_handle,IVE_HAL_IRQ_MASK_Y_CNT_HIT_0|IVE_HAL_IRQ_MASK_FRAME_DONE);
    ive_hal_bgblur_mcm_busy_on_off(&handle->hal_handle,1);
    ive_hal_start_bgblur(&handle->hal_handle);
}

IVE_IOC_ERROR ive_drv_process(ive_drv_handle *handle, ive_file_data *file_data)
{
    IVE_IOC_ERROR IVar1;
    int iVar2;
    int iVar3;
    ive_file_data *piVar4;
    void *pvVar5;
    ive_dev_data *piVar6;
    CamOsMutex_t *p0;

    piVar6 = file_data->dev_data;
    IVar1 = drv_ive_check_config(&file_data->ioc_config);
    if (IVar1 != IVE_IOC_ERROR_NONE)
        return IVar1;
    p0 = &piVar6->mutex;
    CamOsMutexLock(p0);
    iVar2 = CamOsAtomicRead(&handle->dev_state);
    if (iVar2 == 0)
        drv_ive_extract_request(&file_data->dev_data->drv_handle);
    iVar3 = drv_ive_add_request(handle,file_data);
    if (iVar3 == 0)
    {
        file_data->state = IVE_FILE_STATE_IN_QUEUE;
        if (iVar2 != 0)
        {
            IVar1 = IVE_IOC_ERROR_BUSY;
            goto LAB_600038b6;
        }
        piVar4 = drv_ive_get_request(handle);
        if ((piVar4 != NULL) && (piVar4->state == IVE_FILE_STATE_IN_QUEUE))
        {
            piVar4->state = IVE_FILE_STATE_PROCESSING;
            CamOsAtomicSet(&handle->dev_state,1);
            handle->eDrvPriority = piVar4->ioc_config.eTaskPriority;
            if (piVar4->ioc_config.op_type == IVE_IOC_OP_TYPE_BGBLUR)
            {
                ive_drv_start_bgblur(handle,&piVar4->ioc_config);
            }
            else
                ive_drv_start(handle,&piVar4->ioc_config);
            pvVar5 = MI_IVE_DEBUG_GetModDbgParam();
            IVar1 = IVE_IOC_ERROR_NONE;
            if (pvVar5 != NULL)
                *(int *)((int)pvVar5 + 0x14) = *(int *)((int)pvVar5 + 0x14) + 1;
            goto LAB_600038b6;
        }
        CamOsPrintf("[%s, %s] no IN_Q req in list head\n","(3)","ive_drv_process");
    }
    IVar1 = IVE_IOC_ERROR_MEMROY_FAILURE;
LAB_600038b6:
    CamOsMutexUnlock(p0);
    return IVar1;
}

void ive_drv_post_process(ive_drv_handle *handle)
{
    int iVar1;
    ive_file_data *piVar2;
    void *pvVar3;

    iVar1 = CamOsAtomicRead(&handle->dev_state);
    if (iVar1 == 0)
    {
        drv_ive_extract_request(handle);
        piVar2 = drv_ive_get_request(handle);
        if ((piVar2 != NULL) && (piVar2->state == IVE_FILE_STATE_IN_QUEUE))
        {
            piVar2->state = IVE_FILE_STATE_PROCESSING;
            piVar2->eTaskResult = E_IVE_TASK_INIT;
            CamOsAtomicSet(&handle->dev_state,1);
            handle->eDrvPriority = piVar2->ioc_config.eTaskPriority;
            if (piVar2->ioc_config.op_type == IVE_IOC_OP_TYPE_BGBLUR)
            {
                ive_drv_start_bgblur(handle,&piVar2->ioc_config);
            }
            else
                ive_drv_start(handle,&piVar2->ioc_config);
            pvVar3 = MI_IVE_DEBUG_GetModDbgParam();
            if (pvVar3 != NULL)
                *(int *)((int)pvVar3 + 0x14) = *(int *)((int)pvVar3 + 0x14) + 1;
        }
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
    ive_hal_set_irq_mask(&handle->hal_handle,0);
    ive_hal_set_bgblur_irq_mask(&handle->hal_handle,0);
    ive_hal_sw_reset(&handle->hal_handle);
}

