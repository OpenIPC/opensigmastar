#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../iford_reg_dsc_dec0.h"
#include "../iford_reg_dsc_dec1.h"
#include "../iford_reg_dsc_enc0.h"
#include "../iford_reg_dsc_enc1.h"
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dmag_fbc.h"
#include "../iford_reg_isp_dmag_fbd.h"
#include "../iford_reg_isp_dmagr.h"
#include "../iford_reg_isp_dmagw.h"
#include "../iford_reg_isp_dnr00.h"
#include "../iford_reg_isp_dnr01.h"
#include "../iford_reg_isp_dnr02.h"
#include "../iford_reg_isp_dnr03.h"
#include "../iford_reg_isp_dobc.h"
#include "../iford_reg_isp_dpc.h"
#include "../iford_reg_isp_ee.h"
#include "../iford_reg_isp_fbcd.h"
#include "../iford_reg_isp_gain0.h"
#include "../iford_reg_isp_gain1.h"
#include "../iford_reg_isp_hdr1.h"
#include "../iford_reg_isp_hdr.h"
#include "../iford_reg_isp_tnr.h"
#include "../iford_reg_isp_log.h"
#include "../iford_reg_isp_lsc.h"
#include "../iford_reg_isp_mlnr0.h"
#include "../iford_reg_isp_mlnr1.h"
#include "../iford_reg_isp_mload.h"
#include "../iford_reg_isp_patgen.h"
#include "../iford_reg_isp_pxl0.h"
#include "../iford_reg_isp_pxl1.h"
#include "../iford_reg_isp_rgbir.h"
#include "../iford_reg_isp_rot.h"
#include "../iford_reg_isp_shp0.h"
#include "../iford_reg_isp_sta.h"
#include "../iford_reg_isp_tnr_log.h"
#include "../iford_reg_isp_vif.h"
#include "../iford_reg_isp_wdma420.h"
#include "../iford_reg_isp_wdr0.h"
#include "../iford_reg_isp_wdr1.h"
#include "../iford_reg_isp_wdr2.h"
#include "../iford_reg_isp_xnr.h"
#include "../iford_reg_isp_xvr2.h"
#include "../iford_reg_isp_xvr.h"
#include "../iford_reg_isp_yee0.h"
#include "../iford_reg_isp_yee10.h"
#include "../iford_reg_isp_yee11.h"
#include "../iford_reg_isp_yee12.h"
#include "../iford_reg_isp_yee1.h"
#include "../iford_reg_isp_yee2.h"
#include "../iford_reg_isp_yuv0.h"
#include "../iford_reg_isp_ldc.h"
#include "../iford_reg_sgrdma.h"
#include "../iford_reg_sgrgrp.h"
#include "../iford_reg_sgwdma.h"
#include "../iford_reg_sgwgrp.h"
#include "../../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../hal_isp.h"
#include "../hal_isp_private.h"
#include "../hal_reg_rw.h"
#include "../../isp_mem_api.h"

#define ISP_CMDQ_REG_MULTI_WRITE_MASK_MAX 150

typedef struct
{
    u32 u32RegAddr;
    u16 u16RegValue;
    u16 u16RegMask;
} IspCmdqRegMultiWriteMask_t;

IspCmdqRegMultiWriteMask_t g_tIspCmdqRegMultiWriteMaskBuffer[150];

void IspRegW(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal);
u8 RegBitShift(u16 nBitmask);
void IspRegWM(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask);
void IspRegIndexTableWM(IspHalHandle_t *handle, volatile void *pVirtBankBase, void *pSrcShadow, IspRegIndexTableWM_t *pIspRegTable, u16 nTableLength);
void IspRegValueTableWM(IspHalHandle_t *handle, volatile void *pVirtBankBase, IspRegValueTableWM_t *pIspRegTable, u16 nTableLength);
void IspRegPoll(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask, u32 u32TimeoutNs);

void IspRegW(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal)
{
    volatile u16 *pRegBase;

    if (handle->pIspHalRegCmdQ)
    {
        handle->pIspHalRegCmdQ->RegW(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)pVirtBase) >> 1) + nOffset, nVal);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        pRegBase[nOffset] = nVal;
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

void IspRegWM(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask)
{
    volatile u16 *pRegBase;

    nVal = nVal << RegBitShift(nMask);

    if (handle && handle->pIspHalRegCmdQ)
    {
        handle->pIspHalRegCmdQ->RegWM(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)pVirtBase) >> 1) + nOffset, nVal, nMask);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        pRegBase[nOffset] = (pRegBase[nOffset] & ~nMask) | (nVal & nMask);
    }
}

void IspRegIndexTableWM(IspHalHandle_t *handle, volatile void *pVirtBankBase, void *pSrcShadow, IspRegIndexTableWM_t *pIspRegTable, u16 nTableLength)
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
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u32RegAddr = (IspSysRegV2R((void *)pVirtBankBase) >> 1) + nRegOffset;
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

void IspRegValueTableWM(IspHalHandle_t *handle, volatile void *pVirtBankBase, IspRegValueTableWM_t *pIspRegTable, u16 nTableLength)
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
            g_tIspCmdqRegMultiWriteMaskBuffer[i].u32RegAddr = (IspSysRegV2R((void *)pVirtBankBase) >> 1) + nRegOffset;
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

void IspRegPoll(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask, u32 u32TimeoutNs)
{
    volatile u16 *pRegBase;
    u32 u32Cnt;
    u32 u32TimeoutUs;

    if (handle->pIspHalRegCmdQ && handle->pIspHalRegCmdQ->RegPollWait)
    {
        handle->pIspHalRegCmdQ->RegPollWait(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)pVirtBase) >> 1) + nOffset, nVal, nMask, u32TimeoutNs);
    }
    else
    {
        pRegBase = (u16 *)pVirtBase;
        u32TimeoutUs = u32TimeoutNs / 1000;
        for (u32Cnt = 0; u32Cnt != u32TimeoutUs; u32Cnt++)
        {
            if ((pRegBase[nOffset] & nMask) == nVal)
                break;
            CamOsUsDelay(1);
        }
    }
}

void IspRegDelay(IspHalHandle_t *handle, u32 u32TimeoutNs)
{
    IspCmdqIf_t *pIVar1;

    pIVar1 = handle->pIspHalRegCmdQ;
    if ((pIVar1 != NULL) && (pIVar1->CmdDelay != NULL))
    {
        (*pIVar1->CmdDelay)(handle->nDevId,pIVar1,u32TimeoutNs);
        return;
    }
    if (30999 < u32TimeoutNs)
    {
        CamOsUsSleep(u32TimeoutNs / 1000);
        return;
    }
    CamOsUsDelay(u32TimeoutNs / 1000);
}
