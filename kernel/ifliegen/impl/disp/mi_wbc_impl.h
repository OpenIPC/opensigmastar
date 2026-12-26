#ifndef _MI_WBC_IMPL_H_
#define _MI_WBC_IMPL_H_

typedef struct MI_DISP_WBC_Attr_s MI_DISP_WBC_Attr_t;
typedef struct MI_DISP_WBC_Source_s MI_DISP_WBC_Source_t;

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

MI_S32 MI_WBC_IMPL_SetSource(MI_DISP_WBC DispWbc, const MI_DISP_WBC_Source_t *pstWbcSource);

MI_S32 MI_WBC_IMPL_GetSource(MI_DISP_WBC DispWbc, MI_DISP_WBC_Source_t *pstWbcSource);

MI_S32 MI_WBC_IMPL_SetAttr(MI_DISP_WBC DispWbc, const MI_DISP_WBC_Attr_t *pstWbcAttr);

MI_S32 MI_WBC_IMPL_GetAttr(MI_DISP_WBC DispWbc, MI_DISP_WBC_Attr_t *pstWbcAttr);

MI_S32 MI_WBC_IMPL_EnableDev(MI_DISP_WBC DispWbc);

MI_S32 MI_WBC_IMPL_DisableDev(MI_DISP_WBC DispWbc);

MI_BOOL MI_WBC_IMPL_SetWbcDbgInfoInit(void);

void MI_WBC_IMPL_SetWbcDbgInfoDeinit(void);

#endif
