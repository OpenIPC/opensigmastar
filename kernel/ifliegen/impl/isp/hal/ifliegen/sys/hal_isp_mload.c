#include "isp_macros.h"

const ISP_MloadTableItemInfo_t g_ispMloadTblItemInfoList[25] = {
    {.pName = "alsc_h", .bitWidth = 4, .realSizeMem = 516, .offsetMem = 0},
    {.pName = "alsc_v", .bitWidth = 4, .realSizeMem = 516, .offsetMem = 528},
    {.pName = "alsc_p0", .bitWidth = 8, .realSizeMem = 3672, .offsetMem = 1056},
    {.pName = "yuv_gm", .bitWidth = 8, .realSizeMem = 2048, .offsetMem = 0x1280},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = "wdr_tbl0", .bitWidth = 8, .realSizeMem = 1232, .offsetMem = 0x1a90},
    {.pName = "wdr_tbl1", .bitWidth = 8, .realSizeMem = 368, .offsetMem = 0x1f70},
    {.pName = "wdr_tbl2", .bitWidth = 8, .realSizeMem = 544, .offsetMem = 0x20f0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = NULL, .bitWidth = 0, .realSizeMem = 0, .offsetMem = 0},
    {.pName = "gm12to10", .bitWidth = 8, .realSizeMem = 2048, .offsetMem = 0x2320},
    {.pName = "fpn", .bitWidth = 2, .realSizeMem = 3840, .offsetMem = 0x2b30},
    {.pName = "fpn_df", .bitWidth = 8, .realSizeMem = 3672, .offsetMem = 0x3a40},
    {.pName = "fpn_df_h", .bitWidth = 4, .realSizeMem = 516, .offsetMem = 0x48a0},
    {.pName = "fpn_df_v", .bitWidth = 4, .realSizeMem = 516, .offsetMem = 0x4ab0},
    {.pName = "alsc_sta_h", .bitWidth = 4, .realSizeMem = 516, .offsetMem = 0x4cc0},
    {.pName = "alsc_sta_v", .bitWidth = 4, .realSizeMem = 516, .offsetMem = 0x4ed0},
    {.pName = "alsc_sta_p0", .bitWidth = 8, .realSizeMem = 3672, .offsetMem = 0x50e0},
};

u32 HAL_ISP_MloadMemLayoutSize(HAL_ISP_HANDLE hnd)
{
    return 0x5f40;
}

u32 HAL_ISP_MloadSliceMemOffset(HAL_ISP_HANDLE hnd, u32 id)
{
    if (id == 24)
    {
        return 0xe60;
    }
    return 0;
}

int HAL_ISP_MloadGetShadIdMax(void)
{
    return 25;
}

const ISP_MloadTableItemInfo_t *HAL_ISP_MloadGetTableItemInfo(int id)
{
    const ISP_MloadTableItemInfo_t *pIspMloadTblItemInfoList;

    if ((u32)id >= 25)
    {
        return NULL;
    }
    pIspMloadTblItemInfoList = NULL;
    if (g_ispMloadTblItemInfoList[id].pName != NULL)
    {
        pIspMloadTblItemInfoList = &g_ispMloadTblItemInfoList[id];
    }
    return pIspMloadTblItemInfoList;
}

int HAL_ISP_MloadGetMloadId(int tableId)
{
    if (tableId > 17)
    {
        tableId -= 18;
    }
    return tableId;
}

int HAL_ISP_MloadApplyChn(HAL_ISP_HANDLE hnd, ISP_MloadMemCfg_t *pMloadMemCfg, int chn)
{
    ISP_HalHandle_t *handle = hnd;
    int ret = 0;
    int k;
    u32 val = 0;
    int tableId;
    int startIdChn;
    int endIdChn;
    int mloadId;
    int event;
    ss_miu_addr_t tblAddr;

    if (chn == 0)
    {
        startIdChn = 0;
        endIdChn = 17;
        event = E_ISP_CMDQ_IRQ_MLOAD0_DONE;
    }
    else if (chn == 1)
    {
        startIdChn = 18;
        endIdChn = 24;
        event = E_ISP_CMDQ_IRQ_MLOAD1_DONE;
    }
    else
    {
        return -1;
    }
    HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 1, 0x200);
    for (k = 0; k < 3; k++)
    {
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 0, 0x8000);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 0, 0x8000);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 0, 0x8000);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 1, 0x8000);
        HAL_ISP_RegWM(hnd, handle->isp0_cfg, 0xfc, 0, 0xffff);
        HAL_ISP_RegWM(hnd, handle->isp0_cfg, 0xfc, 0, 0xffff);
        HAL_ISP_RegWM(hnd, handle->isp0_cfg, 0xfc, 0, 0xffff);
    }
    HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, !pMloadMemCfg->skipWaitHwNotBusy, 0x1000);
    HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 0, 0x6000);
    HAL_ISP_CmdqIrqClear(hnd, event);
    for (tableId = startIdChn; tableId <= endIdChn; tableId++)
    {
        if (HAL_ISP_MloadGetTableItemInfo(tableId) == NULL)
        {
            continue;
        }
        if (!(pMloadMemCfg->dirty & (1 << tableId)))
        {
            continue;
        }
        if (pMloadMemCfg->miuAddrPerSlice != 0 && tableId == E_ISP_MLOAD_SHAD_ALSC_P0)
        {
            tblAddr = pMloadMemCfg->miuAddrPerSlice;
        }
        else if (pMloadMemCfg->miuAddrPerSlice != 0 && tableId == E_ISP_MLOAD_SHAD_ALSC_STA_P0)
        {
            tblAddr = pMloadMemCfg->miuAddrPerSlice + 0xe60;
        }
        else
        {
            tblAddr = pMloadMemCfg->miuAddr + g_ispMloadTblItemInfoList[tableId].offsetMem;
        }
        pMloadMemCfg->dirty &= ~(1 << tableId);
        if (g_ispMloadTblItemInfoList[tableId].bitWidth == 2)
        {
            val = 0;
        }
        else if (g_ispMloadTblItemInfoList[tableId].bitWidth == 4)
        {
            val = 1;
        }
        else if (g_ispMloadTblItemInfoList[tableId].bitWidth == 8)
        {
            val = 2;
        }
        else
        {
            ISP_ERR(234, "invalid width:%d\n", g_ispMloadTblItemInfoList[tableId].bitWidth);
            ret = -1;
        }
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, val, 3);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 1, 0x100);
        mloadId = tableId < 18 ? tableId : tableId - 18;
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0, mloadId, 0x1f);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 6, tblAddr >> 4, 0xffff);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 8, tblAddr >> 20, 0xffff);
        val = g_ispMloadTblItemInfoList[tableId].realSizeMem / g_ispMloadTblItemInfoList[tableId].bitWidth - 1;
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 2, val, 0xffff);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 4, 0, 0xffff);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x12, 1, 1);
        for (k = 0; k < 32; k++)
        {
            HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x12, 0, 1);
        }
    }
    if (ret == 0)
    {
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x16, 1, 0x200);
        HAL_ISP_RegWM(hnd, handle->isp_mload_cfg[chn], 0x12, 1, 2);
    }
    return ret;
}

int HAL_ISP_MloadApply(HAL_ISP_HANDLE hnd, ISP_MloadMemCfg_t *pMloadMemCfg, int startId, int endId, int chn)
{
    int ch;

    if (pMloadMemCfg == NULL)
    {
        return -1;
    }
    if (chn == -1)
    {
        for (ch = 0; ch < 4; ch++)
        {
            HAL_ISP_MloadApplyChn(hnd, pMloadMemCfg, ch);
        }
    }
    else
    {
        HAL_ISP_MloadApplyChn(hnd, pMloadMemCfg, chn);
    }
    return 0;
}

int HAL_ISP_MloadRead(HAL_ISP_HANDLE hnd, u8 tableId, u32 sramOffset, u16 *pData)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_mload *pMload;
    u32 sramWidth;
    int ret = 0;

    if (tableId >= E_ISP_MLOAD_SHAD_MAX)
    {
        ISP_ERR(329, "id out of range:%d\n", tableId);
        return -1;
    }
    pMload = handle->isp_mload_cfg[tableId < E_ISP_MLOAD_SHAD_FPN ? 0 : 1];
    pMload->reg_isp_miu2sram_en = 0;
    pMload->reg_isp_sram_rw = 0;
    pMload->reg_isp_sram_read_id = HAL_ISP_MloadGetMloadId(tableId);
    switch (g_ispMloadTblItemInfoList[tableId].bitWidth)
    {
        case 2:
            sramWidth = 0;
            break;
        case 4:
            sramWidth = 1;
            break;
        case 8:
            sramWidth = 2;
            break;
        default:
            ISP_ERR(351, "invalid width:%d\n", g_ispMloadTblItemInfoList[tableId].bitWidth);
            sramWidth = 0;
            ret = -1;
            break;
    }
    pMload->reg_isp_sram_width = sramWidth;
    pMload->reg_isp_sram_rd_addr = sramOffset;
    pMload->reg_isp_miu2sram_en = 1;
    pMload->reg_isp_sram_read_w1r = 1;
    pMload->reg_isp_sram_read_w1r = 1;
    pData[0] = pMload->reg_isp_sram_read_data_0;
    pData[1] = pMload->reg_isp_sram_read_data_1;
    pData[2] = pMload->reg_isp_sram_read_data_2;
    pMload->reg_isp_sram_rw = 1;
    return ret;
}

int HAL_ISP_MloadReadFromDram(ISP_ChnData_t *pChnData, u8 tableId, u32 dramOffset, u16 *pData)
{
    DrvMloadShd_t *pMloadIqShd;
    const u16 *pTable;
    const ISP_MloadTableItemInfo_t *pItemInfo;

    pMloadIqShd = pChnData->mloadData.pVirtMloadShd + pChnData->iqData.iqPerFrmActIdx;
    if (pMloadIqShd == NULL)
    {
        ISP_ERR(384, "null ptr or addr\n");
        return -1;
    }
    if (tableId >= E_ISP_MLOAD_SHAD_MAX)
    {
        ISP_ERR(390, "id out of range:%d\n", tableId);
        return -1;
    }
    pItemInfo = &g_ispMloadTblItemInfoList[tableId];
    pTable = (const u16 *)((u8 *)&pMloadIqShd->Shd + pItemInfo->offsetMem);
    switch (pItemInfo->bitWidth)
    {
        case 2:
            pData[0] = pTable[dramOffset];
            pData[1] = 0;
            pData[2] = 0;
            return 0;
        case 4:
            pData[0] = pTable[dramOffset * 2];
            pData[1] = pTable[dramOffset * 2 + 1];
            pData[2] = 0;
            return 0;
        case 8:
            pData[0] = pTable[dramOffset * 4];
            pData[1] = pTable[dramOffset * 4 + 1];
            pData[2] = pTable[dramOffset * 4 + 2];
            return 0;
        default:
            ISP_ERR(421, "invalid width:%d\n", pItemInfo->bitWidth);
            return -1;
    }
}
