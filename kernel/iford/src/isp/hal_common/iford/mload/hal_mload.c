#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../../mload_common.h"
#include "../hal_mload.h"

#define MLOAD_ISP_BANK 0x130D
#define MLOAD_ISP_INT_BANK 0x1302

#define MLOAD_ACT_FRAME_ACTIVE           0x01
#define MLOAD_ACT_FRAME_BLANK            0x02
#define MLOAD_ACT_SKIP_WAIT_HW_NOT_BUSY  0x40
#define MLOAD_ACT_FORCE                  0x80

int HAL_MLOAD_CheckSramIdValid(int SramId);
int HalIspWaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 HalIspWaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 HalSclWaitMloadIntrDone(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);
u32 HalIspEnableMloadIntr(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u8 enable);
u32 HalSclEnableMloadIntr(MloadCmdqIf_t *pCmqInterface_t, u8 enable);

int g_tShadIdToSramIdTable[9][2] = {{0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 9}, {6, 10}, {7, 11}, {8, 17}};

void HalMloadPatchDomain(MloadCmdqIf_t *pCmqInterface_t)
{
}

void HalMloadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, ss_miu_addr_t u32TempPhyAddr)
{
    if (((mload_mem_cfg != NULL) && (pTempVirAddr != NULL)) && (u32TempPhyAddr != 0))
    {
        CamOsMemset(mload_mem_cfg,0,0x138);
        mload_mem_cfg->tblRealSize[0] = 0x204;
        mload_mem_cfg->tblRealSize[1] = 0x204;
        mload_mem_cfg->tblRealSize[2] = 0xe58;
        mload_mem_cfg->tblRealSize[3] = 0x800;
        mload_mem_cfg->tblRealSize[4] = 0x800;
        mload_mem_cfg->tblRealSize[0x11] = 0x800;
        mload_mem_cfg->tblRealSize[9] = 0x3c0;
        mload_mem_cfg->tblRealSize[10] = 0xb0;
        mload_mem_cfg->tblOffset[1] = 0x210;
        mload_mem_cfg->tblOffset[2] = 0x420;
        mload_mem_cfg->tblRealSize[0xb] = 0x160;
        mload_mem_cfg->bSkipWaitHwNotBusy = 0;
        mload_mem_cfg->length = 0x30b0;
        mload_mem_cfg->tblOffset[3] = 0x1280;
        mload_mem_cfg->tblOffset[4] = 0x1a90;
        mload_mem_cfg->bDirty[0] = 0;
        mload_mem_cfg->bDirty[1] = 0;
        mload_mem_cfg->tblOffset[9] = 0x22a0;
        mload_mem_cfg->tblOffset[10] = 0x2670;
        mload_mem_cfg->bDirty[2] = 0;
        mload_mem_cfg->bDirty[3] = 0;
        mload_mem_cfg->tblOffset[0xb] = 0x2730;
        mload_mem_cfg->bDirty[4] = 0;
        mload_mem_cfg->tblOffset[0x11] = 0x28a0;
        mload_mem_cfg->bDirty[9] = 0;
        mload_mem_cfg->bDirty[10] = 0;
        mload_mem_cfg->tblSramWidth[0] = 4;
        mload_mem_cfg->tblSramWidth[1] = 4;
        mload_mem_cfg->bDirty[0xb] = 0;
        mload_mem_cfg->bDirty[0x11] = 0;
        mload_mem_cfg->tblOffset[0] = 0;
        mload_mem_cfg->tblSramWidth[2] = 8;
        mload_mem_cfg->tblSramWidth[3] = 8;
        mload_mem_cfg->tblSramWidth[4] = 8;
        mload_mem_cfg->tblSramWidth[9] = 8;
        mload_mem_cfg->tblSramWidth[10] = 8;
        mload_mem_cfg->tblSramWidth[0xb] = 8;
        mload_mem_cfg->tblSramWidth[0x11] = 8;
        mload_mem_cfg->pVirAddr = pTempVirAddr;
        mload_mem_cfg->u32physAddr = u32TempPhyAddr;
        CamOsMemset(pTempVirAddr,0,0x30b0);
        return;
    }
}

int HalMloadGetMaxShdId(void)
{
    return E_SHAD_MLOAD_GM12TO10;
}

int HalMloadLayoutGetSize(I6D_IspMloadID_e eIds)
{
    static const s16 as16LayoutSize[] = {0x204, 0x204, 0xe58, 0x800, 0x800, 0x0, 0x0, 0x0, 0x0, 0x3c0, 0xb0, 0x160, 0x0, 0x0, 0x0, 0x0, 0x0, 0x800};
    int iVar1;

    if (eIds < E_I6D_MAX_MLOAD_ID_NUM)
    {
        iVar1 = as16LayoutSize[eIds];
    }
    else
        iVar1 = 0;
    return iVar1;
}

I6D_IspMloadID_e HalMloadConvertIDs(I6D_MloadShadEnum_e eMloadShdEnumId)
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

void *HalMloadLayoutConvertBuffAddr(I6D_IspMloadID_e eIds, I6DMLoadLayout_t *pMloadLayoutShd)
{
    u16 *puVar1;

    if (pMloadLayoutShd == NULL)
        return NULL;
    switch (eIds)
    {
        case E_I6D_MLOAD_ID_ALSC_H:
            return pMloadLayoutShd;
        case E_I6D_MLOAD_ID_ALSC_V:
            return pMloadLayoutShd->i6d_alsc_v;
        case E_I6D_MLOAD_ID_ALSC_P0:
            return pMloadLayoutShd->i6d_alsc_p0;
        case E_I6D_MLOAD_ID_YUV_GM:
            return pMloadLayoutShd->i6d_yuv_gm;
        case E_I6D_MLOAD_ID_ROI_GM:
            return pMloadLayoutShd->i6d_roi_gm;
        default:
            return NULL;
        case E_I6D_MLOAD_ID_WDR_TBL0:
            puVar1 = pMloadLayoutShd->i6d_roi_gm + 0x3f8;
            break;
        case E_I6D_MLOAD_ID_WDR_TBL1:
            puVar1 = pMloadLayoutShd->i6d_wdr_tbl0 + 0x1d0;
            goto LAB_6003a16e;
        case E_I6D_MLOAD_ID_WDR_TBL2:
            puVar1 = pMloadLayoutShd->i6d_wdr_tbl1 + 0x48;
        LAB_6003a16e:
            return puVar1 + 0x18;
        case E_I6D_MLOAD_ID_GM12TO10:
            puVar1 = pMloadLayoutShd->i6d_wdr_tbl2 + 0xa8;
    }
    return puVar1 + 0x10;
}

int HalIspMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6D_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType)
{
    I6D_IspMloadID_e eIds;
    u16 *table;
    int iVar1;
    I6D_MloadShadEnum_e eMloadShdEnumId;
    int iVar2;
    int iVar3;

    iVar3 = -1;
    iVar2 = -1;
    eMloadShdEnumId = E_SHAD_MLOAD_ALSC_H;
    do
    {
        while ( 1 )
        {
            if ((nMloadIdActType & 3) == 0)
            {
                if (iVar3 == 0)
                {
                    if ((int)(nMloadIdActType << 0x19) < 0)
                    {
                        mload_mem_cfg->bSkipWaitHwNotBusy = 1;
                    }
                    else
                        mload_mem_cfg->bSkipWaitHwNotBusy = 0;
                }
                return iVar3;
            }
            if ((nMloadIdActType & 1) == 0)
                break;
            nMloadIdActType = nMloadIdActType & 0xfffffffe;
            iVar2 = 8;
            eMloadShdEnumId = E_SHAD_MLOAD_ALSC_H;
        LAB_6003a228:
            for (; (int)eMloadShdEnumId <= iVar2; eMloadShdEnumId = eMloadShdEnumId + E_SHAD_MLOAD_ALSC_V)
            {
                if (((nMloadIdActType & 0x80) != 0) || (pMloadShd->iDirty[eMloadShdEnumId] != 0))
                {
                    pMloadShd->iDirty[eMloadShdEnumId] = 0;
                    eIds = HalMloadConvertIDs(eMloadShdEnumId);
                    if ((eIds != ~E_I6D_MLOAD_ID_ALSC_H) && ((table = HalMloadLayoutConvertBuffAddr(eIds,&pMloadShd->tShd), table != NULL && (iVar1 = HalMloadTableSet(g_tShadIdToSramIdTable[eMloadShdEnumId][1],table, mload_mem_cfg), iVar1 == 0))))
                        iVar3 = 0;
                }
            }
        }
        if (-1 < (int)(nMloadIdActType << 0x1e))
            goto LAB_6003a228;
        nMloadIdActType = nMloadIdActType & 0xfffffffd;
        iVar2 = -1;
        eMloadShdEnumId = E_SHAD_MLOAD_ALSC_H;
    } while ( 1 );
}

int HalSclMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6D_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType)
{
    return -1;
}

int HAL_MLOAD_CheckSramIdValid(int SramId)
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

int HalMloadTableSet(I6D_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg)
{
    void *address;

    if (table == NULL || mload_mem_cfg == NULL)
    {
        return -1;
    }

    if (HAL_MLOAD_CheckSramIdValid(idx) == -1)
    {
        return -1;
    }

    address = mload_mem_cfg->pVirAddr + mload_mem_cfg->tblOffset[idx];
    CamOsMemcpy(address, table, mload_mem_cfg->tblRealSize[idx]);
    mload_mem_cfg->bDirty[idx] = 1;

    return 0;
}

const u16 *HalMloadTableGet(I6D_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg)
{
    void *address = NULL;

    if (mload_mem_cfg)
    {
        if (HAL_MLOAD_CheckSramIdValid(idx) != -1)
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
    u32 uVar1;
    u16 uVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;
    u32 *puVar6;
    int iVar7;
    ss_miu_addr_t sVar8;

    if (mload_mem_cfg == NULL)
    {
    LAB_6003a2ba:
        iVar5 = -1;
    }
    else
    {
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0x200,0x200);
        iVar4 = 0;
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0,0x8000);
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0,0x8000);
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0,0x8000);
        iVar5 = -1;
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0x8000,0x8000);
        if (mload_mem_cfg->bSkipWaitHwNotBusy == 0)
        {
            uVar2 = 0x1000;
        }
        else
            uVar2 = 0;
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,uVar2,0x1000);
        MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0,0x6000);
        puVar6 = mload_mem_cfg->bDirty;
        do
        {
            if (*puVar6 != 0)
            {
                *puVar6 = 0;
                uVar1 = (u32)mload_mem_cfg->u32physAddr;
                uVar3 = puVar6[0x36];
                iVar5 = uVar1 + puVar6[0x12];
                iVar7 = *(int *)((int)&mload_mem_cfg->u32physAddr + 4) + (u32)((u32)(uVar1) + (u32)(puVar6[0x12]) < (u32)(uVar1));
                if (uVar3 == 4)
                {
                    uVar2 = 1;
                LAB_6003a3a0:
                    MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,uVar2,3);
                }
                else
                {
                    if (uVar3 == 8)
                    {
                        uVar2 = 2;
                        goto LAB_6003a3a0;
                    }
                    if (uVar3 == 2)
                    {
                        uVar2 = 0;
                        goto LAB_6003a3a0;
                    }
                }
                MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0x100,0x100);
                MloadRegW(nDevId,pCmqInterface_t,0x130d,0,(u16)iVar4,0x1f);
                sVar8 = MloadHalUtilPHY2MIUAddr((((u64)(u32)(iVar7) << 32) | (u32)(iVar5)));
                MloadRegW(nDevId,pCmqInterface_t,0x130d,3,(u16)(((u32)sVar8 & 0xfffff) >> 4),0xffff);
                sVar8 = MloadHalUtilPHY2MIUAddr((((u64)(u32)(iVar7) << 32) | (u32)(iVar5)));
                MloadRegW(nDevId,pCmqInterface_t,0x130d,4, (u16)(sVar8 >> 0x10) >> 4 | (u16)(((u32)(sVar8 >> 0x20) & 0xf) << 0xc), 0xffff);
                if (puVar6[0x36] == 0)
                    goto LAB_6003a2ba;
                uVar2 = 0xffff;
                uVar1 = ((u32)(puVar6[0x24]) / (u32)(puVar6[0x36]));
                MloadRegW(nDevId,pCmqInterface_t,0x130d,1,(short)uVar1 - 1,uVar2);
                MloadRegW(nDevId,pCmqInterface_t,0x130d,2,0,0xffff);
                MloadRegW(nDevId,pCmqInterface_t,0x130d,9,1,1);
                iVar5 = 0x20;
                do
                {
                    MloadRegW(nDevId,pCmqInterface_t,0x130d,9,0,1);
                    iVar5 = iVar5 + -1;
                } while (iVar5 != 0);
            }
            iVar4 = iVar4 + 1;
            puVar6 = puVar6 + 1;
        } while (iVar4 != 0x12);
        if (iVar5 == 0)
        {
            MloadRegW(nDevId,pCmqInterface_t,0x130d,0xb,0x200,0x200);
            MloadRegW(nDevId,pCmqInterface_t,0x130d,9,2,2);
        }
    }
    return iVar5;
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

    if (HAL_MLOAD_CheckSramIdValid(id) == -1)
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

    if (HAL_MLOAD_CheckSramIdValid(id) == -1)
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
    int iVar1;

    iVar1 = HalMloadLayoutGetSize(E_I6D_MLOAD_ID_WDR_TBL2);
    return iVar1;
}

int HalMloadUtInitShdContent(I6D_tDrvMloadShd_t *pMloadShd, char cPattern)
{
    I6D_IspMloadID_e eIds;
    void *pvVar1;
    int iVar2;
    I6D_tDrvMloadShd_t *pIVar3;
    int iVar4;

    if (pMloadShd == NULL)
    {
        iVar4 = -1;
    }
    else
    {
        iVar4 = -1;
        pIVar3 = pMloadShd;
        do
        {
            eIds = HalMloadConvertIDs((int)pIVar3 - (int)pMloadShd);
            if (((eIds != ~E_I6D_MLOAD_ID_ALSC_H) && (pvVar1 = HalMloadLayoutConvertBuffAddr(eIds,&pMloadShd->tShd), pvVar1 != NULL)) && (iVar2 = HalMloadLayoutGetSize(eIds), iVar2 != 0))
            {
                for (iVar4 = 0; iVar4 < iVar2; iVar4 = iVar4 + 1)
                {
                    if (cPattern == 0)
                    {
                        *(s8 *)((int)pvVar1 + iVar4) = (s8)iVar4;
                    }
                    else
                        *(s8 *)((int)pvVar1 + iVar4) = cPattern;
                }
                iVar4 = 0;
                pIVar3->iDirty[0] = 1;
            }
            pIVar3 = (I6D_tDrvMloadShd_t *)((int)pIVar3->tShd.i6d_alsc_h + 1);
        } while (pIVar3 != (I6D_tDrvMloadShd_t *)((int)pMloadShd->tShd.i6d_alsc_h + 9));
    }
    return iVar4;
}

