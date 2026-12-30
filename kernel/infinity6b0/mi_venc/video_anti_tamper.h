#ifndef _IMPL_VENC_INC_VIDEO_ANTI_TAMPER_H_
#define _IMPL_VENC_INC_VIDEO_ANTI_TAMPER_H_

#include "mi_common_datatype.h"

struct MI_VENC_VAT_CTX_s
{
    MI_U8 code[6];
};

typedef struct MI_VENC_VAT_CTX_s MI_VENC_VAT_CTX_t;

struct MI_VENC_VAT_TimeStamp_s
{
    MI_U16 high;
    MI_U16 low;
};

typedef struct MI_VENC_VAT_TimeStamp_s MI_VENC_VAT_TimeStamp_t;

struct MI_VENC_VAT_CustomID_s
{
    MI_U8 id[5];
};

typedef struct MI_VENC_VAT_CustomID_s MI_VENC_VAT_CustomID_t;

MI_U32 MI_VENC_VAT_GetCFDOffset(MI_U8 *data, MI_U32 len);

MI_S32 MI_VENC_VAT_GetAntiTamperBytes(MI_PHY data, MI_U32 len, MI_U8 *insert_data);

#endif
