#include "mve_extra.h"

MI_S32 MI_MVE_OptimalSeam(struct mve_handle *mve)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return MVE_ERR_NOT_SUPPORTED;
}

MI_S32 MI_MVE_BGBlur(struct mve_handle *mve)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    MVE_LOG("%s is not supported", __func__);
    return MVE_ERR_NOT_SUPPORTED;
}

MI_S32 MI_MVE_MatrixMultiply(struct mve_handle *mve)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    MVE_LOG("%s is not supported", __func__);
    return MVE_ERR_NOT_SUPPORTED;
}
