#ifndef _MI_ISP_IQ_H_
#define _MI_ISP_IQ_H_

typedef struct MI_ISP_IQ_ParamInitInfoParam_s MI_ISP_IQ_ParamInitInfoParam_t;
typedef struct MI_ISP_IQ_ParamInitInfoType_s MI_ISP_IQ_ParamInitInfoType_t;

#include "mi_isp_iq_datatype.h"

struct MI_ISP_IQ_ParamInitInfoParam_s
{
    MI_ISP_IQ_Bool_e bFlag;
};

typedef struct MI_ISP_IQ_ParamInitInfoParam_s MI_ISP_IQ_ParamInitInfoParam_t;

struct MI_ISP_IQ_ParamInitInfoType_s
{
    MI_ISP_IQ_ParamInitInfoParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_ParamInitInfoType_s MI_ISP_IQ_ParamInitInfoType_t;

#endif
