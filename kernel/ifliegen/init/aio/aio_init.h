#ifndef _AIO_INIT_H_
#define _AIO_INIT_H_

#include "mi_common_datatype.h"

MI_S32 _GetU32InfoFromDtsByKey(const char *pKey, MI_U32 *pu32Value);
MI_S32 _GetArrayInfoFromDtsByKey(const char *pKey, MI_U32 *pau32Array, MI_U32 u32ArrayItems);
MI_S32 AudClkEnable(MI_S8 clk_index, MI_S8 parent_clk_index, MI_BOOL bEn, MI_S64 nFreq);

#endif
