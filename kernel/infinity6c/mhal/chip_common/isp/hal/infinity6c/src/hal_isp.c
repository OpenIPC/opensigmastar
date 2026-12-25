#include "../pub/Infinity6c_reg_dsc_dec0.h"
#include "../pub/Infinity6c_reg_dsc_dec1.h"
#include "../pub/Infinity6c_reg_dsc_enc0.h"
#include "../pub/Infinity6c_reg_dsc_enc1.h"
#include "../pub/Infinity6c_reg_isp_3dnr00.h"
#include "../pub/Infinity6c_reg_isp_3dnr01.h"
#include "../pub/Infinity6c_reg_isp_3dnr02.h"
#include "../pub/Infinity6c_reg_isp_3dnr03.h"
#include "../pub/Infinity6c_reg_isp_af.h"
#include "../pub/Infinity6c_reg_isp_af1.h"
#include "../pub/Infinity6c_reg_isp_alsc.h"
#include "../pub/Infinity6c_reg_isp_ci.h"
#include "../pub/Infinity6c_reg_isp_ct_spk.h"
#include "../pub/Infinity6c_reg_isp_decomp.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbc.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbd.h"
#include "../pub/Infinity6c_reg_isp_dmagr.h"
#include "../pub/Infinity6c_reg_isp_dmagw.h"
#include "../pub/Infinity6c_reg_isp_dpc.h"
#include "../pub/Infinity6c_reg_isp_ee.h"
#include "../pub/Infinity6c_reg_isp_fbcd.h"
#include "../pub/Infinity6c_reg_isp_fpn.h"
#include "../pub/Infinity6c_reg_isp_gain0.h"
#include "../pub/Infinity6c_reg_isp_gain1.h"
#include "../pub/Infinity6c_reg_isp_hdr.h"
#include "../pub/Infinity6c_reg_isp_hdr1.h"
#include "../pub/Infinity6c_reg_isp_ldc.h"
#include "../pub/Infinity6c_reg_isp_log.h"
#include "../pub/Infinity6c_reg_isp_lsc.h"
#include "../pub/Infinity6c_reg_isp_mlnr0.h"
#include "../pub/Infinity6c_reg_isp_mlnr1.h"
#include "../pub/Infinity6c_reg_isp_mload.h"
#include "../pub/Infinity6c_reg_isp_patgen.h"
#include "../pub/Infinity6c_reg_isp_pxl0.h"
#include "../pub/Infinity6c_reg_isp_pxl1.h"
#include "../pub/Infinity6c_reg_isp_rgbir.h"
#include "../pub/Infinity6c_reg_isp_rot.h"
#include "../pub/Infinity6c_reg_isp_shp.h"
#include "../pub/Infinity6c_reg_isp_sta.h"
#include "../pub/Infinity6c_reg_isp_tnr.h"
#include "../pub/Infinity6c_reg_isp_vif.h"
#include "../pub/Infinity6c_reg_isp_wdr0.h"
#include "../pub/Infinity6c_reg_isp_wdr1.h"
#include "../pub/Infinity6c_reg_isp_wdr2.h"
#include "../pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../pub/Infinity6c_reg_isp_xvr.h"
#include "../pub/Infinity6c_reg_isp_yee00.h"
#include "../pub/Infinity6c_reg_isp_yee01.h"
#include "../pub/Infinity6c_reg_isp_yee02.h"
#include "../pub/Infinity6c_reg_isp_yee10.h"
#include "../pub/Infinity6c_reg_isp_yee11.h"
#include "../pub/Infinity6c_reg_isp_yee12.h"
#include "../pub/Infinity6c_reg_isp_yuv.h"
#include "../pub/Infinity6c_reg_isp0.h"
#include "../pub/Infinity6c_reg_isp1.h"
#include "../pub/Infinity6c_reg_isp2.h"
#include "../pub/Infinity6c_reg_sc_linux.h"
#include "../pub/Infinity6c_reg_sgdma_grpr.h"
#include "../pub/Infinity6c_reg_sgdma_grpw.h"
#include "../pub/Infinity6c_reg_sgdmar.h"
#include "../pub/Infinity6c_reg_sgdmaw.h"
#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../pub/hal_isp_af.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../inc/hal_clkpad.h"
#include "../inc/hal_reg_rw.h"
#include "../../../drv/inc/isplog.h"
#include "../pub/hal_interrupt_handler.h"
#include "../../../common/isp_mem_api.h"
#include "../pub/hal_isp_shadow.h"

#define ISP_HND(hnd) ((IspHalHandle_t *)(hnd))
#define ISP_REG_WM(base, reg, val) _ISP_REG_WM(base, reg, val)
#define _ISP_REG_WM(base, off, mask, val) IspRegWM(ISP_HND(hnd), (void *)(base), off, val, mask)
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
#define ISP_SG_AXITEST_OUT(grp) ((grp)->reg_axitest_out | ((grp)->reg_axitest_out_1 << 16))
#define ISP_SG_WAIT_AXI_IDLE(grp, cnt, fmt, ...) \
    do                                           \
    {                                            \
        cnt = 0;                                 \
        do                                       \
        {                                        \
            cnt++;                               \
            CamOsUsDelay(1);                     \
            if (ISP_SG_AXITEST_OUT(grp) == 0)    \
                break;                           \
        } while (cnt < ISP_AXI_TIMEOUT);         \
        if (cnt == ISP_AXI_TIMEOUT)              \
            ISP_HAL_LOG(fmt, ##__VA_ARGS__);     \
    } while (0)
#define ISP_AFF_MASK_CH(vif, chn, nums, idx, sync, tag, sel)                                                                                                                                \
    do                                                                                                                                                                                      \
    {                                                                                                                                                                                       \
        for (idx = 0; idx < nums; idx++)                                                                                                                                                    \
        {                                                                                                                                                                                   \
            sync;                                                                                                                                                                           \
            if (chn + idx == 0)                                                                                                                                                             \
                (vif)->reg_vif_ch0_sensor_mask_vc0 = 1;                                                                                                                                     \
            else if (chn + idx == 1)                                                                                                                                                        \
                (vif)->reg_vif_ch0_sensor_mask_vc1 = 1;                                                                                                                                     \
            else if (chn + idx == 2)                                                                                                                                                        \
                (vif)->reg_vif_ch0_sensor_mask_vc2 = 1;                                                                                                                                     \
            else if (chn + idx == 3)                                                                                                                                                        \
                (vif)->reg_vif_ch0_sensor_mask_vc3 = 1;                                                                                                                                     \
        }                                                                                                                                                                                   \
        ISP_HAL_DBG(0x200, tag ":0x%x,0x%x;ch:[%d,%d,%d]\n", (vif)->reg_vif_ch0_sensor_mask_status_vc0, (vif)->reg_vif_ch0_sensor_mask_status_vc1, handle->isp1_cfg->sel & 0x3, chn, nums); \
    } while (0)
#define ISP_AFF_SYNC_OR(vif, chn, idx) (vif)->reg_vif_ch0_mask_no_frame_sync |= 1 << (chn + idx)
#define ISP_AFF_SYNC_HDR(vif, chn, idx)                   \
    do                                                    \
    {                                                     \
        if (handle->isp_hdr_cfg->reg_hdr_en)              \
            (vif)->reg_vif_ch0_mask_no_frame_sync = 0xFF; \
        else                                              \
            ISP_AFF_SYNC_OR(vif, chn, idx);               \
    } while (0)
#define ISP_AFF_GET_VIF(aff, vif)                               \
    do                                                          \
    {                                                           \
        switch (handle->isp1_cfg->reg_aff##aff##_vif_sel & 0x3) \
        {                                                       \
        case 0:                                                 \
            vif = handle->isp_vif0_cfg;                         \
            break;                                              \
        case 1:                                                 \
            vif = handle->isp_vif1_cfg;                         \
            break;                                              \
        case 2:                                                 \
            vif = handle->isp_vif2_cfg;                         \
            break;                                              \
        default:                                                \
            vif = NULL;                                         \
            break;                                              \
        }                                                       \
    } while (0)
#define ISP_AFF_MASK(aff, vif, chn, nums, idx, sync, tag)                                                \
    do                                                                                                   \
    {                                                                                                    \
        ISP_AFF_GET_VIF(aff, vif);                                                                       \
        if (vif)                                                                                         \
        {                                                                                                \
            chn = handle->isp1_cfg->reg_aff##aff##_vc_sel;                                               \
            if (chn & 0x10)                                                                              \
            {                                                                                            \
                chn = 0;                                                                                 \
                nums = 4;                                                                                \
            }                                                                                            \
            else                                                                                         \
            {                                                                                            \
                chn &= 0x3;                                                                              \
                nums = 1;                                                                                \
            }                                                                                            \
            ISP_AFF_MASK_CH(vif, chn, nums, idx, sync(vif, chn, idx), tag #aff, reg_aff##aff##_vif_sel); \
        }                                                                                                \
    } while (0)
#define ISP_AFF_UNMASK(vif, chn, nums, idx)                 \
    do                                                      \
    {                                                       \
        if (vif)                                            \
        {                                                   \
            (vif)->reg_vif_ch0_mask_no_frame_sync = 0;      \
            for (idx = 0; idx < nums; idx++)                \
            {                                               \
                if (chn + idx == 0)                         \
                    (vif)->reg_vif_ch0_sensor_mask_vc0 = 0; \
                else if (chn + idx == 1)                    \
                    (vif)->reg_vif_ch0_sensor_mask_vc1 = 0; \
                else if (chn + idx == 2)                    \
                    (vif)->reg_vif_ch0_sensor_mask_vc2 = 0; \
                else if (chn + idx == 3)                    \
                    (vif)->reg_vif_ch0_sensor_mask_vc3 = 0; \
            }                                               \
        }                                                   \
    } while (0)
#define ISP_AFF_RESET(aff)                                   \
    do                                                       \
    {                                                        \
        handle->isp_xvr_cfg->reg_isp_sw_aff##aff##_rstz = 0; \
        handle->isp_xvr_cfg->reg_isp_sw_aff##aff##_rstz = 1; \
        handle->isp0_cfg->reg_clr_afifo##aff##_maxvalid = 1; \
    } while (0)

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
#define AF_REG_AF_NR_FILTER_STR 0xCC, 0xFC00
#define AF_REG_AF_MATRIX_INT_ROW_NUM 0xCA, 0x00F0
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
#define DMAGW_REG_422YMSB_MODE 0x0E, 0x0004
#define DMAGW_REG_CE_BYPASS_EN 0x0E, 0x0002
#define DMAGW_REG_ISP_WDMA_ALIGN_EN 0x0E, 0x0100
#define DMAGW_REG_ISP_WDMA_MODE 0x00, 0x000F
#define DMAG_FBC_REG_CFA_TYPE0 0x0E, 0x0003
#define DMAG_FBC_REG_CFA_TYPE1 0x0E, 0x0030
#define DMAG_FBC_REG_CFA_TYPE2 0x0E, 0x0300
#define DMAG_FBC_REG_CFA_TYPE3 0x0E, 0x3000
#define DMAG_FBC_REG_FBC0_ENABLE 0x00, 0x0010
#define DMAG_FBC_REG_FBC0_IMGW_M1 0x10, 0x1FFF
#define DMAG_FBC_REG_FBC1_ENABLE 0x00, 0x0020
#define DMAG_FBC_REG_FBC1_IMGW_M1 0x12, 0x1FFF
#define DMAG_FBC_REG_FBC2_ENABLE 0x00, 0x0040
#define DMAG_FBC_REG_FBC2_IMGW_M1 0x14, 0x1FFF
#define DMAG_FBC_REG_FBC3_ENABLE 0x00, 0x0080
#define DMAG_FBC_REG_FBC3_IMGW_M1 0x16, 0x1FFF
#define DMAG_FBC_REG_FBC_VS_SEL 0x00, 0x0300
#define DMAG_FBC_REG_ISP_SENSOR0_FORMAT 0x0C, 0x0003
#define DMAG_FBC_REG_ISP_SENSOR1_FORMAT 0x0C, 0x0030
#define DMAG_FBC_REG_ISP_SENSOR2_FORMAT 0x0C, 0x0300
#define DMAG_FBC_REG_ISP_SENSOR3_FORMAT 0x0C, 0x3000
#define DMAG_FBC_REG_P0_DMA_PK_MSB 0x0C, 0x0004
#define DMAG_FBC_REG_P1_DMA_PK_MSB 0x0C, 0x0040
#define DMAG_FBC_REG_P2_DMA_PK_MSB 0x0C, 0x0400
#define DMAG_FBC_REG_P3_DMA_PK_MSB 0x0C, 0x4000
#define DMAG_FBD_REG_DE_BYPASS_EN 0x00, 0x0001
#define DMAG_FBD_REG_FBD0_ENABLE 0x20, 0x8000
#define DMAG_FBD_REG_FBD0_IMGW_M1 0x20, 0x1FFF
#define DMAG_FBD_REG_FBD1_ENABLE 0x22, 0x8000
#define DMAG_FBD_REG_FBD1_IMGW_M1 0x22, 0x1FFF
#define DNR00_REG_1ST_FRAME 0x08, 0x0001
#define DNR00_REG_BN_RATIO_H 0xD0, 0x0003
#define DNR00_REG_DIFFBLUR_EN 0x06, 0x0010
#define DNR00_REG_DNR_EN 0x06, 0x0001
#define DNR00_REG_DS_PREHIST_SEL 0x7E, 0x0001
#define DNR03_REG_COMPRESS_ENABLE 0x60, 0x0001
#define DNR03_REG_HIST_REQ_NUM 0x42, 0xFFFF
#define DNR03_REG_REF_REQ_NUM 0x40, 0xFFFF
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
#define ISP0_REG_P0H_AUTO_TRIGGER_SEL 0x22, 0x000F
#define ISP0_REG_P0H_RAWFETCH_MODE 0x20, 0x0002
#define ISP0_REG_P0H_RAWSTORE_MODE 0x20, 0x0001
#define ISP0_REG_P1H_AUTO_TRIGGER_SEL 0x22, 0x00F0
#define ISP0_REG_P1H_RAWFETCH_MODE 0x20, 0x0020
#define ISP0_REG_P1H_RAWSTORE_MODE 0x20, 0x0010
#define ISP0_REG_P2H_RAWSTORE_MODE 0x20, 0x0100
#define ISP0_REG_P3H_RAWSTORE_MODE 0x20, 0x1000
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
#define ISP2_REG_RDMA_DSP_MODE 0x0A, 0x0003
#define LOG_REG_GAMMA16TO12_EN 0x00, 0x0001
#define RGBIR_REG_HIST_BLK_HEIGHT 0x48, 0xFF00
#define RGBIR_REG_HIST_BLK_WIDTH 0x48, 0x00FF
#define RGBIR_REG_HIST_IR_EN 0x00, 0x0010
#define RGBIR_REG_HIST_OFFSETX 0x44, 0x1FFF
#define RGBIR_REG_HIST_OFFSETY 0x46, 0x1FFF
#define RGBIR_REG_IMONITOR_EN 0x00, 0x0020
#define RGBIR_REG_IR_OFFSET_EN 0x00, 0x0008
#define RGBIR_REG_MIU_BASE_ADDR 0x50, 0xFFFF
#define RGBIR_REG_MIU_BASE_ADDR_1 0x52, 0xFFFF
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
#define SGDMAR_REG_CRC_MODE 0x28, 0x0003
#define SGDMAR_REG_RADDR0 0x0C, 0xFFFF
#define SGDMAR_REG_RADDR0_1 0x0E, 0xFFFF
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
#define SGDMAR_REG_SWRST_TOP 0x00, 0x4000
#define SGDMAR_REG_TRIGGER 0x00, 0x0100
#define SGDMAR_REG_TRIGGER_MD 0x00, 0x0C00
#define SGDMAW_REG_CRC_MODE 0x28, 0x0003
#define SGDMAW_REG_RING_BUF_LINESM1 0x26, 0xFFFF
#define SGDMAW_REG_RING_BUF_MODE 0x28, 0x0030
#define SGDMAW_REG_RING_HOLDEXT_MODE 0x28, 0x00C0
#define SGDMAW_REG_SWRST_AXI 0x00, 0x2000
#define SGDMAW_REG_SWRST_ENG 0x00, 0x1000
#define SGDMAW_REG_SWRST_TOP 0x00, 0x4000
#define SGDMAW_REG_TRIGGER 0x00, 0x0100
#define SGDMAW_REG_TRIGGER_MD 0x00, 0x0C00
#define SGDMAW_REG_WADDR0 0x0C, 0xFFFF
#define SGDMAW_REG_WADDR0_1 0x0E, 0xFFFF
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
#define STA_REG_AE_INT_ROW_NUM 0x2C, 0x001F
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
#define STA_REG_HISTO_ROI_0_MODE 0xC0, 0x0001
#define STA_REG_HISTO_STATIS_BASE 0x18, 0xFFFF
#define STA_REG_HISTO_STATIS_BASE_1 0x1A, 0xFFFF
#define STA_REG_HISTO_STAWIN_X_OFFSET_0 0xD2, 0x007F
#define STA_REG_HISTO_STAWIN_X_SIZE_M1_0 0xD4, 0x007F
#define STA_REG_HISTO_STAWIN_Y_OFFSET_0 0xD6, 0x007F
#define STA_REG_HISTO_STAWIN_Y_SIZE_M1_0 0xD8, 0x007F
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
#define TNR_REG_DE_EG_PMIN_SWING_ROUNDER_EN 0xB0, 0x0008
#define TNR_REG_DE_SWING_ROUNDER_SEL 0xB0, 0x0040
#define TNR_REG_DPCM_SWING_ROUNDER_EN 0xAA, 0x0040
#define TNR_REG_EG_PMIN_SWING_ROUNDER_EN 0xAA, 0x0400
#define TNR_REG_EG_STEPSIZE_SWING_ROUNDER_EN 0xAA, 0x0800
#define TNR_REG_EN_SWING_AUTO_EN 0xA0, 0x0040
#define TNR_REG_TNR_420TO422_MODE 0x60, 0x0020
#define TNR_REG_TNR_COMP_EN 0x60, 0x0004
#define TNR_REG_TNR_COMP_MODE 0x60, 0x0008
#define TNR_REG_TNR_EE_BLENDING_EN 0x60, 0x0002
#define TNR_REG_TNR_EN 0x60, 0x0001
#define TNR_REG_TNR_REF_FMT 0x60, 0x0010
#define TNR_REG_TNR_TR_ROUNDER 0x90, 0x000C
#define TNR_REG_TNR_TR_SWING_AUTO_EN 0x90, 0x0002
#define WDR0_REG_WDR_FRAME_1ST_EN 0x00, 0x0040
#define XVR_REG_ISP_SW_WDMA0_RSTZ 0xAE, 0x0001
#define XVR_REG_ISP_SW_WDMA1_RSTZ 0xAE, 0x0002
#define YUV_REG_CROP_EN 0xA0, 0x0001
#define YUV_REG_CROP_HSIZE_M1 0xA4, 0x1FFF
#define YUV_REG_CROP_H_ST 0xA2, 0x1FFF
#define YUV_REG_CROP_TYPE 0xA0, 0x0006
#define YUV_REG_CROP_VSIZE_M1 0xA8, 0x1FFF
#define YUV_REG_CROP_V_ST 0xA6, 0x1FFF
#define YUV_REG_YUVDMA420_SEL 0x20, 0x0400

static inline u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit);
void IspHalDbgWdrSetParam(u32 uBg1X, u32 uBg1Y, u32 uBg2Ly2S, u32 uBg3Ly3S);
static inline int _IntToTwosComplement(int in, int in_unsign, int in_bit, int out_bit);
static inline int _TwosComplementToInt(int in, int out_unsign, int in_bit, int out_bit);
inline volatile Infinity6c_reg_isp_dmagw *_HalIspDmagwBase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
inline volatile Infinity6c_reg_sgdmaw *_HalIspSgdmawBase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
inline volatile Infinity6c_reg_isp_dmagr *_HalIspDmagrBase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
inline volatile Infinity6c_reg_sgdmar *_HalIspSgdmarBase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspRdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspRdmaAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspRdmaSwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);
inline int HalIspRdmaReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspRdmaReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspRdmaReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);
int HalIspRdmaReqBlank(ISP_HAL_HANDLE hnd, IspDmaId_e id, int blank);
int HalIspRdmaBaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);
int HalIspRdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspRdmaDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int HalIspRdmaSetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX);
inline int HalIspRdma0Y2BEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRdma0Y2BDiEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRdma0Y2BSwapYC(ISP_HAL_HANDLE hnd, MS_BOOL bYcSwap);
int HalIspRdma0Y2BSwapUV(ISP_HAL_HANDLE hnd, MS_BOOL bUvSwap);
inline int HalIspRdma0Y2B422to444Mode(ISP_HAL_HANDLE hnd, YUV422_TO_444_MODE eMode);
int HalIspRdmaBypassDe(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
inline int HalIspRdmaEnableDe(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspRdmaSetFifoSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 u16Size);
int HalIspRdmaSetCrcMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, MHalCrcMode_e eCrcMode);
int HalIspDmaFetchRingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspDmaFetchSetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size);
int HalIspWdmaAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspWdmaSwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspWdmaSetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspWdmaReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspWdmaReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int HalIspWdmaReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);
int HalIspWdmaStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspWdmaBaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr);
int HalIspWdmaDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int HalIspDmaRingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspDmaSetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size);
int HalIspWdmaSetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);
int HalIspWdmaSetFifoSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 u16Size);
int HalIspWdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspWdmaSetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt);
inline int HalIspDmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
inline int HalIspDmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalIspWdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode);
inline int HalIspDmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection);
int HalIspDmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width);
int HalIspDmaDbfEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn);
unsigned int HalIspRgbIrDmaGetId(void);
inline unsigned int HalIspExtWdmaGetId(void);
int HalIspIsExtWdma420(void);
MS_BOOL HalIspIsExtWdmaEnable(ISP_HAL_HANDLE hnd);
u16 HalIspExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd);
inline int HalIspExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn);
inline int HalIspExtWdmaMiuConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIspExtWdmaGetDomainInfo(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnYUV_Mode);
int HalIspExtWdmaSetModeConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
void HalIspExtWdmaGetDomainSize(ISP_EXT_WDMA_ATTR tIspExtWdmaAttr, unsigned int *pnY_Size, unsigned int *pnC_Size, unsigned int *pnV_Size);
int HalIspExtWdmaSetBaseAddr(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetSize(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetCrop(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaFifoPush(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspExtWdmaSetCrcMode(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
inline int HalIspSetSegEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn);
inline int HalIspSegRawFetchMode(ISP_HAL_HANDLE hnd, ISP_SEG_e id, u32 nEn);
inline int HalIspSetSegWidthHeight(ISP_HAL_HANDLE hnd, ISP_SEG_e id, u16 width, u16 height);
int HalIspSetSegBayerFmt(ISP_HAL_HANDLE hnd, ISP_SEG_e id, SEN_BAYER bayer);
int HalIspSetSegRGBIRFmt(ISP_HAL_HANDLE hnd, ISP_SEG_e id, SEN_RGBIR RGBIR_ID);
int HalIspSetSegOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_SEG_e id, volatile u32 Line);
int HalIspIsSegExtDma(void);
inline int HalIspSegExtWdmaEnable(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspSegExtWdmaSetPitch(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, int width, int height, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt);
inline int HalIspSegExtWdmaRawStoreEnable(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, u16 nEn);
int HalIspSegExtWdmaDataMode(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt);
int HalIspSegExtWdmaHdrOutDataMode(ISP_HAL_HANDLE hnd, ISP_HDROUT_DATA_MODE eDataMode);
int HalIspSegExtWdmaAuto(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable);
int HalIspSegExtWdmaStatusClear(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id);
int HalIspSegExtWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, u16 frame_index_mode);
inline int HalIspSegExtWdmaBaseAddr(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, ss_miu_addr_t addr);
int HalIspSegExtWdmaSetLineCnt(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, unsigned int iline_cnt);
int HalIspSegExtWdmaSwTrig(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id);
int HalIspSegExtWdmaConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);
int HalIspSegExtRdmaEnable(ISP_HAL_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspSegExtRdmaSetPitch(ISP_HAL_HANDLE hnd, ISP_SEG_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch);
int HalIspSegExtRdmaDataMode(ISP_HAL_HANDLE hnd, ISP_SEG_e id, ISP_DATAPRECISION prec);
int HalIspSegExtRdmaAuto(ISP_HAL_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable);
int HalIspSegExtRdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, ISP_SEG_e id, u16 frame_index_mode);
int HalIspSegExtRdmaBaseAddr(ISP_HAL_HANDLE hnd, EXTRDMA_PATH eNode, ss_miu_addr_t addr);
int HalIspSegExtRdmaSwTrig(ISP_HAL_HANDLE hnd, EXTRDMA_PATH eNode);
inline int HalIspSegExtRdmaConfig(ISP_HAL_HANDLE hnd, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg);
int HalIspConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh);
int HalIspSenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE_e type);
int HalIspSenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt);
int HalIspSenFmtConv(ISP_HAL_HANDLE hnd, SEN_FMT_CONV_MODE_e method);
int HalIspSenBayerFmt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer);
int HalIspSenRgbirFmt(ISP_HAL_HANDLE hnd, SEN_RGBIR RGBIR_ID);
int HalIspSenYcOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER_e order);
inline int HalIspGetYuvPipeId(void);
int HalIspWmuxSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX_e src);
int HalIspIcpAckTieEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable);
int HalIspIqEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, u8 enable);
int HalIspEnableIsp(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspSwReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
inline int HalIspIrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
void HalIspDscReset(ISP_HAL_HANDLE hnd);
void _HalIspRstLdc(ISP_HAL_HANDLE hnd);
inline void _HalIspRstArbiter(ISP_HAL_HANDLE hnd, u32 nMode);
void _HalIspCheckRstSgdma(ISP_HAL_HANDLE hnd, u32 nMode);
void HalIspIrqResetIp(ISP_HAL_HANDLE hnd, u32 nResetIpFlag);
int HalIspWdmaSwReset(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspDma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRotationSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspTnrSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspEnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspIsp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspDpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspWdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
inline int HalIspInterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int HalIspAeSetIntBlockRowNum(ISP_HAL_HANDLE hnd, volatile u32 u4Num);
int HalIspAeSetDgainP0(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1);
int HalIspAeSetDgainP1(ISP_HAL_HANDLE hnd, int enable, int dgain);
int HalIspAeSetDgainPost(ISP_HAL_HANDLE hnd, int enable, int dgain);
int HalIspAeStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
inline int HalIspAeSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT_e eSource);
int HalIspAeSetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win);
int HalIspAeSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspAwbStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspAwbGetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable);
int HalIspAeAwbStatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE_e mode);
int HalIspAwbSetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win);
inline int HalIspAwbSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource);
int HalIspAwbGetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT_e *peSource);
int HalIspAwbSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspAfStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bInit);
inline int HalIspAfSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT_e eSource);
int HalIspAfGetSourceSelect(ISP_HAL_HANDLE hnd, u8 *eSource);
int HalIspAfSetRoiMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);
int HalIspAfGetRoiMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number);
int HalIspAfSetBnr(ISP_HAL_HANDLE hnd, const IspAfBnr_t *pData);
int HalIspAfGetBnr(ISP_HAL_HANDLE hnd, volatile IspAfBnr_t *pData);
int HalIspAfSetYParam(ISP_HAL_HANDLE hnd, u8 r, u8 g, u8 b);
int HalIspAfGetYParam(ISP_HAL_HANDLE hnd, u8 *r, u8 *g, u8 *b);
int HalIspAfSetPreFilter(ISP_HAL_HANDLE hnd, const IspAfPreFilter_t *pData);
int HalIspAfGetPreFilter(ISP_HAL_HANDLE hnd, volatile IspAfPreFilter_t *pData);
int HalIspAfSetFirFilter(ISP_HAL_HANDLE hnd, const IspAfFirFilter_t *pData);
int HalIspAfGetFirFilter(ISP_HAL_HANDLE hnd, volatile IspAfFirFilter_t *pData);
int HalIspAfSetYMap(ISP_HAL_HANDLE hnd, const IspAfYMap_t *pData);
inline int HalIspAfGetYMap(ISP_HAL_HANDLE hnd, volatile IspAfYMap_t *pData);
int HalIspAfSetLdg(ISP_HAL_HANDLE hnd, const IspAfLdg_t *pData);
int HalIspAfGetLdg(ISP_HAL_HANDLE hnd, volatile IspAfLdg_t *pData);
int HalIspAfSetPeakMode(ISP_HAL_HANDLE hnd, const IspAfPeakMode_t *pData);
int HalIspAfGetPeakMode(ISP_HAL_HANDLE hnd, volatile IspAfPeakMode_t *pData);
int HalIspAfSetGMode(ISP_HAL_HANDLE hnd, const IspAfGMode_t *pData);
int HalIspAfGetGMode(ISP_HAL_HANDLE hnd, volatile IspAfGMode_t *pData);
int HalIspAfGetNumWins(ISP_HAL_HANDLE hnd, volatile int *num);
int HalIspAfSetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx, u8 af_src, u8 gmode_en);
int HalIspAfGetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx);
int HalIspAfSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspAfSetFilterAttr(ISP_HAL_HANDLE hnd, const IspAfFilterAttr_t *paf_filter_attr);
int HalIspAfGetFilterAttr(ISP_HAL_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr);
int HalIspAfSetFilterSq(ISP_HAL_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq);
int HalIspAfGetFilterSq(ISP_HAL_HANDLE hnd, volatile IspAfFilterSq_t *paf_filtersq);
int HalIspHistoStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx);
inline int HalIspHistoSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT_e eSource);
int HalIspHistoGetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable, int idx);
int HalIspHistoGetSourceSelect(ISP_HAL_HANDLE hnd, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx);
int HalIspHistoSetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr);
int HalIspHistoSetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx);
int HalIspHistoGetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx);
int HalIspHistoSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspRgbirStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRgbirSetWins(ISP_HAL_HANDLE hnd, IspRgbirWin_t *win);
int HalIspRgbirSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);
int HalIspRgbirSetMonitorEnable(ISP_HAL_HANDLE hnd);
int HalIspLatchMode(ISP_HAL_HANDLE hnd, MS_BOOL enable);
u16 HalIspGetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspSetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line);
int HalIspSetLineCountInt0(ISP_HAL_HANDLE hnd, u32 Line);
int HalIspSetHdrBufLineCountY(ISP_HAL_HANDLE hnd, u32 Line);
int HalIspSetHdrCoreLineCountY(ISP_HAL_HANDLE hnd, u32 Line);
u32 HalIspGetDbgOut(ISP_HAL_HANDLE hnd, u32 mode, u32 mux);
u32 HalIspGetDbgOutLineCnt(ISP_HAL_HANDLE hnd);
u32 HalIspGetDbgOutPixelCnt(ISP_HAL_HANDLE hnd);
u32 HalIspGetDbgInputPixelCnt(ISP_HAL_HANDLE hnd);
inline u32 HalIspGetDbgInputLineCnt(ISP_HAL_HANDLE hnd);
u32 HalIspGetDbgSclAck(ISP_HAL_HANDLE hnd);
inline u32 HalIspGetDbgRotBaseAddr(ISP_HAL_HANDLE hnd);
inline u32 HalIspGetDbg3dnrRingIndex(ISP_HAL_HANDLE hnd);
u32 HalIspGetDbgMiscDone(ISP_HAL_HANDLE hnd);
int HalIspInitReg(ISP_HAL_HANDLE hnd);
int HalIspInitSwIfWdma(ISP_HAL_HANDLE hnd);
int HalIspDeinitSwIfWdma(ISP_HAL_HANDLE hnd);
inline MS_BOOL HalIspIsFrameMode(ISP_HAL_HANDLE hnd);
int HalIspWdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn);
int HalIspRawStoreMode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode);
int HalIspRawFetchMode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode);
int HalIsp4PixelDataPakAtMsbToWdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable);
int HalIspGamma16to12Enable(ISP_HAL_HANDLE hnd, u32 id, MS_BOOL enable);
int HalIspHdrEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRdmaMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel);
int HalIspRdmaBaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);
int HalIspRdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int HalIspRdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num);
int HalIspRdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel);
int HalIspWdmaMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);
int HalIspWdmaBaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index);
int HalIspWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int HalIspWdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line);
int HalIspInputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height);
inline u16 ISP_DNR_ConvertBpp(Isp3DNRCompressLevel_e eDnrCompressLevel);
u16 _ISP_DNR_CalRefReqNum(Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width);
u16 _ISP_DNR_CalHistReqNum(IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width);
int HalIspDnrPreHistDsSelect(ISP_HAL_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width);
int HalIspDnrSetRdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);
int HalIspDnrSetWdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax);
int HalIspDnrSetInputImageResolution(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height);
int HalIspDnrSetBayerFmt(ISP_HAL_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer);
int HalIspDnrSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t u32Buffer);
int HalIspDnrSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);
int HalIspDnrTrigger1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine);
MS_BOOL HalIspDnrGet1stFrameStatus(ISP_HAL_HANDLE hnd);
int HalIspDnrAfter1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr);
int HalIspDnrEngineClockEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int HalIspDnrEngineEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable);
int HalIspDnrEngineSwReset(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL reset);
int HalIspDnrReadIqNoiseEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);
int HalIspHdrReadDynamicAlignEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);
int HalIspDnrRdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel);
int HalIspDnrWdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel);
int HalIspDnrCompressBitDepth(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width);
int HalIspDnrDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode);
u32 HalIsp3dnrGetRefBufSizeByLevel(u32 nWidth, u32 nHeight, Isp3DNRCompressLevel_e eDnrCompressLevel);
u32 HalIsp3dnrGetRefBufSize(u32 nWidth, u32 nHeight, IspDNRDataArrange_e eDataMode, IspDNRBitDepth_e eBitDepth, IspDNRDramRowMode_e eRowNum, IspDNRBlockWidth_e eBlockWidth);
u32 HalIsp3dnrGetHistBufSize(u32 nWidth, u32 nHeight, IspDNRPreHistDS_e ePreHistDS);
int HalIsp3dnrPvEnable(ISP_HAL_HANDLE hnd);
int HalIsp3dnrManualSwingRounderEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn);
int HalIsp3dnrAutoSwingRounderEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn);
int HalIspDnrSetCompressRounder(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e dnr_comp_level, IspDnrCompRounder_e eRounderSwingEn, u8 u8Rounder);
IspDNRBitDepth_e ISP_TNR_ConvertBitDepth(Isp3DNRCompressLevel_e eDnrCompressLevel);
u16 ISP_TNR_ConvertYuvFmt(Isp3DNRCompressLevel_e eDnrCompressLevel);
u16 ISP_TNR_ConvertDscBpp(IspDNRBitDepth_e eBitDepth);
u16 HalIspDscCalReqNum(Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width, u16 u16Height, ISP_DSC_RET_e eRetCase);
int ceil_log2(int val);
inline int ceil_isp(unsigned int val, int divider);
void putbits(int val, int size, unsigned char *buf, int *bit_count);
int getbits(int size, unsigned char *buf, int *bit_count, int sign_extend);
inline int Qp2Qlevel(dsc_cfg_t *dsc_cfg, int qp, int cpnt);
int compute_offset(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup, int groupsPerLine, int grpcnt);
int compute_rc_parameters(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup, int numSsps);
inline void check_qp_for_overflow(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup);
void write_pps(unsigned char *buf, dsc_cfg_t *dsc_cfg);
void set_defaults_iq_tunning(dsc_cmd_args_t *ptDscCmdArgs, u16 uBpp, u16 uIsYuv420);
void set_defaults(dsc_cmd_args_t *ptDscCmdArgs, u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420);
inline void dump_dsc(dsc_cfg_t *dsc_cfg);
void init_dsc(u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420);
int HalIspDnrDscConfigPPS(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, u16 u16Width, u16 u16Height);
inline u16 _ISP_TNR_CalReqNum(Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width);
u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3DNRCompressLevel_e eDnrCompressLevel);
int HalIspTnrSetFrameAddress(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn);
int HalIspTnrSetRdmaConfig(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);
int HalIspTnrSetWdmaConfig(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);
int HalIspTnrEngineConfig(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn);
int HalIspTnrEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn);
int HalIspTnrEngineUpdate(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);
int HalIspImiEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn, ss_miu_addr_t nMiuAddr);
int HalIspImiReservedSize(void);
int HalIspImiGetWidthLimit(void);
int HalIspRotEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRotEngineSwReset(ISP_HAL_HANDLE hnd, MS_BOOL reset);
int HalIspRotRdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspRotSetRdmaRingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, u8 u8BufNum);
int HalIspRotBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width);
MS_BOOL HalIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection);
int HalIspRotDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection);
int HalIspRotSetRdmaBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pu32AddrBase, MS_BOOL bRingEn);
int HalIspRotRdmaHBlanking(ISP_HAL_HANDLE hnd, u16 u16HBlanking);
int HalIspRotSetFramePeriod(u32 nDevId, ISP_HAL_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);
int HalIspRotGetInputImageResolution(ISP_HAL_HANDLE hnd, u16 *u16Width, u16 *u16Height);
int HalIspRotRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);
int HalIspRotRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);
u16 HalIspRotGetOutputLineCnt(ISP_HAL_HANDLE hnd);
MS_BOOL _HalIspRotIsRotType(IspRotationType_e eRotDirection);
MS_BOOL _HalIspRotIsFlipType(IspRotationType_e eRotDirection);
int HalIspRotConfig(ISP_HAL_HANDLE hnd, IspROTAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);
int HalIspRotDmaMiuReqParam(ISP_HAL_HANDLE hnd);
MS_BOOL HalIspRotEngineMode(IspRotationType_e eRotDirection);
u32 HalIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);
void HalIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);
int HalIspMotionEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int HalIspMotionSetBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn);
int HalIspMotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);
int HalIspMotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);
int HalIspMotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum);
int HalIspMotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle);
u32 HalIspMotionCalRefBufSize(u32 nWidth, u32 nHeight);
int HalIspNeSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr);
MS_BOOL HalIspNeIsSupported(void);
u32 HalIspNeCalRefBufSize(void);
int HalIspNeEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
u32 HalIspWdrGetBigBufSize(void);
inline u32 _HalIspWdrGetSmallLv2BufSize(void);
inline u32 _HalIspWdrGetSmallLv3BufSize(void);
u32 HalIspWdrGetSmallBufSize(void);
void HalIspWdrSetBigBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer);
void HalIspWdrSetSmallBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer);
void HalIspWdrSetMloadBuffer(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer);
void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height);
void HalIspWdrSetLocalSizeEX(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
int HalIspWdrMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable);
int HalIspWdrTrigger1stFrame(ISP_HAL_HANDLE hnd);
int HalIspWdrSetWdmaConfig(ISP_HAL_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);
int HalIspWdrSetRdmaConfig(ISP_HAL_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable);
void HalIspSaveDebugValue(ISP_HAL_HANDLE hnd, u16 value);
inline int HalIspWriteRegWithBankAddr(ss_miu_addr_t u32BankAddr, u16 u16Value);
inline u16 HalIspReadRegWithBankAddr(ss_miu_addr_t u32BankAddr);
unsigned int HalIspVifGetHdrChOffset(void);
unsigned int HalIspVifGetSensorMask(ISP_HAL_HANDLE hnd);
MS_BOOL HalIspVifSensorMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);
int HalIspVifVcMux2PipeSelect(ISP_HAL_HANDLE hnd, u32 nPipe, MS_BOOL bOnOff, u32 nFifoSel);
int HalIspVifVcMuxGetAfifoSelect(ISP_HAL_HANDLE hnd, u32 nPipe);
MS_BOOL HalIspGetRawIspIdle(ISP_HAL_HANDLE hnd);
MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, u32 ch);
inline MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);
void HalIspInputMaskRegShadow(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff);
IspCmdqIf_t *HalIspChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew);
void HalIspClrCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event);
void HalIspMaskCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);
void HalIspForceCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn);
void HalIspPollCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, u32 u32PollTime);
void HalIspGetMaskCmdqIrq(ISP_HAL_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1);
u32 HalIspGetCmdqBuffSizePerFrame(void);
int HalIspGetIpCmdsqTrigBusId(u32 nDevId, ISP_HAL_HANDLE hnd, u32 u32Event);
int HalIspSetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 nFenceID);
u16 HalIspGetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int HalIspSetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id, u16 nFenceID);
u16 HalIspGetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id);
void HalIspPollCmdqRegValue(ISP_HAL_HANDLE hnd, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime);
MS_BOOL HalIspIsPreRotMode(IspRotationType_e eRotType);
inline MS_BOOL HalIspIsHwPreRotSupported(void);
int HalIspIsHwPost3DNR(void);
int HalIspHwStatisticsMemSize(void);
void HalIspHwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, ss_miu_addr_t u32PhysAddr);
unsigned int HalIspHwStatisticsGetSizeAE(void);
unsigned int HalIspHwStatisticsGetSizeAWB(void);
inline unsigned int HalIspHwStatisticsGetSizeHisto(void);
unsigned int HalIspHwStatisticsGetSizeAF(void);
unsigned int HalIspHwStatisticsGetSizeRgbir(void);
unsigned int HalIspHwStatisticsGetSizeNE(void);
void *HalIspHwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex);
void *HalIspHwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex);
void *HalIspHwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex);
void *HalIspHwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex);
void *HalIspHwStatisticsGetBuffInfoRgbir(ISP_HAL_HANDLE hnd, unsigned int nRgbirIndex);
void *HalIspHwStatisticsGetBuffInfoNE(ISP_HAL_HANDLE hnd, unsigned int nNeIndex);
inline unsigned int HalIspHwStatisticsGetOffsetAE(unsigned int nAeIndex);
unsigned int HalIspHwStatisticsGetOffsetAWB(unsigned int nAwbIndex);
unsigned int HalIspHwStatisticsGetOffsetHisto(unsigned int nHistoIndex);
unsigned int HalIspHwStatisticsGetOffsetAF(unsigned int nAfIndex);
unsigned int HalIspHwStatisticsGetOffsetRgbir(unsigned int nRgbirIndex);
unsigned int HalIspHwStatisticsGetOffsetNE(unsigned int nNeIndex);
int HalIspAwbStatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel, RECT_t *ptAwbCrop);
int HalIspHistoStatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx);
void HalIsp3AStatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight);
int HalIspAfFilterAttrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfFilterSqConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfBnrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfYParamConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfPreFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfFirFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfYMapConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfLdgConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfPeakModeConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
int HalIspAfGModeConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr);
u8 HalIspReadDramId(void);
u16 HalIspReadResolutionId(void);
MS_BOOL HalIspCheckChipCapability(u32 u32Width, u32 u32Height);
MS_BOOL HalIspCheckHdrCapability(void);
MS_BOOL HalIspCheckRotationCapability(IspRotationType_e eRotDirection);
MS_BOOL HalIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth);
u16 HalIspGetVpeCmdqFenceId(void);
u8 HalIspRotGetMiuReqNum(void);
void HalIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);
void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);
u8 HalIspMotionRdmaGetMiuReqNum(void);
int HalIspInit(u32 nDevId, ISP_HAL_HANDLE *p_handle);
int HalIspDeinit(ISP_HAL_HANDLE hnd);
int HalIspShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen);
void HalIspDumpReg(u16 BankNo);

u32 g_u32IspRstDelay = 2;

u32 g_u32IspHalRotHblk;

u32 g_u32IspHalTnrDscRingLines = 0x10;

u16 g_u16IspHalTnrWdmaWreqth = 0x80;

u16 g_u16IspHalTnrWdmaWsize = 5;

u32 g_u32IspHalLogFlag;

static inline u8 _IspHalLogFlagEnabled(u32 u32CheckFlagBit)
{
    return (g_u32IspHalLogFlag & u32CheckFlagBit) ? 1 : 0;
}

u32 g_u32IspWdrBg1Xnum;

u32 g_u32IspWdrBg1Ynum;

u32 g_u32IspWdrBg2Ly2S;

u32 g_u32IspWdrBg2Ly3S;

void IspHalDbgWdrSetParam(u32 uBg1X, u32 uBg1Y, u32 uBg2Ly2S, u32 uBg3Ly3S)
{
    g_u32IspWdrBg1Xnum = uBg1X;
    g_u32IspWdrBg1Ynum = uBg1Y;
    if ((uBg2Ly2S - 4) < 5)
        g_u32IspWdrBg2Ly2S = uBg2Ly2S;
    if (uBg3Ly3S < 4)
        g_u32IspWdrBg2Ly3S = uBg3Ly3S;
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

inline volatile Infinity6c_reg_isp_dmagw *_HalIspDmagwBase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        return ISP_HND(hnd)->dmaw0_cfg;
    case E_ISP_DMA_PIPE1:
        return ISP_HND(hnd)->dmaw1_cfg;
    case E_ISP_DMA_PIPE2:
        return ISP_HND(hnd)->dmaw2_cfg;
    case E_ISP_DMA_PIPE3:
        return ISP_HND(hnd)->dmaw3_cfg;
    default:
        ISP_HAL_LOG("ISP_DMAGW %d does not exist.\n", id);
        break;
    }
    return NULL;
}

inline volatile Infinity6c_reg_sgdmaw *_HalIspSgdmawBase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    unsigned int base;
    unsigned short offset;
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        return ISP_HND(hnd)->sgw0_cfg;
    case E_ISP_DMA_PIPE1:
        return ISP_HND(hnd)->sgw1_cfg;
    case E_ISP_DMA_PIPE2:
        return ISP_HND(hnd)->sgw2_cfg;
    case E_ISP_DMA_PIPE3:
        return ISP_HND(hnd)->sgw3_cfg;
    case E_ISP_DMA_EXT_PIPE0:
    case E_ISP_DMA_EXT_PIPE1:
    case E_ISP_DMA_EXT_PIPE2:
        base = (unsigned int)ISP_HND(hnd)->sgw420_cfg;
        offset = (id & 0x3) * 0x80;
        return (volatile Infinity6c_reg_sgdmaw *)(base + offset);
    default:
        ISP_HAL_LOG("ISP_WDMA %d does not exist.\n", id);
        break;
    }
    return NULL;
}

inline volatile Infinity6c_reg_isp_dmagr *_HalIspDmagrBase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        return ISP_HND(hnd)->dmar0_cfg;
    case E_ISP_DMA_PIPE1:
        return ISP_HND(hnd)->dmar1_cfg;
    default:
        ISP_HAL_LOG("ISP_DMAGR %d does not exist.\n", id);
        break;
    }
    return NULL;
}

inline volatile Infinity6c_reg_sgdmar *_HalIspSgdmarBase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        return ISP_HND(hnd)->sgr0_cfg;
    case E_ISP_DMA_PIPE1:
        return ISP_HND(hnd)->sgr1_cfg;
    default:
        ISP_HAL_LOG("ISP_WDMA %d does not exist.\n", id);
        break;
    }
    return NULL;
}

int HalIspRdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_RDMA_EN, enable);

    return 0;
}

int HalIspRdmaAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_TRIGGER_MD, enable == 0);

    return 0;
}

int HalIspRdmaSwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_TRIGGER, 1);
    ISP_REG_WM(dma, SGDMAR_REG_RDMA_EN, 1);

    return 0;
}

inline int HalIspRdmaReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{

    return 0;
}

int HalIspRdmaReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_RQOSTH, (thd >= 0xFF) ? 0xFF : thd);

    return 0;
}

int HalIspRdmaReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{

    return 0;
}

int HalIspRdmaReqBlank(ISP_HAL_HANDLE hnd, IspDmaId_e id, int blank)
{
    volatile Infinity6c_reg_isp_dmagr *dma = _HalIspDmagrBase(hnd, id);
    ISP_REG_WM(dma, DMAGR_REG_ISP_RDMA_TG_HBLK, (blank >= 0x3F) ? 0x3F : blank);

    return 0;
}

int HalIspRdmaBaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_RADDR0, addr >> 4);
    ISP_REG_WM(dma, SGDMAR_REG_RADDR0_1, addr >> 20);
    ISP_REG_WM(dma, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(dma, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    return 0;
}

int HalIspRdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_RREQ_RST, 1);
    ISP_REG_WM(dma, SGDMAR_REG_SWRST_ENG, 1);
    ISP_REG_WM(dma, SGDMAR_REG_SWRST_AXI, 1);
    ISP_REG_WM(dma, SGDMAR_REG_SWRST_TOP, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, 0);
    ISP_REG_WM(dma, SGDMAR_REG_SWRST_ENG, 0);
    ISP_REG_WM(dma, SGDMAR_REG_SWRST_AXI, 0);
    ISP_REG_WM(dma, SGDMAR_REG_SWRST_TOP, 0);
    ISP_REG_WM(dma, SGDMAR_REG_RREQ_RST, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RDMA_RSTZ, 1);
    ISP_REG_WM(dma, SGDMAR_REG_RSTATUS_CLR, 1);
    ISP_REG_WM(dma, SGDMAR_REG_REVENT_CLR, 0xFF);
    ISP_REG_WM(dma, SGDMAR_REG_RBASE_CLR, 1);

    return 0;
}

int HalIspRdmaDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile Infinity6c_reg_isp_dmagr *dma = _HalIspDmagrBase(hnd, id);
    u16 mode;
    switch (prec)
    {
    case ISP_DATAPRECISION_8:
    case ISP_DATAPRECISION_1T4P_8:
        mode = 0;
        break;
    case ISP_DATAPRECISION_10:
    case ISP_DATAPRECISION_1T4P_10:
        mode = 1;
        break;
    case ISP_DATAPRECISION_16:
    case ISP_DATAPRECISION_1T4P_16:
        mode = 2;
        break;
    case ISP_DATAPRECISION_12:
    case ISP_DATAPRECISION_1T4P_12:
        mode = 3;
        break;
    case ISP_DATAPRECISION_FBC_12:
        mode = 6;
        break;
    case ISP_DATAPRECISION_48:
        mode = 7;
        break;
    default:
        return -1;
    }
    ISP_REG_WM(dma, DMAGR_REG_ISP_RDMA_MODE, mode);
    return 0;
}

int HalIspRdmaSetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch, u16 u16StartX)
{
    volatile Infinity6c_reg_isp_dmagr *dmar = _HalIspDmagrBase(hnd, id);
    volatile Infinity6c_reg_sgdmar *sgdmar = _HalIspSgdmarBase(hnd, id);
    ISP_DATAPRECISION isp_data_prec = prec;
    int denomt;
    int _1tnp;
    u16 rdma_pitch;
    u16 rdma_width;
    u16 dsp_mode = 0;
    int nChunk_size_48b;
    int nWidthPixels;
    switch (isp_data_prec)
    {
    case ISP_DATAPRECISION_16:
        denomt = 8;
        _1tnp = 1;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 7) / denomt);
        break;
    case ISP_DATAPRECISION_12:
        denomt = 32;
        _1tnp = 1;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 31) / denomt * 3);
        break;
    case ISP_DATAPRECISION_10:
        denomt = 64;
        _1tnp = 1;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 63) / denomt * 5);
        break;
    case ISP_DATAPRECISION_8:
        denomt = 16;
        _1tnp = 1;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 15) / denomt);
        break;
    case ISP_DATAPRECISION_FBC_12:
        denomt = 16;
        _1tnp = 8;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 15) / denomt);
        break;
    case ISP_DATAPRECISION_16_MODE2:
        denomt = 8;
        _1tnp = 1;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 7) / denomt);
        isp_data_prec = ISP_DATAPRECISION_16;
        dsp_mode = 3;
        break;
    case ISP_DATAPRECISION_CE_6:
        denomt = 32;
        _1tnp = 1;
        rdma_width = ISP_RDMA_WIDTH_CLAMP((width + 31) / denomt * 3);
        isp_data_prec = ISP_DATAPRECISION_16;
        break;
    case ISP_DATAPRECISION_48:
        denomt = 16;
        _1tnp = 1;
        nWidthPixels = (width + 5) / 6;
        nChunk_size_48b = (nWidthPixels + 15) / denomt;
        rdma_width = ((u32)(nChunk_size_48b * 6) >= 0x1FFF) ? 0x1FFF : nChunk_size_48b * 6;
        height = (width * height + nChunk_size_48b * 96 + 95) / (nChunk_size_48b * 96);
        width = nChunk_size_48b * denomt;
        break;
    default:
        return -1;
    }
    rdma_pitch = u32Pitch >> 4;
    ISP_HAL_DBG(0x4, "[%s] prec:%u denomt:%u _1tnp:%u, isp_data_prec:%u width:%u height:%u pitch:%u rdma_pitch:%u\n", __func__, prec, denomt, _1tnp, isp_data_prec, width, height, u32Pitch, rdma_pitch);
    ISP_REG_WM(sgdmar, SGDMAR_REG_RPITCH, rdma_pitch);
    HalIspRdmaDataPrecision(hnd, id, isp_data_prec);
    ISP_REG_WM(sgdmar, SGDMAR_REG_RWIDTH, rdma_width);
    ISP_REG_WM(sgdmar, SGDMAR_REG_RHEIGHT, height);
    ISP_REG_WM(sgdmar, SGDMAR_REG_RWIDTH_PIXELS, (width + _1tnp - 1) / _1tnp);
    ISP_REG_WM(dmar, DMAGR_REG_ISP_RDMA_STARTX, u16StartX / _1tnp);
    ISP_REG_WM(ISP_HND(hnd)->isp2_cfg, ISP2_REG_RDMA_DSP_MODE, dsp_mode);
    return 0;
}

inline int HalIspRdma0Y2BEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}

int HalIspRdma0Y2BDiEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}

int HalIspRdma0Y2BSwapYC(ISP_HAL_HANDLE hnd, MS_BOOL bYcSwap)
{

    return 0;
}

int HalIspRdma0Y2BSwapUV(ISP_HAL_HANDLE hnd, MS_BOOL bUvSwap)
{

    return 0;
}

inline int HalIspRdma0Y2B422to444Mode(ISP_HAL_HANDLE hnd, YUV422_TO_444_MODE eMode)
{

    return 0;
}

int HalIspRdmaBypassDe(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Infinity6c_reg_isp_dmagr *dma = _HalIspDmagrBase(hnd, id);
    ISP_REG_WM(dma, DMAGR_REG_422YMSB_MODE, enable == 0);

    return 0;
}

inline int HalIspRdmaEnableDe(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{

    return 0;
}

int HalIspRdmaSetFifoSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 u16Size)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_RFIFOSIZE, u16Size);
    if (id != E_ISP_DMA_PIPE0)
    {
        if (id != E_ISP_DMA_PIPE1)
            return 0;
        if (u16Size == 3)
            id = E_ISP_DMA_PIPE0;
    }
    ISP_REG_WM(dma, SGDMAR_REG_RFIFOSTART, id);

    return 0;
}

int HalIspRdmaSetCrcMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, MHalCrcMode_e eCrcMode)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_CRC_MODE, eCrcMode);

    return 0;
}

int HalIspDmaFetchRingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    if (enable)
    {
        ISP_REG_WM(dma, SGDMAR_REG_RING_BUF_MODE, 1);
        ISP_REG_WM(dma, SGDMAR_REG_RING_HOLDEXT_MODE, 0);
        ISP_REG_WM(dma, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    }
    else
    {
        ISP_REG_WM(dma, SGDMAR_REG_RING_BUF_MODE, 0);
    }
    return 0;
}

int HalIspDmaFetchSetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    ISP_REG_WM(dma, SGDMAR_REG_RING_BUF_LINESM1, size);

    return 0;
}

int HalIspWdmaAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_TRIGGER_MD, enable == 0);

    return 0;
}

int HalIspWdmaSwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_TRIGGER_MD, 1);
    ISP_REG_WM(dma, SGDMAW_REG_TRIGGER, 1);

    return 0;
}

int HalIspWdmaSetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{

    return 0;
}

int HalIspWdmaReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{

    return 0;
}

int HalIspWdmaReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{

    return 0;
}

int HalIspWdmaReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{

    return 0;
}

int HalIspWdmaStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_WSTATUS_CLR, 1);

    return 0;
}

int HalIspWdmaBaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_WADDR0, addr >> 4);
    ISP_REG_WM(dma, SGDMAW_REG_WADDR0_1, addr >> 20);
    ISP_REG_WM(dma, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(dma, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    return 0;
}

int HalIspWdmaDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile Infinity6c_reg_isp_dmagw *dma = _HalIspDmagwBase(hnd, id);
    u16 mode;
    switch (prec)
    {
    case ISP_DATAPRECISION_8:
        mode = 0;
        break;
    case ISP_DATAPRECISION_10:
        mode = 1;
        break;
    case ISP_DATAPRECISION_16:
        mode = 2;
        break;
    case ISP_DATAPRECISION_12:
        mode = 3;
        break;
    case ISP_DATAPRECISION_1T4P_8:
        mode = 4;
        break;
    case ISP_DATAPRECISION_1T4P_10:
        mode = 5;
        break;
    case ISP_DATAPRECISION_1T4P_16:
        mode = 6;
        break;
    case ISP_DATAPRECISION_1T4P_12:
        mode = 7;
        break;
    case ISP_DATAPRECISION_FBC_12:
        mode = 6;
        break;
    default:
        return -1;
    }
    ISP_REG_WM(dma, DMAGW_REG_ISP_WDMA_MODE, mode);
    ISP_REG_WM(dma, DMAGW_REG_CE_BYPASS_EN, 1);
    ISP_REG_WM(dma, DMAGW_REG_422YMSB_MODE, 0);
    ISP_REG_WM(dma, DMAGW_REG_ISP_WDMA_ALIGN_EN, 1);
    return 0;
}

int HalIspDmaRingBufferEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    if (enable)
    {
        ISP_REG_WM(dma, SGDMAW_REG_RING_BUF_MODE, 1);
        ISP_REG_WM(dma, SGDMAW_REG_RING_HOLDEXT_MODE, 0);
        ISP_REG_WM(dma, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    }
    else
    {
        ISP_REG_WM(dma, SGDMAW_REG_RING_BUF_MODE, 0);
    }
    return 0;
}

int HalIspDmaSetRingBufferSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, int size)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_RING_BUF_LINESM1, size);

    return 0;
}

int HalIspWdmaSetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_DATAPRECISION isp_data_prec = pitch;
    int nomt;
    int denomt;
    int _1tnp;
    u16 wdma_pitch;
    switch (isp_data_prec)
    {
    case ISP_DATAPRECISION_16:
        nomt = 16;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 7) * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_12:
        nomt = 12;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_10:
        nomt = 10;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_8:
        nomt = 8;
        denomt = 128;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 15) * nomt) / denomt);
        _1tnp = 1;
        break;
    case ISP_DATAPRECISION_1T4P_16:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width + 7) / 8);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_12:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 31) / 32) * 3);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_10:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP(((width + 63) / 64) * 5);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_1T4P_8:
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width + 15) / 16);
        _1tnp = 4;
        break;
    case ISP_DATAPRECISION_FBC_12:
        _1tnp = 8;
        wdma_pitch = ISP_WDMA_PITCH_CLAMP((width + 15) / 16);
        break;
    default:
        return -1;
    }
    ISP_REG_WM(dma, SGDMAW_REG_WIRQLINEX, 0);
    ISP_REG_WM(dma, SGDMAW_REG_WPITCH, wdma_pitch);
    HalIspWdmaDataPrecision(hnd, id, pitch);
    ISP_REG_WM(dma, SGDMAW_REG_WWIDTH, wdma_pitch);
    ISP_REG_WM(dma, SGDMAW_REG_WHEIGHT, height);
    ISP_REG_WM(dma, SGDMAW_REG_WWIDTH_PIXELS, (width + _1tnp - 1) / _1tnp);
    if (id < E_ISP_DMA_GENERAL)
    {
        switch (id)
        {
        case E_ISP_DMA_PIPE1:
            ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC1_IMGW_M1, width - 1);
            break;
        case E_ISP_DMA_PIPE2:
            ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC2_IMGW_M1, width - 1);
            break;
        case E_ISP_DMA_PIPE3:
            ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC3_IMGW_M1, width - 1);
            break;
        default:
            ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC0_IMGW_M1, width - 1);
            break;
        }
    }
    return 0;
}

int HalIspWdmaSetFifoSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 u16Size)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_WFIFOSIZE, u16Size);
    if (id == E_ISP_DMA_PIPE0)
        ISP_REG_WM(dma, SGDMAW_REG_WFIFOSTART, 0);
    else if (id == E_ISP_DMA_PIPE1)
        ISP_REG_WM(dma, SGDMAW_REG_WFIFOSTART, (u16Size == 4) ? 0 : ((u16Size == 3) ? 2 : 1));
    ISP_REG_WM(dma, SGDMAW_REG_WFIFO_MODE, 0);
    ISP_REG_WM(dma, SGDMAW_REG_WSIZE, 5);
    ISP_REG_WM(dma, SGDMAW_REG_WQOSTH, 0x37);
    return 0;
}

int HalIspWdmaReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_WREQ_RST, 1);
    ISP_REG_WM(dma, SGDMAW_REG_SWRST_ENG, 1);
    ISP_REG_WM(dma, SGDMAW_REG_SWRST_AXI, 1);
    ISP_REG_WM(dma, SGDMAW_REG_SWRST_TOP, 1);
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp_xvr_cfg, XVR_REG_ISP_SW_WDMA0_RSTZ, 0);
        break;
    case E_ISP_DMA_PIPE2:
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->isp_xvr_cfg, XVR_REG_ISP_SW_WDMA1_RSTZ, 0);
        break;
    default:
        break;
    }
    ISP_REG_WM(dma, SGDMAW_REG_SWRST_ENG, 0);
    ISP_REG_WM(dma, SGDMAW_REG_SWRST_AXI, 0);
    ISP_REG_WM(dma, SGDMAW_REG_SWRST_TOP, 0);
    ISP_REG_WM(dma, SGDMAW_REG_WREQ_RST, 0);
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp_xvr_cfg, XVR_REG_ISP_SW_WDMA0_RSTZ, 1);
        break;
    case E_ISP_DMA_PIPE2:
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->isp_xvr_cfg, XVR_REG_ISP_SW_WDMA1_RSTZ, 1);
        break;
    default:
        break;
    }
    ISP_REG_WM(dma, SGDMAW_REG_WSTATUS_CLR, 1);
    ISP_REG_WM(dma, SGDMAW_REG_WEVENT_CLR, 0xFF);
    ISP_REG_WM(dma, SGDMAW_REG_WBASE_CLR, 1);
    return 0;
}

int HalIspWdmaSetLineCnt(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int iline_cnt)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    ISP_REG_WM(dma, SGDMAW_REG_WIRQLINEX, (iline_cnt >= 0xFFFF) ? 0xFFFF : iline_cnt);

    return 0;
}

int HalIspDmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL bEnable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(handle->dma_fbc0_cfg, DMAG_FBC_REG_FBC0_ENABLE, bEnable);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(handle->dma_fbc0_cfg, DMAG_FBC_REG_FBC1_ENABLE, bEnable);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(handle->dma_fbc0_cfg, DMAG_FBC_REG_FBC2_ENABLE, bEnable);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(handle->dma_fbc0_cfg, DMAG_FBC_REG_FBC3_ENABLE, bEnable);
        break;
    default:
        return -1;
    }

    return 0;
}

inline int HalIspDmaFbdEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbd0_cfg, DMAG_FBD_REG_FBD0_ENABLE, enable);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbd0_cfg, DMAG_FBD_REG_FBD1_ENABLE, enable);
        break;
    default:
        return -1;
    }

    return 0;
}

int HalIspWdmaFifoConfig(ISP_HAL_HANDLE hnd, MS_BOOL bHdrRtMode)
{

    return 0;
}

int HalIspDmaFbcVsyncSelection(ISP_HAL_HANDLE hnd, IspWdmaFbcVsyncSelection eSelection)
{
    switch (eSelection)
    {
    case E_ISP_FBC_VSYNC_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC_VS_SEL, 0);
        break;
    case E_ISP_FBC_VSYNC_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC_VS_SEL, 1);
        break;
    case E_ISP_FBC_VSYNC_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC_VS_SEL, 2);
        break;
    case E_ISP_FBC_VSYNC_RIU_CTRL:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_FBC_VS_SEL, 3);
        break;
    default:
        return -1;
    }

    return 0;
}

int HalIspDmaFbdFrameWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width)
{
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbd0_cfg, DMAG_FBD_REG_FBD0_IMGW_M1, width - 1);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbd0_cfg, DMAG_FBD_REG_FBD1_IMGW_M1, width - 1);
        break;
    default:
        return -1;
    }

    return 0;
}

int HalIspDmaDbfEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL bEn)
{
    volatile Infinity6c_reg_isp_dmagr *dma = _HalIspDmagrBase(hnd, id);
    if (dma != (NULL))
        ISP_REG_WM(dma, DMAGR_REG_LOAD_REG, bEn == 0);

    return 0;
}

unsigned int HalIspRgbIrDmaGetId(void)
{
    return 3;
}

inline unsigned int HalIspExtWdmaGetId(void)
{
    return 8;
}

int HalIspIsExtWdma420(void)
{
    return 1;
}

MS_BOOL HalIspIsExtWdmaEnable(ISP_HAL_HANDLE hnd)
{
    if ((ISP_HND(hnd)->dmaw420_cfg->reg_sc_frm_w_v_cnt_y) == 0)
        return ISP_HND(hnd)->dmaw420_cfg->reg_sc_frm_w_dma_en;
    return 1;
}

u16 HalIspExtWdmaGetLineCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_HND(hnd)->isp1_cfg->reg_isp_out_line_cnt;
}

inline int HalIspExtWdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable, MS_BOOL bForceRiuEn)
{
    ISP_HAL_DBG(0x8, "[%s] En=%d, Riu=%d\n", __func__, bEnable, bForceRiuEn);
    if (bForceRiuEn)
    {
        if (!bEnable)
            ISP_HND(hnd)->isp_yuv_cfg->reg_yuvdma420_sel = bEnable;
        ISP_HND(hnd)->isp0_cfg->reg_isp_dma420_en = bEnable ? 1 : 0;
    }
    else
    {
        if (bEnable)
        {
            ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_DMA_EN, bEnable ? 1 : 0);
        }
        else
        {
            unsigned int nExtDmaPipe;
            volatile Infinity6c_reg_sgdmaw *dma;
            ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_DMA_EN, bEnable);
            for (nExtDmaPipe = E_ISP_DMA_EXT_PIPE0; nExtDmaPipe <= E_ISP_DMA_EXT_PIPE2; nExtDmaPipe++)
            {
                dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
                ISP_REG_WM(dma, SGDMAW_REG_WDMA_EN, bEnable);
            }
            ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_YUVDMA420_SEL, bEnable);
        }
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DMA420_EN, bEnable ? 1 : 0);
    }
    return 0;
}

inline int HalIspExtWdmaMiuConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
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
    case ISP_DOMAIN_YUV_422_PLANNER:
        *pnYUV_Mode = 0x08;
        break;
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        *pnYUV_Mode = 0x00;
        break;
    case ISP_DOMAIN_YUV_420_PLANNER:
        *pnYUV_Mode = 0x02;
        break;
    case ISP_DOMAIN_ARGB444_PACK:
    case ISP_DOMAIN_ARGB8888_PACK:
        *pnYUV_Mode = 0x10;
        break;
    }
}

int HalIspExtWdmaSetModeConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nYUV_Mode;
    unsigned int nCFilter;
    HalIspExtWdmaGetDomainInfo(tIspExtWdmaAttr, &nYUV_Mode);
    nCFilter = tIspExtWdmaAttr.bSwapUV | (tIspExtWdmaAttr.bSwapYC << 1) | (1 << 2);
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_C_FILTER, (nCFilter >= 7) ? 7 : nCFilter);
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_422TO420_MD, (nYUV_Mode == 0) ? 1 : ((nYUV_Mode >> 1) & 0x1));
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_420_PLANER, (nYUV_Mode >> 1) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_422_YC_SEP, (nYUV_Mode >> 2) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_422_PLANER, (nYUV_Mode >> 3) & 0x1);
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_422_PACK, (nYUV_Mode >> 0) & 0x1);
    if ((nYUV_Mode >> 4) & 0x1)
    {
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_444_A_VALUE, 0);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_444_V_LOCATION, 2);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_444_Y_LOCATION, 1);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_444_U_LOCATION, 0);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_444_PACK, 1);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_ARGB_MODE, 1);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_EN, 1);
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_444_PACK, 0);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_ARGB_MODE, 0);
        ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_EN, 0);
    }
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_COMPRESSION_EN, (tIspExtWdmaAttr.eCompressMode == E_MHAL_COMPRESS_MODE_TO_6BIT) ? 1 : 0);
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
    case ISP_DOMAIN_YUV_422_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        *pnV_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        break;
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        *pnY_Size = tIspExtWdmaAttr.width * tIspExtWdmaAttr.height;
        *pnC_Size = (tIspExtWdmaAttr.width * tIspExtWdmaAttr.height) >> 1;
        *pnV_Size = 0;
        break;
    case ISP_DOMAIN_YUV_420_PLANNER:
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

int HalIspExtWdmaSetBaseAddr(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;
    ss_miu_addr_t nIspExtBaseAddr;
    unsigned int nExtDmaPipe;
    volatile Infinity6c_reg_sgdmaw *dma;
    HalIspExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);
    nExtDmaPipe = E_ISP_DMA_EXT_PIPE0;
    dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
    nIspExtBaseAddr = tIspExtWdmaAttr.nExtWdmaMiuAddr[0];
    ISP_EXT_WDMA_SET_ADDR(dma, nY_Size, nIspExtBaseAddr);
    nExtDmaPipe = E_ISP_DMA_EXT_PIPE1;
    dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
    nIspExtBaseAddr = tIspExtWdmaAttr.nExtWdmaMiuAddr[1];
    ISP_EXT_WDMA_SET_ADDR(dma, nC_Size, nIspExtBaseAddr);
    nExtDmaPipe = E_ISP_DMA_EXT_PIPE2;
    dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
    nIspExtBaseAddr = tIspExtWdmaAttr.nExtWdmaMiuAddr[2];
    ISP_EXT_WDMA_SET_ADDR(dma, nV_Size, nIspExtBaseAddr);
    return 0;
}

int HalIspExtWdmaSetSize(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nExtDmaPipe;
    volatile Infinity6c_reg_sgdmaw *dma;
    u32 nIspWdmaWwidth[3] = {tIspExtWdmaAttr.width, tIspExtWdmaAttr.width, tIspExtWdmaAttr.width};
    if (tIspExtWdmaAttr.eCompressMode == E_MHAL_COMPRESS_MODE_TO_6BIT && !tIspExtWdmaAttr.bSwapUV && !tIspExtWdmaAttr.bSwapYC)
    {
        switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
        {
        case ISP_DOMAIN_YUV422_PACK:
            if (tIspExtWdmaAttr.width & 0x1F)
            {
                static u8 _u8IspTempLogCounter1 = 0;
                if (_u8IspTempLogCounter1++ == 0)
                    CamOsPrintf("[%s][WRN] Width should be 32 alignment for YUV422 while compress to 6-bit\n", __FUNCTION__);
            }
            nIspWdmaWwidth[0] = ((tIspExtWdmaAttr.width + 31) / 32) * 3;
            nIspWdmaWwidth[1] = nIspWdmaWwidth[0];
            nIspWdmaWwidth[2] = nIspWdmaWwidth[0];
            break;
        case ISP_DOMAIN_YUV420_SEMI_PLANNER:
            if (tIspExtWdmaAttr.width & 0x3F)
            {
                static u8 _u8IspTempLogCounter2 = 0;
                if (_u8IspTempLogCounter2++ == 0)
                    CamOsPrintf("[%s][WRN] Width should be 64 alignment for YUV420 while compress to 6-bit\n", __FUNCTION__);
            }
            nIspWdmaWwidth[0] = ((tIspExtWdmaAttr.width + 63) / 64) * 3;
            nIspWdmaWwidth[1] = nIspWdmaWwidth[0];
            nIspWdmaWwidth[2] = nIspWdmaWwidth[0];
            break;
        default:
            CamOsPrintf("[%s][WRN] Uses origin Width\n", __FUNCTION__);
            break;
        }
    }
    else
    {
        switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
        {
        case ISP_DOMAIN_YUV422_PACK:
        case ISP_DOMAIN_ARGB444_PACK:
        case ISP_DOMAIN_ARGB8888_PACK:
            nIspWdmaWwidth[0] = (tIspExtWdmaAttr.width + 7) / 8;
            nIspWdmaWwidth[1] = nIspWdmaWwidth[0];
            nIspWdmaWwidth[2] = nIspWdmaWwidth[0];
            break;
        case ISP_DOMAIN_YUV422_SEMI_PLANNER:
        case ISP_DOMAIN_YUV420_SEMI_PLANNER:
            nIspWdmaWwidth[0] = (tIspExtWdmaAttr.width + 15) / 16;
            nIspWdmaWwidth[1] = nIspWdmaWwidth[0];
            nIspWdmaWwidth[2] = nIspWdmaWwidth[0];
            break;
        case ISP_DOMAIN_YUV_422_PLANNER:
            nIspWdmaWwidth[0] = (tIspExtWdmaAttr.width + 15) / 16;
            nIspWdmaWwidth[1] = (tIspExtWdmaAttr.width + 31) / 32;
            nIspWdmaWwidth[2] = nIspWdmaWwidth[1];
            break;
        case ISP_DOMAIN_YUV_420_PLANNER:
            nIspWdmaWwidth[0] = (tIspExtWdmaAttr.width + 31) / 32 * 2;
            nIspWdmaWwidth[1] = (tIspExtWdmaAttr.width + 31) / 32;
            nIspWdmaWwidth[2] = nIspWdmaWwidth[1];
            break;
        default:
            CamOsPrintf("[%s][WRN] Uses origin Width\n", __FUNCTION__);
            break;
        }
    }
    switch (tIspExtWdmaAttr.eExtWdmaFmtDomainMode)
    {
    case ISP_DOMAIN_YUV422_PACK:
    case ISP_DOMAIN_ARGB444_PACK:
    case ISP_DOMAIN_ARGB8888_PACK:
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE0;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_SET_PLANE(dma, 0, 2, tIspExtWdmaAttr.height);
        break;
    case ISP_DOMAIN_YUV422_SEMI_PLANNER:
    case ISP_DOMAIN_YUV420_SEMI_PLANNER:
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE0;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_SET_PLANE(dma, 0, 1, tIspExtWdmaAttr.height);
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE1;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_SET_PLANE(dma, 1, 1, (tIspExtWdmaAttr.eExtWdmaFmtDomainMode == ISP_DOMAIN_YUV420_SEMI_PLANNER) ? ((tIspExtWdmaAttr.height + 1) >> 1) : tIspExtWdmaAttr.height);
        break;
    case ISP_DOMAIN_YUV_422_PLANNER:
    case ISP_DOMAIN_YUV_420_PLANNER:
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE0;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_SET_PLANE(dma, 0, 1, tIspExtWdmaAttr.height);
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE1;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_SET_PLANE(dma, 1, 1, (tIspExtWdmaAttr.eExtWdmaFmtDomainMode == ISP_DOMAIN_YUV_420_PLANNER) ? ((tIspExtWdmaAttr.height + 1) >> 1) : tIspExtWdmaAttr.height);
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE2;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_SET_PLANE(dma, 2, 1, (tIspExtWdmaAttr.eExtWdmaFmtDomainMode == ISP_DOMAIN_YUV_420_PLANNER) ? ((tIspExtWdmaAttr.height + 1) >> 1) : tIspExtWdmaAttr.height);
        break;
    default:
        break;
    }
    ISP_REG_WM(ISP_HND(hnd)->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MATCH_V1, tIspExtWdmaAttr.height - 1);
    return 0;
}

int HalIspExtWdmaSetCrop(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    if (tIspExtWdmaAttr.tExtWdmaCrop.x == 0 && tIspExtWdmaAttr.tExtWdmaCrop.y == 0 && tIspExtWdmaAttr.tExtWdmaCrop.width == 0 && tIspExtWdmaAttr.tExtWdmaCrop.height == 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_EN, 0);
    }
    else
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_H_ST, tIspExtWdmaAttr.tExtWdmaCrop.x);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_HSIZE_M1, tIspExtWdmaAttr.tExtWdmaCrop.width - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_V_ST, tIspExtWdmaAttr.tExtWdmaCrop.y);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_VSIZE_M1, tIspExtWdmaAttr.tExtWdmaCrop.height - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_TYPE, tIspExtWdmaAttr.bIsIsp1 ? 1 : 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_CROP_EN, tIspExtWdmaAttr.u16CropEn ? 1 : 0);
    }
    return 0;
}

int HalIspExtWdmaActConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    if (tIspExtWdmaAttr.u16DmaEn)
    {
        if (_IspHalLogFlagEnabled(0x8))
        {
            ISP_HAL_LOG("\n---===[i6c][%s]===---", __FUNCTION__);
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
        ISP_REG_WM(ISP_HND(hnd)->isp_yuv_cfg, YUV_REG_YUVDMA420_SEL, tIspExtWdmaAttr.bIsIsp1 ? 1 : 0);
    }
    HalIspExtWdmaEnable(hnd, tIspExtWdmaAttr.u16DmaEn ? 1 : 0, 0);
    HalIspExtWdmaFifoPush(hnd, tIspExtWdmaAttr);
    return 0;
}

int HalIspExtWdmaFifoPush(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;
    unsigned int nExtDmaPipe;
    volatile Infinity6c_reg_sgdmaw *dma;
    HalIspExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);
    if (_IspHalLogFlagEnabled(0x100000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 0);
    if (nY_Size)
    {
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE0;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_PUSH(dma);
        ISP_HAL_DBG(0x8, "[%s]--Y--\n", __FUNCTION__);
    }
    if (nC_Size)
    {
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE1;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_PUSH(dma);
        ISP_HAL_DBG(0x8, "[%s]--C--\n", __FUNCTION__);
    }
    if (nV_Size)
    {
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE2;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_EXT_WDMA_PUSH(dma);
        ISP_HAL_DBG(0x8, "[%s]--V--\n", __FUNCTION__);
    }
    if (_IspHalLogFlagEnabled(0x100000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 1);
    return 0;
}

int HalIspExtWdmaSetCrcMode(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{
    unsigned int nY_Size = 0;
    unsigned int nC_Size = 0;
    unsigned int nV_Size = 0;
    unsigned int nExtDmaPipe;
    volatile Infinity6c_reg_sgdmaw *dma;
    HalIspExtWdmaGetDomainSize(tIspExtWdmaAttr, &nY_Size, &nC_Size, &nV_Size);
    if (nY_Size)
    {
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE0;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_REG_WM(dma, SGDMAW_REG_CRC_MODE, (tIspExtWdmaAttr.eCrcMode >= 3) ? 3 : tIspExtWdmaAttr.eCrcMode);
    }
    if (nC_Size)
    {
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE1;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_REG_WM(dma, SGDMAW_REG_CRC_MODE, (tIspExtWdmaAttr.eCrcMode >= 3) ? 3 : tIspExtWdmaAttr.eCrcMode);
    }
    if (nV_Size)
    {
        nExtDmaPipe = E_ISP_DMA_EXT_PIPE2;
        dma = _HalIspSgdmawBase(hnd, nExtDmaPipe);
        ISP_REG_WM(dma, SGDMAW_REG_CRC_MODE, (tIspExtWdmaAttr.eCrcMode >= 3) ? 3 : tIspExtWdmaAttr.eCrcMode);
    }
    return 0;
}

inline int HalIspSetSegEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

inline int HalIspSegRawFetchMode(ISP_HAL_HANDLE hnd, ISP_SEG_e id, u32 nEn)
{

    return 0;
}

inline int HalIspSetSegWidthHeight(ISP_HAL_HANDLE hnd, ISP_SEG_e id, u16 width, u16 height)
{

    return 0;
}

int HalIspSetSegBayerFmt(ISP_HAL_HANDLE hnd, ISP_SEG_e id, SEN_BAYER bayer)
{

    return 0;
}

int HalIspSetSegRGBIRFmt(ISP_HAL_HANDLE hnd, ISP_SEG_e id, SEN_RGBIR RGBIR_ID)
{

    return 0;
}

int HalIspSetSegOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_SEG_e id, volatile u32 Line)
{

    return 0;
}

int HalIspIsSegExtDma(void)
{
    return 1;
}

inline int HalIspSegExtWdmaEnable(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

int HalIspSegExtWdmaSetPitch(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, int width, int height, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt)
{

    return 0;
}

inline int HalIspSegExtWdmaRawStoreEnable(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, u16 nEn)
{

    return 0;
}

int HalIspSegExtWdmaDataMode(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, ISP_EXT_WDMA_FMT_DOMAIN_MODE fmt)
{

    return 0;
}

int HalIspSegExtWdmaHdrOutDataMode(ISP_HAL_HANDLE hnd, ISP_HDROUT_DATA_MODE eDataMode)
{

    return 0;
}

int HalIspSegExtWdmaAuto(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, MS_BOOL enable)
{

    return 0;
}

int HalIspSegExtWdmaStatusClear(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id)
{

    return 0;
}

int HalIspSegExtWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, u16 frame_index_mode)
{

    return 0;
}

inline int HalIspSegExtWdmaBaseAddr(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, ss_miu_addr_t addr)
{

    return 0;
}

int HalIspSegExtWdmaSetLineCnt(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id, unsigned int iline_cnt)
{

    return 0;
}

int HalIspSegExtWdmaSwTrig(ISP_HAL_HANDLE hnd, IspSegExtWdmaId_e id)
{

    return 0;
}

int HalIspSegExtWdmaConfig(ISP_HAL_HANDLE hnd, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr)
{

    return 0;
}

int HalIspSegExtRdmaEnable(ISP_HAL_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

int HalIspSegExtRdmaSetPitch(ISP_HAL_HANDLE hnd, ISP_SEG_e id, int width, int height, ISP_DATAPRECISION prec, u32 u32Pitch)
{

    return 0;
}

int HalIspSegExtRdmaDataMode(ISP_HAL_HANDLE hnd, ISP_SEG_e id, ISP_DATAPRECISION prec)
{

    return 0;
}

int HalIspSegExtRdmaAuto(ISP_HAL_HANDLE hnd, ISP_SEG_e id, MS_BOOL enable)
{

    return 0;
}

int HalIspSegExtRdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, ISP_SEG_e id, u16 frame_index_mode)
{

    return 0;
}

int HalIspSegExtRdmaBaseAddr(ISP_HAL_HANDLE hnd, EXTRDMA_PATH eNode, ss_miu_addr_t addr)
{

    return 0;
}

int HalIspSegExtRdmaSwTrig(ISP_HAL_HANDLE hnd, EXTRDMA_PATH eNode)
{

    return 0;
}

inline int HalIspSegExtRdmaConfig(ISP_HAL_HANDLE hnd, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg)
{

    return 0;
}

int HalIspConfigIspPipeSrcMux(ISP_HAL_HANDLE hnd, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh)
{

    return 0;
}

int HalIspSenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE_e type)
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

int HalIspSenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DATAPRECISION fmt)
{
    int nVal;

    nVal = fmt & 0x3;
    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_ISP_SENSOR0_FORMAT, nVal);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_CFA_TYPE0, nVal);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_ISP_SENSOR1_FORMAT, nVal);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_CFA_TYPE1, nVal);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_ISP_SENSOR2_FORMAT, nVal);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_CFA_TYPE2, nVal);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_ISP_SENSOR3_FORMAT, nVal);
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_CFA_TYPE3, nVal);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspSenFmtConv(ISP_HAL_HANDLE hnd, SEN_FMT_CONV_MODE_e method)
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

int HalIspSenBayerFmt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_BAYER bayer)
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

int HalIspSenRgbirFmt(ISP_HAL_HANDLE hnd, SEN_RGBIR RGBIR_ID)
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

int HalIspSenYcOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER_e order)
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

inline int HalIspGetYuvPipeId(void)
{

    return 0;
}

int HalIspWmuxSrc(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_WMUX_e src)
{
    ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_RGBIR_WDMA_EN, src == E_ISP_WMUX_RGBIR_IN);

    return 0;
}

int HalIspIcpAckTieEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e eIsp_Pipe, MS_BOOL enable)
{
    switch (eIsp_Pipe)
    {
    case E_ISP_PIPE_0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ICP_ACK_TIE1, enable);
        break;
    case E_ISP_PIPE_2:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, enable);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspIqEnable(ISP_HAL_HANDLE hnd, ISP_IQ_BLK blk, u8 enable)
{

    return 0;
}

int HalIspEnableIsp(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (isp_pipe)
    {
    case E_ISP_PIPE_0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_EN_ISP, enable);
        break;
    case E_ISP_PIPE_1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_EN_ISP_P1, enable);
        break;
    case E_ISP_PIPE_2:
        if (!enable)
            ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, 1);
        break;
    default:
        return -1;
    }

    if (!enable)
    {
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_DMA_EN, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WDMA_RREQ_RST, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_RST, 1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WDMA_RREQ_RST, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_RST, 0);
    }

    return 0;
}

int HalIspSwReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    if (isp_pipe < E_ISP_PIPE_MAX)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_RSTZ, enable == 0);

    return 0;
}

inline int HalIspIrqResetSwIf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    switch (isp_pipe)
    {
    case E_ISP_PIPE_0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P0_RSTZ, enable ? 0 : 1);
        break;
    case E_ISP_PIPE_1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P1_RSTZ, enable ? 0 : 1);
        break;
    case E_ISP_PIPE_2:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_IF_P2_RSTZ, enable ? 0 : 1);
        break;
    default:
        break;
    }

    return 0;
}

void HalIspDscReset(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp_tnr_dsc_enc1_cfg->reg_dsc_sw_rstz = 0;
    handle->isp_tnr_dsc_dec1_cfg->reg_dsc_sw_rstz = 0;
    handle->isp0_cfg->reg_isp_tnrdsc_enc_rstz = 0;
    handle->isp0_cfg->reg_isp_tnrdsc_dec_rstz = 0;
    handle->isp0_cfg->reg_isp_sw_tnr_rstz = 0;

    ISP_HAL_DBG(0x200, "dr.\n");

    handle->isp0_cfg->reg_isp_sw_tnr_rstz = 1;
    handle->isp0_cfg->reg_isp_tnrdsc_enc_rstz = 1;
    handle->isp0_cfg->reg_isp_tnrdsc_dec_rstz = 1;
    handle->isp_tnr_dsc_enc1_cfg->reg_dsc_sw_rstz = 1;
    handle->isp_tnr_dsc_dec1_cfg->reg_dsc_sw_rstz = 1;
}

void _HalIspRstLdc(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_sgdmar *sgr_cfg_temp;
    volatile Infinity6c_reg_sgdma_grpr *sggrpr_cfg_temp;

    if (handle->isp_ldc_cfg->reg_h_ldc_en)
    {
        u32 u32TimeOut;

        sgr_cfg_temp = handle->isp_ldc_sgr_cfg;
        sggrpr_cfg_temp = handle->isp_ldc_sggrpr_cfg;

        handle->isp_ldc_cfg->reg_h_ldc_en = 0;
        sgr_cfg_temp->reg_swrst_eng = 1;
        sgr_cfg_temp->reg_swrst_axi = 1;
        sgr_cfg_temp->reg_swrst_top = 1;
        sggrpr_cfg_temp->reg_axitest_sel = 0x60;
        ISP_SG_WAIT_AXI_IDLE(sggrpr_cfg_temp, u32TimeOut, "[ldc]axi timeout\n");
        ISP_HAL_DBG(0x400000, "ldc[%d]\n", u32TimeOut);
        handle->isp_ldc_cfg->reg_ldc_sw_rst = 3;
        sgr_cfg_temp->reg_swrst_eng = 0;
        sgr_cfg_temp->reg_swrst_axi = 0;
        sgr_cfg_temp->reg_swrst_top = 0;
        sgr_cfg_temp->reg_rdma_en = 1;
        handle->isp_ldc_cfg->reg_ldc_sw_rst = 0;
        handle->isp_ldc_cfg->reg_cmdq_irq_force = 1;
    }
}

inline void _HalIspRstArbiter(ISP_HAL_HANDLE hnd, u32 nMode)
{
    return;
}

void _HalIspCheckRstSgdma(ISP_HAL_HANDLE hnd, u32 nMode)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_sgdmaw *sgw_cfg_temp;
    volatile Infinity6c_reg_sgdma_grpw *sggrpw_cfg_temp;
    u32 u32TimeOut;
    int i, bTempEn;

    for (i = 0; i < 9; i++)
    {
        switch (i)
        {
        case 0:
        default:
            sgw_cfg_temp = handle->isp_tnr_sgw_cfg;
            sggrpw_cfg_temp = handle->isp_tnr_sggrpw_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x60;
            break;
        case 1:
            sgw_cfg_temp = handle->isp_3ndr_sgw_ref_cfg;
            sggrpw_cfg_temp = handle->isp_3ndr_sggrpw_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x60;
            break;
        case 2:
            sgw_cfg_temp = handle->isp_3ndr_sgw_hist_cfg;
            sggrpw_cfg_temp = handle->isp_3ndr_sggrpw_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x61;
            break;
        case 3:
            sgw_cfg_temp = handle->isp_wdr_ly2_sgw_cfg;
            sggrpw_cfg_temp = handle->isp_wdr_sggrpw_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x60;
            break;
        case 4:
            sgw_cfg_temp = handle->isp_wdr_ly3_sgw_cfg;
            sggrpw_cfg_temp = handle->isp_wdr_sggrpw_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x61;
            break;
        case 5:
            sgw_cfg_temp = handle->isp_wdr_big_sgw_cfg;
            sggrpw_cfg_temp = handle->isp_wdr_sggrpw_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x62;
            break;
        case 6:
            sgw_cfg_temp = handle->sgw420_cfg;
            sggrpw_cfg_temp = handle->sggrpw420_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x60;
            break;
        case 7:
            sgw_cfg_temp = handle->sgw420_u_cfg;
            sggrpw_cfg_temp = handle->sggrpw420_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x61;
            break;
        case 8:
            sgw_cfg_temp = handle->sgw420_v_cfg;
            sggrpw_cfg_temp = handle->sggrpw420_cfg;
            sggrpw_cfg_temp->reg_axitest_sel = 0x62;
            break;
        }

        if (nMode == 0)
        {
            sgw_cfg_temp->reg_wreq_rst = 1;
            ISP_SG_WAIT_AXI_IDLE(sggrpw_cfg_temp, u32TimeOut, "[%d]axi timeout\n", i);
        }
        else if (nMode == 1)
        {
            bTempEn = sgw_cfg_temp->reg_wdma_en;
            sgw_cfg_temp->reg_wdma_en = 1;
            sgw_cfg_temp->reg_wreq_rst = 1;
            sgw_cfg_temp->reg_swrst_eng = 1;
            sgw_cfg_temp->reg_swrst_axi = 1;
            sgw_cfg_temp->reg_swrst_top = 1;
            sgw_cfg_temp->reg_swrst_eng = 0;
            sgw_cfg_temp->reg_swrst_axi = 0;
            sgw_cfg_temp->reg_swrst_top = 0;
            sgw_cfg_temp->reg_wstatus_clr = 1;
            sgw_cfg_temp->reg_wevent_clr = 0xFF;
            sgw_cfg_temp->reg_waddr_fifo_push = 1;
            sgw_cfg_temp->reg_wreq_rst = 0;
            sgw_cfg_temp->reg_wdma_en = bTempEn;
        }
    }

    if (nMode == 0)
    {
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 1;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 1;
        u32TimeOut = 0;
        while (handle->isp_rot_cfg->reg_dbg_rot_rd_req_cnt != handle->isp_rot_cfg->reg_dbg_rot_rd_ack_cnt || handle->isp_rot_cfg->reg_dbg_rot_wr_req_cnt != handle->isp_rot_cfg->reg_dbg_rot_wr_ack_cnt)
        {
            if (u32TimeOut++ >= ISP_AXI_TIMEOUT)
                break;
            CamOsUsDelay(1);
        }
        if (u32TimeOut >= ISP_AXI_TIMEOUT)
            ISP_HAL_LOG("[rr]axi timeout\n");
    }
    else if (nMode == 1)
    {
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 1;
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 0;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 0;
    }
}

void HalIspIrqResetIp(ISP_HAL_HANDLE hnd, u32 nResetIpFlag)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    MS_BOOL bDblBufBackup;

    if (nResetIpFlag & 0x100)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(0, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_OR, "bf");
        if (handle->isp_hdr_cfg->reg_hdr_en)
        {
            if (handle->isp1_cfg->reg_sfifo0_2in1_en)
            {
                volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp1;
                u16 u16TempCh1 = 0;
                u16 u16TempChNums1 = 0;
                u16 i1;

                ISP_AFF_MASK(1, isp_vif_cfg_temp1, u16TempCh1, u16TempChNums1, i1, ISP_AFF_SYNC_OR, "bf");
                ISP_AFF_RESET(1);
            }
            else
            {
                volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp2;
                u16 u16TempCh2 = 0;
                u16 u16TempChNums2 = 0;
                u16 i2;

                ISP_AFF_MASK(2, isp_vif_cfg_temp2, u16TempCh2, u16TempChNums2, i2, ISP_AFF_SYNC_OR, "bf");
                ISP_AFF_RESET(2);
            }
        }
        ISP_AFF_RESET(0);
    }
    if (nResetIpFlag & 0x200)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(1, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_HDR, "bf");
        if (handle->isp_hdr_cfg->reg_hdr_en)
        {
            volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp0;
            u16 u16TempCh0 = 0;
            u16 u16TempChNums0 = 0;
            u16 i0;

            ISP_AFF_MASK(0, isp_vif_cfg_temp0, u16TempCh0, u16TempChNums0, i0, ISP_AFF_SYNC_OR, "bf");
            ISP_AFF_RESET(0);
        }
        ISP_AFF_RESET(1);
    }
    if (nResetIpFlag & 0x400)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(2, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_HDR, "bf");
        if (handle->isp_hdr_cfg->reg_hdr_en)
        {
            volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp0;
            u16 u16TempCh0 = 0;
            u16 u16TempChNums0 = 0;
            u16 i0;

            ISP_AFF_MASK(0, isp_vif_cfg_temp0, u16TempCh0, u16TempChNums0, i0, ISP_AFF_SYNC_OR, "bf");
            ISP_AFF_RESET(0);
        }
        ISP_AFF_RESET(2);
    }
    if (nResetIpFlag & 0x800)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(3, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_OR, "bf");
        ISP_AFF_RESET(3);
    }

    if (nResetIpFlag & 0x10)
    {
        volatile Infinity6c_reg_sgdmaw *sgw_cfg_temp;
        volatile Infinity6c_reg_sgdmar *sgr_cfg_temp;
        int i, bTempEn;
        u32 u32TimeOut;

        for (i = 0; i < 2; i++)
        {
            sgw_cfg_temp = (i == 0) ? handle->sgw0_cfg : handle->sgw1_cfg;
            sgw_cfg_temp->reg_wreq_rst = 1;
            handle->dmaw_sggrpw0_cfg->reg_axitest_sel = 0x60 + i;
            ISP_SG_WAIT_AXI_IDLE(handle->dmaw_sggrpw0_cfg, u32TimeOut, "[w%d]axi timeout\n", i);
        }
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 0;
        handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 0;
        for (i = 0; i < 2; i++)
        {
            sgw_cfg_temp = (i == 0) ? handle->sgw0_cfg : handle->sgw1_cfg;
            bTempEn = sgw_cfg_temp->reg_wdma_en;
            sgw_cfg_temp->reg_wdma_en = 1;
            sgw_cfg_temp->reg_wreq_rst = 1;
            sgw_cfg_temp->reg_swrst_eng = 1;
            sgw_cfg_temp->reg_swrst_axi = 1;
            sgw_cfg_temp->reg_swrst_top = 1;
            handle->dmaw_sggrpw0_cfg->reg_axitest_sel = 0x60 + i;
            ISP_SG_WAIT_AXI_IDLE(handle->dmaw_sggrpw0_cfg, u32TimeOut, "[w%d]axi timeout\n", i);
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
            sgr_cfg_temp = (i == 0) ? handle->sgr0_cfg : handle->sgr1_cfg;
            bTempEn = sgr_cfg_temp->reg_rdma_en;
            sgr_cfg_temp->reg_rdma_en = 1;
            sgr_cfg_temp->reg_rreq_rst = 1;
            sgr_cfg_temp->reg_swrst_eng = 1;
            sgr_cfg_temp->reg_swrst_axi = 1;
            sgr_cfg_temp->reg_swrst_top = 1;
            handle->dmar_sggrpr0_cfg->reg_axitest_sel = 0x60 + i;
            ISP_SG_WAIT_AXI_IDLE(handle->dmar_sggrpr0_cfg, u32TimeOut, "[r%d]axi timeout\n", i);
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
        handle->isp0_cfg->reg_isp_sw_rdma_rstz = 1;
        handle->isp_xvr_cfg->reg_isp_sw_wdma0_rstz = 1;
    }

    if (nResetIpFlag & 0x1)
    {
        _HalIspCheckRstSgdma(hnd, 0);
        CamOsUsDelay(g_u32IspRstDelay);
        _HalIspRstLdc(hnd);

        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        handle->isp0_cfg->reg_load_reg = 1;
        handle->dmaw420_cfg->reg_sc_frm_w_dma_en = 0;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 1;
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;

        handle->isp0_cfg->reg_isp_sw_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 0;
        HalIspDscReset(hnd);
        handle->isp0_cfg->reg_isp_sw_if_p0_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_rstz = 1;

        _HalIspCheckRstSgdma(hnd, 1);

        if (handle->isp_tnr_sgw_cfg->reg_ring_buf_mode == 2 && handle->isp_tnr_sgr_cfg->reg_ring_buf_mode == 2)
        {
            handle->isp_tnr_sgw_cfg->reg_waddr_fifo_push = 1;
            handle->isp_tnr_sgr_cfg->reg_raddr_fifo_push = 1;
            handle->isp_3dnr0_cfg->reg_1st_frame = 1;
        }

        handle->isp1_cfg->reg_g1_cmdq_irq_force = 0x0002;
        handle->isp2_cfg->reg_g2_cmdq_irq_force = 0x0040;
        handle->isp0_cfg->reg_g0_cmdq_irq_mask2 = 0x7FFF;
        handle->isp0_cfg->reg_g0_cmdq_irq_force2 = 0x8000;
    }

    if (nResetIpFlag & 0x4)
    {
        handle->isp0_cfg->reg_isp_sw_dnr0_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_tnr_rstz = 0;
        handle->isp0_cfg->reg_isp_tnrdsc_enc_rstz = 0;
        handle->isp0_cfg->reg_isp_tnrdsc_dec_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_dnr0_rstz = 1;
        handle->isp0_cfg->reg_isp_sw_tnr_rstz = 1;
        handle->isp0_cfg->reg_isp_tnrdsc_enc_rstz = 1;
        handle->isp0_cfg->reg_isp_tnrdsc_dec_rstz = 1;
    }

    if (nResetIpFlag & 0x20)
    {
        bDblBufBackup = handle->isp0_cfg->reg_load_reg;
        handle->isp0_cfg->reg_load_reg = 1;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_420dma_rstz = 1;
        handle->isp0_cfg->reg_load_reg = bDblBufBackup;
    }

    if (nResetIpFlag & 0x40)
    {
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 1;
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 1;
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 0;
        handle->isp0_cfg->reg_isp_sw_rot_rstz = 1;
        handle->isp_rot_cfg->reg_rot_wdma_rreq_rst = 0;
        handle->isp_rot_cfg->reg_rot_rdma_rreq_rst = 0;
    }

    if (nResetIpFlag & 0x100)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(0, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_OR, "af");
        ISP_AFF_RESET(0);
        if (handle->isp_hdr_cfg->reg_hdr_en)
        {
            if (!handle->isp1_cfg->reg_sfifo0_2in1_en)
            {
                volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp2;
                u16 u16TempCh2 = 0;
                u16 u16TempChNums2 = 0;
                u16 i2;

                ISP_AFF_MASK(2, isp_vif_cfg_temp2, u16TempCh2, u16TempChNums2, i2, ISP_AFF_SYNC_OR, "af");
                ISP_AFF_RESET(2);
                ISP_AFF_UNMASK(isp_vif_cfg_temp2, u16TempCh2, u16TempChNums2, i2);
            }
            else
            {
                volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp1;
                u16 u16TempCh1 = 0;
                u16 u16TempChNums1 = 0;
                u16 i1;

                ISP_AFF_MASK(1, isp_vif_cfg_temp1, u16TempCh1, u16TempChNums1, i1, ISP_AFF_SYNC_OR, "af");
                ISP_AFF_RESET(1);
                ISP_AFF_UNMASK(isp_vif_cfg_temp1, u16TempCh1, u16TempChNums1, i1);
            }
        }
        ISP_AFF_UNMASK(isp_vif_cfg_temp, u16TempCh, u16TempChNums, i);
    }
    if (nResetIpFlag & 0x200)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(1, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_OR, "af");
        ISP_AFF_RESET(1);
        if (handle->isp_hdr_cfg->reg_hdr_en)
        {
            volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp0;
            u16 u16TempCh0 = 0;
            u16 u16TempChNums0 = 0;
            u16 i0;

            ISP_AFF_MASK(0, isp_vif_cfg_temp0, u16TempCh0, u16TempChNums0, i0, ISP_AFF_SYNC_OR, "af");
            ISP_AFF_RESET(0);
            ISP_AFF_UNMASK(isp_vif_cfg_temp0, u16TempCh0, u16TempChNums0, i0);
        }
        ISP_AFF_UNMASK(isp_vif_cfg_temp, u16TempCh, u16TempChNums, i);
    }
    if (nResetIpFlag & 0x400)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(2, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_OR, "af");
        ISP_AFF_RESET(2);
        if (handle->isp_hdr_cfg->reg_hdr_en)
        {
            volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp0;
            u16 u16TempCh0 = 0;
            u16 u16TempChNums0 = 0;
            u16 i0;

            ISP_AFF_MASK(0, isp_vif_cfg_temp0, u16TempCh0, u16TempChNums0, i0, ISP_AFF_SYNC_OR, "af");
            ISP_AFF_RESET(0);
            ISP_AFF_UNMASK(isp_vif_cfg_temp0, u16TempCh0, u16TempChNums0, i0);
        }
        ISP_AFF_UNMASK(isp_vif_cfg_temp, u16TempCh, u16TempChNums, i);
    }
    if (nResetIpFlag & 0x800)
    {
        volatile Infinity6c_reg_isp_vif *isp_vif_cfg_temp;
        u16 u16TempCh = 0;
        u16 u16TempChNums = 0;
        u16 i;

        ISP_AFF_MASK(3, isp_vif_cfg_temp, u16TempCh, u16TempChNums, i, ISP_AFF_SYNC_OR, "af");
        ISP_AFF_RESET(3);
        ISP_AFF_UNMASK(isp_vif_cfg_temp, u16TempCh, u16TempChNums, i);
    }

    ISP_HAL_DBG(0x1000, "[rt]0x%x-\n", nResetIpFlag);
}

int HalIspWdmaSwReset(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{

    return 0;
}

int HalIspDma420SwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_420DMA_RSTZ, enable == 0);

    return 0;
}

int HalIspRotationSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_ROT_RSTZ, enable == 0);

    return 0;
}

int HalIspTnrSwReset(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dsc_enc1_cfg, DSC_ENC1_REG_DSC_SW_RSTZ, !enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_dsc_dec1_cfg, DSC_DEC1_REG_DSC_SW_RSTZ, !enable);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_TNRDSC_ENC_RSTZ, !enable);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_TNRDSC_DEC_RSTZ, !enable);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_SW_TNR_RSTZ, !enable);

    return 0;
}

int HalIspEnableDblBuf(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    if (enable)
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG, 0);
    else
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LOAD_REG, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_DB_BATCH_MODE, 0);

    return 0;
}

int HalIspIsp2SclEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP2SC_EN, enable != 0);
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP12SC_EN, enable != 0);

    return 0;
}

int HalIspDpcClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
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

int HalIspWdrClkEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    if (!(g_u32IspHalLogFlag & 0x8000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, enable != 0);

    return 0;
}

inline int HalIspInterfaceClkEnable(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (isp_pipe)
    {
    case E_ISP_PIPE_0:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_P0_CLK_EN, enable ? 1 : 0);
        break;
    case E_ISP_PIPE_1:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_P1_CLK_EN, enable ? 1 : 0);
        break;
    case E_ISP_PIPE_2:
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_P2_CLK_EN, enable ? 1 : 0);
        break;
    default:
        return -1;
    }

    return 0;
}

int HalIspAeSetIntBlockRowNum(ISP_HAL_HANDLE hnd, volatile u32 u4Num)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_AE_INT_ROW_NUM, (u4Num > 31) ? 31 : u4Num);

    return 0;
}

int HalIspAeSetDgainP0(ISP_HAL_HANDLE hnd, int enable0, int dgain0, int enable1, int dgain1)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE0_EN, enable1 != 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE0_GAIN, dgain1);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE0_GAIN_1, ((u32)(dgain1 << 0xE)) >> 0x1E);

    return 0;
}

int HalIspAeSetDgainP1(ISP_HAL_HANDLE hnd, int enable, int dgain)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain1_cfg, GAIN1_REG_ISP_AE1_EN, enable != 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain1_cfg, GAIN1_REG_ISP_AE1_GAIN, dgain);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain1_cfg, GAIN1_REG_ISP_AE1_GAIN_1, ((u32)(dgain << 0xE)) >> 0x1E);

    return 0;
}

int HalIspAeSetDgainPost(ISP_HAL_HANDLE hnd, int enable, int dgain)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE_EN, enable != 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE_GAIN, dgain);
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_AE_GAIN_1, ((u32)(dgain << 0xE)) >> 0x1E);

    return 0;
}

int HalIspAeStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_AE_EN, enable);

    return 0;
}

inline int HalIspAeSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AE_SOURCE_SELECT_e eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (eSource < E_AE_SOURCE_FROM_P0_OBC_BF_HDR || eSource > E_AE_SOURCE_RDMA_OUT)
    {
        ISP_HAL_LINE_ERR(5752);
        return -1;
    }
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AE_IN_MODE, eSource);

    return 0;
}

int HalIspAeSetWin(ISP_HAL_HANDLE hnd, ISP_AE_WIN win)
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

int HalIspAeSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AE_STATIS_BASE_1, miu_addr >> 20);

    return 0;
}

int HalIspAwbStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_ISP_STATIS_AWB_EN, enable);

    return 0;
}

int HalIspAwbGetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable)
{
    *penable = ISP_HND(hnd)->isp_sta_cfg->reg_isp_statis_awb_en;

    return 0;
}

int HalIspAeAwbStatsMode(ISP_HAL_HANDLE hnd, ISP_AEAWB_STATS_MODE_e mode)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG0_ONCE_TRIG, mode);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG1_P0_ONCE_TRIG, mode);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG1_P1_ONCE_TRIG, mode);
    ISP_REG_WM(ISP_HND(hnd)->isp_sta_cfg, STA_REG_STATIS_SEG2_ONCE_TRIG, mode);

    return 0;
}

int HalIspAwbSetWin(ISP_HAL_HANDLE hnd, RECT_t tImgSize, ISP_AWB_WIN win)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 blksizeX, blksizeY;
    u32 blkvalidX, blkvalidY;
    u32 div_1, div_2;
    u32 pixnumRB, pixnumG;
    u32 imgWidth, imgHeight;
    s32 startX, startY;
    u8 AccEnhanceRatio;

    imgWidth = tImgSize.w + 1;
    imgHeight = tImgSize.h + 1;

    blksizeX = imgWidth / win.u2BlkNum_x;
    blksizeY = imgHeight / win.u2BlkNum_y;

    startX = (imgWidth % win.u2BlkNum_x) / 2;
    startY = (imgHeight % win.u2BlkNum_y) / 2;

    blkvalidX = win.u2BlkVaild_x;
    blkvalidY = win.u2BlkVaild_y;

    blkvalidX = (blkvalidX < 4) ? 4 : ((blkvalidX > blksizeX) ? blksizeX : blkvalidX);
    blkvalidY = (blkvalidY < 2) ? 2 : ((blkvalidY > blksizeY) ? blksizeY : blkvalidY);

    blkvalidX = blkvalidX & ~0x1;
    blkvalidY = blkvalidY & ~0x1;

    pixnumRB = ((blkvalidX * blkvalidY) / 4 > 0) ? (blkvalidX * blkvalidY) / 4 : 1;
    pixnumG = ((blkvalidX * blkvalidY) / 2 > 0) ? (blkvalidX * blkvalidY) / 2 : 1;

    AccEnhanceRatio = win.AccEnhanceRatio;

    div_1 = (0x10000 / pixnumRB) * AccEnhanceRatio - 1;
    div_2 = (0x10000 / pixnumG) * AccEnhanceRatio - 1;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_H_OFFSET, startX);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_V_OFFSET, startY);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKNUM_X_M1, win.u2BlkNum_x - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKNUM_Y_M1, win.u2BlkNum_y - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKSIZE_X_M1, blksizeX - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLKSIZE_Y_M1, blksizeY - 1);

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_A_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_B_M1, div_2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_C_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_D_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_E_M1, div_2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_DIV_F_M1, div_1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_VALID_X_M1, blkvalidX - 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_BLK_VALID_Y_M1, blkvalidY - 1);

    return 0;
}

inline int HalIspAwbSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AWB_SOURCE_SELECT_e eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (eSource < E_AWB_SOURCE_P0_OBC_BF_HDR || eSource > E_AWB_SOURCE_RDMA_OUT)
    {
        ISP_HAL_LINE_ERR(5964);
        return -1;
    }
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AWB_IN_MODE, (eSource > 8) ? 8 : eSource);

    return 0;
}

int HalIspAwbGetSourceSelect(ISP_HAL_HANDLE hnd, ISP_AWB_SOURCE_SELECT_e *peSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *peSource = handle->isp_sta_cfg->reg_isp_awb_in_mode;

    return 0;
}

int HalIspAwbSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_AWB_STATIS_BASE_1, miu_addr >> 20);

    return 0;
}

int HalIspAfStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, MS_BOOL bInit)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_HIGH_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_LOW_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_LUMA_IMAGE_PIPE_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELV_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELH_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBEL_YSAT_EN, enable);
    if (bInit == 1)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_LUMA_LOW_CLIP, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_LUMA_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELV_1ST_LOW_CLIP, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELV_1ST_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELV_2ND_LOW_CLIP, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELV_2ND_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELH_1ST_LOW_CLIP, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELH_1ST_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELH_2ND_LOW_CLIP, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_SOBELH_2ND_HIGH_CLIP, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_ERODED, 0xF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_FLDG_MODE, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X0, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X1, 0x2CC);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X2, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X3, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_X4, 0x3FF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y0, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y1, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y2, 0xDC);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y3, 0xDC);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_Y4, 0xDC);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE0, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_LDDL_SLOPE1, 0xB4);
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
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V0, 0xFF);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V1, 0xFA);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V2, 0xF0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V3, 0xDC);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V4, 0x80);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V5, 0x80);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V6, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V7, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_YDECAY_V8, 0);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_FIR_B0, 0x3F);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_FIR_B1, 2);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_FIR_B2, 0x3F);
        ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_FIR_SHIFT, 1);
    }

    return 0;
}

inline int HalIspAfSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_AF_SOURCE_SELECT_e eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (eSource > E_AF_SOURCE_RDMA_OUT)
    {
        ISP_HAL_LINE_ERR(6077);
        return -1;
    }
    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_ISP_AF_IN_MODE, eSource);

    return 0;
}

int HalIspAfGetSourceSelect(ISP_HAL_HANDLE hnd, u8 *eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *eSource = handle->isp_af0_cfg->reg_isp_af_in_mode;

    return 0;
}

int HalIspAfSetRoiMode(ISP_HAL_HANDLE hnd, ISP_AF_ROI_MODE_e mode, u32 vertical_block_number)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (vertical_block_number == 0)
        ISP_HAL_LINE_ERR(6102);

    switch (mode)
    {
    case E_AF_ROI_MODE_NORMAL:
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_ROI_MODE, 0);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_BLK_NUM_V_M1, 0);
        break;
    case E_AF_ROI_MODE_MATRIX:
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_ROI_MODE, 1);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_BLK_NUM_V_M1, ((vertical_block_number - 1) > 15) ? 15 : (vertical_block_number - 1));
        break;
    default:
        break;
    }

    return 0;
}

int HalIspAfGetRoiMode(ISP_HAL_HANDLE hnd, volatile ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number)
{
    *pmode = ISP_HND(hnd)->isp_af0_cfg->reg_af_roi_mode;
    *pvertical_block_number = (ISP_HND(hnd)->isp_af0_cfg->reg_af_blk_num_v_m1) + 1;

    return 0;
}

int HalIspAfSetBnr(ISP_HAL_HANDLE hnd, const IspAfBnr_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_BNR_EN, pData->bnr_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_NR_FILTER_STR, pData->filter_str);

    return 0;
}

int HalIspAfGetBnr(ISP_HAL_HANDLE hnd, volatile IspAfBnr_t *pData)
{
    pData->bnr_en = ISP_HND(hnd)->isp_af0_cfg->reg_af_bnr_en;
    pData->filter_str = ISP_HND(hnd)->isp_af0_cfg->reg_af_nr_filter_str;

    return 0;
}

int HalIspAfSetYParam(ISP_HAL_HANDLE hnd, u8 r, u8 g, u8 b)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_KR_VALUE, r);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_KGR_VALUE, g);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_KGB_VALUE, g);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_KB_VALUE, b);

    return 0;
}

int HalIspAfGetYParam(ISP_HAL_HANDLE hnd, u8 *r, u8 *g, u8 *b)
{
    *r = ISP_HND(hnd)->isp_af0_cfg->reg_af_kr_value;
    *g = ISP_HND(hnd)->isp_af0_cfg->reg_af_kgr_value;
    *b = ISP_HND(hnd)->isp_af0_cfg->reg_af_kb_value;

    return 0;
}

int HalIspAfSetPreFilter(ISP_HAL_HANDLE hnd, const IspAfPreFilter_t *pData)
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

int HalIspAfGetPreFilter(ISP_HAL_HANDLE hnd, volatile IspAfPreFilter_t *pData)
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

int HalIspAfSetFirFilter(ISP_HAL_HANDLE hnd, const IspAfFirFilter_t *pData)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u8 sft;
    u8 b0;
    u8 b1;
    u8 b2;

    b0 = (pData->fir_b0 > 31) ? 0 : pData->fir_b0;
    b1 = (pData->fir_b1 > 31) ? 0 : pData->fir_b1;
    b2 = (pData->fir_b2 > 31) ? 0 : pData->fir_b2;

    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_FIR_B0, pData->fir_b0);
    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_FIR_B1, pData->fir_b1);
    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_FIR_B2, pData->fir_b2);

    b0 = (b0 > b1) ? b0 : b1;
    b0 = (b0 > b2) ? b0 : b2;
    for (sft = 0; (1 << sft) < b0; sft++)
        ;
    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_FIR_SHIFT, sft);

    return 0;
}

int HalIspAfGetFirFilter(ISP_HAL_HANDLE hnd, volatile IspAfFirFilter_t *pData)
{
    pData->fir_b0 = ISP_HND(hnd)->isp_af0_cfg->reg_af_fir_b0;
    pData->fir_b1 = ISP_HND(hnd)->isp_af0_cfg->reg_af_fir_b1;
    pData->fir_b2 = ISP_HND(hnd)->isp_af0_cfg->reg_af_fir_b2;

    return 0;
}

int HalIspAfSetYMap(ISP_HAL_HANDLE hnd, const IspAfYMap_t *pData)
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

inline int HalIspAfGetYMap(ISP_HAL_HANDLE hnd, volatile IspAfYMap_t *pData)
{

    return 0;
}

int HalIspAfSetLdg(ISP_HAL_HANDLE hnd, const IspAfLdg_t *pData)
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

int HalIspAfGetLdg(ISP_HAL_HANDLE hnd, volatile IspAfLdg_t *pData)
{

    return 0;
}

int HalIspAfSetPeakMode(ISP_HAL_HANDLE hnd, const IspAfPeakMode_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_MODEH_EN, pData->iir1_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_MODEL_EN, pData->iir2_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_SUBSAMPLE, pData->subsample);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PEAK_OVERLAP, pData->overlap);

    return 0;
}

int HalIspAfGetPeakMode(ISP_HAL_HANDLE hnd, volatile IspAfPeakMode_t *pData)
{
    pData->iir1_en = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_modeh_en;
    pData->iir2_en = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_model_en;
    pData->subsample = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_subsample;
    pData->overlap = ISP_HND(hnd)->isp_af1_cfg->reg_af_peak_overlap;

    return 0;
}

int HalIspAfSetGMode(ISP_HAL_HANDLE hnd, const IspAfGMode_t *pData)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AFGMODE_EN, pData->gmode_en);

    return 0;
}

int HalIspAfGetGMode(ISP_HAL_HANDLE hnd, volatile IspAfGMode_t *pData)
{
    pData->gmode_en = ISP_HND(hnd)->isp_af0_cfg->reg_afgmode_en;

    return 0;
}

int HalIspAfGetNumWins(ISP_HAL_HANDLE hnd, volatile int *num)
{
    *num = 0;

    return 0;
}

static unsigned int g_uIspDnrBnRatio = 1;

int HalIspAfSetWins(ISP_HAL_HANDLE hnd, ISP_AF_WIN win, int idx, u8 af_src, u8 gmode_en)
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

        IspRegWM(hnd, (void *)handle->isp_af0_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 0].nOffsetReg, u32AfXStart, stAfSetWinsIsp5RegTable[idx * 4 + 0].nMaskReg);
        IspRegWM(hnd, (void *)handle->isp_af0_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 1].nOffsetReg, u32AfYStart, stAfSetWinsIsp5RegTable[idx * 4 + 1].nMaskReg);
        IspRegWM(hnd, (void *)handle->isp_af0_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 2].nOffsetReg, u32AfXEnd, stAfSetWinsIsp5RegTable[idx * 4 + 2].nMaskReg);
        IspRegWM(hnd, (void *)handle->isp_af0_cfg, stAfSetWinsIsp5RegTable[idx * 4 + 3].nOffsetReg, u32AfYEnd, stAfSetWinsIsp5RegTable[idx * 4 + 3].nMaskReg);
    }

    return 0;
}

int HalIspAfGetWins(ISP_HAL_HANDLE hnd, volatile ISP_AF_WIN *win, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (idx)
    {
    case 0:
        win->x_start = handle->isp_af0_cfg->reg_high_af0_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af0_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af0_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af0_v_end;
        break;
    case 1:
        win->x_start = handle->isp_af0_cfg->reg_high_af1_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af1_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af1_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af1_v_end;
        break;
    case 2:
        win->x_start = handle->isp_af0_cfg->reg_high_af2_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af2_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af2_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af2_v_end;
        break;
    case 3:
        win->x_start = handle->isp_af0_cfg->reg_high_af3_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af3_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af3_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af3_v_end;
        break;
    case 4:
        win->x_start = handle->isp_af0_cfg->reg_high_af4_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af4_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af4_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af4_v_end;
        break;
    case 5:
        win->x_start = handle->isp_af0_cfg->reg_high_af5_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af5_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af5_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af5_v_end;
        break;
    case 6:
        win->x_start = handle->isp_af0_cfg->reg_high_af6_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af6_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af6_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af6_v_end;
        break;
    case 7:
        win->x_start = handle->isp_af0_cfg->reg_high_af7_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af7_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af7_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af7_v_end;
        break;
    case 8:
        win->x_start = handle->isp_af0_cfg->reg_high_af8_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af8_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af8_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af8_v_end;
        break;
    case 9:
        win->x_start = handle->isp_af0_cfg->reg_high_af9_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af9_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af9_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af9_v_end;
        break;
    case 10:
        win->x_start = handle->isp_af0_cfg->reg_high_af10_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af10_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af10_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af10_v_end;
        break;
    case 11:
        win->x_start = handle->isp_af0_cfg->reg_high_af11_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af11_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af11_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af11_v_end;
        break;
    case 12:
        win->x_start = handle->isp_af0_cfg->reg_high_af12_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af12_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af12_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af12_v_end;
        break;
    case 13:
        win->x_start = handle->isp_af0_cfg->reg_high_af13_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af13_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af13_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af13_v_end;
        break;
    case 14:
        win->x_start = handle->isp_af0_cfg->reg_high_af14_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af14_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af14_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af14_v_end;
        break;
    case 15:
        win->x_start = handle->isp_af0_cfg->reg_high_af15_h_start;
        win->y_start = handle->isp_af0_cfg->reg_high_af15_v_start;
        win->x_end = handle->isp_af0_cfg->reg_high_af15_h_end;
        win->y_end = handle->isp_af0_cfg->reg_high_af15_v_end;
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

int HalIspAfSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_DMA_ADDR, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_DMA_ADDR_1, miu_addr >> 20);

    return 0;
}

int HalIspAfSetFilterAttr(ISP_HAL_HANDLE hnd, const IspAfFilterAttr_t *paf_filter_attr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filter_attr)
    {
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_IIR_B0, _IntToTwosComplement(paf_filter_attr->iir1_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_IIR_B1, _IntToTwosComplement(paf_filter_attr->iir1_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_IIR_B2, _IntToTwosComplement(paf_filter_attr->iir1_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_IIR_A1, _IntToTwosComplement(paf_filter_attr->iir1_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_IIR_A2, _IntToTwosComplement(paf_filter_attr->iir1_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_1ST_LOW_CLIP, paf_filter_attr->iir1_1st_low_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_1ST_HIGH_CLIP, paf_filter_attr->iir1_1st_high_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_2ND_LOW_CLIP, paf_filter_attr->iir1_2nd_low_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_2ND_HIGH_CLIP, paf_filter_attr->iir1_2nd_high_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_IIR_B0, _IntToTwosComplement(paf_filter_attr->iir2_a0, 1, 10, 10));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_IIR_B1, _IntToTwosComplement(paf_filter_attr->iir2_a1, 1, 11, 11));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_IIR_B2, _IntToTwosComplement(paf_filter_attr->iir2_a2, 1, 10, 10));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_IIR_A1, _IntToTwosComplement(paf_filter_attr->iir2_b1, 1, 14, 14));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_IIR_A2, _IntToTwosComplement(paf_filter_attr->iir2_b2, 1, 14, 14));
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_1ST_LOW_CLIP, paf_filter_attr->iir2_1st_low_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_1ST_HIGH_CLIP, paf_filter_attr->iir2_1st_high_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_2ND_LOW_CLIP, paf_filter_attr->iir2_2nd_low_clip);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_2ND_HIGH_CLIP, paf_filter_attr->iir2_2nd_high_clip);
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

int HalIspAfGetFilterAttr(ISP_HAL_HANDLE hnd, volatile IspAfFilterAttr_t *paf_filter_attr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filter_attr)
    {
        paf_filter_attr->iir1_a0 = _TwosComplementToInt(handle->isp_af0_cfg->reg_high_iir_b0, 1, 10, 10);
        paf_filter_attr->iir1_a1 = _TwosComplementToInt(handle->isp_af0_cfg->reg_high_iir_b1, 1, 11, 11);
        paf_filter_attr->iir1_a2 = _TwosComplementToInt(handle->isp_af0_cfg->reg_high_iir_b2, 1, 10, 10);
        paf_filter_attr->iir1_b1 = _TwosComplementToInt(handle->isp_af0_cfg->reg_high_iir_a1, 1, 14, 14);
        paf_filter_attr->iir1_b2 = _TwosComplementToInt(handle->isp_af0_cfg->reg_high_iir_a2, 1, 14, 14);
        paf_filter_attr->iir1_1st_low_clip = handle->isp_af0_cfg->reg_high_1st_low_clip;
        paf_filter_attr->iir1_1st_high_clip = handle->isp_af0_cfg->reg_high_1st_high_clip;
        paf_filter_attr->iir1_2nd_low_clip = handle->isp_af0_cfg->reg_high_2nd_low_clip;
        paf_filter_attr->iir1_2nd_high_clip = handle->isp_af0_cfg->reg_high_2nd_high_clip;
        paf_filter_attr->iir2_a0 = _TwosComplementToInt(handle->isp_af0_cfg->reg_low_iir_b0, 1, 10, 10);
        paf_filter_attr->iir2_a1 = _TwosComplementToInt(handle->isp_af0_cfg->reg_low_iir_b1, 1, 11, 11);
        paf_filter_attr->iir2_a2 = _TwosComplementToInt(handle->isp_af0_cfg->reg_low_iir_b2, 1, 10, 10);
        paf_filter_attr->iir2_b1 = _TwosComplementToInt(handle->isp_af0_cfg->reg_low_iir_a1, 1, 14, 14);
        paf_filter_attr->iir2_b2 = _TwosComplementToInt(handle->isp_af0_cfg->reg_low_iir_a2, 1, 14, 14);
        paf_filter_attr->iir2_1st_low_clip = handle->isp_af0_cfg->reg_low_1st_low_clip;
        paf_filter_attr->iir2_1st_high_clip = handle->isp_af0_cfg->reg_low_1st_high_clip;
        paf_filter_attr->iir2_2nd_low_clip = handle->isp_af0_cfg->reg_low_2nd_low_clip;
        paf_filter_attr->iir2_2nd_high_clip = handle->isp_af0_cfg->reg_low_2nd_high_clip;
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

int HalIspAfSetFilterSq(ISP_HAL_HANDLE hnd, const IspAfFilterSq_t *paf_filtersq)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    if (paf_filtersq)
    {
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_SOBEL_YSAT_EN, paf_filtersq->bSobelYSatEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_SOBEL_YTHRESHOLD, (paf_filtersq->u16SobelYThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelYThd);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_IIRH_SQUARE_ACC_EN, paf_filtersq->bIIRSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_IIRL_SQUARE_ACC_EN, paf_filtersq->bIIRSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_SOBELH_SQUARE_ACC_EN, paf_filtersq->bSobelSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_SOBELV_SQUARE_ACC_EN, paf_filtersq->bSobelSquareAccEn ? 1 : 0);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_HIGH_IIR_THRESHOLD, (paf_filtersq->u16IIR1Thd > 0x3FF) ? 0x3FF : paf_filtersq->u16IIR1Thd);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_LOW_IIR_THRESHOLD, (paf_filtersq->u16IIR2Thd > 0x3FF) ? 0x3FF : paf_filtersq->u16IIR2Thd);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_SOBELH_THRESHOLD, (paf_filtersq->u16SobelHThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelHThd);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_SOBELV_THRESHOLD, (paf_filtersq->u16SobelVThd > 0x3FF) ? 0x3FF : paf_filtersq->u16SobelVThd);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT0, (paf_filtersq->u8AFTbl1X[0] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[0]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT1, (paf_filtersq->u8AFTbl1X[1] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[1]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT2, (paf_filtersq->u8AFTbl1X[2] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[2]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT3, (paf_filtersq->u8AFTbl1X[3] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[3]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT4, (paf_filtersq->u8AFTbl1X[4] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[4]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT5, (paf_filtersq->u8AFTbl1X[5] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[5]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT6, (paf_filtersq->u8AFTbl1X[6] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[6]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT7, (paf_filtersq->u8AFTbl1X[7] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[7]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT8, (paf_filtersq->u8AFTbl1X[8] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[8]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT9, (paf_filtersq->u8AFTbl1X[9] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[9]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT10, (paf_filtersq->u8AFTbl1X[10] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[10]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_SFT11, (paf_filtersq->u8AFTbl1X[11] > 0xF) ? 0xF : paf_filtersq->u8AFTbl1X[11]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER0, (paf_filtersq->u16AFTbl1Y[0] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[0]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER1, (paf_filtersq->u16AFTbl1Y[1] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[1]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER2, (paf_filtersq->u16AFTbl1Y[2] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[2]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER3, (paf_filtersq->u16AFTbl1Y[3] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[3]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER4, (paf_filtersq->u16AFTbl1Y[4] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[4]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER5, (paf_filtersq->u16AFTbl1Y[5] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[5]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER6, (paf_filtersq->u16AFTbl1Y[6] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[6]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER7, (paf_filtersq->u16AFTbl1Y[7] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[7]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER8, (paf_filtersq->u16AFTbl1Y[8] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[8]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER9, (paf_filtersq->u16AFTbl1Y[9] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[9]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER10, (paf_filtersq->u16AFTbl1Y[10] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[10]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER11, (paf_filtersq->u16AFTbl1Y[11] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[11]);
        ISP_REG_WM(handle->isp_af0_cfg, AF_REG_AF_TBLH_FILTER12, (paf_filtersq->u16AFTbl1Y[12] > 0x1FFF) ? 0x1FFF : paf_filtersq->u16AFTbl1Y[12]);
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

int HalIspAfGetFilterSq(ISP_HAL_HANDLE hnd, volatile IspAfFilterSq_t *paf_filtersq)
{
    if (paf_filtersq != (NULL))
    {
        paf_filtersq->bSobelYSatEn = ISP_HND(hnd)->isp_af0_cfg->reg_sobel_ysat_en;
        paf_filtersq->u16SobelYThd = ISP_HND(hnd)->isp_af0_cfg->reg_sobel_ythreshold;
        paf_filtersq->bIIRSquareAccEn = ISP_HND(hnd)->isp_af0_cfg->reg_iirh_square_acc_en;
        paf_filtersq->bSobelSquareAccEn = ISP_HND(hnd)->isp_af0_cfg->reg_sobelh_square_acc_en;
        paf_filtersq->u16IIR1Thd = ISP_HND(hnd)->isp_af0_cfg->reg_high_iir_threshold;
        paf_filtersq->u16IIR2Thd = ISP_HND(hnd)->isp_af0_cfg->reg_low_iir_threshold;
        paf_filtersq->u16SobelHThd = ISP_HND(hnd)->isp_af0_cfg->reg_sobelh_threshold;
        paf_filtersq->u16SobelVThd = ISP_HND(hnd)->isp_af0_cfg->reg_sobelv_threshold;
        paf_filtersq->u8AFTbl1X[0] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft0;
        paf_filtersq->u8AFTbl1X[1] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft1;
        paf_filtersq->u8AFTbl1X[2] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft2;
        paf_filtersq->u8AFTbl1X[3] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft3;
        paf_filtersq->u8AFTbl1X[4] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft4;
        paf_filtersq->u8AFTbl1X[5] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft5;
        paf_filtersq->u8AFTbl1X[6] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft6;
        paf_filtersq->u8AFTbl1X[7] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft7;
        paf_filtersq->u8AFTbl1X[8] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft8;
        paf_filtersq->u8AFTbl1X[9] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft9;
        paf_filtersq->u8AFTbl1X[10] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft10;
        paf_filtersq->u8AFTbl1X[0xB] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_sft11;
        paf_filtersq->u16AFTbl1Y[0] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter0;
        paf_filtersq->u16AFTbl1Y[1] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter1;
        paf_filtersq->u16AFTbl1Y[2] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter2;
        paf_filtersq->u16AFTbl1Y[3] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter3;
        paf_filtersq->u16AFTbl1Y[4] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter4;
        paf_filtersq->u16AFTbl1Y[5] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter5;
        paf_filtersq->u16AFTbl1Y[6] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter6;
        paf_filtersq->u16AFTbl1Y[7] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter7;
        paf_filtersq->u16AFTbl1Y[8] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter8;
        paf_filtersq->u16AFTbl1Y[9] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter9;
        paf_filtersq->u16AFTbl1Y[10] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter10;
        paf_filtersq->u16AFTbl1Y[0xB] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter11;
        paf_filtersq->u16AFTbl1Y[0xC] = ISP_HND(hnd)->isp_af0_cfg->reg_af_tblh_filter12;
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

int HalIspHistoStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable, int idx)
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

inline int HalIspHistoSourceSelect(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_SOURCE_SELECT_e eSource)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (eSource < E_HISTO_SOURCE_FROM_P0_OBC_BF_HDR || eSource > E_HISTO_SOURCE_RDMA_OUT)
    {
        ISP_HAL_ERR("[%s] line:%d error.\n", __FUNCTION__, 6970);
        return -1;
    }
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_HISTO_IN_MODE, eSource);

    return 0;
}

int HalIspHistoGetStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL *penable, int idx)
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

int HalIspHistoGetSourceSelect(ISP_HAL_HANDLE hnd, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    *peSource = handle->isp_sta_cfg->reg_isp_histo_in_mode;

    return 0;
}

int HalIspHistoSetAttr(ISP_HAL_HANDLE hnd, ISP_HISTO_ATTR *attr)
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

int HalIspHistoSetWins(ISP_HAL_HANDLE hnd, ISP_HISTO_WIN *win, int idx)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (idx)
    {
    case 0:
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_OFFSET_0, win->u2Stawin_x_offset);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_X_SIZE_M1_0, win->u2Stawin_x_size - 1);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_OFFSET_0, win->u2Stawin_y_offset);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STAWIN_Y_SIZE_M1_0, win->u2Stawin_y_size - 1);
        ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_ROI_0_MODE, 0);
        break;
    case 1:
        break;
    default:
        return -1;
    }

    return 0;
}

int HalIspHistoGetWins(ISP_HAL_HANDLE hnd, volatile ISP_HISTO_WIN *win, int idx)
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

int HalIspHistoSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STATIS_BASE, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_HISTO_STATIS_BASE_1, miu_addr >> 20);

    return 0;
}

int HalIspRgbirStatsEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_RGBIR_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_MODE4X4, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_IR_OFFSET_EN, enable);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_HIST_IR_EN, enable);

    return 0;
}

int HalIspRgbirSetWins(ISP_HAL_HANDLE hnd, IspRgbirWin_t *win)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_HIST_OFFSETX, win->blk_x_offset);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_HIST_OFFSETY, win->blk_y_offset);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_HIST_BLK_WIDTH, win->blk_width);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_HIST_BLK_HEIGHT, win->blk_height);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_ROI_OFFSETX, win->roi_x_offset);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_ROI_OFFSETY, win->roi_y_offset);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_ROI_SIZEX, win->roi_x_size);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_ROI_SIZEY, win->roi_y_size);
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_ROI_DIV, win->roi_div);

    return 0;
}

int HalIspRgbirSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_MIU_BASE_ADDR, (miu_addr >> 4) & 0xFFFF);
    ISP_REG_WM(handle->isp_rgbir_cfg, RGBIR_REG_MIU_BASE_ADDR_1, miu_addr >> 20);

    return 0;
}

int HalIspRgbirSetMonitorEnable(ISP_HAL_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rgbir_cfg, RGBIR_REG_IMONITOR_EN, 1);

    return 0;
}

int HalIspLatchMode(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_LATCH_MODE, enable);

    return 0;
}

u16 HalIspGetFifoMaxValid(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
    case E_ISP_DMA_PIPE0:
        return ISP_HND(hnd)->isp0_cfg->reg_afifo0_maxvalid;

    case E_ISP_DMA_PIPE1:
        return ISP_HND(hnd)->isp0_cfg->reg_afifo1_maxvalid;

    case E_ISP_DMA_PIPE2:
        return ISP_HND(hnd)->isp0_cfg->reg_afifo2_maxvalid;

    case E_ISP_DMA_PIPE3:
        return ISP_HND(hnd)->isp0_cfg->reg_afifo3_maxvalid;

    default:
        return 0;
    }
}

int HalIspSetIspOutputLineCountInt(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, volatile u32 Line)
{
    if (isp_pipe == E_ISP_PIPE_0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_SW_SPECIFY_OUT_INT_LINE, (Line < 0x2000) ? Line : 0x1FFF);
    }
    else if (isp_pipe == E_ISP_PIPE_2)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_SW_SPECIFY_IN_INT_LINE, ((Line < 0x2000) ? Line : 0x1FFF) - 1);
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP1_SW_SPECIFY_OUT_INT_LINE, ((Line < 0x2000) ? Line : 0x1FFF) - 1);
    }

    return 0;
}

int HalIspSetLineCountInt0(ISP_HAL_HANDLE hnd, u32 Line)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_gain0_cfg, GAIN0_REG_ISP_OBC_LINE_CNT1, (Line >= 0x1FFF) ? 0x1FFF : Line);

    return 0;
}

int HalIspSetHdrBufLineCountY(ISP_HAL_HANDLE hnd, u32 Line)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_hdr_cfg, HDR_REG_HDR_BUF_LINE_Y_DBG, (Line >= 0xFFFF) ? 0xFFFF : Line);

    return 0;
}

int HalIspSetHdrCoreLineCountY(ISP_HAL_HANDLE hnd, u32 Line)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_hdr_cfg, HDR_REG_HDR_CORE_LINE_Y_DBG, (Line >= 0xFFFF) ? 0xFFFF : Line);

    return 0;
}

u32 HalIspGetDbgOut(ISP_HAL_HANDLE hnd, u32 mode, u32 mux)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 ret;
    u16 old;

    old = handle->isp0_cfg->reg_isp_debug_sel;
    handle->isp0_cfg->reg_isp_debug_sel = mode;
    handle->isp0_cfg->reg_isp_debug_mux = mux;
    ret = handle->isp0_cfg->reg_isp_debug + (handle->isp0_cfg->reg_isp_debug_1 << 16);
    handle->isp0_cfg->reg_isp_debug_sel = old;

    return ret;
}

u32 HalIspGetDbgOutLineCnt(ISP_HAL_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xF, 0);
}

u32 HalIspGetDbgOutPixelCnt(ISP_HAL_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xE, 0);
}

u32 HalIspGetDbgInputPixelCnt(ISP_HAL_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xC, 0);
}

inline u32 HalIspGetDbgInputLineCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_HND(hnd)->isp0_cfg->reg_isp_input_line_cnt;
}

u32 HalIspGetDbgSclAck(ISP_HAL_HANDLE hnd)
{
    return (HalIspGetDbgOut(hnd, 3, 0) >> 5) & 0x2;
}

inline u32 HalIspGetDbgRotBaseAddr(ISP_HAL_HANDLE hnd)
{

    return 0;
}

inline u32 HalIspGetDbg3dnrRingIndex(ISP_HAL_HANDLE hnd)
{

    return 0;
}

u32 HalIspGetDbgMiscDone(ISP_HAL_HANDLE hnd)
{
    return HalIspGetDbgOut(hnd, 0xB, 2);
}

int HalIspInitReg(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    volatile Infinity6c_reg_sgdmar *dma;
    volatile Infinity6c_reg_sgdmar *dma1;

    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ICP_ACK_TIE1, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP1_ICP_ACK_TIE1, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_IF_HS_MODE_EN, 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AE_IN_MODE, 2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_AWB_IN_MODE, 2);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_SEG0_EN, 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_SEG1_P0_EN, 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_SEG1_P1_EN, 1);
    ISP_REG_WM(handle->isp_sta_cfg, STA_REG_ISP_STATIS_SEG2_EN, 1);
    HalIspInputMask(hnd, 0, 1);
    HalIspInputMask(hnd, 1, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_BAY_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_PXL_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DPC_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_WDR_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_LSC_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_CI_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SHP_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUV_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_LDC_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SCAFIFO_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNR_CLK_EN, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNR_GATED_CLK_EN, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_ROT_GATED_CLK_EN, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SHP_GATED_CLK_EN, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DNR0_GATED_CLK_EN, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_WDR_GATED_CLK_EN, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_LDC_GATED_CLK_EN, 0);
    if (_IspHalLogFlagEnabled(0x100000))
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_YUVDMA_GATED_CLK_EN, 1);
    ISP_REG_WM(handle->dma_fbd0_cfg, DMAG_FBD_REG_FBD0_ENABLE, 0);
    HalIspDmaFbdEnable(hnd, E_ISP_DMA_PIPE1, 0);
    HalIspDmaFbcVsyncSelection(hnd, E_ISP_FBC_VSYNC_RIU_CTRL);
    ISP_REG_WM(handle->dma_fbd0_cfg, DMAG_FBD_REG_DE_BYPASS_EN, 1);
    HalIspIqInitCfg(hnd);
    ISP_HAL_LOG("[%s] Notice! Init IQ here......\n", __FUNCTION__);
    HalIspWriteRegWithBankAddr(0x132500, 1);
    HalIspWriteRegWithBankAddr(0x133920, 1);
    HalIspWriteRegWithBankAddr(0x133924, 1);
    HalIspWriteRegWithBankAddr(0x133926, 0x11);
    HalIspWriteRegWithBankAddr(0x13392A, 0x1C2);
    HalIspWriteRegWithBankAddr(0x13392C, 0x1E87);
    HalIspWriteRegWithBankAddr(0x13392E, 0x1FB7);
    HalIspWriteRegWithBankAddr(0x133930, 0x107);
    HalIspWriteRegWithBankAddr(0x133932, 0x204);
    HalIspWriteRegWithBankAddr(0x133934, 100);
    HalIspWriteRegWithBankAddr(0x133936, 0x1F68);
    HalIspWriteRegWithBankAddr(0x133938, 0x1ED6);
    HalIspWriteRegWithBankAddr(0x13393A, 0x1C2);
    HalIspWriteRegWithBankAddr(0x133ED0, 6);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CBS_BRI, 0x80);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_Y_OFSET8, 0x10);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_CB_OFSET8, 0x80);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_CR_OFSET8, 0x80);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A11, 0xCC4);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A12, 0x950);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A13, 0x3FFC);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A21, 0x397E);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A22, 0x950);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A23, 0x3CDE);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A31, 0x3FFE);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A32, 0x950);
    ISP_REG_WM(handle->dmaw420_cfg, SC_LINUX_REG_SC_FRM_W_MDMA_CSC_Y2R_A33, 0x1024);
    dma = handle->sgr0_cfg;
    dma1 = handle->sgr1_cfg;
    if (dma)
    {
        ISP_REG_WM(dma, SGDMAR_REG_CRC_MODE, 2);
        ISP_REG_WM(dma, SGDMAR_REG_REVENT_MASK, 0xBF);
    }
    if (dma1)
    {
        ISP_REG_WM(dma1, SGDMAR_REG_CRC_MODE, 2);
        ISP_REG_WM(dma1, SGDMAR_REG_REVENT_MASK, 0xBF);
    }
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_REVENT_MASK, 0xBF);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_CRC_MODE, 2);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WEVENT_MASK, 0xFF);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_CRC_MODE, 2);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WREQMAX, 0x1FF);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WREQTH, 8);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WSIZE, 3);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RREQMAX, 0x1FF);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RREQTH, 8);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RSIZE, 3);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_DOC_CLK_EN, 1);
    ISP_REG_WM(handle->isp2_cfg, ISP2_REG_ISP_DOCTOR_EN, 1);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WREQTH, 8);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WSIZE, 3);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WREQTH, 8);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WSIZE, 3);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RREQTH, 8);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RSIZE, 3);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RREQTH, 8);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RSIZE, 3);
    HalIspRotDmaMiuReqParam(hnd);
    return 0;
}

int HalIspInitSwIfWdma(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 pipe;

    if (!handle)
        return 0;

    HalIspInputMask(hnd, 0, 1);
    HalIspInputMask(hnd, 1, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P0H_RAWFETCH_MODE, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_P1H_RAWFETCH_MODE, 1);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P2_P8_MUX_SEL, 1);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_UNMASK_4TO1_VS, 0);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP0_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP0_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP1_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP1_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP2_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP2_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP3_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP3_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP4_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP4_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP5_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP5_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP6_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP6_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP7_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP7_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP8_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP8_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP9_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP9_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP10_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP10_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP11_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP11_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP12_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP12_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP13_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP13_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP14_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP14_VC_SEL, 3);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP15_AFF_SEL, 4);
    ISP_REG_WM(handle->isp1_cfg, ISP1_REG_SRCP15_VC_SEL, 3);
    HalIspDmaFbcEnable(hnd, E_ISP_DMA_PIPE0, 0);
    HalIspDmaFbcEnable(hnd, E_ISP_DMA_PIPE1, 0);
    HalIspDmaFbcEnable(hnd, E_ISP_DMA_PIPE2, 0);
    HalIspDmaFbcEnable(hnd, E_ISP_DMA_PIPE3, 0);
    HalIspDmaFbcVsyncSelection(hnd, E_ISP_FBC_VSYNC_RIU_CTRL);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_0, 1);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_1, 1);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_2, 1);
    for (pipe = 0; pipe < E_ISP_PIPE_MAX; pipe++)
    {
        HalIspIrqResetSwIf(hnd, pipe, 1);
        HalIspIrqResetSwIf(hnd, pipe, 0);
    }
    HalIspIrqResetIp(hnd, 0x10);

    return 0;
}

int HalIspDeinitSwIfWdma(ISP_HAL_HANDLE hnd)
{
    u32 pipe;

    HalIspIrqResetIp(hnd, 0x10);

    for (pipe = 0; pipe < E_ISP_PIPE_MAX; pipe++)
    {
        HalIspIrqResetSwIf(hnd, pipe, 1);
        HalIspIrqResetSwIf(hnd, pipe, 0);
    }

    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_0, 0);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_1, 0);
    HalIspInterfaceClkEnable(hnd, E_ISP_PIPE_2, 0);

    return 0;
}

inline MS_BOOL HalIspIsFrameMode(ISP_HAL_HANDLE hnd)
{
    return ISP_HND(hnd)->isp0_cfg->reg_p0h_rawfetch_mode;
}

int HalIspWdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable, MS_BOOL bForceRiuEn)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);
    if (bForceRiuEn == 0)
        ISP_REG_WM(dma, SGDMAW_REG_WDMA_EN, enable);
    else
        dma->reg_wdma_en = enable;

    return 0;
}

int HalIspRawStoreMode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, unsigned int nMode)
{
    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P0H_RAWSTORE_MODE, (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P1H_RAWSTORE_MODE, (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P2H_RAWSTORE_MODE, (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_P3H_RAWSTORE_MODE, (eIspDmaPos == E_ISP_DMA_POSITION_HEAD) ? nMode : 0);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspRawFetchMode(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, ISP_DMA_POSITION_e eIspDmaPos, u32 nMode)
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

int HalIsp4PixelDataPakAtMsbToWdma(ISP_HAL_HANDLE hnd, IspDmaId_e eIspDmaId, MS_BOOL enable)
{
    switch (eIspDmaId)
    {
    case E_ISP_DMA_PIPE0:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_P0_DMA_PK_MSB, enable);
        break;
    case E_ISP_DMA_PIPE1:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_P1_DMA_PK_MSB, enable);
        break;
    case E_ISP_DMA_PIPE2:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_P2_DMA_PK_MSB, enable);
        break;
    case E_ISP_DMA_PIPE3:
        ISP_REG_WM(ISP_HND(hnd)->dma_fbc0_cfg, DMAG_FBC_REG_P3_DMA_PK_MSB, enable);
        break;
    default:
        break;
    }

    return 0;
}

int HalIspGamma16to12Enable(ISP_HAL_HANDLE hnd, u32 id, MS_BOOL enable)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_log_cfg, LOG_REG_GAMMA16TO12_EN, enable);

    return 0;
}

int HalIspHdrEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (enable)
    {
        if (!_IspHalLogFlagEnabled(0x8000))
            ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 1);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_GATED_CLK_EN, 0);
        ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_EN, 1);
    }
    else
    {
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG, 1);
        ISP_REG_WM(handle->isp_hdr_cfg, HDR_REG_HDR_EN, 0);
        if (!_IspHalLogFlagEnabled(0x8000))
            ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_CLK_EN, 0);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_HDR_GATED_CLK_EN, 1);
    }

    return 0;
}

int HalIspRdmaMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 rdma_miu_sel)
{

    return 0;
}

int HalIspRdmaBaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);

    if (frame_index > 1)
        return -1;

    ISP_REG_WM(dma, SGDMAR_REG_RADDR0, (addr >> 4) & 0xFFFF);
    ISP_REG_WM(dma, SGDMAR_REG_RADDR0_1, addr >> 20);
    ISP_REG_WM(dma, SGDMAR_REG_RFIFO_NUMS, 1);
    ISP_REG_WM(dma, SGDMAR_REG_RADDR_FIFO_PUSH, 1);

    return 0;
}

int HalIspRdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{

    return 0;
}

int HalIspRdmaVsyncFromLineOrExt(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 ext_or_line_num)
{

    return 0;
}

int HalIspRdmaAutoTriggerModeSelect(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 auto_trigger_mode_sel)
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
    default:
        ISP_HAL_LOG("ISP_DMA %d does not exist.\n", id);
        return -1;
    }

    return 0;
}

int HalIspWdmaMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel)
{

    return 0;
}

int HalIspWdmaBaseAddrEx(ISP_HAL_HANDLE hnd, IspDmaId_e id, ss_miu_addr_t addr, u16 frame_index)
{
    volatile Infinity6c_reg_sgdmaw *dma = _HalIspSgdmawBase(hnd, id);

    if (frame_index > 1)
        return -1;

    ISP_REG_WM(dma, SGDMAW_REG_WADDR0, (addr >> 4) & 0xFFFF);
    ISP_REG_WM(dma, SGDMAW_REG_WADDR0_1, addr >> 20);
    ISP_REG_WM(dma, SGDMAW_REG_WSKIP, ((addr >> 4) == 0) ? 1 : 0);
    ISP_REG_WM(dma, SGDMAW_REG_WFIFO_NUMS, 1);
    ISP_REG_WM(dma, SGDMAW_REG_WADDR_FIFO_PUSH, 1);

    return 0;
}

int HalIspWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{

    return 0;
}

int HalIspWdmaGenVsyncLineToRdma(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line)
{

    return 0;
}

int HalIspInputImageResolution(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, u16 in_width, u16 in_height)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (isp_pipe)
    {
    case E_ISP_PIPE_0:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P0_WIDTH_M1, in_width);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P0_HEIGHT_M1, in_height);
        break;
    case E_ISP_PIPE_1:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P1_WIDTH_M1, in_width);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P1_HEIGHT_M1, in_height);
        break;
    case E_ISP_PIPE_2:
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P2_AFIFO_X_SIZE_M1, in_width);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_P2_AFIFO_Y_SIZE_M1, in_height);
        break;
    default:
        break;
    }

    return 0;
}

inline u16 ISP_DNR_ConvertBpp(Isp3DNRCompressLevel_e eDnrCompressLevel)
{
    return (eDnrCompressLevel == eIsp3DNRCompressLevel_7) ? 0 : 2;
}

u16 _ISP_DNR_CalRefReqNum(Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    u16 u16KernelWidth;

    if (_IspHalLogFlagEnabled(0x40))
    {
        g_uIspDnrBnRatio = 2;
        u16KernelWidth = ((u16Width + 7) >> 3) << 1;
    }
    else
    {
        g_uIspDnrBnRatio = 1;
        u16KernelWidth = ((u16Width + 3) >> 2) << 1;
    }

    if (eDnrCompressLevel == eIsp3DNRCompressLevel_7)
        return (u16KernelWidth + 9) / 10;

    return (u16KernelWidth + 15) >> 4;
}

u16 _ISP_DNR_CalHistReqNum(IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width)
{
    u16 u16DSNum;
    u16 u16HistReqNum;
    u16 u16KernelWidth;

    if (_IspHalLogFlagEnabled(0x40))
    {
        g_uIspDnrBnRatio = 2;
        u16KernelWidth = ((u16Width + 7) >> 3) << 1;
    }
    else
    {
        g_uIspDnrBnRatio = 1;
        u16KernelWidth = ((u16Width + 3) >> 2) << 1;
    }

    u16DSNum = (ePreHistDSMode == E_ISP_DNR_PREHIST_DS_1_1) ? u16KernelWidth : ((u16KernelWidth >> 1) + 1);
    u16HistReqNum = (u16DSNum + 31) >> 5;

    return u16HistReqNum;
}

int HalIspDnrPreHistDsSelect(ISP_HAL_HANDLE hnd, u32 dnr_engine, IspDNRPreHistDS_e ePreHistDSMode, u16 u16Width)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u8 select;

    select = (ePreHistDSMode == E_ISP_DNR_PREHIST_DS_1_1) ? 0 : 1;
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_DS_PREHIST_SEL, select);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR03_REG_HIST_REQ_NUM, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));

    return 0;
}

int HalIspDnrSetRdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RFIFOSIZE, 2);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RFIFOSTART, 0);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RWIDTH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RWIDTH_PIXELS, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RPITCH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RING_BUF_MODE, 0);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RDMA_EN, 1);

    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RFIFOSIZE, 2);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RFIFOSTART, 1);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RWIDTH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RWIDTH_PIXELS, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RPITCH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RDMA_EN, 1);

    return 0;
}

int HalIspDnrSetWdmaConfig(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, IspDNRPreHistDS_e ePreHistDSMode, u8 u8ReqThrd, u8 u8ReqMax)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WFIFOSIZE, 2);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WFIFOSTART, 0);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WWIDTH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WWIDTH_PIXELS, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WPITCH, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_RING_BUF_MODE, 0);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WDMA_EN, 1);

    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WFIFOSIZE, 2);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WFIFOSTART, 1);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WWIDTH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WWIDTH_PIXELS, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WHEIGHT, ((u16Height + 3) >> 2) << 1);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WPITCH, _ISP_DNR_CalHistReqNum(ePreHistDSMode, u16Width));
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WDMA_EN, 1);

    return 0;
}

int HalIspDnrSetInputImageResolution(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 u16Width, u16 u16Height)
{

    return 0;
}

int HalIspDnrSetBayerFmt(ISP_HAL_HANDLE hnd, u32 dnr_engine, SEN_BAYER bayer)
{

    return 0;
}

int HalIspDnrSetHistoryFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t u32Buffer)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    u32Addr = u32Buffer >> 4;
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3ndr_sgr_hist_cfg, SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3ndr_sgw_hist_cfg, SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));

    return 0;
}

int HalIspDnrSetReferenceFrameAddress(ISP_HAL_HANDLE hnd, u32 dnr_engine, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    u32Addr = pRdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3ndr_sgr_ref_cfg, SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    u32Addr = pWdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_3ndr_sgw_ref_cfg, SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));

    return 0;
}

int HalIspDnrTrigger1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_sgw_cfg, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_sgr_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_3dnr0_cfg, DNR00_REG_1ST_FRAME, 1);
    ISP_HAL_DBG(0x20, "[pt1st]\n");
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_ROI_MODE, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_MATRIX_INT_ROW_NUM, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_HIGH_AF0_V_START, 0);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_HIGH_AF0_V_END, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_HIGH_IMAGE_PIPE_EN, 1);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_ISP_AF_IN_MODE, 0);
    ISP_HAL_DBG(0x20, "[%s] ---\n", __FUNCTION__);

    return 0;
}

MS_BOOL HalIspDnrGet1stFrameStatus(ISP_HAL_HANDLE hnd)
{
    return ISP_HND(hnd)->isp_3dnr0_cfg->reg_1st_frame_status;
}

int HalIspDnrAfter1stFrame(ISP_HAL_HANDLE hnd, u32 dnr_engine, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr)
{

    return 0;
}

int HalIspDnrEngineClockEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
{
    if (!(g_u32IspHalLogFlag & 0x8000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_DNR0_CLK_EN, enable);

    return 0;
}

int HalIspDnrEngineEnable(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL enable)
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

int HalIspDnrEngineSwReset(ISP_HAL_HANDLE hnd, u32 dnr_engine, MS_BOOL reset)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_HAL_DBG(0x20, "[%s] RST=%d\n", __FUNCTION__, reset);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_SW_DNR0_RSTZ, reset ? 0 : 1);

    return 0;
}

int HalIspDnrReadIqNoiseEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE)
{

    return 0;
}

int HalIspHdrReadDynamicAlignEst(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 *pdnr_iq_dynamic_est)
{

    return 0;
}

int HalIspDnrRdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_rmda_miu_sel)
{

    return 0;
}

int HalIspDnrWdmaMiuSel(ISP_HAL_HANDLE hnd, u32 dnr_engine, u16 dnr_wmda_miu_sel)
{

    return 0;
}

int HalIspDnrCompressBitDepth(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR03_REG_COMPRESS_ENABLE, (eDnrCompressLevel == eIsp3DNRCompressLevel_7) ? 0 : 1);
    ISP_REG_WM(handle->isp_3dnr0_cfg, DNR00_REG_BN_RATIO_H, g_uIspDnrBnRatio);
    ISP_REG_WM(handle->isp_3dnr3_cfg, DNR03_REG_REF_REQ_NUM, _ISP_DNR_CalRefReqNum(eDnrCompressLevel, u16Width));

    return 0;
}

int HalIspDnrDataArrangeMode(ISP_HAL_HANDLE hnd, IspDNRDataArrange_e eArrangeMode)
{

    return 0;
}

u32 HalIsp3dnrGetRefBufSizeByLevel(u32 nWidth, u32 nHeight, Isp3DNRCompressLevel_e eDnrCompressLevel)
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

int HalIsp3dnrPvEnable(ISP_HAL_HANDLE hnd)
{

    return 0;
}

int HalIsp3dnrManualSwingRounderEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn)
{

    return 0;
}

int HalIsp3dnrAutoSwingRounderEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn)
{

    return 0;
}

int HalIspDnrSetCompressRounder(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e dnr_comp_level, IspDnrCompRounder_e eRounderSwingEn, u8 u8Rounder)
{

    return 0;
}

IspDNRBitDepth_e ISP_TNR_ConvertBitDepth(Isp3DNRCompressLevel_e eDnrCompressLevel)
{
    IspDNRBitDepth_e eRetBitDepth;

    switch (eDnrCompressLevel)
    {
    case eIsp3DNRCompressLevel_2:
        eRetBitDepth = eIspDNRBitDepth_dsc_4;
        break;
    case eIsp3DNRCompressLevel_3:
        eRetBitDepth = eIspDNRBitDepth_dsc_2;
        break;
    case eIsp3DNRCompressLevel_4:
        eRetBitDepth = eIspDNRBitDepth_6;
        break;
    case eIsp3DNRCompressLevel_5:
        eRetBitDepth = eIspDNRBitDepth_dsc_1;
        break;
    case eIsp3DNRCompressLevel_6:
        eRetBitDepth = eIspDNRBitDepth_dsc_0;
        break;
    default:
        eRetBitDepth = eIspDNRBitDepth_10;
        break;
    }

    return eRetBitDepth;
}

u16 ISP_TNR_ConvertYuvFmt(Isp3DNRCompressLevel_e eDnrCompressLevel)
{
    if ((g_u32IspHalLogFlag & 0x80000))
        return (u16)(((g_u32IspHalLogFlag ^ 0x10000) << 0xF) >> 0x1F);
    return (u16)((eDnrCompressLevel - eIsp3DNRCompressLevel_4) < 3);
}

u16 ISP_TNR_ConvertDscBpp(IspDNRBitDepth_e eBitDepth)
{
    u16 uRet;

    switch (eBitDepth)
    {
    case eIspDNRBitDepth_dsc_0:
        uRet = 60;
        break;
    case eIspDNRBitDepth_dsc_1:
        uRet = 75;
        break;
    case eIspDNRBitDepth_dsc_2:
        uRet = 80;
        break;
    case eIspDNRBitDepth_dsc_3:
        uRet = 90;
        break;
    case eIspDNRBitDepth_dsc_4:
        uRet = 100;
        break;
    default:
        uRet = 0;
        break;
    }

    return uRet;
}

u16 HalIspDscCalReqNum(Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width, u16 u16Height, ISP_DSC_RET_e eRetCase)
{
    IspDNRBitDepth_e eBitDepth;
    u16 u16DscBpp;
    u32 u32PpsBitsPerPixel;
    u32 u32PpsChunkSize;
    u32 u32PpsChunkSize48b;
    u32 u32PpsWidthNum;
    u32 u32PpsWidthPixels;
    u32 u32PpsWidth;
    u32 u32PpsWidthPixelsByte;
    u32 u32PpsTotalReqSize;
    u32 u32PpsSensor0Vsize;

    eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (!ISP_TNR_IS_DSC(eBitDepth))
        return 0;

    u16DscBpp = ISP_TNR_ConvertDscBpp(eBitDepth);
    u32PpsBitsPerPixel = (u16DscBpp * 32U) / 10;
    u32PpsChunkSize = ((((u16Width >> 1) * u32PpsBitsPerPixel) >> 4) + 7) >> 3;
    u32PpsChunkSize48b = (u32PpsChunkSize + 5) / 6;
    u32PpsWidthNum = (u32PpsChunkSize48b + 15) >> 4;
    u32PpsWidthPixels = u32PpsWidthNum * 16;
    u32PpsWidth = u32PpsWidthNum * 6;
    u32PpsWidthPixelsByte = u32PpsWidthPixels * 6;
    u32PpsTotalReqSize = u32PpsChunkSize * u16Height + 96;
    u32PpsSensor0Vsize = (u32PpsTotalReqSize + u32PpsWidthPixelsByte - 1) / u32PpsWidthPixelsByte;

    switch (eRetCase)
    {
    case ISP_DSC_RetCase_Width:
        return u32PpsWidth;
    case ISP_DSC_RetCase_Sensor0Vsize:
        return u32PpsSensor0Vsize;
    case ISP_DSC_RetCase_BitsPerPixel:
        return u32PpsBitsPerPixel;
    case ISP_DSC_RetCase_ChunkSize:
        if (_IspHalLogFlagEnabled(0x100))
        {
            ISP_HAL_LOG("[%s] CompLevel=%d, InWidth=%d, InHeight=%d, BPP=%d, ChunkSize=%d, ChunkSize48b=%d\n", __FUNCTION__, eDnrCompressLevel, u16Width, u16Height, u32PpsBitsPerPixel, u32PpsChunkSize, u32PpsChunkSize48b);
            ISP_HAL_LOG("WidthNum=%d, WidthPixels=%d, Width=%d, WidthPixelsByte=%d, TotalReqSize=%d, Sensor0vsize=%d, FrameSize=%d\n", u32PpsWidthNum, u32PpsWidthPixels, u32PpsWidth, u32PpsWidthPixelsByte, u32PpsTotalReqSize, u32PpsSensor0Vsize, u32PpsTotalReqSize >> 4);
        }
        return u32PpsChunkSize;
    default:
        break;
    }

    return 0;
}

int ceil_log2(int val)
{
    int ret = 0;
    int x = val;

    while (x)
    {
        ret++;
        x >>= 1;
    }

    return ret;
}

inline int ceil_isp(unsigned int val, int divider)
{
    if (divider == 0)
        divider = 1;

    return (val - 1 + divider) / divider;
}

void putbits(int val, int size, unsigned char *buf, int *bit_count)
{
    int i;
    int curbit;
    int bitcntmod8;
    int bufidx;

    if (size > 32)
        ISP_HAL_ERR("error: putbits supports max of 32 bits\n");

    for (i = size - 1; i >= 0; --i)
    {
        bitcntmod8 = (*bit_count) % 8;
        bufidx = (*bit_count) >> 3;
        curbit = (val >> i) & 1;

        if (((*bit_count) & 0x7) == 0)
            buf[bufidx] = 0;

        if (curbit)
            buf[bufidx] |= (1 << (7 - bitcntmod8));
        (*bit_count)++;
    }
}

int getbits(int size, unsigned char *buf, int *bit_count, int sign_extend)
{
    int i;
    int outval = 0;
    int bitcntmod8;
    int bufidx;
    int bit;
    int sign = 0;

    if (size == 0)
        return 0;

    for (i = 0; i < size; ++i)
    {
        bitcntmod8 = (*bit_count) % 8;
        bufidx = (*bit_count) >> 3;
        bit = (buf[bufidx] >> (7 - bitcntmod8)) & 1;
        if (i == 0)
            sign = bit;
        outval = (outval << 1) | bit;
        (*bit_count)++;
    }
    if (sign_extend && sign)
    {
        int mask;

        mask = (-1) << size;
        outval |= mask;
    }

    return outval;
}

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

inline int Qp2Qlevel(dsc_cfg_t *dsc_cfg, int qp, int cpnt)
{
    int qlevel = 0;

    if ((cpnt % 3) == 0 || (dsc_cfg->native_420 && cpnt == 1))
    {
        switch (dsc_cfg->bits_per_component)
        {
        case 8:
            qlevel = qlevel_luma_8bpc[qp];
            break;
        case 10:
            qlevel = qlevel_luma_10bpc[qp];
            break;
        case 12:
            qlevel = qlevel_luma_12bpc[qp];
            break;
        case 14:
            qlevel = qlevel_luma_14bpc[qp];
            break;
        case 16:
            qlevel = qlevel_luma_16bpc[qp];
            break;
        }
    }
    else
    {
        switch (dsc_cfg->bits_per_component)
        {
        case 8:
            qlevel = qlevel_chroma_8bpc[qp];
            break;
        case 10:
            qlevel = qlevel_chroma_10bpc[qp];
            break;
        case 12:
            qlevel = qlevel_chroma_12bpc[qp];
            break;
        case 14:
            qlevel = qlevel_chroma_14bpc[qp];
            break;
        case 16:
            qlevel = qlevel_chroma_16bpc[qp];
            break;
        }
        if (dsc_cfg->dsc_version_minor == 2 && dsc_cfg->convert_rgb == 0)
            qlevel = (qlevel - 1 > 0) ? (qlevel - 1) : 0;
    }

    return qlevel;
}

int compute_offset(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup, int groupsPerLine, int grpcnt)
{
    int offset;
    int grpcnt_id;

    grpcnt_id = ceil_isp(ptDscCmdArgs->initialDelay, pixelsPerGroup);
    if (grpcnt <= grpcnt_id)
        offset = grpcnt * pixelsPerGroup * ptDscCmdArgs->bitsPerPixel;
    else
        offset = grpcnt_id * pixelsPerGroup * ptDscCmdArgs->bitsPerPixel - (((grpcnt - grpcnt_id) * dsc_cfg->slice_bpg_offset) >> DSC_OFFSET_FRACTIONAL_BITS);
    if (grpcnt <= groupsPerLine)
        offset += grpcnt * ptDscCmdArgs->firstLineBpgOfs;
    else
        offset += groupsPerLine * ptDscCmdArgs->firstLineBpgOfs - (((grpcnt - groupsPerLine) * dsc_cfg->nfl_bpg_offset) >> DSC_OFFSET_FRACTIONAL_BITS);
    if (ptDscCmdArgs->native420)
    {
        if (grpcnt <= groupsPerLine)
            offset -= (grpcnt * dsc_cfg->nsl_bpg_offset) >> DSC_OFFSET_FRACTIONAL_BITS;
        else if (grpcnt <= 2 * groupsPerLine)
            offset += (grpcnt - groupsPerLine) * ptDscCmdArgs->secondLineBpgOfs - ((groupsPerLine * dsc_cfg->nsl_bpg_offset) >> DSC_OFFSET_FRACTIONAL_BITS);
        else
            offset += (grpcnt - groupsPerLine) * ptDscCmdArgs->secondLineBpgOfs - (((grpcnt - groupsPerLine) * dsc_cfg->nsl_bpg_offset) >> DSC_OFFSET_FRACTIONAL_BITS);
    }

    return offset;
}

int compute_rc_parameters(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup, int numSsps)
{
    int groupsPerLine;
    int num_extra_mux_bits;
    int sliceBits;
    int final_value;
    int final_scale;
    int invalid = 0;
    int groups_total;
    int maxOffset;
    int rbsMin;
    int hrdDelay;
    int slicew;
    int uncompressedBpgRate;

    slicew = dsc_cfg->slice_width >> (ptDscCmdArgs->native420 || ptDscCmdArgs->native422);

    if (ptDscCmdArgs->native422)
        uncompressedBpgRate = 3 * ptDscCmdArgs->bitsPerComponent * 4;
    else
        uncompressedBpgRate = (3 * ptDscCmdArgs->bitsPerComponent + (ptDscCmdArgs->useYuvInput ? 0 : 2)) * 3;

    if (ptDscCmdArgs->firstLineBpgOfs < 0)
    {
        if (dsc_cfg->slice_height >= 8)
            ptDscCmdArgs->firstLineBpgOfs = 12 + (9 * DSC_MIN(34, dsc_cfg->slice_height - 8)) / 100;
        else
            ptDscCmdArgs->firstLineBpgOfs = 2 * (dsc_cfg->slice_height - 1);
        ptDscCmdArgs->firstLineBpgOfs = DSC_CLAMP(ptDscCmdArgs->firstLineBpgOfs, 0, uncompressedBpgRate - 3 * ptDscCmdArgs->bitsPerPixel);
    }
    if (ptDscCmdArgs->secondLineBpgOfs < 0)
    {
        ptDscCmdArgs->secondLineBpgOfs = ptDscCmdArgs->native420 ? 12 : 0;
        ptDscCmdArgs->secondLineBpgOfs = DSC_CLAMP(ptDscCmdArgs->secondLineBpgOfs, 0, uncompressedBpgRate - 3 * ptDscCmdArgs->bitsPerPixel);
    }
    dsc_cfg->first_line_bpg_ofs = ptDscCmdArgs->firstLineBpgOfs;
    dsc_cfg->second_line_bpg_ofs = ptDscCmdArgs->secondLineBpgOfs;

    groupsPerLine = (slicew + pixelsPerGroup - 1) / pixelsPerGroup;
    dsc_cfg->chunk_size = (int)((unsigned int)(slicew * ptDscCmdArgs->bitsPerPixel + 7) >> 3);

    if (dsc_cfg->convert_rgb)
        num_extra_mux_bits = numSsps * (ptDscCmdArgs->muxWordSize + (4 * ptDscCmdArgs->bitsPerComponent + 4) - 2);
    else if (!dsc_cfg->native_422)
        num_extra_mux_bits = numSsps * ptDscCmdArgs->muxWordSize + (4 * ptDscCmdArgs->bitsPerComponent + 4) + 2 * (4 * ptDscCmdArgs->bitsPerComponent) - 2;
    else
        num_extra_mux_bits = numSsps * ptDscCmdArgs->muxWordSize + (4 * ptDscCmdArgs->bitsPerComponent + 4) + 3 * (4 * ptDscCmdArgs->bitsPerComponent) - 2;
    sliceBits = 8 * dsc_cfg->chunk_size * dsc_cfg->slice_height;
    while ((num_extra_mux_bits > 0) && ((sliceBits - num_extra_mux_bits) % ptDscCmdArgs->muxWordSize))
        num_extra_mux_bits--;

    if (groupsPerLine < dsc_cfg->initial_scale_value - 8)
        dsc_cfg->initial_scale_value = groupsPerLine + 8;

    if (dsc_cfg->initial_scale_value > 8)
        dsc_cfg->scale_decrement_interval = groupsPerLine / (dsc_cfg->initial_scale_value - 8);
    else
        dsc_cfg->scale_decrement_interval = 4095;

    final_value = dsc_cfg->rc_model_size - ((dsc_cfg->initial_xmit_delay * dsc_cfg->bits_per_pixel + 8) >> 4) + num_extra_mux_bits;
    dsc_cfg->final_offset = final_value;

    if (final_value >= dsc_cfg->rc_model_size)
        ISP_HAL_ERR("The final_offset must be less than the rc_model_size.  Try increasing initial_xmit_delay.\n");
    final_scale = 8 * dsc_cfg->rc_model_size / (dsc_cfg->rc_model_size - final_value);

    if (dsc_cfg->slice_height > 1)
        dsc_cfg->nfl_bpg_offset = ceil_isp(dsc_cfg->first_line_bpg_ofs << DSC_OFFSET_FRACTIONAL_BITS, dsc_cfg->slice_height - 1);
    else
        dsc_cfg->nfl_bpg_offset = 0;
    if (dsc_cfg->nfl_bpg_offset > 65535)
        invalid = 1;

    if (dsc_cfg->slice_height > 2)
        dsc_cfg->nsl_bpg_offset = ceil_isp(dsc_cfg->second_line_bpg_ofs << DSC_OFFSET_FRACTIONAL_BITS, dsc_cfg->slice_height - 1);
    else
        dsc_cfg->nsl_bpg_offset = 0;
    if (dsc_cfg->nsl_bpg_offset > 65535)
        invalid = 1;

    groups_total = groupsPerLine * dsc_cfg->slice_height;
    dsc_cfg->slice_bpg_offset = ceil_isp((1 << DSC_OFFSET_FRACTIONAL_BITS) * (dsc_cfg->rc_model_size - dsc_cfg->initial_offset + num_extra_mux_bits), groups_total);

    if (dsc_cfg->slice_height == 1)
    {
        if (dsc_cfg->first_line_bpg_ofs > 0)
            ISP_HAL_ERR("For slice_height == 1, the FIRST_LINE_BPG_OFFSET must be 0\n");
    }
    else if (pixelsPerGroup * ptDscCmdArgs->bitsPerPixel - ((unsigned int)(dsc_cfg->slice_bpg_offset + dsc_cfg->nfl_bpg_offset) >> DSC_OFFSET_FRACTIONAL_BITS) < 1 + 5 * pixelsPerGroup)
    {
        ISP_HAL_ERR("The bits/pixel allocation for non-first lines is too low (<5.33bpp).\nConsider decreasing FIRST_LINE_BPG_OFFSET.");
    }

    if (final_scale > 9)
    {
        dsc_cfg->scale_increment_interval = (unsigned int)((1 << DSC_OFFSET_FRACTIONAL_BITS) * dsc_cfg->final_offset) / ((final_scale - 9) * (dsc_cfg->nfl_bpg_offset + dsc_cfg->slice_bpg_offset + dsc_cfg->nsl_bpg_offset));
        if (dsc_cfg->scale_increment_interval > 65535)
            invalid = 1;
    }
    else
    {
        dsc_cfg->scale_increment_interval = 0;
    }

    if (dsc_cfg->dsc_version_minor == 2 && (dsc_cfg->native_420 || dsc_cfg->native_422))
    {
        maxOffset = compute_offset(ptDscCmdArgs, dsc_cfg, pixelsPerGroup, groupsPerLine, ceil_isp(ptDscCmdArgs->initialDelay, pixelsPerGroup));
        maxOffset = DSC_MAX(maxOffset, compute_offset(ptDscCmdArgs, dsc_cfg, pixelsPerGroup, groupsPerLine, groupsPerLine));
        maxOffset = DSC_MAX(maxOffset, compute_offset(ptDscCmdArgs, dsc_cfg, pixelsPerGroup, groupsPerLine, 2 * groupsPerLine));
        rbsMin = dsc_cfg->rc_model_size - ptDscCmdArgs->initialFullnessOfs + maxOffset;
    }
    else
    {
        rbsMin = dsc_cfg->rc_model_size - ptDscCmdArgs->initialFullnessOfs + (ptDscCmdArgs->initialDelay * ptDscCmdArgs->bitsPerPixel) + groupsPerLine * ptDscCmdArgs->firstLineBpgOfs;
    }

    hrdDelay = ceil_isp(rbsMin, ptDscCmdArgs->bitsPerPixel);
    dsc_cfg->rcb_bits = hrdDelay * ptDscCmdArgs->bitsPerPixel;
    dsc_cfg->initial_dec_delay = hrdDelay - dsc_cfg->initial_xmit_delay;

    return invalid;
}

inline void check_qp_for_overflow(dsc_cmd_args_t *ptDscCmdArgs, dsc_cfg_t *dsc_cfg, int pixelsPerGroup)
{
    return;
}

void write_pps(unsigned char *buf, dsc_cfg_t *dsc_cfg)
{
    int nbits = 0;
    int i;

    putbits(1, 4, buf, &nbits);
    putbits(dsc_cfg->dsc_version_minor, 4, buf, &nbits);
    putbits(dsc_cfg->pps_identifier, 8, buf, &nbits);
    putbits(0, 8, buf, &nbits);
    putbits(dsc_cfg->bits_per_component, 4, buf, &nbits);
    putbits(dsc_cfg->linebuf_depth, 4, buf, &nbits);
    putbits(0, 2, buf, &nbits);
    putbits(dsc_cfg->block_pred_enable, 1, buf, &nbits);
    putbits(dsc_cfg->convert_rgb, 1, buf, &nbits);
    putbits(dsc_cfg->simple_422, 1, buf, &nbits);
    putbits(dsc_cfg->vbr_enable, 1, buf, &nbits);
    putbits(dsc_cfg->bits_per_pixel, 10, buf, &nbits);
    putbits(dsc_cfg->pic_height, 16, buf, &nbits);
    putbits(dsc_cfg->pic_width, 16, buf, &nbits);
    putbits(dsc_cfg->slice_height, 16, buf, &nbits);
    putbits(dsc_cfg->slice_width, 16, buf, &nbits);
    putbits(dsc_cfg->chunk_size, 16, buf, &nbits);
    putbits(0, 6, buf, &nbits);
    putbits(dsc_cfg->initial_xmit_delay, 10, buf, &nbits);
    putbits(dsc_cfg->initial_dec_delay, 16, buf, &nbits);
    putbits(0, 10, buf, &nbits);
    putbits(dsc_cfg->initial_scale_value, 6, buf, &nbits);
    putbits(dsc_cfg->scale_increment_interval, 16, buf, &nbits);
    putbits(0, 4, buf, &nbits);
    putbits(dsc_cfg->scale_decrement_interval, 12, buf, &nbits);
    putbits(0, 11, buf, &nbits);
    putbits(dsc_cfg->first_line_bpg_ofs, 5, buf, &nbits);
    putbits(dsc_cfg->nfl_bpg_offset, 16, buf, &nbits);
    putbits(dsc_cfg->slice_bpg_offset, 16, buf, &nbits);
    putbits(dsc_cfg->initial_offset, 16, buf, &nbits);
    putbits(dsc_cfg->final_offset, 16, buf, &nbits);
    putbits(0, 3, buf, &nbits);
    putbits(dsc_cfg->flatness_min_qp, 5, buf, &nbits);
    putbits(0, 3, buf, &nbits);
    putbits(dsc_cfg->flatness_max_qp, 5, buf, &nbits);

    putbits(dsc_cfg->rc_model_size, 16, buf, &nbits);
    putbits(0, 4, buf, &nbits);
    putbits(dsc_cfg->rc_edge_factor, 4, buf, &nbits);
    putbits(0, 3, buf, &nbits);
    putbits(dsc_cfg->rc_quant_incr_limit0, 5, buf, &nbits);
    putbits(0, 3, buf, &nbits);
    putbits(dsc_cfg->rc_quant_incr_limit1, 5, buf, &nbits);
    putbits(dsc_cfg->rc_tgt_offset_hi, 4, buf, &nbits);
    putbits(dsc_cfg->rc_tgt_offset_lo, 4, buf, &nbits);
    for (i = 0; i < 14; ++i)
        putbits(dsc_cfg->rc_buf_thresh[i] >> 6, 8, buf, &nbits);
    for (i = 0; i < 15; ++i)
    {
        putbits(dsc_cfg->rc_range_parameters[i].range_min_qp, 5, buf, &nbits);
        putbits(dsc_cfg->rc_range_parameters[i].range_max_qp, 5, buf, &nbits);
        putbits(dsc_cfg->rc_range_parameters[i].range_bpg_offset, 6, buf, &nbits);
    }

    if (dsc_cfg->dsc_version_minor == 2)
    {
        putbits(0, 6, buf, &nbits);
        putbits(dsc_cfg->native_420, 1, buf, &nbits);
        putbits(dsc_cfg->native_422, 1, buf, &nbits);
        putbits(0, 3, buf, &nbits);
        putbits(dsc_cfg->second_line_bpg_ofs, 5, buf, &nbits);
        putbits(dsc_cfg->nsl_bpg_offset, 16, buf, &nbits);
        putbits(dsc_cfg->second_line_ofs_adj, 16, buf, &nbits);
    }
}

void set_defaults_iq_tunning(dsc_cmd_args_t *ptDscCmdArgs, u16 uBpp, u16 uIsYuv420)
{
    u16 uBppInt = uBpp / 10;

    if (uBppInt == 6 && uIsYuv420)
    {
        int default_minqp[15] = {0, 0, 1, 1, 3, 3, 3, 3, 3, 3, 5, 5, 5, 7, 10};
        int default_maxqp[15] = {2, 4, 5, 6, 7, 7, 7, 8, 8, 9, 9, 9, 9, 10, 12};
        int default_rcofs[15] = {2, 0, 0, -2, -4, -6, -8, -8, -8, -10, -10, -12, -12, -12, -12};
        int i;

        ptDscCmdArgs->rcModelSize = 8192;
        ptDscCmdArgs->bitsPerComponent = 8;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->native422 = 0;
        ptDscCmdArgs->native420 = 1;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->initialDelay = 341;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->secondLineBpgOfs = 7;
        ptDscCmdArgs->secondLineOfsAdj = 16;
        ptDscCmdArgs->initialFullnessOfs = 2048;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->quantIncrLimit0 = 11;
        ptDscCmdArgs->quantIncrLimit1 = 11;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->flatnessMinQp = 3;
        ptDscCmdArgs->flatnessMaxQp = 12;
        ptDscCmdArgs->flatnessDetThresh = 2;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        for (i = 0; i < 15; i++)
        {
            ptDscCmdArgs->rcOffset[i] = default_rcofs[i];
            ptDscCmdArgs->rcMinQp[i] = default_minqp[i];
            ptDscCmdArgs->rcMaxQp[i] = default_maxqp[i];
        }
    }
    else if (uBppInt == 7 && uIsYuv420)
    {
        int default_minqp[15] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 4, 4, 5, 7, 8};
        int default_maxqp[15] = {0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 7, 7, 8, 9};
        int default_rcofs[15] = {10, 8, 6, 4, 2, 0, -2, -4, -6, -8, -10, -10, -12, -12, -12};
        int i;

        ptDscCmdArgs->rcModelSize = 16000;
        ptDscCmdArgs->bitsPerComponent = 8;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->native422 = 0;
        ptDscCmdArgs->native420 = 1;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->initialDelay = 273;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->secondLineBpgOfs = 7;
        ptDscCmdArgs->secondLineOfsAdj = 16;
        ptDscCmdArgs->initialFullnessOfs = 2048;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->quantIncrLimit0 = 11;
        ptDscCmdArgs->quantIncrLimit1 = 11;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->flatnessMinQp = 3;
        ptDscCmdArgs->flatnessMaxQp = 12;
        ptDscCmdArgs->flatnessDetThresh = 2;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        for (i = 0; i < 15; i++)
        {
            ptDscCmdArgs->rcOffset[i] = default_rcofs[i];
            ptDscCmdArgs->rcMinQp[i] = default_minqp[i];
            ptDscCmdArgs->rcMaxQp[i] = default_maxqp[i];
        }
    }
    else if (uBppInt == 8 && !uIsYuv420)
    {
        int default_minqp[15] = {0, 0, 1, 1, 2, 3, 3, 3, 3, 3, 5, 5, 5, 7, 10};
        int default_maxqp[15] = {0, 1, 1, 2, 4, 4, 7, 8, 8, 9, 9, 9, 9, 10, 12};
        int default_rcofs[15] = {2, 0, 0, -2, -4, -6, -8, -8, -8, -10, -10, -12, -12, -12, -12};
        int i;

        ptDscCmdArgs->rcModelSize = 16000;
        ptDscCmdArgs->bitsPerComponent = 8;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->native422 = 1;
        ptDscCmdArgs->native420 = 0;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->initialDelay = 341;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->secondLineBpgOfs = 7;
        ptDscCmdArgs->secondLineOfsAdj = 16;
        ptDscCmdArgs->initialFullnessOfs = 2048;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->quantIncrLimit0 = 11;
        ptDscCmdArgs->quantIncrLimit1 = 11;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->flatnessMinQp = 3;
        ptDscCmdArgs->flatnessMaxQp = 12;
        ptDscCmdArgs->flatnessDetThresh = 2;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        for (i = 0; i < 15; i++)
        {
            ptDscCmdArgs->rcOffset[i] = default_rcofs[i];
            ptDscCmdArgs->rcMinQp[i] = default_minqp[i];
            ptDscCmdArgs->rcMaxQp[i] = default_maxqp[i];
        }
    }
    else if (uBppInt == 10 && !uIsYuv420)
    {
        int default_minqp[15] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 4, 4, 5, 7, 8};
        int default_maxqp[15] = {0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 7, 7, 8, 9};
        int default_rcofs[15] = {10, 8, 6, 4, 2, 0, -2, -4, -6, -8, -10, -10, -12, -12, -12};
        int i;

        ptDscCmdArgs->rcModelSize = 16000;
        ptDscCmdArgs->bitsPerComponent = 8;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->native422 = 1;
        ptDscCmdArgs->native420 = 0;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->initialDelay = 273;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->secondLineBpgOfs = 7;
        ptDscCmdArgs->secondLineOfsAdj = 16;
        ptDscCmdArgs->initialFullnessOfs = 2048;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->quantIncrLimit0 = 11;
        ptDscCmdArgs->quantIncrLimit1 = 11;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->flatnessMinQp = 3;
        ptDscCmdArgs->flatnessMaxQp = 12;
        ptDscCmdArgs->flatnessDetThresh = 2;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        for (i = 0; i < 15; i++)
        {
            ptDscCmdArgs->rcOffset[i] = default_rcofs[i];
            ptDscCmdArgs->rcMinQp[i] = default_minqp[i];
            ptDscCmdArgs->rcMaxQp[i] = default_maxqp[i];
        }
    }
}

void set_defaults(dsc_cmd_args_t *ptDscCmdArgs, u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420)
{
    int default_rcofs[15] = {2, 0, 0, -2, -4, -6, -8, -8, -8, -10, -10, -12, -12, -12, -12};
    int default_minqp[15] = {0, 0, 1, 1, 3, 3, 3, 3, 3, 3, 5, 5, 5, 7, 13};
    int default_maxqp[15] = {4, 4, 5, 6, 7, 7, 7, 8, 9, 10, 11, 12, 13, 13, 15};
    int default_threshold[14] = {896, 1792, 2688, 3584, 4480, 5376, 6272, 6720, 7168, 7616, 7744, 7872, 8000, 8064};
    int i;
    u16 uHalfWidth = uWidth >> 1;

    ptDscCmdArgs->rcModelSize = 8192;
    ptDscCmdArgs->bitsPerPixel = (uBpp * 2) / 10;
    ptDscCmdArgs->bitsPerComponent = 8;
    ptDscCmdArgs->enable422 = 0;
    ptDscCmdArgs->simple422 = 0;
    ptDscCmdArgs->native422 = uIsYuv420 ? 0 : 1;
    ptDscCmdArgs->native420 = uIsYuv420 ? 1 : 0;
    ptDscCmdArgs->lineBufferBpc = 8;
    ptDscCmdArgs->bpEnable = 1;
    ptDscCmdArgs->initialDelay = 170;
    ptDscCmdArgs->sliceWidth = uWidth;
    ptDscCmdArgs->sliceHeight = uHeight;
    ptDscCmdArgs->firstLineBpgOfs = -1;
    ptDscCmdArgs->secondLineBpgOfs = 0;
    ptDscCmdArgs->secondLineOfsAdj = 0;
    ptDscCmdArgs->initialFullnessOfs = 6144;
    ptDscCmdArgs->useYuvInput = 1;
    ptDscCmdArgs->function = 1;
    ptDscCmdArgs->tgtOffsetHi = 3;
    ptDscCmdArgs->tgtOffsetLo = 3;
    ptDscCmdArgs->rcEdgeFactor = 6;
    ptDscCmdArgs->quantIncrLimit0 = 11;
    ptDscCmdArgs->quantIncrLimit1 = 11;
    ptDscCmdArgs->rbSwap = 0;
    ptDscCmdArgs->rbSwapOut = 0;
    ptDscCmdArgs->flatnessMinQp = 3;
    ptDscCmdArgs->flatnessMaxQp = 12;
    ptDscCmdArgs->flatnessDetThresh = 2;
    ptDscCmdArgs->enableVbr = 0;
    ptDscCmdArgs->fullIchErrPrecision = 0;
    ptDscCmdArgs->muxWordSize = 0;
    ptDscCmdArgs->picWidth = uWidth;
    ptDscCmdArgs->picHeight = uHeight;
    ptDscCmdArgs->dscVersionMinor = 2;
    ptDscCmdArgs->dpxRForceBe = 0;
    ptDscCmdArgs->dpxRDatumOrder = 0;
    ptDscCmdArgs->dpxRPadEnds = 0;
    ptDscCmdArgs->dpxWPadEnds = 0;
    ptDscCmdArgs->dpxWDatumOrder = 0;
    ptDscCmdArgs->dpxWForcePacking = 1;
    for (i = 0; i < 15; i++)
    {
        ptDscCmdArgs->rcOffset[i] = default_rcofs[i];
        ptDscCmdArgs->rcMinQp[i] = default_minqp[i];
        ptDscCmdArgs->rcMaxQp[i] = default_maxqp[i];
        if (i < 14)
            ptDscCmdArgs->rcBufThresh[i] = default_threshold[i];
    }

    if (!_IspHalLogFlagEnabled(0x800))
        set_defaults_iq_tunning(ptDscCmdArgs, uBpp, uIsYuv420);

    if ((uHalfWidth % 3) && ptDscCmdArgs->initialDelay >= uHalfWidth && ptDscCmdArgs->initialDelay <= uHalfWidth + 3)
        ptDscCmdArgs->initialDelay = uHalfWidth + 4;
}

inline void dump_dsc(dsc_cfg_t *dsc_cfg)
{
    return;
}

dsc_cmd_args_t g_tDscCmdArgs;

dsc_cfg_t g_tDscCodec;

void init_dsc(u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420)
{
    int pixelsPerGroup;
    int numSsps;
    int slicew;
    int sliceh;
    int i;
    unsigned char pps[128];
    static dsc_cmd_args_t *ptDscCmdArgs = &g_tDscCmdArgs;
    static dsc_cfg_t *ptDscCodec = &g_tDscCodec;

    memset(ptDscCmdArgs, 0, sizeof(dsc_cmd_args_t));
    set_defaults(ptDscCmdArgs, uWidth, uHeight, uBpp, uIsYuv420);
    memset(ptDscCodec, 0, sizeof(dsc_cfg_t));
    memset(pps, 0, sizeof(pps));

    ptDscCodec->native_422 = ptDscCmdArgs->native422;
    ptDscCodec->native_420 = ptDscCmdArgs->native420;
    if (ptDscCmdArgs->function != 0 && ptDscCmdArgs->function != 1)
        return;

    ptDscCodec->dsc_version_minor = ptDscCmdArgs->dscVersionMinor;
    if (ptDscCmdArgs->dscVersionMinor == 1)
        ptDscCmdArgs->secondLineOfsAdj = 0;
    ptDscCodec->full_ich_err_precision = ptDscCmdArgs->fullIchErrPrecision;
    if (ptDscCmdArgs->dscVersionMinor == 1 && ptDscCmdArgs->fullIchErrPrecision)
        ISP_HAL_ERR("ERROR: Alternate ICH selection only supported in DSC 1.2 mode\n");
    ptDscCodec->second_line_ofs_adj = ptDscCmdArgs->secondLineOfsAdj;
    ptDscCodec->pic_width = uWidth;
    ptDscCodec->pic_height = uHeight;
    ptDscCodec->rcb_bits = 0;
    ptDscCodec->simple_422 = ptDscCmdArgs->simple422;
    ptDscCodec->linebuf_depth = ptDscCmdArgs->lineBufferBpc;
    ptDscCodec->bits_per_component = ptDscCmdArgs->bitsPerComponent;

    if (ptDscCmdArgs->dscVersionMinor == 1)
    {
        if (ptDscCmdArgs->bitsPerComponent != 8 && ptDscCmdArgs->bitsPerComponent != 10 && ptDscCmdArgs->bitsPerComponent != 12)
            ISP_HAL_ERR("bits_per_component must be either 8, 10, or 12\n");
    }
    else
    {
        if (ptDscCmdArgs->bitsPerComponent != 8 && ptDscCmdArgs->bitsPerComponent != 10 && ptDscCmdArgs->bitsPerComponent != 12 && ptDscCmdArgs->bitsPerComponent != 14 && ptDscCmdArgs->bitsPerComponent != 16)
            ISP_HAL_ERR("bits_per_component must be either 8, 10, 12, 14, or 16\n");
    }

    ptDscCodec->very_flat_qp = 1 + (2 * (ptDscCodec->bits_per_component - 8));
    ptDscCodec->somewhat_flat_qp_delta = 4;
    ptDscCodec->somewhat_flat_qp_thresh = 7 + (2 * (ptDscCodec->bits_per_component - 8));

    if (ptDscCmdArgs->muxWordSize == 0)
        ptDscCmdArgs->muxWordSize = (ptDscCodec->bits_per_component <= 10) ? 48 : 64;
    ptDscCodec->mux_word_size = ptDscCmdArgs->muxWordSize;

    ptDscCodec->convert_rgb = !ptDscCmdArgs->useYuvInput;
    ptDscCodec->rc_tgt_offset_hi = ptDscCmdArgs->tgtOffsetHi;
    ptDscCodec->rc_tgt_offset_lo = ptDscCmdArgs->tgtOffsetLo;
    ptDscCodec->bits_per_pixel = ptDscCmdArgs->bitsPerPixel * 16;
    ptDscCodec->rc_edge_factor = ptDscCmdArgs->rcEdgeFactor;
    ptDscCodec->rc_quant_incr_limit1 = ptDscCmdArgs->quantIncrLimit1;
    ptDscCodec->rc_quant_incr_limit0 = ptDscCmdArgs->quantIncrLimit0;

    for (i = 0; i < 15; ++i)
    {
        ptDscCodec->rc_range_parameters[i].range_bpg_offset = ptDscCmdArgs->rcOffset[i];
        ptDscCodec->rc_range_parameters[i].range_max_qp = ptDscCmdArgs->rcMaxQp[i];
        if (ptDscCmdArgs->dscVersionMinor == 1 && ptDscCmdArgs->useYuvInput == 1 && ptDscCmdArgs->rcMaxQp[i] > 2 * (ptDscCmdArgs->bitsPerComponent - 2))
            ISP_HAL_ERR("ERROR: In DSC 1.1 mode with YCbCr, the max QP for range %d must be less than %d\n", i, 2 * (ptDscCmdArgs->bitsPerComponent - 2));
        ptDscCodec->rc_range_parameters[i].range_min_qp = ptDscCmdArgs->rcMinQp[i];
        if (i < 14)
        {
            ptDscCodec->rc_buf_thresh[i] = ptDscCmdArgs->rcBufThresh[i];
            if (ptDscCodec->rc_buf_thresh[i] & 0x3F)
                ISP_HAL_ERR("All rc_buf_thresh must be evenly divisible by 64");
        }
    }

    ptDscCodec->xstart = 0;
    ptDscCodec->ystart = 0;
    ptDscCodec->initial_xmit_delay = ptDscCmdArgs->initialDelay;
    ptDscCodec->block_pred_enable = ptDscCmdArgs->bpEnable;
    ptDscCodec->rc_model_size = ptDscCmdArgs->rcModelSize;
    ptDscCodec->initial_offset = ptDscCmdArgs->initialFullnessOfs;
    ptDscCodec->flatness_min_qp = ptDscCmdArgs->flatnessMinQp;
    ptDscCodec->flatness_max_qp = ptDscCmdArgs->flatnessMaxQp;
    ptDscCodec->flatness_det_thresh = ptDscCmdArgs->flatnessDetThresh;
    if (ptDscCmdArgs->initialFullnessOfs >= ptDscCmdArgs->rcModelSize)
        ISP_HAL_ERR("INITIAL_OFFSET must be less than RC_MODEL_SIZE\n");
    ptDscCodec->initial_scale_value = 8 * ptDscCodec->rc_model_size / (ptDscCodec->rc_model_size - ptDscCodec->initial_offset);
    ptDscCodec->vbr_enable = ptDscCmdArgs->enableVbr;

    pixelsPerGroup = 3;
    if (ptDscCodec->native_422)
        numSsps = 4;
    else
        numSsps = 3;

    slicew = ptDscCmdArgs->sliceWidth ? ptDscCmdArgs->sliceWidth : ptDscCodec->pic_width;
    sliceh = ptDscCmdArgs->sliceHeight;
    ptDscCodec->slice_width = slicew;

    if (sliceh == 0)
    {
        sliceh = uHeight;
        ptDscCodec->slice_height = sliceh;
        while (sliceh > 0 && compute_rc_parameters(ptDscCmdArgs, ptDscCodec, pixelsPerGroup, numSsps))
        {
            sliceh = (sliceh + 1) / 2;
            if (ptDscCmdArgs->native420)
                sliceh = ((sliceh + 1) / 2) * 2;
            ptDscCodec->slice_height = sliceh;
        }
        if (sliceh == 0)
            ISP_HAL_ERR("Could not find valid PPS for any slice height.");
    }
    else
    {
        ptDscCodec->slice_height = sliceh;
        if (compute_rc_parameters(ptDscCmdArgs, ptDscCodec, pixelsPerGroup, numSsps))
            ISP_HAL_ERR("One or more PPS parameters exceeded their allowed bit depth.");
    }

    if (ptDscCmdArgs->function == 1)
        write_pps(pps, ptDscCodec);
}

int HalIspDnrDscConfigPPS(ISP_HAL_HANDLE hnd, u32 dnr_engine, Isp3DNRCompressLevel_e dnr_comp_level, u16 u16Width, u16 u16Height)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspDNRBitDepth_e eBitDepth;
    dsc_cfg_t *ptDscCodec = &g_tDscCodec;

    eBitDepth = ISP_TNR_ConvertBitDepth(dnr_comp_level);
    if (!ISP_TNR_IS_DSC(eBitDepth))
        return 0;

    init_dsc(u16Width, u16Height, ISP_TNR_ConvertDscBpp(eBitDepth), ISP_TNR_ConvertYuvFmt(dnr_comp_level));

    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_BITS_PER_PIXEL, ptDscCodec->bits_per_pixel);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_PIC_HEIGHT, u16Height);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_PIC_WIDTH, u16Width);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SLICE_HEIGHT, u16Height);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SLICE_WIDTH, u16Width);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_CHUNK_SIZE, HalIspDscCalReqNum(dnr_comp_level, u16Width, u16Height, ISP_DSC_RetCase_ChunkSize));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_BITS_PER_COMPONENT, ptDscCodec->bits_per_component);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_LINEBUF_DEPTH, ptDscCodec->linebuf_depth);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_BLOCK_PRED_ENABLE, ptDscCodec->block_pred_enable);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_CONVERT_RGB, ptDscCodec->convert_rgb);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SIMPLE_422, ptDscCodec->simple_422);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_NATIVE_420, ptDscCodec->native_420);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_NATIVE_422, ptDscCodec->native_422);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_INITIAL_XMIT_DELAY, ptDscCodec->initial_xmit_delay);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_INITIAL_DEC_DELAY, ptDscCodec->initial_dec_delay);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_INITIAL_SCALE_VALUE, ptDscCodec->initial_scale_value);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SCALE_INCREMENT_INTERVAL, ptDscCodec->scale_increment_interval);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SCALE_DECREMENT_INTERVAL, ptDscCodec->scale_decrement_interval);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_FIRST_LINE_BPG_OFFSET, ptDscCodec->first_line_bpg_ofs);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_NFL_BPG_OFFSET, ptDscCodec->nfl_bpg_offset);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SLICE_BPG_OFFSET, ptDscCodec->slice_bpg_offset);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_INITIAL_OFFSET, ptDscCodec->initial_offset);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_FINAL_OFFSET, ptDscCodec->final_offset);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_FLATNESS_MIN_QP, ptDscCodec->flatness_min_qp);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_FLATNESS_MAX_QP, ptDscCodec->flatness_max_qp);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SECOND_LINE_BPG_OFFSET, ptDscCodec->second_line_bpg_ofs);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_NSL_BPG_OFFSET, ptDscCodec->nsl_bpg_offset);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_SECOND_LINE_OFFSET_ADJ, ptDscCodec->second_line_ofs_adj);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_MODEL_SIZE, ptDscCodec->rc_model_size);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_EDGE_FACTOR, ptDscCodec->rc_edge_factor);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_QUANT_INCR_LIMIT0, ptDscCodec->rc_quant_incr_limit0);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_QUANT_INCR_LIMIT1, ptDscCodec->rc_quant_incr_limit1);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_TGT_OFFSET_HI, ptDscCodec->rc_tgt_offset_hi);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_TGT_OFFSET_LO, ptDscCodec->rc_tgt_offset_lo);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH1, ptDscCodec->rc_buf_thresh[0] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH2, ptDscCodec->rc_buf_thresh[1] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH3, ptDscCodec->rc_buf_thresh[2] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH4, ptDscCodec->rc_buf_thresh[3] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH5, ptDscCodec->rc_buf_thresh[4] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH6, ptDscCodec->rc_buf_thresh[5] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH7, ptDscCodec->rc_buf_thresh[6] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH8, ptDscCodec->rc_buf_thresh[7] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH9, ptDscCodec->rc_buf_thresh[8] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH10, ptDscCodec->rc_buf_thresh[9] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH11, ptDscCodec->rc_buf_thresh[10] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH12, ptDscCodec->rc_buf_thresh[11] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH13, ptDscCodec->rc_buf_thresh[12] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_BUF_THRESH14, ptDscCodec->rc_buf_thresh[13] >> 6);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS1, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[0]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS2, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[1]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS3, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[2]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS4, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[3]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS5, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[4]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS6, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[5]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS7, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[6]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS8, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[7]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS9, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[8]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS10, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[9]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS11, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[10]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS12, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[11]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS13, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[12]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS14, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[13]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_RC_RANGE_PARAMETERS15, DSC_RANGE_PARAM(ptDscCodec->rc_range_parameters[14]));
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_CQLEVEL_EN, 1);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_COLORINDEX_EN, 0);
    ISP_REG_WM(handle->isp_tnr_dsc_dec0_cfg, DSC_DEC0_REG_PPS_USED_RDMA, 1);

    return 0;
}

inline u16 _ISP_TNR_CalReqNum(Isp3DNRCompressLevel_e eDnrCompressLevel, u16 u16Width)
{
    u16 u16RetReqNum;
    IspDNRBitDepth_e eBitDepth;

    eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (eBitDepth == eIspDNRBitDepth_10)
        if (ISP_TNR_ConvertYuvFmt(eDnrCompressLevel))
            u16RetReqNum = (u16Width + 7) / 8;
        else
            u16RetReqNum = (u16Width + 5) / 6;
    else if (ISP_TNR_IS_DSC(eBitDepth))
        u16RetReqNum = HalIspDscCalReqNum(eDnrCompressLevel, u16Width, 0, ISP_DSC_RetCase_Width);
    else if (ISP_TNR_ConvertYuvFmt(eDnrCompressLevel))
        u16RetReqNum = (((((u16Width + 31) >> 5) + 1) * 3) >> 2) * 3;
    else
        u16RetReqNum = ((u16Width + 31) >> 5) * 3;

    return u16RetReqNum;
}

u32 HalIspTnrGetBufSize(u32 nWidth, u32 nHeight, Isp3DNRCompressLevel_e eDnrCompressLevel)
{
    u32 uWidth;
    u32 uHeight;
    IspDNRBitDepth_e eBitDepth;

    eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    if (eBitDepth == eIspDNRBitDepth_6 && !_IspHalLogFlagEnabled(0x2000) && _IspHalLogFlagEnabled(0x4000))
    {
        uWidth = _ISP_TNR_CalReqNum(eDnrCompressLevel, nWidth);
        uHeight = nHeight + g_u32IspHalTnrDscRingLines;
    }
    else if (ISP_TNR_IS_DSC(eBitDepth))
    {
        uWidth = HalIspDscCalReqNum(eDnrCompressLevel, nWidth, nHeight, ISP_DSC_RetCase_Width);
        uHeight = HalIspDscCalReqNum(eDnrCompressLevel, nWidth, nHeight, ISP_DSC_RetCase_Sensor0Vsize);
        if (!_IspHalLogFlagEnabled(0x2000))
            uHeight += g_u32IspHalTnrDscRingLines;
    }
    else
    {
        uWidth = _ISP_TNR_CalReqNum(eDnrCompressLevel, nWidth);
        uHeight = nHeight;
    }

    return uWidth * (uHeight + 1) * 16;
}

int HalIspTnrSetFrameAddress(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pRdmaBuf, ss_miu_addr_t *pWdmaBuf, MS_BOOL bRingEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    ISP_HAL_DBG(0x100, "[%s] Wdma=0x%x, Rdma=0x%x, Rdma=0x%x-\n", __FUNCTION__, pWdmaBuf[0], pRdmaBuf[0], pRdmaBuf[0]);

    u32Addr = pRdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    u32Addr = pWdmaBuf[0] >> 4;
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));

    return 0;
}

int HalIspTnrSetRdmaConfig(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspDNRBitDepth_e eBitDepth;
    u16 u16DscHeight;

    eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    u16DscHeight = HalIspDscCalReqNum(eDnrCompressLevel, u16Width, u16Height, ISP_DSC_RetCase_Sensor0Vsize);
    u16DscHeight = u16DscHeight ? u16DscHeight : u16Height;
    ISP_HAL_DBG(0x100, "[%s] rwdith=0x%x, rwidth_pixels=0x%x, rheight=0x%x\n", __FUNCTION__, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width), _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width), u16DscHeight);

    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RFIFOSIZE, 3);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RFIFOSTART, 0);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RWIDTH, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RWIDTH_PIXELS, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RHEIGHT, u16DscHeight);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RPITCH, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width));
    if (ISP_TNR_IS_RING(eBitDepth))
    {
        ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RING_BUF_LINESM1, u16DscHeight + g_u32IspHalTnrDscRingLines - 1);
        ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RING_BUF_MODE, 2);
        ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RING_HOLDEXT_MODE, 2);
        ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    }
    else
    {
        ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RING_BUF_MODE, 0);
    }
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNRDSC_DEC_RSTZ, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNRDSC_DEC_RSTZ, 1);
    ISP_REG_WM(handle->isp_tnr_sgr_cfg, SGDMAR_REG_RDMA_EN, bEn);

    return 0;
}

int HalIspTnrSetWdmaConfig(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspDNRBitDepth_e eBitDepth;
    u16 u16DscHeight;

    eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);
    u16DscHeight = HalIspDscCalReqNum(eDnrCompressLevel, u16Width, u16Height, ISP_DSC_RetCase_Sensor0Vsize);
    u16DscHeight = u16DscHeight ? u16DscHeight : u16Height;
    ISP_HAL_DBG(0x100, "[%s] wwdith=0x%x, wwidth_pixels=0x%x, wheight=0x%x\n", __FUNCTION__, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width), _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width), u16DscHeight);

    if (ISP_TNR_IS_DSC(eBitDepth) && handle->isp0_cfg->reg_p0h_rawfetch_mode)
    {
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WREQTH, g_u16IspHalTnrWdmaWreqth);
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WSIZE, g_u16IspHalTnrWdmaWsize);
    }
    else
    {
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WREQTH, 8);
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WSIZE, 3);
    }
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WFIFOSIZE, 3);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WFIFOSTART, 0);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WWIDTH, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WWIDTH_PIXELS, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width));
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WHEIGHT, u16DscHeight);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WPITCH, _ISP_TNR_CalReqNum(eDnrCompressLevel, u16Width));
    if (ISP_TNR_IS_RING(eBitDepth))
    {
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_RING_BUF_LINESM1, u16DscHeight + g_u32IspHalTnrDscRingLines - 1);
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_RING_BUF_MODE, 2);
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_RING_HOLDEXT_MODE, 2);
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    }
    else
    {
        ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_RING_BUF_MODE, 0);
    }
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WADDR_FIFO_PUSH, 1);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNRDSC_ENC_RSTZ, 0);
    ISP_REG_WM(handle->isp0_cfg, ISP0_REG_ISP_TNRDSC_ENC_RSTZ, 1);
    ISP_REG_WM(handle->isp_tnr_sgw_cfg, SGDMAW_REG_WDMA_EN, bEn);

    return 0;
}

int HalIspTnrEngineConfig(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e eDnrCompressLevel, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspYuvCompressMode_e eTnrCompressMode;
    IspDNRBitDepth_e eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);

    eTnrCompressMode = ISP_TNR_COMPRESS_MODE(eBitDepth);

    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_EE_BLENDING_EN, (eTnrCompressMode != eIspYuvCompress_None) ? 1 : 0);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_COMP_EN, (eTnrCompressMode != eIspYuvCompress_None) ? 1 : 0);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_COMP_MODE, (eTnrCompressMode == eIspYuvCompress_Dsc) ? 0 : 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_REF_FMT, ISP_TNR_ConvertYuvFmt(eDnrCompressLevel) ? 1 : 0);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_420TO422_MODE, 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_TR_SWING_AUTO_EN, 1);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_HW_SWING_MODE, 1);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_QR_SWING_EN, 1);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_MMAP_SWING_EN, 1);
    ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_MMAPL_SWING_EN, 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_EN_SWING_AUTO_EN, 1);
    ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_DE_SWING_ROUNDER_SEL, 1);

    return 0;
}

int HalIspTnrEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_tnr_cfg, TNR_REG_TNR_EN, bEn);

    return 0;
}

int HalIspTnrEngineUpdate(ISP_HAL_HANDLE hnd, Isp3DNRCompressLevel_e eDnrCompressLevel, u32 u32FrameCount)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspYuvCompressMode_e eTnrCompressMode;
    IspDNRBitDepth_e eBitDepth = ISP_TNR_ConvertBitDepth(eDnrCompressLevel);

    eTnrCompressMode = ISP_TNR_COMPRESS_MODE(eBitDepth);

    if (eTnrCompressMode == eIspYuvCompress_10to6)
    {
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_EN_SWING_AUTO_EN, 0);
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_DE_SWING_ROUNDER_SEL, 0);
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_DPCM_SWING_ROUNDER_EN, (u32FrameCount & 0x1) ? 0 : 1);
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_EG_PMIN_SWING_ROUNDER_EN, (u32FrameCount & 0x1) ? 0 : 1);
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_EG_STEPSIZE_SWING_ROUNDER_EN, (u32FrameCount & 0x1) ? 0 : 1);
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_DE_EG_PMIN_SWING_ROUNDER_EN, (u32FrameCount & 0x1) ? 1 : 0);
    }
    else if (eTnrCompressMode == eIspYuvCompress_Dsc)
    {
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_TR_SWING_AUTO_EN, 0);
        ISP_REG_WM(handle->isp_tnr_cfg, TNR_REG_TNR_TR_ROUNDER, (u32FrameCount & 0x1) ? 1 : 2);
        ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_PPS_HW_SWING_MODE, 0);
        ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_MMAP_SWING_FRAME_EN, (u32FrameCount & 0x1) ? 1 : 0);
        ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_MMAPL_SWING_FRAME_EN, 1);
        ISP_REG_WM(handle->isp_tnr_dsc_enc0_cfg, DSC_ENC0_REG_DSC_QR_SWING_FRAME_EN, (u32FrameCount & 0x1) ? 1 : 0);
    }
    ISP_HAL_DBG(0x100, "[%s] Mode=%d, Count=%d\n", __FUNCTION__, eTnrCompressMode, u32FrameCount);

    return 0;
}

int HalIspImiEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEn, ss_miu_addr_t nMiuAddr)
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

int HalIspRotEngineEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    if (!(g_u32IspHalLogFlag & 0x8000))
        ISP_REG_WM(ISP_HND(hnd)->isp0_cfg, ISP0_REG_ISP_ROT_CLK_EN, enable);

    return 0;
}

int HalIspRotEngineSwReset(ISP_HAL_HANDLE hnd, MS_BOOL reset)
{

    return 0;
}

int HalIspRotRdmaEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}

int HalIspRotSetRdmaRingMode(ISP_HAL_HANDLE hnd, MS_BOOL enable, u8 u8BufNum)
{

    return 0;
}

int HalIspRotBitDepth(ISP_HAL_HANDLE hnd, IspDNRBitDepth_e rot_bit_depth, u16 u16Width)
{

    return 0;
}

MS_BOOL HalIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection)
{

    return 0;
}

int HalIspRotDirection(ISP_HAL_HANDLE hnd, IspRotationType_e eRotDirection)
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

int HalIspRotSetRdmaBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pu32AddrBase, MS_BOOL bRingEn)
{

    return 0;
}

int HalIspRotRdmaHBlanking(ISP_HAL_HANDLE hnd, u16 u16HBlanking)
{

    return 0;
}

int HalIspRotSetFramePeriod(u32 nDevId, ISP_HAL_HANDLE hnd, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight)
{

    return 0;
}

int HalIspRotGetInputImageResolution(ISP_HAL_HANDLE hnd, u16 *u16Width, u16 *u16Height)
{

    return 0;
}

int HalIspRotRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum)
{

    return 0;
}

int HalIspRotRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle)
{

    return 0;
}

u16 HalIspRotGetOutputLineCnt(ISP_HAL_HANDLE hnd)
{
    return ISP_HND(hnd)->isp_rot_cfg->reg_rot_rdma_line_cnt_rd;
}

MS_BOOL _HalIspRotIsRotType(IspRotationType_e eRotDirection)
{
    switch (eRotDirection)
    {
    case eIspRotationType_90:
    case eIspRotationType_270:
    case eIspRotationType_90_Mirror:
    case eIspRotationType_270_Mirror:
        return 1;
    default:
        break;
    }

    return 0;
}

MS_BOOL _HalIspRotIsFlipType(IspRotationType_e eRotDirection)
{
    switch (eRotDirection)
    {
    case eIspRotationType_180:
    case eIspRotationType_Flip:
        return 1;
    default:
        break;
    }

    return 0;
}

int HalIspRotConfig(ISP_HAL_HANDLE hnd, IspROTAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32TempRotBaseAddr;
    ss_miu_addr_t u32TempRotAddr;

    if (!handle)
        return -1;

    u32TempRotBaseAddr = (ptIspRotParam_t->u32RotBaseAddr + 0xFF) & ~0xFFULL;
    ISP_HAL_DBG(0x1, "[%s] RotFrameCnt=%d\n", __FUNCTION__, ptIspRotParam_t->u32RotFrameCount);

    if (ptIspRotParam_t->eRotType != eIspRotationType_0 && ptIspRotParam_t->u32RotFrameCount == 0)
    {
        HalIspRotationSwReset(hnd, 1);
        HalIspRotationSwReset(hnd, 0);
    }

    if (_HalIspRotIsFlipType(ptIspRotParam_t->eRotType))
    {
        u32TempRotAddr = u32TempRotBaseAddr >> 4;
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_00, u32TempRotAddr & 0xFFFF);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_BASE_ADR_00_1, ISP_ADDR_H_CLAMP(u32TempRotAddr));
        ISP_HAL_DBG(0x1, "[%s] Flip Adr00=0x%x\n", __FUNCTION__, u32TempRotAddr);
    }
    else if (_HalIspRotIsRotType(ptIspRotParam_t->eRotType))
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

    if (_HalIspRotIsFlipType(ptIspRotParam_t->eRotType))
    {
        u32 u32TempHblk = ISP_ROT_HBLK(ptIspRotParam_t->u16FrameWidth);

        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_RDMA_HBLK, u32TempHblk);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_SLICE_NUM_M1, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_MIU_RD_CNT, ptIspRotParam_t->u16RetMiuRdCnt);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_WIDTH_0, ptIspRotParam_t->u16RetWidth0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_PITCH_00, ptIspRotParam_t->u16RetPitch00);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_SIZE_00, ptIspRotParam_t->u16RetExtra0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_W_00, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_ROT_OFS_R_00, 0);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_W, ptIspRotParam_t->u32RotFrameCount & 0x1);
        ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_R, ptIspRotParam_t->u32RotFrameCount & 0x1);
        ISP_HAL_DBG(0x1, "[Flip Slice=%d, MiuRdCnt=%d, Width=%d, Pitch=%d, Id_w=Id_r=%d]\n", 0, ptIspRotParam_t->u16RetMiuRdCnt, ptIspRotParam_t->u16RetWidth0, ptIspRotParam_t->u16RetPitch00, ptIspRotParam_t->u32RotFrameCount & 0x1);
    }
    else if (_HalIspRotIsRotType(ptIspRotParam_t->eRotType))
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
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_W, ptIspRotParam_t->u32RotFrameCount & 0x1);
            ISP_REG_WM(handle->isp_rot_cfg, ROT_REG_FRAME_ID_R, ptIspRotParam_t->u32RotFrameCount & 0x1);
            ISP_HAL_DBG(0x1, "[Id_w=%d, Id_r=%d]\n", ptIspRotParam_t->u32RotFrameCount & 0x1, ptIspRotParam_t->u32RotFrameCount & 0x1);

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
            if (ptIspRotParam_t->u32RotFrameCount & 0x1)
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

    return 0;
}

int HalIspRotDmaMiuReqParam(ISP_HAL_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_RDMA_REQ_NUM, 0x10);
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_RDMA_RREQ_CYCLE, 0x10);
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_WDMA_REQ_NUM, 0x20);
    ISP_REG_WM(ISP_HND(hnd)->isp_rot_cfg, ROT_REG_ROT_WDMA_WREQ_CYCLE, 0x10);

    return 0;
}

MS_BOOL HalIspRotEngineMode(IspRotationType_e eRotDirection)
{
    return (eRotDirection & (~eIspRotationType_Mirror)) != eIspRotationType_0;
}

u64 g_u64FrameClockTotalCosted;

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

    if (u16FrameWidth > 3840 || u16FrameHeight > 2160 || u16ParamMaxFps > 2000 || u16ParamSliceRatio > 2000 || u16ParamExtraEn > 1 || u16ParamClockRatioBeta > 2000)
    {
        CamOsPrintf("[%s] Param error...\n", __FUNCTION__);
        return 0;
    }
    ISP_HAL_DBG(0x2, "[%s] W=%d, H=%d, Fps=%d, SliceRatio=%d, ExtraEn=%d, ClockRatioBeta=%d, Type=%d\n", __FUNCTION__, u16FrameWidth, u16FrameHeight, u16ParamMaxFps, u16ParamSliceRatio, u16ParamExtraEn, u16ParamClockRatioBeta, ptIspRotParam_t->eRotType);

    if (_IspHalLogFlagEnabled(0x10))
        u16ParamExtraEn = 1;

    u16MiuRdCnt = (u16FrameWidth + 7) >> 3;

    if (_HalIspRotIsFlipType(ptIspRotParam_t->eRotType))
    {
        ptIspRotParam_t->u16RetWidth0 = ((u16MiuRdCnt + 31) >> 5) << 4;
        ptIspRotParam_t->u16RetPitch00 = ((u16MiuRdCnt + 31) >> 5) << 4;
        u32TotalBlockSize = (((u16MiuRdCnt + 31) >> 5) << 5) * u16FrameHeight * 8;
    }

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
            u16Width1 = u16MiuRdCnt >> 1;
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
            u16 u16BlockPitch00 = (u16Pitch00 + 7) >> 3;
            u16 u16BlockWidth0 = (u16Width0 + 7) >> 3;
            u16 u16BlockPitch01 = (u16Pitch01 + 7) >> 3;
            s16 s16BlockHeight0 = (u16Height_r - u16Width0 + 3) / 4;
            u32 u32Addr00Size;
            u32 u32Addr01Size;
            u32 u32BlockSize0;
            u16 u16Pitch10 = u16Width1 + u16Extra1;
            u16 u16Pitch11 = u16Width1 + u16Extra1;
            u16 u16BlockPitch10 = (u16Pitch10 + 7) >> 3;
            u16 u16BlockWidth1 = (u16Width1 + 7) >> 3;
            u16 u16BlockPitch11 = (u16Pitch11 + 7) >> 3;
            s16 s16BlockHeight1 = (u16Height_r - u16Width1 + 3) / 4;
            u32 u32Addr10Size;
            u32 u32Addr11Size;
            u32 u32BlockSize1;

            s16BlockHeight0 = (s16BlockHeight0 < 0) ? 0 : s16BlockHeight0;
            u32Addr00Size = u16BlockPitch00 * u16BlockPitch00 * 4096;
            u32Addr01Size = u16BlockPitch01 * s16BlockHeight0 * 2048;
            u32BlockSize0 = u32Addr00Size + u32Addr01Size;
            ISP_HAL_DBG(0x2, "[pitch00=%d, BlockPitch00=%d, BlockWidth0=%d, BlockPitch01=%d, BlockHeight0=%d, BlockSize0=%d]\n", u16Pitch00, u16BlockPitch00, u16BlockWidth0, u16BlockPitch01, s16BlockHeight0, u32BlockSize0);
            ISP_HAL_DBG(0x2, "[Addr00Size=%d, Addr01Size=%d\n", u32Addr00Size, u32Addr01Size);

            s16BlockHeight1 = (s16BlockHeight1 < 0) ? 0 : s16BlockHeight1;
            u32Addr10Size = u16BlockPitch10 * u16BlockPitch10 * 4096;
            u32Addr11Size = u16BlockPitch11 * s16BlockHeight1 * 2048;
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
                u16 u16BlockPitch00 = (u16Pitch00 + 7) >> 3;
                u16 u16BlockWidth0 = (u16MiuRdCnt + 7) >> 3;
                u16 u16BlockPitch01 = (u16Pitch01 + 7) >> 3;
                u16 u16BlockHeight00 = (((u16Height_r < u16MiuRdCnt) ? u16Height_r : u16MiuRdCnt) + 7) >> 3;
                s16 s16BlockHeight01 = (u16Height_r - u16MiuRdCnt + 3) / 4;
                u32 u32Addr00Size;
                u32 u32Addr01Size;
                u32 u32BlockSize0;

                s16BlockHeight01 = (s16BlockHeight01 < 0) ? 0 : s16BlockHeight01;
                u32Addr00Size = u16BlockPitch00 * u16BlockHeight00 * 4096;
                u32Addr01Size = u16BlockPitch01 * s16BlockHeight01 * 2048;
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

int HalIspMotionEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}

int HalIspMotionSetBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t *pu32WdmaAddrBase, ss_miu_addr_t *pu32RdmaAddrBase, MS_BOOL bRingEn)
{

    return 0;
}

int HalIspMotionWdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum)
{

    return 0;
}

int HalIspMotionWdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle)
{

    return 0;
}

int HalIspMotionRdmaMiuReqNum(ISP_HAL_HANDLE hnd, u8 u8ReqNum)
{

    return 0;
}

int HalIspMotionRdmaMiuReqCycle(ISP_HAL_HANDLE hnd, u8 u8ReqCycle)
{

    return 0;
}

u32 HalIspMotionCalRefBufSize(u32 nWidth, u32 nHeight)
{

    return 0;
}

int HalIspNeSetStatsBuf(ISP_HAL_HANDLE hnd, ss_miu_addr_t miu_addr)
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

int HalIspNeEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{

    return 0;
}

u32 HalIspWdrGetBigBufSize(void)
{
    return 0xA00;
}

u32 _HalIspWdrGetSmallLv2BufSize(void)
{
    return ISP_WDR_SMALL_REQ_NUM(ISP_WDR_LY2_WIDTH) * ISP_WDR_LY2_HEIGHT * 16;
}

u32 _HalIspWdrGetSmallLv3BufSize(void)
{
    u32 nRetReqSize_Ly3;

    nRetReqSize_Ly3 = ISP_WDR_SMALL_REQ_NUM(ISP_WDR_LY3_WIDTH) * ISP_WDR_LY3_HEIGHT * 16;

    return nRetReqSize_Ly3;
}

u32 HalIspWdrGetSmallBufSize(void)
{
    return _HalIspWdrGetSmallLv2BufSize() + _HalIspWdrGetSmallLv3BufSize();
}

void HalIspWdrSetBigBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    ISP_HAL_DBG(0x4, "[%s] Addr=0x%x\n", __FUNCTION__, u32Buffer);

    u32Addr = u32Buffer >> 4;
    ISP_REG_WM(handle->isp_wdr_big_sgw_cfg, SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr_big_sgw_cfg, SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    ISP_REG_WM(handle->isp_wdr_big_sgr_cfg, SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr_big_sgr_cfg, SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
}

void HalIspWdrSetSmallBaseAddr(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    ss_miu_addr_t u32Addr;

    ISP_HAL_DBG(0x4, "[%s] Addr=0x%x\n", __FUNCTION__, u32Buffer);

    u32Addr = u32Buffer >> 4;
    ISP_REG_WM(handle->isp_wdr_ly2_sgw_cfg, SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr_ly2_sgw_cfg, SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    ISP_REG_WM(handle->isp_wdr_ly2_sgr_cfg, SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr_ly2_sgr_cfg, SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));

    u32Addr = (u32Buffer + _HalIspWdrGetSmallLv2BufSize()) >> 4;
    ISP_REG_WM(handle->isp_wdr_ly3_sgw_cfg, SGDMAW_REG_WADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr_ly3_sgw_cfg, SGDMAW_REG_WADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
    ISP_REG_WM(handle->isp_wdr_ly3_sgr_cfg, SGDMAR_REG_RADDR0, u32Addr & 0xFFFF);
    ISP_REG_WM(handle->isp_wdr_ly3_sgr_cfg, SGDMAR_REG_RADDR0_1, ISP_ADDR_H_CLAMP(u32Addr));
}

void HalIspWdrSetMloadBuffer(ISP_HAL_HANDLE hnd, ss_miu_addr_t u32Buffer)
{
}

void ISP_WDRSetWdrGlobalSize(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height)
{
}

void HalIspWdrSetLocalSizeEX(ISP_HAL_HANDLE hnd, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
}

int HalIspWdrMultipleFrameEnable(ISP_HAL_HANDLE hnd, MS_BOOL bEnable)
{

    return 0;
}

int HalIspWdrTrigger1stFrame(ISP_HAL_HANDLE hnd)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_wdr0_cfg, WDR0_REG_WDR_FRAME_1ST_EN, 1);

    return 0;
}

int HalIspWdrSetWdmaConfig(ISP_HAL_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u16 u16Height = u16HeightM1 + 1;

    ISP_HAL_DBG(0x4, "[%s] Pipe=%d, Wm1=%d, Hm1=%d, En=%d---\n", __FUNCTION__, eWdrPipe, u16WidthM1, u16HeightM1, bEnable);

    if (u16WidthM1 == 0 && u16HeightM1 == 0)
        bEnable = 0;

    if (eWdrPipe == E_ISP_WDR_PIPE_LY2)
        ISP_WDR_SET_WDMA(handle->isp_wdr_ly2_sgw_cfg, 2, 0, ISP_WDR_SMALL_REQ_NUM(u16WidthM1 + 1), u16Height, bEnable);
    else if (eWdrPipe == E_ISP_WDR_PIPE_LY3)
        ISP_WDR_SET_WDMA(handle->isp_wdr_ly3_sgw_cfg, 1, 2, ISP_WDR_SMALL_REQ_NUM(u16WidthM1 + 1), u16Height, bEnable);
    else if (eWdrPipe == E_ISP_WDR_PIPE_BIG)
        ISP_WDR_SET_WDMA(handle->isp_wdr_big_sgw_cfg, 1, 3, ISP_WDR_BIG_REQ_NUM(u16WidthM1 + 1), u16Height, bEnable);

    return 0;
}

int HalIspWdrSetRdmaConfig(ISP_HAL_HANDLE hnd, u16 u16WidthM1, u16 u16HeightM1, IspWdrPipe_e eWdrPipe, MS_BOOL bEnable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u16 u16Height = u16HeightM1 + 1;

    ISP_HAL_DBG(0x4, "[%s] Pipe=%d, Wm1=%d, Hm1=%d, En=%d---\n", __FUNCTION__, eWdrPipe, u16WidthM1, u16HeightM1, bEnable);

    if (u16WidthM1 == 0 && u16HeightM1 == 0)
        bEnable = 0;

    if (eWdrPipe == E_ISP_WDR_PIPE_LY2)
    {
        ISP_WDR_SET_RDMA(handle->isp_wdr_ly2_sgr_cfg, 2, 0, ISP_WDR_SMALL_REQ_NUM(u16WidthM1 + 1), u16Height);
        ISP_REG_WM(handle->isp_wdr_ly2_sgr_cfg, SGDMAR_REG_RING_BUF_MODE, 0);
        ISP_REG_WM(handle->isp_wdr_ly2_sgr_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, bEnable);
        ISP_REG_WM(handle->isp_wdr_ly2_sgr_cfg, SGDMAR_REG_RDMA_EN, bEnable);
    }
    else if (eWdrPipe == E_ISP_WDR_PIPE_LY3)
    {
        ISP_WDR_SET_RDMA(handle->isp_wdr_ly3_sgr_cfg, 1, 2, ISP_WDR_SMALL_REQ_NUM(u16WidthM1 + 1), u16Height);
        ISP_REG_WM(handle->isp_wdr_ly3_sgr_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, bEnable);
        ISP_REG_WM(handle->isp_wdr_ly3_sgr_cfg, SGDMAR_REG_RDMA_EN, bEnable);
    }
    else if (eWdrPipe == E_ISP_WDR_PIPE_BIG)
    {
        ISP_WDR_SET_RDMA(handle->isp_wdr_big_sgr_cfg, 1, 3, ISP_WDR_BIG_REQ_NUM(u16WidthM1 + 1), u16Height);
        ISP_REG_WM(handle->isp_wdr_big_sgr_cfg, SGDMAR_REG_RADDR_FIFO_PUSH, bEnable);
        ISP_REG_WM(handle->isp_wdr_big_sgr_cfg, SGDMAR_REG_RDMA_EN, bEnable);
    }

    return 0;
}

void HalIspSaveDebugValue(ISP_HAL_HANDLE hnd, u16 value)
{
}

inline int HalIspWriteRegWithBankAddr(ss_miu_addr_t u32BankAddr, u16 u16Value)
{
    u32 ulCurAddr;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr) = u16Value;

    return 0;
}

inline u16 HalIspReadRegWithBankAddr(ss_miu_addr_t u32BankAddr)
{
    u32 ulCurAddr;
    u16 u16Value;

    ulCurAddr = (u32BankAddr & 0xFFFFFF) << 1;
    u16Value = *(volatile u16 *)(IspSysGetRegBase() + ulCurAddr);

    return u16Value;
}

unsigned int HalIspVifGetHdrChOffset(void)
{
    return 1;
}

unsigned int HalIspVifGetSensorMask(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32Vif0Bank;
    u32 u32VC0Addr, u32VC1Addr, u32VC2Addr, u32VC3Addr;
    unsigned int nCurVal = 0;
    unsigned int nEn = 1;
    unsigned int i;
    u32 nBaseAddrOffset;

    if (!hnd)
        return 0;

    nBaseAddrOffset = handle->nDevId ? 0x40000 : 0;
    for (i = 0; i < 3; i++)
    {
        if (i == 0)
            u32Vif0Bank = 0x130800 + nBaseAddrOffset;
        else if (i == 1)
            u32Vif0Bank = 0x130900 + nBaseAddrOffset;
        else
            u32Vif0Bank = 0x130A00 + nBaseAddrOffset;

        u32VC0Addr = u32Vif0Bank + 0x10;
        u32VC1Addr = u32Vif0Bank + 0x12;
        u32VC2Addr = u32Vif0Bank + 0x14;
        u32VC3Addr = u32Vif0Bank + 0x16;

        nCurVal |= (HalIspReadRegWithBankAddr(u32VC0Addr) & 0x8000) ? (nEn << (i * 4 + 0)) : 0;
        nCurVal |= (HalIspReadRegWithBankAddr(u32VC1Addr) & 0x8000) ? (nEn << (i * 4 + 1)) : 0;
        nCurVal |= (HalIspReadRegWithBankAddr(u32VC2Addr) & 0x1) ? (nEn << (i * 4 + 2)) : 0;
        nCurVal |= (HalIspReadRegWithBankAddr(u32VC3Addr) & 0x1) ? (nEn << (i * 4 + 3)) : 0;
    }

    return nCurVal;
}

MS_BOOL HalIspVifSensorMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff)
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

int HalIspVifVcMux2PipeSelect(ISP_HAL_HANDLE hnd, u32 nPipe, MS_BOOL bOnOff, u32 nFifoSel)
{
    int nVal;

    nVal = (bOnOff ? 0 : 0x4) | (nFifoSel & 0x3);
    if (nPipe == 0)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP0_AFF_SEL, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP0_VC_SEL, 0);
    }
    else if (nPipe == 1)
    {
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP1_AFF_SEL, nVal);
        ISP_REG_WM(ISP_HND(hnd)->isp1_cfg, ISP1_REG_SRCP1_VC_SEL, 0);
    }
    else
    {
        return -1;
    }

    return 0;
}

int HalIspVifVcMuxGetAfifoSelect(ISP_HAL_HANDLE hnd, u32 nPipe)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    int nVal = -1;

    if (nPipe == 0)
    {
        if (!(handle->isp1_cfg->reg_srcp0_aff_sel & 0x4))
            nVal = handle->isp1_cfg->reg_srcp0_aff_sel & 0x3;
    }
    else if (nPipe == 1)
    {
        if (!(handle->isp1_cfg->reg_srcp1_aff_sel & 0x4))
            nVal = handle->isp1_cfg->reg_srcp1_aff_sel & 0x3;
    }

    return nVal;
}

MS_BOOL HalIspGetRawIspIdle(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ((handle->isp0_cfg->reg_irq_final_status & 0x400) || (handle->isp0_cfg->reg_irq_raw_status & 0x400)) ? 1 : 0;
}

MS_BOOL HalIspGetInputMask(ISP_HAL_HANDLE hnd, u32 ch)
{
    MS_BOOL bCurVal = 0;

    if (ch == 0)
        bCurVal = ISP_HND(hnd)->isp0_cfg->reg_isp_p0_mask_status;
    else if (ch == 1)
        bCurVal = ISP_HND(hnd)->isp0_cfg->reg_isp_p1_mask_status;

    return bCurVal;
}

inline MS_BOOL HalIspInputMask(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff)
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

void HalIspInputMaskRegShadow(ISP_HAL_HANDLE hnd, u32 ch, MS_BOOL OnOff)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (ch == 0)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P0_MASK, OnOff ? 0 : 1);
    else if (ch == 1)
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_LOAD_REG_FOR_P1_MASK, OnOff ? 0 : 1);
}

IspCmdqIf_t *HalIspChangeCmdqIF(ISP_HAL_HANDLE *hnd, IspCmdqIf_t *pNew)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    IspCmdqIf_t *pOld = handle->pIspHalRegCmdQ;

    handle->pIspHalRegCmdQ = pNew;

    return pOld;
}

void HalIspClrCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32IspCmdqGroup0Event1 = 0;
    u32 u32IspCmdqGroup0Event2 = 0;
    u32 u32IspCmdqGroup1Event1 = 0;
    u32 u32IspCmdqGroup2Event1 = 0;

    if (u32Event & E_ISP_CMDQ_IRQ_IDLE)
        u32IspCmdqGroup1Event1 |= 0x0002;
    if (u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE)
        u32IspCmdqGroup1Event1 |= 0x0080;
    if (u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE)
        u32IspCmdqGroup0Event2 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT)
        ISP_HAL_CMDQ_EVENT_ERR(13138);
    if (u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE)
        u32IspCmdqGroup1Event1 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE)
        u32IspCmdqGroup0Event1 |= 0x0020;
    if (u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE)
        u32IspCmdqGroup0Event1 |= 0x8000;
    if (u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE)
        u32IspCmdqGroup0Event1 |= 0x4000;
    if (u32Event & E_ISP_CMDQ_IRQ_IDLE0)
        u32IspCmdqGroup2Event1 |= 0x0040;
    if (u32Event & E_ISP_CMDQ_IRQ_IR_WDMA_DONE)
        u32IspCmdqGroup0Event2 |= 0x0020;

    if (u32IspCmdqGroup0Event1)
    {
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR00, u32IspCmdqGroup0Event1);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR01, u32IspCmdqGroup0Event1 >> 8);
    }
    if (u32IspCmdqGroup0Event2)
    {
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR20, u32IspCmdqGroup0Event2);
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_CLR21, u32IspCmdqGroup0Event2 >> 8);
    }
    if (u32IspCmdqGroup1Event1)
    {
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_CLR00, u32IspCmdqGroup1Event1);
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_CLR01, u32IspCmdqGroup1Event1 >> 8);
    }
    if (u32IspCmdqGroup2Event1)
    {
        ISP_REG_WM(handle->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_CLR00, u32IspCmdqGroup2Event1);
        ISP_REG_WM(handle->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_CLR01, u32IspCmdqGroup2Event1 >> 8);
    }
}

void HalIspMaskCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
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

void HalIspForceCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, MS_BOOL bEn)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 u32IspCmdqGroup0Event1 = 0;
    u32 u32IspCmdqGroup0Event2 = 0;
    u32 u32IspCmdqGroup1Event1 = 0;
    u32 u32IspCmdqGroup1Event2 = 0;
    u32 u32IspCmdqGroup2Event1 = 0;

    if ((u32Event & E_ISP_CMDQ_IRQ_IDLE) && bEn)
        u32IspCmdqGroup1Event1 |= 0x0002;
    if ((u32Event & E_ISP_CMDQ_IRQ_OUTPUT_DONE) && bEn)
        u32IspCmdqGroup1Event1 |= 0x0080;
    if ((u32Event & E_ISP_CMDQ_IRQ_DMA420_DONE) && bEn)
        u32IspCmdqGroup0Event2 |= 0x8000;
    if ((u32Event & E_ISP_CMDQ_IRQ_DMA420_LINE_HIT) && bEn)
        ISP_HAL_CMDQ_EVENT_ERR(13423);
    if ((u32Event & E_ISP_CMDQ_IRQ_IDLE_RAW_STATE) && bEn)
        u32IspCmdqGroup1Event2 |= 0x1000;
    if ((u32Event & E_ISP_CMDQ_IRQ_MLOAD_DONE) && bEn)
        u32IspCmdqGroup1Event1 |= 0x8000;
    if ((u32Event & E_ISP_CMDQ_IRQ_WDMA1_DONE) && bEn)
        u32IspCmdqGroup0Event1 |= 0x0020;
    if ((u32Event & E_ISP_CMDQ_IRQ_RDMA1_DONE) && bEn)
        u32IspCmdqGroup0Event1 |= 0x8000;
    if ((u32Event & E_ISP_CMDQ_IRQ_RDMA0_DONE) && bEn)
        u32IspCmdqGroup0Event1 |= 0x4000;
    if ((u32Event & E_ISP_CMDQ_IRQ_IDLE0) && bEn)
        u32IspCmdqGroup2Event1 |= 0x0040;
    if ((u32Event & E_ISP_CMDQ_IRQ_IDLE0_RAW) && bEn)
        u32IspCmdqGroup2Event1 |= 0x0800;
    if ((u32Event & E_ISP_CMDQ_IRQ_IR_WDMA_DONE) && bEn)
        u32IspCmdqGroup0Event2 |= 0x0020;

    if (u32Event & (E_ISP_CMDQ_IRQ_WDMA1_DONE | E_ISP_CMDQ_IRQ_RDMA1_DONE | E_ISP_CMDQ_IRQ_RDMA0_DONE))
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE, u32IspCmdqGroup0Event1);
    if (u32Event & (E_ISP_CMDQ_IRQ_DMA420_DONE | E_ISP_CMDQ_IRQ_DMA420_LINE_HIT | E_ISP_CMDQ_IRQ_IR_WDMA_DONE))
        ISP_REG_WM(handle->isp0_cfg, ISP0_REG_G0_CMDQ_IRQ_FORCE2, u32IspCmdqGroup0Event2);
    if (u32Event & (E_ISP_CMDQ_IRQ_IDLE | E_ISP_CMDQ_IRQ_OUTPUT_DONE | E_ISP_CMDQ_IRQ_MLOAD_DONE))
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE, u32IspCmdqGroup1Event1);
    if (u32Event & E_ISP_CMDQ_IRQ_IDLE_RAW_STATE)
        ISP_REG_WM(handle->isp1_cfg, ISP1_REG_G1_CMDQ_IRQ_FORCE2, u32IspCmdqGroup1Event2);
    if (u32Event & (E_ISP_CMDQ_IRQ_IDLE0 | E_ISP_CMDQ_IRQ_IDLE0_RAW))
        ISP_REG_WM(handle->isp2_cfg, ISP2_REG_G2_CMDQ_IRQ_FORCE, u32IspCmdqGroup2Event1);
}

void HalIspPollCmdqIrq(ISP_HAL_HANDLE hnd, u32 u32Event, u32 u32PollTime)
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

void HalIspGetMaskCmdqIrq(ISP_HAL_HANDLE hnd, u16 *pu16Mask0, u16 *pu16Mask1)
{
    *pu16Mask0 = 0;
    *pu16Mask1 = 0;
}

u32 HalIspGetCmdqBuffSizePerFrame(void)
{
    return 0x9600;
}

int HalIspGetIpCmdsqTrigBusId(u32 nDevId, ISP_HAL_HANDLE hnd, u32 u32Event)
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

int HalIspSetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 nFenceID)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);
    u16 nPreFenceID = HalIspGetRdmaFenceID(hnd, id);

    ISP_REG_WM(dma, SGDMAR_REG_RDUMMY, nFenceID);

    return nPreFenceID;
}

u16 HalIspGetRdmaFenceID(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Infinity6c_reg_sgdmar *dma = _HalIspSgdmarBase(hnd, id);

    if (dma)
        return dma->reg_rdummy;

    return 0;
}

int HalIspSetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id, u16 nFenceID)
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

u16 HalIspGetDebugFenceID(ISP_HAL_HANDLE hnd, u16 id)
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

void HalIspPollCmdqRegValue(ISP_HAL_HANDLE hnd, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime)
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

inline MS_BOOL HalIspIsHwPreRotSupported(void)
{
    return 1;
}

int HalIspIsHwPost3DNR(void)
{
    return 1;
}

int HalIspHwStatisticsMemSize(void)
{
    return sizeof(HalIspStaticMem_t) + 64;
}

void HalIspHwStatisticsBuffAddrAssign(ISP_HAL_HANDLE hnd, void *pVirtAddr, ss_miu_addr_t u32PhysAddr)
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

inline unsigned int HalIspHwStatisticsGetSizeHisto(void)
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

void *HalIspHwStatisticsGetBuffInfoAE(ISP_HAL_HANDLE hnd, unsigned int nAeIndex)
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

void *HalIspHwStatisticsGetBuffInfoAWB(ISP_HAL_HANDLE hnd, unsigned int nAwbIndex)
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

void *HalIspHwStatisticsGetBuffInfoHisto(ISP_HAL_HANDLE hnd, unsigned int nHistoIndex)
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

void *HalIspHwStatisticsGetBuffInfoAF(ISP_HAL_HANDLE hnd, unsigned int nAfIndex)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    return handle->ptHwStatisticsIpMemLayout->af;
}

void *HalIspHwStatisticsGetBuffInfoRgbir(ISP_HAL_HANDLE hnd, unsigned int nIndex)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    if (!handle || !handle->ptHwStatisticsIpMemLayout)
        return NULL;

    return handle->ptHwStatisticsIpMemLayout->rgbir;
}

void *HalIspHwStatisticsGetBuffInfoNE(ISP_HAL_HANDLE hnd, unsigned int nNeIndex)
{
    return NULL;
}

inline unsigned int HalIspHwStatisticsGetOffsetAE(unsigned int nAeIndex)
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

int HalIspAwbStatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel, RECT_t *ptAwbCrop)
{
    HalIspAwbSourceSelect(hnd, eAwbSrcSel);

    *ptAwbCrop = ptIspInOutAttr->tAwbWinCrop;

    return 0;
}

int HalIspHistoStatisticSrcConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, ISP_HISTO_WIN *ptHistoWin, int idx)
{
    HalIspHistoSourceSelect(hnd, eHistoSrcSel);

    ptHistoWin->u2Stawin_x_offset = ptIspInOutAttr->tAeWinCrop.x;
    ptHistoWin->u2Stawin_x_size = ptIspInOutAttr->tAeWinCrop.w;
    ptHistoWin->u2Stawin_y_offset = ptIspInOutAttr->tAeWinCrop.y;
    ptHistoWin->u2Stawin_y_size = ptIspInOutAttr->tAeWinCrop.h;

    return 0;
}

void HalIsp3AStatisticConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr, RECT_t *ptAeCrop, RECT_t *ptAwbCrop, u32 *pu32HistoInWidth, u32 *pu32HistoInHeight, u32 *pu32AfInWidth, u32 *pu32AfInHeight)
{
    ISP_AE_SOURCE_SELECT_e eAeSrcSel;
    ISP_AWB_SOURCE_SELECT_e eAwbSrcSel;
    ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel;
    ISP_AF_SOURCE_SELECT_e eAfSrcSel;
    HalIspAeSetIntBlockRowNum(hnd, 29);

    eAeSrcSel = (ISP_AE_SOURCE_SELECT_e)ptIspInOutAttr->u8AeSource;
    eAwbSrcSel = (ISP_AWB_SOURCE_SELECT_e)ptIspInOutAttr->u8AwbSource;
    eHistoSrcSel = (ISP_HISTO_SOURCE_SELECT_e)ptIspInOutAttr->u8HistoSource;
    eAfSrcSel = (ISP_AF_SOURCE_SELECT_e)ptIspInOutAttr->u8AfSource;
    HalIspAeSourceSelect(hnd, eAeSrcSel);
    HalIspAwbSourceSelect(hnd, eAwbSrcSel);
    HalIspHistoSourceSelect(hnd, eHistoSrcSel);
    HalIspAfSourceSelect(hnd, eAfSrcSel);
    switch (eAeSrcSel)
    {
    case E_AE_SOURCE_FROM_P0_OBC_BF_HDR:
    case E_AE_SOURCE_FROM_P0_WBG_BF_HDR:
    case E_AE_SOURCE_FROM_P1_OBC_BF_HDR:
    case E_AE_SOURCE_FROM_P1_WBG_BF_HDR:
    case E_AE_SOURCE_RDMA_OUT:
        if (ptIspInOutAttr->tAeWinCropMax.w == 0 && ptIspInOutAttr->tAeWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAeWinCropMax.x = 0;
            ptIspInOutAttr->tAeWinCropMax.y = 0;
            ptIspInOutAttr->tAeWinCropMax.w = ptIspInOutAttr->tCrop.w;
            ptIspInOutAttr->tAeWinCropMax.h = ptIspInOutAttr->tCrop.h;
            ptIspInOutAttr->tAeWinCrop = ptIspInOutAttr->tAeWinCropMax;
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
            ptIspInOutAttr->tAeWinCrop = ptIspInOutAttr->tAeWinCropMax;
        }
        break;
    }
    *ptAeCrop = ptIspInOutAttr->tAeWinCrop;
    switch (eAwbSrcSel)
    {
    case E_AWB_SOURCE_P0_OBC_BF_HDR:
    case E_AWB_SOURCE_P1_OBC_BF_HDR:
    case E_AWB_SOURCE_RDMA_OUT:
        if (ptIspInOutAttr->tAwbWinCropMax.w == 0 && ptIspInOutAttr->tAwbWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->tCrop.w;
            ptIspInOutAttr->tAwbWinCropMax.h = ptIspInOutAttr->tCrop.h;
            ptIspInOutAttr->tAwbWinCrop = ptIspInOutAttr->tAwbWinCropMax;
        }
        break;
    case E_AWB_SOURCE_P0_ALSC_AF_HDR:
        if (ptIspInOutAttr->tAwbWinCropMax.w == 0 && ptIspInOutAttr->tAwbWinCropMax.h == 0)
        {
            ptIspInOutAttr->tAwbWinCropMax.x = 0;
            ptIspInOutAttr->tAwbWinCropMax.y = 0;
            ptIspInOutAttr->tAwbWinCropMax.w = ptIspInOutAttr->u16IQWidth;
            ptIspInOutAttr->tAwbWinCropMax.h = ptIspInOutAttr->u16IQHeight;
            ptIspInOutAttr->tAwbWinCrop = ptIspInOutAttr->tAwbWinCropMax;
        }
        break;
    default:
        break;
    }
    *ptAwbCrop = ptIspInOutAttr->tAwbWinCrop;
    switch (eHistoSrcSel)
    {
    case E_HISTO_SOURCE_FROM_P0_OBC_BF_HDR:
    case E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR:
    case E_HISTO_SOURCE_FROM_P1_OBC_BF_HDR:
    case E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR:
    case E_HISTO_SOURCE_RDMA_OUT:
        *pu32HistoInWidth = ptIspInOutAttr->tCrop.w;
        *pu32HistoInHeight = ptIspInOutAttr->tCrop.h;
        break;
    case E_HISTO_SOURCE_FROM_P0_ALSC_AF_HDR:
    case E_HISTO_SOURCE_FROM_P0_WBG_AF_HDR:
        *pu32HistoInWidth = ptIspInOutAttr->u16IQWidth;
        *pu32HistoInHeight = ptIspInOutAttr->u16IQHeight;
        break;
    }
    switch (eAfSrcSel)
    {
    case E_AF_SOURCE_BF_3DNR:
    case E_AF_SOURCE_FROM_P0_OBC_BF_HDR:
    case E_AF_SOURCE_FROM_P0_WBG_BF_HDR:
    case E_AF_SOURCE_FROM_P1_OBC_BF_HDR:
    case E_AF_SOURCE_FROM_P1_WBG_BF_HDR:
    case E_AF_SOURCE_RDMA_OUT:
        *pu32AfInWidth = ptIspInOutAttr->tCrop.w;
        *pu32AfInHeight = ptIspInOutAttr->tCrop.h;
        break;
    case E_AF_SOURCE_FROM_P0_ALSC_AF_HDR:
    case E_AF_SOURCE_FROM_P0_WBG_AF_HDR:
        *pu32AfInWidth = ptIspInOutAttr->u16IQWidth;
        *pu32AfInHeight = ptIspInOutAttr->u16IQHeight;
        break;
    default:
        break;
    }
}

static IspAfFilterAttr_t g_stAfFilterAttrInit = {0x25, 0, 0x225, 0x3AC0, 0xC40, 0, 0x3FF, 0, 0x3FF, 0x13, 0, 0x213, 0x3E80, 0xEC0, 0, 0x3FF, 0, 0x3FF, 1, 0x25, 0, 0x225, 0x640, 0x700, 1, 0x20, 0, 0x220, 0x2A40, 0, 1, 0x13, 0, 0x213, 0x3240, 0x900, 1, 0x11, 0, 0x211, 0x36C0, 0x780};

int HalIspAfFilterAttrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfFilterAttr_t *pAfFilterAttr = &ptIspInOutAttr->tAfFilterAttr;
    if (pAfFilterAttr->iir1_a0 == 0 && pAfFilterAttr->iir1_a1 == 0 && pAfFilterAttr->iir1_a2 == 0)
        memcpy(pAfFilterAttr, &g_stAfFilterAttrInit, sizeof(IspAfFilterAttr_t));
    return HalIspAfSetFilterAttr(hnd, pAfFilterAttr);
}

static IspAfFilterSq_t g_stAfFilterSqInit = {0, 0x3FF, 1, 0, 0, 0, 0, 0, {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6}, {0, 0x20, 0x120, 0x320, 0x480, 0x620, 0x800, 0xC80, 0xF20, 0x11FF, 0x187F, 0x1C1F, 0x1FFF}, {6, 7, 7, 6, 6, 6, 7, 6, 6, 7, 6, 6}, {0, 0x20, 0x120, 0x320, 0x480, 0x620, 0x800, 0xC80, 0xF20, 0x11FF, 0x187F, 0x1C1F, 0x1FFF}};

int HalIspAfFilterSqConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfFilterSq_t *pAfFilterSq = &ptIspInOutAttr->tAfFilterSq;
    if (pAfFilterSq->u8AFTbl1X[0] == 0 && pAfFilterSq->u8AFTbl1X[1] == 0 && pAfFilterSq->u8AFTbl1X[2] == 0)
        memcpy(pAfFilterSq, &g_stAfFilterSqInit, sizeof(IspAfFilterSq_t));
    return HalIspAfSetFilterSq(hnd, pAfFilterSq);
}

int HalIspAfBnrConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_BNR_EN, ptIspInOutAttr->tAfBNR.bnr_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AF_NR_FILTER_STR, ptIspInOutAttr->tAfBNR.filter_str);

    return 0;
}

int HalIspAfYParamConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfYParam_t *pAfYParam = &ptIspInOutAttr->tAfYParam;
    if (pAfYParam->r == 0 && pAfYParam->g == 0 && pAfYParam->b == 0)
    {
        pAfYParam->r = 76;
        pAfYParam->g = 75;
        pAfYParam->b = 29;
    }
    return HalIspAfSetYParam(hnd, pAfYParam->r, pAfYParam->g, pAfYParam->b);
}

int HalIspAfPreFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_EN, ptIspInOutAttr->tAfPreFilter.iir1_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_COR, ptIspInOutAttr->tAfPreFilter.iir1_cor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_HOR, ptIspInOutAttr->tAfPreFilter.iir1_hor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_VERT, ptIspInOutAttr->tAfPreFilter.iir1_vert);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_CENT, ptIspInOutAttr->tAfPreFilter.iir1_cent);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFH_S, ptIspInOutAttr->tAfPreFilter.iir1_div);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_EN, ptIspInOutAttr->tAfPreFilter.iir2_en);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_COR, ptIspInOutAttr->tAfPreFilter.iir2_cor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_HOR, ptIspInOutAttr->tAfPreFilter.iir2_hor);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_VERT, ptIspInOutAttr->tAfPreFilter.iir2_vert);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_CENT, ptIspInOutAttr->tAfPreFilter.iir2_cent);
    ISP_REG_WM(ISP_HND(hnd)->isp_af1_cfg, AF1_REG_AF_PFL_S, ptIspInOutAttr->tAfPreFilter.iir2_div);

    return 0;
}

static IspAfFirFilter_t g_stAfFirFilterInit = {0x3F, 2, 0x3F};

int HalIspAfFirFilterConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfFirFilter_t *pAfFirFilter = &ptIspInOutAttr->tAfFirFilter;

    if (pAfFirFilter->fir_b0 == 0 && pAfFirFilter->fir_b1 == 0 && pAfFirFilter->fir_b2 == 0)
        *pAfFirFilter = g_stAfFirFilterInit;

    return HalIspAfSetFirFilter(hnd, pAfFirFilter);
}

static IspAfYMap_t g_stAfYMapInit = {0, {4, 4, 4, 4, 6, 7, 8, 9}, {0, 0x48, 0x87, 0xB7, 0xDE, 0x154, 0x1F5, 0x2D2, 0x3FF}, 0, 0};

int HalIspAfYMapConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfYMap_t *pAfYMap = &ptIspInOutAttr->tAfYMap;
    if (pAfYMap->ymap_y[0] == 0 && pAfYMap->ymap_y[1] == 0 && pAfYMap->ymap_y[2] == 0 && pAfYMap->ymap_y[3] == 0 && pAfYMap->ymap_y[4] == 0)
        memcpy(pAfYMap, &g_stAfYMapInit, sizeof(IspAfYMap_t));
    return HalIspAfSetYMap(hnd, pAfYMap);
}

static IspAfLdg_t g_stAfLdgInit = {0, 0, 0, 0, {0, 0x12C, 0x3FF, 0x3FF, 0x3FF, 0x3FF}, {0xFF, 0xFF, 0x28, 0x28, 0x28, 0x28}, {0, 0x12C, 0x3FF, 0x3FF, 0x3FF, 0x3FF}, {0xFF, 0xFF, 0x28, 0x28, 0x28, 0x28}};

int HalIspAfLdgConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    IspAfLdg_t *pAfLdg = &ptIspInOutAttr->tAfLdg;
    if (pAfLdg->iir_curve_y[0] == 0 && pAfLdg->iir_curve_y[1] == 0 && pAfLdg->iir_curve_y[2] == 0 && pAfLdg->iir_curve_y[3] == 0 && pAfLdg->iir_curve_y[4] == 0)
        memcpy(pAfLdg, &g_stAfLdgInit, sizeof(IspAfLdg_t));
    return HalIspAfSetLdg(hnd, pAfLdg);
}

int HalIspAfPeakModeConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    return HalIspAfSetPeakMode(hnd, &ptIspInOutAttr->tAfPeakMode);
}

int HalIspAfGModeConfig(ISP_HAL_HANDLE hnd, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_REG_WM(ISP_HND(hnd)->isp_af0_cfg, AF_REG_AFGMODE_EN, ptIspInOutAttr->tAfGMode.gmode_en);

    return 0;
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
    MS_BOOL bSupport = 1;
    u16 u16OtpFuncChk;
    u16 u16Otp1FuncChk;

    u16OtpFuncChk = HalIspReadRegWithBankAddr(0x101FE0);
    u16Otp1FuncChk = HalIspReadRegWithBankAddr(0x101FE2);

    if ((u16OtpFuncChk & 0xC) == 0xC && (u16Otp1FuncChk & 0x4000))
        bSupport = (u32Width > 3299) ? 0 : 1;

    return bSupport;
}

MS_BOOL HalIspCheckHdrCapability(void)
{
    return 1;
}

MS_BOOL HalIspCheckRotationCapability(IspRotationType_e eRotDirection)
{
    return eRotDirection < 8;
}

MS_BOOL HalIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth)
{
    *nLimitWidth = 0xF00;
    return InWidth < 0xF01;
}

u16 HalIspGetVpeCmdqFenceId(void)
{
    u32 u32Addr = 0x1120F0;
    u16 u16Value;

    u16Value = HalIspReadRegWithBankAddr(u32Addr);

    return u16Value;
}

u8 HalIspRotGetMiuReqNum(void)
{

    return 0;
}

void HalIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    if (HalIspReadDramId() == 1)
    {
        if (nWidth == 1280 && nHeight == 720)
        {
            *pMiuReqThrd = 40;
            *pMiuReqMax = 40;
        }
        else
        {
            *pMiuReqThrd = 64;
            *pMiuReqMax = 64;
        }
    }
    else
    {
        *pMiuReqThrd = 32;
        *pMiuReqMax = 32;
    }
}

void HalIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    if (HalIspReadDramId() == 1)
    {
        *pMiuReqThrd = 30;
        *pMiuReqMax = 64;
    }
    else
    {
        *pMiuReqThrd = 16;
        *pMiuReqMax = 32;
    }
}

u8 HalIspMotionRdmaGetMiuReqNum(void)
{
    HalIspReadDramId();
    return 64;
}

int HalIspInit(u32 nDevId, ISP_HAL_HANDLE *p_handle)
{
    IspHalHandle_t *handle;

    handle = (IspHalHandle_t *)CamOsMemAlloc(sizeof(IspHalHandle_t));
    if (!handle)
        return 0;

    handle->isp0_cfg = (volatile Infinity6c_reg_isp0 *)(IspSysGetRegBase() + 0x260400);
    handle->isp1_cfg = (volatile Infinity6c_reg_isp1 *)(IspSysGetRegBase() + 0x260600);
    handle->isp2_cfg = (volatile Infinity6c_reg_isp2 *)(IspSysGetRegBase() + 0x260800);
    handle->isp_vif0_cfg = (volatile Infinity6c_reg_isp_vif *)(IspSysGetRegBase() + 0x261000);
    handle->isp_vif1_cfg = (volatile Infinity6c_reg_isp_vif *)(IspSysGetRegBase() + 0x261200);
    handle->isp_vif2_cfg = (volatile Infinity6c_reg_isp_vif *)(IspSysGetRegBase() + 0x261400);
    handle->isp_xvr_cfg = (volatile Infinity6c_reg_isp_xvr *)(IspSysGetRegBase() + 0x261800);
    handle->mload_cfg = (volatile Infinity6c_reg_isp_mload *)(IspSysGetRegBase() + 0x261A00);
    handle->isp_rot_cfg = (volatile Infinity6c_reg_isp_rot *)(IspSysGetRegBase() + 0x262000);
    handle->isp_decomp_cfg = (volatile Infinity6c_reg_isp_decomp *)(IspSysGetRegBase() + 0x262200);
    handle->isp_gain0_cfg = (volatile Infinity6c_reg_isp_gain0 *)(IspSysGetRegBase() + 0x262400);
    handle->isp_gain1_cfg = (volatile Infinity6c_reg_isp_gain1 *)(IspSysGetRegBase() + 0x262600);
    handle->isp_fpn_cfg = (volatile Infinity6c_reg_isp_fpn *)(IspSysGetRegBase() + 0x262800);
    handle->isp_dpc_cfg = (volatile Infinity6c_reg_isp_dpc *)(IspSysGetRegBase() + 0x262C00);
    handle->isp_ct_spk_cfg = (volatile Infinity6c_reg_isp_ct_spk *)(IspSysGetRegBase() + 0x262E00);
    handle->isp_rgbir_cfg = (volatile Infinity6c_reg_isp_rgbir *)(IspSysGetRegBase() + 0x263000);
    handle->isp_lsc_cfg = (volatile Infinity6c_reg_isp_lsc *)(IspSysGetRegBase() + 0x263200);
    handle->isp_af0_cfg = (volatile Infinity6c_reg_isp_af *)(IspSysGetRegBase() + 0x263400);
    handle->isp_sta_cfg = (volatile Infinity6c_reg_isp_sta *)(IspSysGetRegBase() + 0x263600);
    handle->isp_af1_cfg = (volatile Infinity6c_reg_isp_af1 *)(IspSysGetRegBase() + 0x263800);
    handle->isp_alsc_cfg = (volatile Infinity6c_reg_isp_alsc *)(IspSysGetRegBase() + 0x263A00);
    handle->isp_hdr_cfg = (volatile Infinity6c_reg_isp_hdr *)(IspSysGetRegBase() + 0x263C00);
    handle->isp_hdr1_cfg = (volatile Infinity6c_reg_isp_hdr1 *)(IspSysGetRegBase() + 0x263E00);
    handle->isp_log_cfg = (volatile Infinity6c_reg_isp_log *)(IspSysGetRegBase() + 0x264000);
    handle->isp_wdr0_cfg = (volatile Infinity6c_reg_isp_wdr0 *)(IspSysGetRegBase() + 0x264200);
    handle->isp_wdr1_cfg = (volatile Infinity6c_reg_isp_wdr1 *)(IspSysGetRegBase() + 0x264400);
    handle->isp_wdr2_cfg = (volatile Infinity6c_reg_isp_wdr2 *)(IspSysGetRegBase() + 0x264600);
    handle->isp_ci_cfg = (volatile Infinity6c_reg_isp_ci *)(IspSysGetRegBase() + 0x264A00);
    handle->isp_3dnr0_cfg = (volatile Infinity6c_reg_isp_3dnr00 *)(IspSysGetRegBase() + 0x265000);
    handle->isp_3dnr1_cfg = (volatile Infinity6c_reg_isp_3dnr01 *)(IspSysGetRegBase() + 0x265200);
    handle->isp_3dnr2_cfg = (volatile Infinity6c_reg_isp_3dnr02 *)(IspSysGetRegBase() + 0x265400);
    handle->isp_3dnr3_cfg = (volatile Infinity6c_reg_isp_3dnr03 *)(IspSysGetRegBase() + 0x265600);
    handle->isp_3ndr_sgr_ref_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x265800);
    handle->isp_3ndr_sgr_hist_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x265880);
    handle->isp_3ndr_sggrpr_cfg = (volatile Infinity6c_reg_sgdma_grpr *)(IspSysGetRegBase() + 0x265A00);
    handle->isp_3ndr_sgw_ref_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x265C00);
    handle->isp_3ndr_sgw_hist_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x265C80);
    handle->isp_3ndr_sggrpw_cfg = (volatile Infinity6c_reg_sgdma_grpw *)(IspSysGetRegBase() + 0x265E00);
    handle->isp_mlnr0_cfg = (volatile Infinity6c_reg_isp_mlnr0 *)(IspSysGetRegBase() + 0x266000);
    handle->isp_mlnr1_cfg = (volatile Infinity6c_reg_isp_mlnr1 *)(IspSysGetRegBase() + 0x266200);
    handle->isp_yee00_cfg = (volatile Infinity6c_reg_isp_yee00 *)(IspSysGetRegBase() + 0x266600);
    handle->isp_yee01_cfg = (volatile Infinity6c_reg_isp_yee01 *)(IspSysGetRegBase() + 0x266800);
    handle->isp_yee02_cfg = (volatile Infinity6c_reg_isp_yee02 *)(IspSysGetRegBase() + 0x266A00);
    handle->isp_pxl0_cfg = (volatile Infinity6c_reg_isp_pxl0 *)(IspSysGetRegBase() + 0x267000);
    handle->isp_pxl1_cfg = (volatile Infinity6c_reg_isp_pxl1 *)(IspSysGetRegBase() + 0x267200);
    handle->isp_shp_cfg = (volatile Infinity6c_reg_isp_shp *)(IspSysGetRegBase() + 0x267400);
    handle->isp_ee_cfg = (volatile Infinity6c_reg_isp_ee *)(IspSysGetRegBase() + 0x267800);
    handle->isp_xnr_cfg = (volatile Infinity6c_reg_isp_xnr_pfc *)(IspSysGetRegBase() + 0x267A00);
    handle->isp_yuv_cfg = (volatile Infinity6c_reg_isp_yuv *)(IspSysGetRegBase() + 0x267C00);
    handle->isp_yee10_cfg = (volatile Infinity6c_reg_isp_yee10 *)(IspSysGetRegBase() + 0x268800);
    handle->isp_yee11_cfg = (volatile Infinity6c_reg_isp_yee11 *)(IspSysGetRegBase() + 0x268A00);
    handle->isp_yee12_cfg = (volatile Infinity6c_reg_isp_yee12 *)(IspSysGetRegBase() + 0x268C00);
    handle->sggrpw420_cfg = (volatile Infinity6c_reg_sgdma_grpw *)(IspSysGetRegBase() + 0x269A00);
    handle->sgw420_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x269C00);
    handle->sgw420_u_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x269C80);
    handle->sgw420_v_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x269D00);
    handle->dmaw420_cfg = (volatile Infinity6c_reg_sc_linux *)(IspSysGetRegBase() + 0x269E00);
    handle->dmaw_sggrpw0_cfg = (volatile Infinity6c_reg_sgdma_grpw *)(IspSysGetRegBase() + 0x26A180);
    handle->dmaw_sggrpw1_cfg = (volatile Infinity6c_reg_sgdma_grpw *)(IspSysGetRegBase() + 0x26A380);
    handle->dmaw0_cfg = (volatile Infinity6c_reg_isp_dmagw *)(IspSysGetRegBase() + 0x26A000);
    handle->dmaw1_cfg = (volatile Infinity6c_reg_isp_dmagw *)(IspSysGetRegBase() + 0x26A040);
    handle->dmaw2_cfg = (volatile Infinity6c_reg_isp_dmagw *)(IspSysGetRegBase() + 0x26A200);
    handle->dmaw3_cfg = (volatile Infinity6c_reg_isp_dmagw *)(IspSysGetRegBase() + 0x26A240);
    handle->dma_fbc0_cfg = (volatile Infinity6c_reg_isp_dmag_fbc *)(IspSysGetRegBase() + 0x26A140);
    handle->isp_fbcd0_cfg = (volatile Infinity6c_reg_isp_fbcd *)(IspSysGetRegBase() + 0x26A800);
    handle->isp_fbcd1_cfg = (volatile Infinity6c_reg_isp_fbcd *)(IspSysGetRegBase() + 0x26AA00);
    handle->sgw0_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26B000);
    handle->sgw1_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26B080);
    handle->sgw2_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26B200);
    handle->sgw3_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26B280);
    handle->isp_patgen_p0_cfg = (volatile Infinity6c_reg_isp_patgen *)(IspSysGetRegBase() + 0x26C800);
    handle->isp_patgen_r0_cfg = (volatile Infinity6c_reg_isp_patgen *)(IspSysGetRegBase() + 0x26C840);
    handle->isp_patgen_p1_cfg = (volatile Infinity6c_reg_isp_patgen *)(IspSysGetRegBase() + 0x26C880);
    handle->isp_patgen_r1_cfg = (volatile Infinity6c_reg_isp_patgen *)(IspSysGetRegBase() + 0x26C8C0);
    handle->isp_patgen_p2_cfg = (volatile Infinity6c_reg_isp_patgen *)(IspSysGetRegBase() + 0x26C900);
    handle->dmar_sggrpr0_cfg = (volatile Infinity6c_reg_sgdma_grpr *)(IspSysGetRegBase() + 0x26CB80);
    handle->dmar0_cfg = (volatile Infinity6c_reg_isp_dmagr *)(IspSysGetRegBase() + 0x26CA00);
    handle->dmar1_cfg = (volatile Infinity6c_reg_isp_dmagr *)(IspSysGetRegBase() + 0x26CA40);
    handle->dma_fbd0_cfg = (volatile Infinity6c_reg_isp_dmag_fbd *)(IspSysGetRegBase() + 0x26CB00);
    handle->sgr0_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26CC00);
    handle->sgr1_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26CC80);
    handle->isp_tnr_dsc_enc0_cfg = (volatile Infinity6c_reg_dsc_enc0 *)(IspSysGetRegBase() + 0x26D800);
    handle->isp_tnr_dsc_enc1_cfg = (volatile Infinity6c_reg_dsc_enc1 *)(IspSysGetRegBase() + 0x26DA00);
    handle->isp_tnr_dsc_dec0_cfg = (volatile Infinity6c_reg_dsc_dec0 *)(IspSysGetRegBase() + 0x26DC00);
    handle->isp_tnr_dsc_dec1_cfg = (volatile Infinity6c_reg_dsc_dec1 *)(IspSysGetRegBase() + 0x26DE00);
    handle->isp_wdr_ly2_sgw_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26E000);
    handle->isp_wdr_ly3_sgw_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26E080);
    handle->isp_wdr_big_sgw_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26E100);
    handle->isp_wdr_sggrpw_cfg = (volatile Infinity6c_reg_sgdma_grpw *)(IspSysGetRegBase() + 0x26E200);
    handle->isp_wdr_ly2_sgr_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26E400);
    handle->isp_wdr_ly3_sgr_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26E480);
    handle->isp_wdr_big_sgr_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26E500);
    handle->isp_wdr_sggrpr_cfg = (volatile Infinity6c_reg_sgdma_grpr *)(IspSysGetRegBase() + 0x26E600);
    handle->isp_tnr_cfg = (volatile Infinity6c_reg_isp_tnr *)(IspSysGetRegBase() + 0x26EA00);
    handle->isp_tnr_sgw_cfg = (volatile Infinity6c_reg_sgdmaw *)(IspSysGetRegBase() + 0x26E800);
    handle->isp_tnr_sggrpw_cfg = (volatile Infinity6c_reg_sgdma_grpw *)(IspSysGetRegBase() + 0x26EA00);
    handle->isp_tnr_sgr_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26EC00);
    handle->isp_tnr_sggrpr_cfg = (volatile Infinity6c_reg_sgdma_grpr *)(IspSysGetRegBase() + 0x26EE00);
    handle->isp_ldc_cfg = (volatile Infinity6c_reg_isp_ldc *)(IspSysGetRegBase() + 0x26F000);
    handle->isp_ldc_sggrpr_cfg = (volatile Infinity6c_reg_sgdma_grpr *)(IspSysGetRegBase() + 0x26F200);
    handle->isp_ldc_sgr_cfg = (volatile Infinity6c_reg_sgdmar *)(IspSysGetRegBase() + 0x26F400);

    ISP_HAL_LOG("IspSysGetRegBase = 0x%lX\n", (unsigned long)IspSysGetRegBase());
    ISP_HAL_LOG("isp0_cfg base = 0x%lX\n", (unsigned long)handle->isp0_cfg);
    ISP_HAL_LOG("dma_fbd0_cfg base = 0x%lX\n", (unsigned long)handle->dma_fbd0_cfg);

    handle->pIspHalRegCmdQ = NULL;
    handle->nDevId = nDevId;
    handle->ptHwStatisticsIpMemLayout = NULL;
    *p_handle = (ISP_HAL_HANDLE)handle;

    return 0;
}

int HalIspDeinit(ISP_HAL_HANDLE hnd)
{
    CamOsMemRelease(hnd);

    return 0;
}

int HalIspShowInfo(ISP_HAL_HANDLE hnd, char *sBuf, unsigned int nStrLen)
{
    int val;
    char *msg;
    char *sStr = sBuf;
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    int iFilled = 0;

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "PIPE0 ACK TIE:\t %d\n", handle->isp0_cfg->reg_isp_icp_ack_tie1);

    switch (handle->dma_fbc0_cfg->reg_isp_sensor0_format)
    {
    case 1:
        val = 10;
        break;
    case 2:
        val = 16;
        break;
    case 3:
        val = 12;
        break;
    default:
        val = 8;
        break;
    }
    if (handle->isp0_cfg->reg_isp_sensor_rgb_in)
        msg = "RGB";
    else
        msg = "YUV422";
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "PixelFmt: %s%d", msg, val);

    if (handle->isp0_cfg->reg_isp_sensor_rgb_in)
    {
        switch (handle->isp0_cfg->reg_isp_sensor_array)
        {
        case 1:
            msg = "GR";
            break;
        case 2:
            msg = "GB";
            break;
        case 3:
            msg = "BG";
            break;
        default:
            msg = "RG";
            break;
        }
        iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, " BayerID:%s\n", msg);
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "P0 HS:%d HF:%d\t\n", handle->isp0_cfg->reg_p0h_rawstore_mode, handle->isp0_cfg->reg_p0h_rawfetch_mode);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "P1 HS:%d HF:%d\t\n", handle->isp0_cfg->reg_p1h_rawstore_mode, handle->isp0_cfg->reg_p1h_rawfetch_mode);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "P2 HS:%d, P3 HS:%d, P4 HS:%d, P5 HS:%d, P6 HS:%d, P7 HS:%d\t\n", handle->isp0_cfg->reg_p2h_rawstore_mode, handle->isp0_cfg->reg_p3h_rawstore_mode, handle->isp0_cfg->reg_p4h_rawstore_mode, handle->isp0_cfg->reg_p5h_rawstore_mode, handle->isp0_cfg->reg_p6h_rawstore_mode, handle->isp0_cfg->reg_p7h_rawstore_mode);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Output Line Cnt: %d\n", HalIspGetDbgOutLineCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Output Pixel Cnt: %d\n", HalIspGetDbgOutPixelCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Input Line Cnt: %d\n", HalIspGetDbgInputLineCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Input Pixel Cnt: %d\n", HalIspGetDbgInputPixelCnt(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "SCL ACK: %d\n", HalIspGetDbgSclAck(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "DNR/ROT Addr: %d/%x\n", HalIspGetDbg3dnrRingIndex(hnd), HalIspGetDbgRotBaseAddr(hnd));
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "Misc_Done: 0x%0x\n", HalIspGetDbgMiscDone(hnd));
    if (iFilled >= nStrLen)
        iFilled = nStrLen - 1;
    sStr[iFilled] = '\0';

    return iFilled;
}

void HalIspDumpReg(u16 BankNo)
{
    ss_miu_addr_t addr;
    ss_miu_addr_t stLoffset = 0;
    char as8LBuf[128];
    char as8TokenBuf[8];
    u32 start = BankNo << 8;
    u32 len = 0x100;

    for (addr = start; addr < start + len; addr += 2)
    {
        if ((addr & 0xFF) == 0)
            ISP_HAL_LOG("BANK x%04X :\n", addr >> 8);
        if ((addr & 0xF) == 0)
        {
            CamOsSnprintf(as8TokenBuf, sizeof(as8TokenBuf), "%02X:", (addr & 0xFF) >> 1);
            strcpy(as8LBuf, as8TokenBuf);
            stLoffset = strlen(as8TokenBuf);
        }
        CamOsSnprintf(as8TokenBuf, sizeof(as8TokenBuf), " %04X", *(volatile u16 *)(IspSysGetRegBase() + (addr << 1)));
        strcpy(as8LBuf + stLoffset, as8TokenBuf);
        stLoffset += strlen(as8TokenBuf);
        if ((addr & 0xF) == 0xE)
            ISP_HAL_LOG("%s\n", as8LBuf);
    }
    ISP_HAL_LOG("Dump End\n");
}
