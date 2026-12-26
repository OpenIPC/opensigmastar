#include "isp_macros.h"

int DRV_ISP_DmaFetchConfig(u32 dev, ISP_DmaFetchNode_e node, u32 id, ISP_UdmaAttr_t *pAttr)
{
    u32 grp;
    u32 chn;
    HAL_ISP_HANDLE halHnd;

    grp = 0;
    chn = 0;
    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(28, "null pointer err\n");
        return -1;
    }
    halHnd = gp_ispModule->ispHwDev[dev]->halHnd;
    if (halHnd != NULL)
    {
        if (HAL_ISP_RdmaGetGroupChn(id, &grp, &chn))
        {
            DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_RDMA, id, false);
            HAL_ISP_SetRawFetchMode(gp_ispModule->ispHwDev[dev]->halHnd, id, 1);
            if (pAttr->resetAttr.reset)
            {
                HAL_ISP_RdmaReset(halHnd, grp, chn, &pAttr->resetAttr);
            }
            HAL_ISP_RdmaBypassDeCompress(halHnd, grp, chn, true);
            HAL_ISP_RdmaAdvanceConfig(halHnd, grp, chn, &pAttr->advanceAttr);
            HAL_ISP_RdmaFbcdConfig(halHnd, grp, chn, &pAttr->compressAttr.fbcd);
            HAL_ISP_RdmaBasicConfig(halHnd, grp, chn, &pAttr->basicAttr);
            HAL_ISP_RdmaRingModeConfig(halHnd, grp, chn, &pAttr->ringAttr);
            HAL_ISP_RdmaEnable(halHnd, grp, chn, true);
            if (pAttr->basicAttr.trigger_md == E_ISP_DMA_TRIGGER_MODE_SW)
            {
                HAL_ISP_RdmaSwTrigger(halHnd, grp, chn);
            }
            DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_RDMA, id, true);
            return 0;
        }
        ISP_ERR(33, "can\'t get invalid group and chn for id:%d\n", id);
        return -1;
    }
    ISP_ERR(29, "null pointer err\n");
    return -1;
}

int DRV_ISP_DmaFetchDisable(u32 dev, ISP_DmaFetchNode_e node, u32 id)
{
    u32 grp;
    u32 chn;
    ISP_UdmaAttr_t attr;

    grp = 0;
    chn = 0;
    memset(&attr, 0, sizeof(attr));
    if (!HAL_ISP_RdmaGetGroupChn(id, &grp, &chn))
    {
        ISP_ERR(69, "can\'t get invalid group and chn for id:%d\n", id);
        return -1;
    }
    attr.compressAttr.fbcd.enable = false;
    attr.ringAttr.enable = false;
    HAL_ISP_SetRawFetchMode(gp_ispModule->ispHwDev[dev]->halHnd, id, 0);
    HAL_ISP_RdmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, grp, chn, false);
    HAL_ISP_RdmaFbcdConfig(gp_ispModule->ispHwDev[dev]->halHnd, grp, chn, &attr.compressAttr.fbcd);
    HAL_ISP_RdmaRingModeConfig(gp_ispModule->ispHwDev[dev]->halHnd, grp, chn, &attr.ringAttr);
    return 0;
}

int DRV_ISP_DmaStoreConfig(u32 dev, ISP_DmaStoreNode_e node, u32 id, ISP_UdmaAttr_t *pAttr)
{
    u32 grp;
    u32 chn;
    HAL_ISP_HANDLE halHnd;

    grp = 0;
    chn = 0;
    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(93, "null pointer err\n");
        return -1;
    }
    halHnd = gp_ispModule->ispHwDev[dev]->halHnd;
    if (halHnd != NULL)
    {
        if (HAL_ISP_WdmaGetGroupChn(id, &grp, &chn))
        {
            DRV_ISP_SetModuleClk(dev, 0, id, true);
            DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_WDMA, id, false);
            HAL_ISP_SetRawStoreMode(halHnd, id, 1);
            if (pAttr->resetAttr.reset)
            {
                HAL_ISP_WdmaReset(halHnd, grp, chn, &pAttr->resetAttr);
            }
            HAL_ISP_WdmaAdvanceConfig(halHnd, grp, chn, &pAttr->advanceAttr);
            HAL_ISP_WdmaFbcdConfig(halHnd, grp, chn, &pAttr->compressAttr.fbcd);
            HAL_ISP_WdmaBasicConfig(halHnd, grp, chn, &pAttr->basicAttr);
            HAL_ISP_WdmaRingModeConfig(halHnd, grp, chn, &pAttr->ringAttr);
            HAL_ISP_WdmaEnable(halHnd, grp, chn, true);
            if (pAttr->basicAttr.trigger_md == E_ISP_DMA_TRIGGER_MODE_SW || pAttr->basicAttr.trigger_md == E_ISP_DMA_TRIGGER_MODE_SYNC1)
            {
                HAL_ISP_WdmaSwTrigger(halHnd, grp, chn);
            }
            DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_WDMA, id, true);
            return 0;
        }
        ISP_ERR(98, "can\'t get invalid group and chn for id:%d\n", id);
        return -1;
    }
    ISP_ERR(94, "null pointer err\n");
    return -1;
}

int DRV_ISP_DmaStoreDisable(u32 dev, ISP_DmaStoreNode_e node, u32 id)
{
    u32 grp;
    u32 chn;
    ISP_UdmaAttr_t attr;

    grp = 0;
    chn = 0;
    memset(&attr, 0, sizeof(attr));
    if (!HAL_ISP_WdmaGetGroupChn(id, &grp, &chn))
    {
        ISP_ERR(135, "can\'t get invalid group and chn for id:%d\n", id);
    }
    attr.compressAttr.fbcd.enable = false;
    attr.ringAttr.enable = false;
    HAL_ISP_SetRawStoreMode(gp_ispModule->ispHwDev[dev]->halHnd, id, 0);
    HAL_ISP_WdmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, grp, chn, false);
    HAL_ISP_WdmaFbcdConfig(gp_ispModule->ispHwDev[dev]->halHnd, grp, chn, &attr.compressAttr.fbcd);
    HAL_ISP_WdmaRingModeConfig(gp_ispModule->ispHwDev[dev]->halHnd, grp, chn, &attr.ringAttr);
    DRV_ISP_SetModuleClk(dev, 0, id, false);
    return 0;
}

int DRV_ISP_Dma420StoreConfig(u32 dev, ISP_DmaStoreNode_e node, u32 id, ISP_OutConfig_t *pOutCfg, ISP_ChnData_t *pChnData)
{
    bool autoSync;
    int i;
    int ret;
    ISP_Device_t *pDev;
    HAL_ISP_HANDLE halHnd;
    u32 width;
    u32 height;
    u32 pitch[3];
    u32 chnHeight[3];
    u32 chnNum;
    u8 enable;
    bool isRealRot;
    ISP_SplitBlk_t *pBlks;
    u32 frameIndex;
    ISP_Dma420Attr_t dma420Attr;
    ISP_UdmaAdvanceAttr_t dmaAdvanceAttr[3];
    ISP_UdmaRingModeAttr_t dmaRingAttr[3];
    ISP_UdmaBasicAttr_t dmabasicAttr[3];
    ISP_UdmaBasicAttr_t *pDmabasicAttr;

    pDev = gp_ispModule->ispHwDev[dev];
    memset(&dma420Attr, 0, sizeof(dma420Attr));
    pitch[0] = 0;
    pitch[1] = 0;
    pitch[2] = 0;
    chnHeight[0] = 0;
    chnHeight[1] = 0;
    chnHeight[2] = 0;
    memset(dmabasicAttr, 0, sizeof(dmabasicAttr));
    memset(dmaAdvanceAttr, 0, sizeof(dmaAdvanceAttr));
    memset(dmaRingAttr, 0, sizeof(dmaRingAttr));
    if (pDev == NULL)
    {
        ISP_ERR(169, "null pointer err\n");
        return -1;
    }
    halHnd = pDev->halHnd;
    if (halHnd != NULL)
    {
        isRealRot = DRV_ISP_IsRealRot(pChnData->rotData.type);
        enable = pChnData->splitInfo.enable;
        if (isRealRot)
        {
            if (enable == 0)
            {
                width = pChnData->inData.rect.h;
                height = pChnData->inData.rect.w;
            }
            else
            {
                pBlks = pChnData->splitInfo.blks;
                height = pBlks->process.w;
                width = pBlks->process.h;
            }
        }
        else if (enable == 0)
        {
            width = pChnData->inData.rect.w;
            height = pChnData->inData.rect.h;
        }
        else
        {
            pBlks = pChnData->splitInfo.blks;
            width = pBlks->process.w;
            height = pBlks->process.h;
        }
        dma420Attr.crop = pOutCfg->cropEnable;
        if (dma420Attr.crop)
        {
            dma420Attr.x = pOutCfg->rectCrop.x;
            dma420Attr.width = pOutCfg->rectCrop.w;
            dma420Attr.y = pOutCfg->rectCrop.y;
            dma420Attr.height = pOutCfg->rectCrop.h;
            if (dma420Attr.x + dma420Attr.width > width || dma420Attr.y + dma420Attr.height > height)
            {
                ISP_ERR(205, "dma420 crop size(x:%d,y:%d,w:%d,h:%d) is larger than input size(w:%d,h:%d)\n", dma420Attr.x, dma420Attr.y, dma420Attr.width, dma420Attr.height, width, height);
                return -1;
            }
        }
        else
        {
            dma420Attr.x = 0;
            dma420Attr.y = 0;
            dma420Attr.width = width;
            dma420Attr.height = height;
        }
        dma420Attr.compressMode = pOutCfg->compressMode;
        dma420Attr.format = pOutCfg->format;
        dma420Attr.yuvMode = HAL_ISP_GetYuvMode(dma420Attr.format);
        DRV_ISP_GetColorSpaceAndYuvOrder(dma420Attr.format, NULL, NULL, &dma420Attr.yuvOrder);
        switch (dma420Attr.yuvOrder)
        {
            case 1:
                dma420Attr.swapYC = false;
                dma420Attr.swapUV = false;
                break;
            case 2:
                dma420Attr.swapYC = true;
                dma420Attr.swapUV = false;
                break;
            case 3:
                dma420Attr.swapYC = false;
                dma420Attr.swapUV = true;
                break;
            case 4:
                dma420Attr.swapYC = true;
                dma420Attr.swapUV = true;
        }
        dma420Attr.stride[0] = pOutCfg->stride[0];
        dma420Attr.stride[1] = pOutCfg->stride[1];
        dma420Attr.stride[2] = pOutCfg->stride[2];
        ret = HAL_ISP_Dma420CheckAlign(&dma420Attr);
        if (ret != 0)
        {
            return ret;
        }
        HAL_ISP_Dma420CalPitch(&dma420Attr, pitch);
        HAL_ISP_Dma420CalChnHeight(&dma420Attr, chnHeight);
        autoSync = pOutCfg->wdmaType == E_ISP_OUT_WDMA_TYPE_AUTOSYNC;
        chnNum = 0;
        for (i = 0; i < 3; i++)
        {
            pDmabasicAttr = &dmabasicAttr[i];
            pDmabasicAttr->trigger_md = E_ISP_DMA_TRIGGER_MODE_SYNC1;
            pDmabasicAttr->fifo_mode = E_ISP_DMA_FIFO_MODE_ONESHOT;
            pDmabasicAttr->reg_pitch = pOutCfg->stride[i] >> 4;
            pDmabasicAttr->reg_width = pitch[i];
            pDmabasicAttr->reg_width_pixels = dma420Attr.width;
            pDmabasicAttr->reg_height = chnHeight[i];
            pDmabasicAttr->reg_addr = pOutCfg->phyAddr[i] >> 4;
            pDmabasicAttr->crc_mode = pOutCfg->crcMode;
            dmaAdvanceAttr[i].pack_mode = E_ISP_DMA_PACK_MODE_INVALID;
            dmaAdvanceAttr[i].reg_irqlinex = (s16)dma420Attr.height - 1;
            if (pitch[i] != 0)
            {
                chnNum++;
            }
            if (autoSync)
            {
                dmaRingAttr[i].enable = true;
                dmaRingAttr[i].reg_linesm1 = chnHeight[i];
            }
        }
        if (dma420Attr.format == E_ISP_PIXEL_FRAME_GRAY8)
        {
            chnNum = 1;
        }
        DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_DMA420, -1, false);
        HAL_ISP_Dma420Enable(halHnd, 1, false, false, 0);
        HAL_ISP_Dma420SetModeConfig(halHnd, 1, &dma420Attr);
        frameIndex = 0;
        if (autoSync)
        {
            frameIndex = pOutCfg->frameIdx;
        }
        HAL_ISP_Dma420LowLatencyConfig(halHnd, 1, frameIndex, autoSync);
        HAL_ISP_Dma420CropConfig(halHnd, 1, dma420Attr.crop, dma420Attr.x, dma420Attr.y, dma420Attr.width, dma420Attr.height);
        HAL_ISP_Dma420AdvanceConfig(halHnd, 1, dmaAdvanceAttr, chnNum);
        HAL_ISP_Dma420RingModeConfig(halHnd, 1, dmaRingAttr, chnNum);
        HAL_ISP_Dma420BasicConfig(halHnd, 1, dmabasicAttr, chnNum);
        HAL_ISP_Dma420Enable(halHnd, 1, true, false, chnNum);
        HAL_ISP_Dma420SwTrigger(halHnd, 1, chnNum);
        DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_DMA420, -1, true);
        return 0;
    }
    ISP_ERR(170, "null pointer err\n");
    return -1;
}

int DRV_ISP_DmaRgbirStoreConfig(u32 dev, ISP_DmaStoreNode_e node, u32 id, ISP_OutConfig_t *pOutCfg, ISP_ChnData_t *pChnData)
{
    int ret;
    ISP_Device_t *pDev;
    HAL_ISP_HANDLE halHnd;
    u32 height;
    u32 width;
    ISP_UdmaAttr_t wdmaAttr;

    pDev = gp_ispModule->ispHwDev[dev];
    memset(&wdmaAttr, 0, sizeof(wdmaAttr));
    if (pDev == NULL)
    {
        ISP_ERR(333, "null pointer err\n");
        return -1;
    }
    halHnd = pDev->halHnd;
    if (halHnd != NULL)
    {
        width = pChnData->inData.rect.w;
        height = pChnData->inData.rect.h;
        if (DRV_ISP_IsRealRot(pChnData->rotData.type))
        {
            width = pChnData->inData.rect.h;
            height = pChnData->inData.rect.w;
        }
        width >>= 1;
        wdmaAttr.basicAttr.reg_pitch = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_WDMA, width, E_ISP_DATA_PRECISION_8BPP, E_ISP_COMPRESS_MODE_NONE);
        wdmaAttr.basicAttr.reg_width = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_WDMA, width, E_ISP_DATA_PRECISION_8BPP, E_ISP_COMPRESS_MODE_NONE);
        wdmaAttr.basicAttr.reg_height = height >> 1;
        wdmaAttr.basicAttr.reg_width_pixels = HAL_ISP_UdmaCalWidthPixel(E_ISP_PIPE_MODULE_WDMA, width, E_ISP_DATA_PRECISION_8BPP, E_ISP_COMPRESS_MODE_NONE);
        wdmaAttr.advanceAttr.pack_mode = E_ISP_DMA_PACK_MODE_NONE;
        wdmaAttr.basicAttr.reg_addr = pOutCfg->phyAddr[0] >> 4;
        wdmaAttr.basicAttr.trigger_md = E_ISP_DMA_TRIGGER_MODE_SYNC1;
        wdmaAttr.basicAttr.fifo_mode = E_ISP_DMA_FIFO_MODE_ONESHOT;
        wdmaAttr.advanceAttr.reg_sensor_format = HAL_ISP_WdmaCalSensorFormat(E_ISP_DATA_PRECISION_8BPP, E_ISP_COMPRESS_MODE_NONE, true);
        wdmaAttr.advanceAttr.reg_startx = 0;
        wdmaAttr.advanceAttr.pack_lsb = true;
        wdmaAttr.ringAttr.enable = false;
        wdmaAttr.compressMode = E_ISP_COMPRESS_MODE_NONE;
        HAL_ISP_RgbirSetPathEnable(gp_ispModule->ispHwDev[dev]->halHnd, true);
        ret = DRV_ISP_DmaStoreConfig(dev, E_ISP_DMA_STORE_NODE_WDMA, id, &wdmaAttr);
        if (ret == 0)
        {
            return 0;
        }
        ISP_ERR(373, "dma store config fail\n");
        return 0;
    }
    ISP_ERR(334, "null pointer err\n");
    return -1;
}
