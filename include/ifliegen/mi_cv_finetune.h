#ifndef __MI_CV_FINETUNE_H__
#define __MI_CV_FINETUNE_H__

typedef void *MI_CV_FINETUNE_Handle_t;

typedef unsigned long long MI_CV_FINETUNE_PhyAddr_t;

typedef enum MI_CV_FINETUNE_BufType_e
{
    E_MI_CV_FINETUNE_BUFTYPE_NONCONTINUED,
    E_MI_CV_FINETUNE_BUFTYPE_CONTINUED,
} MI_CV_FINETUNE_BufType_e;

typedef enum MI_CV_FINETUNE_RetCode_e
{
    E_MI_CV_FINETUNE_SUCCESS,
    E_MI_CV_FINETUNE_ERR_INVALID_PARA,
    E_MI_CV_FINETUNE_ERROR,
    E_MI_CV_FINETUNE_ERR_VERSION_ERR,
    E_MI_CV_FINETUNE_ERR_PATH_INCORRECT,
} MI_CV_FINETUNE_RetCode_e;

typedef struct MI_CV_FINETUNE_BufBlock_t
{
    void *pBufAddr;
    unsigned int u32BufSz;
    MI_CV_FINETUNE_BufType_e eBufType;
} MI_CV_FINETUNE_BufBlock_t;

typedef MI_CV_FINETUNE_RetCode_e (*MI_CV_FINETUNE_MemHandler)(MI_CV_FINETUNE_BufBlock_t *, void *);

typedef struct MI_CV_FINETUNE_CallBack_t
{
    MI_CV_FINETUNE_MemHandler pfnTUNEMalloc;
    MI_CV_FINETUNE_MemHandler pfnTUNEFree;
    MI_CV_FINETUNE_MemHandler pfnTUNEFlush;
    void *pMemHandle;
} MI_CV_FINETUNE_CallBack_t;

typedef enum MI_CV_FINETUNE_Status_e
{
    E_MI_CV_FINETUNE_STATUS_NEED_IMAGE,
    E_MI_CV_FINETUNE_STATUS_NEED_TUNE,
    E_MI_CV_FINETUNE_STATUS_NONEED_TUNE,
    E_MI_CV_FINETUNE_STATUS_NEED_UPDATE,
    E_MI_CV_FINETUNE_STATUS_NONEED_UPDATE,
} MI_CV_FINETUNE_Status_e;

typedef struct
{
    void *pData;
    unsigned int u32Stride;
    unsigned int u32Width;
    unsigned int u32Height;
} MI_CV_FINETUNE_Image_t;

typedef struct MI_CV_FINETUNE_SensorInfo_t
{
    unsigned int u32ISO;
} MI_CV_FINETUNE_SensorInfo_t;

#ifdef __cplusplus
extern "C" {
#endif

MI_CV_FINETUNE_RetCode_e MI_CV_FINETUNE_Init(MI_CV_FINETUNE_Handle_t *pstHandle,
                                             MI_CV_FINETUNE_CallBack_t *pstCallBack);
MI_CV_FINETUNE_RetCode_e MI_CV_FINETUNE_LoadParam(MI_CV_FINETUNE_Handle_t stHandle, void *pInJsonBuf);
MI_CV_FINETUNE_RetCode_e MI_CV_FINETUNE_QueryStatus(MI_CV_FINETUNE_Handle_t stHandle, MI_CV_FINETUNE_Image_t *pstImg,
                                                    MI_CV_FINETUNE_SensorInfo_t *pstSensorInfo,
                                                    MI_CV_FINETUNE_Status_e *peStatus);
MI_CV_FINETUNE_RetCode_e MI_CV_FINETUNE_Process(MI_CV_FINETUNE_Handle_t stHandle, MI_CV_FINETUNE_Image_t *pstImg,
                                                MI_CV_FINETUNE_Status_e *peStatus, void **pOutJsonBuf);
MI_CV_FINETUNE_RetCode_e MI_CV_FINETUNE_Deinit(MI_CV_FINETUNE_Handle_t stHandle);

#ifdef __cplusplus
}
#endif

#endif
