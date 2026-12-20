#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../../common/inc/drv_venc_module.h"

#define VEN_LOG_LEVEL_WARN 1

#define VLOG_WARN(fmt, ...)                                                                            \
    do                                                                                                 \
    {                                                                                                  \
        if (ven_log_filters[ven_log_tag].log_level >= VEN_LOG_LEVEL_WARN)                             \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__);     \
    } while (0)

#define VCODEC_RETURN_WARN(line, ret)                    \
    do                                                   \
    {                                                    \
        VLOG_WARN("[%s %d]\n", __FUNCTION__, line);      \
        return ret;                                      \
    } while (0)

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_DEFAULT;

MS_S32 MHAL_VCODEC_Init(void)
{
    if (drv_codec_init())
        VCODEC_RETURN_WARN(29, E_MHAL_ERR_NOT_SUPPORT);

    return 0;
}

MS_S32 MHAL_VCODEC_Deinit(void)
{
    if (drv_codec_deinit())
        VCODEC_RETURN_WARN(39, E_MHAL_ERR_NOT_SUPPORT);

    return 0;
}
