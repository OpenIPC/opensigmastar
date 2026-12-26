#include "isp_macros.h"

bool DRV_ISP_IsUserSnrMode(void)
{
    return false;
}

int DRV_ISP_UserSnrSetRegInfo(ISP_ChnData_t *pChnData, CusUserSnrRegInfo_t *pSnrRegsInfo)
{
    return 0;
}

int DRV_ISP_UserSnrGetRegInfo(ISP_ChnData_t *pChnData, CusUserSnrRegInfo_t *pSnrRegsInfo)
{
    return 0;
}

void DRV_ISP_UserSnrWqApplySnrReg(void *pParam)
{
}

int DRV_ISP_UserSnrWqAddSnrReg(u32 vifCh, ISP_ChnData_t *pChnData, u64 frameId)
{
    return 0;
}
