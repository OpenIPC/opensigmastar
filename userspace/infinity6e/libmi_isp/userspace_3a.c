#define MI_MODULE_NAME "isp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_3a_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_vpe_datatype.h"
#include "mi_isp.h"
#include "mi_isp_iq.h"
#include "mi_syscall.h"

MI_S32 Cus3A_GetIspApiData(MI_VPE_IspApiHeader_t *pCmd, void *pstData);
MI_S32 Cus3A_SetIspApiData(MI_VPE_IspApiHeader_t *pCmd, void *pstData);
int CUS3A_EnableUserspaceAE(MI_U32 nCh, MI_U8 bEn);
int CUS3A_EnableUserspaceAF(MI_U32 nCh, MI_U8 bEn);
int CUS3A_EnableUserspaceAWB(MI_U32 nCh, MI_U8 bEn);
int CUS3A_Init(void);
void CUS3A_Release(void);

MI_S32 MI_ISP_EnableUserspace3A(MI_U32 Channel, MI_ISP_API_USERSPACE3A_ATTR_t *pAttr)
{
    MI_U32 nCh = Channel;

    if (nCh > 15)
    {
        printf("[%s] error , Channel %d out of range.\n", __FUNCTION__, nCh);
        return -1;
    }
    CUS3A_Init();
    CUS3A_EnableUserspaceAE(nCh, 1);
    CUS3A_EnableUserspaceAWB(nCh, 1);
    CUS3A_EnableUserspaceAF(nCh, 1);
    MI_ISP_RegisterIspApiAgent(nCh, Cus3A_SetIspApiData, Cus3A_GetIspApiData);
    return 0;
}

MI_S32 MI_ISP_DisableUserspace3A(MI_U32 Channel)
{
    MI_U32 nCh = Channel;

    if (nCh > 15)
    {
        printf("[%s] error , Channel %d out of range.\n", __FUNCTION__, nCh);
        return -1;
    }
    CUS3A_EnableUserspaceAE(nCh, 0);
    CUS3A_EnableUserspaceAWB(nCh, 0);
    CUS3A_EnableUserspaceAF(nCh, 0);
    MI_ISP_RegisterIspApiAgent(nCh, NULL, NULL);
    CUS3A_Release();
    return 0;
}
