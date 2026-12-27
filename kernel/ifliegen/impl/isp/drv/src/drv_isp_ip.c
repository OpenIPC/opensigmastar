#include "isp_macros.h"

int DRV_ISP_SetInputDataFormat(u32 dev, u32 pipe, ISP_ChnData_t *pChnData)
{
    ISP_ColorSpace_e colorSpace = E_ISP_COLOR_SPACE_MAX;
    ISP_BayerId_e bayerId = E_ISP_PIXEL_BAYERID_MAX;
    ISP_YuvOrder_e yuvOrder = E_ISP_YUV_ORDER_MAX;
    ISP_InputDataFormatCtrl_t inputDataFormat;
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[dev];
    HAL_ISP_HANDLE halHnd;
    u8 bayerVal = 0;
    u8 rgbirVal = 0;

    if (pDev == NULL)
    {
        ISP_ERR(31, "null pointer err\n");
        return -1;
    }
    halHnd = pDev->halHnd;
    if (halHnd == NULL)
    {
        ISP_ERR(32, "null pointer err\n");
        return -1;
    }
    CamOsMemset(&inputDataFormat, 0, sizeof(inputDataFormat));
    DRV_ISP_GetColorSpaceAndYuvOrder(pChnData->inData.format, &colorSpace, &bayerId, &yuvOrder);
    if (colorSpace == E_ISP_COLOR_SPACE_BAYER)
    {
        switch (bayerId)
        {
            case E_ISP_PIXEL_BAYERID_RG:
                bayerVal = 0;
                break;
            case E_ISP_PIXEL_BAYERID_GR:
                bayerVal = 1;
                break;
            case E_ISP_PIXEL_BAYERID_GB:
                bayerVal = 2;
                break;
            case E_ISP_PIXEL_BAYERID_BG:
                bayerVal = 3;
                break;
            case E_ISP_PIXEL_RGBIR_R0:
                rgbirVal = 0;
                break;
            case E_ISP_PIXEL_RGBIR_G0:
                rgbirVal = 1;
                break;
            case E_ISP_PIXEL_RGBIR_B0:
                rgbirVal = 2;
                break;
            case E_ISP_PIXEL_RGBIR_G1:
                rgbirVal = 3;
                break;
            case E_ISP_PIXEL_RGBIR_G2:
                rgbirVal = 4;
                break;
            case E_ISP_PIXEL_RGBIR_I0:
                rgbirVal = 5;
                break;
            case E_ISP_PIXEL_RGBIR_G3:
                rgbirVal = 6;
                break;
            case E_ISP_PIXEL_RGBIR_I1:
                rgbirVal = 7;
                break;
            default:
                break;
        }
        inputDataFormat.reg_rgb_in = 1;
        inputDataFormat.reg_yc16bit = 0;
        inputDataFormat.reg_sensor_array = bayerVal;
        inputDataFormat.reg_rgbir_format = rgbirVal;
    }
    else
    {
        inputDataFormat.reg_rgb_in = 0;
        inputDataFormat.reg_yc16bit = 1;
        inputDataFormat.reg_yuv_order = yuvOrder == E_ISP_YUV_ORDER_YC_UV || yuvOrder == E_ISP_YUV_ORDER_YC_VU;
    }
    HAL_ISP_SetInputDataFormat(halHnd, pipe, &inputDataFormat);
    return 0;
}

void DRV_ISP_SetAcktie(u32 dev, u32 pipe, u32 mask)
{
    HAL_ISP_SetAcktieMask(gp_ispModule->ispHwDev[dev]->halHnd, pipe, mask);
    HAL_ISP_SetIspOutportEnable(gp_ispModule->ispHwDev[dev]->halHnd, pipe, mask);
}

void DRV_ISP_SetFbcdSwing(ISP_ChnData_t *pChnData)
{
    HAL_ISP_SetFbcdSwing(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, (u32)pChnData->frameCount & 1);
}

int DRV_ISP_RunModeInit(ISP_ChnData_t *pChnData)
{
    int i;
    u32 dev;
    u16 w;
    u16 h;
    int loop;

    dev = pChnData->dev;
    if (gp_ispModule->ispHwDev[dev]->halHnd == NULL)
    {
        ISP_ERR(133, "null pointer err\n");
        return -1;
    }
    w = pChnData->inData.rect.w;
    h = pChnData->inData.rect.h;
    DRV_ISP_SetInputDataFormat(dev, 0, pChnData);
    loop = DRV_ISP_GetHdrInputPipeCount(&pChnData->hdrData);
    for (i = 0; i < loop; i++)
    {
        HAL_ISP_SetInputResolution(gp_ispModule->ispHwDev[dev]->halHnd, i, w, h);
    }
    if (DRV_ISP_IsRealRot(pChnData->rotData.type))
    {
        h = w;
    }
    HAL_ISP_SetOutputLineCountInt(gp_ispModule->ispHwDev[dev]->halHnd, 0, h);
    return 0;
}

int DRV_ISP_HdrPipeConfig(ISP_ChnData_t *pChnData)
{
    int hdrInputPipeCount;
    u32 width_pixels;
    u32 width;
    int ret;
    u32 dev;
    u8 rdmaPipeId[2] = {0};
    u8 wdmaPipeId[2] = {0};
    ISP_UdmaAttr_t rdmaAttr;
    ISP_UdmaAttr_t wdmaAttr;
    ISP_DataPrecision_e precision;
    int i;
    int dmaPipeId;
    ISP_CompressMode_e compressMode;

    dev = pChnData->dev;
    memset(&rdmaAttr, 0, sizeof(rdmaAttr));
    memset(&wdmaAttr, 0, sizeof(wdmaAttr));
    precision = pChnData->inData.precision;
    if (!pChnData->hdrData.fbcdMode)
    {
        compressMode = E_ISP_COMPRESS_MODE_NONE;
    }
    else
    {
        compressMode = E_ISP_COMPRESS_MODE_TO_8BIT;
    }
    HAL_ISP_SetRawFetchMode(gp_ispModule->ispHwDev[dev]->halHnd, 0, 0);
    if (pChnData->hdrData.ispHdrPipeNum < 2)
    {
        return 0;
    }
    dmaPipeId = HAL_ISP_HdrGetDmaPipeId(wdmaPipeId, rdmaPipeId, 2);
    if (dmaPipeId != 0)
    {
        ISP_ERR(188, "fail to get dma id\n");
        return dmaPipeId;
    }
    if (pChnData->captureRawData.captureOn && pChnData->captureRawData.isApplied && (pChnData->captureRawData.pipeSelectMask >> 1) != 0)
    {
        ISP_INF(196, "get raw skip config hdr long\n");
        return 0;
    }
    hdrInputPipeCount = DRV_ISP_GetHdrInputPipeCount(&pChnData->hdrData);
    if (hdrInputPipeCount > 1)
    {
        hdrInputPipeCount = 2;
    }
    wdmaAttr.basicAttr.reg_pitch = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_WDMA, pChnData->hdrData.width, precision, compressMode);
    width = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_WDMA, pChnData->hdrData.width, precision, compressMode);
    wdmaAttr.basicAttr.reg_height = pChnData->hdrData.height;
    wdmaAttr.basicAttr.reg_width = width;
    width_pixels = HAL_ISP_UdmaCalWidthPixel(E_ISP_PIPE_MODULE_WDMA, pChnData->hdrData.width, precision, compressMode);
    wdmaAttr.basicAttr.trigger_md = E_ISP_DMA_TRIGGER_MODE_AUTO;
    wdmaAttr.basicAttr.fifo_mode = E_ISP_DMA_FIFO_MODE_LOOP;
    wdmaAttr.basicAttr.reg_addr = pChnData->hdrData.bufInfo.miuAddr >> 4;
    wdmaAttr.basicAttr.reg_width_pixels = width_pixels;
    wdmaAttr.advanceAttr.pack_mode = HAL_ISP_UdmaCalBitMode(E_ISP_PIPE_MODULE_WDMA, precision, compressMode);
    wdmaAttr.advanceAttr.reg_sensor_format = HAL_ISP_WdmaCalSensorFormat(precision, compressMode, false);
    wdmaAttr.ringAttr.enable = pChnData->hdrData.ringMode;
    wdmaAttr.advanceAttr.pack_lsb = false;
    wdmaAttr.advanceAttr.reg_startx = 0;
    wdmaAttr.resetAttr.reset = (pChnData->actFlag & E_ISP_PIPE_ACTION_REALTIME_HDR_1ST) != 0;
    if (compressMode != E_ISP_COMPRESS_MODE_NONE)
    {
        wdmaAttr.compressAttr.fbcd.enable = true;
        wdmaAttr.compressAttr.fbcd.reg_imgwm1 = (s16)pChnData->hdrData.width - 1;
    }
    if (wdmaAttr.ringAttr.enable)
    {
        wdmaAttr.ringAttr.reg_linesm1 = (s16)pChnData->hdrData.bufHeight - 1;
    }
    ret = 0;
    wdmaAttr.compressMode = compressMode;
    for (i = 1; i < hdrInputPipeCount; i++)
    {
        wdmaAttr.basicAttr.reg_fifo_start = i;
        wdmaAttr.basicAttr.reg_addr = pChnData->hdrData.bufInfo.miuAddr >> 4;
        ret = DRV_ISP_DmaStoreConfig(dev, E_ISP_DMA_STORE_NODE_WDMA, wdmaPipeId[i], &wdmaAttr);
        if (ret != 0)
        {
            ISP_ERR(239, "dma store config fail\n");
        }
    }
    rdmaAttr.basicAttr.reg_pitch = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_RDMA, pChnData->hdrData.width, precision, compressMode);
    width = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_RDMA, pChnData->hdrData.width, precision, compressMode);
    rdmaAttr.basicAttr.reg_height = pChnData->hdrData.height;
    rdmaAttr.basicAttr.reg_width = width;
    width_pixels = HAL_ISP_UdmaCalWidthPixel(E_ISP_PIPE_MODULE_RDMA, pChnData->hdrData.width, precision, compressMode);
    rdmaAttr.basicAttr.trigger_md = E_ISP_DMA_TRIGGER_MODE_AUTO;
    rdmaAttr.basicAttr.fifo_mode = E_ISP_DMA_FIFO_MODE_LOOP;
    rdmaAttr.basicAttr.reg_fifo_start = 1;
    rdmaAttr.basicAttr.reg_addr = pChnData->hdrData.bufInfo.miuAddr >> 4;
    rdmaAttr.basicAttr.reg_width_pixels = width_pixels;
    rdmaAttr.advanceAttr.pack_mode = HAL_ISP_UdmaCalBitMode(E_ISP_PIPE_MODULE_RDMA, precision, compressMode);
    rdmaAttr.ringAttr.enable = pChnData->hdrData.ringMode;
    rdmaAttr.advanceAttr.reg_startx = 0;
    rdmaAttr.resetAttr.reset = (pChnData->actFlag & E_ISP_PIPE_ACTION_REALTIME_HDR_1ST) != 0;
    if (compressMode != E_ISP_COMPRESS_MODE_NONE)
    {
        rdmaAttr.compressAttr.fbcd.enable = true;
        rdmaAttr.compressAttr.fbcd.reg_imgwm1 = (s16)pChnData->hdrData.width - 1;
    }
    if (rdmaAttr.ringAttr.enable)
    {
        rdmaAttr.ringAttr.reg_linesm1 = (s16)pChnData->hdrData.bufHeight - 1;
    }
    rdmaAttr.compressMode = compressMode;
    for (i = 1; i < hdrInputPipeCount; i++)
    {
        rdmaAttr.basicAttr.reg_addr = pChnData->hdrData.bufInfo.miuAddr >> 4;
        ret = DRV_ISP_DmaFetchConfig(dev, E_ISP_DMA_FETCH_NODE_RDMA, rdmaPipeId[i], &rdmaAttr);
        if (ret != 0)
        {
            ISP_ERR(276, "dma fetch config fail\n");
        }
    }
    return ret;
}

int DRV_ISP_CaptureRawConfig(ISP_ChnData_t *pChnData)
{
    int i;
    int ret;
    int pipeCount;
    bool isApplied;
    bool ringMode;
    u32 width;
    u32 height;
    u64 rawPhyAddr;
    HAL_ISP_HANDLE halHnd;
    ISP_DataPrecision_e precision;
    ISP_CompressMode_e compressMode;
    u8 rdmaPipeId[2] = {0};
    u8 wdmaPipeId[2] = {0};
    ISP_UdmaAttr_t rdmaAttr;
    ISP_UdmaAttr_t wdmaAttr;

    halHnd = gp_ispModule->ispHwDev[pChnData->dev]->halHnd;
    memset(&rdmaAttr, 0, sizeof(rdmaAttr));
    memset(&wdmaAttr, 0, sizeof(wdmaAttr));
    if (!pChnData->captureRawData.captureOn || pChnData->captureRawData.pipeSelectMask == 0)
    {
        return 0;
    }
    precision = pChnData->inData.precision;
    pipeCount = DRV_ISP_GetHdrInputPipeCount(&pChnData->hdrData);
    if (pipeCount > 2)
    {
        pipeCount = 2;
    }
    HAL_ISP_HdrGetDmaPipeId(wdmaPipeId, rdmaPipeId, 2);
    ret = -1;
    for (i = pipeCount - 1; i >= 0; i--)
    {
        isApplied = pChnData->captureRawData.isApplied;
        if (!((pChnData->captureRawData.pipeSelectMask >> i) & 1))
        {
            continue;
        }
        if (i == 0)
        {
            width = pChnData->inData.rect.w;
            height = pChnData->inData.rect.h;
            precision = E_ISP_DATA_PRECISION_16BPP;
            if (isApplied)
            {
                HAL_ISP_CmdqIrqClear(halHnd, E_ISP_CMDQ_IRQ_WDMA0_DONE);
                HAL_ISP_CmdqIrqPoll(halHnd, E_ISP_CMDQ_IRQ_WDMA0_DONE, 3000);
                HAL_ISP_SetRawStoreMode(halHnd, 0, 0);
                DRV_ISP_DmaStoreDisable(pChnData->dev, E_ISP_DMA_STORE_NODE_WDMA, wdmaPipeId[0]);
                ISP_INF(334, "Pipe[%d] WDMA0 polling done\n", wdmaPipeId[0]);
                continue;
            }
            rawPhyAddr = pChnData->captureRawData.rawPhyAddr[0];
            compressMode = pChnData->inData.compressMode;
            ringMode = false;
        }
        else
        {
            width = pChnData->hdrData.width;
            height = pChnData->hdrData.height;
            compressMode = E_ISP_COMPRESS_MODE_NONE;
            if (isApplied)
            {
                rawPhyAddr = pChnData->hdrData.bufInfo.miuAddr;
                if (pChnData->hdrData.fbcdMode)
                {
                    compressMode = E_ISP_COMPRESS_MODE_TO_8BIT;
                }
            }
            else
            {
                rawPhyAddr = pChnData->captureRawData.rawPhyAddr[i];
            }
            ringMode = pChnData->hdrData.ringMode;
            HAL_ISP_CmdqIrqClear(halHnd, E_ISP_CMDQ_IRQ_WDMA1_DONE);
            HAL_ISP_CmdqIrqPoll(halHnd, E_ISP_CMDQ_IRQ_WDMA1_DONE, 3000);
            ISP_INF(351, "polling.... \n ");
        }
        wdmaAttr.basicAttr.reg_pitch = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_WDMA, width, precision, compressMode);
        wdmaAttr.basicAttr.reg_width = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_WDMA, width, precision, compressMode);
        wdmaAttr.basicAttr.reg_height = height;
        wdmaAttr.basicAttr.reg_width_pixels = HAL_ISP_UdmaCalWidthPixel(E_ISP_PIPE_MODULE_WDMA, width, precision, compressMode);
        wdmaAttr.basicAttr.trigger_md = E_ISP_DMA_TRIGGER_MODE_AUTO;
        wdmaAttr.basicAttr.fifo_mode = E_ISP_DMA_FIFO_MODE_LOOP;
        wdmaAttr.basicAttr.reg_fifo_start = i;
        wdmaAttr.basicAttr.reg_addr = rawPhyAddr >> 4;
        wdmaAttr.advanceAttr.pack_mode = HAL_ISP_UdmaCalBitMode(E_ISP_PIPE_MODULE_WDMA, precision, compressMode);
        wdmaAttr.advanceAttr.reg_sensor_format = HAL_ISP_WdmaCalSensorFormat(precision, compressMode, false);
        wdmaAttr.advanceAttr.pack_lsb = false;
        wdmaAttr.advanceAttr.reg_startx = 0;
        wdmaAttr.compressMode = compressMode;
        wdmaAttr.ringAttr.enable = ringMode;
        if (compressMode == E_ISP_COMPRESS_MODE_TO_8BIT)
        {
            wdmaAttr.compressAttr.fbcd.enable = isApplied;
            wdmaAttr.compressAttr.fbcd.reg_imgwm1 = width - 1;
        }
        if (ringMode)
        {
            wdmaAttr.ringAttr.reg_linesm1 = (pChnData->captureRawData.isApplied ? pChnData->hdrData.bufHeight : pChnData->hdrData.height) - 1;
        }
        ISP_INF(379, "wdma_id: %d  compressMode: %d fifostart: %d\n", wdmaPipeId[i], compressMode, i);
        DRV_ISP_DmaStoreConfig(pChnData->dev, E_ISP_DMA_STORE_NODE_WDMA, wdmaPipeId[i], &wdmaAttr);
        if (i == 0)
        {
            continue;
        }
        rdmaAttr.basicAttr.reg_pitch = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_RDMA, width, precision, compressMode);
        rdmaAttr.basicAttr.reg_width = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_RDMA, width, precision, compressMode);
        rdmaAttr.basicAttr.reg_height = height;
        rdmaAttr.basicAttr.reg_width_pixels = HAL_ISP_UdmaCalWidthPixel(E_ISP_PIPE_MODULE_RDMA, width, precision, compressMode);
        rdmaAttr.basicAttr.trigger_md = E_ISP_DMA_TRIGGER_MODE_AUTO;
        rdmaAttr.basicAttr.fifo_mode = E_ISP_DMA_FIFO_MODE_LOOP;
        rdmaAttr.basicAttr.reg_fifo_start = i;
        rdmaAttr.basicAttr.reg_addr = rawPhyAddr >> 4;
        rdmaAttr.advanceAttr.pack_mode = HAL_ISP_UdmaCalBitMode(E_ISP_PIPE_MODULE_RDMA, precision, compressMode);
        rdmaAttr.advanceAttr.reg_startx = 0;
        if (compressMode == E_ISP_COMPRESS_MODE_TO_8BIT)
        {
            rdmaAttr.compressAttr.fbcd.enable = isApplied;
            rdmaAttr.compressAttr.fbcd.reg_imgwm1 = width - 1;
        }
        if (ringMode)
        {
            rdmaAttr.ringAttr.reg_linesm1 = (pChnData->captureRawData.isApplied ? pChnData->hdrData.bufHeight : pChnData->hdrData.height) - 1;
        }
        rdmaAttr.compressMode = compressMode;
        rdmaAttr.ringAttr.enable = ringMode;
        HAL_ISP_CmdqIrqClear(halHnd, E_ISP_CMDQ_IRQ_RDMA1_DONE);
        HAL_ISP_CmdqIrqPoll(halHnd, E_ISP_CMDQ_IRQ_RDMA1_DONE, 3000);
        ret = DRV_ISP_DmaFetchConfig(pChnData->dev, E_ISP_DMA_FETCH_NODE_RDMA, rdmaPipeId[i], &rdmaAttr);
        if (ret != 0)
        {
            ISP_ERR(417, "dma fetch config fail\n");
        }
    }
    ISP_INF(422, "isapplied: %d\n", pChnData->captureRawData.isApplied);
    HAL_ISP_SetDebugFenceId(halHnd, 6, pChnData->captureRawData.isApplied ? 0 : 551);
    if (pChnData->captureRawData.isApplied)
    {
        pChnData->captureRawData.captureOn = false;
        pChnData->captureRawData.pipeSelectMask = 0;
        CamOsMemset(pChnData->captureRawData.rawPhyAddr, 0, sizeof(pChnData->captureRawData.rawPhyAddr));
    }
    pChnData->captureRawData.isApplied ^= 1;
    return ret;
}

int DRV_ISP_HdrDeInit(ISP_ChnData_t *pChnData)
{
    int ret;
    u8 rdmaPipeId[2] = {0};
    u32 dev;
    int loop;
    u8 wdmaPipeId[2] = {0};

    dev = pChnData->dev;
    if (DRV_ISP_IsRealTimeMode(pChnData->inputMode))
    {
        loop = DRV_ISP_GetHdrInputPipeCount(&pChnData->hdrData);
        ret = HAL_ISP_HdrGetDmaPipeId(wdmaPipeId, rdmaPipeId, 2);
        if (ret != 0)
        {
            ISP_ERR(456, "fail to get dma id\n");
            return ret;
        }
        for (ret = 1; ret < loop; ret++)
        {
            DRV_ISP_DmaStoreDisable(dev, E_ISP_DMA_STORE_NODE_WDMA, wdmaPipeId[ret]);
            DRV_ISP_DmaFetchDisable(dev, E_ISP_DMA_FETCH_NODE_RDMA, rdmaPipeId[ret]);
            HAL_ISP_SetPipeAutoTriggerSelect(gp_ispModule->ispHwDev[dev]->halHnd, rdmaPipeId[ret], 0);
        }
    }
    HAL_ISP_HdrSetEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    HAL_ISP_HdrSetFusionMode(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_HDR_FUSION_TYPE_NONE, 0);
    return 0;
}

int DRV_ISP_HdrModeChange(ISP_ChnData_t *pChnData)
{
    u32 exposureMask;

    if (pChnData->hdrData.type == E_ISP_HDR_TYPE_OFF)
    {
        return 0;
    }
    exposureMask = pChnData->hdrData.exposureMask;
    if (!pChnData->hdrData.onlyLongMode)
    {
        if (exposureMask != 4)
        {
            return 0;
        }
    }
    else if (exposureMask == 4)
    {
        return 0;
    }
    pChnData->hdrData.onlyLongMode = exposureMask == 4;
    pChnData->actFlag |= E_ISP_PIPE_ACTION_IQ_SYNC_STATE;
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_HDR_LONG_INFO))
    {
        ISP_INF(488, "onlyLongMode:%d exposureMask:%d actFlag:0x%x", pChnData->hdrData.onlyLongMode, pChnData->hdrData.exposureMask, pChnData->actFlag);
    }
    return 0;
}

int DRV_ISP_HdrInit(ISP_ChnData_t *pChnData)
{
    u32 dev;
    ISP_HalHandle_t *hnd;
    bool enable;
    u32 exposureMask;
    ISP_Device_t *pIspHwDev;

    dev = pChnData->dev;
    hnd = gp_ispModule->ispHwDev[dev]->halHnd;
    if (pChnData->hdrData.ispHdrPipeNum < 2)
    {
        HAL_ISP_HdrSetEnable(hnd, false);
        return 0;
    }
    HAL_ISP_HdrSetFusionMode(hnd, pChnData->hdrData.fusion, pChnData->hdrData.exposureMask);
    HAL_ISP_HdrOnlyLongEnable(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->hdrData.onlyLongMode);
    exposureMask = pChnData->hdrData.exposureMask;
    if (exposureMask == 1 || exposureMask == 2 || exposureMask == 4)
    {
        enable = false;
        pIspHwDev = gp_ispModule->ispHwDev[dev];
    }
    else
    {
        enable = true;
        pIspHwDev = gp_ispModule->ispHwDev[dev];
    }
    HAL_ISP_HdrSetEnable(pIspHwDev->halHnd, enable);
    HAL_ISP_HdrSetLineCountY(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->hdrData.height);
    return 0;
}

int DRV_ISP_TnrInit(ISP_ChnData_t *pChnData)
{
    u32 dev;
    ISP_DnrData_t *pDnrData;

    dev = pChnData->dev;
    if (!HAL_ISP_TnrIsEnable(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->dnrData.level))
    {
        return 0;
    }
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_TNR, -1, false);
    pDnrData = &pChnData->dnrData;
    if (pChnData->dnrData.tnrRingMode && (HAL_ISP_TnrRingModeConfig(gp_ispModule->ispHwDev[dev]->halHnd, pDnrData, pDnrData->ringRecord + (s16)pChnData->splitInfo.curWorkSliceId), pChnData->actFlag & E_ISP_PIPE_ACTION_3DNR_1ST_RESET))
    {
        HAL_ISP_TnrRing1stFrameConfig(gp_ispModule->ispHwDev[dev]->halHnd, pDnrData, pDnrData->ringRecord + (s16)pChnData->splitInfo.curWorkSliceId);
    }
    HAL_ISP_TnrDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, pDnrData);
    HAL_ISP_TnrEngineConfig(gp_ispModule->ispHwDev[dev]->halHnd, pDnrData);
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_TNR, -1, true);
    return 0;
}

int DRV_ISP_TnrDeInit(ISP_ChnData_t *pChnData)
{
    HAL_ISP_TnrEngineEnable(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, false);
    return 0;
}

int DRV_ISP_TnrUpdateRingRecord(ISP_ChnData_t *pChnData)
{
    u8 curWorkSliceId;
    u16 offset;
    u32 originAddr;

    if (!pChnData->dnrData.tnrRingMode)
    {
        return 0;
    }
    offset = HAL_ISP_TnrWdmaHeightGet(gp_ispModule->ispHwDev[pChnData->dev]->halHnd);
    curWorkSliceId = pChnData->splitInfo.curWorkSliceId;
    originAddr = pChnData->dnrData.ringRecord[curWorkSliceId].originAddr;
    pChnData->dnrData.ringRecord[curWorkSliceId].offset = offset;
    pChnData->dnrData.ringRecord[pChnData->splitInfo.curWorkSliceId].currentAddr = HAL_ISP_TnrCalReqNum(pChnData->dnrData.level, pChnData->dnrData.width, pChnData->dnrData.height) * offset + originAddr;
    return 0;
}

int DRV_ISP_DnrInit(ISP_ChnData_t *pChnData)
{
    ISP_HalHandle_t *pHalHnd;
    u32 dev;
    ISP_DnrData_t *pDnrData;
    bool enable;
    u32 dnrLevel;

    dev = pChnData->dev;
    dnrLevel = pChnData->dnrData.level;
    if (dnrLevel == 0)
    {
        enable = false;
    }
    else
    {
        enable = true;
        if (HAL_ISP_BayeriirDepth(dnrLevel) < 60)
        {
            HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_PIPE_MODULE_DNR);
        }
        DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_DNR, -1, false);
        pDnrData = &pChnData->dnrData;
        HAL_ISP_DnrSetCtrlParam(gp_ispModule->ispHwDev[dev]->halHnd, 0, pDnrData);
        if (HAL_ISP_DscConfigPPS(gp_ispModule->ispHwDev[dev]->halHnd, 0, pChnData->dnrData.level, pChnData->dnrData.width, pChnData->dnrData.height) != 0)
        {
            ISP_ERR(__LINE__, "[%d]config dsc fail, frame without 3dnr\n", pChnData->chn);
            DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_DNR, -1, true);
            DRV_ISP_DnrDeInit(pChnData);
            pChnData->actFlag |= E_ISP_PIPE_ACTION_3DNR_1ST_RESET;
            if (pChnData->dnrData.need1stFrameCnt < 2)
            {
                pChnData->dnrData.need1stFrameCnt = 2;
            }
            return -1;
        }
        if (!pChnData->dnrData.dnrRingMode)
        {
            pChnData->dnrData.dnrRingMode = DRV_ISP_AiBnrRingMode(pChnData);
        }
        HAL_ISP_DnrRingModeConfig(gp_ispModule->ispHwDev[dev]->halHnd, pDnrData, pDnrData->refRingRecord + pChnData->splitInfo.curWorkSliceId);
        HAL_ISP_DnrInjectBuf(pChnData);
        HAL_ISP_DnrDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, 0, pDnrData);
        HAL_ISP_DscConfigMode(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->dnrData.level);
        if (pChnData->actFlag & E_ISP_PIPE_ACTION_3DNR_1ST_RESET)
        {
            HAL_ISP_Dnr1stFrameConfig(gp_ispModule->ispHwDev[dev]->halHnd, 0, pDnrData);
        }
        DRV_ISP_TnrInit(pChnData);
        DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_DNR, -1, true);
    }
    pHalHnd = gp_ispModule->ispHwDev[dev]->halHnd;
    HAL_ISP_TnrEngineEnable(pHalHnd, HAL_ISP_TnrIsEnable(pHalHnd, pChnData->dnrData.level));
    pHalHnd = gp_ispModule->ispHwDev[dev]->halHnd;
    HAL_ISP_BayeriirEngineEnable(pHalHnd, 0, HAL_ISP_BayeriirIsMode(pChnData->dnrData.level));
    HAL_ISP_DnrEngineEnable(gp_ispModule->ispHwDev[dev]->halHnd, 0, enable);
    return 0;
}

int DRV_ISP_DnrDeInit(ISP_ChnData_t *pChnData)
{
    u32 dev;

    dev = pChnData->dev;
    HAL_ISP_DnrEngineEnable(gp_ispModule->ispHwDev[dev]->halHnd, 0, false);
    HAL_ISP_BayeriirEngineEnable(gp_ispModule->ispHwDev[dev]->halHnd, 0, false);
    DRV_ISP_TnrDeInit(pChnData);
    return 0;
}

int DRV_ISP_DnrUpdate(ISP_ChnData_t *pChnData)
{
    u32 level;

    level = pChnData->dnrData.level;
    if (level != 0 && pChnData->actFlag & E_ISP_PIPE_ACTION_3DNR_ENABLE_SWING)
    {
        HAL_ISP_DscConfigSwing(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, level, pChnData->frameCount);
    }
    return 0;
}

int DRV_ISP_RotInit(ISP_ChnData_t *pChnData)
{
    u32 dev;
    u32 ret;

    dev = pChnData->dev;
    ret = 0;
    if (pChnData->actFlag & E_ISP_PIPE_ACTION_ROT_1ST_RESET)
    {
        ret = HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, E_ISP_PIPE_MODULE_ROT);
    }
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_ROT, -1, false);
    ret |= HAL_ISP_RotAdvanceConfig(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->rotData);
    ret |= HAL_ISP_RotSetDirection(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->rotData.type);
    ret |= HAL_ISP_RotDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, &pChnData->rotData);
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_ROT, -1, true);
    return ret;
}

int DRV_ISP_RotDeInit(ISP_ChnData_t *pChnData)
{
    return HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, E_ISP_PIPE_MODULE_ROT);
}

int DRV_ISP_LdcConfig(u32 dev, u32 chn, ISP_LdcAttr_t stParam)
{
    ISP_ChnData_t *pChnData;
    ISP_InsideLdcParam_t stLdcParam = {0};

    pChnData = gp_ispModule->ispHwDev[dev]->pChnData[chn];
    if (pChnData == NULL)
    {
        ISP_ERR(747, "chn%d of dev%d has not been created\n", chn, dev);
        return -1;
    }
    CamOsMemcpy(&stLdcParam, &stParam, sizeof(ISP_InsideLdcParam_t));
    CamOsMemcpy(&pChnData->ldcData.ldcInfo, &stLdcParam, sizeof(ISP_InsideLdcParam_t));
    pChnData->ldcData.ldcInfo.cropLeft = stParam.cropLeft;
    pChnData->ldcData.ldcInfo.cropRight = stParam.cropRight;
    return 0;
}

int DRV_ISP_LdcInit(ISP_ChnData_t *pChnData)
{
    u32 dev;
    bool enable;

    dev = pChnData->dev;
    enable = pChnData->ldcData.enable;
    if (pChnData->ldcData.ldcInfo.privData == NULL)
    {
        HAL_ISP_InsideLdcSetEn(gp_ispModule->ispHwDev[dev]->halHnd, false);
    }
    if (enable)
    {
        HAL_ISP_InsideLdcSetParam(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->ldcData.ldcInfo.param);
        HAL_ISP_InsideLdcSetSize(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->ldcData.ldcInfo);
        HAL_ISP_InsideLdcSetCrop(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->ldcData.ldcInfo);
    }
    HAL_ISP_InsideLdcSetEn(gp_ispModule->ispHwDev[dev]->halHnd, enable);
    return 0;
}

int DRV_ISP_LdcDeInit(ISP_ChnData_t *pChnData)
{
    if (pChnData->ldcData.ldcInfo.privData == NULL)
    {
        return -1;
    }
    HAL_ISP_InsideLdcSetEn(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, false);
    return 0;
}

int DRV_ISP_Y2bInit(ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_Y2bDeInit(ISP_ChnData_t *pChnData)
{
    return 0;
}

int DRV_ISP_WdrInit(ISP_ChnData_t *pChnData, u32 actIdx)
{
    return 0;
}

int DRV_ISP_WdrConfig(ISP_ChnData_t *pChnData, u32 actIdx)
{
    MI_IPU_FRAME_TYPE_e frameType;
    u32 dev;
    bool firstFrame;
    ISP_AiTensorAddr_t *pTensorAddr;
    u32 ret;
    ISP_WdrData_t *pWdrData;
    ISP_WdrDmaAddr_t dmaAddr;

    dev = pChnData->dev;
    memset(&dmaAddr, 0, sizeof(dmaAddr));
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_INFO))
    {
        ISP_INF(883, "[ch=%d]wdr_en=%u, mode=%d, ring=%d, iqactId=%u, frameRecord=%u", pChnData->chn, pChnData->iqData.tIqShdPerFrm[actIdx].isp_wdr0_cfg.reg_wdr_en, pChnData->wdrData.mode, pChnData->wdrData.ringMode, actIdx, pChnData->wdrData.frameRecord);
    }
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_WDR, -1, false);
    if (!pChnData->wdrData.enable)
    {
        ret = HAL_ISP_WdrSetEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
        ret |= HAL_ISP_WdrDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, &dmaAddr, false);
    }
    else
    {
        firstFrame = (pChnData->actFlag & E_ISP_PIPE_ACTION_WDR_1ST_RESET) != 0;
        if (firstFrame)
        {
            HAL_ISP_WdrTrig1stFrame(gp_ispModule->ispHwDev[dev]->halHnd);
        }
        pWdrData = &pChnData->wdrData;
        ret = HAL_ISP_WdrSetCtrlReg(gp_ispModule->ispHwDev[dev]->halHnd, pWdrData, firstFrame);
        pTensorAddr = DRV_ISP_AiWdrGetTsAddr(pChnData);
        ret |= HAL_ISP_WdrBufProfile(pWdrData, pChnData->swapIdx, &dmaAddr, pTensorAddr);
        ret |= HAL_ISP_WdrDmaConfig(gp_ispModule->ispHwDev[dev]->halHnd, pWdrData, &dmaAddr, pChnData->iqData.tIqShdPerFrm + actIdx);
        ret |= HAL_ISP_WdrSetEnable(gp_ispModule->ispHwDev[dev]->halHnd, true);
        ret |= HAL_ISP_WdrDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, &dmaAddr, true);
        if (pChnData->wdrData.mode == E_ISP_WDR_MODE_AI)
        {
            if (pChnData->wdrData.aiWdrType & E_ISP_AI_WDR_TYPE_BG2)
            {
                DRV_ISP_AiWdrSetSigmaMap(pChnData);
            }
            if (pChnData->wdrData.frameRecord != 0)
            {
                frameType = pChnData->wdrData.frameRecord;
                if (frameType != E_IPU_FRAME_TYPE_FIRST && frameType != E_IPU_FRAME_TYPE_SECOND)
                {
                    frameType = E_IPU_FRAME_TYPE_NORMAL;
                }
                if (DRV_ISP_AiInvokeCmdq(pChnData, pChnData->wdrData.ipuChn, &pChnData->wdrData.aiwdrTsAddr, pChnData->chn, frameType, false, NULL, gp_ispModule->ispHwDev[dev]->pCurCmdqHnd) != 0)
                {
                    DRV_ISP_AiWdrRestart(pChnData);
                    ret = -1;
                }
            }
        }
    }
    DRV_ISP_SetModuleMcgGate(dev, E_ISP_PIPE_MODULE_WDR, -1, true);
    return ret;
}

int DRV_ISP_WdrDeInit(ISP_ChnData_t *pChnData)
{
    u32 dev;

    dev = pChnData->dev;
    HAL_ISP_WdrSetEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
    HAL_ISP_WdrDmaEnable(gp_ispModule->ispHwDev[dev]->halHnd, NULL, false);
    return 0;
}

int DRV_ISP_WdrModeChange(ISP_ChnData_t *pChnData)
{
    u8 frameRecord;
    u8 mode;
    u8 targetMode;
    bool wdrEnStatus;

    wdrEnStatus = HAL_ISP_GetWdrEnStatus(&pChnData->iqData, pChnData->iqData.excutePerFrmActIdx);
    if (!pChnData->wdrData.enable)
    {
        if (wdrEnStatus)
        {
            pChnData->wdrData.enable = !DRV_ISP_IsYuvType(pChnData->inData.format);
        }
    }
    else if (!wdrEnStatus)
    {
        pChnData->wdrData.enable = false;
        pChnData->wdrData.modeChange = true;
        pChnData->wdrData.frameRecord = 0;
        if (pChnData->wdrData.aiWdrType != 0)
        {
            pChnData->wdrData.mode = E_ISP_WDR_MODE_NODELAY2;
            pChnData->wdrData.preMode = E_ISP_WDR_MODE_OFF;
        }
    }
    if ((s16)(pChnData->wdrData.enable | ((u32)pChnData->wdrData.modeChange << 8)) != 257)
    {
        return 0;
    }
    frameRecord = pChnData->wdrData.frameRecord;
    if (frameRecord < 3)
    {
        pChnData->wdrData.frameRecord = frameRecord + 1;
        return 0;
    }
    mode = pChnData->wdrData.mode;
    pChnData->wdrData.modeChange = false;
    targetMode = pChnData->wdrData.targetMode;
    pChnData->wdrData.preMode = mode;
    if (mode != targetMode)
    {
        pChnData->wdrData.mode = targetMode;
        pChnData->wdrData.frameRecord = 1;
        pChnData->wdrData.modeChange = true;
    }
    return 0;
}
