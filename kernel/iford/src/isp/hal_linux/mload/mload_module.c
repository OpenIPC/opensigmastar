#include "mi_common_datatype.h"
#include "../../hal_common/mdrv_mload.h"

void MLOAD_PROXY_Cleanup(void)
{
    IspMLoadReleaseModule();
}
