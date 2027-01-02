#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/infinity6e/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../pub/mhal_vif.h"
#include "../../inc/drv_vif_file_io.h"
#include "../../inc/drv_vif_mem_alloc.h"
#include "../../pub/drv_isp_vif.h"
#include "../../../hal/infinity6e/pub/hal_vif.h"
#include "../../inc/vif_log.h"

void DrvVifUt(const char *pCmdStr);

void DrvVifUt(const char *pCmdStr)
{
    static int nBufID;
    static long long unsigned int u64BufMiuAddrs[9];
    int iVar1;
    u32 uVar2;
    char *pcVar4;
    MHalHDRType_e MVar5;
    void *pvVar6;
    u8 *puVar7;
    VIF_FILE_HANDLE pvVar8;
    ISP_DRV_HANDLE pvVar9;
    int iVar10;
    int iVar11;
    u8 *puVar12;
    u8 *puVar13;
    u8 *puVar14;
    MHal_VIF_IntfMode_e MVar15;
    int local_144;
    MHal_VIF_CHN local_140;
    MHal_VIF_CHN local_13c;
    MHal_VIF_DEV local_138;
    MHal_VIF_IntfMode_e local_134;
    void *pVirt;
    void *local_12c;
    void *pMiu;
    u64 u64MiuAddr;
    VifIntInfo_t tIntInfo;
    HalVifInfo_t tVifInfo;
    MHal_VIF_DevCfg_t tDevAttr;
    char cmd[32];
    char BufName[16];

    sscanf(pCmdStr,"%31s",cmd,0);
    if (strcmp(cmd,"devcfg") == 0)
    {
        sscanf(pCmdStr,"%31s %u %u %u %u %u",cmd,&local_138,&local_134,&pVirt,&local_12c,&pMiu);
        CamOsPrintf("Dev=%u, Intf=%u, WorkMode=%u, HDR=%u\n", local_138, local_134, pVirt, local_12c);
        memset(tDevAttr.au32CompMask,0,0x7c);
        tDevAttr.eIntfMode = local_134;
        tDevAttr.eWorkMode = (MHal_VIF_WorkMode_e)pVirt;
        tDevAttr.eHDRMode = (MHalHDRType_e)local_12c;
        tDevAttr.tSyncAttr.eHsyncPolarity = (u32)pMiu & E_MHAL_VIF_PIN_POLAR_NEG;
        tDevAttr.tSyncAttr.eVsyncPolarity = ((u32)pMiu & 3) >> 1;
        tDevAttr.tSyncAttr.ePclkPolarity = ((u32)pMiu & 7) >> 2;
        MHal_VIF_DevSetConfig(local_138,&tDevAttr,NULL);
        return;
    }
    if (strcmp(cmd,"deven") == 0)
    {
        sscanf(pCmdStr,"%31s %u %u",cmd,&pMiu,&tDevAttr);
        CamOsPrintf("Dev=%u, En=%u\n", pMiu, tDevAttr.eIntfMode);
        if (tDevAttr.eIntfMode != E_MHAL_VIF_MODE_BT656)
        {
            MHal_VIF_DevEnable((MHal_VIF_DEV)pMiu);
            return;
        }
        MHal_VIF_DevDisable((MHal_VIF_DEV)pMiu);
        return;
    }
    if (strcmp(cmd,"chncfg") == 0)
    {
        sscanf(pCmdStr,"%31s %u %u %u %u %u %u %u",cmd,&local_140,&local_13c,&local_138,&local_134,&pVirt, &local_12c,&pMiu);
        CamOsPrintf("Chn=%u, PixFmt=%u, DataPrc=%u, CropX=%u, CropY=%u, CropW=%u, CropH=%u\n", local_140, local_13c, local_138, local_134, pVirt, local_12c, pMiu);
        memset(&tDevAttr.eHDRMode,0,0x2c);
        tDevAttr.au32CompMask[1] = local_13c + 0x28;
        tDevAttr.eClkEdge = local_138 - 8U >> 1;
        tDevAttr.eIntfMode = (((u32)(u16)(*(u16 *)((char *)&pVirt + 0)) << 16) | (u16)((u16)local_134));
        tDevAttr.eWorkMode = (((u32)(u16)(*(u16 *)((char *)&pMiu + 0)) << 16) | (u16)(*(u16 *)((char *)&local_12c + 0)));
        MHal_VIF_ChnSetConfig(local_140,(MHal_VIF_ChnCfg_t *)&tDevAttr);
        return;
    }
    if (strcmp(cmd,"chnen") == 0)
    {
        sscanf(pCmdStr,"%31s %u %u",cmd,&pMiu,&tDevAttr);
        CamOsPrintf("Chn=%u, En=%u\n", pMiu, tDevAttr.eIntfMode);
        if (tDevAttr.eIntfMode != E_MHAL_VIF_MODE_BT656)
        {
            MHal_VIF_ChnEnable((MHal_VIF_CHN)pMiu);
            return;
        }
        MHal_VIF_ChnDisable((MHal_VIF_CHN)pMiu);
        return;
    }
    if (strcmp(cmd,"qframe") == 0)
    {
        sscanf(pCmdStr,"%31s %u %u %u %u %u",cmd,&local_144,&local_138,&local_134,&local_140,&local_13c);
        CamOsPrintf("Chn=%u, BufSize=%d\n", local_144, local_140 * local_13c * 2);
        sprintf(BufName, "WDMA%d", nBufID++);
        tDevAttr.eWorkMode = CamOsDirectMemAlloc(BufName,local_140 * local_13c * 2,&pVirt,&local_12c,&pMiu);
        if (tDevAttr.eWorkMode == E_MHAL_VIF_INPUT_DATA_UYVY)
        {
            memset(&tDevAttr,0,0x58);
            tDevAttr.eIntfMode = (MHal_VIF_IntfMode_e)CamOsDirectMemPhysToMiu(local_12c);
            tDevAttr.stSynCfg.stTimingBlank.u32HsyncHfb = local_138 + 0x28;
            tDevAttr.stSynCfg.stTimingBlank.u32HsyncAct = local_134 - 8 >> 1;
            *(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 0) = (u16)local_140;
            tDevAttr.as32AdChnId[2] = local_140 << 1;
            *(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 2) = (u16)local_13c;
            tDevAttr.eDataSeq = tDevAttr.eWorkMode;
            MVar5 = DrvVif_GetHdrMode(local_144 << 2);
            local_13c = local_144;
            if (MVar5 != E_MHAL_HDR_TYPE_OFF)
                *(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 2) = *(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 2) << 1;
            MHal_VIF_QueueFrameBuffer(local_13c,0,(MHal_VIF_RingBufElm_t *)&tDevAttr);
            return;
        }
        pcVar4 = "Failed to allocate dma buffer.\n";
        goto LAB_0004fb00;
    }
    pvVar6 = (void *)strcmp(cmd,"dqframe");
    if (pvVar6 == NULL)
    {
        pMiu = pvVar6;
        sscanf(pCmdStr,"%31s %d %15s",cmd,&local_12c,BufName);
        CamOsPrintf("Chn=%u, File=%s\n", local_12c, BufName);
        MHal_VIF_QueryFrames((MHal_VIF_CHN)local_12c,0,(MS_U32 *)&pMiu);
        if (pMiu != NULL)
        {
            MHal_VIF_DequeueFrameBuffer((MHal_VIF_CHN)local_12c,0,(MHal_VIF_RingBufElm_t *)&tDevAttr);
            CamOsPrintf("Dequeue frame addr 0x%X\n", tDevAttr.eIntfMode);
            pvVar6 = CamOsDirectMemMiuToPhys((void *)tDevAttr.eIntfMode);
            puVar7 = CamOsDirectMemPhysToVirt(pvVar6);
            pvVar8 = VifFileOpen(BufName);
            if (pvVar8 != (VIF_FILE_HANDLE)0x0)
            {
                VifFileWrite(pvVar8,puVar7, (u32)(u16)(u16)tDevAttr.stSynCfg.eVsync * (u32)(u16)*(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 2) * 2);
                VifFileClose(pvVar8);
            }
            CamOsDirectMemRelease (puVar7,(u32)(u16)(u16)tDevAttr.stSynCfg.eVsync * (u32)(u16)*(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 2) * 2);
            return;
        }
    }
    else
    {
        if (strcmp(cmd,"qframe_cus_buf") == 0)
        {
            sscanf(pCmdStr,"%31s %u %u %u %u %u %x",cmd,&local_13c,&pVirt,&local_12c,&local_138,&local_134, &pMiu);
            CamOsPrintf("Chn=%u, BufSize=%d\n", local_13c, local_138 * local_134 * 2);
            memset(&tDevAttr,0,0x58);
            tDevAttr.eIntfMode = (MHal_VIF_IntfMode_e)CamOsDirectMemPhysToMiu(pMiu);
            tDevAttr.eDataSeq = E_MHAL_VIF_INPUT_DATA_UYVY;
        LAB_0004fcae:
            tDevAttr.eWorkMode = E_MHAL_VIF_WORK_MODE_1MULTIPLEX;
            tDevAttr.stSynCfg.stTimingBlank.u32HsyncAct = (int)local_12c - 8U >> 1;
            tDevAttr.stSynCfg.stTimingBlank.u32HsyncHfb = (int)pVirt + 0x28;
            tDevAttr.as32AdChnId[2] = local_138 << 1;
            *(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 0) = (u16)local_138;
            *(u16 *)((char *)&tDevAttr.stSynCfg.eVsync + 2) = (u16)local_134;
            MHal_VIF_QueueFrameBuffer(local_13c,0,(MHal_VIF_RingBufElm_t *)&tDevAttr);
            return;
        }
        pvVar6 = (void *)strcmp(cmd,"dqframe_cus_buf");
        if (pvVar6 != NULL)
        {
            pvVar6 = (void *)strcmp(cmd,"alloc_buf");
            if (pvVar6 == NULL)
            {
                u64MiuAddr = 0;
                local_12c = pvVar6;
                sscanf(pCmdStr,"%31s %d %X",cmd,&pVirt,&local_12c);
                CamOsPrintf("ID=%u, Size=0x%X\n", pVirt, local_12c);
                if (pVirt < (void *)0x9)
                {
                    if ((int)u64BufMiuAddrs[(int)pVirt] == 0 && *(int *)((int)u64BufMiuAddrs + (int)pVirt * 8 + 4) == 0)
                    {
                        DrvVifGetSysMemAlloc((MHalAllocPhyMem_t *)&tDevAttr);
                        sprintf(BufName, "VifBuf%d", pVirt);
                        ((int (*)())tDevAttr.eIntfMode)(BufName,local_12c,&u64MiuAddr);
                        pcVar4 = "Allocated a BufID=%d MiuAddr=0x%llX\n";
                        u64BufMiuAddrs[(int)pVirt] = u64MiuAddr;
                    }
                    else
                        pcVar4 = "BufID %d exist, MiuAddr=0x%llX\n";
                    CamOsPrintf(pcVar4);
                    return;
                }
            }
            else if (strcmp(cmd,"free_buf") != 0)
            {
                if (strcmp(cmd,"qframe_buf") != 0)
                {
                    if (strcmp(cmd,"mask") == 0)
                    {
                        sscanf(pCmdStr,"%31s %u %u",cmd,&pMiu,&tDevAttr);
                        CamOsPrintf("Chn=%u, mask=%u\n", pMiu, tDevAttr.eIntfMode);
                        MHal_VIF_InputMask((MHal_VIF_CHN)pMiu,(u8)tDevAttr.eIntfMode);
                        return;
                    }
                    if (strcmp(cmd,"wfifo_cfg") == 0)
                    {
                        sscanf(pCmdStr,"%31s %u %u %u %u",cmd,&pVirt,&local_12c,&pMiu,&tDevAttr);
                        if (((((((u32)pVirt & 0xf) == 0) && (((u32)local_12c & 0xf) == 0)) && (((u32)pMiu & 0xf) == 0)) && (((tDevAttr.eIntfMode & 0xf) == E_MHAL_VIF_MODE_BT656 && (pVirt != (void *)0x30)))) && ((local_12c != (void *)0x30 && ((pMiu != (void *)0x30 && (tDevAttr.eIntfMode != 0x30))))))
                        {
                            if ((int)pMiu + tDevAttr.eIntfMode + (int)pVirt + (int)local_12c < 0x41)
                            {
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,0,0);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,1,0);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,2,0);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,3,0);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFStart(pvVar9,0,0);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,0,(u8)pVirt);
                                if (pVirt == (void *)0x00040)
                                    return;
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFStart(pvVar9,1,(u8)pVirt);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,1,(u8)local_12c);
                                iVar11 = (int)pVirt + (int)local_12c;
                                if (iVar11 == 0x40)
                                    return;
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFStart(pvVar9,2,(u8)iVar11);
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,2,(u8)pMiu);
                                if (iVar11 + (int)pMiu == 0x40)
                                    return;
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFStart(pvVar9,3,(u8)(iVar11 + (int)pMiu));
                                pvVar9 = DrvVifIsp_GetHandle();
                                DrvVifIsp_DMA_WFFSize(pvVar9,3,(u8)tDevAttr.eIntfMode);
                                return;
                            }
                            pcVar4 = "total size over 64\n";
                        }
                        else
                            pcVar4 = "0/16/32/64 entries\n";
                        goto LAB_0004fb00;
                    }
                    if (strcmp(cmd,"autotest") != 0)
                        return;
                    puVar7 = CamOsMemAlloc(0x400);
                    sscanf(pCmdStr,"%31s %u %15s %d",cmd,&pVirt,BufName,&local_12c);
                    CamOsPrintf("Chn=%u, OutputFile=%s\n", pVirt, BufName);
                    DrvVif_IntGet((VIF_CHANNEL_e)pVirt,&tIntInfo);
                    uVar2 = tIntInfo.u32RisingCnt;
                    CamOsMsSleep(1000);
                    DrvVif_IntGet((VIF_CHANNEL_e)pVirt,&tIntInfo);
                    puVar14 = "FAIL";
                    puVar12 = (tIntInfo.u32RisingCnt == uVar2) ? "FAIL" : "PASS";
                    iVar10 = CamOsSnprintf(puVar7, 0x400, "Test FrameStart interrupt@FPS%d %s\n", (int)local_12c / 1000, puVar12);
                    iVar1 = (int)local_12c / 1000;
                    iVar11 = ((int)(1000000000) / (int)((int)local_12c));
                    iVar11 = iVar11 - tIntInfo.u32FrameIntervalNs / 1000;
                    if (iVar11 < 0)
                        iVar11 = -iVar11;
                    puVar12 = (iVar11 < 300) ? "PASS" : "FAIL";
                    iVar11 = CamOsSnprintf(puVar7 + iVar10, 0x400 - iVar10, "Check frame accuracy @Fps%d %s\n", iVar1, puVar12);
                    puVar13 = puVar7 + iVar10 + iVar11;
                    HalVif_GetInfo((VIF_CHANNEL_e)pVirt,&tVifInfo);
                    if ((tVifInfo.nCropW <= tVifInfo.nRecvW) && (tVifInfo.nCropH <= tVifInfo.nRecvH))
                        puVar14 = "PASS";
                    iVar11 = CamOsSnprintf(puVar13, 0x400 - ((int)puVar13 - (int)puVar7), "Check input image dimension @FPS%d %s\n", (int)local_12c / 1000, puVar14);
                    pvVar8 = VifFileOpen(BufName);
                    if (pvVar8 != (VIF_FILE_HANDLE)0x0)
                    {
                        VifFileWrite(pvVar8,puVar7,(u32)(puVar13 + (iVar11 - (int)puVar7)));
                        VifFileClose(pvVar8);
                    }
                    if (puVar7 == NULL)
                        return;
                    CamOsMemRelease(puVar7);
                    return;
                }
                sscanf(pCmdStr,"%31s %u %u %u %u %u %d",cmd,&local_13c,&pVirt,&local_12c,&local_138, &local_134,&pMiu);
                CamOsPrintf("Chn=%u, BufSize=%d, BufID=%d\n", local_13c, local_138 * local_134 * 2, pMiu);
                if (pMiu < (void *)0x9)
                {
                    MVar15 = *(MHal_VIF_IntfMode_e *)(u64BufMiuAddrs + (int)pMiu);
                    if (MVar15 == E_MHAL_VIF_MODE_BT656 && *(int *)((int)u64BufMiuAddrs + (int)pMiu * 8 + 4) == 0)
                        return;
                    memset(&tDevAttr.eHDRMode,0,0x50);
                    tDevAttr.eIntfMode = MVar15;
                    goto LAB_0004fcae;
                }
            }
            else
            {
                sscanf(pCmdStr,"%31s %d",cmd,&pMiu);
                if (pMiu < (void *)0x9)
                {
                    if (*(int *)((int)u64BufMiuAddrs + (int)pMiu * 8 + 4) == 0 && (int)u64BufMiuAddrs[(int)pMiu] == 0)
                        return;
                    DrvVifGetSysMemAlloc((MHalAllocPhyMem_t *)&tDevAttr);
                    ((int (*)())tDevAttr.eWorkMode) ((int)u64BufMiuAddrs[(int)pMiu], *(u32 *)((int)u64BufMiuAddrs + (int)pMiu * 8 + 4));
                    pcVar4 = "Free BufID=%d MiuAddr=0x%llX\n";
                    *(u32 *)(u64BufMiuAddrs + (int)pMiu) = 0;
                    *(u32 *)((int)u64BufMiuAddrs + (int)pMiu * 8 + 4) = 0;
                    CamOsPrintf(pcVar4);
                    return;
                }
            }
            pcVar4 = "Invalid BufID.\n";
            goto LAB_0004fb00;
        }
        pMiu = pvVar6;
        sscanf(pCmdStr,"%31s %d",cmd,&local_12c);
        CamOsPrintf("dequeue buf Chn=%u \n", local_12c);
        MHal_VIF_QueryFrames((MHal_VIF_CHN)local_12c,0,(MS_U32 *)&pMiu);
        if (pMiu != NULL)
        {
            MHal_VIF_DequeueFrameBuffer((MHal_VIF_CHN)local_12c,0,(MHal_VIF_RingBufElm_t *)&tDevAttr);
            CamOsPrintf("Dequeue frame addr 0x%X\n", tDevAttr.eIntfMode);
            return;
        }
    }
    pcVar4 = "No frame available.\n";
LAB_0004fb00:
    CamOsPrintf(pcVar4);
}
