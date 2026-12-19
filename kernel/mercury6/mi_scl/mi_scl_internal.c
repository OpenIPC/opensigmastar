#include <linux/module.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_internal.h"
#include "mi_scl_internal_datatype.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"

MI_S32 mi_scl_StretchBufByVdec(mi_scl_DirectBuff_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, mi_scl_DirectBuff_t *pstDstBuf, MI_SCL_StretchBuffCB_FUNC pfnCBFunction)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SCL_IMPL_StretchBufByVdec(pstSrcBuf, pstSrcCrop, pstDstBuf, pfnCBFunction);

    return s32Ret;
}

MI_S32 mi_scl_CreateDevice(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SCL_IMPL_CreateDevice(DevId, pstSclDevAttr);

    return s32Ret;
}

MI_S32 mi_scl_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SCL_IMPL_DestroyDevice(DevId);

    return s32Ret;
}

MI_S32 mi_scl_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SCL_IMPL_Init();

    return s32Ret;
}

MI_S32 mi_scl_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SCL_IMPL_DeInit();

    return s32Ret;
}

EXPORT_SYMBOL(mi_scl_StretchBufByVdec);
EXPORT_SYMBOL(mi_scl_CreateDevice);
EXPORT_SYMBOL(mi_scl_DestroyDevice);
EXPORT_SYMBOL(mi_scl_Init);
EXPORT_SYMBOL(mi_scl_DeInit);
