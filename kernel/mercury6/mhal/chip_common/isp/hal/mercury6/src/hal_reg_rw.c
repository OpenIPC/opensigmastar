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
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../inc/hal_reg_rw.h"
#include "../../../common/isp_mem_api.h"

extern isp_handle_t *g_pIspHalHandler;

void ISP_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal);
void ISP_RegWM(void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask);
u8 _RegBitShift(u16 nBitmask);
void ISP_RegIndexTableWM(void *pVirtBankBase, void *pSrcShadow, tIspRegIndexTableWM *pIspRegTable, u16 nTableLength);
void ISP_RegValueTableWM(void *pVirtBankBase, tIspRegValueTableWM *pIspRegTable, u16 nTableLength);

void ISP_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal)
{
    isp_handle_t *handle = (isp_handle_t *)hHnd;
    u16 *pRegBase;

    if (handle->pIspHalRegCmdQ)
    {
        handle->pIspHalRegCmdQ->RegW(handle->pIspHalRegCmdQ, (IspSysRegV2R(pVirtBase) >> 1) + nOffset, nVal);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        pRegBase[nOffset] = nVal;
    }
}

void ISP_RegWM(void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask)
{
    u16 *pRegBase;
    u8 nShift = _RegBitShift(nMask);

    if (g_pIspHalHandler && g_pIspHalHandler->pIspHalRegCmdQ)
    {
        g_pIspHalHandler->pIspHalRegCmdQ->RegWM(g_pIspHalHandler->pIspHalRegCmdQ, (IspSysRegV2R(pVirtBase) >> 1) + nOffset, nVal << nShift, nMask);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        pRegBase[nOffset] = (pRegBase[nOffset] & ~nMask) | ((nVal << nShift) & nMask);
    }
}

u8 _RegBitShift(u16 nBitmask)
{
    u8 n;

    for (n = 0; n < 16; n++)
    {
        if (nBitmask & (1 << n))
            return n;
    }
    return n;
}

void ISP_RegIndexTableWM(void *pVirtBankBase, void *pSrcShadow, tIspRegIndexTableWM *pIspRegTable, u16 nTableLength)
{
    u16 i;
    u16 nVal;
    u16 nRegOffset;
    u16 nRegMask;
    u16 *pTempAddr;

    if (pVirtBankBase == NULL || pSrcShadow == NULL)
        return;

    for (i = 0; i < nTableLength; i++)
    {
        nRegOffset = pIspRegTable[i].nOffsetReg;
        nRegMask = pIspRegTable[i].nMaskReg;
        pTempAddr = (u16 *)pSrcShadow + nRegOffset;
        nVal = *pTempAddr >> _RegBitShift(nRegMask);
        ISP_RegWM(pVirtBankBase, nRegOffset, nVal, nRegMask);
    }
}

void ISP_RegValueTableWM(void *pVirtBankBase, tIspRegValueTableWM *pIspRegTable, u16 nTableLength)
{
    u16 i;
    u16 nVal;
    u16 nRegOffset;
    u16 nRegMask;

    if (pVirtBankBase == NULL)
        return;

    for (i = 0; i < nTableLength; i++)
    {
        nRegOffset = pIspRegTable[i].nOffsetReg;
        nRegMask = pIspRegTable[i].nMaskReg;
        nVal = pIspRegTable[i].nValue;
        ISP_RegWM(pVirtBankBase, nRegOffset, nVal, nRegMask);
    }
}
