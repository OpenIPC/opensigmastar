#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../drv/inc/mload_common.h"
#include "../inc/hal_mload.h"

#define MLOAD_ISP_BANK 0x130D
#define MLOAD_ISP_INT_BANK 0x1302

inline int ISP_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);

int g_tShadIdToSramIdTable[eSHAD_MLOAD_MAX][2] = {
    {eSHAD_MLOAD_ALSC_H, M6_MLOAD_ID_ALSC_H},
    {eSHAD_MLOAD_ALSC_V, M6_MLOAD_ID_ALSC_V},
    {eSHAD_MLOAD_ALSC_P0, M6_MLOAD_ID_ALSC_P0},
    {eSHAD_MLOAD_YUV_GM, M6_MLOAD_ID_YUV_GM},
    {eSHAD_MLOAD_ROI_GM, M6_MLOAD_ID_ROI_GM},
    {eSHAD_MLOAD_DEF, M6_MLOAD_ID_DEF},
    {eSHAD_MLOAD_NON_LINEAR, M6_MLOAD_ID_NON_LINEAR},
    {eSHAD_MLOAD_LINEAR, M6_MLOAD_ID_LINEAR},
    {eSHAD_MLOAD_WDR_LPF, M6_MLOAD_ID_WDR_LPF},
    {eSHAD_MLOAD_WDR_FMAP_BACK, M6_MLOAD_ID_WDR_FMAP_BACK},
    {eSHAD_MLOAD_WDR_FMAP_FORE, M6_MLOAD_ID_WDR_FMAP_FORE},
    {eSHAD_MLOAD_WDR_ALPHA, M6_MLOAD_ID_WDR_ALPHA},
    {eSHAD_MLOAD_WDR_SAT, M6_MLOAD_ID_WDR_SAT},
    {eSHAD_MLOAD_GM12TO10, M6_MLOAD_ID_GM12TO10},
};

void ISP_MLoadPatchDomain(MloadCmdqIf_t *pCmqInterface_t)
{
}

void ISP_MLoadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, u32 u32TempPhyAddr)
{
    if (mload_mem_cfg == NULL || pTempVirAddr == NULL || u32TempPhyAddr == 0)
    {
        return;
    }

    memset(mload_mem_cfg, 0, sizeof(MLOAD_IQ_MEM));

    mload_mem_cfg->length = sizeof(M6_MLoadLayout_t);

    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_ALSC_H] = sizeof(((M6_MLoadLayout_t *)0)->m6_alsc_h);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_ALSC_V] = sizeof(((M6_MLoadLayout_t *)0)->m6_alsc_v);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_ALSC_P0] = sizeof(((M6_MLoadLayout_t *)0)->m6_alsc_p0);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_YUV_GM] = sizeof(((M6_MLoadLayout_t *)0)->m6_yuv_gm);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_ROI_GM] = sizeof(((M6_MLoadLayout_t *)0)->m6_roi_gm);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_DEF] = sizeof(((M6_MLoadLayout_t *)0)->m6_def);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_NON_LINEAR] = sizeof(((M6_MLoadLayout_t *)0)->m6_non_linear);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_LINEAR] = sizeof(((M6_MLoadLayout_t *)0)->m6_linear);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_WDR_LPF] = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_lpf);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_WDR_FMAP_BACK] = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_fmap_back);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_WDR_FMAP_FORE] = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_fmap_fore);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_WDR_ALPHA] = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_alpha);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_WDR_SAT] = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_sat);
    mload_mem_cfg->tblRealSize[M6_MLOAD_ID_GM12TO10] = sizeof(((M6_MLoadLayout_t *)0)->m6_gm12to10);

    mload_mem_cfg->tblOffset[M6_MLOAD_ID_ALSC_H] = offsetof(M6_MLoadLayout_t, m6_alsc_h);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_ALSC_V] = offsetof(M6_MLoadLayout_t, m6_alsc_v);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_ALSC_P0] = offsetof(M6_MLoadLayout_t, m6_alsc_p0);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_YUV_GM] = offsetof(M6_MLoadLayout_t, m6_yuv_gm);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_ROI_GM] = offsetof(M6_MLoadLayout_t, m6_roi_gm);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_DEF] = offsetof(M6_MLoadLayout_t, m6_def);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_NON_LINEAR] = offsetof(M6_MLoadLayout_t, m6_non_linear);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_LINEAR] = offsetof(M6_MLoadLayout_t, m6_linear);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_WDR_LPF] = offsetof(M6_MLoadLayout_t, m6_wdr_lpf);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_WDR_FMAP_BACK] = offsetof(M6_MLoadLayout_t, m6_wdr_fmap_back);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_WDR_FMAP_FORE] = offsetof(M6_MLoadLayout_t, m6_wdr_fmap_fore);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_WDR_ALPHA] = offsetof(M6_MLoadLayout_t, m6_wdr_alpha);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_WDR_SAT] = offsetof(M6_MLoadLayout_t, m6_wdr_sat);
    mload_mem_cfg->tblOffset[M6_MLOAD_ID_GM12TO10] = offsetof(M6_MLoadLayout_t, m6_gm12to10);

    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_ALSC_H] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_ALSC_V] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_ALSC_P0] = 8;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_YUV_GM] = 8;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_ROI_GM] = 8;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_DEF] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_NON_LINEAR] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_LINEAR] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_WDR_LPF] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_WDR_FMAP_BACK] = 2;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_WDR_FMAP_FORE] = 2;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_WDR_ALPHA] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_WDR_SAT] = 4;
    mload_mem_cfg->tblSramWidth[M6_MLOAD_ID_GM12TO10] = 8;

    mload_mem_cfg->pVirAddr = pTempVirAddr;
    mload_mem_cfg->u32physAddr = u32TempPhyAddr;

    memset(pTempVirAddr, 0, sizeof(M6_MLoadLayout_t));
}

int _IspMloadGetMaxShdId(void)
{
    return eSHAD_MLOAD_GM12TO10;
}

inline int _IspMloadLayoutGetSize(M6_IspMloadID_e eIds)
{
    int iSize = 0;

    switch (eIds)
    {
        case M6_MLOAD_ID_ALSC_H:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_alsc_h);
            break;
        case M6_MLOAD_ID_ALSC_V:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_alsc_v);
            break;
        case M6_MLOAD_ID_ALSC_P0:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_alsc_p0);
            break;
        case M6_MLOAD_ID_YUV_GM:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_yuv_gm);
            break;
        case M6_MLOAD_ID_ROI_GM:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_roi_gm);
            break;
        case M6_MLOAD_ID_DEF:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_def);
            break;
        case M6_MLOAD_ID_NON_LINEAR:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_non_linear);
            break;
        case M6_MLOAD_ID_LINEAR:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_linear);
            break;
        case M6_MLOAD_ID_WDR_LPF:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_lpf);
            break;
        case M6_MLOAD_ID_WDR_FMAP_BACK:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_fmap_back);
            break;
        case M6_MLOAD_ID_WDR_FMAP_FORE:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_fmap_fore);
            break;
        case M6_MLOAD_ID_WDR_ALPHA:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_alpha);
            break;
        case M6_MLOAD_ID_WDR_SAT:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_sat);
            break;
        case M6_MLOAD_ID_GM12TO10:
            iSize = sizeof(((M6_MLoadLayout_t *)0)->m6_gm12to10);
            break;
        default:
            iSize = 0;
            break;
    }

    return iSize;
}

M6_IspMloadID_e _IspMloadConvertIDs(M6_eMLOAD_SHAD_ENUM eMloadShdEnumId)
{
    int i;

    for (i = 0; i < eSHAD_MLOAD_MAX; i++)
    {
        if (g_tShadIdToSramIdTable[i][0] == eMloadShdEnumId)
        {
            return g_tShadIdToSramIdTable[i][1];
        }
    }

    return -1;
}

void *_IspMloadLayoutConvertBuffAddr(M6_IspMloadID_e eIds, M6_MLoadLayout *pMloadLayoutShd)
{
    void *pRetAddr = NULL;

    if (pMloadLayoutShd == NULL)
    {
        return NULL;
    }

    switch (eIds)
    {
        case M6_MLOAD_ID_ALSC_H:
            pRetAddr = pMloadLayoutShd->m6_alsc_h;
            break;
        case M6_MLOAD_ID_ALSC_V:
            pRetAddr = pMloadLayoutShd->m6_alsc_v;
            break;
        case M6_MLOAD_ID_ALSC_P0:
            pRetAddr = pMloadLayoutShd->m6_alsc_p0;
            break;
        case M6_MLOAD_ID_YUV_GM:
            pRetAddr = pMloadLayoutShd->m6_yuv_gm;
            break;
        case M6_MLOAD_ID_ROI_GM:
            pRetAddr = pMloadLayoutShd->m6_roi_gm;
            break;
        case M6_MLOAD_ID_DEF:
            pRetAddr = pMloadLayoutShd->m6_def;
            break;
        case M6_MLOAD_ID_NON_LINEAR:
            pRetAddr = pMloadLayoutShd->m6_non_linear;
            break;
        case M6_MLOAD_ID_LINEAR:
            pRetAddr = pMloadLayoutShd->m6_linear;
            break;
        case M6_MLOAD_ID_WDR_LPF:
            pRetAddr = pMloadLayoutShd->m6_wdr_lpf;
            break;
        case M6_MLOAD_ID_WDR_FMAP_BACK:
            pRetAddr = pMloadLayoutShd->m6_wdr_fmap_back;
            break;
        case M6_MLOAD_ID_WDR_FMAP_FORE:
            pRetAddr = pMloadLayoutShd->m6_wdr_fmap_fore;
            break;
        case M6_MLOAD_ID_WDR_ALPHA:
            pRetAddr = pMloadLayoutShd->m6_wdr_alpha;
            break;
        case M6_MLOAD_ID_WDR_SAT:
            pRetAddr = pMloadLayoutShd->m6_wdr_sat;
            break;
        case M6_MLOAD_ID_GM12TO10:
            pRetAddr = pMloadLayoutShd->m6_gm12to10;
            break;
        default:
            pRetAddr = NULL;
            break;
    }

    return pRetAddr;
}

int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, M6_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    int eStartShdId = 0;
    int eEndShdId = -1;
    M6_IspMloadID_e eMloadId;
    void *pBuffAddr;
    int iResult = -1;

    while (eMloadIdActType & (IC_MLOAD_ID_ACT_FRAME_ACTIVE | IC_MLOAD_ID_ACT_FRAME_BLANK))
    {
        if (eMloadIdActType & IC_MLOAD_ID_ACT_FRAME_ACTIVE)
        {
            eStartShdId = eSHAD_MLOAD_ALSC_H;
            eEndShdId = eSHAD_MLOAD_GM12TO10;
            eMloadIdActType &= ~IC_MLOAD_ID_ACT_FRAME_ACTIVE;
        }
        else if (eMloadIdActType & IC_MLOAD_ID_ACT_FRAME_BLANK)
        {
            eStartShdId = 0;
            eEndShdId = -1;
            eMloadIdActType &= ~IC_MLOAD_ID_ACT_FRAME_BLANK;
        }

        for (; eStartShdId <= eEndShdId; eStartShdId++)
        {
            if ((eMloadIdActType & IC_MLOAD_ID_ACT_FORCE) || pMloadShd->iDirty[eStartShdId])
            {
                pMloadShd->iDirty[eStartShdId] = 0;

                eMloadId = _IspMloadConvertIDs(eStartShdId);
                if (eMloadId == (M6_IspMloadID_e)-1)
                {
                    continue;
                }

                pBuffAddr = _IspMloadLayoutConvertBuffAddr(eMloadId, (M6_MLoadLayout *)&pMloadShd->tShd);
                if (pBuffAddr == NULL)
                {
                    continue;
                }

                if (ISP_MLoadTableSet(g_tShadIdToSramIdTable[eStartShdId][1], pBuffAddr, mload_mem_cfg) == 0)
                {
                    iResult = 0;
                }
            }
        }
    }

    if (iResult == 0)
    {
        if (eMloadIdActType & IC_MLOAD_ID_ACT_SKIP_WAIT_HW_NOT_BUSY)
            mload_mem_cfg->bSkipWaitHwNotBusy = 1;
        else
            mload_mem_cfg->bSkipWaitHwNotBusy = 0;
    }

    return iResult;
}

int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, M6_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    return -1;
}

int _CheckSramIdValid(int SramId)
{
    int i;

    for (i = 0; i < eSHAD_MLOAD_MAX; i++)
    {
        if (g_tShadIdToSramIdTable[i][1] == SramId)
        {
            return 0;
        }
    }

    return -1;
}

int ISP_MLoadTableSet(M6_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg)
{
    void *address;

    if (table == NULL || mload_mem_cfg == NULL)
    {
        return -1;
    }

    if (_CheckSramIdValid(idx) == -1)
    {
        return -1;
    }

    address = mload_mem_cfg->pVirAddr + mload_mem_cfg->tblOffset[idx];
    memcpy(address, table, mload_mem_cfg->tblRealSize[idx]);
    mload_mem_cfg->bDirty[idx] = 1;

    return 0;
}

const u16 *ISP_MLoadTableGet(M6_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg)
{
    void *address = NULL;

    if (mload_mem_cfg)
    {
        if (_CheckSramIdValid(idx) != -1)
        {
            address = mload_mem_cfg->pVirAddr + mload_mem_cfg->tblOffset[idx];
        }
    }

    return address;
}

int ISP_MLoadGetMaxShdNum(void)
{
    return eSHAD_MLOAD_MAX;
}

int ISP_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg)
{
    int k;
    int u4OffsetIdx;
    u16 uVal;
    unsigned long tbl_addr;
    u32 u32TempWidth;
    int iResult = -1;
    int iStartId = M6_MLOAD_ID_ALSC_H;
    int iEndId = M6_MAX_MLOAD_ID_NUM;

    if (mload_mem_cfg == NULL)
    {
        return -1;
    }

    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0200, 0x0200);

    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x8000);
    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x8000);
    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x8000);
    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x8000, 0x8000);

    if (mload_mem_cfg->bSkipWaitHwNotBusy)
        uVal = 0x0000;
    else
        uVal = 0x1000;
    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, uVal, 0x1000);

    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x6000);

    for (k = iStartId; k < iEndId; k++)
    {
        if (mload_mem_cfg->bDirty[k] && k > M6_MLOAD_ID_ALSC_V)
        {
            mload_mem_cfg->bDirty[k] = 0;

            tbl_addr = mload_mem_cfg->u32physAddr + mload_mem_cfg->tblOffset[k];

            switch (mload_mem_cfg->tblSramWidth[k])
            {
                case 2:
                    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x0003);
                    break;
                case 4:
                    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0001, 0x0003);
                    break;
                case 8:
                    MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0002, 0x0003);
                    break;
            }

            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0100, 0x0100);

            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x00, k, 0x001F);

            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x03, (MloadHalUtilPHY2MIUAddr(tbl_addr) >> 4) & 0xFFFF, 0xFFFF);
            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x04, MloadHalUtilPHY2MIUAddr(tbl_addr) >> 20, 0xFFFF);

            u32TempWidth = mload_mem_cfg->tblSramWidth[k];
            if (u32TempWidth == 0)
            {
                return -1;
            }
            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x01, (mload_mem_cfg->tblRealSize[k] / u32TempWidth) - 1, 0xFFFF);

            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x02, 0x0000, 0xFFFF);

            MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x09, 0x0001, 0x0001);

            for (u4OffsetIdx = 0; u4OffsetIdx < 32; u4OffsetIdx++)
            {
                MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x09, 0x0000, 0x0001);
            }

            iResult = 0;
        }
    }

    if (iResult == 0)
    {
        MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0200, 0x0200);
        MloadRegW(pCmqInterface_t, MLOAD_ISP_BANK, 0x09, 0x0002, 0x0002);
    }

    return iResult;
}

int SCL_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg)
{
    return -1;
}

inline int ISP_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    u16 i, uVal;

    MloadDelayNs(pCmqInterface_t, 5000);

    if (pCmqInterface_t == NULL)
    {
        for (i = 0; i < timeout; i++)
        {
            MloadRegR(NULL, MLOAD_ISP_BANK, 0x0A, &uVal);
            if ((uVal & 0x0002) == 0)
            {
                return 0;
            }
            MloadDelayNs(NULL, 1000);
        }
        return -1;
    }

    MloadPollRegBit(pCmqInterface_t, MLOAD_ISP_BANK, 0x0A, 0x0000, 0x0002, 1);

    return 0;
}

int SCL_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    return -1;
}

u32 ISP_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    if (pCmqInterface_t == NULL)
    {
        ISP_WaitMloadIdle(pCmqInterface_t, timeout);
    }
    else
    {
        MloadPollRegBit(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x37, 0x0001, 0x0001, 1);
        return 0;
    }

    return -1;
}

u32 SCL_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    return -1;
}

u32 ISP_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable)
{
    if (enable)
        MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x34, 0x0000, 0x0001);
    else
        MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x34, 0x0001, 0x0001);

    MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x36, 0x0001, 0x0001);
    MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x36, 0x0000, 0x0001);

    return 0;
}

u32 SCL_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable)
{
    return -1;
}

int MLoadRead(u16 nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    u16 uVal;

    if (_CheckSramIdValid(id) == -1)
    {
        return -1;
    }

    MloadRegW(NULL, nRegBase, 0x0B, 0x0000, 0x0200);

    MloadRegW(NULL, nRegBase, 0x0B, 0x0000, 0x0100);

    uVal = (id << 8) & 0x1F00;
    MloadRegW(NULL, nRegBase, 0x00, uVal, 0x1F00);

    switch (nDataWidth)
    {
        case 2:
            MloadRegW(NULL, nRegBase, 0x0B, 0x0000, 0x0003);
            break;
        case 4:
            MloadRegW(NULL, nRegBase, 0x0B, 0x0001, 0x0003);
            break;
        case 6:
        case 8:
            MloadRegW(NULL, nRegBase, 0x0B, 0x0002, 0x0003);
            break;
    }

    MloadRegW(NULL, nRegBase, 0x05, sram_offset, 0xFFFF);

    MloadRegW(NULL, nRegBase, 0x0B, 0x0200, 0x0200);

    MloadRegW(NULL, nRegBase, 0x09, 0x0004, 0x0004);

    MloadRegW(NULL, nRegBase, 0x09, 0x0004, 0x0004);

    MloadRegR(NULL, nRegBase, 0x06, (u16 *)&output->mload_rdata[0]);
    MloadRegR(NULL, nRegBase, 0x07, (u16 *)&output->mload_rdata[1]);
    MloadRegR(NULL, nRegBase, 0x08, (u16 *)&output->mload_rdata[2]);

    MloadRegW(NULL, nRegBase, 0x0B, 0x0100, 0x0100);

    return 0;
}

int ISP_MLoadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id)
{
    u32 u32TempWidth;

    if (mload_mem_cfg == NULL)
    {
        return -1;
    }

    if (_CheckSramIdValid(id) == -1)
    {
        return -1;
    }

    u32TempWidth = mload_mem_cfg->tblSramWidth[id];
    if (u32TempWidth == 0)
    {
        return -1;
    }

    return (mload_mem_cfg->tblRealSize[id] / u32TempWidth) - 1;
}

int ISP_MLoadGetWdrSize(void)
{
    return sizeof(((M6_MLoadLayout_t *)0)->m6_wdr_lpf);
}

int ISP_MLoadUT_InitShdContent(M6_tDrvMloadShd_t *pMloadShd, char cPattern)
{
    int eStartShdId = eSHAD_MLOAD_ALSC_H;
    int eEndShdId = eSHAD_MLOAD_GM12TO10;
    M6_IspMloadID_e eMloadId;
    void *pBuffAddr;
    int iResult = -1;
    int i, iSize;

    if (pMloadShd == NULL)
    {
        return -1;
    }

    for (; eStartShdId <= eEndShdId; eStartShdId++)
    {
        eMloadId = _IspMloadConvertIDs(eStartShdId);

        pBuffAddr = _IspMloadLayoutConvertBuffAddr(eMloadId, (M6_MLoadLayout *)&pMloadShd->tShd);
        iSize = _IspMloadLayoutGetSize(eMloadId);

        if (pBuffAddr && iSize)
        {
            for (i = 0; i < iSize; i++)
            {
                if (cPattern == 0)
                    ((u8 *)pBuffAddr)[i] = i;
                else
                    ((u8 *)pBuffAddr)[i] = cPattern;
            }
            pMloadShd->iDirty[eStartShdId] = 1;
            iResult = 0;
        }
    }

    return iResult;
}
