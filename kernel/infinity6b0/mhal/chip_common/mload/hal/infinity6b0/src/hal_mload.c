#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../drv/inc/mload_common.h"
#include "../inc/hal_mload.h"

#define MLOAD_ISP_BANK 0x130D
#define MLOAD_ISP_INT_BANK 0x1302

void ISP_MLoadPatchDomain(MloadCmdqIf_t *pCmqInterface_t);
void ISP_MLoadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, unsigned int u32TempPhyAddr);
int _IspMloadGetMaxShdId(void);
int _IspMloadLayoutGetSize(I6B0_IspMloadID_e eIds);
I6B0_IspMloadID_e _IspMloadConvertIDs(I6B0_eMLOAD_SHAD_ENUM eMloadShdEnumId);
void *_IspMloadLayoutConvertBuffAddr(I6B0_IspMloadID_e eIds, I6B0_MLoadLayout *pMloadLayoutShd);
int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6B0_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);
int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6B0_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);
int _CheckSramIdValid(int SramId);
int ISP_MLoadTableSet(I6B0_IspMloadID_e idx, const short unsigned int *table, MLOAD_IQ_MEM *mload_mem_cfg);
const short unsigned int *ISP_MLoadTableGet(I6B0_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg);
int ISP_MLoadGetMaxShdNum(void);
int ISP_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);
int SCL_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);
int ISP_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout);
int SCL_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout);
unsigned int ISP_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout);
unsigned int SCL_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout);
unsigned int ISP_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, unsigned char enable);
unsigned int SCL_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, unsigned char enable);
int MLoadRead(short unsigned int nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);
int ISP_MLoadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id);
int ISP_MLoadGetWdrSize(void);
int ISP_MLoadUT_InitShdContent(I6B0_tDrvMloadShd_t *pMloadShd, char cPattern);

void *memset(void *, int, __kernel_size_t);
void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

void *memcpy(void *, const void *, __kernel_size_t);

int g_tShadIdToSramIdTable[6][2] = {{0, 2}, {1, 3}, {2, 6}, {3, 11}, {4, 12}, {5, 17}};

void ISP_MLoadPatchDomain(MloadCmdqIf_t *pCmqInterface_t)
{
}

void ISP_MLoadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, unsigned int u32TempPhyAddr)
{
    if (mload_mem_cfg == NULL || pTempVirAddr == NULL || u32TempPhyAddr == 0)
    {
        return;
    }

    memset(mload_mem_cfg, 0, sizeof(MLOAD_IQ_MEM));

    mload_mem_cfg->bSkipWaitHwNotBusy = 0;

    mload_mem_cfg->length = sizeof(I6B0_MLoadLayout_t);

    mload_mem_cfg->tblRealSize[I6B0_MLOAD_ID_GAIN_ALSC] = sizeof(((I6B0_MLoadLayout_t *)0)->i6b0_gain_alsc);
    mload_mem_cfg->tblRealSize[I6B0_MLOAD_ID_YUV_GMA] = sizeof(((I6B0_MLoadLayout_t *)0)->i6b0_yuv_gma);
    mload_mem_cfg->tblRealSize[I6B0_MLOAD_ID_SDC] = sizeof(((I6B0_MLoadLayout_t *)0)->i6b0_sdc);
    mload_mem_cfg->tblRealSize[I6B0_MLOAD_ID_WDR_LPF_BUF] = sizeof(((I6B0_MLoadLayout_t *)0)->i6b0_wdr_lpf_buf);
    mload_mem_cfg->tblRealSize[I6B0_MLOAD_ID_WDR_FMAP] = sizeof(((I6B0_MLoadLayout_t *)0)->i6b0_wdr_fmap);
    mload_mem_cfg->tblRealSize[I6B0_MLOAD_ID_GMA12TO10] = sizeof(((I6B0_MLoadLayout_t *)0)->i6b0_gma12to10);

    mload_mem_cfg->tblOffset[I6B0_MLOAD_ID_GAIN_ALSC] = offsetof(I6B0_MLoadLayout_t, i6b0_gain_alsc);
    mload_mem_cfg->tblOffset[I6B0_MLOAD_ID_YUV_GMA] = offsetof(I6B0_MLoadLayout_t, i6b0_yuv_gma);
    mload_mem_cfg->tblOffset[I6B0_MLOAD_ID_SDC] = offsetof(I6B0_MLoadLayout_t, i6b0_sdc);
    mload_mem_cfg->tblOffset[I6B0_MLOAD_ID_WDR_LPF_BUF] = offsetof(I6B0_MLoadLayout_t, i6b0_wdr_lpf_buf);
    mload_mem_cfg->tblOffset[I6B0_MLOAD_ID_WDR_FMAP] = offsetof(I6B0_MLoadLayout_t, i6b0_wdr_fmap);
    mload_mem_cfg->tblOffset[I6B0_MLOAD_ID_GMA12TO10] = offsetof(I6B0_MLoadLayout_t, i6b0_gma12to10);

    mload_mem_cfg->tblSramWidth[I6B0_MLOAD_ID_GAIN_ALSC] = 8;
    mload_mem_cfg->tblSramWidth[I6B0_MLOAD_ID_YUV_GMA] = 8;
    mload_mem_cfg->tblSramWidth[I6B0_MLOAD_ID_SDC] = 4;
    mload_mem_cfg->tblSramWidth[I6B0_MLOAD_ID_WDR_LPF_BUF] = 4;
    mload_mem_cfg->tblSramWidth[I6B0_MLOAD_ID_WDR_FMAP] = 2;
    mload_mem_cfg->tblSramWidth[I6B0_MLOAD_ID_GMA12TO10] = 8;

    mload_mem_cfg->pVirAddr = pTempVirAddr;
    mload_mem_cfg->u32physAddr = u32TempPhyAddr;

    memset(pTempVirAddr, 0, sizeof(I6B0_MLoadLayout_t));
}

int _IspMloadGetMaxShdId(void)
{
    return eSHAD_MLOAD_GMA12TO10;
}

int _IspMloadLayoutGetSize(I6B0_IspMloadID_e eIds)
{
    static const u32 au32Tbl11[] = {0x8000e60, 0x0, 0x400, 0x0, 0x8000000, 0x200, 0x0, 0x8000000};
    int iVar1;

    if (eIds - I6B0_MLOAD_ID_GAIN_ALSC < 0x10)
    {
        iVar1 = (int)*(short *)(((u8 *)au32Tbl11) + (eIds - I6B0_MLOAD_ID_GAIN_ALSC) * 2);
    }
    else
    {
        iVar1 = 0;
    }
    return iVar1;
}

I6B0_IspMloadID_e _IspMloadConvertIDs(I6B0_eMLOAD_SHAD_ENUM eMloadShdEnumId)
{
    int iVar1;

    iVar1 = 0;
    do
    {
        if (eMloadShdEnumId == g_tShadIdToSramIdTable[iVar1][0])
        {
            return g_tShadIdToSramIdTable[iVar1][1];
        }
        iVar1 = iVar1 + 1;
    } while (iVar1 != 6);
    return 0xffffffff;
}

void *_IspMloadLayoutConvertBuffAddr(I6B0_IspMloadID_e eIds, I6B0_MLoadLayout *pMloadLayoutShd)
{
    if (pMloadLayoutShd != NULL)
    {
        switch(eIds)
        {
            case I6B0_MLOAD_ID_GAIN_ALSC:
            break;
            case I6B0_MLOAD_ID_YUV_GMA:
            return pMloadLayoutShd->i6b0_yuv_gma;
            default:
            return NULL;
            case I6B0_MLOAD_ID_SDC:
            return pMloadLayoutShd->i6b0_sdc;
            case I6B0_MLOAD_ID_WDR_LPF_BUF:
            return pMloadLayoutShd->i6b0_wdr_lpf_buf;
            case I6B0_MLOAD_ID_WDR_FMAP:
            return pMloadLayoutShd->i6b0_wdr_fmap;
            case I6B0_MLOAD_ID_GMA12TO10:
            return pMloadLayoutShd->i6b0_gma12to10;
        }
    }
    return pMloadLayoutShd;
}

int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6B0_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    int eStartShdId = 0;
    int eEndShdId = -1;
    I6B0_IspMloadID_e eMloadId;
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
                if (eMloadId == (I6B0_IspMloadID_e)-1)
                {
                    continue;
                }

                pBuffAddr = _IspMloadLayoutConvertBuffAddr(eMloadId, (I6B0_MLoadLayout *)&pMloadShd->tShd);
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

int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6B0_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    return -1;
}

int _CheckSramIdValid(int SramId)
{
    int iVar1;

    iVar1 = 0;
    do
    {
        if (SramId == *(int *)((int)g_tShadIdToSramIdTable[0] + iVar1 + 4))
        {
            return 0;
        }
        iVar1 = iVar1 + 8;
    } while (iVar1 != 0x30);
    return -1;
}

int ISP_MLoadTableSet(I6B0_IspMloadID_e idx, const short unsigned int *table, MLOAD_IQ_MEM *mload_mem_cfg)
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

const short unsigned int *ISP_MLoadTableGet(I6B0_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg)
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
    u32 *puVar1;
    u16 uVar2;
    u32 uVar3;
    int iVar4;
    u32 *puVar5;
    u32 phyaddr;
    int iVar6;

    if (mload_mem_cfg == NULL)
    {
LAB_0002b83e:
        iVar4 = -1;
    }
    else
    {
        MloadRegW(pCmqInterface_t,0x130d,0xb,0x200,0x200);
        MloadRegW(pCmqInterface_t,0x130d,0xb,0,0x8000);
        MloadRegW(pCmqInterface_t,0x130d,0xb,0,0x8000);
        MloadRegW(pCmqInterface_t,0x130d,0xb,0,0x8000);
        MloadRegW(pCmqInterface_t,0x130d,0xb,0x8000,0x8000);
        uVar2 = 0x1000;
        if (mload_mem_cfg->bSkipWaitHwNotBusy != 0)
        {
            uVar2 = 0;
        }
        iVar4 = -1;
        MloadRegW(pCmqInterface_t,0x130d,0xb,uVar2,0x1000);
        iVar6 = 2;
        MloadRegW(pCmqInterface_t,0x130d,0xb,0,0x6000);
        puVar5 = mload_mem_cfg->bDirty + 1;
        do
        {
            puVar1 = puVar5 + 1;
            if (*puVar1 != 0)
            {
                *puVar1 = 0;
                phyaddr = puVar5[0x13] + mload_mem_cfg->u32physAddr;
                uVar3 = puVar5[0x37];
                if (uVar3 == 4)
                {
                    uVar2 = 1;
LAB_0002b930:
                    MloadRegW(pCmqInterface_t,0x130d,0xb,uVar2,3);
                }
                else
                {
                    if (uVar3 == 8)
                    {
                        uVar2 = 2;
                        goto LAB_0002b930;
                    }
                    if (uVar3 == 2)
                    {
                        uVar2 = 0;
                        goto LAB_0002b930;
                    }
                }
                MloadRegW(pCmqInterface_t,0x130d,0xb,0x100,0x100);
                MloadRegW(pCmqInterface_t,0x130d,0,(u16)iVar6,0x1f);
                uVar3 = MloadHalUtilPHY2MIUAddr(phyaddr);
                MloadRegW(pCmqInterface_t,0x130d,3,(u16)((uVar3 << 0xc) >> 0x10),0xffff);
                uVar3 = MloadHalUtilPHY2MIUAddr(phyaddr);
                MloadRegW(pCmqInterface_t,0x130d,4,(u16)(uVar3 >> 0x14),0xffff);
                if (puVar5[0x37] == 0) goto LAB_0002b83e;
                uVar3 = ((u32)(puVar5[0x25]) / (u32)(puVar5[0x37]));
                MloadRegW(pCmqInterface_t,0x130d,1,(short)uVar3 - 1,0xffff);
                MloadRegW(pCmqInterface_t,0x130d,2,0,0xffff);
                MloadRegW(pCmqInterface_t,0x130d,9,1,1);
                iVar4 = 0x20;
                do
                {
                    MloadRegW(pCmqInterface_t,0x130d,9,0,1);
                    iVar4 = iVar4 + -1;
                } while (iVar4 != 0);
            }
            iVar6 = iVar6 + 1;
            puVar5 = puVar1;
        } while (iVar6 != 0x12);
        if (iVar4 == 0)
        {
            MloadRegW(pCmqInterface_t,0x130d,0xb,0x200,0x200);
            MloadRegW(pCmqInterface_t,0x130d,9,2,2);
        }
    }
    return iVar4;
}

int SCL_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg)
{
    return -1;
}

int ISP_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout)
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

int SCL_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout)
{
    return -1;
}

unsigned int ISP_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout)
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

unsigned int SCL_WaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout)
{
    return -1;
}

unsigned int ISP_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, unsigned char enable)
{
    if (enable)
        MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4A, 0x0000, 0x0008);
    else
        MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4A, 0x0008, 0x0008);

    MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4C, 0x0008, 0x0008);
    MloadRegW(pCmqInterface_t, MLOAD_ISP_INT_BANK, 0x4C, 0x0000, 0x0008);

    return 0;
}

unsigned int SCL_EnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, unsigned char enable)
{
    return -1;
}

int MLoadRead(short unsigned int nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output)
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
    return 0x800;
}

int ISP_MLoadUT_InitShdContent(I6B0_tDrvMloadShd_t *pMloadShd, char cPattern)
{
    I6B0_IspMloadID_e eIds;
    void *pvVar1;
    int iVar2;
    int iVar3;
    I6B0_eMLOAD_SHAD_ENUM eMloadShdEnumId;

    if (pMloadShd != NULL)
    {
        iVar3 = -1;
        eMloadShdEnumId = eSHAD_MLOAD_GAIN_ALSC;
        do
        {
            eIds = _IspMloadConvertIDs(eMloadShdEnumId);
            if (eIds != 0xffffffff)
            {
                pvVar1 = _IspMloadLayoutConvertBuffAddr(eIds,&pMloadShd->tShd);
                iVar2 = _IspMloadLayoutGetSize(eIds);
                if ((pvVar1 != NULL) && (iVar2 != 0))
                {
                    for (iVar3 = 0; iVar3 < iVar2; iVar3 = iVar3 + 1)
                    {
                        if (cPattern == 0)
                        {
                            *(char *)((int)pvVar1 + iVar3) = (char)iVar3;
                        }
                        else
                        {
                            *(char *)((int)pvVar1 + iVar3) = cPattern;
                        }
                    }
                    iVar3 = 0;
                    pMloadShd->iDirty[eMloadShdEnumId] = 1;
                }
            }
            eMloadShdEnumId = eMloadShdEnumId + eSHAD_MLOAD_YUV_GMA;
        } while (eMloadShdEnumId != eSHAD_MLOAD_MAX);
        return iVar3;
    }
    return -1;
}
