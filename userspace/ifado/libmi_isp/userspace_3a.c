#include <stdio.h>

#include "mi_common_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "isp_cus3a_if.h"
#include "isp_rtos_3a.h"
#include "mi_sys_share.h"

static MI_U8 gbIspUnbindCus3aStatus;

MI_S32 MI_ISP_UnbindUserspace3A(MI_U8 bUnbindEn)
{
    gbIspUnbindCus3aStatus = bUnbindEn;

    return 0;
}

MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    if (gbIspUnbindCus3aStatus == 1)
    {
        return 0;
    }

    if (MI_SYS_IsBesideRtos())
    {
        return _MI_ISP_EnableRtos3A(Dev, Channel);
    }

    MI_ISP_RegisterIspApiAgent(Dev, Channel, Cus3A_SetIspApiData, Cus3A_GetIspApiData);
    CUS3A_EnableUserspaceAE(Dev, Channel, 1);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 1);
    CUS3A_EnableUserspaceAF(Dev, Channel, 1);

    return 0;
}

MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    if (gbIspUnbindCus3aStatus == 1)
    {
        return 0;
    }

    if (MI_SYS_IsBesideRtos())
    {
        return _MI_ISP_DisableRtos3A(Dev, Channel);
    }

    CUS3A_EnableUserspaceAE(Dev, Channel, 0);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 0);
    CUS3A_EnableUserspaceAF(Dev, Channel, 0);
    MI_ISP_RegisterIspApiAgent(Dev, Channel, NULL, NULL);

    return 0;
}
