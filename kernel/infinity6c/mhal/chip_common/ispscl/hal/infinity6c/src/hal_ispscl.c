#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/infinity6c_reg_isp_xvr.h"
#include "../pub/infinity6c_reg_isp0.h"
#include "../pub/infinity6c_reg_isp1.h"
#include "../pub/infinity6c_reg_isp_vif.h"
#include "../inc/hal_ispscl_private.h"
#include "../pub/hal_ispscl.h"
#include "../../../common/ispscl_mem_api.h"
#include "../inc/hal_ispscl_reg_rw.h"

#define ISPSCL_DEV_MAX 1

#define ISPSCL_HAL(hnd) ((IspScl_Hal_Handle_t *)(hnd))

IspScl_Hal_Handle_t *g_pstIspSclHalHandler[ISPSCL_DEV_MAX];

int HalIspSclYuvPipeIsp2SclEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp0_cfg, 0x06, nEnable ? 1 : 0, 0x0002);

    return 0;
}

int HalIspSclYuvPipeInterfaceClkEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp0_cfg, 0x0A, nEnable ? 1 : 0, 0x0004);

    return 0;
}

int HalIspSclYuvPipeInputImageResolution(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nWidth, int nHeight)
{
    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp1_cfg, 0x48, nWidth - 1, 0x1FFF);
    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp1_cfg, 0x4A, nHeight - 1, 0x1FFF);

    return 0;
}

int HalIspSclYuvPipeSetIspOutputLineCountInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nLine)
{
    nLine = (nLine > 0x1FFF) ? 0x1FFF : nLine;

    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp0_cfg, 0x3C, nLine - 1, 0x1FFF);
    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp0_cfg, 0x3E, nLine - 1, 0x1FFF);

    return 0;
}

int HalIspSclYuvPipeIcpAsync(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspSclRegWM(pIspSclHalHnd, (void *)ISPSCL_HAL(pIspSclHalHnd)->isp0_cfg, 0x2C, nEnable ? 1 : 0, 0x0010);

    return 0;
}

int HalIspSclInit(u32 nDevId, ISPSCL_HAL_HANDLE *pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle;
    u32 nBaseAddrOffset = 0;

    if (nDevId >= ISPSCL_DEV_MAX)
        return -1;

    if (g_pstIspSclHalHandler[nDevId])
    {
        if (pIspSclHalHnd)
            *pIspSclHalHnd = g_pstIspSclHalHandler[nDevId];
        return 0;
    }

    pIspSclHalHandle = CamOsMemAlloc(sizeof(IspScl_Hal_Handle_t));
    if (pIspSclHalHandle == NULL)
        return -1;

    memset(pIspSclHalHandle, 0, sizeof(IspScl_Hal_Handle_t));

    pIspSclHalHandle->isp0_cfg = (volatile infinity6c_reg_isp0 *)(IspSclSysGetRegBase() + 0x260400 + nBaseAddrOffset);
    pIspSclHalHandle->isp1_cfg = (volatile infinity6c_reg_isp1 *)(IspSclSysGetRegBase() + 0x260600 + nBaseAddrOffset);
    pIspSclHalHandle->isp_xvr_cfg = (volatile infinity6c_reg_isp_xvr *)(IspSclSysGetRegBase() + 0x261800 + nBaseAddrOffset);
    pIspSclHalHandle->isp_vif_cfg = (volatile infinity6c_reg_isp_vif *)(IspSclSysGetRegBase() + 0x261000 + nBaseAddrOffset);
    pIspSclHalHandle->pIspSclHalRegCmdQ = NULL;
    pIspSclHalHandle->nDevId = nDevId;

    if (pIspSclHalHnd)
        *pIspSclHalHnd = pIspSclHalHandle;

    g_pstIspSclHalHandler[nDevId] = pIspSclHalHandle;

    return 0;
}

int HalIspSclDeinit(u32 nDevId, ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        CamOsMemRelease(pIspSclHalHandle);

    g_pstIspSclHalHandler[nDevId] = NULL;

    return 0;
}

int HalIspSclInitReg(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    return 0;
}
