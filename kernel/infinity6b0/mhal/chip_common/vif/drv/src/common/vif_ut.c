#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../inc/drv_vif_file_io.h"
#include "../../../hal/infinity6b0/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../pub/mhal_vif.h"
#include "../../inc/drv_vif_mem_alloc.h"
#include "../../../hal/infinity6b0/pub/hal_vif.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/vif_log.h"

void DrvVifUt(const char *pCmdStr);

void DrvVifUt(const char *pCmdStr)
{
    static unsigned long long u64BufMiuAddrs[9];
    char cmd[32];

    CamOsPrintf("[%s] , arg=%s\n",__FUNCTION__,pCmdStr);
    sscanf(pCmdStr,"%s",cmd);
    if (strcmp(cmd,"devcfg") == 0)
    {
        u32 u32Dev, u32IntfMode, u32WorkMode, u32HDR, u32PinPol;
        MHal_VIF_DevCfg_t tDevAttr;

        sscanf(pCmdStr,"%s %u %u %u %u %u",cmd,&u32Dev,&u32IntfMode,&u32WorkMode,&u32HDR,&u32PinPol);
        CamOsPrintf("Dev=%u, Intf=%u, WorkMode=%u, HDR=%u\n",u32Dev,u32IntfMode,u32WorkMode,u32HDR);
        memset(&tDevAttr,0,sizeof(tDevAttr));
        tDevAttr.eIntfMode = u32IntfMode;
        tDevAttr.eWorkMode = u32WorkMode;
        tDevAttr.eHDRMode = u32HDR;
        tDevAttr.tSyncAttr.eHsyncPolarity = u32PinPol & 1;
        tDevAttr.tSyncAttr.eVsyncPolarity = (u32PinPol >> 1) & 1;
        tDevAttr.tSyncAttr.ePclkPolarity = (u32PinPol >> 2) & 1;
        MHal_VIF_DevSetConfig(u32Dev,&tDevAttr,NULL);
    }
    else if (strcmp(cmd,"deven") == 0)
    {
        u32 u32Dev, bEn;

        sscanf(pCmdStr,"%s %u %u",cmd,&u32Dev,&bEn);
        CamOsPrintf("Dev=%u, En=%u\n",u32Dev,bEn);
        if (bEn)
            MHal_VIF_DevEnable(u32Dev);
        else
            MHal_VIF_DevDisable(u32Dev);
    }
    else if (strcmp(cmd,"chncfg") == 0)
    {
        u32 u32Chn, u32PxelFmt, u32DataPrec, u32CropX, u32CropY, u32CropW, u32CropH;
        MHal_VIF_ChnCfg_t tChnCfg;

        sscanf(pCmdStr,"%s %u %u %u %u %u %u %u",cmd,&u32Chn,&u32PxelFmt,&u32DataPrec,&u32CropX,&u32CropY,&u32CropW,&u32CropH);
        CamOsPrintf("Chn=%u, PixFmt=%u, DataPrc=%u, CropX=%u, CropY=%u, CropW=%u, CropH=%u\n",u32Chn,u32PxelFmt,u32DataPrec,u32CropX,u32CropY,u32CropW,u32CropH);
        memset(&tChnCfg,0,sizeof(tChnCfg));
        tChnCfg.ePixFormat = u32PxelFmt + 0x28;
        tChnCfg.eDataPrec = (u32DataPrec - 8) >> 1;
        tChnCfg.stCapRect.u16X = u32CropX;
        tChnCfg.stCapRect.u16Y = u32CropY;
        tChnCfg.stCapRect.u16Width = u32CropW;
        tChnCfg.stCapRect.u16Height = u32CropH;
        MHal_VIF_ChnSetConfig(u32Chn,&tChnCfg);
    }
    else if (strcmp(cmd,"chnen") == 0)
    {
        u32 u32Chn, bEn;

        sscanf(pCmdStr,"%s %u %u",cmd,&u32Chn,&bEn);
        CamOsPrintf("Chn=%u, En=%u\n",u32Chn,bEn);
        if (bEn)
            MHal_VIF_ChnEnable(u32Chn);
        else
            MHal_VIF_ChnDisable(u32Chn);
    }
    else if (strcmp(cmd,"qframe") == 0)
    {
        static int nBufID;
        u32 u32Chn, u32ImgW, u32ImgH, u32PxelFmt, u32DataPrec;
        char BufName[16];
        void *pVirt, *pPhys, *pMiu;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr,"%s %u %u %u %u %u",cmd,&u32Chn,&u32PxelFmt,&u32DataPrec,&u32ImgW,&u32ImgH);
        CamOsPrintf("Chn=%u, BufSize=%d\n",u32Chn,u32ImgW * u32ImgH * 2);
        sprintf(BufName,"WDMA%d",nBufID++);
        if (CamOsDirectMemAlloc(BufName,u32ImgW * u32ImgH * 2,&pVirt,&pPhys,&pMiu) != 0)
        {
            CamOsPrintf("Failed to allocate dma buffer.\n");
            goto VIF_WRITE_EXIT;
        }
        memset(&tBuf,0,sizeof(tBuf));
        tBuf.u64PhyAddr[0] = (u32)CamOsDirectMemPhysToMiu(pPhys);
        tBuf.ePixelFormat = u32PxelFmt + 0x28;
        tBuf.eDataPrec = (u32DataPrec - 8) >> 1;
        tBuf.nCropX = 0;
        tBuf.nCropY = 0;
        tBuf.nCropW = u32ImgW;
        tBuf.nCropH = u32ImgH;
        tBuf.u32Stride[0] = u32ImgW * 2;
        if (DrvVif_GetHdrMode(u32Chn << 2) != E_MHAL_HDR_TYPE_OFF)
            tBuf.nCropH = tBuf.nCropH << 1;
        MHal_VIF_QueueFrameBuffer(u32Chn,0,&tBuf);
    }
    else if (strcmp(cmd,"dqframe") == 0)
    {
        void *pVirt;
        u32 u32Chn;
        u32 u32NumFrame = 0;
        char FilePathName[64];
        MHal_VIF_RingBufElm_t tBuf;
        VIF_FILE_HANDLE pFd;

        sscanf(pCmdStr,"%s %d %s",cmd,&u32Chn,FilePathName);
        CamOsPrintf("Chn=%u, File=%s\n",u32Chn,FilePathName);
        MHal_VIF_QueryFrames(u32Chn,0,&u32NumFrame);
        if (u32NumFrame)
        {
            MHal_VIF_DequeueFrameBuffer(u32Chn,0,&tBuf);
            CamOsPrintf("Dequeue frame addr 0x%X\n",(u32)tBuf.u64PhyAddr[0]);
            pVirt = CamOsDirectMemPhysToVirt(CamOsDirectMemMiuToPhys((void *)(u32)tBuf.u64PhyAddr[0]));
            pFd = VifFileOpen(FilePathName);
            if (pFd)
            {
                VifFileWrite(pFd,pVirt,tBuf.nCropW * tBuf.nCropH * 2);
                VifFileClose(pFd);
            }
            CamOsDirectMemRelease(pVirt,tBuf.nCropW * tBuf.nCropH * 2);
        }
        else
            CamOsPrintf("No frame available.\n");
    }
    else if (strcmp(cmd,"qframe_cus_buf") == 0)
    {
        u32 u32Chn, u32ImgW, u32ImgH, u32PxelFmt, u32DataPrec, u32Phys;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr,"%s %u %u %u %u %u %x",cmd,&u32Chn,&u32PxelFmt,&u32DataPrec,&u32ImgW,&u32ImgH,&u32Phys);
        CamOsPrintf("Chn=%u, BufSize=%d\n",u32Chn,u32ImgW * u32ImgH * 2);
        memset(&tBuf,0,sizeof(tBuf));
        tBuf.u64PhyAddr[0] = (u32)CamOsDirectMemPhysToMiu((void *)u32Phys);
        tBuf.ePixelFormat = u32PxelFmt + 0x28;
        tBuf.eDataPrec = (u32DataPrec - 8) >> 1;
        tBuf.nCropX = 0;
        tBuf.nCropY = 0;
        tBuf.nCropW = u32ImgW;
        tBuf.nCropH = u32ImgH;
        tBuf.u32Stride[0] = u32ImgW * 2;
        MHal_VIF_QueueFrameBuffer(u32Chn,0,&tBuf);
    }
    else if (strcmp(cmd,"dqframe_cus_buf") == 0)
    {
        u32 u32Chn;
        u32 u32NumFrame = 0;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr,"%s %d",cmd,&u32Chn);
        CamOsPrintf("dequeue buf Chn=%u \n",u32Chn);
        MHal_VIF_QueryFrames(u32Chn,0,&u32NumFrame);
        if (u32NumFrame)
        {
            MHal_VIF_DequeueFrameBuffer(u32Chn,0,&tBuf);
            CamOsPrintf("Dequeue frame addr 0x%X\n",(u32)tBuf.u64PhyAddr[0]);
        }
        else
            CamOsPrintf("No frame available.\n");
    }
    else if (strcmp(cmd,"alloc_buf") == 0)
    {
        u8 BufName[16];
        MS_PHYADDR u64BufAddr = 0;
        MHalAllocPhyMem_t tAlloc;
        u32 u32Id;
        u32 u32BufSize = 0;

        sscanf(pCmdStr,"%s %d %X",cmd,&u32Id,&u32BufSize);
        CamOsPrintf("ID=%u, Size=0x%X\n",u32Id,u32BufSize);
        if (u32Id >= 9)
        {
            CamOsPrintf("Invalid BufID.\n");
            goto VIF_WRITE_EXIT;
        }
        if (u64BufMiuAddrs[u32Id])
        {
            CamOsPrintf("BufID %d exist, MiuAddr=0x%llX\n",u32Id,u64BufMiuAddrs[u32Id]);
            goto VIF_WRITE_EXIT;
        }
        DrvVifGetSysMemAlloc(&tAlloc);
        sprintf((char *)BufName,"VifBuf%d",u32Id);
        tAlloc.alloc(BufName,u32BufSize,&u64BufAddr);
        u64BufMiuAddrs[u32Id] = u64BufAddr;
        CamOsPrintf("Allocated a BufID=%d MiuAddr=0x%llX\n",u32Id,u64BufAddr);
    }
    else if (strcmp(cmd,"free_buf") == 0)
    {
        MHalAllocPhyMem_t tAlloc;
        u32 u32Id;

        sscanf(pCmdStr,"%s %d",cmd,&u32Id);
        if (u32Id >= 9)
        {
            CamOsPrintf("Invalid BufID.\n");
            goto VIF_WRITE_EXIT;
        }
        if (u64BufMiuAddrs[u32Id])
        {
            DrvVifGetSysMemAlloc(&tAlloc);
            tAlloc.free(u64BufMiuAddrs[u32Id]);
            u64BufMiuAddrs[u32Id] = 0;
            CamOsPrintf("Free BufID=%d MiuAddr=0x%llX\n",u32Id,u64BufMiuAddrs[u32Id]);
        }
    }
    else if (strcmp(cmd,"qframe_buf") == 0)
    {
        u32 u32Chn, u32ImgW, u32ImgH, u32PxelFmt, u32DataPrec, u32BufId;
        MHal_VIF_RingBufElm_t tBuf;

        sscanf(pCmdStr,"%s %u %u %u %u %u %d",cmd,&u32Chn,&u32PxelFmt,&u32DataPrec,&u32ImgW,&u32ImgH,&u32BufId);
        CamOsPrintf("Chn=%u, BufSize=%d, BufID=%d\n",u32Chn,u32ImgW * u32ImgH * 2,u32BufId);
        if (u32BufId >= 9)
        {
            CamOsPrintf("Invalid BufID.\n");
            goto VIF_WRITE_EXIT;
        }
        if (u64BufMiuAddrs[u32BufId])
        {
            memset(&tBuf,0,sizeof(tBuf));
            tBuf.u64PhyAddr[0] = (u32)u64BufMiuAddrs[u32BufId];
            tBuf.ePixelFormat = u32PxelFmt + 0x28;
            tBuf.eDataPrec = (u32DataPrec - 8) >> 1;
            tBuf.nCropX = 0;
            tBuf.nCropY = 0;
            tBuf.nCropW = u32ImgW;
            tBuf.nCropH = u32ImgH;
            tBuf.u32Stride[0] = u32ImgW * 2;
            MHal_VIF_QueueFrameBuffer(u32Chn,0,&tBuf);
        }
    }
    else if (strcmp(cmd,"mask") == 0)
    {
        u32 u32Chn, bMask;

        sscanf(pCmdStr,"%s %u %u",cmd,&u32Chn,&bMask);
        CamOsPrintf("Chn=%u, mask=%u\n",u32Chn,bMask);
        MHal_VIF_InputMask(u32Chn,bMask);
    }
    else if (strcmp(cmd,"autotest") == 0)
    {
        u32 uData;
        u32 u32Chn;
        int s32FpsX1000;
        VifIntInfo_t tInts;
        HalVifInfo_t tHalInfo;
        char sOutputFileName[32];
        char *pReport = CamOsMemAlloc(0x400);
        char *pWptr = pReport;
        VIF_FILE_HANDLE pFd;

        sscanf(pCmdStr,"%s %u %s %d",cmd,&u32Chn,sOutputFileName,&s32FpsX1000);
        CamOsPrintf("Chn=%u, OutputFile=%s\n",u32Chn,sOutputFileName);
        DrvVif_IntGet(u32Chn,&tInts);
        uData = tInts.u32RisingCnt;
        CamOsMsSleep(1000);
        DrvVif_IntGet(u32Chn,&tInts);
        pWptr += CamOsSnprintf(pWptr,0x400 - (pWptr - pReport),"Test FrameStart interrupt@FPS%d %s\n",s32FpsX1000 / 1000,tInts.u32RisingCnt != uData ? "PASS" : "FAIL");
        pWptr += CamOsSnprintf(pWptr,0x400 - (pWptr - pReport),"Check frame accuracy @Fps%d %s\n",s32FpsX1000 / 1000,
                               abs((int)(1000000000 / s32FpsX1000 - tInts.u32FrameIntervalNs / 1000)) < 300 ? "PASS" : "FAIL");
        HalVif_GetInfo(u32Chn,&tHalInfo);
        pWptr += CamOsSnprintf(pWptr,0x400 - (pWptr - pReport),"Check input image dimension @FPS%d %s\n",s32FpsX1000 / 1000,
                               (tHalInfo.nRecvW >= tHalInfo.nCropW && tHalInfo.nRecvH >= tHalInfo.nCropH) ? "PASS" : "FAIL");
        pFd = VifFileOpen(sOutputFileName);
        if (pFd)
        {
            VifFileWrite(pFd,(u8 *)pReport,pWptr - pReport);
            VifFileClose(pFd);
        }
        if (pReport)
            CamOsMemRelease(pReport);
    }
VIF_WRITE_EXIT:
    return;
}
