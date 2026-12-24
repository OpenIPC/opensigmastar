#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../../common/inc/drv_venc_module.h"
#include "../../jpe/common/inc/drv_jpe_module.h"
#include "../../pub/mhal_venc.h"

MS_S32 MHAL_VENC_Init(void);
MS_S32 MHAL_VENC_Deinit(void);

MS_S32 MHAL_VENC_Init(void)
{
    if (DrvVencProbe(NULL) != 0)
        return E_MHAL_ERR_NOT_SUPPORT;

    if (DrvJpeProbe(NULL) != 0)
    {
        DrvVencRemove(NULL);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    return 0;
}

MS_S32 MHAL_VENC_Deinit(void)
{
    if (DrvVencRemove(NULL) != 0)
        return E_MHAL_ERR_NOT_SUPPORT;

    if (DrvJpeRemove(NULL) != 0)
        return E_MHAL_ERR_NOT_SUPPORT;

    return 0;
}
