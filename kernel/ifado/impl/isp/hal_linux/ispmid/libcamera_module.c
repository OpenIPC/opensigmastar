#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "../../hal_common/isplog.h"
#include "../../hal_common/libcamera_private.h"

int LIBCAMERA_PROXY_DriverInit(void)
{
    ISPMID_INFO(KERN_WARNING "[%s]\n", __FUNCTION__);
    LIBCAMERA_IspMidEarlyInit();
    return 0;
}

int LIBCAMERA_PROXY_DriverExit(void)
{
    LIBCAMERA_IspMidFinalRelease();
    ISPMID_INFO(KERN_WARNING "[%s]\n", __FUNCTION__);
    return 0;
}
