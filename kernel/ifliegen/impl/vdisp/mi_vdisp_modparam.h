#ifndef _MI_VDISP_MODPARAM_H_
#define _MI_VDISP_MODPARAM_H_

typedef struct MI_VDISP_ModParam_s MI_VDISP_ModParam_t;

#include "mi_common_datatype.h"

struct MI_VDISP_ModParam_s
{
    MI_U16 vdisp_bufq_depth;
    MI_U16 vdisp_outbuf_stride_h;
    MI_U16 vdisp_outbuf_stride_v;
};

typedef struct MI_VDISP_ModParam_s MI_VDISP_ModParam_t;

extern MI_VDISP_ModParam_t g_stVdispModParam;

MI_S32 MI_VDISP_MODPARAM_Init(void);

MI_S32 MI_VDISP_MODPARAM_Deinit(void);

#endif
