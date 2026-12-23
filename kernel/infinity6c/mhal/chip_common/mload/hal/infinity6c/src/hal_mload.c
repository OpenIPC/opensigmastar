#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../drv/inc/mload_common.h"
#include "../inc/hal_mload.h"

#define MLOAD_ISP_BANK 0x130D
#define MLOAD_ISP_INT_BANK 0x1302

#define MLOAD_ACT_FRAME_ACTIVE           0x01
#define MLOAD_ACT_FRAME_BLANK            0x02
#define MLOAD_ACT_SKIP_WAIT_HW_NOT_BUSY  0x40
#define MLOAD_ACT_FORCE                  0x80

int HalMloadCheckSramIdValid(int SramId);
inline int HalIspWaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 HalIspWaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 HalSclWaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 HalIspEnableMloadIntr(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u8 enable);
u32 HalSclEnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable);

int g_tShadIdToSramIdTable[E_SHAD_MLOAD_MAX][2] = {
    {E_SHAD_MLOAD_ALSC_P0, E_I6C_MLOAD_ID_ALSC_P0},
    {E_SHAD_MLOAD_YUV_GM, E_I6C_MLOAD_ID_YUV_GM},
    {E_SHAD_MLOAD_ROI_GM, E_I6C_MLOAD_ID_ROI_GM},
    {E_SHAD_MLOAD_DEF, E_I6C_MLOAD_ID_DEF},
    {E_SHAD_MLOAD_WDR_TBL0, E_I6C_MLOAD_ID_WDR_TBL0},
    {E_SHAD_MLOAD_WDR_TBL1, E_I6C_MLOAD_ID_WDR_TBL1},
    {E_SHAD_MLOAD_WDR_TBL2, E_I6C_MLOAD_ID_WDR_TBL2},
    {E_SHAD_MLOAD_FPN, E_I6C_MLOAD_ID_FPN},
    {E_SHAD_MLOAD_FPN_DF, E_I6C_MLOAD_ID_FPN_DF},
    {E_SHAD_MLOAD_FPN_DF_H, E_I6C_MLOAD_ID_FPN_DF_H},
    {E_SHAD_MLOAD_FPN_DF_V, E_I6C_MLOAD_ID_FPN_DF_V},
    {E_SHAD_MLOAD_GM12TO10, E_I6C_MLOAD_ID_GM12TO10},
};

void HalMloadPatchDomain(MloadCmdqIf_t *pCmqInterface_t)
{
}

void HalMloadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, ss_miu_addr_t u32TempPhyAddr)
{
    if (mload_mem_cfg == NULL || pTempVirAddr == NULL || u32TempPhyAddr == 0)
    {
        return;
    }

    memset(mload_mem_cfg, 0, sizeof(MLOAD_IQ_MEM));

    mload_mem_cfg->length = sizeof(I6cMLoadLayout_t);

    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_ALSC_P0] = sizeof(((I6cMLoadLayout_t *)0)->i6c_alsc_p0);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_YUV_GM] = sizeof(((I6cMLoadLayout_t *)0)->i6c_yuv_gm);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_ROI_GM] = sizeof(((I6cMLoadLayout_t *)0)->i6c_roi_gm);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_DEF] = sizeof(((I6cMLoadLayout_t *)0)->i6c_def);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_WDR_TBL0] = sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl0);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_WDR_TBL1] = sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl1);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_WDR_TBL2] = sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl2);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_FPN] = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_FPN_DF] = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn_df);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_FPN_DF_H] = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn_df_h);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_FPN_DF_V] = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn_df_v);
    mload_mem_cfg->tblRealSize[E_I6C_MLOAD_ID_GM12TO10] = sizeof(((I6cMLoadLayout_t *)0)->i6c_gm12to10);

    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_ALSC_P0] = offsetof(I6cMLoadLayout_t, i6c_alsc_p0);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_YUV_GM] = offsetof(I6cMLoadLayout_t, i6c_yuv_gm);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_ROI_GM] = offsetof(I6cMLoadLayout_t, i6c_roi_gm);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_DEF] = offsetof(I6cMLoadLayout_t, i6c_def);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_WDR_TBL0] = offsetof(I6cMLoadLayout_t, i6c_wdr_tbl0);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_WDR_TBL1] = offsetof(I6cMLoadLayout_t, i6c_wdr_tbl1);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_WDR_TBL2] = offsetof(I6cMLoadLayout_t, i6c_wdr_tbl2);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_FPN] = offsetof(I6cMLoadLayout_t, i6c_fpn);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_FPN_DF] = offsetof(I6cMLoadLayout_t, i6c_fpn_df);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_FPN_DF_H] = offsetof(I6cMLoadLayout_t, i6c_fpn_df_h);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_FPN_DF_V] = offsetof(I6cMLoadLayout_t, i6c_fpn_df_v);
    mload_mem_cfg->tblOffset[E_I6C_MLOAD_ID_GM12TO10] = offsetof(I6cMLoadLayout_t, i6c_gm12to10);

    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_ALSC_P0] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_YUV_GM] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_ROI_GM] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_DEF] = 4;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_WDR_TBL0] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_WDR_TBL1] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_WDR_TBL2] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_FPN] = 2;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_FPN_DF] = 8;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_FPN_DF_H] = 4;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_FPN_DF_V] = 4;
    mload_mem_cfg->tblSramWidth[E_I6C_MLOAD_ID_GM12TO10] = 8;

    mload_mem_cfg->pVirAddr = pTempVirAddr;
    mload_mem_cfg->u32physAddr = u32TempPhyAddr;

    memset(pTempVirAddr, 0, sizeof(I6cMLoadLayout_t));
}

int HalMloadGetMaxShdId(void)
{
    return E_SHAD_MLOAD_GM12TO10;
}

inline int HalMloadLayoutGetSize(I6C_IspMloadID_e eIds)
{
    int iSize = 0;

    switch (eIds)
    {
        case E_I6C_MLOAD_ID_ALSC_P0:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_alsc_p0);
            break;
        case E_I6C_MLOAD_ID_YUV_GM:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_yuv_gm);
            break;
        case E_I6C_MLOAD_ID_ROI_GM:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_roi_gm);
            break;
        case E_I6C_MLOAD_ID_DEF:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_def);
            break;
        case E_I6C_MLOAD_ID_WDR_TBL0:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl0);
            break;
        case E_I6C_MLOAD_ID_WDR_TBL1:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl1);
            break;
        case E_I6C_MLOAD_ID_WDR_TBL2:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl2);
            break;
        case E_I6C_MLOAD_ID_FPN:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn);
            break;
        case E_I6C_MLOAD_ID_FPN_DF:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn_df);
            break;
        case E_I6C_MLOAD_ID_FPN_DF_H:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn_df_h);
            break;
        case E_I6C_MLOAD_ID_FPN_DF_V:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_fpn_df_v);
            break;
        case E_I6C_MLOAD_ID_GM12TO10:
            iSize = sizeof(((I6cMLoadLayout_t *)0)->i6c_gm12to10);
            break;
        default:
            iSize = 0;
            break;
    }

    return iSize;
}

I6C_IspMloadID_e HalMloadConvertIDs(I6C_MloadShadEnum_e eMloadShdEnumId)
{
    int i;

    for (i = 0; i < E_SHAD_MLOAD_MAX; i++)
    {
        if (g_tShadIdToSramIdTable[i][0] == eMloadShdEnumId)
        {
            return g_tShadIdToSramIdTable[i][1];
        }
    }

    return -1;
}

void *HalMloadLayoutConvertBuffAddr(I6C_IspMloadID_e eIds, I6cMLoadLayout_t *pMloadLayoutShd)
{
    void *pRetAddr = NULL;

    if (pMloadLayoutShd == NULL)
    {
        return NULL;
    }

    switch (eIds)
    {
        case E_I6C_MLOAD_ID_ALSC_P0:
            pRetAddr = pMloadLayoutShd->i6c_alsc_p0;
            break;
        case E_I6C_MLOAD_ID_YUV_GM:
            pRetAddr = pMloadLayoutShd->i6c_yuv_gm;
            break;
        case E_I6C_MLOAD_ID_ROI_GM:
            pRetAddr = pMloadLayoutShd->i6c_roi_gm;
            break;
        case E_I6C_MLOAD_ID_DEF:
            pRetAddr = pMloadLayoutShd->i6c_def;
            break;
        case E_I6C_MLOAD_ID_WDR_TBL0:
            pRetAddr = pMloadLayoutShd->i6c_wdr_tbl0;
            break;
        case E_I6C_MLOAD_ID_WDR_TBL1:
            pRetAddr = pMloadLayoutShd->i6c_wdr_tbl1;
            break;
        case E_I6C_MLOAD_ID_WDR_TBL2:
            pRetAddr = pMloadLayoutShd->i6c_wdr_tbl2;
            break;
        case E_I6C_MLOAD_ID_FPN:
            pRetAddr = pMloadLayoutShd->i6c_fpn;
            break;
        case E_I6C_MLOAD_ID_FPN_DF:
            pRetAddr = pMloadLayoutShd->i6c_fpn_df;
            break;
        case E_I6C_MLOAD_ID_FPN_DF_H:
            pRetAddr = pMloadLayoutShd->i6c_fpn_df_h;
            break;
        case E_I6C_MLOAD_ID_FPN_DF_V:
            pRetAddr = pMloadLayoutShd->i6c_fpn_df_v;
            break;
        case E_I6C_MLOAD_ID_GM12TO10:
            pRetAddr = pMloadLayoutShd->i6c_gm12to10;
            break;
        default:
            pRetAddr = NULL;
            break;
    }

    return pRetAddr;
}

int HalIspMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6C_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType)
{
    int eStartShdId = 0;
    int eEndShdId = -1;
    I6C_IspMloadID_e eMloadId;
    void *pBuffAddr;
    int iResult = -1;

    while (nMloadIdActType & (MLOAD_ACT_FRAME_ACTIVE | MLOAD_ACT_FRAME_BLANK))
    {
        if (nMloadIdActType & MLOAD_ACT_FRAME_ACTIVE)
        {
            eStartShdId = E_SHAD_MLOAD_ALSC_P0;
            eEndShdId = E_SHAD_MLOAD_GM12TO10;
            nMloadIdActType &= ~MLOAD_ACT_FRAME_ACTIVE;
        }
        else if (nMloadIdActType & MLOAD_ACT_FRAME_BLANK)
        {
            eStartShdId = 0;
            eEndShdId = -1;
            nMloadIdActType &= ~MLOAD_ACT_FRAME_BLANK;
        }

        for (; eStartShdId <= eEndShdId; eStartShdId++)
        {
            if ((nMloadIdActType & MLOAD_ACT_FORCE) || pMloadShd->iDirty[eStartShdId])
            {
                pMloadShd->iDirty[eStartShdId] = 0;

                eMloadId = HalMloadConvertIDs(eStartShdId);
                if (eMloadId == (I6C_IspMloadID_e)-1)
                {
                    continue;
                }

                pBuffAddr = HalMloadLayoutConvertBuffAddr(eMloadId, &pMloadShd->tShd);
                if (pBuffAddr == NULL)
                {
                    continue;
                }

                if (HalMloadTableSet(g_tShadIdToSramIdTable[eStartShdId][1], pBuffAddr, mload_mem_cfg) == 0)
                {
                    iResult = 0;
                }
            }
        }
    }

    if (iResult == 0)
    {
        if (nMloadIdActType & MLOAD_ACT_SKIP_WAIT_HW_NOT_BUSY)
            mload_mem_cfg->bSkipWaitHwNotBusy = 1;
        else
            mload_mem_cfg->bSkipWaitHwNotBusy = 0;
    }

    return iResult;
}

int HalSclMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6C_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType)
{
    return -1;
}

int HalMloadCheckSramIdValid(int SramId)
{
    int i;

    for (i = 0; i < E_SHAD_MLOAD_MAX; i++)
    {
        if (g_tShadIdToSramIdTable[i][1] == SramId)
        {
            return 0;
        }
    }

    return -1;
}

int HalMloadTableSet(I6C_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg)
{
    void *address;

    if (table == NULL || mload_mem_cfg == NULL)
    {
        return -1;
    }

    if (HalMloadCheckSramIdValid(idx) == -1)
    {
        return -1;
    }

    address = mload_mem_cfg->pVirAddr + mload_mem_cfg->tblOffset[idx];
    memcpy(address, table, mload_mem_cfg->tblRealSize[idx]);
    mload_mem_cfg->bDirty[idx] = 1;

    return 0;
}

const u16 *HalMloadTableGet(I6C_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg)
{
    void *address = NULL;

    if (mload_mem_cfg)
    {
        if (HalMloadCheckSramIdValid(idx) != -1)
        {
            address = mload_mem_cfg->pVirAddr + mload_mem_cfg->tblOffset[idx];
        }
    }

    return address;
}

int HalMloadGetMaxShdNum(void)
{
    return E_SHAD_MLOAD_MAX;
}

int HalIspMloadApply(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg)
{
    int k;
    int u4OffsetIdx;
    u16 uVal;
    ss_miu_addr_t u64TblAddr;
    u32 u32TempWidth;
    int iResult = -1;
    int iStartId = E_I6C_MLOAD_ID_ALSC_P0;
    int iEndId = E_I6C_MAX_MLOAD_ID_NUM;

    if (mload_mem_cfg == NULL)
    {
        return -1;
    }

    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0200, 0x0200);

    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x8000);
    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x8000);
    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x8000);
    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x8000, 0x8000);

    if (mload_mem_cfg->bSkipWaitHwNotBusy)
        uVal = 0x0000;
    else
        uVal = 0x1000;
    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, uVal, 0x1000);

    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x6000);

    for (k = iStartId; k < iEndId; k++)
    {
        if (mload_mem_cfg->bDirty[k] && k != E_I6C_MLOAD_ID_FPN_DF_H && k != E_I6C_MLOAD_ID_FPN_DF_V)
        {
            mload_mem_cfg->bDirty[k] = 0;

            u64TblAddr = mload_mem_cfg->u32physAddr + mload_mem_cfg->tblOffset[k];

            switch (mload_mem_cfg->tblSramWidth[k])
            {
                case 2:
                    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0000, 0x0003);
                    break;
                case 4:
                    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0001, 0x0003);
                    break;
                case 8:
                    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0002, 0x0003);
                    break;
            }

            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0100, 0x0100);

            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x00, k, 0x001F);

            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x03, (MloadHalUtilPHY2MIUAddr(u64TblAddr) >> 4) & 0xFFFF, 0xFFFF);
            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x04, MloadHalUtilPHY2MIUAddr(u64TblAddr) >> 20, 0xFFFF);

            u32TempWidth = mload_mem_cfg->tblSramWidth[k];
            if (u32TempWidth == 0)
            {
                return -1;
            }
            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x01, (mload_mem_cfg->tblRealSize[k] / u32TempWidth) - 1, 0xFFFF);

            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x02, 0x0000, 0xFFFF);

            MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x09, 0x0001, 0x0001);

            for (u4OffsetIdx = 0; u4OffsetIdx < 32; u4OffsetIdx++)
            {
                MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x09, 0x0000, 0x0001);
            }

            iResult = 0;
        }
    }

    if (iResult == 0)
    {
        MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0B, 0x0200, 0x0200);
        MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x09, 0x0002, 0x0002);
    }

    return iResult;
}

int HalSclMloadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg)
{
    return -1;
}

inline int HalIspWaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    u32 nDevId = 0;
    u16 i, uVal;

    MloadDelayNs(nDevId, pCmqInterface_t, 5000);

    if (pCmqInterface_t == NULL)
    {
        for (i = 0; i < timeout; i++)
        {
            MloadRegR(nDevId, NULL, MLOAD_ISP_BANK, 0x0A, &uVal);
            if ((uVal & 0x0002) == 0)
            {
                return 0;
            }
            MloadDelayNs(nDevId, NULL, 1000);
        }
        return -1;
    }

    MloadPollRegBit(nDevId, pCmqInterface_t, MLOAD_ISP_BANK, 0x0A, 0x0000, 0x0002, 1);

    return 0;
}

int HalSclWaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    return -1;
}

u32 HalIspWaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    u32 nDevId = 0;

    if (pCmqInterface_t == NULL)
    {
        HalIspWaitMloadIdle(pCmqInterface_t, timeout);
    }
    else
    {
        MloadPollRegBit(nDevId, pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x37, 0x0001, 0x0001, 1);
        return 0;
    }

    return -1;
}

u32 HalSclWaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    return -1;
}

u32 HalIspEnableMloadIntr(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u8 enable)
{
    if (enable)
        MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x34, 0x0000, 0x0001);
    else
        MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x34, 0x0001, 0x0001);

    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x36, 0x0001, 0x0001);
    MloadRegW(nDevId, pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x36, 0x0000, 0x0001);

    return 0;
}

u32 HalSclEnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable)
{
    return -1;
}

int HalMloadRead(u32 nDevId, u16 nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
{
    u16 uVal;

    if (HalMloadCheckSramIdValid(id) == -1)
    {
        return -1;
    }

    MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0000, 0x0200);

    MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0000, 0x0100);

    uVal = (id << 8) & 0x1F00;
    MloadRegW(nDevId, NULL, nRegBase, 0x00, uVal, 0x1F00);

    switch (nDataWidth)
    {
        case 2:
            MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0000, 0x0003);
            break;
        case 4:
            MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0001, 0x0003);
            break;
        case 6:
        case 8:
            MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0002, 0x0003);
            break;
    }

    MloadRegW(nDevId, NULL, nRegBase, 0x05, sram_offset, 0xFFFF);

    MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0200, 0x0200);

    MloadRegW(nDevId, NULL, nRegBase, 0x09, 0x0004, 0x0004);

    MloadRegW(nDevId, NULL, nRegBase, 0x09, 0x0004, 0x0004);

    MloadRegR(nDevId, NULL, nRegBase, 0x06, (u16 *)&output->mload_rdata[0]);
    MloadRegR(nDevId, NULL, nRegBase, 0x07, (u16 *)&output->mload_rdata[1]);
    MloadRegR(nDevId, NULL, nRegBase, 0x08, (u16 *)&output->mload_rdata[2]);

    MloadRegW(nDevId, NULL, nRegBase, 0x0B, 0x0100, 0x0100);

    return 0;
}

int HalMloadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id)
{
    u32 u32TempWidth;

    if (mload_mem_cfg == NULL)
    {
        return -1;
    }

    if (HalMloadCheckSramIdValid(id) == -1)
    {
        return -1;
    }

    u32TempWidth = mload_mem_cfg->tblSramWidth[id];
    if (u32TempWidth == 0)
    {
        return -1;
    }

    return mload_mem_cfg->tblRealSize[id] / u32TempWidth;
}

int HalMloadGetWdrSize(void)
{
    return sizeof(((I6cMLoadLayout_t *)0)->i6c_wdr_tbl0);
}

int HalMloadUtInitShdContent(I6C_tDrvMloadShd_t *pMloadShd, char cPattern)
{
    int eStartShdId = E_SHAD_MLOAD_ALSC_P0;
    int eEndShdId = E_SHAD_MLOAD_GM12TO10;
    I6C_IspMloadID_e eMloadId;
    void *pBuffAddr;
    int iResult = -1;
    int i, iSize;

    if (pMloadShd == NULL)
    {
        return -1;
    }

    for (; eStartShdId <= eEndShdId; eStartShdId++)
    {
        eMloadId = HalMloadConvertIDs(eStartShdId);
        if (eMloadId == (I6C_IspMloadID_e)-1)
        {
            continue;
        }

        pBuffAddr = HalMloadLayoutConvertBuffAddr(eMloadId, &pMloadShd->tShd);
        iSize = HalMloadLayoutGetSize(eMloadId);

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
