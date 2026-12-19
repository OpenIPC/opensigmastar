#include "mi_common_datatype.h"
#include "mi_isp_cus3a_api.h"

int CUS3A_Init(int eDev);
void CUS3A_Release(int eDev);
int CUS3A_EnableUserspaceAE(MI_U32 eDev, MI_U32 eCh, MI_U8 bEnable);
int CUS3A_EnableUserspaceAWB(MI_U32 eDev, MI_U32 eCh, MI_U8 bEnable);
int CUS3A_EnableUserspaceAF(MI_U32 eDev, MI_U32 eCh, MI_U8 bEnable);
MI_S32 Cus3A_SetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData);
MI_S32 Cus3A_GetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData);

MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_U32 nCh;

    CUS3A_Init(Dev);

    CUS3A_EnableUserspaceAE(Dev, Channel, 1);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 1);
    CUS3A_EnableUserspaceAF(Dev, Channel, 1);

    MI_ISP_RegisterIspApiAgent(Dev, Channel, Cus3A_SetIspApiData, Cus3A_GetIspApiData);

    return 0;
}

MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Dev, MI_U32 Channel)
{
    MI_U32 nCh;

    CUS3A_EnableUserspaceAE(Dev, Channel, 0);
    CUS3A_EnableUserspaceAWB(Dev, Channel, 0);
    CUS3A_EnableUserspaceAF(Dev, Channel, 0);

    MI_ISP_RegisterIspApiAgent(Dev, Channel, NULL, NULL);

    CUS3A_Release(Dev);

    return 0;
}
