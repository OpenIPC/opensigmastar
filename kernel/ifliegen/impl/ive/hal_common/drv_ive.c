#include "cam_os_wrapper.h"
#include "drv_ive.h"
#include "drv_ive_datatype.h"
#include "drv_ive_st.h"
#include "hal_ive.h"
#include "hal_ive_common.h"
#include "ive_macros.h"
#include "mi_common_datatype.h"
#include "mi_ive_datatype.h"
#include "mi_ive_debug.h"

void DRV_IVE_ExtractRequest(DRV_IVE_HANDLE *handle)
{
    struct CamOsListHead_t *    pstRequestList = &handle->request_list;
    DRV_IVE_REQUEST_DATA *      pstListData;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    if (CAM_OS_LIST_EMPTY_CAREFUL(pstRequestList))
    {
        return;
    }

    pstListData = CAM_OS_LIST_FIRST_ENTRY(pstRequestList, DRV_IVE_REQUEST_DATA, list);
    if (pstListData
        && (pstListData->file_data->state == E_DRV_IVE_FILE_STATE_READY || pstListData->file_data->state == E_DRV_IVE_FILE_STATE_DONE))
    {
        CAM_OS_LIST_DEL(&pstListData->list);
        CamOsMemRelease(pstListData);

        pstPtr = MI_IVE_DEBUG_GetModDbgParam();
        if (pstPtr)
        {
            pstPtr->stDbgStat.u32TaskCnt--;
        }
    }
}

void DRV_IVE_ExtractRequestByChn(DRV_IVE_HANDLE *handle, DRV_IVE_FILE_DATA *file_data)
{
    struct CamOsListHead_t *    pstRequestList = &handle->request_list;
    DRV_IVE_REQUEST_DATA *      pstListData;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    if (CAM_OS_LIST_EMPTY_CAREFUL(pstRequestList))
    {
        return;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstListData, pstRequestList, list)
    {
        if (pstListData->file_data == file_data)
        {
            break;
        }
    }

    if (&pstListData->list != pstRequestList)
    {
        CAM_OS_LIST_DEL(&pstListData->list);
        CamOsMemRelease(pstListData);

        pstPtr = MI_IVE_DEBUG_GetModDbgParam();
        if (pstPtr)
        {
            pstPtr->stDbgStat.u32TaskCnt--;
        }
    }
}

DRV_IVE_FILE_DATA *DRV_IVE_GetRequest(DRV_IVE_HANDLE *handle)
{
    struct CamOsListHead_t *pstRequestList = &handle->request_list;
    DRV_IVE_REQUEST_DATA *  pstListData;

    if (!pstRequestList || CAM_OS_LIST_EMPTY_CAREFUL(pstRequestList))
    {
        return NULL;
    }

    pstListData = CAM_OS_LIST_FIRST_ENTRY(pstRequestList, DRV_IVE_REQUEST_DATA, list);
    if (pstListData)
    {
        return pstListData->file_data;
    }
    return NULL;
}

static int _DRV_IVE_AddRequest(DRV_IVE_HANDLE *handle, DRV_IVE_FILE_DATA *file_data)
{
    DRV_IVE_REQUEST_DATA *      pstListData;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    pstListData = CamOsMemCalloc(1, sizeof(DRV_IVE_REQUEST_DATA));
    if (!pstListData)
    {
        IVE_MSG(IVE_MSG_ERR, "alloc req data fail\n");
        return -1;
    }

    pstListData->file_data = file_data;
    CAM_OS_LIST_ADD_TAIL(&pstListData->list, &handle->request_list);

    pstPtr = MI_IVE_DEBUG_GetModDbgParam();
    if (pstPtr)
    {
        pstPtr->stDbgStat.u32TaskCnt++;
    }
    return 0;
}

static DRV_IVE_IOC_ERROR_e _DRV_IVE_CheckConfig(DRV_IVE_IOC_CONFIG *config)
{
    HAL_IVE_RET_e             eRet;
    HAL_IVE_CONFIG_WH_CHECK_e eCheckFlag  = E_HAL_IVE_CONFIG_WH_CHECK_NONE;
    u16                       u16MaxWidth = 0, u16MaxHeight = 0;
    u16                       u16MinWidth = 0, u16MinHeight = 0;

    eRet = HAL_IVE_GetCheckParams(config->op_type, &eCheckFlag, &u16MaxWidth, &u16MaxHeight, &u16MinWidth, &u16MinHeight);
    if (eRet != E_HAL_IVE_SUCCESS)
    {
        return E_DRV_IVE_IOC_ERROR_PROC_CONFIG;
    }

    if ((eCheckFlag & E_HAL_IVE_CONFIG_WH_CHECK_MATCH)
        && (config->input.width != config->output.width || config->input.height != config->output.height))
    {
        IVE_MSG(IVE_MSG_ERR, "op:%d, err w/h, in(%d/%d) out(%d/%d).\n", config->op_type, config->input.width, config->input.height,
                config->output.width, config->output.height);
        return E_DRV_IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT;
    }

#define IVE_CHECK_IMAGE_SIZE(image)                                                                                      \
    do                                                                                                                   \
    {                                                                                                                    \
        if (u16MaxWidth && u16MaxHeight && ((image).width > u16MaxWidth || (image).height > u16MaxHeight))               \
        {                                                                                                                \
            IVE_MSG(IVE_MSG_ERR, "op:%d err w/h (%d/%d), max %d/%d\n", config->op_type, (image).width, (image).height, \
                    u16MaxWidth, u16MaxHeight);                                                                          \
            return E_DRV_IVE_IOC_ERROR_WRONG_SIZE;                                                                       \
        }                                                                                                                \
        if (u16MinWidth && u16MinHeight && ((image).width < u16MinWidth || (image).height < u16MinHeight))               \
        {                                                                                                                \
            IVE_MSG(IVE_MSG_ERR, "op:%d err w/h (%d/%d), min %d/%d\n", config->op_type, (image).width, (image).height, \
                    u16MinWidth, u16MinHeight);                                                                          \
            return E_DRV_IVE_IOC_ERROR_WRONG_SIZE;                                                                       \
        }                                                                                                                \
    } while (0)

    if (eCheckFlag & E_HAL_IVE_CONFIG_WH_CHECK_INPUT)
    {
        IVE_CHECK_IMAGE_SIZE(config->input);
    }

    if (eCheckFlag & E_HAL_IVE_CONFIG_WH_CHECK_OUTPUT)
    {
        IVE_CHECK_IMAGE_SIZE(config->output);
    }
    return E_DRV_IVE_IOC_ERROR_NONE;
}

static void _DRV_IVE_SetImages(DRV_IVE_HANDLE *handle, DRV_IVE_IOC_CONFIG *config)
{
    HAL_IVE_SetImages(&handle->hal_handle, config);
}

DRV_IVE_STATE_e DRV_IVE_IsrHandler(int irq, DRV_IVE_HANDLE *handle)
{
    HAL_IVE_IRQ_MASK_e eRetIrqMask;

    eRetIrqMask = HAL_IVE_GetIrqCheck(&handle->hal_handle, E_HAL_IVE_IRQ_MASK_FRAME_DONE);
    if (eRetIrqMask)
    {
        HAL_IVE_ClearIrq(&handle->hal_handle, eRetIrqMask);
        CamOsAtomicSet(&handle->dev_state, E_DRV_IVE_STATE_DONE);
    }
    return CamOsAtomicRead(&handle->dev_state);
}

void DRV_IVE_Init(DRV_IVE_HANDLE *handle, ss_phys_addr_t *u64BankBase)
{
    CamOsMemset(handle, 0, sizeof(DRV_IVE_HANDLE));
    HAL_IVE_Init(&handle->hal_handle, u64BankBase);
    CAM_OS_INIT_LIST_HEAD(&handle->request_list);
    CamOsAtomicSet(&handle->dev_state, E_DRV_IVE_STATE_READY);
}

void DRV_IVE_Release(DRV_IVE_HANDLE *handle)
{
}

static void _DRV_IVE_Start(DRV_IVE_HANDLE *handle, DRV_IVE_IOC_CONFIG *config)
{
    HAL_IVE_SwReset(&handle->hal_handle, 1);
    HAL_IVE_SetOperation(&handle->hal_handle, config->op_type);
    _DRV_IVE_SetImages(handle, config);
    HAL_IVE_SetBurst(&handle->hal_handle);
    HAL_IVE_SetOpParams(&handle->hal_handle, config);
    HAL_IVE_ClearIrq(&handle->hal_handle, E_HAL_IVE_IRQ_MASK_ALL);
    HAL_IVE_SetIrqMask(&handle->hal_handle, E_HAL_IVE_IRQ_MASK_FRAME_DONE);
    HAL_IVE_PaddingModeSet(&handle->hal_handle, 2);
    HAL_IVE_McmBusyOnOff(&handle->hal_handle, 1);
    HAL_IVE_Start(&handle->hal_handle);
}

DRV_IVE_IOC_ERROR_e DRV_IVE_Process(DRV_IVE_HANDLE *handle, DRV_IVE_FILE_DATA *file_data)
{
    char                        bDeviceReady = 0;
    DRV_IVE_IOC_ERROR_e         eRet;
    CamOsMutex_t *              pstMutex = &file_data->dev_data->mutex;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    eRet = _DRV_IVE_CheckConfig(&file_data->ioc_config);
    if (eRet != E_DRV_IVE_IOC_ERROR_NONE)
    {
        return eRet;
    }

    CamOsMutexLock(pstMutex);
    if (CamOsAtomicRead(&handle->dev_state) == E_DRV_IVE_STATE_READY)
    {
        bDeviceReady = 1;
        DRV_IVE_ExtractRequest(&file_data->dev_data->drv_handle);
    }

    if (_DRV_IVE_AddRequest(handle, file_data))
    {
        eRet = E_DRV_IVE_IOC_ERROR_MEMROY_FAILURE;
        goto EXIT;
    }
    file_data->state = E_DRV_IVE_FILE_STATE_IN_QUEUE;

    if (!bDeviceReady)
    {
        goto EXIT;
    }

    file_data = DRV_IVE_GetRequest(handle);
    if (!file_data || file_data->state != E_DRV_IVE_FILE_STATE_IN_QUEUE)
    {
        IVE_MSG(IVE_MSG_ERR, "no IN_Q req in list head\n");
        if (file_data)
        {
            IVE_MSG(IVE_MSG_ERR, "unexpected error state=%d\n", file_data->state);
        }
        else
        {
            IVE_MSG(IVE_MSG_ERR, "file_data is NULL\n");
        }
        eRet = E_DRV_IVE_IOC_ERROR_MEMROY_FAILURE;
        goto EXIT;
    }

    file_data->state = E_DRV_IVE_FILE_STATE_PROCESSING;
    CamOsAtomicSet(&handle->dev_state, E_DRV_IVE_STATE_PROCESSING);
    _DRV_IVE_Start(handle, &file_data->ioc_config);

    pstPtr = MI_IVE_DEBUG_GetModDbgParam();
    if (pstPtr)
    {
        pstPtr->stDbgStat.u32FireCnt++;
    }

EXIT:
    CamOsMutexUnlock(pstMutex);
    return eRet;
}

void DRV_IVE_PostProcess(DRV_IVE_HANDLE *handle)
{
    if (CamOsAtomicRead(&handle->dev_state) == E_DRV_IVE_STATE_READY)
    {
        DRV_IVE_FILE_DATA *         pstNextFileData;
        MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

        DRV_IVE_ExtractRequest(handle);

        pstNextFileData = DRV_IVE_GetRequest(handle);
        if (pstNextFileData && pstNextFileData->state == E_DRV_IVE_FILE_STATE_IN_QUEUE)
        {
            pstNextFileData->state       = E_DRV_IVE_FILE_STATE_PROCESSING;
            pstNextFileData->eTaskResult = E_DRV_IVE_TASK_INIT;
            CamOsAtomicSet(&handle->dev_state, E_DRV_IVE_STATE_PROCESSING);
            _DRV_IVE_Start(handle, &pstNextFileData->ioc_config);

            pstPtr = MI_IVE_DEBUG_GetModDbgParam();
            if (pstPtr)
            {
                pstPtr->stDbgStat.u32FireCnt++;
            }
        }
    }
}

DRV_IVE_FILE_DATA *DRV_IVE_PreProcess(DRV_IVE_HANDLE *handle)
{
    DRV_IVE_FILE_DATA *pstPreviousFileData;

    pstPreviousFileData = DRV_IVE_GetRequest(handle);
    if (pstPreviousFileData)
    {
        if (CamOsAtomicRead(&handle->dev_state) == E_DRV_IVE_STATE_DONE)
        {
            pstPreviousFileData->state       = E_DRV_IVE_FILE_STATE_DONE;
            pstPreviousFileData->eTaskResult = E_DRV_IVE_TASK_SUCCESS;
        }
        else
        {
            pstPreviousFileData->eTaskResult = E_DRV_IVE_TASK_FAILED;
        }
    }
    return pstPreviousFileData;
}

void DRV_IVE_Reset(DRV_IVE_HANDLE *handle)
{
    HAL_IVE_SetIrqMask(&handle->hal_handle, 0);
    HAL_IVE_SwReset(&handle->hal_handle, 1);
}

void DRV_IVE_DebugRegDump(DRV_IVE_FILE_DATA *file_data)
{
    DRV_IVE_DEV_DATA *pstDevData = file_data->dev_data;
    DRV_IVE_HANDLE *  handle     = &pstDevData->drv_handle;

    HAL_IVE_DebugRegDump(&handle->hal_handle);
}
