#include "drv_miu.h"
#include "../iford_reg_dsc_dec0.h"
#include "../iford_reg_dsc_dec1.h"
#include "../iford_reg_dsc_enc0.h"
#include "../iford_reg_dsc_enc1.h"
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dmag_fbc.h"
#include "../iford_reg_isp_dmag_fbd.h"
#include "../iford_reg_isp_dmagr.h"
#include "../iford_reg_isp_dmagw.h"
#include "../iford_reg_isp_dnr00.h"
#include "../iford_reg_isp_dnr01.h"
#include "../iford_reg_isp_dnr02.h"
#include "../iford_reg_isp_dnr03.h"
#include "../iford_reg_isp_dnr04.h"
#include "../iford_reg_isp_dnr05.h"
#include "../iford_reg_isp_dnr06.h"
#include "../iford_reg_isp_dnr07.h"
#include "../iford_reg_isp_dobc.h"
#include "../iford_reg_isp_dpc.h"
#include "../iford_reg_isp_ee.h"
#include "../iford_reg_isp_fbcd.h"
#include "../iford_reg_isp_gain0.h"
#include "../iford_reg_isp_gain1.h"
#include "../iford_reg_isp_hdr1.h"
#include "../iford_reg_isp_hdr.h"
#include "../iford_reg_isp_tnr.h"
#include "../iford_reg_isp_log.h"
#include "../iford_reg_isp_lsc.h"
#include "../iford_reg_isp_mlnr0.h"
#include "../iford_reg_isp_mlnr1.h"
#include "../iford_reg_isp_mload.h"
#include "../iford_reg_isp_patgen.h"
#include "../iford_reg_isp_pxl0.h"
#include "../iford_reg_isp_pxl1.h"
#include "../iford_reg_isp_rgbir.h"
#include "../iford_reg_isp_rot.h"
#include "../iford_reg_isp_shp0.h"
#include "../iford_reg_isp_sta.h"
#include "../iford_reg_isp_tnr_log.h"
#include "../iford_reg_isp_vif.h"
#include "../iford_reg_isp_wdma420.h"
#include "../iford_reg_isp_wdr0.h"
#include "../iford_reg_isp_wdr1.h"
#include "../iford_reg_isp_wdr2.h"
#include "../iford_reg_isp_wdr3.h"
#include "../iford_reg_isp_wdr4.h"
#include "../iford_reg_isp_wdr5.h"
#include "../iford_reg_isp_wdr6.h"
#include "../iford_reg_isp_xnr.h"
#include "../iford_reg_isp_xvr2.h"
#include "../iford_reg_isp_xvr.h"
#include "../iford_reg_isp_yee0.h"
#include "../iford_reg_isp_yee10.h"
#include "../iford_reg_isp_yee11.h"
#include "../iford_reg_isp_yee12.h"
#include "../iford_reg_isp_yee1.h"
#include "../iford_reg_isp_yee2.h"
#include "../iford_reg_isp_yuv0.h"
#include "../iford_reg_isp_ldc.h"
#include "../iford_reg_sgrdma.h"
#include "../iford_reg_sgrgrp.h"
#include "../iford_reg_sgwdma.h"
#include "../iford_reg_sgwgrp.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../hal_isp_af.h"
#include "mi_sys_datatype.h"
#include "isp/mhal_vpe_isp.h"
#include "../../drv_ms_isp_general.h"
#include "../../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../hal_isp.h"
#include "../hal_isp_private.h"
#include "../hal_clkpad.h"
#include "../../isplog.h"
#include "../hal_reg_rw.h"
#include "../hal_isp_shadow.h"
#include "../hal_interrupt_handler.h"
extern IspIsrStatis_t g_stIspInts[1];
#include "../../isp_mem_api.h"
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"

void _HalIspCheckRstRotDma(HAL_ISP_HANDLE hnd, u32 nMode);
u16 HalIspDscCalReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width, u16 u16Height, ISP_DSC_RET_e eRetCase);

static u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit);

#define ISP_HND(hnd) ((IspHalHandle_t *)(hnd))
#define ISP_REG_WM(base, reg, val) _ISP_REG_WM(base, reg, val)
#define _ISP_REG_WM(base, off, mask, val) IspRegWM(ISP_HND(hnd), (void *)(base), off, val, mask)
#define ISP_DMA_GRP(id) ((id) >> 2)
#define ISP_DMA_CHN(id) ((id) & E_ISP_DMA_PIPE3)
#define ISP_SGW(hnd, id) ISP_HND(hnd)->isp_wdma_cfg[ISP_DMA_GRP(id)].sgw_chn[ISP_DMA_CHN(id)]
#define ISP_DMAW(hnd, id) ISP_HND(hnd)->isp_wdma_cfg[ISP_DMA_GRP(id)].dmaw_chn[ISP_DMA_CHN(id)]
#define ISP_SGR(hnd, id) ISP_HND(hnd)->isp_rdma_cfg[ISP_DMA_GRP(id)].sgr_chn[ISP_DMA_CHN(id)]
#define ISP_DMAR(hnd, id) ISP_HND(hnd)->isp_rdma_cfg[ISP_DMA_GRP(id)].dmar_chn[ISP_DMA_CHN(id)]
#define ISP_MCG_WDMA 0x40000000
#define ISP_MCG_RDMA 0x80000000
#define ISP_HAL_LOG(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x1)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_HAL_DBG(flag, fmt, ...)          \
    do                                       \
    {                                        \
        if (_IspHalLogFlagEnabled(flag))     \
            ISP_HAL_LOG(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_HAL_ERR(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x2)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_HAL_INFO(fmt, ...)               \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x8)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_HAL_LINE_ERR(line)                                          \
    do                                                                  \
    {                                                                   \
        if (IspLogGetEn() & 0x2)                                        \
            CamOsPrintf("[%s] line:0x%d error.\n", __FUNCTION__, line); \
    } while (0)
#define ISP_RDMA_WIDTH_CLAMP(v) (((u32)(v) >= 0x7FFF) ? 0x7FFF : (v))
#define ISP_WDMA_PITCH_CLAMP(v) (((u32)(v) >= 0x1FFF) ? 0x1FFF : (v))
#define ISP_EXT_WDMA_SET_ADDR(dma, size, addr)                  \
    do                                                          \
    {                                                           \
        if (size)                                               \
        {                                                       \
            if (((addr) >> 4) == 0)                             \
                ISP_REG_WM(dma, SGDMAW_REG_WSKIP, 1);           \
            ISP_REG_WM(dma, SGDMAW_REG_TRIGGER_MD, 2);          \
            ISP_REG_WM(dma, SGDMAW_REG_WADDR0, (addr) >> 4);    \
            ISP_REG_WM(dma, SGDMAW_REG_WADDR0_1, (addr) >> 20); \
        }                                                       \
        else                                                    \
        {                                                       \
            ISP_REG_WM(dma, SGDMAW_REG_WDMA_EN, 0);             \
        }                                                       \
    } while (0)
#define ISP_EXT_WDMA_SET_PLANE(dma, idx, fifo, h)                                       \
    do                                                                                  \
    {                                                                                   \
        ISP_REG_WM(dma, SGDMAW_REG_WPITCH, tIspExtWdmaAttr.nExtWdmaMiuPitch[idx] >> 4); \
        ISP_REG_WM(dma, SGDMAW_REG_WWIDTH, nIspWdmaWwidth[idx]);                        \
        ISP_REG_WM(dma, SGDMAW_REG_WFIFOSIZE, fifo);                                    \
        ISP_REG_WM(dma, SGDMAW_REG_WFIFOSTART, idx);                                    \
        ISP_REG_WM(dma, SGDMAW_REG_WWIDTH_PIXELS, tIspExtWdmaAttr.width);               \
        ISP_REG_WM(dma, SGDMAW_REG_WHEIGHT, h);                                         \
        ISP_REG_WM(dma, SGDMAW_REG_WIRQLINEX, tIspExtWdmaAttr.height - 1);              \
    } while (0)
#define ISP_EXT_WDMA_PUSH(dma)                          \
    do                                                  \
    {                                                   \
        ISP_REG_WM(dma, SGDMAW_REG_WFIFO_MODE, 1);      \
        ISP_REG_WM(dma, SGDMAW_REG_WADDR_FIFO_PUSH, 1); \
        ISP_REG_WM(dma, SGDMAW_REG_WDMA_EN, 1);         \
        ISP_REG_WM(dma, SGDMAW_REG_TRIGGER, 1);         \
    } while (0)
#define ISP_ADDR_H_CLAMP(addr) ((((addr) >> 16) > 0xFFFF) ? 0xFFFF : ((addr) >> 16))
#define ISP_TNR_IS_DSC(depth) ((depth) >= eIspDNRBitDepth_dsc_0 && (depth) <= eIspDNRBitDepth_dsc_4)
#define ISP_TNR_IS_RING(depth) (!_IspHalLogFlagEnabled(0x2000) && g_u32IspHalTnrDscRingLines != 0 && (ISP_TNR_IS_DSC(depth) || ((depth) == eIspDNRBitDepth_6 && _IspHalLogFlagEnabled(0x4000))))
#define ISP_TNR_COMPRESS_MODE(depth) (((depth) == eIspDNRBitDepth_6) ? eIspYuvCompress_10to6 : (ISP_TNR_IS_DSC(depth) ? eIspYuvCompress_Dsc : eIspYuvCompress_None))
#define ISP_ROT_HBLK(size) (g_u32IspHalRotHblk ? g_u32IspHalRotHblk : (((size) < 520) ? 16 : ((size) / 20 - 10)))
#define ISP_ROT_NEXT_OFS(ofs, width, pitch) ((((ofs) + (width)) >= (pitch)) ? ((ofs) + (width) - (pitch)) : ((ofs) + (width)))
#define DSC_OFFSET_FRACTIONAL_BITS 11
#define DSC_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define DSC_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define DSC_CLAMP(x, min, max) (((x) > (max)) ? (max) : (((x) < (min)) ? (min) : (x)))
#define DSC_RANGE_PARAM(r) ((((r).range_min_qp & 0x1F) << 11) | (((r).range_max_qp & 0x1F) << 6) | ((r).range_bpg_offset & 0x3F))
#define ISP_AF_WIN_END(v) (((v) < 1) ? 1 : (v))
#define ISP_WDR_LY2_WIDTH 240
#define ISP_WDR_LY2_HEIGHT 135
#define ISP_WDR_LY3_WIDTH 120
#define ISP_WDR_LY3_HEIGHT 68
#define ISP_WDR_SMALL_REQ_NUM(width) (((width) * 120 + 127) >> 7)
#define ISP_WDR_BIG_REQ_NUM(width) (((width) * 40 + 127) >> 7)
#define ISP_WDR_SET_WDMA(dma, fifosize, fifostart, reqnum, height, en) \
    do                                                                 \
    {                                                                  \
        ISP_REG_WM(dma, SGDMAW_REG_WFIFOSIZE, fifosize);               \
        ISP_REG_WM(dma, SGDMAW_REG_WFIFOSTART, fifostart);             \
        ISP_REG_WM(dma, SGDMAW_REG_WWIDTH, reqnum);                    \
        ISP_REG_WM(dma, SGDMAW_REG_WWIDTH_PIXELS, reqnum);             \
        ISP_REG_WM(dma, SGDMAW_REG_WHEIGHT, height);                   \
        ISP_REG_WM(dma, SGDMAW_REG_WPITCH, reqnum);                    \
        ISP_REG_WM(dma, SGDMAW_REG_RING_BUF_MODE, 0);                  \
        ISP_REG_WM(dma, SGDMAW_REG_WADDR_FIFO_PUSH, en);               \
        ISP_REG_WM(dma, SGDMAW_REG_WDMA_EN, en);                       \
    } while (0)
#define ISP_WDR_SET_RDMA(dma, fifosize, fifostart, reqnum, height) \
    do                                                             \
    {                                                              \
        ISP_REG_WM(dma, SGDMAR_REG_RFIFOSIZE, fifosize);           \
        ISP_REG_WM(dma, SGDMAR_REG_RFIFOSTART, fifostart);         \
        ISP_REG_WM(dma, SGDMAR_REG_RWIDTH, reqnum);                \
        ISP_REG_WM(dma, SGDMAR_REG_RWIDTH_PIXELS, reqnum);         \
        ISP_REG_WM(dma, SGDMAR_REG_RHEIGHT, height);               \
        ISP_REG_WM(dma, SGDMAR_REG_RPITCH, reqnum);                \
    } while (0)
#define ISP_HAL_CMDQ_EVENT_ERR(line) ISP_HAL_ERR("[%s][%d] error, missing CMDQ event!!!\n", __func__, line)
#define ISP_AXI_TIMEOUT 10000
#define ISP_SG_AXITEST_OUT(grp) ((grp)->reg_axitest_out_0 | ((grp)->reg_axitest_out_1 << 16))
#define ISP_SG_WAIT_AXI_IDLE(grp, cnt)        \
    do                                         \
    {                                          \
        cnt = 0;                               \
        do                                     \
        {                                      \
            cnt++;                             \
            CamOsUsDelay(1);                   \
            if (ISP_SG_AXITEST_OUT(grp) == 0)  \
                break;                         \
        } while (cnt != ISP_AXI_TIMEOUT);      \
    } while (0)
#define ISP_SRCP_IS_AFF(isp1, port, aff) (!((isp1)->reg_srcp##port##_aff_sel & 0x4) && (1 << ((isp1)->reg_srcp##port##_aff_sel & 0x3)) == (aff))
#define AF1_REG_AF_ERODED 0x0A, 0x000F
#define AF1_REG_AF_FH_GAIN_EN 0x08, 0x0100
#define AF1_REG_AF_FLDG_MODE 0x0A, 0x0010
#define AF1_REG_AF_FLDG_SLOPE0 0x9E, 0x1FFF
#define AF1_REG_AF_FLDG_SLOPE1 0xA0, 0x1FFF
#define AF1_REG_AF_FLDG_SLOPE2 0xA2, 0x1FFF
#define AF1_REG_AF_FLDG_SLOPE3 0xA4, 0x1FFF
#define AF1_REG_AF_FLDG_SLOPE4 0xA6, 0x1FFF
#define AF1_REG_AF_FLDG_X0 0x8C, 0x03FF
#define AF1_REG_AF_FLDG_X1 0x8E, 0x03FF
#define AF1_REG_AF_FLDG_X2 0x90, 0x03FF
#define AF1_REG_AF_FLDG_X3 0x92, 0x03FF
#define AF1_REG_AF_FLDG_X4 0x94, 0x03FF
#define AF1_REG_AF_FLDG_X5 0x96, 0x03FF
#define AF1_REG_AF_FLDG_Y0 0x98, 0x00FF
#define AF1_REG_AF_FLDG_Y1 0x98, 0xFF00
#define AF1_REG_AF_FLDG_Y2 0x9A, 0x00FF
#define AF1_REG_AF_FLDG_Y3 0x9A, 0xFF00
#define AF1_REG_AF_FLDG_Y4 0x9C, 0x00FF
#define AF1_REG_AF_FLDG_Y5 0x9C, 0xFF00
#define AF1_REG_AF_FL_GAIN_EN 0x08, 0x1000
#define AF1_REG_AF_IH_GAIN_EN 0x08, 0x0001
#define AF1_REG_AF_IIRE1_A1 0x16, 0x3FFF
#define AF1_REG_AF_IIRE1_A2 0x18, 0x3FFF
#define AF1_REG_AF_IIRE1_B0 0x10, 0x03FF
#define AF1_REG_AF_IIRE1_B1 0x12, 0x07FF
#define AF1_REG_AF_IIRE1_B2 0x14, 0x03FF
#define AF1_REG_AF_IIRE1_EN 0x06, 0x0001
#define AF1_REG_AF_IIRE2_A1 0x20, 0x3FFF
#define AF1_REG_AF_IIRE2_A2 0x22, 0x3FFF
#define AF1_REG_AF_IIRE2_B0 0x1A, 0x03FF
#define AF1_REG_AF_IIRE2_B1 0x1C, 0x07FF
#define AF1_REG_AF_IIRE2_B2 0x1E, 0x03FF
#define AF1_REG_AF_IIRE2_EN 0x06, 0x0010
#define AF1_REG_AF_IIRE3_A1 0x2A, 0x3FFF
#define AF1_REG_AF_IIRE3_A2 0x2C, 0x3FFF
#define AF1_REG_AF_IIRE3_B0 0x24, 0x03FF
#define AF1_REG_AF_IIRE3_B1 0x26, 0x07FF
#define AF1_REG_AF_IIRE3_B2 0x28, 0x03FF
#define AF1_REG_AF_IIRE3_EN 0x06, 0x0100
#define AF1_REG_AF_IIRE4_A1 0x34, 0x3FFF
#define AF1_REG_AF_IIRE4_A2 0x36, 0x3FFF
#define AF1_REG_AF_IIRE4_B0 0x2E, 0x03FF
#define AF1_REG_AF_IIRE4_B1 0x30, 0x07FF
#define AF1_REG_AF_IIRE4_B2 0x32, 0x03FF
#define AF1_REG_AF_IIRE4_EN 0x06, 0x1000
#define AF1_REG_AF_ILDG_SLOPE0 0x82, 0x1FFF
#define AF1_REG_AF_ILDG_SLOPE1 0x84, 0x1FFF
#define AF1_REG_AF_ILDG_SLOPE2 0x86, 0x1FFF
#define AF1_REG_AF_ILDG_SLOPE3 0x88, 0x1FFF
#define AF1_REG_AF_ILDG_SLOPE4 0x8A, 0x1FFF
#define AF1_REG_AF_ILDG_X0 0x70, 0x03FF
#define AF1_REG_AF_ILDG_X1 0x72, 0x03FF
#define AF1_REG_AF_ILDG_X2 0x74, 0x03FF
#define AF1_REG_AF_ILDG_X3 0x76, 0x03FF
#define AF1_REG_AF_ILDG_X4 0x78, 0x03FF
#define AF1_REG_AF_ILDG_X5 0x7A, 0x03FF
#define AF1_REG_AF_ILDG_Y0 0x7C, 0x00FF
#define AF1_REG_AF_ILDG_Y1 0x7C, 0xFF00
#define AF1_REG_AF_ILDG_Y2 0x7E, 0x00FF
#define AF1_REG_AF_ILDG_Y3 0x7E, 0xFF00
#define AF1_REG_AF_ILDG_Y4 0x80, 0x00FF
#define AF1_REG_AF_ILDG_Y5 0x80, 0xFF00
#define AF1_REG_AF_IL_GAIN_EN 0x08, 0x0010
#define AF1_REG_AF_LDDL_SLOPE0 0x68, 0x1FFF
#define AF1_REG_AF_LDDL_SLOPE1 0x6A, 0x1FFF
#define AF1_REG_AF_LDDL_SLOPE2 0x6C, 0x1FFF
#define AF1_REG_AF_LDDL_SLOPE3 0x6E, 0x1FFF
#define AF1_REG_AF_LDDL_X0 0x58, 0x03FF
#define AF1_REG_AF_LDDL_X1 0x5A, 0x03FF
#define AF1_REG_AF_LDDL_X2 0x5C, 0x03FF
#define AF1_REG_AF_LDDL_X3 0x5E, 0x03FF
#define AF1_REG_AF_LDDL_X4 0x60, 0x03FF
#define AF1_REG_AF_LDDL_Y0 0x62, 0x00FF
#define AF1_REG_AF_LDDL_Y1 0x62, 0xFF00
#define AF1_REG_AF_LDDL_Y2 0x64, 0x00FF
#define AF1_REG_AF_LDDL_Y3 0x64, 0xFF00
#define AF1_REG_AF_LDDL_Y4 0x66, 0x00FF
#define AF1_REG_AF_PEAK_MODEH_EN 0x0C, 0x0001
#define AF1_REG_AF_PEAK_MODEL_EN 0x0C, 0x0010
#define AF1_REG_AF_PEAK_OVERLAP 0x0E, 0x0700
#define AF1_REG_AF_PEAK_SUBSAMPLE 0x0E, 0x001F
#define AF1_REG_AF_PFH_CENT 0x50, 0x3000
#define AF1_REG_AF_PFH_COR 0x50, 0x0003
#define AF1_REG_AF_PFH_EN 0x02, 0x0001
#define AF1_REG_AF_PFH_HOR 0x50, 0x0030
#define AF1_REG_AF_PFH_S 0x52, 0x0003
#define AF1_REG_AF_PFH_VERT 0x50, 0x0300
#define AF1_REG_AF_PFL_CENT 0x54, 0x3000
#define AF1_REG_AF_PFL_COR 0x54, 0x0003
#define AF1_REG_AF_PFL_EN 0x02, 0x0010
#define AF1_REG_AF_PFL_HOR 0x54, 0x0030
#define AF1_REG_AF_PFL_S 0x56, 0x0003
#define AF1_REG_AF_PFL_VERT 0x54, 0x0300
#define AF1_REG_AF_TBLL_FILTER0 0xDE, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER1 0xE0, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER10 0xF2, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER11 0xF4, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER12 0xF6, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER2 0xE2, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER3 0xE4, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER4 0xE6, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER5 0xE8, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER6 0xEA, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER7 0xEC, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER8 0xEE, 0x1FFF
#define AF1_REG_AF_TBLL_FILTER9 0xF0, 0x1FFF
#define AF1_REG_AF_TBLL_SFT0 0xD8, 0x000F
#define AF1_REG_AF_TBLL_SFT1 0xD8, 0x00F0
#define AF1_REG_AF_TBLL_SFT10 0xDC, 0x0F00
#define AF1_REG_AF_TBLL_SFT11 0xDC, 0xF000
#define AF1_REG_AF_TBLL_SFT2 0xD8, 0x0F00
#define AF1_REG_AF_TBLL_SFT3 0xD8, 0xF000
#define AF1_REG_AF_TBLL_SFT4 0xDA, 0x000F
#define AF1_REG_AF_TBLL_SFT5 0xDA, 0x00F0
#define AF1_REG_AF_TBLL_SFT6 0xDA, 0x0F00
#define AF1_REG_AF_TBLL_SFT7 0xDA, 0xF000
#define AF1_REG_AF_TBLL_SFT8 0xDC, 0x000F
#define AF1_REG_AF_TBLL_SFT9 0xDC, 0x00F0
#define AF1_REG_AF_YDECAY_S0 0xAA, 0x000F
#define AF1_REG_AF_YDECAY_S1 0xAA, 0x00F0
#define AF1_REG_AF_YDECAY_S2 0xAA, 0x0F00
#define AF1_REG_AF_YDECAY_S3 0xAA, 0xF000
#define AF1_REG_AF_YDECAY_S4 0xAC, 0x000F
#define AF1_REG_AF_YDECAY_S5 0xAC, 0x00F0
#define AF1_REG_AF_YDECAY_S6 0xAC, 0x0F00
#define AF1_REG_AF_YDECAY_S7 0xAC, 0xF000
#define AF1_REG_AF_YDECAY_V0 0xAE, 0x00FF
#define AF1_REG_AF_YDECAY_V1 0xAE, 0xFF00
#define AF1_REG_AF_YDECAY_V2 0xB2, 0x00FF
#define AF1_REG_AF_YDECAY_V3 0xB4, 0xFF00
#define AF1_REG_AF_YDECAY_V4 0xB6, 0x00FF
#define AF1_REG_AF_YDECAY_V5 0xB8, 0xFF00
#define AF1_REG_AF_YDECAY_V6 0xBA, 0x00FF
#define AF1_REG_AF_YDECAY_V7 0xBC, 0xFF00
#define AF1_REG_AF_YDECAY_V8 0xBE, 0x00FF
#define AF1_REG_AF_YMAP_EN 0x00, 0x0001
#define AF1_REG_AF_YMAP_FILTER 0x00, 0x0010
#define AF1_REG_AF_YMAP_LUM 0x00, 0x3000
#define AF1_REG_AF_YMAP_S0 0x3A, 0x000F
#define AF1_REG_AF_YMAP_S1 0x3A, 0x00F0
#define AF1_REG_AF_YMAP_S2 0x3A, 0x0F00
#define AF1_REG_AF_YMAP_S3 0x3A, 0xF000
#define AF1_REG_AF_YMAP_S4 0x3C, 0x000F
#define AF1_REG_AF_YMAP_S5 0x3C, 0x00F0
#define AF1_REG_AF_YMAP_S6 0x3C, 0x0F00
#define AF1_REG_AF_YMAP_S7 0x3C, 0xF000
#define AF1_REG_AF_YMAP_V0 0x3E, 0x03FF
#define AF1_REG_AF_YMAP_V1 0x40, 0x03FF
#define AF1_REG_AF_YMAP_V2 0x42, 0x03FF
#define AF1_REG_AF_YMAP_V3 0x44, 0x03FF
#define AF1_REG_AF_YMAP_V4 0x46, 0x03FF
#define AF1_REG_AF_YMAP_V5 0x48, 0x03FF
#define AF1_REG_AF_YMAP_V6 0x4A, 0x03FF
#define AF1_REG_AF_YMAP_V7 0x4C, 0x03FF
#define AF1_REG_AF_YMAP_V8 0x4E, 0x03FF
#define AF_REG_AFGMODE_EN 0x00, 0x2000
#define AF_REG_AF_BLK_NUM_V_M1 0xCE, 0x0F00
#define AF_REG_AF_BNR_EN 0xCE, 0x0010
#define AF_REG_AF_DMA_ADDR 0xC2, 0xFFFF
#define AF_REG_AF_DMA_ADDR_1 0xC4, 0xFFFF
#define AF_REG_AF_FIR_B0 0xFA, 0x003F
#define AF_REG_AF_FIR_B1 0xFA, 0x3F00
#define AF_REG_AF_FIR_B2 0xFC, 0x003F
#define AF_REG_AF_FIR_SHIFT 0xFC, 0x0700
#define AF_REG_AF_KB_VALUE 0x06, 0xFF00
#define AF_REG_AF_KGB_VALUE 0x06, 0x00FF
#define AF_REG_AF_KGR_VALUE 0x04, 0xFF00
#define AF_REG_AF_KR_VALUE 0x04, 0x00FF
#define AF_REG_AF_MATRIX_INT_ROW_NUM 0xCA, 0x00F0
#define AF_REG_AF_NR_FILTER_STR 0xCC, 0xFC00
#define AF_REG_AF_ROI_MODE 0x08, 0x0400
#define AF_REG_AF_TBLH_FILTER0 0xDE, 0x1FFF
#define AF_REG_AF_TBLH_FILTER1 0xE0, 0x1FFF
#define AF_REG_AF_TBLH_FILTER10 0xF2, 0x1FFF
#define AF_REG_AF_TBLH_FILTER11 0xF4, 0x1FFF
#define AF_REG_AF_TBLH_FILTER12 0xF6, 0x1FFF
#define AF_REG_AF_TBLH_FILTER2 0xE2, 0x1FFF
#define AF_REG_AF_TBLH_FILTER3 0xE4, 0x1FFF
#define AF_REG_AF_TBLH_FILTER4 0xE6, 0x1FFF
#define AF_REG_AF_TBLH_FILTER5 0xE8, 0x1FFF
#define AF_REG_AF_TBLH_FILTER6 0xEA, 0x1FFF
#define AF_REG_AF_TBLH_FILTER7 0xEC, 0x1FFF
#define AF_REG_AF_TBLH_FILTER8 0xEE, 0x1FFF
#define AF_REG_AF_TBLH_FILTER9 0xF0, 0x1FFF
#define AF_REG_AF_TBLH_SFT0 0xD8, 0x000F
#define AF_REG_AF_TBLH_SFT1 0xD8, 0x00F0
#define AF_REG_AF_TBLH_SFT10 0xDC, 0x0F00
#define AF_REG_AF_TBLH_SFT11 0xDC, 0xF000
#define AF_REG_AF_TBLH_SFT2 0xD8, 0x0F00
#define AF_REG_AF_TBLH_SFT3 0xD8, 0xF000
#define AF_REG_AF_TBLH_SFT4 0xDA, 0x000F
#define AF_REG_AF_TBLH_SFT5 0xDA, 0x00F0
#define AF_REG_AF_TBLH_SFT6 0xDA, 0x0F00
#define AF_REG_AF_TBLH_SFT7 0xDA, 0xF000
#define AF_REG_AF_TBLH_SFT8 0xDC, 0x000F
#define AF_REG_AF_TBLH_SFT9 0xDC, 0x00F0
#define AF_REG_HIGH_1ST_HIGH_CLIP 0x0C, 0x03FF
#define AF_REG_HIGH_1ST_LOW_CLIP 0x0A, 0x03FF
#define AF_REG_HIGH_2ND_HIGH_CLIP 0x1A, 0x03FF
#define AF_REG_HIGH_2ND_LOW_CLIP 0x18, 0x03FF
#define AF_REG_HIGH_AF0_V_END 0x22, 0x0FFF
#define AF_REG_HIGH_AF0_V_START 0x20, 0x0FFF
#define AF_REG_HIGH_IIR_A1 0x14, 0x3FFF
#define AF_REG_HIGH_IIR_A2 0x16, 0x3FFF
#define AF_REG_HIGH_IIR_B0 0x0E, 0x03FF
#define AF_REG_HIGH_IIR_B1 0x10, 0x07FF
#define AF_REG_HIGH_IIR_B2 0x12, 0x03FF
#define AF_REG_HIGH_IIR_THRESHOLD 0xD0, 0x03FF
#define AF_REG_HIGH_IMAGE_PIPE_EN 0x08, 0x0001
#define AF_REG_IIRH_SQUARE_ACC_EN 0x08, 0x0100
#define AF_REG_IIRL_SQUARE_ACC_EN 0x08, 0x0200
#define AF_REG_ISP_AF_IN_MODE 0xCE, 0x000F
#define AF_REG_LOW_1ST_HIGH_CLIP 0x9E, 0x03FF
#define AF_REG_LOW_1ST_LOW_CLIP 0x9C, 0x03FF
#define AF_REG_LOW_2ND_HIGH_CLIP 0xAC, 0x03FF
#define AF_REG_LOW_2ND_LOW_CLIP 0xAA, 0x03FF
#define AF_REG_LOW_IIR_A1 0xA6, 0x3FFF
#define AF_REG_LOW_IIR_A2 0xA8, 0x3FFF
#define AF_REG_LOW_IIR_B0 0xA0, 0x03FF
#define AF_REG_LOW_IIR_B1 0xA2, 0x07FF
#define AF_REG_LOW_IIR_B2 0xA4, 0x03FF
#define AF_REG_LOW_IIR_THRESHOLD 0xD2, 0x03FF
#define AF_REG_LOW_IMAGE_PIPE_EN 0x08, 0x0002
#define AF_REG_LUMA_HIGH_CLIP 0xB0, 0x03FF
#define AF_REG_LUMA_IMAGE_PIPE_EN 0x08, 0x0004
#define AF_REG_LUMA_LOW_CLIP 0xAE, 0x03FF
#define AF_REG_SOBELH_1ST_HIGH_CLIP 0xBC, 0x03FF
#define AF_REG_SOBELH_1ST_LOW_CLIP 0xBA, 0x03FF
#define AF_REG_SOBELH_2ND_HIGH_CLIP 0xC0, 0x03FF
#define AF_REG_SOBELH_2ND_LOW_CLIP 0xBE, 0x03FF
#define AF_REG_SOBELH_EN 0x08, 0x0010
#define AF_REG_SOBELH_SQUARE_ACC_EN 0x08, 0x0800
#define AF_REG_SOBELH_THRESHOLD 0xD4, 0x03FF
#define AF_REG_SOBELV_1ST_HIGH_CLIP 0xB4, 0x03FF
#define AF_REG_SOBELV_1ST_LOW_CLIP 0xB2, 0x03FF
#define AF_REG_SOBELV_2ND_HIGH_CLIP 0xB8, 0x03FF
#define AF_REG_SOBELV_2ND_LOW_CLIP 0xB6, 0x03FF
#define AF_REG_SOBELV_EN 0x08, 0x0008
#define AF_REG_SOBELV_SQUARE_ACC_EN 0x08, 0x1000
#define AF_REG_SOBELV_THRESHOLD 0xD6, 0x03FF
#define AF_REG_SOBEL_YSAT_EN 0x08, 0x0080
#define AF_REG_SOBEL_YTHRESHOLD 0xCC, 0x03FF
#define DMAGR_REG_422YMSB_MODE 0x0E, 0x0004
#define DMAGR_REG_ISP_RDMA_MODE 0x00, 0x000F
#define DMAGR_REG_ISP_RDMA_STARTX 0x0A, 0x003F
#define DMAGR_REG_ISP_RDMA_TG_HBLK 0x0C, 0x003F
#define DMAGR_REG_LOAD_REG 0x02, 0x0001
#define DMAGW_REG_422YMSB_MODE 0x02, 0x0004
#define DMAGW_REG_CE_BYPASS_EN 0x02, 0x0002
#define DMAGW_REG_ISP_WDMA_ALIGN_EN 0x02, 0x0100
#define DMAGW_REG_ISP_WDMA_MODE 0x00, 0x000F
#define DMAG_FBC_REG_CFA_TYPE0 0xAE, 0x0003
#define DMAG_FBC_REG_CFA_TYPE1 0xAE, 0x0030
#define DMAG_FBC_REG_CFA_TYPE2 0xAE, 0x0300
#define DMAG_FBC_REG_CFA_TYPE3 0xAE, 0x3000
#define DMAG_FBC_REG_FBC0_ENABLE 0xA0, 0x0010
#define DMAG_FBC_REG_FBC0_IMGW_M1 0xB0, 0x1FFF
#define DMAG_FBC_REG_FBC1_ENABLE 0xA0, 0x0020
#define DMAG_FBC_REG_FBC1_IMGW_M1 0xB2, 0x1FFF
#define DMAG_FBC_REG_FBC2_ENABLE 0xA0, 0x0040
#define DMAG_FBC_REG_FBC2_IMGW_M1 0xB4, 0x1FFF
#define DMAG_FBC_REG_FBC3_ENABLE 0xA0, 0x0080
#define DMAG_FBC_REG_FBC3_IMGW_M1 0xB6, 0x1FFF
#define DMAG_FBC_REG_FBC_VS_SEL 0xA0, 0x0300
#define DMAG_FBC_REG_ISP_SENSOR0_FORMAT 0xAC, 0x0003
#define DMAG_FBC_REG_ISP_SENSOR1_FORMAT 0xAC, 0x0030
#define DMAG_FBC_REG_ISP_SENSOR2_FORMAT 0xAC, 0x0300
#define DMAG_FBC_REG_ISP_SENSOR3_FORMAT 0xAC, 0x3000
#define DMAG_FBC_REG_P0_DMA_PK_MSB 0xAC, 0x0004
#define DMAG_FBC_REG_P1_DMA_PK_MSB 0xAC, 0x0040
#define DMAG_FBC_REG_P2_DMA_PK_MSB 0xAC, 0x0400
#define DMAG_FBC_REG_P3_DMA_PK_MSB 0xAC, 0x4000
#define DMAG_FBD_REG_DE_BYPASS_EN 0x80, 0x0001
#define DMAG_FBD_REG_FBD0_ENABLE 0xA0, 0x8000
#define DMAG_FBD_REG_FBD0_IMGW_M1 0xA0, 0x1FFF
#define DMAG_FBD_REG_FBD1_ENABLE 0xA2, 0x8000
#define DMAG_FBD_REG_FBD1_IMGW_M1 0xA2, 0x1FFF
#define DMAG_FBD_REG_FBD2_ENABLE 0xA4, 0x8000
#define DMAG_FBD_REG_FBD2_IMGW_M1 0xA4, 0x1FFF
#define DMAG_FBD_REG_FBD3_ENABLE 0xA6, 0x8000
#define DMAG_FBD_REG_FBD3_IMGW_M1 0xA6, 0x1FFF
#define DMAW420_REG_SC_FRM_W_DMA_EN 0x02, 0x8000
#define DNR00_REG_1ST_FRAME 0x08, 0x0001
#define DNR00_REG_BN_RATIO_H 0xD0, 0x0003
#define DNR00_REG_DIFFBLUR_EN 0x06, 0x0010
#define DNR00_REG_DNR_EN 0x06, 0x0001
#define DNR00_REG_DS_PREHIST_SEL 0x7E, 0x0001
#define DNR00_REG_MCG_DMA_DISABLE 0x0C, 0x0002
#define DNR03_REG_COMPRESS_ENABLE 0x60, 0x0001
#define DNR03_REG_HIST_REQ_NUM 0x42, 0xFFFF
#define DNR03_REG_REF_REQ_NUM 0x40, 0xFFFF
#define DOBC_REG_DOBC_AE_EN 0x00, 0x0004
#define DOBC_REG_DOBC_AE_GAIN_0 0x88, 0xFFFF
#define DOBC_REG_DOBC_AE_GAIN_1 0x8A, 0x0003
#define DOBC_REG_DOBC_LINE_CNT1 0x02, 0x0FFF
#define DSC_DEC0_REG_PPS_USED_RDMA 0x80, 0x0001
#define DSC_DEC1_REG_DSC_SW_RSTZ 0x02, 0x0001
#define DSC_ENC0_REG_DSC_COLORINDEX_EN 0x1A, 0x0800
#define DSC_ENC0_REG_DSC_CQLEVEL_EN 0x1A, 0x0400
#define DSC_ENC0_REG_DSC_MMAPL_SWING_EN 0x1A, 0x0100
#define DSC_ENC0_REG_DSC_MMAPL_SWING_FRAME_EN 0x1A, 0x0200
#define DSC_ENC0_REG_DSC_MMAP_SWING_EN 0x1A, 0x0040
#define DSC_ENC0_REG_DSC_MMAP_SWING_FRAME_EN 0x1A, 0x0080
#define DSC_ENC0_REG_DSC_QR_SWING_EN 0x26, 0x0060
#define DSC_ENC0_REG_DSC_QR_SWING_FRAME_EN 0x26, 0x0080
#define DSC_ENC0_REG_PPS_BITS_PER_COMPONENT 0x02, 0x000F
#define DSC_ENC0_REG_PPS_BITS_PER_PIXEL 0x04, 0x03FF
#define DSC_ENC0_REG_PPS_BLOCK_PRED_ENABLE 0x02, 0x0100
#define DSC_ENC0_REG_PPS_CHUNK_SIZE 0x0E, 0xFFFF
#define DSC_ENC0_REG_PPS_CONVERT_RGB 0x02, 0x0200
#define DSC_ENC0_REG_PPS_FINAL_OFFSET 0x22, 0xFFFF
#define DSC_ENC0_REG_PPS_FIRST_LINE_BPG_OFFSET 0x1A, 0x001F
#define DSC_ENC0_REG_PPS_FLATNESS_MAX_QP 0x24, 0x03E0
#define DSC_ENC0_REG_PPS_FLATNESS_MIN_QP 0x24, 0x001F
#define DSC_ENC0_REG_PPS_HW_SWING_MODE 0x5E, 0x0001
#define DSC_ENC0_REG_PPS_INITIAL_DEC_DELAY 0x12, 0xFFFF
#define DSC_ENC0_REG_PPS_INITIAL_OFFSET 0x20, 0xFFFF
#define DSC_ENC0_REG_PPS_INITIAL_SCALE_VALUE 0x14, 0x003F
#define DSC_ENC0_REG_PPS_INITIAL_XMIT_DELAY 0x10, 0x03FF
#define DSC_ENC0_REG_PPS_LINEBUF_DEPTH 0x02, 0x00F0
#define DSC_ENC0_REG_PPS_NATIVE_420 0x24, 0x0400
#define DSC_ENC0_REG_PPS_NATIVE_422 0x24, 0x0800
#define DSC_ENC0_REG_PPS_NFL_BPG_OFFSET 0x1C, 0xFFFF
#define DSC_ENC0_REG_PPS_NSL_BPG_OFFSET 0x28, 0xFFFF
#define DSC_ENC0_REG_PPS_PIC_HEIGHT 0x06, 0xFFFF
#define DSC_ENC0_REG_PPS_PIC_WIDTH 0x08, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH1 0x32, 0x00FF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH10 0x3A, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH11 0x3C, 0x00FF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH12 0x3C, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH13 0x3E, 0x00FF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH14 0x3E, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH2 0x32, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH3 0x34, 0x00FF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH4 0x34, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH5 0x36, 0x00FF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH6 0x36, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH7 0x38, 0x00FF
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH8 0x38, 0xFF00
#define DSC_ENC0_REG_PPS_RC_BUF_THRESH9 0x3A, 0x00FF
#define DSC_ENC0_REG_PPS_RC_EDGE_FACTOR 0x2E, 0x000F
#define DSC_ENC0_REG_PPS_RC_MODEL_SIZE 0x2C, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_QUANT_INCR_LIMIT0 0x2E, 0x01F0
#define DSC_ENC0_REG_PPS_RC_QUANT_INCR_LIMIT1 0x2E, 0x3E00
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS1 0x40, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS10 0x52, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS11 0x54, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS12 0x56, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS13 0x58, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS14 0x5A, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS15 0x5C, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS2 0x42, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS3 0x44, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS4 0x46, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS5 0x48, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS6 0x4A, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS7 0x4C, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS8 0x4E, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS9 0x50, 0xFFFF
#define DSC_ENC0_REG_PPS_RC_TGT_OFFSET_HI 0x30, 0x000F
#define DSC_ENC0_REG_PPS_RC_TGT_OFFSET_LO 0x30, 0x00F0
#define DSC_ENC0_REG_PPS_SCALE_DECREMENT_INTERVAL 0x18, 0xFFFF
#define DSC_ENC0_REG_PPS_SCALE_INCREMENT_INTERVAL 0x16, 0xFFFF
#define DSC_ENC0_REG_PPS_SECOND_LINE_BPG_OFFSET 0x26, 0x001F
#define DSC_ENC0_REG_PPS_SECOND_LINE_OFFSET_ADJ 0x2A, 0xFFFF
#define DSC_ENC0_REG_PPS_SIMPLE_422 0x02, 0x0400
#define DSC_ENC0_REG_PPS_SLICE_BPG_OFFSET 0x1E, 0xFFFF
#define DSC_ENC0_REG_PPS_SLICE_HEIGHT 0x0A, 0xFFFF
#define DSC_ENC0_REG_PPS_SLICE_WIDTH 0x0C, 0xFFFF
#define DSC_ENC1_REG_DSC_SW_RSTZ 0x02, 0x0001
#define FBCD_REG_00_10 0x00, 0x0C00
#define GAIN0_REG_ISP_AE0_EN 0x20, 0x0001
#define GAIN0_REG_ISP_AE0_GAIN 0x22, 0xFFFF
#define GAIN0_REG_ISP_AE0_GAIN_1 0x24, 0x0003
#define GAIN0_REG_ISP_AE_EN 0xC0, 0x0001
#define GAIN0_REG_ISP_AE_GAIN 0xC2, 0xFFFF
#define GAIN0_REG_ISP_AE_GAIN_1 0xC4, 0x0003
#define GAIN0_REG_ISP_OBC_LINE_CNT1 0xBA, 0x1FFF
#define GAIN1_REG_ISP_AE1_EN 0x20, 0x0001
#define GAIN1_REG_ISP_AE1_GAIN 0x22, 0xFFFF
#define GAIN1_REG_ISP_AE1_GAIN_1 0x24, 0x0003
#define HDR_REG_HDR_BUF_LINE_Y_DBG 0xF0, 0xFFFF
#define HDR_REG_HDR_CORE_LINE_Y_DBG 0xF2, 0xFFFF
#define HDR_REG_HDR_EN 0x00, 0x0001
#define ISP0_REG_DB_BATCH_MODE 0x18, 0x0002
#define ISP0_REG_EN_ISP 0x00, 0x0001
#define ISP0_REG_EN_ISP_P1 0x02, 0x0001
#define ISP0_REG_G0_CMDQ_IRQ_CLR00 0xA4, 0x00FF
#define ISP0_REG_G0_CMDQ_IRQ_CLR01 0xA4, 0xFF00
#define ISP0_REG_G0_CMDQ_IRQ_CLR20 0xAC, 0x00FF
#define ISP0_REG_G0_CMDQ_IRQ_CLR21 0xAC, 0xFF00
#define ISP0_REG_G0_CMDQ_IRQ_FORCE 0xA2, 0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_FORCE2 0xAA, 0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_MASK 0xA0, 0xFFFF
#define ISP0_REG_G0_CMDQ_IRQ_MASK2 0xA8, 0xFFFF
#define ISP0_REG_ISP12SC_EN 0x06, 0x0002
#define ISP0_REG_ISP1_ICP_ACK_TIE1 0x2C, 0x0010
#define ISP0_REG_ISP1_SW_SPECIFY_IN_INT_LINE 0x3C, 0x1FFF
#define ISP0_REG_ISP1_SW_SPECIFY_OUT_INT_LINE 0x3E, 0x1FFF
#define ISP0_REG_ISP2SC_EN 0x06, 0x0001
#define ISP0_REG_ISP_BAY_CLK_EN 0x08, 0x0001
#define ISP0_REG_ISP_CI_CLK_EN 0x08, 0x0200
#define ISP0_REG_ISP_DMA420_EN 0x04, 0x0002
#define ISP0_REG_ISP_DNR0_CLK_EN 0x08, 0x0008
#define ISP0_REG_ISP_DNR0_GATED_CLK_EN 0x0C, 0x0008
#define ISP0_REG_ISP_DOC_CLK_EN 0x16, 0x0001
#define ISP0_REG_ISP_DPC_CLK_EN 0x08, 0x0020
#define ISP0_REG_ISP_HDR_CLK_EN 0x08, 0x0004
#define ISP0_REG_ISP_HDR_GATED_CLK_EN 0x0C, 0x0004
#define ISP0_REG_ISP_ICP_ACK_TIE1 0x2C, 0x0001
#define ISP0_REG_ISP_IF_HS_MODE_EN 0x2C, 0x0002
#define ISP0_REG_ISP_IF_P0_CLK_EN 0x0A, 0x0001
#define ISP0_REG_ISP_IF_P1_CLK_EN 0x0A, 0x0002
#define ISP0_REG_ISP_IF_P2_CLK_EN 0x0A, 0x0004
#define ISP0_REG_ISP_LDC_ACK_TIE1 0x2C, 0x0100
#define ISP0_REG_ISP_LDC_CLK_EN 0x08, 0x2000
#define ISP0_REG_ISP_LDC_GATED_CLK_EN 0x0C, 0x2000
#define ISP0_REG_ISP_LSC_CLK_EN 0x08, 0x0080
#define ISP0_REG_ISP_MIRROR_EN 0x04, 0x0001
#define ISP0_REG_ISP_P0_MASK_FRAME_IN 0x1C, 0x0001
#define ISP0_REG_ISP_P1_MASK_FRAME_IN 0x1E, 0x0001
#define ISP0_REG_ISP_PXL_CLK_EN 0x08, 0x0002
#define ISP0_REG_ISP_RGBIR_FORMAT 0x28, 0xF000
#define ISP0_REG_ISP_ROT_CLK_EN 0x08, 0x0010
#define ISP0_REG_ISP_ROT_GATED_CLK_EN 0x0C, 0x0010
#define ISP0_REG_ISP_SCAFIFO_CLK_EN 0x08, 0x4000
#define ISP0_REG_ISP_SENSOR_ARRAY 0x28, 0x0300
#define ISP0_REG_ISP_SENSOR_FORMAT_EXT_MODE 0x28, 0x0008
#define ISP0_REG_ISP_SENSOR_RGB_IN 0x28, 0x0001
#define ISP0_REG_ISP_SENSOR_YC16BIT 0x28, 0x0004
#define ISP0_REG_ISP_SENSOR_YUV_ORDER 0x28, 0x0002
#define ISP0_REG_ISP_SHP_CLK_EN 0x08, 0x0400
#define ISP0_REG_ISP_SHP_GATED_CLK_EN 0x0C, 0x0400
#define ISP0_REG_ISP_SW_420DMA_RSTZ 0x10, 0x0010
#define ISP0_REG_ISP_SW_DNR0_RSTZ 0x10, 0x0002
#define ISP0_REG_ISP_SW_IF_P0_RSTZ 0x12, 0x0001
#define ISP0_REG_ISP_SW_IF_P1_RSTZ 0x12, 0x0002
#define ISP0_REG_ISP_SW_IF_P2_RSTZ 0x12, 0x0004
#define ISP0_REG_ISP_SW_RDMA_RSTZ 0x10, 0x0008
#define ISP0_REG_ISP_SW_ROT_RSTZ 0x10, 0x0004
#define ISP0_REG_ISP_SW_RSTZ 0x10, 0x0001
#define ISP0_REG_ISP_SW_TNR_RSTZ 0x10, 0x0020
#define ISP0_REG_ISP_SW_USED0 0xE0, 0xFFFF
#define ISP0_REG_ISP_SW_USED1 0xE2, 0xFFFF
#define ISP0_REG_ISP_SW_USED11 0xF6, 0xFFFF
#define ISP0_REG_ISP_SW_USED12 0xF8, 0xFFFF
#define ISP0_REG_ISP_SW_USED13 0xFA, 0xFFFF
#define ISP0_REG_ISP_SW_USED2 0xE4, 0xFFFF
#define ISP0_REG_ISP_SW_USED3 0xE6, 0xFFFF
#define ISP0_REG_ISP_SW_USED4 0xE8, 0xFFFF
#define ISP0_REG_ISP_SW_USED5 0xEA, 0xFFFF
#define ISP0_REG_ISP_SW_USED6 0xEC, 0xFFFF
#define ISP0_REG_ISP_SW_USED7 0xEE, 0xFFFF
#define ISP0_REG_ISP_SW_USED8 0xF0, 0xFFFF
#define ISP0_REG_ISP_SW_USED9 0xF2, 0xFFFF
#define ISP0_REG_ISP_TNRDSC_DEC_RSTZ 0x10, 0x0080
#define ISP0_REG_ISP_TNRDSC_ENC_RSTZ 0x10, 0x0040
#define ISP0_REG_ISP_TNR_CLK_EN 0x08, 0x8000
#define ISP0_REG_ISP_TNR_GATED_CLK_EN 0x0C, 0x8000
#define ISP0_REG_ISP_WDR_CLK_EN 0x08, 0x0040
#define ISP0_REG_ISP_WDR_GATED_CLK_EN 0x0C, 0x0040
#define ISP0_REG_ISP_YUVDMA_CLK_EN 0x08, 0x1000
#define ISP0_REG_ISP_YUVDMA_GATED_CLK_EN 0x0C, 0x1000
#define ISP0_REG_ISP_YUV_CLK_EN 0x08, 0x0800
#define ISP0_REG_LATCH_MODE 0x18, 0x0004
#define ISP0_REG_LOAD_REG 0x18, 0x8000
#define ISP0_REG_LOAD_REG_FOR_P0_MASK 0x18, 0x2000
#define ISP0_REG_LOAD_REG_FOR_P1_MASK 0x18, 0x4000
#define ISP0_REG_LOAD_REG_FOR_P2_MASK 0x18, 0x0800
#define ISP0_REG_P0H_AUTO_TRIGGER_SEL 0x22, 0x000F
#define ISP0_REG_P0H_RAWFETCH_MODE 0x20, 0x0002
#define ISP0_REG_P0H_RAWSTORE_MODE 0x20, 0x0001
#define ISP0_REG_P10H_RAWSTORE_MODE 0x26, 0x0004
#define ISP0_REG_P12H_RAWSTORE_MODE 0x26, 0x0010
#define ISP0_REG_P13H_RAWSTORE_MODE 0x26, 0x0020
#define ISP0_REG_P1H_AUTO_TRIGGER_SEL 0x22, 0x00F0
#define ISP0_REG_P2H_AUTO_TRIGGER_SEL 0x22, 0x0F00
#define ISP0_REG_P1H_RAWFETCH_MODE 0x20, 0x0020
#define ISP0_REG_P1H_RAWSTORE_MODE 0x20, 0x0010
#define ISP0_REG_P2H_RAWSTORE_MODE 0x20, 0x0100
#define ISP0_REG_P3H_RAWSTORE_MODE 0x20, 0x1000
#define ISP0_REG_P4H_RAWSTORE_MODE 0x24, 0x0001
#define ISP0_REG_P5H_RAWSTORE_MODE 0x24, 0x0010
#define ISP0_REG_P6H_RAWSTORE_MODE 0x24, 0x0100
#define ISP0_REG_P8H_RAWSTORE_MODE 0x26, 0x0001
#define ISP0_REG_P9H_RAWSTORE_MODE 0x26, 0x0002
#define ISP0_REG_SW_SPECIFY_OUT_INT_LINE 0x3A, 0x1FFF
#define ISP1_REG_G1_CMDQ_IRQ_CLR00 0xA4, 0x00FF
#define ISP1_REG_G1_CMDQ_IRQ_CLR01 0xA4, 0xFF00
#define ISP1_REG_G1_CMDQ_IRQ_FORCE 0xA2, 0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_FORCE2 0xAA, 0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_MASK 0xA0, 0xFFFF
#define ISP1_REG_G1_CMDQ_IRQ_MASK2 0xA8, 0xFFFF
#define ISP1_REG_P0_HEIGHT_M1 0x62, 0x1FFF
#define ISP1_REG_P0_WIDTH_M1 0x60, 0x1FFF
#define ISP1_REG_P1_HEIGHT_M1 0x66, 0x1FFF
#define ISP1_REG_P1_WIDTH_M1 0x64, 0x1FFF
#define ISP1_REG_P2_AFIFO_X_SIZE_M1 0x48, 0x1FFF
#define ISP1_REG_P2_AFIFO_Y_SIZE_M1 0x4A, 0x1FFF
#define ISP1_REG_P2_P8_MUX_SEL 0x50, 0x0010
#define ISP1_REG_RGBIR_WDMA_EN 0x02, 0x0001
#define ISP1_REG_SRCP0_AFF_SEL 0x20, 0x0007
#define ISP1_REG_SRCP0_VC_SEL 0x20, 0x0300
#define ISP1_REG_SRCP10_AFF_SEL 0x34, 0x0007
#define ISP1_REG_SRCP10_VC_SEL 0x34, 0x0300
#define ISP1_REG_SRCP11_AFF_SEL 0x36, 0x0007
#define ISP1_REG_SRCP11_VC_SEL 0x36, 0x0300
#define ISP1_REG_SRCP12_AFF_SEL 0x38, 0x0007
#define ISP1_REG_SRCP12_VC_SEL 0x38, 0x0300
#define ISP1_REG_SRCP13_AFF_SEL 0x3A, 0x0007
#define ISP1_REG_SRCP13_VC_SEL 0x3A, 0x0300
#define ISP1_REG_SRCP14_AFF_SEL 0x3C, 0x0007
#define ISP1_REG_SRCP14_VC_SEL 0x3C, 0x0300
#define ISP1_REG_SRCP15_AFF_SEL 0x3E, 0x0007
#define ISP1_REG_SRCP15_VC_SEL 0x3E, 0x0300
#define ISP1_REG_SRCP1_AFF_SEL 0x22, 0x0007
#define ISP1_REG_SRCP1_VC_SEL 0x22, 0x0300
#define ISP1_REG_SRCP2_AFF_SEL 0x24, 0x0007
#define ISP1_REG_SRCP2_VC_SEL 0x24, 0x0300
#define ISP1_REG_SRCP3_AFF_SEL 0x26, 0x0007
#define ISP1_REG_SRCP3_VC_SEL 0x26, 0x0300
#define ISP1_REG_SRCP4_AFF_SEL 0x28, 0x0007
#define ISP1_REG_SRCP4_VC_SEL 0x28, 0x0300
#define ISP1_REG_SRCP5_AFF_SEL 0x2A, 0x0007
#define ISP1_REG_SRCP5_VC_SEL 0x2A, 0x0300
#define ISP1_REG_SRCP6_AFF_SEL 0x2C, 0x0007
#define ISP1_REG_SRCP6_VC_SEL 0x2C, 0x0300
#define ISP1_REG_SRCP7_AFF_SEL 0x2E, 0x0007
#define ISP1_REG_SRCP7_VC_SEL 0x2E, 0x0300
#define ISP1_REG_SRCP8_AFF_SEL 0x30, 0x0007
#define ISP1_REG_SRCP8_VC_SEL 0x30, 0x0300
#define ISP1_REG_SRCP9_AFF_SEL 0x32, 0x0007
#define ISP1_REG_SRCP9_VC_SEL 0x32, 0x0300
#define ISP1_REG_UNMASK_4TO1_VS 0x86, 0x0700
#define ISP2_REG_G2_CMDQ_IRQ_CLR00 0xC4, 0x00FF
#define ISP2_REG_G2_CMDQ_IRQ_CLR01 0xC4, 0xFF00
#define ISP2_REG_G2_CMDQ_IRQ_FORCE 0xC2, 0xFFFF
#define ISP2_REG_G2_CMDQ_IRQ_MASK 0xC0, 0xFFFF
#define ISP2_REG_ISP_DOCTOR_EN 0x7E, 0x0001
#define ISP2_REG_LSC_WP_HGATED_EN 0x58, 0x0001
#define ISP2_REG_P0_HEIGHT_M1 0x42, 0x1FFF
#define ISP2_REG_P0_WIDTH_M1 0x40, 0x1FFF
#define ISP2_REG_RDMA_DSP_MODE 0x0A, 0xFFFF
#define LDC_REG_ALPHA 0x08, 0x0FFF
#define LDC_REG_BETA 0x0A, 0x0FFF
#define LDC_REG_CROP_RATIO 0x0E, 0x7FFF
#define LDC_REG_H_LDC_EN 0x00, 0x0001
#define LDC_REG_LEFT_CROP 0x0C, 0x07FF
#define LDC_REG_U0 0x04, 0x7FFF
#define LDC_REG_V0 0x06, 0x7FFF
#define LDC_REG_VALID_FRACTION 0x12, 0x000F
#define LDC_REG_WIDTH_INV 0x10, 0x7FFF
#define LOG_REG_GAMMA16TO12_EN 0x00, 0x0001
#define RGBIR_REG_HIST_BLK_HEIGHT 0x48, 0xFF00
#define RGBIR_REG_HIST_BLK_WIDTH 0x48, 0x00FF
#define RGBIR_REG_HIST_IR_EN 0x00, 0x0010
#define RGBIR_REG_HIST_OFFSETX 0x44, 0x1FFF
#define RGBIR_REG_HIST_OFFSETY 0x46, 0x1FFF
#define RGBIR_REG_IMONITOR_EN 0x00, 0x0020
#define RGBIR_REG_IR_OFFSET_EN 0x00, 0x0008
#define RGBIR_REG_MIU_BASE_ADDR 0x50, 0xFFFF
#define RGBIR_REG_MIU_BASE_ADDR_1 0x42, 0xFFFF
#define RGBIR_REG_MODE4X4 0x00, 0x0002
#define RGBIR_REG_RGBIR_EN 0x00, 0x0001
#define RGBIR_REG_ROI_DIV 0x4E, 0xFFFF
#define RGBIR_REG_ROI_OFFSETX 0x4A, 0x00FF
#define RGBIR_REG_ROI_OFFSETY 0x4A, 0xFF00
#define RGBIR_REG_ROI_SIZEX 0x4C, 0x007F
#define RGBIR_REG_ROI_SIZEY 0x4C, 0xFF00
#define ROT_REG_FRAME_ID_R 0x02, 0x0002
#define ROT_REG_FRAME_ID_W 0x02, 0x0001
#define ROT_REG_ROT_AUTO_MD 0x02, 0x0060
#define ROT_REG_ROT_BASE_ADR_00 0x08, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_00_1 0x0A, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_01 0x0C, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_01_1 0x0E, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_10 0x10, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_10_1 0x12, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_11 0x14, 0xFFFF
#define ROT_REG_ROT_BASE_ADR_11_1 0x16, 0xFFFF
#define ROT_REG_ROT_DATA_DIR 0x00, 0x0300
#define ROT_REG_ROT_DMA_EN 0x00, 0x0001
#define ROT_REG_ROT_MIU_RD_CNT 0x38, 0x03FF
#define ROT_REG_ROT_OFS_R_00 0x1E, 0xFFFF
#define ROT_REG_ROT_OFS_R_01 0x26, 0xFFFF
#define ROT_REG_ROT_OFS_R_10 0x2E, 0xFFFF
#define ROT_REG_ROT_OFS_R_11 0x36, 0xFFFF
#define ROT_REG_ROT_OFS_SIZE_00 0x1A, 0xFFFF
#define ROT_REG_ROT_OFS_SIZE_01 0x22, 0xFFFF
#define ROT_REG_ROT_OFS_SIZE_10 0x2A, 0xFFFF
#define ROT_REG_ROT_OFS_SIZE_11 0x32, 0xFFFF
#define ROT_REG_ROT_OFS_W_00 0x1C, 0xFFFF
#define ROT_REG_ROT_OFS_W_01 0x24, 0xFFFF
#define ROT_REG_ROT_OFS_W_10 0x2C, 0xFFFF
#define ROT_REG_ROT_OFS_W_11 0x34, 0xFFFF
#define ROT_REG_ROT_PITCH_00 0x18, 0xFFFF
#define ROT_REG_ROT_PITCH_01 0x20, 0xFFFF
#define ROT_REG_ROT_PITCH_10 0x28, 0xFFFF
#define ROT_REG_ROT_PITCH_11 0x30, 0xFFFF
#define ROT_REG_ROT_RDMA_HBLK 0x46, 0xFFFF
#define ROT_REG_ROT_RDMA_REQ_NUM 0x42, 0x007F
#define ROT_REG_ROT_RDMA_RREQ_CYCLE 0x44, 0xFFFF
#define ROT_REG_ROT_RDMA_RREQ_RST 0x50, 0x0100
#define ROT_REG_ROT_WDMA_REQ_NUM 0x62, 0x007F
#define ROT_REG_ROT_WDMA_RREQ_RST 0x70, 0x0100
#define ROT_REG_ROT_WDMA_WREQ_CYCLE 0x64, 0xFFFF
#define ROT_REG_ROT_WIDTH_0 0x04, 0xFFFF
#define ROT_REG_ROT_WIDTH_1 0x06, 0xFFFF
#define ROT_REG_SLICE_NUM_M1 0x02, 0x0010
#define SC_LINUX_REG_SC_FRM_W_420_PLANER 0x04, 0x0010
#define SC_LINUX_REG_SC_FRM_W_422TO420_MD 0x04, 0x0008
#define SC_LINUX_REG_SC_FRM_W_422_PACK 0x04, 0x0080
#define SC_LINUX_REG_SC_FRM_W_422_PLANER 0x04, 0x0040
#define SC_LINUX_REG_SC_FRM_W_422_YC_SEP 0x04, 0x0020
#define SC_LINUX_REG_SC_FRM_W_444_A_VALUE 0x06, 0x00FF
#define SC_LINUX_REG_SC_FRM_W_444_PACK 0x06, 0x8000
#define SC_LINUX_REG_SC_FRM_W_444_U_LOCATION 0x06, 0x0C00
#define SC_LINUX_REG_SC_FRM_W_444_V_LOCATION 0x06, 0x3000
#define SC_LINUX_REG_SC_FRM_W_444_Y_LOCATION 0x06, 0x0300
#define SC_LINUX_REG_SC_FRM_W_COMPRESSION_EN 0xC0, 0x8000
#define SC_LINUX_REG_SC_FRM_W_C_FILTER 0x04, 0x0007
#define SC_LINUX_REG_SC_FRM_W_DMA_EN 0x02, 0x8000
#define SC_LINUX_REG_SC_FRM_W_MATCH_V1 0x84, 0xFFFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_ARGB_MODE 0x04, 0x4000
#define SC_LINUX_REG_SC_FRM_W_MDMA_CBS_BRI 0xA2, 0x00FF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A11 0xA6, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A12 0xA8, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A13 0xAA, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A21 0xAC, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A22 0xAE, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A23 0xB0, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A31 0xB2, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A32 0xB4, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A33 0xB6, 0x3FFF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_CB_OFSET8 0xA4, 0x00FF
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_CR_OFSET8 0xA4, 0xFF00
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_EN 0xA0, 0x0001
#define SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_Y_OFSET8 0xA2, 0xFF00
#define SGDMARG_REG_AXITEST_SEL 0x32, 0xFF00
#define SGDMAR_REG_CRC_MODE 0x28, 0x0003
#define SGDMAR_REG_RADDR0 0x0C, 0xFFFF
#define SGDMAR_REG_RADDR0_1 0x0E, 0xFFFF
#define SGDMAR_REG_RADDR1_0 0x10, 0xFFFF
#define SGDMAR_REG_RADDR1_1 0x12, 0xFFFF
#define SGDMAR_REG_RADDR_FIFO_PUSH 0x00, 0x0010
#define SGDMAR_REG_RBASE_CLR 0x00, 0x0008
#define SGDMAR_REG_RDMA_EN 0x00, 0x0001
#define SGDMAR_REG_RDUMMY 0x1A, 0xFFFF
#define SGDMAR_REG_REVENT_CLR 0x20, 0x00FF
#define SGDMAR_REG_REVENT_MASK 0x22, 0x00FF
#define SGDMAR_REG_RFIFOSIZE 0x02, 0x0700
#define SGDMAR_REG_RFIFOSTART 0x02, 0x3000
#define SGDMAR_REG_RFIFO_NUMS 0x02, 0x00C0
#define SGDMAR_REG_RHEIGHT 0x06, 0xFFFF
#define SGDMAR_REG_RING_BUF_LINESM1 0x26, 0xFFFF
#define SGDMAR_REG_RING_BUF_MODE 0x28, 0x0030
#define SGDMAR_REG_RING_HOLDEXT_MODE 0x28, 0x00C0
#define SGDMAR_REG_RING_RENEW 0x00, 0x0080
#define SGDMAR_REG_RPITCH 0x08, 0x7FFF
#define SGDMAR_REG_RQOSTH 0x16, 0x01FF
#define SGDMAR_REG_RREQMAX 0x2C, 0x01FF
#define SGDMAR_REG_RREQTH 0x14, 0x01FF
#define SGDMAR_REG_RREQ_RST 0x00, 0x0004
#define SGDMAR_REG_RSIZE 0x14, 0x7000
#define SGDMAR_REG_RSTATUS_CLR 0x00, 0x0020
#define SGDMAR_REG_RWIDTH 0x04, 0x1FFF
#define SGDMAR_REG_RWIDTH_PIXELS 0x0A, 0xFFFF
#define SGDMAR_REG_SWRST_AXI 0x00, 0x2000
#define SGDMAR_REG_SWRST_ENG 0x00, 0x1000
#define SGDMAR_REG_SWRST_GLUE 0x00, 0x8000
#define SGDMAR_REG_SWRST_TOP 0x00, 0x4000
#define SGDMAR_REG_TRIGGER 0x00, 0x0100
#define SGDMAR_REG_TRIGGER_MD 0x00, 0x0C00
#define SGDMAWG_REG_AXITEST_SEL 0x32, 0xFF00
#define SGDMAW_REG_CRC_MODE 0x28, 0x0003
#define SGDMAW_REG_RING_BUF_LINESM1 0x26, 0xFFFF
#define SGDMAW_REG_RING_BUF_MODE 0x28, 0x0030
#define SGDMAW_REG_RING_HOLDEXT_MODE 0x28, 0x00C0
#define SGDMAW_REG_RING_RENEW 0x00, 0x0080
#define SGDMAW_REG_SWRST_AXI 0x00, 0x2000
#define SGDMAW_REG_SWRST_ENG 0x00, 0x1000
#define SGDMAW_REG_SWRST_GLUE 0x00, 0x8000
#define SGDMAW_REG_SWRST_TOP 0x00, 0x4000
#define SGDMAW_REG_TRIGGER 0x00, 0x0100
#define SGDMAW_REG_TRIGGER_MD 0x00, 0x0C00
#define SGDMAW_REG_WADDR0 0x0C, 0xFFFF
#define SGDMAW_REG_WADDR0_1 0x0E, 0xFFFF
#define SGDMAW_REG_WADDR1_0 0x10, 0xFFFF
#define SGDMAW_REG_WADDR1_1 0x12, 0xFFFF
#define SGDMAW_REG_WADDR_FIFO_PUSH 0x00, 0x0010
#define SGDMAW_REG_WBASE_CLR 0x00, 0x0008
#define SGDMAW_REG_WDMA_EN 0x00, 0x0001
#define SGDMAW_REG_WEVENT_CLR 0x20, 0x00FF
#define SGDMAW_REG_WEVENT_MASK 0x22, 0x00FF
#define SGDMAW_REG_WFIFOSIZE 0x02, 0x0700
#define SGDMAW_REG_WFIFOSTART 0x02, 0x3000
#define SGDMAW_REG_WFIFO_MODE 0x02, 0x0030
#define SGDMAW_REG_WFIFO_NUMS 0x02, 0x00C0
#define SGDMAW_REG_WHEIGHT 0x06, 0xFFFF
#define SGDMAW_REG_WIRQLINEX 0x2A, 0xFFFF
#define SGDMAW_REG_WPITCH 0x08, 0x7FFF
#define SGDMAW_REG_WQOSTH 0x16, 0x01FF
#define SGDMAW_REG_WREQMAX 0x2C, 0x01FF
#define SGDMAW_REG_WREQTH 0x14, 0x01FF
#define SGDMAW_REG_WREQ_RST 0x00, 0x0004
#define SGDMAW_REG_WSIZE 0x14, 0x7000
#define SGDMAW_REG_WSKIP 0x08, 0x8000
#define SGDMAW_REG_WSTATUS_CLR 0x00, 0x0020
#define SGDMAW_REG_WWIDTH 0x04, 0x1FFF
#define SGDMAW_REG_WWIDTH_PIXELS 0x0A, 0xFFFF
#define STA_REG_AE_ACC_SFT 0x7C, 0x000F
#define STA_REG_AE_BLKSIZE_X_M1 0x60, 0x007F
#define STA_REG_AE_BLKSIZE_Y_M1 0x62, 0x007F
#define STA_REG_AE_BLK_H_OFFSET 0x68, 0x0FFF
#define STA_REG_AE_BLK_V_OFFSET 0x6A, 0x0FFF
#define STA_REG_AE_DIV_A_M1 0x70, 0xFFFF
#define STA_REG_AE_DIV_B_M1 0x72, 0xFFFF
#define STA_REG_AE_DIV_C_M1 0x74, 0xFFFF
#define STA_REG_AE_DIV_D_M1 0x76, 0xFFFF
#define STA_REG_AE_DIV_E_M1 0x78, 0xFFFF
#define STA_REG_AE_DIV_F_M1 0x7A, 0xFFFF
#define STA_REG_AE_INT_ROW_NUM 0x2C, 0x007F
#define STA_REG_AE_INT_ROW_NUM_MSK 0x2C, 0x001F
#define STA_REG_AE_STATIS_BASE 0x10, 0xFFFF
#define STA_REG_AE_STATIS_BASE_1 0x12, 0xFFFF
#define STA_REG_AWB_BLKNUM_X_M1 0x84, 0x007F
#define STA_REG_AWB_BLKNUM_Y_M1 0x86, 0x007F
#define STA_REG_AWB_BLKSIZE_X_M1 0x80, 0x03FF
#define STA_REG_AWB_BLKSIZE_Y_M1 0x82, 0x03FF
#define STA_REG_AWB_BLK_H_OFFSET 0x88, 0x0FFF
#define STA_REG_AWB_BLK_VALID_X_M1 0x90, 0x03FF
#define STA_REG_AWB_BLK_VALID_Y_M1 0x92, 0x03FF
#define STA_REG_AWB_BLK_V_OFFSET 0x8A, 0x0FFF
#define STA_REG_AWB_DIV_A_M1 0xA0, 0xFFFF
#define STA_REG_AWB_DIV_B_M1 0xA2, 0xFFFF
#define STA_REG_AWB_DIV_C_M1 0xA4, 0xFFFF
#define STA_REG_AWB_DIV_D_M1 0xA6, 0xFFFF
#define STA_REG_AWB_DIV_E_M1 0xA8, 0xFFFF
#define STA_REG_AWB_DIV_F_M1 0xAA, 0xFFFF
#define STA_REG_AWB_STATIS_BASE 0x14, 0xFFFF
#define STA_REG_AWB_STATIS_BASE_1 0x16, 0xFFFF
#define STA_REG_HISTO_ACC_SFT 0xFC, 0x000F
#define STA_REG_HISTO_BLKNUM_X_M1 0xC6, 0x007F
#define STA_REG_HISTO_BLKNUM_Y_M1 0xC8, 0x007F
#define STA_REG_HISTO_BLKSIZE_X_M1 0xC2, 0x03FF
#define STA_REG_HISTO_BLKSIZE_Y_M1 0xC4, 0x03FF
#define STA_REG_HISTO_BLK_H_OFFSET 0xCA, 0x0FFF
#define STA_REG_HISTO_BLK_V_OFFSET 0xCC, 0x0FFF
#define STA_REG_HISTO_DIV_A_M1 0xF0, 0xFFFF
#define STA_REG_HISTO_DIV_B_M1 0xF2, 0xFFFF
#define STA_REG_HISTO_DIV_C_M1 0xF4, 0xFFFF
#define STA_REG_HISTO_DIV_D_M1 0xF6, 0xFFFF
#define STA_REG_HISTO_DIV_E_M1 0xF8, 0xFFFF
#define STA_REG_HISTO_DIV_F_M1 0xFA, 0xFFFF
#define STA_REG_HISTO_ROI_0_MODE 0xC0, 0x0003
#define STA_REG_HISTO_ROI_0_MODE_MSK 0xC0, 0x0001
#define STA_REG_HISTO_ROI_1_MODE_MSK 0xC0, 0x0010
#define STA_REG_HISTO_STATIS_BASE 0x18, 0xFFFF
#define STA_REG_HISTO_STATIS_BASE_1 0x1A, 0xFFFF
#define STA_REG_HISTO_STAWIN_X_OFFSET_0 0xD2, 0x007F
#define STA_REG_HISTO_STAWIN_X_OFFSET_1 0xDA, 0x007F
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_0 0xD4, 0x007F
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_1 0xDC, 0x007F
#define STA_REG_HISTO_STAWIN_Y_OFFSET_0 0xD6, 0x007F
#define STA_REG_HISTO_STAWIN_Y_OFFSET_1 0xDE, 0x007F
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_0 0xD8, 0x007F
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_1 0xE0, 0x007F
#define STA_REG_HISTO_WIN0_EN 0x04, 0x0100
#define STA_REG_HISTO_WIN1_EN 0x04, 0x1000
#define STA_REG_ISP_AE_IN_MODE 0x06, 0x000F
#define STA_REG_ISP_AWB_IN_MODE 0x08, 0x000F
#define STA_REG_ISP_HISTO_IN_MODE 0x0A, 0x000F
#define STA_REG_ISP_STATIS_AE_EN 0x04, 0x0001
#define STA_REG_ISP_STATIS_AWB_EN 0x04, 0x0010
#define STA_REG_ISP_STATIS_SEG0_EN 0x00, 0x0001
#define STA_REG_ISP_STATIS_SEG1_P0_EN 0x00, 0x0010
#define STA_REG_ISP_STATIS_SEG1_P1_EN 0x00, 0x0100
#define STA_REG_ISP_STATIS_SEG2_EN 0x00, 0x1000
#define STA_REG_STATIS_SEG0_ONCE_TRIG 0x02, 0x0001
#define STA_REG_STATIS_SEG1_P0_ONCE_TRIG 0x02, 0x0010
#define STA_REG_STATIS_SEG1_P1_ONCE_TRIG 0x02, 0x0100
#define STA_REG_STATIS_SEG2_ONCE_TRIG 0x02, 0x1000
#define TNR_REG_60_0 0x60, 0x0001
#define TNR_REG_60_1 0x60, 0x0002
#define TNR_REG_60_2 0x60, 0x0004
#define TNR_REG_60_4 0x60, 0x0010
#define TNR_REG_60_5 0x60, 0x0020
#define TNR_REG_90_0 0x90, 0x0003
#define TNR_REG_90_15 0x90, 0x8000
#define TNR_REG_DE_EG_PMIN_SWING_ROUNDER_EN 0xB0, 0x0008
#define TNR_REG_DE_SWING_ROUNDER_SEL 0xB0, 0x0040
#define TNR_REG_DPCM_SWING_ROUNDER_EN 0xAA, 0x0040
#define TNR_REG_EG_PMIN_SWING_ROUNDER_EN 0xAA, 0x0400
#define TNR_REG_EG_STEPSIZE_SWING_ROUNDER_EN 0xAA, 0x0800
#define TNR_REG_EN_SWING_AUTO_EN 0xA0, 0x0040
#define TNR_REG_TNR_420TO422_MODE 0x00, 0x0020
#define TNR_REG_TNR_COMP_EN 0x00, 0x0004
#define TNR_REG_TNR_COMP_MODE 0x60, 0x0008
#define TNR_REG_TNR_EE_BLENDING_EN 0x00, 0x0002
#define TNR_REG_TNR_EN 0x00, 0x0001
#define TNR_REG_TNR_REF_FMT 0x00, 0x0010
#define TNR_REG_TNR_TR_ROUNDER 0x30, 0x00FF
#define TNR_REG_TNR_TR_SWING_AUTO_EN 0x30, 0x8000
#define WDR0_REG_WDR_FRAME_1ST_EN 0x00, 0x0040
#define WDR0_REG_WDR_TRUNC_EN 0x00, 0x0200
#define WDR1_REG_FC_0 0xFC, 0xFFFF
#define WDR1_REG_FE_0 0xFE, 0xFFFF
#define WDR1_REG_WDR_BG1_SIGMA_0_11_MSK 0x00, 0x0800
#define WDR1_REG_WDR_BG1_SIGMA_0_5_MSK 0x00, 0x0020
#define WDR1_REG_WDR_BG1_SIGMA_0_MSK 0x00, 0x0001
#define WDR1_REG_WDR_FRAME_1ST_EN 0x00, 0x0200
#define XVR_REG_ISP_SW_WDMA0_RSTZ 0xC0, 0x0001
#define XVR_REG_ISP_SW_WDMA1_RSTZ 0xC2, 0x0001
#define YUV_REG_CROP_EN 0xA0, 0x0001
#define YUV_REG_CROP_HSIZE_M1 0xA4, 0x1FFF
#define YUV_REG_CROP_H_ST 0xA2, 0x1FFF
#define YUV_REG_CROP_TYPE 0xA0, 0x0006
#define YUV_REG_CROP_VSIZE_M1 0xA8, 0x1FFF
#define YUV_REG_CROP_V_ST 0xA6, 0x1FFF
#define YUV_REG_YUVDMA420_SEL 0x20, 0x0400

u8 g_u8WdrEnable = 1;

u32 g_u32IspHalRotHblk;

u32 g_u32IspRstDelay = 2;

u32 g_u32IspHalTnrDscRingLines = 16;

u32 g_u32IspHalLogFlag;

static IspCmdqIf_t *g_pIspHalCmdqBak;


u32 g_u32IspWdrBg1Xnum;

u32 g_u32IspWdrBg1Ynum;

u32 g_u32IspWdrBg2Ly2S;

u32 g_u32IspWdrBg2Ly3S;

static unsigned int g_uIspDnrBnRatio = 1;

u64 g_u64FrameClockTotalCosted;

static IspAfFilterAttr_t g_stAfFilterAttrInit = {
    .iir1_a0 = 37,
    .iir1_a2 = 549,
    .iir1_b1 = 0x3ac0,
    .iir1_b2 = 3136,
    .iir1_1st_high_clip = 1023,
    .iir1_2nd_high_clip = 1023,
    .iir2_a0 = 19,
    .iir2_a2 = 531,
    .iir2_b1 = 0x3e80,
    .iir2_b2 = 3776,
    .iir2_1st_high_clip = 1023,
    .iir2_2nd_high_clip = 1023,
    .iir1_e1_en = 1,
    .iir1_e1_a0 = 37,
    .iir1_e1_a2 = 549,
    .iir1_e1_b1 = 1600,
    .iir1_e1_b2 = 1792,
    .iir1_e2_en = 1,
    .iir1_e2_a0 = 32,
    .iir1_e2_a2 = 544,
    .iir1_e2_b1 = 0x2a40,
    .iir2_e1_en = 1,
    .iir2_e1_a0 = 19,
    .iir2_e1_a2 = 531,
    .iir2_e1_b1 = 0x3240,
    .iir2_e1_b2 = 2304,
    .iir2_e2_en = 1,
    .iir2_e2_a0 = 17,
    .iir2_e2_a2 = 529,
    .iir2_e2_b1 = 0x36c0,
    .iir2_e2_b2 = 1920,
};

static IspAfFilterSq_t g_stAfFilterSqInit = {
    .u16SobelYThd = 1023,
    .bIIRSquareAccEn = 1,
    .u8AFTbl1X = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
    .u16AFTbl1Y = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 0x11ff, 0x187f, 0x1c1f, 0x1fff},
    .u8AFTbl2X = {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6},
    .u16AFTbl2Y = {0, 32, 288, 800, 1152, 1568, 2048, 3200, 3872, 0x11ff, 0x187f, 0x1c1f, 0x1fff},
};

static IspAfFirFilter_t g_stAfFirFilterInit = {.fir_b0 = 63, .fir_b1 = 2, .fir_b2 = 63};

static IspAfYMap_t g_stAfYMapInit = {.ymap_x = {4, 4, 4, 4, 6, 7, 8, 9}, .ymap_y = {0, 72, 135, 183, 222, 340, 501, 722, 1023}};

static IspAfLdg_t g_stAfLdgInit = {
    .iir_curve_x = {0, 300, 1023, 1023, 1023, 1023},
    .iir_curve_y = {255, 255, 40, 40, 40, 40},
    .fir_curve_x = {0, 300, 1023, 1023, 1023, 1023},
    .fir_curve_y = {255, 255, 40, 40, 40, 40},
};

static int _TwosComplementToInt(int in, int in_bit, int out_bit);
static int _IntToTwosComplement(int in, int in_bit, int out_bit);
static u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit);
static void _HalIspCmdqSwitchForce(HAL_ISP_HANDLE hnd, MS_BOOL bForceRiu);
void ISP_WDRSetWdrGlobalSize(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height);
void check_qp_for_overflow(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup);
void dump_dsc(dsc_cfg_t *dsc_cfg);
MS_BOOL HalIspCheckRotationCapability(IspRotationType_e eRotDirection);
int ceil_log2(int val);
MS_BOOL HalIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth);
void IspHalDbgWdrSetParam(u32 uBg1X, u32 uBg1Y, u32 uBg2Ly2S, u32 uBg3Ly3S);
int HalIspMcgGateCtrl(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bGating);
int HalIspMcgMoudleClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bEn);
int HalIspMcgWdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn);
int HalIspMcgRdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn);
int HalIspRdmaEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspRdmaAuto(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 nIsAutoMode);
int HalIspRdmaSwTrig(HAL_ISP_HANDLE hnd, IspDmaId_e id);
int HalIspRdmaReqThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspRdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num);
int HalIspRdmaBaseAddr(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);
int HalIspGenericRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile iford_reg_sgrgrp *pGrpHandle, volatile iford_reg_sgrdma *pChnHandle);
int HalIspRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag);
int HalIspRdmaDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int HalIspRdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);
int HalIspRdma0Y2BEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRdma0Y2BDiEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRdma0Y2BSwapYC(HAL_ISP_HANDLE hnd, MS_BOOL bYcSwap);
int HalIspRdma0Y2BSwapUV(HAL_ISP_HANDLE hnd, MS_BOOL bUvSwap);
int HalIspRdma0Y2B422to444Mode(HAL_ISP_HANDLE hnd, YUV422_TO_444_MODE eMode);
int HalIspRdmaBypassDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspRdmaEnableDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspRdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id);
int HalIspRdmaSetCrcMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, MHalCrcMode_e eCrcMode);
int HalIspDmaFetchRingBufferEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspWdmaAuto(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 nIsAutoMode);
int HalIspWdmaSwTrig(HAL_ISP_HANDLE hnd, IspDmaId_e id);
int HalIspWdmaSetHighPri(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspWdmaReqThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspWdmaReqHighPriThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspWdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num);
int HalIspWdmaStatusClear(HAL_ISP_HANDLE hnd, IspDmaId_e id);
int HalIspWdmaBaseAddr(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);
int HalIspWdmaDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int HalIspDmaRingBufferEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspDmaSetRingBufferSize(HAL_ISP_HANDLE hnd, IspDmaId_e id, int size);
int HalIspWdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);
int HalIspWdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id);
int HalIspGenericWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile iford_reg_sgwgrp *pGrpHandle, volatile iford_reg_sgwdma *pChnHandle);
int HalIspWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag);
int HalIspWdmaSetLineCnt(HAL_ISP_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);
int HalIspDmaFbcEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspDmaFbdEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspWdmaFifoConfig(HAL_ISP_HANDLE hnd, MS_BOOL bHdrRtMode);
int HalIspDmaFbcVsyncSelection(HAL_ISP_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection);
int HalIspDmaFbdFrameWidth(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width);
int HalIspDmaDbfEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn);
MS_BOOL HalIspIsExtWdmaEnable(HAL_ISP_HANDLE hnd);
u16 HalIspExtWdmaGetLineCnt(HAL_ISP_HANDLE hnd);
int HalIspExtWdmaEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);
int HalIspExtWdmaReset(HAL_ISP_HANDLE hnd, u32 eResetFlag);
int HalIspExtWdmaMiuConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIspExtWdmaGetDomainInfo(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnYUV_Mode);
int HalIspExtWdmaSetModeConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIspExtWdmaGetDomainSize(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnY_Size, unsigned int *pnC_Size, unsigned int *pnV_Size);
int HalIspExtWdmaSetBaseAddr(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetSize(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetCrop(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaFifoPush(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetCrcMode(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaActConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspSetSegEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspSegRawFetchMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u32 nEn);
int HalIspSetSegWidthHeight(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u16 width, u16 height);
int HalIspSetSegBayerFmt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, SEN_BAYER bayer);
int HalIspSetSegRGBIRFmt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, SEN_RGBIR RGBIR_ID);
int HalIspSetSegOutputLineCountInt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, volatile u32 Line);
int HalIspSegExtWdmaEnable(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspSegExtWdmaSetPitch(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, int width, int height, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt);
int HalIspSegExtWdmaRawStoreEnable(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, u16 nEn);
int HalIspSegExtWdmaDataMode(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt);
int HalIspSegExtWdmaHdrOutDataMode(HAL_ISP_HANDLE hnd, ISP_HDROUT_DATA_MODE eDataMode);
int HalIspSegExtWdmaAuto(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable);
int HalIspSegExtWdmaStatusClear(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id);
int HalIspSegExtWdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, u16 frame_index_mode);
int HalIspSegExtWdmaBaseAddr(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, ss_miu_addr_t addr);
int HalIspSegExtWdmaSetLineCnt(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, unsigned int iline_cnt);
int HalIspSegExtWdmaSwTrig(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id);
int HalIspSegExtWdmaConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspSegExtRdmaEnable(HAL_ISP_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspSegExtRdmaSetPitch(HAL_ISP_HANDLE hnd, ISP_SEG_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch);
int HalIspSegExtRdmaDataMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, ISP_DATAPRECISION prec);
int HalIspSegExtRdmaAuto(HAL_ISP_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable);
int HalIspSegExtRdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u16 frame_index_mode);
int HalIspSegExtRdmaBaseAddr(HAL_ISP_HANDLE hnd, EXTRDMA_PATH eNode, ss_miu_addr_t addr);
int HalIspSegExtRdmaSwTrig(HAL_ISP_HANDLE hnd, EXTRDMA_PATH eNode);
int HalIspSegExtRdmaConfig(HAL_ISP_HANDLE hnd, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg);
int HalIspSenDataType(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE_e type);
int HalIspSenDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt);
int HalIspSenFmtConv(HAL_ISP_HANDLE hnd, SEN_FMT_CONV_MODE_e method);
int HalIspSenBayerFmt(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer);
int HalIspSenRgbirFmt(HAL_ISP_HANDLE hnd, SEN_RGBIR RGBIR_ID);
int HalIspSenYcOrder(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER_e order);
int HalIspGetYuvPipeId(void);
int HalIspIcpAckTieEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e eIspPipe, MS_BOOL enable);
int HalIspLdcAckTieEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable);
int HalIspInsideLdcSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bIsEnable);
int HalIspInsideLdcGetInfoSize(HAL_ISP_HANDLE hnd, u32 *u32Size);
int HalIspInsideLdcSetSize(HAL_ISP_HANDLE hnd, IspInsideLdcInfo_t stIspLdcInfo);
int HalIspInsideLdcSetParam(HAL_ISP_HANDLE hnd, IspInsideLdcParam_t stParam);
int HalIspInsideLdcSetCrop(HAL_ISP_HANDLE hnd, IspInsideLdcInfo_t stIspLdcInfo);
int HalIspIqEnable(HAL_ISP_HANDLE hnd, ISP_IQ_BLK blk, u8 enable);
int HalIspEnableIsp(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspSwReset(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspIrqResetSwIf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
void HalIspDscReset(HAL_ISP_HANDLE hnd, u32 eResetFlag);
void _HalIspForceSetMaskAfifo(HAL_ISP_HANDLE hnd, u32 nAfifoId, u32 bMask);
void _HalIspCheckRstSgdma(HAL_ISP_HANDLE hnd, u32 nMode, u32 module);
int HalIspWdmaSwReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspDma420SwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRotationSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRotationReset(HAL_ISP_HANDLE hnd, u32 eResetFlag);
int HalIspTnrSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspEnableDblBuf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspIsp2SclEnable(HAL_ISP_HANDLE hnd, u8 enable);
int HalIspIsp12SclEnable(HAL_ISP_HANDLE hnd, u8 enable);
int HalIspDpcClkEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspWdrClkEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspInterfaceClkEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspAeSetIntBlockRowNum(HAL_ISP_HANDLE hnd, volatile u32 u4Num);
int HalIspAeSetDgainP0(HAL_ISP_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);
int HalIspAeSetDgainP1(HAL_ISP_HANDLE hnd, int enable, int dgain);
int HalIspAeSetDgainP2(HAL_ISP_HANDLE hnd, int enable, int dgain);
int HalIspAeSetDgainPost(HAL_ISP_HANDLE hnd, int enable, int dgain);
int HalIspAeStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspAeSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT_e eSource);
int HalIspAeSetWin(HAL_ISP_HANDLE hnd, ISP_AE_WIN win);
int HalIspAeSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspAwbStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspAwbGetStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL *penable);
int HalIspAeAwbStatsMode(HAL_ISP_HANDLE hnd, ISP_AEAWB_STATS_MODE_e mode);
int HalIspAwbSetWin(HAL_ISP_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);
int HalIspAwbSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource);
int HalIspAwbGetSourceSelect(HAL_ISP_HANDLE hnd, ISP_AWB_SOURCE_SELECT_e *peSource);
int HalIspAwbSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspAfStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspAfSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT_e eSource);
int HalIspAfGetSourceSelect(HAL_ISP_HANDLE hnd, u8 *eSource);
int HalIspAfSetRoiMode(HAL_ISP_HANDLE hnd, HAL_ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);
int HalIspAfGetRoiMode(HAL_ISP_HANDLE hnd, volatile HAL_ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number);
int HalIspAfSetBnr(HAL_ISP_HANDLE hnd, const IspAfBnr_t *pData);
int HalIspAfGetBnr(HAL_ISP_HANDLE hnd, volatile IspAfBnr_t *pData);
int HalIspAfSetYParam(HAL_ISP_HANDLE hnd, u8 r, u8 g, u8 b);
int HalIspAfGetYParam(HAL_ISP_HANDLE hnd, u8 *r, u8 *g, u8 *b);
int HalIspAfSetPreFilter(HAL_ISP_HANDLE hnd, const IspAfPreFilter_t *pData);
int HalIspAfGetPreFilter(HAL_ISP_HANDLE hnd, volatile IspAfPreFilter_t *pData);
int HalIspAfSetFirFilter(HAL_ISP_HANDLE hnd, const IspAfFirFilter_t *pData);
int HalIspAfGetFirFilter(HAL_ISP_HANDLE hnd, volatile IspAfFirFilter_t *pData);
int HalIspAfSetYMap(HAL_ISP_HANDLE hnd, const IspAfYMap_t *pData);
int HalIspAfGetYMap(HAL_ISP_HANDLE hnd, volatile IspAfYMap_t *pData);
int HalIspAfSetLdg(HAL_ISP_HANDLE hnd, const IspAfLdg_t *pData);
int HalIspAfGetLdg(HAL_ISP_HANDLE hnd, volatile IspAfLdg_t *pData);
int HalIspAfSetPeakMode(HAL_ISP_HANDLE hnd, const IspAfPeakMode_t *pData);
int HalIspAfGetPeakMode(HAL_ISP_HANDLE hnd, volatile IspAfPeakMode_t *pData);
int HalIspAfSetGMode(HAL_ISP_HANDLE hnd, const IspAfGMode_t *pData);
int HalIspAfGetGMode(HAL_ISP_HANDLE hnd, volatile IspAfGMode_t *pData);
int HalIspAfGetNumWins(HAL_ISP_HANDLE hnd, volatile int *num);
int HalIspAfSetWins(HAL_ISP_HANDLE hnd, ISP_AF_WIN win, int idx, u8 af_src, u8 gmode_en);
int HalIspAfGetWins(HAL_ISP_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);
int HalIspAfSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspAfSetFilterAttr(HAL_ISP_HANDLE hnd, const IspAfFilterAttr_t *paf_filter_attr);
int HalIspAfGetFilterAttr(HAL_ISP_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr);
int HalIspAfSetFilterSq(HAL_ISP_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq);
int HalIspAfGetFilterSq(HAL_ISP_HANDLE hnd, volatile IspAfFilterSq_t *paf_filtersq);
int HalIspHistoStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, int idx);
int HalIspHistoSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT_e eSource);
int HalIspHistoGetStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL *penable, int idx);
int HalIspHistoGetSourceSelect(HAL_ISP_HANDLE hnd, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx);
int HalIspHistoSetAttr(HAL_ISP_HANDLE hnd, ISP_HISTO_ATTR *attr);
int HalIspHistoSetWins(HAL_ISP_HANDLE hnd, ISP_HISTO_WIN *win, int idx);
int HalIspHistoGetWins(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);
int HalIspHistoSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspRgbirStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRgbirSetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win);
int HalIspRgbirSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspRgbirSetMonitorEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspLatchMode(HAL_ISP_HANDLE hnd, MS_BOOL enable);
u16 HalIspGetFifoMaxValid(HAL_ISP_HANDLE hnd, IspDmaId_e id);
int HalIspSetIspOutputLineCountInt(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line);
int HalIspSetLineCountInt0(HAL_ISP_HANDLE hnd, u32 Line);
int HalIspSetHdrBufLineCountY(HAL_ISP_HANDLE hnd, u32 Line);
int HalIspSetHdrCoreLineCountY(HAL_ISP_HANDLE hnd, u32 Line);
u32 HalIspGetDbgOut(HAL_ISP_HANDLE hnd, u32 mode, u32 mux);
u32 HalIspGetDbgOutLineCnt(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbgOutPixelCnt(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbgInputPixelCnt(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbgInputLineCnt(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbgSclAck(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbgRotBaseAddr(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbg3dnrRingIndex(HAL_ISP_HANDLE hnd);
u32 HalIspGetDbgMiscDone(HAL_ISP_HANDLE hnd);
MS_BOOL HalIspIsFrameMode(HAL_ISP_HANDLE hnd);
int HalIspWdmaEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspIrWdmaPathEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspRawStoreMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);
int HalIspRawFetchMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode);
int HalIsp4PixelDataPakAtMsbToWdma(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);
int HalIspGamma16to12Enable(HAL_ISP_HANDLE hnd, u32 id, MS_BOOL enable);
int HalIspHdrEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRdmaMiuSel(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel);
int HalIspRdmaBaseAddrEx(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);
int HalIspRdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int HalIspRdmaVsyncFromLineOrExt(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num);
int HalIspRdmaAutoTriggerModeSelect(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel);
int HalIspWdmaMiuSel(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);
int HalIspWdmaBaseAddrEx(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);
int HalIspWdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int HalIspWdmaGenVsyncLineToRdma(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 vsync_line);
int HalIspInputImageResolution(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height);
u16 ISP_DNR_ConvertBpp(Isp3dnrCompressLevel_e eDnrCompressLevel);
u16 _ISP_DNR_CalRefReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width);
u16 _ISP_DNR_CalHistReqNum(IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width);
int HalIspDnrPreHistDsSelect(HAL_ISP_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width);
int HalIspDnrSetRdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);
int HalIspDnrSetWdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);
int HalIspDnrSetInputImageResolution(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height);
int HalIspDnrSetBayerFmt(HAL_ISP_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer);
int HalIspDnrSetHistoryFrameAddress(HAL_ISP_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t u32Buffer);
int HalIspDnrSetReferenceFrameAddress(HAL_ISP_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);
int HalIspDnrTrigger1stFrame(HAL_ISP_HANDLE hnd, u32 dnr_engine);
int HalIspDnrAfter1stFrame(HAL_ISP_HANDLE hnd, u32 dnr_engine, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr);
int HalIspDnrEngineClockEnable(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int HalIspDnrEngineEnable(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int HalIspDnrEngineSwReset(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL reset);
int HalIspDnrReadIqNoiseEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);
int HalIspHdrReadDynamicAlignEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);
int HalIspDnrRdmaMiuSel(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel);
int HalIspDnrWdmaMiuSel(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel);
int HalIspDnrCompressBitDepth(HAL_ISP_HANDLE hnd, u32 dnr_engine, Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width);
int HalIspDnrDataArrangeMode(HAL_ISP_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);
u32 HalIsp3dnrGetRefBufSizeByLevel(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel);
u32 HalIsp3dnrGetRefBufSize(u32 nWidth, u32 nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth);
u32 HalIsp3dnrGetHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS);
int HalIsp3dnrPvEnable(HAL_ISP_HANDLE hnd);
int HalIsp3dnrManualSwingRounderEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn);
int HalIsp3dnrAutoSwingRounderEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn);
int HalIspDnrSetCompressRounder(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e dnr_comp_level, IspDnrCompRounder_e eRounderSwingEn, u8 u8Rounder);
IspDNRBitDepth_e ISP_TNR_ConvertBitDepth(Isp3dnrCompressLevel_e eDnrCompressLevel);
u16 ISP_TNR_ConvertYuvFmt(Isp3dnrCompressLevel_e eDnrCompressLevel);
u16 _ISP_TNR_CalReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width);
int HalIspTnrRingGetDataFramePitch(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel);
int HalIspTnrRingGetDataFrameHeight(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel);
u32 HalIspTnrRingGetExtHeight(void);
u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel);
int HalIspTnrSetFrameAddress(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);
int HalIspTnrRingRdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);
int HalIspTnrRingRdmaSetConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32CurAddr, u32 u32RingHeightTotal, u32 u32RingHeightCur, u32 u32DataFramePitch, Isp3dnrCompressLevel_e eDnrCompressLevel);
int HalIspTnrRdmaSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);
int HalIspTnrSetRdmaConfig(HAL_ISP_HANDLE hnd, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);
int HalIspTnrRingWdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);
int HalIspTnrRingWdmaSetConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32CurAddr, u32 u32RingHeightTotal, u32 u32RingHeightCur, u32 u32DataFramePitch, Isp3dnrCompressLevel_e eDnrCompressLevel);
int HalIspTnrWdmaSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);
int HalIspTnrSetWdmaConfig(HAL_ISP_HANDLE hnd, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);
int HalIspTnrEngineConfig(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);
int HalIspTnrEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn);
int HalIspTnrEngineReset(HAL_ISP_HANDLE hnd, u32 eResetFlag);
int HalIspDnrEngineReset(HAL_ISP_HANDLE hnd, u32 u32DnrEngine, u32 eResetFlag);
void HalIspIrqResetIp(HAL_ISP_HANDLE hnd, u32 nResetIpFlag);
int HalIspDeinitSwIfWdma(HAL_ISP_HANDLE hnd);
int HalIspTnrEngineUpdate(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);
int HalIspImiEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn, ss_miu_addr_t nMiuAddr);
int HalIspImiReservedSize(void);
int HalIspImiGetWidthLimit(void);
int HalIspRotEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRotEngineSwReset(HAL_ISP_HANDLE hnd, MS_BOOL reset);
int HalIspRotRdmaEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRotSetRdmaRingMode(HAL_ISP_HANDLE hnd, MS_BOOL enable, u8 u8BufNum);
int HalIspRotBitDepth(HAL_ISP_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width);
int HalIspRotSetRdmaBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pu32AddrBase, MS_BOOL bRingEn);
int HalIspRotRdmaHBlanking(HAL_ISP_HANDLE hnd, u16 u16HBlanking);
int HalIspRotSetFramePeriod(u32 nDevId, HAL_ISP_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);
int HalIspRotGetInputImageResolution(HAL_ISP_HANDLE hnd, u16 *u16Width, u16 *u16Height);
int HalIspRotRdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum);
int HalIspRotRdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle);
u16 HalIspRotGetOutputLineCnt(HAL_ISP_HANDLE hnd);
MS_BOOL _HalIspRotIsRotType(IspRotationType_e eRotDirection);
int HalIspRotConfig(HAL_ISP_HANDLE hnd, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);
int HalIspRotDmaMiuReqParam(HAL_ISP_HANDLE hnd);
MS_BOOL HalIspRotEngineMode(IspRotationType_e eRotDirection);
int HalIspRotDirection(HAL_ISP_HANDLE hnd, IspRotationType_e eRotDirection);
u32 HalIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);
void HalIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);
int HalIspMotionEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspMotionSetBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn);
int HalIspMotionWdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum);
int HalIspMotionWdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle);
int HalIspMotionRdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum);
int HalIspMotionRdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle);
u32 HalIspMotionCalRefBufSize(u32 nWidth, u32 nHeight);
int HalIspNeSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr);
MS_BOOL HalIspNeIsSupported(void);
u32 HalIspNeCalRefBufSize(void);
int HalIspNeEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
u32 HalIspWdrGetBigBufSize(void);
u32 HalIspWdrGetSmallLv2BufSize(void);
u32 HalIspWdrGetSmallLv3BufSize(void);
u32 HalIspWdrGetSmallBufSize(void);
int HalIspWdrReset(HAL_ISP_HANDLE hnd, u32 eResetFlag);
void HalIspWdrSetBigBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer);
void HalIspWdrSetSmallBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer);
void HalIspWdrSetMloadBuffer(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer);
void HalIspWdrSetLocalSizeEX(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
int HalIspWdrMultipleFrameEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable);
int HalIspWdrTrigger1stFrame(HAL_ISP_HANDLE hnd);
int HalIspWdrSetWdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);
int HalIspWdrSetRdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);
void HalIspSaveDebugValue(HAL_ISP_HANDLE hnd, u16 value);
int HalIspWriteRegWithBankAddr(ss_miu_addr_t u32BankAddr, u16 u16Value);
u16 HalIspReadRegWithBankAddr(ss_miu_addr_t u32BankAddr);
unsigned int HalIspVifGetHdrChOffset(void);
unsigned int HalIspVifGetSensorMask(HAL_ISP_HANDLE hnd);
MS_BOOL HalIspVifSensorMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff);
MS_BOOL HalIspTnrIsEnablePingPong(u32 u32DnrLevel);
MS_BOOL HalIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection);
MS_BOOL _HalIspRotIsFlipType(IspRotationType_e eRotDirection);
MS_BOOL HalIspGetRawIspIdle(HAL_ISP_HANDLE hnd);
MS_BOOL HalIspGetInputMask(HAL_ISP_HANDLE hnd, u32 ch);
MS_BOOL HalIspInputMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff);
int HalIspInitReg(HAL_ISP_HANDLE hnd);
int HalIspInitSwIfWdma(HAL_ISP_HANDLE hnd);
void HalIspInputMaskRegShadow(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff);
IspCmdqIf_t *HalIspChangeRegCmdqIf(HAL_ISP_HANDLE *hnd, IspCmdqIf_t *pNew);
void HalIspClrCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event);
void HalIspMaskCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn);
void HalIspForceCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn);
void HalIspPollCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, u32 u32PollTime);
void HalIspGetMaskCmdqIrq(HAL_ISP_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1);
u32 HalIspGetCmdqBuffSizePerFrame(void);
int HalIspGetIspCmdqTrigBusId(u32 nDevId, HAL_ISP_HANDLE hnd, u32 u32Event);
u16 HalIspGetRdmaFenceID(HAL_ISP_HANDLE hnd, IspDmaId_e id);
u16 HalIspGetDebugFenceID(HAL_ISP_HANDLE hnd, u16 id);
int HalIspSetDebugFenceID(HAL_ISP_HANDLE hnd, u16 id, u16 nFenceID);
void HalIspPollCmdqRegValue(HAL_ISP_HANDLE hnd, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime);
MS_BOOL HalIspIsPreRotMode(IspRotationType_e eRotType);
MS_BOOL HalIspIsHwPreRotSupported(void);
int HalIspIsHwPost3DNR(void);
int HalIspIsExtWdma420(void);
int HalIspIsSegExtDma(void);
int HalIspHwStatisticsMemSize(void);
void HalIspHwStatisticsBuffAddrAssign(HAL_ISP_HANDLE hnd, void *pVirtAddr, ss_miu_addr_t u32PhysAddr);
unsigned int HalIspHwStatisticsGetSizeAE(void);
unsigned int HalIspHwStatisticsGetSizeAWB(void);
unsigned int HalIspHwStatisticsGetSizeHisto(void);
unsigned int HalIspHwStatisticsGetSizeAF(void);
unsigned int HalIspHwStatisticsGetSizeRgbir(void);
unsigned int HalIspHwStatisticsGetSizeNE(void);
int HalIspWmuxSrc(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX_e src);
int HalIspInitHw(HAL_ISP_HANDLE hnd);
unsigned int HalIspRgbIrDmaGetId(void);
unsigned int HalIspExtWdmaGetId(void);
void *HalIspHwStatisticsGetBuffInfoAE(HAL_ISP_HANDLE hnd, unsigned int nAeIndex);
void *HalIspHwStatisticsGetBuffInfoAWB(HAL_ISP_HANDLE hnd, unsigned int nAwbIndex);
void *HalIspHwStatisticsGetBuffInfoHisto(HAL_ISP_HANDLE hnd, unsigned int nHistoIndex);
void *HalIspHwStatisticsGetBuffInfoAF(HAL_ISP_HANDLE hnd, unsigned int nAfIndex);
void *HalIspHwStatisticsGetBuffInfoRgbir(HAL_ISP_HANDLE hnd, unsigned int nRgbirIndex);
void *HalIspHwStatisticsGetBuffInfoNE(HAL_ISP_HANDLE hnd, unsigned int nNeIndex);
unsigned int HalIspHwStatisticsGetOffsetAE(unsigned int nAeIndex);
unsigned int HalIspHwStatisticsGetOffsetAWB(unsigned int nAwbIndex);
unsigned int HalIspHwStatisticsGetOffsetHisto(unsigned int nHistoIndex);
unsigned int HalIspHwStatisticsGetOffsetAF(unsigned int nAfIndex);
unsigned int HalIspHwStatisticsGetOffsetRgbir(unsigned int nRgbirIndex);
unsigned int HalIspHwStatisticsGetOffsetNE(unsigned int nNeIndex);
void HalIsp3AStatisticConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight);
int HalIspAfFilterAttrConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfFilterSqConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfBnrConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfYParamConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfPreFilterConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfFirFilterConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfYMapConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfLdgConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfPeakModeConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfGModeConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
u8 HalIspReadDramId(void);
u16 HalIspReadResolutionId(void);
MS_BOOL HalIspCheckChipCapability(u32 u32Width, u32 u32Height);
MS_BOOL HalIspCheckHdrCapability(void);
u8 HalIspRotGetMiuReqNum(void);
void HalIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);
void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);
u8 HalIspMotionRdmaGetMiuReqNum(void);
int HalIspInit(u32 nDevId, HAL_ISP_HANDLE *p_handle);
int HalIspDeinit(HAL_ISP_HANDLE hnd);
void HalIspDumpReg(u16 BankNo);
void HalIspDumpRegByAddr(u32 nStartAddr, u32 nLength);
MS_BOOL HalIspIsModuleDomainSupported(IspPipeModule_e eIspModule, MS_BOOL bIsBayerDomain);
void *HalIspRiuBankConvertIqShadowLayout(u32 u32RiuBank, HalIspRegShadow_t *pShd, HalIspRegShadowPerFrame_t *pShdPerFrame);
MS_BOOL HalIspIsModuleAfterRot(IspPipeModule_e eIspModule);
MS_BOOL HalIspIsRotEngineType(IspRotationType_e eRotDirection);

static int _TwosComplementToInt(int in, int in_bit, int out_bit)
{
    u32 uVar1;

    uVar1 = 1 << ((out_bit - 1U) & 0xff);
    if ((uVar1 & in) != 0)
        in = (1 << ((in_bit - 1U) & 0xff)) - (in | -uVar1);
    return in;
}

static int _IntToTwosComplement(int in, int in_bit, int out_bit)
{
    int iVar1;

    iVar1 = 1 << ((in_bit - 1U) & 0xff);
    if ((iVar1 < in) && (in = iVar1 - in, in < 0))
    {
        iVar1 = 1 << ((out_bit - 1U) & 0xff);
        in = (in & (iVar1 - 1U)) + iVar1;
    }
    return in;
}

static u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit)
{
    return (g_u32IspHalLogFlag & u32CheckFlagBit) ? 1 : 0;
}

const int QuantDivisor[17] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536};

const int QuantOffset[17] = {0, 0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 8191, 16383, 32767};

int qlevel_luma_8bpc[16] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 6, 7};

int qlevel_chroma_8bpc[16] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8};

int qlevel_luma_10bpc[20] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 9};

int qlevel_chroma_10bpc[20] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 10, 10, 10};

int qlevel_luma_12bpc[24] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 9, 10, 11};

int qlevel_chroma_12bpc[24] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 12, 12, 12};

int qlevel_luma_14bpc[28] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 11, 12, 13};

int qlevel_chroma_14bpc[28] = {
    0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 14, 14, 14
};

int qlevel_luma_16bpc[32] = {
    0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 13, 14, 15
};

int qlevel_chroma_16bpc[32] = {
    0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 16, 16, 16
};

dsc_cmd_args_t g_tDscCmdArgs;

dsc_cfg_t g_tDscCodec;

void ISP_WDRSetWdrGlobalSize(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height)
{
}

void check_qp_for_overflow(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup)
{
}

void dump_dsc(dsc_cfg_t *dsc_cfg)
{
}

MS_BOOL HalIspCheckRotationCapability(IspRotationType_e eRotDirection)
{
    return eRotDirection < eIspRotationType_Max;
}

int ceil_log2(int val)
{
    int iVar1;

    iVar1 = 0;
    for (; val != 0; val = val >> 1)
        iVar1 = iVar1 + 1;
    return iVar1;
}

MS_BOOL HalIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth)
{
    *nLimitWidth = 0x1248;
    return InWidth < 0x1249;
}

void IspHalDbgWdrSetParam(u32 uBg1X, u32 uBg1Y, u32 uBg2Ly2S, u32 uBg3Ly3S)
{
    g_u32IspWdrBg1Xnum = uBg1X;
    g_u32IspWdrBg1Ynum = uBg1Y;
    if (uBg2Ly2S - 4 < 5)
        g_u32IspWdrBg2Ly2S = uBg2Ly2S;
    if (uBg3Ly3S < 4)
        g_u32IspWdrBg2Ly3S = uBg3Ly3S;
}

int HalIspRdmaEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RDMA_EN, enable);

    return 0;
}

int HalIspRdmaAuto(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 nIsAutoMode)
{
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_TRIGGER_MD, nIsAutoMode ? 0 : 1);

    return 0;
}

int HalIspRdmaSwTrig(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_TRIGGER, 1);

    return 0;
}

int HalIspRdmaReqThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd)
{
    return 0;
}

int HalIspRdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num)
{
    return HalIspRdmaReqThd(hnd, id, num);
}


int HalIspRdmaBaseAddr(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr)
{
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR0, addr >> 4);
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR0_1, addr >> 20);
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR_FIFO_PUSH, 1);

    return 0;
}

int HalIspRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag)
{
    HalIspGenericRdmaReset(hnd, id, eResetFlag, ISP_HND(hnd)->isp_rdma_cfg[ISP_DMA_GRP(id)].sgrgrp_cfg, ISP_SGR(hnd, id));

    return 0;
}

int HalIspRdmaDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    u16 nVal;

    switch (prec)
    {
        case ISP_DATAPRECISION_8:
        case ISP_DATAPRECISION_1T4P_8:
            nVal = 0;
            break;
        case ISP_DATAPRECISION_10:
        case ISP_DATAPRECISION_1T4P_10:
            nVal = 1;
            break;
        case ISP_DATAPRECISION_12:
        case ISP_DATAPRECISION_1T4P_12:
            nVal = 3;
            break;
        default:
            return -1;
        case ISP_DATAPRECISION_16:
        case ISP_DATAPRECISION_1T4P_16:
            nVal = 2;
            break;
        case ISP_DATAPRECISION_FBC_12:
            nVal = 6;
            break;
        case ISP_DATAPRECISION_48:
            nVal = 7;
    }
    IspRegWM(hnd,*(void **)((int)hnd + ((id >> 2) * 10 + (id & E_ISP_DMA_PIPE3) + 0x68) * 4),0,nVal, 0xf);
    return 0;
}

int HalIspRdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;
    u32 uVar2;
    int iVar3;
    u16 nVal;
    u32 uVar4;
    void *pVirtBase;
    u32 uVar5;
    int iVar6;
    ISP_DATAPRECISION IVar7;
    u32 v8;
    u16 uStack_38;
    u32 local_34;

    IVar7 = prec;
    local_34 = height;
    switch (prec)
    {
        case ISP_DATAPRECISION_8:
            iVar3 = width + 0xf;
            if (iVar3 < 0)
                iVar3 = width + 0x1e;
            uVar5 = iVar3 >> 4;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            goto LAB_60015f4a;
        case ISP_DATAPRECISION_10:
            iVar3 = width + 0x3f;
            if (iVar3 < 0)
                iVar3 = width + 0x7e;
            v8 = (u32Pitch & 0xfffff) >> 4;
            uVar4 = 1;
            uVar5 = (iVar3 >> 6) * 5;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            uStack_38 = 0;
            uVar5 = 0x40;
            break;
        case ISP_DATAPRECISION_12:
            iVar3 = width + 0x1f;
            if (iVar3 < 0)
                iVar3 = width + 0x3e;
            v8 = (u32Pitch & 0xfffff) >> 4;
            uVar4 = 1;
            uVar5 = (iVar3 >> 5) * 3;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            uStack_38 = 0;
            uVar5 = 0x20;
            break;
        default:
            return -1;
        case ISP_DATAPRECISION_16:
            iVar3 = width + 7;
            if (iVar3 < 0)
                iVar3 = width + 0xe;
            v8 = (u32Pitch & 0xfffff) >> 4;
            uVar4 = 1;
            uVar5 = iVar3 >> 3;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            uStack_38 = 0;
            uVar5 = 8;
            break;
        case ISP_DATAPRECISION_FBC_12:
            iVar3 = width + 0xf;
            if (iVar3 < 0)
                iVar3 = width + 0x1e;
            uVar4 = 8;
            uVar5 = iVar3 >> 4;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            goto LAB_60015f76;
        case ISP_DATAPRECISION_16_MODE2:
            iVar3 = width + 7;
            if (iVar3 < 0)
                iVar3 = width + 0xe;
            uVar5 = iVar3 >> 3;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            uStack_38 = 3;
            uVar5 = 8;
            goto LAB_60015ece;
        case ISP_DATAPRECISION_CE_6:
            iVar3 = width + 0x1f;
            if (iVar3 < 0)
                iVar3 = width + 0x3e;
            uVar5 = (iVar3 >> 5) * 3;
            if (0x7ffe < uVar5)
                uVar5 = 0x7fff;
            nVal = (u16)uVar5;
            uStack_38 = 0;
            uVar5 = 0x20;
        LAB_60015ece:
            v8 = (u32Pitch & 0xfffff) >> 4;
            uVar4 = 1;
            IVar7 = ISP_DATAPRECISION_16;
            break;
        case ISP_DATAPRECISION_48:
            iVar3 = (width + 5) / 6;
            uVar5 = iVar3 + 0xf;
            if ((int)uVar5 < 0)
                uVar5 = iVar3 + 0x1e;
            uVar4 = ((int)uVar5 >> 4) * 6;
            iVar3 = ((int)uVar5 >> 4) * 0x60;
            if (0x1ffe < uVar4)
                uVar4 = 0x1fff;
            nVal = (u16)uVar4;
            local_34 = ((int)(height * width + iVar3 + 0x5f) / (int)(iVar3));
            width = uVar5 & 0xfffffff0;
        LAB_60015f4a:
            uVar4 = 1;
        LAB_60015f76:
            uStack_38 = 0;
            v8 = (u32Pitch & 0xfffff) >> 4;
            uVar5 = 0x10;
    }
    uVar1 = _IspHalLogFlagEnabled(4);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (uVar2 & 1) != 0))
        CamOsPrintf("[%s] prec:%u denomt:%u _1tnp:%u, isp_data_prec:%u width:%u height:%u pitch:%u rdma_pitch:%u\n" ,"HalIspRdmaSetPitch",prec,uVar5,uVar4,IVar7,width,local_34,u32Pitch,v8);
    iVar6 = (id >> 2) * 10 + (id & E_ISP_DMA_PIPE3);
    IspRegWM(hnd,*(void **)((int)hnd + iVar6 * 4 + 0x1b0),8,(u16)v8,0x7fff);
    HalIspRdmaDataPrecision(hnd,id,IVar7);
    IspRegWM(hnd,*(void **)((int)hnd + iVar6 * 4 + 0x1b0),4,nVal,0x1fff);
    IspRegWM(hnd,*(void **)((int)hnd + iVar6 * 4 + 0x1b0),6,(u16)local_34,0xffff);
    iVar3 = ((int)(width + uVar4 + -1) / (int)(uVar4));
    IspRegWM(hnd,*(void **)((int)hnd + iVar6 * 4 + 0x1b0),10,(u16)iVar3,0xffff);
    pVirtBase = *(void **)((int)hnd + iVar6 * 4 + 0x1a0);
    iVar3 = ((int)((u32)u16StartX) / (int)(uVar4));
    IspRegWM(hnd,pVirtBase,10,(u16)iVar3,0x3f);
    IspRegWM(hnd,handle->isp2_cfg,10,uStack_38,0xffff);
    return 0;
}

inline int HalIspRdma0Y2BEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}

int HalIspRdma0Y2BDiEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}


int HalIspRdma0Y2BSwapYC(HAL_ISP_HANDLE hnd, MS_BOOL bYcSwap)
{

    return 0;
}


int HalIspRdma0Y2BSwapUV(HAL_ISP_HANDLE hnd, MS_BOOL bUvSwap)
{

    return 0;
}


inline int HalIspRdma0Y2B422to444Mode(HAL_ISP_HANDLE hnd, YUV422_TO_444_MODE eMode)
{

    return 0;
}

int HalIspRdmaBypassDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    ISP_REG_WM(ISP_DMAR(hnd, id), DMAGR_REG_422YMSB_MODE, enable ? 0 : 1);

    return 0;
}

inline int HalIspRdmaEnableDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{

    return 0;
}

int HalIspRdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RFIFOSIZE, 3);

    switch (ISP_DMA_CHN(id))
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(handle->isp_rdma_cfg[ISP_DMA_GRP(id)].sgr_chn[0], SGDMAR_REG_RFIFOSTART, 0);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_rdma_cfg[ISP_DMA_GRP(id)].sgr_chn[1], SGDMAR_REG_RFIFOSTART, 1);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspRdmaSetCrcMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, MHalCrcMode_e eCrcMode)
{
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_CRC_MODE, eCrcMode);

    return 0;
}

int HalIspDmaFetchRingBufferEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    if (enable)
    {
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RING_BUF_MODE, 1);
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RING_HOLDEXT_MODE, 0);
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    }
    else
    {
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RING_BUF_MODE, 0);
    }

    return 0;
}

int HalIspWdmaAuto(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 nIsAutoMode)
{
    u16 nVal;

    if (nIsAutoMode == 0)
    {
        nVal = 2;
    }
    else
        nVal = 0;
    IspRegWM(hnd,*(void **)((int)hnd + ((id >> 2) * 10 + (id & E_ISP_DMA_PIPE3) + 0x58) * 4),0,nVal, 0xc00);
    return 0;
}

int HalIspWdmaSwTrig(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_TRIGGER, 1);

    return 0;
}

int HalIspWdmaSetHighPri(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{

    return 0;
}


int HalIspWdmaReqThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd)
{

    return 0;
}

int HalIspWdmaReqHighPriThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd)
{

    return 0;
}

int HalIspWdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num)
{

    return 0;
}

int HalIspWdmaStatusClear(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WSTATUS_CLR, 1);

    return 0;
}

int HalIspWdmaBaseAddr(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr)
{
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WADDR0, addr >> 4);
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WADDR0_1, addr >> 20);
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WADDR_FIFO_PUSH, 1);

    return 0;
}

int HalIspWdmaDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    u16 u16Mode;

    switch (prec)
    {
    case ISP_DATAPRECISION_8:
        u16Mode = 0;
        break;
    case ISP_DATAPRECISION_10:
        u16Mode = 1;
        break;
    case ISP_DATAPRECISION_12:
        u16Mode = 3;
        break;
    case ISP_DATAPRECISION_16:
        u16Mode = 2;
        break;
    case ISP_DATAPRECISION_1T4P_8:
        u16Mode = 4;
        break;
    case ISP_DATAPRECISION_1T4P_10:
        u16Mode = 5;
        break;
    case ISP_DATAPRECISION_1T4P_16:
    case ISP_DATAPRECISION_FBC_12:
        u16Mode = 6;
        break;
    case ISP_DATAPRECISION_1T4P_12:
        u16Mode = 7;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(ISP_DMAW(hnd, id), DMAGW_REG_ISP_WDMA_MODE, u16Mode);
    ISP_REG_WM(ISP_DMAW(hnd, id), DMAGW_REG_CE_BYPASS_EN, 1);
    ISP_REG_WM(ISP_DMAW(hnd, id), DMAGW_REG_422YMSB_MODE, 0);
    ISP_REG_WM(ISP_DMAW(hnd, id), DMAGW_REG_ISP_WDMA_ALIGN_EN, 1);

    return 0;
}

int HalIspDmaRingBufferEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    if (enable)
    {
        ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_RING_BUF_MODE, 1);
        ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_RING_HOLDEXT_MODE, 0);
        ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    }
    else
    {
        ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_RING_BUF_MODE, 0);
    }

    return 0;
}

int HalIspDmaSetRingBufferSize(HAL_ISP_HANDLE hnd, IspDmaId_e id, int size)
{
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_RING_BUF_LINESM1, size);

    return 0;
}

int HalIspWdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch)
{
    int iVar1;
    u16 uVar2;
    int iVar3;
    u32 uVar4;
    IspDmaId_e IVar5;
    void *pVirtBase;
    MI_BOOL bVar6;
    u16 local_30;

    if (E_ISP_DMA_PIPE7 < id)
    {
    LAB_60016444:
        return -1;
    }
    switch (pitch)
    {
        case ISP_DATAPRECISION_8:
            iVar3 = (width + 0xf) * 8;
            bVar6 = iVar3 < 0;
            goto LAB_60016386;
        case ISP_DATAPRECISION_10:
            iVar3 = 10;
            goto LAB_6001644c;
        case ISP_DATAPRECISION_12:
            iVar3 = 0xc;
        LAB_6001644c:
            iVar3 = width * iVar3;
            bVar6 = iVar3 < 0;
            goto LAB_60016386;
        default:
            goto LAB_60016444;
        case ISP_DATAPRECISION_16:
            iVar3 = (width + 7) * 0x10;
            bVar6 = iVar3 < 0;
        LAB_60016386:
            if (bVar6)
                iVar3 = iVar3 + 0x7f;
            iVar1 = 1;
            uVar4 = iVar3 >> 7;
            if (0x1ffe < uVar4)
                uVar4 = 0x1fff;
            uVar2 = (u16)uVar4;
            goto LAB_6001639a;
        case ISP_DATAPRECISION_1T4P_8:
            iVar1 = width + 0xf;
            if (iVar1 < 0)
                iVar1 = width + 0x1e;
            uVar4 = iVar1 >> 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            iVar1 = width + 0x3f;
            if (iVar1 < 0)
                iVar1 = width + 0x7e;
            uVar4 = (iVar1 >> 6) * 5;
            break;
        case ISP_DATAPRECISION_1T4P_16:
            iVar1 = width + 7;
            if (iVar1 < 0)
                iVar1 = width + 0xe;
            uVar4 = iVar1 >> 3;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            iVar1 = width + 0x1f;
            if (iVar1 < 0)
                iVar1 = width + 0x3e;
            uVar4 = (iVar1 >> 5) * 3;
            break;
        case ISP_DATAPRECISION_FBC_12:
            iVar3 = width + 0xf;
            iVar1 = 8;
            if (iVar3 < 0)
                iVar3 = width + 0x1e;
            uVar4 = iVar3 >> 4;
            if (0x1ffe < uVar4)
                uVar4 = 0x1fff;
            uVar2 = (u16)uVar4;
            goto LAB_6001639a;
    }
    iVar1 = 4;
    if (0x1ffe < uVar4)
        uVar4 = 0x1fff;
    uVar2 = (u16)uVar4;
LAB_6001639a:
    IVar5 = id & E_ISP_DMA_PIPE3;
    iVar3 = (id >> 2) * 10 + IVar5;
    IspRegWM(hnd,*(void **)((int)hnd + iVar3 * 4 + 0x160),8,uVar2,0x7fff);
    HalIspWdmaDataPrecision(hnd,id,pitch);
    IspRegWM(hnd,*(void **)((int)hnd + iVar3 * 4 + 0x160),4,uVar2,0x1fff);
    local_30 = (u16)height;
    IspRegWM(hnd,*(void **)((int)hnd + iVar3 * 4 + 0x160),6,local_30,0xffff);
    pVirtBase = *(void **)((int)hnd + iVar3 * 4 + 0x160);
    iVar1 = ((int)(width + -1 + iVar1) / (int)(iVar1));
    IspRegWM(hnd,pVirtBase,10,(u16)iVar1,0xffff);
    if (IVar5 == E_ISP_DMA_PIPE2)
    {
        uVar2 = 0x94;
    }
    else if (IVar5 == E_ISP_DMA_PIPE3)
    {
        uVar2 = 0x96;
    }
    else if (IVar5 == E_ISP_DMA_PIPE1)
    {
        uVar2 = 0x92;
    }
    else
        uVar2 = 0x90;
    IspRegWM(hnd,*(void **)((int)hnd + (id >> 2) * 0x28 + 0x14c),uVar2,(u16)(width + -1),0x1fff);
    return 0;
}

int HalIspWdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    void *pVirtBase;
    IspDmaId_e IVar1;
    int iVar2;
    u32 uVar3;

    IVar1 = id & E_ISP_DMA_PIPE3;
    uVar3 = id >> 2;
    iVar2 = uVar3 * 10 + IVar1;
    IspRegWM(hnd,*(void **)((int)hnd + iVar2 * 4 + 0x160),2,3,0x700);
    if (IVar1 == E_ISP_DMA_PIPE0)
    {
        pVirtBase = *(void **)((int)hnd + uVar3 * 0x28 + 0x160);
    }
    else
    {
        if (IVar1 != E_ISP_DMA_PIPE1)
            goto LAB_60016502;
        pVirtBase = *(void **)((int)hnd + uVar3 * 0x28 + 0x164);
    }
    IspRegWM(hnd,pVirtBase,2,(u16)IVar1,0x3000);
LAB_60016502:
    IspRegWM(hnd,*(void **)((int)hnd + iVar2 * 4 + 0x160),2,0,0x30);
    IspRegWM(hnd,*(void **)((int)hnd + iVar2 * 4 + 0x160),0x14,5,0x7000);
    IspRegWM(hnd,*(void **)((int)hnd + iVar2 * 4 + 0x160),0x16,0x37,0x1ff);
    return 0;
}

int HalIspWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag)
{
    HalIspGenericWdmaReset(hnd, id, eResetFlag, ISP_HND(hnd)->isp_wdma_cfg[ISP_DMA_GRP(id)].sgwgrp_cfg, ISP_SGW(hnd, id));

    return 0;
}

int HalIspWdmaSetLineCnt(HAL_ISP_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt)
{
    if (iline_cnt >= 0xFFFF)
        iline_cnt = 0xFFFF;

    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WIRQLINEX, iline_cnt);

    return 0;
}

int HalIspDmaFbcEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    int iVar1;
    IspDmaId_e IVar2;
    u16 nMask;

    if (id < E_ISP_DMA_PIPE8)
    {
        IVar2 = id & E_ISP_DMA_PIPE3;
        if (IVar2 == E_ISP_DMA_PIPE2)
        {
            nMask = 0x40;
        }
        else if (IVar2 == E_ISP_DMA_PIPE3)
        {
            nMask = 0x80;
        }
        else if (IVar2 == E_ISP_DMA_PIPE1)
        {
            nMask = 0x20;
        }
        else
            nMask = 0x10;
        IspRegWM(hnd,*(void **)((int)hnd + (id >> 2) * 0x28 + 0x14c),0x80,(u16)enable,nMask);
        iVar1 = 0;
    }
    else
        iVar1 = -1;
    return iVar1;
}

int HalIspDmaFbdEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    int iVar1;
    void *pVirtBase;
    u16 nOffset;

    if (id < E_ISP_DMA_PIPE4)
    {
        if (id == E_ISP_DMA_PIPE2)
        {
            pVirtBase = (void *)handle->isp_rdma_cfg[0].dmar_top_cfg;
            nOffset = 0x24;
        }
        else if (id == E_ISP_DMA_PIPE3)
        {
            pVirtBase = (void *)handle->isp_rdma_cfg[0].dmar_top_cfg;
            nOffset = 0x26;
        }
        else
        {
            pVirtBase = (void *)handle->isp_rdma_cfg[0].dmar_top_cfg;
            if (id == E_ISP_DMA_PIPE1)
            {
                nOffset = 0x22;
            }
            else
                nOffset = 0x20;
        }
        IspRegWM(hnd,pVirtBase,nOffset,(u16)enable,0x8000);
        iVar1 = 0;
    }
    else
        iVar1 = -1;
    return iVar1;
}

int HalIspWdmaFifoConfig(HAL_ISP_HANDLE hnd, MS_BOOL bHdrRtMode)
{

    return 0;
}


int HalIspDmaFbcVsyncSelection(HAL_ISP_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection)
{
    IspHalHandle_t *handle = (void *)hnd;

    if (E_ISP_FBC_VSYNC_PIPE2 < eSelection)
        eSelection = E_ISP_FBC_VSYNC_RIU_CTRL;
    IspRegWM(hnd,handle->isp_wdma_cfg[0].dmaw_top_cfg,0x80,(u16)eSelection,0x300);
    IspRegWM(hnd,handle->isp_wdma_cfg[1].dmaw_top_cfg,0x80,(u16)eSelection,0x300);
    return 0;
}

int HalIspDmaFbdFrameWidth(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width)
{
    IspHalHandle_t *handle = (void *)hnd;
    int iVar1;
    void *pVirtBase;
    u16 nOffset;

    if (id < E_ISP_DMA_PIPE4)
    {
        if (id == E_ISP_DMA_PIPE2)
        {
            pVirtBase = (void *)handle->isp_rdma_cfg[0].dmar_top_cfg;
            nOffset = 0x24;
        }
        else if (id == E_ISP_DMA_PIPE3)
        {
            pVirtBase = (void *)handle->isp_rdma_cfg[0].dmar_top_cfg;
            nOffset = 0x26;
        }
        else
        {
            pVirtBase = (void *)handle->isp_rdma_cfg[0].dmar_top_cfg;
            if (id == E_ISP_DMA_PIPE1)
            {
                nOffset = 0x22;
            }
            else
                nOffset = 0x20;
        }
        IspRegWM(hnd,pVirtBase,nOffset,(short)width - 1,0x1fff);
        iVar1 = 0;
    }
    else
        iVar1 = -1;
    return iVar1;
}

int HalIspDmaDbfEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn)
{
    ISP_REG_WM(ISP_DMAR(hnd, id), DMAGR_REG_LOAD_REG, bEn ? 0 : 1);

    return 0;
}

MS_BOOL HalIspIsExtWdmaEnable(HAL_ISP_HANDLE hnd)
{
    if ((ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_v_cnt_y) == 0)
        return ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en;
    return 1;
}

u16 HalIspExtWdmaGetLineCnt(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    return (u16)*(volatile u8 *)((volatile u8 *)handle->isp2_cfg + 0xa8) | (*(volatile u8 *)((volatile u8 *)handle->isp2_cfg + 0xa9) & 0x1f) << 8;
}

int HalIspExtWdmaEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_HAL_DBG(0x8, "[%s] En=%d, Riu=%d\n", __FUNCTION__, bEnable, bForceRiuEn);

    if (bForceRiuEn)
        _HalIspCmdqSwitchForce(hnd, 1);

    if (!bEnable)
    {
        ISP_REG_WM(handle->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WDMA_EN, 0);
        ISP_REG_WM(handle->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WDMA_EN, 0);
        ISP_REG_WM(handle->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WDMA_EN, 0);
        ISP_REG_WM(handle->isp_yuv0_cfg, YUV_REG_YUVDMA420_SEL, 0);
    }
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DMA420_EN, bEnable ? 1 : 0);

    if (bForceRiuEn)
        _HalIspCmdqSwitchForce(hnd, 0);

    return 0;
}

inline int HalIspExtWdmaMiuConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{

    return 0;
}

void HalIspExtWdmaGetDomainInfo(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnYUV_Mode)
{
    if (pnYUV_Mode == NULL)
        return;
    switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
    {
    default:
    case ISP_DOMAIN_YUV422_PACK:
        *pnYUV_Mode = 0x01;
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        *pnYUV_Mode = 0x04;
        break;
    case ISP_DOMAIN_YUV422_PLANNER:
        *pnYUV_Mode = 0x08;
        break;
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
    case ISP_DOMAIN_GRAY_8:
        *pnYUV_Mode = 0x00;
        break;
    case ISP_DOMAIN_YUV420_PLANNER:
        *pnYUV_Mode = 0x02;
        break;
    case ISP_DOMAIN_ARGB444_PACK:
    case ISP_DOMAIN_ARGB8888_PACK:
    case ISP_DOMAIN_ABGR8888_PACK:
    case ISP_DOMAIN_BGRA8888_PACK:
        *pnYUV_Mode = 0x10;
        break;
    }
}

int HalIspExtWdmaSetModeConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    volatile iford_reg_isp_wdma420 *dma = ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg;
    unsigned int nYUV_Mode;
    u16 u16Swap;

    HalIspExtWdmaGetDomainInfo(tIspExtWdmaAttr, &nYUV_Mode);

    u16Swap = tIspExtWdmaAttr.bSwapUV | (tIspExtWdmaAttr.bSwapYC << 1) | 0x4;
    if (u16Swap >= 7)
        u16Swap = 7;

    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_C_FILTER, u16Swap);
    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_422TO420_MD, (nYUV_Mode == 0 || (nYUV_Mode & 0x2)) ? 1 : 0);
    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_420_PLANER, (nYUV_Mode & 0x2) ? 1 : 0);
    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_422_YC_SEP, (nYUV_Mode & 0x4) ? 1 : 0);
    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_422_PLANER, (nYUV_Mode & 0x8) ? 1 : 0);
    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_422_PACK, (nYUV_Mode & 0x1) ? 1 : 0);

    if (nYUV_Mode & 0x10)
    {
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_A_VALUE, 0);
        switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
        {
        case ISP_DOMAIN_ARGB8888_PACK:
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_V_LOCATION, 2);
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_Y_LOCATION, 1);
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_U_LOCATION, 0);
            break;
        case ISP_DOMAIN_ABGR8888_PACK:
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_V_LOCATION, 0);
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_Y_LOCATION, 1);
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_U_LOCATION, 2);
            break;
        case ISP_DOMAIN_BGRA8888_PACK:
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_V_LOCATION, 1);
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_Y_LOCATION, 2);
            ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_U_LOCATION, 3);
            break;
        default:
            break;
        }
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_PACK, 1);
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_MDMA_ARGB_MODE, 1);
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_EN, 1);
    }
    else
    {
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_444_PACK, 0);
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_MDMA_ARGB_MODE, 0);
        ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_EN, 0);
    }
    ISP_REG_WM(dma, SC_LINUX_REG_SC_FRM_W_COMPRESSION_EN, tIspExtWdmaAttr.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT);

    return 0;
}

void HalIspExtWdmaGetDomainSize(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnY_Size, unsigned int *pnC_Size, unsigned int *pnV_Size)
{
    if (pnY_Size == NULL || pnC_Size == NULL || pnV_Size == NULL)
        return;
    switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
    {
    default:
    case ISP_DOMAIN_YUV422_PACK:
    case ISP_DOMAIN_ARGB444_PACK:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height * 2;
        *pnC_Size = 0;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV422_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        *pnV_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        break;
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV420_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 2;
        *pnV_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 2;
        break;
    case ISP_DOMAIN_ARGB8888_PACK:
    case ISP_DOMAIN_ABGR8888_PACK:
    case ISP_DOMAIN_BGRA8888_PACK:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height * 4;
        *pnC_Size = 0;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_GRAY_8:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = 0;
        *pnV_Size = 0;
        break;
    }
}

int HalIspExtWdmaSetBaseAddr(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;

    HalIspExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);
    ISP_EXT_WDMA_SET_ADDR(handle->isp_imgdma_cfg.sgw420_chn[0], nY_Size, tIspExtWdmaAttr.nExtWdmaMiuAddr[0]);
    ISP_EXT_WDMA_SET_ADDR(handle->isp_imgdma_cfg.sgw420_chn[1], nC_Size, tIspExtWdmaAttr.nExtWdmaMiuAddr[1]);
    ISP_EXT_WDMA_SET_ADDR(handle->isp_imgdma_cfg.sgw420_chn[2], nV_Size, tIspExtWdmaAttr.nExtWdmaMiuAddr[2]);

    return 0;
}

int HalIspExtWdmaSetSize(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nVal;
    void *pVirtBase;
    u16 nVal_00;
    u16 nVal_01;
    u16 nVal_02;
    u32 uVar1;
    short sVar2;
    u16 nVal_03;
    u16 nVal_04;
    ISP_EXT_WDMA_FMT_DOMAIN_MODE IVar3;
    u16 local_44;
    u16 local_40;

    IVar3 = tIspExtWdmaAttr.eExtWdmaFmtDomainMode;
    if ((tIspExtWdmaAttr.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT) && (tIspExtWdmaAttr.bSwapYC == 0 && tIspExtWdmaAttr.bSwapUV == 0))
    {
        if (IVar3 == ISP_DOMAIN_YUV422_PACK)
        {
            sVar2 = (short)((tIspExtWdmaAttr.width + 0x1f) >> 5);
        }
        else
        {
            if (IVar3 != ISP_DOMAIN_YUV420_SEMI_PLANNER)
                goto LAB_60016fb4;
            sVar2 = (short)((tIspExtWdmaAttr.width + 0x3f) >> 6);
        }
        nVal_03 = sVar2 * 3;
        nVal_02 = nVal_03;
        nVal_04 = nVal_03;
        goto LAB_60016efa;
    }
    switch (IVar3)
    {
        case ISP_DOMAIN_YUV422_PACK:
        case ISP_DOMAIN_ARGB444_PACK:
            nVal_03 = (u16)((tIspExtWdmaAttr.width + 7) >> 3);
            goto LAB_60016f66;
        case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        case ISP_DOMAIN_YUV420_SEMI_PLANNER:
            nVal_03 = (u16)((tIspExtWdmaAttr.width + 0xf) >> 4);
            nVal_02 = nVal_03;
            nVal_04 = 0;
            break;
        case ISP_DOMAIN_YUV422_PLANNER:
            nVal_03 = (u16)((tIspExtWdmaAttr.width + 0xf) >> 4);
            nVal_02 = (u16)((tIspExtWdmaAttr.width + 0x1f) >> 5);
            nVal_04 = nVal_02;
            break;
        case ISP_DOMAIN_YUV420_PLANNER:
            uVar1 = (tIspExtWdmaAttr.width + 0x1f) >> 5;
            nVal_02 = (u16)uVar1;
            nVal_03 = (u16)(uVar1 << 1);
            nVal_04 = nVal_02;
            break;
        case ISP_DOMAIN_ARGB8888_PACK:
        case ISP_DOMAIN_ABGR8888_PACK:
        case ISP_DOMAIN_BGRA8888_PACK:
            nVal_03 = (u16)((tIspExtWdmaAttr.width + 3) >> 2);
            goto LAB_60016f66;
        default:
        LAB_60016fb4:
            nVal_03 = 0;
            nVal_02 = nVal_03;
            nVal_04 = nVal_03;
            break;
        case ISP_DOMAIN_GRAY_8:
            nVal_03 = (u16)((tIspExtWdmaAttr.width + 0xf) >> 4);
        LAB_60016f66:
            nVal_02 = 0;
            nVal_04 = 0;
    }
LAB_60016efa:
    local_44 = (u16)tIspExtWdmaAttr.height;
    nVal_00 = local_44 - 1;
    nVal_01 = (u16)tIspExtWdmaAttr.width;
    nVal = (u16)(tIspExtWdmaAttr.nExtWdmaMiuPitch[0] >> 4);
    local_40 = (u16)(tIspExtWdmaAttr.nExtWdmaMiuPitch[1] >> 4);
    switch (IVar3)
    {
        case ISP_DOMAIN_YUV422_PACK:
        case ISP_DOMAIN_ARGB444_PACK:
        case ISP_DOMAIN_ARGB8888_PACK:
        case ISP_DOMAIN_ABGR8888_PACK:
        case ISP_DOMAIN_BGRA8888_PACK:
        case ISP_DOMAIN_GRAY_8:
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],8,nVal,0x7fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],4,nVal_03,0x1fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],2,2,0x700);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],2,0,0x3000);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],10,nVal_01,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],6,local_44,0xffff);
            pVirtBase = (void *)handle->isp_imgdma_cfg.sgw420_chn[0];
            break;
        case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        case ISP_DOMAIN_YUV420_SEMI_PLANNER:
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],8,nVal,0x7fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],4,nVal_03,0x1fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],2,2,0x700);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],2,0,0x3000);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],10,nVal_01,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],6,local_44,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],0x2a,nVal_00,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],8,local_40,0x7fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],4,nVal_02,0x1fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],2,2,0x700);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],2,1,0x3000);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],10,nVal_01,0xffff);
            if (IVar3 == ISP_DOMAIN_YUV420_SEMI_PLANNER)
                local_44 = (u16)(((tIspExtWdmaAttr.height + 1) & 0x1ffff) >> 1);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],6,local_44,0xffff);
            pVirtBase = (void *)handle->isp_imgdma_cfg.sgw420_chn[1];
            break;
        case ISP_DOMAIN_YUV422_PLANNER:
        case ISP_DOMAIN_YUV420_PLANNER:
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],8,nVal,0x7fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],4,nVal_03,0x1fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],2,2,0x700);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],2,0,0x3000);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],10,nVal_01,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],6,local_44,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],0x14,0x37,0x1ff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],0x2a,nVal_00,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],8,local_40,0x7fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],4,nVal_02,0x1fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],2,1,0x700);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],2,2,0x3000);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],10,nVal_01,0xffff);
            if (IVar3 == ISP_DOMAIN_YUV420_PLANNER)
                local_44 = (u16)(((tIspExtWdmaAttr.height + 1) & 0x1ffff) >> 1);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],6,local_44,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],0x14,0x16,0x1ff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],0x2a,nVal_00,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],8, (u16)((tIspExtWdmaAttr.nExtWdmaMiuPitch[2] << 0xc) >> 0x10),0x7fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],4,nVal_04,0x1fff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],2,1,0x700);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],2,3,0x3000);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],10,nVal_01,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],6,local_44,0xffff);
            IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[2],0x14,0x16,0x1ff);
            pVirtBase = (void *)handle->isp_imgdma_cfg.sgw420_chn[2];
            break;
        default:
            goto LAB_6001715c;
    }
    IspRegWM(hnd,pVirtBase,0x2a,nVal_00,0xffff);
LAB_6001715c:
    IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,0x84,nVal_00,0xffff);
    return 0;
}

int HalIspExtWdmaSetCrop(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    IspHalHandle_t *handle = (void *)hnd;
    void *pVirtBase;
    u16 uVar1;

    pVirtBase = (void *)handle->isp_yuv0_cfg;
    if (((tIspExtWdmaAttr.tExtWdmaCrop.x == 0 && tIspExtWdmaAttr.tExtWdmaCrop.y == 0) && tIspExtWdmaAttr.tExtWdmaCrop.width == 0) && tIspExtWdmaAttr.tExtWdmaCrop.height == 0)
    {
        uVar1 = 0;
    }
    else
    {
        IspRegWM(hnd,pVirtBase,0xa2,(u16)tIspExtWdmaAttr.tExtWdmaCrop.x,0x1fff);
        IspRegWM(hnd,handle->isp_yuv0_cfg,0xa4,(short)tIspExtWdmaAttr.tExtWdmaCrop.width - 1, 0x1fff);
        IspRegWM(hnd,handle->isp_yuv0_cfg,0xa6,(u16)tIspExtWdmaAttr.tExtWdmaCrop.y,0x1fff);
        IspRegWM(hnd,handle->isp_yuv0_cfg,0xa8,(short)tIspExtWdmaAttr.tExtWdmaCrop.height - 1, 0x1fff);
        uVar1 = (u16)tIspExtWdmaAttr.bIsIsp1;
        if (tIspExtWdmaAttr.bIsIsp1 != 0)
            uVar1 = 1;
        IspRegWM(hnd,handle->isp_yuv0_cfg,0xa0,uVar1,6);
        pVirtBase = (void *)handle->isp_yuv0_cfg;
        uVar1 = 0;
        if (tIspExtWdmaAttr.u16CropEn != 0)
            uVar1 = 1;
    }
    IspRegWM(hnd,pVirtBase,0xa0,uVar1,1);
    return 0;
}

int HalIspExtWdmaFifoPush(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;

    HalIspExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);

    if (_IspHalLogFlagEnabled(0x100000))
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 0);

    if (nY_Size)
    {
        ISP_EXT_WDMA_PUSH(handle->isp_imgdma_cfg.sgw420_chn[0]);
        ISP_HAL_DBG(0x8, "[%s]--Y--\n", __FUNCTION__);
    }
    if (nC_Size)
    {
        ISP_EXT_WDMA_PUSH(handle->isp_imgdma_cfg.sgw420_chn[1]);
        ISP_HAL_DBG(0x8, "[%s]--C--\n", __FUNCTION__);
    }
    if (nV_Size)
    {
        ISP_EXT_WDMA_PUSH(handle->isp_imgdma_cfg.sgw420_chn[2]);
        ISP_HAL_DBG(0x8, "[%s]--V--\n", __FUNCTION__);
    }

    if (_IspHalLogFlagEnabled(0x100000))
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 1);

    return 0;
}

int HalIspExtWdmaSetCrcMode(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;

    HalIspExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);

    if (nY_Size)
        ISP_REG_WM(handle->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_CRC_MODE, (tIspExtWdmaAttr.eCrcMode >= E_MHAL_VPE_ISP_CRC_READ_ONLY) ? E_MHAL_VPE_ISP_CRC_READ_ONLY : tIspExtWdmaAttr.eCrcMode);
    if (nC_Size)
        ISP_REG_WM(handle->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_CRC_MODE, (tIspExtWdmaAttr.eCrcMode >= E_MHAL_VPE_ISP_CRC_READ_ONLY) ? E_MHAL_VPE_ISP_CRC_READ_ONLY : tIspExtWdmaAttr.eCrcMode);
    if (nV_Size)
        ISP_REG_WM(handle->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_CRC_MODE, (tIspExtWdmaAttr.eCrcMode >= E_MHAL_VPE_ISP_CRC_READ_ONLY) ? E_MHAL_VPE_ISP_CRC_READ_ONLY : tIspExtWdmaAttr.eCrcMode);

    return 0;
}

int HalIspExtWdmaActConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    if (tIspExtWdmaAttr.u16DmaEn)
    {
        if (_IspHalLogFlagEnabled(0x8))
        {
            ISP_HAL_LOG("\n---===[i6d][%s]===---", __FUNCTION__);
            ISP_HAL_LOG("\n---===[Width] = %d, [Height] = %d", tIspExtWdmaAttr.tExtWdmaCrop.width, tIspExtWdmaAttr.tExtWdmaCrop.height);
            ISP_HAL_LOG("\n---===[Pitch] = %u, %u, %u", tIspExtWdmaAttr.nExtWdmaMiuPitch[0], tIspExtWdmaAttr.nExtWdmaMiuPitch[1], tIspExtWdmaAttr.nExtWdmaMiuPitch[2]);
            ISP_HAL_LOG("\n---===[Addr] = 0x%llx, 0x%llx, 0x%llx\n", tIspExtWdmaAttr.nExtWdmaMiuAddr[0], tIspExtWdmaAttr.nExtWdmaMiuAddr[1], tIspExtWdmaAttr.nExtWdmaMiuAddr[2]);
            ISP_HAL_LOG("FmtDomain=%d, DMA_EN=%d\n", tIspExtWdmaAttr.eExtWdmaFmtDomainMode, tIspExtWdmaAttr.u16DmaEn);
        }
        HalIspExtWdmaEnable(hnd, 0, 0);
        HalIspExtWdmaSetBaseAddr(hnd, tIspExtWdmaAttr);
        HalIspExtWdmaSetModeConfig(hnd, tIspExtWdmaAttr);
        HalIspExtWdmaSetSize(hnd, tIspExtWdmaAttr);
        HalIspExtWdmaSetCrop(hnd, tIspExtWdmaAttr);
        HalIspExtWdmaSetCrcMode(hnd, tIspExtWdmaAttr);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv0_cfg, YUV_REG_YUVDMA420_SEL, tIspExtWdmaAttr.bIsIsp1 ? 1 : 0);
    }
    HalIspExtWdmaEnable(hnd, tIspExtWdmaAttr.u16DmaEn ? 1 : 0, 0);
    HalIspExtWdmaFifoPush(hnd, tIspExtWdmaAttr);
    if (tIspExtWdmaAttr.eWdmaType == 1)
        HalIspHandShake2LDCConfig(hnd, tIspExtWdmaAttr.u32FrameIdx, tIspExtWdmaAttr.tExtWdmaCrop.height, 1);
    else
        HalIspHandShake2LDCConfig(hnd, 0, 0, 0);

    return 0;
}

inline int HalIspSetSegEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

inline int HalIspSegRawFetchMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u32 nEn)
{

    return 0;
}

inline int HalIspSetSegWidthHeight(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u16 width, u16 height)
{

    return 0;
}

int HalIspSetSegBayerFmt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, SEN_BAYER bayer)
{

    return 0;
}


int HalIspSetSegRGBIRFmt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, SEN_RGBIR RGBIR_ID)
{

    return 0;
}


int HalIspSetSegOutputLineCountInt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, volatile u32 Line)
{
    return HalIspSegRawFetchMode(0, 0, 0);
}

inline int HalIspSegExtWdmaEnable(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

int HalIspSegExtWdmaSetPitch(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, int width, int height, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt)
{

    return 0;
}

inline int HalIspSegExtWdmaRawStoreEnable(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, u16 nEn)
{

    return 0;
}

int HalIspSegExtWdmaDataMode(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt)
{

    return 0;
}


int HalIspSegExtWdmaHdrOutDataMode(HAL_ISP_HANDLE hnd, ISP_HDROUT_DATA_MODE eDataMode)
{

    return 0;
}


int HalIspSegExtWdmaAuto(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable)
{

    return 0;
}


int HalIspSegExtWdmaStatusClear(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id)
{

    return 0;
}


int HalIspSegExtWdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, u16 frame_index_mode)
{

    return 0;
}


inline int HalIspSegExtWdmaBaseAddr(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, ss_miu_addr_t addr)
{

    return 0;
}

int HalIspSegExtWdmaSetLineCnt(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, unsigned int iline_cnt)
{

    return 0;
}


int HalIspSegExtWdmaSwTrig(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id)
{

    return 0;
}


int HalIspSegExtWdmaConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{

    return 0;
}

int HalIspSegExtRdmaEnable(HAL_ISP_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}


int HalIspSegExtRdmaSetPitch(HAL_ISP_HANDLE hnd, ISP_SEG_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch)
{

    return 0;
}

int HalIspSegExtRdmaDataMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, ISP_DATAPRECISION prec)
{

    return 0;
}


int HalIspSegExtRdmaAuto(HAL_ISP_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable)
{
    return HalIspRdmaEnableDe(hnd, id, enable);
}

int HalIspSegExtRdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u16 frame_index_mode)
{

    return 0;
}


int HalIspSegExtRdmaBaseAddr(HAL_ISP_HANDLE hnd, EXTRDMA_PATH eNode, ss_miu_addr_t addr)
{

    return 0;
}


int HalIspSegExtRdmaSwTrig(HAL_ISP_HANDLE hnd, EXTRDMA_PATH eNode)
{

    return 0;
}


int HalIspSegExtRdmaConfig(HAL_ISP_HANDLE hnd, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg)
{

    return 0;
}

int HalIspSenDataType(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE_e type)
{
    u16 nRgb = 0, nYc = 0;

    switch (type)
    {
    case E_SEN_DATATYPE_BAYER:
        nRgb = 1;
        break;
    case E_SEN_DATATYPE_YUV:
        nYc = 1;
        break;
    default:
        break;
    }

    if (isp_pipe == E_ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_RGB_IN, nRgb);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_YC16BIT, nYc);
    }

    return 0;
}

int HalIspSenDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt)
{
    int iVar1;
    IspDmaId_e IVar2;
    u16 nVal;
    u16 nMask;

    if (eIspDmaId < E_ISP_DMA_PIPE8)
    {
        switch (fmt)
        {
            case ISP_DATAPRECISION_8:
            case ISP_DATAPRECISION_1T4P_8:
            case ISP_DATAPRECISION_1T4P_8_EXT:
                nVal = 0;
                break;
            case ISP_DATAPRECISION_10:
            case ISP_DATAPRECISION_1T4P_10:
                nVal = 1;
                break;
            case ISP_DATAPRECISION_12:
            case ISP_DATAPRECISION_1T4P_12:
                nVal = 3;
                break;
            default:
                goto LAB_60017bf0;
            case ISP_DATAPRECISION_16:
            case ISP_DATAPRECISION_1T4P_16:
            case ISP_DATAPRECISION_FBC_12:
                nVal = 2;
        }
        IVar2 = eIspDmaId & E_ISP_DMA_PIPE3;
        if (IVar2 == E_ISP_DMA_PIPE2)
        {
            nMask = 0x300;
        }
        else if (IVar2 == E_ISP_DMA_PIPE3)
        {
            nMask = 0x3000;
        }
        else if (IVar2 == E_ISP_DMA_PIPE1)
        {
            nMask = 0x30;
        }
        else
            nMask = 3;
        IspRegWM(hnd,*(void **)((int)hnd + (eIspDmaId >> 2) * 0x28 + 0x14c),0x8c,nVal,nMask);
        IspRegWM(hnd,*(void **)((int)hnd + (eIspDmaId >> 2) * 0x28 + 0x14c),0x8e,nVal,nMask);
        iVar1 = 0;
    }
    else
    {
    LAB_60017bf0:
        iVar1 = -1;
    }
    return iVar1;
}

int HalIspSenFmtConv(HAL_ISP_HANDLE hnd, SEN_FMT_CONV_MODE_e method)
{
    u8 mode;

    switch (method)
    {
    case E_SEN_10TO12_11200:
        mode = 1;
        break;
    default:
        return -1;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_FORMAT_EXT_MODE, mode & 0x1);

    return 0;
}

int HalIspSenBayerFmt(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    int nVal;

    switch (bayer)
    {
    case BAYER_RG:
        nVal = 0;
        break;
    case BAYER_GR:
        nVal = 1;
        break;
    case BAYER_BG:
        nVal = 3;
        break;
    case BAYER_GB:
        nVal = 2;
        break;
    default:
        return -1;
    }

    if (isp_pipe == E_ISP_PIPE_0)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SENSOR_ARRAY, nVal);

    return 0;
}

int HalIspSenRgbirFmt(HAL_ISP_HANDLE hnd, SEN_RGBIR RGBIR_ID)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u16 nFmt;

    switch (RGBIR_ID)
    {
    case RGBIR_R0:
        nFmt = 0;
        break;
    case RGBIR_G0:
        nFmt = 1;
        break;
    case RGBIR_B0:
        nFmt = 2;
        break;
    case RGBIR_G1:
        nFmt = 3;
        break;
    case RGBIR_G2:
        nFmt = 4;
        break;
    case RGBIR_I0:
        nFmt = 5;
        break;
    case RGBIR_G3:
        nFmt = 6;
        break;
    case RGBIR_I1:
        nFmt = 7;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_RGBIR_FORMAT, nFmt);

    return 0;
}

int HalIspSenYcOrder(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER_e order)
{
    int nVal;

    switch (order)
    {
    case E_SEN_YCODR_CY:
        nVal = 0;
        break;
    case E_SEN_YCODR_YC:
        nVal = 1;
        break;
    default:
        return -1;
    }

    if (isp_pipe == E_ISP_PIPE_0)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SENSOR_YUV_ORDER, nVal);

    return 0;
}

int HalIspGetYuvPipeId(void)
{

    return 0;
}

int HalIspIcpAckTieEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e eIspPipe, MS_BOOL enable)
{
    if (eIspPipe == E_ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ICP_ACK_TIE1, enable);
    }
    return 0;
}

int HalIspLdcAckTieEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable)
{
    if (eIsp_Pipe == E_ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LDC_ACK_TIE1, enable);
    }
    return 0;
}

int HalIspInsideLdcSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bIsEnable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_H_LDC_EN, bIsEnable);
    return 0;
}

int HalIspInsideLdcGetInfoSize(HAL_ISP_HANDLE hnd, u32 *u32Size)
{
    *u32Size = 8;
    return 0;
}

int HalIspInsideLdcSetSize(HAL_ISP_HANDLE hnd, IspInsideLdcInfo_t stIspLdcInfo)
{
    int s32Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;

    u32Val3 = stIspLdcInfo.u32Width;
    for (u32Val2 = 0; (u32)(1 << (u32Val2 & 0xff)) < u32Val3; u32Val2++)
    {
    }
    if (u32Val2 - 9 < 5)
    {
        u32Val = ((1 << ((u32Val2 + 14) & 0xff)) / (u32Val3));
        ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_VALID_FRACTION, (u32Val2 - 1));
        ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_WIDTH_INV, u32Val);
        s32Val = 0;
        *(u32 *)stIspLdcInfo.IspLdcPrivData = u32Val;
        *(u32 *)((int)stIspLdcInfo.IspLdcPrivData + 4) = u32Val2 - 1;
    }
    else
    {
        ISP_HAL_ERR("[%s] inside LDC size incorrect (%d)", __FUNCTION__, u32Val3);
        s32Val = -1;
    }
    return s32Val;
}

int HalIspInsideLdcSetParam(HAL_ISP_HANDLE hnd, IspInsideLdcParam_t stParam)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 local_c;
    u16 local_8;
    u16 local_4;

    local_c = (u16)stParam.u0;
    IspRegWM(hnd,handle->isp_ldc_cfg,4,local_c,0x7fff);
    local_8 = (u16)stParam.v0;
    IspRegWM(hnd,handle->isp_ldc_cfg,6,local_8,0x7fff);
    local_4 = (u16)stParam.alpha;
    IspRegWM(hnd,handle->isp_ldc_cfg,8,local_4,0xfff);
    IspRegWM(hnd,handle->isp_ldc_cfg,10,(u16)stParam.beta,0xfff);
    return 0;
}

int HalIspInsideLdcSetCrop(HAL_ISP_HANDLE hnd, IspInsideLdcInfo_t stIspLdcInfo)
{
    int s32Val;
    u32 u32Val;

    s32Val = *(int *)stIspLdcInfo.IspLdcPrivData;
    u32Val = *(u32 *)((int)stIspLdcInfo.IspLdcPrivData + 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_LEFT_CROP, stIspLdcInfo.u32CropLeft);
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_CROP_RATIO, (s32Val * (((stIspLdcInfo.u32Width - 2) - stIspLdcInfo.u32CropLeft) - stIspLdcInfo.u32CropRight) >> (u32Val & 0xff)));
    return 0;
}

int HalIspIqEnable(HAL_ISP_HANDLE hnd, ISP_IQ_BLK blk, u8 enable)
{

    return 0;
}


int HalIspEnableIsp(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    volatile iford_reg_isp_wdma420 *pVirtBase;
    ISP_PIPE_e IVar1;
    u16 nVal;
    IspHalHandle_t *handle = (void *)hnd;

    if (isp_pipe == E_ISP_PIPE_1)
    {
        IVar1 = E_ISP_PIPE_2;
    }
    else
    {
        IVar1 = isp_pipe;
        if (isp_pipe != E_ISP_PIPE_2)
        {
            if (isp_pipe != E_ISP_PIPE_0)
                return -1;
            isp_pipe = E_ISP_PIPE_1;
        }
    }
    IspRegWM(handle,handle->isp0_cfg,(u16)IVar1,(u16)enable,(u16)isp_pipe);
    if (enable == 0)
    {
        IspRegWM(handle,handle->isp_rot_cfg,0,0,1);
        IspRegWM(handle,handle->isp_rot_cfg,0x70,1,0x100);
        IspRegWM(handle,handle->isp_rot_cfg,0x50,1,0x100);
        IspRegWM(handle,handle->isp_rot_cfg,0x70,0,0x100);
        IspRegWM(handle,handle->isp_rot_cfg,0x50,0,0x100);
        if (!(MI_BOOL)(handle->isp_imgdma_cfg.dma420_cfg)->reg_sc_frm_w_dma_en)
            return 0;
        pVirtBase = handle->isp_imgdma_cfg.dma420_cfg;
        nVal = 0;
    }
    else
    {
        if ((MI_BOOL)(handle->isp_imgdma_cfg.dma420_cfg)->reg_sc_frm_w_dma_en)
            return 0;
        pVirtBase = handle->isp_imgdma_cfg.dma420_cfg;
        nVal = 1;
    }
    IspRegWM(handle,pVirtBase,2,nVal,0x8000);
    return 0;
}

int HalIspSwReset(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    s8 cVar1;

    if (isp_pipe == E_ISP_PIPE_1)
    {
        if (enable == 1)
        {
            cVar1 = '\n';
        }
        else
            cVar1 = 1;
        do
        {
            cVar1 = cVar1 + -1;
            IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)(enable == 0),1);
        } while (cVar1 != 0);
    }
    else if (isp_pipe == E_ISP_PIPE_2)
    {
        if (enable == 1)
        {
            cVar1 = '\n';
        }
        else
            cVar1 = 1;
        do
        {
            cVar1 = cVar1 + -1;
            IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)(enable == 0),1);
        } while (cVar1 != 0);
    }
    else if (isp_pipe == E_ISP_PIPE_0)
    {
        if (enable == 1)
        {
            cVar1 = '\n';
        }
        else
            cVar1 = 1;
        do
        {
            cVar1 = cVar1 + -1;
            IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)(enable == 0),1);
        } while (cVar1 != 0);
    }
    return 0;
}

int HalIspIrqResetSwIf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nMask;

    if (isp_pipe == E_ISP_PIPE_0)
    {
        nMask = 1;
    }
    else
    {
        if (isp_pipe != E_ISP_PIPE_1)
            return 0;
        nMask = 2;
    }
    IspRegWM(hnd,handle->isp0_cfg,0x12,(u16)(enable == 0),nMask);
    return 0;
}

void HalIspDscReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;
    u32 uVar2;

    uVar1 = _IspHalLogFlagEnabled(0x200);
    if (uVar1 != 0)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("dr.\n");
    }
    if ((int)(eResetFlag << 0x1f) < 0)
    {
        IspRegWM(hnd,handle->isp_dsc_cfg[1].enc1_cfg,2,0,1);
        IspRegWM(hnd,handle->isp_dsc_cfg[1].dec1_cfg,2,0,1);
        IspRegWM(hnd,handle->isp0_cfg,0x10,0,0x40);
        IspRegWM(hnd,handle->isp0_cfg,0x10,0,0x80);
    }
    if ((int)(eResetFlag << 0x1e) < 0)
    {
        IspRegWM(hnd,handle->isp0_cfg,0x10,1,0x40);
        IspRegWM(hnd,handle->isp0_cfg,0x10,1,0x80);
        IspRegWM(hnd,handle->isp_dsc_cfg[1].enc1_cfg,2,1,1);
        IspRegWM(hnd,handle->isp_dsc_cfg[1].dec1_cfg,2,1,1);
    }
}

void _HalIspCheckRstSgdma(HAL_ISP_HANDLE hnd, u32 nMode, u32 module)
{
    u8 u8En;
    int i;
    u8 uVar3;
    u32 uVar4;
    char *p0;
    volatile iford_reg_sgwdma *pstSgw;
    volatile iford_reg_sgrdma *pstSgr;
    u32 uVar10;
    u32 p0_00;
    volatile iford_reg_sgwdma *sgw_cfg_temp[3];
    volatile iford_reg_sgrdma *sgr_cfg_temp[3];
    IspHalHandle_t *handle = (void *)hnd;

    uVar10 = 0;
    do
    {
        sgw_cfg_temp[0] = NULL;
        sgw_cfg_temp[1] = NULL;
        sgw_cfg_temp[2] = NULL;
        sgr_cfg_temp[0] = NULL;
        sgr_cfg_temp[1] = NULL;
        sgr_cfg_temp[2] = NULL;
        if ((1 << (uVar10 & 0xff) & module) == 0)
            goto LAB_60018614;
        if (uVar10 == 0)
        {
            p0_00 = 0x27;
            sgw_cfg_temp[0] = handle->isp_tnr_dma_cfg.sgw_chn[0];
        LAB_600185ce:
            if (nMode != 0)
                goto LAB_600186a0;
            if (sgw_cfg_temp[0] == NULL)
            {
                p0_00 = 0;
            LAB_600187b0:
                if ((sgr_cfg_temp[0] != NULL) && (p0_00 != 0))
                {
                    sgr_cfg_temp[0]->reg_rreq_rst = 1;
                    if (sgr_cfg_temp[1] != NULL)
                        sgr_cfg_temp[1]->reg_rreq_rst = 1;
                    uVar3 = sstar_miu_module_reset_byid(p0_00,0);
                    if ((uVar3 != 0) && (uVar4 = IspLogGetEn(), p0 = "%d R reset fail!", (int)(uVar4 << 0x1e) < 0))
                        goto LAB_60018610;
                }
            }
            else
            {
                sgw_cfg_temp[0]->reg_wreq_rst = 1;
                if ((sgw_cfg_temp[1] != NULL) && (sgw_cfg_temp[1]->reg_wreq_rst = 1, sgw_cfg_temp[2] != NULL))
                    sgw_cfg_temp[2]->reg_wreq_rst = 1;
                uVar3 = sstar_miu_module_reset_byid(p0_00,1);
                if ((uVar3 != 0) && (uVar4 = IspLogGetEn(), (int)(uVar4 << 0x1e) < 0))
                {
                    p0 = "%d W reset fail!";
                LAB_60018610:
                    CamOsPrintf(p0,p0_00);
                }
            }
        }
        else
        {
            if (uVar10 == 1)
            {
                p0_00 = 0x20;
                sgw_cfg_temp[0] = handle->isp_3dnr_dma_cfg.sgw_chn[0];
                sgw_cfg_temp[1] = handle->isp_3dnr_dma_cfg.sgw_chn[1];
                goto LAB_600185ce;
            }
            if (uVar10 == 2)
            {
                p0_00 = 0x26;
                sgw_cfg_temp[0] = handle->isp_wdr_dma_cfg.sgw_chn[0];
                sgw_cfg_temp[1] = handle->isp_wdr_dma_cfg.sgw_chn[1];
                sgw_cfg_temp[2] = handle->isp_wdr_dma_cfg.sgw_chn[2];
                goto LAB_600185ce;
            }
            if (uVar10 == 3)
            {
                p0_00 = 0x24;
                sgw_cfg_temp[0] = handle->isp_imgdma_cfg.sgw420_chn[0];
                sgw_cfg_temp[1] = handle->isp_imgdma_cfg.sgw420_chn[1];
                sgw_cfg_temp[2] = handle->isp_imgdma_cfg.sgw420_chn[2];
                goto LAB_600185ce;
            }
            if (uVar10 == 4)
            {
                p0_00 = 0x21;
                sgw_cfg_temp[0] = handle->isp_wdma_cfg[0].sgw_chn[0];
                sgw_cfg_temp[1] = handle->isp_wdma_cfg[0].sgw_chn[1];
                goto LAB_600185ce;
            }
            sgr_cfg_temp[0] = handle->isp_rdma_cfg[0].sgr_chn[0];
            sgr_cfg_temp[1] = handle->isp_rdma_cfg[0].sgr_chn[1];
            if (nMode == 0)
            {
                p0_00 = 0x21;
                goto LAB_600187b0;
            }
        LAB_600186a0:
            if (nMode == 1)
            {
                for (i = 0; i < 3 && sgw_cfg_temp[i] != NULL; i++)
                {
                    pstSgw = sgw_cfg_temp[i];
                    u8En = pstSgw->reg_wdma_en;
                    pstSgw->reg_wdma_en = 1;
                    pstSgw->reg_wreq_rst = 1;
                    pstSgw->reg_swrst_eng = 1;
                    pstSgw->reg_swrst_axi = 1;
                    pstSgw->reg_swrst_top = 1;
                    pstSgw->reg_swrst_eng = 0;
                    pstSgw->reg_swrst_axi = 0;
                    pstSgw->reg_swrst_top = 0;
                    pstSgw->reg_wstatus_clr = 1;
                    pstSgw->reg_wevent_clr = 0xff;
                    pstSgw->reg_waddr_fifo_push = 1;
                    pstSgw->reg_wreq_rst = 0;
                    pstSgw->reg_wdma_en = u8En;
                }
                for (i = 0; i < 3 && sgr_cfg_temp[i] != NULL; i++)
                {
                    pstSgr = sgr_cfg_temp[i];
                    u8En = pstSgr->reg_rdma_en;
                    pstSgr->reg_rdma_en = 1;
                    pstSgr->reg_rreq_rst = 1;
                    pstSgr->reg_swrst_eng = 1;
                    pstSgr->reg_swrst_axi = 1;
                    pstSgr->reg_swrst_top = 1;
                    pstSgr->reg_swrst_eng = 0;
                    pstSgr->reg_swrst_axi = 0;
                    pstSgr->reg_swrst_top = 0;
                    pstSgr->reg_rstatus_clr = 1;
                    pstSgr->reg_revent_clr = 0xff;
                    pstSgr->reg_raddr_fifo_push = 1;
                    pstSgr->reg_rreq_rst = 0;
                    pstSgr->reg_rdma_en = u8En;
                }
            }
        }
    LAB_60018614:
        uVar10 = uVar10 + 1;
        if (uVar10 == 6)
            return;
    } while ( 1 );
}

int HalIspWdmaSwReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}


int HalIspDma420SwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    s8 cVar1;

    if (enable == 1)
    {
        cVar1 = '\n';
    }
    else
        cVar1 = 1;
    do
    {
        cVar1 = cVar1 + -1;
        IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)(enable == 0),0x10);
    } while (cVar1 != 0);
    return 0;
}

int HalIspRotationSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    s8 cVar1;

    if (enable == 1)
    {
        cVar1 = '\n';
    }
    else
        cVar1 = 1;
    do
    {
        cVar1 = cVar1 + -1;
        IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)(enable == 0),4);
    } while (cVar1 != 0);
    return 0;
}

int HalIspRotationReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    IspHalHandle_t *handle = (void *)hnd;
    s8 cVar1;

    if ((int)(eResetFlag << 0x1f) < 0)
    {
        cVar1 = '\n';
        do
        {
            cVar1 = cVar1 + -1;
            IspRegWM(hnd,handle->isp0_cfg,0x10,0,4);
        } while (cVar1 != 0);
        IspRegWM(hnd,handle->isp_rot_cfg,0x50,1,0x100);
        IspRegWM(hnd,handle->isp_rot_cfg,0x70,1,0x100);
        IspRegPoll(hnd,handle->isp_rot_cfg,0x4e,0,0xff00,40000);
        IspRegPoll(hnd,handle->isp_rot_cfg,0x6e,0,0xff00,40000);
    }
    if ((int)(eResetFlag << 0x1e) < 0)
    {
        IspRegWM(hnd,handle->isp_rot_cfg,0x50,0,0x100);
        IspRegWM(hnd,handle->isp_rot_cfg,0x70,0,0x100);
        IspRegWM(hnd,handle->isp0_cfg,0x10,1,4);
    }
    return 0;
}

int HalIspTnrSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    MI_BOOL bVar1;
    s8 cVar2;

    bVar1 = enable == 0;
    cVar2 = 1;
    IspRegWM(hnd,handle->isp_dsc_cfg[1].enc1_cfg,2,(u16)bVar1,1);
    IspRegWM(hnd,handle->isp_dsc_cfg[1].dec1_cfg,2,(u16)bVar1,1);
    IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)bVar1,0x40);
    IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)bVar1,0x80);
    if (enable == 1)
        cVar2 = '\n';
    do
    {
        cVar2 = cVar2 + -1;
        IspRegWM(hnd,handle->isp0_cfg,0x10,(u16)bVar1,0x20);
    } while (cVar2 != 0);
    return 0;
}

int HalIspEnableDblBuf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;

    if (enable == 0)
    {
        IspRegWM(handle,handle->isp0_cfg,0x18,1,0x8000);
    }
    else
        IspRegWM(handle,handle->isp0_cfg,0x18,0,0x8000);
    IspRegWM(handle,handle->isp0_cfg,0x18,0,2);
    return 0;
}

int HalIspIsp2SclEnable(HAL_ISP_HANDLE hnd, u8 enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP2SC_EN, (enable != 0));
    return 0;
}

int HalIspIsp12SclEnable(HAL_ISP_HANDLE hnd, u8 enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP12SC_EN, enable);
    return 0;
}

int HalIspDpcClkEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;
    u16 nVal;

    uVar1 = _IspHalLogFlagEnabled(0x8000);
    if (uVar1 == 0)
    {
        nVal = (u16)(enable != 0);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x20);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,1);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,2);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x80);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x100);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x200);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x400);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x800);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x1000);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x2000);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x4000);
        IspRegWM(hnd,handle->isp0_cfg,8,nVal,0x8000);
    }
    return 0;
}

int HalIspWdrClkEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    if (!_IspHalLogFlagEnabled(0x8000) && g_u8WdrEnable)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, enable ? 1 : 0);

    return 0;
}

int HalIspInterfaceClkEnable(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nMask;

    if (isp_pipe == E_ISP_PIPE_1)
    {
        nMask = 2;
    }
    else if (isp_pipe == E_ISP_PIPE_2)
    {
        nMask = 4;
    }
    else
    {
        if (isp_pipe != E_ISP_PIPE_0)
            return -1;
        nMask = 1;
    }
    IspRegWM(hnd,handle->isp0_cfg,10,(u16)(enable != 0),nMask);
    return 0;
}

int HalIspAeSetIntBlockRowNum(HAL_ISP_HANDLE hnd, volatile u32 u4Num)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nVal;

    if (u4Num < 0x80)
    {
        nVal = (u16)u4Num;
    }
    else
        nVal = 0x7f;
    IspRegWM(hnd,handle->isp_sta_cfg,0x2c,nVal,0x7f);
    return 0;
}

int HalIspAeSetDgainP0(HAL_ISP_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc0_cfg, DOBC_REG_DOBC_AE_EN, enable1 != 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc0_cfg, DOBC_REG_DOBC_AE_GAIN_0, dgain1);
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc0_cfg, DOBC_REG_DOBC_AE_GAIN_1, ((u32)(dgain1 << 0xE)) >> 0x1E);

    return 0;
}

int HalIspAeSetDgainP1(HAL_ISP_HANDLE hnd, int enable, int dgain)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_gain1_cfg,0x20,(u16)(enable != 0),1);
    IspRegWM(hnd,handle->isp_gain1_cfg,0x22,(u16)dgain,0xffff);
    IspRegWM(hnd,handle->isp_gain1_cfg,0x24,(u16)((u32)(dgain << 0xe) >> 0x1e),3);
    return 0;
}

int HalIspAeSetDgainP2(HAL_ISP_HANDLE hnd, int enable, int dgain)
{
    return 0;
}

int HalIspAeSetDgainPost(HAL_ISP_HANDLE hnd, int enable, int dgain)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc1_cfg, DOBC_REG_DOBC_AE_EN, enable != 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc1_cfg, DOBC_REG_DOBC_AE_GAIN_0, dgain);
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc1_cfg, DOBC_REG_DOBC_AE_GAIN_1, ((u32)(dgain << 0xE)) >> 0x1E);

    return 0;
}

int HalIspAeStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_AE_EN, enable);

    return 0;
}

int HalIspAeSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT_e eSource)
{
    u32 uVar1;
    int iVar2;
    IspHalHandle_t *handle = (void *)hnd;

    if ((eSource < E_AE_SOURCE_FROM_P0_OBC_BF_HDR) || (E_AE_SOURCE_FROM_P1_WBG_BF_HDR < eSource))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] line:0x%d error.\n","HalIspAeSourceSelect",0x1146);
        iVar2 = -1;
    }
    else
    {
        IspRegWM(handle,handle->isp_sta_cfg,6,(u16)eSource,0xf);
        iVar2 = 0;
    }
    return iVar2;
}

int HalIspAeSetWin(HAL_ISP_HANDLE hnd, ISP_AE_WIN win)
{
    int iVar1;
    u32 b;
    int iVar2;
    u32 uVar3;
    u32 b_00;
    u32 b_01;
    u32 b_02;
    int iVar4;
    u16 local_34;
    u16 local_32;
    MS_U16 local_30;
    MS_U16 local_2e;
    u16 local_2c;
    u16 local_2a;
    IspHalHandle_t *handle = (void *)hnd;

    local_34 = win.u2BlkSize_x;
    uVar3 = *(u32 *)&win & 0xffff;
    local_32 = win.u2BlkSize_y;
    iVar2 = (int)(uVar3 + 1) >> 1;
    iVar1 = (int)(local_32 + 1) >> 1;
    b = (u32)(local_32 >> 1) * iVar2;
    b_02 = iVar1 * (u32)(local_34 >> 1);
    iVar4 = local_32 * uVar3;
    b_00 = (u32)(local_34 >> 1) * (u32)(local_32 >> 1);
    b_01 = iVar1 * iVar2;
    uVar3 = ((u32)(0x640000) / (u32)(b));
    IspRegWM(handle,handle->isp_sta_cfg,0x70,(short)((uVar3 + 0x32) / 100) - 1,0xffff);
    uVar3 = ((u32)(0x640000) / (u32)(iVar4 - (b + b_02)));
    IspRegWM(handle,handle->isp_sta_cfg,0x72,(short)((uVar3 + 0x32) / 100) - 1,0xffff);
    uVar3 = ((u32)(0x640000) / (u32)(b_02));
    IspRegWM(handle,handle->isp_sta_cfg,0x74,(short)((uVar3 + 0x32) / 100) - 1,0xffff);
    uVar3 = ((u32)(0x640000) / (u32)(b_00));
    IspRegWM(handle,handle->isp_sta_cfg,0x76,(short)((uVar3 + 0x32) / 100) - 1,0xffff);
    uVar3 = ((u32)(0x640000) / (u32)((iVar4 - b_00) - b_01));
    IspRegWM(handle,handle->isp_sta_cfg,0x78,(short)((uVar3 + 0x32) / 100) - 1,0xffff);
    uVar3 = ((u32)(0x640000) / (u32)(b_01));
    IspRegWM(handle,handle->isp_sta_cfg,0x7a,(short)((uVar3 + 0x32) / 100) - 1,0xffff);
    IspRegWM(handle,handle->isp_sta_cfg,0x60,local_34 - 1,0x7f);
    IspRegWM(handle,handle->isp_sta_cfg,0x62,local_32 - 1,0x7f);
    local_30 = win.u2BlkNum_x;
    IspRegWM(handle,handle->isp_sta_cfg,100,local_30 - 1,0x7f);
    local_2e = win.u2BlkNum_y;
    IspRegWM(handle,handle->isp_sta_cfg,0x66,local_2e - 1,0x7f);
    local_2c = win.u2BlkOfst_h;
    IspRegWM(handle,handle->isp_sta_cfg,0x68,local_2c,0xfff);
    local_2a = win.u2BlkOfst_v;
    IspRegWM(handle,handle->isp_sta_cfg,0x6a,local_2a,0xfff);
    IspRegWM(handle,handle->isp_sta_cfg,0x7c,0,0xf);
    return 0;
}

int HalIspAeSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_STATIS_BASE_1, miu_addr >> 20);

    return 0;
}

int HalIspAwbStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_AWB_EN, enable);

    return 0;
}

int HalIspAwbGetStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL *penable)
{
    *penable = ISP_HND(hnd)->isp_sta_cfg->reg_isp_statis_awb_en;

    return 0;
}

int HalIspAeAwbStatsMode(HAL_ISP_HANDLE hnd, ISP_AEAWB_STATS_MODE_e mode)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nVal;

    nVal = (u16)mode;
    IspRegWM(hnd,handle->isp_sta_cfg,2,nVal,1);
    IspRegWM(hnd,handle->isp_sta_cfg,2,nVal,0x10);
    IspRegWM(hnd,handle->isp_sta_cfg,2,nVal,0x100);
    IspRegWM(hnd,handle->isp_sta_cfg,2,nVal,0x200);
    IspRegWM(hnd,handle->isp_sta_cfg,2,nVal,0x1000);
    return 0;
}

int HalIspAwbSetWin(HAL_ISP_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win)
{
    u32 uVar1;
    u16 nVal;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u64 uVar5;
    u64 uVar6;
    u16 local_44;
    u16 local_40;
    IspHalHandle_t *handle = (void *)hnd;

    uVar3 = (u32)win.u2BlkVaild_x;
    uVar5 = (((u64)((u32)(tImgSize.w + 1) % (u32)((u32)win.u2BlkNum_x)) << 32) | ((u32)(tImgSize.w + 1) / (u32)((u32)win.u2BlkNum_x)));
    uVar2 = (u32)win.u2BlkVaild_y;
    uVar6 = (((u64)((u32)(tImgSize.h + 1) % (u32)((u32)win.u2BlkNum_y)) << 32) | ((u32)(tImgSize.h + 1) / (u32)((u32)win.u2BlkNum_y)));
    if (uVar3 < 4)
    {
        uVar3 = 4;
    }
    else if ((u32)uVar5 <= uVar3)
        uVar3 = (u32)uVar5;
    if (uVar2 < 2)
    {
        uVar2 = 2;
    }
    else if ((u32)uVar6 <= uVar2)
        uVar2 = (u32)uVar6;
    uVar4 = (uVar2 & 0xfffffffe) * (uVar3 & 0xfffffffe);
    if (uVar4 < 4)
    {
        uVar1 = 1;
    }
    else
        uVar1 = uVar4 >> 2;
    uVar1 = ((u32)(0x10000) / (u32)(uVar1));
    if (uVar4 < 2)
    {
        uVar4 = 1;
    }
    else
        uVar4 = uVar4 >> 1;
    local_40 = (u16)win.AccEnhanceRatio * (short)uVar1 - 1;
    IspRegWM(handle,handle->isp_sta_cfg,0x88,(u16)(u32)(uVar5 >> 0x21),0xfff);
    local_44 = (u16)(u32)(uVar6 >> 0x21);
    IspRegWM(handle,handle->isp_sta_cfg,0x8a,local_44,0xfff);
    IspRegWM(handle,handle->isp_sta_cfg,0x84,win.u2BlkNum_x - 1,0x7f);
    IspRegWM(handle,handle->isp_sta_cfg,0x86,win.u2BlkNum_y - 1,0x7f);
    IspRegWM(handle,handle->isp_sta_cfg,0x80,(short)uVar5 - 1,0x3ff);
    IspRegWM(handle,handle->isp_sta_cfg,0x82,(short)uVar6 - 1,0x3ff);
    IspRegWM(handle,handle->isp_sta_cfg,0xa0,local_40,0xffff);
    uVar4 = ((u32)(0x10000) / (u32)(uVar4));
    nVal = (short)uVar4 * (u16)win.AccEnhanceRatio - 1;
    IspRegWM(handle,handle->isp_sta_cfg,0xa2,nVal,0xffff);
    IspRegWM(handle,handle->isp_sta_cfg,0xa4,local_40,0xffff);
    IspRegWM(handle,handle->isp_sta_cfg,0xa6,local_40,0xffff);
    IspRegWM(handle,handle->isp_sta_cfg,0xa8,nVal,0xffff);
    IspRegWM(handle,handle->isp_sta_cfg,0xaa,local_40,0xffff);
    IspRegWM(handle,handle->isp_sta_cfg,0x90,(short)(uVar3 & 0xfffffffe) - 1,0x3ff);
    IspRegWM(handle,handle->isp_sta_cfg,0x92,(short)(uVar2 & 0xfffffffe) - 1,0x3ff);
    IspRegWM(handle,handle->isp_sta_cfg,0xac,4,0xf);
    return 0;
}

int HalIspAwbSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource)
{
    u32 uVar1;
    int iVar2;
    u16 nVal;
    IspHalHandle_t *handle = (void *)hnd;

    if ((eSource < E_AWB_SOURCE_P0_OBC_BF_HDR) || (E_AWB_SOURCE_P1_OBC_BF_HDR < eSource))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] line:0x%d error.\n","HalIspAwbSourceSelect",0x11e7);
        iVar2 = -1;
    }
    else
    {
        if (eSource < 9)
        {
            nVal = (u16)eSource;
        }
        else
            nVal = 8;
        IspRegWM(handle,handle->isp_sta_cfg,8,nVal,0xf);
        IspRegWM(handle,handle->isp_sta_cfg,0xae,8,0xf);
        iVar2 = 0;
    }
    return iVar2;
}

int HalIspAwbGetSourceSelect(HAL_ISP_HANDLE hnd, ISP_AWB_SOURCE_SELECT_e *peSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *peSource = handle->isp_sta_cfg->reg_isp_awb_in_mode;

    return 0;
}

int HalIspAwbSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_STATIS_BASE_1, miu_addr >> 20);

    return 0;
}

int HalIspAfStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_HIGH_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_LOW_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_LUMA_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELV_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELH_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBEL_YSAT_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_LUMA_LOW_CLIP, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_LUMA_HIGH_CLIP, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELV_1ST_LOW_CLIP, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELV_1ST_HIGH_CLIP, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELV_2ND_LOW_CLIP, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELV_2ND_HIGH_CLIP, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELH_1ST_LOW_CLIP, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELH_1ST_HIGH_CLIP, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELH_2ND_LOW_CLIP, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_SOBELH_2ND_HIGH_CLIP, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_ERODED, 15);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_FLDG_MODE, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X0, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X1, 0x2cc);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X2, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X3, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X4, 0x3ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y0, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y1, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y2, 0xdc);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y3, 0xdc);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y4, 0xdc);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE0, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE1, 0xb4);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE2, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE3, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S0, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S1, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S2, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S3, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S4, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S5, 7);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S6, 7);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_S7, 7);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V0, 0xff);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V1, 0xfa);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V2, 0xf0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V3, 0xdc);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V4, 0x80);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V5, 0x80);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V6, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V7, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V8, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_FIR_B0, 0x3f);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_FIR_B1, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_FIR_B2, 0x3f);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_FIR_SHIFT, 1);
    return 0;
}

int HalIspAfSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT_e eSource)
{
    u32 uVar1;
    int iVar2;
    IspHalHandle_t *handle = (void *)hnd;

    if (eSource < 8)
    {
        IspRegWM(handle,handle->isp_af_cfg,0xce,(u16)eSource,0xf);
        iVar2 = 0;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] line:0x%d error.\n","HalIspAfSourceSelect",0x1256);
        iVar2 = -1;
    }
    return iVar2;
}

int HalIspAfGetSourceSelect(HAL_ISP_HANDLE hnd, u8 *eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *eSource = handle->isp_af_cfg->reg_isp_af_in_mode;

    return 0;
}

int HalIspAfSetRoiMode(HAL_ISP_HANDLE hnd, HAL_ISP_AF_ROI_MODE_e mode, u32 vertical_block_number)
{
    u32 uVar1;
    u16 nVal;
    IspHalHandle_t *handle = (void *)hnd;

    if (mode == E_AF_ROI_MODE_NORMAL)
    {
        IspRegWM(handle,handle->isp_af_cfg,8,0,0x400);
        nVal = 0;
    }
    else
    {
        if (mode != E_AF_ROI_MODE_MATRIX)
            return 0;
        if ((vertical_block_number == 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
            CamOsPrintf("[%s] line:0x%d error.\n","HalIspAfSetRoiMode",0x1277);
        IspRegWM(handle,handle->isp_af_cfg,8,1,0x400);
        uVar1 = vertical_block_number - 1;
        if (0xe < uVar1)
            uVar1 = 0xf;
        nVal = (u16)uVar1;
    }
    IspRegWM(handle,handle->isp_af_cfg,0xce,nVal,0xf00);
    return 0;
}

int HalIspAfGetRoiMode(HAL_ISP_HANDLE hnd, volatile HAL_ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number)
{
    *pmode = ISP_HND(hnd)->isp_af_cfg->reg_af_roi_mode;
    *pvertical_block_number = (ISP_HND(hnd)->isp_af_cfg->reg_af_blk_num_v_m1) + 1;

    return 0;
}

int HalIspAfSetBnr(HAL_ISP_HANDLE hnd, const IspAfBnr_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_BNR_EN, pData->bnr_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_NR_FILTER_STR, pData->filter_str);

    return 0;
}

int HalIspAfGetBnr(HAL_ISP_HANDLE hnd, volatile IspAfBnr_t *pData)
{
    pData->bnr_en = ISP_HND(hnd)->isp_af_cfg->reg_af_bnr_en;
    pData->filter_str = ISP_HND(hnd)->isp_af_cfg->reg_af_nr_filter_str;

    return 0;
}

int HalIspAfSetYParam(HAL_ISP_HANDLE hnd, u8 r, u8 g, u8 b)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_KR_VALUE, r);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_KGR_VALUE, g);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_KGB_VALUE, g);
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AF_KB_VALUE, b);

    return 0;
}

int HalIspAfGetYParam(HAL_ISP_HANDLE hnd, u8 *r, u8 *g, u8 *b)
{
    *r = ISP_HND(hnd)->isp_af_cfg->reg_af_kr_value;
    *g = ISP_HND(hnd)->isp_af_cfg->reg_af_kgr_value;
    *b = ISP_HND(hnd)->isp_af_cfg->reg_af_kb_value;

    return 0;
}

int HalIspAfSetPreFilter(HAL_ISP_HANDLE hnd, const IspAfPreFilter_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_EN, pData->iir1_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_COR, pData->iir1_cor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_HOR, pData->iir1_hor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_VERT, pData->iir1_vert);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_CENT, pData->iir1_cent);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_S, pData->iir1_div);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_EN, pData->iir2_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_COR, pData->iir2_cor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_HOR, pData->iir2_hor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_VERT, pData->iir2_vert);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_CENT, pData->iir2_cent);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_S, pData->iir2_div);

    return 0;
}

int HalIspAfGetPreFilter(HAL_ISP_HANDLE hnd, volatile IspAfPreFilter_t *pData)
{
    pData->iir1_en = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfh_en;
    pData->iir1_cor = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfh_cor;
    pData->iir1_hor = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfh_hor;
    pData->iir1_vert = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfh_vert;
    pData->iir1_cent = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfh_cent;
    pData->iir1_div = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfh_s;
    pData->iir2_en = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfl_en;
    pData->iir2_cor = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfl_cor;
    pData->iir2_hor = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfl_hor;
    pData->iir2_vert = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfl_vert;
    pData->iir2_cent = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfl_cent;
    pData->iir2_div = ISP_HND(hnd)->isp_af1_cfg->reg_af_pfl_s;

    return 0;
}

int HalIspAfSetFirFilter(HAL_ISP_HANDLE hnd, const IspAfFirFilter_t *pData)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u8 sft;
    u8 b0;
    u8 b1;
    u8 b2;

    b0 = (pData->fir_b0 > 31) ? 0 : pData->fir_b0;
    b1 = (pData->fir_b1 > 31) ? 0 : pData->fir_b1;
    b2 = (pData->fir_b2 > 31) ? 0 : pData->fir_b2;

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_FIR_B0, pData->fir_b0);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_FIR_B1, pData->fir_b1);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_FIR_B2, pData->fir_b2);

    b0 = (b0 > b1) ? b0 : b1;
    b0 = (b0 > b2) ? b0 : b2;
    for (sft = 0; (1 << sft) < b0; sft++)
        ;
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_FIR_SHIFT, sft);

    return 0;
}

int HalIspAfGetFirFilter(HAL_ISP_HANDLE hnd, volatile IspAfFirFilter_t *pData)
{
    pData->fir_b0 = ISP_HND(hnd)->isp_af_cfg->reg_af_fir_b0;
    pData->fir_b1 = ISP_HND(hnd)->isp_af_cfg->reg_af_fir_b1;
    pData->fir_b2 = ISP_HND(hnd)->isp_af_cfg->reg_af_fir_b2;

    return 0;
}

int HalIspAfSetYMap(HAL_ISP_HANDLE hnd, const IspAfYMap_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_EN, pData->ymap_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S0, pData->ymap_x[0]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S1, pData->ymap_x[1]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S2, pData->ymap_x[2]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S3, pData->ymap_x[3]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S4, pData->ymap_x[4]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S5, pData->ymap_x[5]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S6, pData->ymap_x[6]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_S7, pData->ymap_x[7]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V0, pData->ymap_y[0]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V1, pData->ymap_y[1]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V2, pData->ymap_y[2]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V3, pData->ymap_y[3]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V4, pData->ymap_y[4]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V5, pData->ymap_y[5]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V6, pData->ymap_y[6]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V7, pData->ymap_y[7]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_V8, pData->ymap_y[8]);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_FILTER, pData->ymap_filter_source);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YMAP_LUM, pData->luma_source);

    return 0;
}

int HalIspAfGetYMap(HAL_ISP_HANDLE hnd, volatile IspAfYMap_t *pData)
{

    return 0;
}

int HalIspAfSetLdg(HAL_ISP_HANDLE hnd, const IspAfLdg_t *pData)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IH_GAIN_EN, pData->iir1_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IL_GAIN_EN, pData->iir2_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FH_GAIN_EN, pData->fir1_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FL_GAIN_EN, pData->fir2_en);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X0, pData->iir_curve_x[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X1, pData->iir_curve_x[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X2, pData->iir_curve_x[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X3, pData->iir_curve_x[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X4, pData->iir_curve_x[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_X5, pData->iir_curve_x[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y0, pData->iir_curve_y[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y1, pData->iir_curve_y[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y2, pData->iir_curve_y[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y3, pData->iir_curve_y[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y4, pData->iir_curve_y[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_Y5, pData->iir_curve_y[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X0, pData->fir_curve_x[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X1, pData->fir_curve_x[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X2, pData->fir_curve_x[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X3, pData->fir_curve_x[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X4, pData->fir_curve_x[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_X5, pData->fir_curve_x[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y0, pData->fir_curve_y[0]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y1, pData->fir_curve_y[1]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y2, pData->fir_curve_y[2]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y3, pData->fir_curve_y[3]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y4, pData->fir_curve_y[4]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_Y5, pData->fir_curve_y[5]);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE0, (((pData->iir_curve_y[1] - pData->iir_curve_y[0]) * 256) / (pData->iir_curve_x[1] - pData->iir_curve_x[0])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE1, (((pData->iir_curve_y[2] - pData->iir_curve_y[1]) * 256) / (pData->iir_curve_x[2] - pData->iir_curve_x[1])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE2, (((pData->iir_curve_y[3] - pData->iir_curve_y[2]) * 256) / (pData->iir_curve_x[3] - pData->iir_curve_x[2])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE3, (((pData->iir_curve_y[4] - pData->iir_curve_y[3]) * 256) / (pData->iir_curve_x[4] - pData->iir_curve_x[3])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_ILDG_SLOPE4, (((pData->iir_curve_y[5] - pData->iir_curve_y[4]) * 256) / (pData->iir_curve_x[5] - pData->iir_curve_x[4])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE0, (((pData->fir_curve_y[1] - pData->fir_curve_y[0]) * 256) / (pData->fir_curve_x[1] - pData->fir_curve_x[0])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE1, (((pData->fir_curve_y[2] - pData->fir_curve_y[1]) * 256) / (pData->fir_curve_x[2] - pData->fir_curve_x[1])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE2, (((pData->fir_curve_y[3] - pData->fir_curve_y[2]) * 256) / (pData->fir_curve_x[3] - pData->fir_curve_x[2])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE3, (((pData->fir_curve_y[4] - pData->fir_curve_y[3]) * 256) / (pData->fir_curve_x[4] - pData->fir_curve_x[3])) & 0xFFF);
    ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_FLDG_SLOPE4, (((pData->fir_curve_y[5] - pData->fir_curve_y[4]) * 256) / (pData->fir_curve_x[5] - pData->fir_curve_x[4])) & 0xFFF);
    return 0;
}

int HalIspAfGetLdg(HAL_ISP_HANDLE hnd, volatile IspAfLdg_t *pData)
{

    return 0;
}

int HalIspAfSetPeakMode(HAL_ISP_HANDLE hnd, const IspAfPeakMode_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_MODEH_EN, pData->iir1_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_MODEL_EN, pData->iir2_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_SUBSAMPLE, pData->subsample);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_OVERLAP, pData->overlap);

    return 0;
}

int HalIspAfGetPeakMode(HAL_ISP_HANDLE hnd, volatile IspAfPeakMode_t *pData)
{
    pData->iir1_en = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_modeh_en;
    pData->iir2_en = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_model_en;
    pData->subsample = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_subsample;
    pData->overlap = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_overlap;

    return 0;
}

int HalIspAfSetGMode(HAL_ISP_HANDLE hnd, const IspAfGMode_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_AFGMODE_EN, pData->gmode_en);

    return 0;
}

int HalIspAfGetGMode(HAL_ISP_HANDLE hnd, volatile IspAfGMode_t *pData)
{
    pData->gmode_en = ISP_HND(hnd)->isp_af_cfg->reg_afgmode_en;

    return 0;
}

int HalIspAfGetNumWins(HAL_ISP_HANDLE hnd, volatile int *num)
{
    *num = 0;

    return 0;
}

int HalIspAfSetWins(HAL_ISP_HANDLE hnd, ISP_AF_WIN win, int idx, u8 af_src, u8 gmode_en)
{
    static IspRegIndexTableWM_t stAfSetWinsIsp5RegTable[64] = { {.nOffsetReg = 28, .nMaskReg = 4095}, {.nOffsetReg = 32, .nMaskReg = 4095}, {.nOffsetReg = 30, .nMaskReg = 4095}, {.nOffsetReg = 34, .nMaskReg = 4095}, {.nOffsetReg = 36, .nMaskReg = 4095}, {.nOffsetReg = 40, .nMaskReg = 4095}, {.nOffsetReg = 38, .nMaskReg = 4095}, {.nOffsetReg = 42, .nMaskReg = 4095}, {.nOffsetReg = 44, .nMaskReg = 4095}, {.nOffsetReg = 48, .nMaskReg = 4095}, {.nOffsetReg = 46, .nMaskReg = 4095}, {.nOffsetReg = 50, .nMaskReg = 4095}, {.nOffsetReg = 52, .nMaskReg = 4095}, {.nOffsetReg = 56, .nMaskReg = 4095}, {.nOffsetReg = 54, .nMaskReg = 4095}, {.nOffsetReg = 58, .nMaskReg = 4095}, {.nOffsetReg = 60, .nMaskReg = 4095}, {.nOffsetReg = 64, .nMaskReg = 4095}, {.nOffsetReg = 62, .nMaskReg = 4095}, {.nOffsetReg = 66, .nMaskReg = 4095}, {.nOffsetReg = 68, .nMaskReg = 4095}, {.nOffsetReg = 72, .nMaskReg = 4095}, {.nOffsetReg = 70, .nMaskReg = 4095}, {.nOffsetReg = 74, .nMaskReg = 4095}, {.nOffsetReg = 76, .nMaskReg = 4095}, {.nOffsetReg = 80, .nMaskReg = 4095}, {.nOffsetReg = 78, .nMaskReg = 4095}, {.nOffsetReg = 82, .nMaskReg = 4095}, {.nOffsetReg = 84, .nMaskReg = 4095}, {.nOffsetReg = 88, .nMaskReg = 4095}, {.nOffsetReg = 86, .nMaskReg = 4095}, {.nOffsetReg = 90, .nMaskReg = 4095}, {.nOffsetReg = 92, .nMaskReg = 4095}, {.nOffsetReg = 96, .nMaskReg = 4095}, {.nOffsetReg = 94, .nMaskReg = 4095}, {.nOffsetReg = 98, .nMaskReg = 4095}, {.nOffsetReg = 100, .nMaskReg = 4095}, {.nOffsetReg = 104, .nMaskReg = 4095}, {.nOffsetReg = 102, .nMaskReg = 4095}, {.nOffsetReg = 106, .nMaskReg = 4095}, {.nOffsetReg = 108, .nMaskReg = 4095}, {.nOffsetReg = 112, .nMaskReg = 4095}, {.nOffsetReg = 110, .nMaskReg = 4095}, {.nOffsetReg = 114, .nMaskReg = 4095}, {.nOffsetReg = 116, .nMaskReg = 4095}, {.nOffsetReg = 120, .nMaskReg = 4095}, {.nOffsetReg = 118, .nMaskReg = 4095}, {.nOffsetReg = 122, .nMaskReg = 4095}, {.nOffsetReg = 124, .nMaskReg = 4095}, {.nOffsetReg = 128, .nMaskReg = 4095}, {.nOffsetReg = 126, .nMaskReg = 4095}, {.nOffsetReg = 130, .nMaskReg = 4095}, {.nOffsetReg = 132, .nMaskReg = 4095}, {.nOffsetReg = 136, .nMaskReg = 4095}, {.nOffsetReg = 134, .nMaskReg = 4095}, {.nOffsetReg = 138, .nMaskReg = 4095}, {.nOffsetReg = 140, .nMaskReg = 4095}, {.nOffsetReg = 144, .nMaskReg = 4095}, {.nOffsetReg = 142, .nMaskReg = 4095}, {.nOffsetReg = 146, .nMaskReg = 4095}, {.nOffsetReg = 148, .nMaskReg = 4095}, {.nOffsetReg = 152, .nMaskReg = 4095}, {.nOffsetReg = 150, .nMaskReg = 4095}, {.nOffsetReg = 154, .nMaskReg = 4095}, };
    IspHalHandle_t *handle = (void *)hnd;
    u32 uVar1;
    int iVar2;
    u32 v3;
    int iVar3;
    u32 v5;
    u32 v2;
    v2 = (win.x_start >> 2) << 1;
    v5 = win.y_end - 2;
    v3 = (win.x_end >> 2) * 2 - 1U;
    if ((int)v3 < 1)
        v3 = 1;
    if ((int)v5 < 1)
        v5 = 1;
    if (gmode_en == 1)
    {
        v3 = win.x_end - 1;
        v2 = win.x_start;
        if ((int)v3 < 1)
            v3 = 1;
    }
    else if (af_src == 0)
    {
        if (g_uIspDnrBnRatio == 1)
        {
            iVar2 = (win.x_start + 3) >> 2;
            iVar3 = (win.x_end + 3) >> 2;
        }
        else
        {
            if (g_uIspDnrBnRatio != 2)
                goto LAB_6001a846;
            iVar2 = (win.x_start + 7) >> 3;
            iVar3 = (win.x_end + 7) >> 3;
        }
        v2 = iVar2 << 1;
        v3 = iVar3 * 2 - 3;
        if ((int)v3 < 1)
            v3 = 1;
        v5 = ((win.y_end + 3) >> 2) * 2 - 2U;
        win.y_start = ((win.y_start + 3) >> 2) << 1;
        if ((int)v5 < 1)
            v5 = 1;
    }
LAB_6001a846:
    if ((v3 < v2) || (v5 < (u32)win.y_start))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] win:%d x start:%d end:%d, y start:%d end:%d error.\n","HalIspAfSetWins",idx, v2,v3,win.y_start,v5);
        iVar2 = -1;
    }
    else
    {
        iVar2 = idx * 4;
        IspRegWM(handle,handle->isp_af_cfg, stAfSetWinsIsp5RegTable[idx * 4].nOffsetReg,(u16)v2, stAfSetWinsIsp5RegTable[idx * 4].nMaskReg);
        IspRegWM(handle,handle->isp_af_cfg, stAfSetWinsIsp5RegTable[iVar2 + 1].nOffsetReg, (u16)win.y_start, stAfSetWinsIsp5RegTable[iVar2 + 1].nMaskReg);
        IspRegWM(handle,handle->isp_af_cfg, stAfSetWinsIsp5RegTable[iVar2 + 2].nOffsetReg,(u16)v3 ,stAfSetWinsIsp5RegTable[iVar2 + 2].nMaskReg);
        IspRegWM(handle,handle->isp_af_cfg, stAfSetWinsIsp5RegTable[iVar2 + 3].nOffsetReg,(u16)v5 ,stAfSetWinsIsp5RegTable[iVar2 + 3].nMaskReg);
        iVar2 = 0;
    }
    return iVar2;
}

int HalIspAfGetWins(HAL_ISP_HANDLE hnd, volatile ISP_AF_WIN *win, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (idx)
    {
    case 0:
        win->x_start = handle->isp_af_cfg->reg_high_af0_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af0_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af0_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af0_v_end;
        break;
    case 1:
        win->x_start = handle->isp_af_cfg->reg_high_af1_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af1_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af1_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af1_v_end;
        break;
    case 2:
        win->x_start = handle->isp_af_cfg->reg_high_af2_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af2_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af2_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af2_v_end;
        break;
    case 3:
        win->x_start = handle->isp_af_cfg->reg_high_af3_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af3_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af3_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af3_v_end;
        break;
    case 4:
        win->x_start = handle->isp_af_cfg->reg_high_af4_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af4_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af4_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af4_v_end;
        break;
    case 5:
        win->x_start = handle->isp_af_cfg->reg_high_af5_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af5_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af5_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af5_v_end;
        break;
    case 6:
        win->x_start = handle->isp_af_cfg->reg_high_af6_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af6_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af6_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af6_v_end;
        break;
    case 7:
        win->x_start = handle->isp_af_cfg->reg_high_af7_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af7_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af7_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af7_v_end;
        break;
    case 8:
        win->x_start = handle->isp_af_cfg->reg_high_af8_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af8_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af8_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af8_v_end;
        break;
    case 9:
        win->x_start = handle->isp_af_cfg->reg_high_af9_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af9_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af9_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af9_v_end;
        break;
    case 10:
        win->x_start = handle->isp_af_cfg->reg_high_af10_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af10_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af10_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af10_v_end;
        break;
    case 11:
        win->x_start = handle->isp_af_cfg->reg_high_af11_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af11_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af11_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af11_v_end;
        break;
    case 12:
        win->x_start = handle->isp_af_cfg->reg_high_af12_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af12_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af12_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af12_v_end;
        break;
    case 13:
        win->x_start = handle->isp_af_cfg->reg_high_af13_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af13_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af13_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af13_v_end;
        break;
    case 14:
        win->x_start = handle->isp_af_cfg->reg_high_af14_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af14_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af14_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af14_v_end;
        break;
    case 15:
        win->x_start = handle->isp_af_cfg->reg_high_af15_h_start;
        win->y_start = handle->isp_af_cfg->reg_high_af15_v_start;
        win->x_end = handle->isp_af_cfg->reg_high_af15_h_end;
        win->y_end = handle->isp_af_cfg->reg_high_af15_v_end;
        break;
    default:
        break;
    }

    win->x_start = win->x_start << 1;
    win->y_start = win->y_start << 1;
    win->x_end = win->x_end << 1;
    win->y_end = win->y_end << 1;

    return 0;
}

int HalIspAfSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_DMA_ADDR, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_DMA_ADDR_1, miu_addr >> 20);

    return 0;
}

int HalIspAfSetFilterAttr(HAL_ISP_HANDLE hnd, const IspAfFilterAttr_t *paf_filter_attr)
{
    int iVar1;
    IspHalHandle_t *handle = (void *)hnd;

    if (paf_filter_attr == NULL)
    {
        iVar1 = -1;
    }
    else
    {
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_a0,10,10);
        IspRegWM(handle,handle->isp_af_cfg,0xe,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_a1,0xb,0xb);
        IspRegWM(handle,handle->isp_af_cfg,0x10,(u16)iVar1,0x7ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_a2,10,10);
        IspRegWM(handle,handle->isp_af_cfg,0x12,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_b1,0xe,0xe);
        IspRegWM(handle,handle->isp_af_cfg,0x14,(u16)iVar1,0x3fff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_b2,0xe,0xe);
        IspRegWM(handle,handle->isp_af_cfg,0x16,(u16)iVar1,0x3fff);
        IspRegWM(handle,handle->isp_af_cfg,10,paf_filter_attr->iir1_1st_low_clip,0x3ff);
        IspRegWM(handle,handle->isp_af_cfg,0xc,paf_filter_attr->iir1_1st_high_clip,0x3ff);
        IspRegWM(handle,handle->isp_af_cfg,0x18,paf_filter_attr->iir1_2nd_low_clip,0x3ff);
        IspRegWM(handle,handle->isp_af_cfg,0x1a,paf_filter_attr->iir1_2nd_high_clip,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_a0,10,10);
        IspRegWM(handle,handle->isp_af_cfg,0xa0,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_a1,0xb,0xb);
        IspRegWM(handle,handle->isp_af_cfg,0xa2,(u16)iVar1,0x7ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_a2,10,10);
        IspRegWM(handle,handle->isp_af_cfg,0xa4,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_b1,0xe,0xe);
        IspRegWM(handle,handle->isp_af_cfg,0xa6,(u16)iVar1,0x3fff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_b2,0xe,0xe);
        IspRegWM(handle,handle->isp_af_cfg,0xa8,(u16)iVar1,0x3fff);
        IspRegWM(handle,handle->isp_af_cfg,0x9c,paf_filter_attr->iir2_1st_low_clip,0x3ff);
        IspRegWM(handle,handle->isp_af_cfg,0x9e,paf_filter_attr->iir2_1st_high_clip,0x3ff);
        IspRegWM(handle,handle->isp_af_cfg,0xaa,paf_filter_attr->iir2_2nd_low_clip,0x3ff);
        IspRegWM(handle,handle->isp_af_cfg,0xac,paf_filter_attr->iir2_2nd_high_clip,0x3ff);
        IspRegWM(handle,handle->isp_af1_cfg,6,paf_filter_attr->iir1_e1_en,1);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e1_a0,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x10,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e1_a1,0xb,0xb);
        IspRegWM(handle,handle->isp_af1_cfg,0x12,(u16)iVar1,0x7ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e1_a2,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x14,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e1_b1,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x16,(u16)iVar1,0x3fff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e1_b2,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x18,(u16)iVar1,0x3fff);
        IspRegWM(handle,handle->isp_af1_cfg,6,paf_filter_attr->iir1_e2_en,0x10);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e2_a0,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x1a,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e2_a1,0xb,0xb);
        IspRegWM(handle,handle->isp_af1_cfg,0x1c,(u16)iVar1,0x7ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e2_a2,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x1e,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e2_b1,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x20,(u16)iVar1,0x3fff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir1_e2_b2,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x22,(u16)iVar1,0x3fff);
        IspRegWM(handle,handle->isp_af1_cfg,6,paf_filter_attr->iir2_e1_en,0x100);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e1_a0,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x24,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e1_a1,0xb,0xb);
        IspRegWM(handle,handle->isp_af1_cfg,0x26,(u16)iVar1,0x7ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e1_a2,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x28,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e1_b1,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x2a,(u16)iVar1,0x3fff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e1_b2,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x2c,(u16)iVar1,0x3fff);
        IspRegWM(handle,handle->isp_af1_cfg,6,paf_filter_attr->iir2_e2_en,0x1000);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e2_a0,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x2e,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e2_a1,0xb,0xb);
        IspRegWM(handle,handle->isp_af1_cfg,0x30,(u16)iVar1,0x7ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e2_a2,10,10);
        IspRegWM(handle,handle->isp_af1_cfg,0x32,(u16)iVar1,0x3ff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e2_b1,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x34,(u16)iVar1,0x3fff);
        iVar1 = _IntToTwosComplement((u32)paf_filter_attr->iir2_e2_b2,0xe,0xe);
        IspRegWM(handle,handle->isp_af1_cfg,0x36,(u16)iVar1,0x3fff);
        iVar1 = 0;
    }
    return iVar1;
}

int HalIspAfGetFilterAttr(HAL_ISP_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filter_attr)
    {
        paf_filter_attr->iir1_a0 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_b0, 10, 10);
        paf_filter_attr->iir1_a1 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_b1, 11, 11);
        paf_filter_attr->iir1_a2 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_b2, 10, 10);
        paf_filter_attr->iir1_b1 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_a1, 14, 14);
        paf_filter_attr->iir1_b2 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_a2, 14, 14);
        paf_filter_attr->iir1_1st_low_clip = handle->isp_af_cfg->reg_high_1st_low_clip;
        paf_filter_attr->iir1_1st_high_clip = handle->isp_af_cfg->reg_high_1st_high_clip;
        paf_filter_attr->iir1_2nd_low_clip = handle->isp_af_cfg->reg_high_2nd_low_clip;
        paf_filter_attr->iir1_2nd_high_clip = handle->isp_af_cfg->reg_high_2nd_high_clip;
        paf_filter_attr->iir2_a0 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_b0, 10, 10);
        paf_filter_attr->iir2_a1 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_b1, 11, 11);
        paf_filter_attr->iir2_a2 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_b2, 10, 10);
        paf_filter_attr->iir2_b1 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_a1, 14, 14);
        paf_filter_attr->iir2_b2 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_a2, 14, 14);
        paf_filter_attr->iir2_1st_low_clip = handle->isp_af_cfg->reg_low_1st_low_clip;
        paf_filter_attr->iir2_1st_high_clip = handle->isp_af_cfg->reg_low_1st_high_clip;
        paf_filter_attr->iir2_2nd_low_clip = handle->isp_af_cfg->reg_low_2nd_low_clip;
        paf_filter_attr->iir2_2nd_high_clip = handle->isp_af_cfg->reg_low_2nd_high_clip;
        paf_filter_attr->iir1_e1_en = handle->isp_af1_cfg->reg_af_iire1_en;
        paf_filter_attr->iir1_e1_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_b0, 10, 10);
        paf_filter_attr->iir1_e1_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_b1, 11, 11);
        paf_filter_attr->iir1_e1_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_b2, 10, 10);
        paf_filter_attr->iir1_e1_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_a1, 14, 14);
        paf_filter_attr->iir1_e1_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_a2, 14, 14);
        paf_filter_attr->iir1_e2_en = handle->isp_af1_cfg->reg_af_iire2_en;
        paf_filter_attr->iir1_e2_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_b0, 10, 10);
        paf_filter_attr->iir1_e2_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_b1, 11, 11);
        paf_filter_attr->iir1_e2_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_b2, 10, 10);
        paf_filter_attr->iir1_e2_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_a1, 14, 14);
        paf_filter_attr->iir1_e2_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_a2, 14, 14);
        paf_filter_attr->iir2_e1_en = handle->isp_af1_cfg->reg_af_iire3_en;
        paf_filter_attr->iir2_e1_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_b0, 10, 10);
        paf_filter_attr->iir2_e1_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_b1, 11, 11);
        paf_filter_attr->iir2_e1_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_b2, 10, 10);
        paf_filter_attr->iir2_e1_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_a1, 14, 14);
        paf_filter_attr->iir2_e1_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_a2, 14, 14);
        paf_filter_attr->iir2_e2_en = handle->isp_af1_cfg->reg_af_iire4_en;
        paf_filter_attr->iir2_e2_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_b0, 10, 10);
        paf_filter_attr->iir2_e2_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_b1, 11, 11);
        paf_filter_attr->iir2_e2_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_b2, 10, 10);
        paf_filter_attr->iir2_e2_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_a1, 14, 14);
        paf_filter_attr->iir2_e2_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_a2, 14, 14);
    }
    else
    {
        return -1;
    }
    return 0;
}

int HalIspAfSetFilterSq(HAL_ISP_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq)
{
    IspHalHandle_t *handle = (void *)hnd;
    int iVar1;
    u16 uVar2;
    u16 uVar3;

    if (paf_filtersq == NULL)
    {
        iVar1 = -1;
    }
    else
    {
        uVar2 = (u16)paf_filtersq->bSobelYSatEn;
        if (paf_filtersq->bSobelYSatEn != 0)
            uVar2 = 1;
        IspRegWM(hnd,handle->isp_af_cfg,8,uVar2,0x80);
        uVar3 = paf_filtersq->u16SobelYThd;
        if (0x3fe < uVar3)
            uVar3 = 0x3ff;
        IspRegWM(hnd,handle->isp_af_cfg,0xcc,uVar3,0x3ff);
        uVar2 = (u16)paf_filtersq->bIIRSquareAccEn;
        if (paf_filtersq->bIIRSquareAccEn != 0)
            uVar2 = 1;
        IspRegWM(hnd,handle->isp_af_cfg,8,uVar2,0x100);
        uVar2 = (u16)paf_filtersq->bIIRSquareAccEn;
        if (paf_filtersq->bIIRSquareAccEn != 0)
            uVar2 = 1;
        IspRegWM(hnd,handle->isp_af_cfg,8,uVar2,0x200);
        uVar2 = (u16)paf_filtersq->bSobelSquareAccEn;
        if (paf_filtersq->bSobelSquareAccEn != 0)
            uVar2 = 1;
        IspRegWM(hnd,handle->isp_af_cfg,8,uVar2,0x800);
        uVar2 = (u16)paf_filtersq->bSobelSquareAccEn;
        if (paf_filtersq->bSobelSquareAccEn != 0)
            uVar2 = 1;
        IspRegWM(hnd,handle->isp_af_cfg,8,uVar2,0x1000);
        uVar3 = paf_filtersq->u16IIR1Thd;
        if (0x3fe < uVar3)
            uVar3 = 0x3ff;
        IspRegWM(hnd,handle->isp_af_cfg,0xd0,uVar3,0x3ff);
        uVar3 = paf_filtersq->u16IIR2Thd;
        if (0x3fe < uVar3)
            uVar3 = 0x3ff;
        IspRegWM(hnd,handle->isp_af_cfg,0xd2,uVar3,0x3ff);
        uVar3 = paf_filtersq->u16SobelHThd;
        if (0x3fe < uVar3)
            uVar3 = 0x3ff;
        IspRegWM(hnd,handle->isp_af_cfg,0xd4,uVar3,0x3ff);
        uVar3 = paf_filtersq->u16SobelVThd;
        if (0x3fe < uVar3)
            uVar3 = 0x3ff;
        IspRegWM(hnd,handle->isp_af_cfg,0xd6,uVar3,0x3ff);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[0];
        if (0xe < paf_filtersq->u8AFTbl1X[0])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xd8,uVar2,0xf);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[1];
        if (0xe < paf_filtersq->u8AFTbl1X[1])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xd8,uVar2,0xf0);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[2];
        if (0xe < paf_filtersq->u8AFTbl1X[2])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xd8,uVar2,0xf00);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[3];
        if (0xe < paf_filtersq->u8AFTbl1X[3])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xd8,uVar2,0xf000);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[4];
        if (0xe < paf_filtersq->u8AFTbl1X[4])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xda,uVar2,0xf);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[5];
        if (0xe < paf_filtersq->u8AFTbl1X[5])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xda,uVar2,0xf0);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[6];
        if (0xe < paf_filtersq->u8AFTbl1X[6])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xda,uVar2,0xf00);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[7];
        if (0xe < paf_filtersq->u8AFTbl1X[7])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xda,uVar2,0xf000);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[8];
        if (0xe < paf_filtersq->u8AFTbl1X[8])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xdc,uVar2,0xf);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[9];
        if (0xe < paf_filtersq->u8AFTbl1X[9])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xdc,uVar2,0xf0);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[10];
        if (0xe < paf_filtersq->u8AFTbl1X[10])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xdc,uVar2,0xf00);
        uVar2 = (u16)paf_filtersq->u8AFTbl1X[0xb];
        if (0xe < paf_filtersq->u8AFTbl1X[0xb])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af_cfg,0xdc,uVar2,0xf000);
        uVar3 = paf_filtersq->u16AFTbl1Y[0];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xde,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[1];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xe0,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[2];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xe2,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[3];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xe4,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[4];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xe6,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[5];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xe8,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[6];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xea,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[7];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xec,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[8];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xee,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[9];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xf0,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[10];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xf2,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[0xb];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xf4,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl1Y[0xc];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af_cfg,0xf6,uVar3,0x1fff);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[0];
        if (0xe < paf_filtersq->u8AFTbl2X[0])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xd8,uVar2,0xf);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[1];
        if (0xe < paf_filtersq->u8AFTbl2X[1])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xd8,uVar2,0xf0);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[2];
        if (0xe < paf_filtersq->u8AFTbl2X[2])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xd8,uVar2,0xf00);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[3];
        if (0xe < paf_filtersq->u8AFTbl2X[3])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xd8,uVar2,0xf000);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[4];
        if (0xe < paf_filtersq->u8AFTbl2X[4])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xda,uVar2,0xf);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[5];
        if (0xe < paf_filtersq->u8AFTbl2X[5])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xda,uVar2,0xf0);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[6];
        if (0xe < paf_filtersq->u8AFTbl2X[6])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xda,uVar2,0xf00);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[7];
        if (0xe < paf_filtersq->u8AFTbl2X[7])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xda,uVar2,0xf000);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[8];
        if (0xe < paf_filtersq->u8AFTbl2X[8])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xdc,uVar2,0xf);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[9];
        if (0xe < paf_filtersq->u8AFTbl2X[9])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xdc,uVar2,0xf0);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[10];
        if (0xe < paf_filtersq->u8AFTbl2X[10])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xdc,uVar2,0xf00);
        uVar2 = (u16)paf_filtersq->u8AFTbl2X[0xb];
        if (0xe < paf_filtersq->u8AFTbl2X[0xb])
            uVar2 = 0xf;
        IspRegWM(hnd,handle->isp_af1_cfg,0xdc,uVar2,0xf000);
        uVar3 = paf_filtersq->u16AFTbl2Y[0];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xde,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[1];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xe0,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[2];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xe2,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[3];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xe4,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[4];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xe6,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[5];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xe8,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[6];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xea,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[7];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xec,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[8];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xee,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[9];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xf0,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[10];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xf2,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[0xb];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xf4,uVar3,0x1fff);
        uVar3 = paf_filtersq->u16AFTbl2Y[0xc];
        if (0x1ffe < uVar3)
            uVar3 = 0x1fff;
        IspRegWM(hnd,handle->isp_af1_cfg,0xf6,uVar3,0x1fff);
        iVar1 = 0;
    }
    return iVar1;
}

int HalIspAfGetFilterSq(HAL_ISP_HANDLE hnd, volatile IspAfFilterSq_t *paf_filtersq)
{
    if (paf_filtersq != (NULL))
    {
        paf_filtersq->bSobelYSatEn = ISP_HND(hnd)->isp_af_cfg->reg_sobel_ysat_en;
        paf_filtersq->u16SobelYThd = ISP_HND(hnd)->isp_af_cfg->reg_sobel_ythreshold;
        paf_filtersq->bIIRSquareAccEn = ISP_HND(hnd)->isp_af_cfg->reg_iirh_square_acc_en;
        paf_filtersq->bSobelSquareAccEn = ISP_HND(hnd)->isp_af_cfg->reg_sobelh_square_acc_en;
        paf_filtersq->u16IIR1Thd = ISP_HND(hnd)->isp_af_cfg->reg_high_iir_threshold;
        paf_filtersq->u16IIR2Thd = ISP_HND(hnd)->isp_af_cfg->reg_low_iir_threshold;
        paf_filtersq->u16SobelHThd = ISP_HND(hnd)->isp_af_cfg->reg_sobelh_threshold;
        paf_filtersq->u16SobelVThd = ISP_HND(hnd)->isp_af_cfg->reg_sobelv_threshold;
        paf_filtersq->u8AFTbl1X[0] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft0;
        paf_filtersq->u8AFTbl1X[1] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft1;
        paf_filtersq->u8AFTbl1X[2] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft2;
        paf_filtersq->u8AFTbl1X[3] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft3;
        paf_filtersq->u8AFTbl1X[4] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft4;
        paf_filtersq->u8AFTbl1X[5] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft5;
        paf_filtersq->u8AFTbl1X[6] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft6;
        paf_filtersq->u8AFTbl1X[7] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft7;
        paf_filtersq->u8AFTbl1X[8] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft8;
        paf_filtersq->u8AFTbl1X[9] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft9;
        paf_filtersq->u8AFTbl1X[10] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft10;
        paf_filtersq->u8AFTbl1X[0xB] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_sft11;
        paf_filtersq->u16AFTbl1Y[0] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter0;
        paf_filtersq->u16AFTbl1Y[1] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter1;
        paf_filtersq->u16AFTbl1Y[2] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter2;
        paf_filtersq->u16AFTbl1Y[3] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter3;
        paf_filtersq->u16AFTbl1Y[4] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter4;
        paf_filtersq->u16AFTbl1Y[5] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter5;
        paf_filtersq->u16AFTbl1Y[6] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter6;
        paf_filtersq->u16AFTbl1Y[7] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter7;
        paf_filtersq->u16AFTbl1Y[8] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter8;
        paf_filtersq->u16AFTbl1Y[9] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter9;
        paf_filtersq->u16AFTbl1Y[10] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter10;
        paf_filtersq->u16AFTbl1Y[0xB] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter11;
        paf_filtersq->u16AFTbl1Y[0xC] = ISP_HND(hnd)->isp_af_cfg->reg_af_tblh_filter12;
        paf_filtersq->u8AFTbl2X[0] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft0;
        paf_filtersq->u8AFTbl2X[1] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft1;
        paf_filtersq->u8AFTbl2X[2] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft2;
        paf_filtersq->u8AFTbl2X[3] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft3;
        paf_filtersq->u8AFTbl2X[4] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft4;
        paf_filtersq->u8AFTbl2X[5] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft5;
        paf_filtersq->u8AFTbl2X[6] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft6;
        paf_filtersq->u8AFTbl2X[7] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft7;
        paf_filtersq->u8AFTbl2X[8] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft8;
        paf_filtersq->u8AFTbl2X[9] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft9;
        paf_filtersq->u8AFTbl2X[10] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft10;
        paf_filtersq->u8AFTbl2X[0xB] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_sft11;
        paf_filtersq->u16AFTbl2Y[0] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter0;
        paf_filtersq->u16AFTbl2Y[1] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter1;
        paf_filtersq->u16AFTbl2Y[2] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter2;
        paf_filtersq->u16AFTbl2Y[3] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter3;
        paf_filtersq->u16AFTbl2Y[4] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter4;
        paf_filtersq->u16AFTbl2Y[5] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter5;
        paf_filtersq->u16AFTbl2Y[6] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter6;
        paf_filtersq->u16AFTbl2Y[7] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter7;
        paf_filtersq->u16AFTbl2Y[8] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter8;
        paf_filtersq->u16AFTbl2Y[9] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter9;
        paf_filtersq->u16AFTbl2Y[10] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter10;
        paf_filtersq->u16AFTbl2Y[0xB] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter11;
        paf_filtersq->u16AFTbl2Y[0xC] = ISP_HND(hnd)->isp_af1_cfg->reg_af_tbll_filter12;
        return 0;
    }
    return -1;
}

int HalIspHistoStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (idx == 0)
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_WIN0_EN, enable);
    else if (idx == 1)
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_WIN1_EN, enable);
    else
        return -1;

    return 0;
}

int HalIspHistoSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT_e eSource)
{
    u32 uVar1;
    int iVar2;
    IspHalHandle_t *handle = (void *)hnd;

    if (eSource < (E_HISTO_SOURCE_FROM_P0_CT_AF_HDR|E_HISTO_SOURCE_FROM_P0_HSY_AF_HDR))
    {
        IspRegWM(handle,handle->isp_sta_cfg,10,(u16)eSource,0xf);
        iVar2 = 0;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] line:0x%d error.\n","HalIspHistoSourceSelect",0x15d9);
        iVar2 = -1;
    }
    return iVar2;
}

int HalIspHistoGetStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL *penable, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (idx)
    {
    case 0:
    case 2:
        *penable = handle->isp_sta_cfg->reg_histo_win0_en;
        break;
    case 1:
        *penable = handle->isp_sta_cfg->reg_histo_win1_en;
        break;
    default:
        *penable = 0;
        break;
    }

    return 0;
}

int HalIspHistoGetSourceSelect(HAL_ISP_HANDLE hnd, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *peSource = handle->isp_sta_cfg->reg_isp_histo_in_mode;

    return 0;
}

int HalIspHistoSetAttr(HAL_ISP_HANDLE hnd, ISP_HISTO_ATTR *attr)
{
    u32 temp1;
    u32 temp2;
    u32 temp3;
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_ACC_SFT, attr->acc_sft);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKSIZE_X_M1, attr->u2BlkSize_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKSIZE_Y_M1, attr->u2BlkSize_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKNUM_X_M1, attr->u2BlkNum_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLKNUM_Y_M1, attr->u2BlkNum_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLK_H_OFFSET, attr->u2Blk_h_offset);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_BLK_V_OFFSET, attr->u2Blk_v_offset);

    temp1 = ((attr->u2BlkSize_x + 1) >> 1) * (attr->u2BlkSize_y >> 1);
    temp2 = ((attr->u2BlkSize_y + 1) >> 1) * (attr->u2BlkSize_x >> 1);
    temp3 = attr->u2BlkSize_x * attr->u2BlkSize_y - (temp1 + temp2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_A_M1, ((0x10000 + (temp1 >> 1)) / temp1) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_B_M1, ((0x10000 + (temp3 >> 1)) / temp3) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_C_M1, ((0x10000 + (temp2 >> 1)) / temp2) - 1);

    temp1 = (attr->u2BlkSize_x >> 1) * (attr->u2BlkSize_y >> 1);
    temp2 = ((attr->u2BlkSize_x + 1) >> 1) * ((attr->u2BlkSize_y + 1) >> 1);
    temp3 = attr->u2BlkSize_x * attr->u2BlkSize_y - temp1 - temp2;
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_D_M1, ((0x10000 + (temp1 >> 1)) / temp1) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_E_M1, ((0x10000 + (temp3 >> 1)) / temp3) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_DIV_F_M1, ((0x10000 + (temp2 >> 1)) / temp2) - 1);

    return 0;
}

int HalIspHistoSetWins(HAL_ISP_HANDLE hnd, ISP_HISTO_WIN *win, int idx)
{
    IspHalHandle_t *handle = (void *)hnd;
    int iVar1;

    if (idx == 0)
    {
        IspRegWM(hnd,handle->isp_sta_cfg,0xd2,win->u2Stawin_x_offset,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xd4,win->u2Stawin_x_size - 1,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xd6,win->u2Stawin_y_offset,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xd8,win->u2Stawin_y_size - 1,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xc0,0,3);
        iVar1 = 0;
    }
    else if (idx == 1)
    {
        IspRegWM(hnd,handle->isp_sta_cfg,0xda,win->u2Stawin_x_offset,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xdc,win->u2Stawin_x_size - 1,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xde,win->u2Stawin_y_offset,0x7f);
        iVar1 = 0;
        IspRegWM(hnd,handle->isp_sta_cfg,0xe0,win->u2Stawin_y_size - 1,0x7f);
        IspRegWM(hnd,handle->isp_sta_cfg,0xc0,0,0x30);
    }
    else
        iVar1 = -1;
    return iVar1;
}

int HalIspHistoGetWins(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx)
{
    IspHalHandle_t *handle = (void *)hnd;
    int iVar1;

    if (idx == 0)
    {
        win->u2Stawin_x_offset = *(volatile u8 *)((volatile u8 *)handle->isp_sta_cfg + 0x1a4) & 0x7f;
        win->u2Stawin_x_size = *(volatile u8 *)((volatile u8 *)handle->isp_sta_cfg + 0x1a8) & 0x7f;
        win->u2Stawin_y_offset = *(volatile u8 *)((volatile u8 *)handle->isp_sta_cfg + 0x1ac) & 0x7f;
        win->u2Stawin_y_size = *(volatile u8 *)((volatile u8 *)handle->isp_sta_cfg + 0x1b0) & 0x7f;
        return 0;
    }
    iVar1 = 0;
    if (idx != 1)
        iVar1 = -1;
    return iVar1;
}

int HalIspHistoSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STATIS_BASE_1, miu_addr >> 20);

    return 0;
}

int HalIspRgbirStatsEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_rgbir_cfg,0,(u16)enable,1);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0,(u16)enable,2);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0,(u16)enable,8);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0,(u16)enable,0x10);
    return 0;
}

int HalIspRgbirSetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_rgbir_cfg,0x44,win->blk_x_offset,0x1fff);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x46,win->blk_y_offset,0x1fff);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x48,win->blk_width,0xff);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x48,win->blk_height,0xff00);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x4a,win->roi_x_offset,0xff);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x4a,win->roi_y_offset,0xff00);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x4c,win->roi_x_size,0x7f);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x4c,win->roi_y_size,0xff00);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x4e,(u16)win->roi_div,0xffff);
    return 0;
}

int HalIspRgbirSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_rgbir_cfg,0x40,(u16)((u32)((int)miu_addr << 0xc) >> 0x10),0xffff);
    IspRegWM(hnd,handle->isp_rgbir_cfg,0x42, (u16)(miu_addr >> 0x10) >> 4 | (u16)((int)(miu_addr >> 0x20) << 0xc),0xffff);
    return 0;
}

int HalIspRgbirSetMonitorEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_rgbir_cfg,0,(u16)enable,0x20);
    return 0;
}

int HalIspLatchMode(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LATCH_MODE, enable);

    return 0;
}

u16 HalIspGetFifoMaxValid(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    if (id == E_ISP_DMA_PIPE8)
    {
        return ISP_HND(hnd)->isp0_cfg->reg_afifo2_maxvalid;
    }
    if (id < E_ISP_DMA_PIPE9)
    {
        if (id == E_ISP_DMA_PIPE0)
        {
            return ISP_HND(hnd)->isp0_cfg->reg_afifo0_maxvalid;
        }
        if (id == E_ISP_DMA_PIPE4)
        {
            return ISP_HND(hnd)->isp0_cfg->reg_afifo1_maxvalid;
        }
    }
    else if (id == E_ISP_DMA_PIPE12)
    {
        return ISP_HND(hnd)->isp0_cfg->reg_afifo3_maxvalid;
    }
    return 0;
}

int HalIspSetIspOutputLineCountInt(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line)
{
    u16 nVal;

    if (isp_pipe == E_ISP_PIPE_0)
    {
        if (Line < 0x2000)
        {
            nVal = (u16)Line;
        }
        else
        {
            nVal = 0x1fff;
        }
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_SW_SPECIFY_OUT_INT_LINE, nVal);
    }
    return 0;
}

int HalIspSetLineCountInt0(HAL_ISP_HANDLE hnd, u32 Line)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_dobc0_cfg, DOBC_REG_DOBC_LINE_CNT1, (Line >= 0x1FFF) ? 0x1FFF : Line);

    return 0;
}

int HalIspSetHdrBufLineCountY(HAL_ISP_HANDLE hnd, u32 Line)
{
    IspHalHandle_t *handle = (void *)hnd;

    if (0xfffe < Line)
        Line = 0xffff;
    IspRegWM(hnd,handle->isp_hdr_cfg,0xf0,(u16)Line,0xffff);
    return 0;
}

int HalIspSetHdrCoreLineCountY(HAL_ISP_HANDLE hnd, u32 Line)
{
    IspHalHandle_t *handle = (void *)hnd;

    if (0xfffe < Line)
        Line = 0xffff;
    IspRegWM(hnd,handle->isp_hdr_cfg,0xf2,(u16)Line,0xffff);
    return 0;
}

u32 HalIspGetDbgOut(HAL_ISP_HANDLE hnd, u32 mode, u32 mux)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 ret;
    u16 old;

    old = handle->isp0_cfg->reg_isp_debug_sel;
    handle->isp0_cfg->reg_isp_debug_sel = mode;
    handle->isp0_cfg->reg_isp_debug_mux = mux;
    ret = handle->isp0_cfg->reg_isp_debug_0 + (handle->isp0_cfg->reg_isp_debug_1 << 16);
    handle->isp0_cfg->reg_isp_debug_sel = old;

    return ret;
}

u32 HalIspGetDbgOutLineCnt(HAL_ISP_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xF, 0);
}

u32 HalIspGetDbgOutPixelCnt(HAL_ISP_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xE, 0);
}

u32 HalIspGetDbgInputPixelCnt(HAL_ISP_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xC, 0);
}

u32 HalIspGetDbgInputLineCnt(HAL_ISP_HANDLE hnd)
{
    return ISP_HND(hnd)->isp0_cfg->reg_isp_input_line_cnt;
}

u32 HalIspGetDbgSclAck(HAL_ISP_HANDLE hnd)
{
    return (HalIspGetDbgOut(hnd, 3, 0) >> 5) & 0x2;
}

u32 HalIspGetDbgRotBaseAddr(HAL_ISP_HANDLE hnd)
{

    return 0;
}

u32 HalIspGetDbg3dnrRingIndex(HAL_ISP_HANDLE hnd)
{

    return 0;
}

u32 HalIspGetDbgMiscDone(HAL_ISP_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xB, 2);
}

MS_BOOL HalIspIsFrameMode(HAL_ISP_HANDLE hnd)
{
    return ISP_HND(hnd)->isp0_cfg->reg_p0h_rawfetch_mode;
}

int HalIspWdmaEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{
    if (bForceRiuEn != 0)
    {
        _HalIspCmdqSwitchForce(hnd, 1);
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[id >> 2].sgw_chn[id & E_ISP_DMA_PIPE3], SGDMAW_REG_WDMA_EN, enable);
    if (bForceRiuEn != 0)
    {
        _HalIspCmdqSwitchForce(hnd, 0);
    }
    return 0;
}

int HalIspIrWdmaPathEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn)
{
    IspHalHandle_t *handle = (void *)hnd;
    void *pVirtBase;

    pVirtBase = (void *)handle->isp1_cfg;
    if (bForceRiuEn == 0)
    {
        IspRegWM(hnd,pVirtBase,2,(u16)enable,1);
        IspRegWM(hnd,handle->isp_rgbir_cfg,0,(u16)enable,0x20);
    }
    else
    {
        *(u8 *)((int)pVirtBase + 4) = (*(u8 *)((int)pVirtBase + 4) & 0xfe) | (enable & 1);
        *(volatile u8 *)handle->isp_rgbir_cfg = (*(volatile u8 *)handle->isp_rgbir_cfg & 0xdf) | (enable & 1) << 5;
    }
    return 0;
}

int HalIspRawFetchMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode)
{
    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWFETCH_MODE, (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWFETCH_MODE, (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    default:
        break;
    }

    return 0;
}

int HalIsp4PixelDataPakAtMsbToWdma(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable)
{
    u16 nMask;
    IspDmaId_e IVar1;

    IVar1 = eIspDmaId & E_ISP_DMA_PIPE3;
    if (IVar1 == E_ISP_DMA_PIPE2)
    {
        nMask = 0x400;
    }
    else if (IVar1 == E_ISP_DMA_PIPE3)
    {
        nMask = 0x4000;
    }
    else if (IVar1 == E_ISP_DMA_PIPE1)
    {
        nMask = 0x40;
    }
    else
        nMask = 4;
    IspRegWM(hnd,*(void **)((int)hnd + (eIspDmaId >> 2) * 0x28 + 0x14c),0x8c,(u16)enable,nMask);
    return 0;
}

int HalIspGamma16to12Enable(HAL_ISP_HANDLE hnd, u32 id, MS_BOOL enable)
{
    return 0;
}


int HalIspHdrEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (void *)hnd;
    void *pVirtBase;

    if (enable == 0)
    {
        IspRegWM(hnd,handle->isp0_cfg,0x18,1,0x8000);
        pVirtBase = (void *)handle->isp_hdr_cfg;
    }
    else
        pVirtBase = (void *)handle->isp_hdr_cfg;
    IspRegWM(hnd,pVirtBase,0,(u16)(enable != 0),1);
    return 0;
}

int HalIspRdmaMiuSel(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel)
{

    return 0;
}


int HalIspRdmaBaseAddrEx(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index)
{
    int s32Val;

    if (frame_index < 2)
    {
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR0, addr >> 4);
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR0_1, addr >> 20);
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RFIFO_NUMS, 1);
        ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RADDR_FIFO_PUSH, 1);
        s32Val = 0;
    }
    else
    {
        s32Val = -1;
    }
    return s32Val;
}

int HalIspRdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{

    return 0;
}


int HalIspRdmaVsyncFromLineOrExt(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num)
{

    return 0;
}


int HalIspRdmaAutoTriggerModeSelect(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P0H_AUTO_TRIGGER_SEL, (auto_trigger_mode_sel > 0xF) ? 0xF : auto_trigger_mode_sel);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P1H_AUTO_TRIGGER_SEL, (auto_trigger_mode_sel > 0xF) ? 0xF : auto_trigger_mode_sel);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P2H_AUTO_TRIGGER_SEL, (auto_trigger_mode_sel > 0xF) ? 0xF : auto_trigger_mode_sel);
        break;
    default:
        ISP_HAL_LOG("ISP_DMA %d does not exist.\n", id);
        return -1;
    }

    return 0;
}

int HalIspWdmaMiuSel(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel)
{

    return 0;
}


int HalIspWdmaBaseAddrEx(HAL_ISP_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index)
{
    int s32Val;
    IspDmaId_e stIspDmaIde;
    u32 u32Val;

    if (frame_index < 2)
    {
        u32Val = id >> 2;
        stIspDmaIde = id & E_ISP_DMA_PIPE3;
        ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[u32Val].sgw_chn[stIspDmaIde], SGDMAW_REG_WADDR0, ((u32)addr >> 4));
        ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[u32Val].sgw_chn[stIspDmaIde], SGDMAW_REG_WADDR0_1, (addr >> 0x10) >> 4 | (u16)((int)(addr >> 0x20) << 12));
        ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[u32Val].sgw_chn[stIspDmaIde], SGDMAW_REG_WSKIP, (addr >> 4 == 0));
        ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[u32Val].sgw_chn[stIspDmaIde], SGDMAW_REG_WFIFO_NUMS, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[u32Val].sgw_chn[stIspDmaIde], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
        s32Val = 0;
    }
    else
    {
        s32Val = -1;
    }
    return s32Val;
}

int HalIspWdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{

    return 0;
}


int HalIspWdmaGenVsyncLineToRdma(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 vsync_line)
{

    return 0;
}


int HalIspInputImageResolution(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height)
{
    u16 nOffset;
    IspHalHandle_t *handle = (void *)hnd;

    if (isp_pipe == E_ISP_PIPE_1)
    {
        IspRegWM(handle,handle->isp2_cfg,0x44,in_width,0x1fff);
        nOffset = 0x46;
    }
    else if (isp_pipe == E_ISP_PIPE_2)
    {
        IspRegWM(handle,handle->isp2_cfg,0x48,in_width,0x1fff);
        nOffset = 0x4a;
    }
    else
    {
        if (isp_pipe != E_ISP_PIPE_0)
            return 0;
        IspRegWM(handle,handle->isp2_cfg,0x40,in_width,0x1fff);
        nOffset = 0x42;
    }
    IspRegWM(handle,handle->isp2_cfg,nOffset,in_height,0x1fff);
    return 0;
}

u16 ISP_DNR_ConvertBpp(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    return (eDnrCompressLevel == eIsp3DNRCompressLevel_7) ? 0 : 2;
}

u16 _ISP_DNR_CalRefReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    u8 uVar1;
    u16 uVar2;
    u32 uVar3;

    uVar1 = _IspHalLogFlagEnabled(0x40);
    if (uVar1 == 0)
    {
        g_uIspDnrBnRatio = 1;
        uVar3 = (int)(u16Width + 3) >> 1;
    }
    else
    {
        g_uIspDnrBnRatio = 2;
        uVar3 = (int)(u16Width + 7) >> 2;
    }
    uVar2 = ISP_DNR_ConvertBpp(eDnrCompressLevel);
    if (uVar2 == 0)
    {
        uVar2 = (u16)((u32)((int)((u64)((uVar3 & 0xfffffffe) + 9) * 0xcccccccd >> 0x20) << 0xd) >> 0x10);
    }
    else
        uVar2 = (u16)(((uVar3 & 0xfffffffe) + 0xf) * 0x1000 >> 0x10);
    return uVar2;
}

u16 _ISP_DNR_CalHistReqNum(IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width)
{
    u8 uVar1;
    int iVar2;
    int iVar3;

    uVar1 = _IspHalLogFlagEnabled(0x40);
    if (uVar1 == 0)
    {
        iVar2 = u16Width + 3;
        iVar3 = 1;
        g_uIspDnrBnRatio = 1;
    }
    else
    {
        iVar3 = 2;
        iVar2 = u16Width + 7;
        g_uIspDnrBnRatio = 2;
    }
    return (u16)((u32)(((short)((short)((iVar2 >> iVar3 & 0xfffeU) >> 1) + 1) + 0x1f) * 0x800) >> 0x10);
}

int HalIspDnrPreHistDsSelect(HAL_ISP_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width)
{
    u16 nVal;

    nVal = _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_HIST_REQ_NUM, nVal);
    return 0;
}

int HalIspDnrSetRdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    u16 uVar1;
    u16 nVal;
    volatile iford_reg_sgrdma *piVar2;
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],2,3,0x700);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],2,0,0x3000);
    piVar2 = handle->isp_3dnr_dma_cfg.sgr_chn[0];
    uVar1 = _ISP_DNR_CalRefReqNum(eDnrCompressLevel,u16Width);
    IspRegWM(handle,piVar2,4,uVar1,0x1fff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgr_chn[0];
    uVar1 = _ISP_DNR_CalRefReqNum(eDnrCompressLevel,u16Width);
    IspRegWM(handle,piVar2,10,uVar1,0xffff);
    nVal = (u16)(((int)(u16Height + 3) >> 2) << 1);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],6,nVal,0xffff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgr_chn[0];
    uVar1 = _ISP_DNR_CalRefReqNum(eDnrCompressLevel,u16Width);
    IspRegWM(handle,piVar2,8,uVar1,0x7fff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],0x28,0,0x30);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],0,1,0x10);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],0,1,1);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],2,3,0x700);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],2,1,0x3000);
    piVar2 = handle->isp_3dnr_dma_cfg.sgr_chn[1];
    uVar1 = _ISP_DNR_CalHistReqNum(ePreHistDSMode,u16Width);
    IspRegWM(handle,piVar2,4,uVar1,0x1fff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgr_chn[1];
    uVar1 = _ISP_DNR_CalHistReqNum(ePreHistDSMode,u16Width);
    IspRegWM(handle,piVar2,10,uVar1,0xffff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],6,nVal,0xffff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgr_chn[1];
    uVar1 = _ISP_DNR_CalHistReqNum(ePreHistDSMode,u16Width);
    IspRegWM(handle,piVar2,8,uVar1,0x7fff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],0,1,0x10);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],0,1,1);
    return 0;
}

int HalIspDnrSetWdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    u16 uVar1;
    u16 nVal;
    volatile iford_reg_sgwdma *piVar2;
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],2,3,0x700);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],2,0,0x3000);
    piVar2 = handle->isp_3dnr_dma_cfg.sgw_chn[0];
    uVar1 = _ISP_DNR_CalRefReqNum(eDnrCompressLevel,u16Width);
    IspRegWM(handle,piVar2,4,uVar1,0x1fff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgw_chn[0];
    uVar1 = _ISP_DNR_CalRefReqNum(eDnrCompressLevel,u16Width);
    IspRegWM(handle,piVar2,10,uVar1,0xffff);
    nVal = (u16)(((int)(u16Height + 3) >> 2) << 1);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],6,nVal,0xffff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgw_chn[0];
    uVar1 = _ISP_DNR_CalRefReqNum(eDnrCompressLevel,u16Width);
    IspRegWM(handle,piVar2,8,uVar1,0x7fff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],0x28,0,0x30);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],0,1,0x10);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],0,1,1);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],2,3,0x700);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],2,1,0x3000);
    piVar2 = handle->isp_3dnr_dma_cfg.sgw_chn[1];
    uVar1 = _ISP_DNR_CalHistReqNum(ePreHistDSMode,u16Width);
    IspRegWM(handle,piVar2,4,uVar1,0x1fff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgw_chn[1];
    uVar1 = _ISP_DNR_CalHistReqNum(ePreHistDSMode,u16Width);
    IspRegWM(handle,piVar2,10,uVar1,0xffff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],6,nVal,0xffff);
    piVar2 = handle->isp_3dnr_dma_cfg.sgw_chn[1];
    uVar1 = _ISP_DNR_CalHistReqNum(ePreHistDSMode,u16Width);
    IspRegWM(handle,piVar2,8,uVar1,0x7fff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],0,1,0x10);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],0,1,1);
    return 0;
}

int HalIspDnrSetInputImageResolution(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height)
{

    return 0;
}


int HalIspDnrSetBayerFmt(HAL_ISP_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer)
{

    return 0;
}


int HalIspDnrSetHistoryFrameAddress(HAL_ISP_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t u32Buffer)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    u32Addr = u32Buffer >> 4;
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));

    return 0;
}

int HalIspDnrSetReferenceFrameAddress(HAL_ISP_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    u32Addr = pRdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    u32Addr = pWdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));

    return 0;
}

int HalIspDnrTrigger1stFrame(HAL_ISP_HANDLE hnd, u32 dnr_engine)
{
    u8 uVar1;
    u32 uVar2;
    s8 cVar3;
    IspHalHandle_t *handle = (void *)hnd;

    cVar3 = '\n';
    do
    {
        cVar3 = cVar3 + -1;
        IspRegWM(handle,handle->isp0_cfg,0x10,0,0x20);
    } while (cVar3 != 0);
    IspRegWM(handle,handle->isp0_cfg,0x10,1,0x20);
    IspRegWM(handle,handle->isp_3dnr0_cfg,8,1,1);
    uVar1 = _IspHalLogFlagEnabled(0x20);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] ---\n","HalIspDnrTrigger1stFrame");
    return 0;
}

int HalIspDnrAfter1stFrame(HAL_ISP_HANDLE hnd, u32 dnr_engine, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr)
{

    return 0;
}

int HalIspDnrEngineClockEnable(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    if (!_IspHalLogFlagEnabled(0x8000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, enable);

    return 0;
}

int HalIspDnrEngineEnable(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (enable)
    {
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_DNR_EN, 1);
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_DIFFBLUR_EN, 1);
    }
    else
    {
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_DIFFBLUR_EN, 0);
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_DNR_EN, 0);
    }

    return 0;
}

int HalIspDnrEngineSwReset(HAL_ISP_HANDLE hnd, u32 dnr_engine, MS_BOOL reset)
{
    u8 uVar1;
    u32 uVar2;
    u32 v1;
    s8 cVar3;
    IspHalHandle_t *handle = (void *)hnd;

    v1 = (u32)reset;
    uVar1 = _IspHalLogFlagEnabled(0x20);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] RST=%d\n","HalIspDnrEngineSwReset",v1);
    if (v1 == 1)
    {
        cVar3 = '\n';
    }
    else
        cVar3 = 1;
    do
    {
        cVar3 = cVar3 + -1;
        IspRegWM(handle,handle->isp0_cfg,0x10,(u16)(v1 == 0),2);
    } while (cVar3 != 0);
    return 0;
}

int HalIspDnrReadIqNoiseEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE)
{
    volatile iford_reg_isp_wdr0 *pVal;

    pVal = ISP_HND(hnd)->isp_wdr0_cfg;
    pdnr_iq_noise_est[0xfc] = 0;
    pdnr_iq_noise_est[0xfd] = 0;
    pdnr_iq_noise_est[0xfe] = pVal->reg_dummy0;
    pdnr_iq_noise_est[0xff] = pVal->reg_dummy1;
    return 0;
}

int HalIspHdrReadDynamicAlignEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est)
{
    volatile iford_reg_isp_hdr *piVar1;
    IspHalHandle_t *handle = (void *)hnd;

    piVar1 = handle->isp_hdr_cfg;
    *pdnr_iq_dynamic_est = *((volatile u8 *)piVar1 + 0x6c) | (*((volatile u8 *)piVar1 + 0x6d) & 7) << 8;
    pdnr_iq_dynamic_est[1] = *((volatile u8 *)piVar1 + 0x70) | (*((volatile u8 *)piVar1 + 0x71) & 7) << 8;
    pdnr_iq_dynamic_est[2] = *((volatile u8 *)piVar1 + 0x74) | (*((volatile u8 *)piVar1 + 0x75) & 7) << 8;
    pdnr_iq_dynamic_est[3] = *((volatile u8 *)piVar1 + 0x78) | (*((volatile u8 *)piVar1 + 0x79) & 7) << 8;
    pdnr_iq_dynamic_est[4] = *((volatile u8 *)piVar1 + 0x7c) | (*((volatile u8 *)piVar1 + 0x7d) & 7) << 8;
    pdnr_iq_dynamic_est[5] = *((volatile u8 *)piVar1 + 0x80) | (*((volatile u8 *)piVar1 + 0x81) & 7) << 8;
    pdnr_iq_dynamic_est[6] = *((volatile u8 *)piVar1 + 0x84) | (*((volatile u8 *)piVar1 + 0x85) & 7) << 8;
    pdnr_iq_dynamic_est[7] = *((volatile u8 *)piVar1 + 0x88) | (*((volatile u8 *)piVar1 + 0x89) & 7) << 8;
    pdnr_iq_dynamic_est[8] = *((volatile u8 *)piVar1 + 0x8c) | (*((volatile u8 *)piVar1 + 0x8d) & 7) << 8;
    pdnr_iq_dynamic_est[9] = *((volatile u8 *)piVar1 + 0x90) | (*((volatile u8 *)piVar1 + 0x91) & 7) << 8;
    pdnr_iq_dynamic_est[10] = *((volatile u8 *)piVar1 + 0x94) | (*((volatile u8 *)piVar1 + 0x95) & 7) << 8;
    pdnr_iq_dynamic_est[0xb] = *((volatile u8 *)piVar1 + 0x98) | (*((volatile u8 *)piVar1 + 0x99) & 7) << 8;
    pdnr_iq_dynamic_est[0xc] = *((volatile u8 *)piVar1 + 0x9c) | (*((volatile u8 *)piVar1 + 0x9d) & 7) << 8;
    pdnr_iq_dynamic_est[0xd] = *((volatile u8 *)piVar1 + 0xa0) | (*((volatile u8 *)piVar1 + 0xa1) & 7) << 8;
    pdnr_iq_dynamic_est[0xe] = *((volatile u8 *)piVar1 + 0xa4) | (*((volatile u8 *)piVar1 + 0xa5) & 7) << 8;
    pdnr_iq_dynamic_est[0xf] = *((volatile u8 *)piVar1 + 0xa8) | (*((volatile u8 *)piVar1 + 0xa9) & 7) << 8;
    return 0;
}

int HalIspDnrRdmaMiuSel(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel)
{

    return 0;
}


int HalIspDnrWdmaMiuSel(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel)
{

    return 0;
}


int HalIspDnrCompressBitDepth(HAL_ISP_HANDLE hnd, u32 dnr_engine, Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    u16 u16Val;

    u16Val = ISP_DNR_ConvertBpp(eDnrCompressLevel);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_COMPRESS_ENABLE, (u16Val != 0));
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr0_cfg, DNR00_REG_BN_RATIO_H, g_uIspDnrBnRatio);
    u16Val = _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr3_cfg, DNR03_REG_REF_REQ_NUM, u16Val);
    return 0;
}

int HalIspDnrDataArrangeMode(HAL_ISP_HANDLE hnd, IspDNRDataArrange_e eArrangeMode)
{

    return 0;
}


u32 HalIsp3dnrGetRefBufSizeByLevel(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    return _ISP_DNR_CalRefReqNum(eDnrCompressLevel, nWidth) * ((nHeight + 3) >> 2) * 32;
}

u32 HalIsp3dnrGetRefBufSize(u32 nWidth, u32 nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth)
{

    return 0;
}

u32 HalIsp3dnrGetHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS)
{
    return _ISP_DNR_CalHistReqNum(ePreHistDS, nWidth) * ((nHeight + 3) >> 2) * 32;
}

int HalIsp3dnrPvEnable(HAL_ISP_HANDLE hnd)
{

    return 0;
}

int HalIsp3dnrManualSwingRounderEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn)
{

    return 0;
}


int HalIsp3dnrAutoSwingRounderEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn)
{

    return 0;
}


int HalIspDnrSetCompressRounder(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e dnr_comp_level, IspDnrCompRounder_e eRounderSwingEn, u8 u8Rounder)
{

    return 0;
}

u16 _ISP_TNR_CalReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    u16 uVar1;
    IspDNRBitDepth_e IVar2;
    u32 uVar3;
    int iVar4;

    uVar3 = (u32)u16Width;
    IVar2 = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (IVar2 == eIspDNRBitDepth_10)
    {
        uVar1 = ISP_TNR_ConvertYuvFmt(eDnrCompressLevel);
        if (uVar1 == 0)
        {
            uVar1 = (u16)((u32)((int)((u64)(uVar3 + 5) * 0xaaaaaaab >> 0x20) << 0xe) >> 0x10);
        }
        else
            uVar1 = (u16)((uVar3 + 7) >> 3);
    }
    else
    {
        if (IVar2 - eIspDNRBitDepth_dsc_0 < 5)
        {
            uVar1 = HalIspDscCalReqNum(eDnrCompressLevel,u16Width,0,ISP_DSC_RetCase_Width);
            return uVar1;
        }
        uVar1 = ISP_TNR_ConvertYuvFmt(eDnrCompressLevel);
        iVar4 = (int)(uVar3 + 0x1f) >> 5;
        if (uVar1 == 0)
        {
            uVar1 = (short)iVar4 * 3;
        }
        else
            uVar1 = (short)((iVar4 + 1) * 3 >> 2) * 3;
    }
    return uVar1;
}

int HalIspTnrRingGetDataFramePitch(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u16 u16Val;

    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, (u16)u32Width);
    return (u32)u16Val;
}

int HalIspTnrRingGetDataFrameHeight(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u16 uVar1;

    uVar1 = HalIspDscCalReqNum(eDnrCompressLevel,(u16)u32Width,(u16)u32Height, ISP_DSC_RetCase_Sensor0Vsize);
    return (u32)uVar1;
}

u32 HalIspTnrRingGetExtHeight(void)
{
    return 0x10;
}

u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u8 uVar1;
    u16 uVar2;
    u16 uVar3;
    IspDNRBitDepth_e IVar4;
    int iVar6;
    u32 uVar5;

    IVar4 = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    uVar3 = (u16)nWidth;
    if (IVar4 == eIspDNRBitDepth_6)
    {
        uVar1 = _IspHalLogFlagEnabled(0x2000);
        uVar3 = _ISP_TNR_CalReqNum(eDnrCompressLevel,uVar3);
        uVar5 = (u32)uVar3;
        if ((uVar1 != 0) || (uVar1 = _IspHalLogFlagEnabled(0x4000), uVar1 == 0))
        {
            iVar6 = nHeight * uVar5 + uVar5;
            goto LAB_6001f940;
        }
    }
    else
    {
        if (4 < IVar4 - eIspDNRBitDepth_dsc_0)
        {
            uVar3 = _ISP_TNR_CalReqNum(eDnrCompressLevel,uVar3);
            iVar6 = nHeight * uVar3 + (u32)uVar3;
            goto LAB_6001f940;
        }
        uVar2 = HalIspDscCalReqNum(eDnrCompressLevel,uVar3,(u16)nHeight,ISP_DSC_RetCase_Width);
        uVar5 = (u32)uVar2;
        uVar3 = HalIspDscCalReqNum(eDnrCompressLevel,uVar3,(u16)nHeight,ISP_DSC_RetCase_Sensor0Vsize);
        nHeight = (u32)uVar3;
        uVar1 = _IspHalLogFlagEnabled(0x2000);
        if (uVar1 != 0)
        {
            iVar6 = nHeight * uVar5 + uVar5;
            goto LAB_6001f940;
        }
    }
    iVar6 = uVar5 * (nHeight + 0x11);
LAB_6001f940:
    return iVar6 << 4;
}

int HalIspTnrSetFrameAddress(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn)
{
    return 0;
}


int HalIspTnrRingRdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    volatile iford_reg_sgrdma *pVirtBase;
    u16 nVal;
    u16 nMask;
    IspHalHandle_t *handle = (void *)hnd;

    pVirtBase = handle->isp_tnr_dma_cfg.sgr_chn[0];
    nMask = 0x30;
    if (bEnable == 0)
    {
        nVal = 0;
    }
    else
    {
        IspRegWM(handle,pVirtBase,0x28,2,0x30);
        pVirtBase = handle->isp_tnr_dma_cfg.sgr_chn[0];
        nMask = 0xc0;
        nVal = 2;
    }
    IspRegWM(handle,pVirtBase,0x28,nVal,nMask);
    return 0;
}

int HalIspTnrRingRdmaSetConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32CurAddr, u32 u32RingHeightTotal, u32 u32RingHeightCur, u32 u32DataFramePitch, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    int s32Val;
    IspDNRBitDepth_e stIspDNRBitDepthe;
    u32 u32Val;
    MS_BOOL bVal;

    s32Val = _IspHalLogFlagEnabled(0x2000);
    if (s32Val == 0)
    {
        stIspDNRBitDepthe = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
        if ((stIspDNRBitDepthe - eIspDNRBitDepth_dsc_0 < 5) ||
            ((stIspDNRBitDepthe == eIspDNRBitDepth_6 && (s32Val = _IspHalLogFlagEnabled(0x4000), s32Val != 0))))
        {
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RPITCH, u32DataFramePitch);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RING_BUF_LINESM1, (s16)u32RingHeightTotal - 1);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RHEIGHT, u32RingHeightCur);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR1_0, u32CurAddr);
            s32Val = (int)((u32CurAddr >> 0x10) >> 0x20);
            u32Val = (u32)(u32CurAddr >> 0x10);
            bVal = s32Val == 0;
            if (s32Val == 0)
            {
                bVal = u32Val < 0x10000;
            }
            if (!bVal)
            {
                u32Val = 0xffff;
            }
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR1_1, u32Val);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RING_RENEW, 1);
        }
    }
    return 0;
}

int HalIspTnrRdmaSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RDMA_EN, bEnable);
    return 0;
}

int HalIspTnrSetRdmaConfig(HAL_ISP_HANDLE hnd, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u16 u16Height;
    u8 uVar1;
    u16 uVar2;
    u32 uVar3;
    u32 uVar4;
    volatile iford_reg_sgrdma *piVar5;
    u32 uVar6;
    u32 uVar7;
    MI_BOOL bVar8;
    IspHalHandle_t *handle = (void *)hnd;

    u16Height = pMotionAttr->u16InHeight;
    uVar2 = HalIspDscCalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth,u16Height, ISP_DSC_RetCase_Sensor0Vsize);
    uVar4 = (u32)u16Height;
    if (uVar2 != 0)
        uVar4 = (u32)uVar2;
    uVar1 = _IspHalLogFlagEnabled(0x100);
    if ((uVar1 != 0) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
    {
        uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
        CamOsPrintf("[%s] rwdith=0x%x, rwidth_pixels=0x%x, rheight=0x%x\n","HalIspTnrSetRdmaConfig", (u32)uVar2,(u32)uVar2,uVar4);
    }
    uVar7 = (u32)pMotionAttr->u32MotBaseRdmaAddr[0];
    uVar6 = *(u32 *)((int)pMotionAttr->u32MotBaseRdmaAddr + 4);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],2,4,0x700);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],2,0,0x3000);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x14,1,0x7000);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x14,0x37,0x1ff);
    piVar5 = handle->isp_tnr_dma_cfg.sgr_chn[0];
    uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
    IspRegWM(handle,piVar5,4,uVar2,0x1fff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],6,(u16)uVar4,0xffff);
    piVar5 = handle->isp_tnr_dma_cfg.sgr_chn[0];
    uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
    IspRegWM(handle,piVar5,8,uVar2,0x7fff);
    piVar5 = handle->isp_tnr_dma_cfg.sgr_chn[0];
    uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
    IspRegWM(handle,piVar5,10,uVar2,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0xc,(u16)((uVar7 << 0xc) >> 0x10),0xffff);
    uVar3 = uVar6 >> 0x14;
    uVar4 = uVar7 >> 0x14 | uVar6 << 0xc;
    bVar8 = uVar3 == 0;
    if (uVar3 == 0)
        bVar8 = uVar4 < 0x10000;
    if (!bVar8)
        uVar4 = 0xffff;
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0xe,(u16)uVar4,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0,1,0x10);
    IspRegWM(handle,handle->isp0_cfg,0x10,0,0x40);
    IspRegWM(handle,handle->isp0_cfg,0x10,1,0x40);
    return 0;
}

int HalIspTnrRingWdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    volatile iford_reg_sgwdma *pVirtBase;
    u16 nVal;
    u16 nMask;
    IspHalHandle_t *handle = (void *)hnd;

    pVirtBase = handle->isp_tnr_dma_cfg.sgw_chn[0];
    nMask = 0x30;
    if (bEnable == 0)
    {
        nVal = 0;
    }
    else
    {
        IspRegWM(handle,pVirtBase,0x28,2,0x30);
        pVirtBase = handle->isp_tnr_dma_cfg.sgw_chn[0];
        nMask = 0xc0;
        nVal = 2;
    }
    IspRegWM(handle,pVirtBase,0x28,nVal,nMask);
    return 0;
}

int HalIspTnrRingWdmaSetConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32CurAddr, u32 u32RingHeightTotal, u32 u32RingHeightCur, u32 u32DataFramePitch, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    int s32Val;
    IspDNRBitDepth_e stIspDNRBitDepthe;
    u32 u32Val;
    MS_BOOL bVal;

    s32Val = _IspHalLogFlagEnabled(0x2000);
    if (s32Val == 0)
    {
        stIspDNRBitDepthe = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
        if ((stIspDNRBitDepthe - eIspDNRBitDepth_dsc_0 < 5) ||
            ((stIspDNRBitDepthe == eIspDNRBitDepth_6 && (s32Val = _IspHalLogFlagEnabled(0x4000), s32Val != 0))))
        {
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WPITCH, u32DataFramePitch);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_RING_BUF_LINESM1, (s16)u32RingHeightTotal - 1);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WHEIGHT, u32RingHeightCur);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR1_0, u32CurAddr);
            s32Val = (int)((u32CurAddr >> 0x10) >> 0x20);
            u32Val = (u32)(u32CurAddr >> 0x10);
            bVal = s32Val == 0;
            if (s32Val == 0)
            {
                bVal = u32Val < 0x10000;
            }
            if (!bVal)
            {
                u32Val = 0xffff;
            }
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR1_1, u32Val);
            ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_RING_RENEW, 1);
        }
    }
    return 0;
}

int HalIspTnrWdmaSetEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WDMA_EN, bEnable);
    return 0;
}

int HalIspTnrSetWdmaConfig(HAL_ISP_HANDLE hnd, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u16 u16Height;
    u8 uVar1;
    u16 uVar2;
    u32 uVar3;
    u32 uVar4;
    volatile iford_reg_sgwdma *piVar5;
    u32 uVar6;
    u32 uVar7;
    MI_BOOL bVar8;
    IspHalHandle_t *handle = (void *)hnd;

    u16Height = pMotionAttr->u16InHeight;
    uVar2 = HalIspDscCalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth,u16Height, ISP_DSC_RetCase_Sensor0Vsize);
    uVar4 = (u32)u16Height;
    if (uVar2 != 0)
        uVar4 = (u32)uVar2;
    uVar1 = _IspHalLogFlagEnabled(0x100);
    if ((uVar1 != 0) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
    {
        uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
        CamOsPrintf("[%s] wwdith=0x%x, wwidth_pixels=0x%x, wheight=0x%x\n","HalIspTnrSetWdmaConfig", (u32)uVar2,(u32)uVar2,uVar4);
    }
    uVar7 = (u32)pMotionAttr->u32MotBaseWdmaAddr[0];
    uVar6 = *(u32 *)((int)pMotionAttr->u32MotBaseWdmaAddr + 4);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],2,4,0x700);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],2,0,0x3000);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x14,1,0x7000);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x14,0x37,0x1ff);
    piVar5 = handle->isp_tnr_dma_cfg.sgw_chn[0];
    uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
    IspRegWM(handle,piVar5,4,uVar2,0x1fff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],6,(u16)uVar4,0xffff);
    piVar5 = handle->isp_tnr_dma_cfg.sgw_chn[0];
    uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
    IspRegWM(handle,piVar5,8,uVar2,0x7fff);
    piVar5 = handle->isp_tnr_dma_cfg.sgw_chn[0];
    uVar2 = _ISP_TNR_CalReqNum(eDnrCompressLevel,pMotionAttr->u16InWidth);
    IspRegWM(handle,piVar5,10,uVar2,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0xc,(u16)((uVar7 << 0xc) >> 0x10),0xffff);
    uVar3 = uVar6 >> 0x14;
    uVar4 = uVar7 >> 0x14 | uVar6 << 0xc;
    bVar8 = uVar3 == 0;
    if (uVar3 == 0)
        bVar8 = uVar4 < 0x10000;
    if (!bVar8)
        uVar4 = 0xffff;
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0xe,(u16)uVar4,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0,1,0x10);
    IspRegWM(handle,handle->isp0_cfg,0x10,0,0x40);
    IspRegWM(handle,handle->isp0_cfg,0x10,1,0x40);
    return 0;
}

int HalIspTnrEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_tnr_cfg,0,(u16)bEn,1);
    return 0;
}

int HalIspTnrEngineReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    s8 cVar1;
    IspHalHandle_t *handle = (void *)hnd;

    if ((int)(eResetFlag << 0x1f) < 0)
    {
        cVar1 = '\n';
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE0,1,handle->isp_tnr_dma_cfg.sgwgrp_cfg, handle->isp_tnr_dma_cfg.sgw_chn[0]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE0,1,handle->isp_tnr_dma_cfg.sgrgrp_cfg, handle->isp_tnr_dma_cfg.sgr_chn[0]);
        do
        {
            cVar1 = cVar1 + -1;
            IspRegWM(handle,handle->isp0_cfg,0x10,0,0x20);
        } while (cVar1 != 0);
        HalIspDscReset(handle,1);
    }
    if ((int)(eResetFlag << 0x1e) < 0)
    {
        HalIspDscReset(handle,2);
        IspRegWM(handle,handle->isp0_cfg,0x10,1,0x20);
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE0,2,handle->isp_tnr_dma_cfg.sgwgrp_cfg, handle->isp_tnr_dma_cfg.sgw_chn[0]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE0,2,handle->isp_tnr_dma_cfg.sgrgrp_cfg, handle->isp_tnr_dma_cfg.sgr_chn[0]);
    }
    return 0;
}

int HalIspDnrEngineReset(HAL_ISP_HANDLE hnd, u32 u32DnrEngine, u32 eResetFlag)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;
    u32 uVar2;
    s8 cVar3;

    uVar1 = _IspHalLogFlagEnabled(0x20);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] RST 3DNR\n","HalIspDnrEngineReset");
    if ((int)(eResetFlag << 0x1f) < 0)
    {
        cVar3 = '\n';
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE0,1,*(iford_reg_sgwgrp **)((int)hnd + 0xb4), *(iford_reg_sgwdma **)((int)hnd + 0xb8));
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE1,1,*(iford_reg_sgwgrp **)((int)hnd + 0xb4), *(iford_reg_sgwdma **)((int)hnd + 0xbc));
        HalIspGenericRdmaReset(hnd,E_ISP_DMA_PIPE0,1,*(iford_reg_sgrgrp **)((int)hnd + 200), *(iford_reg_sgrdma **)((int)hnd + 0xcc));
        HalIspGenericRdmaReset(hnd,E_ISP_DMA_PIPE1,1,*(iford_reg_sgrgrp **)((int)hnd + 200), *(iford_reg_sgrdma **)((int)hnd + 0xd0));
        do
        {
            cVar3 = cVar3 + -1;
            IspRegWM(hnd,handle->isp0_cfg,0x10,0,2);
        } while (cVar3 != 0);
        HalIspTnrEngineReset(hnd,1);
    }
    if ((int)(eResetFlag << 0x1e) < 0)
    {
        HalIspTnrEngineReset(hnd,2);
        IspRegWM(hnd,handle->isp0_cfg,0x10,1,2);
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE0,2,*(iford_reg_sgwgrp **)((int)hnd + 0xb4), *(iford_reg_sgwdma **)((int)hnd + 0xb8));
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE1,2,*(iford_reg_sgwgrp **)((int)hnd + 0xb4), *(iford_reg_sgwdma **)((int)hnd + 0xbc));
        HalIspGenericRdmaReset(hnd,E_ISP_DMA_PIPE0,2,*(iford_reg_sgrgrp **)((int)hnd + 200), *(iford_reg_sgrdma **)((int)hnd + 0xcc));
        HalIspGenericRdmaReset(hnd,E_ISP_DMA_PIPE1,2,*(iford_reg_sgrgrp **)((int)hnd + 200), *(iford_reg_sgrdma **)((int)hnd + 0xd0));
    }
    return 0;
}

void HalIspIrqResetIp(HAL_ISP_HANDLE hnd, u32 nResetIpFlag)
{
    u16 uVar2;
    u8 u8LoadReg;
    u8 uVar4;
    volatile iford_reg_dsc_enc1 *piVar5;
    volatile iford_reg_dsc_dec1 *piVar6;
    volatile iford_reg_sgrdma *piVar7;
    volatile iford_reg_sgwdma *piVar8;
    volatile iford_reg_isp_wdma420 *piVar9;
    s8 cVar10;
    volatile iford_reg_isp0 *piVar11;
    u32 uVar12;
    volatile iford_reg_isp1 *piVar13;
    volatile iford_reg_isp2 *piVar14;
    u32 uVar15;
    IspHalHandle_t *handle = (void *)hnd;

    if ((nResetIpFlag & 0x100) != 0)
        _HalIspForceSetMaskAfifo(handle,0,1);
    if ((nResetIpFlag & 0x200) != 0)
        _HalIspForceSetMaskAfifo(handle,1,1);
    if ((nResetIpFlag & 0x400) != 0)
        _HalIspForceSetMaskAfifo(handle,2,1);
    if ((nResetIpFlag & 0x800) != 0)
        _HalIspForceSetMaskAfifo(handle,3,1);
    if ((nResetIpFlag & 0x10) != 0)
    {
        piVar11 = handle->isp0_cfg;
        uVar2 = piVar11->reg_isp_dummy4;
        piVar11->reg_isp_dummy4 = 0;
        handle->isp_xvr_cfg->reg_isp_rdma00_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_rdma01_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_wdma00_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_wdma01_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_wdma10_gated_clk_en = 0;
        _HalIspCheckRstSgdma(handle,0,0x30);
        _HalIspCheckRstSgdma(handle,1,0x30);
        cVar10 = '\n';
        do
        {
            cVar10 = cVar10 + -1;
            handle->isp0_cfg->reg_isp_sw_rdma_rstz = 0;
        } while (cVar10 != 0);
        handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 1;
        handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 1;
        handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 1;
        piVar7 = handle->isp_rdma_cfg[0].sgr_chn[0];
        piVar7->reg_raddr_fifo_push = 1;
        piVar7 = handle->isp_rdma_cfg[0].sgr_chn[1];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_wdma_cfg[0].sgw_chn[0];
        piVar8->reg_waddr_fifo_push = 1;
        piVar8 = handle->isp_wdma_cfg[0].sgw_chn[1];
        piVar8->reg_waddr_fifo_push = 1;
        piVar8 = handle->isp_wdma_cfg[1].sgw_chn[0];
        piVar8->reg_waddr_fifo_push = 1;
        handle->isp_xvr_cfg->reg_isp_wdma00_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_wdma01_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_wdma10_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_rdma00_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_rdma01_gated_clk_en = 1;
        handle->isp0_cfg->reg_isp_dummy4 = uVar2 & 0xff;
    }
    if ((int)(nResetIpFlag << 0x1f) < 0)
    {
        piVar11 = handle->isp0_cfg;
        uVar2 = piVar11->reg_isp_dummy4;
        piVar11->reg_isp_dummy4 = 0;
        handle->isp0_cfg->reg_isp_yuvdma_gated_clk_en = 0;
        _HalIspCheckRstSgdma(handle,0,0xf);
        _HalIspCheckRstRotDma(handle,0);
        piVar11 = handle->isp0_cfg;
        u8LoadReg = piVar11->reg_load_reg;
        piVar11->reg_load_reg = 1;
        handle->isp0_cfg->reg_db_batch_mode = 0;
        piVar9 = handle->isp_imgdma_cfg.dma420_cfg;
        piVar9->reg_sc_frm_w_dma_en = 0;
        piVar8 = handle->isp_imgdma_cfg.sgw420_chn[0];
        piVar8->reg_wdma_en = 0;
        piVar8 = handle->isp_imgdma_cfg.sgw420_chn[1];
        piVar8->reg_wdma_en = 0;
        piVar8 = handle->isp_imgdma_cfg.sgw420_chn[2];
        piVar8->reg_wdma_en = 0;
        cVar10 = '\n';
        do
        {
            cVar10 = cVar10 + -1;
            handle->isp0_cfg->reg_isp_sw_420dma_rstz = 0;
        } while (cVar10 != 0);
        uVar15 = 10;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 1;
        piVar9 = handle->isp_imgdma_cfg.dma420_cfg;
        piVar9->reg_sc_frm_w_dma_en = 1;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 0;
        do
        {
            uVar12 = uVar15 - 1;
            uVar15 = uVar12 & 0xff;
            handle->isp0_cfg->reg_isp_sw_rstz = 0;
        } while (uVar15 != 0);
        piVar5 = handle->isp_dsc_cfg[1].enc1_cfg;
        piVar5->reg_dsc_sw_rstz = uVar12;
        piVar6 = handle->isp_dsc_cfg[1].dec1_cfg;
        piVar6->reg_dsc_sw_rstz = uVar12;
        handle->isp0_cfg->reg_isp_tnrdsc_enc_rstz = uVar12;
        handle->isp0_cfg->reg_isp_tnrdsc_dec_rstz = uVar12;
        handle->isp0_cfg->reg_isp_tnrdsc_enc_rstz = 1;
        handle->isp0_cfg->reg_isp_tnrdsc_dec_rstz = 1;
        piVar5 = handle->isp_dsc_cfg[1].enc1_cfg;
        piVar5->reg_dsc_sw_rstz = 1;
        piVar6 = handle->isp_dsc_cfg[1].dec1_cfg;
        piVar6->reg_dsc_sw_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_rstz = 1;
        handle->isp0_cfg->reg_load_reg = u8LoadReg;
        handle->isp0_cfg->reg_db_batch_mode = uVar12;
        _HalIspCheckRstSgdma(handle,1,0xf);
        _HalIspCheckRstRotDma(handle,1);
        if ((handle->isp_tnr_dma_cfg.sgw_chn[0]->reg_ring_buf_mode == 2) && (handle->isp_tnr_dma_cfg.sgr_chn[0]->reg_ring_buf_mode == 2))
        {
            piVar8 = handle->isp_tnr_dma_cfg.sgw_chn[0];
            piVar8->reg_wheight = uVar12;
            piVar7 = handle->isp_tnr_dma_cfg.sgr_chn[0];
            piVar7->reg_rheight = uVar12;
            handle->isp_tnr_dma_cfg.sgw_chn[0]->reg_waddr1_0 = (handle->isp_dsc_cfg[1].enc1_cfg)->reg_dsc_dummy0;
            handle->isp_tnr_dma_cfg.sgw_chn[0]->reg_waddr1_1 = (handle->isp_dsc_cfg[1].enc1_cfg)->reg_dsc_dummy1;
            handle->isp_tnr_dma_cfg.sgr_chn[0]->reg_raddr1_0 = (handle->isp_dsc_cfg[1].enc1_cfg)->reg_dsc_dummy0;
            handle->isp_tnr_dma_cfg.sgr_chn[0]->reg_raddr1_1 = (handle->isp_dsc_cfg[1].enc1_cfg)->reg_dsc_dummy1;
            piVar8 = handle->isp_tnr_dma_cfg.sgw_chn[0];
            piVar8->reg_ring_renew = 1;
            piVar7 = handle->isp_tnr_dma_cfg.sgr_chn[0];
            piVar7->reg_ring_renew = 1;
            piVar8 = handle->isp_tnr_dma_cfg.sgw_chn[0];
            piVar8->reg_wdma_en = 1;
            piVar7 = handle->isp_tnr_dma_cfg.sgr_chn[0];
            piVar7->reg_rdma_en = 1;
            handle->isp_tnr_dma_cfg.sgw_chn[0]->reg_wheight = (handle->isp_dsc_cfg[1].enc1_cfg)->reg_dsc_dummy2;
            handle->isp_tnr_dma_cfg.sgr_chn[0]->reg_rheight = (handle->isp_dsc_cfg[1].enc1_cfg)->reg_dsc_dummy2;
            piVar5 = handle->isp_dsc_cfg[1].enc1_cfg;
            piVar5->reg_dsc_dummy3 = piVar5->reg_dsc_dummy3 | 1;
        }
        piVar8 = handle->isp_tnr_dma_cfg.sgw_chn[0];
        piVar8->reg_waddr_fifo_push = 1;
        piVar7 = handle->isp_tnr_dma_cfg.sgr_chn[0];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_3dnr_dma_cfg.sgw_chn[0];
        piVar8->reg_waddr_fifo_push = 1;
        piVar7 = handle->isp_3dnr_dma_cfg.sgr_chn[0];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_3dnr_dma_cfg.sgw_chn[1];
        piVar8->reg_waddr_fifo_push = 1;
        piVar7 = handle->isp_3dnr_dma_cfg.sgr_chn[1];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_wdr_dma_cfg.sgw_chn[0];
        piVar8->reg_waddr_fifo_push = 1;
        piVar7 = handle->isp_wdr_dma_cfg.sgr_chn[0];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_wdr_dma_cfg.sgw_chn[1];
        piVar8->reg_waddr_fifo_push = 1;
        piVar7 = handle->isp_wdr_dma_cfg.sgr_chn[1];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_wdr_dma_cfg.sgw_chn[2];
        piVar8->reg_waddr_fifo_push = 1;
        piVar7 = handle->isp_wdr_dma_cfg.sgr_chn[2];
        piVar7->reg_raddr_fifo_push = 1;
        piVar8 = handle->isp_imgdma_cfg.sgw420_chn[0];
        piVar8->reg_wbase_clr = 1;
        piVar8 = handle->isp_imgdma_cfg.sgw420_chn[1];
        piVar8->reg_wbase_clr = 1;
        piVar8 = handle->isp_imgdma_cfg.sgw420_chn[2];
        piVar8->reg_wbase_clr = 1;
        if (((nResetIpFlag & 0x10) != 0) && ((int)(handle->isp_hdr_cfg->reg_hdr_en << 0x1f) < 0))
        {
            handle->isp_xvr_cfg->reg_isp_wdma01_gated_clk_en = 0;
            handle->isp_xvr_cfg->reg_isp_rdma01_gated_clk_en = 0;
            piVar7 = handle->isp_rdma_cfg[0].sgr_chn[1];
            piVar7->reg_raddr_fifo_push = 1;
            piVar8 = handle->isp_wdma_cfg[0].sgw_chn[1];
            piVar8->reg_waddr_fifo_push = 1;
            handle->isp_xvr_cfg->reg_isp_wdma01_gated_clk_en = 1;
            handle->isp_xvr_cfg->reg_isp_rdma01_gated_clk_en = 1;
        }
        handle->isp_3dnr0_cfg->reg_1st_frame = 1;
        piVar13 = handle->isp1_cfg;
        piVar13->reg_g1_cmdq_irq_force = 0x2;
        piVar14 = handle->isp2_cfg;
        piVar14->reg_g2_cmdq_irq_force = 0x40;
        piVar11 = handle->isp0_cfg;
        piVar11->reg_g0_cmdq_irq_mask2 = 0x7fff;
        piVar11 = handle->isp0_cfg;
        piVar11->reg_g0_cmdq_irq_force2 = 0x8000;
        handle->isp0_cfg->reg_isp_clr_frm_cnt = 1;
        handle->isp0_cfg->reg_isp_yuvdma_gated_clk_en = (u32)uVar2;
        handle->isp0_cfg->reg_isp_dummy4 = uVar2 & 0xff;
    }
    if ((int)(nResetIpFlag << 0x1d) < 0)
    {
        _HalIspCheckRstSgdma(handle,0,3);
        cVar10 = '\n';
        do
        {
            cVar10 = cVar10 + -1;
            handle->isp0_cfg->reg_isp_sw_dnr0_rstz = 0;
        } while (cVar10 != 0);
        handle->isp0_cfg->reg_isp_sw_dnr0_rstz = 1;
        _HalIspCheckRstSgdma(handle,1,3);
    }
    if ((int)(nResetIpFlag << 0x1a) < 0)
    {
        piVar11 = handle->isp0_cfg;
        uVar15 = 10;
        u8LoadReg = piVar11->reg_load_reg;
        piVar11->reg_load_reg = 1;
        handle->isp0_cfg->reg_db_batch_mode = 0;
        _HalIspCheckRstSgdma(handle,0,8);
        do
        {
            uVar12 = uVar15 - 1;
            uVar15 = uVar12 & 0xff;
            handle->isp0_cfg->reg_isp_sw_420dma_rstz = 0;
        } while (uVar15 != 0);
        piVar9 = handle->isp_imgdma_cfg.dma420_cfg;
        piVar9->reg_sc_frm_w_dma_en = uVar12;
        piVar9 = handle->isp_imgdma_cfg.dma420_cfg;
        piVar9->reg_sc_frm_w_dma_en = 1;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 1;
        _HalIspCheckRstSgdma(handle,1,8);
        handle->isp0_cfg->reg_load_reg = u8LoadReg;
        handle->isp0_cfg->reg_db_batch_mode = uVar12;
    }
    if ((int)(nResetIpFlag << 0x19) < 0)
    {
        _HalIspCheckRstRotDma(handle,0);
        _HalIspCheckRstRotDma(handle,1);
    }
    if (((int)(nResetIpFlag << 0x18) < 0) && ((nResetIpFlag & 0xf00) != 0))
    {
        piVar13 = handle->isp1_cfg;
        if (((((int)(piVar13->reg_srcp0_aff_sel << 0x1d) < 0) || (uVar15 = 1, 1 << (*((volatile u8 *)piVar13 + 0x40) & 3) != (nResetIpFlag & 0xfff) >> 8)) && (((int)(piVar13->reg_srcp1_aff_sel << 0x1d) < 0 || (uVar15 = 1, 1 << (*((volatile u8 *)piVar13 + 0x44) & 3) != (nResetIpFlag & 0xfff) >> 8)))) && (((int)(piVar13->reg_srcp2_aff_sel << 0x1d) < 0 || (uVar15 = 1, 1 << (*((volatile u8 *)piVar13 + 0x48) & 3) != (nResetIpFlag & 0xfff) >> 8))))
        {
            if ((int)(piVar13->reg_srcp3_aff_sel << 0x1d) < 0)
            {
                uVar15 = 0;
            }
            else
                uVar15 = (u32)(1 << (*((volatile u8 *)piVar13 + 0x4c) & 3) == (nResetIpFlag & 0xfff) >> 8);
        }
        if ((-1 < (int)(piVar13->reg_srcp4_aff_sel << 0x1d)) && (1 << (*((volatile u8 *)piVar13 + 0x50) & 3) == (nResetIpFlag & 0xfff) >> 8))
            uVar15 = uVar15 | 2;
        if (-1 < (int)(uVar15 << 0x1e))
        {
            if ((-1 < (int)(piVar13->reg_srcp5_aff_sel << 0x1d)) && (1 << (*((volatile u8 *)piVar13 + 0x54) & 3) == (nResetIpFlag & 0xfff) >> 8))
                uVar15 = uVar15 | 2;
            if (-1 < (int)(uVar15 << 0x1e))
            {
                if ((-1 < (int)(piVar13->reg_srcp6_aff_sel << 0x1d)) && (1 << (*((volatile u8 *)piVar13 + 0x58) & 3) == (nResetIpFlag & 0xfff) >> 8))
                    uVar15 = uVar15 | 2;
                if (((-1 < (int)(uVar15 << 0x1e)) && (-1 < (int)(piVar13->reg_srcp7_aff_sel << 0x1d))) && (1 << (*((volatile u8 *)piVar13 + 0x5c) & 3) == (nResetIpFlag & 0xfff) >> 8))
                    uVar15 = uVar15 | 2;
            }
        }
        if ((int)(uVar15 << 0x1f) < 0)
        {
            do
            {
            } while ((handle->isp0_cfg->reg_irq_raw_status & 0x200) != 0);
            handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 1;
            uVar12 = IspLogGetEn();
            if ((int)(uVar12 << 0x1f) < 0)
                CamOsPrintf("\n~rw0~");
        }
        if ((int)(uVar15 << 0x1e) < 0)
        {
            handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 1;
            uVar15 = IspLogGetEn();
            if ((int)(uVar15 << 0x1f) < 0)
                CamOsPrintf("\n~rw1~");
        }
    }
    if ((nResetIpFlag & 0x100) != 0)
        _HalIspForceSetMaskAfifo(handle,0,0);
    if ((nResetIpFlag & 0x200) != 0)
        _HalIspForceSetMaskAfifo(handle,1,0);
    if ((nResetIpFlag & 0x400) != 0)
        _HalIspForceSetMaskAfifo(handle,2,0);
    if ((nResetIpFlag & 0x800) != 0)
        _HalIspForceSetMaskAfifo(handle,3,0);
    if ((int)(nResetIpFlag << 0x10) < 0)
    {
        handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo0_maxvalid = 1;
        handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo1_maxvalid = 1;
        handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo2_maxvalid = 1;
        handle->isp_xvr_cfg->reg_isp_sw_aff3_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_aff3_rstz = 1;
        handle->isp0_cfg->reg_clr_afifo3_maxvalid = 1;
    }
    uVar4 = _IspHalLogFlagEnabled(0x1000);
    if ((uVar4 != 0) && (uVar15 = IspLogGetEn(), (int)(uVar15 << 0x1f) < 0))
        CamOsPrintf("[rt]0x%x-\n",nResetIpFlag);
    uVar4 = _IspHalLogFlagEnabled(0x200000);
    if ((uVar4 != 0) && ((g_stIspInts[0].nIspIntCnt[6] == 3 || (g_stIspInts[0].nIspIntCnt[8] == 3))))
    {
        handle->isp0_cfg->reg_c_irq_mask = handle->isp0_cfg->reg_c_irq_mask | 0x1c0;
        handle->isp0_cfg->reg_c_irq_mask2 = handle->isp0_cfg->reg_c_irq_mask2 | 0x800;
        uVar15 = IspLogGetEn();
        if ((int)(uVar15 << 0x1f) < 0)
        {
            CamOsPrintf("Mask Fifo & ROT INT...\n");
            return;
        }
    }
}

int HalIspDeinitSwIfWdma(HAL_ISP_HANDLE hnd)
{
    ISP_PIPE_e isp_pipe;
    ISP_PIPE_e IVar1;

    isp_pipe = E_ISP_PIPE_0;
    do
    {
        HalIspIrqResetSwIf(hnd,isp_pipe,1);
        IVar1 = isp_pipe + E_ISP_PIPE_1;
        HalIspIrqResetSwIf(hnd,isp_pipe,0);
        isp_pipe = IVar1;
    } while (IVar1 != E_ISP_PIPE_MAX);
    HalIspInterfaceClkEnable(hnd,E_ISP_PIPE_0,0);
    HalIspInterfaceClkEnable(hnd,E_ISP_PIPE_1,0);
    HalIspInterfaceClkEnable(hnd,E_ISP_PIPE_2,0);
    return 0;
}

int HalIspTnrEngineUpdate(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount)
{
    u16 nVal;
    u8 uVar1;
    IspDNRBitDepth_e IVar2;
    u32 uVar3;
    int v1;
    IspHalHandle_t *handle = (void *)hnd;

    IVar2 = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (IVar2 == eIspDNRBitDepth_6)
    {
        v1 = 1;
    }
    else if (IVar2 - eIspDNRBitDepth_dsc_0 < 5)
    {
        nVal = (u16)u32FrameCount & 1;
        IspRegWM(handle,handle->isp_tnr_cfg,0x30,0,0x8000);
        IspRegWM(handle,handle->isp_tnr_cfg,0x30,2 - nVal,0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x5e,0,1);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,nVal,0x80);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,1,0x200);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x26,nVal,0x80);
        v1 = 2;
    }
    else
        v1 = 0;
    uVar1 = _IspHalLogFlagEnabled(0x100);
    if ((uVar1 != 0) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
        CamOsPrintf("[%s] Mode=%d, Count=%d\n","HalIspTnrEngineUpdate",v1,u32FrameCount);
    return 0;
}

int HalIspImiEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn, ss_miu_addr_t nMiuAddr)
{

    return 0;
}

int HalIspImiReservedSize(void)
{

    return 0;
}

int HalIspImiGetWidthLimit(void)
{

    return 0;
}

int HalIspRotEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    if (!_IspHalLogFlagEnabled(0x8000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, enable);

    return 0;
}

int HalIspRotEngineSwReset(HAL_ISP_HANDLE hnd, MS_BOOL reset)
{

    return 0;
}


int HalIspRotRdmaEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}


int HalIspRotSetRdmaRingMode(HAL_ISP_HANDLE hnd, MS_BOOL enable, u8 u8BufNum)
{

    return 0;
}


int HalIspRotBitDepth(HAL_ISP_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width)
{

    return 0;
}


int HalIspRotSetRdmaBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pu32AddrBase, MS_BOOL bRingEn)
{

    return 0;
}

int HalIspRotRdmaHBlanking(HAL_ISP_HANDLE hnd, u16 u16HBlanking)
{

    return 0;
}

int HalIspRotSetFramePeriod(u32 nDevId, HAL_ISP_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight)
{

    return 0;
}

int HalIspRotGetInputImageResolution(HAL_ISP_HANDLE hnd, u16 *u16Width, u16 *u16Height)
{

    return 0;
}

int HalIspRotRdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum)
{

    return 0;
}


int HalIspRotRdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle)
{

    return 0;
}


u16 HalIspRotGetOutputLineCnt(HAL_ISP_HANDLE hnd)
{
    return ISP_HND(hnd)->isp_rot_cfg->reg_rot_rdma_line_cnt_rd;
}

MS_BOOL _HalIspRotIsRotType(IspRotationType_e eRotDirection)
{
    if (eIspRotationType_270_Mirror < eRotDirection)
        return 0;
    return (1 << (eRotDirection & 0xff) & 0xcaU) != 0;
}

int HalIspRotDmaMiuReqParam(HAL_ISP_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_RDMA_REQ_NUM, 0x20);
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_CYCLE, 0x10);
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_WDMA_REQ_NUM, 0x20);
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_WDMA_WREQ_CYCLE, 0x10);

    return 0;
}

MS_BOOL HalIspRotEngineMode(IspRotationType_e eRotDirection)
{
    return (eRotDirection & ~eIspRotationType_Mirror) != eIspRotationType_0;
}

int HalIspRotDirection(HAL_ISP_HANDLE hnd, IspRotationType_e eRotDirection)
{
    MS_BOOL MVar1;
    int iVar2;
    u16 uVar3;
    u16 nVal;
    u8 u8IspClkEn;
    u32 u32IspFreq;
    IspHalHandle_t *handle = (void *)hnd;

    if (eRotDirection == eIspRotationType_Flip)
    {
        HalClkgenGetFreq(0,E_CLKGEN_ID_ISP_IMG,&u32IspFreq,&u8IspClkEn);
        if (u32IspFreq == 0xc0)
        {
            uVar3 = 2;
        }
        else
            uVar3 = 3;
        IspRegWM(handle,handle->isp1_cfg,0x88,uVar3,7);
        uVar3 = 0;
    LAB_60020b32:
        IspRegWM(handle,handle->isp0_cfg,4,uVar3,1);
        nVal = 2;
        goto LAB_60020b7c;
    }
    IspRegWM(handle,handle->isp1_cfg,0x88,0,7);
    switch (eRotDirection)
    {
        case eIspRotationType_0:
        case eIspRotationType_90:
            uVar3 = 0;
            break;
        case eIspRotationType_180:
            uVar3 = 1;
            goto LAB_60020b32;
        case eIspRotationType_270:
            uVar3 = 1;
            goto LAB_60020bb8;
        case eIspRotationType_Mirror:
        case eIspRotationType_270_Mirror:
            uVar3 = 1;
            break;
        default:
            iVar2 = -1;
            goto LAB_60020b9e;
        case eIspRotationType_90_Mirror:
            uVar3 = 0;
        LAB_60020bb8:
            nVal = 1;
            IspRegWM(handle,handle->isp0_cfg,4,uVar3,1);
            goto LAB_60020b7c;
    }
    IspRegWM(handle,handle->isp0_cfg,4,uVar3,1);
    nVal = 0;
LAB_60020b7c:
    IspRegWM(handle,handle->isp_rot_cfg,0,nVal,0x300);
    MVar1 = HalIspRotEngineMode(eRotDirection);
    IspRegWM(handle,handle->isp_rot_cfg,0,(u16)(MVar1 != 0),1);
    iVar2 = 0;
LAB_60020b9e:
    return iVar2;
}

u32 HalIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost)
{
    u16 uVar1;
    s64 v0;
    s64 lVar2;
    u16 uVar3;
    u8 uVar4;
    MS_BOOL MVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u16 uVar12;
    IspRotationType_e eRotDirection;
    int iVar13;
    u32 v1;
    u32 b;
    int iVar14;
    u32 v1_00;
    u32 v1_01;
    int iVar15;
    int iVar16;
    u32 uVar17;
    u32 v0_00;
    u32 uVar18;
    int iVar19;
    int v4;
    u32 uVar20;
    u32 uVar21;
    u32 uVar22;
    MI_BOOL bVar23;
    u64 uVar24;
    u64 uVar25;
    u32 local_80;
    u32 local_7c;
    u32 local_78;
    u32 local_74;
    u32 local_68;
    u32 uStack_64;
    u32 local_50;
    u32 local_4c;
    u8 u8IspClkEn;
    u32 u32IspFreq;

    uVar1 = ptIspRotParam_t->u16FrameWidth;
    v1 = (u32)uVar1;
    uVar22 = (u32)ptIspRotParam_t->u16Fps;
    uVar17 = (u32)ptIspRotParam_t->u16SliceRatio;
    b = (u32)ptIspRotParam_t->u16FrameHeight;
    uVar20 = (u32)ptIspRotParam_t->u16ExtraEn;
    uVar18 = (u32)ptIspRotParam_t->u16ClockRatioBeta;
    HalClkgenGetFreq(0,E_CLKGEN_ID_ISP_IMG,&u32IspFreq,&u8IspClkEn);
    v0 = (u64)u32IspFreq * 1000000;
    uVar4 = _IspHalLogFlagEnabled(2);
    if ((uVar4 != 0) && (uVar6 = IspLogGetEn(), (int)(uVar6 << 0x1f) < 0))
    {
        CamOsPrintf("[IspClk=%lld, Freq=%d, En=%d]\n", v0, u32IspFreq, (u32)u8IspClkEn);
    }
    if (((((0x1248 < v1) || (0xdb0 < b)) || (0x78 < uVar22)) || ((2000 < uVar17 || (1 < uVar20)))) || (2000 < uVar18))
    {
        uVar18 = IspLogGetEn();
        uVar7 = 0;
        uVar25 = g_u64FrameClockTotalCosted;
        if ((uVar18 & 2) != 0)
        {
            CamOsPrintf("[%s] Param error...\n","HalIspRotCalBufSize");
            uVar7 = 0;
            uVar25 = g_u64FrameClockTotalCosted;
        }
        goto LAB_60020c92;
    }
    uVar4 = _IspHalLogFlagEnabled(2);
    if ((uVar4 != 0) && (uVar6 = IspLogGetEn(), (int)(uVar6 << 0x1f) < 0))
    {
        CamOsPrintf("[%s] W=%d, H=%d, Fps=%d, SliceRatio=%d, ExtraEn=%d, ClockRatioBeta=%d, Type=%d\n", "HalIspRotCalBufSize",v1,b,uVar22,uVar17,uVar20,uVar18,ptIspRotParam_t->eRotType);
    }
    uVar4 = _IspHalLogFlagEnabled(0x10);
    eRotDirection = ptIspRotParam_t->eRotType;
    if (uVar4 != 0)
        uVar20 = 1;
    MVar5 = _HalIspRotIsFlipType(eRotDirection);
    uVar21 = v1 + 7;
    uVar6 = (int)uVar21 >> 3;
    iVar15 = 0;
    if (MVar5 != 0)
    {
        iVar15 = b * (((uVar21 >> 3) + 0x1f) & 0xffffffe0) * 8;
        uVar3 = (u16)(((int)(uVar6 + 0x1f) >> 5) << 4);
        ptIspRotParam_t->u16RetWidth0 = uVar3;
        ptIspRotParam_t->u16RetPitch00 = uVar3;
    }
    MVar5 = _HalIspRotIsRotType(eRotDirection);
    uVar3 = (u16)uVar6;
    if (MVar5 == 0)
    {
        uVar25 = 0;
    }
    else
    {
        uVar8 = ((u32)(v1 * 1000) / (u32)(b));
        bVar23 = uVar17 < (uVar8 & 0xffff);
        local_7c = uVar6;
        if (bVar23)
            local_7c = (uVar6 + 1) >> 1;
        local_80 = (u32)bVar23;
        uVar17 = (int)(b + 7) >> 3;
        uVar9 = ((u32)(uVar17 * 1000) / (u32)(local_7c));
        uVar9 = uVar9 & 0xffff;
        if (uVar9 < 1000)
            uVar9 = 1000;
        uVar10 = uVar9;
        if (uVar20 == 0)
        {
            local_78 = 0;
        }
        else if (uVar18 < uVar9)
        {
            uVar10 = ((u32)(local_7c * uVar18) / (u32)(uVar9));
            local_78 = (local_7c - uVar10) & 0xffff;
            uVar10 = uVar18;
        }
        else
            local_78 = 0;
        if (local_80 == 0)
        {
            uVar11 = 0;
            uVar18 = 0;
            uVar20 = 0;
            local_74 = 0;
        }
        else
        {
            local_74 = uVar21 >> 4;
            uVar11 = ((u32)(uVar17 * 1000) / (u32)((int)uVar21 >> 4));
            uVar11 = uVar11 & 0xffff;
            if (uVar11 < 1000)
                uVar11 = 1000;
            if (uVar20 == 0)
            {
                uVar20 = 0;
                uVar18 = uVar11;
            }
            else if (uVar18 < uVar11)
            {
                uVar20 = ((u32)(((int)uVar21 >> 4) * uVar18) / (u32)(uVar11));
                uVar20 = (local_74 - uVar20) & 0xffff;
            }
            else
            {
                uVar20 = 0;
                uVar18 = uVar11;
            }
        }
        uVar4 = _IspHalLogFlagEnabled(2);
        if (uVar4 != 0)
        {
            uVar21 = IspLogGetEn();
            if ((int)(uVar21 << 0x1f) < 0)
                CamOsPrintf("[wh_ratio=%d, slice_num=%d, height_r=%d]\n",uVar8 & 0xffff,local_80,uVar17);
            uVar4 = _IspHalLogFlagEnabled(2);
            if (uVar4 != 0)
            {
                uVar8 = IspLogGetEn();
                if ((int)(uVar8 << 0x1f) < 0)
                    CamOsPrintf("[width0=%d, clock_ratio_0=%d, clock_ratio_beta_0=%d, extra0=%d]\n",local_7c, uVar9,uVar10,local_78);
                uVar4 = _IspHalLogFlagEnabled(2);
                if ((uVar4 != 0) && (uVar8 = IspLogGetEn(), (int)(uVar8 << 0x1f) < 0))
                    CamOsPrintf("[width1=%d, clock_ratio_1=%d, clock_ratio_beta_1=%d, extra1=%d]\n",local_74, uVar11,uVar18,uVar20);
            }
        }
        uVar24 = (u64)b * (u64)uVar22 * (u64)uVar1;
        lVar2 = (uVar24 & 0xffffffff) * 0x4b0;
        uVar24 = ((u64)((((u64)(u32)((int)(uVar24 >> 0x20) * 0x4b0 + (int)((u64)lVar2 >> 0x20)) << 32) | (u32)((int)lVar2))) / (u64)(1000));
        iVar15 = (int)(uVar24 >> 0x20);
        uVar4 = _IspHalLogFlagEnabled(2);
        local_68 = (u32)v0;
        uStack_64 = (u32)((u64)v0 >> 0x20);
        if (u16IsRealTimeMode == 0)
        {
            lVar2 = (u64)uVar10 * (uVar24 & 0xffffffff);
            uVar25 = ((u64)((((u64)(u32)(uVar10 * iVar15 + (int)((u64)lVar2 >> 0x20)) << 32) | (u32)((int)lVar2))) / (u64)(1000));
            if ((uVar4 != 0) && (uVar18 = IspLogGetEn(), (int)(uVar18 << 0x1f) < 0))
                CamOsPrintf("[AfterClk=%lld, FrameClk=%lld]\n", uVar25, uVar24);
            lVar2 = uVar25 + g_u64FrameClockTotalCosted;
            local_50 = (u32)lVar2;
            local_4c = (u32)((u64)lVar2 >> 0x20);
            bVar23 = local_4c <= uStack_64;
            if (uStack_64 == local_4c)
                bVar23 = local_50 <= local_68;
            if ((!bVar23) && (uVar18 = IspLogGetEn(), (int)(uVar18 << 0x1f) < 0))
                CamOsPrintf("[%s] ROT_NOITCE! Isp FM(%lld, %lld, %lld).","HalIspRotCalBufSize",v0, g_u64FrameClockTotalCosted,uVar25);
            if (u16IsCalClockCost != 0)
                g_u64FrameClockTotalCosted = uVar25 + g_u64FrameClockTotalCosted;
        }
        else
        {
            lVar2 = (u64)uVar9 * (uVar24 & 0xffffffff);
            uVar25 = ((u64)((((u64)(u32)(uVar9 * iVar15 + (int)((u64)lVar2 >> 0x20)) << 32) | (u32)((int)lVar2))) / (u64)(1000));
            uVar18 = (u32)(uVar25 >> 0x20);
            if ((uVar4 != 0) && (uVar8 = IspLogGetEn(), (int)(uVar8 << 0x1f) < 0))
                CamOsPrintf("[AfterClk=%lld, FrameClk=%lld]\n", uVar25, uVar24);
            bVar23 = uVar18 <= uStack_64;
            if (uStack_64 == uVar18)
                bVar23 = (u32)uVar25 <= local_68;
            if ((bVar23) && (uVar4 = _IspHalLogFlagEnabled(0x10), uVar4 != 0))
            {
                uVar4 = _IspHalLogFlagEnabled(2);
                if ((uVar4 != 0) && (uVar18 = IspLogGetEn(), (int)(uVar18 << 0x1f) < 0))
                    CamOsPrintf("[Extra 0 + 1 to 0]\n");
                if (u16IsCalClockCost != 0)
                    g_u64FrameClockTotalCosted = uVar25;
                uVar20 = 0;
                local_78 = uVar20;
            }
            else
            {
                lVar2 = (u64)uVar10 * (uVar24 & 0xffffffff);
                uVar25 = ((u64)((((u64)(u32)(uVar10 * iVar15 + (int)((u64)lVar2 >> 0x20)) << 32) | (u32)((int)lVar2))) / (u64)(1000));
                uVar18 = (u32)(uVar25 >> 0x20);
                bVar23 = uVar18 <= uStack_64;
                if (uStack_64 == uVar18)
                    bVar23 = (u32)uVar25 <= local_68;
                if ((!bVar23) && (uVar18 = IspLogGetEn(), (int)(uVar18 << 0x1f) < 0))
                    CamOsPrintf("[%s] ROT_NOITCE! Isp RT(%lld, %lld).","HalIspRotCalBufSize",v0,uVar25);
                g_u64FrameClockTotalCosted = g_u64FrameClockTotalCosted;
                if (u16IsCalClockCost != 0)
                    g_u64FrameClockTotalCosted = uVar25;
            }
        }
        uVar18 = (local_7c + local_78) & 0xffff;
        iVar14 = uVar17 + 7;
        iVar15 = iVar14 - local_7c;
        if (iVar15 < 0)
            iVar15 = iVar15 + 7;
        iVar19 = (int)(uVar18 + 0xf) >> 4;
        uVar8 = (iVar15 << 0xd) >> 0x10 & ~((iVar15 << 0xd) >> 0x1f);
        uVar7 = iVar19 * iVar19 * 0x4000;
        v1_00 = iVar19 * uVar8 * 0x2000;
        iVar15 = v1_00 + iVar19 * iVar19 * 0x4000;
        uVar4 = _IspHalLogFlagEnabled(2);
        if (uVar4 != 0)
        {
            uVar22 = IspLogGetEn();
            if ((int)(uVar22 << 0x1f) < 0)
                CamOsPrintf("[pitch00=%d, BlockPitch00=%d, BlockWidth0=%d, BlockPitch01=%d, BlockHeight0=%d, BlockSize0=%d]\n" ,uVar18,iVar19,(int)(local_7c + 0xf) >> 4,iVar19,uVar8,iVar15);
            uVar4 = _IspHalLogFlagEnabled(2);
            if (uVar4 != 0)
            {
                uVar18 = IspLogGetEn();
                if ((int)(uVar18 << 0x1f) < 0)
                    CamOsPrintf("[Addr00Size=%d, Addr01Size=%d\n",uVar7,v1_00);
            }
        }
        iVar19 = iVar14 - local_74;
        uVar18 = (local_74 + uVar20) & 0xffff;
        if (iVar19 < 0)
            iVar19 = iVar19 + 7;
        iVar13 = (int)(uVar18 + 0xf) >> 4;
        uVar22 = (iVar19 << 0xd) >> 0x10 & ~((iVar19 << 0xd) >> 0x1f);
        v0_00 = iVar13 * iVar13 * 0x4000;
        v1_01 = iVar13 * uVar22 * 0x2000;
        iVar19 = v1_01 + iVar13 * iVar13 * 0x4000;
        uVar4 = _IspHalLogFlagEnabled(2);
        if (uVar4 != 0)
        {
            uVar21 = IspLogGetEn();
            if ((uVar21 & 1) != 0)
            {
                CamOsPrintf("[pitch10=%d, BlockPitch10=%d, BlockWidth1=%d, BlockPitch11=%d, BlockHeight1=%d, BlockSize1=%d]\n" ,uVar18,iVar13,(int)(local_74 + 0xf) >> 4,iVar13,uVar22,iVar19);
            }
            uVar4 = _IspHalLogFlagEnabled(2);
            if (uVar4 != 0)
            {
                uVar18 = IspLogGetEn();
                if ((int)(uVar18 << 0x1f) < 0)
                {
                    CamOsPrintf("[Addr10Size=%d, Addr11Size=%d\n",v0_00,v1_01);
                }
            }
        }
        uVar12 = (u16)(local_7c + local_78);
        ptIspRotParam_t->u16RetPitch00 = uVar12;
        ptIspRotParam_t->u16RetPitch01 = uVar12;
        ptIspRotParam_t->u16RetExtra0 = (u16)local_78;
        ptIspRotParam_t->u16RetExtra1 = (u16)uVar20;
        uVar12 = (u16)(local_74 + uVar20);
        ptIspRotParam_t->u16RetPitch10 = uVar12;
        ptIspRotParam_t->u16RetWidth0 = (u16)local_7c;
        ptIspRotParam_t->u16RetPitch11 = uVar12;
        ptIspRotParam_t->u32RetAddr10Size = v0_00;
        ptIspRotParam_t->u32RetAddr00Size = uVar7;
        ptIspRotParam_t->u32RetAddr01Size = v1_00;
        ptIspRotParam_t->u16RetWidth1 = (u16)local_74;
        ptIspRotParam_t->u32RetAddr11Size = v1_01;
        iVar15 = iVar15 + iVar19;
        if (iVar15 == 0)
        {
        LAB_60021328:
            uVar12 = 0;
        }
        else
        {
            uVar18 = ((u32)(iVar15 * 1000) / (u32)(v1 * b));
            uVar4 = _IspHalLogFlagEnabled(2);
            if (uVar4 != 0)
            {
                uVar20 = IspLogGetEn();
                if ((int)(uVar20 << 0x1f) < 0)
                {
                    CamOsPrintf("[DramSizeRatio=%d]\n",uVar18 & 0xffff);
                }
            }
            if ((uVar18 & 0xffff) < 2000)
                goto LAB_60021328;
            iVar13 = uVar6 * 2;
            iVar19 = (iVar13 + 0xf) >> 4;
            if (uVar6 <= uVar17)
                uVar17 = uVar6;
            iVar14 = iVar14 - uVar6;
            if (iVar14 < 0)
                iVar14 = iVar14 + 7;
            v4 = (int)(uVar17 + 7) >> 3;
            iVar16 = iVar19 * v4;
            uVar18 = iVar14 >> 3 & ~(iVar14 >> 0x1f);
            uVar7 = iVar19 * uVar18 * 0x2000;
            iVar15 = uVar7 + iVar16 * 0x4000;
            uVar4 = _IspHalLogFlagEnabled(2);
            if (uVar4 != 0)
            {
                uVar8 = IspLogGetEn();
                if ((uVar8 & 1) != 0)
                {
                    CamOsPrintf("[pitch00=%d, BlockPitch00=%d, BlockWidth0=%d, BlockPitch01=%d, BlockHeight00=%d, BlockHeight01=%d, BlockSize0=%d]\n" ,iVar13,iVar19,(uVar6 + 0xf) >> 4,iVar19,v4,uVar18,iVar15);
                }
                uVar4 = _IspHalLogFlagEnabled(2);
                if (uVar4 != 0)
                {
                    uVar18 = IspLogGetEn();
                    if ((int)(uVar18 << 0x1f) < 0)
                    {
                        uVar18 = ((u32)(iVar15 * 1000) / (u32)(v1 * b));
                        CamOsPrintf("[PingPong=%d, After DramSizeRatio=%d]\n",1,uVar18 & 0xffff);
                    }
                }
            }
            uVar12 = 1;
            ptIspRotParam_t->u16RetPitch00 = (u16)iVar13;
            ptIspRotParam_t->u16RetPitch01 = (u16)iVar13;
            ptIspRotParam_t->u16RetExtra0 = (u16)local_78;
            ptIspRotParam_t->u16RetWidth0 = uVar3;
            ptIspRotParam_t->u32RetAddr00Size = iVar16 * 0x4000;
            ptIspRotParam_t->u32RetAddr01Size = uVar7;
            ptIspRotParam_t->u16RetExtra1 = 0;
            ptIspRotParam_t->u16RetWidth1 = 0;
            ptIspRotParam_t->u16RetPitch10 = 0;
            ptIspRotParam_t->u16RetPitch11 = 0;
            ptIspRotParam_t->u32RetAddr10Size = 0;
            ptIspRotParam_t->u32RetAddr11Size = 0;
            local_80 = 0;
        }
        ptIspRotParam_t->u16RetIsPingPong = uVar12;
        ptIspRotParam_t->u16RetSliceNumM1 = (u16)local_80;
    }
    ptIspRotParam_t->u64RetFrameClockAfterRot = uVar25;
    ptIspRotParam_t->u16RetMiuRdCnt = uVar3;
    uVar4 = _IspHalLogFlagEnabled(2);
    if (uVar4 != 0)
    {
        uVar18 = IspLogGetEn();
        if ((int)(uVar18 << 0x1f) < 0)
            CamOsPrintf("[u64RetFrameClockAfterRot=%lld, u16RetSliceNumM1=%d, u16RetIsPingPong=%d, u16RetMiuRdCnt=%d\n", ptIspRotParam_t->u64RetFrameClockAfterRot, (u32)ptIspRotParam_t->u16RetSliceNumM1, (u32)ptIspRotParam_t->u16RetIsPingPong, (u32)ptIspRotParam_t->u16RetMiuRdCnt);
        uVar4 = _IspHalLogFlagEnabled(2);
        if (uVar4 != 0)
        {
            uVar18 = IspLogGetEn();
            if ((int)(uVar18 << 0x1f) < 0)
                CamOsPrintf("[%d, %d, %d, %d, %d, %d\n",(u32)ptIspRotParam_t->u16RetExtra0, (u32)ptIspRotParam_t->u16RetWidth0,(u32)ptIspRotParam_t->u16RetPitch00, (u32)ptIspRotParam_t->u16RetPitch01,ptIspRotParam_t->u32RetAddr00Size, ptIspRotParam_t->u32RetAddr01Size);
            uVar4 = _IspHalLogFlagEnabled(2);
            if (uVar4 != 0)
            {
                uVar18 = IspLogGetEn();
                if ((int)(uVar18 << 0x1f) < 0)
                    CamOsPrintf("[%d, %d, %d, %d, %d, %d\n",(u32)ptIspRotParam_t->u16RetExtra1, (u32)ptIspRotParam_t->u16RetWidth1,(u32)ptIspRotParam_t->u16RetPitch10, (u32)ptIspRotParam_t->u16RetPitch11,ptIspRotParam_t->u32RetAddr10Size, ptIspRotParam_t->u32RetAddr11Size);
                uVar4 = _IspHalLogFlagEnabled(2);
                if (uVar4 != 0)
                {
                    uVar18 = IspLogGetEn();
                    if ((int)(uVar18 << 0x1f) < 0)
                        CamOsPrintf("[%s] Size=%d\n","HalIspRotCalBufSize",iVar15);
                }
            }
        }
    }
    uVar7 = iVar15 + 0x100;
    uVar25 = g_u64FrameClockTotalCosted;
LAB_60020c92:
    *(u32 *)((char *)&g_u64FrameClockTotalCosted + 4) = (u32)(uVar25 >> 0x20);
    *(u32 *)&g_u64FrameClockTotalCosted = (u32)uVar25;
    return uVar7;
}

void HalIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t)
{
    if (g_u64FrameClockTotalCosted >= ptIspRotParam_t->u64RetFrameClockAfterRot)
        g_u64FrameClockTotalCosted -= ptIspRotParam_t->u64RetFrameClockAfterRot;
    else
        g_u64FrameClockTotalCosted = 0;
}

int HalIspMotionEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}


inline int HalIspMotionSetBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn)
{

    return 0;
}

int HalIspMotionWdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum)
{

    return 0;
}


int HalIspMotionWdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle)
{

    return 0;
}


int HalIspMotionRdmaMiuReqNum(HAL_ISP_HANDLE hnd, u8 u8ReqNum)
{

    return 0;
}


int HalIspMotionRdmaMiuReqCycle(HAL_ISP_HANDLE hnd, u8 u8ReqCycle)
{

    return 0;
}


u32 HalIspMotionCalRefBufSize(u32 nWidth, u32 nHeight)
{

    return 0;
}

int HalIspNeSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{

    return 0;
}

MS_BOOL HalIspNeIsSupported(void)
{
    return 1;
}

u32 HalIspNeCalRefBufSize(void)
{
    return 0x240;
}

int HalIspNeEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}


u32 HalIspWdrGetBigBufSize(void)
{
    return 0xa00;
}

u32 HalIspWdrGetSmallLv2BufSize(void)
{
    return 0x76a70;
}

u32 HalIspWdrGetSmallLv3BufSize(void)
{
    return 0x1e040;
}

u32 HalIspWdrGetSmallBufSize(void)
{
    u32 uVar1;
    u32 uVar2;

    uVar1 = HalIspWdrGetSmallLv2BufSize();
    uVar2 = HalIspWdrGetSmallLv3BufSize();
    return uVar2 + uVar1;
}

int HalIspWdrReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    IspHalHandle_t *handle = (void *)hnd;

    if ((int)(eResetFlag << 0x1f) < 0)
    {
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE0,1,handle->isp_wdr_dma_cfg.sgwgrp_cfg, handle->isp_wdr_dma_cfg.sgw_chn[0]);
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE1,1,handle->isp_wdr_dma_cfg.sgwgrp_cfg, handle->isp_wdr_dma_cfg.sgw_chn[1]);
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE2,1,handle->isp_wdr_dma_cfg.sgwgrp_cfg, handle->isp_wdr_dma_cfg.sgw_chn[2]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE0,1,handle->isp_wdr_dma_cfg.sgrgrp_cfg, handle->isp_wdr_dma_cfg.sgr_chn[0]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE1,1,handle->isp_wdr_dma_cfg.sgrgrp_cfg, handle->isp_wdr_dma_cfg.sgr_chn[1]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE2,1,handle->isp_wdr_dma_cfg.sgrgrp_cfg, handle->isp_wdr_dma_cfg.sgr_chn[2]);
    }
    if ((int)(eResetFlag << 0x1e) < 0)
    {
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE0,2,handle->isp_wdr_dma_cfg.sgwgrp_cfg, handle->isp_wdr_dma_cfg.sgw_chn[0]);
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE1,2,handle->isp_wdr_dma_cfg.sgwgrp_cfg, handle->isp_wdr_dma_cfg.sgw_chn[1]);
        HalIspGenericWdmaReset(handle,E_ISP_DMA_PIPE2,2,handle->isp_wdr_dma_cfg.sgwgrp_cfg, handle->isp_wdr_dma_cfg.sgw_chn[2]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE0,2,handle->isp_wdr_dma_cfg.sgrgrp_cfg, handle->isp_wdr_dma_cfg.sgr_chn[0]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE1,2,handle->isp_wdr_dma_cfg.sgrgrp_cfg, handle->isp_wdr_dma_cfg.sgr_chn[1]);
        HalIspGenericRdmaReset(handle,E_ISP_DMA_PIPE2,2,handle->isp_wdr_dma_cfg.sgrgrp_cfg, handle->isp_wdr_dma_cfg.sgr_chn[2]);
    }
    return 0;
}

void HalIspWdrSetBigBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    u8 uVar1;
    u32 uVar2;
    int iVar3;
    u16 nVal;
    MI_BOOL bVar4;
    IspHalHandle_t *handle = (void *)hnd;

    uVar1 = _IspHalLogFlagEnabled(4);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] Addr=0x%x\n","HalIspWdrSetBigBaseAddr",(u32)u32Buffer);
    nVal = (u16)(((u32)u32Buffer << 0xc) >> 0x10);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],0xc,nVal,0xffff);
    iVar3 = (int)((u32Buffer >> 0x14) >> 0x20);
    uVar2 = (u32)(u32Buffer >> 0x14);
    bVar4 = iVar3 == 0;
    if (iVar3 == 0)
        bVar4 = uVar2 < 0x10000;
    if (!bVar4)
        uVar2 = 0xffff;
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],0xe,(u16)uVar2,0xffff);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],0xc,nVal,0xffff);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],0xe,(u16)uVar2,0xffff);
}

void HalIspWdrSetSmallBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    u8 uVar1;
    u32 uVar2;
    u32 uVar3;
    u16 uVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    MI_BOOL bVar8;
    IspHalHandle_t *handle = (void *)hnd;

    uVar1 = _IspHalLogFlagEnabled(4);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] Addr=0x%x\n","HalIspWdrSetSmallBaseAddr",(u32)u32Buffer);
    uVar4 = (u16)(((u32)u32Buffer << 0xc) >> 0x10);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],0xc,uVar4,0xffff);
    iVar5 = (int)((u32Buffer >> 0x14) >> 0x20);
    uVar2 = (u32)(u32Buffer >> 0x14);
    bVar8 = iVar5 == 0;
    if (iVar5 == 0)
        bVar8 = uVar2 < 0x10000;
    if (!bVar8)
        uVar2 = 0xffff;
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],0xe,(u16)uVar2,0xffff);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],0xc,uVar4,0xffff);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],0xe,(u16)uVar2,0xffff);
    uVar3 = HalIspWdrGetSmallLv2BufSize();
    uVar2 = (u32)(u32Buffer + uVar3);
    uVar7 = (u32)((u32Buffer + uVar3) >> 0x20);
    uVar4 = (u16)((uVar2 << 0xc) >> 0x10);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],0xc,uVar4,0xffff);
    uVar6 = uVar7 >> 0x14;
    uVar2 = uVar2 >> 0x14 | uVar7 * 0x1000;
    bVar8 = uVar6 == 0;
    if (uVar6 == 0)
        bVar8 = uVar2 < 0x10000;
    if (!bVar8)
        uVar2 = 0xffff;
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],0xe,(u16)uVar2,0xffff);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],0xc,uVar4,0xffff);
    IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],0xe,(u16)uVar2,0xffff);
}

void HalIspWdrSetMloadBuffer(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
}

void HalIspWdrSetLocalSizeEX(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
}

int HalIspWdrMultipleFrameEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    return HalIspRdma0Y2BEnable(hnd, bEnable);
}


int HalIspWdrTrigger1stFrame(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_wdr0_cfg,0,1,0x40);
    return 0;
}

int HalIspWdrSetWdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable)
{
    u8 uVar1;
    u32 uVar2;
    u32 v2;
    volatile iford_reg_sgwdma *pVirtBase;
    u16 nVal;
    u16 uVar3;
    u32 v4;
    IspHalHandle_t *handle = (void *)hnd;

    v2 = (u32)u16WidthM1;
    v4 = (u32)bEnable;
    uVar1 = _IspHalLogFlagEnabled(4);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] Pipe=%d, Wm1=%d, Hm1=%d, En=%d---\n","HalIspWdrSetWdmaConfig",eWdrPipe,v2, (u32)u16HeightM1,v4);
    if (v2 == 0 && u16HeightM1 == 0)
        v4 = 0;
    nVal = (u16)v4;
    if (eWdrPipe == E_ISP_WDR_PIPE_LY3)
    {
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],2,2,0x700);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],2,2,0x3000);
        uVar3 = (u16)((v2 * 0x78 + 0xf7) * 0x200 >> 0x10);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],4,uVar3,0x1fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],10,uVar3,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],6,u16HeightM1 + 1,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],8,uVar3,0x7fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],0x28,0,0x30);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[1],0,nVal,0x10);
        pVirtBase = handle->isp_wdr_dma_cfg.sgw_chn[1];
    }
    else if (eWdrPipe == E_ISP_WDR_PIPE_BIG)
    {
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],2,2,0x700);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],2,3,0x3000);
        uVar3 = (u16)((v2 * 0x28 + 0xa7) * 0x200 >> 0x10);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],4,uVar3,0x1fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],10,uVar3,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],6,u16HeightM1 + 1,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],8,uVar3,0x7fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],0x28,0,0x30);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[2],0,nVal,0x10);
        pVirtBase = handle->isp_wdr_dma_cfg.sgw_chn[2];
    }
    else
    {
        if (eWdrPipe != E_ISP_WDR_PIPE_LY2)
            return 0;
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],2,3,0x700);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],2,0,0x3000);
        uVar3 = (u16)((v2 * 0x78 + 0xf7) * 0x200 >> 0x10);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],4,uVar3,0x1fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],10,uVar3,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],6,u16HeightM1 + 1,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],8,uVar3,0x7fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],0x28,0,0x30);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgw_chn[0],0,nVal,0x10);
        pVirtBase = handle->isp_wdr_dma_cfg.sgw_chn[0];
    }
    IspRegWM(handle,pVirtBase,0,nVal,1);
    return 0;
}

int HalIspWdrSetRdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable)
{
    u8 uVar1;
    u32 uVar2;
    u32 v2;
    volatile iford_reg_sgrdma *pVirtBase;
    u16 nVal;
    u16 uVar3;
    u32 v4;
    IspHalHandle_t *handle = (void *)hnd;

    v2 = (u32)u16WidthM1;
    v4 = (u32)bEnable;
    uVar1 = _IspHalLogFlagEnabled(4);
    if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
        CamOsPrintf("[%s] Pipe=%d, Wm1=%d, Hm1=%d, En=%d---\n","HalIspWdrSetRdmaConfig",eWdrPipe,v2, (u32)u16HeightM1,v4);
    if (v2 == 0 && u16HeightM1 == 0)
        v4 = 0;
    nVal = (u16)v4;
    if (eWdrPipe == E_ISP_WDR_PIPE_LY3)
    {
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],2,2,0x700);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],2,2,0x3000);
        uVar3 = (u16)((v2 * 0x78 + 0xf7) * 0x200 >> 0x10);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],4,uVar3,0x1fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],10,uVar3,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],6,u16HeightM1 + 1,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],8,uVar3,0x7fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[1],0,nVal,0x10);
        pVirtBase = handle->isp_wdr_dma_cfg.sgr_chn[1];
    }
    else if (eWdrPipe == E_ISP_WDR_PIPE_BIG)
    {
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],2,2,0x700);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],2,3,0x3000);
        uVar3 = (u16)((v2 * 0x28 + 0xa7) * 0x200 >> 0x10);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],4,uVar3,0x1fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],10,uVar3,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],6,u16HeightM1 + 1,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],8,uVar3,0x7fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[2],0,nVal,0x10);
        pVirtBase = handle->isp_wdr_dma_cfg.sgr_chn[2];
    }
    else
    {
        if (eWdrPipe != E_ISP_WDR_PIPE_LY2)
            return 0;
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],2,3,0x700);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],2,0,0x3000);
        uVar3 = (u16)((v2 * 0x78 + 0xf7) * 0x200 >> 0x10);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],4,uVar3,0x1fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],10,uVar3,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],6,u16HeightM1 + 1,0xffff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],8,uVar3,0x7fff);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],0x28,0,0x30);
        IspRegWM(handle,handle->isp_wdr_dma_cfg.sgr_chn[0],0,nVal,0x10);
        pVirtBase = handle->isp_wdr_dma_cfg.sgr_chn[0];
    }
    IspRegWM(handle,pVirtBase,0,nVal,1);
    return 0;
}

void HalIspSaveDebugValue(HAL_ISP_HANDLE hnd, u16 value)
{
}

int HalIspWriteRegWithBankAddr(ss_miu_addr_t u32BankAddr, u16 u16Value)
{
    long unsigned int ulCurAddr;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr) = u16Value;

    return 0;
}

u16 HalIspReadRegWithBankAddr(ss_miu_addr_t u32BankAddr)
{
    long unsigned int ulCurAddr;
    u16 u16Value;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    u16Value = *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr);

    return u16Value;
}

unsigned int HalIspVifGetHdrChOffset(void)
{
    return 1;
}

unsigned int HalIspVifGetSensorMask(HAL_ISP_HANDLE hnd)
{
    u16 uVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;
    u32 uVar6;
    IspHalHandle_t *handle = (void *)hnd;

    uVar3 = 0;
    if (handle != NULL)
    {
        iVar5 = 0;
        uVar6 = 1;
        uVar3 = 0;
        iVar4 = 0;
        if (handle->nDevId != 0)
            iVar4 = 0x40000;
        do
        {
            if (iVar5 == 0)
            {
                iVar2 = iVar4 + 0x130800;
            }
            else
            {
                iVar2 = iVar4 + 0x130a00;
                if (iVar5 == 1)
                    iVar2 = iVar4 + 0x130900;
            }
            iVar5 = iVar5 + 1;
            uVar1 = HalIspReadRegWithBankAddr((u64)(iVar2 + 0x10));
            if ((int)((u32)uVar1 << 0x10) < 0)
                uVar3 = uVar3 | uVar6;
            uVar1 = HalIspReadRegWithBankAddr((u64)(iVar2 + 0x12));
            if ((int)((u32)uVar1 << 0x10) < 0)
                uVar3 = uVar3 | uVar6 << 1;
            uVar1 = HalIspReadRegWithBankAddr((u64)(iVar2 + 0x14));
            if ((int)((u32)uVar1 << 0x10) < 0)
                uVar3 = uVar3 | uVar6 << 2;
            uVar1 = HalIspReadRegWithBankAddr((u64)(iVar2 + 0x16));
            if ((int)((u32)uVar1 << 0x1f) < 0)
                uVar3 = uVar3 | uVar6 << 3;
            uVar6 = uVar6 << 4;
        } while (iVar5 != 3);
    }
    return uVar3;
}

MS_BOOL HalIspVifSensorMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    u32 u32VifBank;
    u32 u32VCAddr;

    if (!hnd)
        return 0;

    switch (ch >> 2)
    {
    case 1:
        u32VifBank = ISP_HND(hnd)->nDevId ? 0x170900 : 0x130900;
        break;
    case 2:
        u32VifBank = ISP_HND(hnd)->nDevId ? 0x170A00 : 0x130A00;
        break;
    default:
        u32VifBank = ISP_HND(hnd)->nDevId ? 0x170800 : 0x130800;
        break;
    }
    switch (ch & 0x3)
    {
    case 1:
        u32VCAddr = u32VifBank + 0x12;
        break;
    case 2:
        u32VCAddr = u32VifBank + 0x14;
        break;
    case 3:
        u32VCAddr = u32VifBank + 0x16;
        break;
    default:
        u32VCAddr = u32VifBank + 0x10;
        break;
    }
    HalIspWriteRegWithBankAddr(u32VCAddr, OnOff);

    return 0;
}

MS_BOOL HalIspTnrIsEnablePingPong(u32 u32DnrLevel)
{
    return 0;
}

MS_BOOL HalIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection)
{

    return 0;
}

MS_BOOL _HalIspRotIsFlipType(IspRotationType_e eRotDirection)
{
    if (eRotDirection != eIspRotationType_180)
        return eRotDirection == eIspRotationType_Flip;
    return 1;
}

MS_BOOL HalIspGetRawIspIdle(HAL_ISP_HANDLE hnd)
{
    return (ISP_HND(hnd)->isp0_cfg->reg_irq_raw_status >> 10) & 0x1;
}

MS_BOOL HalIspGetInputMask(HAL_ISP_HANDLE hnd, u32 ch)
{
    u8 bVar1;
    IspHalHandle_t *handle = (void *)hnd;

    if (ch == 1)
    {
        bVar1 = *((volatile u8 *)handle->isp0_cfg + 0x3d);
    }
    else if (ch == 2)
    {
        bVar1 = *((volatile u8 *)handle->isp0_cfg + 0x55);
    }
    else
    {
        if (ch != 0)
            return 0;
        bVar1 = *((volatile u8 *)handle->isp0_cfg + 0x39);
    }
    return bVar1 & 1;
}

MS_BOOL HalIspInputMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    volatile iford_reg_isp0 *pVirtBase;
    u16 nVal;
    u16 nMask;
    u8 bVar1;
    IspHalHandle_t *handle = (void *)hnd;

    nVal = (u16)OnOff;
    if (ch == 1)
    {
        if (OnOff != 0)
            nVal = 1;
        IspRegWM(handle,handle->isp0_cfg,0x1e,nVal,1);
        pVirtBase = handle->isp0_cfg;
        nMask = 0x4000;
        bVar1 = pVirtBase->reg_isp_p1_mask_status;
    }
    else if (ch == 2)
    {
        if (OnOff != 0)
            nVal = 1;
        IspRegWM(handle,handle->isp0_cfg,0x2a,nVal,1);
        pVirtBase = handle->isp0_cfg;
        nMask = 0x800;
        bVar1 = pVirtBase->reg_isp_p2_mask_status;
    }
    else
    {
        if (ch != 0)
            return 0;
        if (OnOff != 0)
            nVal = 1;
        IspRegWM(handle,handle->isp0_cfg,0x1c,nVal,1);
        pVirtBase = handle->isp0_cfg;
        nMask = 0x2000;
        bVar1 = pVirtBase->reg_isp_p0_mask_status;
    }
    IspRegWM(handle,pVirtBase,0x18,0,nMask);
    return bVar1;
}

int HalIspInitReg(HAL_ISP_HANDLE hnd)
{
    u8 uVar1;
    u32 uVar2;
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(handle,handle->isp0_cfg,0x2c,1,1);
    IspRegWM(handle,handle->isp0_cfg,0x2c,1,0x10);
    IspRegWM(handle,handle->isp0_cfg,0x2c,1,0x100);
    IspRegWM(handle,handle->isp_sta_cfg,6,2,0xf);
    IspRegWM(handle,handle->isp_sta_cfg,8,2,0xf);
    IspRegWM(handle,handle->isp_sta_cfg,0,1,1);
    IspRegWM(handle,handle->isp_sta_cfg,0,1,0x10);
    IspRegWM(handle,handle->isp_sta_cfg,0,1,0x100);
    IspRegWM(handle,handle->isp_sta_cfg,0,1,0x200);
    IspRegWM(handle,handle->isp_sta_cfg,0,1,0x1000);
    HalIspInputMask(handle,0,1);
    HalIspInputMask(handle,1,1);
    HalIspInputMask(handle,2,1);
    HalIspSetIspOutputLineCountInt(handle,E_ISP_PIPE_0,10);
    IspRegWM(handle,handle->isp0_cfg,8,1,1);
    IspRegWM(handle,handle->isp0_cfg,8,1,2);
    IspRegWM(handle,handle->isp0_cfg,8,1,4);
    IspRegWM(handle,handle->isp0_cfg,8,1,8);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x10);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x20);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x40);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x80);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x100);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x200);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x400);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x800);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x1000);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x2000);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x4000);
    IspRegWM(handle,handle->isp0_cfg,8,1,0x8000);
    uVar1 = _IspHalLogFlagEnabled(0x1000000);
    if (uVar1 != 0)
    {
        IspRegWM(handle,handle->isp0_cfg,0xd8,0,0xffff);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x1000);
        IspRegWM(handle,handle->isp_xvr_cfg,0x88,0xffff,0xffff);
        IspRegWM(handle,handle->isp_xvr_cfg,0x90,0xffff,0xffff);
        IspRegWM(handle,handle->isp_xvr_cfg,0x92,0,0xffff);
        IspRegWM(handle,handle->isp_xvr_cfg,0x98,3,0xffff);
        IspRegWM(handle,handle->isp_xvr_cfg,0x9a,0,0xffff);
        IspRegWM(handle,handle->isp_xvr_cfg,0x98,1,1);
        IspRegWM(handle,handle->isp_xvr_cfg,0x98,1,2);
        IspRegWM(handle,handle->isp_xvr_cfg,0x9a,0,1);
        IspRegWM(handle,handle->isp_xvr_cfg,0x9a,0,2);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,1);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,2);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,4);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,8);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x10);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x20);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x40);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x80);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x100);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x200);
        IspRegWM(handle,handle->isp2_cfg,0x58,0,0x400);
        IspRegWM(handle,handle->isp_3dnr0_cfg,0xc,0xffff,0xffff);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,1);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,2);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,4);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,8);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x10);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x20);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x40);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x80);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x100);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x200);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x400);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x800);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x1000);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x2000);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x4000);
        IspRegWM(handle,handle->isp0_cfg,0xc,0,0x8000);
    }
    IspRegWM(handle,handle->isp2_cfg,0x58,0,0x20);
    IspRegWM(handle,handle->isp2_cfg,0x58,0,0x400);
    IspRegWM(handle,handle->isp_shp0_cfg,0xf4,4,0x1ff);
    IspRegWM(handle,handle->isp_3dnr0_cfg,0xc,1,2);
    IspRegWM(handle,handle->isp2_cfg,0x58,0,1);
    uVar1 = _IspHalLogFlagEnabled(0x100000);
    if (uVar1 != 0)
        IspRegWM(handle,handle->isp0_cfg,0xc,1,0x1000);
    if (g_u8WdrEnable == 0)
    {
        IspRegWM(handle,handle->isp_wdr0_cfg,0,0,1);
        IspRegWM(handle,handle->isp_wdr0_cfg,0,1,0x800);
        IspRegWM(handle,handle->isp0_cfg,8,0,0x40);
    }
    HalIspDmaFbdEnable(handle,E_ISP_DMA_PIPE0,0);
    HalIspDmaFbdEnable(handle,E_ISP_DMA_PIPE1,0);
    HalIspDmaFbdEnable(handle,E_ISP_DMA_PIPE2,0);
    HalIspDmaFbdEnable(handle,E_ISP_DMA_PIPE3,0);
    HalIspDmaFbcVsyncSelection(handle,E_ISP_FBC_VSYNC_RIU_CTRL);
    IspRegWM(handle,handle->isp_rdma_cfg[0].dmar_top_cfg,0,1,1);
    HalIspIqInitCfg(handle);
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1f) < 0)
        CamOsPrintf("[%s] Notice! Init IQ here......\n","HalIspInitReg");
    HalIspWriteRegWithBankAddr(0x132500,1);
    HalIspWriteRegWithBankAddr(0x133920,1);
    HalIspWriteRegWithBankAddr(0x133924,1);
    HalIspWriteRegWithBankAddr(0x133926,0x11);
    HalIspWriteRegWithBankAddr(0x13392a,0x1c2);
    HalIspWriteRegWithBankAddr(0x13392c,0x1e87);
    HalIspWriteRegWithBankAddr(0x13392e,0x1fb7);
    HalIspWriteRegWithBankAddr(0x133930,0x107);
    HalIspWriteRegWithBankAddr(0x133932,0x204);
    HalIspWriteRegWithBankAddr(0x133934,100);
    HalIspWriteRegWithBankAddr(0x133936,0x1f68);
    HalIspWriteRegWithBankAddr(0x133938,0x1ed6);
    HalIspWriteRegWithBankAddr(0x13393a,0x1c2);
    HalIspWriteRegWithBankAddr(0x133ed0,6);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xa2,0x80,0xff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xa2,0x10,0xff00);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xa4,0x80,0xff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xa4,0x80,0xff00);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xa6,0xcc4,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xa8,0x950,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xaa,0x3ffc,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xac,0x397e,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xae,0x950,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xb0,0x3cde,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xb2,0x3ffe,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xb4,0x950,0x3fff);
    IspRegWM(handle,handle->isp_imgdma_cfg.dma420_cfg,0xb6,0x1024,0x3fff);
    if (handle->isp_wdma_cfg[0].sgw_chn[0] != NULL)
    {
        IspRegWM(handle,handle->isp_rdma_cfg[0].sgr_chn[0],0x28,2,3);
        IspRegWM(handle,handle->isp_rdma_cfg[0].sgr_chn[0],0x22,0xbf,0xff);
    }
    if (handle->isp_wdma_cfg[0].sgw_chn[1] != NULL)
    {
        IspRegWM(handle,handle->isp_rdma_cfg[0].sgr_chn[1],0x28,2,3);
        IspRegWM(handle,handle->isp_rdma_cfg[0].sgr_chn[1],0x22,0xbf,0xff);
    }
    if (handle->isp_wdma_cfg[0].sgw_chn[2] != NULL)
    {
        IspRegWM(handle,handle->isp_rdma_cfg[0].sgr_chn[2],0x28,2,3);
        IspRegWM(handle,handle->isp_rdma_cfg[0].sgr_chn[2],0x22,0xbf,0xff);
    }
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x22,0xbf,0xff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x28,2,3);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x22,0xff,0xff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x28,2,3);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x2c,0x1ff,0x1ff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x14,0x37,0x1ff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x14,2,0x7000);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x2c,0x1ff,0x1ff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x14,0x37,0x1ff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x14,2,0x7000);
    IspRegWM(handle,handle->isp0_cfg,0x16,1,1);
    IspRegWM(handle,handle->isp2_cfg,0x7e,1,1);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],0x14,0x37,0x1ff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[0],0x14,2,0x7000);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],0x14,0x37,0x1ff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgw_chn[1],0x14,2,0x7000);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],0x14,0x37,0x1ff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[0],0x14,2,0x7000);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],0x14,0x37,0x1ff);
    IspRegWM(handle,handle->isp_3dnr_dma_cfg.sgr_chn[1],0x14,2,0x7000);
    IspRegWM(handle,handle->isp_dsc_cfg[1].enc1_cfg,0xe6,0,0xffff);
    return 0;
}

int HalIspInitSwIfWdma(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;
    ISP_PIPE_e isp_pipe;
    ISP_PIPE_e IVar1;

    if (hnd != (HAL_ISP_HANDLE)0x0)
    {
        HalIspInputMask(hnd,0,1);
        HalIspInputMask(hnd,1,1);
        HalIspInputMask(hnd,2,1);
        IspRegWM(hnd,handle->isp0_cfg,0x20,1,2);
        IspRegWM(hnd,handle->isp0_cfg,0x20,1,0x20);
        HalIspInterfaceClkEnable(hnd,E_ISP_PIPE_0,1);
        HalIspInterfaceClkEnable(hnd,E_ISP_PIPE_1,1);
        HalIspInterfaceClkEnable(hnd,E_ISP_PIPE_2,1);
        isp_pipe = E_ISP_PIPE_0;
        do
        {
            HalIspIrqResetSwIf(hnd,isp_pipe,1);
            IVar1 = isp_pipe + E_ISP_PIPE_1;
            HalIspIrqResetSwIf(hnd,isp_pipe,0);
            isp_pipe = IVar1;
        } while (IVar1 != E_ISP_PIPE_MAX);
    }
    return 0;
}

void HalIspInputMaskRegShadow(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nMask;

    if (ch == 1)
    {
        nMask = 0x4000;
    }
    else if (ch == 2)
    {
        nMask = 0x800;
    }
    else
    {
        if (ch != 0)
            return;
        nMask = 0x2000;
    }
    IspRegWM(hnd,handle->isp0_cfg,0x18,(u16)(OnOff == 0),nMask);
}

IspCmdqIf_t *HalIspChangeRegCmdqIf(HAL_ISP_HANDLE *hnd, IspCmdqIf_t *pNew)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspCmdqIf_t *pOld = handle->pIspHalRegCmdQ;

    handle->pIspHalRegCmdQ = pNew;

    return pOld;
}

void HalIspClrCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event)
{
    u32 uVar1;
    u32 uVar2;
    int iVar3;
    u16 nVal;
    IspHalHandle_t *handle = (void *)hnd;

    uVar2 = 0;
    if ((u32Event & 1) != 0)
        uVar2 = 2;
    if ((int)(u32Event << 0xb) < 0)
        uVar2 = uVar2 | 1;
    if ((int)(u32Event << 0x1e) < 0)
        uVar2 = uVar2 | 0x80;
    iVar3 = 0;
    if ((u32Event & 4) != 0)
        iVar3 = 0x8000;
    if (((int)(u32Event << 0x1c) < 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        CamOsPrintf("[%s][%d] error, missing CMDQ event!!!\n","HalIspClrCmdqIrq",0x2f88);
    if ((int)(u32Event << 0x19) < 0)
        uVar2 = uVar2 | 0x8000;
    uVar1 = 0;
    if ((u32Event & 0x80) != 0)
        uVar1 = 8;
    if ((int)(u32Event << 0x17) < 0)
        uVar1 = uVar1 | 0x2000;
    if ((int)(u32Event << 0x16) < 0)
        uVar1 = uVar1 | 0x8000;
    if ((int)(u32Event << 0x15) < 0)
        uVar1 = uVar1 | 0x4000;
    nVal = 0;
    if ((u32Event & 0x800) != 0)
        nVal = 0x40;
    if ((int)(u32Event << 0xc) < 0)
    {
        uVar1 = uVar1 | 0x800;
    }
    else if (uVar1 == 0)
        goto LAB_60022898;
    IspRegWM(handle,handle->isp0_cfg,0xa4,(u16)uVar1,0xff);
    IspRegWM(handle,handle->isp0_cfg,0xa4,(u16)(uVar1 >> 8),0xff00);
LAB_60022898:
    if (iVar3 != 0)
    {
        IspRegWM(handle,handle->isp0_cfg,0xac,(u16)iVar3,0xff);
        IspRegWM(handle,handle->isp0_cfg,0xac,(u16)((u32)iVar3 >> 8),0xff00);
    }
    if (uVar2 != 0)
    {
        IspRegWM(handle,handle->isp1_cfg,0xa4,(u16)uVar2,0xff);
        IspRegWM(handle,handle->isp1_cfg,0xa4,(u16)(uVar2 >> 8),0xff00);
    }
    if (nVal != 0)
    {
        IspRegWM(handle,handle->isp2_cfg,0xc4,nVal,0xff);
        IspRegWM(handle,handle->isp2_cfg,0xc4,0,0xff00);
    }
}

void HalIspMaskCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    u32 uVar1;
    volatile iford_reg_isp0 *pVirtBase;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 nVal;
    MI_BOOL bVar5;
    IspHalHandle_t *handle = (void *)hnd;

    if (u32Event != 0x400)
    {
        if (0x400 < u32Event)
        {
            if (u32Event != 0x8000)
            {
                if (0x8000 < u32Event)
                {
                    if (u32Event == 0x80000)
                        goto LAB_60022946;
                    bVar5 = u32Event == 0x100000;
                LAB_600229c2:
                    if (!bVar5)
                        return;
                    goto LAB_600229c4;
                }
                if (u32Event != 0x800)
                    return;
            }
            uVar3 = (u16)(u32Event & 0x800);
            if ((u32Event & 0x800) != 0)
                uVar3 = 0x40;
            if ((int)(u32Event << 0x10) < 0)
                uVar3 = uVar3 | 0x800;
            nVal = 0xffff;
            if (bEn == 0)
                nVal = ~uVar3;
            pVirtBase = (iford_reg_isp0 *)handle->isp2_cfg;
            uVar4 = 0xc0;
            goto LAB_600229b2;
        }
        if (u32Event == 0x10)
        {
        LAB_600229c4:
            uVar3 = (u16)(u32Event & 1);
            if ((u32Event & 1) != 0)
                uVar3 = 2;
            if ((int)(u32Event << 0xb) < 0)
                uVar3 = uVar3 | 1;
            uVar4 = 0xffff;
            if ((int)(u32Event << 0x1e) < 0)
                uVar3 = uVar3 | 0x80;
            uVar2 = (u16)(u32Event & 0x10);
            if ((u32Event & 0x10) != 0)
                uVar2 = 0x800;
            if ((int)(u32Event << 0x19) < 0)
                uVar3 = uVar3 | 0x8000;
            nVal = uVar4;
            if (bEn == 0)
            {
                uVar4 = ~uVar3;
                nVal = ~uVar2;
            }
            IspRegWM(handle,handle->isp1_cfg,0xa0,uVar4,0xffff);
            pVirtBase = (iford_reg_isp0 *)handle->isp1_cfg;
            uVar4 = 0xa8;
            goto LAB_600229b2;
        }
        if (u32Event < 0x11)
        {
            if (u32Event != 4)
            {
                if (u32Event < 5)
                {
                    if (1 < u32Event - 1U)
                        return;
                    goto LAB_600229c4;
                }
                bVar5 = u32Event == 8;
            LAB_60022944:
                if (!bVar5)
                    return;
            }
        }
        else if (u32Event != 0x80)
        {
            if (u32Event < 0x81)
            {
                bVar5 = u32Event == 0x40;
                goto LAB_600229c2;
            }
            if (u32Event != 0x100)
            {
                bVar5 = u32Event == 0x200;
                goto LAB_60022944;
            }
        }
    }
LAB_60022946:
    uVar3 = (u16)(u32Event & 4);
    if ((u32Event & 4) != 0)
        uVar3 = 0x8000;
    if (((int)(u32Event << 0x1c) < 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        CamOsPrintf("[%s][%d] error, missing CMDQ event!!!\n","HalIspMaskCmdqIrq",0x300d);
    uVar2 = (u16)(u32Event & 0x80);
    if ((u32Event & 0x80) != 0)
        uVar2 = 8;
    if ((int)(u32Event << 0x17) < 0)
        uVar2 = uVar2 | 0x2000;
    if ((int)(u32Event << 0x16) < 0)
        uVar2 = uVar2 | 0x8000;
    if ((int)(u32Event << 0x15) < 0)
        uVar2 = uVar2 | 0x4000;
    if ((int)(u32Event << 0xc) < 0)
        uVar2 = uVar2 | 0x800;
    uVar4 = 0xffff;
    nVal = uVar4;
    if (bEn == 0)
    {
        uVar4 = ~uVar2;
        nVal = ~uVar3;
    }
    IspRegWM(handle,handle->isp0_cfg,0xa0,uVar4,0xffff);
    pVirtBase = handle->isp0_cfg;
    uVar4 = 0xa8;
LAB_600229b2:
    IspRegWM(handle,pVirtBase,uVar4,nVal,0xffff);
}

void HalIspForceCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    u32 uVar1;
    u16 nVal;
    u16 nVal_00;
    u16 nVal_01;
    u16 nVal_02;
    u16 nVal_03;
    IspHalHandle_t *handle = (void *)hnd;

    nVal_00 = (u16)(u32Event & 1);
    if ((u32Event & 1) != 0)
    {
        if (bEn == 0)
        {
            nVal_00 = 0;
        }
        else
            nVal_00 = 2;
    }
    if (((int)(u32Event << 0xb) < 0) && (bEn != 0))
        nVal_00 = nVal_00 | 1;
    if (((int)(u32Event << 0x1e) < 0) && (bEn != 0))
        nVal_00 = nVal_00 | 0x80;
    nVal_02 = (u16)(u32Event & 4);
    if ((u32Event & 4) != 0)
    {
        if (bEn == 0)
        {
            nVal_02 = 0;
        }
        else
            nVal_02 = 0x8000;
    }
    if ((((int)(u32Event << 0x1c) < 0) && (bEn != 0)) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        CamOsPrintf("[%s][%d] error, missing CMDQ event!!!\n","HalIspForceCmdqIrq",0x30c4);
    if ((u32Event & 0x10) == 0)
    {
        nVal_03 = 0;
    }
    else if (bEn == 0)
    {
        nVal_03 = 0;
    }
    else
        nVal_03 = 0x800;
    if (((int)(u32Event << 0x19) < 0) && (bEn != 0))
        nVal_00 = nVal_00 | 0x8000;
    nVal = (u16)(u32Event & 0x80);
    if ((u32Event & 0x80) != 0)
    {
        if (bEn == 0)
        {
            nVal = 0;
        }
        else
            nVal = 8;
    }
    if (((int)(u32Event << 0x16) < 0) && (bEn != 0))
        nVal = nVal | 0x8000;
    if (((int)(u32Event << 0x17) < 0) && (bEn != 0))
        nVal = nVal | 0x2000;
    if (((int)(u32Event << 0x15) < 0) && (bEn != 0))
        nVal = nVal | 0x4000;
    nVal_01 = (u16)(u32Event & 0x800);
    if ((u32Event & 0x800) != 0)
    {
        if (bEn == 0)
        {
            nVal_01 = 0;
        }
        else
            nVal_01 = 0x40;
    }
    if (((int)(u32Event << 0x10) < 0) && (bEn != 0))
        nVal_01 = nVal_01 | 0x800;
    if (((int)(u32Event << 0xc) < 0) && (bEn != 0))
        nVal_02 = nVal_02 | 0x800;
    if ((u32Event & 0x680) != 0)
        IspRegWM(handle,handle->isp0_cfg,0xa2,nVal,0xffff);
    if ((u32Event & 0x8000c) != 0)
        IspRegWM(handle,handle->isp0_cfg,0xaa,nVal_02,0xffff);
    if ((u32Event & 0x100043) != 0)
        IspRegWM(handle,handle->isp1_cfg,0xa2,nVal_00,0xffff);
    if ((u32Event & 0x10) != 0)
        IspRegWM(handle,handle->isp1_cfg,0xaa,nVal_03,0xffff);
    if ((u32Event & 0x8800) != 0)
        IspRegWM(handle,handle->isp2_cfg,0xc2,nVal_01,0xffff);
}

void HalIspPollCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, u32 u32PollTime)
{
    u32 uVar1;
    volatile iford_reg_isp0 *piVar2;
    int v1;
    u16 uVar3;
    u16 uVar4;
    int iVar5;
    IspHalHandle_t *handle = (void *)hnd;
    int (*p_Var6)(unsigned int,  struct IspCmdqIf_t *, unsigned int,  short unsigned int,  short unsigned int,  unsigned int);
    u32 uVar7;
    IspCmdqIf_t *pIVar8;

    if ((u32Event & 1) == 0)
    {
        iVar5 = 0;
        uVar4 = 0;
    }
    else
    {
        iVar5 = 0xa6;
        uVar4 = 2;
    }
    if ((int)(u32Event << 0xb) < 0)
    {
        uVar4 = uVar4 | 1;
    }
    else
    {
        if (-1 < (int)(u32Event << 0x1e))
        {
            if ((int)(u32Event << 0x1d) < 0)
            {
                uVar4 = uVar4 | 0x8000;
            }
            else
            {
                if ((int)(u32Event << 0x1c) < 0)
                {
                    uVar7 = IspLogGetEn();
                    if (-1 < (int)(uVar7 << 0x1e))
                        goto LAB_60022bf0;
                    v1 = 0x314a;
                LAB_60022c4c:
                    CamOsPrintf("[%s][%d] error, missing CMDQ event!!!\n","HalIspPollCmdqIrq",v1);
                    goto LAB_60022bf0;
                }
                if (-1 < (int)(u32Event << 0x1b))
                {
                    if ((int)(u32Event << 0x1a) < 0)
                    {
                        iVar5 = 0x14;
                        uVar4 = 2;
                        goto LAB_60022bf0;
                    }
                    if ((int)(u32Event << 0x18) < 0)
                    {
                        uVar4 = uVar4 | 8;
                    }
                    else
                    {
                        if ((int)(u32Event << 0x16) < 0)
                        {
                            uVar7 = IspLogGetEn();
                            if (-1 < (int)(uVar7 << 0x1e))
                                goto LAB_60022bf0;
                            v1 = 0x3164;
                            goto LAB_60022c4c;
                        }
                        if (-1 < (int)(u32Event << 0x15))
                        {
                            if ((int)(u32Event << 0x14) < 0)
                            {
                                uVar4 = uVar4 | 0x40;
                            }
                            else
                            {
                                if (-1 < (int)(u32Event << 0x10))
                                {
                                    if (-1 < (int)(u32Event << 0xc))
                                        goto LAB_60022bf0;
                                    goto LAB_60022c5a;
                                }
                                uVar4 = uVar4 | 0x800;
                            }
                            iVar5 = 0xc6;
                            goto LAB_60022bf0;
                        }
                        uVar4 = uVar4 | 0x4000;
                    }
                    goto LAB_60022bee;
                }
            LAB_60022c5a:
                uVar4 = uVar4 | 0x800;
            }
            iVar5 = 0xae;
            goto LAB_60022bf0;
        }
        uVar4 = uVar4 | 0x80;
    }
LAB_60022bee:
    iVar5 = 0xa6;
LAB_60022bf0:
    pIVar8 = handle->pIspHalRegCmdQ;
    if ((pIVar8 != NULL) && (uVar4 != 0))
    {
        p_Var6 = pIVar8->RegPollWait;
        uVar7 = handle->nDevId;
        if ((int)(u32Event << 0x1a) < 0)
        {
            uVar1 = IspSysRegV2R((void *)handle->mload_cfg);
            uVar3 = 0;
        }
        else
        {
            if ((u32Event & 0x100013) == 0)
            {
                if ((u32Event & 0x78000) == 0)
                {
                    piVar2 = handle->isp0_cfg;
                }
                else
                    piVar2 = (iford_reg_isp0 *)handle->isp2_cfg;
            }
            else
                piVar2 = (iford_reg_isp0 *)handle->isp1_cfg;
            uVar1 = IspSysRegV2R((void *)piVar2);
            uVar3 = uVar4;
        }
        (*p_Var6)(uVar7,pIVar8,iVar5 + (uVar1 >> 1),uVar3,uVar4,u32PollTime);
    }
}

void HalIspGetMaskCmdqIrq(HAL_ISP_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1)
{
    *pu16Mask0 = 0;
    *pu16Mask1 = 0;
}

u32 HalIspGetCmdqBuffSizePerFrame(void)
{
    return 0x9600;
}

int HalIspGetIspCmdqTrigBusId(u32 nDevId, HAL_ISP_HANDLE hnd, u32 u32Event)
{
    int Ids;

    switch (u32Event)
    {
    case E_ISP_CMDQ_IRQ_DMA420_DONE:
    case E_ISP_CMDQ_IRQ_DMA420_LINE_HIT:
    case E_ISP_CMDQ_IRQ_WDMA1_DONE:
    case E_ISP_CMDQ_IRQ_RDMA2_DONE:
    case E_ISP_CMDQ_IRQ_RDMA1_DONE:
    case E_ISP_CMDQ_IRQ_RDMA0_DONE:
    case E_ISP_CMDQ_IRQ_IR_WDMA_DONE:
        Ids = (nDevId == 1) ? 0x38 : 0x33;
        break;
    case E_ISP_CMDQ_IRQ_IDLE0:
    case E_ISP_CMDQ_IRQ_IDLE0_RAW:
        Ids = (nDevId == 1) ? 0x3A : 0x35;
        break;
    default:
        Ids = (nDevId == 1) ? 0x39 : 0x34;
        break;
    }

    return Ids;
}

u16 HalIspGetRdmaFenceID(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    u16 u16FenceId = 0;

    if (ISP_SGR(hnd, id))
        u16FenceId = *(volatile u16 *)&ISP_REG_BYTE(ISP_SGR(hnd, id), 0x34);

    return u16FenceId;
}

u16 HalIspGetDebugFenceID(HAL_ISP_HANDLE hnd, u16 id)
{
    switch (id)
    {
    case 0:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used0;

    case 1:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used1;

    case 2:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used2;

    case 3:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used3;

    case 4:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used4;

    case 5:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used5;

    case 6:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used6;

    case 7:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used7;

    case 8:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used8;

    case 9:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used9;

    default:
        return 0;

    case 0xB:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used11;

    case 0xC:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used12;

    case 0xD:
        return ISP_HND(hnd)->isp0_cfg->reg_isp_sw_used13;
    }
}

int HalIspSetDebugFenceID(HAL_ISP_HANDLE hnd, u16 id, u16 nFenceID)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u16 nPreFenceID = HalIspGetDebugFenceID(hnd, id);

    switch (id)
    {
    case 0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED0, nFenceID);
        break;
    case 1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED1, nFenceID);
        break;
    case 2:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED2, nFenceID);
        break;
    case 3:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED3, nFenceID);
        break;
    case 4:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED4, nFenceID);
        break;
    case 5:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED5, nFenceID);
        break;
    case 6:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED6, nFenceID);
        break;
    case 7:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED7, nFenceID);
        break;
    case 8:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED8, nFenceID);
        break;
    case 9:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED9, nFenceID);
        break;
    case 11:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED11, nFenceID);
        break;
    case 12:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED12, nFenceID);
        break;
    case 13:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_USED13, nFenceID);
        break;
    default:
        break;
    }

    return nPreFenceID;
}

void HalIspPollCmdqRegValue(HAL_ISP_HANDLE hnd, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32PollRegOffset;

    switch (u32Event)
    {
    case 0:
        u32PollRegOffset = 0xF8;
        break;
    case 1:
        u32PollRegOffset = 0xFA;
        break;
    default:
        return;
    }

    if (handle->pIspHalRegCmdQ)
        handle->pIspHalRegCmdQ->RegPollWait(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)handle->isp0_cfg) >> 1) + u32PollRegOffset, nValue, nMask, u32PollTime);
}

MS_BOOL HalIspIsPreRotMode(IspRotationType_e eRotType)
{
    return (eRotType & (~eIspRotationType_Mirror)) != eIspRotationType_0;
}

MS_BOOL HalIspIsHwPreRotSupported(void)
{
    return 1;
}

int HalIspIsHwPost3DNR(void)
{
    return 1;
}

int HalIspIsExtWdma420(void)
{
    return 1;
}

int HalIspIsSegExtDma(void)
{
    return 1;
}

int HalIspHwStatisticsMemSize(void)
{
    return sizeof(HalIspStaticMem_t) + 64;
}

void HalIspHwStatisticsBuffAddrAssign(HAL_ISP_HANDLE hnd, void *pVirtAddr, ss_miu_addr_t u32PhysAddr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (pVirtAddr == NULL || u32PhysAddr == 0)
        return;

    handle->ptHwStatisticsIpMemLayout = pVirtAddr;
    HalIspAeSetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, ae0));
    HalIspAwbSetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, awb));
    HalIspHistoSetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, histo0));
    HalIspAfSetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, af));
    HalIspRgbirSetStatsBuf(hnd, u32PhysAddr + offsetof(HalIspStaticMem_t, rgbir));
}

unsigned int HalIspHwStatisticsGetSizeAE(void)
{
    return 0x1000;
}

unsigned int HalIspHwStatisticsGetSizeAWB(void)
{
    return 0x8700;
}

unsigned int HalIspHwStatisticsGetSizeHisto(void)
{
    return 0x200;
}

unsigned int HalIspHwStatisticsGetSizeAF(void)
{
    return 0x1C00;
}

unsigned int HalIspHwStatisticsGetSizeRgbir(void)
{
    return 0x200;
}

unsigned int HalIspHwStatisticsGetSizeNE(void)
{

    return 0;
}

int HalIspWmuxSrc(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX_e src)
{
    u32 uVar1;

    HalIspIrWdmaPathEnable(hnd,0,0);
    HalIspRgbirStatsEnable(hnd,0);
    if (src == E_ISP_WMUX_RGBIR_IN)
    {
        uVar1 = HalIspRgbIrDmaGetId();
        IspRegWM(hnd,*(void **)((int)hnd + ((uVar1 >> 2) * 10 + (uVar1 & 3) + 0x58) * 4),2,1,0x30);
        HalIspIrWdmaPathEnable(hnd,1,0);
        HalIspRgbirStatsEnable(hnd,1);
    }
    return 0;
}

int HalIspInitHw(HAL_ISP_HANDLE hnd)
{
    ISP_PIPE_e isp_pipe;
    ISP_PIPE_e IVar1;

    HalIspLatchMode(hnd,0);
    isp_pipe = E_ISP_PIPE_0;
    do
    {
        HalIspSwReset(hnd,isp_pipe,1);
        HalIspSwReset(hnd,isp_pipe,0);
        IVar1 = isp_pipe + E_ISP_PIPE_1;
        HalIspEnableIsp(hnd,isp_pipe,0);
        isp_pipe = IVar1;
    } while (IVar1 != E_ISP_PIPE_MAX);
    HalIspRotationSwReset(hnd,1);
    HalIspRotationSwReset(hnd,0);
    HalIspEnableDblBuf(hnd,E_ISP_PIPE_0,0);
    HalIspEnableDblBuf(hnd,E_ISP_PIPE_1,0);
    HalIspSenFmtConv(hnd,E_SEN_10TO12_11200);
    HalIspRdmaEnable(hnd,E_ISP_DMA_PIPE0,0);
    HalIspRdmaEnable(hnd,E_ISP_DMA_PIPE1,0);
    HalIspWmuxSrc(hnd,E_ISP_PIPE_0,E_ISP_WMUX_ISP);
    HalIspWmuxSrc(hnd,E_ISP_PIPE_1,E_ISP_WMUX_ISP);
    HalIspInitReg(hnd);
    return 0;
}

unsigned int HalIspRgbIrDmaGetId(void)
{
    return 0x4;
}

unsigned int HalIspExtWdmaGetId(void)
{
    return 0;
}

void *HalIspHwStatisticsGetBuffInfoAE(HAL_ISP_HANDLE hnd, unsigned int nAeIndex)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    switch (nAeIndex)
    {
    case 1:
        return NULL;
    default:
        break;
    }

    return handle->ptHwStatisticsIpMemLayout->ae0;
}

void *HalIspHwStatisticsGetBuffInfoAWB(HAL_ISP_HANDLE hnd, unsigned int nAwbIndex)
{
    IspHalHandle_t *handle = (void *)hnd;
    void *pvVar1;

    pvVar1 = NULL;
    if ((hnd != (HAL_ISP_HANDLE)0x0) && (pvVar1 = handle->ptHwStatisticsIpMemLayout, pvVar1 != NULL) )
    {
        if (nAwbIndex != 1)
            return (void *)((int)pvVar1 + 0x1000);
        pvVar1 = (void *)((int)pvVar1 + 0xb700);
    }
    return pvVar1;
}

void *HalIspHwStatisticsGetBuffInfoHisto(HAL_ISP_HANDLE hnd, unsigned int nHistoIndex)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    switch (nHistoIndex)
    {
    case 1:
        return handle->ptHwStatisticsIpMemLayout->histo1;
    case 2:
        return handle->ptHwStatisticsIpMemLayout->histo0_short_frame;
    default:
        break;
    }

    return handle->ptHwStatisticsIpMemLayout->histo0;
}

void *HalIspHwStatisticsGetBuffInfoAF(HAL_ISP_HANDLE hnd, unsigned int nAfIndex)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    return handle->ptHwStatisticsIpMemLayout->af;
}

void *HalIspHwStatisticsGetBuffInfoRgbir(HAL_ISP_HANDLE hnd, unsigned int nRgbirIndex)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    return handle->ptHwStatisticsIpMemLayout->rgbir;
}

void *HalIspHwStatisticsGetBuffInfoNE(HAL_ISP_HANDLE hnd, unsigned int nNeIndex)
{
    return NULL;
}

unsigned int HalIspHwStatisticsGetOffsetAE(unsigned int nAeIndex)
{

    return 0;
}

unsigned int HalIspHwStatisticsGetOffsetAWB(unsigned int nAwbIndex)
{
    if (nAwbIndex == 1)
        return offsetof(HalIspStaticMem_t, awb_short_frame);

    return offsetof(HalIspStaticMem_t, awb);
}

unsigned int HalIspHwStatisticsGetOffsetHisto(unsigned int nHistoIndex)
{
    switch (nHistoIndex)
    {
    case 1:
        return offsetof(HalIspStaticMem_t, histo1);
    case 2:
        return offsetof(HalIspStaticMem_t, histo0_short_frame);
    default:
        break;
    }

    return offsetof(HalIspStaticMem_t, histo0);
}

unsigned int HalIspHwStatisticsGetOffsetAF(unsigned int nAfIndex)
{
    return 0x9B00;
}

unsigned int HalIspHwStatisticsGetOffsetRgbir(unsigned int nRgbirIndex)
{
    return 0x14000;
}

unsigned int HalIspHwStatisticsGetOffsetNE(unsigned int nNeIndex)
{

    return 0;
}

int HalIspAfFilterAttrConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfFilterAttr_t *pAfFilterAttr = &ptIspInOutAttr->tAfFilterAttr;
    if (pAfFilterAttr->iir1_a0 == 0 && pAfFilterAttr->iir1_a1 == 0 && pAfFilterAttr->iir1_a2 == 0)
        CamOsMemcpy(pAfFilterAttr, &g_stAfFilterAttrInit, sizeof(IspAfFilterAttr_t));
    return HalIspAfSetFilterAttr(hnd, pAfFilterAttr);
}

int HalIspAfFilterSqConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfFilterSq_t *pAfFilterSq = &ptIspInOutAttr->tAfFilterSq;
    if (pAfFilterSq->u8AFTbl1X[0] == 0 && pAfFilterSq->u8AFTbl1X[1] == 0 && pAfFilterSq->u8AFTbl1X[2] == 0)
        CamOsMemcpy(pAfFilterSq, &g_stAfFilterSqInit, sizeof(IspAfFilterSq_t));
    return HalIspAfSetFilterSq(hnd, pAfFilterSq);
}

int HalIspAfBnrConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    int s32Val;

    s32Val = HalIspAfSetBnr(hnd, &ptIspInOutAttr->tAfBNR);
    return s32Val;
}

int HalIspAfYParamConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    int s32Val;

    if ((((ptIspInOutAttr->tAfYParam).r == 0) && ((ptIspInOutAttr->tAfYParam).g == 0)) &&
        ((ptIspInOutAttr->tAfYParam).b == 0))
    {
        (ptIspInOutAttr->tAfYParam).r = 'L';
        (ptIspInOutAttr->tAfYParam).g = 'K';
        (ptIspInOutAttr->tAfYParam).b = 0x1d;
    }
    s32Val = HalIspAfSetYParam(hnd, (ptIspInOutAttr->tAfYParam).r, (ptIspInOutAttr->tAfYParam).g,
                               (ptIspInOutAttr->tAfYParam).b);
    return s32Val;
}

int HalIspAfPreFilterConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    int s32Val;

    s32Val = HalIspAfSetPreFilter(hnd, &ptIspInOutAttr->tAfPreFilter);
    return s32Val;
}

int HalIspAfFirFilterConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    int iVar1;

    if (((ptIspInOutAttr->tAfFirFilter.fir_b0 == 0) && (ptIspInOutAttr->tAfFirFilter.fir_b1 == 0)) && (ptIspInOutAttr->tAfFirFilter.fir_b2 == 0))
        CamOsMemcpy(&ptIspInOutAttr->tAfFirFilter,&g_stAfFirFilterInit,3);
    iVar1 = HalIspAfSetFirFilter(hnd,&ptIspInOutAttr->tAfFirFilter);
    return iVar1;
}

int HalIspAfYMapConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfYMap_t *pAfYMap = &ptIspInOutAttr->tAfYMap;
    if (pAfYMap->ymap_y[0] == 0 && pAfYMap->ymap_y[1] == 0 && pAfYMap->ymap_y[2] == 0 && pAfYMap->ymap_y[3] == 0 && pAfYMap->ymap_y[4] == 0)
        CamOsMemcpy(pAfYMap, &g_stAfYMapInit, sizeof(IspAfYMap_t));
    return HalIspAfSetYMap(hnd, pAfYMap);
}

int HalIspAfLdgConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfLdg_t *pAfLdg = &ptIspInOutAttr->tAfLdg;
    if (pAfLdg->iir_curve_y[0] == 0 && pAfLdg->iir_curve_y[1] == 0 && pAfLdg->iir_curve_y[2] == 0 && pAfLdg->iir_curve_y[3] == 0 && pAfLdg->iir_curve_y[4] == 0)
        CamOsMemcpy(pAfLdg, &g_stAfLdgInit, sizeof(IspAfLdg_t));
    return HalIspAfSetLdg(hnd, pAfLdg);
}

int HalIspAfPeakModeConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    int s32Val;

    s32Val = HalIspAfSetPeakMode(hnd, &ptIspInOutAttr->tAfPeakMode);
    return s32Val;
}

int HalIspAfGModeConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    int s32Val;

    s32Val = HalIspAfSetGMode(hnd, &ptIspInOutAttr->tAfGMode);
    return s32Val;
}

u8 HalIspReadDramId(void)
{
    u16 u16Value;
    u16 u16Shift = 2;
    ss_miu_addr_t u32Addr = 0x101202;

    u16Value = HalIspReadRegWithBankAddr(u32Addr);

    return (u16Value >> u16Shift) & 0x3;
}

u16 HalIspReadResolutionId(void)
{
    u16 u16IspID;
    ss_miu_addr_t u32Addr = 0x101FE0;

    u16IspID = HalIspReadRegWithBankAddr(u32Addr);

    return (u16IspID >> 4) & 0x3;
}

MS_BOOL HalIspCheckChipCapability(u32 u32Width, u32 u32Height)
{
    u16 uVar1;
    u16 uVar2;
    MI_BOOL bVar3;
    MI_BOOL bVar4;

    uVar1 = HalIspReadRegWithBankAddr(0x101fe0);
    uVar2 = uVar1 & 0xc;
    if (uVar2 == 8)
    {
        bVar4 = 0xbff < u32Width;
        bVar3 = u32Width == 0xc00;
    }
    else
    {
        if (8 < uVar2)
            return uVar2 == 0xc;
        if ((uVar1 & 0xc) == 0)
            return 1;
        if (uVar2 != 4)
            return 0;
        bVar4 = 0x8ff < u32Width;
        bVar3 = u32Width == 0x900;
    }
    return !bVar4 || bVar3;
}

MS_BOOL HalIspCheckHdrCapability(void)
{
    return 1;
}

u8 HalIspRotGetMiuReqNum(void)
{

    return 0;
}

void HalIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    u8 uVar1;

    uVar1 = HalIspReadDramId();
    if (uVar1 == 1)
    {
        if ((nWidth == 0x500) && (nHeight == 0x2d0))
        {
            uVar1 = '(';
        }
        else
        {
            uVar1 = '@';
        }
    }
    else
    {
        uVar1 = ' ';
    }
    *pMiuReqThrd = uVar1;
    *pMiuReqMax = uVar1;
    return;
}

void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    u8 uVar1;

    uVar1 = HalIspReadDramId();
    if (uVar1 == 1)
    {
        *pMiuReqThrd = 30;
        uVar1 = '@';
    }
    else
    {
        *pMiuReqThrd = 16;
        uVar1 = ' ';
    }
    *pMiuReqMax = uVar1;
}

u8 HalIspMotionRdmaGetMiuReqNum(void)
{
    HalIspReadDramId();
    return 64;
}

int HalIspInit(u32 nDevId, HAL_ISP_HANDLE *p_handle)
{
    int *p0;
    int iVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    int *piVar5;

    p0 = CamOsMemAlloc(0x21c);
    if (p0 != NULL)
    {
        if (nDevId == 0)
        {
            iVar1 = (int)IspSysGetRegBase();
            *p0 = iVar1 + 0x260400;
            iVar1 = (int)IspSysGetRegBase();
            p0[1] = iVar1 + 0x260600;
            iVar1 = (int)IspSysGetRegBase();
            p0[2] = iVar1 + 0x260800;
            iVar1 = (int)IspSysGetRegBase();
            p0[3] = iVar1 + 0x261000;
            iVar1 = (int)IspSysGetRegBase();
            p0[4] = iVar1 + 0x261200;
            iVar1 = (int)IspSysGetRegBase();
            p0[5] = iVar1 + 0x261400;
            iVar1 = (int)IspSysGetRegBase();
            p0[6] = iVar1 + 0x261600;
            iVar1 = (int)IspSysGetRegBase();
            p0[7] = iVar1 + 0x261800;
            iVar1 = (int)IspSysGetRegBase();
            p0[8] = iVar1 + 0x261e00;
            iVar1 = (int)IspSysGetRegBase();
            p0[9] = iVar1 + 0x261a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[10] = iVar1 + 0x262000;
            iVar1 = (int)IspSysGetRegBase();
            p0[0xb] = iVar1 + 0x262200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0xc] = iVar1 + 0x262400;
            iVar1 = (int)IspSysGetRegBase();
            p0[0xd] = iVar1 + 0x262600;
            iVar1 = (int)IspSysGetRegBase();
            p0[0xe] = iVar1 + 0x262a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0xf] = iVar1 + 0x269600;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x10] = iVar1 + 0x262c00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x11] = iVar1 + 0x262e00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x12] = iVar1 + 0x263000;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x13] = iVar1 + 0x263200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x14] = iVar1 + 0x263a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x15] = iVar1 + 0x263400;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x16] = iVar1 + 0x263800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x17] = iVar1 + 0x263600;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x18] = iVar1 + 0x263c00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x19] = iVar1 + 0x263e00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x1a] = iVar1 + 0x264000;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x1b] = iVar1 + 0x264a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x1c] = iVar1 + 0x264200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x1d] = iVar1 + 0x264400;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x1e] = iVar1 + 0x264600;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x1f] = iVar1 + 0x26e200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x24] = iVar1 + 0x26e600;
            iVar1 = 0;
            do
            {
                iVar2 = (int)IspSysGetRegBase();
                p0[iVar1 + 0x20] = iVar2 + 0x26e000 + iVar1 * 0x80;
                iVar2 = (int)IspSysGetRegBase();
                iVar4 = iVar1 + 1;
                p0[iVar1 + 0x25] = iVar2 + 0x26e400 + iVar1 * 0x80;
                iVar1 = iVar4;
            } while (iVar4 != 3);
            iVar1 = (int)IspSysGetRegBase();
            iVar2 = 0;
            p0[0x29] = iVar1 + 0x265000;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x2a] = iVar1 + 0x265200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x2b] = iVar1 + 0x265400;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x2c] = iVar1 + 0x265600;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x2d] = iVar1 + 0x265e00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x32] = iVar1 + 0x265a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x2e] = iVar1 + 0x265c00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x33] = iVar1 + 0x265800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x2f] = iVar1 + 0x265c80;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x34] = iVar1 + 0x265880;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x37] = iVar1 + 0x266000;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x38] = iVar1 + 0x266200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x39] = iVar1 + 0x266600;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x3a] = iVar1 + 0x266800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x3b] = iVar1 + 0x266a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x3c] = iVar1 + 0x268800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x3d] = iVar1 + 0x268a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x3e] = iVar1 + 0x268c00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x3f] = iVar1 + 0x267000;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x40] = iVar1 + 0x267200;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x41] = iVar1 + 0x267400;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x42] = iVar1 + 0x267800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x43] = iVar1 + 0x267a00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x44] = iVar1 + 0x267c00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x45] = iVar1 + 0x269000;
            piVar5 = p0 + 0x47;
            do
            {
                iVar1 = (int)IspSysGetRegBase();
                iVar1 = iVar1 + iVar2;
                iVar2 = iVar2 + 0x40;
                *piVar5 = iVar1 + 0x269800;
                piVar5 = piVar5 + 1;
            } while (iVar2 != 0x140);
            iVar1 = (int)IspSysGetRegBase();
            p0[0x4c] = iVar1 + 0x269a00;
            iVar1 = 0;
            do
            {
                iVar2 = (int)IspSysGetRegBase();
                iVar4 = iVar1 + 1;
                p0[iVar1 + 0x4d] = iVar2 + 0x269c00 + iVar1 * 0x80;
                iVar1 = iVar4;
            } while (iVar4 != 4);
            iVar1 = (int)IspSysGetRegBase();
            p0[0x51] = iVar1 + 0x269e00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x52] = iVar1 + 0x26a180;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x53] = iVar1 + 0x26a040;
            iVar1 = 0;
            do
            {
                iVar2 = (int)IspSysGetRegBase();
                p0[iVar1 + 0x54] = iVar2 + 0x26a000 + iVar1 * 8;
                iVar2 = (int)IspSysGetRegBase();
                iVar4 = iVar1 + 1;
                p0[iVar1 + 0x58] = iVar2 + 0x26b000 + iVar1 * 0x80;
                iVar1 = iVar4;
            } while (iVar4 != 4);
            iVar1 = (int)IspSysGetRegBase();
            p0[0x5c] = iVar1 + 0x26a380;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x5d] = iVar1 + 0x26a240;
            iVar1 = 0;
            do
            {
                iVar2 = (int)IspSysGetRegBase();
                p0[iVar1 + 0x5e] = iVar2 + 0x26a200 + iVar1 * 8;
                iVar2 = (int)IspSysGetRegBase();
                iVar4 = iVar1 + 1;
                p0[iVar1 + 0x62] = iVar2 + 0x26b200 + iVar1 * 0x80;
                iVar1 = iVar4;
            } while (iVar4 != 4);
            iVar1 = (int)IspSysGetRegBase();
            p0[0x66] = iVar1 + 0x26c980;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x67] = iVar1 + 0x26c900;
            iVar1 = 0;
            do
            {
                iVar2 = (int)IspSysGetRegBase();
                p0[iVar1 + 0x68] = iVar2 + 0x26c800 + iVar1 * 0x40;
                iVar2 = (int)IspSysGetRegBase();
                iVar4 = iVar1 + 1;
                p0[iVar1 + 0x6c] = iVar2 + 0x26d000 + iVar1 * 0x80;
                iVar1 = iVar4;
            } while (iVar4 != 4);
            iVar1 = (int)IspSysGetRegBase();
            p0[0x70] = iVar1 + 0x26a800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x75] = iVar1 + 0x26d800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x76] = iVar1 + 0x26da00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x77] = iVar1 + 0x26dc00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x78] = iVar1 + 0x26de00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x79] = iVar1 + 0x26eac0;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x7a] = iVar1 + 0x26ea00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x7f] = iVar1 + 0x26ee00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x7b] = iVar1 + 0x26e800;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x80] = iVar1 + 0x26ec00;
            iVar1 = (int)IspSysGetRegBase();
            p0[0x46] = iVar1 + 0x26f000;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                uVar3 = (u32)IspSysGetRegBase();
                CamOsPrintf("\0014IspSysGetRegBase = 0x%lX\n",uVar3);
            }
            p0[0x84] = 0;
            p0[0x85] = 0;
            p0[0x86] = 0;
            *p_handle = p0;
            return 0;
        }
        CamOsMemRelease(p0);
    }
    return -1;
}

int HalIspDeinit(HAL_ISP_HANDLE hnd)
{
    CamOsMemRelease(hnd);

    return 0;
}

void HalIspDumpReg(u16 BankNo)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    void *pVal;
    s32 sts32;
    int s32Val;
    s32 sts322;
    MS_BOOL bVal;
    char cVals[8];
    char cVals2[128];

    u32Val = (u32)BankNo * 0x100;
    u32Val2 = u32Val + 0x100;
    sts322 = 0;
    for (s32Val = 0; s32Val == 0 && u32Val < u32Val2; s32Val = s32Val + (u32)bVal)
    {
        if ((u32Val & 15) == 0)
        {
            CamOsSnprintf(cVals, 8, "%02X:", 0, (u32Val & 0xff) >> 1, 0);
            u32Val3 = CamOsStrlen(cVals);
            CamOsStrncpy(cVals2, cVals, u32Val3);
            sts322 = CamOsStrlen(cVals);
        }
        pVal = IspSysGetRegBase();
        CamOsSnprintf(cVals, 8, " %04X", (u32) * (u16 *)((int)pVal + u32Val * 2));
        u32Val3 = CamOsStrlen(cVals);
        CamOsStrncpy(cVals2 + sts322, cVals, u32Val3);
        sts32 = CamOsStrlen(cVals);
        sts322 += sts32;
        bVal = 0xfffffffd < u32Val;
        u32Val += 2;
    }
    return;
}

void HalIspDumpRegByAddr(u32 nStartAddr, u32 nLength)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    void *pVal;
    s32 sts32;
    int s32Val;
    s32 sts322;
    u32 u32Val4;
    MS_BOOL bVal;
    char cVals[8];
    char cVals2[128];

    if ((nStartAddr != 0) && (nLength != 0))
    {
        u32Val = nStartAddr & 0xfffffe;
        u32Val4 = 0;
        u32Val2 = u32Val + nLength * 2;
        sts322 = 0;
        for (s32Val = 0; s32Val == 0 && u32Val < u32Val2; s32Val = s32Val + (u32)bVal)
        {
            if ((u32Val4 & 7) == 0)
            {
                CamOsSnprintf(cVals, 8, "%02X:", 0, (u32Val & 0xff) >> 1, 0);
                u32Val3 = CamOsStrlen(cVals);
                CamOsStrncpy(cVals2, cVals, u32Val3);
                sts322 = CamOsStrlen(cVals);
            }
            pVal = IspSysGetRegBase();
            u32Val4++;
            CamOsSnprintf(cVals, 8, " %04X", (u32) * (u16 *)((int)pVal + u32Val * 2));
            u32Val3 = CamOsStrlen(cVals);
            CamOsStrncpy(cVals2 + sts322, cVals, u32Val3);
            sts32 = CamOsStrlen(cVals);
            sts322 += sts32;
            bVal = 0xfffffffd < u32Val;
            u32Val += 2;
        }
    }
    return;
}

MS_BOOL HalIspIsModuleDomainSupported(IspPipeModule_e eIspModule, MS_BOOL bIsBayerDomain)
{
    switch (eIspModule)
    {
        case E_ISP_MODULE_MIRROR:
        case E_ISP_MODULE_HDR:
        case E_ISP_MODULE_ROT:
        case E_ISP_MODULE_RGBIR:
        case E_ISP_MODULE_3DNR:
        case E_ISP_MODULE_WDR:
        case E_ISP_MODULE_CI:
        case E_ISP_MODULE_TNR:
        case E_ISP_MODULE_MLOAD:
        case E_ISP_MODULE_STATS:
            return bIsBayerDomain != 0;
        case E_ISP_MODULE_YUV:
        case E_ISP_MODULE_DMA420:
        case E_ISP_MODULE_LDC:
        case E_ISP_MODULE_CMDQ:
            return 1;
        default:
            return 0;
    }
}

void *HalIspRiuBankConvertIqShadowLayout(u32 u32RiuBank, HalIspRegShadow_t *pShd, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    return NULL;
}

MS_BOOL HalIspIsModuleAfterRot(IspPipeModule_e eIspModule)
{
    return eIspModule - E_ISP_MODULE_RGBIR < 10;
}

MS_BOOL HalIspIsRotEngineType(IspRotationType_e eRotDirection)
{
    if (eIspRotationType_270 < eRotDirection)
    {
        return eRotDirection - eIspRotationType_Flip < 3;
    }
    return eRotDirection != eIspRotationType_0;
}

static void _HalIspCmdqSwitchForce(HAL_ISP_HANDLE hnd, MS_BOOL bIsForce)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (bIsForce)
    {
        g_pIspHalCmdqBak = handle->pIspHalRegCmdQ;
        handle->pIspHalRegCmdQ = NULL;
    }
    else
    {
        IspCmdqIf_t *pCmdq = g_pIspHalCmdqBak;

        g_pIspHalCmdqBak = NULL;
        handle->pIspHalRegCmdQ = pCmdq;
    }
}

int HalIspMcgGateCtrl(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bGating)
{
    IspHalHandle_t *handle = (void *)hnd;
    static MS_U32 u32FreeModuleFlag;
    u8 uVar1;
    void *pVirtBase;
    u16 nMask;
    u16 nOffset;
    u16 nVal;

    uVar1 = _IspHalLogFlagEnabled(0x1000000);
    if (uVar1 != 0)
        return 0;
    if ((u32ModuleId & 0xc0000000) == 0)
    {
        if (bGating == 0)
        {
            u32FreeModuleFlag = u32FreeModuleFlag | u32ModuleId;
        }
        else
            u32FreeModuleFlag = u32FreeModuleFlag & ~u32ModuleId;
        if (u32FreeModuleFlag == 0)
        {
            IspRegWM(hnd,handle->isp0_cfg,0xd8,1,0xffff);
            if (u32ModuleId != 0x10)
                return 0;
            nVal = 1;
        }
        else
        {
            IspRegWM(hnd,handle->isp0_cfg,0xd8,0,0xffff);
            if (u32ModuleId != 0x10)
                return 0;
            nVal = 0;
        }
        nMask = 0x1000;
        pVirtBase = (void *)handle->isp0_cfg;
        nOffset = 0xc;
    }
    else
    {
        nVal = (u16)bGating;
        pVirtBase = (void *)handle->isp_xvr_cfg;
        nMask = (u16)(1 << (u32ModuleId & 0xff));
        if ((int)(u32ModuleId << 1) < 0)
        {
            nOffset = 0x92;
        }
        else
            nOffset = 0x9a;
    }
    IspRegWM(hnd,pVirtBase,nOffset,nVal,nMask);
    return 0;
}

int HalIspMcgMoudleClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;
    u16 nMask;

    uVar1 = _IspHalLogFlagEnabled(0x1000000);
    if (uVar1 == 0)
    {
        if (u32ModuleId < 9)
        {
            switch (u32ModuleId)
            {
                case 1:
                    nMask = 8;
                    break;
                case 2:
                    nMask = 0x8000;
                    break;
                default:
                    goto LAB_600159e6;
                case 4:
                    nMask = 0x10;
                    break;
                case 8:
                    nMask = 0x40;
            }
        }
        else if (u32ModuleId == 0x10)
        {
            nMask = 0x1000;
        }
        else
        {
            if (u32ModuleId != 0x20)
                return 0;
            nMask = 4;
        }
        IspRegWM(hnd,handle->isp0_cfg,8,(u16)bEn,nMask);
    }
LAB_600159e6:
    return 0;
}

int HalIspMcgWdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;
    u16 nMask;

    uVar1 = _IspHalLogFlagEnabled(0x1000000);
    if (uVar1 == 0)
    {
        nMask = (u16)(1 << (id & 0xff));
        IspRegWM(hnd,handle->isp_xvr_cfg,0x88,(u16)bEn,nMask);
        IspRegWM(hnd,handle->isp_xvr_cfg,0x90,(u16)bEn,nMask);
    }
    return 0;
}

int HalIspMcgRdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (void *)hnd;
    u8 uVar1;

    uVar1 = _IspHalLogFlagEnabled(0x1000000);
    if (uVar1 == 0)
        IspRegWM(hnd,handle->isp_xvr_cfg,0x98,(u16)bEn,(u16)(1 << (id & 0xff)));
    return 0;
}

int HalIspRdmaReqHighPriThd(HAL_ISP_HANDLE hnd, IspDmaId_e id, int thd)
{
    if (0xfe < thd)
        thd = 0xff;
    IspRegWM(hnd,*(void **)((int)hnd + ((id >> 2) * 10 + (id & E_ISP_DMA_PIPE3) + 0x6c) * 4),0x16, (u16)thd,0x1ff);
    return 0;
}

int HalIspRdmaReqBlank(HAL_ISP_HANDLE hnd, IspDmaId_e id, int blank)
{
    if (0x3e < blank)
        blank = 0x3f;
    IspRegWM(hnd,*(void **)((int)hnd + ((id >> 2) * 10 + (id & E_ISP_DMA_PIPE3) + 0x68) * 4),0xc, (u16)blank,0x3f);
    return 0;
}

int HalIspGenericRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile iford_reg_sgrgrp *pGrpHandle, volatile iford_reg_sgrdma *pChnHandle)
{
    u16 nVal;

    if ((eResetFlag & 1) != 0)
    {
        IspRegWM(hnd,pChnHandle,0,0,1);
        IspRegWM(hnd,pChnHandle,0,1,4);
        if ((id & E_ISP_DMA_PIPE3) - E_ISP_DMA_PIPE1 < 3)
        {
            nVal = (short)(id & E_ISP_DMA_PIPE3) + 0x60;
        }
        else
            nVal = 0x60;
        IspRegWM(hnd,pGrpHandle,0x32,nVal,0xff00);
        IspRegPoll(hnd,pGrpHandle,0x32,0,0xff,30000);
        IspRegPoll(hnd,pGrpHandle,0x30,0,0xffff,30000);
        IspRegWM(hnd,pChnHandle,0,1,0x1000);
        IspRegWM(hnd,pChnHandle,0,1,0x2000);
        IspRegWM(hnd,pChnHandle,0,1,0x4000);
        IspRegWM(hnd,pChnHandle,0,1,0x8000);
    }
    if ((eResetFlag & 2) != 0)
    {
        IspRegWM(hnd,pChnHandle,0,0,4);
        IspRegWM(hnd,pChnHandle,0,0,0x1000);
        IspRegWM(hnd,pChnHandle,0,0,0x2000);
        IspRegWM(hnd,pChnHandle,0,0,0x4000);
        IspRegWM(hnd,pChnHandle,0,0,0x8000);
    }
    return 0;
}

int HalIspDmaFetchSetRingBufferSize(HAL_ISP_HANDLE hnd, IspDmaId_e id, int size)
{
    IspRegWM(hnd,*(void **)((int)hnd + ((id >> 2) * 10 + (id & E_ISP_DMA_PIPE3) + 0x6c) * 4),0x26, (u16)size,0xffff);
    return 0;
}

int HalIspGenericWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile iford_reg_sgwgrp *pGrpHandle, volatile iford_reg_sgwdma *pChnHandle)
{
    u16 nVal;

    if ((eResetFlag & 1) != 0)
    {
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 0, 1);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 1, 4);
        if ((id & E_ISP_DMA_PIPE3) - E_ISP_DMA_PIPE1 < 3)
        {
            nVal = (s16)(id & E_ISP_DMA_PIPE3) + 0x60;
        }
        else
        {
            nVal = 0x60;
        }
        IspRegWM(ISP_HND(hnd), (void *)(pGrpHandle), 0x32, nVal, 0xff00);
        IspRegPoll(hnd, (void *)pGrpHandle, 0x32, 0, 0xff, 30000);
        IspRegPoll(hnd, (void *)pGrpHandle, 0x30, 0, 0xffff, 30000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 1, 0x1000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 1, 0x2000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 1, 0x4000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 1, 0x8000);
    }
    if ((eResetFlag & 2) != 0)
    {
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 0, 4);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 0, 0x1000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 0, 0x2000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 0, 0x4000);
        IspRegWM(ISP_HND(hnd), (void *)(pChnHandle), 0, 0, 0x8000);
    }
    return 0;
}

int HalIspExtWdmaReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    IspHalHandle_t *handle = (void *)hnd;
    volatile iford_reg_sgwgrp *pGrpHandle;
    s8 cVar1;

    pGrpHandle = *(iford_reg_sgwgrp **)((int)hnd + 0x130);
    if ((int)(eResetFlag << 0x1f) < 0)
    {
        cVar1 = '\n';
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE0,1,pGrpHandle,*(iford_reg_sgwdma **)((int)hnd + 0x134));
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE1,1,pGrpHandle,*(iford_reg_sgwdma **)((int)hnd + 0x138));
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE2,1,pGrpHandle,*(iford_reg_sgwdma **)((int)hnd + 0x13c));
        do
        {
            cVar1 = cVar1 + -1;
            IspRegWM(hnd,handle->isp0_cfg,0x10,0,0x10);
        } while (cVar1 != 0);
        IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,2,0,0x8000);
    }
    if ((int)(eResetFlag << 0x1e) < 0)
    {
        IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,2,1,0x8000);
        IspRegWM(hnd,handle->isp0_cfg,0x10,1,0x10);
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE0,2,pGrpHandle,*(iford_reg_sgwdma **)((int)hnd + 0x134));
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE1,2,pGrpHandle,*(iford_reg_sgwdma **)((int)hnd + 0x138));
        HalIspGenericWdmaReset(hnd,E_ISP_DMA_PIPE2,2,pGrpHandle,*(iford_reg_sgwdma **)((int)hnd + 0x13c));
    }
    return 0;
}

int HalIspHandShake2LDCConfig(HAL_ISP_HANDLE hnd, u32 u32FrameIndex, u32 u32Dma420Height, u8 enable)
{
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],0x26,(u16)u32Dma420Height,0xffff);
    IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[0],0x28,(u16)enable,0x30);
    IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],0x26,(u16)((u32Dma420Height << 0xf) >> 0x10),0xffff);
    IspRegWM(hnd,handle->isp_imgdma_cfg.sgw420_chn[1],0x28,(u16)enable,0x30);
    IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,0x6e,(u16)u32FrameIndex & 0xff,0xff);
    IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,0x6e,(u16)enable,0x4000);
    IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,0x6e,(u16)enable,0x3000);
    IspRegWM(hnd,handle->isp_imgdma_cfg.dma420_cfg,0x6e,(u16)enable,0x8000);
    return 0;
}

int HalIspConfigIspPipeSrcMux(HAL_ISP_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 uVar1;

    if (3 < nAffId)
        nAffId = 4;
    if (2 < nVcCh)
        nVcCh = 3;
    uVar1 = (u16)nAffId;
    switch (nPipe)
    {
        case 0:
            IspRegWM(hnd,handle->isp1_cfg,0x20,uVar1,7);
            uVar1 = 0x20;
            break;
        case 1:
            IspRegWM(hnd,handle->isp1_cfg,0x22,uVar1,7);
            uVar1 = 0x22;
            break;
        case 2:
            IspRegWM(hnd,handle->isp1_cfg,0x24,uVar1,7);
            uVar1 = 0x24;
            break;
        case 3:
            IspRegWM(hnd,handle->isp1_cfg,0x26,uVar1,7);
            uVar1 = 0x26;
            break;
        case 4:
            IspRegWM(hnd,handle->isp1_cfg,0x28,uVar1,7);
            uVar1 = 0x28;
            break;
        case 5:
            IspRegWM(hnd,handle->isp1_cfg,0x2a,uVar1,7);
            uVar1 = 0x2a;
            break;
        case 6:
            IspRegWM(hnd,handle->isp1_cfg,0x2c,uVar1,7);
            uVar1 = 0x2c;
            break;
        case 7:
            IspRegWM(hnd,handle->isp1_cfg,0x2e,uVar1,7);
            uVar1 = 0x2e;
            break;
        case 8:
            IspRegWM(hnd,handle->isp1_cfg,0x30,uVar1,7);
            uVar1 = 0x30;
            break;
        case 9:
            IspRegWM(hnd,handle->isp1_cfg,0x32,uVar1,7);
            uVar1 = 0x32;
            break;
        case 10:
            IspRegWM(hnd,handle->isp1_cfg,0x34,uVar1,7);
            uVar1 = 0x34;
            break;
        case 0xb:
            IspRegWM(hnd,handle->isp1_cfg,0x36,uVar1,7);
            uVar1 = 0x36;
            break;
        case 0xc:
            IspRegWM(hnd,handle->isp1_cfg,0x38,uVar1,7);
            uVar1 = 0x38;
            break;
        case 0xd:
            IspRegWM(hnd,handle->isp1_cfg,0x3a,uVar1,7);
            uVar1 = 0x3a;
            break;
        case 0xe:
            IspRegWM(hnd,handle->isp1_cfg,0x3c,uVar1,7);
            uVar1 = 0x3c;
            break;
        case 0xf:
            IspRegWM(hnd,handle->isp1_cfg,0x3e,uVar1,7);
            uVar1 = 0x3e;
            break;
        default:
            goto LAB_600179b0;
    }
    IspRegWM(hnd,handle->isp1_cfg,uVar1,(u16)nVcCh,0x300);
LAB_600179b0:
    return 0;
}

int HalIspInsideLdcGetParamCur(HAL_ISP_HANDLE hnd, IspInsideLdcParam_t *pstParam)
{
    IspHalHandle_t *handle = (void *)hnd;

    pstParam->u0 = *((volatile u8 *)handle->isp_ldc_cfg + 0x8) | (*((volatile u8 *)handle->isp_ldc_cfg + 0x9) & 0x7f) << 8;
    pstParam->v0 = *((volatile u8 *)handle->isp_ldc_cfg + 0xc) | (*((volatile u8 *)handle->isp_ldc_cfg + 0xd) & 0x7f) << 8;
    pstParam->alpha = *((volatile u8 *)handle->isp_ldc_cfg + 0x10) | (*((volatile u8 *)handle->isp_ldc_cfg + 0x11) & 0xf) << 8;
    pstParam->beta = *((volatile u8 *)handle->isp_ldc_cfg + 0x14) | (*((volatile u8 *)handle->isp_ldc_cfg + 0x15) & 0xf) << 8;
    return 0;
}

void _HalIspForceSetMaskAfifo(HAL_ISP_HANDLE hnd, u32 nAfifoId, u32 bMask)
{
    u8 uVar1;
    u8 uVar2;
    u32 uVar3;
    u32 uVar4;
    volatile iford_reg_isp0 *piVar5;
    u32 uVar6;
    volatile iford_reg_isp1 *piVar7;
    u32 uVar8;
    u8 *puVar9;
    volatile iford_reg_isp_vif *piVar10;
    volatile iford_reg_isp_vif *piVar11;
    u8 bVar12;
    MI_BOOL bVar13;
    IspHalHandle_t *handle = (void *)hnd;

    switch (nAfifoId)
    {
        case 0:
            uVar8 = *((volatile u8 *)handle->isp1_cfg + 0x20) & 3;
            uVar3 = *((volatile u8 *)handle->isp1_cfg + 0x21);
            break;
        case 1:
            uVar8 = *((volatile u8 *)handle->isp1_cfg + 0x24) & 3;
            uVar3 = *((volatile u8 *)handle->isp1_cfg + 0x25);
            break;
        case 2:
            uVar8 = *((volatile u8 *)handle->isp1_cfg + 0x28) & 3;
            uVar3 = *((volatile u8 *)handle->isp1_cfg + 0x29);
            break;
        case 3:
            uVar8 = *((volatile u8 *)handle->isp1_cfg + 0x2c) & 3;
            uVar3 = *((volatile u8 *)handle->isp1_cfg + 0x2d);
            break;
        default:
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1e))
                return;
            CamOsPrintf("Bad fifo id");
            return;
    }
    piVar11 = handle->isp_vif_cfg[uVar8];
    if (piVar11 != NULL)
    {
        if ((int)(uVar3 << 0x1b) < 0)
        {
            uVar3 = 0;
            uVar8 = 4;
        }
        else
        {
            uVar3 = uVar3 & 3;
            uVar8 = 1;
        }
        uVar4 = 0;
        do
        {
            uVar6 = uVar3 + uVar4;
            if (bMask == 0)
            {
                bVar12 = *((volatile u8 *)piVar11 + 0x60) & 0xf0;
            }
            else
                bVar12 = (*((volatile u8 *)piVar11 + 0x60) & 0xf0) | ((piVar11->reg_vif_ch0_mask_no_frame_sync | (u8)(1 << (uVar6 & 0xff))) & 0xf);
            *((volatile u8 *)piVar11 + 0x60) = bVar12;
            if (uVar6 == 0)
            {
                piVar11->reg_vif_ch0_sensor_mask_vc0 = bMask;
            }
            else if (uVar6 == 1)
            {
                piVar11->reg_vif_ch0_sensor_mask_vc1 = bMask;
            }
            else if (uVar6 == 2)
            {
                piVar11->reg_vif_ch0_sensor_mask_vc2 = bMask;
            }
            else if (uVar6 == 3)
                piVar11->reg_vif_ch0_sensor_mask_vc3 = bMask;
            uVar4 = uVar4 + 1;
        } while ((uVar4 & 0xffff) < uVar8);
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1c) < 0)
            CamOsPrintf("\0014bf0:0x%x,0x%x;ch:[%d,%d,%d]\n",piVar11->reg_vif_ch0_sensor_mask_status_vc0, piVar11->reg_vif_ch0_sensor_mask_status_vc1,*((volatile u8 *)handle->isp1_cfg + 0x20) & 3, uVar3,uVar8);
    }
    if ((int)(handle->isp_hdr_cfg->reg_hdr_en << 0x1f) < 0)
    {
        piVar7 = handle->isp1_cfg;
        if (-1 < (int)(piVar7->reg_sfifo0_2in1_en << 0x1f))
        {
            bVar12 = piVar7->reg_aff2_vif_sel & 3;
            if (bVar12 == 1)
            {
                piVar11 = handle->isp_vif_cfg[1];
            LAB_6001818a:
                if (piVar11 != NULL)
                {
                    uVar1 = *((volatile u8 *)piVar7 + 0x29);
                    uVar8 = 0;
                    bVar13 = -1 < (int)(piVar7->reg_aff2_vc_sel << 0x1b);
                    uVar3 = piVar7->reg_aff2_vc_sel;
                    if (bVar13)
                        uVar3 = (u8)uVar1 & 3;
                    if (bVar13)
                    {
                        uVar4 = 1;
                    }
                    else
                    {
                        uVar3 = 0;
                        uVar4 = 4;
                    }
                    do
                    {
                        uVar6 = uVar3 + uVar8;
                        if (bMask == 0)
                        {
                            bVar12 = *((volatile u8 *)piVar11 + 0x60) & 0xf0;
                        }
                        else
                            bVar12 = (*((volatile u8 *)piVar11 + 0x60) & 0xf0) | ((piVar11->reg_vif_ch0_mask_no_frame_sync | (u8)(1 << (uVar6 & 0xff))) & 0xf) ;
                        *((volatile u8 *)piVar11 + 0x60) = bVar12;
                        if (uVar6 == 0)
                        {
                            piVar11->reg_vif_ch0_sensor_mask_vc0 = bMask;
                        }
                        else if (uVar6 == 1)
                        {
                            piVar11->reg_vif_ch0_sensor_mask_vc1 = bMask;
                        }
                        else if (uVar6 == 2)
                        {
                            piVar11->reg_vif_ch0_sensor_mask_vc2 = bMask;
                        }
                        else if (uVar6 == 3)
                            piVar11->reg_vif_ch0_sensor_mask_vc3 = bMask;
                        uVar8 = uVar8 + 1;
                    } while ((uVar8 & 0xffff) < uVar4);
                    uVar2 = _IspHalLogFlagEnabled(0x200);
                    if ((uVar2 != 0) && (uVar8 = IspLogGetEn(), (int)(uVar8 << 0x1f) < 0))
                        CamOsPrintf("bf2:0x%x,0x%x;ch:[%d,%d,%d]\n",piVar11->reg_vif_ch0_sensor_mask_status_vc0, piVar11->reg_vif_ch0_sensor_mask_status_vc1, *((volatile u8 *)handle->isp1_cfg + 0x28) & 3,uVar3,uVar4);
                }
            }
            else
            {
                if (bVar12 == 2)
                {
                    piVar11 = handle->isp_vif_cfg[2];
                    goto LAB_6001818a;
                }
                if ((piVar7->reg_aff2_vif_sel & 3) == 0)
                {
                    piVar11 = handle->isp_vif_cfg[0];
                    goto LAB_6001818a;
                }
            }
            handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo2_maxvalid = 1;
            goto LAB_6001824e;
        }
        if (nAfifoId == 0)
        {
            bVar12 = piVar7->reg_aff1_vif_sel & 3;
            if (bVar12 == 1)
            {
            LAB_60018500:
                piVar10 = handle->isp_vif_cfg[1];
            LAB_6001837c:
                if (piVar10 != NULL)
                {
                    if (nAfifoId == 0)
                    {
                        bVar12 = *((volatile u8 *)piVar7 + 0x25);
                    LAB_6001838a:
                        uVar3 = bVar12 & 0x1f;
                    }
                    else
                    {
                        if (nAfifoId == 1)
                        {
                            bVar12 = *((volatile u8 *)piVar7 + 0x21);
                            goto LAB_6001838a;
                        }
                        uVar3 = 0;
                    }
                    bVar13 = -1 < (int)(uVar3 << 0x1b);
                    if (bVar13)
                        piVar11 = (iford_reg_isp_vif *)(uVar3 & 3);
                    if (bVar13)
                    {
                        uVar3 = 1;
                    }
                    else
                    {
                        piVar11 = NULL;
                        uVar3 = 4;
                    }
                    uVar8 = 0;
                    do
                    {
                        puVar9 = (void *)(((volatile u8 *)piVar11 + 0x0) + uVar8);
                        if (bMask == 0)
                        {
                            bVar12 = *((volatile u8 *)piVar10 + 0x60) & 0xf0;
                        }
                        else
                            bVar12 = (*((volatile u8 *)piVar10 + 0x60) & 0xf0) | ((piVar10->reg_vif_ch0_mask_no_frame_sync | (u8)(1 << ((u32)puVar9 & 0xff)) ) & 0xf);
                        *((volatile u8 *)piVar10 + 0x60) = bVar12;
                        if (puVar9 == NULL)
                        {
                            piVar10->reg_vif_ch0_sensor_mask_vc0 = bMask;
                        }
                        else if (puVar9 == (u8 *)0x1)
                        {
                            piVar10->reg_vif_ch0_sensor_mask_vc1 = bMask;
                        }
                        else if (puVar9 == (u8 *)0x2)
                        {
                            piVar10->reg_vif_ch0_sensor_mask_vc2 = bMask;
                        }
                        else if (puVar9 == (u8 *)0x3)
                            piVar10->reg_vif_ch0_sensor_mask_vc3 = bMask;
                        uVar8 = uVar8 + 1;
                    } while ((uVar8 & 0xffff) < uVar3);
                    uVar2 = _IspHalLogFlagEnabled(0x200);
                    if ((uVar2 != 0) && (uVar8 = IspLogGetEn(), (int)(uVar8 << 0x1f) < 0))
                        CamOsPrintf("bf1:0x%x,0x%x;ch:[%d,%d,%d]\n",piVar10->reg_vif_ch0_sensor_mask_status_vc0, piVar10->reg_vif_ch0_sensor_mask_status_vc1, *((volatile u8 *)handle->isp1_cfg + 0x24) & 3,(int)piVar11,uVar3);
                }
                if (nAfifoId != 0)
                {
                    if (nAfifoId == 1)
                        goto LAB_600184aa;
                    goto LAB_6001855a;
                }
            }
            else
            {
                if (bVar12 == 2)
                {
                LAB_60018504:
                    piVar10 = handle->isp_vif_cfg[2];
                    goto LAB_6001837c;
                }
                if ((piVar7->reg_aff1_vif_sel & 3) == 0)
                {
                LAB_6001837a:
                    piVar10 = handle->isp_vif_cfg[0];
                    goto LAB_6001837c;
                }
            }
            handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo1_maxvalid = 1;
            if (bMask != 1)
                return;
            goto LAB_60018450;
        }
        if (nAfifoId == 1)
        {
            bVar12 = piVar7->reg_aff0_vif_sel & 3;
            if (bVar12 == 1)
                goto LAB_60018500;
            if (bVar12 == 2)
                goto LAB_60018504;
            if ((piVar7->reg_aff0_vif_sel & 3) == 0)
                goto LAB_6001837a;
        LAB_600184aa:
            handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo0_maxvalid = 1;
            if (bMask != 1)
                return;
            goto LAB_600184d8;
        }
    LAB_6001855a:
        if (bMask != 1)
            return;
    }
    else
    {
    LAB_6001824e:
        if (bMask != 1)
            return;
        if (nAfifoId == 0)
        {
        LAB_60018450:
            handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 1;
            piVar5 = handle->isp0_cfg;
            bVar12 = *((volatile u8 *)piVar5 + 0x60) | 1;
            goto LAB_60018476;
        }
        if (nAfifoId == 1)
        {
        LAB_600184d8:
            handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 1;
            piVar5 = handle->isp0_cfg;
            bVar12 = *((volatile u8 *)piVar5 + 0x60) | 2;
            goto LAB_60018476;
        }
    }
    if (nAfifoId == 2)
    {
        handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 1;
        piVar5 = handle->isp0_cfg;
        bVar12 = *((volatile u8 *)piVar5 + 0x60) | 4;
    }
    else
    {
        if (nAfifoId != 3)
            return;
        handle->isp_xvr_cfg->reg_isp_sw_aff3_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_aff3_rstz = 1;
        piVar5 = handle->isp0_cfg;
        bVar12 = *((volatile u8 *)piVar5 + 0x60) | 8;
    }
LAB_60018476:
    *((volatile u8 *)piVar5 + 0x60) = bVar12;
}

void _HalIspCheckRstRotDma(HAL_ISP_HANDLE hnd, u32 nMode)
{
    u8 uVar1;
    u32 uVar2;
    s8 cVar3;
    IspHalHandle_t *handle = (void *)hnd;

    if (nMode == 0)
    {
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 1;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 1;
        uVar1 = sstar_miu_module_reset_byid(0x25,1);
        if (uVar1 != 0)
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
                CamOsPrintf("ROT W reset fail!");
        }
        uVar1 = sstar_miu_module_reset_byid(0x25,0);
        if ((uVar1 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
        {
            CamOsPrintf("ROT R reset fail!");
            return;
        }
    }
    else if (nMode == 1)
    {
        cVar3 = '\n';
        do
        {
            cVar3 = cVar3 + -1;
            handle->isp0_cfg->reg_isp_sw_rot_rstz = 0;
        } while (cVar3 != 0);
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 1;
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 0;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 0;
    }
}

u16 HalIspGetWDMA5Misc(HAL_ISP_HANDLE hnd)
{
    u8 bVar1;
    IspHalHandle_t *handle = (void *)hnd;

    bVar1 = handle->isp_wdma_cfg[1].sgw_chn[1]->reg_wevent_status;
    handle->isp_wdma_cfg[1].sgw_chn[1]->reg_wevent_clr = bVar1;
    return (u16)bVar1;
}

int HalIspRawStoreMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode)
{
    IspHalHandle_t *handle = (void *)hnd;
    u32 uVar1;
    int v0;
    u16 nOffset;
    u16 nVal;
    u16 nMask;

    nVal = (u16)nMode;
    switch (eIspDmaId)
    {
        case E_ISP_DMA_PIPE0:
            if (eIspDmaPos == E_ISP_DMA_POSITION_HEAD)
                eIspDmaId = nMode;
            nMask = 1;
            nVal = (u16)eIspDmaId;
            goto LAB_6001c714;
        case E_ISP_DMA_PIPE1:
            nMask = 0x10;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
        LAB_6001c714:
            nOffset = 0x20;
            goto LAB_6001c716;
        case E_ISP_DMA_PIPE2:
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1f))
                return 0;
            v0 = 2;
            break;
        case E_ISP_DMA_PIPE3:
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1f))
                return 0;
            v0 = 3;
            break;
        case E_ISP_DMA_PIPE4:
            nMask = 1;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
            goto LAB_6001c75c;
        case E_ISP_DMA_PIPE5:
            nMask = 0x10;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
            goto LAB_6001c75c;
        case E_ISP_DMA_PIPE6:
            nMask = 0x100;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
        LAB_6001c75c:
            nOffset = 0x24;
            goto LAB_6001c716;
        case E_ISP_DMA_PIPE7:
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1f))
                return 0;
            v0 = 7;
            break;
        case E_ISP_DMA_PIPE8:
            nMask = 1;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
            goto LAB_6001c792;
        case E_ISP_DMA_PIPE9:
            nMask = 2;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
            goto LAB_6001c792;
        case E_ISP_DMA_PIPE10:
            nMask = 4;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
            goto LAB_6001c792;
        case E_ISP_DMA_PIPE11:
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1f))
                return 0;
            v0 = 0xb;
            break;
        case E_ISP_DMA_PIPE12:
            nMask = 0x10;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
            goto LAB_6001c792;
        case E_ISP_DMA_PIPE13:
            nMask = 0x20;
            if (eIspDmaPos != E_ISP_DMA_POSITION_HEAD)
                nVal = 0;
        LAB_6001c792:
            nOffset = 0x26;
        LAB_6001c716:
            IspRegWM(hnd,handle->isp0_cfg,nOffset,nVal,nMask);
            return 0;
        case E_ISP_DMA_PIPE14:
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1f))
                return 0;
            v0 = 0xe;
            break;
        case E_ISP_DMA_PIPE15:
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1f))
                return 0;
            v0 = 0xf;
            break;
        default:
            goto LAB_6001c71c;
    }
    CamOsPrintf("^^^^^^Pipe %d does not exist!!!^^^^^^",v0);
LAB_6001c71c:
    return 0;
}

MS_BOOL HalIspDnrGet1stFrameStatus(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    return *(volatile u8 *)((volatile u8 *)handle->isp_3dnr0_cfg + 0x11) & 1;
}

int HalIspApplyHdrRatio(HAL_ISP_HANDLE hnd, u32 u32HdrRatio)
{
    int iVar1;
    int iVar2;
    u32 b;
    IspHalHandle_t *handle = (void *)hnd;

    if (u32HdrRatio < 0x800)
    {
        b = 0x800;
    }
    else
    {
        if (0xfffe < u32HdrRatio)
            u32HdrRatio = 0xffff;
        b = u32HdrRatio & 0xffff;
    }
    iVar1 = ((int)(0x1000000) / (int)(b));
    if (0x1ffe < iVar1)
        iVar1 = 0x1fff;
    IspRegWM(handle,handle->isp_hdr_cfg,2,(u16)iVar1,0x1fff);
    IspRegWM(handle,handle->isp_hdr_cfg,0x10,(u16)((u32)(iVar1 * 0x280) >> 0x10),0x1fff);
    IspRegWM(handle,handle->isp_hdr_cfg,0x12,(u16)((u32)(iVar1 * 64000) >> 0x10),0x1fff);
    iVar2 = ((int)(0x10000) / (int)(((iVar1 * 1000 >> 10) - (iVar1 * 10 >> 10)) >> 4));
    IspRegWM(handle,handle->isp_hdr_cfg,0xe,(u16)iVar2,0xffff);
    IspRegWM(handle,handle->isp_hdr_cfg,0xa8,(u16)(b >> 4),0xfff);
    iVar2 = ((int)(0x3ffc00) / (int)(b));
    IspRegWM(handle,handle->isp_hdr_cfg,0xb2,(u16)iVar2,0xfff);
    IspRegWM(handle,handle->isp_hdr_cfg,0xd4,(u16)((u32)((iVar1 * 0xfff + 0x200) * 0x40) >> 0x10),0xffff);
    return 0;
}

IspDNRBitDepth_e ISP_TNR_ConvertBitDepth(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    IspDNRBitDepth_e IVar1;

    static const u8 au8BitDepth[] = {eIspDNRBitDepth_dsc_4, eIspDNRBitDepth_dsc_2, eIspDNRBitDepth_10, eIspDNRBitDepth_dsc_1, eIspDNRBitDepth_dsc_0};

    if (eDnrCompressLevel >= eIsp3DNRCompressLevel_2 && eDnrCompressLevel - eIsp3DNRCompressLevel_2 < 5)
        IVar1 = au8BitDepth[eDnrCompressLevel - eIsp3DNRCompressLevel_2];
    else
        IVar1 = eIspDNRBitDepth_10;
    return IVar1;
}

u16 ISP_TNR_ConvertYuvFmt(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u8 uVar1;
    u16 uVar2;

    uVar1 = _IspHalLogFlagEnabled(0x80000);
    if (uVar1 == 0)
    {
        if (eDnrCompressLevel - eIsp3DNRCompressLevel_5 < 2)
        {
            uVar2 = 1;
        }
        else
            uVar2 = 0;
    }
    else
    {
        uVar1 = _IspHalLogFlagEnabled(0x10000);
        uVar2 = (u16)(uVar1 == 0);
    }
    return uVar2;
}

MS_BOOL HalIspDscIsUsed(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    IspDNRBitDepth_e IVar1;

    IVar1 = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    return IVar1 - eIspDNRBitDepth_dsc_0 < 5;
}

u16 ISP_TNR_ConvertDscBpp(IspDNRBitDepth_e eBitDepth)
{
    u16 uVar1;

    if (eBitDepth - eIspDNRBitDepth_dsc_0 < 5)
    {
        uVar1 = (short)eBitDepth * 10 + 0x14;
    }
    else
        uVar1 = 0;
    return uVar1;
}

u16 HalIspDscCalReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width, u16 u16Height, ISP_DSC_RET_e eRetCase)
{
    u64 uVar1;
    u8 uVar2;
    u16 uVar3;
    IspDNRBitDepth_e eBitDepth;
    u32 v5;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    u32 v5_00;
    u32 b;
    int v4;
    u32 uVar7;
    int v2;
    u32 v0;
    u16 local_34;

    eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (eBitDepth - eIspDNRBitDepth_dsc_0 < 5)
    {
        uVar3 = ISP_TNR_ConvertDscBpp(eBitDepth);
        uVar1 = ((u64)uVar3 * 0x20) / 10;
        v4 = (int)uVar1;
        v5_00 = ((v4 * (u32)(u16Width >> 1) >> 4) + 7) >> 3;
        uVar5 = (v5_00 + 5) / 6;
        uVar7 = uVar5 + 0xf;
        v0 = uVar7 >> 4;
        uVar7 = uVar7 & 0xfffffff0;
        iVar6 = v5_00 * u16Height;
        v2 = v0 * 6;
        b = uVar7 * 6;
        v5 = ((u32)(iVar6 + 0x5f + b) / (u32)(b));
        if (eRetCase == ISP_DSC_RetCase_ChunkSize)
        {
            uVar2 = _IspHalLogFlagEnabled(0x100);
            if (uVar2 != 0)
            {
                uVar4 = IspLogGetEn();
                if ((int)(uVar4 << 0x1f) < 0)
                    CamOsPrintf("[%s] CompLevel=%d, InWidth=%d, InHeight=%d, BPP=%d, ChunkSize=%d, ChunkSize48b=%d\n" ,"HalIspDscCalReqNum",eDnrCompressLevel,(u32)u16Width,(u32)u16Height,v4, v5_00,uVar5);
                uVar5 = IspLogGetEn();
                if ((int)(uVar5 << 0x1f) < 0)
                {
                    uVar5 = iVar6 + 0x60;
                    CamOsPrintf("WidthNum=%d, WidthPixels=%d, Width=%d, WidthPixelsByte=%d, TotalReqSize=%d, Sensor0vsize=%d, FrameSize=%d\n" ,v0,uVar7,v2,b,uVar5,v5,uVar5 >> 4);
                }
            }
            return (u16)v5_00;
        }
        switch (eRetCase)
        {
            case ISP_DSC_RetCase_Width:
                local_34 = (u16)v2;
                break;
            case ISP_DSC_RetCase_Sensor0Vsize:
                local_34 = (u16)v5;
                break;
            case ISP_DSC_RetCase_BitsPerPixel:
                local_34 = (u16)uVar1;
                break;
            default:
                goto LAB_6001d500;
        }
    }
    else
    {
    LAB_6001d500:
        local_34 = 0;
    }
    return local_34;
}

int HalIspTnrRingFrameConfig(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32WdmaBaseAddr, ss_miu_addr_t u32WdmaCurAddr, u32 u32WdmaPos, ss_miu_addr_t u32RdmaBaseAddr, ss_miu_addr_t u32RdmaCurAddr, u32 u32RdmaPos, u32 u32DataFramePitch, u32 u32DataFrameHeight)
{
    u32 uVar1;
    volatile iford_reg_sgwdma *pVirtBase;
    u32 uVar2;
    u16 nVal;
    int iVar3;
    MI_BOOL bVar4;
    u16 local_34;
    u16 local_30;
    IspHalHandle_t *handle = (void *)hnd;

    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],8,(u16)u32DataFramePitch,0x7fff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x28,2,0x30);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x28,2,0xc0);
    pVirtBase = handle->isp_tnr_dma_cfg.sgw_chn[0];
    uVar1 = HalIspTnrRingGetExtHeight();
    nVal = ((u16)u32DataFrameHeight - 1) + (short)uVar1;
    IspRegWM(handle,pVirtBase,0x26,nVal,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],6,(u16)u32WdmaPos,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x10,(u16)u32WdmaCurAddr,0xffff);
    iVar3 = (int)((u32WdmaCurAddr >> 0x10) >> 0x20);
    uVar2 = (u32)(u32WdmaCurAddr >> 0x10);
    bVar4 = iVar3 == 0;
    if (iVar3 == 0)
        bVar4 = uVar2 < 0x10000;
    if (!bVar4)
        uVar2 = 0xffff;
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0x12,(u16)uVar2,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0,1,0x80);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0,1,1);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],8,(u16)u32DataFramePitch,0x7fff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x28,2,0x30);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x28,2,0xc0);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x26,nVal,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],6,(u16)u32RdmaPos,0xffff);
    local_30 = (u16)u32RdmaCurAddr;
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x10,local_30,0xffff);
    iVar3 = (int)((u32RdmaCurAddr >> 0x10) >> 0x20);
    uVar2 = (u32)(u32RdmaCurAddr >> 0x10);
    bVar4 = iVar3 == 0;
    if (iVar3 == 0)
        bVar4 = uVar2 < 0x10000;
    if (!bVar4)
        uVar2 = 0xffff;
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0x12,(u16)uVar2,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0,1,0x80);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0,1,1);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],6,(u16)u32DataFrameHeight,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgw_chn[0],0,1,0x10);
    IspRegWM(handle,handle->isp0_cfg,0x10,0,0x40);
    IspRegWM(handle,handle->isp0_cfg,0x10,1,0x40);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],6,(u16)u32DataFrameHeight,0xffff);
    IspRegWM(handle,handle->isp_tnr_dma_cfg.sgr_chn[0],0,1,0x10);
    IspRegWM(handle,handle->isp0_cfg,0x10,0,0x80);
    IspRegWM(handle,handle->isp0_cfg,0x10,1,0x80);
    local_34 = (u16)u32WdmaBaseAddr;
    IspRegWM(handle,handle->isp_dsc_cfg[1].enc1_cfg,0xe0,local_34,0xffff);
    iVar3 = (int)((u32WdmaBaseAddr >> 0x10) >> 0x20);
    uVar2 = (u32)(u32WdmaBaseAddr >> 0x10);
    bVar4 = iVar3 == 0;
    if (iVar3 == 0)
        bVar4 = uVar2 < 0x10000;
    if (!bVar4)
        uVar2 = 0xffff;
    IspRegWM(handle,handle->isp_dsc_cfg[1].enc1_cfg,0xe2,(u16)uVar2,0xffff);
    IspRegWM(handle,handle->isp_dsc_cfg[1].enc1_cfg,0xe4,(u16)u32DataFrameHeight,0xffff);
    return 0;
}

int ceil_isp(unsigned int val, int divider)
{
    u32 uVar1;

    if (divider == 0)
        divider = 1;
    uVar1 = ((u32)((val - 1) + divider) / (u32)(divider));
    return uVar1;
}

void putbits(int val, int size, unsigned char *buf, int *bit_count)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;

    if ((0x20 < size) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
        CamOsPrintf("error: putbits supports max of 32 bits\n");
    while (size = size - 1, -1 < size)
    {
        uVar3 = *bit_count;
        uVar2 = uVar3 & 7;
        iVar1 = (int)uVar3 >> 3;
        if (uVar2 == 0)
            buf[iVar1] = 0;
        if ((val >> (size & 0xffU) & 1U) != 0)
        {
            if (-1 < (int)-uVar3)
                uVar2 = -(-uVar3 & 7);
            buf[iVar1] = (u8)(1 << ((7 - uVar2) & 0xff)) | buf[iVar1];
        }
        *bit_count = *bit_count + 1;
    }
}

int getbits(int size, unsigned char *buf, int *bit_count, int sign_extend)
{
    u8 bVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;

    uVar2 = 0;
    if (size != 0)
    {
        uVar4 = 0;
        uVar2 = 0;
        for (iVar6 = 0; iVar6 < size; iVar6 = iVar6 + 1)
        {
            uVar3 = *bit_count;
            uVar5 = uVar3 & 7;
            if (-1 < (int)-uVar3)
                uVar5 = -(-uVar3 & 7);
            bVar1 = buf[(int)uVar3 >> 3];
            *bit_count = uVar3 + 1;
            uVar5 = (int)(u32)bVar1 >> ((7 - uVar5) & 0xff) & 1;
            if (iVar6 == 0)
                uVar4 = uVar5;
            uVar2 = uVar5 | uVar2 << 1;
        }
        if ((sign_extend != 0) && (uVar4 != 0))
            uVar2 = uVar2 | -1 << (size & 0xffU);
    }
    return uVar2;
}

int Qp2Qlevel(dsc_cfg_t *dsc_cfg, int qp, int cpnt)
{
    u32 uVar1;
    u64 uVar2;

    uVar2 = (((u64)(u32)((int)(cpnt) % (int)(3)) << 32) | (u32)((int)(cpnt) / (int)(3)));
    if (((int)(uVar2 >> 0x20) == 0) || ((dsc_cfg->native_420 != 0 && (cpnt == 1))))
    {
        switch (dsc_cfg->bits_per_component)
        {
            case 8:
                uVar1 = qlevel_luma_8bpc[qp];
                break;
            default:
                uVar1 = 0;
                break;
            case 10:
                uVar1 = qlevel_luma_10bpc[qp];
                break;
            case 0xc:
                uVar1 = qlevel_luma_12bpc[qp];
                break;
            case 0xe:
                uVar1 = qlevel_luma_14bpc[qp];
                break;
            case 0x10:
                uVar1 = qlevel_luma_16bpc[qp];
        }
    }
    else
    {
        switch (dsc_cfg->bits_per_component)
        {
            case 8:
                uVar1 = qlevel_chroma_8bpc[qp];
                break;
            default:
                uVar1 = 0;
                break;
            case 10:
                uVar1 = qlevel_chroma_10bpc[qp];
                break;
            case 0xc:
                uVar1 = qlevel_chroma_12bpc[qp];
                break;
            case 0xe:
                uVar1 = qlevel_chroma_14bpc[qp];
                break;
            case 0x10:
                uVar1 = qlevel_chroma_16bpc[qp];
        }
        if ((dsc_cfg->dsc_version_minor == 2) && (dsc_cfg->convert_rgb == 0))
            uVar1 = (uVar1 - 1) & ~((int)(uVar1 - 1) >> 0x1f);
    }
    return uVar1;
}

int compute_offset(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup, int groupsPerLine, int grpcnt)
{
    int iVar1;
    int iVar2;

    iVar1 = ceil_isp(ptDscCmdArgs->initialDelay,pixelsPerGroup);
    if (iVar1 < grpcnt)
    {
        iVar2 = ceil_isp(iVar1 * ptDscCmdArgs->bitsPerPixel * pixelsPerGroup,0);
        iVar2 = iVar2 - (dsc_cfg->slice_bpg_offset * (grpcnt - iVar1) >> 0xb);
    }
    else
        iVar2 = ceil_isp(ptDscCmdArgs->bitsPerPixel * grpcnt * pixelsPerGroup,0);
    if (groupsPerLine < grpcnt)
    {
        iVar1 = groupsPerLine * ptDscCmdArgs->firstLineBpgOfs - ((grpcnt - groupsPerLine) * dsc_cfg->nfl_bpg_offset >> 0xb);
    }
    else
        iVar1 = ptDscCmdArgs->firstLineBpgOfs * grpcnt;
    iVar1 = iVar1 + iVar2;
    if (ptDscCmdArgs->native420 != 0)
    {
        if (groupsPerLine < grpcnt)
        {
            iVar2 = grpcnt - groupsPerLine;
            if (groupsPerLine * 2 < grpcnt)
                groupsPerLine = iVar2;
            iVar1 = iVar1 + (iVar2 * ptDscCmdArgs->secondLineBpgOfs - (groupsPerLine * dsc_cfg->nsl_bpg_offset >> 0xb));
        }
        else
            iVar1 = iVar1 - (grpcnt * dsc_cfg->nsl_bpg_offset >> 0xb);
    }
    return iVar1;
}

int compute_rc_parameters(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup, int numSsps)
{
    int iVar1;
    char *p0;
    int iVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    int iVar8;
    int iVar9;
    u64 uVar10;
    int local_2c;

    iVar8 = dsc_cfg->slice_width >> (u32)(ptDscCmdArgs->native420 != 0 || ptDscCmdArgs->native422 != 0);
    if (ptDscCmdArgs->native422 == 0)
    {
        iVar6 = 0;
        if (ptDscCmdArgs->useYuvInput == 0)
            iVar6 = 2;
        iVar6 = (ptDscCmdArgs->bitsPerComponent * 3 + iVar6) * 3;
    }
    else
        iVar6 = ptDscCmdArgs->bitsPerComponent * 0xc;
    if (ptDscCmdArgs->firstLineBpgOfs < 0)
    {
        iVar4 = dsc_cfg->slice_height;
        if (iVar4 < 8)
        {
            uVar5 = (iVar4 + -1) * 2;
        }
        else
        {
            iVar4 = iVar4 * 9 + -0x48;
            if (0x131 < iVar4)
                iVar4 = 0x132;
            uVar5 = iVar4 / 100 + 0xc;
        }
        uVar3 = ptDscCmdArgs->bitsPerPixel * -3 + iVar6;
        if ((int)uVar5 <= (int)uVar3)
            uVar3 = uVar5 & ~((int)uVar5 >> 0x1f);
        ptDscCmdArgs->firstLineBpgOfs = uVar3;
    }
    if (ptDscCmdArgs->secondLineBpgOfs < 0)
    {
        iVar4 = 0;
        if (ptDscCmdArgs->native420 != 0)
            iVar4 = 0xc;
        iVar6 = iVar6 + ptDscCmdArgs->bitsPerPixel * -3;
        if (iVar4 < iVar6)
        {
            ptDscCmdArgs->secondLineBpgOfs = iVar4;
        }
        else
            ptDscCmdArgs->secondLineBpgOfs = iVar6;
    }
    dsc_cfg->first_line_bpg_ofs = ptDscCmdArgs->firstLineBpgOfs;
    dsc_cfg->second_line_bpg_ofs = ptDscCmdArgs->secondLineBpgOfs;
    iVar6 = ((int)(pixelsPerGroup + -1 + iVar8) / (int)(pixelsPerGroup));
    iVar8 = ceil_isp(ptDscCmdArgs->bitsPerPixel * iVar8,8);
    dsc_cfg->chunk_size = iVar8;
    iVar4 = ptDscCmdArgs->bitsPerComponent;
    if (dsc_cfg->convert_rgb == 0)
    {
        if (dsc_cfg->native_422 == 0)
        {
            iVar7 = iVar4 << 3;
        }
        else
            iVar7 = iVar4 * 0xc;
        iVar4 = (iVar4 + 1) * 4 + numSsps * ptDscCmdArgs->muxWordSize + iVar7 + -2;
    }
    else
        iVar4 = (ptDscCmdArgs->muxWordSize + iVar4 * 4 + 2) * numSsps;
    iVar7 = dsc_cfg->slice_height;
    while ((0 < iVar4 && (uVar10 = (((u64)(u32)((int)(iVar7 * iVar8 * 8 - iVar4) % (int)(ptDscCmdArgs->muxWordSize)) << 32) | (u32)((int)(iVar7 * iVar8 * 8 - iVar4) / (int)(ptDscCmdArgs->muxWordSize))), (int)(uVar10 >> 0x20) != 0)))
        iVar4 = iVar4 + -1;
    if (iVar6 < dsc_cfg->initial_scale_value + -8)
        dsc_cfg->initial_scale_value = iVar6 + 8;
    if (dsc_cfg->initial_scale_value < 9)
    {
        iVar8 = 0xfff;
    }
    else
        iVar8 = ((int)(iVar6) / (int)(dsc_cfg->initial_scale_value + -8));
    dsc_cfg->scale_decrement_interval = iVar8;
    iVar8 = (dsc_cfg->rc_model_size - ((dsc_cfg->bits_per_pixel * dsc_cfg->initial_xmit_delay + 8) >> 4) ) + iVar4;
    dsc_cfg->final_offset = iVar8;
    if ((dsc_cfg->rc_model_size <= iVar8) && (uVar5 = IspLogGetEn(), (int)(uVar5 << 0x1e) < 0))
        CamOsPrintf( "The final_offset must be less than the rc_model_size.  Try increasing initial_xmit_delay.\n" );
    iVar7 = dsc_cfg->rc_model_size;
    iVar8 = ((int)(iVar7 << 3) / (int)(iVar7 - iVar8));
    iVar9 = dsc_cfg->slice_height;
    if (iVar9 < 2)
    {
        iVar1 = 0;
    }
    else
        iVar1 = ceil_isp(dsc_cfg->first_line_bpg_ofs << 0xb,iVar9 + -1);
    dsc_cfg->nfl_bpg_offset = iVar1;
    if (iVar9 < 3)
    {
        dsc_cfg->nsl_bpg_offset = 0;
    LAB_6001d964:
        if (iVar1 < 0x10000)
        {
            local_2c = 0;
        }
        else
            local_2c = 1;
    }
    else
    {
        iVar2 = ceil_isp(dsc_cfg->second_line_bpg_ofs << 0xb,iVar9 + -1);
        dsc_cfg->nsl_bpg_offset = iVar2;
        if (iVar2 < 0x10000)
            goto LAB_6001d964;
        local_2c = 1;
    }
    iVar4 = ceil_isp(((iVar7 - dsc_cfg->initial_offset) + iVar4) * 0x800,iVar6 * iVar9);
    dsc_cfg->slice_bpg_offset = iVar4;
    if (iVar9 == 1)
    {
        if ((dsc_cfg->first_line_bpg_ofs < 1) || (uVar5 = IspLogGetEn(), -1 < (int)(uVar5 << 0x1e)))
            goto LAB_6001d9a8;
        p0 = "For slice_height == 1, the FIRST_LINE_BPG_OFFSET must be 0\n";
    }
    else
    {
        if ((pixelsPerGroup * 5 + 1U <= ptDscCmdArgs->bitsPerPixel * pixelsPerGroup - ((u32)(iVar4 + iVar1) >> 0xb)) || (uVar5 = IspLogGetEn(), -1 < (int)(uVar5 << 0x1e)))
            goto LAB_6001d9a8;
        p0 = "The bits/pixel allocation for non-first lines is too low (<5.33bpp).\nConsider decreasing FIRST_LINE_BPG_OFFSET." ;
    }
    CamOsPrintf(p0);
LAB_6001d9a8:
    if (iVar8 < 10)
    {
        dsc_cfg->scale_increment_interval = 0;
    }
    else
    {
        uVar5 = ((u32)(dsc_cfg->final_offset << 0xb) / (u32)((iVar8 + -9) * (dsc_cfg->nfl_bpg_offset + dsc_cfg->slice_bpg_offset + dsc_cfg->nsl_bpg_offset)));
        dsc_cfg->scale_increment_interval = uVar5;
        if (0xffff < (int)uVar5)
            local_2c = 1;
    }
    iVar4 = ptDscCmdArgs->bitsPerPixel;
    iVar8 = dsc_cfg->rc_model_size;
    iVar7 = ptDscCmdArgs->initialFullnessOfs;
    if ((dsc_cfg->dsc_version_minor == 2) && ((dsc_cfg->native_420 != 0 || (dsc_cfg->native_422 != 0))))
    {
        iVar9 = ceil_isp(ptDscCmdArgs->initialDelay,pixelsPerGroup);
        iVar8 = iVar8 - iVar7;
        iVar7 = compute_offset(ptDscCmdArgs,dsc_cfg,pixelsPerGroup,iVar6,iVar9);
        iVar9 = compute_offset(ptDscCmdArgs,dsc_cfg,pixelsPerGroup,iVar6,iVar6);
        if (iVar7 < iVar9)
            iVar7 = iVar9;
        iVar6 = compute_offset(ptDscCmdArgs,dsc_cfg,pixelsPerGroup,iVar6,iVar6 << 1);
        if (iVar6 < iVar7)
        {
            uVar5 = iVar8 + iVar7;
        }
        else
            uVar5 = iVar8 + iVar6;
    }
    else
    {
        iVar9 = ceil_isp(iVar4 * ptDscCmdArgs->initialDelay,0);
        uVar5 = iVar9 + ptDscCmdArgs->firstLineBpgOfs * iVar6 + (iVar8 - iVar7);
    }
    iVar8 = ceil_isp(uVar5,iVar4);
    iVar6 = ceil_isp(iVar8 * iVar4,0);
    dsc_cfg->rcb_bits = iVar6;
    dsc_cfg->initial_dec_delay = iVar8 - dsc_cfg->initial_xmit_delay;
    return local_2c;
}

void write_pps(unsigned char *buf, dsc_cfg_t *dsc_cfg)
{
    dsc_cfg_t *pdVar1;
    int *piVar2;
    int nbits;
    int *piVar3;

    nbits = 0;
    putbits(1,4,buf,&nbits);
    putbits(dsc_cfg->dsc_version_minor,4,buf,&nbits);
    putbits(dsc_cfg->pps_identifier,8,buf,&nbits);
    putbits(0,8,buf,&nbits);
    putbits(dsc_cfg->bits_per_component,4,buf,&nbits);
    putbits(dsc_cfg->linebuf_depth,4,buf,&nbits);
    putbits(0,2,buf,&nbits);
    putbits(dsc_cfg->block_pred_enable,1,buf,&nbits);
    putbits(dsc_cfg->convert_rgb,1,buf,&nbits);
    putbits(dsc_cfg->simple_422,1,buf,&nbits);
    putbits(dsc_cfg->vbr_enable,1,buf,&nbits);
    putbits(dsc_cfg->bits_per_pixel,10,buf,&nbits);
    putbits(dsc_cfg->pic_height,0x10,buf,&nbits);
    putbits(dsc_cfg->pic_width,0x10,buf,&nbits);
    putbits(dsc_cfg->slice_height,0x10,buf,&nbits);
    putbits(dsc_cfg->slice_width,0x10,buf,&nbits);
    putbits(dsc_cfg->chunk_size,0x10,buf,&nbits);
    putbits(0,6,buf,&nbits);
    putbits(dsc_cfg->initial_xmit_delay,10,buf,&nbits);
    putbits(dsc_cfg->initial_dec_delay,0x10,buf,&nbits);
    putbits(0,10,buf,&nbits);
    putbits(dsc_cfg->initial_scale_value,6,buf,&nbits);
    putbits(dsc_cfg->scale_increment_interval,0x10,buf,&nbits);
    putbits(0,4,buf,&nbits);
    putbits(dsc_cfg->scale_decrement_interval,0xc,buf,&nbits);
    putbits(0,0xb,buf,&nbits);
    putbits(dsc_cfg->first_line_bpg_ofs,5,buf,&nbits);
    putbits(dsc_cfg->nfl_bpg_offset,0x10,buf,&nbits);
    putbits(dsc_cfg->slice_bpg_offset,0x10,buf,&nbits);
    putbits(dsc_cfg->initial_offset,0x10,buf,&nbits);
    putbits(dsc_cfg->final_offset,0x10,buf,&nbits);
    putbits(0,3,buf,&nbits);
    putbits(dsc_cfg->flatness_min_qp,5,buf,&nbits);
    putbits(0,3,buf,&nbits);
    putbits(dsc_cfg->flatness_max_qp,5,buf,&nbits);
    putbits(dsc_cfg->rc_model_size,0x10,buf,&nbits);
    putbits(0,4,buf,&nbits);
    putbits(dsc_cfg->rc_edge_factor,4,buf,&nbits);
    putbits(0,3,buf,&nbits);
    putbits(dsc_cfg->rc_quant_incr_limit0,5,buf,&nbits);
    putbits(0,3,buf,&nbits);
    putbits(dsc_cfg->rc_quant_incr_limit1,5,buf,&nbits);
    putbits(dsc_cfg->rc_tgt_offset_hi,4,buf,&nbits);
    putbits(dsc_cfg->rc_tgt_offset_lo,4,buf,&nbits);
    piVar2 = dsc_cfg->rc_buf_thresh;
    do
    {
        piVar3 = piVar2 + 1;
        putbits(*piVar2 >> 6,8,buf,&nbits);
        piVar2 = piVar3;
    } while ((dsc_range_cfg_t *)piVar3 != dsc_cfg->rc_range_parameters);
    pdVar1 = dsc_cfg;
    do
    {
        putbits(pdVar1->rc_range_parameters[0].range_min_qp,5,buf,&nbits);
        piVar2 = &pdVar1->convert_rgb;
        putbits(pdVar1->rc_range_parameters[0].range_max_qp,5,buf,&nbits);
        putbits(pdVar1->rc_range_parameters[0].range_bpg_offset,6,buf,&nbits);
        pdVar1 = (dsc_cfg_t *)piVar2;
    } while ((dsc_range_cfg_t *)piVar2 != dsc_cfg->rc_range_parameters + 2);
    if (dsc_cfg->dsc_version_minor == 2)
    {
        putbits(0,6,buf,&nbits);
        putbits(dsc_cfg->native_420,1,buf,&nbits);
        putbits(dsc_cfg->native_422,1,buf,&nbits);
        putbits(0,3,buf,&nbits);
        putbits(dsc_cfg->second_line_bpg_ofs,5,buf,&nbits);
        putbits(dsc_cfg->nsl_bpg_offset,0x10,buf,&nbits);
        putbits(dsc_cfg->second_line_ofs_adj,0x10,buf,&nbits);
    }
}

void set_defaults_iq_tunning(dsc_cmd_args_t *ptDscCmdArgs, u16 uBpp, u16 uIsYuv420)
{
    int *piVar1;
    u32 uVar2;
    int *piVar3;
    int *piVar4;
    int *piVar5;
    int *piVar6;
    int default_minqp[15];
    int default_maxqp[15];
    int default_rcofs[15];

    uVar2 = uBpp / 10;
    if (uVar2 == 6)
    {
        if (uIsYuv420 != 0)
        {
            ptDscCmdArgs->rcEdgeFactor = 6;
            ptDscCmdArgs->lineBufferBpc = 8;
            ptDscCmdArgs->rcModelSize = 0x2000;
            ptDscCmdArgs->initialFullnessOfs = 0x800;
            ptDscCmdArgs->bitsPerComponent = 8;
            ptDscCmdArgs->enable422 = 0;
            ptDscCmdArgs->simple422 = 0;
            ptDscCmdArgs->bpEnable = 0;
            ptDscCmdArgs->initialDelay = 0x155;
            ptDscCmdArgs->rbSwap = 0;
            ptDscCmdArgs->rbSwapOut = 0;
            ptDscCmdArgs->firstLineBpgOfs = -1;
            ptDscCmdArgs->dpxRForceBe = 0;
            ptDscCmdArgs->dpxRDatumOrder = 0;
            ptDscCmdArgs->dpxWDatumOrder = 0;
            ptDscCmdArgs->dpxWForcePacking = 1;
            ptDscCmdArgs->native422 = 0;
            ptDscCmdArgs->native420 = 1;
            ptDscCmdArgs->useYuvInput = 1;
            ptDscCmdArgs->function = 1;
            ptDscCmdArgs->dpxRPadEnds = 0;
            ptDscCmdArgs->dpxWPadEnds = 0;
            ptDscCmdArgs->enableVbr = 0;
            ptDscCmdArgs->secondLineBpgOfs = 7;
            ptDscCmdArgs->secondLineOfsAdj = 0x10;
            ptDscCmdArgs->dscVersionMinor = 2;
            ptDscCmdArgs->tgtOffsetHi = 3;
            ptDscCmdArgs->tgtOffsetLo = 3;
            ptDscCmdArgs->quantIncrLimit0 = 0xb;
            ptDscCmdArgs->quantIncrLimit1 = 0xb;
            ptDscCmdArgs->flatnessMinQp = 3;
            ptDscCmdArgs->flatnessMaxQp = 0xc;
            ptDscCmdArgs->flatnessDetThresh = 2;
            ptDscCmdArgs->fullIchErrPrecision = 0;
            ptDscCmdArgs->muxWordSize = 0;
            default_minqp[0] = 0;
            default_minqp[1] = 0;
            default_minqp[2] = 1;
            default_minqp[3] = 1;
            default_minqp[4] = 3;
            default_minqp[5] = 3;
            default_minqp[6] = 3;
            default_minqp[7] = 3;
            default_minqp[8] = 3;
            default_minqp[9] = 3;
            default_minqp[10] = 5;
            default_minqp[0xb] = 5;
            default_minqp[0xc] = 5;
            default_minqp[0xd] = 7;
            default_minqp[0xe] = 10;
            default_maxqp[0] = 2;
            default_maxqp[1] = 4;
            default_maxqp[2] = 5;
            default_maxqp[3] = 6;
            default_maxqp[4] = 7;
            default_maxqp[5] = 7;
            default_maxqp[6] = 7;
            default_maxqp[7] = 8;
            default_maxqp[8] = 8;
            default_maxqp[9] = 9;
            default_maxqp[10] = 9;
            default_maxqp[0xb] = 9;
            default_maxqp[0xc] = 9;
            default_maxqp[0xd] = 10;
            default_maxqp[0xe] = 0xc;
            default_rcofs[0] = 2;
            default_rcofs[1] = 0;
            default_rcofs[2] = 0;
            default_rcofs[3] = -2;
            default_rcofs[4] = -4;
            default_rcofs[5] = -6;
            default_rcofs[6] = -8;
            default_rcofs[7] = -8;
            default_rcofs[8] = -8;
            default_rcofs[9] = -10;
            default_rcofs[10] = -10;
            default_rcofs[0xb] = -0xc;
            default_rcofs[0xc] = -0xc;
            default_rcofs[0xd] = -0xc;
            default_rcofs[0xe] = -0xc;
            piVar1 = default_minqp;
            piVar3 = default_maxqp;
            piVar4 = ptDscCmdArgs->rcOffset;
            piVar6 = default_rcofs;
            do
            {
                piVar5 = piVar4 + 1;
                *piVar4 = *piVar6;
                piVar4[0xf] = *piVar1;
                piVar4[0x1e] = *piVar3;
                piVar1 = piVar1 + 1;
                piVar3 = piVar3 + 1;
                piVar4 = piVar5;
                piVar6 = piVar6 + 1;
            } while (piVar5 != ptDscCmdArgs->rcMinQp);
        }
    }
    else if (uVar2 == 7)
    {
        if (uIsYuv420 != 0)
        {
            ptDscCmdArgs->secondLineBpgOfs = 7;
            ptDscCmdArgs->rcModelSize = 16000;
            ptDscCmdArgs->lineBufferBpc = 8;
            ptDscCmdArgs->dscVersionMinor = 2;
            ptDscCmdArgs->bitsPerComponent = 8;
            ptDscCmdArgs->enable422 = 0;
            ptDscCmdArgs->simple422 = 0;
            ptDscCmdArgs->bpEnable = 0;
            ptDscCmdArgs->initialFullnessOfs = 0x800;
            ptDscCmdArgs->rbSwap = 0;
            ptDscCmdArgs->rbSwapOut = 0;
            ptDscCmdArgs->initialDelay = 0x111;
            ptDscCmdArgs->dpxRForceBe = 0;
            ptDscCmdArgs->dpxRDatumOrder = 0;
            ptDscCmdArgs->firstLineBpgOfs = -1;
            ptDscCmdArgs->dpxRPadEnds = 0;
            ptDscCmdArgs->dpxWPadEnds = 0;
            ptDscCmdArgs->dpxWDatumOrder = 0;
            ptDscCmdArgs->dpxWForcePacking = 1;
            ptDscCmdArgs->native422 = 0;
            ptDscCmdArgs->native420 = 1;
            ptDscCmdArgs->useYuvInput = 1;
            ptDscCmdArgs->function = 1;
            ptDscCmdArgs->enableVbr = 0;
            ptDscCmdArgs->secondLineOfsAdj = 0x10;
            ptDscCmdArgs->rcEdgeFactor = 6;
            ptDscCmdArgs->quantIncrLimit0 = 0xb;
            ptDscCmdArgs->tgtOffsetHi = 3;
            ptDscCmdArgs->tgtOffsetLo = 3;
            ptDscCmdArgs->quantIncrLimit1 = 0xb;
            ptDscCmdArgs->flatnessMinQp = 3;
            ptDscCmdArgs->flatnessMaxQp = 0xc;
            ptDscCmdArgs->flatnessDetThresh = 2;
            ptDscCmdArgs->fullIchErrPrecision = 0;
            ptDscCmdArgs->muxWordSize = 0;
            default_minqp[0] = 0;
            default_minqp[1] = 0;
            default_minqp[2] = 0;
            default_minqp[3] = 0;
            default_minqp[4] = 1;
            default_minqp[5] = 1;
            default_minqp[6] = 1;
            default_minqp[7] = 2;
            default_minqp[8] = 2;
            default_minqp[9] = 3;
            default_minqp[10] = 4;
            default_minqp[0xb] = 4;
            default_minqp[0xc] = 5;
            default_minqp[0xd] = 7;
            default_minqp[0xe] = 8;
            default_maxqp[0] = 0;
            default_maxqp[1] = 1;
            default_maxqp[2] = 1;
            default_maxqp[3] = 2;
            default_maxqp[4] = 2;
            default_maxqp[5] = 3;
            default_maxqp[6] = 3;
            default_maxqp[7] = 4;
            default_maxqp[8] = 5;
            default_maxqp[9] = 5;
            default_maxqp[10] = 6;
            default_maxqp[0xb] = 7;
            default_maxqp[0xc] = 7;
            default_maxqp[0xd] = 8;
            default_maxqp[0xe] = 9;
            default_rcofs[0] = 10;
            default_rcofs[1] = 8;
            default_rcofs[2] = 6;
            default_rcofs[3] = 4;
            default_rcofs[4] = 2;
            default_rcofs[5] = 0;
            default_rcofs[6] = -2;
            default_rcofs[7] = -4;
            default_rcofs[8] = -6;
            default_rcofs[9] = -8;
            default_rcofs[10] = -10;
            default_rcofs[0xb] = -10;
            default_rcofs[0xc] = -0xc;
            default_rcofs[0xd] = -0xc;
            default_rcofs[0xe] = -0xc;
            piVar1 = default_minqp;
            piVar3 = default_maxqp;
            piVar4 = ptDscCmdArgs->rcOffset;
            piVar6 = default_rcofs;
            do
            {
                piVar5 = piVar4 + 1;
                *piVar4 = *piVar6;
                piVar4[0xf] = *piVar1;
                piVar4[0x1e] = *piVar3;
                piVar1 = piVar1 + 1;
                piVar3 = piVar3 + 1;
                piVar4 = piVar5;
                piVar6 = piVar6 + 1;
            } while (piVar5 != ptDscCmdArgs->rcMinQp);
        }
    }
    else if (uVar2 == 8)
    {
        if (uIsYuv420 == 0)
        {
            ptDscCmdArgs->bitsPerComponent = 8;
            ptDscCmdArgs->enable422 = 0;
            ptDscCmdArgs->simple422 = 0;
            ptDscCmdArgs->rcModelSize = 16000;
            ptDscCmdArgs->bpEnable = 0;
            ptDscCmdArgs->rbSwap = 0;
            ptDscCmdArgs->rbSwapOut = 0;
            ptDscCmdArgs->initialFullnessOfs = 0x800;
            ptDscCmdArgs->lineBufferBpc = 8;
            ptDscCmdArgs->initialDelay = 0x155;
            ptDscCmdArgs->dpxRForceBe = 0;
            ptDscCmdArgs->dpxRDatumOrder = 0;
            ptDscCmdArgs->firstLineBpgOfs = -1;
            ptDscCmdArgs->dpxRPadEnds = 0;
            ptDscCmdArgs->dpxWPadEnds = 0;
            ptDscCmdArgs->dpxWDatumOrder = 0;
            ptDscCmdArgs->dpxWForcePacking = 1;
            ptDscCmdArgs->native422 = 1;
            ptDscCmdArgs->native420 = 0;
            ptDscCmdArgs->useYuvInput = 1;
            ptDscCmdArgs->function = 1;
            ptDscCmdArgs->enableVbr = 0;
            ptDscCmdArgs->secondLineBpgOfs = 7;
            ptDscCmdArgs->secondLineOfsAdj = 0x10;
            ptDscCmdArgs->dscVersionMinor = 2;
            ptDscCmdArgs->tgtOffsetHi = 3;
            ptDscCmdArgs->tgtOffsetLo = 3;
            ptDscCmdArgs->rcEdgeFactor = 6;
            ptDscCmdArgs->quantIncrLimit0 = 0xb;
            ptDscCmdArgs->quantIncrLimit1 = 0xb;
            ptDscCmdArgs->flatnessMinQp = 3;
            ptDscCmdArgs->flatnessMaxQp = 0xc;
            ptDscCmdArgs->flatnessDetThresh = 2;
            ptDscCmdArgs->fullIchErrPrecision = 0;
            ptDscCmdArgs->muxWordSize = 0;
            default_minqp[0] = 0;
            default_minqp[1] = 0;
            default_minqp[2] = 1;
            default_minqp[3] = 1;
            default_minqp[4] = 2;
            default_minqp[5] = 3;
            default_minqp[6] = 3;
            default_minqp[7] = 3;
            default_minqp[8] = 3;
            default_minqp[9] = 3;
            default_minqp[10] = 5;
            default_minqp[0xb] = 5;
            default_minqp[0xc] = 5;
            default_minqp[0xd] = 7;
            default_minqp[0xe] = 10;
            default_maxqp[0] = 0;
            default_maxqp[1] = 1;
            default_maxqp[2] = 1;
            default_maxqp[3] = 2;
            default_maxqp[4] = 4;
            default_maxqp[5] = 4;
            default_maxqp[6] = 7;
            default_maxqp[7] = 8;
            default_maxqp[8] = 8;
            default_maxqp[9] = 9;
            default_maxqp[10] = 9;
            default_maxqp[0xb] = 9;
            default_maxqp[0xc] = 9;
            default_maxqp[0xd] = 10;
            default_maxqp[0xe] = 0xc;
            default_rcofs[0] = 2;
            default_rcofs[1] = 0;
            default_rcofs[2] = 0;
            default_rcofs[3] = -2;
            default_rcofs[4] = -4;
            default_rcofs[5] = -6;
            default_rcofs[6] = -8;
            default_rcofs[7] = -8;
            default_rcofs[8] = -8;
            default_rcofs[9] = -10;
            default_rcofs[10] = -10;
            default_rcofs[0xb] = -0xc;
            default_rcofs[0xc] = -0xc;
            default_rcofs[0xd] = -0xc;
            default_rcofs[0xe] = -0xc;
            piVar1 = default_minqp;
            piVar3 = default_maxqp;
            piVar4 = ptDscCmdArgs->rcOffset;
            piVar6 = default_rcofs;
            do
            {
                piVar5 = piVar4 + 1;
                *piVar4 = *piVar6;
                piVar4[0xf] = *piVar1;
                piVar4[0x1e] = *piVar3;
                piVar1 = piVar1 + 1;
                piVar3 = piVar3 + 1;
                piVar4 = piVar5;
                piVar6 = piVar6 + 1;
            } while (piVar5 != ptDscCmdArgs->rcMinQp);
        }
    }
    else if ((uVar2 == 10) && (uIsYuv420 == 0))
    {
        ptDscCmdArgs->bitsPerComponent = 8;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->rcModelSize = 16000;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->initialFullnessOfs = 0x800;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->initialDelay = 0x111;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        ptDscCmdArgs->native422 = 1;
        ptDscCmdArgs->native420 = 0;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->secondLineBpgOfs = 7;
        ptDscCmdArgs->secondLineOfsAdj = 0x10;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->quantIncrLimit0 = 0xb;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->quantIncrLimit1 = 0xb;
        ptDscCmdArgs->flatnessMinQp = 3;
        ptDscCmdArgs->flatnessMaxQp = 0xc;
        ptDscCmdArgs->flatnessDetThresh = 2;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        default_minqp[0] = 0;
        default_minqp[1] = 0;
        default_minqp[2] = 0;
        default_minqp[3] = 0;
        default_minqp[4] = 1;
        default_minqp[5] = 1;
        default_minqp[6] = 1;
        default_minqp[7] = 2;
        default_minqp[8] = 2;
        default_minqp[9] = 3;
        default_minqp[10] = 4;
        default_minqp[0xb] = 4;
        default_minqp[0xc] = 5;
        default_minqp[0xd] = 7;
        default_minqp[0xe] = 8;
        default_maxqp[0] = 0;
        default_maxqp[1] = 1;
        default_maxqp[2] = 1;
        default_maxqp[3] = 2;
        default_maxqp[4] = 2;
        default_maxqp[5] = 3;
        default_maxqp[6] = 3;
        default_maxqp[7] = 4;
        default_maxqp[8] = 5;
        default_maxqp[9] = 5;
        default_maxqp[10] = 6;
        default_maxqp[0xb] = 7;
        default_maxqp[0xc] = 7;
        default_maxqp[0xd] = 8;
        default_maxqp[0xe] = 9;
        default_rcofs[0] = 10;
        default_rcofs[1] = 8;
        default_rcofs[2] = 6;
        default_rcofs[3] = 4;
        default_rcofs[4] = 2;
        default_rcofs[5] = 0;
        default_rcofs[6] = -2;
        default_rcofs[7] = -4;
        default_rcofs[8] = -6;
        default_rcofs[9] = -8;
        default_rcofs[10] = -10;
        default_rcofs[0xb] = -10;
        default_rcofs[0xc] = -0xc;
        default_rcofs[0xd] = -0xc;
        default_rcofs[0xe] = -0xc;
        piVar1 = default_rcofs;
        piVar3 = default_minqp;
        piVar4 = default_maxqp;
        piVar6 = ptDscCmdArgs->rcOffset;
        do
        {
            piVar5 = piVar6 + 1;
            *piVar6 = *piVar1;
            piVar6[0xf] = *piVar3;
            piVar6[0x1e] = *piVar4;
            piVar1 = piVar1 + 1;
            piVar3 = piVar3 + 1;
            piVar4 = piVar4 + 1;
            piVar6 = piVar5;
        } while (piVar5 != ptDscCmdArgs->rcMinQp);
    }
}

void set_defaults(dsc_cmd_args_t *ptDscCmdArgs, u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420)
{
    u8 uVar1;
    int *piVar2;
    int *piVar3;
    int *piVar4;
    int iVar5;
    u32 a;
    int *piVar6;
    u64 uVar7;
    int default_threshold[14];
    int default_rcofs[15];
    int default_minqp[15];
    int default_maxqp[15];

    default_rcofs[0] = 2;
    default_rcofs[1] = 0;
    default_rcofs[2] = 0;
    default_rcofs[3] = -2;
    default_rcofs[4] = -4;
    default_rcofs[5] = -6;
    default_rcofs[6] = -8;
    default_rcofs[7] = -8;
    default_rcofs[8] = -8;
    default_rcofs[9] = -10;
    default_rcofs[10] = -10;
    default_rcofs[0xb] = -0xc;
    default_rcofs[0xc] = -0xc;
    default_rcofs[0xd] = -0xc;
    default_rcofs[0xe] = -0xc;
    default_minqp[0] = 0;
    default_minqp[1] = 0;
    default_minqp[2] = 1;
    default_minqp[3] = 1;
    default_minqp[4] = 3;
    default_minqp[5] = 3;
    default_minqp[6] = 3;
    default_minqp[7] = 3;
    default_minqp[8] = 3;
    default_minqp[9] = 3;
    default_minqp[10] = 5;
    default_minqp[0xb] = 5;
    default_minqp[0xc] = 5;
    default_minqp[0xd] = 7;
    default_minqp[0xe] = 0xd;
    default_maxqp[0] = 4;
    default_maxqp[1] = 4;
    default_maxqp[2] = 5;
    default_maxqp[3] = 6;
    default_maxqp[4] = 7;
    default_maxqp[5] = 7;
    default_maxqp[6] = 7;
    default_maxqp[7] = 8;
    default_maxqp[8] = 9;
    default_maxqp[9] = 10;
    default_maxqp[10] = 0xb;
    default_maxqp[0xb] = 0xc;
    default_maxqp[0xc] = 0xd;
    default_maxqp[0xd] = 0xd;
    default_maxqp[0xe] = 0xf;
    default_threshold[0] = 0x380;
    default_threshold[1] = 0x700;
    default_threshold[2] = 0xa80;
    default_threshold[3] = 0xe00;
    default_threshold[4] = 0x1180;
    default_threshold[5] = 0x1500;
    default_threshold[6] = 0x1880;
    default_threshold[7] = 0x1a40;
    default_threshold[8] = 0x1c00;
    default_threshold[9] = 0x1dc0;
    default_threshold[10] = 0x1e40;
    default_threshold[0xb] = 0x1ec0;
    ptDscCmdArgs->rcModelSize = 0x2000;
    iVar5 = 0;
    ptDscCmdArgs->simple422 = 0;
    default_threshold[0xc] = 8000;
    default_threshold[0xd] = 0x1f80;
    ptDscCmdArgs->bitsPerComponent = 8;
    ptDscCmdArgs->enable422 = 0;
    ptDscCmdArgs->initialFullnessOfs = 0x1800;
    ptDscCmdArgs->bitsPerPixel = (int)(((u64)uBpp * 2) / 10);
    ptDscCmdArgs->bpEnable = 1;
    ptDscCmdArgs->initialDelay = 0xaa;
    ptDscCmdArgs->useYuvInput = 1;
    ptDscCmdArgs->function = 1;
    ptDscCmdArgs->dpxWDatumOrder = 0;
    ptDscCmdArgs->dpxWForcePacking = 1;
    ptDscCmdArgs->lineBufferBpc = 8;
    ptDscCmdArgs->native420 = (u32)(uIsYuv420 != 0);
    ptDscCmdArgs->dscVersionMinor = 2;
    ptDscCmdArgs->native422 = (u32)(uIsYuv420 == 0);
    ptDscCmdArgs->tgtOffsetHi = 3;
    ptDscCmdArgs->tgtOffsetLo = 3;
    ptDscCmdArgs->flatnessMinQp = 3;
    ptDscCmdArgs->flatnessMaxQp = 0xc;
    ptDscCmdArgs->flatnessDetThresh = 2;
    ptDscCmdArgs->firstLineBpgOfs = -1;
    ptDscCmdArgs->sliceWidth = (u32)uWidth;
    ptDscCmdArgs->sliceHeight = (u32)uHeight;
    ptDscCmdArgs->rbSwap = 0;
    ptDscCmdArgs->rbSwapOut = 0;
    ptDscCmdArgs->dpxRForceBe = 0;
    ptDscCmdArgs->dpxRDatumOrder = 0;
    ptDscCmdArgs->dpxRPadEnds = 0;
    ptDscCmdArgs->dpxWPadEnds = 0;
    ptDscCmdArgs->enableVbr = 0;
    ptDscCmdArgs->secondLineBpgOfs = 0;
    ptDscCmdArgs->secondLineOfsAdj = 0;
    ptDscCmdArgs->rcEdgeFactor = 6;
    ptDscCmdArgs->quantIncrLimit0 = 0xb;
    ptDscCmdArgs->quantIncrLimit1 = 0xb;
    ptDscCmdArgs->fullIchErrPrecision = 0;
    ptDscCmdArgs->muxWordSize = 0;
    ptDscCmdArgs->picWidth = (u32)uWidth;
    ptDscCmdArgs->picHeight = (u32)uHeight;
    piVar2 = default_minqp;
    piVar3 = default_rcofs;
    piVar4 = ptDscCmdArgs->rcOffset;
    piVar6 = default_maxqp;
    do
    {
        *piVar4 = *piVar3;
        piVar4[0xf] = *piVar2;
        piVar4[0x1e] = *piVar6;
        if (iVar5 != 0xe)
            piVar4[0x2d] = default_threshold[iVar5];
        iVar5 = iVar5 + 1;
        piVar2 = piVar2 + 1;
        piVar3 = piVar3 + 1;
        piVar4 = piVar4 + 1;
        piVar6 = piVar6 + 1;
    } while (iVar5 != 0xf);
    uVar1 = _IspHalLogFlagEnabled(0x800);
    if (uVar1 == 0)
        set_defaults_iq_tunning(ptDscCmdArgs,uBpp,uIsYuv420);
    a = (u32)(uWidth >> 1);
    uVar7 = (((u64)((u32)(a) % (u32)(3)) << 32) | ((u32)(a) / (u32)(3)));
    if ((((short)(uVar7 >> 0x20) != 0) && ((int)a <= ptDscCmdArgs->initialDelay)) && (ptDscCmdArgs->initialDelay <= (int)(a + 3)))
        ptDscCmdArgs->initialDelay = a + 4;
}

void init_dsc(u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420)
{
    u32 uVar1;
    u32 uVar2;
    char *pcVar3;
    int iVar4;
    int iVar5;
    u32 uVar6;
    dsc_cfg_t *pdVar7;
    int *piVar8;
    MI_BOOL bVar9;
    u8 pps[128];

    uVar6 = (u32)uHeight;
    uVar2 = (u32)uWidth;
    CamOsMemset(&g_tDscCmdArgs,0,400);
    set_defaults(&g_tDscCmdArgs,uWidth,uHeight,uBpp,uIsYuv420);
    CamOsMemset(&g_tDscCodec,0,0x1a8);
    CamOsMemset(pps,0,0x80);
    g_tDscCodec.native_422 = g_tDscCmdArgs.native422;
    g_tDscCodec.native_420 = g_tDscCmdArgs.native420;
    if (1 < (u32)g_tDscCmdArgs.function)
    {
        g_tDscCodec.native_422 = g_tDscCmdArgs.native422;
        g_tDscCodec.native_420 = g_tDscCmdArgs.native420;
        return;
    }
    g_tDscCodec.dsc_version_minor = g_tDscCmdArgs.dscVersionMinor;
    if (g_tDscCmdArgs.dscVersionMinor == 1)
        g_tDscCmdArgs.secondLineOfsAdj = 0;
    g_tDscCodec.full_ich_err_precision = g_tDscCmdArgs.fullIchErrPrecision;
    if (((g_tDscCmdArgs.dscVersionMinor == 1) && (g_tDscCmdArgs.fullIchErrPrecision != 0)) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        CamOsPrintf("ERROR: Alternate ICH selection only supported in DSC 1.2 mode\n");
    g_tDscCodec.rcb_bits = 0;
    g_tDscCodec.second_line_ofs_adj = g_tDscCmdArgs.secondLineOfsAdj;
    g_tDscCodec.simple_422 = g_tDscCmdArgs.simple422;
    g_tDscCodec.linebuf_depth = g_tDscCmdArgs.lineBufferBpc;
    g_tDscCodec.bits_per_component = g_tDscCmdArgs.bitsPerComponent;
    g_tDscCodec.pic_width = uVar2;
    g_tDscCodec.pic_height = uVar6;
    if (g_tDscCmdArgs.dscVersionMinor == 1)
    {
        if ((((g_tDscCmdArgs.bitsPerComponent & 0xfffffffdU) != 8) && (g_tDscCmdArgs.bitsPerComponent != 0xc)) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
        {
            pcVar3 = "bits_per_component must be either 8, 10, or 12\n";
        LAB_6001e4ce:
            CamOsPrintf(pcVar3);
        }
    }
    else if (((8 < g_tDscCmdArgs.bitsPerComponent - 8U) || (-1 < (int)((0x155U >> ((g_tDscCmdArgs.bitsPerComponent - 8U) & 0xff)) << 0x1f))) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
    {
        pcVar3 = "bits_per_component must be either 8, 10, 12, 14, or 16\n";
        goto LAB_6001e4ce;
    }
    iVar5 = (g_tDscCodec.bits_per_component + -8) * 2;
    g_tDscCodec.very_flat_qp = iVar5 + 1;
    g_tDscCodec.somewhat_flat_qp_thresh = iVar5 + 7;
    g_tDscCodec.somewhat_flat_qp_delta = 4;
    if (g_tDscCmdArgs.muxWordSize == 0)
    {
        if (g_tDscCodec.bits_per_component < 0xb)
        {
            g_tDscCmdArgs.muxWordSize = 0x30;
        }
        else
            g_tDscCmdArgs.muxWordSize = 0x40;
    }
    iVar5 = 0;
    g_tDscCodec.mux_word_size = g_tDscCmdArgs.muxWordSize;
    pdVar7 = &g_tDscCodec;
    g_tDscCodec.convert_rgb = (int)(g_tDscCmdArgs.useYuvInput == 0);
    g_tDscCodec.rc_tgt_offset_hi = g_tDscCmdArgs.tgtOffsetHi;
    g_tDscCodec.rc_tgt_offset_lo = g_tDscCmdArgs.tgtOffsetLo;
    g_tDscCodec.bits_per_pixel = g_tDscCmdArgs.bitsPerPixel << 4;
    g_tDscCodec.rc_edge_factor = g_tDscCmdArgs.rcEdgeFactor;
    g_tDscCodec.rc_quant_incr_limit1 = g_tDscCmdArgs.quantIncrLimit1;
    g_tDscCodec.rc_quant_incr_limit0 = g_tDscCmdArgs.quantIncrLimit0;
    piVar8 = g_tDscCmdArgs.rcOffset;
    do
    {
        pdVar7->rc_range_parameters[0].range_bpg_offset = *piVar8;
        iVar4 = piVar8[0x1e];
        bVar9 = g_tDscCmdArgs.dscVersionMinor == 1;
        pdVar7->rc_range_parameters[0].range_max_qp = iVar4;
        if ((((bVar9) && (g_tDscCmdArgs.useYuvInput == 1)) && ((g_tDscCmdArgs.bitsPerComponent + -2) * 2 < iVar4)) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
            CamOsPrintf("ERROR: In DSC 1.1 mode with YCbCr, the max QP for range %d must be less than %d\n" ,iVar5,(g_tDscCmdArgs.bitsPerComponent + -2) * 2);
        pdVar7->rc_range_parameters[0].range_min_qp = piVar8[0xf];
        if (((iVar5 != 0xe) && (uVar2 = piVar8[0x2d], g_tDscCodec.rc_buf_thresh[iVar5] = uVar2, (uVar2 & 0x3f) != 0)) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
            CamOsPrintf("All rc_buf_thresh must be evenly divisible by 64");
        iVar5 = iVar5 + 1;
        pdVar7 = (dsc_cfg_t *)&pdVar7->convert_rgb;
        piVar8 = piVar8 + 1;
    } while (iVar5 != 0xf);
    g_tDscCodec.xstart = 0;
    g_tDscCodec.ystart = 0;
    g_tDscCodec.initial_xmit_delay = g_tDscCmdArgs.initialDelay;
    g_tDscCodec.flatness_min_qp = g_tDscCmdArgs.flatnessMinQp;
    g_tDscCodec.block_pred_enable = g_tDscCmdArgs.bpEnable;
    g_tDscCodec.flatness_max_qp = g_tDscCmdArgs.flatnessMaxQp;
    g_tDscCodec.rc_model_size = g_tDscCmdArgs.rcModelSize;
    g_tDscCodec.initial_offset = g_tDscCmdArgs.initialFullnessOfs;
    g_tDscCodec.flatness_det_thresh = g_tDscCmdArgs.flatnessDetThresh;
    if ((g_tDscCmdArgs.rcModelSize <= g_tDscCmdArgs.initialFullnessOfs) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1e) < 0))
        CamOsPrintf("INITIAL_OFFSET must be less than RC_MODEL_SIZE\n");
    g_tDscCodec.initial_scale_value = ((int)(g_tDscCodec.rc_model_size << 3) / (int)(g_tDscCodec.rc_model_size - g_tDscCodec.initial_offset));
    g_tDscCodec.vbr_enable = g_tDscCmdArgs.enableVbr;
    if (g_tDscCodec.native_422 == 0)
    {
        iVar5 = 3;
    }
    else
        iVar5 = 4;
    g_tDscCodec.slice_width = g_tDscCmdArgs.sliceWidth;
    if (g_tDscCmdArgs.sliceWidth == 0)
        g_tDscCodec.slice_width = g_tDscCodec.pic_width;
    if (g_tDscCmdArgs.sliceHeight == 0)
    {
        while (g_tDscCodec.slice_height = uVar6, uVar6 != 0)
        {
            iVar4 = compute_rc_parameters(&g_tDscCmdArgs,&g_tDscCodec,3,iVar5);
            if (iVar4 == 0)
                goto LAB_6001e65e;
            uVar6 = (int)(uVar6 + 1) >> 1;
            if (g_tDscCmdArgs.native420 != 0)
                uVar6 = (uVar6 + 1) & 0xfffffffe;
        }
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            goto LAB_6001e65e;
        pcVar3 = "Could not find valid PPS for any slice height.";
    }
    else
    {
        g_tDscCodec.slice_height = g_tDscCmdArgs.sliceHeight;
        iVar5 = compute_rc_parameters(&g_tDscCmdArgs,&g_tDscCodec,3,iVar5);
        if ((iVar5 == 0) || (uVar2 = IspLogGetEn(), -1 < (int)(uVar2 << 0x1e)))
            goto LAB_6001e65e;
        pcVar3 = "One or more PPS parameters exceeded their allowed bit depth.";
    }
    CamOsPrintf(pcVar3);
LAB_6001e65e:
    if (g_tDscCmdArgs.function == 1)
        write_pps(pps,&g_tDscCodec);
}

int HalIspDnrDscConfigPPS(HAL_ISP_HANDLE hnd, u32 dnr_engine, Isp3dnrCompressLevel_e dnr_comp_level, u16 u16Width, u16 u16Height)
{
    u8 uVar1;
    u16 uVar2;
    u16 uVar3;
    IspDNRBitDepth_e eBitDepth;
    volatile iford_reg_dsc_dec0 *pVirtBase;
    volatile iford_reg_dsc_enc0 *pVirtBase_00;
    IspHalHandle_t *handle = (void *)hnd;

    eBitDepth = ISP_TNR_ConvertBitDepth(dnr_comp_level);
    if (eBitDepth - eIspDNRBitDepth_dsc_0 < 5)
    {
        uVar2 = ISP_TNR_ConvertDscBpp(eBitDepth);
        uVar3 = ISP_TNR_ConvertYuvFmt(dnr_comp_level);
        init_dsc(u16Width,u16Height,uVar2,uVar3);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,4,(u16)g_tDscCodec.bits_per_pixel,0x3ff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,6,u16Height,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,8,u16Width,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,10,u16Height,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0xc,u16Width,0xffff);
        pVirtBase_00 = handle->isp_dsc_cfg[1].enc0_cfg;
        uVar3 = HalIspDscCalReqNum(dnr_comp_level,u16Width,u16Height,ISP_DSC_RetCase_ChunkSize);
        IspRegWM(handle,pVirtBase_00,0xe,uVar3,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,2,(u16)g_tDscCodec.bits_per_component,0xf);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,2,(u16)g_tDscCodec.linebuf_depth,0xf0);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,2,(u16)g_tDscCodec.block_pred_enable,0x100);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,2,(u16)g_tDscCodec.convert_rgb,0x200);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,2,(u16)g_tDscCodec.simple_422,0x400);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x24,(u16)g_tDscCodec.native_420,0x400);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x24,(u16)g_tDscCodec.native_422,0x800);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x10,(u16)g_tDscCodec.initial_xmit_delay,0x3ff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x12,(u16)g_tDscCodec.initial_dec_delay,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x14,(u16)g_tDscCodec.initial_scale_value,0x3f);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x16,(u16)g_tDscCodec.scale_increment_interval,0xffff) ;
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x18,(u16)g_tDscCodec.scale_decrement_interval,0xffff) ;
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,(u16)g_tDscCodec.first_line_bpg_ofs,0x1f);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1c,(u16)g_tDscCodec.nfl_bpg_offset,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1e,(u16)g_tDscCodec.slice_bpg_offset,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x20,(u16)g_tDscCodec.initial_offset,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x22,(u16)g_tDscCodec.final_offset,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x24,(u16)g_tDscCodec.flatness_min_qp,0x1f);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x24,(u16)g_tDscCodec.flatness_max_qp,0x3e0);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x26,(u16)g_tDscCodec.second_line_bpg_ofs,0x1f);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x28,(u16)g_tDscCodec.nsl_bpg_offset,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x2a,(u16)g_tDscCodec.second_line_ofs_adj,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x2c,(u16)g_tDscCodec.rc_model_size,0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x2e,(u16)g_tDscCodec.rc_edge_factor,0xf);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x2e,(u16)g_tDscCodec.rc_quant_incr_limit0,0x1f0);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x2e,(u16)g_tDscCodec.rc_quant_incr_limit1,0x3e00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x30,(u16)g_tDscCodec.rc_tgt_offset_hi,0xf);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x30,(u16)g_tDscCodec.rc_tgt_offset_lo,0xf0);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x32, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x32, (u16)((u32)(g_tDscCodec.rc_buf_thresh[1] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x34, (u16)((u32)(g_tDscCodec.rc_buf_thresh[2] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x34, (u16)((u32)(g_tDscCodec.rc_buf_thresh[3] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x36, (u16)((u32)(g_tDscCodec.rc_buf_thresh[4] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x36, (u16)((u32)(g_tDscCodec.rc_buf_thresh[5] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x38, (u16)((u32)(g_tDscCodec.rc_buf_thresh[6] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x38, (u16)((u32)(g_tDscCodec.rc_buf_thresh[7] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x3a, (u16)((u32)(g_tDscCodec.rc_buf_thresh[8] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x3a, (u16)((u32)(g_tDscCodec.rc_buf_thresh[9] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x3c, (u16)((u32)(g_tDscCodec.rc_buf_thresh[10] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x3c, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0xb] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x3e, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0xc] << 10) >> 0x10),0xff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x3e, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0xd] << 10) >> 0x10),0xff00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x40, ((u16)g_tDscCodec.rc_range_parameters[0].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x42, ((u16)g_tDscCodec.rc_range_parameters[1].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[1].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[1].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x44, ((u16)g_tDscCodec.rc_range_parameters[2].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[2].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[2].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x46, ((u16)g_tDscCodec.rc_range_parameters[3].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[3].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[3].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x48, ((u16)g_tDscCodec.rc_range_parameters[4].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[4].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[4].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x4a, ((u16)g_tDscCodec.rc_range_parameters[5].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[5].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[5].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x4c, ((u16)g_tDscCodec.rc_range_parameters[6].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[6].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[6].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x4e, ((u16)g_tDscCodec.rc_range_parameters[7].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[7].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[7].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x50, ((u16)g_tDscCodec.rc_range_parameters[8].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[8].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[8].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x52, ((u16)g_tDscCodec.rc_range_parameters[9].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[9].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[9].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x54, ((u16)g_tDscCodec.rc_range_parameters[10].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[10].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[10].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x56, ((u16)g_tDscCodec.rc_range_parameters[0xb].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xb].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xb].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x58, ((u16)g_tDscCodec.rc_range_parameters[0xc].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xc].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xc].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x5a, ((u16)g_tDscCodec.rc_range_parameters[0xd].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xd].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xd].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x5c, ((u16)g_tDscCodec.rc_range_parameters[0xe].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xe].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xe].range_max_qp & 0x1fU) << 6),0xffff);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,1,0xc00);
        IspRegWM(handle,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,0,0x1000);
        IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x80,1,1);
        uVar1 = _IspHalLogFlagEnabled(0x80);
        if (uVar1 != 0)
        {
            uVar3 = ISP_TNR_ConvertYuvFmt(dnr_comp_level);
            init_dsc(u16Width,u16Height,uVar2,uVar3);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,4,(u16)g_tDscCodec.bits_per_pixel,0x3ff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,6,u16Height,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,8,u16Width,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,10,u16Height,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0xc,u16Width,0xffff);
            pVirtBase = handle->isp_dsc_cfg[1].dec0_cfg;
            uVar2 = HalIspDscCalReqNum(dnr_comp_level,u16Width,u16Height,ISP_DSC_RetCase_ChunkSize);
            IspRegWM(handle,pVirtBase,0xe,uVar2,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,2,(u16)g_tDscCodec.bits_per_component,0xf);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,2,(u16)g_tDscCodec.linebuf_depth,0xf0);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,2,(u16)g_tDscCodec.block_pred_enable,0x100);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,2,(u16)g_tDscCodec.convert_rgb,0x200);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,2,(u16)g_tDscCodec.simple_422,0x400);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x24,(u16)g_tDscCodec.native_420,0x400);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x24,(u16)g_tDscCodec.native_422,0x800);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x10,(u16)g_tDscCodec.initial_xmit_delay,0x3ff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x12,(u16)g_tDscCodec.initial_dec_delay,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x14,(u16)g_tDscCodec.initial_scale_value,0x3f);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x16,(u16)g_tDscCodec.scale_increment_interval, 0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x18,(u16)g_tDscCodec.scale_decrement_interval, 0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x1a,(u16)g_tDscCodec.first_line_bpg_ofs,0x1f);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x1c,(u16)g_tDscCodec.nfl_bpg_offset,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x1e,(u16)g_tDscCodec.slice_bpg_offset,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x20,(u16)g_tDscCodec.initial_offset,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x22,(u16)g_tDscCodec.final_offset,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x24,(u16)g_tDscCodec.flatness_min_qp,0x1f);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x24,(u16)g_tDscCodec.flatness_max_qp,0x3e0);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x26,(u16)g_tDscCodec.second_line_bpg_ofs,0x1f);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x28,(u16)g_tDscCodec.nsl_bpg_offset,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x2a,(u16)g_tDscCodec.second_line_ofs_adj,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x2c,(u16)g_tDscCodec.rc_model_size,0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x2e,(u16)g_tDscCodec.rc_edge_factor,0xf);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x2e,(u16)g_tDscCodec.rc_quant_incr_limit0,0x1f0);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x2e,(u16)g_tDscCodec.rc_quant_incr_limit1,0x3e00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x30,(u16)g_tDscCodec.rc_tgt_offset_hi,0xf);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x30,(u16)g_tDscCodec.rc_tgt_offset_lo,0xf0);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x32, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x32, (u16)((u32)(g_tDscCodec.rc_buf_thresh[1] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x34, (u16)((u32)(g_tDscCodec.rc_buf_thresh[2] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x34, (u16)((u32)(g_tDscCodec.rc_buf_thresh[3] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x36, (u16)((u32)(g_tDscCodec.rc_buf_thresh[4] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x36, (u16)((u32)(g_tDscCodec.rc_buf_thresh[5] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x38, (u16)((u32)(g_tDscCodec.rc_buf_thresh[6] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x38, (u16)((u32)(g_tDscCodec.rc_buf_thresh[7] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x3a, (u16)((u32)(g_tDscCodec.rc_buf_thresh[8] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x3a, (u16)((u32)(g_tDscCodec.rc_buf_thresh[9] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x3c, (u16)((u32)(g_tDscCodec.rc_buf_thresh[10] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x3c, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0xb] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x3e, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0xc] << 10) >> 0x10),0xff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x3e, (u16)((u32)(g_tDscCodec.rc_buf_thresh[0xd] << 10) >> 0x10),0xff00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x40, ((u16)g_tDscCodec.rc_range_parameters[0].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x42, ((u16)g_tDscCodec.rc_range_parameters[1].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[1].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[1].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x44, ((u16)g_tDscCodec.rc_range_parameters[2].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[2].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[2].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x46, ((u16)g_tDscCodec.rc_range_parameters[3].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[3].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[3].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x48, ((u16)g_tDscCodec.rc_range_parameters[4].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[4].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[4].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x4a, ((u16)g_tDscCodec.rc_range_parameters[5].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[5].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[5].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x4c, ((u16)g_tDscCodec.rc_range_parameters[6].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[6].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[6].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x4e, ((u16)g_tDscCodec.rc_range_parameters[7].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[7].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[7].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x50, ((u16)g_tDscCodec.rc_range_parameters[8].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[8].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[8].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x52, ((u16)g_tDscCodec.rc_range_parameters[9].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[9].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[9].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x54, ((u16)g_tDscCodec.rc_range_parameters[10].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[10].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[10].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x56, ((u16)g_tDscCodec.rc_range_parameters[0xb].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xb].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xb].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x58, ((u16)g_tDscCodec.rc_range_parameters[0xc].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xc].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xc].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x5a, ((u16)g_tDscCodec.rc_range_parameters[0xd].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xd].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xd].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x5c, ((u16)g_tDscCodec.rc_range_parameters[0xe].range_bpg_offset & 0x3f) | (u16)(g_tDscCodec.rc_range_parameters[0xe].range_min_qp << 0xb) | (u16)((g_tDscCodec.rc_range_parameters[0xe].range_max_qp & 0x1fU) << 6),0xffff);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x1a,1,0xc00);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x1a,0,0x1000);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x80,0,1);
            IspRegWM(handle,handle->isp_dsc_cfg[1].dec0_cfg,0x80,0,2);
            IspRegWM(handle,handle->isp_dsc_cfg[1].enc1_cfg,0,1,1);
            IspRegWM(handle,handle->isp_dsc_cfg[1].enc1_cfg,0x20,1,1);
        }
    }
    return 0;
}

int HalIspTnrRingGetResetFlag(HAL_ISP_HANDLE hnd, MS_BOOL *bReset)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 uVar1;
    int iVar4;
    u16 uVar2;
    MI_BOOL bVar3;

    uVar1 = *(volatile u16 *)((volatile u8 *)handle->isp_dsc_cfg[1].enc1_cfg + 0x1cc);
    uVar2 = uVar1 & 1;
    bVar3 = (uVar1 & 1) == 0;
    if (bVar3)
    {
        *bReset = (MS_BOOL)uVar2;
    }
    else
    {
        *bReset = 1;
        iVar4 = *(int *)((int)hnd + 0x1d8);
        uVar2 = *(u16 *)(iVar4 + 0x1cc) & 0xfffe;
    }
    if (!bVar3)
        *(u16 *)(iVar4 + 0x1cc) = uVar2;
    return 0;
}

int HalIspTnrEngineConfig(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 uVar1;
    IspDNRBitDepth_e IVar2;
    int iVar3;

    IVar2 = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (IVar2 == eIspDNRBitDepth_6)
    {
        iVar3 = 1;
    }
    else if (IVar2 - eIspDNRBitDepth_dsc_0 < 5)
    {
        iVar3 = 2;
    }
    else
        iVar3 = 0;
    IspRegWM(hnd,handle->isp_tnr_cfg,0,(u16)(iVar3 != 0),2);
    IspRegWM(hnd,handle->isp_tnr_cfg,0,(u16)(iVar3 != 0),4);
    uVar1 = ISP_TNR_ConvertYuvFmt(eDnrCompressLevel);
    IspRegWM(hnd,handle->isp_tnr_cfg,0,(u16)(uVar1 != 0),0x10);
    IspRegWM(hnd,handle->isp_tnr_cfg,0,1,0x20);
    IspRegWM(hnd,handle->isp_tnr_cfg,0x30,1,0x8000);
    IspRegWM(hnd,handle->isp_dsc_cfg[1].enc0_cfg,0x5e,1,1);
    IspRegWM(hnd,handle->isp_dsc_cfg[1].enc0_cfg,0x26,1,0x60);
    IspRegWM(hnd,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,1,0x40);
    IspRegWM(hnd,handle->isp_dsc_cfg[1].enc0_cfg,0x1a,1,0x100);
    return 0;
}

int HalIspRotConfig(HAL_ISP_HANDLE hnd, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t)
{
    u16 uVar1;
    u8 uVar2;
    MS_BOOL MVar3;
    u32 uVar4;
    char *p0;
    volatile iford_reg_isp_rot *piVar5;
    u16 uVar6;
    u32 uVar7;
    IspRotationType_e IVar8;
    u16 uVar9;
    u64 u64Addr;
    IspHalHandle_t *handle = (void *)hnd;

    if (handle == NULL)
        return -1;
    u64Addr = (ptIspRotParam_t->u32RotBaseAddr + 0xff) & ~0xffULL;
    uVar2 = _IspHalLogFlagEnabled(1);
    if ((uVar2 != 0) && (uVar4 = IspLogGetEn(), (int)(uVar4 << 0x1f) < 0))
        CamOsPrintf("[%s] RotFrameCnt=%d\n","HalIspRotConfig",ptIspRotParam_t->u32RotFrameCount);
    if ((ptIspRotParam_t->eRotType != eIspRotationType_0) && ((int)(ptIspRotParam_t->u32RotAction << 0x1f) < 0))
    {
        HalIspRotationSwReset(handle,1);
        HalIspRotationSwReset(handle,0);
    }
    IVar8 = ptIspRotParam_t->eRotType;
    MVar3 = _HalIspRotIsFlipType(IVar8);
    piVar5 = handle->isp_rot_cfg;
    if (MVar3 != 0)
    {
        IspRegWM(handle, handle->isp_rot_cfg, 8, (u16)(u64Addr >> 4), 0xffff);
        IspRegWM(handle, handle->isp_rot_cfg, 0xa, (u64Addr >> 20) > 0xffff ? 0xffff : (u16)(u64Addr >> 20), 0xffff);
        if (_IspHalLogFlagEnabled(1) && (IspLogGetEn() & 1))
            CamOsPrintf("[%s] Flip Adr00=0x%x\n", __FUNCTION__, u64Addr >> 4);
    }
    else if (_HalIspRotIsRotType(IVar8))
    {
        IspRegWM(handle, handle->isp_rot_cfg, 8, (u16)(u64Addr >> 4), 0xffff);
        IspRegWM(handle, handle->isp_rot_cfg, 0xa, (u64Addr >> 20) > 0xffff ? 0xffff : (u16)(u64Addr >> 20), 0xffff);
        if (_IspHalLogFlagEnabled(1) && (IspLogGetEn() & 1))
            CamOsPrintf("[%s] Rot Adr00=0x%x ", __FUNCTION__, u64Addr >> 4);
        u64Addr += ptIspRotParam_t->u32RetAddr00Size;
        IspRegWM(handle, handle->isp_rot_cfg, 0xc, (u16)(u64Addr >> 4), 0xffff);
        IspRegWM(handle, handle->isp_rot_cfg, 0xe, (u64Addr >> 20) > 0xffff ? 0xffff : (u16)(u64Addr >> 20), 0xffff);
        if (_IspHalLogFlagEnabled(1) && (IspLogGetEn() & 1))
            CamOsPrintf("Rot Adr01=0x%x ", u64Addr >> 4);
        u64Addr += ptIspRotParam_t->u32RetAddr01Size;
        IspRegWM(handle, handle->isp_rot_cfg, 0x10, (u16)(u64Addr >> 4), 0xffff);
        IspRegWM(handle, handle->isp_rot_cfg, 0x12, (u64Addr >> 20) > 0xffff ? 0xffff : (u16)(u64Addr >> 20), 0xffff);
        if (_IspHalLogFlagEnabled(1) && (IspLogGetEn() & 1))
            CamOsPrintf("Rot Adr10=0x%x ", u64Addr >> 4);
        u64Addr += ptIspRotParam_t->u32RetAddr10Size;
        IspRegWM(handle, handle->isp_rot_cfg, 0x14, (u16)(u64Addr >> 4), 0xffff);
        IspRegWM(handle, handle->isp_rot_cfg, 0x16, (u64Addr >> 20) > 0xffff ? 0xffff : (u16)(u64Addr >> 20), 0xffff);
        if (_IspHalLogFlagEnabled(1) && (IspLogGetEn() & 1))
            CamOsPrintf("Rot Adr11=0x%x\n", u64Addr >> 4);
    }
    IVar8 = ptIspRotParam_t->eRotType;
    MVar3 = _HalIspRotIsFlipType(IVar8);
    piVar5 = handle->isp_rot_cfg;
    if (MVar3 != 0)
    {
        if (ptIspRotParam_t->u16FrameWidth < 0x208)
        {
            uVar9 = 0x10;
        }
        else
            uVar9 = ptIspRotParam_t->u16FrameWidth / 0x14 - 10;
        if (g_u32IspHalRotHblk != 0)
            uVar9 = (u16)g_u32IspHalRotHblk;
        IspRegWM(handle,piVar5,0x46,uVar9,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,2,0,0x10);
        IspRegWM(handle,handle->isp_rot_cfg,0x38,ptIspRotParam_t->u16RetMiuRdCnt,0x3ff);
        IspRegWM(handle,handle->isp_rot_cfg,4,ptIspRotParam_t->u16RetWidth0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x18,ptIspRotParam_t->u16RetPitch00,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x1a,ptIspRotParam_t->u16RetExtra0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x1c,0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x1e,0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,2,(u16)ptIspRotParam_t->u32RotFrameCount & 1,1);
        IspRegWM(handle,handle->isp_rot_cfg,2,(u16)ptIspRotParam_t->u32RotFrameCount & 1,2);
        uVar2 = _IspHalLogFlagEnabled(1);
        if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
            CamOsPrintf("[Flip Slice=%d, MiuRdCnt=%d, Width=%d, Pitch=%d, Id_w=Id_r=%d]\n",0, (u32)ptIspRotParam_t->u16RetMiuRdCnt,(u32)ptIspRotParam_t->u16RetWidth0, (u32)ptIspRotParam_t->u16RetPitch00,ptIspRotParam_t->u32RotFrameCount & 1);
        goto LAB_6002049c;
    }
    MVar3 = _HalIspRotIsRotType(IVar8);
    if (MVar3 == 0)
    {
        if (ptIspRotParam_t->u16FrameWidth < 0x208)
        {
            uVar9 = 0x10;
        }
        else
            uVar9 = ptIspRotParam_t->u16FrameWidth / 0x14 - 10;
        if (g_u32IspHalRotHblk != 0)
            uVar9 = (u16)g_u32IspHalRotHblk;
        uVar6 = 0x46;
    }
    else
    {
        if (ptIspRotParam_t->u16FrameHeight < 0x208)
        {
            uVar9 = 0x10;
        }
        else
            uVar9 = ptIspRotParam_t->u16FrameHeight / 0x14 - 10;
        if (g_u32IspHalRotHblk != 0)
            uVar9 = (u16)g_u32IspHalRotHblk;
        IspRegWM(handle,piVar5,0x46,uVar9,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,2,ptIspRotParam_t->u16RetSliceNumM1,0x10);
        IspRegWM(handle,handle->isp_rot_cfg,0x38,ptIspRotParam_t->u16RetMiuRdCnt,0x3ff);
        IspRegWM(handle,handle->isp_rot_cfg,4,ptIspRotParam_t->u16RetWidth0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x18,ptIspRotParam_t->u16RetPitch00,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x20,ptIspRotParam_t->u16RetPitch01,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x1a,ptIspRotParam_t->u16RetExtra0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x22,ptIspRotParam_t->u16RetExtra0,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,6,ptIspRotParam_t->u16RetWidth1,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x28,ptIspRotParam_t->u16RetPitch10,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x30,ptIspRotParam_t->u16RetPitch11,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x2a,ptIspRotParam_t->u16RetExtra1,0xffff);
        IspRegWM(handle,handle->isp_rot_cfg,0x32,ptIspRotParam_t->u16RetExtra1,0xffff);
        uVar2 = _IspHalLogFlagEnabled(1);
        if (uVar2 != 0)
        {
            uVar7 = IspLogGetEn();
            if ((int)(uVar7 << 0x1f) < 0)
                CamOsPrintf("[ROT Slice=%d, MiuRdCnt=%d]\n",(u32)ptIspRotParam_t->u16RetSliceNumM1, (u32)ptIspRotParam_t->u16RetMiuRdCnt);
            uVar2 = _IspHalLogFlagEnabled(1);
            if (uVar2 != 0)
            {
                uVar7 = IspLogGetEn();
                if ((int)(uVar7 << 0x1f) < 0)
                    CamOsPrintf("[%d, %d, %d, %d, %d]\n",(u32)ptIspRotParam_t->u16RetWidth0, (u32)ptIspRotParam_t->u16RetPitch00,(u32)ptIspRotParam_t->u16RetPitch01, (u32)ptIspRotParam_t->u16RetExtra0,(u32)ptIspRotParam_t->u16RetExtra0);
                uVar2 = _IspHalLogFlagEnabled(1);
                if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
                    CamOsPrintf("[%d, %d, %d, %d, %d]\n",(u32)ptIspRotParam_t->u16RetWidth1, (u32)ptIspRotParam_t->u16RetPitch10,(u32)ptIspRotParam_t->u16RetPitch11, (u32)ptIspRotParam_t->u16RetExtra1,(u32)ptIspRotParam_t->u16RetExtra1);
            }
        }
        if (ptIspRotParam_t->u16RetIsPingPong == 0)
        {
            IspRegWM(handle,handle->isp_rot_cfg,2,(u16)ptIspRotParam_t->u32RotFrameCount & 1,1);
            IspRegWM(handle,handle->isp_rot_cfg,2,(u16)ptIspRotParam_t->u32RotFrameCount & 1,2);
            uVar2 = _IspHalLogFlagEnabled(1);
            if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
            {
                uVar7 = ptIspRotParam_t->u32RotFrameCount & 1;
                CamOsPrintf("[Id_w=%d, Id_r=%d]\n",uVar7,uVar7);
            }
            IspRegWM(handle,handle->isp_rot_cfg,0x1e,ptIspRotParam_t->u16_reg_rot_ofs_w_00,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x26,ptIspRotParam_t->u16_reg_rot_ofs_w_01,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x2e,ptIspRotParam_t->u16_reg_rot_ofs_w_10,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x36,ptIspRotParam_t->u16_reg_rot_ofs_w_11,0xffff);
            uVar2 = _IspHalLogFlagEnabled(1);
            if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
                CamOsPrintf("[R=%d, %d, %d, %d]\n",(u32)ptIspRotParam_t->u16_reg_rot_ofs_w_00, (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_01, (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_10, (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_11);
            uVar7 = (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_00 + (u32)ptIspRotParam_t->u16RetWidth0;
            uVar9 = (u16)uVar7;
            if (ptIspRotParam_t->u16RetPitch00 <= uVar7)
                uVar9 = uVar9 - ptIspRotParam_t->u16RetPitch00;
            uVar7 = (u32)ptIspRotParam_t->u16RetWidth0 + (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_01;
            ptIspRotParam_t->u16_reg_rot_ofs_w_00 = uVar9;
            uVar6 = (u16)uVar7;
            if (ptIspRotParam_t->u16RetPitch01 <= uVar7)
                uVar6 = uVar6 - ptIspRotParam_t->u16RetPitch01;
            uVar7 = (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_10 + (u32)ptIspRotParam_t->u16RetWidth1;
            ptIspRotParam_t->u16_reg_rot_ofs_w_01 = uVar6;
            uVar6 = (u16)uVar7;
            if (ptIspRotParam_t->u16RetPitch10 <= uVar7)
                uVar6 = uVar6 - ptIspRotParam_t->u16RetPitch10;
            ptIspRotParam_t->u16_reg_rot_ofs_w_10 = uVar6;
            uVar7 = (u32)ptIspRotParam_t->u16RetWidth1 + (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_11;
            uVar6 = (u16)uVar7;
            if (ptIspRotParam_t->u16RetPitch11 <= uVar7)
                uVar6 = uVar6 - ptIspRotParam_t->u16RetPitch11;
            ptIspRotParam_t->u16_reg_rot_ofs_w_11 = uVar6;
            IspRegWM(handle,handle->isp_rot_cfg,0x1c,uVar9,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x24,ptIspRotParam_t->u16_reg_rot_ofs_w_01,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x2c,ptIspRotParam_t->u16_reg_rot_ofs_w_10,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x34,ptIspRotParam_t->u16_reg_rot_ofs_w_11,0xffff);
            uVar2 = _IspHalLogFlagEnabled(1);
            if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
                CamOsPrintf("[W=%d, %d, %d, %d]\n",(u32)ptIspRotParam_t->u16_reg_rot_ofs_w_00, (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_01, (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_10, (u32)ptIspRotParam_t->u16_reg_rot_ofs_w_11);
            goto LAB_6002049c;
        }
        IspRegWM(handle,handle->isp_rot_cfg,2,0,1);
        IspRegWM(handle,handle->isp_rot_cfg,2,1,2);
        uVar2 = _IspHalLogFlagEnabled(1);
        if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
            CamOsPrintf("[Id_w=0, Id_r=1]\n");
        if ((ptIspRotParam_t->u32RotFrameCount & 1) == 0)
        {
            IspRegWM(handle,handle->isp_rot_cfg,0x1c,ptIspRotParam_t->u16RetWidth0,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x1e,0,0xffff);
            uVar2 = _IspHalLogFlagEnabled(1);
            if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
            {
                uVar1 = ptIspRotParam_t->u16RetWidth0;
                p0 = "[ofs_w_00=%d, ofs_r_00=0]\n";
                goto LAB_6002088a;
            }
        }
        else
        {
            IspRegWM(handle,handle->isp_rot_cfg,0x1c,0,0xffff);
            IspRegWM(handle,handle->isp_rot_cfg,0x1e,ptIspRotParam_t->u16RetWidth0,0xffff);
            uVar2 = _IspHalLogFlagEnabled(1);
            if ((uVar2 != 0) && (uVar7 = IspLogGetEn(), (int)(uVar7 << 0x1f) < 0))
            {
                uVar1 = ptIspRotParam_t->u16RetWidth0;
                p0 = "[ofs_w_00=0, ofs_r_00=%d]\n";
            LAB_6002088a:
                CamOsPrintf(p0,(u32)uVar1);
            }
        }
        uVar9 = ptIspRotParam_t->u16RetPitch00 - ptIspRotParam_t->u16RetWidth0;
        uVar6 = 0x1a;
        piVar5 = handle->isp_rot_cfg;
    }
    IspRegWM(handle,piVar5,uVar6,uVar9,0xffff);
LAB_6002049c:
    if ((ptIspRotParam_t->u32RotAction & 2) == 0)
    {
        if (ptIspRotParam_t->u16RetIsPingPong == 0)
        {
            uVar9 = 1;
        }
        else
            uVar9 = 3;
    }
    else
    {
        uVar9 = 0;
        if (ptIspRotParam_t->u16RetIsPingPong != 0)
            uVar9 = 2;
    }
    IspRegWM(handle,handle->isp_rot_cfg,2,uVar9,0x60);
    ptIspRotParam_t->u32RotFrameCount = ptIspRotParam_t->u32RotFrameCount + 1;
    return 0;
}

int HalIspSetRdmaFenceID(HAL_ISP_HANDLE hnd, IspDmaId_e id, u16 nFenceID)
{
    u16 uVar1;

    uVar1 = HalIspGetRdmaFenceID(hnd,id);
    IspRegWM(hnd,*(void **)((int)hnd + ((id >> 2) * 10 + (id & E_ISP_DMA_PIPE3) + 0x6c) * 4),0x1a, nFenceID,0xffff);
    return (u32)uVar1;
}

int HalIspAwbStatisticSrcConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel, RECT_t *ptAwbCrop)
{
    HalIspAwbSourceSelect(hnd,eAwbSrcSel);
    CamOsMemcpy(ptAwbCrop,&ptIspInOutAttr->tAwbWinCrop,0x10);
    return 0;
}

int HalIspHistoStatisticSrcConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx)
{
    HalIspHistoSourceSelect(hnd,eHistoSrcSel);
    ptHistoWin->u2Stawin_x_offset = (u16)ptIspInOutAttr->tAeWinCrop.x;
    ptHistoWin->u2Stawin_x_size = (u16)ptIspInOutAttr->tAeWinCrop.w;
    ptHistoWin->u2Stawin_y_offset = (u16)ptIspInOutAttr->tAeWinCrop.y;
    ptHistoWin->u2Stawin_y_size = (u16)ptIspInOutAttr->tAeWinCrop.h;
    return 0;
}

void HalIsp3AStatisticConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight)
{
    u8 bVar1;
    u32 uVar3;
    MS_U32 MVar4;
    ISP_HISTO_SOURCE_SELECT_e eSource;
    ISP_AWB_SOURCE_SELECT_e eSource_00;
    ISP_AE_SOURCE_SELECT_e eSource_01;

    HalIspAeSetIntBlockRowNum(hnd,0x57);
    eSource_01 = ptIspInOutAttr->aeSource.select;
    eSource = ptIspInOutAttr->histoSource.select;
    bVar1 = ptIspInOutAttr->u8AfSource;
    eSource_00 = ptIspInOutAttr->awbSource.select;
    HalIspAeSourceSelect(hnd,eSource_01);
    HalIspHistoSourceSelect(hnd,eSource);
    HalIspAwbSourceSelect(hnd,eSource_00);
    HalIspAfSourceSelect(hnd,(u32)bVar1);
    if (eSource_01 < E_AE_SOURCE_FROM_P1_OBC_BF_HDR)
    {
        if (eSource_01 < E_AE_SOURCE_FROM_P0_ALSC_AF_HDR)
        {
            uVar3 = eSource_01 + 0x7e;
            goto LAB_600230e4;
        }
        if ((ptIspInOutAttr->tAeWinCropMax.w == 0) && (ptIspInOutAttr->tAeWinCropMax.h == 0))
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = (u32)ptIspInOutAttr->u16IQWidth;
            MVar4 = (MS_U32)ptIspInOutAttr->u16IQHeight;
            goto LAB_600230fe;
        }
    }
    else
    {
        uVar3 = eSource_01 + 0x7a;
    LAB_600230e4:
        if ((((uVar3 & 0x7f) < 2) && (ptIspInOutAttr->tAeWinCropMax.w == 0)) && (ptIspInOutAttr->tAeWinCropMax.h == 0))
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = ptIspInOutAttr->tCrop.w;
            MVar4 = ptIspInOutAttr->tCrop.h;
        LAB_600230fe:
            ptIspInOutAttr->tAeWinCropMax.h = MVar4;
            CamOsMemcpy(&ptIspInOutAttr->tAeWinCrop,&ptIspInOutAttr->tAeWinCropMax,0x10);
        }
    }
    CamOsMemcpy(ptAeCrop,&ptIspInOutAttr->tAeWinCrop,0x10);
    if (eSource_00 == E_AWB_SOURCE_P0_ALSC_AF_HDR)
    {
        if ((ptIspInOutAttr->tAwbWinCropMax.w == 0) && (ptIspInOutAttr->tAwbWinCropMax.h == 0))
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = (u32)ptIspInOutAttr->u16IQWidth;
            MVar4 = (MS_U32)ptIspInOutAttr->u16IQHeight;
            goto LAB_60023138;
        }
    }
    else if ((((ptIspInOutAttr->awbSource.select & 0x7b) == E_AWB_SOURCE_P0_OBC_BF_HDR) && (ptIspInOutAttr->tAwbWinCropMax.w == 0)) && (ptIspInOutAttr->tAwbWinCropMax.h == 0))
    {
        ptIspInOutAttr->tAwbWinCropMax.x = 0;
        ptIspInOutAttr->tAwbWinCropMax.y = 0;
        ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->tCrop.w;
        MVar4 = ptIspInOutAttr->tCrop.h;
    LAB_60023138:
        ptIspInOutAttr->tAwbWinCropMax.h = MVar4;
        CamOsMemcpy(&ptIspInOutAttr->tAwbWinCrop,&ptIspInOutAttr->tAwbWinCropMax,0x10);
    }
    CamOsMemcpy(ptAwbCrop,&ptIspInOutAttr->tAwbWinCrop,0x10);
    if (eSource < E_HISTO_SOURCE_FROM_P1_OBC_BF_HDR)
    {
        if (eSource < E_HISTO_SOURCE_FROM_P0_ALSC_AF_HDR)
        {
            uVar3 = eSource + 0x7e;
            goto LAB_6002315a;
        }
        *pu32HistoInWidth = (u32)ptIspInOutAttr->u16IQWidth;
        MVar4 = (MS_U32)ptIspInOutAttr->u16IQHeight;
    LAB_6002316a:
        *pu32HistoInHeight = MVar4;
    }
    else
    {
        uVar3 = eSource + 0x7a;
    LAB_6002315a:
        if ((uVar3 & 0x7f) < 2)
        {
            *pu32HistoInWidth = ptIspInOutAttr->tCrop.w;
            MVar4 = ptIspInOutAttr->tCrop.h;
            goto LAB_6002316a;
        }
    }
    switch ((u32)bVar1)
    {
        case 0:
        case 4:
        case 5:
            *pu32AfInWidth = (u32)ptIspInOutAttr->u16IQWidth;
            MVar4 = (MS_U32)ptIspInOutAttr->u16IQHeight;
            break;
        default:
            goto LAB_600231d0;
        case 2:
        case 3:
        case 6:
        case 7:
            *pu32AfInWidth = ptIspInOutAttr->tCrop.w;
            MVar4 = ptIspInOutAttr->tCrop.h;
    }
    *pu32AfInHeight = MVar4;
    LAB_600231d0:;
}

u16 HalIspGetVpeCmdqFenceId(void)
{
    u16 uVar1;

    uVar1 = HalIspReadRegWithBankAddr(0x1120f0);
    return uVar1;
}

int HalIspDatagenConfig(HAL_ISP_HANDLE hnd, u32 u32Pipe, u32 u32Width, u32 u32Height, MS_BOOL bIsSnrYuvIn, MS_BOOL bEnable, u32 u32DataOrder)
{
    u16 nOffset;
    u16 nVal;
    volatile iford_reg_isp_patgen **ppiVar1;
    volatile iford_reg_isp_patgen **ppiVar2;
    u16 nMask;
    u16 local_30;
    IspHalHandle_t *handle = (void *)hnd;

    ppiVar1 = (volatile iford_reg_isp_patgen **)handle->isp_patgen_cfg;
    do
    {
        IspRegWM(handle,*ppiVar1,2,(short)u32Width - 1,0x1fff);
        ppiVar2 = ppiVar1 + 1;
        IspRegWM(handle,*ppiVar1,4,(short)u32Height - 1,0x1fff);
        IspRegWM(handle,*ppiVar1,0x18,(u16)bIsSnrYuvIn,8);
        IspRegWM(handle,*ppiVar1,0x18,(u16)(bIsSnrYuvIn == 0),4);
        local_30 = (u16)bEnable;
        IspRegWM(handle,*ppiVar1,0,local_30,2);
        IspRegWM(handle,*ppiVar1,0,local_30,4);
        IspRegWM(handle,*ppiVar1,10, (u16)(((u32)((u64)u32Width * 0xcccccccd >> 0x20) & 0x7ffff) >> 3),0x1fff);
        IspRegWM(handle,*ppiVar1,0xc, (u16)((u32)((int)((u64)u32Height * 0xcccccccd >> 0x20) << 0xd) >> 0x10),0x1fff);
        if (bIsSnrYuvIn == 0)
        {
            nMask = 0x30;
            nVal = (u16)u32DataOrder;
            nOffset = 0;
        }
        else
        {
            nMask = 1;
            nOffset = 0x16;
            nVal = 0;
            if (u32DataOrder != 0)
                nVal = 1;
        }
        IspRegWM(handle,*ppiVar1,nOffset,nVal,nMask);
        ppiVar1 = ppiVar2;
    } while ((IspRegImgdmaCfg_t *)ppiVar2 != &handle->isp_imgdma_cfg);
    IspRegWM(handle,handle->isp_xvr_cfg,0x9e,local_30,1);
    return 0;
}

void HalIspDumpIqShadowByRiuAddr(u32 u32RiuAddr, u32 nLength, HalIspRegShadow_t *pShd, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    void *pvVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    u32 uVar8;
    MI_BOOL bVar9;
    char as8TokenBuf[8];
    char as8LBuf[128];

    if (((pShd != NULL) && (pShdPerFrame != NULL)) && (nLength != 0))
    {
        uVar4 = u32RiuAddr & 0xfffffe;
        pvVar1 = HalIspRiuBankConvertIqShadowLayout(0, 0, 0);
        pvVar1 = (void *)((int)pvVar1 + (u32RiuAddr & 0xff) * 2);
        if (pvVar1 != NULL)
        {
            uVar5 = uVar4 + nLength * 2;
            uVar8 = 0;
            iVar7 = 0;
            for (iVar6 = 0; iVar6 == 0 && uVar4 < uVar5; iVar6 = iVar6 + (u32)bVar9)
            {
                if ((uVar8 & 7) == 0)
                {
                    CamOsSnprintf(as8TokenBuf,8,"%02X:",0);
                    uVar2 = CamOsStrlen(as8TokenBuf);
                    CamOsStrncpy(as8LBuf,as8TokenBuf,uVar2);
                    iVar7 = CamOsStrlen(as8TokenBuf);
                }
                CamOsSnprintf(as8TokenBuf,8," %04X",(u32)*(u16 *)((int)pvVar1 + uVar8 * 4));
                uVar2 = CamOsStrlen(as8TokenBuf);
                uVar8 = uVar8 + 1;
                CamOsStrncpy(as8LBuf + iVar7,as8TokenBuf,uVar2);
                iVar3 = CamOsStrlen(as8TokenBuf);
                iVar7 = iVar7 + iVar3;
                bVar9 = 0xfffffffd < uVar4;
                uVar4 = uVar4 + 2;
            }
        }
    }
}

static void __read_bank(u32 bank)
{
    int iVar1;
    int iVar2;
    u32 v0;

    iVar2 = (int)IspSysGetRegBase();
    CamOsPrintf("BANK:0x%04x",bank);
    v0 = 0;
    do
    {
        if ((v0 & 7) == 0)
        {
            CamOsPrintf("\001c\n");
            CamOsPrintf("\001c%02x:",v0);
        }
        iVar1 = v0 * 4;
        v0 = v0 + 1;
        CamOsPrintf("\001c 0x%04x",*(u32 *)(iVar2 + bank * 0x200 + iVar1));
    } while (v0 != 0x80);
}

void HalIspDebug2(void)
{
    __read_bank(0x101e);
    __read_bank(0x1038);
    __read_bank(0x1302);
    __read_bank(0x1303);
    __read_bank(0x1304);
    __read_bank(0x1308);
}

void HalIspDebug(u32 uDevId)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf(" === ISP Core %d int info ==================================\n",uDevId);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","frame_count",g_stIspInts[uDevId].nFrameCount);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t: %d\n","P0 VIF FS Rising",g_stIspInts[uDevId].nIspIntCnt[0]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","P0_FIFO_FULL",g_stIspInts[uDevId].nIspIntCnt[6]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","P1_FIFO_FULL",g_stIspInts[uDevId].nIspIntCnt[7]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","P2_FIFO_FULL",g_stIspInts[uDevId].nIspIntCnt[8]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","P0_VS_ERR",g_stIspInts[uDevId].nIspIntCnt[0xe]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","P1_VS_ERR",g_stIspInts[uDevId].nIspIntCnt[0xf]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","ISPIF_VSYNC",g_stIspInts[uDevId].nIspIntCnt[0xc]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","AE_DONE    ",g_stIspInts[uDevId].nIspInt4Cnt[1]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","AWB_DONE",g_stIspInts[uDevId].nIspInt4Cnt[3]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t\t: %d\n","AF_DONE",g_stIspInts[uDevId].nIspInt4Cnt[7]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","AF_DMA_ERR",g_stIspInts[uDevId].nIspInt4Cnt[9]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","MLOAD_DONE",g_stIspInts[uDevId].nIspInt4Cnt[0]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t: %d\n","SW_INT_OUTPUT_DONE    ",g_stIspInts[uDevId].nIspInt2Cnt[0xe]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","ISP_IDLE",g_stIspInts[uDevId].nIspIntCnt[10]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","RDMA0_DONE",g_stIspInts[uDevId].nIspInt3Cnt[3]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","RDMA1_DONE",g_stIspInts[uDevId].nIspInt3Cnt[4]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","WDMA0_DONE",g_stIspInts[uDevId].nIspInt5Cnt[0]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","WDMA1_DONE",g_stIspInts[uDevId].nIspInt5Cnt[3]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","WDMA4_DONE",g_stIspInts[uDevId].nIspInt6Cnt[0]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","WDMA420_DONE",g_stIspInts[uDevId].nIspInt7Cnt[0xe]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","HDR_FRAME_DONE",g_stIspInts[uDevId].nIspInt2Cnt[8]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t: %d\n","3DNR0_WDMA_REF_DONE",g_stIspInts[uDevId].nIspInt3Cnt[1]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t: %d\n","3DNR0_WDMA_HIST_DONE",g_stIspInts[uDevId].nIspInt3Cnt[2]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t: %d\n","3DNR0_FRAME_DONE",g_stIspInts[uDevId].nIspInt3Cnt[0]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","TNR_RDMA_MISC",g_stIspInts[uDevId].nIspInt3Cnt[10]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","ROT_FRAME_DONE",g_stIspInts[uDevId].nIspInt2Cnt[10]);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("%s\t\t\t: %d\n","ROT_ERR_TRIG",g_stIspInts[uDevId].nIspInt2Cnt[0xb]);
    __read_bank(0x1302);
    __read_bank(0x1303);
    __read_bank(0x1304);
    __read_bank(0x1308);
    __read_bank(0x1309);
    __read_bank(0x130a);
    __read_bank(0x130b);
}

int HalIspAeAwbIntWorkaround(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspHalHandle_t *handle = (void *)hnd;
    u16 nVal;

    if (*(int *)((int)hnd + 0x210) == 0)
    {
        CamOsPrintf("[ERR] Should be Cmdq mode\n");
        return -1;
    }
    if (ptIspInOutAttr->tAeWinCrop.h + ptIspInOutAttr->tAeWinCrop.x < ptIspInOutAttr->tAwbWinCrop.x + ptIspInOutAttr->tAwbWinCrop.h)
    {
        HalIspSetDebugFenceID(hnd,2,3);
        if (ptIspInOutAttr->bAeEnable != 0)
        {
            IspRegPoll(hnd,handle->isp0_cfg,0x96,2,2,1000000000);
            IspRegWM(hnd,handle->isp0_cfg,0x6a,1,2);
            IspRegWM(hnd,handle->isp0_cfg,0x68,0,2);
        }
        HalIspSetDebugFenceID(hnd,2,4);
        if (ptIspInOutAttr->bAwbEnable == 0)
            goto LAB_0003430a;
        nVal = 8;
    }
    else
    {
        HalIspSetDebugFenceID(hnd,2,3);
        if (ptIspInOutAttr->bAwbEnable != 0)
        {
            IspRegPoll(hnd,handle->isp0_cfg,0x96,8,8,1000000000);
            IspRegWM(hnd,handle->isp0_cfg,0x6a,1,8);
            IspRegWM(hnd,handle->isp0_cfg,0x68,0,8);
        }
        HalIspSetDebugFenceID(hnd,2,4);
        if (ptIspInOutAttr->bAeEnable == 0)
            goto LAB_0003430a;
        nVal = 2;
    }
    IspRegPoll(hnd,handle->isp0_cfg,0x96,nVal,nVal,1000000000);
    IspRegWM(hnd,handle->isp0_cfg,0x6a,1,nVal);
    IspRegWM(hnd,handle->isp0_cfg,0x68,0,nVal);
LAB_0003430a:
    HalIspSetDebugFenceID(hnd,2,5);
    return 0;
}

int HalIspPowerOnOffSram(HAL_ISP_HANDLE hnd, u32 width)
{
    int iVar1;
    u16 nVal;

    if (width < 0xa81)
    {
        iVar1 = (int)IspSysGetRegBase();
        nVal = 8;
    }
    else
    {
        iVar1 = (int)IspSysGetRegBase();
        nVal = 0;
    }
    IspRegWM(hnd,(void *)(iVar1 + 0x227400),0x26,nVal,8);
    return 0;
}

void HalIspWorkingStatus(HAL_ISP_HANDLE hnd, u32 *initCnt, u32 *doneCnt)
{
    IspHalHandle_t *handle = (void *)hnd;

    *initCnt = *(volatile u8 *)((volatile u8 *)handle->isp0_cfg + 0x98) & 0x7f;
    *doneCnt = *(volatile u8 *)((volatile u8 *)handle->isp0_cfg + 0x99) & 0x7f;
}

void HalIspTnrRingRdmaGetHeight(HAL_ISP_HANDLE hnd, u16 *rHeight)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u8 *)((volatile u8 *)handle->isp_tnr_dma_cfg.sgr_chn[0] + 0x31) = (*(volatile u8 *)((volatile u8 *)handle->isp_tnr_dma_cfg.sgr_chn[0] + 0x31) & 0xc0) | 0x22;
    *rHeight = *(volatile u16 *)((volatile u8 *)handle->isp_tnr_dma_cfg.sgr_chn[0] + 0x38);
}

void HalIspTnrRingWdmaGetHeight(HAL_ISP_HANDLE hnd, u16 *wHeight)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u8 *)((volatile u8 *)handle->isp_tnr_dma_cfg.sgw_chn[0] + 0x31) = (*(volatile u8 *)((volatile u8 *)handle->isp_tnr_dma_cfg.sgw_chn[0] + 0x31) & 0xc0) | 0x22;
    *wHeight = *(volatile u16 *)((volatile u8 *)handle->isp_tnr_dma_cfg.sgw_chn[0] + 0x38);
}
