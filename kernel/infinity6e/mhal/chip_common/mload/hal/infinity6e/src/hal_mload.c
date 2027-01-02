#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../drv/inc/mload_common.h"
#include "../inc/hal_mload.h"

#define MLOAD_ISP_BANK 0x130D
#define MLOAD_ISP_INT_BANK 0x1302

void ISP_MLoadPatchDomain(MloadCmdqIf_t *pCmqInterface_t);
void ISP_MLoadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, u32 u32TempPhyAddr);
int _IspMloadGetMaxShdId(void);
int _IspMloadLayoutGetSize(I6E_IspMloadID_e eIds);
I6E_IspMloadID_e _IspMloadConvertIDs(I6E_eMLOAD_SHAD_ENUM eMloadShdEnumId);
void *_IspMloadLayoutConvertBuffAddr(I6E_IspMloadID_e eIds, I6E_MLoadLayout *pMloadLayoutShd);
int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6E_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);
int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6E_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);
int _CheckSramIdValid(int SramId);
int ISP_MLoadTableSet(I6E_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg);
const u16 *ISP_MLoadTableGet(I6E_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg);
int ISP_MLoadGetMaxShdNum(void);
int ISP_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);
int SCL_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);
int ISP_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
int SCL_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 ISP_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 SCL_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 ISP_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable);
u32 SCL_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable);
int MLoadRead(u16 nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);
int ISP_MLoadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id);
int ISP_MLoadGetWdrSize(void);
int ISP_MLoadUT_InitShdContent(I6E_tDrvMloadShd_t *pMloadShd, char cPattern);

int g_tShadIdToSramIdTable[6][2] = {{0, 2}, {1, 3}, {2, 6}, {3, 11}, {4, 12}, {5, 17}};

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

    mload_mem_cfg->length = sizeof(I6E_MLoadLayout_t);

    mload_mem_cfg->tblRealSize[I6E_MLOAD_ID_GAIN_ALSC] = sizeof(((I6E_MLoadLayout_t *)0)->i6e_gain_alsc);
    mload_mem_cfg->tblRealSize[I6E_MLOAD_ID_YUV_GMA] = sizeof(((I6E_MLoadLayout_t *)0)->i6e_yuv_gma);
    mload_mem_cfg->tblRealSize[I6E_MLOAD_ID_SDC] = sizeof(((I6E_MLoadLayout_t *)0)->i6e_sdc);
    mload_mem_cfg->tblRealSize[I6E_MLOAD_ID_WDR_LPF_BUF] = sizeof(((I6E_MLoadLayout_t *)0)->i6e_wdr_lpf_buf);
    mload_mem_cfg->tblRealSize[I6E_MLOAD_ID_WDR_FMAP] = sizeof(((I6E_MLoadLayout_t *)0)->i6e_wdr_fmap);
    mload_mem_cfg->tblRealSize[I6E_MLOAD_ID_GMA12TO10] = sizeof(((I6E_MLoadLayout_t *)0)->i6e_gma12to10);

    mload_mem_cfg->tblOffset[I6E_MLOAD_ID_GAIN_ALSC] = offsetof(I6E_MLoadLayout_t, i6e_gain_alsc);
    mload_mem_cfg->tblOffset[I6E_MLOAD_ID_YUV_GMA] = offsetof(I6E_MLoadLayout_t, i6e_yuv_gma);
    mload_mem_cfg->tblOffset[I6E_MLOAD_ID_SDC] = offsetof(I6E_MLoadLayout_t, i6e_sdc);
    mload_mem_cfg->tblOffset[I6E_MLOAD_ID_WDR_LPF_BUF] = offsetof(I6E_MLoadLayout_t, i6e_wdr_lpf_buf);
    mload_mem_cfg->tblOffset[I6E_MLOAD_ID_WDR_FMAP] = offsetof(I6E_MLoadLayout_t, i6e_wdr_fmap);
    mload_mem_cfg->tblOffset[I6E_MLOAD_ID_GMA12TO10] = offsetof(I6E_MLoadLayout_t, i6e_gma12to10);

    mload_mem_cfg->tblSramWidth[I6E_MLOAD_ID_GAIN_ALSC] = 8;
    mload_mem_cfg->tblSramWidth[I6E_MLOAD_ID_YUV_GMA] = 8;
    mload_mem_cfg->tblSramWidth[I6E_MLOAD_ID_SDC] = 4;
    mload_mem_cfg->tblSramWidth[I6E_MLOAD_ID_WDR_LPF_BUF] = 4;
    mload_mem_cfg->tblSramWidth[I6E_MLOAD_ID_WDR_FMAP] = 2;
    mload_mem_cfg->tblSramWidth[I6E_MLOAD_ID_GMA12TO10] = 8;

    mload_mem_cfg->pVirAddr = pTempVirAddr;
    mload_mem_cfg->u32physAddr = u32TempPhyAddr;

    memset(pTempVirAddr, 0, sizeof(I6E_MLoadLayout_t));
}

int _IspMloadGetMaxShdId(void)
{
    return eSHAD_MLOAD_GMA12TO10;
}

int _IspMloadLayoutGetSize(I6E_IspMloadID_e eIds)
{
    int iSize = 0;

    switch (eIds)
    {
        case I6E_MLOAD_ID_GAIN_ALSC:
            iSize = sizeof(((I6E_MLoadLayout_t *)0)->i6e_gain_alsc);
            break;
        case I6E_MLOAD_ID_YUV_GMA:
            iSize = sizeof(((I6E_MLoadLayout_t *)0)->i6e_yuv_gma);
            break;
        case I6E_MLOAD_ID_SDC:
            iSize = sizeof(((I6E_MLoadLayout_t *)0)->i6e_sdc);
            break;
        case I6E_MLOAD_ID_WDR_LPF_BUF:
            iSize = sizeof(((I6E_MLoadLayout_t *)0)->i6e_wdr_lpf_buf);
            break;
        case I6E_MLOAD_ID_WDR_FMAP:
            iSize = sizeof(((I6E_MLoadLayout_t *)0)->i6e_wdr_fmap);
            break;
        case I6E_MLOAD_ID_GMA12TO10:
            iSize = sizeof(((I6E_MLoadLayout_t *)0)->i6e_gma12to10);
            break;
        default:
            iSize = 0;
            break;
    }

    return iSize;
}

I6E_IspMloadID_e _IspMloadConvertIDs(I6E_eMLOAD_SHAD_ENUM eMloadShdEnumId)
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

void *_IspMloadLayoutConvertBuffAddr(I6E_IspMloadID_e eIds, I6E_MLoadLayout *pMloadLayoutShd)
{
    void *pRetAddr = NULL;

    if (pMloadLayoutShd == NULL)
    {
        return NULL;
    }

    switch (eIds)
    {
        case I6E_MLOAD_ID_GAIN_ALSC:
            pRetAddr = pMloadLayoutShd->i6e_gain_alsc;
            break;
        case I6E_MLOAD_ID_YUV_GMA:
            pRetAddr = pMloadLayoutShd->i6e_yuv_gma;
            break;
        case I6E_MLOAD_ID_SDC:
            pRetAddr = pMloadLayoutShd->i6e_sdc;
            break;
        case I6E_MLOAD_ID_WDR_LPF_BUF:
            pRetAddr = pMloadLayoutShd->i6e_wdr_lpf_buf;
            break;
        case I6E_MLOAD_ID_WDR_FMAP:
            pRetAddr = pMloadLayoutShd->i6e_wdr_fmap;
            break;
        case I6E_MLOAD_ID_GMA12TO10:
            pRetAddr = pMloadLayoutShd->i6e_gma12to10;
            break;
        default:
            pRetAddr = NULL;
            break;
    }

    return pRetAddr;
}

int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6E_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    int eStartShdId = 0;
    int eEndShdId = -1;
    I6E_IspMloadID_e eMloadId;
    void *pBuffAddr;
    int iResult = -1;

    while (eMloadIdActType & (IC_MLOAD_ID_ACT_FRAME_ACTIVE | IC_MLOAD_ID_ACT_FRAME_BLANK))
    {
        if (eMloadIdActType & IC_MLOAD_ID_ACT_FRAME_ACTIVE)
        {
            eStartShdId = eSHAD_MLOAD_GAIN_ALSC;
            eEndShdId = eSHAD_MLOAD_GMA12TO10;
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
                if (eMloadId == (I6E_IspMloadID_e)-1)
                {
                    continue;
                }

                pBuffAddr = _IspMloadLayoutConvertBuffAddr(eMloadId, (I6E_MLoadLayout *)&pMloadShd->tShd);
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

int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6E_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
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

int ISP_MLoadTableSet(I6E_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg)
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

const u16 *ISP_MLoadTableGet(I6E_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg)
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
    int iStartId = I6E_MLOAD_ID_GAIN_ALSC;
    int iEndId = I6E_MAX_MLOAD_ID_NUM;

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
        if (mload_mem_cfg->bDirty[k])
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

int ISP_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout)
{
    u16 i, uVal;

    MloadDelayNs(pCmqInterface_t, 5000);
    if (pCmqInterface_t != NULL)
    {
        MloadPollRegBit(pCmqInterface_t, MLOAD_ISP_BANK, 0x0A, 0x0000, 0x0002, 1);
        return 0;
    }
    for (i = 0; i < timeout; i++)
    {
        MloadRegR(NULL, MLOAD_ISP_BANK, 0x0A, &uVal);
        if (!(uVal & 0x0002))
            return 0;
        MloadDelayNs(NULL, 1000);
    }
    return -1;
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
        MloadPollRegBit(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4D, 0x0008, 0x0008, 1);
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
        MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4A, 0x0000, 0x0008);
    else
        MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4A, 0x0008, 0x0008);

    MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4C, 0x0008, 0x0008);
    MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4C, 0x0000, 0x0008);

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
    return sizeof(((I6E_MLoadLayout_t *)0)->i6e_wdr_lpf_buf);
}

int ISP_MLoadUT_InitShdContent(I6E_tDrvMloadShd_t *pMloadShd, char cPattern)
{
    int eStartShdId = eSHAD_MLOAD_GAIN_ALSC;
    int eEndShdId = eSHAD_MLOAD_GMA12TO10;
    I6E_IspMloadID_e eMloadId;
    void *pBuffAddr;
    int iResult = -1;
    int i, iSize;

    if (pMloadShd != NULL)
    {
        for (; eStartShdId <= eEndShdId; eStartShdId++)
        {
            eMloadId = _IspMloadConvertIDs(eStartShdId);
            if (eMloadId == -1)
                continue;
            pBuffAddr = _IspMloadLayoutConvertBuffAddr(eMloadId, (I6E_MLoadLayout *)&pMloadShd->tShd);
            iSize = _IspMloadLayoutGetSize(eMloadId);
            if (pBuffAddr && iSize)
            {
                for (i = 0; i < iSize; i++)
                {
                    if (cPattern == 0)
                    {
                        ((u8 *)pBuffAddr)[i] = i;
                    }
                    else
                        ((u8 *)pBuffAddr)[i] = cPattern;
                }
                pMloadShd->iDirty[eStartShdId] = 1;
                iResult = 0;
            }
        }
        return iResult;
    }
    return -1;
}
