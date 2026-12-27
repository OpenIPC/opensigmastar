#include <stdlib.h>

#include "mve_extra.h"

struct mve_handle *MI_MVE_Init(void)
{
    struct mve_handle *mve = calloc(1, sizeof(*mve));

    if (mve)
        mve->padding = MVE_PADDING_REPLICATE;
    return mve;
}

MI_S32 MI_MVE_Uninit(struct mve_handle *mve)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_state_release(mve);
    free(mve);
    return MVE_OK;
}

MI_S32 MI_MVE_ConfigPadding(struct mve_handle *mve, int mode)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve->padding = mode;
    return MVE_OK;
}

const char *MI_MVE_GetMveVersion(void)
{
    return "openipc";
}
