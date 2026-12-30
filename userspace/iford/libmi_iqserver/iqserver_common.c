/* Iford's differences are in the shared file, not in ifado's. */
#include "../../infinity6c/libmi_iqserver/iqserver_common.c"

/* Drivers that leave the mask empty make HDR pictures of two exposures. */
MI_U32 MI_IQSERVER_GetHdrImageCount(MI_U32 u32HDRExposureMask)
{
    MI_U32 i = 0;
    MI_U32 u32Count = 0;

    for (i = 0; i < 5; i++)
        u32Count += (u32HDRExposureMask >> i) & 1;

    return u32Count ? u32Count : 2;
}
