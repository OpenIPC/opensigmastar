#include <stddef.h>

#include "mi_common_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "../libcus3a/isp_cus3a_if.h"

MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    CUS3A_Init(Dev);

    CUS3A_EnableUserspaceAE(Dev, Channel, 1);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 1);
    CUS3A_EnableUserspaceAF(Dev, Channel, 1);

    MI_ISP_RegisterIspApiAgent(Dev, Channel, Cus3A_SetIspApiData, Cus3A_GetIspApiData);

    return 0;
}

MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    CUS3A_EnableUserspaceAE(Dev, Channel, 0);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 0);
    CUS3A_EnableUserspaceAF(Dev, Channel, 0);

    MI_ISP_RegisterIspApiAgent(Dev, Channel, NULL, NULL);

    CUS3A_Release(Dev);

    return 0;
}
