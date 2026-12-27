#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_imi_peri.h"
#include "reg_ipu_dma_para.h"
#include "reg_ipu_mmu_ctrl.h"
#include "reg_ipu_sys_ctrl_reg.h"
#include "sgs_img.h"
#include "ipu_macros.h"

#define IPU_IMI_SIZE         0x80000
#define IPU_MONITOR_BUS_UNIT 16
#define IPU_COEF_BIAS_SIZE   24

static void Hal_Ipu_DmaGetOutStandingAndBurst(int32_t s32RemapCfg, int32_t *ps32OutStandingLoadE, int32_t *ps32OutStandingStoreE, int32_t *ps32OutStandingLoadI,
                                              int32_t *ps32OutStandingStoreI, int32_t *ps32BurstLength)
{
    *ps32OutStandingLoadE  = 0x3E;
    *ps32OutStandingStoreE = 0x1F;
    *ps32OutStandingLoadI  = 0xF;
    *ps32OutStandingStoreI = 0xF;
    *ps32BurstLength       = 0x5;
}

static int Hal_Ipu_DmaSetBayerShift(uint32_t u32DevId, uint8_t u8Qid, uint32_t u32ShiftSel, uint32_t u32ShiftBits)
{
    return 0;
}

void Hal_Ipu_DmaParaInit(ipu_dev_param *pdev_param)
{
    int      i;
    int      max;
    int      dev_id             = pdev_param->dev_id;
    uint32_t l3_size            = pdev_param->dma_param.l3_cfg_size;
    uint32_t im_cfg_size        = pdev_param->dma_param.imi_cfg_size;
    int      remap_cfg          = pdev_param->dma_param.remap_cfg;
    uint32_t burst_ost_num_mask = pdev_param->dma_param.burst_ost_num_mask;
    uint32_t burst_len_set_mask = pdev_param->dma_param.burst_len_set_mask;
    uint32_t l3_mem_base, imi_base_addr;
    int32_t  s32OutStandingLoadE;
    int32_t  s32OutStandingStoreE;
    int32_t  s32OutStandingLoadI;
    int32_t  s32OutStandingStoreI;
    int32_t  s32BurstLength;
    ipu_dev *pDev = _gpstDev;
    uint8_t  j;

    Hal_Ipu_DmaGetOutStandingAndBurst(remap_cfg, &s32OutStandingLoadE, &s32OutStandingStoreE, &s32OutStandingLoadI, &s32OutStandingStoreI, &s32BurstLength);
    max = (pdev_param->work_mode != IPU_SINGLECORE_MODE) ? 2 : 1;
    for (i = 0; i < max; i++, dev_id++)
    {
        l3_mem_base = (dev_id == 0) ? 0 : IPU_IMI_SIZE - l3_size;
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], l3_mem_base, l3_mem_base, l3_mem_base);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], l3_cfg_size, l3_cfg_size, l3_size);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], mmu_en, mmu_en, pdev_param->dma_param.mmu_en);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], ost_set, burst_ost_num_load_e, s32OutStandingLoadE & burst_ost_num_mask);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], ost_set, burst_ost_num_store_e, s32OutStandingStoreE & burst_ost_num_mask);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], ost_set, burst_ost_num_load_i, s32OutStandingLoadI & burst_ost_num_mask);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], ost_set, burst_ost_num_store_i, s32OutStandingStoreI & burst_ost_num_mask);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], burst_len_set, burst_len_set_load, s32BurstLength & burst_len_set_mask);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], burst_len_set, burst_len_set_store, s32BurstLength & burst_len_set_mask);
        for (j = 0; j < 2; j++)
        {
            Hal_Ipu_DmaSetBayerShift(dev_id, j, 0, 0);
        }
        imi_base_addr = (dev_id == 0) ? 0 : IPU_IMI_SIZE - im_cfg_size;
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], l3dma_imi_base_addr, imi_base_addr, imi_base_addr);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], l3dma_imi_cfg_size, imi_cfg_size, im_cfg_size);
        HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], mmu_page_size, mmu_page_size, 1);
    }
    dev_id = pdev_param->dev_id;
    HAL_IPU_SET(dev_id, pDev->dma_para[dev_id], emi_port_sel, emi_port_sel_used, pdev_param->u32EmiPortSel);
    HAL_IPU_SET(dev_id, pDev->imi_peri, interlv_mode, reg_sa_mode, 0);
    HAL_IPU_SET(dev_id, pDev->imi_peri, interlv_mode, reg_interlv_size, 1);
    HAL_IPU_SET(dev_id, pDev->imi_peri, share_size, reg_share_size, 0x80);
    HAL_IPU_SET(dev_id, pDev->sys_ctrl_reg, reg_dma_split_mode, ipu_dma_split_mode, 1);
}

int Hal_Ipu_DmaSetCoef(uint32_t u32DevId, int16_t *coef)
{
    ipu_dev *         pDev = _gpstDev;
    reg_ipu_dma_para *reg  = pDev->dma_para[u32DevId];
    uint16_t          temp;

    temp = coef[0] > 0 ? coef[0] : -coef[0] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm10, reg_cm3x3_coef11, temp);
    temp = coef[1] > 0 ? coef[1] : -coef[1] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm10, reg_cm3x3_coef12, temp);
    temp = coef[2] > 0 ? coef[2] : -coef[2] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm11, reg_cm3x3_coef13, temp);
    temp = coef[3] > 0 ? coef[3] : -coef[3] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm20, reg_cm3x3_coef21, temp);
    temp = coef[4] > 0 ? coef[4] : -coef[4] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm20, reg_cm3x3_coef22, temp);
    temp = coef[5] > 0 ? coef[5] : -coef[5] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm21, reg_cm3x3_coef23, temp);
    temp = coef[6] > 0 ? coef[6] : -coef[6] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm30, reg_cm3x3_coef31, temp);
    temp = coef[7] > 0 ? coef[7] : -coef[7] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm30, reg_cm3x3_coef32, temp);
    temp = coef[8] > 0 ? coef[8] : -coef[8] | ~0x7FFF;
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm31, reg_cm3x3_coef33, temp);
    return 0;
}

int Hal_Ipu_DmaSetHuffmanCodeWords(int *ps32WeightDcmprsParam, int s32Lenth, int *ps32Buffer)
{
    return 0;
}

int Hal_Ipu_DmaSetBias(uint32_t u32DevId, int16_t bri_r, int16_t bri_g, int16_t bri_b)
{
    ipu_dev *         pDev = _gpstDev;
    reg_ipu_dma_para *reg  = pDev->dma_para[u32DevId];

    HAL_IPU_SET(u32DevId, reg, reg_cm_cm11, reg_bri_r, bri_r);
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm21, reg_bri_g, bri_g);
    HAL_IPU_SET(u32DevId, reg, reg_cm_cm31, reg_bri_b, bri_b);
    return 0;
}

int Hal_Ipu_DmaStatisticsEnable(ipu_dev_param *pdev_param, uint8_t enable)
{
    ipu_dev *pDev       = _gpstDev;
    int      core_index = pdev_param->dev_id;

    enable = ~enable;
    if (core_index == 0)
    {
        HAL_IPU_SET(core_index, pDev->sys_ctrl_reg, sw_reset, ipu_dma_monitor_nw_sw_reset, enable);
    }
    else
    {
        HAL_IPU_SET(core_index, pDev->sys_ctrl_reg, sw_reset, ipu_dma_monitor_hw_sw_reset, enable);
    }
    return 0;
}

int Hal_Ipu_DmaStatisticsClear(ipu_dev_param *pdev_param)
{
    Hal_Ipu_DmaStatisticsEnable(pdev_param, 0);
    return 0;
}

int Hal_Ipu_DmaGetMemStatisticsInBytes(ipu_dev_param *pdev_param, EN_DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int (*access_inbytes_ptr)[3])
{
    return 0;
}

int Hal_Ipu_L3DmaGetMemStatisticsInBytes(ipu_dev_param *pDevParam, EN_L3DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int *access_inbytes_ptr)
{
    return 0;
}

int Hal_Ipu_DmaSetCoefBias2Buf(uint32_t u32DevId, int16_t *coef, int16_t bri_r, int16_t bri_g, int16_t bri_b, void *buf, int length)
{
    ipu_dev *         pDev      = _gpstDev;
    reg_ipu_dma_para *reg       = pDev->dma_para[u32DevId];
    int *             buf_array = buf;

    if (length < IPU_COEF_BIAS_SIZE)
    {
        return -1;
    }
    Hal_Ipu_DmaSetCoef(u32DevId, coef);
    Hal_Ipu_DmaSetBias(u32DevId, bri_r, bri_g, bri_b);
    buf_array[0] = HAL_IPU_GET(u32DevId, reg, reg_cm_cm10, reg_cm_cm10);
    buf_array[1] = HAL_IPU_GET(u32DevId, reg, reg_cm_cm11, reg_cm_cm11);
    buf_array[2] = HAL_IPU_GET(u32DevId, reg, reg_cm_cm20, reg_cm_cm20);
    buf_array[3] = HAL_IPU_GET(u32DevId, reg, reg_cm_cm21, reg_cm_cm21);
    buf_array[4] = HAL_IPU_GET(u32DevId, reg, reg_cm_cm30, reg_cm_cm30);
    buf_array[5] = HAL_IPU_GET(u32DevId, reg, reg_cm_cm31, reg_cm_cm31);
    return 0;
}

void Hal_Ipu_DmaSetMmucfg(ipu_dev_param *pdev_param)
{
    int      i;
    int      max;
    int      dev_id = pdev_param->dev_id;
    ipu_dev *pDev   = _gpstDev;

    if (pdev_param->dma_param.mmu_en)
    {
        Hal_Ipu_CmodelSetMmuEmiAddr(pdev_param);
        max = (pdev_param->work_mode != IPU_SINGLECORE_MODE) ? 2 : 1;
        for (i = 0; i < max; i++, dev_id++)
        {
            HAL_IPU_SET(dev_id, pDev->mmu_ctrl[dev_id], dma_mmu_emi_addr, dma_mmu_emi_addr, (uint32_t)pdev_param->dma_param.mmu_cfg_addr);
            HAL_IPU_SET(dev_id, pDev->mmu_ctrl[dev_id], dma_mmu_emi_len, dma_mmu_emi_len, pdev_param->dma_param.mmu_cfg_size >> 4);
            HAL_IPU_SET(dev_id, pDev->mmu_ctrl[dev_id], dmammu_trig_stop, dma_mmu_trig, 1);
        }
    }
}

int Hal_Ipu_DmaSetCmprPara(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode, int16_t scale, int16_t offset, uint8_t shift1, uint8_t shift2)
{
    return 0;
}

void Hal_Ipu_MonitorBusClkInit(ipu_dev_param *pDevParam, uint32_t u32EnableClk)
{
    ipu_dev *pDev = _gpstDev;

    if (u32EnableClk)
    {
        if (pDevParam->dev_id == 0)
        {
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, clk_en, ipu_dma_monitor_nw_clk_en, 1);
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, sw_reset, ipu_dma_monitor_nw_sw_reset, 1);
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, sw_reset, ipu_dma_monitor_nw_sw_reset, 0);
        }
        else
        {
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, clk_en, ipu_dma_monitor_hw_clk_en, 1);
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, sw_reset, ipu_dma_monitor_hw_sw_reset, 1);
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, sw_reset, ipu_dma_monitor_hw_sw_reset, 0);
        }
    }
    else
    {
        if (pDevParam->dev_id == 0)
        {
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, clk_en, ipu_dma_monitor_nw_clk_en, 0);
        }
        else
        {
            HAL_IPU_SET(pDevParam->dev_id, pDev->sys_ctrl_reg, clk_en, ipu_dma_monitor_hw_clk_en, 0);
        }
    }
}

uint32_t Hal_Ipu_GetMonitorBusUnit(uint32_t u32DevId)
{
    uint32_t u32MonitorBusUnit = IPU_MONITOR_BUS_UNIT;

    return u32MonitorBusUnit;
}

int Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(ipu_dev_param *pDevParam, uint32_t *u32EmiReadInBusWidth, uint32_t *u32EmiWriteInBusWidth)
{
    IPU_WORK_MODE_TYPE g_eIPUWorkMode = pDevParam->work_mode;
    ipu_dev *          pDev           = _gpstDev;

    if (g_eIPUWorkMode == IPU_SINGLECORE_MODE)
    {
        if (pDevParam->dev_id == 0)
        {
            *u32EmiWriteInBusWidth = HAL_IPU_GET(pDevParam->dev_id, pDev->sys_ctrl_reg, ipu_emi_nw_monitor_wdata, ipu_emi_nw_monitor_wdata);
            *u32EmiReadInBusWidth  = HAL_IPU_GET(pDevParam->dev_id, pDev->sys_ctrl_reg, ipu_emi_nw_monitor_rdata, ipu_emi_nw_monitor_rdata);
        }
        else
        {
            *u32EmiWriteInBusWidth = HAL_IPU_GET(pDevParam->dev_id, pDev->sys_ctrl_reg, ipu_emi_hw_monitor_wdata, ipu_emi_hw_monitor_wdata);
            *u32EmiReadInBusWidth  = HAL_IPU_GET(pDevParam->dev_id, pDev->sys_ctrl_reg, ipu_emi_hw_monitor_rdata, ipu_emi_hw_monitor_rdata);
        }
    }
    return 0;
}

static void _Hal_Ipu_DmaPrefetchConfig(uint32_t u32DevId, void *pPrefetchBaseAddr, reg_ipu_prefetch_para *pstPrefetchPara)
{
    uint32_t u32RegCnt, u32RegValue;
    ulong    regAddr = (ulong)pPrefetchBaseAddr;

    for (u32RegCnt = 0; u32RegCnt < sizeof(reg_ipu_prefetch_para) / sizeof(uint32_t); u32RegCnt++)
    {
        u32RegValue = ((uint32_t *)pstPrefetchPara)[u32RegCnt];
        HAL_IPU_SET_REG(u32DevId, regAddr + u32RegCnt * sizeof(uint32_t), u32RegValue);
    }
}

int Hal_Ipu_DmaPrefetchConfig(uint32_t u32DevId, uint32_t u32Channel, uint64_t u64EmiBaseAddr, void *pstPrefetch, uint32_t u32ImiBaseAddr)
{
    SGS_PrefetchV2Info_t *pstPrefetchInfo  = pstPrefetch;
    ipu_dev *             pDev             = _gpstDev;
    uint64_t              u64EmiAddr       = u64EmiBaseAddr + pstPrefetchInfo->u64EmiStartAddr;
    uint64_t              u64RingAddr      = u64EmiBaseAddr + pstPrefetchInfo->u64RingStartAddr;
    uint32_t              u32SrcAddrLow    = u64EmiAddr;
    uint32_t              u32SrcAddrHigh   = u64EmiAddr >> 32;
    uint32_t              u32RingAddrLow   = u64RingAddr;
    uint32_t              u32RingAddrHigh  = u64RingAddr >> 32;
    reg_ipu_prefetch_para stPrefetchPara;

    CamOsMemset(&stPrefetchPara, 0, sizeof(stPrefetchPara));
    stPrefetchPara.prefetch_len_0              = pstPrefetchInfo->u32EmiLength0;
    stPrefetchPara.prefetch_len_1_0            = pstPrefetchInfo->u32EmiLength1_0;
    stPrefetchPara.prefetch_len_1_1            = pstPrefetchInfo->u32EmiLength1_1;
    stPrefetchPara.prefetch_len_1_2            = pstPrefetchInfo->u32EmiLength1_2;
    stPrefetchPara.prefetch_len_2              = pstPrefetchInfo->u32EmiLength2;
    stPrefetchPara.prefetch_len_3              = pstPrefetchInfo->u32EmiLength3;
    stPrefetchPara.prefetch_str_0              = pstPrefetchInfo->s32EmiStride0;
    stPrefetchPara.prefetch_str_1_0            = pstPrefetchInfo->s32EmiStride1_0;
    stPrefetchPara.prefetch_str_1_1            = pstPrefetchInfo->s32EmiStride1_1;
    stPrefetchPara.prefetch_str_1_2            = pstPrefetchInfo->s32EmiStride1_2;
    stPrefetchPara.prefetch_str_1_offset_h1_h0 = pstPrefetchInfo->s32EmiStride1Off_h1_h0;
    stPrefetchPara.prefetch_str_1_offset_h2_h0 = pstPrefetchInfo->s32EmiStride1Off_h2_h0;
    stPrefetchPara.prefetch_str_2_0            = pstPrefetchInfo->s32EmiStride2_0;
    stPrefetchPara.prefetch_str_2_1            = pstPrefetchInfo->s32EmiStride2_1;
    stPrefetchPara.prefetch_str_2_2            = pstPrefetchInfo->s32EmiStride2_2;
    stPrefetchPara.prefetch_emi_start_addr_h   = u32SrcAddrHigh;
    stPrefetchPara.prefetch_emi_start_addr_l   = u32SrcAddrLow;
    stPrefetchPara.prefetch_imi_start_addr     = pstPrefetchInfo->u32ImiStartAddr;
    stPrefetchPara.prefetch_imi_base_addr      = u32ImiBaseAddr;
    stPrefetchPara.prefetch_pixel_num          = pstPrefetchInfo->u32PixelNum;
    stPrefetchPara.prefetch_line               = pstPrefetchInfo->u32LineNumInImi;
    stPrefetchPara.prefetch_imi_pri            = pstPrefetchInfo->u32ImiPri;
    stPrefetchPara.prefetch_emi_pri            = pstPrefetchInfo->u32EmiPri;
    stPrefetchPara.prefetch_extract            = pstPrefetchInfo->u32EmiExtract;
    stPrefetchPara.prefetch_merge_mode         = pstPrefetchInfo->u32MergeMode;
    stPrefetchPara.prefetch_fbd_mode           = pstPrefetchInfo->u32FBDMode;
    stPrefetchPara.prefetch_padding_num_0      = pstPrefetchInfo->u32PaddingNum_0;
    stPrefetchPara.prefetch_padding_num_1      = pstPrefetchInfo->u32PaddingNum_1;
    stPrefetchPara.prefetch_padding_num_2      = pstPrefetchInfo->u32PaddingNum_2;
    stPrefetchPara.prefetch_ring_start_addr_l  = u32RingAddrLow;
    stPrefetchPara.prefetch_ring_start_addr_h  = u32RingAddrHigh;
    stPrefetchPara.prefetch_is_ring_mode       = pstPrefetchInfo->u32RingMode;
    stPrefetchPara.prefetch_is_isp_pipe        = pstPrefetchInfo->u32IspPipeMode;
    stPrefetchPara.prefetch_ring_buffer_size   = pstPrefetchInfo->u32RingBufSize;
    stPrefetchPara.prefetch_image_height       = pstPrefetchInfo->u32ImageHeight;
    stPrefetchPara.prefetch_ov_0               = pstPrefetchInfo->u32Ov_0;
    stPrefetchPara.prefetch_ov_1t              = pstPrefetchInfo->u32Ov_1T;
    stPrefetchPara.prefetch_ov_1b              = pstPrefetchInfo->u32Ov_1B;
    stPrefetchPara.prefetch_zero               = pstPrefetchInfo->u32ZeroMode;
    stPrefetchPara.prefetch_param_remap        = pstPrefetchInfo->u32ParamRemap;
    stPrefetchPara.prefetch_ff_remap_mask      = pstPrefetchInfo->u32FFRemapMask;
    stPrefetchPara.prefetch_ff_zero_mask       = pstPrefetchInfo->u32FFZeroMask;
    stPrefetchPara.prefetch_sf_remap_mask      = pstPrefetchInfo->u32SFRemapMask;
    stPrefetchPara.prefetch_sf_zero_mask       = pstPrefetchInfo->u32SFZeroMask;
    switch (u32Channel)
    {
        case 0:
            _Hal_Ipu_DmaPrefetchConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch0_prefetch_pd0, &stPrefetchPara);
            break;
        case 1:
            _Hal_Ipu_DmaPrefetchConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch1_prefetch_pd0, &stPrefetchPara);
            break;
        case 2:
            _Hal_Ipu_DmaPrefetchConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch2_prefetch_pd0, &stPrefetchPara);
            break;
        case 3:
            _Hal_Ipu_DmaPrefetchConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch3_prefetch_pd0, &stPrefetchPara);
            break;
        default:
            break;
    }
    return 1;
}

static void _Hal_Ipu_DmaLazystoreConfig(uint32_t u32DevId, void *pPrefetchBaseAddr, reg_ipu_lazystore_para *pstLazyStorePara)
{
    uint32_t u32RegCnt, u32RegValue;
    ulong    regAddr = (ulong)pPrefetchBaseAddr;

    for (u32RegCnt = 0; u32RegCnt < sizeof(reg_ipu_lazystore_para) / sizeof(uint32_t); u32RegCnt++)
    {
        u32RegValue = ((uint32_t *)pstLazyStorePara)[u32RegCnt];
        HAL_IPU_SET_REG(u32DevId, regAddr + u32RegCnt * sizeof(uint32_t), u32RegValue);
    }
}

int Hal_Ipu_DmaLazyStoreConfig(uint32_t u32DevId, uint32_t u32Channel, uint64_t u64EmiBaseAddr, void *pstLazyStore, uint32_t u32ImiBaseAddr)
{
    SGS_LazyStoreV2Info_t *pstLazyStoreInfo  = pstLazyStore;
    ipu_dev *              pDev              = _gpstDev;
    uint64_t               u64EmiAddr        = u64EmiBaseAddr + pstLazyStoreInfo->u64EmiStartAddr;
    uint32_t               u32SrcAddrLow     = u64EmiAddr;
    uint32_t               u32SrcAddrHigh    = u64EmiAddr >> 32;
    uint64_t               u64RingAddr       = u64EmiBaseAddr + pstLazyStoreInfo->u64RingStartAddr;
    uint32_t               u32RingAddrLow    = u64RingAddr;
    uint32_t               u32RingAddrHigh   = u64RingAddr >> 32;
    uint32_t               u32RingBufSizeLow = pstLazyStoreInfo->u32RingBufSize & 0xFFF;
    uint32_t               u32RingBufSizeHigh = (pstLazyStoreInfo->u32RingBufSize & 0xFFFFFF) >> 12;
    reg_ipu_lazystore_para stLazyStorePara;

    CamOsMemset(&stLazyStorePara, 0, sizeof(stLazyStorePara));
    stLazyStorePara.lazystore_len_0_e0           = pstLazyStoreInfo->u32EmiLength0_E0;
    stLazyStorePara.lazystore_len_0_e1           = pstLazyStoreInfo->u32EmiLength0_E1;
    stLazyStorePara.lazystore_len_0_i            = pstLazyStoreInfo->u32ImiLength0;
    stLazyStorePara.lazystore_len_1_e0           = pstLazyStoreInfo->u32EmiLength1_E0;
    stLazyStorePara.lazystore_len_1_e1           = pstLazyStoreInfo->u32EmiLength1_E1;
    stLazyStorePara.lazystore_len_1_e2           = pstLazyStoreInfo->u32EmiLength1_E2;
    stLazyStorePara.lazystore_len_2              = pstLazyStoreInfo->u32EmiLength2;
    stLazyStorePara.lazystore_len_3              = pstLazyStoreInfo->u32EmiLength3;
    stLazyStorePara.lazystore_str_0_0            = pstLazyStoreInfo->s32EmiStride0_0;
    stLazyStorePara.lazystore_str_0_1            = pstLazyStoreInfo->s32EmiStride0_1;
    stLazyStorePara.lazystore_str_1_0            = pstLazyStoreInfo->s32EmiStride1_0;
    stLazyStorePara.lazystore_str_1_1            = pstLazyStoreInfo->s32EmiStride1_1;
    stLazyStorePara.lazystore_str_1_offset_h1_h0 = pstLazyStoreInfo->s32EmiStride1Off_h1_h0;
    stLazyStorePara.lazystore_str_1_offset_h2_h0 = pstLazyStoreInfo->s32EmiStride1Off_h2_h0;
    stLazyStorePara.lazystore_str_2              = pstLazyStoreInfo->s32EmiStride2;
    stLazyStorePara.lazystore_emi_start_addr_l   = u32SrcAddrLow;
    stLazyStorePara.lazystore_emi_start_addr_h   = u32SrcAddrHigh;
    stLazyStorePara.lazystore_imi_start_addr     = pstLazyStoreInfo->u32ImiStartAddr;
    stLazyStorePara.lazystore_pixel_num_e0       = pstLazyStoreInfo->u32PixelNum_E0;
    stLazyStorePara.lazystore_imi_base_addr      = u32ImiBaseAddr;
    stLazyStorePara.lazystore_line               = pstLazyStoreInfo->u32LineNumInImi;
    stLazyStorePara.lazystore_imi_pri            = pstLazyStoreInfo->u32ImiPri;
    stLazyStorePara.lazystore_emi_pri            = pstLazyStoreInfo->u32EmiPri;
    stLazyStorePara.lazystore_extract            = pstLazyStoreInfo->u32EmiExtract;
    stLazyStorePara.lazystore_split_mode         = pstLazyStoreInfo->u32SplitMode;
    stLazyStorePara.lazystore_fbc_mode           = pstLazyStoreInfo->u32FBCMode;
    stLazyStorePara.lazystore_reverse_flag       = pstLazyStoreInfo->u32ReverseFlag;
    stLazyStorePara.lazystore_pixel_num_e1       = pstLazyStoreInfo->u32PixelNum_E1;
    stLazyStorePara.lazystore_t_drop_e0          = pstLazyStoreInfo->u32TopDrop_E0;
    stLazyStorePara.lazystore_t_drop_e1          = pstLazyStoreInfo->u32TopDrop_E1;
    stLazyStorePara.lazystore_t_drop_e2          = pstLazyStoreInfo->u32TopDrop_E2;
    stLazyStorePara.lazystore_b_drop_e0          = pstLazyStoreInfo->u32BottomDrop_E0;
    stLazyStorePara.lazystore_b_drop_e1          = pstLazyStoreInfo->u32BottomDrop_E1;
    stLazyStorePara.lazystore_b_drop_e2          = pstLazyStoreInfo->u32BottomDrop_E2;
    stLazyStorePara.lazystore_ring_start_addr_l  = u32RingAddrLow;
    stLazyStorePara.lazystore_ring_start_addr_h  = u32RingAddrHigh;
    stLazyStorePara.lazystore_is_ring_mode       = pstLazyStoreInfo->u32RingMode;
    stLazyStorePara.lazystore_is_isp_pipe        = pstLazyStoreInfo->u32IspPipeMode;
    stLazyStorePara.lazystore_ring_buffer_size_h = u32RingBufSizeHigh;
    stLazyStorePara.lazystore_ring_buffer_size_l = u32RingBufSizeLow;
    switch (u32Channel)
    {
        case 0:
            _Hal_Ipu_DmaLazystoreConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch0_lazystore_pd0, &stLazyStorePara);
            break;
        case 1:
            _Hal_Ipu_DmaLazystoreConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch1_lazystore_pd0, &stLazyStorePara);
            break;
        case 2:
            _Hal_Ipu_DmaLazystoreConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch2_lazystore_pd0, &stLazyStorePara);
            break;
        case 3:
            _Hal_Ipu_DmaLazystoreConfig(u32DevId, (void *)&pDev->dma_para[u32DevId]->ch3_lazystore_pd0, &stLazyStorePara);
            break;
        default:
            break;
    }
    return 1;
}

void Hal_Ipu_DmaPrefetchTrigger(uint32_t u32DevId, uint32_t u32PefetchTrigger)
{
    ipu_dev *pDev = _gpstDev;
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], prefetch_trig, prefetch_trig, u32PefetchTrigger & 0xF);
}

void Hal_Ipu_DmaLazyStoreTrigger(uint32_t u32DevId, uint32_t u32LazyStoreTrigger)
{
    ipu_dev *pDev = _gpstDev;
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], lazystore_trig, lazystore_trig, u32LazyStoreTrigger & 0xF);
}

void Hal_Ipu_Prefetch_Trigger(uint32_t u32DevId, uint64_t u64SrcAddr, uint32_t u32DstOffset, uint32_t u32Len, uint32_t u32PrefchId, uint8_t u8Tag, uint32_t u32TagEn)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32SrcAlign, u32DstAlign, u32lenAlign;

    u32SrcAlign = u64SrcAddr >> 4;
    u32DstAlign = u32DstOffset >> 4;
    u32lenAlign = (u32Len >> 4) - 1;
    if (u32PrefchId == 0)
    {
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch_cfg_3, prefch_tag_en, u32TagEn);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch_cfg_3, prefch_tag, u8Tag);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch_cfg_0, prefch_src_addr, u32SrcAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch_cfg_2, prefch_dst_addr, u32DstAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch_cfg_1, prefch_len, u32lenAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch_cfg_3, prefch_trig, 1);
    }
    else
    {
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_3, prefch1_tag_en, u32TagEn);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_3, prefch1_tag, u8Tag);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_0, prefch1_src_addr, u32SrcAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_2, prefch1_dst_addr, u32DstAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_1, prefch1_len, u32lenAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_3, prefch1_trig, 1);
    }
}

void Hal_Ipu_L3DmaPref_Trigger(uint32_t u32DevId, void *pstInstInfo, uint32_t u32ChnId, uint8_t u8Tag, uint32_t u32TagEn)
{
    ipu_dev *             pDev               = _gpstDev;
    SGS_IPUInstInL3Info_t *pstIpuInstInL3Info = pstInstInfo;
    uint32_t              u32DstAddrAlign    = pstIpuInstInL3Info[0].u32DstL3Addr >> 4;
    uint32_t              u32SrcAddrAlign    = pstIpuInstInL3Info[0].u64SrcInstAddr >> 4;
    uint32_t              u32SrcAddr1Align   = pstIpuInstInL3Info[1].u64SrcInstAddr >> 4;
    uint32_t              u32SrcAddr2Align   = pstIpuInstInL3Info[2].u64SrcInstAddr >> 4;
    uint32_t              u32SrcLenAlign     = (pstIpuInstInL3Info[0].u32SrcInstSize >> 4) - 1;
    uint32_t              u32SrcLen1Align    = (pstIpuInstInL3Info[1].u32SrcInstSize >> 4) - 1;
    uint32_t              u32SrcLen2Align    = (pstIpuInstInL3Info[2].u32SrcInstSize >> 4) - 1;
    uint32_t              u32Tag0, u32Tag1, u32Tag2;

    u32Tag0 = u8Tag;
    u32Tag1 = u32Tag0 + (pstIpuInstInL3Info[1].u32Tag == pstIpuInstInL3Info[0].u32Tag ? 0 : 48);
    u32Tag2 = u32Tag1 + (pstIpuInstInL3Info[1].u32Tag == pstIpuInstInL3Info[2].u32Tag ? 0 : 48);
    if (u32ChnId == 1)
    {
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_3, prefch1_tag_en, u32TagEn);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_3, prefch1_tag, u32Tag0);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_4, prefch1_tag_1, u32Tag1);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_4, prefch1_tag_2, u32Tag2);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_0, prefch1_src_addr, u32SrcAddrAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_1, prefch1_len, u32SrcLenAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_2, prefch1_dst_addr, u32DstAddrAlign);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_5, prefch1_src_addr_1, u32SrcAddr1Align);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_6, prefch1_src_addr_2, u32SrcAddr2Align);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_7, prefch1_len_1, u32SrcLen1Align);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_7, prefch1_len_2, u32SrcLen2Align);
        HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_prefch1_cfg_3, prefch1_trig, 1);
    }
}

void Hal_Ipu_DmaLoadBiasToL2(uint32_t u32DevId, uint64_t u64BiasAddr, void *pstParam, uint32_t u32Tag, uint32_t u32TagEn)
{
    ipu_dev *        pDev            = _gpstDev;
    SGS_BiasParam_t *pstBiasParam    = pstParam;
    uint32_t         u32BiasAddrHigh = (u64BiasAddr >> 32) & 0xF;
    uint32_t         u32BiasAddrLow  = u64BiasAddr;

    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_trig, bias_tag_en, u32TagEn);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_trig, bias_tag, u32Tag);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_0, bias_param_0, pstBiasParam->u32BiasParam0);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_1, bias_param_1_used, pstBiasParam->u32BiasParam1);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_2, bias_param_2, u32BiasAddrLow);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_3, bias_param_3, pstBiasParam->u32BiasParam3);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_4, bias_param_4, pstBiasParam->u32BiasParam4);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_5, bias_param_5, pstBiasParam->u32BiasParam5);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_6, bias_param_6, pstBiasParam->u32BiasParam6);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_param_1, bias_br, u32BiasAddrHigh);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], bias_trig, bias_trig_used, 1);
}

void Hal_Ipu_DmaClearPrefetchRemapMask(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], ch1_prefetch_pd19, ch1_prefetch_ff_remap_mask, 0);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], ch1_prefetch_pd19, ch1_prefetch_sf_remap_mask, 0);
}

void Hal_Ipu_DmaClearPrefetchZeroMask(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], ch3_prefetch_pd19, ch3_prefetch_ff_zero_mask, 0);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], ch3_prefetch_pd19, ch3_prefetch_sf_zero_mask, 0);
}

void Hal_Ipu_SetIspFbcd(uint32_t u32DevId, uint32_t u32Val)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], ipu_isp_fbcd_pd1, ipu_isp_fbcd_pd1, u32Val);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], ipu_isp_fbcd_pd10, fbc_block_rst_set, 0);
}
