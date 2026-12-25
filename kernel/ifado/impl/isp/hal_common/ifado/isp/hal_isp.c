#include "../ifado_reg_dsc_dec0.h"
#include "../ifado_reg_dsc_dec1.h"
#include "../ifado_reg_dsc_enc0.h"
#include "../ifado_reg_dsc_enc1.h"
#include "../ifado_reg_isp0.h"
#include "../ifado_reg_isp1.h"
#include "../ifado_reg_isp2.h"
#include "../ifado_reg_isp_af1.h"
#include "../ifado_reg_isp_af.h"
#include "../ifado_reg_isp_alsc.h"
#include "../ifado_reg_isp_ci.h"
#include "../ifado_reg_isp_ct_spk.h"
#include "../ifado_reg_isp_decomp.h"
#include "../ifado_reg_isp_dmag_fbc.h"
#include "../ifado_reg_isp_dmag_fbd.h"
#include "../ifado_reg_isp_dmagr.h"
#include "../ifado_reg_isp_dmagw.h"
#include "../ifado_reg_isp_dnr00.h"
#include "../ifado_reg_isp_dnr01.h"
#include "../ifado_reg_isp_dnr02.h"
#include "../ifado_reg_isp_dnr03.h"
#include "../ifado_reg_isp_dnr04.h"
#include "../ifado_reg_isp_dnr05.h"
#include "../ifado_reg_isp_dnr06.h"
#include "../ifado_reg_isp_dnr07.h"
#include "../ifado_reg_isp_dobc.h"
#include "../ifado_reg_isp_dpc.h"
#include "../ifado_reg_isp_ee.h"
#include "../ifado_reg_isp_fbcd.h"
#include "../ifado_reg_isp_gain0.h"
#include "../ifado_reg_isp_gain1.h"
#include "../ifado_reg_isp_hdr1.h"
#include "../ifado_reg_isp_hdr.h"
#include "../ifado_reg_isp_tnr.h"
#include "../ifado_reg_isp_log.h"
#include "../ifado_reg_isp_lsc.h"
#include "../ifado_reg_isp_mlnr0.h"
#include "../ifado_reg_isp_mlnr1.h"
#include "../ifado_reg_isp_mload.h"
#include "../ifado_reg_isp_patgen.h"
#include "../ifado_reg_isp_pxl0.h"
#include "../ifado_reg_isp_pxl1.h"
#include "../ifado_reg_isp_rgbir.h"
#include "../ifado_reg_isp_rot.h"
#include "../ifado_reg_isp_shp0.h"
#include "../ifado_reg_isp_sta.h"
#include "../ifado_reg_isp_tnr_log.h"
#include "../ifado_reg_isp_vif.h"
#include "../ifado_reg_isp_wdma420.h"
#include "../ifado_reg_isp_wdr0.h"
#include "../ifado_reg_isp_wdr1.h"
#include "../ifado_reg_isp_wdr2.h"
#include "../ifado_reg_isp_wdr3.h"
#include "../ifado_reg_isp_wdr4.h"
#include "../ifado_reg_isp_wdr5.h"
#include "../ifado_reg_isp_wdr6.h"
#include "../ifado_reg_isp_xnr.h"
#include "../ifado_reg_isp_xvr2.h"
#include "../ifado_reg_isp_xvr.h"
#include "../ifado_reg_isp_yee0.h"
#include "../ifado_reg_isp_yee10.h"
#include "../ifado_reg_isp_yee11.h"
#include "../ifado_reg_isp_yee12.h"
#include "../ifado_reg_isp_yee1.h"
#include "../ifado_reg_isp_yee2.h"
#include "../ifado_reg_isp_yuv0.h"
#include "../ifado_reg_isp_ldc.h"
#include "../ifado_reg_sgrdma.h"
#include "../ifado_reg_sgrgrp.h"
#include "../ifado_reg_sgwdma.h"
#include "../ifado_reg_sgwgrp.h"
#include "../../../../common/hal_common/mhal_common.h"
#include "../../../../sys/hal_common/mhal_cmdq.h"
#include "../hal_isp_af.h"
#include "mi_sys_datatype.h"
#include "../../../../../interface/include/isp/mhal_vpe_isp.h"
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

#define ISP_HND(hnd) ((IspHalHandle_t *)(hnd))
#define ISP_REG_WM(base, reg, val) _ISP_REG_WM(base, reg, val)
#define _ISP_REG_WM(base, off, mask, val) IspRegWM(ISP_HND(hnd), (void *)(base), off, val, mask)
#define ISP_DMA_GRP(id) ((id) >> 2)
#define ISP_DMA_CHN(id) ((id) & E_ISP_DMA_PIPE3)
#define ISP_SGW(hnd, id) ISP_HND(hnd)->isp_wdma_cfg[ISP_DMA_GRP(id)].sgw_chn[ISP_DMA_CHN(id)]
#define ISP_DMAW(hnd, id) ISP_HND(hnd)->isp_wdma_cfg[ISP_DMA_GRP(id)].dmaw_chn[ISP_DMA_CHN(id)]
#define ISP_SGR(hnd, id) ISP_HND(hnd)->isp_rdma_cfg[ISP_DMA_GRP(id)].sgr_chn[ISP_DMA_CHN(id)]
#define ISP_DMAR(hnd, id) ISP_HND(hnd)->isp_rdma_cfg[ISP_DMA_GRP(id)].dmar_chn[ISP_DMA_CHN(id)]
#define ISP_DBG_REG_MAIN_BANK_NUM 3
#define ISP_DBG_REG_BANK_NUM 60
#define ISP_DBG_SAVE_BANK(cfg, bank)                                                                    \
    do                                                                                                  \
    {                                                                                                   \
        IspHalDbgRegBank_t *pstBank = &g_stIspDbgRegInfo.pRegs[g_stIspDbgRegInfo.u32BankNum];           \
        pstBank->u32Bank = bank;                                                                        \
        CamOsMemcpy(pstBank->au32Reg, (void *)(cfg), sizeof(pstBank->au32Reg));                         \
        g_stIspDbgRegInfo.u32BankNum++;                                                                 \
    } while (0)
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

u32 g_u32IspRstDelay = 2;

u32 g_u32IspHalRotHblk;

u32 g_u32IspHalTnrDscRingLines = 0x10;

u16 g_u16IspHalTnrWdmaWreqth = 0x80;

u16 g_u16IspHalTnrWdmaWsize = 5;

u32 g_u32IspHalLogFlag;

static IspCmdqIf_t *g_pIspHalCmdqBak;

IspHalDbgRegInfo_t g_stIspDbgRegInfo;

u32 g_u32IspWdrBg1Xnum;

u32 g_u32IspWdrBg1Ynum;

u32 g_u32IspWdrBg2Ly2S;

u32 g_u32IspWdrBg2Ly3S;

static unsigned int g_uIspDnrBnRatio = 1;

const int QuantDivisor[17] = {1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000};

const int QuantOffset[17] = {0, 0, 1, 3, 7, 0xF, 0x1F, 0x3F, 0x7F, 0xFF, 0x1FF, 0x3FF, 0x7FF, 0xFFF, 0x1FFF, 0x3FFF, 0x7FFF};

int qlevel_luma_8bpc[16] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 6, 7};

int qlevel_chroma_8bpc[16] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8};

int qlevel_luma_10bpc[20] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 9};

int qlevel_chroma_10bpc[20] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 0xA, 0xA, 0xA};

int qlevel_luma_12bpc[24] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 9, 0xA, 0xB};

int qlevel_chroma_12bpc[24] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 0xA, 0xA, 0xB, 0xC, 0xC, 0xC};

int qlevel_luma_14bpc[28] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 0xA, 0xA, 0xB, 0xB, 0xB, 0xC, 0xD};

int qlevel_chroma_14bpc[28] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 0xA, 0xA, 0xB, 0xB, 0xC, 0xC, 0xD, 0xE, 0xE, 0xE};

int qlevel_luma_16bpc[32] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 0xA, 0xA, 0xB, 0xB, 0xC, 0xC, 0xD, 0xD, 0xD, 0xE, 0xF};

int qlevel_chroma_16bpc[32] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 0xA, 0xA, 0xB, 0xB, 0xC, 0xC, 0xD, 0xD, 0xE, 0xE, 0xF, 0x10, 0x10, 0x10};

dsc_cmd_args_t g_tDscCmdArgs;

dsc_cfg_t g_tDscCodec;

u64 g_u64FrameClockTotalCosted;

static IspAfFilterAttr_t g_stAfFilterAttrInit = {0x25, 0, 0x225, 0x3AC0, 0xC40, 0, 0x3FF, 0, 0x3FF, 0x13, 0, 0x213, 0x3E80, 0xEC0, 0, 0x3FF, 0, 0x3FF, 1, 0x25, 0, 0x225, 0x640, 0x700, 1, 0x20, 0, 0x220, 0x2A40, 0, 1, 0x13, 0, 0x213, 0x3240, 0x900, 1, 0x11, 0, 0x211, 0x36C0, 0x780};

static IspAfFilterSq_t g_stAfFilterSqInit = {0, 0x3FF, 1, 0, 0, 0, 0, 0, {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6}, {0, 0x20, 0x120, 0x320, 0x480, 0x620, 0x800, 0xC80, 0xF20, 0x11FF, 0x187F, 0x1C1F, 0x1FFF}, {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6}, {0, 0x20, 0x120, 0x320, 0x480, 0x620, 0x800, 0xC80, 0xF20, 0x11FF, 0x187F, 0x1C1F, 0x1FFF}};

static IspAfFirFilter_t g_stAfFirFilterInit = {0x3F, 2, 0x3F};

static IspAfYMap_t g_stAfYMapInit = {0, {4, 4, 4, 4, 6, 7, 8, 9}, {0, 0x48, 0x87, 0xB7, 0xDE, 0x154, 0x1F5, 0x2D2, 0x3FF}, 0, 0};

static IspAfLdg_t g_stAfLdgInit = {0, 0, 0, 0, {0, 0x12C, 0x3FF, 0x3FF, 0x3FF, 0x3FF}, {0xFF, 0xFF, 0x28, 0x28, 0x28, 0x28}, {0, 0x12C, 0x3FF, 0x3FF, 0x3FF, 0x3FF}, {0xFF, 0xFF, 0x28, 0x28, 0x28, 0x28}};

static inline int _TwosComplementToInt(int in, int out_unsign, int in_bit, int out_bit);
static inline int _IntToTwosComplement(int in, int in_unsign, int in_bit, int out_bit);
static u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit);
void _HalIspCmdqSwitchForce(HAL_ISP_HANDLE hnd, MS_BOOL bForceRiu);
int ISP_WDRSetWdrGlobalSize(void);
int check_qp_for_overflow(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup);
int dump_dsc(dsc_cfg_t *ptDscCfg, dsc_cmd_args_t *ptDscCmdArgs);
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
int HalIspGenericRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile ifado_reg_sgrgrp *pGrpHandle, volatile ifado_reg_sgrdma *pChnHandle);
int HalIspRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag);
int HalIspRdmaDataPrecision(HAL_ISP_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int HalIspRdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);
inline int HalIspRdma0Y2BEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRdma0Y2BDiEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable);
int HalIspRdma0Y2BSwapYC(HAL_ISP_HANDLE hnd, MS_BOOL bYcSwap);
int HalIspRdma0Y2BSwapUV(HAL_ISP_HANDLE hnd, MS_BOOL bUvSwap);
inline int HalIspRdma0Y2B422to444Mode(HAL_ISP_HANDLE hnd, YUV422_TO_444_MODE eMode);
int HalIspRdmaBypassDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
inline int HalIspRdmaEnableDe(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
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
int HalIspGenericWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile ifado_reg_sgwgrp *pGrpHandle, volatile ifado_reg_sgwdma *pChnHandle);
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
inline int HalIspExtWdmaMiuConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIspExtWdmaGetDomainInfo(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnYUV_Mode);
int HalIspExtWdmaSetModeConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIspExtWdmaGetDomainSize(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnY_Size, unsigned int *pnC_Size, unsigned int *pnV_Size);
int HalIspExtWdmaSetBaseAddr(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetSize(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetCrop(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaFifoPush(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetCrcMode(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaActConfig(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
inline int HalIspSetSegEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn);
inline int HalIspSegRawFetchMode(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u32 nEn);
inline int HalIspSetSegWidthHeight(HAL_ISP_HANDLE hnd, ISP_SEG_e id, u16 width, u16 height);
int HalIspSetSegBayerFmt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, SEN_BAYER bayer);
int HalIspSetSegRGBIRFmt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, SEN_RGBIR RGBIR_ID);
int HalIspSetSegOutputLineCountInt(HAL_ISP_HANDLE hnd, ISP_SEG_e id, volatile u32 Line);
inline int HalIspSegExtWdmaEnable(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspSegExtWdmaSetPitch(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, int width, int height, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt);
inline int HalIspSegExtWdmaRawStoreEnable(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, u16 nEn);
int HalIspSegExtWdmaDataMode(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt);
int HalIspSegExtWdmaHdrOutDataMode(HAL_ISP_HANDLE hnd, ISP_HDROUT_DATA_MODE eDataMode);
int HalIspSegExtWdmaAuto(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable);
int HalIspSegExtWdmaStatusClear(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id);
int HalIspSegExtWdmaSetFrameIndexMode(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, u16 frame_index_mode);
inline int HalIspSegExtWdmaBaseAddr(HAL_ISP_HANDLE hnd, IspSegExtWdmaId_e id, ss_miu_addr_t addr);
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
void _HalIspCheckRstSgdma(HAL_ISP_HANDLE hnd, u32 nMode);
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
int HalIspRgbirSetAttr(HAL_ISP_HANDLE hnd, void *attr);
int HalIspRgbirSetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win);
int HalIspRgbirGetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win, int idx);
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
u32 HalIsp3dnrGetBnRatio(void);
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
inline int HalIspMotionSetBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn);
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
u32 HalIspVifGetSensorMask(HAL_ISP_HANDLE hnd);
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
inline void *HalIspRiuBankConvertIqShadowLayout(u32 u32RiuBank, HalIspRegShadow_t *pShd, HalIspRegShadowPerFrame_t *pShdPerFrame);
MS_BOOL HalIspIsModuleAfterRot(IspPipeModule_e eIspModule);
MS_BOOL HalIspIsRotEngineType(IspRotationType_e eRotDirection);

static inline int _TwosComplementToInt(int in, int out_unsign, int in_bit, int out_bit)
{
    int out = in;
    int s32SignMask = 1 << (out_bit - 1);
    int s32Mask = s32SignMask - 1;
    int s32UnsignMask;
    if (out & s32SignMask)
        out = out | ~s32Mask;
    if (out_unsign == 1)
    {
        s32UnsignMask = 1 << (in_bit - 1);
        if (out < 0)
            out = s32UnsignMask - out;
    }
    return out;
}

static inline int _IntToTwosComplement(int in, int in_unsign, int in_bit, int out_bit)
{
    int out = in;
    int s32SignMask = 1 << (out_bit - 1);
    int s32Mask = s32SignMask - 1;
    int s32UnsignMask;
    if (in_unsign == 1)
    {
        s32UnsignMask = 1 << (in_bit - 1);
        if (in > s32UnsignMask)
            out = s32UnsignMask - in;
    }
    if (out < 0)
    {
        out = out & s32Mask;
        out = out + s32SignMask;
    }
    return out;
}

static u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit)
{
    return (g_u32IspHalLogFlag & u32CheckFlagBit) ? 1 : 0;
}

int ISP_WDRSetWdrGlobalSize(void)
{
    return 0;
}

int check_qp_for_overflow(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup)
{
    return 0;
}

int dump_dsc(dsc_cfg_t *ptDscCfg, dsc_cmd_args_t *ptDscCmdArgs)
{
    return 0;
}

MS_BOOL HalIspCheckRotationCapability(IspRotationType_e eRotDirection)
{
    return 0;
}

int ceil_log2(int val)
{
    return 0;
}

MS_BOOL HalIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth)
{
    return 0;
}

void IspHalDbgWdrSetParam(u32 uBg1X, u32 uBg1Y, u32 uBg2Ly2S, u32 uBg3Ly3S)
{
    g_u32IspWdrBg1Xnum = uBg1X;
    g_u32IspWdrBg1Ynum = uBg1Y;

    if (uBg2Ly2S >= 4 && uBg2Ly2S <= 8)
        g_u32IspWdrBg2Ly2S = uBg2Ly2S;

    if (uBg3Ly3S <= 3)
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
    if (thd >= 0xFF)
        thd = 0xFF;

    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RREQTH, thd);

    return 0;
}

int HalIspRdmaReqBustNum(HAL_ISP_HANDLE hnd, IspDmaId_e id, int num)
{
    if (num >= 7)
        num = 7;

    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RSIZE, num);

    return 0;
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
    u16 u16Mode;

    switch (prec)
    {
    case ISP_DATAPRECISION_8:
    case ISP_DATAPRECISION_1T4P_8:
        u16Mode = 0;
        break;
    case ISP_DATAPRECISION_10:
    case ISP_DATAPRECISION_1T4P_10:
        u16Mode = 1;
        break;
    case ISP_DATAPRECISION_12:
    case ISP_DATAPRECISION_1T4P_12:
        u16Mode = 3;
        break;
    case ISP_DATAPRECISION_16:
    case ISP_DATAPRECISION_1T4P_16:
        u16Mode = 2;
        break;
    case ISP_DATAPRECISION_FBC_12:
        u16Mode = 6;
        break;
    case ISP_DATAPRECISION_48:
        u16Mode = 7;
        break;
    default:
        return -1;
    }

    ISP_REG_WM(ISP_DMAR(hnd, id), DMAGR_REG_ISP_RDMA_MODE, u16Mode);

    return 0;
}

int HalIspRdmaSetPitch(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX)
{
    int rwidth;
    int _1tnp = 1;
    u32 rdma_pitch = (u32Pitch >> 4) & 0xFFFF;
    u32 denomt;
    ISP_DATAPRECISION isp_data_prec = prec;
    u16 u16DspMode = 0;

    switch (prec)
    {
    case ISP_DATAPRECISION_8:
        denomt = 16;
        rwidth = (width + 15) / 16;
        break;
    case ISP_DATAPRECISION_10:
        denomt = 64;
        rwidth = (width + 63) / 64 * 5;
        break;
    case ISP_DATAPRECISION_12:
        denomt = 32;
        rwidth = (width + 31) / 32 * 3;
        break;
    case ISP_DATAPRECISION_16:
        denomt = 8;
        rwidth = (width + 7) / 8;
        break;
    case ISP_DATAPRECISION_FBC_12:
        denomt = 16;
        rwidth = (width + 15) / 16;
        _1tnp = 8;
        break;
    case ISP_DATAPRECISION_16_MODE2:
        denomt = 8;
        rwidth = (width + 7) / 8;
        isp_data_prec = ISP_DATAPRECISION_16;
        u16DspMode = 3;
        break;
    case ISP_DATAPRECISION_CE_6:
        denomt = 32;
        rwidth = (width + 31) / 32 * 3;
        isp_data_prec = ISP_DATAPRECISION_16;
        break;
    case ISP_DATAPRECISION_48:
    {
        int size = width * height;

        denomt = 16;
        width = (width + 5) / 6;
        rwidth = (width + 15) / 16 * 6;
        rwidth = ((u32)rwidth >= 0x1FFF) ? 0x1FFF : rwidth;
        height = (size + (width + 15) / 16 * 96 + 95) / ((width + 15) / 16 * 96);
        width = (width + 15) & ~0xF;
        break;
    }
    default:
        return -1;
    }

    rwidth = ISP_RDMA_WIDTH_CLAMP(rwidth);

    ISP_HAL_DBG(0x4, "[%s] prec:%u denomt:%u _1tnp:%u, isp_data_prec:%u width:%u height:%u pitch:%u rdma_pitch:%u\n", __FUNCTION__, prec, denomt, _1tnp, isp_data_prec, width, height, u32Pitch, rdma_pitch);

    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RPITCH, rdma_pitch);
    HalIspRdmaDataPrecision(hnd, id, isp_data_prec);
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RWIDTH, rwidth);
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RHEIGHT, height);
    ISP_REG_WM(ISP_SGR(hnd, id), SGDMAR_REG_RWIDTH_PIXELS, (width + _1tnp - 1) / _1tnp);
    ISP_REG_WM(ISP_DMAR(hnd, id), DMAGR_REG_ISP_RDMA_STARTX, u16StartX / _1tnp);
    ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_RDMA_DSP_MODE, u16DspMode);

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
    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_TRIGGER_MD, nIsAutoMode ? 0 : 2);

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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    int wwidth;
    int _1tnp = 1;

    if (id >= E_ISP_DMA_PIPE4)
        return -1;

    switch (pitch)
    {
    case ISP_DATAPRECISION_8:
        wwidth = (width + 15) * 8 / 128;
        break;
    case ISP_DATAPRECISION_10:
        wwidth = width * 10 / 128;
        break;
    case ISP_DATAPRECISION_12:
        wwidth = width * 12 / 128;
        break;
    case ISP_DATAPRECISION_16:
        wwidth = (width + 7) * 16 / 128;
        break;
    case ISP_DATAPRECISION_1T4P_8:
        wwidth = (width + 15) / 16;
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_10:
        wwidth = (width + 63) / 64 * 5;
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_12:
        wwidth = (width + 31) / 32 * 3;
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_16:
        wwidth = (width + 7) / 8;
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_FBC_12:
        wwidth = (width + 15) / 16;
        _1tnp = 8;
        break;
    default:
        return -1;
    }

    wwidth = ISP_WDMA_PITCH_CLAMP(wwidth);

    ISP_REG_WM(handle->isp_wdma_cfg[0].sgw_chn[id], SGDMAW_REG_WPITCH, wwidth);
    HalIspWdmaDataPrecision(hnd, id, pitch);
    ISP_REG_WM(handle->isp_wdma_cfg[0].sgw_chn[id], SGDMAW_REG_WWIDTH, wwidth);
    ISP_REG_WM(handle->isp_wdma_cfg[0].sgw_chn[id], SGDMAW_REG_WHEIGHT, height);
    ISP_REG_WM(handle->isp_wdma_cfg[0].sgw_chn[id], SGDMAW_REG_WWIDTH_PIXELS, (width + _1tnp - 1) / _1tnp);

    switch (id)
    {
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC1_IMGW_M1, width - 1);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC2_IMGW_M1, width - 1);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC3_IMGW_M1, width - 1);
        break;
    default:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC0_IMGW_M1, width - 1);
        break;
    }

    return 0;
}

int HalIspWdmaSetFifoSize(HAL_ISP_HANDLE hnd, IspDmaId_e id)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(ISP_SGW(hnd, id), SGDMAW_REG_WFIFOSIZE, 3);

    switch (ISP_DMA_CHN(id))
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(handle->isp_wdma_cfg[ISP_DMA_GRP(id)].sgw_chn[0], SGDMAW_REG_WFIFOSTART, 0);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_wdma_cfg[ISP_DMA_GRP(id)].sgw_chn[1], SGDMAW_REG_WFIFOSTART, 1);
        break;
    default:
        break;
    }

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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (id >= E_ISP_DMA_PIPE4)
        return -1;

    switch (id)
    {
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC1_ENABLE, enable);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC2_ENABLE, enable);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC3_ENABLE, enable);
        break;
    default:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC0_ENABLE, enable);
        break;
    }

    return 0;
}

int HalIspDmaFbdEnable(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (id >= E_ISP_DMA_PIPE4)
        return -1;

    switch (id)
    {
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD1_ENABLE, enable);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD2_ENABLE, enable);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD3_ENABLE, enable);
        break;
    default:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD0_ENABLE, enable);
        break;
    }

    return 0;
}

int HalIspWdmaFifoConfig(HAL_ISP_HANDLE hnd, MS_BOOL bHdrRtMode)
{

    return 0;
}

int HalIspDmaFbcVsyncSelection(HAL_ISP_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection)
{
    if (eSelection >= E_ISP_FBC_VSYNC_RIU_CTRL)
        eSelection = E_ISP_FBC_VSYNC_RIU_CTRL;

    ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_FBC_VS_SEL, eSelection);

    return 0;
}

int HalIspDmaFbdFrameWidth(HAL_ISP_HANDLE hnd, IspDmaId_e id, int width)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (id >= E_ISP_DMA_PIPE4)
        return -1;

    switch (id)
    {
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD1_IMGW_M1, width - 1);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD2_IMGW_M1, width - 1);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD3_IMGW_M1, width - 1);
        break;
    default:
        ISP_REG_WM(handle->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_FBD0_IMGW_M1, width - 1);
        break;
    }

    return 0;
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
    return ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_v_cnt_y;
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
    volatile ifado_reg_isp_wdma420 *dma = ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg;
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
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height * 4;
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
    u16 nVal;
    u16 nVal_00;
    volatile ifado_reg_sgwdma *pVirtBase;
    u16 nVal_01;
    u16 nVal_02;
    u16 nVal_03;
    u32 u32Val;
    ISP_EXT_WDMA_FMT_DOMAIN_MODE stISPEXTWDMAFMTDOMAINM;
    u16 u16Val;
    u16 u16Val2;

    stISPEXTWDMAFMTDOMAINM = tIspExtWdmaAttr.eExtWdmaFmtDomainMode;
    nVal_01 = (u16)tIspExtWdmaAttr.width;
    if ((tIspExtWdmaAttr.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT) &&
        (tIspExtWdmaAttr.bSwapUV == 0 && tIspExtWdmaAttr.bSwapYC == 0))
    {
        if (stISPEXTWDMAFMTDOMAINM == ISP_DOMAIN_YUV422_PACK)
        {
            u32Val = (tIspExtWdmaAttr.width + 0x1f) >> 5;
        }
        else
        {
            if (stISPEXTWDMAFMTDOMAINM != ISP_DOMAIN_YUV420_SEMI_PLANNER)
                goto next;
            u32Val = (tIspExtWdmaAttr.width + 0x3f) >> 6;
        }
        tIspExtWdmaAttr.width = u32Val * 3;
        goto next2;
    }
    switch (stISPEXTWDMAFMTDOMAINM)
    {
    case ISP_DOMAIN_YUV422_PACK:
    case ISP_DOMAIN_ARGB444_PACK:
        tIspExtWdmaAttr.width = (tIspExtWdmaAttr.width + 7) >> 3;
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        tIspExtWdmaAttr.width = (tIspExtWdmaAttr.width + 15) >> 4;
        break;
    case ISP_DOMAIN_YUV422_PLANNER:
    case ISP_DOMAIN_YUV420_PLANNER:
        u32Val = tIspExtWdmaAttr.width + 0x1f;
        tIspExtWdmaAttr.width = (tIspExtWdmaAttr.width + 15) >> 4;
        nVal_03 = (u16)(u32Val >> 5);
        goto next3;
    case ISP_DOMAIN_ARGB8888_PACK:
    case ISP_DOMAIN_ABGR8888_PACK:
    case ISP_DOMAIN_BGRA8888_PACK:
        tIspExtWdmaAttr.width = (tIspExtWdmaAttr.width + 3) >> 2;
        break;
    default:
    next:
        nVal_03 = nVal_01;
        goto next3;
    }
next2:
    nVal_03 = (u16)tIspExtWdmaAttr.width;
next3:
    u16Val = (u16)tIspExtWdmaAttr.height;
    nVal_02 = u16Val - 1;
    nVal = (u16)(tIspExtWdmaAttr.nExtWdmaMiuPitch[0] >> 4);
    nVal_00 = (u16)tIspExtWdmaAttr.width;
    u16Val2 = (u16)(tIspExtWdmaAttr.nExtWdmaMiuPitch[1] >> 4);
    switch (stISPEXTWDMAFMTDOMAINM)
    {
    case ISP_DOMAIN_YUV422_PACK:
    case ISP_DOMAIN_ARGB444_PACK:
    case ISP_DOMAIN_ARGB8888_PACK:
    case ISP_DOMAIN_ABGR8888_PACK:
    case ISP_DOMAIN_BGRA8888_PACK:
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WPITCH, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WWIDTH, nVal_00);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WFIFOSIZE, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WFIFOSTART, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WWIDTH_PIXELS, nVal_01);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WHEIGHT, u16Val);
        pVirtBase = ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0];
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WPITCH, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WWIDTH, nVal_00);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WFIFOSIZE, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WFIFOSTART, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WWIDTH_PIXELS, nVal_01);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WHEIGHT, u16Val);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WIRQLINEX, nVal_02);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WPITCH, u16Val2);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WWIDTH, nVal_03);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WFIFOSIZE, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WFIFOSTART, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WWIDTH_PIXELS, nVal_01);
        if (stISPEXTWDMAFMTDOMAINM == ISP_DOMAIN_YUV420_SEMI_PLANNER)
        {
            u16Val = (u16)(((tIspExtWdmaAttr.height + 1) & 0x1ffff) >> 1);
        }
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WHEIGHT, u16Val);
        pVirtBase = ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1];
        break;
    case ISP_DOMAIN_YUV422_PLANNER:
    case ISP_DOMAIN_YUV420_PLANNER:
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WPITCH, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WWIDTH, nVal_00);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WFIFOSIZE, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WFIFOSTART, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WWIDTH_PIXELS, nVal_01);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WHEIGHT, u16Val);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WREQTH, 0x37);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[0], SGDMAW_REG_WIRQLINEX, nVal_02);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WPITCH, u16Val2);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WWIDTH, nVal_03);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WFIFOSIZE, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WFIFOSTART, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WWIDTH_PIXELS, nVal_01);
        if (stISPEXTWDMAFMTDOMAINM == ISP_DOMAIN_YUV420_PLANNER)
        {
            u16Val = (u16)(((tIspExtWdmaAttr.height + 1) & 0x1ffff) >> 1);
        }
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WHEIGHT, u16Val);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WREQTH, 0x17);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[1], SGDMAW_REG_WIRQLINEX, nVal_02);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WPITCH, ((tIspExtWdmaAttr.nExtWdmaMiuPitch[2] << 12) >> 0x10));
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WWIDTH, nVal_03);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WFIFOSIZE, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WFIFOSTART, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WWIDTH_PIXELS, nVal_01);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WHEIGHT, u16Val);
        ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2], SGDMAW_REG_WREQTH, 0x17);
        pVirtBase = ISP_HND(hnd)->isp_imgdma_cfg.sgw420_chn[2];
        break;
    default:
        goto next4;
    }
    ISP_REG_WM(pVirtBase, SGDMAW_REG_WIRQLINEX, nVal_02);
next4:
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MATCH_V1, nVal_02);
    return 0;
}

int HalIspExtWdmaSetCrop(HAL_ISP_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    volatile ifado_reg_isp_yuv0 *yuv = ISP_HND(hnd)->isp_yuv0_cfg;

    if (tIspExtWdmaAttr.tExtWdmaCrop.x || tIspExtWdmaAttr.tExtWdmaCrop.y || tIspExtWdmaAttr.tExtWdmaCrop.width || tIspExtWdmaAttr.tExtWdmaCrop.height)
    {
        ISP_REG_WM(yuv, YUV_REG_CROP_H_ST, tIspExtWdmaAttr.tExtWdmaCrop.x);
        ISP_REG_WM(yuv, YUV_REG_CROP_HSIZE_M1, tIspExtWdmaAttr.tExtWdmaCrop.width - 1);
        ISP_REG_WM(yuv, YUV_REG_CROP_V_ST, tIspExtWdmaAttr.tExtWdmaCrop.y);
        ISP_REG_WM(yuv, YUV_REG_CROP_VSIZE_M1, tIspExtWdmaAttr.tExtWdmaCrop.height - 1);
        ISP_REG_WM(yuv, YUV_REG_CROP_TYPE, tIspExtWdmaAttr.bIsIsp1 ? 1 : 0);
        ISP_REG_WM(yuv, YUV_REG_CROP_EN, tIspExtWdmaAttr.u16CropEn ? 1 : 0);
    }
    else
    {
        ISP_REG_WM(yuv, YUV_REG_CROP_EN, 0);
    }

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
    return 0;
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

    return 0;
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u16 u16Fmt = fmt & 0x3;

    if (eIspDmaId >= E_ISP_DMA_PIPE4)
        return -1;

    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_ISP_SENSOR1_FORMAT, u16Fmt);
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_CFA_TYPE1, u16Fmt);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_ISP_SENSOR2_FORMAT, u16Fmt);
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_CFA_TYPE2, u16Fmt);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_ISP_SENSOR3_FORMAT, u16Fmt);
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_CFA_TYPE3, u16Fmt);
        break;
    default:
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_ISP_SENSOR0_FORMAT, u16Fmt);
        ISP_REG_WM(handle->isp_wdma_cfg[0].dmaw_top_cfg, DMAG_FBC_REG_CFA_TYPE0, u16Fmt);
        break;
    }

    return 0;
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
    u16 u16Val;
    u32 u32Val;
    int s32Val;
    int s32Val2;
    u32 u32Val2;

    u32Val = stParam.u0 << 3;
    if (u32Val > 0x7ffe)
    {
        u32Val = 0x7fff;
    }
    u32Val2 = stParam.v0 << 3;
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_U0, u32Val);
    if (u32Val2 > 0x7ffe)
    {
        u32Val2 = 0x7fff;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_V0, u32Val2);
    s32Val2 = stParam.beta * 0x400;
    if (stParam.alpha * 0x400 < -0x32063)
    {
        u16Val = 0xf800;
    }
    else
    {
        s32Val = (stParam.alpha * 0x400) / 100;
        if (s32Val > 0x7fe)
        {
            s32Val = 0x7ff;
        }
        u16Val = (u16)s32Val;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_ALPHA, u16Val);
    if (s32Val2 < -0x32063)
    {
        u16Val = 0xf800;
    }
    else
    {
        s32Val2 /= 100;
        if (s32Val2 > 0x7fe)
        {
            s32Val2 = 0x7ff;
        }
        u16Val = (u16)s32Val2;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_ldc_cfg, LDC_REG_BETA, u16Val);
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (isp_pipe != E_ISP_PIPE_0)
        return -1;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_EN_ISP, enable);
    if (!enable)
    {
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DMA_EN, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WDMA_RREQ_RST, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_RST, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WDMA_RREQ_RST, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_RST, 0);
        if (handle->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en)
            handle->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en = 0;
    }
    else if (!handle->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en)
    {
        handle->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en = 1;
    }

    return 0;
}

int HalIspSwReset(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    if (isp_pipe == E_ISP_PIPE_0)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, enable == 0);

    return 0;
}

int HalIspIrqResetSwIf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    if (isp_pipe == E_ISP_PIPE_0)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P0_RSTZ, enable ? 0 : 1);

    return 0;
}

void HalIspDscReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    return;
}


void _HalIspCheckRstSgdma(HAL_ISP_HANDLE hnd, u32 nMode)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    volatile ifado_reg_sgwgrp *pGrp;
    volatile ifado_reg_sgwdma *pChn;
    u8 u8Sel;
    int nCnt;
    int i;

    for (i = 0; i < 6; i++)
    {
        switch (i)
        {
        case 1:
            pChn = handle->isp_3dnr_dma_cfg.sgw_chn[0];
            pGrp = handle->isp_3dnr_dma_cfg.sgwgrp_cfg;
            u8Sel = 0x60;
            break;
        case 2:
            pChn = handle->isp_3dnr_dma_cfg.sgw_chn[1];
            pGrp = handle->isp_3dnr_dma_cfg.sgwgrp_cfg;
            u8Sel = 0x61;
            break;
        case 3:
            pChn = handle->isp_imgdma_cfg.sgw420_chn[0];
            pGrp = handle->isp_imgdma_cfg.grpwdma420;
            u8Sel = 0x60;
            break;
        case 4:
            pChn = handle->isp_imgdma_cfg.sgw420_chn[1];
            pGrp = handle->isp_imgdma_cfg.grpwdma420;
            u8Sel = 0x61;
            break;
        case 5:
            pChn = handle->isp_imgdma_cfg.sgw420_chn[0];
            pGrp = handle->isp_imgdma_cfg.grpwdma420;
            u8Sel = 0x62;
            break;
        default:
            pChn = handle->isp_tnr_dma_cfg.sgw_chn[0];
            pGrp = handle->isp_tnr_dma_cfg.sgwgrp_cfg;
            u8Sel = 0x60;
            break;
        }

        pGrp->reg_axitest_sel = u8Sel;
        if (nMode == 0)
        {
            pChn->reg_wreq_rst = 1;
            ISP_SG_WAIT_AXI_IDLE(pGrp, nCnt);
            if (nCnt == ISP_AXI_TIMEOUT)
                CamOsPrintf("[%d]axi timeout\n", i);
        }
        else if (nMode == 1)
        {
            u8 u8En = pChn->reg_wdma_en;

            pChn->reg_wdma_en = 1;
            pChn->reg_wreq_rst = 1;
            pChn->reg_swrst_eng = 1;
            pChn->reg_swrst_axi = 1;
            pChn->reg_swrst_top = 1;
            pChn->reg_swrst_eng = 0;
            pChn->reg_swrst_axi = 0;
            pChn->reg_swrst_top = 0;
            pChn->reg_wstatus_clr = 1;
            pChn->reg_wevent_clr = 0xFF;
            pChn->reg_waddr_fifo_push = 1;
            pChn->reg_wreq_rst = 0;
            pChn->reg_wdma_en = u8En;
        }
    }

    if (nMode == 0)
    {
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 1;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 1;
        nCnt = 0;
        while (handle->isp_rot_cfg->reg_dbg_rot_rd_req_cnt != handle->isp_rot_cfg->reg_dbg_rot_rd_ack_cnt || handle->isp_rot_cfg->reg_dbg_rot_wr_req_cnt != handle->isp_rot_cfg->reg_dbg_rot_wr_ack_cnt)
        {
            nCnt++;
            if (nCnt == ISP_AXI_TIMEOUT + 1)
                break;
            CamOsUsDelay(1);
        }
        if (nCnt >= ISP_AXI_TIMEOUT)
            CamOsPrintf("[rr]axi timeout\n");
    }
    else if (nMode == 1)
    {
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 1;
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 0;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 0;
    }
}

int HalIspWdmaSwReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

int HalIspDma420SwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_420DMA_RSTZ, enable == 0);

    return 0;
}

int HalIspRotationSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_ROT_RSTZ, enable == 0);

    return 0;
}

int HalIspRotationReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    if (eResetFlag & 1)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_ROT_RSTZ, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_RST, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_WDMA_RREQ_RST, 1);
        IspRegPoll(hnd, (void *)ISP_HND(hnd)->isp_rot_cfg, 0x4e, 0, 0xff00, 40000);
        IspRegPoll(hnd, (void *)ISP_HND(hnd)->isp_rot_cfg, 0x6e, 0, 0xff00, 40000);
    }
    if (eResetFlag & 2)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_RST, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_WDMA_RREQ_RST, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_ROT_RSTZ, 1);
    }
    return 0;
}

int HalIspTnrSwReset(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_TNR_RSTZ, (enable == 0));
    return 0;
}

int HalIspEnableDblBuf(HAL_ISP_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    if (enable)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG, 0);
    else
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_DB_BATCH_MODE, 0);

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
    if (_IspHalLogFlagEnabled(0x8000))
        return 0;

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DPC_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_BAY_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_PXL_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LSC_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_CI_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SHP_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUV_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUVDMA_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LDC_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SCAFIFO_CLK_EN, enable ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_TNR_CLK_EN, enable ? 1 : 0);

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
    if (isp_pipe != E_ISP_PIPE_0)
        return -1;

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_IF_P0_CLK_EN, enable ? 1 : 0);

    return 0;
}

int HalIspAeSetIntBlockRowNum(HAL_ISP_HANDLE hnd, volatile u32 u4Num)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AE_INT_ROW_NUM_MSK, (u4Num > 31) ? 31 : u4Num);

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
    u32 u32Val;
    int s32Val;

    if ((eSource < E_AE_SOURCE_FROM_P0_OBC_BF_HDR) || (E_AE_SOURCE_FROM_P0_WBG_AF_HDR < eSource))
    {
        ISP_HAL_ERR("[%s] line:0x%d error.\n", __FUNCTION__, 0xf64, u32Val << 0x1e, hnd, eSource);
        s32Val = -1;
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_AE_IN_MODE, eSource);
        s32Val = 0;
    }
    return s32Val;
}

int HalIspAeSetWin(HAL_ISP_HANDLE hnd, ISP_AE_WIN win)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 GbR;
    u32 GbG;
    u32 GbB;
    u32 BR;
    u32 BB;
    u32 BG;

    GbR = ((win.u2BlkSize_x + 1) >> 1) * (win.u2BlkSize_y >> 1);
    GbB = ((win.u2BlkSize_y + 1) >> 1) * (win.u2BlkSize_x >> 1);
    GbG = win.u2BlkSize_x * win.u2BlkSize_y - (GbR + GbB);

    BR = (win.u2BlkSize_x >> 1) * (win.u2BlkSize_y >> 1);
    BB = ((win.u2BlkSize_x + 1) >> 1) * ((win.u2BlkSize_y + 1) >> 1);
    BG = win.u2BlkSize_x * win.u2BlkSize_y - BR - BB;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_A_M1, (((0x10000 * 100) / GbR + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_B_M1, (((0x10000 * 100) / GbG + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_C_M1, (((0x10000 * 100) / GbB + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_D_M1, (((0x10000 * 100) / BR + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_E_M1, (((0x10000 * 100) / BG + 50) / 100) - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_DIV_F_M1, (((0x10000 * 100) / BB + 50) / 100) - 1);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLKSIZE_X_M1, win.u2BlkSize_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLKSIZE_Y_M1, win.u2BlkSize_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLK_H_OFFSET, win.u2BlkOfst_h);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_BLK_V_OFFSET, win.u2BlkOfst_v);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_ACC_SFT, 0);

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
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG0_ONCE_TRIG, mode);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG1_P0_ONCE_TRIG, mode);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG1_P1_ONCE_TRIG, mode);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG2_ONCE_TRIG, mode);

    return 0;
}

int HalIspAwbSetWin(HAL_ISP_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win)
{
    s16 s16Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u16 nVal;
    u32 u32Val4;
    u32 u32Val5;
    u32 u32Val6;
    u16 u16Val;
    u16 u16Val2;

    u32Val5 = (u32)win.u2BlkVaild_x;
    u32Val = ((tImgSize.w + 1) / (win.u2BlkNum_x));
    u32Val4 = (u32)win.u2BlkVaild_y;
    u32Val2 = ((tImgSize.h + 1) / (win.u2BlkNum_y));
    u16Val = (u16)tImgSize.y & ~(u16)((int)tImgSize.y >> 0x1f);
    if (u32Val5 < 4)
    {
        u32Val5 = 4;
    }
    else if (u32Val <= u32Val5)
    {
        u32Val5 = u32Val;
    }
    if (u32Val4 < 2)
    {
        u32Val4 = 2;
    }
    else if (u32Val2 <= u32Val4)
    {
        u32Val4 = u32Val2;
    }
    u32Val6 = (u32Val4 & 0xfffffffe) * (u32Val5 & 0xfffffffe);
    if (u32Val6 < 4)
    {
        u32Val3 = 1;
    }
    else
    {
        u32Val3 = u32Val6 >> 2;
    }
    s16Val = ((0x10000) / (u32Val3));
    if (u32Val6 < 2)
    {
        u32Val6 = 1;
    }
    else
    {
        u32Val6 >>= 1;
    }
    u16Val2 = (u16)win.AccEnhanceRatio * s16Val - 1;
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLK_H_OFFSET, tImgSize.x & ~(u16)((int)tImgSize.x >> 0x1f));
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLK_V_OFFSET, u16Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLKNUM_X_M1, win.u2BlkNum_x - 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLKNUM_Y_M1, win.u2BlkNum_y - 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLKSIZE_X_M1, (s16)u32Val - 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLKSIZE_Y_M1, (s16)u32Val2 - 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_DIV_A_M1, u16Val2);
    s16Val = ((0x10000) / (u32Val6));
    nVal = s16Val * (u16)win.AccEnhanceRatio - 1;
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_DIV_B_M1, nVal);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_DIV_C_M1, u16Val2);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_DIV_D_M1, u16Val2);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_DIV_E_M1, nVal);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_DIV_F_M1, u16Val2);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLK_VALID_X_M1, (s16)(u32Val5 & 0xfffffffe) - 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AWB_BLK_VALID_Y_M1, (s16)(u32Val4 & 0xfffffffe) - 1);
    return 0;
}

int HalIspAwbSourceSelect(HAL_ISP_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource)
{
    u32 u32Val;
    int s32Val;
    u16 nVal;

    if ((eSource < E_AWB_SOURCE_P0_OBC_BF_HDR) || (eSource > 5))
    {
        ISP_HAL_ERR("[%s] line:0x%d error.\n", __FUNCTION__, 0xffd, u32Val << 0x1e, hnd, eSource);
        s32Val = -1;
    }
    else
    {
        if (eSource < 9)
        {
            nVal = (u16)eSource;
        }
        else
        {
            nVal = 8;
        }
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_AWB_IN_MODE, nVal);
        s32Val = 0;
    }
    return s32Val;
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
    u32 u32Val;
    int s32Val;

    if (eSource < E_AF_SOURCE_FROM_P1_OBC_BF_HDR)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_af_cfg, AF_REG_ISP_AF_IN_MODE, eSource);
        s32Val = 0;
    }
    else
    {
        ISP_HAL_ERR("[%s] line:0x%d error.\n", __FUNCTION__, 0x1068, u32Val << 0x1e, hnd, eSource);
        s32Val = -1;
    }
    return s32Val;
}

int HalIspAfGetSourceSelect(HAL_ISP_HANDLE hnd, u8 *eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *eSource = handle->isp_af_cfg->reg_isp_af_in_mode;

    return 0;
}

int HalIspAfSetRoiMode(HAL_ISP_HANDLE hnd, HAL_ISP_AF_ROI_MODE_e mode, u32 vertical_block_number)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (vertical_block_number == 0)
        ISP_HAL_LINE_ERR(4223);

    switch (mode)
    {
    case E_AF_ROI_MODE_NORMAL:
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_ROI_MODE, 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_BLK_NUM_V_M1, 0);
        break;
    case E_AF_ROI_MODE_MATRIX:
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_ROI_MODE, 1);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_BLK_NUM_V_M1, ((vertical_block_number - 1) > 15) ? 15 : (vertical_block_number - 1));
        break;
    default:
        break;
    }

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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32AfXStart;
    u32 u32AfXEnd;
    u32 u32AfYStart;
    u32 u32AfYEnd;

    u32AfXStart = (win.x_start >> 2) * 2;
    u32AfXEnd = ISP_AF_WIN_END((int)(win.x_end >> 2) * 2 - 1);
    u32AfYStart = win.y_start;
    u32AfYEnd = ISP_AF_WIN_END((int)win.y_end - 2);

    if (gmode_en == 1)
    {
        u32AfXStart = win.x_start;
        u32AfXEnd = ISP_AF_WIN_END((int)win.x_end - 1);
    }
    else if (af_src == 0)
    {
        if (g_uIspDnrBnRatio == 1)
        {
            u32AfXStart = ((win.x_start + 3) >> 2) * 2;
            u32AfXEnd = ISP_AF_WIN_END(((win.x_end + 3) >> 2) * 2 - 3);
            u32AfYStart = ((win.y_start + 3) >> 2) * 2;
            u32AfYEnd = ISP_AF_WIN_END(((win.y_end + 3) >> 2) * 2 - 2);
        }
        else if (g_uIspDnrBnRatio == 2)
        {
            u32AfXStart = ((win.x_start + 7) >> 3) * 2;
            u32AfXEnd = ISP_AF_WIN_END(((win.x_end + 7) >> 3) * 2 - 3);
            u32AfYStart = ((win.y_start + 3) >> 2) * 2;
            u32AfYEnd = ISP_AF_WIN_END(((win.y_end + 3) >> 2) * 2 - 2);
        }
    }

    if (u32AfXEnd < u32AfXStart || u32AfYEnd < u32AfYStart)
    {
        ISP_HAL_ERR("[%s] win:%d x start:%d end:%d, y start:%d end:%d error.\n", __func__, idx, u32AfXStart, u32AfXEnd, u32AfYStart, u32AfYEnd);
        return -1;
    }
    else
    {
        static const IspRegIndexTableWM_t stAfSetWinsIsp5RegTable[64] = {{0x1C, 0xFFF}, {0x20, 0xFFF}, {0x1E, 0xFFF}, {0x22, 0xFFF}, {0x24, 0xFFF}, {0x28, 0xFFF}, {0x26, 0xFFF}, {0x2A, 0xFFF}, {0x2C, 0xFFF}, {0x30, 0xFFF}, {0x2E, 0xFFF}, {0x32, 0xFFF}, {0x34, 0xFFF}, {0x38, 0xFFF}, {0x36, 0xFFF}, {0x3A, 0xFFF}, {0x3C, 0xFFF}, {0x40, 0xFFF}, {0x3E, 0xFFF}, {0x42, 0xFFF}, {0x44, 0xFFF}, {0x48, 0xFFF}, {0x46, 0xFFF}, {0x4A, 0xFFF}, {0x4C, 0xFFF}, {0x50, 0xFFF}, {0x4E, 0xFFF}, {0x52, 0xFFF}, {0x54, 0xFFF}, {0x58, 0xFFF}, {0x56, 0xFFF}, {0x5A, 0xFFF}, {0x5C, 0xFFF}, {0x60, 0xFFF}, {0x5E, 0xFFF}, {0x62, 0xFFF}, {0x64, 0xFFF}, {0x68, 0xFFF}, {0x66, 0xFFF}, {0x6A, 0xFFF}, {0x6C, 0xFFF}, {0x70, 0xFFF}, {0x6E, 0xFFF}, {0x72, 0xFFF}, {0x74, 0xFFF}, {0x78, 0xFFF}, {0x76, 0xFFF}, {0x7A, 0xFFF}, {0x7C, 0xFFF}, {0x80, 0xFFF}, {0x7E, 0xFFF}, {0x82, 0xFFF}, {0x84, 0xFFF}, {0x88, 0xFFF}, {0x86, 0xFFF}, {0x8A, 0xFFF}, {0x8C, 0xFFF}, {0x90, 0xFFF}, {0x8E, 0xFFF}, {0x92, 0xFFF}, {0x94, 0xFFF}, {0x98, 0xFFF}, {0x96, 0xFFF}, {0x9A, 0xFFF}};

        IspRegWM(hnd, (void *)handle->isp_af_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 0].nOffsetReg, u32AfXStart, stAfSetWinsIsp5RegTable[idx * 4 + 0].nMaskReg);
        IspRegWM(hnd, (void *)handle->isp_af_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 1].nOffsetReg, u32AfYStart, stAfSetWinsIsp5RegTable[idx * 4 + 1].nMaskReg);
        IspRegWM(hnd, (void *)handle->isp_af_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 2].nOffsetReg, u32AfXEnd, stAfSetWinsIsp5RegTable[idx * 4 + 2].nMaskReg);
        IspRegWM(hnd, (void *)handle->isp_af_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 3].nOffsetReg, u32AfYEnd, stAfSetWinsIsp5RegTable[idx * 4 + 3].nMaskReg);
    }

    return 0;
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filter_attr)
    {
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_B0, _IntToTwosComplement(paf_filter_attr->iir1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_B1, _IntToTwosComplement(paf_filter_attr->iir1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_B2, _IntToTwosComplement(paf_filter_attr->iir1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_A1, _IntToTwosComplement(paf_filter_attr->iir1_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_A2, _IntToTwosComplement(paf_filter_attr->iir1_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_1ST_LOW_CLIP, paf_filter_attr->iir1_1st_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_1ST_HIGH_CLIP, paf_filter_attr->iir1_1st_high_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_2ND_LOW_CLIP, paf_filter_attr->iir1_2nd_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_2ND_HIGH_CLIP, paf_filter_attr->iir1_2nd_high_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_B0, _IntToTwosComplement(paf_filter_attr->iir2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_B1, _IntToTwosComplement(paf_filter_attr->iir2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_B2, _IntToTwosComplement(paf_filter_attr->iir2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_A1, _IntToTwosComplement(paf_filter_attr->iir2_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_A2, _IntToTwosComplement(paf_filter_attr->iir2_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_1ST_LOW_CLIP, paf_filter_attr->iir2_1st_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_1ST_HIGH_CLIP, paf_filter_attr->iir2_1st_high_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_2ND_LOW_CLIP, paf_filter_attr->iir2_2nd_low_clip);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_2ND_HIGH_CLIP, paf_filter_attr->iir2_2nd_high_clip);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_EN, paf_filter_attr->iir1_e1_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_B0, _IntToTwosComplement(paf_filter_attr->iir1_e1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_B1, _IntToTwosComplement(paf_filter_attr->iir1_e1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_B2, _IntToTwosComplement(paf_filter_attr->iir1_e1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_A1, _IntToTwosComplement(paf_filter_attr->iir1_e1_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE1_A2, _IntToTwosComplement(paf_filter_attr->iir1_e1_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_EN, paf_filter_attr->iir1_e2_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_B0, _IntToTwosComplement(paf_filter_attr->iir1_e2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_B1, _IntToTwosComplement(paf_filter_attr->iir1_e2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_B2, _IntToTwosComplement(paf_filter_attr->iir1_e2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_A1, _IntToTwosComplement(paf_filter_attr->iir1_e2_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE2_A2, _IntToTwosComplement(paf_filter_attr->iir1_e2_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_EN, paf_filter_attr->iir2_e1_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_B0, _IntToTwosComplement(paf_filter_attr->iir2_e1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_B1, _IntToTwosComplement(paf_filter_attr->iir2_e1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_B2, _IntToTwosComplement(paf_filter_attr->iir2_e1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_A1, _IntToTwosComplement(paf_filter_attr->iir2_e1_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE3_A2, _IntToTwosComplement(paf_filter_attr->iir2_e1_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_EN, paf_filter_attr->iir2_e2_en);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_B0, _IntToTwosComplement(paf_filter_attr->iir2_e2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_B1, _IntToTwosComplement(paf_filter_attr->iir2_e2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_B2, _IntToTwosComplement(paf_filter_attr->iir2_e2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_A1, _IntToTwosComplement(paf_filter_attr->iir2_e2_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_IIRE4_A2, _IntToTwosComplement(paf_filter_attr->iir2_e2_b2, 1, 14, 14));
    }
    else
    {
        return -1;
    }
    return 0;
}

int HalIspAfGetFilterAttr(HAL_ISP_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filter_attr)
    {
        paf_filter_attr->iir1_a0 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_b0, 1, 10, 10);
        paf_filter_attr->iir1_a1 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_b1, 1, 11, 11);
        paf_filter_attr->iir1_a2 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_b2, 1, 10, 10);
        paf_filter_attr->iir1_b1 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_a1, 1, 14, 14);
        paf_filter_attr->iir1_b2 = _TwosComplementToInt(handle->isp_af_cfg->reg_high_iir_a2, 1, 14, 14);
        paf_filter_attr->iir1_1st_low_clip = handle->isp_af_cfg->reg_high_1st_low_clip;
        paf_filter_attr->iir1_1st_high_clip = handle->isp_af_cfg->reg_high_1st_high_clip;
        paf_filter_attr->iir1_2nd_low_clip = handle->isp_af_cfg->reg_high_2nd_low_clip;
        paf_filter_attr->iir1_2nd_high_clip = handle->isp_af_cfg->reg_high_2nd_high_clip;
        paf_filter_attr->iir2_a0 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_b0, 1, 10, 10);
        paf_filter_attr->iir2_a1 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_b1, 1, 11, 11);
        paf_filter_attr->iir2_a2 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_b2, 1, 10, 10);
        paf_filter_attr->iir2_b1 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_a1, 1, 14, 14);
        paf_filter_attr->iir2_b2 = _TwosComplementToInt(handle->isp_af_cfg->reg_low_iir_a2, 1, 14, 14);
        paf_filter_attr->iir2_1st_low_clip = handle->isp_af_cfg->reg_low_1st_low_clip;
        paf_filter_attr->iir2_1st_high_clip = handle->isp_af_cfg->reg_low_1st_high_clip;
        paf_filter_attr->iir2_2nd_low_clip = handle->isp_af_cfg->reg_low_2nd_low_clip;
        paf_filter_attr->iir2_2nd_high_clip = handle->isp_af_cfg->reg_low_2nd_high_clip;
        paf_filter_attr->iir1_e1_en = handle->isp_af1_cfg->reg_af_iire1_en;
        paf_filter_attr->iir1_e1_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_b0, 1, 10, 10);
        paf_filter_attr->iir1_e1_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_b1, 1, 11, 11);
        paf_filter_attr->iir1_e1_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_b2, 1, 10, 10);
        paf_filter_attr->iir1_e1_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_a1, 1, 14, 14);
        paf_filter_attr->iir1_e1_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire1_a2, 1, 14, 14);
        paf_filter_attr->iir1_e2_en = handle->isp_af1_cfg->reg_af_iire2_en;
        paf_filter_attr->iir1_e2_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_b0, 1, 10, 10);
        paf_filter_attr->iir1_e2_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_b1, 1, 11, 11);
        paf_filter_attr->iir1_e2_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_b2, 1, 10, 10);
        paf_filter_attr->iir1_e2_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_a1, 1, 14, 14);
        paf_filter_attr->iir1_e2_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire2_a2, 1, 14, 14);
        paf_filter_attr->iir2_e1_en = handle->isp_af1_cfg->reg_af_iire3_en;
        paf_filter_attr->iir2_e1_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_b0, 1, 10, 10);
        paf_filter_attr->iir2_e1_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_b1, 1, 11, 11);
        paf_filter_attr->iir2_e1_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_b2, 1, 10, 10);
        paf_filter_attr->iir2_e1_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_a1, 1, 14, 14);
        paf_filter_attr->iir2_e1_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire3_a2, 1, 14, 14);
        paf_filter_attr->iir2_e2_en = handle->isp_af1_cfg->reg_af_iire4_en;
        paf_filter_attr->iir2_e2_a0 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_b0, 1, 10, 10);
        paf_filter_attr->iir2_e2_a1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_b1, 1, 11, 11);
        paf_filter_attr->iir2_e2_a2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_b2, 1, 10, 10);
        paf_filter_attr->iir2_e2_b1 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_a1, 1, 14, 14);
        paf_filter_attr->iir2_e2_b2 = _TwosComplementToInt(handle->isp_af1_cfg->reg_af_iire4_a2, 1, 14, 14);
    }
    else
    {
        return -1;
    }
    return 0;
}

int HalIspAfSetFilterSq(HAL_ISP_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filtersq)
    {
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBEL_YSAT_EN, paf_filtersq->bSobelYSatEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBEL_YTHRESHOLD, (paf_filtersq->u16SobelYThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelYThd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_IIRH_SQUARE_ACC_EN, paf_filtersq->bIIRSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_IIRL_SQUARE_ACC_EN, paf_filtersq->bIIRSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_SQUARE_ACC_EN, paf_filtersq->bSobelSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_SQUARE_ACC_EN, paf_filtersq->bSobelSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_HIGH_IIR_THRESHOLD, (paf_filtersq->u16IIR1Thd > 0x3FF) ? 0x3FF : paf_filtersq->u16IIR1Thd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_LOW_IIR_THRESHOLD, (paf_filtersq->u16IIR2Thd > 0x3FF) ? 0x3FF : paf_filtersq->u16IIR2Thd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELH_THRESHOLD, (paf_filtersq->u16SobelHThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelHThd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_SOBELV_THRESHOLD, (paf_filtersq->u16SobelVThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelVThd);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT0, (paf_filtersq->u8AFTbl1X[0] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[0]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT1, (paf_filtersq->u8AFTbl1X[1] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[1]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT2, (paf_filtersq->u8AFTbl1X[2] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[2]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT3, (paf_filtersq->u8AFTbl1X[3] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[3]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT4, (paf_filtersq->u8AFTbl1X[4] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[4]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT5, (paf_filtersq->u8AFTbl1X[5] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[5]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT6, (paf_filtersq->u8AFTbl1X[6] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[6]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT7, (paf_filtersq->u8AFTbl1X[7] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[7]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT8, (paf_filtersq->u8AFTbl1X[8] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[8]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT9, (paf_filtersq->u8AFTbl1X[9] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[9]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT10, (paf_filtersq->u8AFTbl1X[10] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[10]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_SFT11, (paf_filtersq->u8AFTbl1X[11] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[11]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER0, (paf_filtersq->u16AFTbl1Y[0] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[0]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER1, (paf_filtersq->u16AFTbl1Y[1] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[1]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER2, (paf_filtersq->u16AFTbl1Y[2] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[2]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER3, (paf_filtersq->u16AFTbl1Y[3] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[3]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER4, (paf_filtersq->u16AFTbl1Y[4] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[4]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER5, (paf_filtersq->u16AFTbl1Y[5] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[5]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER6, (paf_filtersq->u16AFTbl1Y[6] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[6]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER7, (paf_filtersq->u16AFTbl1Y[7] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[7]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER8, (paf_filtersq->u16AFTbl1Y[8] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[8]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER9, (paf_filtersq->u16AFTbl1Y[9] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[9]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER10, (paf_filtersq->u16AFTbl1Y[10] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[10]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER11, (paf_filtersq->u16AFTbl1Y[11] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[11]);
        ISP_REG_WM(handle->isp_af_cfg, AF_REG_AF_TBLH_FILTER12, (paf_filtersq->u16AFTbl1Y[12] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[12]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT0, (paf_filtersq->u8AFTbl2X[0] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[0]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT1, (paf_filtersq->u8AFTbl2X[1] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[1]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT2, (paf_filtersq->u8AFTbl2X[2] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[2]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT3, (paf_filtersq->u8AFTbl2X[3] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[3]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT4, (paf_filtersq->u8AFTbl2X[4] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[4]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT5, (paf_filtersq->u8AFTbl2X[5] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[5]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT6, (paf_filtersq->u8AFTbl2X[6] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[6]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT7, (paf_filtersq->u8AFTbl2X[7] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[7]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT8, (paf_filtersq->u8AFTbl2X[8] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[8]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT9, (paf_filtersq->u8AFTbl2X[9] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[9]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT10, (paf_filtersq->u8AFTbl2X[10] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[10]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_SFT11, (paf_filtersq->u8AFTbl2X[11] > 0xF) ? 0xF : paf_filtersq->u8AFTbl2X[11]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER0, (paf_filtersq->u16AFTbl2Y[0] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[0]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER1, (paf_filtersq->u16AFTbl2Y[1] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[1]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER2, (paf_filtersq->u16AFTbl2Y[2] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[2]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER3, (paf_filtersq->u16AFTbl2Y[3] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[3]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER4, (paf_filtersq->u16AFTbl2Y[4] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[4]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER5, (paf_filtersq->u16AFTbl2Y[5] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[5]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER6, (paf_filtersq->u16AFTbl2Y[6] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[6]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER7, (paf_filtersq->u16AFTbl2Y[7] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[7]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER8, (paf_filtersq->u16AFTbl2Y[8] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[8]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER9, (paf_filtersq->u16AFTbl2Y[9] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[9]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER10, (paf_filtersq->u16AFTbl2Y[10] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[10]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER11, (paf_filtersq->u16AFTbl2Y[11] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[11]);
        ISP_REG_WM(handle->isp_af1_cfg, AF1_REG_AF_TBLL_FILTER12, (paf_filtersq->u16AFTbl2Y[12] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl2Y[12]);
    }
    else
    {
        return -1;
    }
    return 0;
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
    u32 u32Val;
    int s32Val;

    if ((eSource < E_HISTO_SOURCE_FROM_P0_OBC_BF_HDR) || (E_HISTO_SOURCE_FROM_P0_WBG_AF_HDR < eSource))
    {
        ISP_HAL_ERR("[%s] line:0x%d error.\n", __FUNCTION__, 0x13ce, u32Val << 0x1e, hnd, eSource);
        s32Val = -1;
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_HISTO_IN_MODE, eSource);
        s32Val = 0;
    }
    return s32Val;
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
    int s32Val;

    if (idx == 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_OFFSET_0, win->u2Stawin_x_offset);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_SIZE_M1_0, win->u2Stawin_x_size - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_OFFSET_0, win->u2Stawin_y_offset);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_SIZE_M1_0, win->u2Stawin_y_size - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_ROI_0_MODE_MSK, 0);
        s32Val = 0;
    }
    else if (idx == 1)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_OFFSET_1, win->u2Stawin_x_offset);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_SIZE_M1_1, win->u2Stawin_x_size - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_OFFSET_1, win->u2Stawin_y_offset);
        s32Val = 0;
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_SIZE_M1_1, win->u2Stawin_y_size - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_HISTO_ROI_1_MODE_MSK, 0);
    }
    else
    {
        s32Val = -1;
    }
    return s32Val;
}

int HalIspHistoGetWins(HAL_ISP_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (idx)
    {
    case 0:
        win->u2Stawin_x_offset = handle->isp_sta_cfg->reg_histo_stawin_x_offset_0;
        win->u2Stawin_x_size = handle->isp_sta_cfg->reg_histo_stawin_x_size_m1_0;
        win->u2Stawin_y_offset = handle->isp_sta_cfg->reg_histo_stawin_y_offset_0;
        win->u2Stawin_y_size = handle->isp_sta_cfg->reg_histo_stawin_y_size_m1_0;
        break;
    case 1:
        break;
    default:
        return -1;
    }

    return 0;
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
    return 0;
}


int HalIspRgbirSetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win)
{
    return 0;
}


int HalIspRgbirSetStatsBuf(HAL_ISP_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    return 0;
}

int HalIspRgbirSetMonitorEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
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
    return 0;
}

int HalIspSetHdrCoreLineCountY(HAL_ISP_HANDLE hnd, u32 Line)
{
    return 0;
}

void HalIspPrintDebugInfo(HAL_ISP_HANDLE hnd)
{
    u32 u32Val;
    int s32Val;

    ISP_HAL_ERR("================ Start ISP Doctor ================\n");
    ISP_HAL_ERR("%10s%10s%10s%10s%10s%10s\n", "P0 IN", "ROT IN", "DPC IN", "3DNR IN", "LSC OUT", "WDR OUT");
    u32Val = IspLogGetEn();
    if (u32Val & 2)
    {
        s32Val = *(int *)(hnd + 8);
        CamOsPrintf("    %#06x    %#06x    %#06x    %#06x    %#06x    %#06x\n",
                    (u32) * (u16 *)(s32Val + 0xc0), (u32) * (u16 *)(s32Val + 0xcc),
                    (u32) * (u16 *)(s32Val + 0xd0), (u32) * (u16 *)(s32Val + 0xd4),
                    (u32) * (u16 *)(s32Val + 0xd8), (u32) * (u16 *)(s32Val + 0xdc));
    }
    ISP_HAL_ERR("%10s%10s%10s%10s%10s%10s\n", "CI OUT", "SHP IN", "SHP OUT", "YUV OUT", "LDC OUT", "ISP2SCL");
    u32Val = IspLogGetEn();
    if (u32Val & 2)
    {
        s32Val = *(int *)(hnd + 8);
        CamOsPrintf("    %#06x    %#06x    %#06x    %#06x    %#06x    %#06x\n",
                    (u32) * (u16 *)(s32Val + 0xe0), (u32) * (u16 *)(s32Val + 0xe4),
                    (u32) * (u16 *)(s32Val + 0xe8), (u32) * (u16 *)(s32Val + 0xec),
                    (u32) * (u16 *)(s32Val + 0xf0), (u32) * (u16 *)(s32Val + 0xf4));
    }
    u32Val = IspLogGetEn();
    if (u32Val & 2)
    {
        CamOsPrintf("================ End ISP Doctor ==================\n");
        return;
    }
    return;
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
    IspDmaId_e stIspDmaIde;

    stIspDmaIde = eIspDmaId & E_ISP_DMA_PIPE3;
    if (stIspDmaIde == E_ISP_DMA_PIPE2)
    {
        nMask = 0x400;
    }
    else if (stIspDmaIde == E_ISP_DMA_PIPE3)
    {
        nMask = 0x4000;
    }
    else if (stIspDmaIde == E_ISP_DMA_PIPE1)
    {
        nMask = 0x40;
    }
    else
    {
        nMask = 4;
    }
    IspRegWM(ISP_HND(hnd), (void *)(ISP_HND(hnd)->isp_wdma_cfg[eIspDmaId >> 2].dmaw_top_cfg), 0xac, (u16)enable, nMask);
    return 0;
}

int HalIspGamma16to12Enable(HAL_ISP_HANDLE hnd, u32 id, MS_BOOL enable)
{
    return 0;
}

int HalIspHdrEnable(HAL_ISP_HANDLE hnd, MS_BOOL enable)
{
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
    if (isp_pipe == E_ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_P0_WIDTH_M1, in_width);
        ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_P0_HEIGHT_M1, in_height);
    }
    return 0;
}

u16 ISP_DNR_ConvertBpp(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    return (eDnrCompressLevel == eIsp3DNRCompressLevel_7) ? 0 : 2;
}

u16 _ISP_DNR_CalRefReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    if (g_uIspDnrBnRatio == 2)
        u16Width = ((u16Width + 7) >> 2) & ~0x1;
    else
        u16Width = ((u16Width + 3) >> 1) & ~0x1;

    if (ISP_DNR_ConvertBpp(eDnrCompressLevel) == 0)
        return (u32)(u16Width + 9) / 10;

    return (u32)(u16Width + 15) >> 4;
}

u16 _ISP_DNR_CalHistReqNum(IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width)
{
    u32 u32Val;

    if (g_uIspDnrBnRatio == 2)
    {
        u32Val = (int)(u16Width + 7) >> 2;
    }
    else
    {
        u32Val = (int)(u16Width + 3) >> 1;
    }
    return (u16)((u32)(((s16)((s16)(u32Val >> 1) + 1) + 0x1f) * 0x800) >> 0x10);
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RFIFOSIZE, 3);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RFIFOSTART, 0);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RWIDTH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RWIDTH_PIXELS, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RPITCH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RING_BUF_MODE, 0);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RDMA_EN, 1);

    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RFIFOSIZE, 2);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RFIFOSTART, 2);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RWIDTH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RWIDTH_PIXELS, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RPITCH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RDMA_EN, 1);

    return 0;
}

int HalIspDnrSetWdmaConfig(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3dnrCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WFIFOSIZE, 3);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WFIFOSTART, 0);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WWIDTH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WWIDTH_PIXELS, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WPITCH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_RING_BUF_MODE, 0);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WDMA_EN, 1);

    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WFIFOSIZE, 2);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WFIFOSTART, 2);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WWIDTH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WWIDTH_PIXELS, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WPITCH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WDMA_EN, 1);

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
    int s32Val;

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_TNR_RSTZ, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_TNR_RSTZ, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr0_cfg, DNR00_REG_1ST_FRAME, 1);
    s32Val = _IspHalLogFlagEnabled(0x20);
    if (s32Val != 0)
    {
        ISP_HAL_LOG("[%s] ---\n", __FUNCTION__);
    }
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_HAL_DBG(0x20, "[%s] RST=%d\n", __FUNCTION__, reset);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_DNR0_RSTZ, reset ? 0 : 1);

    return 0;
}

int HalIspDnrReadIqNoiseEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE)
{
    volatile ifado_reg_isp_wdr0 *pVal;

    pVal = ISP_HND(hnd)->isp_wdr0_cfg;
    pdnr_iq_noise_est[0xfc] = 0;
    pdnr_iq_noise_est[0xfd] = 0;
    pdnr_iq_noise_est[0xfe] = pVal->reg_dummy0;
    pdnr_iq_noise_est[0xff] = pVal->reg_dummy1;
    return 0;
}

int HalIspHdrReadDynamicAlignEst(HAL_ISP_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est)
{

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


u32 HalIsp3dnrGetBnRatio(void)
{
    g_uIspDnrBnRatio = _IspHalLogFlagEnabled(0x40) ? 2 : 1;

    return g_uIspDnrBnRatio;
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

IspDNRBitDepth_e ISP_TNR_ConvertBitDepth(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    IspDNRBitDepth_e eBitDepth;

    switch (eDnrCompressLevel)
    {
    case eIsp3DNRCompressLevel_1:
    case eIsp3DNRCompressLevel_4:
        eBitDepth = eIspDNRBitDepth_6;
        break;
    case eIsp3DNRCompressLevel_2:
    case eIsp3DNRCompressLevel_5:
        eBitDepth = eIspDNRBitDepth_8;
        break;
    default:
        eBitDepth = eIspDNRBitDepth_10;
        break;
    }

    return eBitDepth;
}

u16 ISP_TNR_ConvertYuvFmt(Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    if (_IspHalLogFlagEnabled(0x80000))
        return _IspHalLogFlagEnabled(0x10000) ? 0 : 1;

    return (eDnrCompressLevel >= eIsp3DNRCompressLevel_4 && eDnrCompressLevel <= eIsp3DNRCompressLevel_6) ? 1 : 0;
}

u16 _ISP_TNR_CalReqNum(Isp3dnrCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    IspDNRBitDepth_e eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    u16 u16RetReqNum = 0;

    switch (eBitDepth)
    {
    case eIspDNRBitDepth_10:
        if (ISP_TNR_ConvertYuvFmt(eDnrCompressLevel))
            u16RetReqNum = (u32)(u16Width + 7) / 8;
        else
            u16RetReqNum = (u32)(u16Width + 5) / 6;
        break;
    case eIspDNRBitDepth_8:
        if (ISP_TNR_ConvertYuvFmt(eDnrCompressLevel))
            u16RetReqNum = (u32)(u16Width + 9) / 10;
        else
            u16RetReqNum = (u32)(u16Width + 7) / 8;
        break;
    case eIspDNRBitDepth_6:
        if (ISP_TNR_ConvertYuvFmt(eDnrCompressLevel))
            u16RetReqNum = (((((u16Width + 31) >> 5) + 1) * 3) >> 2) * 3;
        else
            u16RetReqNum = ((u16Width + 31) >> 5) * 3;
        break;
    default:
        ISP_HAL_ERR("[%s] bad tnr bit depth:%d\n", __FUNCTION__, eBitDepth);
        break;
    }

    return u16RetReqNum;
}

int HalIspTnrRingGetDataFramePitch(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    u16 u16Val;

    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, (u16)u32Width);
    return (u32)u16Val;
}

int HalIspTnrRingGetDataFrameHeight(u32 u32Width, u32 u32Height, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    return 0;
}

u32 HalIspTnrRingGetExtHeight(void)
{
    return 0x10;
}

u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    IspDNRBitDepth_e eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    u32 u32Width = _ISP_TNR_CalReqNum(eDnrCompressLevel, nWidth);
    u32 u32Size;

    if (eBitDepth == eIspDNRBitDepth_6 && !_IspHalLogFlagEnabled(0x2000) && _IspHalLogFlagEnabled(0x4000))
        u32Size = (nHeight + 17) * u32Width;
    else
        u32Size = nHeight * u32Width + u32Width;

    return u32Size * 16;
}

int HalIspTnrSetFrameAddress(HAL_ISP_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn)
{
    return 0;
}

int HalIspTnrRingRdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    volatile ifado_reg_sgrdma *pVirtBase;
    u16 nVal;
    u16 nMask;

    pVirtBase = ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0];
    nMask = 0x30;
    if (bEnable == 0)
    {
        nVal = 0;
    }
    else
    {
        ISP_REG_WM(pVirtBase, SGDMAR_REG_RING_BUF_MODE, 2);
        pVirtBase = ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0];
        nMask = 0xc0;
        nVal = 2;
    }
    IspRegWM(ISP_HND(hnd), (void *)(pVirtBase), 0x28, nVal, nMask);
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
    u16 nVal;
    u16 u16Val;
    int s32Val;
    u32 u32Val;
    u32 u32Val2;
    volatile ifado_reg_sgrdma *pVal;
    u32 u32Val3;
    MS_BOOL bVal;
    IspMotionAttr_t *pVal2;

    nVal = pMotionAttr->u16InHeight;
    pVal2 = pMotionAttr;
    s32Val = _IspHalLogFlagEnabled(0x100);
    if ((s32Val != 0) && (u32Val = IspLogGetEn(), u32Val & 1))
    {
        u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
        CamOsPrintf("[%s] rwdith=0x%x, rwidth_pixels=0x%x, rheight=0x%x\n", __FUNCTION__,
                    (u32)u16Val, (u32)u16Val, (u32)nVal, pVal2);
    }
    u32Val3 = (u32)pMotionAttr->u32MotBaseRdmaAddr[0];
    u32Val = *(u32 *)((int)pMotionAttr->u32MotBaseRdmaAddr + 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RFIFOSIZE, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RFIFOSTART, 0);
    pVal = ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0];
    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
    ISP_REG_WM(pVal, SGDMAR_REG_RWIDTH, u16Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RHEIGHT, nVal);
    pVal = ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0];
    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
    ISP_REG_WM(pVal, SGDMAR_REG_RPITCH, u16Val);
    pVal = ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0];
    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
    ISP_REG_WM(pVal, SGDMAR_REG_RWIDTH_PIXELS, u16Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR0, ((u32Val3 << 12) >> 0x10));
    u32Val2 = u32Val >> 0x14;
    u32Val = u32Val3 >> 0x14 | u32Val << 12;
    bVal = u32Val2 == 0;
    if (u32Val2 == 0)
    {
        bVal = u32Val < 0x10000;
    }
    if (!bVal)
    {
        u32Val = 0xffff;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR0_1, u32Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    return 0;
}

int HalIspTnrRingWdmaSetRingEn(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    volatile ifado_reg_sgwdma *pVirtBase;
    u16 nVal;
    u16 nMask;

    pVirtBase = ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0];
    nMask = 0x30;
    if (bEnable == 0)
    {
        nVal = 0;
    }
    else
    {
        ISP_REG_WM(pVirtBase, SGDMAW_REG_RING_BUF_MODE, 2);
        pVirtBase = ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0];
        nMask = 0xc0;
        nVal = 2;
    }
    IspRegWM(ISP_HND(hnd), (void *)(pVirtBase), 0x28, nVal, nMask);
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
    u16 nVal;
    u16 u16Val;
    int s32Val;
    u32 u32Val;
    u32 u32Val2;
    volatile ifado_reg_sgwdma *pVal;
    u32 u32Val3;
    MS_BOOL bVal;
    IspMotionAttr_t *pVal2;

    nVal = pMotionAttr->u16InHeight;
    pVal2 = pMotionAttr;
    s32Val = _IspHalLogFlagEnabled(0x100);
    if ((s32Val != 0) && (u32Val = IspLogGetEn(), u32Val & 1))
    {
        u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
        CamOsPrintf("[%s] wwdith=0x%x, wwidth_pixels=0x%x, wheight=0x%x\n", __FUNCTION__, (u32)u16Val, (u32)u16Val, (u32)nVal, pVal2);
    }
    u32Val3 = (u32)pMotionAttr->u32MotBaseWdmaAddr[0];
    u32Val = *(u32 *)((int)pMotionAttr->u32MotBaseWdmaAddr + 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WFIFOSIZE, 4);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WFIFOSTART, 0);
    pVal = ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0];
    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
    ISP_REG_WM(pVal, SGDMAW_REG_WWIDTH, u16Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WHEIGHT, nVal);
    pVal = ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0];
    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
    ISP_REG_WM(pVal, SGDMAW_REG_WPITCH, u16Val);
    pVal = ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0];
    u16Val = _ISP_TNR_CalReqNum(eDnrCompressLevel, pMotionAttr->u16InWidth);
    ISP_REG_WM(pVal, SGDMAW_REG_WWIDTH_PIXELS, u16Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR0, ((u32Val3 << 12) >> 0x10));
    u32Val2 = u32Val >> 0x14;
    u32Val = u32Val3 >> 0x14 | u32Val << 12;
    bVal = u32Val2 == 0;
    if (u32Val2 == 0)
    {
        bVal = u32Val < 0x10000;
    }
    if (!bVal)
    {
        u32Val = 0xffff;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR0_1, u32Val);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    return 0;
}

int HalIspTnrEngineConfig(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bEn)
{
    IspYuvCompressMode_e eCompress;

    switch (ISP_TNR_ConvertBitDepth(eDnrCompressLevel))
    {
    case eIspDNRBitDepth_8:
        eCompress = eIspYuvCompress_10to8;
        break;
    case eIspDNRBitDepth_6:
        eCompress = eIspYuvCompress_10to6;
        break;
    case eIspDNRBitDepth_dsc_0:
    case eIspDNRBitDepth_dsc_1:
    case eIspDNRBitDepth_dsc_2:
    case eIspDNRBitDepth_dsc_3:
    case eIspDNRBitDepth_dsc_4:
        eCompress = eIspYuvCompress_Dsc;
        break;
    default:
        eCompress = eIspYuvCompress_None;
        break;
    }

    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_60_1, eCompress != eIspYuvCompress_None);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_60_2, eCompress != eIspYuvCompress_None);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_TNR_COMP_MODE, eCompress != eIspYuvCompress_10to8);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_60_4, ISP_TNR_ConvertYuvFmt(eDnrCompressLevel) ? 1 : 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_60_5, 1);

    return 0;
}

int HalIspTnrEngineEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEn)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_60_0, bEn);

    return 0;
}

int HalIspTnrEngineReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    if (eResetFlag & 1)
    {
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE0, 1, ISP_HND(hnd)->isp_tnr_dma_cfg.sgwgrp_cfg,
                               ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0]);
        HalIspGenericRdmaReset(hnd, E_ISP_DMA_PIPE0, 1, ISP_HND(hnd)->isp_tnr_dma_cfg.sgrgrp_cfg,
                               ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0]);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_TNR_RSTZ, 0);
    }
    if (eResetFlag & 2)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_TNR_RSTZ, 1);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE0, 2, ISP_HND(hnd)->isp_tnr_dma_cfg.sgwgrp_cfg,
                               ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0]);
        HalIspGenericRdmaReset(hnd, E_ISP_DMA_PIPE0, 2, ISP_HND(hnd)->isp_tnr_dma_cfg.sgrgrp_cfg,
                               ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0]);
    }
    return 0;
}

int HalIspDnrEngineReset(HAL_ISP_HANDLE hnd, u32 u32DnrEngine, u32 eResetFlag)
{
    int s32Val;
    u32 u32Val;

    s32Val = _IspHalLogFlagEnabled(0x20);
    if ((s32Val != 0) && (u32Val = IspLogGetEn(), u32Val & 1))
    {
        CamOsPrintf("[%s] RST 3DNR\n", __FUNCTION__);
    }
    if (eResetFlag & 1)
    {
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE0, 1, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgwgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[0]);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE1, 1, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgwgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[1]);
        HalIspGenericRdmaReset(hnd, E_ISP_DMA_PIPE0, 1, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgrgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[0]);
        HalIspGenericRdmaReset(hnd, E_ISP_DMA_PIPE1, 1, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgrgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[1]);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_DNR0_RSTZ, 0);
        HalIspTnrEngineReset(hnd, 1);
    }
    if (eResetFlag & 2)
    {
        HalIspTnrEngineReset(hnd, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_DNR0_RSTZ, 1);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE0, 2, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgwgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[0]);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE1, 2, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgwgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[1]);
        HalIspGenericRdmaReset(hnd, E_ISP_DMA_PIPE0, 2, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgrgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[0]);
        HalIspGenericRdmaReset(hnd, E_ISP_DMA_PIPE1, 2, ISP_HND(hnd)->isp_3dnr_dma_cfg.sgrgrp_cfg,
                               ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[1]);
    }
    return 0;
}

void HalIspIrqResetIp(HAL_ISP_HANDLE hnd, u32 nResetIpFlag)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    MS_BOOL bLoadReg;
    int i;

    _HalIspCmdqSwitchForce(hnd, 1);

    if (nResetIpFlag & 0x100)
        _HalIspForceSetMaskAfifo(hnd, 0, 1);
    if (nResetIpFlag & 0x200)
        _HalIspForceSetMaskAfifo(hnd, 1, 1);
    if (nResetIpFlag & 0x400)
        _HalIspForceSetMaskAfifo(hnd, 2, 1);
    if (nResetIpFlag & 0x800)
        _HalIspForceSetMaskAfifo(hnd, 3, 1);

    if (nResetIpFlag & 0x10)
    {
        volatile ifado_reg_sgwdma *sgw_cfg_temp;
        volatile ifado_reg_sgrdma *sgr_cfg_temp;
        int bTempEn;
        u32 u32TimeOut;

        handle->isp0_cfg->reg_isp_dummy4 = 0;
        handle->isp_xvr_cfg->reg_isp_rdma00_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_rdma01_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_wdma00_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_wdma01_gated_clk_en = 0;
        handle->isp_xvr_cfg->reg_isp_wdma10_gated_clk_en = 0;

        for (i = 0; i < 2; i++)
        {
            sgw_cfg_temp = (i == 0) ? handle->isp_wdma_cfg[0].sgw_chn[0] : handle->isp_wdma_cfg[0].sgw_chn[1];
            sgw_cfg_temp->reg_wreq_rst = 1;
            handle->isp_wdma_cfg[0].sgwgrp_cfg->reg_axitest_sel = 0x60 + i;
            ISP_SG_WAIT_AXI_IDLE(handle->isp_wdma_cfg[0].sgwgrp_cfg, u32TimeOut);
            if (u32TimeOut == ISP_AXI_TIMEOUT)
                ISP_HAL_LOG("[w%d]axi timeout\n", i);
        }
        for (i = 0; i < 2; i++)
        {
            sgw_cfg_temp = (i == 0) ? handle->isp_wdma_cfg[0].sgw_chn[0] : handle->isp_wdma_cfg[0].sgw_chn[1];
            bTempEn = sgw_cfg_temp->reg_wdma_en;
            sgw_cfg_temp->reg_wdma_en = 1;
            sgw_cfg_temp->reg_wreq_rst = 1;
            sgw_cfg_temp->reg_swrst_eng = 1;
            sgw_cfg_temp->reg_swrst_axi = 1;
            sgw_cfg_temp->reg_swrst_top = 1;
            handle->isp_wdma_cfg[0].sgwgrp_cfg->reg_axitest_sel = 0x60 + i;
            ISP_SG_WAIT_AXI_IDLE(handle->isp_wdma_cfg[0].sgwgrp_cfg, u32TimeOut);
            if (u32TimeOut == ISP_AXI_TIMEOUT)
                ISP_HAL_LOG("[w%d]axi timeout\n", i);
            ISP_HAL_DBG(0x400000, "axi_w[%d][%d]\n", i, u32TimeOut);
            sgw_cfg_temp->reg_wreq_rst = 0;
            sgw_cfg_temp->reg_swrst_eng = 0;
            sgw_cfg_temp->reg_swrst_axi = 0;
            sgw_cfg_temp->reg_swrst_top = 0;
            sgw_cfg_temp->reg_wstatus_clr = 1;
            sgw_cfg_temp->reg_wevent_clr = 0xFF;
            sgw_cfg_temp->reg_waddr_fifo_push = 1;
            sgw_cfg_temp->reg_wdma_en = bTempEn;
        }
        for (i = 0; i < 2; i++)
        {
            sgr_cfg_temp = (i == 0) ? handle->isp_rdma_cfg[0].sgr_chn[0] : handle->isp_rdma_cfg[0].sgr_chn[1];
            bTempEn = sgr_cfg_temp->reg_rdma_en;
            sgr_cfg_temp->reg_rdma_en = 1;
            sgr_cfg_temp->reg_rreq_rst = 1;
            sgr_cfg_temp->reg_swrst_eng = 1;
            sgr_cfg_temp->reg_swrst_axi = 1;
            sgr_cfg_temp->reg_swrst_top = 1;
            handle->isp_rdma_cfg[0].sgrgrp_cfg->reg_axitest_sel = 0x60 + i;
            ISP_SG_WAIT_AXI_IDLE(handle->isp_rdma_cfg[0].sgrgrp_cfg, u32TimeOut);
            if (u32TimeOut == ISP_AXI_TIMEOUT)
                ISP_HAL_LOG("[r%d]axi timeout\n", i);
            ISP_HAL_DBG(0x400000, "axi_r[%d][%d]\n", i, u32TimeOut);
            sgr_cfg_temp->reg_rreq_rst = 0;
            sgr_cfg_temp->reg_swrst_eng = 0;
            sgr_cfg_temp->reg_swrst_axi = 0;
            sgr_cfg_temp->reg_swrst_top = 0;
            sgr_cfg_temp->reg_rstatus_clr = 1;
            sgr_cfg_temp->reg_revent_clr = 0xFF;
            sgr_cfg_temp->reg_raddr_fifo_push = 1;
            sgr_cfg_temp->reg_rdma_en = bTempEn;
        }

        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 1;
        handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 1;
        handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 1;
        handle->isp_rdma_cfg[0].sgr_chn[0]->reg_raddr_fifo_push = 1;
        handle->isp_rdma_cfg[0].sgr_chn[1]->reg_raddr_fifo_push = 1;
        handle->isp_wdma_cfg[0].sgw_chn[0]->reg_waddr_fifo_push = 1;
        handle->isp_wdma_cfg[0].sgw_chn[1]->reg_waddr_fifo_push = 1;
        handle->isp_xvr_cfg->reg_isp_wdma00_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_wdma01_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_wdma10_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_rdma00_gated_clk_en = 1;
        handle->isp_xvr_cfg->reg_isp_rdma01_gated_clk_en = 1;
        handle->isp0_cfg->reg_isp_dummy4 = 1;
    }

    if (nResetIpFlag & 0x1)
    {
        handle->isp0_cfg->reg_isp_yuvdma_gated_clk_en = 0;
        _HalIspCheckRstSgdma(hnd, 0);
        bLoadReg = handle->isp0_cfg->reg_load_reg;
        HalIspEnableDblBuf(hnd, E_ISP_PIPE_0, 0);
        handle->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en = 0;
        handle->isp_imgdma_cfg.sgw420_chn[0]->reg_wdma_en = 0;
        handle->isp_imgdma_cfg.sgw420_chn[1]->reg_wdma_en = 0;
        handle->isp_imgdma_cfg.sgw420_chn[2]->reg_wdma_en = 0;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 1;
        handle->isp_imgdma_cfg.dma420_cfg->reg_sc_frm_w_dma_en = 1;
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_IF_P0_RSTZ, 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_IF_P0_RSTZ, 1);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, 1);
        HalIspEnableDblBuf(hnd, E_ISP_PIPE_0, bLoadReg ? 0 : 1);
        _HalIspCheckRstSgdma(hnd, 1);

        ISP_REG_WM(handle->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
        ISP_REG_WM(handle->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR_FIFO_PUSH, 1);
        ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
        ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RADDR_FIFO_PUSH, 1);
        ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WADDR_FIFO_PUSH, 1);
        ISP_REG_WM(handle->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RADDR_FIFO_PUSH, 1);
        handle->isp_imgdma_cfg.sgw420_chn[0]->reg_wbase_clr = 1;
        handle->isp_imgdma_cfg.sgw420_chn[1]->reg_wbase_clr = 1;
        handle->isp_imgdma_cfg.sgw420_chn[2]->reg_wbase_clr = 1;
        ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_1ST_FRAME, 1);
        ISP_HAL_LOG(" %s Dev:%d 3DNR_1st_frame\n", __FUNCTION__, handle->nDevId);

        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE, 0x0002);
        ISP_REG_WM(handle->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_FORCE, 0x0040);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_MASK2, 0x7FFF);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE2, 0x8000);
    }

    if (nResetIpFlag & 0x4)
        HalIspDnrEngineReset(hnd, 1, E_ISP_DMA_RESET_ON | E_ISP_DMA_RESET_OFF);

    if (nResetIpFlag & 0x20)
    {
        bLoadReg = handle->isp0_cfg->reg_load_reg;
        HalIspEnableDblBuf(hnd, E_ISP_PIPE_0, 0);
        HalIspExtWdmaReset(hnd, E_ISP_DMA_RESET_ON | E_ISP_DMA_RESET_OFF);
        HalIspEnableDblBuf(hnd, E_ISP_PIPE_0, bLoadReg ? 0 : 1);
    }

    if (nResetIpFlag & 0x40)
        HalIspRotationReset(hnd, E_ISP_DMA_RESET_ON | E_ISP_DMA_RESET_OFF);

    if ((nResetIpFlag & 0x80) && (nResetIpFlag & 0xF00))
    {
        volatile ifado_reg_isp1 *pIsp1 = handle->isp1_cfg;
        u32 u32Aff = (nResetIpFlag & 0xF00) >> 8;
        u32 u32Wdma = 0;

        if (ISP_SRCP_IS_AFF(pIsp1, 0, u32Aff) || ISP_SRCP_IS_AFF(pIsp1, 1, u32Aff) || ISP_SRCP_IS_AFF(pIsp1, 2, u32Aff) || ISP_SRCP_IS_AFF(pIsp1, 3, u32Aff))
            u32Wdma |= 0x1;
        if (ISP_SRCP_IS_AFF(pIsp1, 4, u32Aff) || ISP_SRCP_IS_AFF(pIsp1, 5, u32Aff) || ISP_SRCP_IS_AFF(pIsp1, 6, u32Aff) || ISP_SRCP_IS_AFF(pIsp1, 7, u32Aff))
            u32Wdma |= 0x2;

        if (u32Wdma & 0x1)
        {
            while (handle->isp0_cfg->reg_irq_raw_status & 0x200)
                ;
            handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 1;
            ISP_HAL_LOG("\n~rw0~");
        }
        if (u32Wdma & 0x2)
        {
            handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_wdma1_rstz = 1;
            ISP_HAL_LOG("\n~rw1~");
        }
    }

    if (nResetIpFlag & 0x100)
        _HalIspForceSetMaskAfifo(hnd, 0, 0);
    if (nResetIpFlag & 0x200)
        _HalIspForceSetMaskAfifo(hnd, 1, 0);
    if (nResetIpFlag & 0x400)
        _HalIspForceSetMaskAfifo(hnd, 2, 0);
    if (nResetIpFlag & 0x800)
        _HalIspForceSetMaskAfifo(hnd, 3, 0);

    ISP_HAL_DBG(0x1000, "[rt]0x%x-\n", nResetIpFlag);

    if (_IspHalLogFlagEnabled(0x200000) && g_stIspInts[0].nIspIntCnt[6] == 3)
    {
        handle->isp0_cfg->reg_c_irq_mask |= 0x1C0;
        handle->isp0_cfg->reg_c_irq_mask2 |= 0x800;
        ISP_HAL_LOG("Mask Fifo & ROT INT...\n");
    }

    _HalIspCmdqSwitchForce(hnd, 0);
}

int HalIspDeinitSwIfWdma(HAL_ISP_HANDLE hnd)
{
    HalIspIrqResetIp(hnd, 0x10);
    HalIspIrqResetSwIf(hnd, E_ISP_PIPE_0, 0x01);
    HalIspIrqResetSwIf(hnd, E_ISP_PIPE_0, 0);
    HalIspIrqResetSwIf(hnd, E_ISP_PIPE_1, 0x01);
    HalIspIrqResetSwIf(hnd, E_ISP_PIPE_1, 0);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_0, 0);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_1, 0);
    return 0;
}

int HalIspTnrEngineUpdate(HAL_ISP_HANDLE hnd, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount)
{
    u16 u16Val;
    IspDNRBitDepth_e stIspDNRBitDepthe;
    int s32Val;
    u16 nVal;
    u32 u32Val;
    IspHalHandle_t *pVal;
    u32 u32Val2;

    pVal = hnd;
    u32Val2 = u32FrameCount;
    stIspDNRBitDepthe = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    u16Val = (u16)u32FrameCount;
    if (stIspDNRBitDepthe == eIspDNRBitDepth_6)
    {
        nVal = ~u16Val & 1;
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_EN_SWING_AUTO_EN, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_DE_SWING_ROUNDER_SEL, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_DPCM_SWING_ROUNDER_EN, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_EG_PMIN_SWING_ROUNDER_EN, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_EG_STEPSIZE_SWING_ROUNDER_EN, nVal);
        pVal = (HAL_ISP_HANDLE)8;
        u32Val = 1;
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_DE_EG_PMIN_SWING_ROUNDER_EN, u16Val & 1);
    }
    else if (stIspDNRBitDepthe - eIspDNRBitDepth_dsc_0 < 5)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_90_15, 0);
        pVal = (HAL_ISP_HANDLE)3;
        u32Val = 2;
        ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_90_0, 2 - (u16Val & 1));
    }
    else
    {
        u32Val = 0;
    }
    s32Val = _IspHalLogFlagEnabled(0x100);
    if ((s32Val != 0))
    {
        ISP_HAL_LOG("[%s] Mode=%d, Count=%d\n", __FUNCTION__, u32Val, u32FrameCount);
    }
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
    return eRotDirection == eIspRotationType_90;
}

int HalIspRotConfig(HAL_ISP_HANDLE hnd, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32TempRotBaseAddr;
    ss_miu_addr_t u32TempRotAddr;

    if (!handle)
        return -1;

    u32TempRotBaseAddr = (ptIspRotParam_t->u32RotBaseAddr + 0xFF) & ~0xFFULL;
    ISP_HAL_DBG(0x1, "[%s] RotFrameCnt=%u\n", __FUNCTION__, ptIspRotParam_t->u16RotFrameCount);

    if (ptIspRotParam_t->eRotType != eIspRotationType_0 && (ptIspRotParam_t->u32RotAction & 0x1))
    {
        HalIspRotationSwReset(hnd, 1);
        HalIspRotationSwReset(hnd, 0);
    }

    if (_HalIspRotIsRotType(ptIspRotParam_t->eRotType))
    {
        u32TempRotAddr = u32TempRotBaseAddr >> 4;
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_00, u32TempRotAddr & 0xFFFF);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_00_1, ISP_ADDR_H_CLAMP(u32TempRotAddr));
        ISP_HAL_DBG(0x1, "[%s] Rot Adr00=0x%x ", __FUNCTION__, u32TempRotAddr);

        u32TempRotBaseAddr += ptIspRotParam_t->u32RetAddr00Size;
        u32TempRotAddr = u32TempRotBaseAddr >> 4;
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_01, u32TempRotAddr & 0xFFFF);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_01_1, ISP_ADDR_H_CLAMP(u32TempRotAddr));
        ISP_HAL_DBG(0x1, "Rot Adr01=0x%x ", u32TempRotAddr);

        u32TempRotBaseAddr += ptIspRotParam_t->u32RetAddr01Size;
        u32TempRotAddr = u32TempRotBaseAddr >> 4;
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_10, u32TempRotAddr & 0xFFFF);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_10_1, ISP_ADDR_H_CLAMP(u32TempRotAddr));
        ISP_HAL_DBG(0x1, "Rot Adr10=0x%x ", u32TempRotAddr);

        u32TempRotBaseAddr += ptIspRotParam_t->u32RetAddr10Size;
        u32TempRotAddr = u32TempRotBaseAddr >> 4;
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_11, u32TempRotAddr & 0xFFFF);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_11_1, ISP_ADDR_H_CLAMP(u32TempRotAddr));
        ISP_HAL_DBG(0x1, "Rot Adr11=0x%x\n", u32TempRotAddr);
    }

    if (_HalIspRotIsRotType(ptIspRotParam_t->eRotType))
    {
        u32 u32TempHblk = ISP_ROT_HBLK(ptIspRotParam_t->u16FrameHeight);

        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_HBLK, u32TempHblk);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_SLICE_NUM_M1, ptIspRotParam_t->u16RetSliceNumM1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_MIU_RD_CNT, ptIspRotParam_t->u16RetMiuRdCnt);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WIDTH_0, ptIspRotParam_t->u16RetWidth0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_PITCH_00, ptIspRotParam_t->u16RetPitch00);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_PITCH_01, ptIspRotParam_t->u16RetPitch01);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_SIZE_00, ptIspRotParam_t->u16RetExtra0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_SIZE_01, ptIspRotParam_t->u16RetExtra0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WIDTH_1, ptIspRotParam_t->u16RetWidth1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_PITCH_10, ptIspRotParam_t->u16RetPitch10);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_PITCH_11, ptIspRotParam_t->u16RetPitch11);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_SIZE_10, ptIspRotParam_t->u16RetExtra1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_SIZE_11, ptIspRotParam_t->u16RetExtra1);
        ISP_HAL_DBG(0x1, "[ROT Slice=%d, MiuRdCnt=%d]\n", ptIspRotParam_t->u16RetSliceNumM1, ptIspRotParam_t->u16RetMiuRdCnt);
        ISP_HAL_DBG(0x1, "[%d, %d, %d, %d, %d]\n", ptIspRotParam_t->u16RetWidth0, ptIspRotParam_t->u16RetPitch00, ptIspRotParam_t->u16RetPitch01, ptIspRotParam_t->u16RetExtra0, ptIspRotParam_t->u16RetExtra0);
        ISP_HAL_DBG(0x1, "[%d, %d, %d, %d, %d]\n", ptIspRotParam_t->u16RetWidth1, ptIspRotParam_t->u16RetPitch10, ptIspRotParam_t->u16RetPitch11, ptIspRotParam_t->u16RetExtra1, ptIspRotParam_t->u16RetExtra1);

        if (!ptIspRotParam_t->u16RetIsPingPong)
        {
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_W, ptIspRotParam_t->u16RotFrameCount & 0x1);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_R, ptIspRotParam_t->u16RotFrameCount & 0x1);
            ISP_HAL_DBG(0x1, "[Id_w=%d, Id_r=%d]\n", ptIspRotParam_t->u16RotFrameCount & 0x1, ptIspRotParam_t->u16RotFrameCount & 0x1);

            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_00, ptIspRotParam_t->u16_reg_rot_ofs_w_00);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_01, ptIspRotParam_t->u16_reg_rot_ofs_w_01);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_10, ptIspRotParam_t->u16_reg_rot_ofs_w_10);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_11, ptIspRotParam_t->u16_reg_rot_ofs_w_11);
            ISP_HAL_DBG(0x1, "[R=%d, %d, %d, %d]\n", ptIspRotParam_t->u16_reg_rot_ofs_w_00, ptIspRotParam_t->u16_reg_rot_ofs_w_01, ptIspRotParam_t->u16_reg_rot_ofs_w_10, ptIspRotParam_t->u16_reg_rot_ofs_w_11);

            ptIspRotParam_t->u16_reg_rot_ofs_w_00 = ISP_ROT_NEXT_OFS(ptIspRotParam_t->u16_reg_rot_ofs_w_00, ptIspRotParam_t->u16RetWidth0, ptIspRotParam_t->u16RetPitch00);
            ptIspRotParam_t->u16_reg_rot_ofs_w_01 = ISP_ROT_NEXT_OFS(ptIspRotParam_t->u16_reg_rot_ofs_w_01, ptIspRotParam_t->u16RetWidth0, ptIspRotParam_t->u16RetPitch01);
            ptIspRotParam_t->u16_reg_rot_ofs_w_10 = ISP_ROT_NEXT_OFS(ptIspRotParam_t->u16_reg_rot_ofs_w_10, ptIspRotParam_t->u16RetWidth1, ptIspRotParam_t->u16RetPitch10);
            ptIspRotParam_t->u16_reg_rot_ofs_w_11 = ISP_ROT_NEXT_OFS(ptIspRotParam_t->u16_reg_rot_ofs_w_11, ptIspRotParam_t->u16RetWidth1, ptIspRotParam_t->u16RetPitch11);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_00, ptIspRotParam_t->u16_reg_rot_ofs_w_00);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_01, ptIspRotParam_t->u16_reg_rot_ofs_w_01);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_10, ptIspRotParam_t->u16_reg_rot_ofs_w_10);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_11, ptIspRotParam_t->u16_reg_rot_ofs_w_11);
            ISP_HAL_DBG(0x1, "[W=%d, %d, %d, %d]\n", ptIspRotParam_t->u16_reg_rot_ofs_w_00, ptIspRotParam_t->u16_reg_rot_ofs_w_01, ptIspRotParam_t->u16_reg_rot_ofs_w_10, ptIspRotParam_t->u16_reg_rot_ofs_w_11);
        }
        else
        {
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_W, 0);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_R, 1);
            ISP_HAL_DBG(0x1, "[Id_w=0, Id_r=1]\n");
            if (ptIspRotParam_t->u16RotFrameCount & 0x1)
            {
                ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_00, 0);
                ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_00, ptIspRotParam_t->u16RetWidth0);
                ISP_HAL_DBG(0x1, "[ofs_w_00=0, ofs_r_00=%d]\n", ptIspRotParam_t->u16RetWidth0);
            }
            else
            {
                ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_00, ptIspRotParam_t->u16RetWidth0);
                ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_00, 0);
                ISP_HAL_DBG(0x1, "[ofs_w_00=%d, ofs_r_00=0]\n", ptIspRotParam_t->u16RetWidth0);
            }
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_SIZE_00, ptIspRotParam_t->u16RetPitch00 - ptIspRotParam_t->u16RetWidth0);
        }
    }
    else
    {
        u32 u32TempHblk = ISP_ROT_HBLK(ptIspRotParam_t->u16FrameWidth);

        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_HBLK, u32TempHblk);
    }

    if (ptIspRotParam_t->u16IsMultiMode)
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_AUTO_MD, ptIspRotParam_t->u16RetIsPingPong ? 2 : 0);
    else
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_AUTO_MD, ptIspRotParam_t->u16RetIsPingPong ? 3 : 1);

    ptIspRotParam_t->u16RotFrameCount++;

    return 0;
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (eRotDirection)
    {
    case eIspRotationType_0:
    case eIspRotationType_90:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DATA_DIR, 0);
        break;
    case eIspRotationType_180:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DATA_DIR, 2);
        break;
    case eIspRotationType_270:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DATA_DIR, 1);
        break;
    case eIspRotationType_Mirror:
    case eIspRotationType_270_Mirror:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DATA_DIR, 0);
        break;
    case eIspRotationType_Flip:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DATA_DIR, 2);
        break;
    case eIspRotationType_90_Mirror:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_MIRROR_EN, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DATA_DIR, 1);
        break;
    default:
        return -1;
    }
    ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DMA_EN, HalIspRotEngineMode(eRotDirection) ? 1 : 0);

    return 0;
}

u32 HalIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost)
{
    u16 u16FrameWidth = ptIspRotParam_t->u16FrameWidth;
    u16 u16FrameHeight = ptIspRotParam_t->u16FrameHeight;
    u16 u16ParamMaxFps = ptIspRotParam_t->u16Fps;
    u16 u16ParamSliceRatio = ptIspRotParam_t->u16SliceRatio;
    u16 u16ParamExtraEn = ptIspRotParam_t->u16ExtraEn;
    u16 u16ParamClockRatioBeta = ptIspRotParam_t->u16ClockRatioBeta;
    u64 u64IspClock;
    u64 u64FrameClock;
    u64 u64FrameClockAfterRot = 0;
    u16 u16WidthHeightRatio;
    u16 u16SliceNumM1;
    u16 u16IsPingPong = 0;
    u16 u16Height_r;
    u16 u16MiuRdCnt;
    u16 u16Width0;
    u16 u16ClockRatio0;
    u16 u16ClockRatioBeta0;
    u16 u16Extra0 = 0;
    u16 u16Width1 = 0;
    u16 u16ClockRatio1 = 0;
    u16 u16ClockRatioBeta1 = 0;
    u16 u16Extra1 = 0;
    u32 u32TotalBlockSize = 0;
    u32 u32IspFreq;
    u8 u8IspClkEn;

    HalClkgenGetFreq(0, E_CLKGEN_ID_ISP_IMG, &u32IspFreq, &u8IspClkEn);
    u64IspClock = (u64)u32IspFreq * 1000000;
    ISP_HAL_DBG(0x2, "[IspClk=%lld, Freq=%d, En=%d]\n", u64IspClock, u32IspFreq, u8IspClkEn);

    if (u16FrameWidth > 4680 || u16FrameHeight > 3504 || u16ParamMaxFps > 120 || u16ParamSliceRatio > 2000 || u16ParamExtraEn > 1 || u16ParamClockRatioBeta > 2000)
    {
        ISP_HAL_ERR("[%s] Param error...\n", __FUNCTION__);
        return 0;
    }
    ISP_HAL_DBG(0x2, "[%s] W=%d, H=%d, Fps=%d, SliceRatio=%d, ExtraEn=%d, ClockRatioBeta=%d, Type=%d\n", __FUNCTION__, u16FrameWidth, u16FrameHeight, u16ParamMaxFps, u16ParamSliceRatio, u16ParamExtraEn, u16ParamClockRatioBeta, ptIspRotParam_t->eRotType);

    if (_IspHalLogFlagEnabled(0x10))
        u16ParamExtraEn = 1;

    u16MiuRdCnt = (u16FrameWidth + 7) >> 3;

    if (_HalIspRotIsRotType(ptIspRotParam_t->eRotType))
    {
        u16WidthHeightRatio = (u32)(u16FrameWidth * 1000) / u16FrameHeight;
        u16SliceNumM1 = (u16WidthHeightRatio > u16ParamSliceRatio) ? 1 : 0;
        u16Height_r = (u16FrameHeight + 7) >> 3;

        u16Width0 = u16SliceNumM1 ? ((u16MiuRdCnt + 1) >> 1) : u16MiuRdCnt;
        u16ClockRatio0 = (u32)(u16Height_r * 1000) / u16Width0;
        u16ClockRatio0 = (u16ClockRatio0 < 1000) ? 1000 : u16ClockRatio0;
        u16ClockRatioBeta0 = u16ClockRatio0;
        if (u16ParamExtraEn && u16ParamClockRatioBeta < u16ClockRatio0)
        {
            u16ClockRatioBeta0 = u16ParamClockRatioBeta;
            u16Extra0 = u16Width0 - (u32)(u16Width0 * u16ClockRatioBeta0) / u16ClockRatio0;
        }

        if (u16SliceNumM1)
        {
            u16Width1 = (u16FrameWidth + 7) >> 4;
            u16ClockRatio1 = (u32)(u16Height_r * 1000) / u16Width1;
            u16ClockRatio1 = (u16ClockRatio1 < 1000) ? 1000 : u16ClockRatio1;
            u16ClockRatioBeta1 = u16ClockRatio1;
            if (u16ParamExtraEn && u16ParamClockRatioBeta < u16ClockRatio1)
            {
                u16ClockRatioBeta1 = u16ParamClockRatioBeta;
                u16Extra1 = u16Width1 - (u32)(u16Width1 * u16ClockRatioBeta1) / u16ClockRatio1;
            }
        }
        ISP_HAL_DBG(0x2, "[wh_ratio=%d, slice_num=%d, height_r=%d]\n", u16WidthHeightRatio, u16SliceNumM1, u16Height_r);
        ISP_HAL_DBG(0x2, "[width0=%d, clock_ratio_0=%d, clock_ratio_beta_0=%d, extra0=%d]\n", u16Width0, u16ClockRatio0, u16ClockRatioBeta0, u16Extra0);
        ISP_HAL_DBG(0x2, "[width1=%d, clock_ratio_1=%d, clock_ratio_beta_1=%d, extra1=%d]\n", u16Width1, u16ClockRatio1, u16ClockRatioBeta1, u16Extra1);

        u64FrameClock = ((u64)u16FrameWidth * u16FrameHeight * u16ParamMaxFps * 1200) / 1000;
        if (u16IsRealTimeMode)
        {
            u64FrameClockAfterRot = (u64FrameClock * u16ClockRatio0) / 1000;
            ISP_HAL_DBG(0x2, "[AfterClk=%lld, FrameClk=%lld]\n", u64FrameClockAfterRot, u64FrameClock);
            if (u64FrameClockAfterRot <= u64IspClock && _IspHalLogFlagEnabled(0x10))
            {
                ISP_HAL_DBG(0x2, "[Extra 0 + 1 to 0]\n");
                u16Extra0 = 0;
                u16Extra1 = 0;
            }
            else
            {
                u64FrameClockAfterRot = (u64FrameClock * u16ClockRatioBeta0) / 1000;
                if (u64FrameClockAfterRot > u64IspClock)
                    ISP_HAL_LOG("[%s] ROT_NOITCE! Isp RT(%lld, %lld).", __FUNCTION__, u64IspClock, u64FrameClockAfterRot);
            }
            if (u16IsCalClockCost)
                g_u64FrameClockTotalCosted = u64FrameClockAfterRot;
        }
        else
        {
            u64FrameClockAfterRot = (u64FrameClock * u16ClockRatioBeta0) / 1000;
            ISP_HAL_DBG(0x2, "[AfterClk=%lld, FrameClk=%lld]\n", u64FrameClockAfterRot, u64FrameClock);
            if (g_u64FrameClockTotalCosted + u64FrameClockAfterRot > u64IspClock)
                ISP_HAL_LOG("[%s] ROT_NOITCE! Isp FM(%lld, %lld, %lld).", __FUNCTION__, u64IspClock, g_u64FrameClockTotalCosted, u64FrameClockAfterRot);
            if (u16IsCalClockCost)
                g_u64FrameClockTotalCosted += u64FrameClockAfterRot;
        }

        {
            u16 u16Pitch00 = u16Width0 + u16Extra0;
            u16 u16Pitch01 = u16Width0 + u16Extra0;
            u16 u16BlockPitch00 = (u16Pitch00 + 15) >> 4;
            u16 u16BlockWidth0 = (u16Width0 + 15) >> 4;
            u16 u16BlockPitch01 = (u16Pitch01 + 15) >> 4;
            s16 s16BlockHeight0 = (u16Height_r - u16Width0 + 7) / 8;
            u32 u32Addr00Size;
            u32 u32Addr01Size;
            u32 u32BlockSize0;
            u16 u16Pitch10 = u16Width1 + u16Extra1;
            u16 u16Pitch11 = u16Width1 + u16Extra1;
            u16 u16BlockPitch10 = (u16Pitch10 + 15) >> 4;
            u16 u16BlockWidth1 = (u16Width1 + 15) >> 4;
            u16 u16BlockPitch11 = (u16Pitch11 + 15) >> 4;
            s16 s16BlockHeight1 = (u16Height_r - u16Width1 + 7) / 8;
            u32 u32Addr10Size;
            u32 u32Addr11Size;
            u32 u32BlockSize1;

            s16BlockHeight0 = (s16BlockHeight0 < 0) ? 0 : s16BlockHeight0;
            u32Addr00Size = u16BlockPitch00 * u16BlockPitch00 * 16384;
            u32Addr01Size = u16BlockPitch01 * s16BlockHeight0 * 8192;
            u32BlockSize0 = u32Addr00Size + u32Addr01Size;
            ISP_HAL_DBG(0x2, "[pitch00=%d, BlockPitch00=%d, BlockWidth0=%d, BlockPitch01=%d, BlockHeight0=%d, BlockSize0=%d]\n", u16Pitch00, u16BlockPitch00, u16BlockWidth0, u16BlockPitch01, s16BlockHeight0, u32BlockSize0);
            ISP_HAL_DBG(0x2, "[Addr00Size=%d, Addr01Size=%d\n", u32Addr00Size, u32Addr01Size);

            s16BlockHeight1 = (s16BlockHeight1 < 0) ? 0 : s16BlockHeight1;
            u32Addr10Size = u16BlockPitch10 * u16BlockPitch10 * 16384;
            u32Addr11Size = u16BlockPitch11 * s16BlockHeight1 * 8192;
            u32BlockSize1 = u32Addr10Size + u32Addr11Size;
            ISP_HAL_DBG(0x2, "[pitch10=%d, BlockPitch10=%d, BlockWidth1=%d, BlockPitch11=%d, BlockHeight1=%d, BlockSize1=%d]\n", u16Pitch10, u16BlockPitch10, u16BlockWidth1, u16BlockPitch11, s16BlockHeight1, u32BlockSize1);
            ISP_HAL_DBG(0x2, "[Addr10Size=%d, Addr11Size=%d\n", u32Addr10Size, u32Addr11Size);

            ptIspRotParam_t->u16RetExtra0 = u16Extra0;
            ptIspRotParam_t->u16RetWidth0 = u16Width0;
            ptIspRotParam_t->u16RetPitch00 = u16Pitch00;
            ptIspRotParam_t->u16RetPitch01 = u16Pitch01;
            ptIspRotParam_t->u32RetAddr00Size = u32Addr00Size;
            ptIspRotParam_t->u32RetAddr01Size = u32Addr01Size;
            ptIspRotParam_t->u16RetExtra1 = u16Extra1;
            ptIspRotParam_t->u16RetWidth1 = u16Width1;
            ptIspRotParam_t->u16RetPitch10 = u16Pitch10;
            ptIspRotParam_t->u16RetPitch11 = u16Pitch11;
            ptIspRotParam_t->u32RetAddr10Size = u32Addr10Size;
            ptIspRotParam_t->u32RetAddr11Size = u32Addr11Size;
            u32TotalBlockSize = u32BlockSize0 + u32BlockSize1;
        }

        if (u32TotalBlockSize)
        {
            u16 u16DramSizeRatio = (u32TotalBlockSize * 1000) / (u16FrameWidth * u16FrameHeight);

            ISP_HAL_DBG(0x2, "[DramSizeRatio=%d]\n", u16DramSizeRatio);
            if (u16DramSizeRatio >= 2000)
            {
                u16 u16Pitch00 = u16MiuRdCnt * 2;
                u16 u16Pitch01 = u16MiuRdCnt * 2;
                u16 u16BlockPitch00 = (u16Pitch00 + 15) >> 4;
                u16 u16BlockWidth0 = (u16MiuRdCnt + 15) >> 4;
                u16 u16BlockPitch01 = (u16Pitch01 + 15) >> 4;
                u16 u16BlockHeight00 = (((u16Height_r < u16MiuRdCnt) ? u16Height_r : u16MiuRdCnt) + 7) >> 3;
                s16 s16BlockHeight01 = (u16Height_r - u16MiuRdCnt + 7) / 8;
                u32 u32Addr00Size;
                u32 u32Addr01Size;
                u32 u32BlockSize0;

                s16BlockHeight01 = (s16BlockHeight01 < 0) ? 0 : s16BlockHeight01;
                u32Addr00Size = u16BlockPitch00 * u16BlockHeight00 * 16384;
                u32Addr01Size = u16BlockPitch01 * s16BlockHeight01 * 8192;
                u32BlockSize0 = u32Addr00Size + u32Addr01Size;
                u32TotalBlockSize = u32BlockSize0;
                u16IsPingPong = 1;
                u16SliceNumM1 = 0;
                ISP_HAL_DBG(0x2, "[pitch00=%d, BlockPitch00=%d, BlockWidth0=%d, BlockPitch01=%d, BlockHeight00=%d, BlockHeight01=%d, BlockSize0=%d]\n", u16Pitch00, u16BlockPitch00, u16BlockWidth0, u16BlockPitch01, u16BlockHeight00, s16BlockHeight01, u32BlockSize0);
                u16DramSizeRatio = (u32TotalBlockSize * 1000) / (u16FrameWidth * u16FrameHeight);
                ISP_HAL_DBG(0x2, "[PingPong=%d, After DramSizeRatio=%d]\n", u16IsPingPong, u16DramSizeRatio);

                ptIspRotParam_t->u16RetExtra0 = u16Extra0;
                ptIspRotParam_t->u16RetWidth0 = u16MiuRdCnt;
                ptIspRotParam_t->u16RetPitch00 = u16Pitch00;
                ptIspRotParam_t->u16RetPitch01 = u16Pitch01;
                ptIspRotParam_t->u32RetAddr00Size = u32Addr00Size;
                ptIspRotParam_t->u32RetAddr01Size = u32Addr01Size;
                ptIspRotParam_t->u16RetExtra1 = 0;
                ptIspRotParam_t->u16RetWidth1 = 0;
                ptIspRotParam_t->u16RetPitch10 = 0;
                ptIspRotParam_t->u16RetPitch11 = 0;
                ptIspRotParam_t->u32RetAddr10Size = 0;
                ptIspRotParam_t->u32RetAddr11Size = 0;
            }
        }
        ptIspRotParam_t->u16RetIsPingPong = u16IsPingPong;
        ptIspRotParam_t->u16RetSliceNumM1 = u16SliceNumM1;
    }

    ptIspRotParam_t->u16RetMiuRdCnt = u16MiuRdCnt;
    ptIspRotParam_t->u64RetFrameClockAfterRot = u64FrameClockAfterRot;
    ISP_HAL_DBG(0x2, "[u64RetFrameClockAfterRot=%lld, u16RetSliceNumM1=%d, u16RetIsPingPong=%d, u16RetMiuRdCnt=%d\n", ptIspRotParam_t->u64RetFrameClockAfterRot, ptIspRotParam_t->u16RetSliceNumM1, ptIspRotParam_t->u16RetIsPingPong, ptIspRotParam_t->u16RetMiuRdCnt);
    ISP_HAL_DBG(0x2, "[%d, %d, %d, %d, %d, %d\n", ptIspRotParam_t->u16RetExtra0, ptIspRotParam_t->u16RetWidth0, ptIspRotParam_t->u16RetPitch00, ptIspRotParam_t->u16RetPitch01, ptIspRotParam_t->u32RetAddr00Size, ptIspRotParam_t->u32RetAddr01Size);
    ISP_HAL_DBG(0x2, "[%d, %d, %d, %d, %d, %d\n", ptIspRotParam_t->u16RetExtra1, ptIspRotParam_t->u16RetWidth1, ptIspRotParam_t->u16RetPitch10, ptIspRotParam_t->u16RetPitch11, ptIspRotParam_t->u32RetAddr10Size, ptIspRotParam_t->u32RetAddr11Size);
    ISP_HAL_DBG(0x2, "[%s] Size=%d\n", __FUNCTION__, u32TotalBlockSize);

    return u32TotalBlockSize + 256;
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
    return 0;
}

u32 HalIspWdrGetSmallLv2BufSize(void)
{
    return 0;
}

u32 HalIspWdrGetSmallLv3BufSize(void)
{
    return 0;
}

u32 HalIspWdrGetSmallBufSize(void)
{
    u32 u32Val;

    u32Val = HalIspWdrGetBigBufSize();
    return u32Val << 1;
}

int HalIspWdrReset(HAL_ISP_HANDLE hnd, u32 eResetFlag)
{
    return 0;
}

void HalIspWdrSetBigBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    return;
}

void HalIspWdrSetSmallBaseAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    return;
}

void HalIspWdrSetMloadBuffer(HAL_ISP_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_FC_0, ((u32)((int)u32Buffer << 12) >> 0x10));
    ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_FE_0, (u32Buffer >> 0x10) >> 4 | (u16)((int)(u32Buffer >> 0x20) << 12));
    return;
}

void HalIspWdrSetLocalSizeEX(HAL_ISP_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
}

int HalIspWdrMultipleFrameEnable(HAL_ISP_HANDLE hnd, MS_BOOL bEnable)
{
    u16 nVal;

    nVal = (u16)bEnable;
    if (bEnable != 0)
    {
        nVal = 1;
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_WDR_BG1_SIGMA_0_5_MSK, nVal);
    return 0;
}

int HalIspWdrTrigger1stFrame(HAL_ISP_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_WDR_FRAME_1ST_EN, 1);

    return 0;
}

int HalIspWdrSetWdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable)
{
    return 0;
}

int HalIspWdrSetRdmaConfig(HAL_ISP_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable)
{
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

u32 HalIspVifGetSensorMask(HAL_ISP_HANDLE hnd)
{
    u32 u32Mask = 0;
    u32 u32Bank;
    u32 u32Base;
    u32 i;
    u32 j;

    if (!hnd)
        return 0;

    u32Base = ISP_HND(hnd)->nDevId ? 0x170000 : 0x130000;
    for (i = 0; i < 3; i++)
    {
        switch (i)
        {
        case 0:
            u32Bank = u32Base + 0x800;
            break;
        case 1:
            u32Bank = u32Base + 0x900;
            break;
        default:
            u32Bank = u32Base + 0xA00;
            break;
        }

        for (j = 0; j < 4; j++)
        {
            if (HalIspReadRegWithBankAddr(u32Bank + 0x10 + j * 2))
                u32Mask |= 1 << (i * 4 + j);
        }
    }

    return u32Mask;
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
    return 0;
}

MS_BOOL HalIspGetRawIspIdle(HAL_ISP_HANDLE hnd)
{
    return (ISP_HND(hnd)->isp0_cfg->reg_irq_raw_status >> 10) & 0x1;
}

MS_BOOL HalIspGetInputMask(HAL_ISP_HANDLE hnd, u32 ch)
{
    MS_BOOL bCurVal = 0;

    if (ch == 0)
        bCurVal = ISP_HND(hnd)->isp0_cfg->reg_isp_p0_mask_status;
    else if (ch == 1)
        bCurVal = ISP_HND(hnd)->isp0_cfg->reg_isp_p1_mask_status;

    return bCurVal;
}

MS_BOOL HalIspInputMask(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    MS_BOOL bCurVal = 0;

    if (ch == 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_P0_MASK_FRAME_IN, OnOff ? 1 : 0);
        bCurVal = ISP_HND(hnd)->isp0_cfg->reg_isp_p0_mask_status;
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P0_MASK, 0);
    }
    else if (ch == 1)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_P1_MASK_FRAME_IN, OnOff ? 1 : 0);
        bCurVal = ISP_HND(hnd)->isp0_cfg->reg_isp_p1_mask_status;
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P1_MASK, 0);
    }

    return bCurVal;
}

int HalIspInitReg(HAL_ISP_HANDLE hnd)
{
    int s32Val;

    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ICP_ACK_TIE1, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LDC_ACK_TIE1, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_AE_IN_MODE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_AWB_IN_MODE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_SEG0_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_SEG1_P0_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_SEG1_P1_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_SEG2_EN, 1);
    HalIspInputMask(hnd, 0, 0x01);
    HalIspInputMask(hnd, 1, 0x01);
    HalIspInputMask(hnd, 2, 0x01);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_BAY_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_PXL_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DPC_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LSC_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_CI_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SHP_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUV_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUVDMA_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LDC_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SCAFIFO_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_TNR_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr0_cfg, DNR00_REG_MCG_DMA_DISABLE, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_TNR_GATED_CLK_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ROT_GATED_CLK_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_LSC_WP_HGATED_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DNR0_GATED_CLK_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_WDR_GATED_CLK_EN, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_LDC_GATED_CLK_EN, 0);
    s32Val = _IspHalLogFlagEnabled(0x100000);
    if (s32Val != 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 1);
    }
    if (g_u8WdrEnable == 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_WDR_BG1_SIGMA_0_MSK, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_wdr1_cfg, WDR1_REG_WDR_BG1_SIGMA_0_11_MSK, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, 0);
    }
    HalIspDmaFbdEnable(hnd, E_ISP_DMA_PIPE0, 0);
    HalIspDmaFbdEnable(hnd, E_ISP_DMA_PIPE1, 0);
    HalIspDmaFbdEnable(hnd, E_ISP_DMA_PIPE2, 0);
    HalIspDmaFbdEnable(hnd, E_ISP_DMA_PIPE3, 0);
    HalIspDmaFbcVsyncSelection(hnd, E_ISP_FBC_VSYNC_RIU_CTRL);
    ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].dmar_top_cfg, DMAG_FBD_REG_DE_BYPASS_EN, 1);
    HalIspIqInitCfg(hnd);
    ISP_HAL_LOG("[%s] Notice! Init IQ here......\n", __FUNCTION__);
    HalIspWriteRegWithBankAddr(0x132500, 1);
    HalIspWriteRegWithBankAddr(0x133920, 1);
    HalIspWriteRegWithBankAddr(0x133924, 1);
    HalIspWriteRegWithBankAddr(0x133926, 0x11);
    HalIspWriteRegWithBankAddr(0x13392a, 0x1c2);
    HalIspWriteRegWithBankAddr(0x13392c, 0x1e87);
    HalIspWriteRegWithBankAddr(0x13392e, 0x1fb7);
    HalIspWriteRegWithBankAddr(0x133930, 0x107);
    HalIspWriteRegWithBankAddr(0x133932, 0x204);
    HalIspWriteRegWithBankAddr(0x133934, 100);
    HalIspWriteRegWithBankAddr(0x133936, 0x1f68);
    HalIspWriteRegWithBankAddr(0x133938, 0x1ed6);
    HalIspWriteRegWithBankAddr(0x13393a, 0x1c2);
    HalIspWriteRegWithBankAddr(0x133ed0, 6);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CBS_BRI, 0x80);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_Y_OFSET8, 0x10);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_CB_OFSET8, 0x80);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_CR_OFSET8, 0x80);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A11, 0xcc4);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A12, 0x950);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A13, 0x3ffc);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A21, 0x397e);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A22, 0x950);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A23, 0x3cde);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A31, 0x3ffe);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A32, 0x950);
    ISP_REG_WM(ISP_HND(hnd)->isp_imgdma_cfg.dma420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A33, 0x1024);
    if (ISP_HND(hnd)->isp_wdma_cfg[0].sgw_chn[0] != (volatile ifado_reg_sgwdma *)0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].sgr_chn[0], SGDMAR_REG_CRC_MODE, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].sgr_chn[0], SGDMAR_REG_REVENT_MASK, 0xbf);
    }
    if (ISP_HND(hnd)->isp_wdma_cfg[0].sgw_chn[1] != (volatile ifado_reg_sgwdma *)0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].sgr_chn[1], SGDMAR_REG_CRC_MODE, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].sgr_chn[1], SGDMAR_REG_REVENT_MASK, 0xbf);
    }
    if (ISP_HND(hnd)->isp_wdma_cfg[0].sgw_chn[2] != (volatile ifado_reg_sgwdma *)0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].sgr_chn[2], SGDMAR_REG_CRC_MODE, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_rdma_cfg[0].sgr_chn[2], SGDMAR_REG_REVENT_MASK, 0xbf);
    }
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_REVENT_MASK, 0xbf);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_CRC_MODE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WEVENT_MASK, 0xff);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_CRC_MODE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WREQMAX, 0x1ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WREQTH, 0x37);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WSIZE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RREQMAX, 0x1ff);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RREQTH, 0x37);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RSIZE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DOC_CLK_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_ISP_DOCTOR_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WREQTH, 0x37);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[0], SGDMAW_REG_WSIZE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WREQTH, 0x37);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgw_chn[1], SGDMAW_REG_WSIZE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RREQTH, 0x37);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[0], SGDMAR_REG_RSIZE, 2);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RREQTH, 0x37);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr_dma_cfg.sgr_chn[1], SGDMAR_REG_RSIZE, 2);
    return 0;
}

int HalIspInitSwIfWdma(HAL_ISP_HANDLE hnd)
{
    if (hnd != (HAL_ISP_HANDLE)0)
    {
        HalIspInputMask(hnd, 0, 0x01);
        HalIspInputMask(hnd, 1, 0x01);
        HalIspInputMask(hnd, 2, 0x01);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWFETCH_MODE, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWFETCH_MODE, 1);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP0_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP0_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP1_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP1_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP2_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP2_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP3_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP3_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP4_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP4_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP5_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP5_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP6_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP6_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP7_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP7_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP8_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP8_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP9_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP9_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP10_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP10_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP11_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP11_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP12_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP12_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP13_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP13_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP14_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP14_VC_SEL, 3);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP15_AFF_SEL, 4);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP15_VC_SEL, 3);
        HalIspDmaFbcEnable(hnd, E_ISP_DMA_PIPE0, 0);
        HalIspDmaFbcVsyncSelection(hnd, E_ISP_FBC_VSYNC_RIU_CTRL);
        HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_0, 0x01);
        HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_1, 0x01);
        HalIspIrqResetSwIf(hnd, E_ISP_PIPE_0, 0x01);
        HalIspIrqResetSwIf(hnd, E_ISP_PIPE_0, 0);
        HalIspIrqResetSwIf(hnd, E_ISP_PIPE_1, 0x01);
        HalIspIrqResetSwIf(hnd, E_ISP_PIPE_1, 0);
        HalIspIrqResetIp(hnd, 0x10);
    }
    return 0;
}





void HalIspInputMaskRegShadow(HAL_ISP_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (ch == 0)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P0_MASK, OnOff ? 0 : 1);
    else if (ch == 1)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P1_MASK, OnOff ? 0 : 1);
    else if (ch == 2)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P2_MASK, OnOff ? 0 : 1);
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
    u32 u32Val;
    u16 nVal;
    u32 u32Val2;
    int s32Val;

    u32Val2 = 0;
    if ((u32Event & 1) != 0)
    {
        u32Val2 = 2;
    }
    if (u32Event & 2)
    {
        u32Val2 |= 0x80;
    }
    s32Val = 0;
    if ((u32Event & 4) != 0)
    {
        s32Val = 0x8000;
    }
    if ((u32Event & 8) && (u32Val = IspLogGetEn(), u32Val & 2))
    {
        CamOsPrintf("[%s][%d] error, missing CMDQ event!!!\n", __FUNCTION__, 0x2ae6);
    }
    if (u32Event & 0x40)
    {
        u32Val2 |= 0x8000;
    }
    u32Val = 0;
    if ((u32Event & 0x80) != 0)
    {
        u32Val = 8;
    }
    if (u32Event & 0x400)
    {
        u32Val |= 0x4000;
    }
    nVal = 0;
    if ((u32Event & 0x800) != 0)
    {
        nVal = 0x40;
    }
    if (u32Val != 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR00, u32Val);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR01, (u32Val >> 8));
    }
    if (s32Val != 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR20, s32Val);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR21, ((u32)s32Val >> 8));
    }
    if (u32Val2 != 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_CLR00, u32Val2);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_CLR01, (u32Val2 >> 8));
    }
    if (nVal != 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_CLR00, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_CLR01, 0);
    }
    return;
}

void HalIspMaskCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32MaskEvent1 = 0;
    u32 u32MaskEvent2 = 0;
    int nMaskGroupNo = -1;

    switch (u32Event)
    {
    case E_ISP_CMDQ_IRQ_IDLE:
        u32MaskEvent1 = 0x0002;
        nMaskGroupNo = 1;
        break;
    case E_ISP_CMDQ_IRQ_OUTPUT_DONE:
        u32MaskEvent1 = 0x0080;
        nMaskGroupNo = 1;
        break;
    case E_ISP_CMDQ_IRQ_IDLE_RAW_STATE:
        u32MaskEvent2 = 0x1000;
        nMaskGroupNo = 1;
        break;
    case E_ISP_CMDQ_IRQ_MLOAD_DONE:
        u32MaskEvent1 = 0x8000;
        nMaskGroupNo = 1;
        break;
    case E_ISP_CMDQ_IRQ_DMA420_DONE:
        u32MaskEvent2 = 0x8000;
        nMaskGroupNo = 0;
        break;
    case E_ISP_CMDQ_IRQ_DMA420_LINE_HIT:
        ISP_HAL_CMDQ_EVENT_ERR(13259);
        nMaskGroupNo = 0;
        break;
    case E_ISP_CMDQ_IRQ_WDMA1_DONE:
        u32MaskEvent1 = 0x0020;
        nMaskGroupNo = 0;
        break;
    case E_ISP_CMDQ_IRQ_RDMA1_DONE:
        u32MaskEvent1 = 0x8000;
        nMaskGroupNo = 0;
        break;
    case E_ISP_CMDQ_IRQ_RDMA0_DONE:
        u32MaskEvent1 = 0x4000;
        nMaskGroupNo = 0;
        break;
    case E_ISP_CMDQ_IRQ_IR_WDMA_DONE:
        u32MaskEvent2 = 0x0020;
        nMaskGroupNo = 0;
        break;
    case E_ISP_CMDQ_IRQ_IDLE0:
        u32MaskEvent1 = 0x0040;
        nMaskGroupNo = 2;
        break;
    case E_ISP_CMDQ_IRQ_IDLE0_RAW:
        u32MaskEvent1 = 0x0800;
        nMaskGroupNo = 2;
        break;
    default:
        break;
    }

    u32MaskEvent1 = bEn ? 0xFFFF : ~u32MaskEvent1;
    u32MaskEvent2 = bEn ? 0xFFFF : ~u32MaskEvent2;

    switch (nMaskGroupNo)
    {
    case 0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_MASK, u32MaskEvent1);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_MASK2, u32MaskEvent2);
        break;
    case 1:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_MASK, u32MaskEvent1);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_MASK2, u32MaskEvent2);
        break;
    case 2:
        ISP_REG_WM(handle->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_MASK, u32MaskEvent1);
        break;
    default:
        break;
    }
}

void HalIspForceCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32IspCmdqGroup0Event1 = 0;
    u32 u32IspCmdqGroup0Event2 = 0;
    u32 u32IspCmdqGroup1Event1 = 0;
    u32 u32IspCmdqGroup1Event2 = 0;
    u32 u32IspCmdqGroup2Event1 = 0;

    if ((u32Event & 0x1) && bEn)
        u32IspCmdqGroup1Event1 |= 0x0002;
    if ((u32Event & 0x2) && bEn)
        u32IspCmdqGroup1Event1 |= 0x0080;
    if ((u32Event & 0x4) && bEn)
        u32IspCmdqGroup0Event2 |= 0x8000;
    if ((u32Event & 0x8) && bEn)
        ISP_HAL_CMDQ_EVENT_ERR(11258);
    if ((u32Event & 0x10) && bEn)
        u32IspCmdqGroup1Event2 |= 0x0800;
    if ((u32Event & 0x40) && bEn)
        u32IspCmdqGroup1Event1 |= 0x8000;
    if ((u32Event & 0x80) && bEn)
        u32IspCmdqGroup0Event1 |= 0x0008;
    if ((u32Event & 0x400) && bEn)
        u32IspCmdqGroup0Event1 |= 0x4000;
    if ((u32Event & 0x800) && bEn)
        u32IspCmdqGroup2Event1 |= 0x0040;
    if ((u32Event & 0x8000) && bEn)
        u32IspCmdqGroup2Event1 |= 0x0800;

    if (u32Event & 0x680)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE, u32IspCmdqGroup0Event1);
    if (u32Event & 0x8000C)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE2, u32IspCmdqGroup0Event2);
    if (u32Event & 0x43)
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE, u32IspCmdqGroup1Event1);
    if (u32Event & 0x10)
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE2, u32IspCmdqGroup1Event2);
    if (u32Event & 0x8800)
        ISP_REG_WM(handle->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_FORCE, u32IspCmdqGroup2Event1);
}

void HalIspPollCmdqIrq(HAL_ISP_HANDLE hnd, u32 u32Event, u32 u32PollTime)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32PollBit = 0;
    u32 u32PollRegOffset = 0;

    if (u32Event & E_ISP_CMDQ_IRQ_IDLE)
    {
        u32PollBit = 0x0002;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE)
    {
        u32PollBit = 0x0080;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE)
    {
        u32PollBit = 0x8000;
        u32PollRegOffset = 0xAE;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT)
    {
        ISP_HAL_CMDQ_EVENT_ERR(13546);
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_IDLE_RAW_STATE)
    {
        u32PollBit = 0x1000;
        u32PollRegOffset = 0xAE;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE_RAW_STATE)
    {
        u32PollBit = 0x0002;
        u32PollRegOffset = 0x14;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE)
    {
        u32PollBit = 0x0020;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE)
    {
        u32PollBit = 0x8000;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE)
    {
        u32PollBit = 0x4000;
        u32PollRegOffset = 0xA6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_IDLE0)
    {
        u32PollBit = 0x0040;
        u32PollRegOffset = 0xC6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_IDLE0_RAW)
    {
        u32PollBit = 0x0800;
        u32PollRegOffset = 0xC6;
    }
    else if (u32Event & E_ISP_CMDQ_IRQ_IR_WDMA_DONE)
    {
        u32PollBit = 0x0020;
        u32PollRegOffset = 0xAE;
    }

    if (handle->pIspHalRegCmdQ && u32PollBit)
    {
        if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE_RAW_STATE)
            handle->pIspHalRegCmdQ->RegPollWait(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)handle->mload_cfg) >> 1) + u32PollRegOffset, 0, u32PollBit, u32PollTime);
        else if (u32Event & (E_ISP_CMDQ_IRQ_IDLE | E_ISP_CMDQ_IRQ_OUTPUT_DONE | E_ISP_CMDQ_IRQ_IDLE_RAW_STATE))
            handle->pIspHalRegCmdQ->RegPollWait(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)handle->isp1_cfg) >> 1) + u32PollRegOffset, u32PollBit, u32PollBit, u32PollTime);
        else if (u32Event & (E_ISP_CMDQ_IRQ_IDLE0_RAW | E_ISP_CMDQ_IRQ_IDLE1_RAW | E_ISP_CMDQ_IRQ_IDLE2_RAW | E_ISP_CMDQ_IRQ_IDLE3_RAW))
            handle->pIspHalRegCmdQ->RegPollWait(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)handle->isp2_cfg) >> 1) + u32PollRegOffset, u32PollBit, u32PollBit, u32PollTime);
        else
            handle->pIspHalRegCmdQ->RegPollWait(handle->nDevId, handle->pIspHalRegCmdQ, (IspSysRegV2R((void *)handle->isp0_cfg) >> 1) + u32PollRegOffset, u32PollBit, u32PollBit, u32PollTime);
    }
}

void HalIspGetMaskCmdqIrq(HAL_ISP_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1)
{
    *pu16Mask0 = 0;
    *pu16Mask1 = 0;
}

u32 HalIspGetCmdqBuffSizePerFrame(void)
{
    return 0xa400;
}

int HalIspGetIspCmdqTrigBusId(u32 nDevId, HAL_ISP_HANDLE hnd, u32 u32Event)
{
    int Ids;

    switch (u32Event)
    {
    case E_ISP_CMDQ_IRQ_DMA420_DONE:
    case E_ISP_CMDQ_IRQ_DMA420_LINE_HIT:
    case E_ISP_CMDQ_IRQ_WDMA1_DONE:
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
    u32 u32Val;

    if (src == E_ISP_WMUX_RGBIR_IN)
    {
        u32Val = HalIspHwStatisticsGetSizeNE();
        ISP_REG_WM(ISP_HND(hnd)->isp_wdma_cfg[u32Val >> 2].sgw_chn[u32Val & 3], SGDMAW_REG_WFIFO_MODE, 1);
    }
    return 0;
}

int HalIspInitHw(HAL_ISP_HANDLE hnd)
{
    HalIspLatchMode(hnd, 0);
    HalIspSwReset(hnd, E_ISP_PIPE_0, 0x01);
    HalIspSwReset(hnd, E_ISP_PIPE_0, 0);
    HalIspEnableIsp(hnd, E_ISP_PIPE_0, 0);
    HalIspSwReset(hnd, E_ISP_PIPE_1, 0x01);
    HalIspSwReset(hnd, E_ISP_PIPE_1, 0);
    HalIspEnableIsp(hnd, E_ISP_PIPE_1, 0);
    HalIspRotationSwReset(hnd, 0x01);
    HalIspRotationSwReset(hnd, 0);
    HalIspEnableDblBuf(hnd, E_ISP_PIPE_0, 0);
    HalIspSenFmtConv(hnd, E_SEN_10TO12_11200);
    HalIspRdmaEnable(hnd, E_ISP_DMA_PIPE0, 0);
    HalIspRdmaEnable(hnd, E_ISP_DMA_PIPE1, 0);
    HalIspWmuxSrc(hnd, E_ISP_PIPE_0, E_ISP_WMUX_ISP);
    HalIspInitReg(hnd);
    return 0;
}

unsigned int HalIspRgbIrDmaGetId(void)
{
    return 0;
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    switch (nAwbIndex)
    {
    case 1:
        return handle->ptHwStatisticsIpMemLayout->awb_short_frame;
    default:
        break;
    }

    return handle->ptHwStatisticsIpMemLayout->awb;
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
    IspAfFirFilter_t *pAfFirFilter = &ptIspInOutAttr->tAfFirFilter;

    if (pAfFirFilter->fir_b0 == 0 && pAfFirFilter->fir_b1 == 0 && pAfFirFilter->fir_b2 == 0)
        *pAfFirFilter = g_stAfFirFilterInit;

    return HalIspAfSetFirFilter(hnd, pAfFirFilter);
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
    u32 u32ResLimit;
    MS_BOOL bSupport;

    u32ResLimit = (HalIspReadRegWithBankAddr(0x22E0) & 0xC) | ((HalIspReadRegWithBankAddr(0x22E0) & 0x300) >> 8);
    switch (u32ResLimit)
    {
    case 0:
    case 3:
    case 12:
    case 15:
        bSupport = 1;
        break;
    case 1:
    case 2:
    case 13:
    case 14:
        bSupport = u32Width <= 2312;
        break;
    default:
        bSupport = u32Width <= 1928;
        break;
    }

    ISP_HAL_INFO(KERN_WARNING "=============== res=%ux%u, ispResLimit: %#x, bSupport=%d\n", u32Width, u32Height, u32ResLimit, bSupport);

    return bSupport;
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
    *pMiuReqThrd = 0;
    *pMiuReqMax = 0;
    return;
}

void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    *pMiuReqThrd = 0;
    *pMiuReqMax = 0;
    return;
}

u8 HalIspMotionRdmaGetMiuReqNum(void)
{
    HalIspReadDramId();
    return 64;
}

int HalIspInit(u32 nDevId, HAL_ISP_HANDLE *p_handle)
{
    IspHalHandle_t *pPtr;
    void *pVal;
    u32 u32Val;
    int s32Val;
    int s32Val2;
    volatile ifado_reg_isp_patgen **pVal2;

    pPtr = CamOsMemAlloc(0x1bc);
    if (pPtr != (HAL_ISP_HANDLE)0)
    {
        if (nDevId == 0)
        {
            pVal = IspSysGetRegBase();
            pPtr->isp0_cfg = (volatile ifado_reg_isp0 *)((int)pVal + 0x260400);
            pVal = IspSysGetRegBase();
            pPtr->isp1_cfg = (volatile ifado_reg_isp1 *)((int)pVal + 0x260600);
            pVal = IspSysGetRegBase();
            pPtr->isp2_cfg = (volatile ifado_reg_isp2 *)((int)pVal + 0x260800);
            pVal = IspSysGetRegBase();
            pPtr->isp_vif_cfg[0] = (volatile ifado_reg_isp_vif *)((int)pVal + 0x261000);
            pVal = IspSysGetRegBase();
            pPtr->isp_vif_cfg[1] = (volatile ifado_reg_isp_vif *)((int)pVal + 0x261200);
            pVal = IspSysGetRegBase();
            pPtr->isp_xvr_cfg = (volatile ifado_reg_isp_xvr *)((int)pVal + 0x261800);
            pVal = IspSysGetRegBase();
            pPtr->isp_xvr2_cfg = (volatile ifado_reg_isp_xvr2 *)((int)pVal + 0x261e00);
            pVal = IspSysGetRegBase();
            pPtr->mload_cfg = (volatile ifado_reg_isp_mload *)((int)pVal + 0x261a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_rot_cfg = (volatile ifado_reg_isp_rot *)((int)pVal + 0x262000);
            pVal = IspSysGetRegBase();
            pPtr->isp_decomp_cfg = (volatile ifado_reg_isp_decomp *)((int)pVal + 0x262200);
            pVal = IspSysGetRegBase();
            pPtr->isp_gain0_cfg = (volatile ifado_reg_isp_gain0 *)((int)pVal + 0x262400);
            pVal = IspSysGetRegBase();
            pPtr->isp_dobc0_cfg = (volatile ifado_reg_isp_dobc *)((int)pVal + 0x262a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_dobc1_cfg = (volatile ifado_reg_isp_dobc *)((int)pVal + 0x269600);
            pVal = IspSysGetRegBase();
            pPtr->isp_dpc_cfg = (volatile ifado_reg_isp_dpc *)((int)pVal + 0x262c00);
            pVal = IspSysGetRegBase();
            pPtr->isp_ct_spk_cfg = (volatile ifado_reg_isp_ct_spk *)((int)pVal + 0x262e00);
            pVal = IspSysGetRegBase();
            pPtr->isp_lsc_cfg = (volatile ifado_reg_isp_lsc *)((int)pVal + 0x263200);
            pVal = IspSysGetRegBase();
            pPtr->isp_alsc_cfg = (volatile ifado_reg_isp_alsc *)((int)pVal + 0x263a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_af_cfg = (volatile ifado_reg_isp_af *)((int)pVal + 0x263400);
            pVal = IspSysGetRegBase();
            pPtr->isp_af1_cfg = (volatile ifado_reg_isp_af1 *)((int)pVal + 0x263800);
            pVal = IspSysGetRegBase();
            pPtr->isp_sta_cfg = (volatile ifado_reg_isp_sta *)((int)pVal + 0x263600);
            pVal = IspSysGetRegBase();
            pPtr->isp_log_cfg = (volatile ifado_reg_isp_log *)((int)pVal + 0x264000);
            pVal = IspSysGetRegBase();
            pPtr->isp_ci_cfg = (volatile ifado_reg_isp_ci *)((int)pVal + 0x264a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_wdr0_cfg = (volatile ifado_reg_isp_wdr0 *)((int)pVal + 0x264200);
            pVal = IspSysGetRegBase();
            pPtr->isp_wdr1_cfg = (volatile ifado_reg_isp_wdr1 *)((int)pVal + 0x264400);
            pVal = IspSysGetRegBase();
            pPtr->isp_3dnr0_cfg = (volatile ifado_reg_isp_dnr00 *)((int)pVal + 0x265000);
            pVal = IspSysGetRegBase();
            pPtr->isp_3dnr1_cfg = (volatile ifado_reg_isp_dnr01 *)((int)pVal + 0x265200);
            pVal = IspSysGetRegBase();
            pPtr->isp_3dnr2_cfg = (volatile ifado_reg_isp_dnr02 *)((int)pVal + 0x265400);
            pVal = IspSysGetRegBase();
            pPtr->isp_3dnr3_cfg = (volatile ifado_reg_isp_dnr03 *)((int)pVal + 0x265600);
            pVal = IspSysGetRegBase();
            (pPtr->isp_3dnr_dma_cfg).sgwgrp_cfg = (volatile ifado_reg_sgwgrp *)((int)pVal + 0x265e00);
            pVal = IspSysGetRegBase();
            (pPtr->isp_3dnr_dma_cfg).sgrgrp_cfg = (volatile ifado_reg_sgrgrp *)((int)pVal + 0x265a00);
            pVal = IspSysGetRegBase();
            (pPtr->isp_3dnr_dma_cfg).sgw_chn[0] = (volatile ifado_reg_sgwdma *)((int)pVal + 0x265c00);
            pVal = IspSysGetRegBase();
            (pPtr->isp_3dnr_dma_cfg).sgr_chn[0] = (volatile ifado_reg_sgrdma *)((int)pVal + 0x265800);
            pVal = IspSysGetRegBase();
            (pPtr->isp_3dnr_dma_cfg).sgw_chn[1] = (volatile ifado_reg_sgwdma *)((int)pVal + 0x265c80);
            pVal = IspSysGetRegBase();
            (pPtr->isp_3dnr_dma_cfg).sgr_chn[1] = (volatile ifado_reg_sgrdma *)((int)pVal + 0x265880);
            pVal = IspSysGetRegBase();
            pPtr->isp_mlnr0_cfg = (volatile ifado_reg_isp_mlnr0 *)((int)pVal + 0x266000);
            pVal = IspSysGetRegBase();
            pPtr->isp_mlnr1_cfg = (volatile ifado_reg_isp_mlnr1 *)((int)pVal + 0x266200);
            pVal = IspSysGetRegBase();
            pPtr->isp_yee0_cfg = (volatile ifado_reg_isp_yee0 *)((int)pVal + 0x266600);
            pVal = IspSysGetRegBase();
            pPtr->isp_yee1_cfg = (volatile ifado_reg_isp_yee1 *)((int)pVal + 0x266800);
            pVal = IspSysGetRegBase();
            pPtr->isp_yee2_cfg = (volatile ifado_reg_isp_yee2 *)((int)pVal + 0x266a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_yee10_cfg = (volatile ifado_reg_isp_yee10 *)((int)pVal + 0x268800);
            pVal = IspSysGetRegBase();
            pPtr->isp_yee11_cfg = (volatile ifado_reg_isp_yee11 *)((int)pVal + 0x268a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_yee12_cfg = (volatile ifado_reg_isp_yee12 *)((int)pVal + 0x268c00);
            pVal = IspSysGetRegBase();
            pPtr->isp_pxl0_cfg = (volatile ifado_reg_isp_pxl0 *)((int)pVal + 0x267000);
            pVal = IspSysGetRegBase();
            pPtr->isp_pxl1_cfg = (volatile ifado_reg_isp_pxl1 *)((int)pVal + 0x267200);
            pVal = IspSysGetRegBase();
            pPtr->isp_shp0_cfg = (volatile ifado_reg_isp_shp0 *)((int)pVal + 0x267400);
            pVal = IspSysGetRegBase();
            pPtr->isp_ee_cfg = (volatile ifado_reg_isp_ee *)((int)pVal + 0x267800);
            pVal = IspSysGetRegBase();
            pPtr->isp_xnr_cfg = (volatile ifado_reg_isp_xnr *)((int)pVal + 0x267a00);
            pVal = IspSysGetRegBase();
            pPtr->isp_yuv0_cfg = (volatile ifado_reg_isp_yuv0 *)((int)pVal + 0x267c00);
            s32Val = 0;
            pVal2 = pPtr->isp_patgen_cfg;
            do
            {
                pVal = IspSysGetRegBase();
                s32Val2 = s32Val + 0x40;
                *pVal2 = (volatile ifado_reg_isp_patgen *)((int)pVal + s32Val + 0x269800);
                s32Val = s32Val2;
                pVal2++;
            } while (s32Val2 != 0x140);
            pVal = IspSysGetRegBase();
            (pPtr->isp_imgdma_cfg).grpwdma420 = (volatile ifado_reg_sgwgrp *)((int)pVal + 0x269a00);
            s32Val = 0;
            do
            {
                pVal = IspSysGetRegBase();
                s32Val2 = s32Val + 1;
                (pPtr->isp_imgdma_cfg).sgw420_chn[s32Val] =
                    (volatile ifado_reg_sgwdma *)((int)pVal + s32Val * 0x80 + 0x269c00);
                s32Val = s32Val2;
            } while (s32Val2 != 4);
            pVal = IspSysGetRegBase();
            (pPtr->isp_imgdma_cfg).dma420_cfg = (volatile ifado_reg_isp_wdma420 *)((int)pVal + 0x269e00);
            pVal = IspSysGetRegBase();
            pPtr->isp_wdma_cfg[0].sgwgrp_cfg = (volatile ifado_reg_sgwgrp *)((int)pVal + 0x26a180);
            pVal = IspSysGetRegBase();
            pPtr->isp_wdma_cfg[0].dmaw_top_cfg = (volatile ifado_reg_isp_dmag_fbc *)((int)pVal + 0x26a000);
            s32Val = 0;
            do
            {
                pVal = IspSysGetRegBase();
                pPtr->isp_wdma_cfg[0].dmaw_chn[s32Val] =
                    (volatile ifado_reg_isp_dmagw *)((int)pVal + s32Val * 8 + 0x26a000);
                pVal = IspSysGetRegBase();
                s32Val2 = s32Val + 1;
                pPtr->isp_wdma_cfg[0].sgw_chn[s32Val] =
                    (volatile ifado_reg_sgwdma *)((int)pVal + s32Val * 0x80 + 0x26b000);
                s32Val = s32Val2;
            } while (s32Val2 != 4);
            pVal = IspSysGetRegBase();
            pPtr->isp_rdma_cfg[0].sgrgrp_cfg = (volatile ifado_reg_sgrgrp *)((int)pVal + 0x26c980);
            pVal = IspSysGetRegBase();
            pPtr->isp_rdma_cfg[0].dmar_top_cfg = (volatile ifado_reg_isp_dmag_fbd *)((int)pVal + 0x26c800);
            s32Val = 0;
            do
            {
                pVal = IspSysGetRegBase();
                pPtr->isp_rdma_cfg[0].dmar_chn[s32Val] =
                    (volatile ifado_reg_isp_dmagr *)((int)pVal + s32Val * 0x40 + 0x26c800);
                pVal = IspSysGetRegBase();
                s32Val2 = s32Val + 1;
                pPtr->isp_rdma_cfg[0].sgr_chn[s32Val] =
                    (volatile ifado_reg_sgrdma *)((int)pVal + s32Val * 0x80 + 0x26d000);
                s32Val = s32Val2;
            } while (s32Val2 != 4);
            pVal = IspSysGetRegBase();
            pPtr->isp_fbcd_cfg[0] = (volatile ifado_reg_isp_fbcd *)((int)pVal + 0x26a800);
            pVal = IspSysGetRegBase();
            pPtr->isp_tnr_cfg = (volatile ifado_reg_isp_tnr *)((int)pVal + 0x26ea00);
            pVal = IspSysGetRegBase();
            (pPtr->isp_tnr_dma_cfg).sgwgrp_cfg = (volatile ifado_reg_sgwgrp *)((int)pVal + 0x26ea00);
            pVal = IspSysGetRegBase();
            (pPtr->isp_tnr_dma_cfg).sgrgrp_cfg = (volatile ifado_reg_sgrgrp *)((int)pVal + 0x26ee00);
            pVal = IspSysGetRegBase();
            (pPtr->isp_tnr_dma_cfg).sgw_chn[0] = (volatile ifado_reg_sgwdma *)((int)pVal + 0x26e800);
            pVal = IspSysGetRegBase();
            (pPtr->isp_tnr_dma_cfg).sgr_chn[0] = (volatile ifado_reg_sgrdma *)((int)pVal + 0x26ec00);
            pVal = IspSysGetRegBase();
            pPtr->isp_ldc_cfg = (volatile ifado_reg_isp_ldc *)((int)pVal + 0x26f000);
            u32Val = IspLogGetEn();
            if (u32Val & 8)
            {
                pVal = IspSysGetRegBase();
                CamOsPrintf(KERN_WARNING "IspSysGetRegBase = 0x%lX\n", pVal);
            }
            pPtr->pIspHalRegCmdQ = (IspCmdqIf_t *)0;
            pPtr->nDevId = 0;
            pPtr->ptHwStatisticsIpMemLayout = (HalIspStaticMem_t *)0;
            *p_handle = pPtr;
            return 0;
        }
        CamOsMemRelease(pPtr);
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
        return 0x01;
    default:
        return 0;
    }
}

void *HalIspRiuBankConvertIqShadowLayout(u32 u32RiuBank, HalIspRegShadow_t *pShd, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    return (void *)0;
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

void _HalIspCmdqSwitchForce(HAL_ISP_HANDLE hnd, MS_BOOL bForceRiu)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (bForceRiu)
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

int _IspHalDbgRegNeedDump(void)
{
    switch (g_stIspDbgRegInfo.eMode)
    {
    case E_ISP_DBG_REG_LOG_ONCE:
    case E_ISP_DBG_REG_LOG_MAIN_ONCE:
    case E_ISP_DBG_REG_FILE_ONCE:
        return g_stIspDbgRegInfo.u32DumpCnt == 1;
    case E_ISP_DBG_REG_LOG:
    case E_ISP_DBG_REG_LOG_MAIN:
    case E_ISP_DBG_REG_FILE:
        return 1;
    default:
        return 0;
    }
}

int _IspHalDbgRegSave(HAL_ISP_HANDLE hnd, u32 u32Mode)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    g_stIspDbgRegInfo.u32BankNum = 0;
    ISP_DBG_SAVE_BANK(handle->isp0_cfg, 0x1302);
    ISP_DBG_SAVE_BANK(handle->isp1_cfg, 0x1303);
    ISP_DBG_SAVE_BANK(handle->isp_vif_cfg[0], 0x1308);
    if (u32Mode)
        return 0;

    ISP_DBG_SAVE_BANK(handle->isp2_cfg, 0x1304);
    ISP_DBG_SAVE_BANK(handle->isp_vif_cfg[1], 0x1309);
    ISP_DBG_SAVE_BANK(handle->isp_xvr_cfg, 0x130C);
    ISP_DBG_SAVE_BANK(handle->isp_xvr2_cfg, 0x130F);
    ISP_DBG_SAVE_BANK(handle->mload_cfg, 0x130D);
    ISP_DBG_SAVE_BANK(handle->isp_rot_cfg, 0x1310);
    ISP_DBG_SAVE_BANK(handle->isp_decomp_cfg, 0x1311);
    ISP_DBG_SAVE_BANK(handle->isp_gain0_cfg, 0x1312);
    ISP_DBG_SAVE_BANK(handle->isp_dobc0_cfg, 0x1315);
    ISP_DBG_SAVE_BANK(handle->isp_dobc1_cfg, 0x134B);
    ISP_DBG_SAVE_BANK(handle->isp_dpc_cfg, 0x1316);
    ISP_DBG_SAVE_BANK(handle->isp_ct_spk_cfg, 0x1317);
    ISP_DBG_SAVE_BANK(handle->isp_lsc_cfg, 0x1319);
    ISP_DBG_SAVE_BANK(handle->isp_alsc_cfg, 0x131D);
    ISP_DBG_SAVE_BANK(handle->isp_af_cfg, 0x131A);
    ISP_DBG_SAVE_BANK(handle->isp_af1_cfg, 0x131C);
    ISP_DBG_SAVE_BANK(handle->isp_sta_cfg, 0x131B);
    ISP_DBG_SAVE_BANK(handle->isp_log_cfg, 0x1320);
    ISP_DBG_SAVE_BANK(handle->isp_ci_cfg, 0x1325);
    ISP_DBG_SAVE_BANK(handle->isp_wdr0_cfg, 0x1321);
    ISP_DBG_SAVE_BANK(handle->isp_wdr1_cfg, 0x1322);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr0_cfg, 0x1328);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr1_cfg, 0x1329);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr2_cfg, 0x132A);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr3_cfg, 0x132B);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr_dma_cfg.sgr_chn[0], 0x132C);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr_dma_cfg.sgrgrp_cfg, 0x132D);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr_dma_cfg.sgw_chn[0], 0x132E);
    ISP_DBG_SAVE_BANK(handle->isp_3dnr_dma_cfg.sgwgrp_cfg, 0x132F);
    ISP_DBG_SAVE_BANK(handle->isp_mlnr0_cfg, 0x1330);
    ISP_DBG_SAVE_BANK(handle->isp_mlnr1_cfg, 0x1331);
    ISP_DBG_SAVE_BANK(handle->isp_yee0_cfg, 0x1333);
    ISP_DBG_SAVE_BANK(handle->isp_yee1_cfg, 0x1334);
    ISP_DBG_SAVE_BANK(handle->isp_yee2_cfg, 0x1335);
    ISP_DBG_SAVE_BANK(handle->isp_yee10_cfg, 0x1344);
    ISP_DBG_SAVE_BANK(handle->isp_yee11_cfg, 0x1345);
    ISP_DBG_SAVE_BANK(handle->isp_yee12_cfg, 0x1346);
    ISP_DBG_SAVE_BANK(handle->isp_pxl0_cfg, 0x1338);
    ISP_DBG_SAVE_BANK(handle->isp_pxl1_cfg, 0x1339);
    ISP_DBG_SAVE_BANK(handle->isp_shp0_cfg, 0x133A);
    ISP_DBG_SAVE_BANK(handle->isp_ee_cfg, 0x133C);
    ISP_DBG_SAVE_BANK(handle->isp_xnr_cfg, 0x133D);
    ISP_DBG_SAVE_BANK(handle->isp_yuv0_cfg, 0x133E);
    ISP_DBG_SAVE_BANK(handle->isp_patgen_cfg[0], 0x134C);
    ISP_DBG_SAVE_BANK(handle->isp_imgdma_cfg.grpwdma420, 0x134D);
    ISP_DBG_SAVE_BANK(handle->isp_imgdma_cfg.sgw420_chn[0], 0x134E);
    ISP_DBG_SAVE_BANK(handle->isp_imgdma_cfg.dma420_cfg, 0x134F);
    ISP_DBG_SAVE_BANK(handle->isp_wdma_cfg[0].dmaw_top_cfg, 0x1350);
    ISP_DBG_SAVE_BANK(handle->isp_wdma_cfg[0].sgw_chn[0], 0x1358);
    ISP_DBG_SAVE_BANK(handle->isp_rdma_cfg[0].dmar_top_cfg, 0x1364);
    ISP_DBG_SAVE_BANK(handle->isp_rdma_cfg[0].sgr_chn[0], 0x1368);
    ISP_DBG_SAVE_BANK(handle->isp_fbcd_cfg[0], 0x1354);
    ISP_DBG_SAVE_BANK(handle->isp_tnr_cfg, 0x1375);
    ISP_DBG_SAVE_BANK(handle->isp_tnr_dma_cfg.sgrgrp_cfg, 0x1377);
    ISP_DBG_SAVE_BANK(handle->isp_tnr_dma_cfg.sgw_chn[0], 0x1374);
    ISP_DBG_SAVE_BANK(handle->isp_tnr_dma_cfg.sgr_chn[0], 0x1376);
    ISP_DBG_SAVE_BANK(handle->isp_ldc_cfg, 0x1378);

    return 0;
}

int IspHalDbgRegtoStr(IspHalDbgRegBank_t *pstBank, char *szStr)
{
    int i;
    int nLen;

    nLen = CamOsSprintf(szStr, "BANK:0x%04X", pstBank->u32Bank);
    for (i = 0; i < 128; i++)
    {
        if ((i & 0x7) == 0)
            nLen += CamOsSprintf(szStr + nLen, "\n%02X: ", i);
        nLen += CamOsSprintf(szStr + nLen, "0x%04X ", pstBank->au32Reg[i] & 0xFFFF);
    }
    nLen += CamOsSprintf(szStr + nLen, "\n");

    return nLen;
}

void IspHalDbgRegRelease(IspHalDbgRegInfo_t *pstRegInfo)
{
    if (pstRegInfo && pstRegInfo->pRegs)
    {
        CamOsMemRelease(pstRegInfo->pRegs);
        pstRegInfo->pRegs = NULL;
    }
}

int IspHalDbgRegDump(HAL_ISP_HANDLE hnd, u32 u32Mode)
{
    IspHalDbgRegInfo_t *pRegInfo = &g_stIspDbgRegInfo;
    MS_BOOL bLog = pRegInfo->eMode == E_ISP_DBG_REG_LOG_ONCE || pRegInfo->eMode == E_ISP_DBG_REG_LOG;
    MS_BOOL bAllBank = bLog || pRegInfo->eMode == E_ISP_DBG_REG_FILE_ONCE || pRegInfo->eMode == E_ISP_DBG_REG_FILE;
    MS_BOOL bFile = pRegInfo->eMode == E_ISP_DBG_REG_FILE_ONCE || pRegInfo->eMode == E_ISP_DBG_REG_FILE;
    CamFsFd tFd = NULL;
    CamOsTimespec_t stTime;
    char szFile[128];
    char *szBankStr;
    MS_BOOL bMain;
    u32 u32Bank;
    u32 i;

    if (!u32Mode)
    {
        pRegInfo->u32DumpCnt++;
        if (!_IspHalDbgRegNeedDump())
            return 0;
    }

    if (!pRegInfo->pRegs)
    {
        pRegInfo->pRegs = CamOsMemAlloc((u32Mode ? ISP_DBG_REG_MAIN_BANK_NUM : ISP_DBG_REG_BANK_NUM) * sizeof(IspHalDbgRegBank_t));
        if (!pRegInfo->pRegs)
        {
            ISP_HAL_ERR("[%s]Alloc pRegInfo->pRegs failed\n", __FUNCTION__);
            return -1;
        }
    }

    _IspHalDbgRegSave(hnd, u32Mode);

    if (!u32Mode && bFile)
    {
        CamOsGetTimeOfDay(&stTime);
        CamOsSprintf(szFile, "%s/isp_reg_cnt%d_%lld.log", pRegInfo->szPath, pRegInfo->u32DumpCnt, stTime.nNanoSec);
        if (CamFsOpen(&tFd, szFile, O_RDWR | O_CREAT | O_TRUNC, 0644) != CAM_FS_OK)
        {
            ISP_HAL_ERR("[%s]Can't open file: %s\n", __FUNCTION__, szFile);
            tFd = NULL;
        }
    }

    szBankStr = CamOsMemAlloc(1024);
    if (!szBankStr)
    {
        ISP_HAL_ERR("[%s]Alloc bankStr failed\n", __FUNCTION__);
        IspHalDbgRegRelease(pRegInfo);
        return -1;
    }

    for (i = 0; i < pRegInfo->u32BankNum; i++)
    {
        u32Bank = pRegInfo->pRegs[i].u32Bank;
        bMain = u32Bank == 0x1302 || u32Bank == 0x1303 || u32Bank == 0x1308;

        if (bMain || bAllBank)
        {
            IspHalDbgRegtoStr(&pRegInfo->pRegs[i], szBankStr);
            if (bLog || bMain)
                ISP_HAL_LOG(szBankStr);
        }

        if (bFile && tFd)
        {
            if (CamFsWrite(tFd, szBankStr, CamOsStrlen(szBankStr)) < 0)
                ISP_HAL_ERR("[%s]Write bank(0x%04x) to file failed\n", __FUNCTION__, u32Bank);
        }
    }

    if (bFile && tFd)
    {
        ISP_HAL_LOG("[%s]Save ISP regs in: %s\n", __FUNCTION__, szFile);
        CamFsClose(tFd);
    }

    if (bLog || u32Mode)
        IspHalDbgRegRelease(pRegInfo);

    CamOsMemRelease(szBankStr);

    return 0;
}

int HalIspMcgGateCtrl(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bGating)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (u32ModuleId & (ISP_MCG_WDMA | ISP_MCG_RDMA))
    {
        if (u32ModuleId & ISP_MCG_WDMA)
            IspRegWM(handle, (void *)handle->isp_xvr_cfg, 0x92, bGating, 1 << (u32ModuleId & 0xFF));
        else
            IspRegWM(handle, (void *)handle->isp_xvr_cfg, 0x9A, bGating, 1 << (u32ModuleId & 0xFF));
        return 0;
    }

    switch (u32ModuleId)
    {
    case 0x01:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DNR0_GATED_CLK_EN, bGating);
        break;
    case 0x02:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNR_GATED_CLK_EN, bGating);
        break;
    case 0x04:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ROT_GATED_CLK_EN, bGating);
        break;
    case 0x08:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_WDR_GATED_CLK_EN, bGating);
        break;
    case 0x10:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, bGating);
        break;
    case 0x20:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_GATED_CLK_EN, bGating);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspMcgMoudleClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 u32ModuleId, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (u32ModuleId)
    {
    case 0x01:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, bEn);
        break;
    case 0x02:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNR_CLK_EN, bEn);
        break;
    case 0x04:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, bEn);
        break;
    case 0x08:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, bEn);
        break;
    case 0x10:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_CLK_EN, bEn);
        break;
    case 0x20:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, bEn);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspMcgWdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn)
{
    IspRegWM(ISP_HND(hnd), (void *)ISP_HND(hnd)->isp_xvr_cfg, 0x90, bEn, 1 << id);

    return 0;
}

int HalIspMcgRdmaClkSetEn(HAL_ISP_HANDLE hnd, MS_U32 id, MS_BOOL bEn)
{
    IspRegWM(ISP_HND(hnd), (void *)ISP_HND(hnd)->isp_xvr_cfg, 0x98, bEn, 1 << id);

    return 0;
}

int HalIspGenericRdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile ifado_reg_sgrgrp *pGrpHandle, volatile ifado_reg_sgrdma *pChnHandle)
{
    u16 u16Sel;

    if (eResetFlag & E_ISP_DMA_RESET_ON)
    {
        ISP_REG_WM(pChnHandle, SGDMAR_REG_RDMA_EN, 0);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_RREQ_RST, 1);

        switch (ISP_DMA_CHN(id))
        {
        case E_ISP_DMA_PIPE1:
            u16Sel = 0x61;
            break;
        case E_ISP_DMA_PIPE2:
            u16Sel = 0x62;
            break;
        case E_ISP_DMA_PIPE3:
            u16Sel = 0x63;
            break;
        default:
            u16Sel = 0x60;
            break;
        }
        ISP_REG_WM(pGrpHandle, SGDMARG_REG_AXITEST_SEL, u16Sel);
        IspRegPoll(ISP_HND(hnd), (void *)pGrpHandle, 50, 0, 0x00FF, 30000);
        IspRegPoll(ISP_HND(hnd), (void *)pGrpHandle, 48, 0, 0xFFFF, 30000);

        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_ENG, 1);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_AXI, 1);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_TOP, 1);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_GLUE, 1);
    }

    if (eResetFlag & E_ISP_DMA_RESET_OFF)
    {
        ISP_REG_WM(pChnHandle, SGDMAR_REG_RREQ_RST, 0);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_ENG, 0);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_AXI, 0);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_TOP, 0);
        ISP_REG_WM(pChnHandle, SGDMAR_REG_SWRST_GLUE, 0);
    }

    return 0;
}







int HalIspGenericWdmaReset(HAL_ISP_HANDLE hnd, IspDmaId_e id, u32 eResetFlag, volatile ifado_reg_sgwgrp *pGrpHandle, volatile ifado_reg_sgwdma *pChnHandle)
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    volatile ifado_reg_sgwgrp *pGrpHandle = handle->isp_imgdma_cfg.grpwdma420;

    if (eResetFlag & E_ISP_DMA_RESET_ON)
    {
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE0, E_ISP_DMA_RESET_ON, pGrpHandle, handle->isp_imgdma_cfg.sgw420_chn[0]);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE1, E_ISP_DMA_RESET_ON, pGrpHandle, handle->isp_imgdma_cfg.sgw420_chn[1]);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE2, E_ISP_DMA_RESET_ON, pGrpHandle, handle->isp_imgdma_cfg.sgw420_chn[2]);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_420DMA_RSTZ, 0);
        ISP_REG_WM(handle->isp_imgdma_cfg.dma420_cfg, DMAW420_REG_SC_FRM_W_DMA_EN, 0);
    }

    if (eResetFlag & E_ISP_DMA_RESET_OFF)
    {
        ISP_REG_WM(handle->isp_imgdma_cfg.dma420_cfg, DMAW420_REG_SC_FRM_W_DMA_EN, 1);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_420DMA_RSTZ, 1);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE0, E_ISP_DMA_RESET_OFF, pGrpHandle, handle->isp_imgdma_cfg.sgw420_chn[0]);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE1, E_ISP_DMA_RESET_OFF, pGrpHandle, handle->isp_imgdma_cfg.sgw420_chn[1]);
        HalIspGenericWdmaReset(hnd, E_ISP_DMA_PIPE2, E_ISP_DMA_RESET_OFF, pGrpHandle, handle->isp_imgdma_cfg.sgw420_chn[2]);
    }

    return 0;
}

int HalIspRgbirSetAttr(HAL_ISP_HANDLE hnd, void *attr)
{
    return 0;
}

int HalIspRgbirGetWins(HAL_ISP_HANDLE hnd, IspRgbirWin_t *win, int idx)
{
    return 0;
}

void _HalIspForceSetMaskAfifo(HAL_ISP_HANDLE hnd, u32 nAfifoId, u32 bMask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    volatile ifado_reg_isp_vif *vif;
    u32 u32VifSel;
    u32 u32VcSel;
    u16 u16ChStart;
    u16 u16ChNum;
    u16 i;

    switch (nAfifoId)
    {
    case 0:
        u32VifSel = handle->isp1_cfg->reg_aff0_vif_sel & 0x3;
        u32VcSel = handle->isp1_cfg->reg_aff0_vc_sel;
        break;
    case 1:
        u32VifSel = handle->isp1_cfg->reg_aff1_vif_sel & 0x3;
        u32VcSel = handle->isp1_cfg->reg_aff1_vc_sel;
        break;
    case 2:
        u32VifSel = handle->isp1_cfg->reg_aff2_vif_sel & 0x3;
        u32VcSel = handle->isp1_cfg->reg_aff2_vc_sel;
        break;
    case 3:
        u32VifSel = handle->isp1_cfg->reg_aff3_vif_sel & 0x3;
        u32VcSel = handle->isp1_cfg->reg_aff3_vc_sel;
        break;
    default:
        ISP_HAL_ERR("Bad fifo id");
        return;
    }

    vif = handle->isp_vif_cfg[u32VifSel];
    if (vif)
    {
        u16ChStart = (u32VcSel & 0x10) ? 0 : (u32VcSel & 0x3);
        u16ChNum = (u32VcSel & 0x10) ? 4 : 1;
        for (i = 0; i < u16ChNum; i++)
        {
            u32 u32Ch = u16ChStart + i;

            vif->reg_vif_ch0_mask_no_frame_sync = bMask ? (vif->reg_vif_ch0_mask_no_frame_sync | (1 << u32Ch)) : 0;
            if (u32Ch == 0)
                vif->reg_vif_ch0_sensor_mask_vc0 = bMask;
            else if (u32Ch == 1)
                vif->reg_vif_ch0_sensor_mask_vc1 = bMask;
            else if (u32Ch == 2)
                vif->reg_vif_ch0_sensor_mask_vc2 = bMask;
            else if (u32Ch == 3)
                vif->reg_vif_ch0_sensor_mask_vc3 = bMask;
        }
        ISP_HAL_INFO(KERN_WARNING "bf0:0x%x,0x%x;ch:[%d,%d,%d]\n", vif->reg_vif_ch0_sensor_mask_status_vc0, vif->reg_vif_ch0_sensor_mask_status_vc1, handle->isp1_cfg->reg_aff0_vif_sel & 0x3, u16ChStart, u16ChNum);
    }

    if (bMask == 1)
    {
        if (nAfifoId == 0)
        {
            handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo0_maxvalid = 1;
        }
        else if (nAfifoId == 1)
        {
            handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo1_maxvalid = 1;
        }
        else if (nAfifoId == 2)
        {
            handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo2_maxvalid = 1;
        }
        else if (nAfifoId == 3)
        {
            handle->isp_xvr_cfg->reg_isp_sw_aff3_rstz = 0;
            handle->isp_xvr_cfg->reg_isp_sw_aff3_rstz = 1;
            handle->isp0_cfg->reg_clr_afifo3_maxvalid = 1;
        }
    }
}

int HalIspRawStoreMode(HAL_ISP_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode)
{
    u32 u32Mode = (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0;

    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE4:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P4H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE5:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P5H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE6:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P6H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE8:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P8H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE9:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P9H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE10:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P10H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE12:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P12H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE13:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P13H_RAWSTORE_MODE, u32Mode);
        break;
    case E_ISP_DMA_PIPE2:
    case E_ISP_DMA_PIPE3:
    case E_ISP_DMA_PIPE7:
    case E_ISP_DMA_PIPE11:
    case E_ISP_DMA_PIPE14:
    case E_ISP_DMA_PIPE15:
        ISP_HAL_LOG("^^^^^^Pipe %d does not exist!!!^^^^^^", eIspDmaId);
        break;
    default:
        break;
    }

    return 0;
}

void HalIsp3AStatisticConfig(HAL_ISP_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight)
{
    ISP_AE_SOURCE_SELECT_e eAeSrcSel;
    ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel;
    ISP_AWB_SOURCE_SELECT_e eAwbSrcSel;
    ISP_AF_SOURCE_SELECT_e eAfSrcSel;

    HalIspAeSetIntBlockRowNum(hnd, 87);

    eAeSrcSel = *(u8 *)&ptIspInOutAttr->aeSource;
    eHistoSrcSel = *(u8 *)&ptIspInOutAttr->histoSource;
    eAwbSrcSel = *(u8 *)&ptIspInOutAttr->awbSource;
    eAfSrcSel = ptIspInOutAttr->u8AfSource;
    HalIspAeSourceSelect(hnd, eAeSrcSel);
    HalIspHistoSourceSelect(hnd, eHistoSrcSel);
    HalIspAwbSourceSelect(hnd, eAwbSrcSel);
    HalIspAfSourceSelect(hnd, eAfSrcSel);

    switch (eAeSrcSel)
    {
    case E_AE_SOURCE_FROM_P0_OBC_BF_HDR:
    case E_AE_SOURCE_FROM_P0_WBG_BF_HDR:
        if (ptIspInOutAttr->tAeWinCropMax.w == 0 && ptIspInOutAttr->tAeWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = ptIspInOutAttr->tCrop.w;
            ptIspInOutAttr->tAeWinCropMax.h = ptIspInOutAttr->tCrop.h;
            CamOsMemcpy(&ptIspInOutAttr->tAeWinCrop, &ptIspInOutAttr->tAeWinCropMax, sizeof(RECT_t));
        }
        break;
    case E_AE_SOURCE_FROM_P0_ALSC_AF_HDR:
    case E_AE_SOURCE_FROM_P0_WBG_AF_HDR:
        if (ptIspInOutAttr->tAeWinCropMax.w == 0 && ptIspInOutAttr->tAeWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = ptIspInOutAttr->u16IQWidth;
            ptIspInOutAttr->tAeWinCropMax.h = ptIspInOutAttr->u16IQHeight;
            CamOsMemcpy(&ptIspInOutAttr->tAeWinCrop, &ptIspInOutAttr->tAeWinCropMax, sizeof(RECT_t));
        }
        break;
    default:
        break;
    }
    CamOsMemcpy(ptAeCrop, &ptIspInOutAttr->tAeWinCrop, sizeof(RECT_t));

    switch ((u32)eAwbSrcSel)
    {
    case 2:
    case 3:
        if (ptIspInOutAttr->tAwbWinCropMax.w == 0 && ptIspInOutAttr->tAwbWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->tCrop.w;
            ptIspInOutAttr->tAwbWinCropMax.h = ptIspInOutAttr->tCrop.h;
            CamOsMemcpy(&ptIspInOutAttr->tAwbWinCrop, &ptIspInOutAttr->tAwbWinCropMax, sizeof(RECT_t));
        }
        break;
    case 4:
    case 5:
        if (ptIspInOutAttr->tAwbWinCropMax.w == 0 && ptIspInOutAttr->tAwbWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->u16IQWidth;
            ptIspInOutAttr->tAwbWinCropMax.h = ptIspInOutAttr->u16IQHeight;
            CamOsMemcpy(&ptIspInOutAttr->tAwbWinCrop, &ptIspInOutAttr->tAwbWinCropMax, sizeof(RECT_t));
        }
        break;
    default:
        break;
    }
    CamOsMemcpy(ptAwbCrop, &ptIspInOutAttr->tAwbWinCrop, sizeof(RECT_t));

    switch (eHistoSrcSel)
    {
    case E_HISTO_SOURCE_FROM_P0_OBC_BF_HDR:
    case E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR:
        *pu32HistoInWidth = ptIspInOutAttr->tCrop.w;
        *pu32HistoInHeight = ptIspInOutAttr->tCrop.h;
        break;
    case E_HISTO_SOURCE_FROM_P0_ALSC_AF_HDR:
    case E_HISTO_SOURCE_FROM_P0_WBG_AF_HDR:
        *pu32HistoInWidth = ptIspInOutAttr->u16IQWidth;
        *pu32HistoInHeight = ptIspInOutAttr->u16IQHeight;
        break;
    default:
        break;
    }

    switch (eAfSrcSel)
    {
    case E_AF_SOURCE_FROM_P0_OBC_BF_HDR:
    case E_AF_SOURCE_FROM_P0_WBG_BF_HDR:
        *pu32AfInWidth = ptIspInOutAttr->tCrop.w;
        *pu32AfInHeight = ptIspInOutAttr->tCrop.h;
        break;
    case E_AF_SOURCE_BF_3DNR:
    case E_AF_SOURCE_FROM_P0_ALSC_AF_HDR:
    case E_AF_SOURCE_FROM_P0_WBG_AF_HDR:
        *pu32AfInWidth = ptIspInOutAttr->u16IQWidth;
        *pu32AfInHeight = ptIspInOutAttr->u16IQHeight;
        break;
    default:
        break;
    }
}
