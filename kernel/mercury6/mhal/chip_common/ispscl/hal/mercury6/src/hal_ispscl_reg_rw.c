#include "cam_os_wrapper.h"
#include "../pub/Mercury6_reg_isp_3dnr0.h"
#include "../pub/Mercury6_reg_isp_3dnr1.h"
#include "../pub/Mercury6_reg_isp_3dnr2.h"
#include "../pub/Mercury6_reg_isp_3dnr3.h"
#include "../pub/Mercury6_reg_isp_3dnr4.h"
#include "../pub/Mercury6_reg_isp_3dnr5.h"
#include "../pub/Mercury6_reg_isp_af.h"
#include "../pub/Mercury6_reg_isp_af1.h"
#include "../pub/Mercury6_reg_isp_alsc.h"
#include "../pub/Mercury6_reg_isp_bnr.h"
#include "../pub/Mercury6_reg_isp_bpfc.h"
#include "../pub/Mercury6_reg_isp_ci.h"
#include "../pub/Mercury6_reg_isp_ct_spk.h"
#include "../pub/Mercury6_reg_isp_decomp.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dpc.h"
#include "../pub/Mercury6_reg_isp_fbcd.h"
#include "../pub/Mercury6_reg_isp_gain0.h"
#include "../pub/Mercury6_reg_isp_gain1.h"
#include "../pub/Mercury6_reg_isp_hdr.h"
#include "../pub/Mercury6_reg_isp_log.h"
#include "../pub/Mercury6_reg_isp_lsc.h"
#include "../pub/Mercury6_reg_isp_mlnr0.h"
#include "../pub/Mercury6_reg_isp_mlnr1.h"
#include "../pub/Mercury6_reg_isp_mload.h"
#include "../pub/Mercury6_reg_isp_pxl0.h"
#include "../pub/Mercury6_reg_isp_pxl1.h"
#include "../pub/Mercury6_reg_isp_rgbir.h"
#include "../pub/Mercury6_reg_isp_rot.h"
#include "../pub/Mercury6_reg_isp_shp.h"
#include "../pub/Mercury6_reg_isp_sta.h"
#include "../pub/Mercury6_reg_isp_wdr0.h"
#include "../pub/Mercury6_reg_isp_wdr1.h"
#include "../pub/Mercury6_reg_isp_xnr.h"
#include "../pub/Mercury6_reg_isp_xvr.h"
#include "../pub/Mercury6_reg_isp_yee0.h"
#include "../pub/Mercury6_reg_isp_yee1.h"
#include "../pub/Mercury6_reg_isp_yee2.h"
#include "../pub/Mercury6_reg_isp_yuv.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
#include "../pub/Mercury6_reg_isp_scl.h"
#include "../pub/Mercury6_reg_isp_yuv2bay.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_ispscl.h"
#include "../inc/hal_ispscl_private.h"
#include "../../../common/ispscl_mem_api.h"

short unsigned int _ISPSCL_RegBitShift(short unsigned int nBitmask)
{
    unsigned char n;

    for (n = 0; n < 16; n++)
    {
        if ((nBitmask >> n) & 0x1)
            return n;
    }

    return n;
}

void ISPSCL_RegW(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle && pIspSclHalHandle->pIspSclHalRegCmdQ)
    {
        pIspSclHalHandle->pIspSclHalRegCmdQ->RegW(pIspSclHalHandle->pIspSclHalRegCmdQ, nOffset + (IspSclSysRegV2R(pVirtBase) >> 1), nVal);
    }
    else
    {
        unsigned short *pRegBase = (unsigned short *)pVirtBase;

        pRegBase[nOffset] = nVal;
    }
}

void ISPSCL_RegWM(ISPSCL_HAL_HANDLE pIspSclHalHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    nVal = nVal << _ISPSCL_RegBitShift(nMask);

    if (pIspSclHalHandle && pIspSclHalHandle->pIspSclHalRegCmdQ)
    {
        pIspSclHalHandle->pIspSclHalRegCmdQ->RegWM(pIspSclHalHandle->pIspSclHalRegCmdQ, nOffset + (IspSclSysRegV2R(pVirtBase) >> 1), nVal, nMask);
    }
    else
    {
        unsigned short *pRegBase = (unsigned short *)pVirtBase;

        pRegBase[nOffset] = (nVal & nMask) | (pRegBase[nOffset] & ~nMask);
    }
}
