#include "isp_macros.h"
#include "isp_poll.h"

bool DRV_ISP_GetFirstAwbDone(u32 dev, u32 chn)
{
    int ret;
    ISP_Device_t *pDev;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(44, "dev=%d or chn=%d out of range\n", dev, chn);
        return true;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        if (pDev->pChnData[chn] == NULL)
        {
            ISP_ERR(56, "chn%d not create\n", chn);
            ret = 0xffffffff;
        }
        else
        {
            ret = pDev->pChnData[chn]->cus3aData.earlyAwbDone.doAwbDone;
        }
        CamOsMutexUnlock(&pDev->devLock);
        if (ret == 0)
        {
            return false;
        }
        return true;
    }
    ISP_ERR(49, "dev not create\n");
    return true;
}

void DRV_ISP_Cus3aSetSensorAwbGain(ISP_ChnData_t *pChnData, ISP_Cus3aAwbOutput_t *pAwb, CusAWBResult_t *pInput)
{
    u32 nVifCh;
    int tempResult;
    u32 i;
    u8 snrReverseEn[5];

    i = 0;
    snrReverseEn[0] = 0;
    if (pChnData == NULL || pAwb == NULL || pInput == NULL)
    {
        ISP_ERR(84, "Invalid parameter\n");
        return;
    }
    if (!DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId))
    {
        return;
    }
    nVifCh = pChnData->snrData.vifChnId;
    if (pChnData->hdrData.snrHdrPipeNum < 2)
    {
        tempResult = DRV_ISP_SensorSetAwbGain(nVifCh, pAwb->gain.r, pAwb->gain.gb, pAwb->gain.b, snrReverseEn);
    }
    else
    {
        tempResult = i;
        for (; i < pChnData->hdrData.snrHdrPipeNum; i++)
        {
            tempResult |= DRV_ISP_SensorSetAwbGain(nVifCh + i, pAwb->gain.r, pAwb->gain.gb, pAwb->gain.b, snrReverseEn);
        }
    }
    if (tempResult != 0 || snrReverseEn[0] != 0)
    {
        return;
    }
    pAwb->gain.r = 0x400;
    pAwb->gain.gr = 0x400;
    pAwb->gain.gb = 0x400;
    pAwb->gain.b = 0x400;
}

int DRV_ISP_StaBufUpdate(ISP_ChnData_t *pChnData)
{
    u32 dev;
    u32 size;
    ISP_Module_t *pIspModule;
    void *staBuf;
    void *pVirtAddr;
    void *pStaVirtAligned;
    u64 miuAddr;

    dev = pChnData->dev;
    if (gp_ispModule->ispHwDev[dev]->halHnd == NULL)
    {
        ISP_ERR(147, "null pointer err\n");
        return -1;
    }
    if (!gp_ispModule->ispHwDev[dev]->suspendStatus)
    {
        staBuf = DRV_ISP_BufPoolGet(pChnData->staData.bufPoolHnd);
        pChnData->staData.bufPoolElmWorking = staBuf;
        if (staBuf == NULL)
        {
            pChnData->staData.pStaVirtAligned = NULL;
            ISP_ERR(185, "can't get sta buf\n");
            return -1;
        }
        size = DRV_ISP_BufPoolGetElmSize(pChnData->staData.bufPoolHnd);
        pVirtAddr = DRV_ISP_BufGetVirtAddr(staBuf);
        miuAddr = DRV_ISP_BufGetMiuAddr(staBuf);
        pStaVirtAligned = pVirtAddr;
        if (miuAddr & 0xf)
        {
            miuAddr = (miuAddr + 15) & 0xfffffffffffffff0;
            pStaVirtAligned = (void *)(((int)pVirtAddr + 15) & 0xfffffff0);
        }
        pIspModule = gp_ispModule;
        pChnData->staData.oriMiuAddr = miuAddr;
        pChnData->staData.curMiuAddr = miuAddr;
        pChnData->staData.pStaVirtAligned = pStaVirtAligned;
        pIspModule->ispHwDev[dev]->memAlloc.flush_cache(pVirtAddr, size);
    }
    return 0;
}

int DRV_ISP_StaHdrBackup(ISP_ChnData_t *pChnData, void *pResult, u64 frameId)
{
    ISP_Device_t *pDev;
    ISP_StaType_e awbType;
    ISP_StaType_e histoType;
    u32 memItemSize;
    u32 memItemOffset;

    if (pChnData->hdrData.ispHdrPipeNum <= 1)
    {
        return 0;
    }
    if (pChnData->staData.pStaVirtPre != NULL && pResult != NULL)
    {
        pDev = gp_ispModule->ispHwDev[pChnData->dev];
        if (!(frameId & 1))
        {
            awbType = E_ISP_STA_TYPE_AWB;
            histoType = E_ISP_STA_TYPE_HISTO0;
        }
        else
        {
            awbType = E_ISP_STA_TYPE_AWB_SHORT;
            histoType = E_ISP_STA_TYPE_HISTO0_SHORT;
        }
        memItemSize = HAL_ISP_StaGetMemItemSize(pDev->halHnd, awbType);
        memItemOffset = HAL_ISP_StaGetMemItemOffset(pDev->halHnd, awbType);
        CamOsMemcpy(pResult + memItemOffset, pChnData->staData.pStaVirtPre + memItemOffset, memItemSize);
        memItemSize = HAL_ISP_StaGetMemItemSize(pDev->halHnd, histoType);
        memItemOffset = HAL_ISP_StaGetMemItemOffset(pDev->halHnd, histoType);
        CamOsMemcpy(pResult + memItemOffset, pChnData->staData.pStaVirtPre + memItemOffset, memItemSize);
        pDev->memAlloc.flush_cache(pResult, DRV_ISP_BufPoolGetElmSize(pChnData->staData.bufPoolHnd));
    }
    pChnData->staData.pStaVirtPre = pResult;
    return 0;
}

int DRV_ISP_StaRewindPathConfig(ISP_ChnData_t *pChnData)
{
    u32 dev;
    ISP_ColorSpace_e colorSpace;
    ISP_BayerId_e bayerId;
    ISP_YuvOrder_e yuvOrder;

    dev = pChnData->dev;
    colorSpace = E_ISP_COLOR_SPACE_MAX;
    bayerId = E_ISP_PIXEL_BAYERID_MAX;
    yuvOrder = E_ISP_YUV_ORDER_MAX;
    DRV_ISP_GetColorSpaceAndYuvOrder(pChnData->inData.format, &colorSpace, &bayerId, &yuvOrder);
    pChnData->cus3aData.bayerFormat = bayerId;
    return HAL_ISP_StaRewindPathConfig(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData);
}

int DRV_ISP_VifStaCopyStaBuffer(ISP_ChnData_t *pChnData, ISP_StaType_e type, int metaIdx)
{
    ss_phys_addr_t metaPhyAddr;
    u32 metaDataSize;
    void *hnd;
    u32 memItemOffset;
    ss_phys_addr_t phyAddr;

    metaDataSize = pChnData->staData.vifStaCfg.pMetaDataSize[metaIdx];
    metaPhyAddr = pChnData->staData.vifStaCfg.pPhyMetaDataAddr[metaIdx];
    if (metaPhyAddr == 0)
    {
        ISP_ERR(257, "Error: VIF STA buff NULL Addr: 0x%llx\n", metaPhyAddr);
        return -1;
    }
    hnd = pChnData->staData.bufPoolElmWorking;
    if (hnd == NULL)
    {
        ISP_ERR(263, "Error: bufPoolElmWorking NULL Addr\n");
        return -1;
    }
    phyAddr = DRV_ISP_BufGetPhyAddr(hnd);
    if (phyAddr != 0)
    {
        memItemOffset = HAL_ISP_StaGetMemItemOffset(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, type);
        if (g_miSysInternalApis.mi_sys_MemcpyPa(phyAddr + memItemOffset, pChnData->staData.vifStaCfg.pPhyMetaDataAddr[metaIdx], metaDataSize) == 0)
        {
            return 0;
        }
        ISP_ERR(278, "Error: STA buff copy fail src:0x%llx dst:0x%llx\n", pChnData->staData.vifStaCfg.pPhyMetaDataAddr[metaIdx], phyAddr + memItemOffset);
        return -1;
    }
    ISP_ERR(270, "Error: STA buff Addr:0x%llx\n", (u64)0);
    return -1;
}

int DRV_ISP_VifStaUpdateBuffer(ISP_ChnData_t *pChnData)
{
    int i;
    int type;
    int metaIdx;

    if (pChnData->staData.vifStaCfg.staModeMask == 0)
    {
        return 0;
    }
    for (i = 0; i < 9; i++)
    {
        if (!((pChnData->staData.vifStaCfg.staModeMask >> i) & 1))
        {
            continue;
        }
        switch (1 << i)
        {
            case 1:
                type = E_ISP_STA_TYPE_AWB;
                metaIdx = pChnData->staData.vifStaCfg.awbMetaIndex;
                break;
            case 2:
                metaIdx = pChnData->staData.vifStaCfg.aeMetaIndex;
                type = E_ISP_STA_TYPE_AE;
                break;
            case 4:
                metaIdx = pChnData->staData.vifStaCfg.histoMetaIndex;
                type = E_ISP_STA_TYPE_HISTO0;
                break;
            case 8:
                metaIdx = pChnData->staData.vifStaCfg.afMetaIndex;
                type = E_ISP_STA_TYPE_AF;
                break;
            default:
                continue;
        }
        DRV_ISP_VifStaCopyStaBuffer(pChnData, type, metaIdx);
    }
    return 0;
}

int DRV_ISP_StaAssignRefHandle(ISP_ChnData_t *pChnData, void *pVirAddr)
{
    int type;

    if (pVirAddr == NULL)
    {
        ISP_ERR(358, "null data:0x%px, addr:0x%px\n", pChnData, 0);
        return -1;
    }
    for (type = 0; type < 8; type++)
    {
        pChnData->staData.staResultRef[type] = (u8 *)pVirAddr + HAL_ISP_StaGetMemItemOffset(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, type);
    }
    return 0;
}

void DRV_ISP_Cus3aInitData(ISP_ChnData_t *pChnData)
{
    ISP_Cus3aAfSubWin_t *pSubWin;
    int i;

    pChnData->cus3aData.aeOutput.snrShutter[0] = 300;
    pChnData->cus3aData.aeOutput.snrShutter[1] = 300;
    pChnData->cus3aData.aeOutput.snrShutter[2] = 300;
    pChnData->cus3aData.aeOutput.fnx10 = 16;
    pChnData->cus3aData.awbOutput.gain.r = 0x400;
    pChnData->cus3aData.awbOutput.gain.gr = 0x400;
    pChnData->cus3aData.awbOutput.gain.gb = 0x400;
    pChnData->cus3aData.awbOutput.gain.b = 0x400;
    pChnData->cus3aData.aeWin.blkNumX = 32;
    pChnData->cus3aData.aeWin.blkNumY = 32;
    pChnData->cus3aData.aeOutput.snrGain[0] = 0x400;
    pChnData->cus3aData.aeOutput.ispGain[0] = 0x400;
    pChnData->cus3aData.aeOutput.snrGain[1] = 0x400;
    pChnData->cus3aData.aeOutput.ispGain[1] = 0x400;
    pChnData->cus3aData.aeOutput.snrGain[2] = 0x400;
    pChnData->cus3aData.aeOutput.ispGain[2] = 0x400;
    pChnData->cus3aData.awbWin.blkNumX = 128;
    pChnData->cus3aData.awbWin.blkNumY = 90;
    pChnData->cus3aData.aeOutput.targetx10 = 0;
    pChnData->snrData.fps = 0;
    pChnData->cus3aData.afWin.roiMode = 0;
    pChnData->cus3aData.afWin.verticalBlockNum = 1;
    for (i = 0; i < 16; i++)
    {
        pSubWin = &pChnData->cus3aData.afWin.subWin[i];
        pSubWin->startX = (i & 3) * 256;
        pSubWin->endX = pSubWin->startX + 255;
        pSubWin->startY = (i >> 2) * 256;
        pSubWin->endY = pSubWin->startY + 255;
    }
}

void DRV_ISP_Cus3aHdrSwitchSourceUpdate(ISP_ChnData_t *pChnData)
{
    bool enableState;
    int hdrCurrentIdx;

    if (pChnData->hdrData.ispHdrPipeNum > 1 && !DRV_ISP_IsHdrSingleChn(pChnData->hdrData.exposureMask) && DRV_ISP_AiBnrCurrentMode(pChnData) != 3)
    {
        enableState = DRV_ISP_AiHdrGetEnableState(pChnData);
        if (!enableState && !pChnData->inject3aProc)
        {
            hdrCurrentIdx = HAL_ISP_StaGetHdrCurrentIdx(&pChnData->swapIdx, &pChnData->hdrData);
            pChnData->cus3aData.histoSrc = pChnData->cus3aData.histoSrcHdr[hdrCurrentIdx];
            pChnData->cus3aData.awbSrc = pChnData->cus3aData.awbSrcHdr[hdrCurrentIdx];
        }
    }
}

static int _DRV_ISP_Cus3aVifStaConfig(ISP_ChnData_t *pChnData)
{
    int ret;
    ISP_Cus3aDataToVif_t stIspCus3aDataToVif;

    CamOsMemset(&stIspCus3aDataToVif, 0, sizeof(stIspCus3aDataToVif));
    ret = HAL_ISP_AESourceInIsp(pChnData->cus3aData.aeSrc);
    if (!ret)
    {
        stIspCus3aDataToVif.aeEnable = pChnData->cus3aData.aeEnable;
        stIspCus3aDataToVif.aeSrc = pChnData->cus3aData.aeSrc;
        stIspCus3aDataToVif.sensorPad = pChnData->snrData.bindId;
        CamOsMemcpy(&stIspCus3aDataToVif.aeWin, &pChnData->cus3aData.aeWin, sizeof(ISP_Cus3aAeWin_t));
        CamOsMemcpy(&stIspCus3aDataToVif.aeRect, &pChnData->cus3aData.aeRect, sizeof(ISP_WindowRect_t));
        CamOsMemcpy(&stIspCus3aDataToVif.aeRectMax, &pChnData->cus3aData.aeRectMax, sizeof(ISP_WindowRect_t));
    }
    if (!HAL_ISP_AFSourceInIsp(pChnData->cus3aData.afSrc))
    {
        stIspCus3aDataToVif.sensorPad = pChnData->snrData.bindId;
        stIspCus3aDataToVif.afEnable = pChnData->cus3aData.afEnable;
        stIspCus3aDataToVif.afSrc = pChnData->cus3aData.afSrc;
        CamOsMemcpy(&stIspCus3aDataToVif.afRect, &pChnData->cus3aData.afRect, sizeof(ISP_WindowRect_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afFilter, &pChnData->cus3aData.afFilter, sizeof(CusAFFilter_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afFilterSq, &pChnData->cus3aData.afFilterSq, sizeof(CusAFFilterSq_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afBnr, &pChnData->cus3aData.afBnr, sizeof(CusAFBNR_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afYParam, &pChnData->cus3aData.afYParam, sizeof(CusAFYParam_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afPreFilter, &pChnData->cus3aData.afPreFilter, sizeof(CusAFPreFilter_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afFirFilter, &pChnData->cus3aData.afFirFilter, sizeof(CusAFFirFilter_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afYMap, &pChnData->cus3aData.afYMap, sizeof(CusAFYMap_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afLdg, &pChnData->cus3aData.afLdg, sizeof(CusAFLdg_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afPeakMode, &pChnData->cus3aData.afPeakMode, sizeof(CusAFPeakMode_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afGMode, &pChnData->cus3aData.afGMode, sizeof(CusAFGMode_t));
        CamOsMemcpy(&stIspCus3aDataToVif.afWin, &pChnData->cus3aData.afWin, sizeof(ISP_Cus3aAfWin_t));
    }
    if (HAL_ISP_AESourceInIsp(pChnData->cus3aData.aeSrc) && HAL_ISP_AFSourceInIsp(pChnData->cus3aData.afSrc))
    {
        return 0;
    }
    return DRV_ISP_VifStaSetUpdate(&stIspCus3aDataToVif);
}

int DRV_ISP_Cus3aSetAwbEarlyDone(ISP_ChnData_t *pChnData, CusEarlyAwbDoneEnable_t *pData)
{
    if (pChnData->ctrlFlag & 2)
    {
        pChnData->cus3aData.awbEarlyDoneInfo.enable = pData->bEarlyAwbDoneEn != 0;
        pChnData->cus3aData.awbEarlyDoneInfo.ratio = pData->u16EarlyAwbDoneRatio;
    }
    return 0;
}

int DRV_ISP_Cus3aStaConfig(ISP_ChnData_t *pChnData)
{
    bool enable;
    u32 dev;
    u8 ratio;
    u16 awbRectH;
    ISP_Cus3aHistoWin_t *pWin;
    ISP_RgbirWin_t rgbirWin;

    dev = pChnData->dev;
    HAL_ISP_StaSetSourceSelect(gp_ispModule->ispHwDev[dev]->halHnd, 0, &pChnData->cus3aData);
    HAL_ISP_StaGetWindowSizeBySource(gp_ispModule->ispHwDev[dev]->halHnd, pChnData);
    enable = DRV_ISP_IsRgbirType(pChnData->inData.format);
    if (enable)
    {
        rgbirWin.blk_x_offset = 0;
        rgbirWin.blk_y_offset = 0;
        rgbirWin.roi_x_offset = 0;
        rgbirWin.roi_x_size = 127;
        rgbirWin.roi_y_offset = 0;
        rgbirWin.roi_y_size = 89;
        rgbirWin.blk_height = pChnData->iqData.height / 180 * 2 - 1;
        rgbirWin.blk_width = (pChnData->iqData.width >> 8) * 2 - 1;
        rgbirWin.roi_div = 0x40000 / ((rgbirWin.blk_width + 1) * (rgbirWin.blk_height + 1));
        HAL_ISP_RgbirSetWin(gp_ispModule->ispHwDev[dev]->halHnd, &rgbirWin);
        enable = pChnData->staData.bufInfo.valid;
    }
    HAL_ISP_RgbirStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, enable);
    if (DRV_ISP_IsYuvType(pChnData->inData.format))
    {
        HAL_ISP_AeStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
        HAL_ISP_HistoStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, 0, false);
        HAL_ISP_HistoStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, 1, false);
        HAL_ISP_AwbStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
        HAL_ISP_AfStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
        return 0;
    }
    if (pChnData->cus3aData.awbEarlyDoneInfo.enable)
    {
        ratio = pChnData->cus3aData.awbEarlyDoneInfo.ratio;
        awbRectH = pChnData->cus3aData.awbRect.h;
        if (ratio < 1 || ratio > 100)
        {
            pChnData->cus3aData.awbEarlyDoneInfo.enable = false;
            ratio = 100;
        }
        pChnData->cus3aData.awbRect.h = awbRectH * ratio / 100;
    }
    if (HAL_ISP_AESourceInIsp(pChnData->cus3aData.aeSrc))
    {
        if (pChnData->cus3aData.aeEnable)
        {
            HAL_ISP_AeSetWin(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.aeWin, &pChnData->cus3aData.aeRect, &pChnData->cus3aData.aeRectMax);
        }
        HAL_ISP_AeStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->cus3aData.aeEnable);
    }
    pWin = &pChnData->cus3aData.histoWin;
    HAL_ISP_HistoSetAttr(gp_ispModule->ispHwDev[dev]->halHnd, pWin, &pChnData->cus3aData.histoRect);
    HAL_ISP_HistoSetWin(gp_ispModule->ispHwDev[dev]->halHnd, 0, pWin);
    HAL_ISP_HistoSetWin(gp_ispModule->ispHwDev[dev]->halHnd, 1, pWin);
    HAL_ISP_HistoStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, 0, pChnData->cus3aData.aeEnable);
    HAL_ISP_HistoStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, 1, pChnData->cus3aData.aeEnable);
    HAL_ISP_AwbSetWin(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.awbWin, &pChnData->cus3aData.awbRect, &pChnData->cus3aData.awbRectMax);
    HAL_ISP_AwbStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->cus3aData.awbEnable);
    if (HAL_ISP_AFSourceInIsp(pChnData->cus3aData.afSrc) && pChnData->cus3aData.afRect.w > 4 && pChnData->cus3aData.afRect.h > 4)
    {
        HAL_ISP_AfSetFilter(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afFilter);
        HAL_ISP_AfSetFilterSq(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afFilterSq);
        HAL_ISP_AfSetBnr(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afBnr);
        HAL_ISP_AfSetYParam(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afYParam);
        HAL_ISP_AfSetPreFilter(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afPreFilter);
        HAL_ISP_AfSetFirFilter(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afFirFilter);
        HAL_ISP_AfSetYMap(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afYMap, pChnData->cus3aData.afSrc);
        HAL_ISP_AfSetLdg(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afLdg);
        HAL_ISP_AfSetPeakMode(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afPeakMode);
        HAL_ISP_AfSetGMode(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afGMode);
        HAL_ISP_AfSetWin(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->cus3aData.afWin, &pChnData->cus3aData.afRect, pChnData->cus3aData.afSrc, pChnData->cus3aData.afGMode.u8GModeEn, pChnData->dnrData.bnRatio);
        HAL_ISP_AfStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->cus3aData.afEnable);
    }
    return _DRV_ISP_Cus3aVifStaConfig(pChnData);
}

int DRV_ISP_Cus3aStaDisable(ISP_ChnData_t *pChnData)
{
    u32 dev;

    dev = pChnData->dev;
    HAL_ISP_AeStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    HAL_ISP_AwbStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    HAL_ISP_AfStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    HAL_ISP_HistoStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, 0, false);
    HAL_ISP_HistoStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, 1, false);
    HAL_ISP_RgbirStaEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    return 0;
}

int DRV_ISP_Cus3aTriggerFrameEvent(ISP_ChnData_t *pChnData, u32 mask3a)
{
    u32 skip3aCount;

    if (!(pChnData->ctrlFlag & 7))
    {
        return 0;
    }
    skip3aCount = pChnData->staData.skip3aCount;
    if (skip3aCount == 0)
    {
        DRV_ISP_PollTriggerEvent(pChnData->dev, pChnData->chn, E_ISP_POLL_EVENT_FRAME, mask3a, 1);
        return 0;
    }
    pChnData->staData.skip3aCount = skip3aCount - 1;
    return 0;
}

int DRV_ISP_Cus3aTriggerReopenEvent(ISP_ChnData_t *pChnData)
{
    if (pChnData->ctrlFlag & 7)
    {
        DRV_ISP_PollTriggerEvent(pChnData->dev, pChnData->chn, E_ISP_POLL_EVENT_REOPEN, 0, 1);
    }
    return 0;
}

int DRV_ISP_Cus3aTriggerResumeEvent(ISP_ChnData_t *pChnData)
{
    if (pChnData->ctrlFlag & 7)
    {
        DRV_ISP_PollTriggerEvent(pChnData->dev, pChnData->chn, E_ISP_POLL_EVENT_RESUME, 0, 1);
    }
    return 0;
}

int DRV_ISP_Cus3aTriggerAlgoEvent(ISP_ChnData_t *pChnData)
{
    u32 flag;
    u32 ctrlFlag;

    ctrlFlag = pChnData->ctrlFlag;
    flag = ctrlFlag & 1;
    if (ctrlFlag & 2)
    {
        flag |= 2;
    }
    if (ctrlFlag & 4)
    {
        flag |= 4;
    }
    else if (flag == 0)
    {
        return 0;
    }
    DRV_ISP_PollTriggerEvent(pChnData->dev, pChnData->chn, E_ISP_POLL_EVENT_ALGO, flag, 1);
    return 0;
}

void DRV_ISP_Cus3aCompensateIspGain(ISP_ChnData_t *pChnData)
{
    u32 i;
    u32 vifChnId;
    u32 snrHdrPipeNum;
    u32 shutter[3] = {0};
    u32 gain[3] = {0};
    u32 ispGain[3] = {0};
    u64 compGain;

    snrHdrPipeNum = pChnData->hdrData.snrHdrPipeNum;
    if (snrHdrPipeNum < 1 || snrHdrPipeNum > 3)
    {
        ISP_ERR(780, "not support snrHdrPipeNum:%d\n", snrHdrPipeNum);
        return;
    }
    vifChnId = pChnData->snrData.vifChnId;
    for (i = 0; i < snrHdrPipeNum; i++)
    {
        shutter[i] = pChnData->cus3aData.aeOutput.snrShutter[i];
        gain[i] = pChnData->cus3aData.aeOutput.snrGain[i];
        ispGain[i] = pChnData->cus3aData.aeOutput.ispGain[i];
    }
    if (pChnData->hdrData.type != E_ISP_HDR_TYPE_OFF)
    {
        for (i = 0; i < pChnData->hdrData.snrHdrPipeNum; i++)
        {
            shutter[i] = DRV_ISP_SensorTryShutter(vifChnId + i, pChnData->cus3aData.aeOutput.snrShutter[i]);
            gain[i] = DRV_ISP_SensorTryGain(vifChnId + i, pChnData->cus3aData.aeOutput.snrGain[i]);
        }
    }
    for (i = 0; i < pChnData->hdrData.snrHdrPipeNum; i++)
    {
        if (gain[i] == 0 || shutter[i] == 0)
        {
            ISP_WRN(807, "zero gain or shutter, continue\n");
            continue;
        }
        if (gain[i] != pChnData->cus3aData.aeOutput.snrGain[i] || shutter[i] != pChnData->cus3aData.aeOutput.snrShutter[i])
        {
            compGain = (u64)pChnData->cus3aData.aeOutput.snrGain[i] * ispGain[i] / gain[i];
            compGain = compGain * pChnData->cus3aData.aeOutput.snrShutter[i] / shutter[i];
            ispGain[i] = IQ_MAX((u32)compGain, 0x400);
        }
        pChnData->cus3aData.aeOutput.snrGain[i] = gain[i];
        pChnData->cus3aData.aeOutput.snrShutter[i] = shutter[i];
        pChnData->cus3aData.aeOutput.ispGain[i] = ispGain[i];
    }
}

int DRV_ISP_Cus3aUpdateCtrlFlag(ISP_ChnData_t *pChnData, u32 status)
{
    if (pChnData == NULL)
    {
        return 0;
    }
    pChnData->ctrlFlag = (pChnData->ctrlFlag & ~7) | (status & 7);
    return 0;
}

int DRV_ISP_Cus3aCheckCtrlFlag(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    if (DRV_ISP_IsYuvType(pChnCfg->inCfg.format))
    {
        pChnData->ctrlFlag &= 0xfffffff8;
    }
    return 0;
}

int DRV_ISP_Cus3aSetEnableStatus(u32 dev, u32 chn, Cus3AEnable_t *pEn)
{
    ISP_Device_t *pIspHwDev;
    u32 cus3aFlag;

    pIspHwDev = gp_ispModule->ispHwDev[dev];
    if (pEn->bAE == 0)
    {
        cus3aFlag = pIspHwDev->cus3aFlag[chn] & 0xfffffffe;
    }
    else
    {
        cus3aFlag = pIspHwDev->cus3aFlag[chn] | 1;
    }
    pIspHwDev->cus3aFlag[chn] = cus3aFlag;
    if (pEn->bAWB == 0)
    {
        cus3aFlag &= 0xfffffffd;
    }
    else
    {
        cus3aFlag |= 2;
    }
    pIspHwDev->cus3aFlag[chn] = cus3aFlag;
    if (pEn->bAF == 0)
    {
        cus3aFlag &= 0xfffffffb;
    }
    else
    {
        cus3aFlag |= 4;
    }
    pIspHwDev->cus3aFlag[chn] = cus3aFlag;
    ISP_INF(910, "cus3aFlag:0x%x\n", cus3aFlag);
    return 0;
}

int DRV_ISP_Cus3aSetAeParam(ISP_ChnData_t *pChnData, CusAEResult_t *pInput)
{
    u32 snrHdrPipeNum;
    u32 bindId;
    u32 exposureMask;
    u32 i;
    u32 change;

    if (!(pChnData->ctrlFlag & 1))
    {
        return 0;
    }
    snrHdrPipeNum = pChnData->hdrData.snrHdrPipeNum;
    if (snrHdrPipeNum < 1 || snrHdrPipeNum > 3)
    {
        ISP_ERR(930, "not support snrHdrPipeNum:%d\n", snrHdrPipeNum);
        return -1;
    }
    if (!pChnData->cus3aData.resumeCus3a)
    {
        change = pInput->Change;
        pChnData->cus3aData.aeOutput.change = change;
        if ((change != 0 || !pChnData->enable) && (DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId) || pChnData->snrData.snrFlag != 0))
        {
            snrHdrPipeNum = pChnData->hdrData.snrHdrPipeNum;
            for (i = 0; i != snrHdrPipeNum; i++)
            {
                pChnData->cus3aData.aeOutput.snrShutter[i] = pInput->Shutter[i];
                pChnData->cus3aData.aeOutput.snrGain[i] = pInput->SensorGain[i];
            }
        }
        if (pInput->Change != 0)
        {
            snrHdrPipeNum = pChnData->hdrData.snrHdrPipeNum;
            for (i = 0; snrHdrPipeNum != i; i++)
            {
                pChnData->cus3aData.aeOutput.ispGain[i] = pInput->IspGain[i];
            }
            bindId = pChnData->snrData.bindId;
            pChnData->cus3aData.aeOutput.hdrRatio[0] = pInput->HdrRatio[0];
            pChnData->cus3aData.aeOutput.hdrRatio[1] = pInput->HdrRatio[1];
            pChnData->cus3aData.aeOutput.fnx10 = pInput->FNx10;
            pChnData->cus3aData.aeOutput.debandfps = pInput->DebandFPS;
            pChnData->cus3aData.aeOutput.gammaBlendRatio = pInput->GMBlendRatio;
            if (DRV_ISP_IsSensorBindValid(bindId))
            {
                DRV_ISP_Cus3aCompensateIspGain(pChnData);
            }
            if (pChnData->cus3aData.aeOutput.hdrRatio[0] == 0x400)
            {
                exposureMask = 4;
            }
            else
            {
                exposureMask = 5;
            }
            pChnData->hdrData.exposureMask = exposureMask;
        }
        pChnData->cus3aData.aeOutput.i4BVx16384 = pInput->i4BVx16384;
        pChnData->cus3aData.aeOutput.curYx10[0] = pInput->WeightY * 10;
        pChnData->cus3aData.aeOutput.curYx10[1] = pInput->AvgY * 10;
        pChnData->cus3aData.aeOutput.avgYx10[0] = pInput->AvgY * 10;
        pChnData->cus3aData.aeOutput.avgYx10[1] = pInput->AvgY * 10;
        pChnData->cus3aData.aeOutput.targetx10 = pInput->SceneTargetx10;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_SET_AE))
        {
            ISP_INF(1024, "[chn=%u][frm=%llu]change=%u, AvgY=%u, BV=%u, FN=%u, L=(%u, %u, %u), M/S=(%u, %u, %u), S=(%u, %u, %u), HdrRatio=(%u, %u)\n", pChnData->chn, pChnData->frameCount, pChnData->cus3aData.aeOutput.change, pInput->AvgY, pInput->i4BVx16384, pInput->FNx10, pInput->SensorGain[0], pInput->Shutter[0], pInput->IspGain[0], pInput->SensorGain[1], pInput->Shutter[1], pInput->IspGain[1], pInput->SensorGain[2], pInput->Shutter[2], pInput->IspGain[2], pInput->HdrRatio[0], pInput->HdrRatio[1]);
        }
        if (!DRV_ISP_IsUserSnrMode())
        {
            DRV_ISP_ConfigFrameIq(pChnData, E_ISP_RUN_STATE_SET_AE);
        }
        pChnData->cus3aData.doAeCount++;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAwbParam(ISP_ChnData_t *pChnData, CusAWBResult_t *pInput)
{
    ISP_Device_t *pDev;
    u32 dev;
    u32 iqActIdx;
    IqInfo_t *pTIq;

    if (!(pChnData->ctrlFlag & 2))
    {
        return 0;
    }
    if (pInput->Change != 0)
    {
        pChnData->cus3aData.awbOutput.gain.r = pInput->R_gain;
        pChnData->cus3aData.awbOutput.gain.gr = pInput->G_gain;
        pChnData->cus3aData.awbOutput.gain.gb = pInput->G_gain;
        pChnData->cus3aData.awbOutput.gain.b = pInput->B_gain;
        pChnData->cus3aData.awbOutput.colorTemperature = pInput->ColorTmp;
        DRV_ISP_Cus3aSetSensorAwbGain(pChnData, &pChnData->cus3aData.awbOutput, pInput);
    }
    if (!pChnData->cus3aData.awbEarlyDoneInfo.enable || !DRV_ISP_IsRealTimeMode(pChnData->inputMode))
    {
        DRV_ISP_UpdateIq(pChnData, E_ISP_RUN_STATE_SET_AWB);
        DRV_ISP_ConfigFrameIq(pChnData, E_ISP_RUN_STATE_SET_AWB);
        pChnData->actFlag &= ~E_ISP_PIPE_ACTION_WDR_EF_1ST;
        pChnData->cus3aData.earlyAwbDone.doAwbDone = true;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_SET_AWB))
        {
            ISP_INF(1111, "[chn=%d][frm=%llu]change=%d, r=%d, g=%d, b=%d, tmp=%d\n", pChnData->chn, pChnData->frameCount, pChnData->cus3aData.awbOutput.change, pInput->R_gain, pInput->G_gain, pInput->B_gain, pInput->ColorTmp);
        }
        return 0;
    }
    dev = pChnData->dev;
    iqActIdx = pChnData->iqData.iqActIdx;
    pTIq = &pChnData->iqData.tIq[iqActIdx];
    pDev = gp_ispModule->ispHwDev[dev];
    pChnData->cus3aData.awbEarlyDoneInfo.enable = false;
    pChnData->cus3aData.awbEarlyDoneInfo.ratio = 100;
    pTIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = pChnData->hdrData.ispHdrPipeNum > 1;
    pTIq->tIqOutput.tIsp.Shd.wbg.r_gain = pChnData->cus3aData.awbOutput.gain.r;
    pTIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pChnData->cus3aData.awbOutput.gain.gr;
    pTIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pChnData->cus3aData.awbOutput.gain.gb;
    pTIq->tIqOutput.tIsp.Shd.wbg.b_gain = pChnData->cus3aData.awbOutput.gain.b;
    DRV_ISP_CmdqSwitchMode(dev, E_ISP_CMDQ_MODE_CMD, pDev->pLocalCmdqHnd);
    HAL_ISP_IqSetWbgCfg(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, &pTIq->tIqOutput.tIsp.Shd.wbg);
    DRV_ISP_Cus3aStaConfig(pChnData);
    DRV_ISP_CmdqKickOffBuffer(pChnData->dev);
    return 0;
}

int DRV_ISP_Cus3aSetAeWinBlock(ISP_ChnData_t *pChnData, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e *pType)
{
    int ret;
    u32 pBlkNumX[3];

    pBlkNumX[0] = 0;
    pBlkNumX[1] = 0;
    if (!(pChnData->ctrlFlag & 1))
    {
        return 0;
    }
    ret = HAL_ISP_AeGetWinBlockNum((ISP_HalHandle_t *)gp_ispModule->ispHwDev[pChnData->dev], *pType, pBlkNumX, pBlkNumX + 1);
    if (ret != 0)
    {
        ISP_ERR(1131, "set blk num fail\n");
        return -1;
    }
    pChnData->cus3aData.aeWin.blkSizeX = 0;
    pChnData->cus3aData.aeWin.blkSizeY = 0;
    pChnData->cus3aData.aeWin.blkNumX = pBlkNumX[0];
    pChnData->cus3aData.aeWin.blkNumY = pBlkNumX[1];
    pChnData->configExecutePipe = true;
    return 0;
}

int DRV_ISP_Cus3aSetAeHistWin(ISP_ChnData_t *pChnData, CusAEHistWin_t *pHistWin)
{
    if (pChnData->ctrlFlag & 1)
    {
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAwbSampling(ISP_ChnData_t *pChnData, CusAWBSample_t *pSampling)
{
    MI_U32 sizeY;
    MI_U32 sizeX;

    if (!(pChnData->ctrlFlag & 2))
    {
        return 0;
    }
    sizeX = pSampling->SizeX;
    if (sizeX == 0)
    {
        sizeX = 4;
    }
    pChnData->cus3aData.awbWin.validX = sizeX;
    sizeY = pSampling->SizeY;
    if (sizeY == 0)
    {
        sizeY = 2;
    }
    pChnData->cus3aData.awbWin.validY = sizeY;
    pChnData->cus3aData.awbWin.accEnhanceRatio = pSampling->IncRatio;
    pChnData->configExecutePipe = true;
    return 0;
}

int DRV_ISP_Cus3aSetAeWinBlockRange(ISP_ChnData_t *pChnData, CusAEAWBCropSize_t *pRect)
{
    u32 rectW;
    u32 rectH;

    if (!(pChnData->ctrlFlag & 1))
    {
        return 0;
    }
    rectW = pChnData->inData.rect.w;
    rectH = pChnData->inData.rect.h;
    pChnData->cus3aData.aeRect.x = (int)(rectW * pRect->CropX) / 1024;
    pChnData->cus3aData.aeRect.y = (int)(rectH * pRect->CropY) / 1024;
    pChnData->cus3aData.aeRect.w = (int)(rectW * pRect->CropW) / 1024;
    pChnData->cus3aData.aeRect.h = (int)(rectH * pRect->CropH) / 1024;
    pChnData->configExecutePipe = true;
    return 0;
}

int DRV_ISP_Cus3aSetAwbWinBlockRange(ISP_ChnData_t *pChnData, CusAEAWBCropSize_t *pRect)
{
    u32 rectW;
    u32 rectH;

    if (!(pChnData->ctrlFlag & 2))
    {
        return 0;
    }
    rectW = pChnData->inData.rect.w;
    rectH = pChnData->inData.rect.h;
    pChnData->cus3aData.awbRect.x = (int)(rectW * pRect->CropX) / 1024;
    pChnData->cus3aData.awbRect.y = (int)(rectH * pRect->CropY) / 1024;
    pChnData->cus3aData.awbRect.w = (int)(rectW * pRect->CropW) / 1024;
    pChnData->cus3aData.awbRect.h = (int)(rectH * pRect->CropH) / 1024;
    pChnData->configExecutePipe = true;
    return 0;
}

int DRV_ISP_Cus3aSetAfWindow(ISP_ChnData_t *pChnData, CusAFWin_t *pAfWin)
{
    u32 i;
    u32 endX;
    u32 startX;
    AF_WINDOW_PARAM_t *pPara;

    if (!(pChnData->ctrlFlag & 4))
    {
        return 0;
    }
    if (pAfWin->mode == AF_ROI_MODE_MATRIX && pAfWin->u32_vertical_block_number > 16)
    {
        ISP_ERR(1221, "af win over range, %u rows\n", pAfWin->u32_vertical_block_number);
        return -1;
    }
    for (i = 0; i < 16; i++)
    {
        pPara = &pAfWin->stParaAPI[i];
        if (pAfWin->mode == AF_ROI_MODE_MATRIX)
        {
            if (i < pAfWin->u32_vertical_block_number - 1 && i != 15 && pAfWin->stParaAPI[i + 1].u32StartY <= pPara->u32EndY)
            {
                ISP_ERR(1227, "id:%d, af win over range, next start_y <= end_y\n", i);
                return -1;
            }
            if (i < pAfWin->u32_vertical_block_number && pPara->u32EndY <= pPara->u32StartY)
            {
                ISP_ERR(1234, "id:%d, af win over range, end_y <= start_y!!\n", i);
                return -1;
            }
        }
        else if (pPara->u32EndY <= pPara->u32StartY)
        {
            ISP_ERR(1242, "id:%d, af win over range, end_y <= start_y\n", i);
            return -1;
        }
        endX = pPara->u32EndX;
        startX = pPara->u32StartX;
        if (endX <= startX)
        {
            ISP_ERR(1249, "id:%d, af win over range, end_x <= start_x!!\n", i);
            return -1;
        }
        if (startX > 1023 || endX > 1023 || (pPara->u32StartY > 1023 || pPara->u32EndY > 1023))
        {
            pPara->u32EndX = 1023;
            ISP_ERR(1257, "id:%d, af win over range:[0,1023], startx:%d,starty:%d,endx:%d,endy:%d\n", i, pPara->u32StartX, pPara->u32StartY, 1023, pPara->u32EndY);
            return -1;
        }
    }
    pChnData->cus3aData.afWin.roiMode = pAfWin->mode;
    pChnData->cus3aData.afWin.verticalBlockNum = pAfWin->u32_vertical_block_number;
    for (i = 0; i < 16; i++)
    {
        pChnData->cus3aData.afWin.subWin[i].startX = pAfWin->stParaAPI[i].u32StartX;
        pChnData->cus3aData.afWin.subWin[i].startY = pAfWin->stParaAPI[i].u32StartY;
        pChnData->cus3aData.afWin.subWin[i].endX = pAfWin->stParaAPI[i].u32EndX;
        pChnData->cus3aData.afWin.subWin[i].endY = pAfWin->stParaAPI[i].u32EndY;
    }
    pChnData->configExecutePipe = true;
    return 0;
}

int DRV_ISP_Cus3aSetAfFilter(ISP_ChnData_t *pChnData, CusAFFilter_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afFilter, pAfData, sizeof(CusAFFilter_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfFilterSq(ISP_ChnData_t *pChnData, CusAFFilterSq_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afFilterSq, pAfData, sizeof(CusAFFilterSq_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfBnr(ISP_ChnData_t *pChnData, CusAFBNR_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afBnr, pAfData, sizeof(CusAFBNR_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfYParam(ISP_ChnData_t *pChnData, CusAFYParam_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afYParam, pAfData, sizeof(CusAFYParam_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfPreFilter(ISP_ChnData_t *pChnData, CusAFPreFilter_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afPreFilter, pAfData, sizeof(CusAFPreFilter_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfFirFilter(ISP_ChnData_t *pChnData, CusAFFirFilter_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afFirFilter, pAfData, sizeof(CusAFFirFilter_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfYMap(ISP_ChnData_t *pChnData, CusAFYMap_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afYMap, pAfData, sizeof(CusAFYMap_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfLdg(ISP_ChnData_t *pChnData, CusAFLdg_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afLdg, pAfData, sizeof(CusAFLdg_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfPeakMode(ISP_ChnData_t *pChnData, CusAFPeakMode_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afPeakMode, pAfData, sizeof(CusAFPeakMode_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAfGMode(ISP_ChnData_t *pChnData, CusAFGMode_t *pAfData)
{
    if (pChnData->ctrlFlag & 4)
    {
        CamOsMemcpy(&pChnData->cus3aData.afGMode, pAfData, sizeof(CusAFGMode_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAeSource(ISP_ChnData_t *pChnData, CusAESource_e *pData)
{
    if (pChnData->ctrlFlag & 1)
    {
        pChnData->cus3aData.aeSrc = *pData;
        CamOsMemset(&pChnData->cus3aData.aeRectMax, 0, sizeof(ISP_WindowRect_t));
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetHistoSource(ISP_ChnData_t *pChnData, CusHISTOSource_e *pData)
{
    if (pChnData->ctrlFlag & 1)
    {
        pChnData->cus3aData.histoSrc = *pData;
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetAwbSource(ISP_ChnData_t *pChnData, CusAWBSourceExposure_t *pData)
{
    u8 eAwbSrcSE;

    if (!(pChnData->ctrlFlag & 2))
    {
        return 0;
    }
    eAwbSrcSE = pData->eAwbSrcSE;
    if (pChnData->hdrData.ispHdrPipeNum < 2)
    {
        pChnData->cus3aData.awbSrc = eAwbSrcSE;
        pChnData->configExecutePipe = true;
    }
    else
    {
        pChnData->cus3aData.awbSrcHdr[0] = eAwbSrcSE;
        pChnData->cus3aData.awbSrcHdr[1] = pData->eAwbSrcLE;
        pChnData->cus3aData.awbSrc = pData->eAwbSrcLE;
    }
    CamOsMemset(&pChnData->cus3aData.awbRectMax, 0, sizeof(ISP_WindowRect_t));
    return 0;
}

int DRV_ISP_Cus3aSetAfSource(ISP_ChnData_t *pChnData, CusAFSource_e *pData)
{
    if (pChnData->ctrlFlag & 1)
    {
        pChnData->cus3aData.afSrc = *pData;
        pChnData->configExecutePipe = true;
    }
    return 0;
}

int DRV_ISP_Cus3aSetCaptureRaw(ISP_ChnData_t *pChnData, CusHdrRawImage_t *pData)
{
    int pipeCount;
    s32 timeout;
    int i;
    u16 nodeMask;

    if (!DRV_ISP_IsRealTimeMode(pChnData->inputMode))
    {
        return -1;
    }
    if (pChnData->hdrData.type == E_ISP_HDR_TYPE_OFF && pData->u16NodeMask > 1)
    {
        ISP_ERR(1507, "Not in hdr mode, capture failed!!!\n");
        return -1;
    }
    pipeCount = DRV_ISP_GetHdrInputPipeCount(&pChnData->hdrData);
    pipeCount = IQ_MIN(pipeCount, 2);
    nodeMask = pData->u16NodeMask;
    if ((nodeMask >> pipeCount) == 0)
    {
        for (i = 0; i < pipeCount; i++)
        {
            if ((nodeMask >> i) & 1 && pData->u64physical_address[i] == 0)
            {
                ISP_ERR(1524, "NodeMask with empty address!!!\n");
                return -1;
            }
        }
        pChnData->captureRawData.pipeSelectMask = nodeMask;
        CamOsMemcpy(pChnData->captureRawData.rawPhyAddr, pData, sizeof(pChnData->captureRawData.rawPhyAddr));
        pChnData->captureRawData.captureOn = true;
        pChnData->captureRawData.isApplied = false;
        ISP_INF(1537, "mask: %hu\n", pChnData->captureRawData.pipeSelectMask);
        for (timeout = 1800; timeout != 0; timeout--)
        {
            CamOsUsSleep(100);
            if (HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 6) == 551)
            {
                break;
            }
        }
        ISP_INF(1542, "dump1 0x%x timeout: %d\n", HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 6), timeout);
        do
        {
            CamOsUsSleep(100);
            if (HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 6) == 0)
            {
                break;
            }
            timeout--;
        } while (timeout > 0);
        ISP_INF(1548, "dump2 0x%x timeout: %d\n", HAL_ISP_GetDebugFenceId(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 6), timeout);
        pChnData->captureRawData.captureOn = false;
        pChnData->captureRawData.isApplied = false;
        pChnData->captureRawData.pipeSelectMask = 0;
        CamOsMemset(pChnData->captureRawData.rawPhyAddr, 0, sizeof(pChnData->captureRawData.rawPhyAddr));
        return timeout == 0 ? -1 : 0;
    }
    ISP_ERR(1515, "NodeMask OUT-OF-RANGE!!!\n");
    return -1;
}

int DRV_ISP_Cus3aSetApi(ISP_ChnData_t *pChnData, u32 ctrlId, u32 size, ISP_ApiData_u *pApiData)
{
    CusHdrRawImage_t captureRawParam;

    memset(&captureRawParam, 0, sizeof(captureRawParam));
    if (ctrlId == 102)
    {
        return 0;
    }
    switch (ctrlId)
    {
        case 0x2e06:
            if (size == 78)
            {
                return DRV_ISP_Cus3aSetAeParam(pChnData, &pApiData->aeResult);
            }
            ISP_ERR(1581, "input size:%d not match type size:%lld\n", size, (u64)78);
            break;
        default:
            ISP_ERR(1693, "unknow ctrl id:%d\n", ctrlId);
            break;
        case 0x2e0a:
            if (size == 24)
            {
                return DRV_ISP_Cus3aSetAwbParam(pChnData, &pApiData->awbResult);
            }
            ISP_ERR(1589, "input size:%d not match type size:%lld\n", size, (u64)24);
            break;
        case 0x2e0b:
            if (size == 4)
            {
                return DRV_ISP_Cus3aSetAeWinBlock(pChnData, &pApiData->aeBlkNumType);
            }
            ISP_ERR(1593, "input size:%d not match type size:%lld\n", size, (u64)4);
            break;
        case 0x2e0c:
            if (size == 12)
            {
                return DRV_ISP_Cus3aSetAwbSampling(pChnData, &pApiData->awbSample);
            }
            ISP_ERR(1601, "input size:%d not match type size:%lld\n", size, (u64)12);
            break;
        case 0x2e0e:
            if (size == 264)
            {
                return DRV_ISP_Cus3aSetAfWindow(pChnData, &pApiData->afWin);
            }
            ISP_ERR(1613, "input size:%d not match type size:%lld\n", size, (u64)264);
            break;
        case 0x2e0f:
            if (size == 84)
            {
                return DRV_ISP_Cus3aSetAfFilter(pChnData, &pApiData->afFilter);
            }
            ISP_ERR(1617, "input size:%d not match type size:%lld\n", size, (u64)84);
            break;
        case 0x2e10:
            if (size == 90)
            {
                return DRV_ISP_Cus3aSetAfFilterSq(pChnData, &pApiData->afFilterSq);
            }
            ISP_ERR(1621, "input size:%d not match type size:%lld\n", size, (u64)90);
            break;
        case 0x2e12:
            if (size == 10)
            {
                if (!(pChnData->ctrlFlag & 1))
                {
                    return 0;
                }
                pChnData->configExecutePipe = true;
                return 0;
            }
            ISP_ERR(1597, "input size:%d not match type size:%lld\n", size, (u64)10);
            break;
        case 0x2e14:
            if (size == 32)
            {
                captureRawParam.u16NodeMask = 1;
                captureRawParam.u64physical_address[0] = pApiData->captureLinear.u64physical_address;
                return DRV_ISP_Cus3aSetCaptureRaw(pChnData, &captureRawParam);
            }
            ISP_ERR(1680, "input size:%d not match type size:%lld\n", size, (u64)32);
            break;
        case 0x2e16:
            if (size == 32)
            {
                return DRV_ISP_Cus3aSetCaptureRaw(pChnData, &pApiData->captureRawParam);
            }
            ISP_ERR(1686, "input size:%d not match type size:%lld\n", size, (u64)32);
            break;
        case 0x2e18:
            if (size == 24)
            {
                return DRV_ISP_SensorI2CWrite(pChnData, &pApiData->snrI2cParam);
            }
            ISP_ERR(1571, "input size:%d not match type size:%lld\n", size, (u64)24);
            break;
        case 0x2e21:
        case 0x2e2d:
            return 0;
        case 0x2e22:
            if (size == 8)
            {
                return DRV_ISP_Cus3aSetAeWinBlockRange(pChnData, &pApiData->aeCropSize);
            }
            ISP_ERR(1605, "input size:%d not match type size:%lld\n", size, (u64)8);
            break;
        case 0x2e23:
            if (size == 8)
            {
                return DRV_ISP_Cus3aSetAwbWinBlockRange(pChnData, &pApiData->aeCropSize);
            }
            ISP_ERR(1609, "input size:%d not match type size:%lld\n", size, (u64)8);
            break;
        case 0x2e24:
            if (size == 3)
            {
                return DRV_ISP_Cus3aSetAfYParam(pChnData, &pApiData->afYParam);
            }
            ISP_ERR(1629, "input size:%d not match type size:%lld\n", size, (u64)3);
            break;
        case 0x2e25:
            if (size == 4)
            {
                return DRV_ISP_Cus3aSetAfSource(pChnData, &pApiData->afSrc);
            }
            ISP_ERR(1660, "input size:%d not match type size:%lld\n", size, (u64)4);
            break;
        case 0x2e26:
            if (size == 12)
            {
                return DRV_ISP_Cus3aSetAfPreFilter(pChnData, &pApiData->afPreFilter);
            }
            ISP_ERR(1633, "input size:%d not match type size:%lld\n", size, (u64)12);
            break;
        case 0x2e27:
            if (size == 112)
            {
                return DRV_ISP_Cus3aSetAfYMap(pChnData, &pApiData->afYMap);
            }
            ISP_ERR(1641, "input size:%d not match type size:%lld\n", size, (u64)112);
            break;
        case 0x2e28:
            if (size == 40)
            {
                return DRV_ISP_Cus3aSetAfLdg(pChnData, &pApiData->afLdg);
            }
            ISP_ERR(1645, "input size:%d not match type size:%lld\n", size, (u64)40);
            break;
        case 0x2e29:
            if (size == 2)
            {
                return DRV_ISP_Cus3aSetAfBnr(pChnData, &pApiData->afBnr);
            }
            ISP_ERR(1625, "input size:%d not match type size:%lld\n", size, (u64)2);
            break;
        case 0x2e2a:
            if (size == 4)
            {
                return DRV_ISP_Cus3aSetAfPeakMode(pChnData, &pApiData->afPeakMode);
            }
            ISP_ERR(1649, "input size:%d not match type size:%lld\n", size, (u64)4);
            break;
        case 0x2e32:
            if (size == 1)
            {
                return DRV_ISP_Cus3aSetAfGMode(pChnData, &pApiData->afGMode);
            }
            ISP_ERR(1653, "input size:%d not match type size:%lld\n", size, (u64)1);
            break;
        case 0x2e33:
            if (size == 3)
            {
                return DRV_ISP_Cus3aSetAfFirFilter(pChnData, &pApiData->afFirFilter);
            }
            ISP_ERR(1637, "input size:%d not match type size:%lld\n", size, (u64)3);
            break;
        case 0x2e35:
            if (size == 4)
            {
                return DRV_ISP_Cus3aSetAeSource(pChnData, &pApiData->aeSrc);
            }
            ISP_ERR(1664, "input size:%d not match type size:%lld\n", size, (u64)4);
            break;
        case 0x2e36:
            if (size == 12)
            {
                return DRV_ISP_Cus3aSetAwbSource(pChnData, &pApiData->awbSrc);
            }
            ISP_ERR(1672, "input size:%d not match type size:%lld\n", size, (u64)12);
            break;
        case 0x2e38:
            if (size == 4)
            {
                return DRV_ISP_Cus3aSetHistoSource(pChnData, &pApiData->aeHistoSrc);
            }
            ISP_ERR(1668, "input size:%d not match type size:%lld\n", size, (u64)4);
            break;
        case 0x2e3b:
            if (size == 4)
            {
                return DRV_ISP_Cus3aSetAwbEarlyDone(pChnData, &pApiData->awbEarlyDone);
            }
            ISP_ERR(1676, "input size:%d not match type size:%lld\n", size, (u64)4);
            break;
        case 0x2e3d:
            if (size == 832)
            {
                return DRV_ISP_UserSnrSetRegInfo(pChnData, &pApiData->userSnrRegsInfo);
            }
            ISP_ERR(1585, "input size:%d not match type size:%lld\n", size, (u64)832);
    }
    return -1;
}

int DRV_ISP_Cus3aGetAeHwSta(ISP_ChnData_t *pChnData, u32 staSelect, MI_ISP_AE_HW_STATISTICS_t *pSta)
{
    u32 staSize;
    void *pVirAddr;
    u16 blkNumY;
    u32 blkNumX;

    pVirAddr = pChnData->staData.staResultRef[0];
    if (pVirAddr == NULL)
    {
        ISP_ERR(1710, "empty hw sta\n");
        return -1;
    }
    blkNumX = pChnData->cus3aData.aeWin.blkNumX;
    blkNumY = pChnData->cus3aData.aeWin.blkNumY;
    pSta->nBlkX = blkNumX;
    pSta->nBlkY = pChnData->cus3aData.aeWin.blkNumY;
    staSize = blkNumX * blkNumY * 4;
    CamOsMemcpy(pSta->nAvg, pVirAddr, IQ_MIN(staSize, 0xb400));
    return 0;
}

int DRV_ISP_Cus3aGetHistoHwSta(ISP_ChnData_t *pChnData, u32 staSelect, MI_ISP_HISTO_HW_STATISTICS_t *pSta)
{
    void *pVirAddr;

    if (staSelect < 5)
    {
        if (staSelect < 3)
        {
            ISP_ERR(1748, "not support type:%d\n", staSelect);
            return -1;
        }
    }
    else if (staSelect != 6)
    {
        ISP_ERR(1748, "not support type:%d\n", staSelect);
        return -1;
    }
    pVirAddr = pChnData->staData.staResultRef[staSelect];
    if (pVirAddr != NULL)
    {
        CamOsMemcpy(pSta, pVirAddr, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
        return 0;
    }
    ISP_ERR(1755, "empty hw sta, type:%d\n", staSelect);
    return -1;
}

int DRV_ISP_Cus3aGetAwbHwSta(ISP_ChnData_t *pChnData, u32 staSelect, MI_ISP_AWB_HW_STATISTICS_t *pSta)
{
    u32 staSize;
    void *pVirAddr;
    u16 blkNumY;
    u32 blkNumX;

    if ((staSelect & 0xfffffffb) != 1)
    {
        ISP_ERR(1780, "not support type:%d\n", staSelect);
        return -1;
    }
    pVirAddr = pChnData->staData.staResultRef[staSelect];
    if (pVirAddr != NULL)
    {
        blkNumX = pChnData->cus3aData.awbWin.blkNumX;
        blkNumY = pChnData->cus3aData.awbWin.blkNumY;
        pSta->nBlkX = blkNumX;
        staSize = blkNumX * blkNumY * 3;
        pSta->nBlkY = pChnData->cus3aData.awbWin.blkNumY;
        CamOsMemcpy(pSta->nAvg, pVirAddr, IQ_MIN(staSize, 0x8700));
        return 0;
    }
    ISP_ERR(1787, "empty hw sta\n");
    return -1;
}

int DRV_ISP_Cus3aGetAfHwSta(ISP_ChnData_t *pChnData, CusAFStats_t *pSta)
{
    u32 blk;
    void *pVirAddr;
    u32 blkNums;
    int i;

    pVirAddr = pChnData->staData.staResultRef[2];
    if (pVirAddr == NULL)
    {
        ISP_ERR(1812, "empty hw sta\n");
        return -1;
    }
    if (pChnData->splitInfo.enable == 0)
    {
        blkNums = 1;
    }
    else
    {
        blkNums = pChnData->splitInfo.blkNums;
    }
    for (blk = 0; blk < blkNums; blk++)
    {
        for (i = 0; i < 16; i++)
        {
            CamOsMemcpy(&pSta[blk].stParaAPI[i], pVirAddr + i * 464, sizeof(AF_STATS_PARAM_t));
        }
    }
    return 0;
}

int DRV_ISP_Cus3aGetAeInitStatus(ISP_ChnData_t *pChnData, CusAeInitParam_t *pStatus)
{
    u32 aeShutter_min;
    u32 aeShutter_max;
    u32 snrId;
    u32 fps;
    u8 sensorPlaneMode;
    bool isRgbirType;
    u32 chn;
    MI_U32 isp_gain_max;
    SensorPlaneInfo_t sensorPlaneInfo[3];
    int i;
    SensorPlaneInfo_t *pSensorPlaneInfo;

    fps = 30000;
    memset(sensorPlaneInfo, 0, sizeof(sensorPlaneInfo));
    if (!(pChnData->ctrlFlag & 1))
    {
        return 0;
    }
    CamOsMemset(pStatus, 0, sizeof(CusAeInitParam_t));
    pStatus->Size = 132;
    snrId = pChnData->snrData.bindId;
    chn = DRV_ISP_VifSnrPad2VifChn(snrId);
    if (DRV_ISP_IsSensorBindValid(snrId))
    {
        sensorPlaneMode = 0;
        if (DRV_ISP_SensorGetPlaneMode(snrId, &sensorPlaneMode) != 0)
        {
            sensorPlaneMode = 0;
        }
        ISP_INF(1861, "snrId:%u, vifChnId:%u, plane mode:%d\n", snrId, chn, sensorPlaneMode);
        if (sensorPlaneMode == 0)
        {
            if (DRV_ISP_SensorGetPlaneInfoByChn(chn, sensorPlaneInfo) != 0)
            {
                ISP_ERR(1886, "get plane info fail in vifchn%u\n", chn);
                return -1;
            }
            CamOsMemcpy(sensorPlaneInfo + 1, sensorPlaneInfo, sizeof(SensorPlaneInfo_t));
            CamOsMemcpy(sensorPlaneInfo + 2, sensorPlaneInfo, sizeof(SensorPlaneInfo_t));
        }
        else
        {
            for (i = 0; i < 3; i++)
            {
                if (DRV_ISP_SensorGetPlaneInfoByChn(chn + i, &sensorPlaneInfo[i]) != 0)
                {
                    if (i == 0)
                    {
                        ISP_ERR(1871, "get plane info fail in chn%d\n", i);
                        return -1;
                    }
                    CamOsMemcpy(&sensorPlaneInfo[i], sensorPlaneInfo, sizeof(SensorPlaneInfo_t));
                }
            }
        }
        DRV_ISP_SensorGetShutter(snrId, &pStatus->shutter);
        DRV_ISP_SensorGetGain(snrId, &pStatus->sensor_gain);
        for (i = 0; i < 3; i++)
        {
            pSensorPlaneInfo = &sensorPlaneInfo[i];
            aeShutter_min = pSensorPlaneInfo->u32AEShutter_min;
            pStatus->shutter_step[i] = pSensorPlaneInfo->u32AEShutter_step;
            aeShutter_max = pSensorPlaneInfo->u32AEShutter_max;
            pStatus->shutter_min[i] = aeShutter_min / 1000;
            pStatus->shutter_max[i] = aeShutter_max / 1000;
            pStatus->sensor_gain_min[i] = pSensorPlaneInfo->u32AEGain_min;
            pStatus->sensor_gain_max[i] = pSensorPlaneInfo->u32AEGain_max;
        }
        pChnData->snrData.aeGainCtrlNum = sensorPlaneInfo[0].nAEGainCtrlNum;
        pChnData->snrData.aeShutterCtrlNum = sensorPlaneInfo[0].nAEShutterCtrlNum;
        pChnData->snrData.aeGainDelay = sensorPlaneInfo[0].nAEGainDelay;
        pChnData->snrData.aeShutterDelay = sensorPlaneInfo[0].nAEShutterDelay;
        pChnData->cus3aData.aeOutput.snrShutter[0] = pStatus->shutter;
        pChnData->cus3aData.aeOutput.snrGain[0] = pStatus->sensor_gain;
        DRV_ISP_SensorGetFps(snrId, &fps);
        ISP_INF(1920, "Init Shutter:%d, Gain:%d\n", pStatus->shutter, pStatus->sensor_gain);
    }
    else
    {
        ISP_WRN(1926, "snr not exist, use default\n");
        for (i = 0; i < 3; i++)
        {
            pStatus->shutter_step[i] = 0x39de;
            pStatus->shutter_min[i] = 0x73bc;
            pStatus->shutter_max[i] = 0x13de4355;
            pStatus->sensor_gain_min[i] = 0x400;
            pStatus->sensor_gain_max[i] = 0x2c400;
        }
    }
    pStatus->isp_gain = 0x400;
    isRgbirType = DRV_ISP_IsRgbirType(pChnData->inData.format);
    isp_gain_max = 0x3ffff;
    if (isRgbirType)
    {
        isp_gain_max = 0x3fff;
    }
    pStatus->isp_gain_max = isp_gain_max;
    pStatus->FNx10 = 16;
    pStatus->fps = fps;
    pStatus->AvgBlkX = 128;
    pStatus->AvgBlkY = 90;
    return 0;
}

int DRV_ISP_Cus3aGetHistDelayIndex(ISP_ChnData_t *pChnData, int *index)
{
    iq_handle_t *handle;
    char *pHistDelay;
    int i;

    if (pChnData == NULL)
    {
        return -1;
    }
    handle = pChnData->iqData.tIq[pChnData->iqData.iqActIdx].hIq;
    if (handle == NULL)
    {
        return -1;
    }
    pHistDelay = handle->IQAPI20.NR3D.stAuto.stParaAPI[handle->iq_info3a.iq_ind_now].u8M2SHistDelayByDiff;
    for (i = 0; i < 16; i++)
    {
        if (pHistDelay[i] != 0)
        {
            *index = i;
            return 0;
        }
    }
    return -1;
}

int DRV_ISP_Cus3aGetAeStatus(ISP_ChnData_t *pChnData, CusAEInfo_t *pStatus)
{
    bool isRealTimeMode;
    u32 fnx10;
    MI_U32 sensorDelayValidStatsFrame;
    int i;

    if (!(pChnData->ctrlFlag & 1))
    {
        return 0;
    }
    pStatus->hist1 = NULL;
    pStatus->hist2 = NULL;
    pStatus->avgs = NULL;
    pStatus->AvgBlkX = pChnData->cus3aData.aeWin.blkNumX;
    pStatus->AvgBlkY = pChnData->cus3aData.aeWin.blkNumY;
    for (i = 0; i < 3; i++)
    {
        pStatus->Shutter[i] = pChnData->cus3aData.aeOutput.snrShutter[i];
        pStatus->SensorGain[i] = pChnData->cus3aData.aeOutput.snrGain[i];
        pStatus->IspGain[i] = pChnData->cus3aData.aeOutput.ispGain[i];
    }
    pStatus->PreAvgY = pChnData->cus3aData.aeOutput.avgYx10[0];
    fnx10 = pChnData->cus3aData.aeOutput.fnx10;
    if (fnx10 == 0)
    {
        fnx10 = 16;
    }
    pStatus->FNx10 = fnx10;
    pStatus->PreWeightY = pChnData->cus3aData.aeOutput.curYx10[0];
    DRV_ISP_SensorGetHdrCtrlTable(pChnData->snrData.bindId, &pStatus->HDRCtlMode);
    if (pStatus->HDRCtlMode == 0)
    {
        ISP_ERR(2012, "Sensor driver don't implement new HDR control table\n");
    }
    pStatus->hdrCfgType = pChnData->hdrData.type;
    if (DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId))
    {
        DRV_ISP_SensorGetFps(pChnData->snrData.bindId, &pStatus->CurFPS);
        pStatus->u32SensorDelayValidStatsFrame = IQ_MAX(pChnData->snrData.aeShutterDelay, pChnData->snrData.aeGainDelay) + 1;
        isRealTimeMode = DRV_ISP_IsRealTimeMode(pChnData->inputMode);
        if (!isRealTimeMode || DRV_ISP_AiBnrRingMode(pChnData))
        {
            pStatus->u32SensorDelayValidStatsFrame++;
        }
        if ((pChnData->rotData.type & ~E_ISP_ROT_TYPE_MIRROR) == E_ISP_ROT_TYPE_OFF)
        {
            return 0;
        }
        sensorDelayValidStatsFrame = pStatus->u32SensorDelayValidStatsFrame + 1;
    }
    else
    {
        sensorDelayValidStatsFrame = 1;
    }
    pStatus->u32SensorDelayValidStatsFrame = sensorDelayValidStatsFrame;
    return 0;
}

int DRV_ISP_Cus3aGetAwbStatus(ISP_ChnData_t *pChnData, CusAWBInfo_t *pStatus)
{
    if (!(pChnData->ctrlFlag & 2))
    {
        return 0;
    }
    pStatus->AvgBlkX = pChnData->cus3aData.awbWin.blkNumX;
    pStatus->AvgBlkY = pChnData->cus3aData.awbWin.blkNumY;
    pStatus->CurRGain = pChnData->cus3aData.awbOutput.gain.r;
    pStatus->CurGGain = pChnData->cus3aData.awbOutput.gain.gr;
    pStatus->CurBGain = pChnData->cus3aData.awbOutput.gain.b;
    pStatus->i4BVx16384 = pChnData->cus3aData.aeOutput.i4BVx16384;
    pStatus->WeightY = pChnData->cus3aData.aeOutput.curYx10[0];
    pStatus->HDRMode = pChnData->hdrData.ispHdrPipeNum > 1;
    return 0;
}

int DRV_ISP_Cus3aGetAfWindow(ISP_ChnData_t *pChnData, CusAFWin_t *pAfWin)
{
    int i;

    pAfWin->mode = pChnData->cus3aData.afWin.roiMode;
    pAfWin->u32_vertical_block_number = pChnData->cus3aData.afWin.verticalBlockNum;
    for (i = 0; i < 16; i++)
    {
        pAfWin->stParaAPI[i].u32StartX = pChnData->cus3aData.afWin.subWin[i].startX;
        pAfWin->stParaAPI[i].u32StartY = pChnData->cus3aData.afWin.subWin[i].startY;
        pAfWin->stParaAPI[i].u32EndX = pChnData->cus3aData.afWin.subWin[i].endX;
        pAfWin->stParaAPI[i].u32EndY = pChnData->cus3aData.afWin.subWin[i].endY;
    }
    return 0;
}

static void _DRV_ISP_Cus3aCalAfWinPixelCnt(ISP_ChnData_t *pChnData, CusAFWinPxCnt_t *pData, CusAFWinPxCntOneRow_t *pOneRow, u8 src1SubSample, u8 src2SubSample)
{
    u32 i;

    for (i = 0; i < 16; i++)
    {
        u32 afStartX = pChnData->cus3aData.afWin.subWin[i].startX * pChnData->cus3aData.afRect.w >> 10;
        u32 afEndX = pChnData->cus3aData.afWin.subWin[i].endX * pChnData->cus3aData.afRect.w >> 10;
        u32 afStartY = pChnData->cus3aData.afWin.subWin[i].startY * pChnData->cus3aData.afRect.h >> 10;
        u32 afEndY = pChnData->cus3aData.afWin.subWin[i].endY * pChnData->cus3aData.afRect.h >> 10;
        u32 height;

        if (pChnData->cus3aData.afSrc != 0 && pChnData->cus3aData.afGMode.u8GModeEn == 1)
        {
            afEndX -= 1;
        }
        else if (pChnData->cus3aData.afSrc != 0 && pChnData->cus3aData.afGMode.u8GModeEn == 0)
        {
            afStartX = (afStartX >> 2) << 1;
            afEndX = ((afEndX >> 2) << 1) - 1;
        }
        else
        {
            afStartX = ((afStartX + 3) >> 2) << 1;
            afEndX = (((afEndX + 3) >> 2) << 1) - 3;
            afStartY = ((afStartY + 3) >> 2) << 1;
            afEndY = ((afEndY + 3) >> 2) << 1;
        }
        afEndY -= 2;
        afEndX = afEndX < 1 ? 1 : afEndX;
        afEndY = afEndY < 1 ? 1 : afEndY;
        height = afEndY + 1 - afStartY;
        pOneRow->u32Src1Cnt[i] = height * (afEndX / src1SubSample + 1 - (src1SubSample - 1 + afStartX) / src1SubSample);
        pOneRow->u32Src2Cnt[i] = height * (afEndX / src2SubSample + 1 - (src2SubSample - 1 + afStartX) / src2SubSample);
    }
}

int DRV_ISP_Cus3aGetAfWinPixelCnt(ISP_ChnData_t *pChnData, CusAFWinPxCnt_t *pData)
{
    u8 src1SubSample;
    u8 src2SubSample;
    u8 winId;

    src1SubSample = pChnData->cus3aData.afPeakMode.u8IIR1En ? pChnData->cus3aData.afPeakMode.u8SubSample + 1 : 1;
    src2SubSample = pChnData->cus3aData.afPeakMode.u8IIR2En ? pChnData->cus3aData.afPeakMode.u8SubSample + 1 : 1;
    if (pChnData->cus3aData.afWin.roiMode == 0)
    {
        _DRV_ISP_Cus3aCalAfWinPixelCnt(pChnData, pData, &pData->win_px_cnt[0], src1SubSample, src2SubSample);
    }
    else if (pChnData->cus3aData.afWin.roiMode == 1)
    {
        for (winId = 0; winId < pChnData->cus3aData.afWin.verticalBlockNum; winId++)
        {
            _DRV_ISP_Cus3aCalAfWinPixelCnt(pChnData, pData, &pData->win_px_cnt[winId], src1SubSample, src2SubSample);
        }
    }
    return 0;
}

int DRV_ISP_Cus3aGetAfStatus(ISP_ChnData_t *pChnData, CusAFInfo_t *pStatus)
{
    pStatus->CurPos = 0;
    pStatus->MaxPos = 0;
    pStatus->MinPos = 0;
    return 0;
}

int DRV_ISP_Cus3aGetAwbSource(ISP_ChnData_t *pChnData, CusAWBSourceExposure_t *pData)
{
    u8 awbSrcHdr;

    if (!(pChnData->ctrlFlag & 2))
    {
        return 0;
    }
    if (pChnData->hdrData.ispHdrPipeNum < 2)
    {
        pData->eAwbSrcSE = pChnData->cus3aData.awbSrc;
        pData->eAwbSrcLE = pChnData->cus3aData.awbSrc;
        return 0;
    }
    pData->eAwbSrcSE = pChnData->cus3aData.awbSrcHdr[0];
    awbSrcHdr = pChnData->cus3aData.awbSrcHdr[1];
    pData->eAwbSrcLE = awbSrcHdr;
    pChnData->cus3aData.awbSrc = awbSrcHdr;
    return 0;
}

int DRV_ISP_Cus3aGetApi(ISP_ChnData_t *pChnData, u32 ctrlId, u32 size, ISP_ApiData_u *pApiData)
{
    u32 blkNums;
    u32 rectH;

    if (pChnData->splitInfo.enable == 0)
    {
        blkNums = 1;
    }
    else
    {
        blkNums = pChnData->splitInfo.blkNums;
    }
    switch (ctrlId)
    {
        case 0x2e01:
            if (size == 0xb408)
            {
                return DRV_ISP_Cus3aGetAeHwSta(pChnData, E_ISP_STA_TYPE_AE, &pApiData->aeSta);
            }
            ISP_ERR(2246, "input size:%d not match type size:%lld\n", size, (u64)0xb408);
            return -1;
        case 0x2e02:
            if (size == 256)
            {
                return DRV_ISP_Cus3aGetHistoHwSta(pChnData, E_ISP_STA_TYPE_HISTO0, &pApiData->histoSta);
            }
            ISP_ERR(2258, "input size:%d not match type size:%lld\n", size, (u64)256);
            return -1;
        case 0x2e03:
            if (size == 256)
            {
                return DRV_ISP_Cus3aGetHistoHwSta(pChnData, E_ISP_STA_TYPE_HISTO1, &pApiData->histoSta);
            }
            ISP_ERR(2262, "input size:%d not match type size:%lld\n", size, (u64)256);
            return -1;
        case 0x2e04:
            if (size == 132)
            {
                return DRV_ISP_Cus3aGetAeInitStatus(pChnData, (CusAeInitParam_t *)&pApiData->cus3aEnable);
            }
            ISP_ERR(2278, "input size:%d not match type size:%lld\n", size, (u64)132);
            return -1;
        case 0x2e05:
            if (size == 120)
            {
                return DRV_ISP_Cus3aGetAeStatus(pChnData, &pApiData->aeStatus);
            }
            ISP_ERR(2282, "input size:%d not match type size:%lld\n", size, (u64)120);
            return -1;
        default:
            ISP_ERR(2398, "unknow ctrl id:%d\n", ctrlId);
            return -1;
        case 0x2e07:
            if (size == 0x8708)
            {
                return DRV_ISP_Cus3aGetAwbHwSta(pChnData, E_ISP_STA_TYPE_AWB, &pApiData->awbSta);
            }
            ISP_ERR(2250, "input size:%d not match type size:%lld\n", size, (u64)0x8708);
            return -1;
        case 0x2e09:
            if (size == 59)
            {
                return DRV_ISP_Cus3aGetAwbStatus(pChnData, &pApiData->awbStatus);
            }
            ISP_ERR(2290, "input size:%d not match type size:%lld\n", size, (u64)59);
            return -1;
        case 0x2e0d:
            size /= blkNums;
            if (size == 0x1d00)
            {
                return DRV_ISP_Cus3aGetAfHwSta(pChnData, &pApiData->afSta);
            }
            ISP_ERR(2294, "input size:%d not match type size:%lld\n", size, (u64)0x1d00);
            return -1;
        case 0x2e0e:
            if (size == 264)
            {
                return DRV_ISP_Cus3aGetAfWindow(pChnData, &pApiData->afWin);
            }
            ISP_ERR(2298, "input size:%d not match type size:%lld\n", size, (u64)264);
            return -1;
        case 0x2e0f:
            if (size == 84)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afFilter, size);
                return 0;
            }
            ISP_ERR(2306, "input size:%d not match type size:%lld\n", size, (u64)84);
            return -1;
        case 0x2e10:
            if (size == 90)
            {
                size = 84;
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afFilterSq, size);
                return 0;
            }
            ISP_ERR(2310, "input size:%d not match type size:%lld\n", size, (u64)90);
            return -1;
        case 0x2e13:
            if (!(pApiData->aeResult.Shutter[0] & 0xfffffffd))
            {
                pApiData->aeResult.Size = pChnData->inData.rect.w;
                rectH = pChnData->inData.rect.h;
            }
            else
            {
                pApiData->aeResult.Size = pChnData->hdrData.width;
                rectH = pChnData->hdrData.height;
            }
            pApiData->aeResult.Change = rectH;
            pApiData->aeResult.Shutter[1] = pChnData->inData.precision;
            ISP_INF(2389, "w:%u h:%u prec: %d\n", pApiData->aeResult.Size, pApiData->aeResult.Change, pApiData->aeResult.Shutter[1]);
        case 0x2e15:
        case 0x2e17:
        case 0x2e1e:
        case 0x2e2e:
        case 0x2e37:
            return 0;
        case 0x2e18:
            if (size == 24)
            {
                return DRV_ISP_SensorI2CRead(pChnData, &pApiData->snrI2cParam);
            }
            ISP_ERR(2242, "input size:%d not match type size:%lld\n", size, (u64)24);
            return -1;
        case 0x2e19:
            if (size == 0x8708)
            {
                return DRV_ISP_Cus3aGetAwbHwSta(pChnData, E_ISP_STA_TYPE_AWB_SHORT, &pApiData->awbSta);
            }
            ISP_ERR(2254, "input size:%d not match type size:%lld\n", size, (u64)0x8708);
            return -1;
        case 0x2e20:
            if (size == 44)
            {
                pApiData->afYMap.u8YMapX[10] = 0;
                pApiData->afYMap.u8YMapX[11] = 0;
                pApiData->afFilterSq.u8AFTbl1X[0] = 0;
                pApiData->afFilterSq.u8AFTbl1X[1] = 0;
                pApiData->afPreFilter.u8IIR2Hor = 0;
                pApiData->afPreFilter.u8IIR2Vert = 0;
                pApiData->afPreFilter.u8IIR2Cent = 0;
                pApiData->afPreFilter.u8IIR2Div = 0;
                pApiData->afFilterSq.bIIRSquareAccEn = 0;
                pApiData->afFilterSq.bSobelSquareAccEn = 0;
                pApiData->afPreFilter.u8IIR2En = 0;
                pApiData->afPreFilter.u8IIR2Cor = 0;
                return 0;
            }
            ISP_ERR(2346, "input size:%d not match type size:%lld\n", size, (u64)44);
            return -1;
        case 0x2e24:
            if (size == 3)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afYParam, size);
                return 0;
            }
            ISP_ERR(2318, "input size:%d not match type size:%lld\n", size, (u64)3);
            return -1;
        case 0x2e25:
            if (size == 4)
            {
                pApiData->aeResult.Size = pChnData->cus3aData.afSrc;
                return 0;
            }
            ISP_ERR(2350, "input size:%d not match type size:%lld\n", size, (u64)4);
            return -1;
        case 0x2e26:
            if (size == 12)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afPreFilter, size);
                return 0;
            }
            ISP_ERR(2322, "input size:%d not match type size:%lld\n", size, (u64)12);
            return -1;
        case 0x2e27:
            if (size == 112)
            {
                CamOsMemcpy(pApiData, &pChnData->cus3aData.afYMap, size);
                return 0;
            }
            ISP_ERR(2330, "input size:%d not match type size:%lld\n", size, (u64)112);
            return -1;
        case 0x2e28:
            if (size == 40)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afLdg, size);
                return 0;
            }
            ISP_ERR(2334, "input size:%d not match type size:%lld\n", size, (u64)40);
            return -1;
        case 0x2e29:
            if (size == 2)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afBnr, size);
                return 0;
            }
            ISP_ERR(2314, "input size:%d not match type size:%lld\n", size, (u64)2);
            return -1;
        case 0x2e2a:
            if (size == 4)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afPeakMode, size);
                return 0;
            }
            ISP_ERR(2338, "input size:%d not match type size:%lld\n", size, (u64)4);
            return -1;
        case 0x2e2b:
            if (size == 256)
            {
                return DRV_ISP_Cus3aGetHistoHwSta(pChnData, E_ISP_STA_TYPE_HISTO0_SHORT, &pApiData->histoSta);
            }
            ISP_ERR(2266, "input size:%d not match type size:%lld\n", size, (u64)256);
            return -1;
        case 0x2e2c:
            if (size == 256)
            {
                return 0;
            }
            ISP_ERR(2270, "input size:%d not match type size:%lld\n", size, (u64)256);
            return -1;
        case 0x2e31:
            if (size == 0x800)
            {
                return DRV_ISP_Cus3aGetAfWinPixelCnt(pChnData, &pApiData->afWinPixelCnt);
            }
            ISP_ERR(2302, "input size:%d not match type size:%lld\n", size, (u64)0x800);
            return -1;
        case 0x2e32:
            if (size == 1)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afGMode, size);
                return 0;
            }
            ISP_ERR(2342, "input size:%d not match type size:%lld\n", size, (u64)1);
            return -1;
        case 0x2e33:
            if (size == 3)
            {
                CamOsMemcpy(pApiData, (CusAFYMap_t *)&pChnData->cus3aData.afFirFilter, size);
                return 0;
            }
            ISP_ERR(2326, "input size:%d not match type size:%lld\n", size, (u64)3);
            return -1;
        case 0x2e34:
            pApiData->aeHistWin.u2Stawin_y_offset = pChnData->iqData.width;
            pApiData->aeHistWin.u2Stawin_y_size = pChnData->iqData.height;
            return 0;
        case 0x2e35:
            if (size == 4)
            {
                pApiData->aeResult.Size = pChnData->cus3aData.aeSrc;
                return 0;
            }
            ISP_ERR(2354, "input size:%d not match type size:%lld\n", size, (u64)4);
            return -1;
        case 0x2e36:
            if (size == 12)
            {
                return DRV_ISP_Cus3aGetAwbSource(pChnData, &pApiData->awbSrc);
            }
            ISP_ERR(2362, "input size:%d not match type size:%lld\n", size, (u64)12);
            return -1;
        case 0x2e38:
            if (size == 4)
            {
                pApiData->aeResult.Size = pChnData->cus3aData.histoSrc;
                return 0;
            }
            ISP_ERR(2358, "input size:%d not match type size:%lld\n", size, (u64)4);
            return -1;
        case 0x2e3e:
            if (size == 832)
            {
                return DRV_ISP_UserSnrGetRegInfo(pChnData, (CusUserSnrRegInfo_t *)pApiData);
            }
            ISP_ERR(2286, "input size:%d not match type size:%lld\n", size, (u64)832);
            return -1;
        case 0x2e42:
            if (size == 4)
            {
                pApiData->aeResult.Size = pChnData->cus3aData.doAeCount;
                return 0;
            }
            ISP_ERR(2366, "input size:%d not match type size:%lld\n", size, (u64)4);
            return -1;
    }
}

int DRV_ISP_Cus3aDoAeConversion(ISP_ChnData_t *pChnData, ISP_HdrConfig_t hdrConfig)
{
    u32 snrId;
    u32 vifChnId = pChnData->snrData.vifChnId;
    u8 planeMode = 0;
    int i;
    ISP_Cus3aAeOutput_t aeConversionInput = {0};
    ISP_Cus3aAeOutput_t aeConversionOutput = {0};
    ISP_Cus3aShutterGainMinMax_t shutterGainMinMax = {{0}};
    SensorPlaneInfo_t sensorPlaneInfo[3];

    if (!(pChnData->ctrlFlag & 1))
    {
        return 0;
    }
    snrId = pChnData->snrData.bindId;
    if (!DRV_ISP_IsSensorBindValid(snrId))
    {
        return 0;
    }
    if (DRV_ISP_SensorGetPlaneMode(snrId, &planeMode) != 0)
    {
        planeMode = 0;
    }
    CamOsMemcpy(&aeConversionInput, &pChnData->cus3aData.aeOutput, sizeof(aeConversionInput));
    for (i = 0; i < 3; i++)
    {
        if (DRV_ISP_SensorGetPlaneInfoByChn(vifChnId + i, &sensorPlaneInfo[i]) != 0)
        {
            if (i == 0)
            {
                ISP_ERR(2497, "get plane info fail in chn%d\n", i);
                return -1;
            }
            CamOsMemcpy(&sensorPlaneInfo[i], &sensorPlaneInfo[0], sizeof(sensorPlaneInfo[0]));
        }
        shutterGainMinMax.shutterMin[i] = sensorPlaneInfo[i].u32AEShutter_min;
        shutterGainMinMax.shutterMax[i] = sensorPlaneInfo[i].u32AEShutter_max;
        shutterGainMinMax.gainMin[i] = sensorPlaneInfo[i].u32AEGain_min;
        shutterGainMinMax.gainMax[i] = sensorPlaneInfo[i].u32AEGain_max;
        if (planeMode == 0 || hdrConfig.type == E_ISP_HDR_TYPE_OFF)
        {
            break;
        }
    }
    if (pChnData->cus3aData.aeOutput.hdrRatio[0] == 0)
    {
        aeConversionInput.hdrRatio[0] = 0x4000;
    }
    if (hdrConfig.type == E_ISP_HDR_TYPE_OFF)
    {
        u32 idx = pChnData->hdrData.type != E_ISP_HDR_TYPE_OFF ? pChnData->hdrData.fusion : 0;

        aeConversionOutput.snrShutter[0] = aeConversionInput.snrShutter[idx];
        aeConversionOutput.snrGain[0] = aeConversionInput.snrGain[idx];
    }
    else
    {
        u32 shutter = (clamp(aeConversionInput.snrShutter[0], shutterGainMinMax.shutterMin[0], shutterGainMinMax.shutterMax[0]) << 10) / aeConversionInput.hdrRatio[0];

        aeConversionOutput.snrShutter[0] = clamp(aeConversionInput.snrShutter[0], shutterGainMinMax.shutterMin[0], shutterGainMinMax.shutterMax[0]);
        aeConversionOutput.snrShutter[1] = clamp(shutter, shutterGainMinMax.shutterMin[1], shutterGainMinMax.shutterMax[1]);
        aeConversionOutput.snrShutter[2] = clamp(shutter, shutterGainMinMax.shutterMin[2], shutterGainMinMax.shutterMax[2]);
        if (aeConversionInput.snrShutter[0] > shutterGainMinMax.shutterMax[0])
        {
            aeConversionInput.snrGain[0] = aeConversionInput.snrShutter[0] * aeConversionInput.snrGain[0] / shutterGainMinMax.shutterMax[0];
        }
        else if (aeConversionInput.snrShutter[0] < shutterGainMinMax.shutterMin[0])
        {
            aeConversionInput.snrGain[0] = aeConversionInput.snrShutter[0] * aeConversionInput.snrGain[0] / shutterGainMinMax.shutterMin[0];
        }
        aeConversionOutput.snrGain[0] = clamp(aeConversionInput.snrGain[0], shutterGainMinMax.gainMin[0], shutterGainMinMax.gainMax[0]);
        aeConversionOutput.snrGain[1] = aeConversionOutput.snrGain[0];
        aeConversionOutput.snrGain[2] = aeConversionOutput.snrGain[0];
    }
    for (i = 0; i < 3; i++)
    {
        DRV_ISP_SensorSetShutter(vifChnId + i, aeConversionOutput.snrShutter[i]);
        DRV_ISP_SensorSetGain(vifChnId + i, aeConversionOutput.snrGain[i]);
        if (planeMode == 0 || hdrConfig.type == E_ISP_HDR_TYPE_OFF)
        {
            break;
        }
    }
    return 0;
}

bool DRV_ISP_Cus3aGetAeStable(u32 dev, u32 chn)
{
    ISP_ChnData_t *pChnData;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(2545, "dev=%d or chn=%d out of range\n", dev, chn);
        return true;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(2550, "dev not create\n");
    }
    else
    {
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(2558, "chn%d not create\n", chn);
        }
        else if (pChnData->ctrlFlag & 1 && DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId))
        {
            return pChnData->cus3aData.aeOutput.change == 0;
        }
    }
    return false;
}

int DRV_ISP_Multiple3AStaProcess(u32 aeProcessType, u32 awbProcessType, ISP_Sync3AStaInfo_t *src, ISP_Sync3AStaInfo_t dest, u32 num)
{
    u32 blk;
    u32 i;
    u32 sum;
    u16 histo;
    u16 histoShort;

    if (aeProcessType == 0)
    {
        for (blk = 0; blk < 0xb400; blk++)
        {
            sum = 0;
            for (i = 0; i < num; i++)
            {
                sum += src[i].pAe[blk];
            }
            dest.pAe[blk] = sum / num;
        }
        for (blk = 0; blk < 128; blk++)
        {
            histo = 0;
            histoShort = 0;
            for (i = 0; i < num; i++)
            {
                histo += src[i].pHisto0[blk];
                histoShort += src[i].pHisto0Short[blk];
            }
            dest.pHisto0[blk] = histo;
            dest.pHisto0Short[blk] = histoShort;
        }
    }
    if (awbProcessType == 0)
    {
        for (i = 0; i < 90; i++)
        {
            u32 line = i * 384;

            CamOsMemcpy(dest.pAwb + line, src[i % num].pAwb + line, 384);
            CamOsMemcpy(dest.pAwbShort + line, src[i % num].pAwbShort + line, 384);
        }
    }
    return 0;
}

int DRV_ISP_Sync3aGetFreeGroup(u32 type, u32 *pGroupId)
{
    return 0;
}

int DRV_ISP_Sync3aGroupInit(void)
{
    return 0;
}

int DRV_ISP_Sync3aGroupDeinit(void)
{
    return 0;
}

bool DRV_ISP_Sync3aIsGroupMode(ISP_ChnData_t *pChnData, u32 *pGroupId)
{
    return false;
}

int DRV_ISP_Sync3aGetMasterChId(u32 group, u32 *chId)
{
    return 0;
}

int DRV_ISP_Sync3aGroupAddMem(u32 group, ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_Sync3aGroupDelMem(u32 group, ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_Sync3aSetApi(ISP_ChnData_t *pChnData, u32 ctrlId, u32 size, void *pApiData)
{
    return 0;
}

int DRV_ISP_Sync3aGetAeChnMapStatus(ISP_ChnData_t *pChnData, CusAEInfo_t *pStatus)
{
    return 0;
}

int DRV_ISP_Sync3aGetAwbChnMapStatus(ISP_ChnData_t *pChnData, CusAWBInfo_t *pStatus)
{
    return 0;
}

int DRV_ISP_Sync3aGetAfChnMapStatus(ISP_ChnData_t *pChnData, CusAFInfo_t *pStatus)
{
    return 0;
}

int DRV_ISP_Sync3aTriggerFrameEvent(ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_Sync3aProcessFrameDoneSta(ISP_ChnData_t *pChnData)
{
    return 0;
}
