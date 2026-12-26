#include "isp_macros.h"

int __attribute__((weak)) HAL_ISP_WdrBufProfile(ISP_WdrData_t *pWdrData, ISP_SwapBufIndex_t swapIdx, ISP_WdrDmaAddr_t *pDmaAddr, ISP_AiTensorAddr_t *pTensorAddr)
{
    return 0;
}

u32 __attribute__((weak)) HAL_ISP_WdrGetChangingMode(u32 preMode, u32 targetMode)
{
    return 0;
}

void __attribute__((weak)) HAL_ISP_ApplyAiBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
}

int __attribute__((weak)) HAL_ISP_StaRewindPathConfig(HAL_ISP_HANDLE hnd, ISP_Cus3aData_t *pData)
{
    return 0;
}

int HAL_ISP_RdmaGetRewindPipeId(void)
{
    return 0;
}

void HAL_ISP_ReadIqNoiseEst(HAL_ISP_HANDLE hnd, MS_U16 *dummy0)
{
}

int __attribute__((weak)) HAL_ISP_DnrRingModeConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord)
{
    return 0;
}

bool __attribute__((weak)) HAL_ISP_BayeriirIsMode(u32 dnrLevel)
{
    return false;
}

int __attribute__((weak)) HAL_ISP_BayeriirEngineEnable(HAL_ISP_HANDLE hnd, u32 engine, bool enable)
{
    return 0;
}
