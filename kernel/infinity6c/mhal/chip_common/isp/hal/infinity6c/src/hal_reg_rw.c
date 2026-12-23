#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../pub/Infinity6c_reg_dsc_dec0.h"
#include "../pub/Infinity6c_reg_dsc_dec1.h"
#include "../pub/Infinity6c_reg_dsc_enc0.h"
#include "../pub/Infinity6c_reg_dsc_enc1.h"
#include "../pub/Infinity6c_reg_isp_3dnr00.h"
#include "../pub/Infinity6c_reg_isp_3dnr01.h"
#include "../pub/Infinity6c_reg_isp_3dnr02.h"
#include "../pub/Infinity6c_reg_isp_3dnr03.h"
#include "../pub/Infinity6c_reg_isp_af.h"
#include "../pub/Infinity6c_reg_isp_af1.h"
#include "../pub/Infinity6c_reg_isp_alsc.h"
#include "../pub/Infinity6c_reg_isp_ci.h"
#include "../pub/Infinity6c_reg_isp_ct_spk.h"
#include "../pub/Infinity6c_reg_isp_decomp.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbc.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbd.h"
#include "../pub/Infinity6c_reg_isp_dmagr.h"
#include "../pub/Infinity6c_reg_isp_dmagw.h"
#include "../pub/Infinity6c_reg_isp_dpc.h"
#include "../pub/Infinity6c_reg_isp_ee.h"
#include "../pub/Infinity6c_reg_isp_fbcd.h"
#include "../pub/Infinity6c_reg_isp_fpn.h"
#include "../pub/Infinity6c_reg_isp_gain0.h"
#include "../pub/Infinity6c_reg_isp_gain1.h"
#include "../pub/Infinity6c_reg_isp_hdr.h"
#include "../pub/Infinity6c_reg_isp_hdr1.h"
#include "../pub/Infinity6c_reg_isp_ldc.h"
#include "../pub/Infinity6c_reg_isp_log.h"
#include "../pub/Infinity6c_reg_isp_lsc.h"
#include "../pub/Infinity6c_reg_isp_mlnr0.h"
#include "../pub/Infinity6c_reg_isp_mlnr1.h"
#include "../pub/Infinity6c_reg_isp_mload.h"
#include "../pub/Infinity6c_reg_isp_patgen.h"
#include "../pub/Infinity6c_reg_isp_pxl0.h"
#include "../pub/Infinity6c_reg_isp_pxl1.h"
#include "../pub/Infinity6c_reg_isp_rgbir.h"
#include "../pub/Infinity6c_reg_isp_rot.h"
#include "../pub/Infinity6c_reg_isp_shp.h"
#include "../pub/Infinity6c_reg_isp_sta.h"
#include "../pub/Infinity6c_reg_isp_tnr.h"
#include "../pub/Infinity6c_reg_isp_vif.h"
#include "../pub/Infinity6c_reg_isp_wdr0.h"
#include "../pub/Infinity6c_reg_isp_wdr1.h"
#include "../pub/Infinity6c_reg_isp_wdr2.h"
#include "../pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../pub/Infinity6c_reg_isp_xvr.h"
#include "../pub/Infinity6c_reg_isp_yee00.h"
#include "../pub/Infinity6c_reg_isp_yee01.h"
#include "../pub/Infinity6c_reg_isp_yee02.h"
#include "../pub/Infinity6c_reg_isp_yee10.h"
#include "../pub/Infinity6c_reg_isp_yee11.h"
#include "../pub/Infinity6c_reg_isp_yee12.h"
#include "../pub/Infinity6c_reg_isp_yuv.h"
#include "../pub/Infinity6c_reg_isp0.h"
#include "../pub/Infinity6c_reg_isp1.h"
#include "../pub/Infinity6c_reg_isp2.h"
#include "../pub/Infinity6c_reg_sc_linux.h"
#include "../pub/Infinity6c_reg_sgdma_grpr.h"
#include "../pub/Infinity6c_reg_sgdma_grpw.h"
#include "../pub/Infinity6c_reg_sgdmar.h"
#include "../pub/Infinity6c_reg_sgdmaw.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../inc/hal_isp_private.h"
#include "../inc/hal_reg_rw.h"
#include "../../../common/isp_mem_api.h"

#define ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX 150

typedef struct
{
    u32 u32RegAddr;
    u16 u16RegValue;
    u16 u16RegMask;
} IspCmdqRegMultiWriteMask_t;

void IspRegW(IspHalHandle_t *handle, void *pVirtBase, u16 nOffset, u16 nVal);
void IspRegWM(IspHalHandle_t *handle, void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask);
u8 RegBitShift(u16 nBitmask);
void IspRegIndexTableWM(IspHalHandle_t *handle, void *pVirtBankBase, void *pSrcShadow, IspRegIndexTableWM_t *pIspRegTable, u16 nTableLength);
void IspRegValueTableWM(IspHalHandle_t *handle, void *pVirtBankBase, IspRegValueTableWM_t *pIspRegTable, u16 nTableLength);

IspCmdqRegMultiWriteMask_t g_tIspCmdqRegMultiWriteMaskBuffer[ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX];

void IspRegW(IspHalHandle_t *handle, void *pVirtBase, u16 nOffset, u16 nVal)
{
    u16 *pRegBase;

    if (handle->pIspHalRegCmdQ)
    {
        handle->pIspHalRegCmdQ->RegW(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R(pVirtBase) >> 1) + nOffset, nVal);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        pRegBase[nOffset] = nVal;
    }
}

void IspRegWM(IspHalHandle_t *handle, void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask)
{
    u8 nShift = RegBitShift(nMask);
    u16 *pRegBase;

    if (handle && handle->pIspHalRegCmdQ)
    {
        handle->pIspHalRegCmdQ->RegWM(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R(pVirtBase) >> 1) + nOffset, nVal << nShift, nMask);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        pRegBase[nOffset] = (pRegBase[nOffset] & ~nMask) | ((nVal << nShift) & nMask);
    }
}

u8 RegBitShift(u16 nBitmask)
{
    u8 n;

    for (n = 0; n < 16; n++)
    {
        if (nBitmask & (1 << n))
            return n;
    }
    return n;
}

void IspRegIndexTableWM(IspHalHandle_t *handle, void *pVirtBankBase, void *pSrcShadow, IspRegIndexTableWM_t *pIspRegTable, u16 nTableLength)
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
        nVal = *pTempAddr >> RegBitShift(nRegMask);

        if (handle && handle->pIspHalRegCmdQ && i < ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX)
        {
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u32RegAddr = (IspSysRegV2R(pVirtBankBase) >> 1) + nRegOffset;
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u16RegValue = nVal << RegBitShift(nRegMask);
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u16RegMask = nRegMask;

            if (i == nTableLength - 1 || i == ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX - 1)
            {
                handle->pIspHalRegCmdQ->RegWMaskMulti(handle->nDevId, handle->pIspHalRegCmdQ, g_tIspCmdqRegMultiWriteMaskBuffer, nTableLength);
                if (nTableLength > ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX)
                    CamOsPrintf("\n---===Warning! [%s], actual length = %d, Max = %d", __FUNCTION__, nTableLength, ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX);
            }
        }
        else
        {
            IspRegWM(handle, pVirtBankBase, nRegOffset, nVal, nRegMask);
        }
    }
}

void IspRegValueTableWM(IspHalHandle_t *handle, void *pVirtBankBase, IspRegValueTableWM_t *pIspRegTable, u16 nTableLength)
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

        if (handle && handle->pIspHalRegCmdQ && i < ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX)
        {
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u32RegAddr = (IspSysRegV2R(pVirtBankBase) >> 1) + nRegOffset;
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u16RegValue = nVal << RegBitShift(nRegMask);
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u16RegMask = nRegMask;

            if (i == nTableLength - 1 || i == ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX - 1)
            {
                handle->pIspHalRegCmdQ->RegWMaskMulti(handle->nDevId, handle->pIspHalRegCmdQ, g_tIspCmdqRegMultiWriteMaskBuffer, nTableLength);
                if (nTableLength > ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX)
                    CamOsPrintf("\n---===Warning! [%s], actual length = %d, Max = %d", __FUNCTION__, nTableLength, ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX);
            }
        }
        else
        {
            IspRegWM(handle, pVirtBankBase, nRegOffset, nVal, nRegMask);
        }
    }
}
