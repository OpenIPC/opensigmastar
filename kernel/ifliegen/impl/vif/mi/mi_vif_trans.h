#ifndef _MI_VIF_TRANS_H_
#define _MI_VIF_TRANS_H_

typedef struct MI_VIF_IMPL_DevRes_s MI_VIF_IMPL_DevRes_t;
typedef struct MI_VIF_IMPL_DrvOutputRes_s MI_VIF_IMPL_DrvOutputRes_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "drv_vif_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_VIF_TRANS_PixelFormatToDataPrec(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peMIPre);

MI_S32 MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_VIF_TRANS_OutputEventTypeToInfo(VifFrameEventType_e eType, char *sEvent, MI_U32 *u32IrqCount, MI_VIF_IMPL_DrvOutputRes_t *pstDrvOutputRes);

MI_S32 MI_VIF_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);

MI_S32 MI_VIF_TRANS_PixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);

MI_S32 MI_VIF_TRANS_IspDevToVifRealtimeDev(MI_U8 u8IspDevId, MI_U8 *u8VifDevId);

#endif
