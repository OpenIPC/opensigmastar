#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/mercury6/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../pub/mhal_vif.h"
#include "../../../hal/mercury6/pub/hal_vif.h"
#include "../../inc/drv_vif_file_io.h"
#include "../../inc/drv_vif_mem_alloc.h"
#include "../../inc/vif_log.h"

void DrvVifUt(const char *pCmdStr)
{
    static u64 u64BufMiuAddrs[9];
    char cmd[32];

    CamOsPrintf("[%s] , arg=%s\n", __FUNCTION__, pCmdStr);

    sscanf(pCmdStr, "%s", cmd);

    if (strcmp(cmd, "groupcfg") == 0)
    {
        u32 u32Group;
        u32 u32IntfMode;
        u32 u32MultiplexMode;
        u32 u32HDR;
        u32 u32ClkEdge;
        u32 u32PinPol;
        MHal_VIF_GroupCfg_t tGroupAttr;

        sscanf(pCmdStr, "%s %u %u %u %u %u %u", cmd, &u32Group, &u32IntfMode, &u32MultiplexMode, &u32HDR, &u32ClkEdge,
               &u32PinPol);

        CamOsPrintf("Group=%u, Intf=%u, Multiplexing=%u, HDR=%u, ClkEdge=%u, PinPol=%u\n", u32Group, u32IntfMode,
                    u32MultiplexMode, u32HDR, u32ClkEdge, u32PinPol);

        memset(&tGroupAttr, 0, sizeof(tGroupAttr));
        tGroupAttr.eIntfMode = u32IntfMode;
        tGroupAttr.eMultiplexMode = u32MultiplexMode;
        tGroupAttr.eHDRMode = u32HDR;
        tGroupAttr.eClkEdge = u32ClkEdge;
        tGroupAttr.tSyncAttr.eHsyncPolarity = u32PinPol & 0x1;
        tGroupAttr.tSyncAttr.eVsyncPolarity = (u32PinPol >> 1) & 0x1;
        tGroupAttr.tSyncAttr.ePclkPolarity = (u32PinPol >> 2) & 0x1;

        MHal_VIF_GroupSetConfig(u32Group, &tGroupAttr, NULL);
        return;
    }

    if (strcmp(cmd, "mclk_ext") == 0)
    {
        u32 u32Group;
        MHal_VIF_MclkSource_e Mclk_ext = E_MHAL_MCLK_27MHZ;

        sscanf(pCmdStr, "%s %u ", cmd, &u32Group);

        CamOsPrintf("Group=%u\n", u32Group);

        MHal_VIF_SetMclk(u32Group, Mclk_ext);
    }

    if (strcmp(cmd, "groupen") == 0)
    {
        u32 u32Group;
        u32 bEn;

        sscanf(pCmdStr, "%s %u %u", cmd, &u32Group, &bEn);

        CamOsPrintf("Dev=%u, En=%u\n", u32Group, bEn);

        if (bEn)
            MHal_VIF_GroupEnable(u32Group);
        else
            MHal_VIF_GroupDisable(u32Group);
    }
    else if (strcmp(cmd, "devcfg") == 0)
    {
        u32 u32Dev;
        u32 u32PxelFmt;
        u32 u32DataPrec;
        u32 u32CropX;
        u32 u32CropY;
        u32 u32CropW;
        u32 u32CropH;
        MHal_VIF_DevCfg_t tDevCfg;

        sscanf(pCmdStr, "%s %u %u %u %u %u %u %u", cmd, &u32Dev, &u32PxelFmt, &u32DataPrec, &u32CropX, &u32CropY,
               &u32CropW, &u32CropH);

        CamOsPrintf("Dev=%u, PixFmt=%u, DataPrc=%u, CropX=%u, CropY=%u, CropW=%u, CropH=%u\n", u32Dev, u32PxelFmt,
                    u32DataPrec, u32CropX, u32CropY, u32CropW, u32CropH);

        memset(&tDevCfg, 0, sizeof(tDevCfg));
        tDevCfg.ePixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG + u32PxelFmt;
        tDevCfg.eDataPrec = (u32DataPrec - 8) >> 1;
        tDevCfg.stCapRect.u16X = u32CropX;
        tDevCfg.stCapRect.u16Y = u32CropY;
        tDevCfg.stCapRect.u16Width = u32CropW;
        tDevCfg.stCapRect.u16Height = u32CropH;

        MHal_VIF_DevSetConfig(u32Dev, &tDevCfg);
    }
    else if (strcmp(cmd, "deven") == 0)
    {
        u32 u32Dev;
        u32 bEn;

        sscanf(pCmdStr, "%s %u %u", cmd, &u32Dev, &bEn);

        CamOsPrintf("Dev=%u, En=%u\n", u32Dev, bEn);

        if (bEn)
            MHal_VIF_DevEnable(u32Dev);
        else
            MHal_VIF_DevDisable(u32Dev);
    }
    else if (strcmp(cmd, "pipecfg") == 0)
    {
        u32 u32Dev;
        u32 u32pipe;
        u32 u32PipeEnable;
        u32 u32H_DNSample_EN;
        MHal_VIF_PipeCfg_t tPipeCfg;

        sscanf(pCmdStr, "%s %u %u %u %u", cmd, &u32Dev, &u32pipe, &u32PipeEnable, &u32H_DNSample_EN);

        CamOsPrintf("Dev=%u, Pipe=%u, PipeEnable=%u, DNSample_EN=%u\n", u32Dev, u32pipe, u32PipeEnable,
                    u32H_DNSample_EN);

        tPipeCfg.u32PipeEnable = u32PipeEnable;
        tPipeCfg.u32H_DNSample_EN = u32H_DNSample_EN;

        MHal_VIF_PipeSetConfig(u32Dev, u32pipe, &tPipeCfg);
    }
    else if (strcmp(cmd, "portcfg") == 0)
    {
        u32 u32pipe;
        u32 u32port;
        u32 u32Port_EN;
        u32 u32OutPixFormat;
        u32 u32DmaFbcEnable;
        u32 u32Crop_x;
        u32 u32Crop_y;
        u32 u32Crop_width;
        u32 u32Crop_height;
        u32 u32OutputWidth;
        u32 u32OutputHeight;
        u32 u32VifPipeWorkMode;
        MHal_VIF_PortCfg_t tPortCfg;

        sscanf(pCmdStr, "%s %u %u %u %u %u %u %u %u %u %u %u %u", cmd, &u32pipe, &u32port, &u32Port_EN,
               &u32OutPixFormat, &u32DmaFbcEnable, &u32Crop_x, &u32Crop_y, &u32Crop_width, &u32Crop_height,
               &u32VifPipeWorkMode, &u32OutputWidth, &u32OutputHeight);

        CamOsPrintf("pipe=%u, port=%u, Port_EN=%u, OutPixFormat=%u, DmaFbcEnable=%u, Crop_x=%d, Crop_y=%u, "
                    "Crop_width=%u, Crop_height=%u, VifPipeWorkMode=%u, Output_W=%u, Output_H=%u\n",
                    u32pipe, u32port, u32Port_EN, u32OutPixFormat, u32DmaFbcEnable, u32Crop_x, u32Crop_y,
                    u32Crop_width, u32Crop_height, u32VifPipeWorkMode, u32OutputWidth, u32OutputHeight);

        memset(&tPortCfg, 0, sizeof(tPortCfg));
        tPortCfg.u32Port_EN = u32Port_EN;
        switch (u32OutPixFormat)
        {
            case 1:
                tPortCfg.eOutPixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
                break;
            case 2:
                tPortCfg.eOutPixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
                break;
            case 3:
                tPortCfg.eOutPixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
                break;
            case 4:
                tPortCfg.eOutPixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
                break;
            default:
                break;
        }
        tPortCfg.u32DmaFbcEnable = u32DmaFbcEnable;

        tPortCfg.stInputCropWind.u16X = u32Crop_x;
        tPortCfg.stInputCropWind.u16Y = u32Crop_y;
        tPortCfg.stInputCropWind.u16Width = u32Crop_width;
        tPortCfg.stInputCropWind.u16Height = u32Crop_height;
        if (u32port)
        {
            tPortCfg.u32OutputWidth = u32OutputWidth;
            tPortCfg.u32OutputHeight = u32OutputHeight;
        }

        tPortCfg.eWorkMode = u32VifPipeWorkMode;
        MHal_VIF_PortSetConfig(u32pipe, u32port, &tPortCfg);
    }
    else if (strcmp(cmd, "qframe") == 0)
    {
        static int nBufID = 0;
        u32 u32Dev;
        u32 u32Group;
        char BufName[16];
        u32 u32ImgW;
        u32 u32ImgH;
        u32 u32PxelFmt;
        u32 u32DataPrec;
        void *pVirt;
        void *pPhys;
        void *pMiu;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr, "%s %u %u %u %u %u", cmd, &u32Dev, &u32PxelFmt, &u32DataPrec, &u32ImgW, &u32ImgH);
        CamOsPrintf("Dev=%u, BufSize=%d\n", u32Dev, u32ImgW * u32ImgH * 2);

        sprintf(BufName, "WDMA%d", nBufID++);
        if (CamOsDirectMemAlloc(BufName, u32ImgW * u32ImgH * 2, &pVirt, &pPhys, &pMiu))
        {
            CamOsPrintf("Failed to allocate dma buffer.\n");
            return;
        }

        memset(&tBuf, 0, sizeof(tBuf));
        tBuf.u64PhyAddr[0] = (u32)CamOsDirectMemPhysToMiu(pPhys);
        tBuf.ePixelFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG + u32PxelFmt;
        tBuf.eDataPrec = (u32DataPrec - 8) >> 1;
        tBuf.u32Stride[0] = u32ImgW * 2;
        tBuf.nCropX = 0;
        tBuf.nCropY = 0;
        tBuf.nCropW = u32ImgW;
        tBuf.nCropH = u32ImgH;

        if (HalVif_DevID2GroupID(u32Dev, &u32Group))
            return;

        if (DrvVif_GetHdrMode(u32Group) != E_MHAL_HDR_TYPE_OFF)
        {
            tBuf.nCropH = tBuf.nCropH * 2;
        }

        MHal_VIF_QueueFrameBuffer(u32Dev, 0, &tBuf);
    }
    else if (strcmp(cmd, "dqframe") == 0)
    {
        void *pVirt;
        u32 u32Dev;
        u32 u32NumFrame = 0;
        char FilePathName[64];
        MHal_VIF_RingBufElm_t tBuf;
        VIF_FILE_HANDLE pFd;

        sscanf(pCmdStr, "%s %d %s", cmd, &u32Dev, FilePathName);
        CamOsPrintf("Dev=%u, File=%s\n", u32Dev, FilePathName);

        MHal_VIF_QueryFrames(u32Dev, 0, &u32NumFrame);
        if (!u32NumFrame)
        {
            CamOsPrintf("No frame available.\n");
            return;
        }

        MHal_VIF_DequeueFrameBuffer(u32Dev, 0, &tBuf);
        CamOsPrintf("Dequeue frame addr 0x%X\n", (u32)tBuf.u64PhyAddr[0]);

        pVirt = CamOsDirectMemPhysToVirt(CamOsDirectMemMiuToPhys((void *)(u32)tBuf.u64PhyAddr[0]));
        pFd = VifFileOpen(FilePathName);
        if (pFd)
        {
            VifFileWrite(pFd, (unsigned char *)pVirt, tBuf.nCropW * tBuf.nCropH * 2);
            VifFileClose(pFd);
        }
        CamOsDirectMemRelease(pVirt, tBuf.nCropW * tBuf.nCropH * 2);
    }
    else if (strcmp(cmd, "qframe_cus_buf") == 0)
    {
        u32 u32Dev;
        u32 u32ImgW;
        u32 u32ImgH;
        u32 u32PxelFmt;
        u32 u32DataPrec;
        u32 u32Phys;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr, "%s %u %u %u %u %u %x", cmd, &u32Dev, &u32PxelFmt, &u32DataPrec, &u32ImgW, &u32ImgH,
               &u32Phys);
        CamOsPrintf("Dev=%u, BufSize=%d\n", u32Dev, u32ImgW * u32ImgH * 2);

        memset(&tBuf, 0, sizeof(tBuf));
        tBuf.u64PhyAddr[0] = (u32)CamOsDirectMemPhysToMiu((void *)u32Phys);
        tBuf.ePixelFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG + u32PxelFmt;
        tBuf.eDataPrec = (u32DataPrec - 8) >> 1;
        tBuf.u32Stride[0] = u32ImgW * 2;
        tBuf.nCropX = 0;
        tBuf.nCropY = 0;
        tBuf.nCropW = u32ImgW;
        tBuf.nCropH = u32ImgH;

        MHal_VIF_QueueFrameBuffer(u32Dev, 0, &tBuf);
    }
    else if (strcmp(cmd, "dqframe_cus_buf") == 0)
    {
        u32 u32Dev;
        u32 u32NumFrame = 0;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr, "%s %d", cmd, &u32Dev);
        CamOsPrintf("dequeue buf Dev=%u \n", u32Dev);

        MHal_VIF_QueryFrames(u32Dev, 0, &u32NumFrame);
        if (!u32NumFrame)
        {
            CamOsPrintf("No frame available.\n");
            return;
        }

        MHal_VIF_DequeueFrameBuffer(u32Dev, 0, &tBuf);
        CamOsPrintf("Dequeue frame addr 0x%X\n", (u32)tBuf.u64PhyAddr[0]);
    }
    else if (strcmp(cmd, "alloc_buf") == 0)
    {
        u8 BufName[16];
        MS_PHYADDR u64BufAddr = 0;
        MHalAllocPhyMem_t tAlloc;
        u32 u32Id;
        u32 u32BufSize = 0;

        sscanf(pCmdStr, "%s %d %X", cmd, &u32Id, &u32BufSize);
        CamOsPrintf("ID=%u, Size=0x%X\n", u32Id, u32BufSize);

        if (u32Id >= 9)
        {
            CamOsPrintf("Invalid BufID.\n");
            return;
        }

        if (u64BufMiuAddrs[u32Id])
        {
            CamOsPrintf("BufID %d exist, MiuAddr=0x%llX\n", u32Id, u64BufMiuAddrs[u32Id]);
            return;
        }

        DrvVifGetSysMemAlloc(&tAlloc);

        sprintf((char *)BufName, "VifBuf%d", u32Id);

        u64BufMiuAddrs[u32Id] = u64BufAddr;

        CamOsPrintf("Allocated a BufID=%d MiuAddr=0x%llX\n", u32Id, u64BufMiuAddrs[u32Id]);
    }
    else if (strcmp(cmd, "free_buf") == 0)
    {
        MHalAllocPhyMem_t tAlloc;
        u32 u32Id;

        sscanf(pCmdStr, "%s %d", cmd, &u32Id);

        if (u32Id >= 9)
        {
            CamOsPrintf("Invalid BufID.\n");
            return;
        }

        if (!u64BufMiuAddrs[u32Id])
            return;

        DrvVifGetSysMemAlloc(&tAlloc);

        u64BufMiuAddrs[u32Id] = 0;

        CamOsPrintf("Free BufID=%d MiuAddr=0x%llX\n", u32Id, u64BufMiuAddrs[u32Id]);
    }
    else if (strcmp(cmd, "qframe_buf") == 0)
    {
        u32 u32Dev;
        u32 u32ImgW;
        u32 u32ImgH;
        u32 u32PxelFmt;
        u32 u32DataPrec;
        u32 u32BufId;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr, "%s %u %u %u %u %u %d", cmd, &u32Dev, &u32PxelFmt, &u32DataPrec, &u32ImgW, &u32ImgH,
               &u32BufId);
        CamOsPrintf("Dev=%u, BufSize=%d, BufID=%d\n", u32Dev, u32ImgW * u32ImgH * 2, u32BufId);

        if (u32BufId >= 9)
        {
            CamOsPrintf("Invalid BufID.\n");
            return;
        }

        if (!u64BufMiuAddrs[u32BufId])
            return;

        memset(&tBuf, 0, sizeof(tBuf));
        tBuf.u64PhyAddr[0] = (u32)u64BufMiuAddrs[u32BufId];
        tBuf.ePixelFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG + u32PxelFmt;
        tBuf.eDataPrec = (u32DataPrec - 8) >> 1;
        tBuf.u32Stride[0] = u32ImgW * 2;
        tBuf.nCropX = 0;
        tBuf.nCropY = 0;
        tBuf.nCropW = u32ImgW;
        tBuf.nCropH = u32ImgH;

        MHal_VIF_QueueFrameBuffer(u32Dev, 0, &tBuf);
    }
    else if (strcmp(cmd, "mask") == 0)
    {
        u32 u32Dev;
        u32 bMask;

        sscanf(pCmdStr, "%s %u %u", cmd, &u32Dev, &bMask);
        CamOsPrintf("Dev=%u, mask=%u\n", u32Dev, bMask);

        MHal_VIF_InputMask(u32Dev, bMask);
    }
    else if (strcmp(cmd, "autotest") == 0)
    {
        u32 uData;
        u32 u32Chn;
        s32 s32FpsX1000;
        VifIntInfo_t tInts;
        HalVifInfo_t tHalInfo;
        char sOutputFileName[32];
        char *pReport;
        char *pWptr;
        VIF_FILE_HANDLE pFd;

        pReport = CamOsMemAlloc(1024);
        pWptr = pReport;
        sscanf(pCmdStr, "%s %u %s %d", cmd, &u32Chn, sOutputFileName, &s32FpsX1000);
        CamOsPrintf("Chn=%u, OutputFile=%s\n", u32Chn, sOutputFileName);

        DrvVif_IntGet(u32Chn, &tInts);
        uData = tInts.u32RisingCnt;
        CamOsMsSleep(1000);
        DrvVif_IntGet(u32Chn, &tInts);

        pWptr += CamOsSnprintf(pWptr, 1024 - (pWptr - pReport), "Test FrameStart interrupt@FPS%d %s\n",
                               s32FpsX1000 / 1000, (tInts.u32RisingCnt != uData) ? "PASS" : "FAIL");

        pWptr += CamOsSnprintf(pWptr, 1024 - (pWptr - pReport), "Check frame accuracy @Fps%d %s\n",
                               s32FpsX1000 / 1000,
                               (abs(1000000000 / s32FpsX1000 - tInts.u32FrameIntervalNs / 1000) < 300) ? "PASS" : "FAIL");

        HalVif_GetInfo(u32Chn, &tHalInfo);
        pWptr += CamOsSnprintf(pWptr, 1024 - (pWptr - pReport), "Check input image dimension @FPS%d %s\n",
                               s32FpsX1000 / 1000,
                               (tHalInfo.nRecvW >= tHalInfo.nCropW && tHalInfo.nRecvH >= tHalInfo.nCropH) ? "PASS"
                                                                                                         : "FAIL");

        pFd = VifFileOpen(sOutputFileName);
        if (pFd)
        {
            VifFileWrite(pFd, (unsigned char *)pReport, pWptr - pReport);
            VifFileClose(pFd);
        }

        if (pReport)
            CamOsMemRelease(pReport);
    }
    else if (strcmp(cmd, "pdbg") == 0)
    {
        u32 uPipe;
        u32 bEn;

        sscanf(pCmdStr, "%s %u %u", cmd, &uPipe, &bEn);
        CamOsPrintf("Pipe=%u, En=%u\n", uPipe, bEn);

        VIFPipeDbgSetEn(uPipe, bEn);
    }
}
