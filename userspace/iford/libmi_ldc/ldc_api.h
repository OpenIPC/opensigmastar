#ifndef _LDC_API_H_
#define _LDC_API_H_

#include "ldc_genbin.h"

MI_S32 MI_LDC_AllocLdcImplBuf(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_U8 *pu8BufBame, mi_ldc_MMaBuf_t *pdstBuf, MI_U32 u32BufSize);

void MI_LDC_FreeLdcImplBuf(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_MMaBuf_t *pdstBuf);

#endif
