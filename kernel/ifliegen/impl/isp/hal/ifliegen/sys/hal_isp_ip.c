#include "isp_macros.h"

int HAL_ISP_IspPipeSwReset(HAL_ISP_HANDLE hnd, int pipe);
int HAL_ISP_IspIfSwReset(HAL_ISP_HANDLE hnd, int pipe);
int HAL_ISP_IspIpSwReset(HAL_ISP_HANDLE hnd, int ip);
int HAL_ISP_RdmaEnable(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable);
int HAL_ISP_WdmaEnable(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable);
int HAL_ISP_CmdqIrqInit(HAL_ISP_HANDLE hnd);
int HAL_ISP_CmdqIrqDeinit(HAL_ISP_HANDLE hnd);
static u32 _HAL_ISP_DscCalReqNum(u32 dnrLevel, u32 width, u32 height, ISP_DscRet_e retCase);
ISP_YuvFormat_e HAL_ISP_TnrConvertYuvFormat(u32 dnrLevel);
u32 HAL_ISP_TnrCalBufSize(u32 dnrLevel, u32 width, u32 height, bool ringMode);
bool HAL_ISP_TnrIsEnable(HAL_ISP_HANDLE hnd, u32 level);
u32 HAL_ISP_AiBnrRingBufGetSize(ISP_ChnData_t *pChnData, ISP_AiBnrData_t *pData);
int HAL_ISP_AiBnrRingBufConfigInfo(ISP_AiBnrData_t *pData);
static int _HAL_ISP_ResetDmaByMiu(ISP_DmaType_e dmaType, bool isWrite);

ISP_PipeDmaInfo_t g_ispRdmaPipeDmaMap[2] = {{.group = 0, .chn = 0}, {.group = 0, .chn = 1}};
ISP_PipeDmaInfo_t g_ispWdmaPipeDmaMap[3] = {{.group = 0, .chn = 0}, {.group = 0, .chn = 1}, {.group = 0, .chn = 2}};
u16 g_ispUdmaChnAxiTestSel[4] = {96, 97, 98, 99};

static void _HAL_ISP_InitRdmaFifo(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmarConfig_t *pDma, u32 chn, int fifoSize, int fifoStart)
{
    volatile hal_reg_isp_sgrdma *sgrdma;

    sgrdma = pDma->sgrdma[chn];
    HAL_ISP_RegWM(hnd, sgrdma, 2, fifoSize, 0x700);
    HAL_ISP_RegWM(hnd, sgrdma, 2, fifoStart, 0x7000);
}

static void _HAL_ISP_InitWdmaFifo(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmawConfig_t *pDma, u32 chn, int fifoSize, int fifoStart)
{
    volatile hal_reg_isp_sgwdma *sgwdma;

    sgwdma = pDma->sgwdma[chn];
    HAL_ISP_RegWM(hnd, sgwdma, 2, fifoSize, 0x700);
    HAL_ISP_RegWM(hnd, sgwdma, 2, fifoStart, 0x7000);
}

void HAL_ISP_InitHw(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_IspIpSwReset(handle, -1);
    HAL_ISP_IspPipeSwReset(handle, 0);
    HAL_ISP_IspIfSwReset(handle, -1);
    _HAL_ISP_InitWdmaFifo(handle, handle->isp_wdma_cfg, 0, 3, 0);
    _HAL_ISP_InitWdmaFifo(handle, handle->isp_wdma_cfg, 1, 3, 1);
    _HAL_ISP_InitWdmaFifo(handle, handle->isp_wdma_cfg, 2, 4, 2);
    _HAL_ISP_InitRdmaFifo(handle, handle->isp_rdma_cfg, 0, 3, 0);
    _HAL_ISP_InitRdmaFifo(handle, handle->isp_rdma_cfg, 1, 3, 1);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_dma420_cfg.wdma, 0, 3, 0);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_dnr_rdma_cfg, 0, 3, 0);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_dnr_rdma_cfg, 1, 2, 2);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_dnr_wdma_cfg, 0, 3, 0);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_dnr_wdma_cfg, 1, 2, 2);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_tnr_rdma_cfg, 0, 4, 0);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_tnr_wdma_cfg, 0, 4, 0);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_wdr_rdma_cfg, 0, 1, 0);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_wdr_rdma_cfg, 1, 1, 1);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_wdr_rdma_cfg, 2, 1, 2);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_wdr_rdma_cfg, 3, 1, 3);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_wdr_wdma_cfg, 0, 1, 0);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_wdr_wdma_cfg, 1, 1, 1);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_wdr_wdma_cfg, 2, 1, 2);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_wdr_wdma_cfg, 3, 1, 3);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_ai_rdma_cfg, 0, 3, 0);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_ai_rdma_cfg, 1, 3, 1);
    _HAL_ISP_InitRdmaFifo(handle, &handle->isp_ai_rdma_cfg, 2, 2, 4);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_ai_wdma_cfg, 0, 3, 0);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_ai_wdma_cfg, 1, 3, 1);
    _HAL_ISP_InitWdmaFifo(handle, &handle->isp_ai_wdma_cfg, 2, 2, 4);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 4);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 8);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x10);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x20);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x40);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x200);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x400);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x800);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x2000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x4000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, 1, 0x8000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xa, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xa, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x16, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp2_cfg, 0x7e, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x98, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x98, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x94, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 4);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x400);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x2000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x4000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, 1, 0x8000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0xe0, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0xe0, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0xe0, 1, 4);
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x9a, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x9a, 0, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 4);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 8);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x10);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x20);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x40);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x200);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x400);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x800);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x2000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x4000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, 0, 0x8000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 2);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x400);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x2000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x4000);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, 0, 0x8000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x2c, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x2c, 1, 0x100);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 6, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 6, 0, 0x10);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x38, 1, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x4c, 1, 0x8000);
    HAL_ISP_RegWM(handle, handle->isp_dnr00_cfg, 0xc, 1, 4);
    HAL_ISP_RegWM(handle, handle->isp_dnr00_cfg, 0xc, 1, 2);
    HAL_ISP_RegWM(handle, handle->isp_dnr00_cfg, 0xc, 1, 0x10);
    HAL_ISP_IqInitCfg(handle);
}

void HAL_ISP_InitRegVirtBank(ISP_HalHandle_t *handle)
{
    int i;

    handle->isp0_cfg = ISP_BANK(0x1302, 0);
    handle->isp1_cfg = ISP_BANK(0x1303, 0);
    handle->isp2_cfg = ISP_BANK(0x1304, 0);
    handle->isp_ai_cfg = ISP_BANK(0x1306, 0);
    handle->isp_ai_ring_cfg = ISP_BANK(0x1307, 0);
    handle->isp_vif_cfg[0] = ISP_BANK(0x1308, 0);
    handle->isp_vif_cfg[1] = ISP_BANK(0x1309, 0);
    handle->isp_xvr_cfg = ISP_BANK(0x130c, 0);
    for (i = 0; i < 4; i++)
    {
        handle->isp_mload_cfg[i] = ISP_BANK(0x130d, i * 64);
    }
    handle->isp_xvr2_cfg = ISP_BANK(0x130f, 0);
    handle->isp_rot_cfg = ISP_BANK(0x1310, 0);
    handle->isp_decomp_cfg = ISP_BANK(0x1311, 0);
    handle->isp_decomp1_cfg = ISP_BANK(0x134a, 0);
    handle->isp_gain0_cfg = ISP_BANK(0x1312, 0);
    handle->isp_gain1_cfg = ISP_BANK(0x1313, 0);
    handle->isp_fpn_cfg = ISP_BANK(0x1314, 0);
    handle->isp_dobc0_cfg = ISP_BANK(0x1315, 0);
    handle->isp_dpc_cfg = ISP_BANK(0x1316, 0);
    handle->isp_ct_spk_cfg = ISP_BANK(0x1317, 0);
    handle->isp_lsc_cfg = ISP_BANK(0x1319, 0);
    handle->isp_af_cfg = ISP_BANK(0x131a, 0);
    handle->isp_sta_cfg = ISP_BANK(0x131b, 0);
    handle->isp_af1_cfg = ISP_BANK(0x131c, 0);
    handle->isp_alsc_cfg = ISP_BANK(0x131d, 0);
    handle->isp_hdr_cfg = ISP_BANK(0x131e, 0);
    handle->isp_hdr1_cfg = ISP_BANK(0x131f, 0);
    handle->isp_log_cfg = ISP_BANK(0x1320, 0);
    handle->isp_wdr0_cfg = ISP_BANK(0x1321, 0);
    handle->isp_wdr1_cfg = ISP_BANK(0x1322, 0);
    handle->isp_wdr2_cfg = ISP_BANK(0x1323, 0);
    handle->isp_ci_cfg = ISP_BANK(0x1325, 0);
    handle->isp_aibnr0_cfg = ISP_BANK(0x1326, 0);
    handle->isp_aibnr1_cfg = ISP_BANK(0x1327, 0);
    handle->isp_dnr00_cfg = ISP_BANK(0x1328, 0);
    handle->isp_dnr01_cfg = ISP_BANK(0x1329, 0);
    handle->isp_dnr02_cfg = ISP_BANK(0x132a, 0);
    handle->isp_dnr03_cfg = ISP_BANK(0x132b, 0);
    handle->isp_dnr07_cfg = ISP_BANK(0x132f, 0);
    handle->isp_dnr_rdma_cfg.sgrdma[0] = ISP_BANK(0x132c, 0);
    handle->isp_dnr_wdma_cfg.sgwdma[0] = ISP_BANK(0x132e, 0);
    handle->isp_dnr_rdma_cfg.sgrdma[1] = ISP_BANK(0x132c, 0x80);
    handle->isp_dnr_wdma_cfg.sgwdma[1] = ISP_BANK(0x132e, 0x80);
    handle->isp_dnr_rdma_cfg.sgrgrp = ISP_BANK(0x132d, 0);
    handle->isp_dnr_wdma_cfg.sgwgrp = ISP_BANK(0x132f, 0);
    handle->isp_mlnr0_cfg = ISP_BANK(0x1330, 0);
    handle->isp_mlnr1_cfg = ISP_BANK(0x1331, 0);
    handle->isp_yee0_cfg = ISP_BANK(0x1333, 0);
    handle->isp_yee1_cfg = ISP_BANK(0x1334, 0);
    handle->isp_yee2_cfg = ISP_BANK(0x1335, 0);
    handle->isp_pxl0_cfg = ISP_BANK(0x1338, 0);
    handle->isp_pxl1_cfg = ISP_BANK(0x1339, 0);
    handle->isp_shp0_cfg = ISP_BANK(0x133a, 0);
    handle->isp_pxl2_cfg = ISP_BANK(0x133b, 0);
    handle->isp_ee_cfg = ISP_BANK(0x133c, 0);
    handle->isp_xnr_cfg = ISP_BANK(0x133d, 0);
    handle->isp_yuv0_cfg = ISP_BANK(0x133e, 0);
    handle->isp_yee10_cfg = ISP_BANK(0x1344, 0);
    handle->isp_yee11_cfg = ISP_BANK(0x1345, 0);
    handle->isp_yee12_cfg = ISP_BANK(0x1346, 0);
    handle->isp_tnr_log_cfg = ISP_BANK(0x1348, 0);
    handle->isp_dobc1_cfg = ISP_BANK(0x134b, 0);
    handle->isp_ldc_cfg = ISP_BANK(0x1378, 0);
    handle->isp_vif_gain_cfg = ISP_BANK(0x137b, 0);
    handle->isp_vif_lsc_cfg = ISP_BANK(0x137a, 0);
    for (i = 0; i < 5; i++)
    {
        handle->isp_patgen_cfg[i] = ISP_BANK(0x134c, i * 64);
    }
    handle->isp_dma420_cfg.wdma.sgwgrp = ISP_BANK(0x134d, 0);
    for (i = 0; i < 4; i++)
    {
        handle->isp_dma420_cfg.wdma.sgwdma[i] = ISP_BANK(0x134e, i * 128);
    }
    handle->isp_dma420_cfg.wdma420 = ISP_BANK(0x134f, 0);
    handle->isp_wdma_cfg[0].top = ISP_BANK(0x1350, 0);
    handle->isp_wdma_cfg[0].sgwgrp = ISP_BANK(0x1350, 0x180);
    for (i = 0; i < 4; i++)
    {
        handle->isp_wdma_cfg[0].sgwdma[i] = ISP_BANK(0x1358, i * 128);
        handle->isp_wdma_cfg[0].dmaw[i] = ISP_BANK(0x1350, i * 8);
    }
    handle->isp_fbcd_cfg[0] = ISP_BANK(0x1354, 0);
    handle->isp_sta_sgwdma_cfg = ISP_BANK(0x135c, 0);
    handle->isp_sta_dmaw_cfg = ISP_BANK(0x135d, 0);
    for (i = 0; i < 4; i++)
    {
        handle->isp_ai_wdma_cfg.sgwdma[i] = ISP_BANK(0x135e, i * 128);
        handle->isp_ai_rdma_cfg.sgrdma[i] = ISP_BANK(0x135f, i * 128);
    }
    handle->isp_rdma_cfg[0].top = ISP_BANK(0x1364, 0);
    handle->isp_rdma_cfg[0].sgrgrp = ISP_BANK(0x1364, 0x180);
    for (i = 0; i < 4; i++)
    {
        handle->isp_rdma_cfg[0].sgrdma[i] = ISP_BANK(0x1368, i * 128);
        handle->isp_rdma_cfg[0].dmar[i] = ISP_BANK(0x1364, i * 64);
    }
    handle->isp_dsc_cfg[1].dec0_cfg = ISP_BANK(0x136e, 0);
    handle->isp_dsc_cfg[1].dec1_cfg = ISP_BANK(0x136f, 0);
    handle->isp_dsc_cfg[1].enc0_cfg = ISP_BANK(0x136c, 0);
    handle->isp_dsc_cfg[1].enc1_cfg = ISP_BANK(0x136d, 0);
    for (i = 0; i < 4; i++)
    {
        handle->isp_wdr_rdma_cfg.sgrdma[i] = ISP_BANK(0x1372, i * 128);
        handle->isp_wdr_wdma_cfg.sgwdma[i] = ISP_BANK(0x1370, i * 128);
    }
    handle->isp_wdr_rdma_cfg.sgrgrp = ISP_BANK(0x1373, 0);
    handle->isp_wdr_wdma_cfg.sgwgrp = ISP_BANK(0x1371, 0);
    handle->isp_tnr_cfg = ISP_BANK(0x1375, 0);
    handle->isp_tnr_rdma_cfg.sgrgrp = ISP_BANK(0x1377, 0);
    handle->isp_tnr_wdma_cfg.sgwgrp = ISP_BANK(0x1375, 0);
    handle->isp_tnr_rdma_cfg.sgrdma[0] = ISP_BANK(0x1376, 0);
    handle->isp_tnr_wdma_cfg.sgwdma[0] = ISP_BANK(0x1374, 0);
}

int HAL_ISP_ModuleInit(u32 dev, HAL_ISP_HANDLE *hnd)
{
    ISP_HalHandle_t *handle;

    handle = ISP_SYS_MemAlloc(sizeof(ISP_HalHandle_t));
    if (handle == NULL)
    {
        return -1;
    }
    HAL_ISP_InitRegVirtBank(handle);
    if (HAL_ISP_RegOpsInit(dev) != 0)
    {
        ISP_SYS_MemRelease(&handle);
        return -1;
    }
    HAL_ISP_InitHw(handle);
    if (HAL_ISP_IrqInit(handle) != 0)
    {
        HAL_ISP_RegOpsDeinit(dev);
        ISP_SYS_MemRelease(&handle);
        return -1;
    }
    if (HAL_ISP_CmdqIrqInit(handle) != 0)
    {
        HAL_ISP_IrqDeinit(handle);
        HAL_ISP_RegOpsDeinit(dev);
        ISP_SYS_MemRelease(&handle);
        return -1;
    }
    handle->dev = dev;
    *hnd = handle;
    return 0;
}

int HAL_ISP_ModuleDeinit(u32 dev, HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle;

    handle = hnd;
    HAL_ISP_CmdqIrqDeinit(hnd);
    HAL_ISP_IrqDeinit(handle);
    HAL_ISP_RegOpsDeinit(dev);
    if (handle != NULL)
    {
        ISP_SYS_MemRelease(&handle);
    }
    return 0;
}

void HAL_ISP_InputMask(HAL_ISP_HANDLE hnd, int pipe, bool OnOff)
{
    ISP_HalHandle_t *handle = hnd;

    if (pipe < 1)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x1c, OnOff, 1);
        if (pipe == 0)
        {
            return;
        }
    }
    else if (pipe != 1)
    {
        return;
    }
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x1e, OnOff, 1);
}

bool HAL_ISP_GetInputMask(HAL_ISP_HANDLE hnd, int pipe)
{
    ISP_HalHandle_t *handle = hnd;

    if (pipe == 0)
    {
        return handle->isp0_cfg->reg_isp_p0_mask_status;
    }
    if (pipe != 1)
    {
        return false;
    }
    return handle->isp0_cfg->reg_isp_p1_mask_status;
}

void HAL_ISP_InputMaskRegShadow(HAL_ISP_HANDLE hnd, int pipe, bool OnOff)
{
    ISP_HalHandle_t *handle = hnd;

    if (pipe < 1)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x18, OnOff ^ 1, 0x2000);
        if (pipe == 0)
        {
            return;
        }
    }
    else if (pipe != 1)
    {
        return;
    }
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x18, OnOff ^ 1, 0x4000);
}

int HAL_ISP_IspEnable(HAL_ISP_HANDLE hnd, int pipe, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    if (pipe <= 0)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0, enable, 1);
    }
    if (pipe < 0 || pipe == 1)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 2, enable, 1);
    }
    if (enable)
    {
        if (!handle->isp_dma420_cfg.wdma420->reg_sc_frm_w_dma_en)
        {
            HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 2, 1, 0x8000);
        }
    }
    else
    {
        HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x70, 1, 0x100);
        HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x50, 1, 0x100);
        HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x70, 0, 0x100);
        HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x50, 0, 0x100);
        if (handle->isp_dma420_cfg.wdma420->reg_sc_frm_w_dma_en)
        {
            HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 2, 0, 0x8000);
        }
    }
    return 0;
}

int HAL_ISP_IspPipeSwReset(HAL_ISP_HANDLE hnd, int pipe)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 1, 1);
    return 0;
}

int HAL_ISP_IspIfSwReset(HAL_ISP_HANDLE hnd, int pipe)
{
    ISP_HalHandle_t *handle = hnd;

    if (pipe < 1)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x12, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x12, 1, 1);
        if (pipe == 0)
        {
            return 0;
        }
    }
    else if (pipe != 1)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x12, 0, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x12, 1, 2);
    return 0;
}

static void _HAL_ISP_IpSwResetBit(ISP_HalHandle_t *handle, volatile void *pVirtBase, u16 offset, u16 mask)
{
    u8 i;

    for (i = 0; i < 10; i++)
    {
        HAL_ISP_RegWM(handle, pVirtBase, offset, 0, mask);
    }
    HAL_ISP_RegWM(handle, pVirtBase, offset, 1, mask);
}

int HAL_ISP_IspIpSwReset(HAL_ISP_HANDLE hnd, int ip)
{
    u8 i;
    ISP_HalHandle_t *handle = hnd;

    if (ip < 0 || ip == E_ISP_PIPE_MODULE_DNR)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp0_cfg, 0x10, 2);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_ROT)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp0_cfg, 0x10, 4);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_RDMA)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp0_cfg, 0x10, 8);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_DMA420)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp0_cfg, 0x10, 0x10);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_TNR)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp0_cfg, 0x10, 0x20);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_DSC)
    {
        for (i = 0; i < 10; i++)
        {
            HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 0, 0x40);
            HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 0, 0x80);
        }
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 1, 0x40);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 1, 0x80);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_DNR)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp0_cfg, 0x10, 2);
    }
    if (ip < 0 || ip == E_ISP_PIPE_MODULE_FROT)
    {
        _HAL_ISP_IpSwResetBit(handle, handle->isp_ai_cfg, 0x28, 0x10);
    }
    return 0;
}

int HAL_ISP_SetAcktieMask(HAL_ISP_HANDLE hnd, u32 id, u32 mask)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x2c, !(mask & 2), 0x100);
    return 0;
}

int HAL_ISP_SetIspOutportEnable(HAL_ISP_HANDLE hnd, u32 id, u32 mask)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 6, (mask << 30) >> 31, 0x10);
    return 0;
}

int HAL_ISP_SetFbcdSwing(HAL_ISP_HANDLE hnd, int swing)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dnr03_cfg, 0x62, swing, 0x100);
    return 0;
}

int HAL_ISP_SetRawFetchMode(HAL_ISP_HANDLE hnd, int pipe, u32 mode)
{
    if (pipe < 1)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x20, mode, 2);
        if (pipe == 0)
        {
            return 0;
        }
    }
    else if (pipe != 1)
    {
        return 0;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x20, mode, 0x20);
    return 0;
}

int HAL_ISP_SetPipeAutoTriggerSelect(HAL_ISP_HANDLE hnd, int pipe, u8 mode)
{
    if (pipe < 1)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x22, mode, 0xf);
        if (pipe == 0)
        {
            return 0;
        }
    }
    else if (pipe != 1)
    {
        if (pipe != 2)
        {
            return 0;
        }
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x22, mode, 0xf00);
        return 0;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x22, mode, 0xf0);
    if (pipe != 2 && pipe >= 0)
    {
        return 0;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x22, mode, 0xf00);
    return 0;
}

int HAL_ISP_SetRawStoreMode(HAL_ISP_HANDLE hnd, int pipe, u32 mode)
{
    u16 val;

    if (pipe == 2 || pipe == 3 || (pipe >= 7 && pipe <= 15 && (401 >> (pipe - 7)) & 1))
    {
        ISP_ERR(825, "pipe's wdma don't exist\n");
        return -1;
    }
    val = mode;
    if (pipe < 1)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x20, val, 1);
        if (pipe == 0)
        {
            return 0;
        }
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x20, val, 0x10);
    }
    else if (pipe == 1)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x20, val, 0x10);
    }
    if (pipe == 4 || pipe < 0)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x24, val, 1);
    }
    if (pipe == 5 || pipe < 0)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x24, val, 0x10);
    }
    if (pipe == 6 || pipe < 0)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x24, val, 0x100);
        if (pipe == 8 || pipe < 0)
        {
            HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 1);
        }
    }
    else if (pipe == 8)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 1);
    }
    if (pipe == 9 || pipe < 0)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 2);
        if (pipe != 10 && pipe >= 0)
        {
            if (pipe == 12 || pipe < 0)
            {
                HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 0x10);
                if (pipe != 13 && pipe >= 0)
                {
                    return 0;
                }
            }
            else if (pipe != 13)
            {
                return 0;
            }
            HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 0x20);
            return 0;
        }
    }
    else if (pipe != 10)
    {
        if (pipe == 12 || pipe < 0)
        {
            HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 0x10);
            if (pipe != 13 && pipe >= 0)
            {
                return 0;
            }
        }
        else if (pipe != 13)
        {
            return 0;
        }
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 0x20);
        return 0;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 4);
    if (pipe == 12 || pipe < 0)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 0x10);
        if (pipe != 13 && pipe >= 0)
        {
            return 0;
        }
    }
    else if (pipe != 13)
    {
        return 0;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x26, val, 0x20);
    return 0;
}

int HAL_ISP_SetInputDataFormat(HAL_ISP_HANDLE hnd, u32 pipe, ISP_InputDataFormatCtrl_t *pFormat)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x28, pFormat->reg_sensor_array, 0x300);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x28, pFormat->reg_rgb_in, 1);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x28, pFormat->reg_yc16bit, 4);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x28, pFormat->reg_yuv_order, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x28, pFormat->reg_rgbir_format, 0xf000);
    return 0;
}

int HAL_ISP_SetInputResolution(HAL_ISP_HANDLE hnd, u32 pipe, u16 w, u16 h)
{
    ISP_HalHandle_t *handle = hnd;
    u16 offset;

    if (pipe == 1)
    {
        HAL_ISP_RegWM(handle, handle->isp2_cfg, 0x44, w - 1, 0x1fff);
        offset = 70;
        HAL_ISP_RegWM(handle, handle->isp2_cfg, offset, h - 1, 0x1fff);
        return 0;
    }
    if (pipe == 2)
    {
        HAL_ISP_RegWM(handle, handle->isp2_cfg, 0x48, w - 1, 0x1fff);
        offset = 74;
        HAL_ISP_RegWM(handle, handle->isp2_cfg, offset, h - 1, 0x1fff);
        return 0;
    }
    if (pipe != 0)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp2_cfg, 0x40, w - 1, 0x1fff);
    offset = 66;
    HAL_ISP_RegWM(handle, handle->isp2_cfg, offset, h - 1, 0x1fff);
    return 0;
}

int HAL_ISP_SetOutputLineCountInt(HAL_ISP_HANDLE hnd, u32 pipe, u32 line)
{
    volatile hal_reg_isp0 *pVirtBase;
    u16 offset;
    u16 val;

    val = line;
    if (pipe == 0)
    {
        pVirtBase = ((ISP_HalHandle_t *)hnd)->isp0_cfg;
        offset = 58;
        HAL_ISP_RegWM(hnd, pVirtBase, offset, val, 0x1fff);
        return 0;
    }
    if (pipe != 3)
    {
        return 0;
    }
    val--;
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x3c, val, 0x1fff);
    pVirtBase = ((ISP_HalHandle_t *)hnd)->isp0_cfg;
    offset = 62;
    HAL_ISP_RegWM(hnd, pVirtBase, offset, val, 0x1fff);
    return 0;
}

bool HAL_ISP_IsPipeRunning(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;
    bool busyRsingIrq = (handle->isp0_cfg->reg_irq_raw_status >> 9) & 1;
    bool busyFallingIrq = (handle->isp0_cfg->reg_irq_raw_status >> 10) & 1;

    return busyRsingIrq && !busyFallingIrq;
}

void HAL_ISP_SetDefaultClk(HAL_ISP_HANDLE hnd, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x20);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x200);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x400);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x800);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x2000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x4000);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xa, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xa, enable, 2);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x16, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp2_cfg, 0x7e, enable, 1);
}

int HAL_ISP_SetModuleClk(HAL_ISP_HANDLE hnd, int moduleId, int id, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_HDR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 4);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_DNR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 8);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_TNR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x8000);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_ROT)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x10);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_WDR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x40);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_DMA420)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 8, enable, 0x1000);
    }
    if (moduleId == E_ISP_PIPE_MODULE_WDMA)
    {
        if (id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x90, enable, 1);
        }
        if (id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x90, enable, 2);
        }
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_RDMA)
    {
        if (id == -1 || id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x98, enable, 1);
        }
        if (id == -1 || id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x98, enable, 2);
        }
        if (id == -1 || id == 2)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x98, enable, 4);
        }
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_AI_WDMA)
    {
        if (id == -1 || id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x100);
        }
        if (id == -1 || id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x200);
        }
        if (id == -1 || id == 2)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x400);
        }
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_AI_RDMA)
    {
        if (id == -1 || id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x1000);
        }
        if (id == -1 || id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x2000);
        }
        if (id == -1 || id == 2)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x4000);
        }
        if (id == -1 || id == 3)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x20, enable, 0x8000);
        }
    }
    return 0;
}

int HAL_ISP_SetModuleMcgGate(HAL_ISP_HANDLE hnd, int moduleId, int id, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_HDR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, enable, 4);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_DNR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, enable, 8);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_TNR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, enable, 0x8000);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_ROT)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, enable, 0x10);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_WDR)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, enable, 0x40);
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_DMA420)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xc, enable, 0x1000);
    }
    if (moduleId == E_ISP_PIPE_MODULE_WDMA)
    {
        if (id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x92, enable, 1);
        }
        if (id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x92, enable, 2);
        }
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_RDMA)
    {
        if (id == -1 || id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x9a, enable, 1);
        }
        if (id == -1 || id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x9a, enable, 2);
        }
        if (id == -1 || id == 2)
        {
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x9a, enable, 4);
        }
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_AI_WDMA)
    {
        if (id == -1 || id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x100);
        }
        if (id == -1 || id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x200);
        }
        if (id == -1 || id == 2)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x400);
        }
    }
    if (moduleId == -1 || moduleId == E_ISP_PIPE_MODULE_AI_RDMA)
    {
        if (id == -1 || id == 0)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x1000);
        }
        if (id == -1 || id == 1)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x2000);
        }
        if (id == -1 || id == 2)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x4000);
        }
        if (id == -1 || id == 3)
        {
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x22, enable, 0x8000);
        }
    }
    return 0;
}

static u8 _HAL_ISP_GetMiuWriteId(ISP_DmaType_e dmaType)
{
    switch (dmaType)
    {
        case E_ISP_DMA_TYPE_TNR:
            return 36;
        case E_ISP_DMA_TYPE_DNR:
            return 32;
        case E_ISP_DMA_TYPE_WDR:
            return 33;
        case E_ISP_DMA_TYPE_ROT:
            return 37;
        case E_ISP_DMA_TYPE_IMG:
            return 40;
        case E_ISP_DMA_TYPE_WDMA_GRP0:
            return 34;
        case E_ISP_DMA_TYPE_AI:
            return 38;
        default:
            return 0;
    }
}

static u8 _HAL_ISP_GetMiuReadId(ISP_DmaType_e dmaType)
{
    switch (dmaType)
    {
        case E_ISP_DMA_TYPE_TNR:
            return 36;
        case E_ISP_DMA_TYPE_DNR:
            return 32;
        case E_ISP_DMA_TYPE_WDR:
            return 33;
        case E_ISP_DMA_TYPE_ROT:
            return 37;
        case E_ISP_DMA_TYPE_RDMA_GRP0:
            return 34;
        case E_ISP_DMA_TYPE_AI:
            return 38;
        default:
            return 0;
    }
}

static int _HAL_ISP_ResetDmaByMiu(ISP_DmaType_e dmaType, bool isWrite)
{
    u8 id;

    if (isWrite)
    {
        id = _HAL_ISP_GetMiuWriteId(dmaType);
    }
    else
    {
        id = _HAL_ISP_GetMiuReadId(dmaType);
    }
    if (id == 0)
    {
        ISP_WRN(1277, "dmaType(0x%x) not support\n", dmaType);
        return -1;
    }
    if (drv_miu_module_reset_byid(id, isWrite) != 0)
    {
        ISP_ERR(1283, "Reset DMA(0x%x) failed\n", dmaType);
        return -1;
    }
    return 0;
}

static void _HAL_ISP_UdmarChnBasicConfig(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmarConfig_t *pDma, u32 chn, ISP_UdmaBasicAttr_t *pAttr)
{
    volatile hal_reg_isp_sgrdma *sgrdma = pDma->sgrdma[chn];

    if (pAttr->fifo_mode == E_ISP_DMA_FIFO_MODE_LOOP)
    {
        HAL_ISP_RegWM(hnd, sgrdma, 2, 0, 0x30);
    }
    else if (pAttr->fifo_mode == E_ISP_DMA_FIFO_MODE_ONESHOT)
    {
        HAL_ISP_RegWM(hnd, sgrdma, 2, 1, 0x30);
    }
    if (pAttr->trigger_md != E_ISP_DMA_TRIGGER_MODE_NONE)
    {
        HAL_ISP_RegWM(hnd, sgrdma, 0, HAL_ISP_UdmaConvertTriggerMode(pAttr->trigger_md), 0xc00);
    }
    HAL_ISP_RegWM(hnd, sgrdma, 0x22, sgrdma->reg_revent_mask & 0xbf, 0xff);
    HAL_ISP_RegWM(hnd, sgrdma, 0x28, HAL_ISP_UdmaConvertCrcMode(pAttr->crc_mode), 3);
    HAL_ISP_RegWM(hnd, sgrdma, 8, pAttr->reg_pitch, 0x7fff);
    HAL_ISP_RegWM(hnd, sgrdma, 4, pAttr->reg_width, 0x1fff);
    HAL_ISP_RegWM(hnd, sgrdma, 6, pAttr->reg_height, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0xa, pAttr->reg_width_pixels, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0xc, pAttr->reg_addr, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0xe, pAttr->reg_addr >> 16, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 8, pAttr->reg_addr == 0, 0x8000);
    HAL_ISP_RegWM(hnd, sgrdma, 2, 0, 0xc0);
    if (pAttr->reg_fifo_size != 0)
    {
        HAL_ISP_RegWM(hnd, sgrdma, 2, pAttr->reg_fifo_size, 0x700);
        HAL_ISP_RegWM(hnd, sgrdma, 2, pAttr->reg_fifo_start, 0x7000);
    }
    HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 0x10);
}

static void _HAL_ISP_UdmawChnBasicConfig(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmawConfig_t *pDma, u32 chn, ISP_UdmaBasicAttr_t *pAttr)
{
    volatile hal_reg_isp_sgwdma *sgwdma = pDma->sgwdma[chn];

    if (pAttr->fifo_mode == E_ISP_DMA_FIFO_MODE_LOOP)
    {
        HAL_ISP_RegWM(hnd, sgwdma, 2, 0, 0x30);
    }
    else if (pAttr->fifo_mode == E_ISP_DMA_FIFO_MODE_ONESHOT)
    {
        HAL_ISP_RegWM(hnd, sgwdma, 2, 1, 0x30);
    }
    if (pAttr->trigger_md != E_ISP_DMA_TRIGGER_MODE_NONE)
    {
        HAL_ISP_RegWM(hnd, sgwdma, 0, HAL_ISP_UdmaConvertTriggerMode(pAttr->trigger_md), 0xc00);
    }
    HAL_ISP_RegWM(hnd, sgwdma, 0x28, HAL_ISP_UdmaConvertCrcMode(pAttr->crc_mode), 3);
    HAL_ISP_RegWM(hnd, sgwdma, 8, pAttr->reg_pitch, 0x7fff);
    HAL_ISP_RegWM(hnd, sgwdma, 4, pAttr->reg_width, 0x1fff);
    HAL_ISP_RegWM(hnd, sgwdma, 6, pAttr->reg_height, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0xa, pAttr->reg_width_pixels, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0xc, pAttr->reg_addr, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0xe, pAttr->reg_addr >> 16, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 8, pAttr->reg_addr == 0, 0x8000);
    HAL_ISP_RegWM(hnd, sgwdma, 2, 0, 0xc0);
    if (pAttr->reg_fifo_size != 0)
    {
        HAL_ISP_RegWM(hnd, sgwdma, 2, pAttr->reg_fifo_size, 0x700);
        HAL_ISP_RegWM(hnd, sgwdma, 2, pAttr->reg_fifo_start, 0x7000);
    }
    HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 0x10);
}

static void _HAL_ISP_UdmarChnReset(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmarConfig_t *pDma, u32 chn, ISP_UdmaResetAttr_t *pAttr)
{
    u16 axitestSel;
    volatile hal_reg_isp_sgrdma *sgrdma;
    volatile hal_reg_isp_sgrgrp *grp;

    sgrdma = pDma->sgrdma[chn];
    grp = pDma->sgrgrp;
    if (pAttr->resetFlag & 1)
    {
        HAL_ISP_RegWM(hnd, sgrdma, 0, 0, 1);
        HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 4);
        if (chn < 4)
        {
            axitestSel = g_ispUdmaChnAxiTestSel[chn];
        }
        else
        {
            axitestSel = 0;
        }
        if (!pAttr->resetMiu)
        {
            HAL_ISP_RegWM(hnd, grp, 0x32, axitestSel, 0xff00);
            HAL_ISP_RegPoll(hnd, grp, 0x32, 0, 0xff, 30);
            HAL_ISP_RegPoll(hnd, grp, 0x30, 0, 0xffff, 30);
        }
        else
        {
            _HAL_ISP_ResetDmaByMiu(pAttr->dmaType, false);
        }
        HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 0x1000);
        HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 0x2000);
        HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 0x4000);
        HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 0x8000);
    }
    if (!(pAttr->resetFlag & 2))
    {
        return;
    }
    HAL_ISP_RegWM(hnd, sgrdma, 0, 0, 4);
    HAL_ISP_RegWM(hnd, sgrdma, 0, 0, 0x1000);
    HAL_ISP_RegWM(hnd, sgrdma, 0, 0, 0x2000);
    HAL_ISP_RegWM(hnd, sgrdma, 0, 0, 0x4000);
    HAL_ISP_RegWM(hnd, sgrdma, 0, 0, 0x8000);
}

static void _HAL_ISP_UdmawChnReset(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmawConfig_t *pDma, u32 chn, ISP_UdmaResetAttr_t *pAttr)
{
    u16 axitestSel;
    volatile hal_reg_isp_sgwdma *sgwdma;
    volatile hal_reg_isp_sgwgrp *grp;

    sgwdma = pDma->sgwdma[chn];
    grp = pDma->sgwgrp;
    if (pAttr->resetFlag & 1)
    {
        HAL_ISP_RegWM(hnd, sgwdma, 0, 0, 1);
        HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 4);
        if (chn < 4)
        {
            axitestSel = g_ispUdmaChnAxiTestSel[chn];
        }
        else
        {
            axitestSel = 0;
        }
        if (!pAttr->resetMiu)
        {
            HAL_ISP_RegWM(hnd, grp, 0x32, axitestSel, 0xff00);
            HAL_ISP_RegPoll(hnd, grp, 0x32, 0, 0xff, 30);
            HAL_ISP_RegPoll(hnd, grp, 0x30, 0, 0xffff, 30);
        }
        else
        {
            _HAL_ISP_ResetDmaByMiu(pAttr->dmaType, true);
        }
        HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 0x1000);
        HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 0x2000);
        HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 0x4000);
        HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 0x8000);
    }
    if (!(pAttr->resetFlag & 2))
    {
        return;
    }
    HAL_ISP_RegWM(hnd, sgwdma, 0, 0, 4);
    HAL_ISP_RegWM(hnd, sgwdma, 0, 0, 0x1000);
    HAL_ISP_RegWM(hnd, sgwdma, 0, 0, 0x2000);
    HAL_ISP_RegWM(hnd, sgwdma, 0, 0, 0x4000);
    HAL_ISP_RegWM(hnd, sgwdma, 0, 0, 0x8000);
}

static void _HAL_ISP_UdmarChnRingConfig(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmarConfig_t *pDma, u32 chn, const ISP_UdmaRingModeAttr_t *pAttr)
{
    volatile hal_reg_isp_sgrdma *sgrdma;

    sgrdma = pDma->sgrdma[chn];
    HAL_ISP_RegWM(hnd, sgrdma, 0x28, pAttr->mode, 0x30);
    HAL_ISP_RegWM(hnd, sgrdma, 0x28, pAttr->reg_holdext, 0xc0);
    HAL_ISP_RegWM(hnd, sgrdma, 0x26, pAttr->reg_linesm1, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0x28, pAttr->reg_r2w_mode, 0x200);
    if (pAttr->mode != 2)
    {
        return;
    }
    HAL_ISP_RegWM(hnd, sgrdma, 8, pAttr->reg_pitch, 0x7fff);
    HAL_ISP_RegWM(hnd, sgrdma, 6, pAttr->reg_height, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0x10, pAttr->reg_addr, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0x12, pAttr->reg_addr >> 16, 0xffff);
    HAL_ISP_RegWM(hnd, sgrdma, 0, 1, 0x80);
}

static void _HAL_ISP_UdmawChnRingConfig(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmawConfig_t *pDma, u32 chn, const ISP_UdmaRingModeAttr_t *pAttr)
{
    volatile hal_reg_isp_sgwdma *sgwdma;

    sgwdma = pDma->sgwdma[chn];
    HAL_ISP_RegWM(hnd, sgwdma, 0x28, pAttr->mode, 0x30);
    HAL_ISP_RegWM(hnd, sgwdma, 0x28, pAttr->reg_holdext, 0xc0);
    HAL_ISP_RegWM(hnd, sgwdma, 0x26, pAttr->reg_linesm1, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0x28, pAttr->reg_r2w_mode, 0x200);
    if (pAttr->mode != 2)
    {
        return;
    }
    HAL_ISP_RegWM(hnd, sgwdma, 8, pAttr->reg_pitch, 0x7fff);
    HAL_ISP_RegWM(hnd, sgwdma, 6, pAttr->reg_height, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0x10, pAttr->reg_addr, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0x12, pAttr->reg_addr >> 16, 0xffff);
    HAL_ISP_RegWM(hnd, sgwdma, 0, 1, 0x80);
}

static void _HAL_ISP_UdmarChnAdvanceConfig(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmarConfig_t *pDma, u32 chn, const ISP_UdmaAdvanceAttr_t *pAttr)
{
    volatile hal_reg_isp_sgrdma *sgrdma;

    sgrdma = pDma->sgrdma[chn];
    HAL_ISP_RegWM(hnd, sgrdma, 0x14, pAttr->reg_reqth, 0x1ff);
    HAL_ISP_RegWM(hnd, sgrdma, 0x14, pAttr->reg_size, 0x7000);
    HAL_ISP_RegWM(hnd, sgrdma, 0x16, pAttr->reg_qosth, 0x1ff);
    HAL_ISP_RegWM(hnd, sgrdma, 0x16, pAttr->reg_size_max, 0x7000);
}

static void _HAL_ISP_UdmawChnAdvanceConfig(HAL_ISP_HANDLE hnd, volatile ISP_RegUdmawConfig_t *pDma, u32 chn, const ISP_UdmaAdvanceAttr_t *pAttr)
{
    volatile hal_reg_isp_sgwdma *sgwdma;

    sgwdma = pDma->sgwdma[chn];
    HAL_ISP_RegWM(hnd, sgwdma, 0x14, pAttr->reg_reqth, 0x1ff);
    HAL_ISP_RegWM(hnd, sgwdma, 0x14, pAttr->reg_size, 0x7000);
    HAL_ISP_RegWM(hnd, sgwdma, 0x16, pAttr->reg_qosth, 0x1ff);
    HAL_ISP_RegWM(hnd, sgwdma, 0x16, pAttr->reg_size_max, 0x7000);
}

int HAL_ISP_RdmaGetNum(void)
{
    return 2;
}

bool HAL_ISP_RdmaGetGroupChn(u32 id, u32 *pGrp, u32 *pChn)
{
    if (id >= 2)
    {
        ISP_ERR(1560, "invalid pipe id:%d\n", id);
        return false;
    }
    *pGrp = g_ispRdmaPipeDmaMap[id].group;
    *pChn = g_ispRdmaPipeDmaMap[id].chn;
    return true;
}

int HAL_ISP_RdmaBasicConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaBasicAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    _HAL_ISP_UdmarChnBasicConfig(handle, handle->isp_rdma_cfg + grp, chn, pAttr);
    return 0;
}

int HAL_ISP_RdmaAdvanceConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaAdvanceAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_dmar *dmar;

    dmar = handle->isp_rdma_cfg[grp].dmar[chn];
    if (pAttr->pack_mode != E_ISP_DMA_PACK_MODE_INVALID)
    {
        HAL_ISP_RegWM(handle, dmar, 0, HAL_ISP_UdmaConvertPackMode(pAttr->pack_mode), 0xf);
    }
    HAL_ISP_RegWM(handle, dmar, 0xa, pAttr->reg_startx, 0x3f);
    return 0;
}

int HAL_ISP_RdmaRingModeConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaRingModeAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *sgrdma = handle->isp_rdma_cfg[grp].sgrdma[chn];

    HAL_ISP_RegWM(handle, sgrdma, 0x26, pAttr->reg_linesm1, 0xffff);
    if (!pAttr->enable)
    {
        HAL_ISP_RegWM(handle, sgrdma, 0x28, 0, 0x30);
        return 0;
    }
    HAL_ISP_RegWM(handle, sgrdma, 0x28, 1, 0x30);
    HAL_ISP_RegWM(handle, sgrdma, 2, 1, 0xc0);
    HAL_ISP_RegWM(handle, sgrdma, 0x28, pAttr->reg_holdext, 0xc0);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x10);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x10);
    return 0;
}

int HAL_ISP_RdmaFbcdConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaFbcdAttr_t *pAttr)
{
    volatile hal_reg_isp_dmar *top;
    ISP_HalHandle_t *handle = hnd;
    u16 offset;
    u16 val;

    top = handle->isp_rdma_cfg[grp].top;
    switch (chn)
    {
        case 0:
            HAL_ISP_RegWM(handle, top, 0xa0, pAttr->reg_imgwm1, 0x1fff);
            offset = 160;
            val = pAttr->enable;
            break;
        case 1:
            HAL_ISP_RegWM(handle, top, 0xa2, pAttr->reg_imgwm1, 0x1fff);
            offset = 162;
            val = pAttr->enable;
            break;
        case 2:
            HAL_ISP_RegWM(handle, top, 0xa4, pAttr->reg_imgwm1, 0x1fff);
            offset = 164;
            val = pAttr->enable;
            break;
        case 3:
            HAL_ISP_RegWM(handle, top, 0xa6, pAttr->reg_imgwm1, 0x1fff);
            offset = 166;
            val = pAttr->enable;
            break;
        default:
            ISP_INF(1640, "chn:%d out of range\n", chn);
            return 0;
    }
    HAL_ISP_RegWM(handle, top, offset, val, 0x8000);
    return 0;
}

int HAL_ISP_RdmaReset(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaResetAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *sgrdma;

    pAttr->resetFlag = 3;
    if (grp != 0)
    {
        ISP_ERR(1674, "group=0x%x not support\n", grp);
        return -1;
    }
    pAttr->dmaType = E_ISP_DMA_TYPE_RDMA_GRP0;
    sgrdma = handle->isp_rdma_cfg[0].sgrdma[chn];
    _HAL_ISP_UdmarChnReset(handle, handle->isp_rdma_cfg, chn, pAttr);
    HAL_ISP_IspIpSwReset(handle, E_ISP_PIPE_MODULE_RDMA);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x20);
    HAL_ISP_RegWM(handle, sgrdma, 0x20, 255, 0xff);
    return 0;
}

int HAL_ISP_RdmaResetAll(HAL_ISP_HANDLE hnd, ISP_UdmaResetAttr_t *pAttr)
{
    u32 group = 0;
    u32 chn = 0;
    u32 id;

    for (id = 0; id < 2; id++)
    {
        HAL_ISP_RdmaGetGroupChn(id, &group, &chn);
        if (group != 255 && chn != 255)
        {
            HAL_ISP_SetModuleMcgGate(hnd, E_ISP_PIPE_MODULE_RDMA, chn, false);
            HAL_ISP_RdmaReset(hnd, group, chn, pAttr);
            HAL_ISP_RdmaEnable(hnd, group, chn, false);
            HAL_ISP_SetModuleMcgGate(hnd, E_ISP_PIPE_MODULE_RDMA, chn, true);
        }
    }
    return 0;
}

void HAL_ISP_RdmaSwTrigger(HAL_ISP_HANDLE hnd, u32 grp, u32 chn)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rdma_cfg[grp].sgrdma[chn], 0, 1, 0x100);
}

int HAL_ISP_RdmaEnable(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rdma_cfg[grp].sgrdma[chn], 0, enable, 1);
    return 0;
}

int HAL_ISP_RdmaBypassDeCompress(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rdma_cfg[grp].dmar[chn], 0xe, enable ^ 1, 4);
    return 0;
}

int HAL_ISP_WdmaGetNum(void)
{
    return 3;
}

bool HAL_ISP_WdmaGetGroupChn(u32 id, u32 *pGrp, u32 *pChn)
{
    if (id >= 3)
    {
        ISP_ERR(1768, "invalid pipe id:%d\n", id);
        return false;
    }
    *pGrp = g_ispWdmaPipeDmaMap[id].group;
    *pChn = g_ispWdmaPipeDmaMap[id].chn;
    return true;
}

int HAL_ISP_WdmaBasicConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaBasicAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    _HAL_ISP_UdmawChnBasicConfig(handle, handle->isp_wdma_cfg + grp, chn, pAttr);
    return 0;
}

int HAL_ISP_WdmaAdvanceConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaAdvanceAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_dmaw *dmaw;
    volatile hal_reg_isp_dmaw *top;
    u16 mask;
    u16 pack_lsb;

    dmaw = handle->isp_wdma_cfg[grp].dmaw[chn];
    top = handle->isp_wdma_cfg[grp].top;
    if (pAttr->pack_mode != E_ISP_DMA_PACK_MODE_INVALID)
    {
        HAL_ISP_RegWM(handle, dmaw, 0, HAL_ISP_UdmaConvertPackMode(pAttr->pack_mode), 0xf);
    }
    HAL_ISP_RegWM(handle, top, 0xa8, 0, 0xf);
    switch (chn)
    {
        case 0:
            HAL_ISP_RegWM(handle, top, 0xac, pAttr->reg_sensor_format, 3);
            HAL_ISP_RegWM(handle, top, 0xae, pAttr->reg_sensor_format, 3);
            pack_lsb = pAttr->pack_lsb;
            mask = 4;
            break;
        case 1:
            HAL_ISP_RegWM(handle, top, 0xac, pAttr->reg_sensor_format, 0x30);
            HAL_ISP_RegWM(handle, top, 0xae, pAttr->reg_sensor_format, 0x30);
            pack_lsb = pAttr->pack_lsb;
            mask = 64;
            break;
        case 2:
            HAL_ISP_RegWM(handle, top, 0xac, pAttr->reg_sensor_format, 0x300);
            HAL_ISP_RegWM(handle, top, 0xae, pAttr->reg_sensor_format, 0x300);
            pack_lsb = pAttr->pack_lsb;
            mask = 0x400;
            break;
        case 3:
            HAL_ISP_RegWM(handle, top, 0xac, pAttr->reg_sensor_format, 0x3000);
            HAL_ISP_RegWM(handle, top, 0xae, pAttr->reg_sensor_format, 0x3000);
            pack_lsb = pAttr->pack_lsb;
            mask = 0x4000;
            break;
        default:
            ISP_ERR(1823, "chn:%d out of range\n", chn);
            return 0;
    }
    HAL_ISP_RegWM(handle, top, 0xac, pack_lsb ^ 1, mask);
    return 0;
}

int HAL_ISP_WdmaRingModeConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaRingModeAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgwdma *sgwdma = handle->isp_wdma_cfg[grp].sgwdma[chn];

    HAL_ISP_RegWM(handle, sgwdma, 0x26, pAttr->reg_linesm1, 0xffff);
    if (!pAttr->enable)
    {
        HAL_ISP_RegWM(handle, sgwdma, 0x28, 0, 0x30);
        return 0;
    }
    HAL_ISP_RegWM(handle, sgwdma, 0x28, 1, 0x30);
    HAL_ISP_RegWM(handle, sgwdma, 2, 1, 0xc0);
    HAL_ISP_RegWM(handle, sgwdma, 0x28, pAttr->reg_holdext, 0xc0);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x10);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x10);
    return 0;
}

int HAL_ISP_WdmaFbcdConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaFbcdAttr_t *pAttr)
{
    volatile hal_reg_isp_dmaw *top;
    ISP_HalHandle_t *handle = hnd;
    u16 mask;

    top = handle->isp_wdma_cfg[grp].top;
    switch (chn)
    {
        case 0:
            HAL_ISP_RegWM(handle, top, 0xb0, pAttr->reg_imgwm1, 0x1fff);
            mask = 16;
            break;
        case 1:
            HAL_ISP_RegWM(handle, top, 0xb2, pAttr->reg_imgwm1, 0x1fff);
            mask = 32;
            break;
        case 2:
            HAL_ISP_RegWM(handle, top, 0xb4, pAttr->reg_imgwm1, 0x1fff);
            mask = 64;
            break;
        case 3:
            HAL_ISP_RegWM(handle, top, 0xb6, pAttr->reg_imgwm1, 0x1fff);
            mask = 128;
            break;
        default:
            ISP_INF(1878, "chn:%d out of range\n", chn);
            return 0;
    }
    HAL_ISP_RegWM(handle, top, 0xa0, pAttr->enable, mask);
    return 0;
}

int HAL_ISP_WdmaReset(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaResetAttr_t *pAttr)
{
    u8 i;
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgwdma *sgwdma;

    pAttr->resetFlag = 3;
    if (grp != 0)
    {
        ISP_ERR(1908, "group=0x%x not support\n", grp);
        return -1;
    }
    pAttr->dmaType = E_ISP_DMA_TYPE_WDMA_GRP0;
    sgwdma = handle->isp_wdma_cfg[0].sgwdma[chn];
    _HAL_ISP_UdmawChnReset(handle, &handle->isp_wdma_cfg[0], chn, pAttr);
    for (i = 0; i < 10; i++)
    {
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xc0, 0, 1);
    }
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xc0, 1, 1);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x20);
    HAL_ISP_RegWM(handle, sgwdma, 0x20, 0xff, 0xff);
    return 0;
}

int HAL_ISP_WdmaResetAll(HAL_ISP_HANDLE hnd, ISP_UdmaResetAttr_t *pAttr)
{
    u32 i;
    u32 group;
    u32 chn;

    group = 0;
    chn = 0;
    for (i = 0; i < 3; i++)
    {
        HAL_ISP_WdmaGetGroupChn(i, &group, &chn);
        if (group != 255 && chn != 255)
        {
            HAL_ISP_SetModuleMcgGate(hnd, E_ISP_PIPE_MODULE_WDMA, chn, false);
            HAL_ISP_WdmaReset(hnd, group, chn, pAttr);
            HAL_ISP_WdmaEnable(hnd, group, chn, false);
            HAL_ISP_SetModuleMcgGate(hnd, E_ISP_PIPE_MODULE_WDMA, chn, true);
        }
    }
    return 0;
}

void HAL_ISP_WdmaSwTrigger(HAL_ISP_HANDLE hnd, u32 grp, u32 chn)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_wdma_cfg[grp].sgwdma[chn], 0, 1, 0x100);
}

int HAL_ISP_WdmaEnable(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_wdma_cfg[grp].sgwdma[chn], 0, enable, 1);
    return 0;
}

u8 HAL_ISP_WdmaCalSensorFormat(ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode, bool rgbir)
{
    u8 format;

    switch (precision)
    {
        case E_ISP_DATA_PRECISION_10BPP:
            format = 1;
            break;
        case E_ISP_DATA_PRECISION_12BPP:
            format = 3;
            break;
        default:
            ISP_ERR(2014, "invalid precision:%d\n", precision);
        case E_ISP_DATA_PRECISION_8BPP:
            format = 0;
            break;
        case E_ISP_DATA_PRECISION_16BPP:
            format = 2;
    }
    if (compressMode == E_ISP_COMPRESS_MODE_TO_8BIT)
    {
        return 2;
    }
    if (!rgbir)
    {
        return format;
    }
    return 2;
}

void HAL_ISP_Dma420SwTrigger(HAL_ISP_HANDLE hnd, u32 node, u32 chnNum)
{
    ISP_HalHandle_t *handle = hnd;
    u32 i;

    for (i = 0; i != chnNum; i++)
    {
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma.sgwdma[i], 0, 1, 0x100);
    }
}

void HAL_ISP_Dma420Enable(HAL_ISP_HANDLE hnd, u32 node, bool enable, bool forceRiuMode, u32 chnNum)
{
    ISP_HalHandle_t *handle = hnd;
    u32 i;

    if (forceRiuMode)
    {
        ((u8 *)handle->isp_yuv0_cfg)[65] = (((u8 *)handle->isp_yuv0_cfg)[65] & 0xfb) | (enable << 2);
        ((u8 *)handle->isp0_cfg)[8] = (((u8 *)handle->isp0_cfg)[8] & 0xfd) | (enable << 1);
        return;
    }
    i = 0;
    if (!enable)
    {
        chnNum = 3;
    }
    for (; i != chnNum; i++)
    {
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma.sgwdma[i], 0, enable, 1);
    }
    HAL_ISP_RegWM(handle, handle->isp_yuv0_cfg, 0x20, 0, 0x400);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 4, enable, 2);
}

int HAL_ISP_Dma420BasicConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaBasicAttr_t *pAttrArray, u32 chnNum)
{
    u32 i;
    u16 fifoStart;
    u16 fifoSize;
    ISP_HalHandle_t *handle = hnd;

    fifoSize = 0;
    fifoStart = 0;
    for (i = 0; i != chnNum; i++)
    {
        if (chnNum == 2)
        {
            fifoSize = 2;
            fifoStart = i;
            if (i != 0)
            {
                fifoStart = 1;
            }
        }
        else if (chnNum == 3)
        {
            if (i == 0)
            {
                fifoSize = 2;
                fifoStart = i;
            }
            else
            {
                fifoSize = 1;
                if (i == 1)
                {
                    fifoStart = 2;
                }
                else
                {
                    fifoStart = 3;
                }
            }
        }
        else if (chnNum == 1)
        {
            fifoSize = 3;
            fifoStart = 0;
        }
        else
        {
            ISP_ERR(2134, "chn:%d of dma420 out of range\n", chnNum);
        }
        pAttrArray->reg_fifo_size = fifoSize;
        pAttrArray->reg_fifo_start = fifoStart;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_dma420_cfg.wdma, i, pAttrArray);
        pAttrArray++;
    }
    return 0;
}

int HAL_ISP_Dma420AdvanceConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaAdvanceAttr_t *pAttrArray, u32 chnNum)
{
    int i;
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgwdma *sgwdma;
    u16 *pReqth;

    if (chnNum == 1)
    {
        pAttrArray->reg_reqth = 55;
    }
    else
    {
        pAttrArray->reg_reqth = 24;
        if (chnNum == 2)
        {
            pAttrArray[1].reg_reqth = 24;
        }
        else
        {
            pAttrArray[1].reg_reqth = 16;
            pAttrArray[2].reg_reqth = 16;
        }
    }
    for (i = 0; i != chnNum; i++)
    {
        sgwdma = handle->isp_dma420_cfg.wdma.sgwdma[i];
        if (pAttrArray->pack_mode != E_ISP_DMA_PACK_MODE_INVALID)
        {
            HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma.dmaw[i], 0, pAttrArray->pack_mode, 0xf);
        }
        HAL_ISP_RegWM(handle, sgwdma, 0x2a, pAttrArray->reg_irqlinex, 0xffff);
        pReqth = &pAttrArray->reg_reqth;
        pAttrArray++;
        HAL_ISP_RegWM(handle, sgwdma, 0x14, *pReqth, 0x1ff);
    }
    return 0;
}

int HAL_ISP_Dma420CropConfig(HAL_ISP_HANDLE hnd, u32 node, bool enable, u32 x, u32 y, u32 w, u32 h)
{
    if (enable)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_yuv0_cfg, 0xa2, x, 0x1fff);
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_yuv0_cfg, 0xa4, (s16)w - 1, 0x1fff);
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_yuv0_cfg, 0xa6, y, 0x1fff);
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_yuv0_cfg, 0xa8, (s16)h - 1, 0x1fff);
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_yuv0_cfg, 0xa0, 0, 6);
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_yuv0_cfg, 0xa0, enable, 1);
    return 0;
}

int HAL_ISP_Dma420SetModeConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_Dma420Attr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    u32 cFilter = 1;
    bool yuv422to420Md = false;
    bool yuv420Planer = false;
    bool yuv422SemiPlaner = false;
    bool yuv422Planer = false;
    bool yuv422Pack = false;
    bool yuv444Pack = false;
    bool argbMode = false;
    u8 yLocation = 0;
    u8 uLocation = 0;
    u8 vLocation = 0;

    switch (pAttr->yuvMode)
    {
        case E_ISP_YUV_MODE_420_SEMI_PLANER:
            yuv422to420Md = true;
            break;
        case E_ISP_YUV_MODE_420_PLANER:
            yuv422to420Md = true;
            yuv420Planer = true;
            break;
        case E_ISP_YUV_MODE_422_PACK:
            yuv422Pack = true;
            break;
        case E_ISP_YUV_MODE_422_SEMI_PLANER:
            yuv422SemiPlaner = true;
            break;
        case E_ISP_YUV_MODE_422_PLANER:
            yuv422Planer = true;
            break;
        case E_ISP_YUV_MODE_444_PACK:
            yuv422Pack = true;
            yuv444Pack = true;
            yLocation = 1;
            uLocation = 0;
            vLocation = 2;
            break;
        case E_ISP_YUV_MODE_ARGB:
            yuv422Pack = true;
            yuv444Pack = true;
            argbMode = true;
            yLocation = 1;
            uLocation = 0;
            vLocation = 2;
            break;
        case E_ISP_YUV_MODE_ABGR:
            yuv422Pack = true;
            yuv444Pack = true;
            argbMode = true;
            yLocation = 1;
            uLocation = 2;
            vLocation = 0;
            break;
        case E_ISP_YUV_MODE_BGRA:
            yuv422Pack = true;
            yuv444Pack = true;
            argbMode = true;
            yLocation = 2;
            uLocation = 3;
            vLocation = 1;
            break;
        default:
            break;
    }
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, (cFilter << 2) | (pAttr->swapYC << 1) | pAttr->swapUV, 7);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, yuv422to420Md, 8);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, yuv420Planer, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, yuv422SemiPlaner, 0x20);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, yuv422Planer, 0x40);
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, yuv422Pack, 0x80);
    if (yuv444Pack)
    {
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 6, 0, 0xff);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 6, yLocation, 0x300);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 6, uLocation, 0xc00);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 6, vLocation, 0x3000);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 6, 1, 0x8000);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, argbMode, 0x4000);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0xa0, argbMode, 1);
    }
    else
    {
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 6, 0, 0x8000);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 4, 0, 0x4000);
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0xa0, 0, 1);
    }
    HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma420, 0x84, pAttr->height - 1, 0xffff);
    return 0;
}

int HAL_ISP_Dma420RingModeConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaRingModeAttr_t *pAttrArray, u32 chnNum)
{
    int i;
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgwdma *sgwdma;
    u16 val;
    u16 mask;

    for (i = 0; i != chnNum; i++)
    {
        sgwdma = handle->isp_dma420_cfg.wdma.sgwdma[i];
        HAL_ISP_RegWM(handle, sgwdma, 0x26, pAttrArray->reg_linesm1, 0xffff);
        mask = 48;
        val = 0;
        if (pAttrArray->enable)
        {
            HAL_ISP_RegWM(handle, sgwdma, 0x28, 1, 0x30);
            val = pAttrArray->reg_holdext;
            mask = 192;
        }
        HAL_ISP_RegWM(handle, sgwdma, 0x28, val, mask);
        pAttrArray++;
    }
    return 0;
}

int HAL_ISP_Dma420LowLatencyConfig(HAL_ISP_HANDLE hnd, u32 node, u32 frameIndex, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dma420_cfg.wdma420, 0x6e, (u16)frameIndex & 0xff, 0xff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dma420_cfg.wdma420, 0x6e, enable, 0x4000);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dma420_cfg.wdma420, 0x6e, enable, 0x3000);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dma420_cfg.wdma420, 0x6e, enable, 0x8000);
    return 0;
}

int HAL_ISP_Dma420Reset(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaResetAttr_t *pAttr, u32 chnNum)
{
    int i;
    ISP_HalHandle_t *handle = hnd;

    pAttr->dmaType = E_ISP_DMA_TYPE_IMG;
    pAttr->resetFlag = 3;
    for (i = 0; i != chnNum; i++)
    {
        _HAL_ISP_UdmawChnReset(handle, &handle->isp_dma420_cfg.wdma, i, pAttr);
    }
    HAL_ISP_IspIpSwReset(handle, E_ISP_PIPE_MODULE_DMA420);
    return 0;
}

int HAL_ISP_CmdqIrqInit(HAL_ISP_HANDLE hnd)
{
    int i;
    ISP_CmdqIrq_t *pCmdqIrq;
    void *pRegBase;
    ISP_HalHandle_t *handle = hnd;
    ISP_CmdqIrq_t tempCmdq[19] = {
        {.event = 1, .mask = (void *)0x260740, .force = (void *)0x260744, .clear = (void *)0x260748, .status = (void *)0x26074c, .bit = 1, .triggerBusId = 1},
        {.event = 2, .mask = (void *)0x260740, .force = (void *)0x260744, .clear = (void *)0x260748, .status = (void *)0x26074c, .bit = 7, .triggerBusId = 1},
        {.event = 4, .mask = (void *)0x260550, .force = (void *)0x260554, .clear = (void *)0x260558, .status = (void *)0x26055c, .bit = 15, .triggerBusId = 0},
        {.event = 64, .mask = (void *)0x260740, .force = (void *)0x260744, .clear = (void *)0x260748, .status = (void *)0x26074c, .bit = 15, .triggerBusId = 1},
        {.event = 0x1000, .mask = (void *)0x260540, .force = (void *)0x260544, .clear = (void *)0x260548, .status = (void *)0x26054c, .bit = 1, .triggerBusId = 0},
        {.event = 128, .mask = (void *)0x260750, .force = (void *)0x260754, .clear = (void *)0x260758, .status = (void *)0x26075c, .bit = 3, .triggerBusId = 1},
        {.event = 256, .mask = (void *)0x260540, .force = (void *)0x260544, .clear = (void *)0x260548, .status = (void *)0x26054c, .bit = 13, .triggerBusId = 0},
        {.event = 512, .mask = (void *)0x260540, .force = (void *)0x260544, .clear = (void *)0x260548, .status = (void *)0x26054c, .bit = 15, .triggerBusId = 0},
        {.event = 1024, .mask = (void *)0x260540, .force = (void *)0x260544, .clear = (void *)0x260548, .status = (void *)0x26054c, .bit = 14, .triggerBusId = 0},
        {.event = 2048, .mask = (void *)0x260980, .force = (void *)0x260984, .clear = (void *)0x260988, .status = (void *)0x26098c, .bit = 5, .triggerBusId = 2},
        {.event = 0x4000, .mask = (void *)0x260540, .force = (void *)0x260544, .clear = (void *)0x260548, .status = (void *)0x26054c, .bit = 11, .triggerBusId = 0},
        {.event = 0x8000, .mask = (void *)0x260740, .force = (void *)0x260744, .clear = (void *)0x260748, .status = (void *)0x26074c, .bit = 0, .triggerBusId = 1},
        {.event = 0x10000, .mask = (void *)0x260760, .force = (void *)0x260764, .clear = (void *)0x260768, .status = (void *)0x26076c, .bit = 0, .triggerBusId = 1},
        {.event = 0x20000, .mask = (void *)0x260980, .force = (void *)0x260984, .clear = (void *)0x260988, .status = (void *)0x26098c, .bit = 3, .triggerBusId = 2},
        {.event = 0x40000, .mask = (void *)0x2609a0, .force = (void *)0x2609a4, .clear = (void *)0x2609a8, .status = (void *)0x2609ac, .bit = 3, .triggerBusId = 4},
        {.event = 0x80000, .mask = (void *)0x260990, .force = (void *)0x260994, .clear = (void *)0x260998, .status = (void *)0x26099c, .bit = 5, .triggerBusId = 3},
        {.event = 0x100000, .mask = (void *)0x2609a0, .force = (void *)0x2609a4, .clear = (void *)0x2609a8, .status = (void *)0x2609ac, .bit = 5, .triggerBusId = 4},
        {.event = 0x200000, .mask = (void *)0x260990, .force = (void *)0x260994, .clear = (void *)0x260998, .status = (void *)0x26099c, .bit = 9, .triggerBusId = 3},
        {.event = 0x400000, .mask = (void *)0x2609a0, .force = (void *)0x2609a4, .clear = (void *)0x2609a8, .status = (void *)0x2609ac, .bit = 10, .triggerBusId = 4},
    };
    s16 triggerBusId;
    ISP_CmdqIrq_t *pTempCmdq;

    for (i = 0; i < 19; i++)
    {
        pTempCmdq = &tempCmdq[i];
        pRegBase = HAL_ISP_SysGetRegBase();
        pTempCmdq->mask += (int)pRegBase;
        pRegBase = HAL_ISP_SysGetRegBase();
        pTempCmdq->force += (int)pRegBase;
        pRegBase = HAL_ISP_SysGetRegBase();
        pTempCmdq->clear += (int)pRegBase;
        pRegBase = HAL_ISP_SysGetRegBase();
        pTempCmdq->status += (int)pRegBase;
        if (pTempCmdq->triggerBusId < 5)
        {
            triggerBusId = pTempCmdq->triggerBusId + 51;
        }
        else
        {
            triggerBusId = -1;
        }
        pTempCmdq->triggerBusId = triggerBusId;
    }
    handle->cmdqNum = 19;
    pCmdqIrq = ISP_SYS_MemCalloc(19, sizeof(*pCmdqIrq));
    handle->cmdqIrq = pCmdqIrq;
    if (pCmdqIrq != NULL)
    {
        CamOsMemcpy(pCmdqIrq, tempCmdq, sizeof(tempCmdq));
        return 0;
    }
    ISP_ERR(2433, "alloc for cmdqIrq failed\n");
    return -1;
}

int HAL_ISP_CmdqIrqDeinit(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;

    ISP_SYS_MemRelease(&handle->cmdqIrq);
    handle->cmdqNum = 0;
    return 0;
}

static ISP_CmdqIrq_t *_HAL_ISP_CmdqIrqGet(HAL_ISP_HANDLE hnd, u32 event)
{
    int i;
    ISP_HalHandle_t *handle = hnd;

    for (i = 0; i < handle->cmdqNum; i++)
    {
        if (handle->cmdqIrq[i].event == event)
        {
            return &handle->cmdqIrq[i];
        }
    }
    return NULL;
}

static void _HAL_ISP_CmdqIrqOperation(HAL_ISP_HANDLE hnd, u32 event, ISP_CmdqOpType_e type, u32 data)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_CmdqIrq_t *cmdq = _HAL_ISP_CmdqIrqGet(handle, event);

    if (cmdq == NULL)
    {
        ISP_ERR(2475, "event=%#x not support\n", event);
        return;
    }
    switch (type)
    {
        case E_ISP_CMDQ_OP_TYPE_FORCE:
            HAL_ISP_RegWM(handle, cmdq->force, 0, data, 1 << cmdq->bit);
            break;
        case E_ISP_CMDQ_OP_TYPE_POLL:
            HAL_ISP_RegPoll(handle, cmdq->status, 0, 1 << cmdq->bit, 1 << cmdq->bit, data);
            break;
        case E_ISP_CMDQ_OP_TYPE_CLEAR:
            HAL_ISP_RegWM(handle, cmdq->clear, 0, data, 1 << cmdq->bit);
            break;
        default:
            HAL_ISP_RegWM(handle, cmdq->mask, 0, data, 1 << cmdq->bit);
            break;
    }
}

void HAL_ISP_CmdqIrqClear(HAL_ISP_HANDLE hnd, u32 event)
{
    _HAL_ISP_CmdqIrqOperation(hnd, event, E_ISP_CMDQ_OP_TYPE_CLEAR, 1);
}

void HAL_ISP_CmdqIrqMask(HAL_ISP_HANDLE hnd, u32 event, bool enable)
{
    _HAL_ISP_CmdqIrqOperation(hnd, event, E_ISP_CMDQ_OP_TYPE_MASK, enable);
}

void HAL_ISP_CmdqIrqForceTrigger(HAL_ISP_HANDLE hnd, u32 event, bool enable)
{
    _HAL_ISP_CmdqIrqOperation(hnd, event, E_ISP_CMDQ_OP_TYPE_FORCE, enable);
}

void HAL_ISP_CmdqIrqPoll(HAL_ISP_HANDLE hnd, u32 event, u32 pollTimeUs)
{
    _HAL_ISP_CmdqIrqOperation(hnd, event, E_ISP_CMDQ_OP_TYPE_POLL, pollTimeUs);
}

int HAL_ISP_CmdqGetTriggerBusId(HAL_ISP_HANDLE hnd, u32 event)
{
    ISP_CmdqIrq_t *cmdq = _HAL_ISP_CmdqIrqGet(hnd, event);

    if (cmdq == NULL)
    {
        ISP_ERR(2524, "event=%#x not support\n", event);
        return -1;
    }
    return cmdq->triggerBusId;
}

u32 HAL_ISP_CmdqGetWaitEvents(HAL_ISP_HANDLE hnd)
{
    int i;
    u32 event = 0;
    ISP_CmdqIrq_t *cmdq;
    ISP_HalHandle_t *handle = hnd;

    for (i = 0; i < handle->cmdqNum; i++)
    {
        cmdq = &handle->cmdqIrq[i];
        if (((*(u16 *)cmdq->mask >> cmdq->bit) & 1) == 0)
        {
            event |= cmdq->event;
        }
    }
    return event;
}

static u32 _HAL_ISP_CacheLineAlign(u32 size)
{
    return (size + CamOsGetCacheLineSize() - 1) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize();
}

int HAL_ISP_CmdqGetBufferSizePerFrame(u32 *buf, u32 num)
{
    switch (num)
    {
        case 1:
            buf[0] = _HAL_ISP_CacheLineAlign(0xb070);
            return 0;
        case 3:
            buf[0] = _HAL_ISP_CacheLineAlign(0x3955);
            buf[1] = _HAL_ISP_CacheLineAlign(0x3070);
            buf[2] = _HAL_ISP_CacheLineAlign(0xb070);
            return 0;
        default:
            return -1;
    }
}

u16 HAL_ISP_GetDebugFenceIdMask(HAL_ISP_HANDLE hnd, u16 id, u16 mask)
{
    ISP_HalHandle_t *handle = hnd;
    u32 fenceId;

    switch (id)
    {
        case 0:
            fenceId = handle->isp0_cfg->reg_isp_sw_used0;
            break;
        case 1:
            fenceId = handle->isp0_cfg->reg_isp_sw_used1;
            break;
        case 2:
            fenceId = handle->isp0_cfg->reg_isp_sw_used2;
            break;
        case 3:
            fenceId = handle->isp0_cfg->reg_isp_sw_used3;
            break;
        case 4:
            fenceId = handle->isp0_cfg->reg_isp_sw_used4;
            break;
        case 5:
            fenceId = handle->isp0_cfg->reg_isp_sw_used5;
            break;
        case 6:
            fenceId = handle->isp0_cfg->reg_isp_sw_used6;
            break;
        case 7:
            fenceId = handle->isp0_cfg->reg_isp_sw_used7;
            break;
        case 8:
            fenceId = handle->isp0_cfg->reg_isp_sw_used8;
            break;
        case 9:
            fenceId = handle->isp0_cfg->reg_isp_sw_used9;
            break;
        case 10:
            fenceId = handle->isp0_cfg->reg_isp_sw_used10;
            break;
        case 11:
            fenceId = handle->isp0_cfg->reg_isp_sw_used11;
            break;
        case 12:
            fenceId = handle->isp0_cfg->reg_isp_sw_used12;
            break;
        case 13:
            fenceId = handle->isp0_cfg->reg_isp_sw_used13;
            break;
        default:
            fenceId = 0;
    }
    return (u16)((int)(fenceId & mask) >> HAL_ISP_RegBitShift(mask));
}

u16 HAL_ISP_GetDebugFenceId(HAL_ISP_HANDLE hnd, u16 id)
{
    return HAL_ISP_GetDebugFenceIdMask(hnd, id, 0xffff);
}

u16 HAL_ISP_SetDebugFenceIdMask(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId, u16 mask)
{
    u16 preFenceId;
    u16 offset;

    preFenceId = HAL_ISP_GetDebugFenceIdMask(hnd, id, mask);
    switch (id)
    {
        case 0:
            offset = 224;
            break;
        case 1:
            offset = 226;
            break;
        case 2:
            offset = 228;
            break;
        case 3:
            offset = 230;
            break;
        case 4:
            offset = 232;
            break;
        case 5:
            offset = 234;
            break;
        case 6:
            offset = 236;
            break;
        case 7:
            offset = 238;
            break;
        case 8:
            offset = 240;
            break;
        case 9:
            offset = 242;
            break;
        case 10:
            offset = 244;
            break;
        case 11:
            offset = 246;
            break;
        case 12:
            offset = 248;
            break;
        case 13:
            offset = 250;
            break;
        default:
            return preFenceId;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, offset, fenceId, mask);
    return preFenceId;
}

u16 HAL_ISP_SetDebugFenceId(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId)
{
    return HAL_ISP_SetDebugFenceIdMask(hnd, id, fenceId, 0xffff);
}

void HAL_ISP_PollingDebugFenceIdMask(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId, u16 mask, u32 timeoutUs)
{
    u16 offset;

    switch (id)
    {
        case 0:
            offset = 224;
            break;
        case 1:
            offset = 226;
            break;
        case 2:
            offset = 228;
            break;
        case 3:
            offset = 230;
            break;
        case 4:
            offset = 232;
            break;
        case 5:
            offset = 234;
            break;
        case 6:
            offset = 236;
            break;
        case 7:
            offset = 238;
            break;
        case 8:
            offset = 240;
            break;
        case 9:
            offset = 242;
            break;
        case 10:
            offset = 244;
            break;
        case 11:
            offset = 246;
            break;
        case 12:
            offset = 248;
            break;
        case 13:
            offset = 250;
            break;
        default:
            return;
    }
    HAL_ISP_RegPoll(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, offset, fenceId, mask, timeoutUs);
}

void HAL_ISP_PollingDebugFenceId(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId, u32 timeoutUs)
{
    HAL_ISP_PollingDebugFenceIdMask(hnd, id, fenceId, 0xffff, timeoutUs);
}

u16 HAL_ISP_GetRunMode(HAL_ISP_HANDLE hnd, u16 chn)
{
    return HAL_ISP_GetDebugFenceIdMask(hnd, 8, 15 << (chn << 2));
}

u16 HAL_ISP_SetRunMode(HAL_ISP_HANDLE hnd, u16 chn, u16 mode)
{
    u16 runMode;

    runMode = HAL_ISP_GetRunMode(hnd, chn);
    HAL_ISP_SetDebugFenceIdMask(hnd, 8, mode, 15 << (chn << 2));
    return runMode;
}

int HAL_ISP_BayeriirDepth(u32 dnrLevel)
{
    s8 depth = 0;

    switch (dnrLevel)
    {
        case 3:
            depth = 120;
            break;
        case 4:
            depth = 2;
            break;
        case 5:
            depth = 2;
            break;
    }
    return depth;
}

bool HAL_ISP_BayeriirIsMode(u32 dnrLevel)
{
    return HAL_ISP_BayeriirDepth(dnrLevel) != 0;
}

int HAL_ISP_BayeriirEngineEnable(HAL_ISP_HANDLE hnd, u32 engine, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dnr00_cfg, 6, enable, 2);
    return 0;
}

static void _HAL_ISP_DnrGetBitDepth(u32 dnrLevel, ISP_DnrBitDepth_e *pDnrBit, ISP_DnrBitDepth_e *pTnrBit)
{
    ISP_DnrBitDepth_e dnrBit = E_ISP_DNR_BIT_DEPTH_0;
    ISP_DnrBitDepth_e tnrBit = E_ISP_DNR_BIT_DEPTH_0;

    switch (dnrLevel)
    {
        case 1:
            dnrBit = E_ISP_DNR_BIT_DEPTH_8;
            tnrBit = E_ISP_DNR_BIT_DEPTH_DSC_6PP;
            break;
        case 2:
            dnrBit = E_ISP_DNR_BIT_DEPTH_8;
            tnrBit = E_ISP_DNR_BIT_DEPTH_DSC_7PP;
            break;
        case 3:
            dnrBit = E_ISP_DNR_BIT_DEPTH_DSC_12PP;
            tnrBit = E_ISP_DNR_BIT_DEPTH_0;
            break;
        case 4:
            dnrBit = E_ISP_DNR_BIT_DEPTH_8;
            tnrBit = E_ISP_DNR_BIT_DEPTH_0;
            break;
        case 5:
            dnrBit = E_ISP_DNR_BIT_DEPTH_8;
            tnrBit = E_ISP_DNR_BIT_DEPTH_DSC_7PP;
            break;
        case 6:
            dnrBit = E_ISP_DNR_BIT_DEPTH_12;
            tnrBit = E_ISP_DNR_BIT_DEPTH_10;
            break;
        default:
            break;
    }
    if (pDnrBit != NULL)
    {
        *pDnrBit = dnrBit;
    }
    if (pTnrBit != NULL)
    {
        *pTnrBit = tnrBit;
    }
}

static u32 _HAL_ISP_DnrCalRefHeight(u32 dnrLevel, u32 width, u32 height)
{
    ISP_DnrBitDepth_e dnrBit;

    dnrBit = E_ISP_DNR_BIT_DEPTH_0;
    _HAL_ISP_DnrGetBitDepth(dnrLevel, &dnrBit, NULL);
    if (dnrBit == E_ISP_DNR_BIT_DEPTH_DSC_12PP)
    {
        height = _HAL_ISP_DscCalReqNum(dnrLevel, width, height >> 1, E_ISP_DSC_RET_CASE_SENSOR_VSIZE);
        return height;
    }
    if (!HAL_ISP_BayeriirIsMode(dnrLevel))
    {
        height = ((height + 3) >> 2) << 1;
    }
    return height;
}

static u32 _HAL_ISP_DnrCalRefReqNum(u32 dnrLevel, u32 bnRatio, u32 width)
{
    u32 refReqNum;
    u32 kernelWidth;
    ISP_DnrBitDepth_e dnrBit;

    if (bnRatio != 2)
    {
        kernelWidth = width + 3;
    }
    else
    {
        kernelWidth = width + 7;
    }
    dnrBit = E_ISP_DNR_BIT_DEPTH_0;
    if (bnRatio != 2)
    {
        kernelWidth = (kernelWidth >> 1) & 0x7ffffffe;
    }
    else
    {
        kernelWidth = (kernelWidth >> 2) & 0x3ffffffe;
    }
    refReqNum = HAL_ISP_BayeriirIsMode(dnrLevel);
    if (refReqNum)
    {
        kernelWidth = width;
    }
    _HAL_ISP_DnrGetBitDepth(dnrLevel, &dnrBit, NULL);
    if (dnrBit == E_ISP_DNR_BIT_DEPTH_12)
    {
        kernelWidth = (kernelWidth + 9) / 10;
        return kernelWidth;
    }
    if (dnrBit == E_ISP_DNR_BIT_DEPTH_DSC_12PP)
    {
        kernelWidth = _HAL_ISP_DscCalReqNum(dnrLevel, width, 0, E_ISP_DSC_RET_CASE_WIDTH);
        return kernelWidth;
    }
    kernelWidth = (kernelWidth + 15) >> 4;
    return kernelWidth;
}

static u32 _HAL_ISP_DnrCalHistReqNum(u32 bnRatio, u32 width)
{
    u32 kernelWidth;

    if (bnRatio == E_ISP_DNR_PREHIST_DS_4)
    {
        kernelWidth = ((width + 7) >> 2) & 0x3ffffffe;
    }
    else
    {
        kernelWidth = ((width + 3) >> 1) & 0x7ffffffe;
    }
    return ((kernelWidth >> 1) + 32) >> 5;
}

void HAL_ISP_DnrCalBufSize(ISP_DnrData_t *pDnrData)
{
    u32 reqWidth;
    ISP_DnrPreHistDs_e dsMode;

    dsMode = pDnrData->bnRatio;
    pDnrData->histReqSize = _HAL_ISP_DnrCalHistReqNum(dsMode, pDnrData->width) * ((pDnrData->height + 3) >> 2) * 2 * 16;
    reqWidth = _HAL_ISP_DnrCalRefReqNum(pDnrData->level, dsMode, pDnrData->width);
    pDnrData->refReqSize = reqWidth * _HAL_ISP_DnrCalRefHeight(pDnrData->level, pDnrData->width, pDnrData->height) * 16;
    pDnrData->motReqSize = HAL_ISP_TnrCalBufSize(pDnrData->level, pDnrData->width, pDnrData->height, pDnrData->tnrRingMode);
}

int HAL_ISP_DnrSetCtrlParam(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_DnrBitDepth_e dnrBit = E_ISP_DNR_BIT_DEPTH_0;
    u32 bnRatio = pDnrData->bnRatio;

    pDnrData->dnrRingMode = false;
    _HAL_ISP_DnrGetBitDepth(pDnrData->level, &dnrBit, NULL);
    if (dnrBit == E_ISP_DNR_BIT_DEPTH_12)
    {
        HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x60, 0, 1);
    }
    else
    {
        HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x60, 1, 1);
        if (dnrBit == E_ISP_DNR_BIT_DEPTH_DSC_12PP)
        {
            HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x60, 0, 0x10);
            pDnrData->dnrRingMode = true;
        }
        else
        {
            HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x60, 1, 0x10);
        }
    }
    HAL_ISP_RegWM(handle, handle->isp_dnr00_cfg, 0xd0, bnRatio, 3);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x40, _HAL_ISP_DnrCalRefReqNum(pDnrData->level, bnRatio, pDnrData->width), 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dnr03_cfg, 0x42, _HAL_ISP_DnrCalHistReqNum(bnRatio, pDnrData->width), 0xffff);
    return 0;
}

int HAL_ISP_DnrRingModeConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *sgrdma = handle->isp_dnr_rdma_cfg.sgrdma[0];
    volatile hal_reg_isp_sgwdma *sgwdma = handle->isp_dnr_wdma_cfg.sgwdma[0];
    u32 reqNum;
    u32 reqHeight;
    u32 bufHeight;
    u32 originAddr;

    if (!pDnrData->dnrRingMode)
    {
        pRingRecord->actualHeight = 0;
        pRingRecord->offset = 0;
        pRingRecord->currentAddr = 0;
        HAL_ISP_RegWM(handle, sgrdma, 0x28, 0, 0x30);
        HAL_ISP_RegWM(handle, sgwdma, 0x28, 0, 0x30);
        return 0;
    }
    reqNum = _HAL_ISP_DnrCalRefReqNum(pDnrData->level, pDnrData->bnRatio, pDnrData->width);
    reqHeight = _HAL_ISP_DnrCalRefHeight(pDnrData->level, pDnrData->width, pDnrData->height);
    bufHeight = pDnrData->refReqSize / (reqNum << 4);
    originAddr = pDnrData->refWdmaAddr[0] >> 4;
    pRingRecord->originAddr = originAddr;
    if (pRingRecord->currentAddr == 0)
    {
        pRingRecord->lastAddr = originAddr;
        pRingRecord->currentAddr = originAddr;
    }
    else
    {
        pRingRecord->actualHeight = bufHeight;
        pRingRecord->lastAddr = pRingRecord->currentAddr;
        pRingRecord->lastOffset = pRingRecord->offset;
        pRingRecord->offset = (pRingRecord->offset + reqHeight) % bufHeight;
        pRingRecord->currentAddr = originAddr + pRingRecord->offset * reqNum;
    }
    HAL_ISP_RegWM(handle, sgrdma, 0x28, 2, 0x30);
    HAL_ISP_RegWM(handle, sgrdma, 0x28, 2, 0xc0);
    HAL_ISP_RegWM(handle, sgrdma, 0x26, bufHeight - 1, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 8, reqNum, 0x7fff);
    HAL_ISP_RegWM(handle, sgrdma, 6, pRingRecord->lastOffset, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0x10, pRingRecord->lastAddr, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0x12, pRingRecord->lastAddr >> 16, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x28, 2, 0x30);
    HAL_ISP_RegWM(handle, sgwdma, 0x28, 2, 0xc0);
    HAL_ISP_RegWM(handle, sgwdma, 0x26, bufHeight - 1, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 8, reqNum, 0x7fff);
    HAL_ISP_RegWM(handle, sgwdma, 6, pRingRecord->offset, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x10, pRingRecord->currentAddr, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x12, pRingRecord->currentAddr >> 16, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    return 0;
}

int HAL_ISP_DnrInjectBuf(ISP_ChnData_t *pChnData)
{
    ISP_DnrData_t *pDnrData = &pChnData->dnrData;
    ISP_InjectBufInfo_t *pInjectInfo;

    pInjectInfo = pChnData->pInjectInfo[E_ISP_DUMP_BUF_TYPE_3DNR_REF];
    if (pInjectInfo != NULL && pInjectInfo->buf.valid)
    {
        pDnrData->refRdmaAddr[0] = pInjectInfo->buf.miuAddr;
    }
    else
    {
        pDnrData->refRdmaAddr[0] = pDnrData->refWdmaAddr[0];
    }
    pInjectInfo = pChnData->pInjectInfo[E_ISP_DUMP_BUF_TYPE_3DNR_MOTION];
    if (pInjectInfo != NULL && pInjectInfo->buf.valid)
    {
        pDnrData->histRdmaAddr[0] = pInjectInfo->buf.miuAddr;
    }
    else
    {
        pDnrData->histRdmaAddr[0] = pDnrData->histWdmaAddr[0];
    }
    return 0;
}

int HAL_ISP_DnrDmaConfig(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_UdmaBasicAttr_t refAttr;
    ISP_UdmaBasicAttr_t histAttr;

    memset(&refAttr, 0, sizeof(refAttr));
    memset(&histAttr, 0, sizeof(histAttr));
    refAttr.reg_width = _HAL_ISP_DnrCalRefReqNum(pDnrData->level, pDnrData->bnRatio, pDnrData->width);
    refAttr.reg_pitch = refAttr.reg_width;
    refAttr.reg_width_pixels = refAttr.reg_width;
    refAttr.reg_height = _HAL_ISP_DnrCalRefHeight(pDnrData->level, pDnrData->width, pDnrData->height);
    histAttr.reg_width = _HAL_ISP_DnrCalHistReqNum(pDnrData->bnRatio, pDnrData->width);
    histAttr.reg_pitch = histAttr.reg_width;
    histAttr.reg_width_pixels = histAttr.reg_width;
    histAttr.reg_height = ((pDnrData->height + 3) >> 2) << 1;
    refAttr.reg_addr = pDnrData->refRdmaAddr[0] >> 4;
    histAttr.reg_addr = pDnrData->histRdmaAddr[0] >> 4;
    _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_dnr_rdma_cfg, 0, &refAttr);
    _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_dnr_rdma_cfg, 1, &histAttr);
    refAttr.reg_addr = pDnrData->refWdmaAddr[0] >> 4;
    histAttr.reg_addr = pDnrData->histWdmaAddr[0] >> 4;
    _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_dnr_wdma_cfg, 0, &refAttr);
    _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_dnr_wdma_cfg, 1, &histAttr);
    return 0;
}

int HAL_ISP_DnrEngineEnable(HAL_ISP_HANDLE hnd, u32 engine, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_dnr_rdma_cfg.sgrdma[0], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_dnr_wdma_cfg.sgwdma[0], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_dnr_rdma_cfg.sgrdma[1], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_dnr_wdma_cfg.sgwdma[1], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_dnr00_cfg, 6, enable, 1);
    return 0;
}

int HAL_ISP_Dnr1stFrameConfig(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dnr00_cfg, 8, 1, 1);
    return 0;
}

int HAL_ISP_Dnr1stFrameConfigEx(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData)
{
    ISP_HalHandle_t *handle = hnd;
    u16 offset;

    if (engine == 0)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd8, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd8, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd8, 0, 1);
        offset = 216;
        HAL_ISP_RegWM(handle, handle->isp0_cfg, offset, 1, 1);
        return 0;
    }
    if (engine == 1)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xda, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xda, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xda, 0, 1);
        offset = 218;
        HAL_ISP_RegWM(handle, handle->isp0_cfg, offset, 1, 1);
        return 0;
    }
    if (engine != 2 && engine != 3)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xdc, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xdc, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xdc, 0, 1);
    offset = 220;
    HAL_ISP_RegWM(handle, handle->isp0_cfg, offset, 1, 1);
    return 0;
}

int HAL_ISP_DnrReset(HAL_ISP_HANDLE hnd, u32 engine, ISP_UdmaResetAttr_t *pAttr)
{
    int i;
    ISP_HalHandle_t *handle = hnd;

    pAttr->resetFlag = 1;
    pAttr->dmaType = E_ISP_DMA_TYPE_DNR;
    for (i = 0; i < 2; i++)
    {
        _HAL_ISP_UdmarChnReset(handle, &handle->isp_dnr_rdma_cfg, i, pAttr);
        _HAL_ISP_UdmawChnReset(handle, &handle->isp_dnr_wdma_cfg, i, pAttr);
    }
    pAttr->dmaType = E_ISP_DMA_TYPE_TNR;
    _HAL_ISP_UdmarChnReset(handle, &handle->isp_tnr_rdma_cfg, 0, pAttr);
    _HAL_ISP_UdmawChnReset(handle, &handle->isp_tnr_wdma_cfg, 0, pAttr);
    for (i = 0; i < 10; i++)
    {
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc1_cfg, 2, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].dec1_cfg, 2, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 0, 0x80);
    }
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc1_cfg, 2, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].dec1_cfg, 2, 1, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x10, 1, 0x80);
    pAttr->resetFlag = 2;
    _HAL_ISP_UdmarChnReset(handle, &handle->isp_tnr_rdma_cfg, 0, pAttr);
    _HAL_ISP_UdmawChnReset(handle, &handle->isp_tnr_wdma_cfg, 0, pAttr);
    HAL_ISP_IspIpSwReset(handle, E_ISP_PIPE_MODULE_TNR);
    pAttr->dmaType = E_ISP_DMA_TYPE_DNR;
    for (i = 0; i < 2; i++)
    {
        _HAL_ISP_UdmarChnReset(handle, &handle->isp_dnr_rdma_cfg, i, pAttr);
        _HAL_ISP_UdmawChnReset(handle, &handle->isp_dnr_wdma_cfg, i, pAttr);
    }
    HAL_ISP_IspIpSwReset(handle, E_ISP_PIPE_MODULE_DNR);
    return 0;
}

static int _HAL_ISP_DscGetBpp(u32 level)
{
    ISP_DnrBitDepth_e dscBit;

    dscBit = E_ISP_DNR_BIT_DEPTH_0;
    _HAL_ISP_DnrGetBitDepth(level, NULL, &dscBit);
    if (dscBit == E_ISP_DNR_BIT_DEPTH_0)
    {
        dscBit = HAL_ISP_BayeriirDepth(level);
    }
    return dscBit;
}

static bool _HAL_ISP_DscIsMode(u32 level)
{
    return (u32)_HAL_ISP_DscGetBpp(level) - 60 < 61;
}

static u32 _HAL_ISP_DscCalReqNum(u32 dnrLevel, u32 width, u32 height, ISP_DscRet_e retCase)
{
    u32 ppsBitsPerPixel;
    u32 ppsChunkSize;
    u32 ppsWidthNum;
    u32 ppsWidthPixelsByte;
    int dscBpp = _HAL_ISP_DscGetBpp(dnrLevel);

    if (dscBpp < E_ISP_DNR_BIT_DEPTH_DSC_6PP || dscBpp > E_ISP_DNR_BIT_DEPTH_DSC_12PP)
    {
        return 0;
    }
    ppsBitsPerPixel = (dscBpp << 5) / 10;
    ppsChunkSize = ((ppsBitsPerPixel * (width >> 1) >> 4) + 7) >> 3;
    ppsWidthNum = ((ppsChunkSize + 5) / 6 + 15) >> 4;
    switch (retCase)
    {
        case E_ISP_DSC_RET_CASE_BITS_PERPIXEL:
            return ppsBitsPerPixel;
        case E_ISP_DSC_RET_CASE_CHUNK_SIZE:
            return ppsChunkSize;
        case E_ISP_DSC_RET_CASE_SENSOR_VSIZE:
            ppsWidthPixelsByte = ppsWidthNum * 16 * 6;
            return (ppsChunkSize * height + ppsWidthPixelsByte + 143) / ppsWidthPixelsByte + 1;
        default:
            return ppsWidthNum * 6;
    }
}

int HAL_ISP_DscConfigMode(HAL_ISP_HANDLE hnd, u32 level)
{
    if (!_HAL_ISP_DscIsMode(level))
    {
        return 0;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dsc_cfg[1].enc0_cfg, 0x5e, 1, 1);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dsc_cfg[1].enc0_cfg, 0x26, 2, 0x60);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dsc_cfg[1].enc0_cfg, 0x1a, 1, 0x40);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_dsc_cfg[1].enc0_cfg, 0x1a, 1, 0x100);
    return 0;
}

int HAL_ISP_DscConfigSwing(HAL_ISP_HANDLE hnd, u32 level, u64 frameCount)
{
    ISP_HalHandle_t *handle = hnd;
    u16 mapSbit = handle->isp_dsc_cfg[1].enc0_cfg->reg_dsc_mmap_swing_sbit;
    bool dscMode = _HAL_ISP_DscIsMode(level);
    u16 qrSbit = handle->isp_dsc_cfg[1].enc0_cfg->reg_dsc_qr_swing_sbit;
    int dscBit = _HAL_ISP_DscGetBpp(level);

    if (!dscMode)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x5e, 0, 1);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, frameCount & 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, frameCount & 1, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x26, frameCount & 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x26, frameCount & 1, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x26, frameCount & 1, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xc0, (frameCount >> mapSbit) & 0xf, 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xf8, (frameCount >> qrSbit) & 3, 0x30);
    if (HAL_ISP_BayeriirIsMode(level))
    {
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0, 1, 2);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa0, 7, 0x1c00);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa0, 5, 0xe000);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 3, 7);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 1, 0x38);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 0, 0x1c0);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 2, 0xe00);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 4, 0x7000);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa4, 6, 7);
    }
    else
    {
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0, 0, 2);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa0, 3, 0x1c00);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa0, 1, 0xe000);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 0, 7);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 2, 0x38);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 3, 0x1c0);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 1, 0xe00);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa2, 0, 0x7000);
        HAL_ISP_RegWM(handle, handle->isp_dnr07_cfg, 0xa4, 2, 7);
    }
    if (dscBit == E_ISP_DNR_BIT_DEPTH_DSC_6PP)
    {
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, 1, 0xc00);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x60, 0x55, 0xff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x62, 0x33, 0xff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xf4, 0, 0x1ff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xf6, 0, 0x3ff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xe8, 0x3ff, 0x3ff);
    }
    else
    {
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, 0, 0xc00);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x60, 0xaa, 0xff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x62, 0xaa, 0xff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xf4, 0x1fc, 0x1ff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xf6, 0x1fc, 0x3ff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xe8, 0, 0x3ff);
    }
    return 0;
}

int HAL_ISP_DscConfigPPS(HAL_ISP_HANDLE hnd, u32 engine, u32 level, u32 width, u32 height)
{
    int i;
    int ret = 0;
    ISP_HalHandle_t *handle = hnd;
    ISP_DnrBitDepth_e tnrBit = E_ISP_DNR_BIT_DEPTH_0;
    int bpp;
    bool isYuv420;
    u32 reqNum;
    HAL_ISP_DscRangeCfg_t *pRange;
    HAL_ISP_DscCfg_t *ptDscCodec = NULL;
    HAL_ISP_DscCmdArgs_t *ptDscCmdArgs = NULL;

    if (!_HAL_ISP_DscIsMode(level))
    {
        return 0;
    }
    if (!HAL_ISP_TnrIsEnable(handle, level))
    {
        height >>= 1;
    }
    ptDscCodec = ISP_SYS_MemAlloc(sizeof(HAL_ISP_DscCfg_t));
    if (ptDscCodec == NULL)
    {
        ISP_ERR(3580, "alloc mem dsc codec fail, exit config pps\n");
        ISP_SYS_MemRelease(&ptDscCodec);
        return -1;
    }
    ptDscCmdArgs = ISP_SYS_MemAlloc(sizeof(HAL_ISP_DscCmdArgs_t));
    if (ptDscCmdArgs == NULL)
    {
        ISP_ERR(3588, "alloc mem for cmd args fail, exit config pps\n");
        ret = -1;
    }
    else
    {
        _HAL_ISP_DnrGetBitDepth(level, NULL, &tnrBit);
        isYuv420 = HAL_ISP_TnrConvertYuvFormat(level) == E_ISP_YUV_FORMAT_420;
        reqNum = _HAL_ISP_DscCalReqNum(level, width, height, E_ISP_DSC_RET_CASE_CHUNK_SIZE);
        bpp = _HAL_ISP_DscGetBpp(level);
        HAL_ISP_InitDsc(width, height, bpp, isYuv420, ptDscCmdArgs, ptDscCodec);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 4, ptDscCodec->bits_per_pixel, 0x3ff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 6, height, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 8, width, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xa, height, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xc, width, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0xe, reqNum, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 2, ptDscCodec->bits_per_component, 0xf);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 2, ptDscCodec->linebuf_depth, 0xf0);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 2, ptDscCodec->block_pred_enable, 0x100);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 2, ptDscCodec->convert_rgb, 0x200);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 2, ptDscCodec->simple_422, 0x400);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x24, ptDscCodec->native_420, 0x400);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x24, ptDscCodec->native_422, 0x800);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x10, ptDscCodec->initial_xmit_delay, 0x3ff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x12, ptDscCodec->initial_dec_delay, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x14, ptDscCodec->initial_scale_value, 0x3f);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x16, ptDscCodec->scale_increment_interval, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x18, ptDscCodec->scale_decrement_interval, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, ptDscCodec->first_line_bpg_ofs, 0x1f);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1c, ptDscCodec->nfl_bpg_offset, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1e, ptDscCodec->slice_bpg_offset, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x20, ptDscCodec->initial_offset, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x22, ptDscCodec->final_offset, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x24, ptDscCodec->flatness_min_qp, 0x1f);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x24, ptDscCodec->flatness_max_qp, 0x3e0);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x26, ptDscCodec->second_line_bpg_ofs, 0x1f);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x28, ptDscCodec->nsl_bpg_offset, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x2a, ptDscCodec->second_line_ofs_adj, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x2c, ptDscCodec->rc_model_size, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x2e, ptDscCodec->rc_edge_factor, 0xf);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x2e, ptDscCodec->rc_quant_incr_limit0, 0x1f0);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x2e, ptDscCodec->rc_quant_incr_limit1, 0x3e00);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x30, ptDscCodec->rc_tgt_offset_hi, 0xf);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x30, ptDscCodec->rc_tgt_offset_lo, 0xf0);
        for (i = 0; i < 14; i++)
        {
            HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x32 + i / 2 * 2, ptDscCodec->rc_buf_thresh[i] >> 6, i % 2 == 0 ? 0xff : 0xff00);
        }
        for (i = 0; i < 15; i++)
        {
            pRange = &ptDscCodec->rc_range_parameters[i];
            HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x40 + i * 2, (pRange->range_min_qp << 11) | ((pRange->range_max_qp & 0x1f) << 6) | (pRange->range_bpg_offset & 0x3f), 0xffff);
        }
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, 0, 0xc00);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc0_cfg, 0x1a, 0, 0x1000);
        HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].dec0_cfg, 0x80, 1, 1);
    }
    ISP_SYS_MemRelease(&ptDscCmdArgs);
    ptDscCmdArgs = NULL;
    ISP_SYS_MemRelease(&ptDscCodec);
    return ret;
}

ISP_YuvFormat_e HAL_ISP_TnrConvertYuvFormat(u32 dnrLevel)
{
    switch (dnrLevel)
    {
        case 1:
        case 2:
        case 5:
            return E_ISP_YUV_FORMAT_420;
        default:
            return E_ISP_YUV_FORMAT_422;
    }
}

u32 HAL_ISP_TnrCalReqNum(u32 dnrLevel, u32 width, u32 height)
{
    u32 reqNum;
    ISP_YuvFormat_e yuvFrmt;
    ISP_DnrBitDepth_e tnrBit = E_ISP_DNR_BIT_DEPTH_0;

    _HAL_ISP_DnrGetBitDepth(dnrLevel, NULL, &tnrBit);
    yuvFrmt = HAL_ISP_TnrConvertYuvFormat(dnrLevel);
    switch (tnrBit)
    {
        case E_ISP_DNR_BIT_DEPTH_DSC_6PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_7PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_8PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_9PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_10PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_12PP:
            return _HAL_ISP_DscCalReqNum(dnrLevel, width, 0, E_ISP_DSC_RET_CASE_WIDTH);
        case E_ISP_DNR_BIT_DEPTH_10:
            if (yuvFrmt == E_ISP_YUV_FORMAT_422)
            {
                return (width + 5) / 6;
            }
            return (width + 7) >> 3;
        default:
            reqNum = (width + 31) >> 5;
            if (yuvFrmt != E_ISP_YUV_FORMAT_422)
            {
                reqNum = (reqNum + 1) * 3 >> 2;
            }
            return reqNum * 3;
    }
}

u32 HAL_ISP_TnrCalBufSize(u32 dnrLevel, u32 width, u32 height, bool ringMode)
{
    ISP_DnrBitDepth_e tnrBit = E_ISP_DNR_BIT_DEPTH_0;
    u32 reqWidth;
    u32 reqHeight;
    u32 ringLine = ringMode ? 16 : 0;

    _HAL_ISP_DnrGetBitDepth(dnrLevel, NULL, &tnrBit);
    switch (tnrBit)
    {
        case E_ISP_DNR_BIT_DEPTH_0:
            return 0;
        case E_ISP_DNR_BIT_DEPTH_DSC_6PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_7PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_8PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_9PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_10PP:
        case E_ISP_DNR_BIT_DEPTH_DSC_12PP:
            reqWidth = _HAL_ISP_DscCalReqNum(dnrLevel, width, height, E_ISP_DSC_RET_CASE_WIDTH);
            reqHeight = _HAL_ISP_DscCalReqNum(dnrLevel, width, height, E_ISP_DSC_RET_CASE_SENSOR_VSIZE) + ringLine;
            break;
        case E_ISP_DNR_BIT_DEPTH_6:
            reqWidth = HAL_ISP_TnrCalReqNum(dnrLevel, width, height);
            reqHeight = height + ringLine;
            break;
        default:
            reqWidth = HAL_ISP_TnrCalReqNum(dnrLevel, width, height);
            reqHeight = height;
            break;
    }
    return (reqHeight + 1) * reqWidth << 4;
}

int HAL_ISP_TnrDmaConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData)
{
    ISP_HalHandle_t *handle = hnd;
    u32 dscHeight;
    u16 width;
    u32 reqNum;
    ISP_UdmaBasicAttr_t basicAttr;

    memset(&basicAttr, 0, sizeof(basicAttr));
    reqNum = HAL_ISP_TnrCalReqNum(pDnrData->level, pDnrData->width, pDnrData->height);
    dscHeight = _HAL_ISP_DscCalReqNum(pDnrData->level, pDnrData->width, pDnrData->height, E_ISP_DSC_RET_CASE_SENSOR_VSIZE);
    if (dscHeight == 0)
    {
        dscHeight = pDnrData->height;
    }
    width = reqNum;
    basicAttr.reg_addr = pDnrData->motRdmaAddr[0] >> 4;
    basicAttr.reg_width = width;
    basicAttr.reg_height = dscHeight;
    basicAttr.reg_pitch = width;
    basicAttr.reg_width_pixels = width;
    _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_tnr_rdma_cfg, 0, &basicAttr);
    basicAttr.reg_addr = pDnrData->motWdmaAddr[0] >> 4;
    basicAttr.reg_width = width;
    basicAttr.reg_height = dscHeight;
    basicAttr.reg_pitch = width;
    basicAttr.reg_width_pixels = width;
    _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_tnr_wdma_cfg, 0, &basicAttr);
    return 0;
}

int HAL_ISP_TnrRingModeConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *sgrdma = handle->isp_tnr_rdma_cfg.sgrdma[0];
    volatile hal_reg_isp_sgwdma *sgwdma = handle->isp_tnr_wdma_cfg.sgwdma[0];
    u32 reqNum;
    u32 dscHeight;
    u32 realHeight;
    u32 offset;
    u32 actualAddr;

    if (!_HAL_ISP_DscIsMode(pDnrData->level))
    {
        pRingRecord->actualHeight = 0;
        pRingRecord->offset = 0;
        pRingRecord->currentAddr = 0;
        HAL_ISP_RegWM(handle, sgrdma, 0x28, 0, 0x30);
        HAL_ISP_RegWM(handle, sgwdma, 0x28, 0, 0x30);
        return 0;
    }
    reqNum = HAL_ISP_TnrCalReqNum(pDnrData->level, pDnrData->width, pDnrData->height);
    dscHeight = _HAL_ISP_DscCalReqNum(pDnrData->level, pDnrData->width, pDnrData->height, E_ISP_DSC_RET_CASE_SENSOR_VSIZE);
    if (dscHeight == 0)
    {
        dscHeight = pDnrData->height;
    }
    realHeight = dscHeight + 16;
    pRingRecord->originAddr = pDnrData->motWdmaAddr[0] >> 4;
    offset = (pRingRecord->offset + dscHeight + 1) % realHeight;
    actualAddr = pRingRecord->originAddr + offset * reqNum;
    HAL_ISP_RegWM(handle, sgrdma, 0x28, 2, 0x30);
    HAL_ISP_RegWM(handle, sgrdma, 0x28, 2, 0xc0);
    HAL_ISP_RegWM(handle, sgrdma, 0x26, realHeight - 1, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 8, reqNum, 0x7fff);
    HAL_ISP_RegWM(handle, sgrdma, 6, pRingRecord->offset, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0x10, pRingRecord->currentAddr, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0x12, pRingRecord->currentAddr >> 16, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x28, 2, 0x30);
    HAL_ISP_RegWM(handle, sgwdma, 0x28, 2, 0xc0);
    HAL_ISP_RegWM(handle, sgwdma, 0x26, realHeight - 1, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 8, reqNum, 0x7fff);
    HAL_ISP_RegWM(handle, sgwdma, 6, offset, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x10, actualAddr, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x12, actualAddr >> 16, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xfe, 0, 0xffff);
    pRingRecord->actualHeight = dscHeight;
    pRingRecord->currentAddr = actualAddr;
    pRingRecord->offset = offset;
    return 0;
}

int HAL_ISP_TnrRing1stFrameConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *sgrdma;
    volatile hal_reg_isp_sgwdma *sgwdma;
    u16 addrLow;
    u16 addrHigh;
    u32 originAddr;

    sgrdma = handle->isp_tnr_rdma_cfg.sgrdma[0];
    sgwdma = handle->isp_tnr_wdma_cfg.sgwdma[0];
    if (pRingRecord->originAddr == 0 || !_HAL_ISP_DscIsMode(pDnrData->level))
    {
        return 0;
    }
    originAddr = pRingRecord->originAddr;
    HAL_ISP_RegWM(handle, sgrdma, 6, 0, 0xffff);
    addrLow = originAddr;
    HAL_ISP_RegWM(handle, sgrdma, 0x10, addrLow, 0xffff);
    addrHigh = originAddr >> 16;
    HAL_ISP_RegWM(handle, sgrdma, 0x12, addrHigh, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x80);
    HAL_ISP_RegWM(handle, sgwdma, 6, 0, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x10, addrLow, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0x12, addrHigh, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x80);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc1_cfg, 0xe0, addrLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc1_cfg, 0xe2, addrHigh, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dsc_cfg[1].enc1_cfg, 0xe4, pRingRecord->actualHeight, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 6, pRingRecord->actualHeight, 0xffff);
    HAL_ISP_RegWM(handle, sgrdma, 0, 1, 0x10);
    HAL_ISP_RegWM(handle, sgwdma, 6, pRingRecord->actualHeight, 0xffff);
    HAL_ISP_RegWM(handle, sgwdma, 0, 1, 0x10);
    pRingRecord->offset = 0;
    pRingRecord->currentAddr = pRingRecord->originAddr;
    return 0;
}

int HAL_ISP_TnrEngineConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData)
{
    bool dscMode;
    ISP_YuvFormat_e yuvFrmt;

    yuvFrmt = HAL_ISP_TnrConvertYuvFormat(pDnrData->level);
    dscMode = _HAL_ISP_DscIsMode(pDnrData->level);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_tnr_cfg, 0x60, dscMode, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_tnr_cfg, 0x60, dscMode, 4);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_tnr_cfg, 0x60, yuvFrmt != E_ISP_YUV_FORMAT_422, 0x10);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_tnr_cfg, 0x60, 1, 0x20);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_tnr_cfg, 0x90, 1, 1);
    HAL_ISP_DscConfigMode(hnd, pDnrData->level);
    return 0;
}

bool HAL_ISP_TnrIsEnable(HAL_ISP_HANDLE hnd, u32 level)
{
    ISP_DnrBitDepth_e tnrBit = E_ISP_DNR_BIT_DEPTH_0;

    if (level == 0)
    {
        return false;
    }
    _HAL_ISP_DnrGetBitDepth(level, NULL, &tnrBit);
    return tnrBit != E_ISP_DNR_BIT_DEPTH_0;
}

int HAL_ISP_TnrEngineEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_tnr_rdma_cfg.sgrdma[0], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_tnr_wdma_cfg.sgwdma[0], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_tnr_cfg, 0x60, enable, 1);
    return 0;
}

u16 HAL_ISP_TnrWdmaHeightGet(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;

    handle->isp_tnr_wdma_cfg.sgwdma[0]->reg_winfo_sel = 34;
    return handle->isp_tnr_wdma_cfg.sgwdma[0]->reg_winfo_0;
}

u16 HAL_ISP_TnrRdmaHeightGet(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;

    handle->isp_tnr_rdma_cfg.sgrdma[0]->reg_rinfo_sel = 34;
    return handle->isp_tnr_rdma_cfg.sgrdma[0]->reg_rinfo_0;
}

#define ISP_ROT_RATIO(a, b) ((a) * 1000 / (b))
#define ISP_ROT_MAX(a, b) ((a) > (b) ? (a) : (b))
void HAL_ISP_RotCalBufSizeAndParam(bool realtimeMode, ISP_RotData_t *pRotData)
{
    u16 width = pRotData->width;
    u16 height = pRotData->height;
    u16 sliceNumM1;
    u16 isPingPong;
    u16 ratio;
    u16 widthBlk;
    u16 heightBlk;
    u16 sliceBlk;
    u32 totalBlockSize = 0;
    u16 sliceWidth[2];
    u16 clockRatio[2];
    u16 extra[2];
    u16 pitch0[2] = {0};
    u16 pitch1[2] = {0};
    s16 blockHeight[2];
    u32 addr0Size[2] = {0};
    u32 addr1Size[2] = {0};
    int blk;
    int i;

    if (pRotData->type == E_ISP_ROT_TYPE_180 || pRotData->type == E_ISP_ROT_TYPE_FLIP)
    {
        blk = (((width + 7) >> 3) + 31) >> 5;
        pRotData->param.width0 = blk << 4;
        pRotData->param.pitch00 = blk << 4;
        totalBlockSize = blk * height * 256;
    }
    else if (pRotData->type == E_ISP_ROT_TYPE_90 || pRotData->type == E_ISP_ROT_TYPE_270 || pRotData->type == E_ISP_ROT_TYPE_90_MIRROR || pRotData->type == E_ISP_ROT_TYPE_270_MIRROR)
    {
        ratio = ISP_ROT_RATIO(width, height);
        sliceNumM1 = ratio > 1200;
        heightBlk = (height + 7) >> 3;
        widthBlk = (width + 7) >> 3;
        sliceBlk = (widthBlk + sliceNumM1) / (sliceNumM1 + 1);
        ratio = ISP_ROT_RATIO(heightBlk, sliceBlk);
        for (i = 0; i < 2; i++)
        {
            sliceWidth[i] = sliceBlk;
            clockRatio[i] = ISP_ROT_MAX(ratio, 1000);
            extra[i] = pRotData->extraBuffer > 0 && clockRatio[i] > 1000 ? sliceBlk - ISP_ROT_RATIO(sliceBlk, clockRatio[i]) : 0;
        }
        for (i = 0; i < 2; i++)
        {
            pitch1[i] = sliceWidth[i] + extra[i];
            pitch0[i] = pitch1[i];
            blk = (pitch0[i] + 15) >> 4;
            blockHeight[i] = heightBlk + 7 - sliceWidth[i] < -7 ? 0 : (heightBlk + 7 - sliceWidth[i]) / 8;
            addr0Size[i] = blk * blk * 0x4000;
            addr1Size[i] = blk * blockHeight[i] * 0x2000;
            totalBlockSize += addr0Size[i] + addr1Size[i];
        }
        pRotData->param.width0 = sliceWidth[0];
        pRotData->param.extra0 = extra[0];
        pRotData->param.width1 = sliceWidth[1];
        pRotData->param.extra1 = extra[1];
        pRotData->param.pitch00 = pitch0[0];
        pRotData->param.pitch01 = pitch1[0];
        pRotData->param.addr00Size = addr0Size[0];
        pRotData->param.addr01Size = addr1Size[0];
        pRotData->param.pitch10 = pitch0[1];
        pRotData->param.pitch11 = pitch1[1];
        pRotData->param.addr10Size = addr0Size[1];
        pRotData->param.addr11Size = addr1Size[1];
        if (totalBlockSize != 0 && (u16)(totalBlockSize * 1000 / (width * height)) >= 2000)
        {
            isPingPong = 1;
            sliceNumM1 = 0;
            blk = (widthBlk * 2 + 15) >> 4;
            pRotData->param.width0 = widthBlk;
            pRotData->param.pitch00 = widthBlk * 2;
            pRotData->param.pitch01 = widthBlk * 2;
            pRotData->param.width1 = 0;
            pRotData->param.extra1 = 0;
            pRotData->param.pitch10 = 0;
            pRotData->param.pitch11 = 0;
            pRotData->param.addr10Size = 0;
            pRotData->param.addr11Size = 0;
            pRotData->param.addr00Size = blk * (((heightBlk < widthBlk ? heightBlk : widthBlk) + 7) >> 3) * 0x4000;
            i = (heightBlk + 7 - widthBlk) / 8;
            pRotData->param.addr01Size = blk * (i < 0 ? 0 : i) * 0x2000;
            totalBlockSize = pRotData->param.addr00Size + pRotData->param.addr01Size;
        }
        else
        {
            isPingPong = 0;
        }
        pRotData->param.isPingPong = isPingPong;
        pRotData->param.sliceNumM1 = sliceNumM1;
    }
    pRotData->reqSize = totalBlockSize + 256;
    pRotData->param.miuRdCnt = (width + 7) >> 3;
}

int HAL_ISP_RotDmaConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_RotParam_t *pParam = &pRotData->param;
    u64 addr = ((u64)pRotData->baseAddr + 255) & ~255ULL;

    switch (pRotData->type)
    {
        case E_ISP_ROT_TYPE_90:
        case E_ISP_ROT_TYPE_270:
        case E_ISP_ROT_TYPE_90_MIRROR:
        case E_ISP_ROT_TYPE_270_MIRROR:
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x08, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x0a, addr >> 20, 0xffff);
            addr += pParam->addr00Size;
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x0c, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x0e, addr >> 20, 0xffff);
            addr += pParam->addr01Size;
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x10, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x12, addr >> 20, 0xffff);
            addr += pParam->addr10Size;
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x14, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x16, addr >> 20, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x46, pRotData->height < 520 ? 16 : pRotData->height / 20 - 10, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, pParam->sliceNumM1, 0x10);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x38, pParam->miuRdCnt, 0x3ff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x04, pParam->width0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x18, pParam->pitch00, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x20, pParam->pitch01, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1a, pParam->extra0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x22, pParam->extra0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x06, pParam->width1, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x28, pParam->pitch10, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x30, pParam->pitch11, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x2a, pParam->extra1, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x32, pParam->extra1, 0xffff);
            if (pParam->isPingPong)
            {
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, 0, 1);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, 1, 2);
                if (pRotData->frameFlag)
                {
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1c, 0, 0xffff);
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1e, pParam->width0, 0xffff);
                }
                else
                {
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1c, pParam->width0, 0xffff);
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1e, 0, 0xffff);
                }
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1a, pParam->pitch00 - pParam->width0, 0xffff);
            }
            else
            {
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, pRotData->frameFlag, 1);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, pRotData->frameFlag, 2);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1e, pParam->ofs_w_00, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x26, pParam->ofs_w_01, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x2e, pParam->ofs_w_10, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x36, pParam->ofs_w_11, 0xffff);
                pParam->ofs_w_00 = pParam->ofs_w_00 + pParam->width0 < pParam->pitch00 ? pParam->ofs_w_00 + pParam->width0 : pParam->ofs_w_00 + pParam->width0 - pParam->pitch00;
                pParam->ofs_w_01 = pParam->ofs_w_01 + pParam->width0 < pParam->pitch01 ? pParam->ofs_w_01 + pParam->width0 : pParam->ofs_w_01 + pParam->width0 - pParam->pitch01;
                pParam->ofs_w_10 = pParam->ofs_w_10 + pParam->width1 < pParam->pitch10 ? pParam->ofs_w_10 + pParam->width1 : pParam->ofs_w_10 + pParam->width1 - pParam->pitch10;
                pParam->ofs_w_11 = pParam->ofs_w_11 + pParam->width1 < pParam->pitch11 ? pParam->ofs_w_11 + pParam->width1 : pParam->ofs_w_11 + pParam->width1 - pParam->pitch11;
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1c, pParam->ofs_w_00, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x24, pParam->ofs_w_01, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x2c, pParam->ofs_w_10, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x34, pParam->ofs_w_11, 0xffff);
            }
            break;
        case E_ISP_ROT_TYPE_180:
        case E_ISP_ROT_TYPE_FLIP:
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x08, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x0a, addr >> 20, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x46, pRotData->width < 520 ? 16 : pRotData->width / 20 - 10, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, 0, 0x10);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x38, pParam->miuRdCnt, 0x3ff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x04, pParam->width0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x18, pParam->pitch00, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1a, pParam->extra0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1c, 0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x1e, 0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, pRotData->frameFlag, 1);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, pRotData->frameFlag, 2);
            break;
        default:
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x46, pRotData->width < 520 ? 16 : pRotData->width / 20 - 10, 0xffff);
            break;
    }
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x02, pParam->isPingPong ? 2 : 0, 0x60);
    return 0;
}

int HAL_ISP_RotAdvanceConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x42, 32, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x44, 16, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x62, 32, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x64, 16, 0xffff);
    return 0;
}

int HAL_ISP_RotSetDirection(HAL_ISP_HANDLE hnd, ISP_RotType_e type)
{
    ISP_HalHandle_t *handle = hnd;
    u16 mirror = 0;
    u16 rot = 0;

    switch (type)
    {
        case E_ISP_ROT_TYPE_OFF:
            break;
        case E_ISP_ROT_TYPE_90:
            break;
        case E_ISP_ROT_TYPE_180:
            mirror = 1;
            rot = 2;
            break;
        case E_ISP_ROT_TYPE_270:
            mirror = 1;
            rot = 1;
            break;
        case E_ISP_ROT_TYPE_MIRROR:
            mirror = 1;
            break;
        case E_ISP_ROT_TYPE_FLIP:
            rot = 2;
            break;
        case E_ISP_ROT_TYPE_90_MIRROR:
            rot = 1;
            break;
        case E_ISP_ROT_TYPE_270_MIRROR:
            mirror = 1;
            break;
        default:
            ISP_ERR(4643, "not support type:%d\n", type);
            return -1;
    }
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 4, mirror, 1);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0, rot, 0x300);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0, type != E_ISP_ROT_TYPE_OFF && type != E_ISP_ROT_TYPE_MIRROR, 1);
    return 0;
}

int HAL_ISP_RotReset(HAL_ISP_HANDLE hnd, ISP_UdmaResetAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x50, 1, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x70, 1, 0x100);
    if (!pAttr->resetMiu)
    {
        HAL_ISP_RegPoll(handle, handle->isp_rot_cfg, 0x4e, 0, 0xff00, 40);
        HAL_ISP_RegPoll(handle, handle->isp_rot_cfg, 0x6e, 0, 0xff00, 40);
    }
    else
    {
        _HAL_ISP_ResetDmaByMiu(E_ISP_DMA_TYPE_ROT, false);
        _HAL_ISP_ResetDmaByMiu(E_ISP_DMA_TYPE_ROT, true);
    }
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x50, 0, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x70, 0, 0x100);
    return 0;
}

u32 HAL_ISP_StaGetMemLayoutSize(HAL_ISP_HANDLE hnd)
{
    return 0x2f340;
}

u32 HAL_ISP_StaGetMemItemSize(HAL_ISP_HANDLE hnd, int type)
{
    u32 size;

    switch (type)
    {
        case 0:
            size = 0xb400;
            break;
        case 1:
        case 5:
            size = 0x10e00;
            break;
        case 2:
            size = 0x1d00;
            break;
        case 3:
        case 4:
        case 6:
            size = 512;
            break;
        case 7:
            size = 0;
            break;
        default:
            ISP_ERR(4725, "bad type:%d\n", type);
            size = 0;
            break;
    }
    return size;
}

u32 HAL_ISP_StaGetMemItemOffset(HAL_ISP_HANDLE hnd, int type)
{
    u32 offset;

    switch (type)
    {
        case 0:
        case 7:
            offset = 0;
            break;
        case 1:
            offset = 0xb400;
            break;
        case 2:
            offset = 0x2d600;
            break;
        case 3:
            offset = 0x2d000;
            break;
        case 4:
            offset = 0x2d400;
            break;
        case 5:
            offset = 0x1c200;
            break;
        case 6:
            offset = 0x2d200;
            break;
        default:
            ISP_ERR(4764, "bad type:%d\n", type);
            offset = 0;
            break;
    }
    return offset;
}

void HAL_ISP_StaAssignBufAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t miuAddr, u32 size, const ISP_ChnData_t *pChnData)
{
    ISP_HalHandle_t *handle = hnd;
    u32 addr;
    u32 hdrIdx;

    if (miuAddr == 0)
    {
        return;
    }
    addr = miuAddr >> 4;
    hdrIdx = HAL_ISP_StaGetHdrCurrentIdx(&pChnData->swapIdx, &pChnData->hdrData);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x10, addr, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x12, addr >> 16, 0xffff);
    if (pChnData->hdrData.ispHdrPipeNum < 2)
    {
        addr = (miuAddr + 0xb400) >> 4;
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x14, addr, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x16, addr >> 16, 0xffff);
        addr = (miuAddr + 0x2d000) >> 4;
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x18, addr, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x1a, addr >> 16, 0xffff);
    }
    else
    {
        addr = (miuAddr + (hdrIdx * 0x10e00 + 0xb400)) >> 4;
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x14, addr, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x16, addr >> 16, 0xffff);
        addr = (miuAddr + (hdrIdx * 0x200 + 0x2d000)) >> 4;
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x18, addr, 0xffff);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x1a, addr >> 16, 0xffff);
    }
    addr = (miuAddr + 0x2d600) >> 4;
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xc2, addr, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xc4, addr >> 16, 0xffff);
}

int HAL_ISP_StaSetSourceSelect(HAL_ISP_HANDLE hnd, int type, ISP_Cus3aData_t *pCus3aData)
{
    u8 aeSrc;
    u8 histoSrc;
    u8 awbSrc;
    u8 afSrc;

    aeSrc = pCus3aData->aeSrc;
    histoSrc = pCus3aData->histoSrc;
    awbSrc = pCus3aData->awbSrc;
    afSrc = pCus3aData->afSrc;
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 0, 1);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 0, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 0, 8);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 0, 4);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0x2c, 87, 0x7f);
    if ((u32)(aeSrc - 2) < 11)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 6, aeSrc, 0xf);
    }
    if (histoSrc < 13)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xa, histoSrc, 0xf);
    }
    if ((u32)(awbSrc - 2) < 11)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 8, awbSrc, 0xf);
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xae, 8, 0xf);
    }
    if (afSrc < 7)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_af_cfg, 0xce, afSrc, 0xf);
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 1, 1);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 1, 2);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 1, 8);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 0xc, 1, 4);
    return 0;
}

int HAL_ISP_StaGetWindowSizeBySource(HAL_ISP_HANDLE hnd, ISP_ChnData_t *pChnData)
{
    u32 w;
    u32 h;
    u32 aeSrc;
    u32 afSrc;
    u32 histoSrc;
    u32 awbSrc;

    aeSrc = pChnData->cus3aData.aeSrc;
    histoSrc = pChnData->cus3aData.histoSrc;
    awbSrc = pChnData->cus3aData.awbSrc;
    afSrc = pChnData->cus3aData.afSrc;
    switch (aeSrc)
    {
        case 2:
        case 3:
        case 6:
        case 7:
        case 13:
        case 14:
            w = pChnData->inData.rect.w;
            h = pChnData->inData.rect.h;
            break;
        case 4:
        case 5:
        case 10:
        case 11:
        case 12:
            w = (u16)pChnData->iqData.width;
            h = (u16)pChnData->iqData.height;
            break;
        default:
            ISP_ERR(4900, "bad ae src:%d\n", aeSrc);
            w = 0;
            h = w;
    }
    if ((int)(pChnData->cus3aData.aeRectMax.w | ((u32)pChnData->cus3aData.aeRectMax.h << 16)) == 0)
    {
        pChnData->cus3aData.aeRectMax.x = 0;
        pChnData->cus3aData.aeRectMax.y = 0;
        pChnData->cus3aData.aeRectMax.w = w;
        pChnData->cus3aData.aeRectMax.h = h;
    }
    CamOsMemcpy(&pChnData->cus3aData.aeRect, &pChnData->cus3aData.aeRectMax, sizeof(ISP_WindowRect_t));
    switch (awbSrc)
    {
        case 2:
        case 6:
            w = pChnData->inData.rect.w;
            h = pChnData->inData.rect.h;
            break;
        default:
            ISP_ERR(4940, "bad awb src:%d\n", awbSrc);
            break;
        case 4:
        case 10:
        case 11:
        case 12:
            w = (u16)pChnData->iqData.width;
            h = (u16)pChnData->iqData.height;
    }
    if ((int)(pChnData->cus3aData.awbRectMax.w | ((u32)pChnData->cus3aData.awbRectMax.h << 16)) == 0)
    {
        pChnData->cus3aData.awbRectMax.x = 0;
        pChnData->cus3aData.awbRectMax.y = 0;
        pChnData->cus3aData.awbRectMax.w = w;
        pChnData->cus3aData.awbRectMax.h = h;
    }
    CamOsMemcpy(&pChnData->cus3aData.awbRect, &pChnData->cus3aData.awbRectMax, sizeof(ISP_WindowRect_t));
    switch (histoSrc)
    {
        case 0:
        case 2:
        case 3:
        case 6:
        case 7:
        case 8:
            w = pChnData->inData.rect.w;
            h = pChnData->inData.rect.h;
            break;
        case 1:
        case 4:
        case 5:
        case 9:
        case 10:
        case 11:
        case 12:
            w = (u16)pChnData->iqData.width;
            h = (u16)pChnData->iqData.height;
            break;
        default:
            ISP_ERR(4987, "bad histo src:%d\n", histoSrc);
    }
    pChnData->cus3aData.histoRect.w = w;
    pChnData->cus3aData.histoRect.x = 0;
    pChnData->cus3aData.histoRect.y = 0;
    pChnData->cus3aData.histoRect.h = h;
    switch (afSrc)
    {
        case 0:
        case 1:
        case 4:
            w = (u16)pChnData->iqData.width;
            h = (u16)pChnData->iqData.height;
            break;
        case 2:
        case 6:
        case 13:
        case 14:
            w = pChnData->inData.rect.w;
            h = pChnData->inData.rect.h;
            break;
        default:
            ISP_ERR(5012, "bad af src:%d\n", afSrc);
    }
    pChnData->cus3aData.afRect.w = w;
    pChnData->cus3aData.afRect.x = 0;
    pChnData->cus3aData.afRect.y = 0;
    pChnData->cus3aData.afRect.h = h;
    return 0;
}

void HAL_ISP_StaGetDefaultSource(ISP_ChnData_t *pChnData)
{
    ISP_Cus3aData_t *pCus3aData = &pChnData->cus3aData;
    bool isFrameMode = !HAL_ISP_IsRealTimeMode(pChnData->inputMode) && pChnData->snrData.bindId != -1;

    pCus3aData->rewindPath = E_ISP_STA_REWIND_PATH_NONE;
    if (pCus3aData->pHdrDataRef->ispHdrPipeNum >= 2)
    {
        pCus3aData->aeSrc = E_ISP_AE_SOURCE_FROM_P1_WBG_BF_HDR;
        pCus3aData->histoSrc = E_ISP_HISTO_SOURCE_FROM_P1_WBG_BF_HDR;
        pCus3aData->awbSrc = E_ISP_AWB_SOURCE_P1_OBC_BF_HDR;
        pCus3aData->afSrc = E_ISP_AF_SOURCE_FROM_P1_OBC_BF_HDR;
        if (isFrameMode && pChnData->inData.vifStaEn)
        {
            pCus3aData->aeSrc = E_ISP_AE_SOURCE_FROM_AEWBG_VIF;
            pCus3aData->afSrc = E_ISP_AF_SOURCE_AFTER_VIF_AEG_WBG;
        }
    }
    else if (isFrameMode && pChnData->inData.vifStaEn)
    {
        pCus3aData->aeSrc = E_ISP_AE_SOURCE_FROM_AEWBG_VIF;
        pCus3aData->histoSrc = E_ISP_HISTO_SOURCE_FROM_P0_WBG_AF_HDR;
        pCus3aData->awbSrc = E_ISP_AWB_SOURCE_P0_ALSC_AF_HDR;
        pCus3aData->afSrc = E_ISP_AF_SOURCE_AFTER_VIF_AEG_WBG;
        if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_LINEAR)
        {
            pCus3aData->histoSrc = E_ISP_HISTO_SOURCE_FROM_OBC_VIF;
            pCus3aData->rewindPath = E_ISP_STA_REWIND_PATH_DPC;
        }
    }
    else if (!isFrameMode && pChnData->snrData.bindId != -1 && pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_LINEAR)
    {
        pCus3aData->aeSrc = E_ISP_AE_SOURCE_FROM_OBC_VIF;
        pCus3aData->histoSrc = E_ISP_HISTO_SOURCE_FROM_OBC_VIF;
        pCus3aData->awbSrc = E_ISP_AWB_SOURCE_P0_ALSC_AF_HDR;
        pCus3aData->afSrc = E_ISP_AF_SOURCE_FROM_P0_OBC_BF_HDR;
        pCus3aData->rewindPath = E_ISP_STA_REWIND_PATH_DPC;
    }
    else
    {
        pCus3aData->aeSrc = E_ISP_AE_SOURCE_FROM_P0_WBG_AF_HDR;
        pCus3aData->histoSrc = E_ISP_HISTO_SOURCE_FROM_P0_WBG_AF_HDR;
        pCus3aData->awbSrc = E_ISP_AWB_SOURCE_P0_ALSC_AF_HDR;
        pCus3aData->afSrc = E_ISP_AF_SOURCE_BF_3DNR;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_SET_SOURCE))
    {
        ISP_INF(5145, "[chn=%d]aesrc: %d histosrc: %d awbsrc: %d afsrc: %d rewindPath: %s vifStaEn: %d", pChnData->chn, pCus3aData->aeSrc, pCus3aData->histoSrc, pCus3aData->awbSrc, pCus3aData->afSrc, pCus3aData->rewindPath == E_ISP_STA_REWIND_PATH_NONE ? "OFF" : pCus3aData->rewindPath == E_ISP_STA_REWIND_PATH_DPC ? "DPC" : "RDMA", pChnData->inData.vifStaEn);
    }
    pCus3aData->histoSrcHdr[0] = E_ISP_HISTO_SOURCE_FROM_P1_WBG_BF_HDR;
    pCus3aData->histoSrcHdr[1] = E_ISP_HISTO_SOURCE_FROM_P0_WBG_BF_HDR;
    pCus3aData->awbSrcHdr[0] = E_ISP_AWB_SOURCE_P1_OBC_BF_HDR;
    pCus3aData->awbSrcHdr[1] = E_ISP_AWB_SOURCE_P0_OBC_BF_HDR;
}

bool HAL_ISP_AESourceInBe(u8 aeSrc)
{
    return aeSrc == 4 || aeSrc == 5;
}

bool HAL_ISP_HistoSourceInBe(u8 histoSrc)
{
    if ((u8)(histoSrc - 1) > 8)
    {
        return false;
    }
    return ((1 << (u32)(u8)(histoSrc - 1)) & 0x119U) != 0;
}

bool HAL_ISP_AWBSourceInBe(u8 awbSrc)
{
    return awbSrc == 4;
}

bool HAL_ISP_AFSourceInBe(u8 afSrc)
{
    return afSrc == 1 || afSrc == 4;
}

bool HAL_ISP_StaSourceInBe(ISP_ChnData_t *pChnData)
{
    ISP_Cus3aData_t *pCus3a = &pChnData->cus3aData;

    if (pCus3a->aeEnable && (pCus3a->aeSrc == 4 || pCus3a->aeSrc == 5 || HAL_ISP_HistoSourceInBe(pCus3a->histoSrc)))
    {
        return true;
    }
    if (pCus3a->awbEnable && pCus3a->awbSrc == 4)
    {
        return true;
    }
    if (pCus3a->afEnable)
    {
        return HAL_ISP_AFSourceInBe(pCus3a->afSrc);
    }
    return false;
}

int HAL_ISP_StaPollingDone(HAL_ISP_HANDLE hnd, ISP_ChnData_t *pChnData, bool inBe)
{
    ISP_HalHandle_t *handle = hnd;
    u32 mask;

    if (inBe == 0)
    {
        mask = 130;
    }
    else
    {
        mask = 8;
    }
    if (pChnData->cus3aData.aeEnable && (pChnData->cus3aData.aeSrc == 4 || pChnData->cus3aData.aeSrc == 5) == inBe)
    {
        mask |= 2;
    }
    if (pChnData->cus3aData.awbEnable && (pChnData->cus3aData.awbSrc == 4) == inBe)
    {
        mask |= 8;
    }
    if (pChnData->cus3aData.afEnable && (pChnData->cus3aData.afSrc == 4 || pChnData->cus3aData.afSrc == 5) == inBe)
    {
        mask |= 128;
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_3A_POLLING))
    {
        ISP_INF(5282, "inBe=%d, en=(%d, %d, %d), mask=0x%x\n", inBe, pChnData->cus3aData.aeEnable, pChnData->cus3aData.awbEnable, pChnData->cus3aData.afEnable, mask);
    }
    HAL_ISP_RegPoll(handle, handle->isp0_cfg, 0x96, mask, mask, 1000000);
    return 0;
}

bool HAL_ISP_AESourceInIsp(u8 aeSrc)
{
    return aeSrc < 13;
}

bool HAL_ISP_AFSourceInIsp(u8 afSrc)
{
    return afSrc <= 12;
}

bool HAL_ISP_AWBSourceInIsp(u8 awbSrc)
{
    return awbSrc < 10;
}

bool HAL_ISP_HistoSourceInIsp(u8 histoSrc)
{
    return histoSrc <= 9;
}

int HAL_ISP_StaRewindPathConfig(HAL_ISP_HANDLE hnd, ISP_Cus3aData_t *pData)
{
    s16 afterRotHeight;
    s16 afterRotWidth;
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp1 *pVirtBase;
    ISP_StaRewindPath_e rewindPath;
    u16 mask;

    rewindPath = pData->rewindPath;
    pVirtBase = handle->isp1_cfg;
    mask = 1;
    if (rewindPath != E_ISP_STA_REWIND_PATH_NONE && rewindPath != E_ISP_STA_REWIND_PATH_MAX)
    {
        HAL_ISP_RegWM(handle, pVirtBase, 0x60, 1, 1);
        HAL_ISP_RegWM(handle, handle->isp1_cfg, 0x60, 1, 0x10);
        HAL_ISP_RegWM(handle, handle->isp1_cfg, 0x64, rewindPath == E_ISP_STA_REWIND_PATH_DPC, 1);
        HAL_ISP_RegWM(handle, handle->isp1_cfg, 0x66, 0, 3);
        if (rewindPath == E_ISP_STA_REWIND_PATH_DPC)
        {
            afterRotWidth = pData->afterRotWidth;
        }
        else
        {
            afterRotWidth = pData->inWidth;
        }
        HAL_ISP_RegWM(handle, handle->isp1_cfg, 0x68, afterRotWidth - 1, 0x1fff);
        if (rewindPath == E_ISP_STA_REWIND_PATH_DPC)
        {
            afterRotHeight = pData->afterRotHeight;
        }
        else
        {
            afterRotHeight = pData->inHeight;
        }
        HAL_ISP_RegWM(handle, handle->isp1_cfg, 0x6a, afterRotHeight - 1, 0x1fff);
        pVirtBase = handle->isp1_cfg;
        mask = 16;
    }
    HAL_ISP_RegWM(handle, pVirtBase, 0x60, 0, mask);
    return 0;
}

int HAL_ISP_AeStaEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 4, enable, 1);
    return 0;
}

int HAL_ISP_AeGetWinBlockNum(HAL_ISP_HANDLE hnd, u32 type, u32 *pBlkNumX, u32 *pBlkNumY)
{
    u32 aeWinBlockList[7][2] = {{16, 24}, {32, 24}, {64, 48}, {64, 45}, {128, 80}, {128, 90}, {32, 32}};

    if (type >= 7)
    {
        return -1;
    }
    *pBlkNumX = aeWinBlockList[type][0];
    *pBlkNumY = aeWinBlockList[type][1];
    return 0;
}

int HAL_ISP_AeSetWin(HAL_ISP_HANDLE hnd, ISP_Cus3aAeWin_t *pAeWin, const ISP_WindowRect_t *pRect, const ISP_WindowRect_t *pRectMax)
{
    ISP_HalHandle_t *handle = hnd;
    u32 blkNumX;
    u32 blkNumY;
    u32 blkSizeX;
    u32 blkSizeY;
    u32 gbr;
    u32 gbg;
    u32 gbb;
    u32 br;
    u32 bb;
    u32 bg;

    if (pRect->w < 60 || pRect->h < 40)
    {
        ISP_ERR(5392, "image (%d,%d) smaller than (%d, %d)\n", pRect->w, pRect->h, 60, 40);
        return -1;
    }
    if (pRect->x + pRect->w > pRectMax->w || pRect->y + pRect->h > pRectMax->h)
    {
        ISP_ERR(5398, "image (%d,%d) greater than (%d, %d)\n", pRect->w, pRect->h, pRectMax->w, pRectMax->h);
        return -1;
    }
    blkNumX = pAeWin->blkNumX == 0 ? 128 : pAeWin->blkNumX;
    blkNumY = pAeWin->blkNumY == 0 ? 90 : pAeWin->blkNumY;
    if (pRect->w < blkNumX * 10)
    {
        blkNumX = pRect->w / 10;
        pAeWin->blkNumX = blkNumX;
    }
    if (pRect->h < blkNumY * 8)
    {
        blkNumY = pRect->h / 8;
        pAeWin->blkNumY = blkNumY;
    }
    blkSizeX = pRect->w / blkNumX;
    blkSizeY = pRect->h / blkNumY;
    gbr = ((blkSizeX + 1) >> 1) * (blkSizeY >> 1);
    gbb = (blkSizeX >> 1) * ((blkSizeY + 1) >> 1);
    gbg = blkSizeX * blkSizeY - gbr - gbb;
    br = (blkSizeX >> 1) * (blkSizeY >> 1);
    bb = ((blkSizeX + 1) >> 1) * ((blkSizeY + 1) >> 1);
    bg = blkSizeX * blkSizeY - br - bb;
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x70, (65536 * 100 / gbr + 50) / 100 - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x72, (65536 * 100 / gbg + 50) / 100 - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x74, (65536 * 100 / gbb + 50) / 100 - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x76, (65536 * 100 / br + 50) / 100 - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x78, (65536 * 100 / bg + 50) / 100 - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x7a, (65536 * 100 / bb + 50) / 100 - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x60, blkSizeX - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x62, blkSizeY - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x64, blkNumX - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x66, blkNumY - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x68, pRect->x + ((pRect->w % blkNumX + 1) >> 1), 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x6a, pRect->y + ((pRect->h % blkNumY + 1) >> 1), 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x7c, 0, 0xf);
    return 0;
}

int HAL_ISP_HistoStaEnable(HAL_ISP_HANDLE hnd, int id, bool enable)
{
    if (id == 0)
    {
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 4, enable, 0x100);
        return 0;
    }
    if (id != 1)
    {
        return -1;
    }
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 4, enable, 0x1000);
    return 0;
}

int HAL_ISP_HistoSetAttr(HAL_ISP_HANDLE hnd, ISP_Cus3aHistoWin_t *pWin, ISP_WindowRect_t *pRect)
{
    ISP_HalHandle_t *handle = hnd;
    u32 blkSizeX;
    u32 blkSizeY;
    u32 gbr;
    u32 gbg;
    u32 gbb;
    u32 br;
    u32 bb;
    u32 bg;

    if (pRect->w < 120 || pRect->h < 5)
    {
        ISP_ERR(5478, "image(%d,%d) smaller than (%d,%d)\n", pRect->w, pRect->h, 120, 5);
        return -1;
    }
    pWin->sizeX = pRect->w < 2560 ? pRect->w / 20 : 128;
    pWin->sizeY = IQ_MIN(pRect->h, 90);
    pWin->offsetX = 0;
    pWin->offsetY = 0;
    blkSizeX = pRect->w / pWin->sizeX;
    blkSizeY = pRect->h / pWin->sizeY;
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xfc, 0, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xc2, blkSizeX - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xc4, blkSizeY - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xc6, pWin->sizeX - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xc8, pWin->sizeY - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xca, 0, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xcc, 0, 0xfff);
    gbr = ((blkSizeX + 1) >> 1) * (blkSizeY >> 1);
    gbb = (blkSizeX >> 1) * ((blkSizeY + 1) >> 1);
    gbg = blkSizeX * blkSizeY - gbr - gbb;
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xf0, (65536 + (gbr >> 1)) / gbr - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xf2, (65536 + (gbg >> 1)) / gbg - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xf4, (65536 + (gbb >> 1)) / gbb - 1, 0xffff);
    br = (blkSizeX >> 1) * (blkSizeY >> 1);
    bb = ((blkSizeX + 1) >> 1) * ((blkSizeY + 1) >> 1);
    bg = blkSizeX * blkSizeY - br - bb;
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xf6, (65536 + (br >> 1)) / br - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xf8, (65536 + (bg >> 1)) / bg - 1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xfa, (65536 + (bb >> 1)) / bb - 1, 0xffff);
    return 0;
}

int HAL_ISP_HistoSetWin(HAL_ISP_HANDLE hnd, int id, ISP_Cus3aHistoWin_t *pWin)
{
    ISP_HalHandle_t *handle = hnd;

    if (id == 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xd2, pWin->offsetX, 0x7f);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xd4, pWin->sizeX - 1, 0x7f);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xd6, pWin->offsetY, 0x7f);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xd8, pWin->sizeY - 1, 0x7f);
        HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xc0, 0, 3);
        return 0;
    }
    if (id != 1)
    {
        return -1;
    }
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xda, pWin->offsetX, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xdc, pWin->sizeX - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xde, pWin->offsetY, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xe0, pWin->sizeY - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xc0, 0, 0x30);
    return 0;
}

int HAL_ISP_AwbStaEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_sta_cfg, 4, enable, 0x10);
    return 0;
}

int HAL_ISP_AwbSetWin(HAL_ISP_HANDLE hnd, ISP_Cus3aAwbWin_t *pWin, const ISP_WindowRect_t *pRect, const ISP_WindowRect_t *pRectMax)
{
    ISP_HalHandle_t *handle = hnd;
    u32 blkSizeX;
    u32 blkSizeY;
    u32 blkValidX;
    u32 blkValidY;
    u32 startX;
    u32 startY;
    u32 pixelNumRB;
    u32 pixelNumG;
    u32 div1;
    u32 div2;

    if (pRect->w < 60 || pRect->h < 40)
    {
        ISP_ERR(5584, "image(%d,%d) smaller than (%d,%d)\n", pRect->w, pRect->h, 60, 40);
        return -1;
    }
    if (pRect->x + pRect->w > pRectMax->w || pRect->y + pRect->h > pRectMax->h)
    {
        ISP_ERR(5590, "image(%d,%d) larger than (%d,%d)\n", pRect->w, pRect->h, pRectMax->w, pRectMax->h);
        return -1;
    }
    blkValidX = pWin->validX;
    blkValidY = pWin->validY;
    if (pWin->blkNumX == 0)
    {
        pWin->blkNumX = 128;
    }
    if (pWin->blkNumY == 0)
    {
        pWin->blkNumY = 90;
    }
    if (pRect->w < pWin->blkNumX * 10)
    {
        pWin->blkNumX = pRect->w / 10;
    }
    if (pRect->h < pWin->blkNumY * 8)
    {
        pWin->blkNumY = pRect->h / 8;
    }
    blkSizeX = (u32)(pRect->w + 1) / pWin->blkNumX;
    blkSizeY = (u32)(pRect->h + 1) / pWin->blkNumY;
    startX = (pRect->w + 1 - blkSizeX * pWin->blkNumX) >> 1;
    startY = (pRect->h + 1 - blkSizeY * pWin->blkNumY) >> 1;
    blkValidX = IQ_CLIP(blkValidX, 4, blkSizeX) & ~1;
    blkValidY = IQ_CLIP(blkValidY, 2, blkSizeY) & ~1;
    pixelNumRB = IQ_MAX(blkValidX * blkValidY / 4, 1);
    pixelNumG = IQ_MAX(blkValidX * blkValidY / 2, 1);
    div1 = 65536 / pixelNumRB * pWin->accEnhanceRatio - 1;
    div2 = 65536 / pixelNumG * pWin->accEnhanceRatio - 1;
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x88, startX, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x8a, startY, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x84, pWin->blkNumX - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x86, pWin->blkNumY - 1, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x80, blkSizeX - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x82, blkSizeY - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xa0, div1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xa2, div2, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xa4, div1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xa6, div1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xa8, div2, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xaa, div1, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x90, blkValidX - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0x92, blkValidY - 1, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_sta_cfg, 0xac, 4, 0xf);
    return 0;
}

int HAL_ISP_AfStaEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, enable, 2);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, enable, 4);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, enable, 8);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, enable, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, enable, 0x80);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xae, 0, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xb0, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xb2, 0, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xb4, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xb6, 0, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xb8, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xba, 0, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xbc, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xbe, 0, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xc0, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 6, 15, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 6, 0, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x34, 0, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x36, 716, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x38, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x3a, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x3c, 1023, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x3e, 0, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x3e, 0, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x40, 220, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x40, 220, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x42, 220, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x44, 0, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x46, 180, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x48, 0, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x4a, 0, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x86, 4, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x86, 4, 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x86, 4, 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x86, 4, 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x88, 4, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x88, 7, 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x88, 7, 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x88, 7, 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x8a, 255, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x8a, 250, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x8c, 240, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x8c, 220, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x8e, 128, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x8e, 128, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x90, 0, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x90, 0, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x92, 0, 0xff);
    return 0;
}

static CusAFFilter_t g_ispAfFilterAttrInit = {
    .u16IIR1_a0 = 37,
    .u16IIR1_a1 = 0,
    .u16IIR1_a2 = 549,
    .u16IIR1_b1 = 0x3ac0,
    .u16IIR1_b2 = 3136,
    .u16IIR1_1st_low_clip = 0,
    .u16IIR1_1st_high_clip = 1023,
    .u16IIR1_2nd_low_clip = 0,
    .u16IIR1_2nd_high_clip = 1023,
    .u16IIR2_a0 = 19,
    .u16IIR2_a1 = 0,
    .u16IIR2_a2 = 531,
    .u16IIR2_b1 = 0x3e80,
    .u16IIR2_b2 = 3776,
    .u16IIR2_1st_low_clip = 0,
    .u16IIR2_1st_high_clip = 1023,
    .u16IIR2_2nd_low_clip = 0,
    .u16IIR2_2nd_high_clip = 1023,
    .u16IIR1_e1_en = 1,
    .u16IIR1_e1_a0 = 37,
    .u16IIR1_e1_a1 = 0,
    .u16IIR1_e1_a2 = 549,
    .u16IIR1_e1_b1 = 1600,
    .u16IIR1_e1_b2 = 1792,
    .u16IIR1_e2_en = 1,
    .u16IIR1_e2_a0 = 32,
    .u16IIR1_e2_a1 = 0,
    .u16IIR1_e2_a2 = 544,
    .u16IIR1_e2_b1 = 0x2a40,
    .u16IIR1_e2_b2 = 0,
    .u16IIR2_e1_en = 1,
    .u16IIR2_e1_a0 = 19,
    .u16IIR2_e1_a1 = 0,
    .u16IIR2_e1_a2 = 531,
    .u16IIR2_e1_b1 = 0x3240,
    .u16IIR2_e1_b2 = 2304,
    .u16IIR2_e2_en = 1,
    .u16IIR2_e2_a0 = 17,
    .u16IIR2_e2_a1 = 0,
    .u16IIR2_e2_a2 = 529,
    .u16IIR2_e2_b1 = 0x36c0,
    .u16IIR2_e2_b2 = 1920,
};

static CusAFFilterSq_t g_ispAfFilterSqAttrInit = {
    .bSobelYSatEn = 0,
    .u16SobelYThd = 1023,
    .bIIRSquareAccEn = 1,
    .bSobelSquareAccEn = 0,
    .u16IIR1Thd = 0,
    .u16IIR2Thd = 0,
    .u16SobelHThd = 0,
    .u16SobelVThd = 0,
    .u8AFTbl1X = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
    .u16AFTbl1Y = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 0x11ff, 0x187f, 0x1c1f, 0x1fff},
    .u8AFTbl2X = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
    .u16AFTbl2Y = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 0x11ff, 0x187f, 0x1c1f, 0x1fff},
};
static CusAFFirFilter_t g_ispAfFirFilterInit = {.u8FIR_b0 = 63, .u8FIR_b1 = 2, .u8FIR_b2 = 63};

static CusAFYMap_t g_ispAfYMapCurve1Init = {
    .u8YMapEn = 0,
    .u8YMapLumaSource = 0,
    .u8YMapX = {4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5},
    .u16YMapY = {
        0, 4, 8, 16, 25, 35, 46, 57, 70, 83, 97, 112, 128, 146, 165, 186, 210, 236, 264, 293, 324, 356, 391, 427, 467, 511, 559, 611, 668, 728, 794, 865, 942,
        1023, 81, 1023,
    },
    .u8LumaSrc = 0,
};

static CusAFYMap_t g_ispAfYMapCurve2Init = {
    .u8YMapEn = 1,
    .u8YMapLumaSource = 0,
    .u8YMapX = {4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5},
    .u16YMapY = {
        0, 16, 29, 64, 96, 128, 159, 192, 223, 255, 287, 320, 351, 384, 416, 448, 480, 513, 544, 576, 608, 640, 672, 704, 737, 769, 800, 832, 864, 897, 928,
        960, 992, 0, 31, 31,
    },
    .u8LumaSrc = 0,
};

static CusAFYMap_t g_ispAfYMapCurve3Init = {
    .u8YMapEn = 1,
    .u8YMapLumaSource = 0,
    .u8YMapX = {3, 3, 1, 1, 2, 3, 4, 5, 5, 5, 5, 5, 7, 7, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 4, 5, 5, 5},
    .u16YMapY = {
        0, 33, 64, 71, 78, 93, 119, 169, 252, 322, 381, 434, 480, 626, 735, 758, 780, 801, 820, 839, 857, 875, 892, 908, 923, 938, 952, 966, 980, 993, 1005,
        1018, 0, 11, 23, 36,
    },
    .u8LumaSrc = 0,
};

static CusAFLdg_t g_ispAfLdgInit = {
    .u8IIR1En = 0,
    .u8IIR2En = 0,
    .u8FIRHEn = 0,
    .u8FIRVEn = 0,
    .u16IIRCurveX = {0, 300, 1023, 1023, 1023, 1023},
    .u8IIRCurveY = {255, 255, 40, 40, 40, 40},
    .u16FIRCurveX = {0, 300, 1023, 1023, 1023, 1023},
    .u8FIRCurveY = {255, 255, 40, 40, 40, 40},
};

int HAL_ISP_AfSetFilter(HAL_ISP_HANDLE hnd, CusAFFilter_t *pAttr)
{
    volatile hal_reg_isp_af *pIsp_af_cfg;
    volatile hal_reg_isp_af1 *pIsp_af1_cfg;
    ISP_HalHandle_t *handle = hnd;

    if (pAttr->u16IIR1_a0 == 0 && pAttr->u16IIR1_a1 == 0 && pAttr->u16IIR1_a2 == 0)
    {
        CamOsMemcpy(pAttr, &g_ispAfFilterAttrInit, sizeof(CusAFFilter_t));
    }
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0xe, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_a0, 1, 10, 10), 0x3ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0x10, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_a1, 1, 11, 11), 0x7ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0x12, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_a2, 1, 10, 10), 0x3ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0x14, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_b1, 1, 14, 14), 0x3fff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0x16, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_b2, 1, 14, 14), 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xa, pAttr->u16IIR1_1st_low_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xc, pAttr->u16IIR1_1st_high_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0x18, pAttr->u16IIR1_2nd_low_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0x1a, pAttr->u16IIR1_2nd_high_clip, 0x3ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0xa0, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_a0, 1, 10, 10), 0x3ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0xa2, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_a1, 1, 11, 11), 0x7ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0xa4, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_a2, 1, 10, 10), 0x3ff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0xa6, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_b1, 1, 14, 14), 0x3fff);
    pIsp_af_cfg = handle->isp_af_cfg;
    HAL_ISP_RegWM(handle, pIsp_af_cfg, 0xa8, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_b2, 1, 14, 14), 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0x9c, pAttr->u16IIR2_1st_low_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0x9e, pAttr->u16IIR2_1st_high_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xaa, pAttr->u16IIR2_2nd_low_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xac, pAttr->u16IIR2_2nd_high_clip, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 2, pAttr->u16IIR1_e1_en, 1);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 8, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e1_a0, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0xa, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e1_a1, 1, 11, 11), 0x7ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0xc, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e1_a2, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0xe, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e1_b1, 1, 14, 14), 0x3fff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x10, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e1_b2, 1, 14, 14), 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 2, pAttr->u16IIR1_e2_en, 0x10);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x12, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e2_a0, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x14, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e2_a1, 1, 11, 11), 0x7ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x16, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e2_a2, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x18, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e2_b1, 1, 14, 14), 0x3fff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x1a, HAL_ISP_IntToTwosComplement(pAttr->u16IIR1_e2_b2, 1, 14, 14), 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 2, pAttr->u16IIR2_e1_en, 0x100);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x1c, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e1_a0, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x1e, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e1_a1, 1, 11, 11), 0x7ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x20, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e1_a2, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x22, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e1_b1, 1, 14, 14), 0x3fff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x24, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e1_b2, 1, 14, 14), 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 2, pAttr->u16IIR2_e2_en, 0x1000);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x26, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e2_a0, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x28, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e2_a1, 1, 11, 11), 0x7ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x2a, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e2_a2, 1, 10, 10), 0x3ff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x2c, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e2_b1, 1, 14, 14), 0x3fff);
    pIsp_af1_cfg = handle->isp_af1_cfg;
    HAL_ISP_RegWM(handle, pIsp_af1_cfg, 0x2e, HAL_ISP_IntToTwosComplement(pAttr->u16IIR2_e2_b2, 1, 14, 14), 0x3fff);
    return 0;
}

int HAL_ISP_AfSetFilterSq(HAL_ISP_HANDLE hnd, CusAFFilterSq_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    if (*(s16 *)pAttr->u8AFTbl1X == 0 && pAttr->u8AFTbl1X[2] == 0)
    {
        CamOsMemcpy(pAttr, &g_ispAfFilterSqAttrInit, sizeof(CusAFFilterSq_t));
    }
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, pAttr->bSobelYSatEn, 0x80);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xcc, pAttr->u16SobelYThd, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, pAttr->bIIRSquareAccEn, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, pAttr->bIIRSquareAccEn, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, pAttr->bSobelSquareAccEn, 0x800);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, pAttr->bSobelSquareAccEn, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd0, pAttr->u16IIR1Thd, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd2, pAttr->u16IIR2Thd, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd4, pAttr->u16SobelHThd, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd6, pAttr->u16SobelVThd, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd8, pAttr->u8AFTbl1X[0], 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd8, pAttr->u8AFTbl1X[1], 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd8, pAttr->u8AFTbl1X[2], 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xd8, pAttr->u8AFTbl1X[3], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xda, pAttr->u8AFTbl1X[4], 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xda, pAttr->u8AFTbl1X[5], 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xda, pAttr->u8AFTbl1X[6], 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xda, pAttr->u8AFTbl1X[7], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xdc, pAttr->u8AFTbl1X[8], 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xdc, pAttr->u8AFTbl1X[9], 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xdc, pAttr->u8AFTbl1X[10], 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xdc, pAttr->u8AFTbl1X[11], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xde, pAttr->u16AFTbl1Y[0], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xe0, pAttr->u16AFTbl1Y[1], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xe2, pAttr->u16AFTbl1Y[2], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xe4, pAttr->u16AFTbl1Y[3], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xe6, pAttr->u16AFTbl1Y[4], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xe8, pAttr->u16AFTbl1Y[5], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xea, pAttr->u16AFTbl1Y[6], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xec, pAttr->u16AFTbl1Y[7], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xee, pAttr->u16AFTbl1Y[8], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xf0, pAttr->u16AFTbl1Y[9], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xf2, pAttr->u16AFTbl1Y[10], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xf4, pAttr->u16AFTbl1Y[11], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xf6, pAttr->u16AFTbl1Y[12], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x94, pAttr->u8AFTbl2X[0], 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x94, pAttr->u8AFTbl2X[1], 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x94, pAttr->u8AFTbl2X[2], 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x94, pAttr->u8AFTbl2X[3], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x96, pAttr->u8AFTbl2X[4], 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x96, pAttr->u8AFTbl2X[5], 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x96, pAttr->u8AFTbl2X[6], 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x96, pAttr->u8AFTbl2X[7], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x98, pAttr->u8AFTbl2X[8], 0xf);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x98, pAttr->u8AFTbl2X[9], 0xf0);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x98, pAttr->u8AFTbl2X[10], 0xf00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x98, pAttr->u8AFTbl2X[11], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x9a, pAttr->u16AFTbl2Y[0], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x9c, pAttr->u16AFTbl2Y[1], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x9e, pAttr->u16AFTbl2Y[2], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xa0, pAttr->u16AFTbl2Y[3], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xa2, pAttr->u16AFTbl2Y[4], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xa4, pAttr->u16AFTbl2Y[5], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xa6, pAttr->u16AFTbl2Y[6], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xa8, pAttr->u16AFTbl2Y[7], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xaa, pAttr->u16AFTbl2Y[8], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xac, pAttr->u16AFTbl2Y[9], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xae, pAttr->u16AFTbl2Y[10], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb0, pAttr->u16AFTbl2Y[11], 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb2, pAttr->u16AFTbl2Y[12], 0x1fff);
    return 0;
}

int HAL_ISP_AfSetBnr(HAL_ISP_HANDLE hnd, CusAFBNR_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfe, pAttr->u8BnrEn, 1);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xcc, pAttr->u8FilterStr, 0xfc00);
    return 0;
}

int HAL_ISP_AfSetYParam(HAL_ISP_HANDLE hnd, CusAFYParam_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    if (pAttr->r == 0 && pAttr->g == 0 && pAttr->b == 0)
    {
        pAttr->r = 76;
        pAttr->g = 75;
        pAttr->b = 29;
    }
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 4, pAttr->r, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 4, pAttr->g, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 6, pAttr->g, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 6, pAttr->b, 0xff00);
    return 0;
}

int HAL_ISP_AfSetPreFilter(HAL_ISP_HANDLE hnd, CusAFPreFilter_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0, pAttr->u8IIR1En, 0x20);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x30, pAttr->u8IIR1Cor, 3);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x30, pAttr->u8IIR1Hor, 0x30);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x30, pAttr->u8IIR1Vert, 0x300);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x30, pAttr->u8IIR1Cent, 0x3000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x30, pAttr->u8IIR1Div, 0xc);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0, pAttr->u8IIR2En, 0x40);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x32, pAttr->u8IIR2Cor, 3);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x32, pAttr->u8IIR2Hor, 0x30);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x32, pAttr->u8IIR2Vert, 0x300);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x32, pAttr->u8IIR2Cent, 0x3000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x32, pAttr->u8IIR2Div, 0xc);
    return 0;
}

int HAL_ISP_AfSetFirFilter(HAL_ISP_HANDLE hnd, CusAFFirFilter_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    u8 sft;
    u8 b0;
    u8 b1;
    u8 b2;

    if (pAttr->u8FIR_b0 == 0 && pAttr->u8FIR_b1 == 0 && pAttr->u8FIR_b2 == 0)
    {
        CamOsMemcpy(pAttr, &g_ispAfFirFilterInit, sizeof(CusAFFirFilter_t));
    }
    b0 = pAttr->u8FIR_b0 > 31 ? 0 : pAttr->u8FIR_b0;
    b1 = pAttr->u8FIR_b1 > 31 ? 0 : pAttr->u8FIR_b1;
    b2 = pAttr->u8FIR_b2 > 31 ? 0 : pAttr->u8FIR_b2;
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfa, pAttr->u8FIR_b0, 0x3f);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfa, pAttr->u8FIR_b1, 0x3f00);
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfc, pAttr->u8FIR_b2, 0x3f);
    sft = 0;
    while ((1 << sft) < IQ_MAX(IQ_MAX(b0, b1), b2))
    {
        sft++;
    }
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfc, sft, 0x700);
    return 0;
}

int HAL_ISP_AfSetYMap(HAL_ISP_HANDLE hnd, CusAFYMap_t *pAttr, u8 afSrc)
{
    ISP_HalHandle_t *handle = hnd;
    CusAFYMap_t *pIspAfYMapCurve1Init;
    u16 val;

    if (afSrc == 0)
    {
        if (pAttr->u8YMapEn == 0)
        {
            CamOsMemcpy(pAttr->u8YMapX, g_ispAfYMapCurve1Init.u8YMapX, sizeof(pAttr->u8YMapX));
            pIspAfYMapCurve1Init = &g_ispAfYMapCurve1Init;
        }
        else
        {
            CamOsMemcpy(pAttr->u8YMapX, g_ispAfYMapCurve2Init.u8YMapX, sizeof(pAttr->u8YMapX));
            pIspAfYMapCurve1Init = &g_ispAfYMapCurve2Init;
        }
        val = 1;
        CamOsMemcpy(pAttr->u16YMapY, pIspAfYMapCurve1Init->u16YMapY, sizeof(pAttr->u16YMapY));
    }
    else
    {
        CamOsMemcpy(pAttr->u8YMapX, g_ispAfYMapCurve3Init.u8YMapX, sizeof(pAttr->u8YMapX));
        CamOsMemcpy(pAttr->u16YMapY, g_ispAfYMapCurve3Init.u16YMapY, sizeof(pAttr->u16YMapY));
        val = pAttr->u8YMapEn;
    }
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0, pAttr->u8YMapEn, 1);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb4, val, 1);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb4, 4, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb6, 16, 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb6, 64, 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb8, pAttr->u8YMapX[0], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xba, pAttr->u8YMapX[1], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xbc, pAttr->u8YMapX[2], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xbe, pAttr->u8YMapX[3], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc0, pAttr->u8YMapX[4], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc2, pAttr->u8YMapX[5], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc4, pAttr->u8YMapX[6], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc6, pAttr->u8YMapX[7], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc8, pAttr->u8YMapX[8], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xca, pAttr->u8YMapX[9], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xcc, pAttr->u8YMapX[10], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xce, pAttr->u8YMapX[11], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd0, pAttr->u8YMapX[12], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd2, pAttr->u8YMapX[13], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd4, pAttr->u8YMapX[14], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd6, pAttr->u8YMapX[15], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd8, pAttr->u8YMapX[16], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xda, pAttr->u8YMapX[17], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xdc, pAttr->u8YMapX[18], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xde, pAttr->u8YMapX[19], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe0, pAttr->u8YMapX[20], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe2, pAttr->u8YMapX[21], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe4, pAttr->u8YMapX[22], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe6, pAttr->u8YMapX[23], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe8, pAttr->u8YMapX[24], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xea, pAttr->u8YMapX[25], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xec, pAttr->u8YMapX[26], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xee, pAttr->u8YMapX[27], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf0, pAttr->u8YMapX[28], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf2, pAttr->u8YMapX[29], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf4, pAttr->u8YMapX[30], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf6, pAttr->u8YMapX[31], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf8, pAttr->u8YMapX[32], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xfa, pAttr->u8YMapX[33], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xfc, pAttr->u8YMapX[34], 0xf000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xb8, pAttr->u16YMapY[0], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xba, pAttr->u16YMapY[1], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xbc, pAttr->u16YMapY[2], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xbe, pAttr->u16YMapY[3], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc0, pAttr->u16YMapY[4], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc2, pAttr->u16YMapY[5], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc4, pAttr->u16YMapY[6], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc6, pAttr->u16YMapY[7], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xc8, pAttr->u16YMapY[8], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xca, pAttr->u16YMapY[9], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xcc, pAttr->u16YMapY[10], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xce, pAttr->u16YMapY[11], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd0, pAttr->u16YMapY[12], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd2, pAttr->u16YMapY[13], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd4, pAttr->u16YMapY[14], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd6, pAttr->u16YMapY[15], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xd8, pAttr->u16YMapY[16], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xda, pAttr->u16YMapY[17], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xdc, pAttr->u16YMapY[18], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xde, pAttr->u16YMapY[19], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe0, pAttr->u16YMapY[20], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe2, pAttr->u16YMapY[21], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe4, pAttr->u16YMapY[22], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe6, pAttr->u16YMapY[23], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xe8, pAttr->u16YMapY[24], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xea, pAttr->u16YMapY[25], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xec, pAttr->u16YMapY[26], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xee, pAttr->u16YMapY[27], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf0, pAttr->u16YMapY[28], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf2, pAttr->u16YMapY[29], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf4, pAttr->u16YMapY[30], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf6, pAttr->u16YMapY[31], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xf8, pAttr->u16YMapY[32], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xfa, pAttr->u16YMapY[33], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xfc, pAttr->u16YMapY[34], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0xfe, pAttr->u16YMapY[35], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0, pAttr->u8YMapLumaSource, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0, pAttr->u8LumaSrc, 0x3000);
    return 0;
}

int HAL_ISP_AfSetLdg(HAL_ISP_HANDLE hnd, CusAFLdg_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    if (*(s16 *)pAttr->u8IIRCurveY == 0 && *(s16 *)(pAttr->u8IIRCurveY + 2) == 0 && pAttr->u8IIRCurveY[4] == 0)
    {
        CamOsMemcpy(pAttr, &g_ispAfLdgInit, sizeof(CusAFLdg_t));
    }
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 4, pAttr->u8IIR1En, 1);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 4, pAttr->u8IIR2En, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 4, pAttr->u8FIRHEn, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 4, pAttr->u8FIRVEn, 0x1000);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x4c, pAttr->u16IIRCurveX[0], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x4e, pAttr->u16IIRCurveX[1], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x50, pAttr->u16IIRCurveX[2], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x52, pAttr->u16IIRCurveX[3], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x54, pAttr->u16IIRCurveX[4], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x56, pAttr->u16IIRCurveX[5], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x58, pAttr->u8IIRCurveY[0], 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x58, pAttr->u8IIRCurveY[1], 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x5a, pAttr->u8IIRCurveY[2], 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x5a, pAttr->u8IIRCurveY[3], 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x5c, pAttr->u8IIRCurveY[4], 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x5c, pAttr->u8IIRCurveY[5], 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x68, pAttr->u16FIRCurveX[0], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x6a, pAttr->u16FIRCurveX[1], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x6c, pAttr->u16FIRCurveX[2], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x6e, pAttr->u16FIRCurveX[3], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x70, pAttr->u16FIRCurveX[4], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x72, pAttr->u16FIRCurveX[5], 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x74, pAttr->u8FIRCurveY[0], 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x74, pAttr->u8FIRCurveY[1], 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x76, pAttr->u8FIRCurveY[2], 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x76, pAttr->u8FIRCurveY[3], 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x78, pAttr->u8FIRCurveY[4], 0xff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x78, pAttr->u8FIRCurveY[5], 0xff00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x5e, (u32)((int)(((u32)pAttr->u8IIRCurveY[1] - (u32)pAttr->u8IIRCurveY[0]) * 256) / (int)((u32)pAttr->u16IIRCurveX[1] - (u32)pAttr->u16IIRCurveX[0]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x60, (u32)((int)(((u32)pAttr->u8IIRCurveY[2] - (u32)pAttr->u8IIRCurveY[1]) * 256) / (int)((u32)pAttr->u16IIRCurveX[2] - (u32)pAttr->u16IIRCurveX[1]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x62, (u32)((int)(((u32)pAttr->u8IIRCurveY[3] - (u32)pAttr->u8IIRCurveY[2]) * 256) / (int)((u32)pAttr->u16IIRCurveX[3] - (u32)pAttr->u16IIRCurveX[2]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x64, (u32)((int)(((u32)pAttr->u8IIRCurveY[4] - (u32)pAttr->u8IIRCurveY[3]) * 256) / (int)((u32)pAttr->u16IIRCurveX[4] - (u32)pAttr->u16IIRCurveX[3]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x66, (u32)((int)(((u32)pAttr->u8IIRCurveY[5] - (u32)pAttr->u8IIRCurveY[4]) * 256) / (int)((u32)pAttr->u16IIRCurveX[5] - (u32)pAttr->u16IIRCurveX[4]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x7a, (u32)((int)(((u32)pAttr->u8FIRCurveY[1] - (u32)pAttr->u8FIRCurveY[0]) * 256) / (int)((u32)pAttr->u16FIRCurveX[1] - (u32)pAttr->u16FIRCurveX[0]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x7c, (u32)((int)(((u32)pAttr->u8FIRCurveY[2] - (u32)pAttr->u8FIRCurveY[1]) * 256) / (int)((u32)pAttr->u16FIRCurveX[2] - (u32)pAttr->u16FIRCurveX[1]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x7e, (u32)((int)(((u32)pAttr->u8FIRCurveY[3] - (u32)pAttr->u8FIRCurveY[2]) * 256) / (int)((u32)pAttr->u16FIRCurveX[3] - (u32)pAttr->u16FIRCurveX[2]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x80, (u32)((int)(((u32)pAttr->u8FIRCurveY[4] - (u32)pAttr->u8FIRCurveY[3]) * 256) / (int)((u32)pAttr->u16FIRCurveX[4] - (u32)pAttr->u16FIRCurveX[3]) << 20) >> 20, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 0x82, (u32)((int)(((u32)pAttr->u8FIRCurveY[5] - (u32)pAttr->u8FIRCurveY[4]) * 256) / (int)((u32)pAttr->u16FIRCurveX[5] - (u32)pAttr->u16FIRCurveX[4]) << 20) >> 20, 0x1fff);
    return 0;
}

int HAL_ISP_AfSetPeakMode(HAL_ISP_HANDLE hnd, CusAFPeakMode_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 6, pAttr->u8IIR1En, 0x20);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 6, pAttr->u8IIR2En, 0x40);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 6, pAttr->u8SubSample, 0x1f00);
    HAL_ISP_RegWM(handle, handle->isp_af1_cfg, 6, pAttr->u8Overlap, 0xe000);
    return 0;
}

int HAL_ISP_AfSetGMode(HAL_ISP_HANDLE hnd, CusAFGMode_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0, pAttr->u8GModeEn, 0x2000);
    return 0;
}

int HAL_ISP_AfSetRoiMode(HAL_ISP_HANDLE hnd, u32 mode, u32 verticalBlkNum)
{
    ISP_HalHandle_t *handle = hnd;
    u16 val;

    if (verticalBlkNum == 0)
    {
        ISP_ERR(6248, "bad vblkNum:%d\n", 0);
        return -1;
    }
    if (mode == 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, 0, 0x400);
        val = 0;
        HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfe, val, 0xf00);
        return 0;
    }
    if (mode != 1)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 8, 1, 0x400);
    val = (s16)verticalBlkNum - 1;
    HAL_ISP_RegWM(handle, handle->isp_af_cfg, 0xfe, val, 0xf00);
    return 0;
}

static const ISP_RegIndexTableWM_t g_ispAfSetWinRegTable[64] = {
    {.offset = 28, .mask = 4095},
    {.offset = 32, .mask = 4095},
    {.offset = 30, .mask = 4095},
    {.offset = 34, .mask = 4095},
    {.offset = 36, .mask = 4095},
    {.offset = 40, .mask = 4095},
    {.offset = 38, .mask = 4095},
    {.offset = 42, .mask = 4095},
    {.offset = 44, .mask = 4095},
    {.offset = 48, .mask = 4095},
    {.offset = 46, .mask = 4095},
    {.offset = 50, .mask = 4095},
    {.offset = 52, .mask = 4095},
    {.offset = 56, .mask = 4095},
    {.offset = 54, .mask = 4095},
    {.offset = 58, .mask = 4095},
    {.offset = 60, .mask = 4095},
    {.offset = 64, .mask = 4095},
    {.offset = 62, .mask = 4095},
    {.offset = 66, .mask = 4095},
    {.offset = 68, .mask = 4095},
    {.offset = 72, .mask = 4095},
    {.offset = 70, .mask = 4095},
    {.offset = 74, .mask = 4095},
    {.offset = 76, .mask = 4095},
    {.offset = 80, .mask = 4095},
    {.offset = 78, .mask = 4095},
    {.offset = 82, .mask = 4095},
    {.offset = 84, .mask = 4095},
    {.offset = 88, .mask = 4095},
    {.offset = 86, .mask = 4095},
    {.offset = 90, .mask = 4095},
    {.offset = 92, .mask = 4095},
    {.offset = 96, .mask = 4095},
    {.offset = 94, .mask = 4095},
    {.offset = 98, .mask = 4095},
    {.offset = 100, .mask = 4095},
    {.offset = 104, .mask = 4095},
    {.offset = 102, .mask = 4095},
    {.offset = 106, .mask = 4095},
    {.offset = 108, .mask = 4095},
    {.offset = 112, .mask = 4095},
    {.offset = 110, .mask = 4095},
    {.offset = 114, .mask = 4095},
    {.offset = 116, .mask = 4095},
    {.offset = 120, .mask = 4095},
    {.offset = 118, .mask = 4095},
    {.offset = 122, .mask = 4095},
    {.offset = 124, .mask = 4095},
    {.offset = 128, .mask = 4095},
    {.offset = 126, .mask = 4095},
    {.offset = 130, .mask = 4095},
    {.offset = 132, .mask = 4095},
    {.offset = 136, .mask = 4095},
    {.offset = 134, .mask = 4095},
    {.offset = 138, .mask = 4095},
    {.offset = 140, .mask = 4095},
    {.offset = 144, .mask = 4095},
    {.offset = 142, .mask = 4095},
    {.offset = 146, .mask = 4095},
    {.offset = 148, .mask = 4095},
    {.offset = 152, .mask = 4095},
    {.offset = 150, .mask = 4095},
    {.offset = 154, .mask = 4095},
};

int HAL_ISP_AfSetWin(HAL_ISP_HANDLE hnd, ISP_Cus3aAfWin_t *pWin, ISP_WindowRect_t *pRect, u8 afSrc, u8 gMode, u32 bnRatio)
{
    ISP_HalHandle_t *handle = hnd;
    u8 id;
    ISP_Cus3aAfSubWin_t *pSubWin;
    const ISP_RegIndexTableWM_t *pRegTable;
    u32 startX;
    u32 startY;
    u32 endX;
    u32 endY;

    for (id = 0; id < 16; id++)
    {
        pSubWin = &pWin->subWin[id];
        startX = pSubWin->startX * pRect->w >> 10;
        startY = pSubWin->startY * pRect->h >> 10;
        endX = pSubWin->endX * pRect->w >> 10;
        endY = pSubWin->endY * pRect->h >> 10;
        if (endX >= pRect->w)
        {
            endX = pRect->w - 2;
        }
        if (endY >= pRect->h)
        {
            endY = pRect->h - 2;
        }
        if (gMode == 1)
        {
            endX -= 1;
            endY -= 1;
        }
        else if (afSrc == E_ISP_AF_SOURCE_BF_3DNR && bnRatio < 2)
        {
            startX = (startX + 3) / 4 * 2;
            startY = (startY + 3) / 4 * 2;
            endX = (endX + 3) / 4 * 2 - 3;
            endY = (endY + 3) / 4 * 2 - 2;
        }
        else if (afSrc == E_ISP_AF_SOURCE_BF_3DNR && bnRatio == 2)
        {
            startX = (startX + 7) / 8 * 2;
            startY = (startY + 3) / 4 * 2;
            endX = (endX + 7) / 8 * 2 - 3;
            endY = (endY + 3) / 4 * 2 - 2;
        }
        else
        {
            startX = startX / 4 * 2;
            endX = endX / 4 * 2 - 1;
            endY -= 2;
        }
        if (endX == 0)
        {
            endX = 1;
        }
        if (endY == 0)
        {
            endY = 1;
        }
        if (startX > endX || startY > endY)
        {
            ISP_ERR(6359, "af win param err(%d,%d,%d,%d)\n", startX, endX, startY, endY);
            return -1;
        }
        pRegTable = &g_ispAfSetWinRegTable[id * 4];
        HAL_ISP_RegWM(handle, handle->isp_af_cfg, pRegTable[0].offset, startX, pRegTable[0].mask);
        HAL_ISP_RegWM(handle, handle->isp_af_cfg, pRegTable[1].offset, startY, pRegTable[1].mask);
        HAL_ISP_RegWM(handle, handle->isp_af_cfg, pRegTable[2].offset, endX, pRegTable[2].mask);
        HAL_ISP_RegWM(handle, handle->isp_af_cfg, pRegTable[3].offset, endY, pRegTable[3].mask);
    }
    HAL_ISP_AfSetRoiMode(handle, pWin->roiMode, pWin->verticalBlockNum);
    return 0;
}

u32 HAL_ISP_RgbirGetPipeId(void)
{
    return 0xffffffff;
}

int HAL_ISP_RgbirSetPathEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    return 0;
}

int HAL_ISP_RgbirSetWin(HAL_ISP_HANDLE hnd, ISP_RgbirWin_t *pWin)
{
    return 0;
}

int HAL_ISP_RgbirStaEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    return 0;
}

int HAL_ISP_HdrGetDmaPipeId(u8 *pWdmaPieId, u8 *pRdmaPieId, u8 count)
{
    u8 wdmaPipe[2] = {0, 1};
    u8 rdmaPipe[2] = {0, 1};
    u8 i;

    if (count > 2)
    {
        return -1;
    }
    for (i = 0; i < count; i++)
    {
        if (pWdmaPieId != NULL)
        {
            pWdmaPieId[i] = wdmaPipe[i];
        }
        if (pRdmaPieId != NULL)
        {
            pRdmaPieId[i] = rdmaPipe[i];
        }
    }
    return 0;
}

int HAL_ISP_HdrOnlyLongEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp2_cfg, 0x10, enable, 0x200);
    return 0;
}

int HAL_ISP_HdrSetEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_hdr_cfg, 0, enable, 1);
    return 0;
}

bool HAL_ISP_HdrGetEnableStatus(HAL_ISP_HANDLE hnd)
{
    return ((ISP_HalHandle_t *)hnd)->isp_hdr_cfg->reg_hdr_en;
}

int HAL_ISP_HdrSetFusionMode(HAL_ISP_HANDLE hnd, ISP_HDRFusionType_e fusion, u32 exposureMask)
{
    return 0;
}

int HAL_ISP_HdrSetLineCountY(HAL_ISP_HANDLE hnd, u32 line)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_hdr_cfg, 0xf4, line, 0xffff);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_hdr_cfg, 0xf6, line, 0xffff);
    return 0;
}

int HAL_ISP_HdrGetVifChnIdx(ISP_HdrData_t *pHdrData, u8 *pVifChnId, u8 count)
{
    u8 i;
    u8 hdrVifChnIdxMap[4][2] = {{1, 0}, {0, 0}, {1, 0}, {2, 0}};

    if (count > 2)
    {
        return -1;
    }
    for (i = 0; i < count; i++)
    {
        switch (pHdrData->type)
        {
            case E_ISP_HDR_TYPE_VC:
            case E_ISP_HDR_TYPE_DOL:
                pVifChnId[i] = hdrVifChnIdxMap[0][i];
                break;
            case E_ISP_HDR_TYPE_COMP:
            case E_ISP_HDR_TYPE_DCG:
                pVifChnId[i] = hdrVifChnIdxMap[1][i];
                break;
            case E_ISP_HDR_TYPE_LI:
                pVifChnId[i] = hdrVifChnIdxMap[2][i];
                break;
            case E_ISP_HDR_TYPE_COMPVS:
                pVifChnId[i] = hdrVifChnIdxMap[3][i];
                break;
            default:
                return -1;
        }
    }
    return 0;
}

int HAL_ISP_WdrConfigBufLayout(ss_miu_addr_t miuAddr, ISP_WdrBufferLayout_t *pLayout)
{
    u8 bg1Count;
    u8 ly2TgnCount;
    u8 ly2RgnCount;
    u8 ly3Count;
    u8 oriCount;
    u8 fCount;
    u8 motCount;
    int i;
    u8 sigmaCount;

    pLayout->bg1Addr[0] = 0;
    pLayout->bg1Addr[1] = 0;
    pLayout->bg1Addr[2] = 0;
    pLayout->ly2TgnAddr[0] = 0;
    pLayout->ly2TgnAddr[1] = 0;
    pLayout->ly2RgnAddr[0] = 0;
    pLayout->ly2RgnAddr[1] = 0;
    pLayout->ly3Addr[0] = 0;
    pLayout->ly3Addr[1] = 0;
    pLayout->oriAddr[0] = 0;
    pLayout->oriAddr[1] = 0;
    pLayout->fAddr[0] = 0;
    pLayout->fAddr[1] = 0;
    pLayout->fAddr[2] = 0;
    pLayout->motAddr[0] = 0;
    pLayout->motAddr[1] = 0;
    pLayout->motAddr[2] = 0;
    pLayout->sigmaAddr[0] = 0;
    pLayout->sigmaAddr[1] = 0;
    sigmaCount = pLayout->sigmaCount;
    for (i = 0; i < sigmaCount; i++)
    {
        pLayout->sigmaAddr[i] = miuAddr;
        miuAddr += pLayout->sigmaSize;
    }
    bg1Count = pLayout->bg1Count;
    for (i = 0; i < bg1Count; i++)
    {
        pLayout->bg1Addr[i] = miuAddr;
        miuAddr += pLayout->bg1Size;
    }
    ly2TgnCount = pLayout->ly2TgnCount;
    for (i = 0; i < ly2TgnCount; i++)
    {
        pLayout->ly2TgnAddr[i] = miuAddr;
        miuAddr += pLayout->ly2TgnSize;
    }
    ly2RgnCount = pLayout->ly2RgnCount;
    for (i = 0; i < ly2RgnCount; i++)
    {
        pLayout->ly2RgnAddr[i] = miuAddr;
        miuAddr += pLayout->ly2RgnSize;
    }
    ly3Count = pLayout->ly3Count;
    for (i = 0; i < ly3Count; i++)
    {
        pLayout->ly3Addr[i] = miuAddr;
        miuAddr += pLayout->ly3Size;
    }
    oriCount = pLayout->oriCount;
    for (i = 0; i < oriCount; i++)
    {
        pLayout->oriAddr[i] = miuAddr;
        miuAddr += pLayout->oriSize;
    }
    fCount = pLayout->fCount;
    for (i = 0; i < fCount; i++)
    {
        pLayout->fAddr[i] = miuAddr;
        miuAddr += pLayout->fSize;
    }
    motCount = pLayout->motCount;
    for (i = 0; i < motCount; i++)
    {
        pLayout->motAddr[i] = miuAddr;
        miuAddr += pLayout->motSize;
    }
    return 0;
}

int HAL_ISP_WdrEnableClk(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 8, enable, 0x40);
    return 0;
}

bool HAL_ISP_WdrGetEnableStatus(HAL_ISP_HANDLE hnd)
{
    return ((ISP_HalHandle_t *)hnd)->isp_wdr0_cfg->reg_wdr_en;
}

int HAL_ISP_WdrSetEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_wdr0_cfg, 0, enable, 1);
    return 0;
}

int HAL_ISP_WdrSetCtrlReg(HAL_ISP_HANDLE hnd, ISP_WdrData_t *pWdrData, bool firstFrame)
{
    ISP_HalHandle_t *handle = hnd;
    u8 mode = pWdrData->mode;
    u8 preMode = pWdrData->preMode;
    u32 aiWdrType = pWdrData->aiWdrType;
    u8 syncmdEn = 0;
    u8 ndly2t = 0;
    u8 aibg1En = 0;
    u8 aibg2En = 0;
    u8 srcRdEn = 0;
    u8 bgRdEn;
    u8 aibg2RdEn = 0;
    u8 aibg2ResEn;
    u8 modeSwitch = 0;
    u8 swmodeEn = 1;
    u8 eisEn = 0;

    switch (mode)
    {
        case E_ISP_WDR_MODE_DELAY:
            srcRdEn = 1;
            swmodeEn = 0;
            break;
        case E_ISP_WDR_MODE_DELAY_EIS:
            srcRdEn = 1;
            eisEn = 1;
            break;
        case E_ISP_WDR_MODE_NODELAY1:
            srcRdEn = 1;
            syncmdEn = 1;
            break;
        case E_ISP_WDR_MODE_NODELAY2:
            srcRdEn = 1;
            syncmdEn = 1;
            ndly2t = 1;
            break;
        case E_ISP_WDR_MODE_AI:
            srcRdEn = 1;
            syncmdEn = 1;
            aibg1En = (aiWdrType & E_ISP_AI_WDR_TYPE_BG1) != 0;
            aibg2En = (aiWdrType & E_ISP_AI_WDR_TYPE_BG2) != 0;
            if (pWdrData->frameRecord > 1)
            {
                aibg2RdEn = aibg2En;
            }
            break;
        default:
            break;
    }
    bgRdEn = syncmdEn;
    aibg2ResEn = aibg2En;
    if (pWdrData->frameRecord == 0)
    {
        if (preMode == E_ISP_WDR_MODE_DELAY && (mode == E_ISP_WDR_MODE_NODELAY1 || mode == E_ISP_WDR_MODE_NODELAY2))
        {
            modeSwitch = 1;
            bgRdEn = 0;
        }
        if ((preMode == E_ISP_WDR_MODE_NODELAY1 || preMode == E_ISP_WDR_MODE_NODELAY2) && mode == E_ISP_WDR_MODE_AI)
        {
            modeSwitch = 1;
        }
    }
    if (firstFrame)
    {
        srcRdEn = 0;
        bgRdEn = 0;
        aibg2ResEn = 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0, swmodeEn, 2);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, syncmdEn, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, ndly2t, 8);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, aibg1En, 2);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, aibg2En, 4);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, bgRdEn, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, srcRdEn, 0x200);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x40, aibg2RdEn, 0x400);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0x12, aibg2ResEn, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0, modeSwitch, 4);
    HAL_ISP_RegWM(handle, handle->isp_wdr0_cfg, 0, eisEn, 8);
    return 0;
}

int HAL_ISP_WdrTrig1stFrame(HAL_ISP_HANDLE hnd)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_wdr0_cfg, 0, 1, 0x40);
    return 0;
}

int HAL_ISP_WdrTrig1stFrameEx(HAL_ISP_HANDLE hnd, u32 chn)
{
    ISP_HalHandle_t *handle = hnd;
    u16 offset;

    if (chn == 0)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd8, 0, 0x100);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd8, 0, 0x100);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd8, 0, 0x100);
        offset = 216;
        HAL_ISP_RegWM(handle, handle->isp0_cfg, offset, 1, 0x100);
        return 0;
    }
    if (chn == 1)
    {
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xda, 0, 0x100);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xda, 0, 0x100);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xda, 0, 0x100);
        offset = 218;
        HAL_ISP_RegWM(handle, handle->isp0_cfg, offset, 1, 0x100);
        return 0;
    }
    if (chn != 2 && chn != 3)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xdc, 0, 0x100);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xdc, 0, 0x100);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xdc, 0, 0x100);
    offset = 220;
    HAL_ISP_RegWM(handle, handle->isp0_cfg, offset, 1, 0x100);
    return 0;
}

int HAL_ISP_WdrBufProfile(ISP_WdrData_t *pWdrData, ISP_SwapBufIndex_t swapIdx, ISP_WdrDmaAddr_t *pDmaAddr, ISP_AiTensorAddr_t *pTensorAddr)
{
    ISP_WdrBufferLayout_t *pLayout = &pWdrData->bufLayout;
    ISP_DnrData_t *pDnrData;
    u32 mode = pWdrData->mode;
    u8 frameRecord = pWdrData->frameRecord;
    u8 delayCount = frameRecord - 1;
    u32 cur2 = swapIdx.swap2Idx;
    u32 pre2 = 1 - cur2;
    u32 cur3 = swapIdx.swap3Idx;
    u32 pre3 = (cur3 + 2) % 3;
    u32 next3 = (cur3 + 1) % 3;
    u32 readIdx;
    bool ringMode = false;

    CamOsMemset(pDmaAddr, 0, sizeof(ISP_WdrDmaAddr_t));
    if (mode == 1 || mode == 3)
    {
        pDmaAddr->bg1Write = pLayout->bg1Addr[0];
        pDmaAddr->bg1Read = pLayout->bg1Addr[0];
        pDmaAddr->ly2RgnWrite = pLayout->ly2RgnAddr[0];
        pDmaAddr->ly2RgnRead = pLayout->ly2RgnAddr[0];
        pDmaAddr->ly2TgnWrite = pLayout->ly2TgnAddr[0];
        pDmaAddr->ly2TgnRead = pLayout->ly2TgnAddr[0];
        pDmaAddr->ly3Write = pLayout->ly3Addr[0];
        pDmaAddr->ly3Read = pLayout->ly3Addr[0];
        if (mode == 3)
        {
            pDmaAddr->originWrite = pLayout->oriAddr[0];
            pDmaAddr->originRead = pLayout->oriAddr[0];
        }
    }
    else if (mode == 2 || mode == 4 || mode == 5)
    {
        ringMode = delayCount > 1;
        readIdx = ringMode ? cur2 : pre2;
        pDmaAddr->bg1Write = pLayout->bg1Addr[cur2];
        pDmaAddr->bg1Read = pLayout->bg1Addr[readIdx];
        pDmaAddr->ly2RgnWrite = pLayout->ly2RgnAddr[cur2];
        pDmaAddr->ly2RgnRead = pLayout->ly2RgnAddr[readIdx];
        pDmaAddr->ly2TgnWrite = pLayout->ly2TgnAddr[cur2];
        pDmaAddr->ly2TgnRead = pLayout->ly2TgnAddr[readIdx];
        pDmaAddr->ly3Write = pLayout->ly3Addr[cur2];
        pDmaAddr->ly3Read = pLayout->ly3Addr[readIdx];
        pDmaAddr->originWrite = pLayout->oriAddr[cur2];
        pDmaAddr->originRead = pLayout->oriAddr[readIdx];
        if (pWdrData->aiWdrType & E_ISP_AI_WDR_TYPE_BG1 && mode == 5)
        {
            if (ringMode)
            {
                pDmaAddr->bg1Write = pLayout->bg1Addr[cur3];
                pDmaAddr->bg1Read = pLayout->bg1Addr[cur3];
            }
            else
            {
                pDmaAddr->bg1Write = pLayout->bg1Addr[cur2];
                pDmaAddr->bg1Read = pLayout->bg1Addr[pre2];
            }
        }
        if (pWdrData->aiWdrType & E_ISP_AI_WDR_TYPE_BG2 && mode == 5)
        {
            pDmaAddr->fmapWrite = pLayout->fAddr[cur3];
            pDmaAddr->fmapRead = pLayout->fAddr[ringMode ? cur3 : pre3];
            pTensorAddr->au64PhyAddr[0] = pLayout->fAddr[pre3];
            pTensorAddr->au64PhyAddr[1] = pLayout->sigmaAddr[pre2];
            pTensorAddr->au64PhyAddr[2] = pLayout->fAddr[next3];
        }
    }
    pDnrData = pWdrData->pRefDnrData;
    if (mode >= 3 && mode <= 5 && pDnrData != NULL && pDnrData->level != 0)
    {
        if (frameRecord == 1)
        {
            pDnrData->histWdmaAddr[0] = pLayout->motAddr[cur3];
            pDnrData->histRdmaAddr[0] = pLayout->motAddr[cur3];
            pDmaAddr->motRead = pLayout->motAddr[cur3];
        }
        else if (delayCount == 1)
        {
            pDnrData->histWdmaAddr[0] = pLayout->motAddr[cur3];
            pDnrData->histRdmaAddr[0] = pLayout->motAddr[pre3];
            pDmaAddr->motRead = pLayout->motAddr[pre3];
        }
        else
        {
            pDnrData->histWdmaAddr[0] = pLayout->motAddr[cur3 % 3];
            pDnrData->histRdmaAddr[0] = pLayout->motAddr[pre3];
            pDmaAddr->motRead = pLayout->motAddr[next3];
        }
    }
    pTensorAddr->u32InputTensorCount = pWdrData->aiDesc.inOutDesc.inCount;
    pTensorAddr->u32OutputTensorCount = pWdrData->aiDesc.inOutDesc.outCount;
    pWdrData->ringMode = ringMode;
    return 0;
}

int HAL_ISP_WdrDmaConfig(HAL_ISP_HANDLE hnd, ISP_WdrData_t *pWdrData, const ISP_WdrDmaAddr_t *pDmaAddr, HalIspRegShadowPerFrame_t *pIspShdPerFrame)
{
    bool mode;
    ISP_HalHandle_t *handle = hnd;
    u8 wdr_bg2_ly2_ym1;
    u16 wdr_bg2_ly3_ym1;
    u16 wdr_bg1_ynum_m1;
    ISP_DnrData_t *pRefDnrData;
    u32 wdr_bg2_ly2_xm1;
    ISP_UdmaRingModeAttr_t ringAttr;
    ISP_UdmaAdvanceAttr_t advanceAttr;
    ISP_UdmaBasicAttr_t basicAttr;
    u16 linesm1;

    memset(&basicAttr, 0, sizeof(basicAttr));
    memset(&ringAttr, 0, sizeof(ringAttr));
    memset(&advanceAttr, 0, sizeof(advanceAttr));
    wdr_bg2_ly2_xm1 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly2_xm1;
    wdr_bg2_ly2_ym1 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly2_ym1;
    mode = pWdrData->ringMode;
    linesm1 = mode;
    advanceAttr.reg_reqth = 8;
    advanceAttr.reg_size = 2;
    advanceAttr.reg_qosth = 25;
    advanceAttr.reg_size_max = 5;
    if (pDmaAddr->ly2RgnWrite != 0 && pDmaAddr->ly2RgnRead != 0)
    {
        ringAttr.mode = mode;
        ringAttr.reg_linesm1 = linesm1;
        if (mode)
        {
            ringAttr.reg_linesm1 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly2_ym1 + 1;
        }
        ringAttr.reg_r2w_mode = ringAttr.mode;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_wdr_wdma_cfg, 0, &ringAttr);
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_wdr_rdma_cfg, 0, &ringAttr);
        _HAL_ISP_UdmawChnAdvanceConfig(handle, &handle->isp_wdr_wdma_cfg, 0, &advanceAttr);
        _HAL_ISP_UdmarChnAdvanceConfig(handle, &handle->isp_wdr_rdma_cfg, 0, &advanceAttr);
        basicAttr.reg_height = wdr_bg2_ly2_ym1 + 1;
        basicAttr.reg_width = (wdr_bg2_ly2_xm1 * 108 + 235) >> 7;
        basicAttr.reg_addr = pDmaAddr->ly2RgnWrite >> 4;
        basicAttr.reg_pitch = basicAttr.reg_width;
        basicAttr.reg_width_pixels = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_wdr_wdma_cfg, 0, &basicAttr);
        basicAttr.reg_addr = pDmaAddr->ly2RgnRead >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_wdr_rdma_cfg, 0, &basicAttr);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
        {
            ISP_INF(7032, "[ly2rgn]read=%#llx, write=%#llx\n", pDmaAddr->ly2RgnRead >> 4, pDmaAddr->ly2RgnWrite >> 4);
        }
    }
    if (pDmaAddr->ly3Write != 0 && pDmaAddr->ly3Read != 0)
    {
        wdr_bg2_ly3_ym1 = pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly3_ym1 + 1;
        ringAttr.mode = mode;
        ringAttr.reg_linesm1 = wdr_bg2_ly3_ym1;
        if (!mode)
        {
            ringAttr.reg_linesm1 = 0;
        }
        ringAttr.reg_r2w_mode = ringAttr.mode;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_wdr_wdma_cfg, 1, &ringAttr);
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_wdr_rdma_cfg, 1, &ringAttr);
        _HAL_ISP_UdmawChnAdvanceConfig(handle, &handle->isp_wdr_wdma_cfg, 1, &advanceAttr);
        _HAL_ISP_UdmarChnAdvanceConfig(handle, &handle->isp_wdr_rdma_cfg, 1, &advanceAttr);
        basicAttr.reg_width = (pIspShdPerFrame->isp_wdr2_cfg.reg_wdr_bg2_ly3_xm1 * 120 + 247) >> 7;
        basicAttr.reg_addr = pDmaAddr->ly3Write >> 4;
        basicAttr.reg_height = wdr_bg2_ly3_ym1;
        basicAttr.reg_pitch = basicAttr.reg_width;
        basicAttr.reg_width_pixels = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_wdr_wdma_cfg, 1, &basicAttr);
        basicAttr.reg_addr = pDmaAddr->ly3Read >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_wdr_rdma_cfg, 1, &basicAttr);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
        {
            ISP_INF(7058, "[ly3]read=%#llx, write=%#llx\n", pDmaAddr->ly3Read >> 4, pDmaAddr->ly3Write >> 4);
        }
    }
    if (pDmaAddr->bg1Write != 0 && pDmaAddr->bg1Read != 0)
    {
        ringAttr.mode = mode;
        wdr_bg1_ynum_m1 = pIspShdPerFrame->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 + 1;
        ringAttr.reg_linesm1 = linesm1;
        if (mode)
        {
            ringAttr.reg_linesm1 = wdr_bg1_ynum_m1;
        }
        ringAttr.reg_r2w_mode = ringAttr.mode;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_wdr_wdma_cfg, 2, &ringAttr);
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_wdr_rdma_cfg, 2, &ringAttr);
        _HAL_ISP_UdmawChnAdvanceConfig(handle, &handle->isp_wdr_wdma_cfg, 2, &advanceAttr);
        _HAL_ISP_UdmarChnAdvanceConfig(handle, &handle->isp_wdr_rdma_cfg, 2, &advanceAttr);
        basicAttr.reg_width = (pIspShdPerFrame->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 * 48 + 175) >> 7;
        basicAttr.reg_addr = pDmaAddr->bg1Write >> 4;
        basicAttr.reg_height = wdr_bg1_ynum_m1;
        basicAttr.reg_pitch = basicAttr.reg_width;
        basicAttr.reg_width_pixels = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_wdr_wdma_cfg, 2, &basicAttr);
        basicAttr.reg_addr = pDmaAddr->bg1Read >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_wdr_rdma_cfg, 2, &basicAttr);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
        {
            ISP_INF(7084, "[bg1]read=%#llx, write=%#llx\n", pDmaAddr->bg1Read >> 4, pDmaAddr->bg1Write >> 4);
        }
    }
    if (pDmaAddr->ly2TgnWrite != 0 && pDmaAddr->ly2TgnRead != 0)
    {
        ringAttr.mode = mode;
        ringAttr.reg_linesm1 = wdr_bg2_ly2_ym1 + 1;
        if (!mode)
        {
            ringAttr.reg_linesm1 = 0;
        }
        ringAttr.reg_r2w_mode = ringAttr.mode;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_wdr_wdma_cfg, 3, &ringAttr);
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_wdr_rdma_cfg, 3, &ringAttr);
        _HAL_ISP_UdmawChnAdvanceConfig(handle, &handle->isp_wdr_wdma_cfg, 3, &advanceAttr);
        _HAL_ISP_UdmarChnAdvanceConfig(handle, &handle->isp_wdr_rdma_cfg, 3, &advanceAttr);
        basicAttr.reg_width = (wdr_bg2_ly2_xm1 * 16 + 143) >> 7;
        basicAttr.reg_addr = pDmaAddr->ly2TgnWrite >> 4;
        basicAttr.reg_height = wdr_bg2_ly2_ym1 + 1;
        basicAttr.reg_pitch = basicAttr.reg_width;
        basicAttr.reg_width_pixels = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_wdr_wdma_cfg, 3, &basicAttr);
        basicAttr.reg_addr = pDmaAddr->ly2TgnRead >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_wdr_rdma_cfg, 3, &basicAttr);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
        {
            ISP_INF(7110, "[ly2tgn]read=%#llx, write=%#llx\n", pDmaAddr->ly2TgnRead >> 4, pDmaAddr->ly2TgnWrite >> 4);
        }
    }
    if (pDmaAddr->originWrite != 0 && pDmaAddr->originRead != 0)
    {
        ringAttr.mode = mode;
        ringAttr.reg_linesm1 = linesm1;
        if (mode)
        {
            ringAttr.reg_linesm1 = pWdrData->height;
        }
        ringAttr.reg_r2w_mode = ringAttr.mode;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_ai_wdma_cfg, 0, &ringAttr);
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_ai_rdma_cfg, 0, &ringAttr);
        basicAttr.reg_width_pixels = pWdrData->width;
        basicAttr.reg_width = (pWdrData->width + 15) * 0x1000 >> 16;
        basicAttr.reg_height = pWdrData->height;
        basicAttr.reg_addr = pDmaAddr->originWrite >> 4;
        basicAttr.reg_pitch = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_ai_wdma_cfg, 0, &basicAttr);
        basicAttr.reg_addr = pDmaAddr->originRead >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 0, &basicAttr);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
        {
            ISP_INF(7131, "[origin]read=%#llx, write=%#llx\n", pDmaAddr->originRead >> 4, pDmaAddr->originWrite >> 4);
        }
    }
    if (pDmaAddr->fmapWrite != 0 && pDmaAddr->fmapRead != 0)
    {
        ringAttr.mode = mode;
        ringAttr.reg_linesm1 = linesm1;
        if (mode)
        {
            ringAttr.reg_linesm1 = pWdrData->height;
        }
        ringAttr.reg_r2w_mode = ringAttr.mode;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_ai_wdma_cfg, 1, &ringAttr);
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_ai_rdma_cfg, 1, &ringAttr);
        basicAttr.reg_width_pixels = pWdrData->width;
        basicAttr.reg_width = (pWdrData->width + 15) * 0x1000 >> 16;
        basicAttr.reg_height = pWdrData->height;
        basicAttr.reg_addr = pDmaAddr->fmapWrite >> 4;
        basicAttr.reg_pitch = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_ai_wdma_cfg, 1, &basicAttr);
        basicAttr.reg_addr = pDmaAddr->fmapRead >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 1, &basicAttr);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
        {
            ISP_INF(7152, "[fmap]read=%#llx, write=%#llx\n", pDmaAddr->fmapRead >> 4, pDmaAddr->fmapWrite >> 4);
        }
    }
    pRefDnrData = pWdrData->pRefDnrData;
    if (pDmaAddr->motRead == 0 || pRefDnrData == NULL)
    {
        return 0;
    }
    basicAttr.reg_width_pixels = (s16)((pWdrData->width + 3) >> 2) + 1;
    basicAttr.reg_width = _HAL_ISP_DnrCalHistReqNum(pRefDnrData->bnRatio, pRefDnrData->width);
    basicAttr.reg_height = ((pRefDnrData->height + 3) >> 2) << 1;
    basicAttr.reg_addr = pDmaAddr->motRead >> 4;
    basicAttr.reg_pitch = basicAttr.reg_width;
    if (pWdrData->frameRecord != 1)
    {
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 2, &basicAttr);
    }
    HAL_ISP_SetModuleMcgGate(handle, E_ISP_PIPE_MODULE_DNR, 0, false);
    HAL_ISP_DnrDmaConfig(handle, 0, pWdrData->pRefDnrData);
    HAL_ISP_SetModuleMcgGate(handle, E_ISP_PIPE_MODULE_DNR, 0, true);
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_WDR_DMA_ADDR))
    {
        ISP_INF(7181, "[mot]read=%#llx, write=%#llx\n", pDmaAddr->motRead >> 4, pDmaAddr->motWrite >> 4);
    }
    return 0;
}

int HAL_ISP_WdrDmaEnable(HAL_ISP_HANDLE hnd, const ISP_WdrDmaAddr_t *pDmaAddr, bool enable)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgrdma *pVirtBase;
    u16 val;

    val = enable;
    HAL_ISP_RegWM(handle, handle->isp_wdr_rdma_cfg.sgrdma[0], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_wdma_cfg.sgwdma[0], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_rdma_cfg.sgrdma[1], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_wdma_cfg.sgwdma[1], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_rdma_cfg.sgrdma[2], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_wdma_cfg.sgwdma[2], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_rdma_cfg.sgrdma[3], 0, enable, 1);
    HAL_ISP_RegWM(handle, handle->isp_wdr_wdma_cfg.sgwdma[3], 0, enable, 1);
    if (pDmaAddr == NULL)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[0], 0, enable, 1);
        HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[0], 0, enable, 1);
        HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[1], 0, enable, 1);
        HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[1], 0, enable, 1);
        pVirtBase = handle->isp_ai_rdma_cfg.sgrdma[2];
        val = enable;
        HAL_ISP_RegWM(handle, pVirtBase, 0, val, 1);
        return 0;
    }
    if (pDmaAddr->originRead != 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[0], 0, enable, 1);
    }
    if (pDmaAddr->originWrite != 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[0], 0, enable, 1);
    }
    if (pDmaAddr->fmapRead != 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[1], 0, enable, 1);
    }
    if (pDmaAddr->fmapWrite != 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[1], 0, enable, 1);
    }
    pVirtBase = handle->isp_ai_rdma_cfg.sgrdma[2];
    if (pDmaAddr->motRead != 0)
    {
        HAL_ISP_RegWM(handle, pVirtBase, 0, val, 1);
        return 0;
    }
    val = 0;
    HAL_ISP_RegWM(handle, pVirtBase, 0, val, 1);
    return 0;
}

int HAL_ISP_WdrReset(HAL_ISP_HANDLE hnd, ISP_UdmaResetAttr_t *pAttr)
{
    ISP_HalHandle_t *handle = hnd;
    u32 chn;

    pAttr->dmaType = E_ISP_DMA_TYPE_WDR;
    pAttr->resetFlag = 3;
    for (chn = 0; chn < 4; chn++)
    {
        _HAL_ISP_UdmarChnReset(handle, &handle->isp_wdr_rdma_cfg, chn, pAttr);
        _HAL_ISP_UdmawChnReset(handle, &handle->isp_wdr_wdma_cfg, chn, pAttr);
    }
    return 0;
}

u32 HAL_ISP_WdrGetBufferSize(ISP_WdrData_t *pWdrData)
{
    ISP_WdrBufferLayout_t *pLayout = &pWdrData->bufLayout;
    ISP_AiInOutDesc_t *pInOutDesc = &pWdrData->aiDesc.inOutDesc;
    u32 mode = pWdrData->targetMode;
    u32 ly2BlockNumX = (pWdrData->width + 15) >> 4;
    u32 ly2BlockNumY = (pWdrData->height + 15) >> 4;
    u32 ly3BlockNumX = (ly2BlockNumX + 1) >> 1;
    u32 ly3BlockNumY = (ly2BlockNumY + 1) >> 1;
    u32 bg1Size = 0xc00;
    u32 ly2TgnSize = ((ly2BlockNumX * 16 + 127) >> 7) * ly2BlockNumY * 16;
    u32 ly2RgnSize = ((ly2BlockNumX * 108 + 127) >> 7) * ly2BlockNumY * 16;
    u32 ly3Size = ((ly3BlockNumX * 120 + 127) >> 7) * ly3BlockNumY * 16;
    u32 oriSize = ly2BlockNumX * 16 * pWdrData->height;
    u32 fSize = 0;
    u32 motSize = 0;
    u32 sigmaSize = 0;
    u32 totalSize;
    u8 bg1Count = 0;
    u8 ly2Count = 0;
    u8 oriCount = 0;
    u8 fCount = 0;
    u8 motCount = 0;
    u8 sigmaCount = 0;

    switch (mode)
    {
        case E_ISP_WDR_MODE_DELAY:
            bg1Count = 1;
            ly2Count = 1;
            break;
        case E_ISP_WDR_MODE_DELAY_EIS:
            bg1Count = 2;
            ly2Count = 2;
            break;
        case E_ISP_WDR_MODE_NODELAY1:
            bg1Count = 1;
            ly2Count = 1;
            oriCount = 1;
            break;
        case E_ISP_WDR_MODE_NODELAY2:
            bg1Count = 2;
            ly2Count = 2;
            oriCount = 2;
            break;
        case E_ISP_WDR_MODE_AI:
            bg1Count = pWdrData->aiWdrType & E_ISP_AI_WDR_TYPE_BG1 ? 3 : 2;
            ly2Count = 2;
            oriCount = 2;
            if (pWdrData->aiWdrType & E_ISP_AI_WDR_TYPE_BG2)
            {
                fCount = 3;
                fSize = pInOutDesc->desc[2].alignBufSize;
                sigmaCount = 2;
                sigmaSize = (pInOutDesc->desc[1].alignBufSize + 63) & ~63;
            }
            break;
        default:
            break;
    }
    if (pWdrData->pRefDnrData != NULL && pWdrData->pRefDnrData->level != 0 && (mode == E_ISP_WDR_MODE_NODELAY1 || mode == E_ISP_WDR_MODE_NODELAY2 || mode == E_ISP_WDR_MODE_AI))
    {
        motCount = 3;
        motSize = pWdrData->pRefDnrData->histReqSize;
    }
    pLayout->bg1Count = bg1Count;
    pLayout->ly2TgnCount = ly2Count;
    pLayout->ly2RgnCount = ly2Count;
    pLayout->ly3Count = ly2Count;
    pLayout->oriCount = oriCount;
    pLayout->fCount = fCount;
    pLayout->motCount = motCount;
    pLayout->sigmaCount = sigmaCount;
    pLayout->bg1Size = bg1Size;
    pLayout->ly2TgnSize = ly2TgnSize;
    pLayout->ly2RgnSize = ly2RgnSize;
    pLayout->ly3Size = ly3Size;
    pLayout->oriSize = oriSize;
    pLayout->fSize = fSize;
    pLayout->motSize = motSize;
    pLayout->sigmaSize = sigmaSize;
    totalSize = bg1Size * bg1Count + (ly2TgnSize + ly2RgnSize + ly3Size) * ly2Count + oriSize * oriCount + fSize * fCount + motSize * motCount + sigmaSize * sigmaCount;
    return (totalSize + 15) & ~15;
}

u32 HAL_ISP_WdrGetChangingMode(u32 preMode, u32 targetMode)
{
    if (preMode == 1 && targetMode == 5)
    {
        targetMode = 4;
    }
    return targetMode;
}

int HAL_ISP_AiBnrGetModelType(ISP_AiBnrData_t *pData)
{
    ISP_AiModelType_e aiIspType = pData->aiDesc.chnDesc.aiIspType;

    switch (aiIspType)
    {
        case E_ISP_AI_MODEL_TYPE_ESVD:
        case E_ISP_AI_MODEL_TYPE_UNETX9:
        case E_ISP_AI_MODEL_TYPE_TINYUNET:
        case E_ISP_AI_MODEL_TYPE_2DNR:
        case E_ISP_AI_MODEL_TYPE_UNET2:
            return pData->type == E_ISP_AI_BNR_SOURCE_TYPE_LINEAR ? aiIspType : E_ISP_AI_MODEL_TYPE_NONE;
        case E_ISP_AI_MODEL_TYPE_ESVD_HDR_FUSION:
        case E_ISP_AI_MODEL_TYPE_UNETX9_HDR_FUSION:
            return pData->type == E_ISP_AI_BNR_SOURCE_TYPE_HDR_FUSION ? aiIspType : E_ISP_AI_MODEL_TYPE_NONE;
        case E_ISP_AI_MODEL_TYPE_GENERAL:
            return E_ISP_AI_MODEL_TYPE_GENERAL;
        default:
            return E_ISP_AI_MODEL_TYPE_NONE;
    }
}

int HAL_ISP_AiBnrGetGeneralInfo(ISP_AiBnrData_t *pData)
{
    int i;
    int j;
    int index;
    int ipuSelfIndex = E_ISP_AI_BNR_BUF_TYPE_IPU1;
    bool isOutTensor;
    ISP_AiInOutDesc_t *pAiDesc = &pData->aiDesc.inOutDesc;
    ISP_AiBnrRingDesc_t *pRingDesc = &pData->ringData.desc;
    MI_IPU_AiIspGeneralTensorInfo_t tensorInfo;

    for (i = 0; i < pAiDesc->inCount + pAiDesc->outCount; i++)
    {
        isOutTensor = i >= pAiDesc->inCount;
        index = isOutTensor ? i - pAiDesc->inCount : i;
        MI_IPU_GetInternalApis()->MI_IPU_IMPL_GetAiispGeneralTensorInfo(pData->ipuChn, &tensorInfo, isOutTensor, index);
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_TENSOR_INFO))
        {
            ISP_INF(7470, "tensor=%d, bindType=%d, feedType=%d, feedIndex=%d\n", i, tensorInfo.u32ExtBindType, tensorInfo.u32FeedbackType, tensorInfo.s32SelfFeedBackIdx);
        }
        switch (tensorInfo.u32ExtBindType)
        {
            case 1:
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = i;
                break;
            case 2:
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].inTensor = i;
                break;
            case 3:
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = i;
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].inTensor = tensorInfo.s32SelfFeedBackIdx;
                break;
            case 4:
            case 6:
                if (tensorInfo.u32ExtBindType == 6)
                {
                    pData->custParam = true;
                }
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = i;
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
                break;
            case 5:
                pData->buf[E_ISP_AI_BNR_BUF_TYPE_IIR].inTensor = i;
                break;
            default:
                if (isOutTensor && tensorInfo.s32SelfFeedBackIdx != -1)
                {
                    if (ipuSelfIndex > E_ISP_AI_BNR_BUF_TYPE_IPU2)
                    {
                        ISP_ERR(7508, "IPU self feedback tensor exceel max num!");
                    }
                    else
                    {
                        pData->buf[ipuSelfIndex].inTensor = tensorInfo.s32SelfFeedBackIdx;
                        pData->buf[ipuSelfIndex].outTensor = i;
                        ipuSelfIndex++;
                    }
                }
                break;
        }
    }
    if (!pData->ringMode)
    {
        return 0;
    }
    for (i = 0; i < 7; i++)
    {
        if (!pRingDesc->abValid[i])
        {
            continue;
        }
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_TENSOR_INFO))
        {
            ISP_INF(7529, "chn=%d, size=%d, block=%d, tensorIdx=%d\n", i, pRingDesc->u32RingBufSize[i], pRingDesc->u32HBlock[i], pRingDesc->au32TensorIndex[i]);
        }
        for (j = 0; j < E_ISP_AI_BNR_BUF_TYPE_MAX; j++)
        {
            if (pData->buf[j].inTensor == pRingDesc->au32TensorIndex[i])
            {
                pData->buf[j].inRingChn = i;
            }
            if (pData->buf[j].outTensor == pRingDesc->au32TensorIndex[i])
            {
                pData->buf[j].outRingChn = i;
            }
        }
    }
    return 0;
}

int HAL_ISP_AiBnrBufMapShow(ISP_AiBnrData_t *pData)
{
    int i;
    ISP_AiBnrBufInfo_t *buf;

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        buf = &pData->buf[i];
        if (buf->inTensor != -1 || buf->outTensor != -1 || buf->inRingChn != -1 || buf->outRingChn != -1)
        {
            ISP_INF(7557, "buf=%d, tensor=(%d, %d), chn=(%d, %d)\n", i, buf->inTensor, buf->outTensor, buf->inRingChn, buf->outRingChn);
        }
    }
    return 0;
}

int HAL_ISP_AiBnrBufMapping(ISP_AiBnrData_t *pData)
{
    int i;
    ISP_AiPreType_e aiPreType = pData->aiDesc.chnDesc.aiIspTrainingMethod;
    ISP_AiModelType_e aiIspType = HAL_ISP_AiBnrGetModelType(pData);

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        pData->buf[i].type = E_ISP_AI_BNR_BUF_TYPE_MULTI_FRAME;
        pData->buf[i].inTensor = -1;
        pData->buf[i].outTensor = -1;
        pData->buf[i].inRingChn = -1;
        pData->buf[i].outRingChn = -1;
    }
    if (aiIspType == E_ISP_AI_MODEL_TYPE_UNET2)
    {
        if (aiPreType == E_ISP_AI_PRE_TYPE_DENOISE)
        {
            aiIspType = E_ISP_AI_MODEL_TYPE_UNETX9;
        }
        else if (aiPreType == E_ISP_AI_PRE_TYPE_IIR_OUTPUT)
        {
            aiIspType = E_ISP_AI_MODEL_TYPE_TINYUNET;
        }
    }
    switch (aiIspType)
    {
        case E_ISP_AI_MODEL_TYPE_ESVD:
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inRingChn = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].inTensor = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].inRingChn = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].outTensor = 5;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].outRingChn = 5;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].inTensor = 2;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].inRingChn = 4;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].outTensor = 4;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].outRingChn = 6;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = 6;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outRingChn = 2;
            break;
        case E_ISP_AI_MODEL_TYPE_ESVD_HDR_FUSION:
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inRingChn = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].inTensor = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].inRingChn = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].inTensor = 2;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].inRingChn = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].outTensor = 6;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].outRingChn = 5;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].inTensor = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].inRingChn = 4;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].outTensor = 5;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].outRingChn = 6;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = 4;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = 7;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outRingChn = 2;
            break;
        case E_ISP_AI_MODEL_TYPE_UNETX9:
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inRingChn = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].inTensor = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].inRingChn = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = 2;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outRingChn = 2;
            break;
        case E_ISP_AI_MODEL_TYPE_UNETX9_HDR_FUSION:
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inRingChn = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].inTensor = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].inRingChn = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].inTensor = 2;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].inRingChn = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = 4;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outRingChn = 2;
            break;
        case E_ISP_AI_MODEL_TYPE_TINYUNET:
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inRingChn = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_IIR].inTensor = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_IIR].inRingChn = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = 2;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = 3;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outRingChn = 2;
            break;
        case E_ISP_AI_MODEL_TYPE_2DNR:
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inTensor = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].inRingChn = 0;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inTensor = 1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].inRingChn = -1;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outTensor = 2;
            pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].outRingChn = 2;
            break;
        case E_ISP_AI_MODEL_TYPE_UNET2:
            break;
        case E_ISP_AI_MODEL_TYPE_GENERAL:
            HAL_ISP_AiBnrGetGeneralInfo(pData);
            break;
        default:
            if (!pData->ringData.byPassIpu)
            {
                ISP_ERR(7753, "source %d model type %d don't support.\n", pData->type, aiIspType);
                return -1;
            }
            break;
    }
    HAL_ISP_AiBnrBufMapShow(pData);
    return 0;
}

char *HAL_ISP_AiBnrBufGetName(ISP_AiBnrBufType_e type)
{
    switch (type)
    {
        case E_ISP_AI_BNR_BUF_TYPE_INPUT:
            return "input";
        case E_ISP_AI_BNR_BUF_TYPE_HDRMAP:
            return "hdrstd";
        case E_ISP_AI_BNR_BUF_TYPE_DENOISED:
            return "denoise";
        case E_ISP_AI_BNR_BUF_TYPE_IIR:
            return "bayeriir";
        case E_ISP_AI_BNR_BUF_TYPE_PARAM:
            return "ctrlparam";
        case E_ISP_AI_BNR_BUF_TYPE_FOUT:
            return "fout";
        case E_ISP_AI_BNR_BUF_TYPE_FUSED:
            return "fuse";
        case E_ISP_AI_BNR_BUF_TYPE_ROTHDR:
            return "rothdr";
        default:
            return "invalid";
    }
}

u32 HAL_ISP_AiBnrBufGetSize(ISP_ChnData_t *pChnData, ISP_AiBnrData_t *pData)
{
    int i;
    u32 reqSize;
    int tensor;
    ISP_AiBnrBufInfo_t *pBuf;

    if (HAL_ISP_AiBnrBufMapping(pData) != 0)
    {
        return 0;
    }
    HAL_ISP_AiBnrRingBufConfigInfo(pData);
    reqSize = 0;
    for (i = 0; i < 8; i++)
    {
        pBuf = &pData->buf[i];
        tensor = pBuf->inTensor;
        if (tensor == -1)
        {
            tensor = pBuf->outTensor;
        }
        if (tensor == -1)
        {
            continue;
        }
        pBuf->frameSize = pData->aiDesc.inOutDesc.desc[tensor].alignBufSize;
        if (pData->aiDesc.inOutDesc.isSharedBuf != 0 && i == E_ISP_AI_BNR_BUF_TYPE_FUSED)
        {
            pBuf->size = pBuf->frameSize;
            reqSize += pBuf->size;
        }
        else
        {
            pBuf->size = pBuf->frameSize << 1;
            if (i != E_ISP_AI_BNR_BUF_TYPE_IIR)
            {
                reqSize += pBuf->size;
            }
        }
    }
    if (!pData->ringMode)
    {
        return reqSize;
    }
    return HAL_ISP_AiBnrRingBufGetSize(pChnData, pData);
}

int HAL_ISP_AiBnrBufConfigInfo(ISP_AiBnrData_t *pData, ISP_LocalBufInfo_t *pBufInfo)
{
    int i;
    int ringChn;
    u32 offset = 0;
    void *virtAddr = pBufInfo->virtAddr;
    ss_miu_addr_t miuAddr = pBufInfo->miuAddr;
    ISP_AiBnrRingBuf_t *pRingBuf = pData->ringData.ringBuf;
    ISP_AiBnrBufInfo_t *pBuf;

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        pBuf = &pData->buf[i];
        if (pBuf->size == 0)
        {
            continue;
        }
        ringChn = pBuf->inRingChn;
        if (ringChn == -1)
        {
            ringChn = pBuf->outRingChn;
        }
        if (ringChn != -1 && pBuf->size < pData->ringData.desc.u32RingBufSize[ringChn])
        {
            ISP_ERR(7866, "buf%d size small than model's: (0x%x < 0x%x)\n", i, pBuf->size, pData->ringData.desc.u32RingBufSize[ringChn]);
            return -1;
        }
        if (pBuf->share)
        {
            pBuf->virtAddr = pRingBuf[i].bufInfo.virtAddr;
            pBuf->miuAddr = pRingBuf[i].bufInfo.miuAddr;
        }
        else
        {
            pBuf->virtAddr = virtAddr + offset;
            pBuf->miuAddr = miuAddr + offset;
        }
        pBuf->offsetHeight = 0;
        pBuf->offsetAddr = 0;
        pBuf->lastOffsetAddr = 0;
        pBuf->name = HAL_ISP_AiBnrBufGetName(i);
        if (pBuf->lineSize)
        {
            pBuf->bufHeight = pBuf->size / (pBuf->lineSize * 16);
        }
        if (!pBuf->share && i != E_ISP_AI_BNR_BUF_TYPE_IIR)
        {
            offset += pBuf->size;
        }
        ISP_INF(7898, "buf=0x%d, type=%d, miu=0x%llx, size=0x%x, frameSize=0x%x, line=0x%x, height=0x%x, share=%d\n", i, pBuf->type, pBuf->miuAddr, pBuf->size, pBuf->frameSize, pBuf->lineSize, pBuf->bufHeight, pBuf->share);
        if (pBuf->type == E_ISP_AI_BNR_BUF_TYPE_REAL_RING && pBuf->size >= 0x1000000)
        {
            ISP_ERR(7903, "ring buf %d size 0x%x exceed max size 0x%x\n", i, pBuf->size, 0x1000000);
            return -1;
        }
    }
    if (offset > pBufInfo->size)
    {
        ISP_ERR(7911, "offset %#x exceed buf size %#x\n", offset, pBufInfo->size);
        return -1;
    }
    return 0;
}

int HAL_ISP_AiBnrBufShowName(u32 bitMask)
{
    int i;

    CamOsPrintf("==========================\n");
    CamOsPrintf("%12s%6s%8s\n", "name", "type", "mask");
    CamOsPrintf("==========================\n");
    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        if (bitMask & (1 << i))
        {
            CamOsPrintf("%12s  %4d  %#6x\n", HAL_ISP_AiBnrBufGetName(i), i, 1 << i);
        }
    }
    CamOsPrintf("==========================\n");
    return 0;
}

int HAL_ISP_AiBnrBufProfile(ISP_ChnData_t *pChnData, ISP_AiTensorAddr_t *pTensorAddr)
{
    int i;
    bool inject;
    u64 addr;
    ISP_InjectBufInfo_t *pInject;
    ISP_Device_t *pDev;
    ISP_AiBnrData_t *pData = &pChnData->aibnrData;

    for (i = 0; i < 8; i++)
    {
        pInject = pChnData->pInjectInfo[4 + i];
        inject = pInject && pInject->num;
        if (pData->buf[i].inTensor != -1)
        {
            if (inject)
            {
                addr = pInject->buf.miuAddr;
            }
            else
            {
                addr = pData->buf[i].miuAddr + pData->buf[i].lastOffsetAddr;
            }
            pTensorAddr->au64PhyAddr[pData->buf[i].inTensor] = addr;
        }
        if (pData->buf[i].outTensor != -1)
        {
            if (inject)
            {
                addr = pInject->buf.miuAddr;
            }
            else
            {
                addr = pData->buf[i].miuAddr + pData->buf[i].offsetAddr;
            }
            pTensorAddr->au64PhyAddr[pData->buf[i].outTensor] = addr;
        }
    }
    if (HAL_ISP_AiBnrGetModelType(pData) == 4)
    {
        pInject = pChnData->pInjectInfo[7];
        if (pInject && pInject->num)
        {
            addr = pInject->buf.miuAddr;
        }
        else
        {
            addr = pChnData->dnrData.refRingRecord[pChnData->splitInfo.curWorkSliceId].lastAddr << 4;
        }
        if (pData->buf[3].size && pData->buf[3].inTensor != -1)
        {
            pTensorAddr->au64PhyAddr[pData->buf[3].inTensor] = addr;
        }
    }
    if ((pData->frameRecord == 1 || pData->frameRecord == 2) && pData->buf[5].size && pData->buf[5].virtAddr)
    {
        pDev = gp_ispModule->ispHwDev[0];
        CamOsMemset(pData->buf[5].virtAddr, 0, pData->buf[5].size);
        pDev->memAlloc.flush_cache(pData->buf[5].virtAddr, pData->buf[5].size);
    }
    pTensorAddr->u32InputTensorCount = pData->aiDesc.inOutDesc.inCount;
    pTensorAddr->u32OutputTensorCount = pData->aiDesc.inOutDesc.outCount;
    return 0;
}

int HAL_ISP_AiBnrBufStatusUpdateOne(ISP_AiBnrData_t *pData, ISP_AiBnrBufType_e type)
{
    ISP_AiBnrBufInfo_t *buf = &pData->buf[type];

    if (buf->size == 0)
    {
        return 0;
    }
    buf->lastOffsetAddr = buf->offsetAddr;
    buf->offsetAddr = (buf->offsetAddr + buf->frameSize) % buf->size;
    if (buf->lineSize != 0)
    {
        buf->offsetHeight = buf->offsetAddr / (buf->lineSize << 4);
    }
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_UPDATE_INFO))
    {
        ISP_INF(8014, "[chn=%d][frm=%d]type=%d, last=0x%x, off=0x%x, frame=0x%x, height=%d\n", pData->ipuChn, pData->ringData.fe.frameIndex, type, buf->lastOffsetAddr, buf->offsetAddr, buf->frameSize, buf->offsetHeight);
    }
    return 0;
}

int HAL_ISP_AiBnrBufStatusUpdate(ISP_AiBnrData_t *pData)
{
    int i;

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        HAL_ISP_AiBnrBufStatusUpdateOne(pData, i);
    }
    return 0;
}

bool HAL_ISP_AiBnrIsRefAllocated(ISP_AiBnrData_t *pData)
{
    return HAL_ISP_AiBnrGetModelType(pData) == E_ISP_AI_MODEL_TYPE_TINYUNET && pData->buf[E_ISP_AI_BNR_BUF_TYPE_IIR].size != 0;
}

int HAL_ISP_AiBnrDmaConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData)
{
    u32 offsetAddr;
    u32 width_pixels;
    u16 height;
    u32 lastOffsetAddr;
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_sgwdma *sgwdma;
    volatile hal_reg_isp_sgrdma *sgrdma;
    ISP_UdmaBasicAttr_t basicAttr;

    memset(&basicAttr, 0, sizeof(basicAttr));
    if (pData->buf[0].size != 0)
    {
        offsetAddr = pData->buf[0].offsetAddr;
        basicAttr.reg_width_pixels = pData->width;
        basicAttr.reg_width = (pData->width + 15) * 0x1000 >> 16;
        basicAttr.reg_height = pData->height;
        basicAttr.reg_addr = (pData->buf[0].miuAddr + offsetAddr) >> 4;
        basicAttr.reg_pitch = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_ai_wdma_cfg, 0, &basicAttr);
        sgwdma = handle->isp_ai_wdma_cfg.sgwdma[0];
        if (pData->frameRecord < 2)
        {
            HAL_ISP_RegWM(handle, sgwdma, 0x28, 0, 0x30);
            HAL_ISP_RegWM(handle, sgwdma, 0x28, 0, 0x200);
            height = 0;
        }
        else
        {
            HAL_ISP_RegWM(handle, sgwdma, 0x28, 1, 0x30);
            HAL_ISP_RegWM(handle, sgwdma, 0x28, 1, 0x200);
            height = (s16)pData->height - 1;
        }
        HAL_ISP_RegWM(handle, sgwdma, 0x26, height, 0xffff);
    }
    if (pData->buf[1].size != 0)
    {
        offsetAddr = pData->buf[1].offsetAddr;
        width_pixels = (pData->width + 3) >> 2;
        basicAttr.reg_width_pixels = width_pixels;
        basicAttr.reg_width = (width_pixels + 15) * 0x1000 >> 16;
        basicAttr.reg_height = (pData->height + 3) >> 2;
        basicAttr.reg_addr = (pData->buf[1].miuAddr + offsetAddr) >> 4;
        basicAttr.reg_pitch = basicAttr.reg_width;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_ai_wdma_cfg, 2, &basicAttr);
    }
    if (pData->buf[0].size != 0)
    {
        offsetAddr = pData->buf[0].offsetAddr;
        basicAttr.reg_width_pixels = pData->width;
        basicAttr.reg_width = (pData->width + 15) * 0x1000 >> 16;
        basicAttr.reg_height = pData->height;
        basicAttr.reg_addr = (pData->buf[0].miuAddr + offsetAddr) >> 4;
        basicAttr.reg_pitch = basicAttr.reg_width;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 0, &basicAttr);
        sgrdma = handle->isp_ai_rdma_cfg.sgrdma[0];
        if (pData->frameRecord < 2)
        {
            HAL_ISP_RegWM(handle, sgrdma, 0x28, 0, 0x30);
            HAL_ISP_RegWM(handle, sgrdma, 0x28, 0, 0x200);
            height = 0;
        }
        else
        {
            HAL_ISP_RegWM(handle, sgrdma, 0x28, 1, 0x30);
            HAL_ISP_RegWM(handle, sgrdma, 0x28, 1, 0x200);
            height = (s16)pData->height - 1;
        }
        HAL_ISP_RegWM(handle, sgrdma, 0x26, height, 0xffff);
    }
    if (pData->buf[2].size == 0)
    {
        return 0;
    }
    width_pixels = pData->width / (u32)pData->scalerRatio;
    lastOffsetAddr = pData->buf[2].lastOffsetAddr;
    basicAttr.reg_height = pData->height;
    basicAttr.reg_width_pixels = width_pixels;
    basicAttr.reg_width = (width_pixels + 15) * 0x1000 >> 16;
    basicAttr.reg_addr = (pData->buf[2].miuAddr + lastOffsetAddr) >> 4;
    basicAttr.reg_pitch = basicAttr.reg_width;
    _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 1, &basicAttr);
    return 0;
}

int HAL_ISP_AiBnrEngineInit(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData)
{
    ISP_HalHandle_t *handle = hnd;
    u16 scalerRatio = 0;
    u16 bcsWidth;
    u16 bcsHeight;
    u16 anfGainX = 0;
    u16 anfRatioX = 0;
    u16 anfRatioY = 0;

    switch (pData->bufMethod)
    {
        case E_ISP_AI_BNR_BUF_METHOD_1:
        case E_ISP_AI_BNR_BUF_METHOD_2:
            scalerRatio = 2;
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0, 1, 0x100);
            break;
        case E_ISP_AI_BNR_BUF_METHOD_3:
            scalerRatio = 1;
            HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0, 0, 0x100);
            break;
        default:
            ISP_ERR(__LINE__, "invalid aibnr buffer method:%d\n", pData->bufMethod);
            return -1;
    }
    pData->scalerRatio = scalerRatio;
    bcsWidth = pData->width / scalerRatio;
    bcsHeight = pData->height;
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0x72, ((bcsWidth + 7) >> 3) - 1, 0x1ff);
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0x74, ((bcsHeight + 7) >> 3) - 1, 0x1ff);
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0xc8, scalerRatio, 7);
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0xc2, scalerRatio, 7);
    if (scalerRatio == 1)
    {
        anfGainX = 1;
        anfRatioX = 3;
        anfRatioY = 3;
    }
    else if (scalerRatio == 2)
    {
        anfGainX = 1;
        anfRatioX = 4;
        anfRatioY = 3;
    }
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0x70, anfGainX, 0x300);
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0x70, anfRatioX, 7);
    HAL_ISP_RegWM(handle, handle->isp_aibnr1_cfg, 0x70, anfRatioY, 0x70);
    HAL_ISP_RegWM(handle, handle->isp_aibnr0_cfg, 0, pData->type != E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG, 2);
    HAL_ISP_RegWM(handle, handle->isp_aibnr0_cfg, 0, pData->type == E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG, 8);
    if (pData->type != E_ISP_AI_BNR_SOURCE_TYPE_LINEAR)
    {
        HAL_ISP_RegWM(handle, handle->isp_hdr_cfg, 0, 1, 0x8000);
    }
    return 0;
}

int HAL_ISP_AiBnrMarkFrame(HAL_ISP_HANDLE hnd, ISP_MarkFrame_e mark)
{
    u16 offset;

    if (mark == E_ISP_MARK_FRAME_FIRST)
    {
        offset = 2;
        HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, offset, 1, 1);
        return 0;
    }
    if (mark != E_ISP_MARK_FRAME_SECOND)
    {
        return 0;
    }
    offset = 4;
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, offset, 1, 1);
    return 0;
}

int HAL_ISP_AiBnrSetDmaEnable(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_AiBnrBufInfo_t *buf;
    bool enTmp;

    buf = &pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT];
    enTmp = buf->size != 0 ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[0], 0, enTmp, 1);
    buf = &pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP];
    enTmp = buf->size != 0 ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[2], 0, enTmp, 1);
    buf = &pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT];
    enTmp = buf->size != 0 && buf->offsetAddr != buf->lastOffsetAddr ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[0], 0, enTmp, 1);
    buf = &pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED];
    enTmp = buf->size != 0 && buf->offsetAddr != buf->lastOffsetAddr ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[1], 0, enTmp, 1);
    return 0;
}

int HAL_ISP_AiBnrSetEngineEnable(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, 0, enable, 1);
    return 0;
}

int HAL_ISP_AiBnrSetBypassIpu(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, 0, enable, 0x10);
    return 0;
}

ISP_BayerId_e HAL_ISP_AiBnrGetCorrectBayerFormat(ISP_RotType_e rotType)
{
    ISP_BayerId_e targetBayerId;

    switch (rotType)
    {
        case E_ISP_ROT_TYPE_OFF:
        case E_ISP_ROT_TYPE_90_MIRROR:
            targetBayerId = E_ISP_PIXEL_BAYERID_RG;
            break;
        case E_ISP_ROT_TYPE_90:
        case E_ISP_ROT_TYPE_FLIP:
            targetBayerId = E_ISP_PIXEL_BAYERID_GB;
            break;
        case E_ISP_ROT_TYPE_180:
        case E_ISP_ROT_TYPE_270_MIRROR:
            targetBayerId = E_ISP_PIXEL_BAYERID_BG;
            break;
        case E_ISP_ROT_TYPE_270:
        case E_ISP_ROT_TYPE_MIRROR:
            targetBayerId = E_ISP_PIXEL_BAYERID_GR;
            break;
        default:
            ISP_ERR(8342, "not support type:%d\n", rotType);
            targetBayerId = E_ISP_PIXEL_BAYERID_MAX;
            break;
    }
    return targetBayerId;
}

u8 HAL_ISP_AiBnrGetCorretHwBayerMapping(ISP_BayerId_e bayerId)
{
    u8 bayerVal;

    switch (bayerId)
    {
        case E_ISP_PIXEL_BAYERID_GR:
            bayerVal = 1;
            break;
        case E_ISP_PIXEL_BAYERID_BG:
            bayerVal = 3;
            break;
        case E_ISP_PIXEL_BAYERID_GB:
            bayerVal = 2;
            break;
        default:
            bayerVal = 0;
            break;
    }
    return bayerVal;
}

int HAL_ISP_AiBnrConfigBayerFormat(HAL_ISP_HANDLE hnd, u8 bayerVal)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp0_cfg, 0x28, bayerVal, 0x300);
    return 0;
}

int HAL_ISP_AiBnrSetPregain(HAL_ISP_HANDLE hnd, s32 pregain)
{
    ISP_HalHandle_t *handle = hnd;
    u16 val;

    if (pregain == 0)
    {
        return 0;
    }
    val = pregain;
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xd8, val, 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xda, val, 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xdc, val, 0x3fff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xde, val, 0x3fff);
    return 0;
}

int HAL_ISP_AiBnrSetPostgain(HAL_ISP_HANDLE hnd, s32 postgain)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_dobc1_cfg, 0, postgain > 0, 4);
    HAL_ISP_RegWM(handle, handle->isp_dobc1_cfg, 0xa8, postgain, 0xffff);
    return 0;
}

int HAL_ISP_AiBnrSetOb1(HAL_ISP_HANDLE hnd, s32 ob)
{
    ISP_HalHandle_t *handle = hnd;
    s32 obLow;
    s32 obHigh;

    if (ob == 0)
    {
        return 0;
    }
    obLow = ob << 8;
    obHigh = ob >> 8;
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xe0, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xe2, obHigh, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xe4, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xe6, obHigh, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xe8, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xea, obHigh, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xec, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xee, obHigh, 0xf);
    return 0;
}

int HAL_ISP_AiBnrSetOb2(HAL_ISP_HANDLE hnd, s32 ob)
{
    ISP_HalHandle_t *handle = hnd;
    s32 obLow;
    s32 obHigh;

    if (ob == 0)
    {
        return 0;
    }
    obLow = ob << 8;
    obHigh = ob >> 8;
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xf0, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xf2, obHigh, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xf4, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xf6, obHigh, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xf8, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xfa, obHigh, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xfc, obLow, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_dobc0_cfg, 0xfe, obHigh, 0xf);
    return 0;
}

int HAL_ISP_AiBnrSetOb3(HAL_ISP_HANDLE hnd, s32 ob)
{
    return 0;
}

int HAL_ISP_FusionRotDmaConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_RotParam_t *pParam = &pRotData->param;
    u64 addr = ((u64)pRotData->baseAddr + 255) & ~255ULL;

    switch (pRotData->type)
    {
        case E_ISP_ROT_TYPE_90:
        case E_ISP_ROT_TYPE_270:
        case E_ISP_ROT_TYPE_90_MIRROR:
        case E_ISP_ROT_TYPE_270_MIRROR:
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x88, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x8a, addr >> 20, 0xffff);
            addr += pParam->addr00Size;
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x8c, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x8e, addr >> 20, 0xffff);
            addr += pParam->addr01Size;
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x90, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x92, addr >> 20, 0xffff);
            addr += pParam->addr10Size;
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x94, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x96, addr >> 20, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xc6, pRotData->height < 520 ? 16 : pRotData->height / 20 - 10, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, pParam->sliceNumM1, 0x10);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xb8, pParam->miuRdCnt, 0x3ff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x84, pParam->width0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x98, pParam->pitch00, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xa0, pParam->pitch01, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9a, pParam->extra0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xa2, pParam->extra0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x86, pParam->width1, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xa8, pParam->pitch10, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xb0, pParam->pitch11, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xaa, pParam->extra1, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xb2, pParam->extra1, 0xffff);
            if (pParam->isPingPong)
            {
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, 0, 1);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, 1, 2);
                if (pRotData->frameFlag)
                {
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9c, 0, 0xffff);
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9e, pParam->width0, 0xffff);
                }
                else
                {
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9c, pParam->width0, 0xffff);
                    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9e, 0, 0xffff);
                }
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9a, pParam->pitch00 - pParam->width0, 0xffff);
            }
            else
            {
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, pRotData->frameFlag, 1);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, pRotData->frameFlag, 2);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9e, pParam->ofs_w_00, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xa6, pParam->ofs_w_01, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xae, pParam->ofs_w_10, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xb6, pParam->ofs_w_11, 0xffff);
                pParam->ofs_w_00 = pParam->ofs_w_00 + pParam->width0 < pParam->pitch00 ? pParam->ofs_w_00 + pParam->width0 : pParam->ofs_w_00 + pParam->width0 - pParam->pitch00;
                pParam->ofs_w_01 = pParam->ofs_w_01 + pParam->width0 < pParam->pitch01 ? pParam->ofs_w_01 + pParam->width0 : pParam->ofs_w_01 + pParam->width0 - pParam->pitch01;
                pParam->ofs_w_10 = pParam->ofs_w_10 + pParam->width1 < pParam->pitch10 ? pParam->ofs_w_10 + pParam->width1 : pParam->ofs_w_10 + pParam->width1 - pParam->pitch10;
                pParam->ofs_w_11 = pParam->ofs_w_11 + pParam->width1 < pParam->pitch11 ? pParam->ofs_w_11 + pParam->width1 : pParam->ofs_w_11 + pParam->width1 - pParam->pitch11;
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9c, pParam->ofs_w_00, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xa4, pParam->ofs_w_01, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xac, pParam->ofs_w_10, 0xffff);
                HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xb4, pParam->ofs_w_11, 0xffff);
            }
            break;
        case E_ISP_ROT_TYPE_180:
        case E_ISP_ROT_TYPE_FLIP:
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x88, addr >> 4, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x8a, addr >> 20, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xc6, pRotData->width < 520 ? 16 : pRotData->width / 20 - 10, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, 0, 0x10);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xb8, pParam->miuRdCnt, 0x3ff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x84, pParam->width0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x98, pParam->pitch00, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9a, pParam->extra0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9c, 0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x9e, 0, 0xffff);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, pRotData->frameFlag, 1);
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, pRotData->frameFlag, 2);
            break;
        default:
            HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xc6, pRotData->width < 520 ? 16 : pRotData->width / 20 - 10, 0xffff);
            break;
    }
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x82, pParam->isPingPong ? 2 : 0, 0x60);
    return 0;
}

int HAL_ISP_FusionRotAdvanceConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xc2, 32, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xc4, 16, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xe2, 32, 0x7f);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xe4, 16, 0xffff);
    return 0;
}

int HAL_ISP_FusionRotSetDirection(HAL_ISP_HANDLE hnd, ISP_RotType_e type)
{
    ISP_HalHandle_t *handle = hnd;
    u16 rot = 0;

    switch (type)
    {
        case E_ISP_ROT_TYPE_OFF:
            rot = 0;
            break;
        case E_ISP_ROT_TYPE_90:
            rot = 0;
            break;
        case E_ISP_ROT_TYPE_180:
            rot = 2;
            break;
        case E_ISP_ROT_TYPE_270:
            rot = 1;
            break;
        default:
            ISP_ERR(8660, "not support type:%d\n", type);
            return -1;
    }
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0, rot, 0x300);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0x80, type != E_ISP_ROT_TYPE_OFF, 1);
    return 0;
}

int HAL_ISP_FusionRotReset(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xd0, 1, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xf0, 1, 0x100);
    HAL_ISP_RegPoll(handle, handle->isp_rot_cfg, 0xce, 0, 0xff00, 40);
    HAL_ISP_RegPoll(handle, handle->isp_rot_cfg, 0xee, 0, 0xff00, 40);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xd0, 0, 0x100);
    HAL_ISP_RegWM(handle, handle->isp_rot_cfg, 0xf0, 0, 0x100);
    return 0;
}

bool HAL_ISP_GetSharedStaPosition(const ISP_ChnData_t *pChnData, ISP_SharedStaModule_e sharedModule)
{
    if (sharedModule == E_ISP_SHARED_STA_MODULE_AF)
    {
        return !HAL_ISP_IsRealTimeMode(pChnData->inputMode);
    }
    if (sharedModule < E_ISP_SHARED_STA_MODULE_FPN0)
    {
        if (sharedModule == E_ISP_SHARED_STA_MODULE_AE)
        {
            return !HAL_ISP_IsRealTimeMode(pChnData->inputMode);
        }
    }
    else if (sharedModule == E_ISP_SHARED_STA_MODULE_FPN0 || sharedModule == E_ISP_SHARED_STA_MODULE_FPN1)
    {
        if (pChnData->aibnrData.type != E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG)
        {
            return pChnData->aihdrData.enable;
        }
        return true;
    }
    return false;
}

int HAL_ISP_AiBnrReset(HAL_ISP_HANDLE hnd, ISP_UdmaResetAttr_t *pAttr)
{
    u32 i;
    ISP_HalHandle_t *handle = hnd;

    pAttr->dmaType = E_ISP_DMA_TYPE_AI;
    pAttr->resetFlag = 3;
    for (i = 0; i < 4; i++)
    {
        _HAL_ISP_UdmarChnReset(handle, &handle->isp_wdr_rdma_cfg, i, pAttr);
    }
    for (i = 0; i < 4; i++)
    {
        _HAL_ISP_UdmawChnReset(handle, &handle->isp_wdr_wdma_cfg, i, pAttr);
    }
    return 0;
}

u32 HAL_ISP_AiBnrRingBufGetSize(ISP_ChnData_t *pChnData, ISP_AiBnrData_t *pData)
{
    int i;
    int ringChn;
    u32 reqSize = 0;
    ISP_AiBnrBufInfo_t *buf;
    ISP_InjectBufInfo_t *pInjectInfo;
    ISP_DumpBufInfo_t *pDumpInfo;
    ISP_AiBnrRingUserData_t *pUserData = &pData->ringData.userData;

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        buf = &pData->buf[i];
        pDumpInfo = pChnData->pDumpInfo[E_ISP_DUMP_BUF_TYPE_AIBNR_INPUT + i];
        pInjectInfo = pChnData->pInjectInfo[E_ISP_DUMP_BUF_TYPE_AIBNR_INPUT + i];
        if (i == E_ISP_AI_BNR_BUF_TYPE_INPUT || i == E_ISP_AI_BNR_BUF_TYPE_DENOISED)
        {
            buf->frameSize = buf->lineSize * 16 * pData->height;
        }
        if (i == E_ISP_AI_BNR_BUF_TYPE_HDRMAP)
        {
            buf->frameSize = buf->lineSize * 16 * ((pData->height + 3) >> 2);
        }
        ringChn = buf->inRingChn != -1 ? buf->inRingChn : buf->outRingChn;
        if (ringChn != -1)
        {
            buf->size = pData->ringData.desc.u32RingBufSize[ringChn] << 4;
        }
        else if (i == E_ISP_AI_BNR_BUF_TYPE_PARAM)
        {
            buf->size = buf->frameSize;
        }
        else if (!pData->ringData.byPassIpu)
        {
            buf->size = 0;
            continue;
        }
        if ((pDumpInfo != NULL && pDumpInfo->totalNum > 0) || (pInjectInfo != NULL && pInjectInfo->num > 0))
        {
            buf->size = IQ_MAX(buf->size, buf->frameSize);
        }
        if (i <= E_ISP_AI_BNR_BUF_TYPE_DENOISED)
        {
            if (pUserData->maxBufSize[i] == 0)
            {
                buf->size += pUserData->extraLine[i] * buf->lineSize * 16;
            }
            else
            {
                if (pUserData->maxBufSize[i] < buf->size)
                {
                    ISP_ERR(8813, "max buf size(0x%x) small than model's size(0x%x), please check!\n", pUserData->maxBufSize[i], buf->size);
                }
                buf->size = pUserData->maxBufSize[i];
            }
        }
        if (!buf->share && i != E_ISP_AI_BNR_BUF_TYPE_IIR)
        {
            reqSize += buf->size;
        }
    }
    return reqSize;
}

int HAL_ISP_AiBnrRingBufConfigInfo(ISP_AiBnrData_t *pData)
{
    int i;
    ISP_AiBnrBufInfo_t *buf = pData->buf;
    int lineSize = (pData->width + 15) >> 4;
    int maxLineSize = IQ_MAX(pData->ringData.userData.maxLineSize[0], lineSize);

    if (!pData->ringMode)
    {
        return 0;
    }
    buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].type = E_ISP_AI_BNR_BUF_TYPE_REAL_RING;
    buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].type = E_ISP_AI_BNR_BUF_TYPE_REAL_RING;
    buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].type = E_ISP_AI_BNR_BUF_TYPE_REAL_RING;
    buf[E_ISP_AI_BNR_BUF_TYPE_IIR].type = E_ISP_AI_BNR_BUF_TYPE_FACK_RING;
    buf[E_ISP_AI_BNR_BUF_TYPE_PARAM].type = E_ISP_AI_BNR_BUF_TYPE_NONE;
    buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].type = E_ISP_AI_BNR_BUF_TYPE_SELF_RING;
    buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].type = E_ISP_AI_BNR_BUF_TYPE_SELF_RING;
    if (buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].inRingChn != -1)
    {
        buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].share = false;
    }
    buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].lineSize = maxLineSize;
    buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].lineSize = (maxLineSize + 3) / 4;
    buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].lineSize = maxLineSize;
    buf[E_ISP_AI_BNR_BUF_TYPE_IIR].lineSize = lineSize;
    buf[E_ISP_AI_BNR_BUF_TYPE_FOUT].lineSize = (lineSize + 7) >> 3;
    buf[E_ISP_AI_BNR_BUF_TYPE_FUSED].lineSize = lineSize;
    buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].backblockThreshold = pData->ringData.byPassIpu ? 2 : 66;
    buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].backblockThreshold = pData->ringData.byPassIpu ? 2 : 18;
    buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].backblockThreshold = pData->ringData.desc.u32HBlock[2] + 2;
    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        buf[i].backblockThreshold *= buf[i].lineSize;
    }
    return 0;
}

int HAL_ISP_AiBnrRingBufProfile(ISP_ChnData_t *pChnData, ISP_AiBnrData_t *pData, ISP_AiTensorAddr_t *pTensorAddr)
{
    int i;
    ISP_InjectBufInfo_t *pInject;
    u64 addr;

    pTensorAddr->u32InputTensorCount = pData->aiDesc.inOutDesc.inCount;
    pTensorAddr->u32OutputTensorCount = pData->aiDesc.inOutDesc.outCount;
    for (i = 0; i < 8; i++)
    {
        pInject = pChnData->pInjectInfo[4 + i];
        if (pInject && pInject->num)
        {
            addr = pInject->buf.miuAddr;
        }
        else
        {
            addr = pData->buf[i].miuAddr;
        }
        if (pData->buf[i].inTensor != -1)
        {
            pTensorAddr->au64PhyAddr[pData->buf[i].inTensor] = addr;
        }
        if (pData->buf[i].outTensor != -1)
        {
            pTensorAddr->au64PhyAddr[pData->buf[i].outTensor] = addr;
        }
    }
    return 0;
}

int HAL_ISP_AiBnrRingFillParam(ISP_ChnData_t *pChnData, MI_IPU_AiIspRingParam_t *pRingParam, u32 frameIdx)
{
    int i;
    int j;
    int ipuRingChn[2];
    ISP_AiBnrData_t *pData = &pChnData->aibnrData;
    ISP_AiBnrRingData_t *pRingData = &pData->ringData;
    ISP_AiBnrBufInfo_t *pRingBuf;
    ISP_InjectBufInfo_t *pInjectInfo;
    MI_IPU_AiIspRingChnParam_t *pChnParam;
    u32 dnrOffset;

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        pRingBuf = &pData->buf[i];
        if (pRingBuf->size == 0)
        {
            continue;
        }
        ipuRingChn[0] = pRingBuf->inRingChn;
        ipuRingChn[1] = pRingBuf->outRingChn;
        for (j = 0; j < 2; j++)
        {
            if (ipuRingChn[j] == -1 || !pRingData->desc.abValid[ipuRingChn[j]])
            {
                continue;
            }
            pChnParam = &pRingParam->astRingChnParam[ipuRingChn[j]];
            pRingParam->abValid[ipuRingChn[j]] = 1;
            pChnParam->u32FrameIndex = frameIdx;
            pChnParam->u32MaxLineSize = pRingBuf->lineSize;
            switch (pRingBuf->type)
            {
                case E_ISP_AI_BNR_BUF_TYPE_REAL_RING:
                    pChnParam->u32RingBufferSize = (pRingBuf->size + 15) >> 4;
                    pChnParam->u32RingBufferStartIdx = (pRingBuf->offsetAddr + 15) >> 4;
                    pChnParam->u32LineSize = (pData->width + 15) >> 4;
                    pChnParam->u32LineNumber = pData->height;
                    if (i == E_ISP_AI_BNR_BUF_TYPE_HDRMAP)
                    {
                        pChnParam->u32LineSize = (((pData->width + 3) >> 2) + 15) >> 4;
                        pChnParam->u32LineNumber = (pData->height + 3) >> 2;
                    }
                    if (i == E_ISP_AI_BNR_BUF_TYPE_DENOISED && j == 0)
                    {
                        pChnParam->u32RingBufferStartIdx = (pRingBuf->lastOffsetAddr + 15) >> 4;
                    }
                    break;
                case E_ISP_AI_BNR_BUF_TYPE_SELF_RING:
                    pChnParam->u32RingBufferSize = (pRingBuf->size + 15) >> 4;
                    pChnParam->u32RingBufferStartIdx = ((j == 0 ? pRingBuf->lastOffsetAddr : pRingBuf->offsetAddr) + 15) >> 4;
                    break;
                case E_ISP_AI_BNR_BUF_TYPE_FACK_RING:
                    dnrOffset = pChnData->dnrData.refRingRecord[pChnData->splitInfo.curWorkSliceId].lastOffset;
                    pChnParam->u32RingBufferSize = pRingBuf->bufHeight * ((pData->width + 15) >> 4);
                    pChnParam->u32RingBufferStartIdx = dnrOffset * ((pData->width + 15) >> 4);
                    break;
                default:
                    break;
            }
            pChnParam->u32RingBufferStartIdxWithDiff = pChnParam->u32RingBufferStartIdx;
            pInjectInfo = pChnData->pInjectInfo[E_ISP_DUMP_BUF_TYPE_AIBNR_INPUT + i];
            if (pInjectInfo != NULL && pInjectInfo->num != 0)
            {
                pChnParam->u32RingBufferStartIdx = 0;
            }
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_IPU_PARAM))
            {
                ISP_INF(9011, "[chn=%d][frm=%d]config %d: ipu=%d, size=0x%x, start=0x%x, line=%d, maxLine=%d, frame=%d\n", pChnData->chn, pRingData->fe.frameIndex, i, ipuRingChn[j], pChnParam->u32RingBufferSize, pChnParam->u32RingBufferStartIdx, pChnParam->u32LineSize, pChnParam->u32MaxLineSize, pChnParam->u32LineNumber);
            }
        }
    }
    return 0;
}

bool HAL_ISP_AiBnrRingCheckDnrLevel(ISP_AiBnrData_t *pData, u32 dnrLevel)
{
    int bayer;
    ISP_DnrBitDepth_e tnr = E_ISP_DNR_BIT_DEPTH_0;

    if (pData->aiDesc.chnDesc.aiIspTrainingMethod == E_ISP_AI_PRE_TYPE_IIR_OUTPUT)
    {
        bayer = HAL_ISP_BayeriirDepth(dnrLevel);
        return bayer != 0 && bayer < E_ISP_DNR_BIT_DEPTH_DSC_6PP;
    }
    _HAL_ISP_DnrGetBitDepth(dnrLevel, NULL, &tnr);
    return tnr != E_ISP_DNR_BIT_DEPTH_0;
}

int HAL_ISP_AiBnrRingGetGlobalAddr(ISP_AiBnrData_t *pData)
{
    int i;
    u32 lineBytes;
    ISP_AiBnrBufInfo_t *buf;

    for (i = 0; i < E_ISP_AI_BNR_BUF_TYPE_MAX; i++)
    {
        buf = &pData->buf[i];
        if (buf->size == 0 || !buf->share || i > E_ISP_AI_BNR_BUF_TYPE_DENOISED)
        {
            continue;
        }
        lineBytes = buf->lineSize * 16;
        buf->offsetAddr = (pData->ringData.ringBuf[i].lastOffset % buf->size + lineBytes - 1) / lineBytes * lineBytes;
        buf->offsetAddr = (buf->offsetAddr % buf->size + lineBytes - 1) / lineBytes * lineBytes;
        buf->offsetHeight = buf->offsetAddr / lineBytes;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_GLOBAL_ADDR))
        {
            ISP_INF(9061, "[chn=%d][frm=%d]type=%d, last=0x%x, off=0x%x, frame=0x%x, height=%d\n", pData->ipuChn, pData->ringData.fe.frameIndex, i, buf->lastOffsetAddr, buf->offsetAddr, buf->frameSize, buf->offsetHeight);
        }
    }
    return 0;
}

int HAL_ISP_AiBnrRingPutGlobalAddr(ISP_AiBnrData_t *pData)
{
    int i;
    ISP_AiBnrBufInfo_t *pBuf;

    for (i = 0; i < 8; i++)
    {
        pBuf = &pData->buf[i];
        if (pBuf->size != 0 && pBuf->share)
        {
            pData->ringData.ringBuf[i].lastOffset = pBuf->offsetAddr;
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_AI_FRAME_ADDR))
            {
                ISP_INF(9082, "[chn=%d][frm=%d]type=%d, size=0x%x, frame=0x%x, start=0x%x, end=0x%x\n", pData->ipuChn, pData->ringData.fe.frameIndex, i, pBuf->size, pBuf->frameSize, pBuf->lastOffsetAddr, pBuf->offsetAddr);
            }
        }
    }
    return 0;
}

int HAL_ISP_AiBnrRingFeStatusUpdate(ISP_AiBnrData_t *pData)
{
    HAL_ISP_AiBnrBufStatusUpdateOne(pData, E_ISP_AI_BNR_BUF_TYPE_INPUT);
    HAL_ISP_AiBnrBufStatusUpdateOne(pData, E_ISP_AI_BNR_BUF_TYPE_HDRMAP);
    return 0;
}

int HAL_ISP_AiBnrRingIpuStatusUpdate(ISP_AiBnrData_t *pData)
{
    HAL_ISP_AiBnrBufStatusUpdateOne(pData, E_ISP_AI_BNR_BUF_TYPE_IIR);
    HAL_ISP_AiBnrBufStatusUpdateOne(pData, E_ISP_AI_BNR_BUF_TYPE_FOUT);
    HAL_ISP_AiBnrBufStatusUpdateOne(pData, E_ISP_AI_BNR_BUF_TYPE_FUSED);
    HAL_ISP_AiBnrBufStatusUpdateOne(pData, E_ISP_AI_BNR_BUF_TYPE_DENOISED);
    return 0;
}

int HAL_ISP_AiBnrRingFeSetMiscDone(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, 0x42, enable, 2);
    return 0;
}

int HAL_ISP_AiBnrRingFeToBeProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring)
{
    ISP_HalHandle_t *handle = hnd;
    u32 bufSize;
    u32 address;
    ISP_AiBnrBufInfo_t *buf;

    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x60, ring, 1);
    if (!ring)
    {
        return 0;
    }
    if (pData == NULL)
    {
        address = 0;
        bufSize = 0;
        buf = NULL;
    }
    else
    {
        buf = pData->buf;
        bufSize = pData->buf[0].size >> 4;
        address = pData->buf[0].offsetAddr >> 4;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x72, pData->ringData.fe.frameIndex, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x72, pData->ringData.fe.chnIndex, 0xe000);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x66, bufSize, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x68, bufSize >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x6a, address, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x6c, address >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x6e, buf->lineSize, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x70, pData->height, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x74, buf->backblockThreshold, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x76, buf->backblockThreshold >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x64, 1, 1);
    return 0;
}

int HAL_ISP_AiBnrRingFeProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring)
{
    ISP_HalHandle_t *handle = hnd;
    u32 bufSize;
    u32 address;
    ISP_AiBnrBufInfo_t *buf;

    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 6, ring ^ 1, 1);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0, ring, 1);
    if (!ring)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x12, pData->ringData.fe.frameIndex, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x12, pData->ringData.fe.chnIndex, 0xe000);
    if (pData == NULL)
    {
        address = 0;
        bufSize = 0;
        buf = NULL;
    }
    else
    {
        buf = pData->buf;
        bufSize = pData->buf[0].size >> 4;
        address = pData->buf[0].offsetAddr >> 4;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x20, bufSize, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x22, bufSize >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x24, address, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x26, address >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x28, buf->lineSize, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x2a, pData->height, 0xfff);
    if (pData != NULL)
    {
        buf = pData->buf + 1;
        bufSize = pData->buf[1].size >> 4;
        address = pData->buf[1].offsetAddr >> 4;
    }
    if (buf->size == 0)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x2c, bufSize, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x2e, bufSize >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x30, address, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x32, address >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x34, buf->lineSize, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x36, (pData->height + 3) * 0x4000 >> 16, 0xfff);
    return 0;
}

int HAL_ISP_AiBnrRingBaseConfig(HAL_ISP_HANDLE hnd, bool ring)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, 0x40, ring, 1);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, 0x40, ring, 0x10);
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_cfg, 0x40, ring, 0x100);
    return 0;
}

int HAL_ISP_AiBnrRingFeDmaConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData)
{
    u32 width_pixels;
    u32 offsetAddr;
    ISP_HalHandle_t *handle = hnd;
    ISP_UdmaRingModeAttr_t ringAttr;
    ISP_UdmaBasicAttr_t basicAttr;

    memset(&ringAttr, 0, sizeof(ringAttr));
    memset(&basicAttr, 0, sizeof(basicAttr));
    if (pData->buf[0].size != 0)
    {
        ringAttr.enable = true;
        ringAttr.reg_holdext = 1;
        offsetAddr = pData->buf[0].offsetAddr;
        ringAttr.reg_linesm1 = (s16)pData->buf[0].bufHeight - 1;
        ringAttr.mode = 2;
        ringAttr.reg_pitch = pData->buf[0].lineSize;
        ringAttr.reg_height = pData->buf[0].offsetHeight;
        ringAttr.reg_addr = (pData->buf[0].miuAddr + offsetAddr) >> 4;
        _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_ai_wdma_cfg, 0, &ringAttr);
        basicAttr.reg_width_pixels = pData->width;
        basicAttr.reg_width = (pData->width + 15) >> 4;
        basicAttr.reg_height = pData->height;
        basicAttr.reg_pitch = pData->buf[0].lineSize;
        basicAttr.reg_addr = pData->buf[0].miuAddr >> 4;
        _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_ai_wdma_cfg, 0, &basicAttr);
    }
    if (pData->buf[1].size == 0)
    {
        return 0;
    }
    ringAttr.enable = true;
    ringAttr.reg_holdext = 1;
    ringAttr.reg_linesm1 = (s16)pData->buf[1].bufHeight - 1;
    ringAttr.mode = 2;
    ringAttr.reg_pitch = pData->buf[1].lineSize;
    ringAttr.reg_height = pData->buf[1].offsetHeight;
    ringAttr.reg_addr = (pData->buf[1].miuAddr + pData->buf[1].offsetAddr) >> 4;
    _HAL_ISP_UdmawChnRingConfig(handle, &handle->isp_ai_wdma_cfg, 2, &ringAttr);
    width_pixels = (pData->width + 3) >> 2;
    basicAttr.reg_width_pixels = width_pixels;
    basicAttr.reg_width = (width_pixels + 15) >> 4;
    basicAttr.reg_height = (pData->height + 3) >> 2;
    basicAttr.reg_pitch = pData->buf[1].lineSize;
    basicAttr.reg_addr = pData->buf[1].miuAddr >> 4;
    _HAL_ISP_UdmawChnBasicConfig(handle, &handle->isp_ai_wdma_cfg, 2, &basicAttr);
    return 0;
}

int HAL_ISP_AiBnrRingFeSetDmaEnable(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable)
{
    ISP_HalHandle_t *handle = hnd;
    bool enTmp;

    enTmp = pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].size != 0 ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[0], 0, enTmp, 1);
    if (!enTmp)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[0], 0x28, 0, 0x30);
    }
    enTmp = pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].size != 0 ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[2], 0, enTmp, 1);
    if (!enTmp)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_wdma_cfg.sgwdma[2], 0x28, 0, 0x30);
    }
    return 0;
}

int HAL_ISP_AiBnrRingHdrMapDown(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable)
{
    ISP_HalHandle_t *handle = hnd;
    bool enTmp = pData->buf[E_ISP_AI_BNR_BUF_TYPE_HDRMAP].size != 0 ? enable : false;

    HAL_ISP_RegWM(handle, handle->isp_hdr_cfg, 0, enTmp, 0x8000);
    return 0;
}

int HAL_ISP_AiBnrRingIpuProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring)
{
    ISP_HalHandle_t *handle = hnd;
    u32 bufSize;
    u32 address;
    ISP_AiBnrBufInfo_t *buf;

    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x40, ring, 1);
    if (!ring)
    {
        return 0;
    }
    if (pData == NULL)
    {
        address = 0;
        bufSize = 0;
        buf = NULL;
    }
    else
    {
        buf = pData->buf + 2;
        bufSize = pData->buf[2].size >> 4;
        address = pData->buf[2].offsetAddr >> 4;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x52, pData->ringData.ipu.frameIndex, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x52, pData->ringData.ipu.chnIndex, 0xe000);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x46, bufSize, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x48, bufSize >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x4a, address, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x4c, address >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x4e, buf->lineSize, 0x3ff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x50, pData->height, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x54, buf->backblockThreshold, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x56, buf->backblockThreshold >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x44, 1, 1);
    return 0;
}

int HAL_ISP_AiBnrRingBeBasicConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring)
{
    ISP_HalHandle_t *handle = hnd;
    u16 val;
    u16 height;

    if (!ring)
    {
        return 0;
    }
    if (pData->width == 0)
    {
        val = 0;
        height = 0;
    }
    else if (pData->height == 0)
    {
        val = 0;
        height = 0;
    }
    else
    {
        val = (s16)pData->width - 1;
        height = (s16)pData->height - 1;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x48, val, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x4a, height, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x4c, 0, 3);
    return 0;
}

int HAL_ISP_AiBnrRingBeBackBlockConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enbale)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd0, enbale ^ 1, 1);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0xd2, enbale ^ 1, 1);
    return 0;
}

int HAL_ISP_AiBnrRingGetBeBackBlockStatus(HAL_ISP_HANDLE hnd, int type)
{
    ISP_HalHandle_t *handle = hnd;
    u8 be_to_ipu_backblock_ignore;

    if (type == 3)
    {
        be_to_ipu_backblock_ignore = handle->isp0_cfg->reg_isp_be_to_ipu_backblock_ignore;
    }
    else
    {
        if (type != 2)
        {
            return 0;
        }
        be_to_ipu_backblock_ignore = handle->isp0_cfg->reg_isp_be_to_fe_backblock_ignore;
    }
    return be_to_ipu_backblock_ignore ^ 1;
}

int HAL_ISP_AiBnrRingBeProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring)
{
    ISP_HalHandle_t *handle = hnd;
    u32 dmaThreshold;

    if (!ring)
    {
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x92, pData->ringData.be.frameIndex, 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x92, pData->ringData.be.chnIndex, 0xe000);
    dmaThreshold = pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].lineSize * 2;
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x88, dmaThreshold & 0xfff, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x8a, dmaThreshold >> 16, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x8c, dmaThreshold & 0xfff, 0xffff);
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x8e, dmaThreshold >> 16, 0xf);
    return 0;
}

int HAL_ISP_AiBnrRingFeTrigger(HAL_ISP_HANDLE hnd)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_ring_cfg, 8, 1, 1);
    return 0;
}

int HAL_ISP_AiBnrRingBeTrigger(HAL_ISP_HANDLE hnd)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ai_ring_cfg, 0x80, 1, 1);
    return 0;
}

int HAL_ISP_AiBnrRingBeDmaConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool bypass)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_UdmaRingModeAttr_t ringAttr;
    ISP_UdmaBasicAttr_t basicAttr;

    memset(&ringAttr, 0, sizeof(ringAttr));
    memset(&basicAttr, 0, sizeof(basicAttr));
    if (pData->buf[0].size != 0)
    {
        ringAttr.enable = true;
        ringAttr.reg_holdext = 1;
        ringAttr.reg_linesm1 = (s16)pData->buf[0].bufHeight - 1;
        ringAttr.mode = 2;
        ringAttr.reg_pitch = pData->buf[0].lineSize;
        ringAttr.reg_height = pData->buf[0].offsetHeight;
        ringAttr.reg_addr = (pData->buf[0].miuAddr + pData->buf[0].offsetAddr) >> 4;
        _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_ai_rdma_cfg, 0, &ringAttr);
        basicAttr.reg_width_pixels = pData->width;
        basicAttr.reg_width = (pData->width + 15) >> 4;
        basicAttr.reg_height = pData->height;
        basicAttr.reg_pitch = pData->buf[0].lineSize;
        basicAttr.reg_addr = pData->buf[0].miuAddr >> 4;
        _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 0, &basicAttr);
    }
    if (pData->buf[2].size == 0 || bypass)
    {
        return 0;
    }
    ringAttr.mode = 2;
    ringAttr.reg_linesm1 = (s16)pData->buf[2].bufHeight - 1;
    ringAttr.enable = true;
    ringAttr.reg_holdext = 1;
    ringAttr.reg_pitch = pData->buf[2].lineSize;
    ringAttr.reg_height = pData->buf[2].offsetHeight;
    ringAttr.reg_addr = (pData->buf[2].miuAddr + pData->buf[2].offsetAddr) >> 4;
    _HAL_ISP_UdmarChnRingConfig(handle, &handle->isp_ai_rdma_cfg, 1, &ringAttr);
    basicAttr.reg_width_pixels = pData->width;
    basicAttr.reg_width = (pData->width + 15) >> 4;
    basicAttr.reg_height = pData->height;
    basicAttr.reg_pitch = pData->buf[2].lineSize;
    basicAttr.reg_addr = pData->buf[2].miuAddr >> 4;
    _HAL_ISP_UdmarChnBasicConfig(handle, &handle->isp_ai_rdma_cfg, 1, &basicAttr);
    return 0;
}

int HAL_ISP_AiBnrRingBeSetDmaEnable(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable, bool bypass)
{
    ISP_HalHandle_t *handle = hnd;
    bool enTmp;

    enTmp = pData->buf[E_ISP_AI_BNR_BUF_TYPE_INPUT].size != 0 ? enable : false;
    HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[0], 0, enTmp, 1);
    if (!enTmp)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[0], 0x28, 0, 0x30);
    }
    enTmp = pData->buf[E_ISP_AI_BNR_BUF_TYPE_DENOISED].size != 0 && enable && !bypass;
    HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[1], 0, enTmp, 1);
    if (!enTmp)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_rdma_cfg.sgrdma[1], 0x28, 0, 0x30);
    }
    return 0;
}

int HAL_ISP_AiBnrRingBeTogClr(HAL_ISP_HANDLE hnd, u32 param)
{
    ISP_HalHandle_t *handle = hnd;
    u16 mask;

    if (param == 0)
    {
        HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x82, 1, 1);
        mask = 1;
        HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x82, 0, mask);
        return 0;
    }
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x82, 1, 0x10);
    mask = 16;
    HAL_ISP_RegWM(handle, handle->isp_ai_ring_cfg, 0x82, 0, mask);
    return 0;
}

int HAL_ISP_AiBnrRingDebugMode(HAL_ISP_HANDLE hnd, bool enable, bool forceRiu)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_ai *pVirtBase;

    pVirtBase = handle->isp_ai_cfg;
    if (forceRiu)
    {
        pVirtBase->reg_isp_stop_line_en = enable;
        return 0;
    }
    HAL_ISP_RegWM(handle, pVirtBase, 0x62, enable, 0x8000);
    return 0;
}

int HAL_ISP_AiBnrRingDebugStep(HAL_ISP_HANDLE hnd, u32 line, bool forceRiu)
{
    ISP_HalHandle_t *handle = hnd;
    volatile hal_reg_isp_ai *pVirtBase;

    pVirtBase = handle->isp_ai_cfg;
    if (forceRiu)
    {
        pVirtBase->reg_isp_stop_line_m1 = line - 1;
        handle->isp_ai_cfg->reg_isp_re_trig = 1;
        return 0;
    }
    HAL_ISP_RegWM(handle, pVirtBase, 0x62, (int)(line - 1), 0x1fff);
    HAL_ISP_RegWM(handle, handle->isp_ai_cfg, 0x60, 1, 1);
    return 0;
}

bool HAL_ISP_AiBnrRingDebugStepDone(HAL_ISP_HANDLE hnd)
{
    return true;
}

int HAL_ISP_InsideLdcSetEn(HAL_ISP_HANDLE hnd, bool enable)
{
    HAL_ISP_RegWM(hnd, ((ISP_HalHandle_t *)hnd)->isp_ldc_cfg, 0, enable, 1);
    return 0;
}

int HAL_ISP_InsideLdcGetInfoSize(HAL_ISP_HANDLE hnd, u32 *pSize)
{
    *pSize = sizeof(ISP_InsideLdcPriv_t);
    return 0;
}

int HAL_ISP_InsideLdcSetSize(HAL_ISP_HANDLE hnd, ISP_InsideLdcInfo_t IspLdcInfo)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_InsideLdcPriv_t *pPriv = IspLdcInfo.privData;
    u32 widthRatio;
    u32 i;
    u32 u32Width;

    u32Width = IspLdcInfo.width;
    for (i = 0; (u32)(1 << i) < u32Width; i++)
    {
    }
    if (i < 9 || i > 13)
    {
        ISP_ERR(9732, "inside LDC size incorrect (%d)\n", u32Width);
        return -1;
    }
    widthRatio = (u32)(1 << (i + 14)) / u32Width;
    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 0x12, i - 1, 0xf);
    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 0x10, widthRatio, 0x7fff);
    pPriv->widthInvFixed = widthRatio;
    pPriv->fixedPointFractation = i - 1;
    return 0;
}

int HAL_ISP_InsideLdcSetParam(HAL_ISP_HANDLE hnd, ISP_InsideLdcParam_t param)
{
    ISP_HalHandle_t *handle = hnd;

    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 4, (u16)param.u0, 0x7fff);
    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 6, (u16)param.v0, 0x7fff);
    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 8, (u16)param.alpha, 0xfff);
    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 0xa, param.beta, 0xfff);
    return 0;
}

int HAL_ISP_InsideLdcSetCrop(HAL_ISP_HANDLE hnd, ISP_InsideLdcInfo_t IspLdcInfo)
{
    ISP_HalHandle_t *handle = hnd;
    ISP_InsideLdcPriv_t *pPriv = IspLdcInfo.privData;

    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 0xc, IspLdcInfo.cropLeft, 0x7ff);
    HAL_ISP_RegWM(handle, handle->isp_ldc_cfg, 0xe, pPriv->widthInvFixed * (IspLdcInfo.width - 2 - IspLdcInfo.cropLeft - IspLdcInfo.cropRight) >> pPriv->fixedPointFractation, 0x7fff);
    return 0;
}

int HAL_ISP_DatagenConfig(HAL_ISP_HANDLE hnd, ISP_ChnData_t *pChnData)
{
    ISP_HalHandle_t *handle = hnd;
    u16 offset;
    u16 val;
    u16 mask;
    int i;

    for (i = 0; i < 5; i++)
    {
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 2, (s16)pChnData->datagenCfg.width - 1, 0x1fff);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 4, (s16)pChnData->datagenCfg.height - 1, 0x1fff);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 0x18, pChnData->datagenCfg.yuvIn, 8);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 0x18, pChnData->datagenCfg.yuvIn ^ 1, 4);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 0, pChnData->datagenCfg.enable, 2);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 0, pChnData->datagenCfg.enable, 4);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 0xa, (u32)((int)((u64)pChnData->datagenCfg.width * 0xcccccccd >> 32) << 13) >> 16, 0x1fff);
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], 0xc, (u32)((int)((u64)pChnData->datagenCfg.height * 0xcccccccd >> 32) << 13) >> 16, 0x1fff);
        if (!pChnData->datagenCfg.yuvIn)
        {
            mask = 48;
            val = pChnData->datagenCfg.dataOrder;
            offset = 0;
        }
        else
        {
            mask = 1;
            offset = 22;
            val = 0;
            if (pChnData->datagenCfg.dataOrder != 0)
            {
                val = 1;
            }
        }
        HAL_ISP_RegWM(handle, handle->isp_patgen_cfg[i], offset, val, mask);
    }
    HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0x9e, pChnData->datagenCfg.enable, 1);
    return 0;
}

static int _HAL_ISP_MaskVifVc(HAL_ISP_HANDLE hnd, int vifId, int chnNum, bool mask)
{
    ISP_HalHandle_t *handle = hnd;
    u16 firstChn = 0;
    u16 endChn = 4;
    u16 tempValue;
    u16 i;

    if (vifId >= 2)
    {
        ISP_ERR(9861, "Bad vif id");
        return -1;
    }
    if ((chnNum & 0x10) == 0)
    {
        firstChn = chnNum & 3;
        endChn = firstChn + 1;
    }
    for (i = firstChn; i < endChn; i++)
    {
        tempValue = mask ? handle->isp_vif_cfg[vifId]->reg_vif_ch0_mask_no_frame_sync | (1 << i) : 0;
        HAL_ISP_RegWM(handle, handle->isp_vif_cfg[vifId], 0x30, tempValue, 0xf);
        HAL_ISP_RegWM(handle, handle->isp_vif_cfg[vifId], 0x10 + i * 2, mask, 1);
    }
    return 0;
}

static void _HAL_ISP_AfifoHdrMask(HAL_ISP_HANDLE hnd, int afifoId, bool mask)
{
    ISP_HalHandle_t *handle = hnd;
    u16 vifId;
    u16 chnNum;

    if (handle->isp1_cfg->reg_sfifo0_sep_en)
    {
        vifId = handle->isp1_cfg->reg_aff2_vif_sel & 3;
        chnNum = handle->isp1_cfg->reg_aff2_vc_sel;
        if (vifId != 3)
        {
            _HAL_ISP_MaskVifVc(handle, vifId, chnNum, mask);
        }
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd4, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd4, 1, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 4);
    }
    else if (afifoId == 0)
    {
        vifId = handle->isp1_cfg->reg_aff1_vif_sel & 3;
        chnNum = handle->isp1_cfg->reg_aff1_vc_sel;
        if (vifId != 3)
        {
            _HAL_ISP_MaskVifVc(handle, vifId, chnNum, mask);
        }
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd2, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd2, 1, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 2);
    }
    else if (afifoId == 1)
    {
        vifId = handle->isp1_cfg->reg_aff0_vif_sel & 3;
        chnNum = handle->isp1_cfg->reg_aff0_vc_sel;
        if (vifId != 3)
        {
            _HAL_ISP_MaskVifVc(handle, vifId, chnNum, mask);
        }
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd0, 0, 1);
        HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd0, 1, 1);
        HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 1);
    }
}

static void _HAL_ISP_AfifoSwReset(HAL_ISP_HANDLE hnd, int afifoId)
{
    ISP_HalHandle_t *handle = hnd;
    u8 mergeEn;

    switch (afifoId)
    {
        case 0:
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd0, 0, 1);
            mergeEn = handle->isp1_cfg->reg_sfifo0_sep_en;
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd0, 1, 1);
            HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 1);
            HAL_ISP_RegWM(handle, handle->isp1_cfg, 0, mergeEn, 1);
            break;
        case 1:
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd2, 0, 1);
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd2, 1, 1);
            HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 2);
            break;
        case 2:
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd4, 0, 1);
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd4, 1, 1);
            mergeEn = handle->isp1_cfg->reg_sfifo2_sep_en;
            HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 4);
            HAL_ISP_RegWM(handle, handle->isp1_cfg, 0, mergeEn, 0x10);
            break;
        case 3:
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd6, 0, 1);
            HAL_ISP_RegWM(handle, handle->isp_xvr_cfg, 0xd6, 1, 1);
            HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x30, 1, 8);
            break;
        default:
            break;
    }
}

static int _HAL_ISP_OneAfifoMask(HAL_ISP_HANDLE hnd, int afifoId, bool mask)
{
    ISP_HalHandle_t *handle = hnd;
    u16 vifId;
    u16 chnNum;

    switch (afifoId)
    {
        case 0:
            vifId = handle->isp1_cfg->reg_aff0_vif_sel & 3;
            chnNum = handle->isp1_cfg->reg_aff0_vc_sel;
            break;
        case 1:
            vifId = handle->isp1_cfg->reg_aff1_vif_sel & 3;
            chnNum = handle->isp1_cfg->reg_aff1_vc_sel;
            break;
        case 2:
            vifId = handle->isp1_cfg->reg_aff2_vif_sel & 3;
            chnNum = handle->isp1_cfg->reg_aff2_vc_sel;
            break;
        case 3:
            vifId = handle->isp1_cfg->reg_aff3_vif_sel & 3;
            chnNum = handle->isp1_cfg->reg_aff3_vc_sel;
            break;
        default:
            ISP_ERR(10015, "Bad fifo id: %d", afifoId);
            return -1;
    }
    _HAL_ISP_MaskVifVc(handle, vifId, chnNum, mask);
    if (handle->isp_hdr_cfg->reg_hdr_en)
    {
        _HAL_ISP_AfifoHdrMask(handle, afifoId, mask);
    }
    if (mask)
    {
        _HAL_ISP_AfifoSwReset(handle, afifoId);
    }
    return 0;
}

int HAL_ISP_AfifoMask(HAL_ISP_HANDLE hnd, int afifoId, bool mask)
{
    int ret;
    int i;

    if (afifoId != -1)
    {
        return _HAL_ISP_OneAfifoMask(hnd, afifoId, mask);
    }
    ret = 0;
    for (i = 0; i < 4; i++)
    {
        ret |= _HAL_ISP_OneAfifoMask(hnd, i, mask);
    }
    return ret;
}

int HAL_ISP_SetDmaFifoPush(HAL_ISP_HANDLE hnd, bool enable)
{
    u32 i;
    ISP_HalHandle_t *handle = hnd;
    u32 group;
    u32 chn;

    group = 0;
    chn = 0;
    if (handle->isp_hdr_cfg->reg_hdr_en != 0)
    {
        for (i = 0; i < 3; i++)
        {
            HAL_ISP_WdmaGetGroupChn(i, &group, &chn);
            if (group != 255 && chn != 255)
            {
                HAL_ISP_RegWM(handle, handle->isp_wdma_cfg[group].sgwdma[chn], 0, enable, 0x10);
                HAL_ISP_RegWM(handle, handle->isp_wdma_cfg[group].sgwdma[chn], 0, enable, 0x10);
            }
        }
        for (i = 0; i < 2; i++)
        {
            HAL_ISP_RdmaGetGroupChn(i, &group, &chn);
            if (group != 255 && chn != 255)
            {
                HAL_ISP_RegWM(handle, handle->isp_rdma_cfg[group].sgrdma[chn], 0, enable, 0x10);
                HAL_ISP_RegWM(handle, handle->isp_rdma_cfg[group].sgrdma[chn], 0, enable, 0x10);
            }
        }
    }
    for (chn = 0; chn < 4; chn++)
    {
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma.sgwdma[chn], 0, enable, 0x10);
    }
    for (chn = 0; chn < 2; chn++)
    {
        HAL_ISP_RegWM(handle, handle->isp_dnr_wdma_cfg.sgwdma[chn], 0, enable, 0x10);
        HAL_ISP_RegWM(handle, handle->isp_dnr_rdma_cfg.sgrdma[chn], 0, enable, 0x10);
    }
    HAL_ISP_RegWM(handle, handle->isp_tnr_wdma_cfg.sgwdma[0], 0, enable, 0x10);
    HAL_ISP_RegWM(handle, handle->isp_tnr_rdma_cfg.sgrdma[0], 0, enable, 0x10);
    for (chn = 0; chn < 4; chn++)
    {
        HAL_ISP_RegWM(handle, handle->isp_wdr_wdma_cfg.sgwdma[chn], 0, enable, 0x10);
        HAL_ISP_RegWM(handle, handle->isp_wdr_rdma_cfg.sgrdma[chn], 0, enable, 0x10);
    }
    return 0;
}

static const int g_allBank[91] = {
    0x1302, 0x1303, 0x1304, 0x1306, 0x1307, 0x1308, 0x1309, 0x130a, 0x130c, 0x130d, 0x130e, 0x130f, 0x1310, 0x1311, 0x1312, 0x1313, 0x1315, 0x1316, 0x1317,
    0x1318, 0x1319, 0x131a, 0x131b, 0x131c, 0x131d, 0x131e, 0x131f, 0x1320, 0x1321, 0x1322, 0x1323, 0x1325, 0x1326, 0x1327, 0x1328, 0x1329, 0x132a, 0x132b,
    0x132c, 0x132d, 0x132e, 0x132f, 0x1330, 0x1331, 0x1333, 0x1334, 0x1335, 0x1338, 0x1339, 0x133a, 0x133b, 0x133c, 0x133d, 0x133e, 0x1344, 0x1345, 0x1346,
    0x1348, 0x134b, 0x134c, 0x134d, 0x134e, 0x1350, 0x1351, 0x1354, 0x1358, 0x1359, 0x135c, 0x135d, 0x135e, 0x135f, 0x1364, 0x1368, 0x136c, 0x136d, 0x136e,
    0x136f, 0x1370, 0x1371, 0x1372, 0x1373, 0x1374, 0x1375, 0x1376, 0x1377, 0x1378, 0x1379, 0x137a, 0x137b, 0x137c, 0x137d,
};

void HAL_ISP_DumpOneBank(int bank)
{
    int offset;
    u16 *addr;

    CamOsPrintf("BANK:0x%X\n", bank);
    for (offset = 0; offset < 128; offset += 8)
    {
        addr = (u16 *)HAL_ISP_SysGetRegBase() + bank * 256 + offset * 2;
        CamOsPrintf("%02X: %#06X %#06X %#06X %#06X %#06X %#06X %#06X %#06X\n", offset, addr[0], addr[2], addr[4], addr[6], addr[8], addr[10], addr[12], addr[14]);
    }
    CamOsPrintf("\n");
}

static char _HAL_ISP_Encode6Bit(u8 val)
{
    if (val < 10)
    {
        return '0' + val;
    }
    if (val < 36)
    {
        return 'A' + val - 10;
    }
    if (val < 62)
    {
        return 'a' + val - 36;
    }
    return val == 62 ? '@' : '#';
}

void HAL_ISP_DumpOneBankEncode(int bank)
{
    int offset;
    u32 val;
    char data[512] = {0};
    char *p = data;
    u16 regVal;

    CamOsSprintf(data, "0x%04x_", bank);
    p += 7;
    for (offset = 0; offset < 128; offset++)
    {
        regVal = *((u16 *)HAL_ISP_SysGetRegBase() + bank * 256 + offset * 2);
        if (regVal == 0)
        {
            continue;
        }
        for (val = (regVal << 8) | offset; val != 0; val >>= 6)
        {
            *p++ = _HAL_ISP_Encode6Bit(val & 0x3f);
        }
        *p++ = '_';
    }
    CamOsPrintf("%s\n", data);
}

void HAL_ISP_DumpAllBank(HAL_ISP_HANDLE hnd)
{
    int i;

    for (i = 0; i < 91; i++)
    {
        HAL_ISP_DumpOneBank(g_allBank[i]);
    }
}

void HAL_ISP_ShowDebugLog(HAL_ISP_HANDLE hnd)
{
    ISP_HalHandle_t *handle = hnd;
    int i;
    u16 enable[3];
    u16 holdNum[3];
    u32 curStatus[3];

    if (handle == NULL)
    {
        ISP_ERR(10198, "null pointer err\n");
        return;
    }
    CamOsPrintf("[frame][%d, %d], vif[%d, %d], [inLine][%d, %d], [outLine][%d, %d], feLine[%d, %d], mask[%d, %d]\n", handle->isp0_cfg->reg_isp_frm_init_cnt, handle->isp0_cfg->reg_isp_frm_done_cnt, handle->isp_vif_cfg[0]->reg_vif_ch0_vc0_input_line_cnt, handle->isp_vif_cfg[0]->reg_vif_ch0_vc1_input_line_cnt, handle->isp0_cfg->reg_isp_sensor_line_cnt, handle->isp0_cfg->reg_isp_input_line_cnt, handle->isp2_cfg->reg_isp_bfaff_line_cnt_sync, handle->isp2_cfg->reg_isp_bfaff_line_cnt, handle->isp_ai_ring_cfg->reg_fe0_ipu_line_cnt, handle->isp_ai_ring_cfg->reg_fe1_ipu_line_cnt, handle->isp0_cfg->reg_isp_p0_mask_frame_in, handle->isp0_cfg->reg_isp_p1_mask_frame_in);
    if (handle->isp2_cfg->reg_isp_doctor_en)
    {
        CamOsPrintf("[Doctor][P0(%x)_P1(%x)_ROT(%x)_DPC(%x)_3DNR(%x)_WDR(%x)_CI(%x)_CT(%x)_TNR(%x)_YUV(%x)_LDC(%x)_FIFO(%x)_SCL(%x)]\n", handle->isp2_cfg->reg_isp_doctor_port0_status, handle->isp2_cfg->reg_isp_doctor_port1_status, handle->isp2_cfg->reg_isp_doctor_port3_status, handle->isp2_cfg->reg_isp_doctor_port4_status, handle->isp2_cfg->reg_isp_doctor_port5_status, handle->isp2_cfg->reg_isp_doctor_port6_status, handle->isp2_cfg->reg_isp_doctor_port7_status, handle->isp2_cfg->reg_isp_doctor_port8_status, handle->isp2_cfg->reg_isp_doctor_port9_status, handle->isp2_cfg->reg_isp_doctor_port10_status, handle->isp2_cfg->reg_isp_doctor_port11_status, handle->isp2_cfg->reg_isp_doctor_port12_status, handle->isp2_cfg->reg_isp_doctor_port13_status);
        handle->isp2_cfg->reg_isp_doctor_clr = 1;
        handle->isp2_cfg->reg_isp_doctor_clr = 0;
    }
    if (HAL_ISP_RegReadInBankOffset(0x1227, 0x2a) & 0x4000 || HAL_ISP_RegReadInBankOffset(0x1228, 0x2a) & 0x4000)
    {
        CamOsPrintf("[SCL->VENC][%x,%x,%x], [SCL->JPE][%x,%x,%x]\n", HAL_ISP_RegReadInBankOffset(0x1227, 0x2b), HAL_ISP_RegReadInBankOffset(0x1227, 0x2c), HAL_ISP_RegReadInBankOffset(0x1227, 0x2d), HAL_ISP_RegReadInBankOffset(0x1228, 0x2b), HAL_ISP_RegReadInBankOffset(0x1228, 0x2c), HAL_ISP_RegReadInBankOffset(0x1228, 0x2d));
    }
    if (!handle->isp_ai_ring_cfg->reg_fe_ring_mode)
    {
        return;
    }
    for (i = 0; i < 2; i++)
    {
        enable[0] = handle->isp_ai_cfg->reg_fe0_ipu_doctor_en;
        holdNum[0] = handle->isp_ai_cfg->reg_fe0_ipu_hold_num;
        curStatus[0] = (handle->isp_ai_cfg->reg_fe0_ipu_doctor_port_status_1 << 16) | handle->isp_ai_cfg->reg_fe0_ipu_doctor_port_status_0;
        enable[1] = handle->isp_ai_cfg->reg_fe0_be_doctor_en;
        holdNum[1] = handle->isp_ai_cfg->reg_fe0_be_hold_num;
        curStatus[1] = (handle->isp_ai_cfg->reg_fe0_be_doctor_port_status_1 << 16) | handle->isp_ai_cfg->reg_fe0_be_doctor_port_status_0;
        enable[2] = handle->isp_ai_cfg->reg_ipu_be_doctor_en;
        holdNum[2] = handle->isp_ai_cfg->reg_ipu_be_hold_num;
        curStatus[2] = (handle->isp_ai_cfg->reg_ipu_be_doctor_port_status_1 << 16) | handle->isp_ai_cfg->reg_ipu_be_doctor_port_status_0;
        CamOsPrintf("[%d][FE0->IPU][%d,%u,%#x,%#x],[FE0->BE][%d,%u,%#x,%#x], [IPU->BE][%d,%u,%#x,%#x]\n", i, enable[0], holdNum[0], curStatus[0], 0, enable[1], holdNum[1], curStatus[1], 0, enable[2], holdNum[2], curStatus[2], 0);
    }
    HAL_ISP_DumpOneBankEncode(0x1302);
    HAL_ISP_DumpOneBankEncode(0x1306);
    HAL_ISP_DumpOneBankEncode(0x1307);
}

int HAL_ISP_FifoFullReset(HAL_ISP_HANDLE hnd, int afifoId, ISP_ChnData_t *pChnData)
{
    int i;
    ISP_HalHandle_t *handle = hnd;
    ISP_UdmaResetAttr_t resetAttr;

    memset(&resetAttr, 0, sizeof(resetAttr));
    resetAttr.dmaType = E_ISP_DMA_TYPE_TNR;
    resetAttr.resetMiu = true;
    if (handle == NULL)
    {
        ISP_ERR(10278, "null pointer err\n");
        return -1;
    }
    HAL_ISP_AfifoMask(handle, afifoId, true);
    if (handle->isp_hdr_cfg->reg_hdr_en)
    {
        HAL_ISP_SetModuleClk(handle, 6, 0, true);
        HAL_ISP_WdmaResetAll(handle, &resetAttr);
        HAL_ISP_RdmaResetAll(handle, &resetAttr);
    }
    HAL_ISP_SetModuleMcgGate(handle, E_ISP_PIPE_MODULE_DMA420, 0, false);
    HAL_ISP_DnrReset(handle, 0, &resetAttr);
    HAL_ISP_RotReset(handle, &resetAttr);
    HAL_ISP_WdrReset(handle, &resetAttr);
    HAL_ISP_Dma420Reset(handle, 0, &resetAttr, 4);
    HAL_ISP_IspIfSwReset(handle, -1);
    HAL_ISP_IspIpSwReset(handle, -1);
    HAL_ISP_IspPipeSwReset(handle, 0);
    HAL_ISP_SetDmaFifoPush(handle, true);
    for (i = 0; i < 4; i++)
    {
        HAL_ISP_RegWM(handle, handle->isp_dma420_cfg.wdma.sgwdma[i], 0, 1, 8);
    }
    HAL_ISP_Dnr1stFrameConfig(handle, 0, NULL);
    HAL_ISP_CmdqIrqForceTrigger(handle, E_ISP_CMDQ_IRQ_FE_FRAME_DONE, true);
    HAL_ISP_CmdqIrqForceTrigger(handle, E_ISP_CMDQ_IRQ_BE_FRAME_DONE, true);
    HAL_ISP_CmdqIrqForceTrigger(handle, E_ISP_CMDQ_IRQ_IDLE, true);
    HAL_ISP_CmdqIrqForceTrigger(handle, E_ISP_CMDQ_IRQ_IDLE0, true);
    HAL_ISP_CmdqIrqMask(handle, E_ISP_CMDQ_IRQ_DMA420_DONE, false);
    HAL_ISP_CmdqIrqForceTrigger(handle, E_ISP_CMDQ_IRQ_DMA420_DONE, true);
    HAL_ISP_RegWM(handle, handle->isp0_cfg, 0x4c, 1, 0x8000);
    HAL_ISP_AfifoMask(handle, afifoId, false);
    return 0;
}

bool HAL_ISP_CheckChipCapability(u32 width, u32 height)
{
    u16 otpFuncChk = (HAL_ISP_RegReadInBankOffset(0x101f, 0x30) & 0xf) >> 1;

    switch (otpFuncChk)
    {
        case 1:
            return width < 3072;
        case 2:
            return width < 3300;
        case 3:
            return width < 2304;
        default:
            return true;
    }
}
