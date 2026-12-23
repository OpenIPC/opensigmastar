#include "cam_os_wrapper.h"
#include "../pub/infinity6c_reg_isp_xvr.h"
#include "../pub/infinity6c_reg_isp0.h"
#include "../pub/infinity6c_reg_isp1.h"
#include "../pub/infinity6c_reg_isp_vif.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_ispscl.h"
#include "../inc/hal_ispscl_private.h"
#include "../inc/hal_ispscl_reg_rw.h"
#include "../../../common/ispscl_mem_api.h"

short unsigned int IspSclRegBitShift(short unsigned int nBitmask);
void IspSclRegW(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal);

short unsigned int IspSclRegBitShift(short unsigned int nBitmask)
{
    unsigned char n;

    for (n = 0; n < 16; n++)
    {
        if ((nBitmask >> n) & 0x1)
            break;
    }

    return n;
}

void IspSclRegW(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle && pIspSclHalHandle->pIspSclHalRegCmdQ)
    {
        pIspSclHalHandle->pIspSclHalRegCmdQ->RegW(pIspSclHalHandle->nDevId, pIspSclHalHandle->pIspSclHalRegCmdQ, nOffset + (IspSclSysRegV2R(pVirtBase) >> 1), nVal);
    }
    else
    {
        volatile unsigned short *pRegBase = (volatile unsigned short *)pVirtBase;

        pRegBase[nOffset] = nVal;
    }
}

void IspSclRegWM(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    nVal = nVal << IspSclRegBitShift(nMask);

    if (pIspSclHalHandle && pIspSclHalHandle->pIspSclHalRegCmdQ)
    {
        pIspSclHalHandle->pIspSclHalRegCmdQ->RegWM(pIspSclHalHandle->nDevId, pIspSclHalHandle->pIspSclHalRegCmdQ, nOffset + (IspSclSysRegV2R(pVirtBase) >> 1), nVal, nMask);
    }
    else
    {
        volatile unsigned short *pRegBase = (volatile unsigned short *)pVirtBase;

        pRegBase[nOffset] = (nVal & nMask) | (pRegBase[nOffset] & ~nMask);
    }
}
