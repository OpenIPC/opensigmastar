#ifndef _MI_IPU_DATATYPE_H_
#define _MI_IPU_DATATYPE_H_

#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"

typedef MI_U32 MI_IPU_CHN;

typedef int (*SerializedReadFunc)(void *, int, int, char *);

typedef enum
{
    MI_IPU_FORMAT_U8,
    MI_IPU_FORMAT_NV12,
    MI_IPU_FORMAT_INT16,
    MI_IPU_FORMAT_INT32,
    MI_IPU_FORMAT_INT8,
    MI_IPU_FORMAT_FP32,
    MI_IPU_FORMAT_UNKNOWN,
} MI_IPU_ELEMENT_FORMAT;

typedef struct MI_IPU_FW_s
{
    MI_U8 *pcharFWName;
    MI_U8 *pcharFWVersion;
    MI_U32 u32FWSize;
    MI_PHY pFWBuf;
    void *pVirAddrFW;
    MI_U8 charURL[128];
    SerializedReadFunc pFileReader;
    MI_PHY variableTensorBufPhyAddr;
    MI_PHY heap_start;
    MI_PHY heap_end;
} MI_IPU_FW_t;

typedef struct MI_IPU_TensorDesc_s
{
    MI_U32 u32TensorDim;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_U32 u32TensorShape[8];
    MI_S8 name[256];
} MI_IPU_TensorDesc_t;

typedef struct MI_IPU_SubNet_InputOutputDesc_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_IPU_TensorDesc_t astMI_InputTensorDescs[16];
    MI_IPU_TensorDesc_t astMI_OutputTensorDescs[16];
} MI_IPU_SubNet_InputOutputDesc_t;

typedef struct MI_IPU_Tensor_s
{
    void *ptTensorData[2];
    MI_PHY phyTensorAddr[2];
} MI_IPU_Tensor_t;

typedef struct MI_IPU_TensorVector_s
{
    MI_U32 u32TensorCount;
    MI_IPU_Tensor_t astArrayTensors[16];
} MI_IPU_TensorVector_t;

typedef struct MI_IPU_DevAttr_s
{
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32YUV420_W_Pitch_Alignment;
    MI_U32 u32YUV420_H_Pitch_Alignment;
    MI_U32 u32XRGB_W_Pitch_Alignment;
} MI_IPU_DevAttr_t;

typedef struct MI_IPUChnAttr_s
{
    MI_U32 u32SubNetId;
    MI_U32 u32OutputBufDepth;
    MI_U32 u32InputBufDepth;
} MI_IPUChnAttr_t;

typedef struct MI_IPU_Dev_s
{
    MI_IPU_FW_t stFW;
    MI_IPU_DevAttr_t stDevAttr;
    CamOsMutex_t CHNLock;
    MI_BOOL beCreated;
} MI_IPU_Dev_t;

typedef struct MI_IPU_FirmwareAttr_s
{
    MI_IPU_FW_t stFW;
    MI_IPU_DevAttr_t stDevAttr;
} MI_IPU_FirmwareAttr_t;

#endif
