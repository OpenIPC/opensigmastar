#ifndef _MI_ISP_INTERNAL_IPU_H_
#define _MI_ISP_INTERNAL_IPU_H_

typedef struct MI_ISP_AiBnrAttr_s MI_ISP_AiBnrAttr_t;
typedef struct mi_isp_AiBnrAttr_s mi_isp_AiBnrAttr_t;
typedef struct mi_isp_AiDesc_s mi_isp_AiDesc_t;
typedef struct mi_isp_ChannelDescAiisp_s mi_isp_ChannelDescAiisp_t;
typedef struct mi_isp_InputOutputDescAiisp_s mi_isp_InputOutputDescAiisp_t;
typedef struct mi_isp_TensorDescAiisp_s mi_isp_TensorDescAiisp_t;

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"

struct mi_isp_TensorDescAiisp_s
{
    MI_U32 u32AlignedBufSize;
};

typedef struct mi_isp_TensorDescAiisp_s mi_isp_TensorDescAiisp_t;

struct mi_isp_InputOutputDescAiisp_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_S32 s32IsSharedBuf;
    MI_U32 u32ctrlParamFormat;
    MI_U32 u32ctrlParamNum;
    mi_isp_TensorDescAiisp_t stTensorDescs[60];
};

typedef struct mi_isp_InputOutputDescAiisp_s mi_isp_InputOutputDescAiisp_t;

struct mi_isp_ChannelDescAiisp_s
{
    MI_U32 u32AiispType;
    MI_U32 u32AiispTrainingMethod;
    MI_U32 u32RingMode;
    MI_U32 au32Reserve[4];
};

typedef struct mi_isp_ChannelDescAiisp_s mi_isp_ChannelDescAiisp_t;

struct mi_isp_AiDesc_s
{
    mi_isp_InputOutputDescAiisp_t InOutDesc;
    mi_isp_ChannelDescAiisp_t ChnDesc;
};

typedef struct mi_isp_AiDesc_s mi_isp_AiDesc_t;

struct mi_isp_AiBnrAttr_s
{
    MI_ISP_AiBnrAttr_t aiBnrAttr;
    MI_U32 aiBnrModelParams[3];
};

typedef struct mi_isp_AiBnrAttr_s mi_isp_AiBnrAttr_t;

#endif
