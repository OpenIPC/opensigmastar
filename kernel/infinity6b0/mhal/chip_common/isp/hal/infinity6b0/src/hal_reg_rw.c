#include "../pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../pub/iNfinity6b0_reg_isp_af.h"
#include "../pub/iNfinity6b0_reg_isp_af1.h"
#include "../pub/iNfinity6b0_reg_isp_alsc.h"
#include "../pub/iNfinity6b0_reg_isp_bnr.h"
#include "../pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../pub/iNfinity6b0_reg_isp_ci.h"
#include "../pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../pub/iNfinity6b0_reg_isp_decomp.h"
#include "../pub/iNfinity6b0_reg_isp_dma_fbc.h"
#include "../pub/iNfinity6b0_reg_isp_dma0.h"
#include "../pub/iNfinity6b0_reg_isp_dma1.h"
#include "../pub/iNfinity6b0_reg_isp_dpc.h"
#include "../pub/iNfinity6b0_reg_isp_gain0.h"
#include "../pub/iNfinity6b0_reg_isp_gain1.h"
#include "../pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../pub/iNfinity6b0_reg_isp_hdr.h"
#include "../pub/iNfinity6b0_reg_isp_log.h"
#include "../pub/iNfinity6b0_reg_isp_lsc.h"
#include "../pub/iNfinity6b0_reg_isp_mload.h"
#include "../pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../pub/iNfinity6b0_reg_isp_rot.h"
#include "../pub/iNfinity6b0_reg_isp_shp.h"
#include "../pub/iNfinity6b0_reg_isp_sta.h"
#include "../pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../pub/iNfinity6b0_reg_isp_yee0.h"
#include "../pub/iNfinity6b0_reg_isp_yee1.h"
#include "../pub/iNfinity6b0_reg_isp_yee2.h"
#include "../pub/iNfinity6b0_reg_isp_yuv.h"
#include "../pub/iNfinity6b0_reg_isp0.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../inc/hal_reg_rw.h"
#include "../../../common/isp_mem_api.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u32 u32RegAddr;
    u16 u16RegValue;
    u16 u16RegMask;
} tIspCmdqRegMultiWriteMask;

extern isp_handle_t *g_pIspHalHandler;

void ISP_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal);
void ISP_RegWM(void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask);
unsigned char _RegBitShift(short unsigned int nBitmask);
void ISP_RegIndexTableWM(void *pVirtBankBase, void *pSrcShadow, tIspRegIndexTableWM *pIspRegTable, short unsigned int nTableLength);
void ISP_RegValueTableWM(void *pVirtBankBase, tIspRegValueTableWM *pIspRegTable, short unsigned int nTableLength);

tIspCmdqRegMultiWriteMask g_tIspCmdqRegMultiWriteMaskBuffer[150];

void ISP_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal)
{
    isp_handle_t *handle = (isp_handle_t *)hHnd;
    volatile u16 *pRegBase;

    if (handle->pIspHalRegCmdQ)
    {
        handle->pIspHalRegCmdQ->RegW(handle->pIspHalRegCmdQ, (IspSysRegV2R(pVirtBase) >> 1) + nOffset, nVal);
    }
    else
    {
        pRegBase = (volatile u16 *)pVirtBase;
        pRegBase[nOffset] = nVal;
    }
}

void ISP_RegWM(void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask)
{
    u8 nShift = _RegBitShift(nMask);

    if (g_pIspHalHandler && g_pIspHalHandler->pIspHalRegCmdQ)
    {
        g_pIspHalHandler->pIspHalRegCmdQ->RegWM(g_pIspHalHandler->pIspHalRegCmdQ, (IspSysRegV2R(pVirtBase) >> 1) + nOffset, nVal << nShift, nMask);
    }
    else
        ((volatile u16 *)pVirtBase)[nOffset] = (((volatile u16 *)pVirtBase)[nOffset] & ~nMask) | ((nVal << nShift) & nMask);
}

unsigned char _RegBitShift(short unsigned int nBitmask)
{
    u8 n;

    for (n = 0; n < 16; n++)
    {
        if (nBitmask & (1 << n))
            return n;
    }
    return n;
}

void ISP_RegIndexTableWM(void *pVirtBankBase, void *pSrcShadow, tIspRegIndexTableWM *pIspRegTable, short unsigned int nTableLength)
{
    u16 nOffset;
    u16 nBitmask;
    s8 sVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    tIspCmdqRegMultiWriteMask *ptVar6;

    uVar3 = nTableLength;
    if ((pVirtBankBase != NULL) && (pSrcShadow != NULL))
    {
        ptVar6 = g_tIspCmdqRegMultiWriteMaskBuffer;
        for (uVar5 = 0; uVar5 != uVar3; uVar5 = uVar5 + 1)
        {
            nOffset = pIspRegTable[uVar5].nOffsetReg;
            nBitmask = pIspRegTable[uVar5].nMaskReg;
            sVar1 = _RegBitShift(nBitmask);
            uVar4 = (int)(u32)*(u16 *)((int)pSrcShadow + (u32)nOffset * 2) >> sVar1;
            if (g_pIspHalHandler != NULL && g_pIspHalHandler->pIspHalRegCmdQ != NULL && 0x95 >= (uVar5 & 0xffff))
            {
                uVar2 = IspSysRegV2R(pVirtBankBase);
                ptVar6->u16RegMask = nBitmask;
                ptVar6->u32RegAddr = nOffset + (uVar2 >> 1);
                ptVar6->u16RegValue = (u16)((uVar4 & 0xffff) << sVar1);
                if (((uVar3 - 1 == uVar5) || ((uVar5 & 0xffff) == 0x95)) && ((*g_pIspHalHandler->pIspHalRegCmdQ->RegWMaskMulti) (g_pIspHalHandler->pIspHalRegCmdQ,g_tIspCmdqRegMultiWriteMaskBuffer, nTableLength), 0x96 < uVar3))
                    CamOsPrintf("\n---===Warning! [%s], actual length = %d, Max = %d", __FUNCTION__, uVar3, 0x96);
            }
            else
                ISP_RegWM(pVirtBankBase,nOffset,uVar4,nBitmask);
            ptVar6 = ptVar6 + 1;
        }
    }
}

void ISP_RegValueTableWM(void *pVirtBankBase, tIspRegValueTableWM *pIspRegTable, short unsigned int nTableLength)
{
    u16 nVal;
    u16 nMask;
    s8 sVar1;
    u32 uVar3;
    tIspCmdqRegMultiWriteMask *ptVar4;
    u32 uVar5;

    uVar3 = nTableLength;
    if (pVirtBankBase != NULL)
    {
        ptVar4 = g_tIspCmdqRegMultiWriteMaskBuffer;
        for (uVar5 = 0; uVar5 != uVar3; uVar5 = uVar5 + 1)
        {
            nMask = pIspRegTable->nMaskReg;
            nVal = pIspRegTable->nValue;
            if (g_pIspHalHandler != NULL && g_pIspHalHandler->pIspHalRegCmdQ != NULL && 0x95 >= (uVar5 & 0xffff))
            {
                ptVar4->u32RegAddr = pIspRegTable->nOffsetReg + (IspSysRegV2R(pVirtBankBase) >> 1);
                sVar1 = _RegBitShift(nMask);
                ptVar4->u16RegMask = nMask;
                ptVar4->u16RegValue = nVal << sVar1;
                if (((uVar3 - 1 == uVar5) || ((uVar5 & 0xffff) == 0x95)) && ((*g_pIspHalHandler->pIspHalRegCmdQ->RegWMaskMulti) (g_pIspHalHandler->pIspHalRegCmdQ,g_tIspCmdqRegMultiWriteMaskBuffer, nTableLength), 0x96 < uVar3))
                    CamOsPrintf("\n---===Warning! [%s], actual length = %d, Max = %d", __FUNCTION__, uVar3, 0x96);
            }
            else
                ISP_RegWM(pVirtBankBase,pIspRegTable->nOffsetReg,nVal,nMask);
            ptVar4 = ptVar4 + 1;
            pIspRegTable = pIspRegTable + 1;
        }
    }
}
