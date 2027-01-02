#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>
#include "MsTypes.h"
#include "camlog.h"
#include "dbg_id.h"
#include "drv_ms_ispcfg.h"
#include "drv_ms_rwcfg.h"
#include "hal_kernel_isp.h"
#include "hal_ms_isp.h"
#include "iq_offset.h"
#include "iq_reg_map.h"
#include "isp_ioctl.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "mdrv_isp_io_st.h"
#include "msiomap.h"
#include "version_info.h"

#define ISP_DEV "/dev/isp"
#define IOCTL_ISP_UPDATE_CCM_COEFF _IO('I', 0x3)
#define IOCTL_ISP_UPDATE_AE_DGAIN _IO('I', 0x8)
#define IOCTL_ISP_FIFO_MASK _IO('I', 0x9)
#define AT_MOST(val, max) ((val) > (max) ? (max) : (val))

extern unsigned int phyAddr;

ISP_VERSION_INFO

/* Size in bytes of one element of a parameter. */
static int cfg_size(int type)
{
	switch (type) {
	case 0:
	case 7:
	case 13:
		return 1;
	case 1:
	case 2:
	case 8:
	case 9:
	case 14:
	case 15:
		return 2;
	default:
		return 0;
	}
}

static int bank_base(isp_handle_t *handle, int bank, u16 **base)
{
	switch (bank) {
	case 0:
		*base = (u16 *)handle->isp0_cfg;
		break;
	case 1:
		*base = (u16 *)handle->isp1_cfg;
		break;
	case 2:
		*base = (u16 *)handle->isp2_cfg;
		break;
	case 3:
		*base = (u16 *)handle->isp3_cfg;
		break;
	case 4:
		*base = (u16 *)handle->isp4_cfg;
		break;
	case 5:
		*base = (u16 *)handle->isp5_cfg;
		break;
	case 6:
		*base = (u16 *)handle->isp6_cfg;
		break;
	case 7:
		*base = (u16 *)handle->isp7_cfg;
		break;
	case 8:
		*base = (u16 *)handle->isp8_cfg;
		break;
	case 9:
		*base = (u16 *)handle->isp9_cfg;
		break;
	case 0xff:
		return -1;
	}
	return 0;
}

/* Tables that pack two bytes into a register. */
static bool tag_byte_pair(u32 tag)
{
	return tag == DBG_IQ_DPC_NEI_DELTA_SFT_X || tag == DBG_IQ_DPC_NEI_DELTA_GAIN ||
	       (tag >= DBG_IQ_LSC_R_GAIN_TABLE && tag <= DBG_IQ_LSC_B_GAIN_TABLE) ||
	       tag == DBG_IQ_DPC_LIGHT_TH_ADD || tag == DBG_IQ_DPC_DARK_TH_ADD ||
	       (tag >= DBG_IQ_MCNR_DNRLUT_Y && tag <= DBG_IQ_MCNR_LUMALUT_C) || tag == DBG_IQ_NLM_LUMA_ADAP_GAIN_LUT;
}

/* Tables that pack four 4-bit values into a register. */
static bool tag_nibbles(u32 tag)
{
	return tag == DBG_IQ_DPC_SORT_LUMTBL_X || tag == DBG_IQ_BDNR_LUM_TABLE ||
	       (tag >= DBG_IQ_BSNR_TABLE_R && tag <= DBG_IQ_BSNR_TABLE_B) || tag == DBG_IQ_RGBIR_OFT_RATIO_BY_Y || tag == DBG_IQ_BDNR_TABLEY;
}

static void write_masked(volatile u16 *dst, u16 val, int mask)
{
	int j;

	for (j = 0; j < 16; j++) {
		if ((mask & ((2 << j) - 1)) >> j)
			break;
		val <<= 1;
	}
	*dst = (*dst | mask) & ~(~val & mask);
}

void WriteRegs_GE(isp_handle_t *handle, u8 *src, u32 tag)
{
	static u16 GEEnable;
	static u16 DiffStep;
	static u16 TempOffset;
	u16 LastSrc[1] = { 0 };
	iq_cfg_info info;
	int bank, offset, mask, size, i;
	u16 src16 = 0;
	u16 *dst = NULL;

	cfg_getcfg_info_byenum(tag, 0, &info);
	bank = Regmap[tag].bank;
	offset = Regmap[tag].offset;
	mask = Regmap[tag].mask;
	size = cfg_size(info.type);

	if (tag == DBG_IQ_GE_EN) {
		GEEnable = *src;
	} else if (tag == DBG_IQ_GE_DIFF_TH) {
		size = 2;
		mask = 0xffff;
		GEEnable |= *src << 4;
		LastSrc[0] = GEEnable;
	} else if (tag == DBG_IQ_GE_DIFF_STEP) {
		DiffStep = *src;
		TempOffset = offset;
	} else if (tag == DBG_IQ_GE_DIFF_STEP2) {
		size = 2;
		mask = 0xffff;
		offset = TempOffset;
		DiffStep |= *src << 8;
		LastSrc[0] = DiffStep;
	}

	if (bank_base(handle, bank, &dst))
		return;
	if (dst)
		dst += offset;

	for (i = 0; i < info.col;) {
		if (tag_byte_pair(tag)) {
			src16 = src[i] | src[i + 1] << 8;
			*dst = src16;
			i += 2;
		} else if (tag_nibbles(tag)) {
			src16 = src[i] | src[i + 1] << 4 | src[i + 2] << 8 | src[i + 3] << 12;
			*dst = src16;
			i += 4;
		} else {
			if (size == 1)
				src16 = src[i];
			else if (size == 2)
				src16 = tag == DBG_IQ_GE_DIFF_TH || tag == DBG_IQ_GE_DIFF_STEP2 ? LastSrc[i] :
												  ((u16 *)src)[i];
			write_masked(dst, src16, mask);
			i++;
		}
		dst += 2;
	}
}

void WriteRegs_GEV2(isp_handle_t *handle, u8 *src, u32 tag)
{
	static u16 MergeTHStr;
	u16 LastSrc[1] = { 0 };
	iq_cfg_info info;
	int bank, offset, mask, size, i;
	u16 *dst = NULL;

	cfg_getcfg_info_byenum(tag, 0, &info);
	bank = Regmap[tag].bank;
	offset = Regmap[tag].offset;
	mask = Regmap[tag].mask;
	size = cfg_size(info.type);

	if (tag == DBG_IQ_ANTICT_TH) {
		MergeTHStr = *src;
	} else if (tag == DBG_IQ_ANTICT_SFT) {
		size = 2;
		mask = 0xffff;
		MergeTHStr |= *src << 8;
		LastSrc[0] = MergeTHStr;
	}

	if (bank_base(handle, bank, &dst))
		return;
	dst += offset;

	for (i = 0; i < info.col;) {
		if (tag_byte_pair(tag)) {
			*dst = src[i] | src[i + 1] << 8;
			i += 2;
		} else if (tag_nibbles(tag)) {
			*dst = src[i] | src[i + 1] << 4 | src[i + 2] << 8 | src[i + 3] << 12;
			i += 4;
		} else {
			write_masked(dst, size == 1 ? src[i] : LastSrc[i], mask);
			i++;
		}
		dst += 2;
	}
}

void WriteRegs(isp_handle_t *handle, u8 *src, u32 tag)
{
	iq_cfg_info info;
	int bank, offset, mask, size, i;
	u16 *dst = NULL;

	cfg_getcfg_info_byenum(tag, 0, &info);
	bank = Regmap[tag].bank;
	offset = Regmap[tag].offset;
	mask = Regmap[tag].mask;
	size = cfg_size(info.type);

	if (bank_base(handle, bank, &dst))
		return;
	dst += offset;

	for (i = 0; i < info.col;) {
		if (tag_byte_pair(tag)) {
			*dst = src[i] | src[i + 1] << 8;
			i += 2;
		} else if (tag_nibbles(tag)) {
			*dst = src[i] | src[i + 1] << 4 | src[i + 2] << 8 | src[i + 3] << 12;
			i += 4;
		} else {
			write_masked(dst, size == 1 ? src[i] : ((u16 *)src)[i], mask);
			i++;
		}
		dst += 2;
	}
}

void ShowRegs(intptr_t start, u32 size)
{
	intptr_t i;
	u32 *pstart;

	if (start == -1 || !size)
		return;
	ISP_LOG("\n#########################0x%08x################################\n", (u32)start);
	ISP_LOG("%-*s%-*s%-*s%-*s%-*s\n", 10, "ADDRESS", 14, "0x00", 14, "0x01", 14, "0x02", 14, "0x03");
	for (i = start; i < (intptr_t)(start + size * 4); i += 16) {
		pstart = (u32 *)i;
		ISP_LOG("%08x  %08x     ", (u32)(i - start) >> 2, pstart[0]);
		if (i + 1 < (intptr_t)(start + size * 4))
			ISP_LOG("%08x     ", pstart[1]);
		if ((u32)i + 2 < start + size * 4)
			ISP_LOG("%08x     ", pstart[2]);
		if ((u32)i + 3 < start + size * 4)
			ISP_LOG("%08x     ", pstart[3]);
		ISP_LOG("\n");
	}
}

int ISP_MloadEnable(isp_handle_t *handle, bool enable)
{
	handle->miu->reg_isp_miu2sram_en = enable;
	return 0;
}

int ISP_MloadWriteTrigger(isp_handle_t *handle)
{
	handle->miu->reg_isp_load_st_w1r = 1;
	return 0;
}

int ISP_MloadWrite(isp_handle_t *handle, ISP_MLOAD mload)
{
	int k;

	handle->miu->reg_isp_miu2sram_en = 1;
	handle->miu->reg_isp_load_sram_id = mload.uID;
	handle->miu->reg_isp_sram_rw = 1;
	handle->miu->reg_isp_load_st_addr = mload.u4SrcPhyAddr;
	handle->miu->reg_isp_load_st_addr_1 = (mload.u4SrcPhyAddr >> 16) != 0;
	handle->miu->reg_isp_load_amount = mload.u4LengthIn2Bytes;
	handle->miu->reg_isp_sram_st_addr = mload.u4DstAddrOffset;
	handle->miu->reg_isp_load_register_w1r = 1;
	for (k = 0; k < 32; k++)
		handle->miu->reg_isp_load_register_w1r = 0;
	handle->miu->reg_isp_load_st_w1r = 1;
	if (handle->miu->reg_isp_load_start_error)
		ISP_ERR("[%s] MenuLoad error\n", __FUNCTION__);
	return 0;
}

int ISP_MloadClearError(isp_handle_t *handle)
{
	handle->miu->reg_isp_load_sw_rst = 0;
	handle->miu->reg_isp_load_sw_rst = 1;
	handle->miu->reg_isp_load_start_error_clear_w1r = 1;
	return 0;
}

int ISP_MloadRead(isp_handle_t *handle, ISP_MLOAD mload, unsigned short *data)
{
	int k;

	handle->miu->reg_isp_miu2sram_en = 1;
	handle->miu->reg_isp_sram_read_id = mload.uID;
	handle->miu->reg_isp_sram_rw = 0;
	handle->miu->reg_isp_sram_rd_addr = mload.u4DstAddrOffset;
	handle->miu->reg_isp_sram_read_w1r = 1;
	for (k = 0; k < 32; k++)
		handle->miu->reg_isp_sram_read_w1r = 0;
	*data = handle->miu->reg_isp_sram_read_data;
	handle->miu->reg_isp_sram_rw = 1;
	return 0;
}

int ISP_MloadReadTable(isp_handle_t *handle, ISP_MLOAD_ID mload_id, unsigned short *table, unsigned int size_w)
{
	int i;
	int k;
	int table_size = size_w;

	handle->miu->reg_isp_miu2sram_en = 1;
	handle->miu->reg_isp_sram_rw = 0;
	for (i = 0; i < table_size; i++) {
		handle->miu->reg_isp_sram_read_id = mload_id;
		handle->miu->reg_isp_sram_rd_addr = i;
		handle->miu->reg_isp_sram_read_w1r = 1;
		for (k = 0; k < 32; k++)
			handle->miu->reg_isp_sram_read_w1r = 0;
		table[i] = handle->miu->reg_isp_sram_read_data;
	}
	handle->miu->reg_isp_sram_rw = 1;
	handle->miu->reg_isp_miu2sram_en = 0;
	return 0;
}

int ISP_MloadDone(isp_handle_t *handle)
{
	return handle->miu->reg_isp_load_done;
}

long isp_show_time(const char *function, long line)
{
	struct timeval tp;

	gettimeofday(&tp, NULL);
	return tp.tv_sec * 1000000 + tp.tv_usec;
}

int ISP_RDMAEnable(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_en = enable;
	return 0;
}

int ISP_RDMAisEnable(isp_handle_t *handle)
{
	return handle->dma_cfg->rdma_cfg.reg_isp_rdma_en;
}

int ISP_RDMAAuto(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_auto = enable;
	return 0;
}

int ISP_RDMAisAuto(isp_handle_t *handle)
{
	return handle->dma_cfg->rdma_cfg.reg_isp_rdma_auto;
}

int ISP_RDMASwTrig(isp_handle_t *handle)
{
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_trigger = 1;
	return 0;
}

int ISP_RDMASetHighPri(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_rreq_hpri_set = enable;
	return 0;
}

int ISP_RDMAReqThd(isp_handle_t *handle, int thd)
{
	if (thd > 6)
		thd = 7;
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_rreq_thrd = thd;
	return 0;
}

int ISP_RDMAReqHighPriThd(isp_handle_t *handle, int thd)
{
	if (thd > 14)
		thd = 15;
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_rreq_hpri = thd;
	return 0;
}

int ISP_RDMAReqBustNum(isp_handle_t *handle, int num)
{
	if (num > 14)
		num = 15;
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_rreq_max = num;
	return 0;
}

int ISP_RDMAReqBlank(isp_handle_t *handle, int blank)
{
	if (blank > 0x3e)
		blank = 0x3f;
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_tg_hblk = blank;
	return 0;
}

int ISP_RDMABaseAddr(isp_handle_t *handle, unsigned int addr)
{
	addr >>= 4;
	if (AT_MOST(addr, 0x7ffffff) != addr)
		return -1;
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_base_l = addr;
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_base_h = addr >> 16;
	return 0;
}

bool ISP_RDMAisBusy(isp_handle_t *handle)
{
	return handle->dma_cfg->rdma_cfg.reg_isp_rdma_eof_read;
}

int ISP_RDMAReset(isp_handle_t *handle)
{
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_rreq_rst = 1;
	handle->isp0_cfg->reg_dbgwr_swrst = 0;
	usleep(100);
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_rreq_rst = 0;
	handle->isp0_cfg->reg_dbgwr_swrst = 1;
	return 0;
}

int ISP_WDMAEnable(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_en = enable;
	return 0;
}

int ISP_WDMAisEnable(isp_handle_t *handle)
{
	return handle->dma_cfg->wdma_cfg.reg_isp_wdma_en;
}

int ISP_WDMAAuto(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_auto = enable;
	return 0;
}

int ISP_WDMAisAuto(isp_handle_t *handle)
{
	return handle->dma_cfg->wdma_cfg.reg_isp_wdma_auto;
}

int ISP_WDMASwTrig(isp_handle_t *handle)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_trigger_mode = 1;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_trigger = 1;
	return 0;
}

int ISP_WDMASetHighPri(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_wreq_hpri_set = enable;
	return 0;
}

int ISP_WDMAReqThd(isp_handle_t *handle, int thd)
{
	if (thd > 6)
		thd = 7;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_wreq_thrd = thd;
	return 0;
}

int ISP_WDMAReqHighPriThd(isp_handle_t *handle, int thd)
{
	if (thd > 14)
		thd = 15;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_wreq_hpri = thd;
	return 0;
}

int ISP_WDMAReqBustNum(isp_handle_t *handle, int num)
{
	if (num > 14)
		num = 15;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_wreq_max = num;
	return 0;
}

int ISP_WDMAAutoAlign(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_align_en = enable;
	return 0;
}

int ISP_WDMACheckLBFull(isp_handle_t *handle, bool *full)
{
	*full = handle->dma_cfg->wdma_cfg.reg_isp_wdma_lb_full_read;
	return 0;
}

int ISP_WDMAStatusClear(isp_handle_t *handle)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_height_en = 0;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_status_clr = 1;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_height_en = 1;
	return 0;
}

int ISP_WDMABaseAddr(isp_handle_t *handle, unsigned int addr)
{
	addr &= ~0x20000000;
	addr >>= 4;
	if (AT_MOST(addr, 0x7ffffff) != addr)
		return -1;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_base_l = addr;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_base_h = addr >> 16;
	return 0;
}

bool ISP_WDMAisBusy(isp_handle_t *handle)
{
	return handle->dma_cfg->wdma_cfg.reg_isp_wdma_eof_read;
}

int ISP_WDMADataPrecision(isp_handle_t *handle, ISP_DATAPRECISION prec)
{
	switch (prec) {
	case ISP_DATAPRECISION_8:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 0;
		return 0;
	case ISP_DATAPRECISION_10:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 1;
		return 0;
	case ISP_DATAPRECISION_12:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 3;
		return 0;
	case ISP_DATAPRECISION_16:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 2;
	}
	return 0;
}

int ISP_RingBuffEnable(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->rdma_cfg.reg_isp_dma_ring_buf_en = enable;
	return 0;
}

int ISP_RingBuffisEnable(isp_handle_t *handle)
{
	return handle->dma_cfg->rdma_cfg.reg_isp_dma_ring_buf_en;
}

int ISP_RingBuffSize(isp_handle_t *handle, int size)
{
	if (size > 14)
		size = 15;
	handle->dma_cfg->rdma_cfg.reg_isp_dma_ring_buf_sz = size;
	return 0;
}

int ISP_DMAClkForceActive(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->reg_mreq_always_active = enable;
	return 0;
}

int ISP_DMAClkForceOff(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->reg_mreq_force_off = enable;
	return 0;
}

int ISP_DMAClkWDMAMode(isp_handle_t *handle, bool enable)
{
	handle->dma_cfg->reg_mreq_wdma_mode = enable;
	return 0;
}

int ISP_RDMASetPitch(isp_handle_t *handle, DATA_PITCH pitch)
{
	SEN_DATATYPE type;

	switch (pitch) {
	case PITCH_16BITS:
		handle->dma_cfg->rdma_cfg.reg_isp_rdma_mode = 2;
		break;
	case PITCH_12BITS:
		handle->dma_cfg->rdma_cfg.reg_isp_rdma_mode = 3;
		break;
	case PITCH_10BITS:
		handle->dma_cfg->rdma_cfg.reg_isp_rdma_mode = 1;
		break;
	case PITCH_8BITS:
		handle->dma_cfg->rdma_cfg.reg_isp_rdma_mode = 0;
		break;
	default:
		return -1;
	}
	ISP_GetSenDataType(handle, &type);
	handle->dma_cfg->rdma_cfg.reg_isp_rdma_pitch = (handle->isp0_cfg->reg_isp_crop_width + 8) >> 3;
	return 0;
}

int ISP_WDMASetPitch(isp_handle_t *handle, DATA_PITCH pitch)
{
	int nomt;
	int denomt = 128;
	int width = handle->isp0_cfg->reg_isp_wdma_crop_width + 1;

	switch (pitch) {
	case PITCH_8BITS:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 0;
		nomt = 8;
		break;
	case PITCH_10BITS:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 1;
		nomt = 10;
		break;
	case PITCH_12BITS:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 3;
		nomt = 12;
		break;
	case PITCH_16BITS:
		handle->dma_cfg->wdma_cfg.reg_isp_wdma_mode = 2;
		nomt = 16;
		break;
	default:
		return -1;
	}
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_pitch =
		AT_MOST((u32)ceil((double)(width * nomt) / denomt), 0xfff);
	return 0;
}

int ISP_WDMAReset(isp_handle_t *handle)
{
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_wreq_rst = 1;
	handle->isp0_cfg->reg_dbgwr_swrst = 0;
	handle->dma_cfg->wdma_cfg.reg_isp_wdma_wreq_rst = 0;
	handle->isp0_cfg->reg_dbgwr_swrst = 1;
	return 0;
}

int ISP_IQ_CCM_Cfg(isp_handle_t *handle, ISP_CCM_CFG cfg)
{
	switch (cfg.eID) {
	case eCCM_RGB:
		printf("I3 isp does not support RGB CCM.\n");
		break;
	case eCCM_YUV:
		handle->isp0_cfg->reg_isp_r2y_cmc_en = cfg.bEnable;
		handle->isp0_cfg->reg_isp_r2y_y_sub_16_en = cfg.by_sub_16_en;
		handle->isp0_cfg->reg_isp_r2y_r_sub_16_en = cfg.br_sub_16_en;
		handle->isp0_cfg->reg_isp_r2y_b_sub_16_en = cfg.bb_sub_16_en;
		handle->isp0_cfg->reg_isp_r2y_y_add_16_post_en = cfg.by_add_16_post_en;
		handle->isp0_cfg->reg_isp_r2y_r_add_16_post_en = cfg.br_add_16_post_en;
		handle->isp0_cfg->reg_isp_r2y_b_add_16_post_en = cfg.bb_add_16_post_en;
		handle->isp0_cfg->reg_isp_r2y_cb_add_128_post_en = cfg.bcb_add_128_post_en;
		handle->isp0_cfg->reg_isp_r2y_cr_add_128_post_en = cfg.bcr_add_128_post_en;
		handle->isp0_cfg->reg_isp_r2y_rran = cfg.urran;
		handle->isp0_cfg->reg_isp_r2y_gran = cfg.ugran;
		handle->isp0_cfg->reg_isp_r2y_bran = cfg.ubran;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_SetCCMCfg(isp_handle_t *handle, ISP_CCM_CFG cfg)
{
	int i;
	volatile isp_ccm_coeff *coeff = NULL;
	isp_ioctl_ccm_coeff ctl;

	switch (cfg.eID) {
	case eCCM_RGB:
		printf("I3 isp does not support RGB CCM.\n");
		break;
	case eCCM_YUV:
		handle->isp0_cfg->reg_rgb2yuv_dith_en = cfg.bDitherEnable;
		handle->isp0_cfg->reg_isp_r2y_coeff_11 = 1;
		break;
	default:
		break;
	}
	if (handle->isp_dev) {
		for (i = 0; i < 9; i++)
			ctl.ccm[i] = cfg.i2CCM[i] & 0x1fff;
		ioctl(handle->isp_dev, IOCTL_ISP_UPDATE_CCM_COEFF, &ctl);
	} else {
		for (i = 0; i < 9; i++)
			coeff[i].val = cfg.i2CCM[i];
	}
	return 0;
}

int ISP_GetCCMCfg(isp_handle_t *handle, ISP_CCM_CFG *cfg)
{
	int i;
	volatile isp_ccm_coeff *coeff;
	u32 val;

	if (!cfg)
		return -1;
	coeff = (volatile isp_ccm_coeff *)((volatile u8 *)handle->isp0_cfg + 122);
	for (i = 0; i < 9; i++) {
		val = coeff[i].val;
		cfg->i2CCM[i] = val & 0x400 ? val | 0xf800 : val;
	}
	return 0;
}

int ISP_GammaCfg(isp_handle_t *handle, ISP_GAMMA_CFG cfg)
{
	switch (cfg.eID) {
	case eGAMMA_RGB_LC:
		printf("I3 isp does not support GAMMA_RGB_LC.\n");
		break;
	case eGAMMA_RAW_LC:
		handle->isp1_cfg->reg_gm12to10_max_data = cfg.u4BoundMax;
		handle->isp1_cfg->reg_gm12to10_en = cfg.bEnable;
		handle->isp1_cfg->reg_gm12to10_max_en = cfg.bLimitMax;
		break;
	case eGAMMA_CCM:
		handle->isp0_cfg->reg_gamma_c_dith_en = cfg.bDither;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_EdgeEnable(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_edge_enable = enable;
	return 0;
}

int _ISP_GetLineBufWidth(isp_handle_t *handle)
{
	volatile u16 *base = MsIoMapGetRiuBase(RIUBASE_DPHY_EFUSE);
	volatile u16 *base_mb;
	u16 ddr_sel;
	u16 res_sel;

	ddr_sel = (base[10] >> 10) & 3;
	res_sel = (base[8] >> 12) & 3;
	base_mb = (volatile u16 *)(phyAddr + 0x200800);
	if (base_mb[32] == 0xbabe && base_mb[34] == 0xdade) {
		printf("0x%X,0x%X\n", base_mb[32], base_mb[34]);
		return 4096;
	}
	printf("0x%X,0x%X\n", ddr_sel, res_sel);
	if (ddr_sel == 3 || ddr_sel == 0)
		return 4096;
	return res_sel == 1 ? 4096 : 1920;
}

int ISP_SetISPCrop(isp_handle_t *handle, ISP_CROP_WIN win)
{
	SEN_DATATYPE type;
	u32 MaxWidth = _ISP_GetLineBufWidth(handle);
	ISP_AEAWB_WIN strAEAWBWin;

	printf("[ISP]MaxWidth=%d\n", MaxWidth);
	ISP_GetSenDataType(handle, &type);
	if (type == SEN_DATATYPE_YUV) {
		if (!(win.width & 1))
			win.width -= 1;
		win.x_start &= 0xfffe;
	}
	handle->isp0_cfg->reg_isp_crop_start_x = AT_MOST(win.x_start, 0xfff);
	handle->isp0_cfg->reg_isp_crop_start_y = AT_MOST(win.y_start, 0xfff);
	handle->isp0_cfg->reg_isp_crop_width = AT_MOST(win.width, MaxWidth);
	handle->isp0_cfg->reg_isp_crop_high = AT_MOST(win.height, 0xfff);

	strAEAWBWin.u2BlkNum_x = 128;
	strAEAWBWin.u2BlkNum_y = 80;
	strAEAWBWin.u2BlkSize_x = (win.width + 1) / 128;
	strAEAWBWin.u2BlkSize_y = (win.height + 1) / 80;
	handle->ImgRect.x_start = win.x_start;
	handle->ImgRect.y_start = win.y_start;
	handle->ImgRect.width = win.width + 1;
	handle->ImgRect.height = win.height + 1;
	ISP_AE_SetWin(handle, strAEAWBWin);
	ISP_AE_SetIntBlockRowNum(handle, 77);
	ISP_AWB_SetWin(handle, handle->ImgRect, handle->AwbWin);
	return 0;
}

int ISP_GetISPCrop(isp_handle_t *handle, ISP_CROP_WIN *win)
{
	if (win) {
		win->x_start = handle->isp0_cfg->reg_isp_crop_start_x;
		win->y_start = handle->isp0_cfg->reg_isp_crop_start_y;
		win->width = handle->isp0_cfg->reg_isp_crop_width;
		win->height = handle->isp0_cfg->reg_isp_crop_high;
		return 0;
	}
	return -1;
}

int ISP_SetWDMACrop(isp_handle_t *handle, ISP_CROP_WIN win)
{
	SEN_DATATYPE type;

	ISP_GetSenDataType(handle, &type);
	if (type == SEN_DATATYPE_YUV) {
		if (!(win.width & 1))
			win.width -= 1;
		win.x_start &= 0xfffe;
	}
	handle->isp0_cfg->reg_isp_wdma_crop_start_x = AT_MOST(win.x_start, 0xfff);
	handle->isp0_cfg->reg_isp_wdma_crop_start_y = AT_MOST(win.y_start, 0xfff);
	handle->isp0_cfg->reg_isp_wdma_crop_width = AT_MOST(win.width, 0xffff);
	handle->isp0_cfg->reg_isp_wdma_crop_high = AT_MOST(win.height, 0xfff);
	return 0;
}

int ISP_GetWDMACrop(isp_handle_t *handle, ISP_CROP_WIN *win)
{
	if (win) {
		win->x_start = handle->isp0_cfg->reg_isp_wdma_crop_start_x;
		win->y_start = handle->isp0_cfg->reg_isp_wdma_crop_start_y;
		win->width = handle->isp0_cfg->reg_isp_wdma_crop_width;
		win->height = handle->isp0_cfg->reg_isp_wdma_crop_high;
		return 0;
	}
	return -1;
}

int ISP_ISPMasterEnable(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_master_mode = enable;
	return 0;
}

int ISP_SenClkPol(isp_handle_t *handle, CLK_POL pol)
{
	switch (pol) {
	case CLK_POL_POS:
		handle->isp0_cfg->reg_isp_clk_sensor_polarity = 0;
		break;
	case CLK_POL_NEG:
		handle->isp0_cfg->reg_isp_clk_sensor_polarity = 1;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_SenPCLKDelay(isp_handle_t *handle, int delay)
{
	if (delay > 2)
		delay = 3;
	handle->isp0_cfg->reg_isp_clk_sensor_delay = delay;
	return 0;
}

int ISP_SenHsyncPol(isp_handle_t *handle, CLK_POL pol)
{
	switch (pol) {
	case CLK_POL_POS:
		handle->isp0_cfg->reg_sensor_hsync_polarity = 1;
		break;
	case CLK_POL_NEG:
		handle->isp0_cfg->reg_sensor_hsync_polarity = 0;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_SenVsyncPol(isp_handle_t *handle, CLK_POL pol)
{
	switch (pol) {
	case CLK_POL_POS:
		handle->isp0_cfg->reg_sensor_vsync_polarity = 1;
		break;
	case CLK_POL_NEG:
		handle->isp0_cfg->reg_sensor_vsync_polarity = 0;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_GetSenHsyncPol(isp_handle_t *handle, CLK_POL *pol)
{
	if (handle->isp0_cfg->reg_sensor_vsync_polarity)
		*pol = CLK_POL_POS;
	if (!handle->isp0_cfg->reg_sensor_vsync_polarity)
		*pol = CLK_POL_NEG;
	return 0;
}

int ISP_GetSenVsyncPol(isp_handle_t *handle, CLK_POL *pol)
{
	if (handle->isp0_cfg->reg_sensor_vsync_polarity)
		*pol = CLK_POL_POS;
	if (!handle->isp0_cfg->reg_sensor_vsync_polarity)
		*pol = CLK_POL_NEG;
	return 0;
}

int ISP_SenDataType(isp_handle_t *handle, SEN_DATATYPE type)
{
	switch (type) {
	case SEN_DATATYPE_YUV:
		handle->isp0_cfg->reg_isp_sensor_rgb_in = 0;
		break;
	case SEN_DATATYPE_BAYER:
		handle->isp0_cfg->reg_isp_sensor_rgb_in = 1;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_GetSenDataType(isp_handle_t *handle, SEN_DATATYPE *type)
{
	*type = handle->isp0_cfg->reg_isp_sensor_rgb_in;
	return 0;
}

int ISP_SenDataPrecision(isp_handle_t *handle, ISP_DATAPRECISION fmt)
{
	handle->isp0_cfg->reg_isp_sensor_format = 2;
	return 0;
}

int ISP_GetSenDataPrecision(isp_handle_t *handle, ISP_DATAPRECISION *fmt)
{
	switch (handle->isp0_cfg->reg_isp_sensor_format) {
	case 1:
		*fmt = ISP_DATAPRECISION_10;
		break;
	case 2:
		*fmt = ISP_DATAPRECISION_16;
		break;
	case 3:
		*fmt = ISP_DATAPRECISION_12;
		break;
	default:
		*fmt = ISP_DATAPRECISION_8;
		break;
	}
	return 0;
}

int ISP_SenLeftShift(isp_handle_t *handle, SEN_LEFT_SHIFT left_shift)
{
	handle->isp0_cfg->reg_isp_sensor_format_left_sht = left_shift;
	return 0;
}

int ISP_SenFmtConv(isp_handle_t *handle, SEN_FMT_CONV_MODE method)
{
	u8 mode;

	switch (method) {
	case SEN_8TO12_7074:
	case SEN_10TO12_9098:
		mode = 0;
		break;
	case SEN_8TO12_7000:
	case SEN_10TO12_9000:
		mode = 1;
		break;
	case SEN_8TO12_114118:
	case SEN_10TO12_1121110:
		mode = 2;
		break;
	case SEN_8TO12_11400:
	case SEN_10TO12_11200:
		mode = 3;
		break;
	default:
		return -1;
	}
	handle->isp0_cfg->reg_isp_sensor_format_ext_mode = mode;
	return 0;
}

int ISP_SenBayerFmt(isp_handle_t *handle, SEN_BAYER bayer)
{
	switch (bayer) {
	case BAYER_RG:
		handle->isp0_cfg->reg_isp_sensor_array = 0;
		return 0;
	case BAYER_GR:
		handle->isp0_cfg->reg_isp_sensor_array = 1;
		return 0;
	case BAYER_BG:
		handle->isp0_cfg->reg_isp_sensor_array = 2;
		return 0;
	case BAYER_GB:
		handle->isp0_cfg->reg_isp_sensor_array = 3;
		return 0;
	default:
		return -1;
	}
}

int ISP_SenRGBIRFmt(isp_handle_t *handle, SEN_RGBIR RGBIR_ID)
{
	switch (RGBIR_ID) {
	case RGBIR_R0:
		handle->isp0_cfg->reg_isp_rgbir_format = 0;
		return 0;
	case RGBIR_G0:
		handle->isp0_cfg->reg_isp_rgbir_format = 1;
		return 0;
	case RGBIR_B0:
		handle->isp0_cfg->reg_isp_rgbir_format = 2;
		return 0;
	case RGBIR_G1:
		handle->isp0_cfg->reg_isp_rgbir_format = 3;
		return 0;
	case RGBIR_G2:
		handle->isp0_cfg->reg_isp_rgbir_format = 4;
		return 0;
	case RGBIR_I0:
		handle->isp0_cfg->reg_isp_rgbir_format = 5;
		return 0;
	case RGBIR_G3:
		handle->isp0_cfg->reg_isp_rgbir_format = 6;
		return 0;
	case RGBIR_I1:
		handle->isp0_cfg->reg_isp_rgbir_format = 7;
		return 0;
	default:
		return -1;
	}
}

int ISP_SenYCOrder(isp_handle_t *handle, SEN_YC_ORDER order)
{
	if (order == SEN_YCODR_CY) {
		handle->isp0_cfg->reg_isp_sensor_yuv_order = 0;
		return 0;
	}
	if (order == SEN_YCODR_YC) {
		handle->isp0_cfg->reg_isp_sensor_yuv_order = 1;
		return 0;
	}
	return -1;
}

int ISP_SenVsyncDly(isp_handle_t *handle, SEN_VSYNC_DLY delay)
{
	switch (delay) {
	case SEN_VSYNC_DLY_VF:
		handle->isp0_cfg->reg_isp_sensor_vs_dly = 0;
		return 0;
	case SEN_VSYNC_DLY_VR2:
		handle->isp0_cfg->reg_isp_sensor_vs_dly = 1;
		return 0;
	case SEN_VSYNC_DLY_VR1:
		handle->isp0_cfg->reg_isp_sensor_vs_dly = 2;
		return 0;
	case SEN_VSYNC_DLY_VR:
		handle->isp0_cfg->reg_isp_sensor_vs_dly = 3;
		return 0;
	default:
		return -1;
	}
}

int ISP_SenHsyncDly(isp_handle_t *handle, SEN_HSYNC_DLY delay)
{
	switch (delay) {
	case SEN_HSYNC_DLY_HR:
		handle->isp0_cfg->reg_isp_sensor_hs_dly = 0;
		break;
	case SEN_HSYNC_DLY_HF:
		handle->isp0_cfg->reg_isp_sensor_hs_dly = 1;
		break;
	default:
		break;
	}
	return 0;
}

int ISP_RMUXSrc(isp_handle_t *handle, ISP_RMUX src)
{
	if (src == ISP_RMUX_SIF) {
		handle->isp0_cfg->reg_isp_if_rmux_sel = 0;
		return 0;
	}
	if (src == ISP_RMUX_RDMA) {
		handle->isp0_cfg->reg_isp_if_rmux_sel = 1;
		return 0;
	}
	return -1;
}

int ISP_WMUXSrc(isp_handle_t *handle, ISP_WMUX src)
{
	switch (src) {
	case ISP_WMUX_SIF:
		handle->isp0_cfg->reg_isp_if_wmux_sel = 0;
		return 0;
	case ISP_WMUX_ISP:
		handle->isp0_cfg->reg_isp_if_wmux_sel = 1;
		return 0;
	case ISP_WMUX_ISPDS:
		handle->isp0_cfg->reg_isp_if_wmux_sel = 2;
		return 0;
	case ISP_WMUX_ISPSWAPYC:
		handle->isp0_cfg->reg_isp_if_wmux_sel = 3;
		return 0;
	case ISP_WMUX_VDOS:
		handle->isp0_cfg->reg_isp_if_wmux_sel = 4;
		return 0;
	default:
		return -1;
	}
}

int ISP_SIFReset(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_if_state_rst = enable;
	return 0;
}

int ISP_RVFSrc(isp_handle_t *handle, SIF_RVF rvf)
{
	if (rvf == SIF_MUX_RMUX) {
		handle->isp0_cfg->reg_isp_if_rvs_sel = 0;
		return 0;
	}
	if (rvf == SIF_MUX_SENSOR) {
		handle->isp0_cfg->reg_isp_if_rvs_sel = 1;
		return 0;
	}
	return -1;
}

int ISP_SensorBus(isp_handle_t *handle, SIF_BUS type)
{
	if (type == SIF_BUS_PARL)
		handle->isp0_cfg->reg_isp_if_src_sel = 0;
	else
		handle->isp0_cfg->reg_isp_if_src_sel = 1;
	return 0;
}

int ISP_GetSensorBus(isp_handle_t *handle, SIF_BUS *type)
{
	if (handle->isp0_cfg->reg_isp_if_src_sel == 0)
		*type = SIF_BUS_PARL;
	else
		*type = SIF_BUS_MIPI;
	return 0;
}

int ISP_HsyncPipeDelayYCmode(isp_handle_t *handle, int value)
{
	handle->isp0_cfg->reg_hs_pipe = value;
	return 0;
}

int ISP_HsyncPipeDelayYCmodeMask(isp_handle_t *handle, int value)
{
	handle->isp0_cfg->reg_s2p_hs_mask = value;
	return 0;
}

int ISP_ICPASync(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_icp_ack_tie1 = enable;
	return 0;
}

int ISP_IQ_Init_Cfg(isp_handle_t *handle)
{
	int i;
	int bitShift;
	u32 u4DefaultH[33] = {
		0xfd369736, 0xfd389734, 0xfd3a9732, 0xfd3c9730, 0xfc3f972e, 0xfd3f972d,
		0xfd42962b, 0xfd449629, 0xfd469627, 0xfd499525, 0xfd4b9424, 0xfd4d9422,
		0xfd509320, 0xfd52921f, 0xfe53921d, 0xfe55911c, 0xfe58901a, 0xfe5a8f19,
		0xff5c8e17, 0xff5f8c16, 0x00608b15, 0x00638a13, 0x01648912, 0x01678711,
		0x02688610, 0x026c840e, 0x036d830d, 0x046f810c, 0x0471800b, 0x05737e0a,
		0x06757c09, 0x07777a08, 0x07787908,
	};
	u32 u4DefaultV[33] = {
		0xfd369736, 0xfd389734, 0xfd3a9732, 0xfd3c9730, 0xfc3f972e, 0xfd3f972d,
		0xfd42962b, 0xfd449629, 0xfd469627, 0xfd499525, 0xfd4b9424, 0xfd4d9422,
		0xfd509320, 0xfd52921f, 0xfe53921d, 0xfe55911c, 0xfe58901a, 0xfe5a8f19,
		0xff5c8e17, 0xff5f8c16, 0x00608b15, 0x00638a13, 0x01648912, 0x01678711,
		0x02688610, 0x026c840e, 0x036d830d, 0x046f810c, 0x0471800b, 0x05737e0a,
		0x06757c09, 0x07777a08, 0x07787908,
	};

	handle->isp3_cfg->reg_coef_buf_sel_v = 0;
	for (i = 0; i < 33; i++) {
		handle->isp3_cfg->reg_coef_buf_wd_1 = u4DefaultH[i] >> 16;
		handle->isp3_cfg->reg_coef_buf_wd = u4DefaultH[i];
		handle->isp3_cfg->reg_coef_buf_adr = i;
		handle->isp3_cfg->reg_coef_buf_we = 1;
	}
	handle->isp3_cfg->reg_coef_buf_sel_v = 1;
	for (i = 0; i < 33; i++) {
		handle->isp3_cfg->reg_coef_buf_wd_1 = u4DefaultV[i] >> 16;
		handle->isp3_cfg->reg_coef_buf_wd = u4DefaultV[i];
		handle->isp3_cfg->reg_coef_buf_adr = i;
		handle->isp3_cfg->reg_coef_buf_we = 1;
	}
	handle->isp3_cfg->reg_coef_buf_re = 0;

	handle->isp0_cfg->reg_isp_r2y_cmc_en = 1;
	handle->isp0_cfg->reg_isp_r2y_y_sub_16_en = 0;
	handle->isp0_cfg->reg_isp_r2y_r_sub_16_en = 0;
	handle->isp0_cfg->reg_isp_r2y_b_sub_16_en = 0;
	handle->isp0_cfg->reg_isp_r2y_y_add_16_post_en = 0;
	handle->isp0_cfg->reg_isp_r2y_r_add_16_post_en = 0;
	handle->isp0_cfg->reg_isp_r2y_b_add_16_post_en = 0;
	handle->isp0_cfg->reg_isp_r2y_cb_add_128_post_en = 1;
	handle->isp0_cfg->reg_isp_r2y_cr_add_128_post_en = 1;
	handle->isp0_cfg->reg_isp_r2y_rran = 0;
	handle->isp0_cfg->reg_isp_r2y_gran = 0;
	handle->isp0_cfg->reg_isp_r2y_bran = 0;
	handle->isp0_cfg->reg_isp_r2y_coeff_11 = 0x200;
	handle->isp0_cfg->reg_isp_r2y_coeff_12 = 0x1e53;
	handle->isp0_cfg->reg_isp_r2y_coeff_13 = 0x1fad;
	handle->isp0_cfg->reg_isp_r2y_coeff_21 = 0x132;
	handle->isp0_cfg->reg_isp_r2y_coeff_22 = 0x259;
	handle->isp0_cfg->reg_isp_r2y_coeff_23 = 0x75;
	handle->isp0_cfg->reg_isp_r2y_coeff_31 = 0x1f53;
	handle->isp0_cfg->reg_isp_r2y_coeff_32 = 0x1ead;
	handle->isp0_cfg->reg_isp_r2y_coeff_33 = 0x200;
	switch (handle->sensor_bit) {
	case ISP_DATAPRECISION_8:
		bitShift = 8;
		break;
	case ISP_DATAPRECISION_10:
		bitShift = 6;
		break;
	case ISP_DATAPRECISION_12:
		bitShift = 4;
		break;
	default:
		bitShift = 0;
		break;
	}
	handle->isp9_cfg->reg_decomp_en = 0;
	handle->isp9_cfg->reg_decomp_r0_f0 = 0;
	handle->isp9_cfg->reg_decomp_r0_f1 = bitShift;
	handle->isp9_cfg->reg_decomp_r0_f2 = 0;
	handle->isp9_cfg->reg_decomp_r1_f0 = 0;
	handle->isp9_cfg->reg_decomp_r1_f1 = bitShift;
	handle->isp9_cfg->reg_decomp_r1_f2 = 0;
	handle->isp9_cfg->reg_decomp_r2_f0 = 0;
	handle->isp9_cfg->reg_decomp_r2_f1 = bitShift;
	handle->isp9_cfg->reg_decomp_r2_f2 = 0;
	handle->isp9_cfg->reg_decomp_r3_f0 = 0;
	handle->isp9_cfg->reg_decomp_r3_f1 = bitShift;
	handle->isp9_cfg->reg_decomp_r3_f2 = 0;
	handle->isp9_cfg->reg_decomp_range0 = 0;
	handle->isp9_cfg->reg_decomp_range1 = 0;
	handle->isp9_cfg->reg_decomp_range2 = 0;
	handle->isp0_cfg->reg_c_filter = 4;
	return 0;
}

int ISP_IQ_DECOMP_Cfg(isp_handle_t *handle, IQ_DECOMP_CFG cfg)
{
	int str = DBG_IQ_DECOMP_EN;
	int cnt = DBG_IQ_DECOMP_END - DBG_IQ_DECOMP_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_DECOMP_offset[i], str + i);
	return 0;
}

int ISP_IQ_HDR16to12_Cfg(isp_handle_t *handle, IQ_HDR16to12_CFG cfg)
{
	int str = DBG_IQ_HDR16to12_GAIN_EN;
	int cnt = DBG_IQ_HDR16to12_END - DBG_IQ_HDR16to12_GAIN_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_HDR16to12_offset[i], str + i);
	handle->isp9_cfg->reg_hdr_16to12_curve_x_13 = 10;
	handle->isp9_cfg->reg_hdr_16to12_curve_x_14 = 11;
	handle->isp9_cfg->reg_hdr_16to12_curve_x_15 = 12;
	handle->isp9_cfg->reg_hdr_16to12_curve_x_16 = 13;
	handle->isp9_cfg->reg_hdr_16to12_curve_x_17 = 14;
	handle->isp9_cfg->reg_hdr_16to12_curve_x_18 = 14;
	handle->isp9_cfg->reg_hdr_16to12_curve_x_19 = 14;
	return 0;
}

int ISP_IQ_FPN_Cfg(isp_handle_t *handle, IQ_FPN_CFG cfg)
{
	int str = DBG_IQ_FPN_EN;
	int cnt = DBG_IQ_FPN_END - DBG_IQ_FPN_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_FPN_offset[i], str + i);
	return 0;
}

int ISP_IQ_SDC_Cfg(isp_handle_t *handle, IQ_SDC_CFG cfg)
{
	WriteRegs(handle, cfg.data, DBG_IQ_SDC_EN);
	WriteRegs(handle, cfg.data + 2, DBG_IQ_SDC_EN + 1);
	return 0;
}

int ISP_IQ_DPC_Cfg(isp_handle_t *handle, IQ_DPC_CFG cfg)
{
	int str = DBG_IQ_DPC_EN;
	int cnt = DBG_IQ_DPC_END - DBG_IQ_DPC_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_DPC_offset[i], str + i);
	return 0;
}

int ISP_IQ_GE_Cfg(isp_handle_t *handle, IQ_GE_CFG cfg)
{
	int str = DBG_IQ_GE_EN;
	int cnt = DBG_IQ_GE_END - DBG_IQ_GE_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs_GE(handle, cfg.data + iq_GE_offset[i], str + i);
	return 0;
}

int ISP_IQ_ANTICT_Cfg(isp_handle_t *handle, IQ_ANTICT_CFG cfg)
{
	WriteRegs_GEV2(handle, cfg.data, DBG_IQ_ANTICT_EN);
	WriteRegs_GEV2(handle, cfg.data + 2, DBG_IQ_ANTICT_TH);
	WriteRegs_GEV2(handle, cfg.data + 4, DBG_IQ_ANTICT_SFT);
	return 0;
}

int ISP_IQ_RGBIR_Cfg(isp_handle_t *handle, IQ_RGBIR_CFG cfg)
{
	int str = DBG_IQ_RGBIR_EN;
	int cnt = DBG_IQ_RGBIR_END - DBG_IQ_RGBIR_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_RGBIR_offset[i], str + i);
	return 0;
}

int ISP_IQ_OBC_Cfg(isp_handle_t *handle, IQ_OBC_CFG cfg)
{
	int str = DBG_IQ_OBC_EN;
	int cnt = DBG_IQ_OBC_END - DBG_IQ_OBC_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_OBC_offset[i], str + i);
	return 0;
}

int ISP_IQ_GAMA_C2A_ISP_Cfg(isp_handle_t *handle, IQ_GAMA_C2A_ISP_CFG cfg)
{
	int str = DBG_IQ_GAMA_C2A_ISP_EN;
	int cnt = DBG_IQ_GAMA_C2A_ISP_END - DBG_IQ_GAMA_C2A_ISP_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_GAMA_C2A_ISP_offset[i], str + i);
	return 0;
}

int ISP_IQ_LSC_Cfg(isp_handle_t *handle, IQ_LSC_CFG cfg)
{
	int str = DBG_IQ_LSC_EN;
	int cnt = DBG_IQ_LSC_END - DBG_IQ_LSC_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_LSC_offset[i], str + i);
	return 0;
}

int ISP_IQ_ALSC_Cfg(isp_handle_t *handle, IQ_ALSC_CFG cfg)
{
	int str = DBG_IQ_ALSC_EN;
	int cnt = DBG_IQ_ALSC_END - DBG_IQ_ALSC_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_ALSC_offset[i], str + i);
	handle->isp3_cfg->reg_alsc_gtbl_width_m1 = 0x3c;
	handle->isp3_cfg->reg_alsc_gtbl_height_m1 = 0x44;
	handle->isp3_cfg->reg_alsc_gtbl_pitch = 0x3d;
	return 0;
}

int ISP_IQ_BDNR_Cfg(isp_handle_t *handle, IQ_BDNR_CFG cfg)
{
	int str = DBG_IQ_BDNR_EN;
	int cnt = DBG_IQ_BDNR_END - DBG_IQ_BDNR_EN;
	int i;
	u32 isp_flag;

	isp_flag = isp_ioctl_get_isp_flag();
	if (!isp_flag)
		cfg.data[0] = 0;
	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_BDNR_offset[i], str + i);
	handle->isp3_cfg->reg_dnr_fb_pitch_in_tile = (handle->isp0_cfg->reg_isp_crop_width + 191) / 192;
	handle->isp3_cfg->reg_dnr_ofrm_sel = 1;
	return 0;
}

int ISP_IQ_SpikeNR_Cfg(isp_handle_t *handle, IQ_SpikeNR_CFG cfg)
{
	int str = DBG_IQ_SpikeNR_EN;
	int cnt = DBG_IQ_SpikeNR_END - DBG_IQ_SpikeNR_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_SpikeNR_offset[i], str + i);
	if (cfg.data[0] == 1)
		handle->isp0_cfg->reg_en_isp_denoise = 1;
	return 0;
}

int ISP_IQ_BSNR_Cfg(isp_handle_t *handle, IQ_BSNR_CFG cfg)
{
	int str = DBG_IQ_BSNR_EN;
	int cnt = DBG_IQ_BSNR_END - DBG_IQ_BSNR_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_BSNR_offset[i], str + i);
	if (cfg.data[0] == 1)
		handle->isp0_cfg->reg_en_isp_denoise = 1;
	return 0;
}

int ISP_IQ_NM_Cfg(isp_handle_t *handle, IQ_NM_CFG cfg)
{
	int str = DBG_IQ_NM_EN;
	int cnt = DBG_IQ_NM_END - DBG_IQ_NM_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_NM_offset[i], str + i);
	if (cfg.data[0] == 1)
		handle->isp0_cfg->reg_en_isp_denoise = 1;
	return 0;
}

int ISP_IQ_DM_Cfg(isp_handle_t *handle, IQ_DM_CFG cfg)
{
	int str = DBG_IQ_DM_EN;
	int cnt = DBG_IQ_DM_END - DBG_IQ_DM_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_DM_offset[i], str + i);
	handle->isp0_cfg->reg_cfai_en = 1;
	handle->isp0_cfg->reg_cfai_bypass = 0;
	return 0;
}

int ISP_IQ_PostDN_Cfg(isp_handle_t *handle, IQ_PostDN_CFG cfg)
{
	int str = DBG_IQ_PostDN_EN;
	int cnt = DBG_IQ_PostDN_END - DBG_IQ_PostDN_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_PostDN_offset[i], str + i);
	if (cfg.data[0] == 1)
		handle->isp0_cfg->reg_en_isp_denoise = 1;
	return 0;
}

int ISP_IQ_FalseColor_Cfg(isp_handle_t *handle, IQ_FalseColor_CFG cfg)
{
	int str = DBG_IQ_FalseColor_EN;
	int cnt = DBG_IQ_FalseColor_END - DBG_IQ_FalseColor_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_FalseColor_offset[i], str + i);
	handle->isp0_cfg->reg_rgb_falsecolor_minmax_round = 1;
	return 0;
}

int ISP_IQ_GAMA_A2A_ISP_Cfg(isp_handle_t *handle, IQ_GAMA_A2A_ISP_CFG cfg)
{
	int str = DBG_IQ_GAMA_A2A_ISP_EN;
	int cnt = DBG_IQ_GAMA_A2A_ISP_END - DBG_IQ_GAMA_A2A_ISP_EN;
	int i;

	for (i = 0; i < cnt; i++)
		WriteRegs(handle, cfg.data + iq_GAMA_A2A_ISP_offset[i], str + i);
	return 0;
}

int ISP_IQ_CsTk_Cfg(isp_handle_t *handle, IQ_CSTK_CFG cstk)
{
	return 0;
}

int ISP_IQ_WB_PreGain_Cfg(isp_handle_t *handle, IQ_WBG_CFG wbg)
{
	handle->isp1_cfg->reg_wbg_dith_en = wbg.dither;
	handle->isp1_cfg->reg_isp_wbg_r_gain = AT_MOST(wbg.r_gain, 0x1fff);
	handle->isp1_cfg->reg_isp_wbg_r_offset = AT_MOST(wbg.r_offset, 0x7ff);
	handle->isp1_cfg->reg_isp_wbg_gr_gain = AT_MOST(wbg.gr_gain, 0x1fff);
	handle->isp1_cfg->reg_isp_wbg_gr_offset = AT_MOST(wbg.gr_offset, 0x7ff);
	handle->isp1_cfg->reg_isp_wbg_b_gain = AT_MOST(wbg.b_gain, 0x1fff);
	handle->isp1_cfg->reg_isp_wbg_b_offset = AT_MOST(wbg.b_offset, 0x7ff);
	handle->isp1_cfg->reg_isp_wbg_gb_gain = AT_MOST(wbg.gb_gain, 0x1fff);
	handle->isp1_cfg->reg_isp_wbg_gb_offset = AT_MOST(wbg.gb_offset, 0x7ff);
	return 0;
}

int ISP_IQ_WB_PostGain_Cfg(isp_handle_t *handle, IQ_WBG_CFG wbg)
{
	handle->isp6_cfg->reg_wbg1_dith_en = wbg.dither;
	handle->isp6_cfg->reg_isp_wbg1_r_gain = AT_MOST(wbg.r_gain, 0x1fff);
	handle->isp6_cfg->reg_isp_wbg1_r_offset = AT_MOST(wbg.r_offset, 0x7ff);
	handle->isp6_cfg->reg_isp_wbg1_gr_gain = AT_MOST(wbg.gr_gain, 0x1fff);
	handle->isp6_cfg->reg_isp_wbg1_gr_offset = AT_MOST(wbg.gr_offset, 0x7ff);
	handle->isp6_cfg->reg_isp_wbg1_b_gain = AT_MOST(wbg.b_gain, 0x1fff);
	handle->isp6_cfg->reg_isp_wbg1_b_offset = AT_MOST(wbg.b_offset, 0x7ff);
	handle->isp6_cfg->reg_isp_wbg1_gb_gain = AT_MOST(wbg.gb_gain, 0x1fff);
	handle->isp6_cfg->reg_isp_wbg1_gb_offset = AT_MOST(wbg.gb_offset, 0x7ff);
	return 0;
}

int ISP_IQ_WBG_Cfg(isp_handle_t *handle, IQ_WBG_CFG wbg)
{
	if (wbg.before_denoise == 1) {
		handle->isp0_cfg->reg_en_isp_wbg0 = 1;
		handle->isp0_cfg->reg_en_isp_wbg1 = 0;
		ISP_IQ_WB_PreGain_Cfg(handle, wbg);
	} else {
		handle->isp0_cfg->reg_en_isp_wbg0 = 0;
		handle->isp0_cfg->reg_en_isp_wbg1 = 1;
		ISP_IQ_WB_PostGain_Cfg(handle, wbg);
	}
	return 0;
}

int ISP_IQ_DN_Spike_Cfg(isp_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return 0;
}

int ISP_IQ_DN_BSNR_Cfg(isp_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return 0;
}

int ISP_IQ_DN_NM_Cfg(isp_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return 0;
}

int ISP_IQ_DN_DNR_Cfg(isp_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return 0;
}

int ISP_IQ_CFAI_Cfg(isp_handle_t *handle, IQ_CFAI_CFG CFAi)
{
	return 0;
}

int ISP_IQ_CFAI_NR_Cfg(isp_handle_t *handle, IQ_CFAI_NR_CFG CFAi_NR)
{
	return 0;
}

int ISP_MotionCfg(isp_handle_t *handle, ISP_MOTION_CFG cfg)
{
	handle->isp3_cfg->reg_motion_en = cfg.bEnable;
	handle->isp3_cfg->reg_motion_thrd = cfg.u2MotionThd;
	return 0;
}

int ISP_TransposeCfg(isp_handle_t *handle, bool enable)
{
	handle->isp3_cfg->reg_rot_rate_cyc = 0;
	handle->isp3_cfg->reg_rot_en = enable;
	return 0;
}

int ISP_IQEnable(isp_handle_t *handle, ISP_IQ_BLK blk, u8 enable)
{
	return 0;
}

int ISP_GetIQEnable(isp_handle_t *handle, ISP_IQ_BLK blk)
{
	switch (blk) {
	case IQ_OBC:
		return handle->isp0_cfg->reg_en_isp_obc;
	case IQ_WBG:
	case IQ_WBG1:
		return handle->isp0_cfg->reg_en_isp_wbg1;
	case IQ_WBG0:
		return handle->isp0_cfg->reg_en_isp_wbg0;
	case IQ_LSC:
		return handle->isp0_cfg->reg_en_isp_lsc;
	case IQ_CROSSTALK:
		return handle->isp1_cfg->reg_isp_geq_enable;
	case IQ_AEAWB_STATS:
		return handle->stats_alsc_dnr_cfg->reg_isp_statis_en;
	case IQ_DPC:
		printf("%s , line%d, has no effect.\n", __FUNCTION__, 0x9eb);
		return 0;
	case IQ_SPIKE_NR:
		return handle->isp1_cfg->reg_spike_nr_en;
	case IQ_MEAN_FILTER:
		return handle->isp1_cfg->reg_snr_en;
	case IQ_NOISE_MASKING:
		return handle->isp1_cfg->reg_snr_nm_filter_en;
	case IQ_FALSECOLOR:
		return handle->isp0_cfg->reg_rgb_falsecolor_en;
	case IQ_CFAi:
		return handle->isp0_cfg->reg_cfai_en;
	case IQ_CFAi_NR:
		return handle->isp0_cfg->reg_cfai_dnr_en;
	case IQ_DNR:
		return handle->stats_alsc_dnr_cfg->reg_dnr_en;
	case IQ_DNR_LUM:
		return handle->stats_alsc_dnr_cfg->reg_dnr_lum_en;
	case IQ_AF_STATS:
		printf("%s , line%d, has no effect.\n", __FUNCTION__, 0x9fe);
		return 0;
	case IQ_CCM:
	case IQ_GAMMA_RGB_LC:
	case IQ_GAMMA:
		return 0;
	default:
		return -1;
	case IQ_GAMMA_RAW_LC:
		return handle->isp1_cfg->reg_gm12to10_en;
	case IQ_ALSC:
		return handle->stats_alsc_dnr_cfg->reg_en_alsc;
	case IQ_MOTION:
		return handle->stats_alsc_dnr_cfg->reg_motion_en;
	case IQ_ROTATE:
		return handle->stats_alsc_dnr_cfg->reg_rot_en;
	}
}

int ISP_ClearAEAWBStats(isp_handle_t *handle)
{
	return 0;
}

int ISP_EnableISP(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_en_isp = enable;
	return 0;
}

int ISP_BypassISP(isp_handle_t *handle, bool enable)
{
	return 0;
}

int ISP_EnableSensor(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_en_sensor = enable;
	return 0;
}

int ISP_SWReset(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_sw_rstz = enable == FALSE;
	return 0;
}

int ISP_SensorSWReset(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_sensor_sw_rstz = enable == FALSE;
	return 0;
}

int ISP_SensorPowerDown(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_sen_pwdn = enable;
	return 0;
}

int ISP_SensorEnableMCLK(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_en_sensor_clk = enable;
	return 0;
}

bool ISP_isJPEGDone(isp_handle_t *handle)
{
	return FALSE;
}

int ISP_EnableDblBuf(isp_handle_t *handle, bool enable)
{
	if (enable) {
		handle->isp0_cfg->reg_load_reg = 0;
		handle->isp0_cfg->reg_db_batch_mode = 1;
	} else {
		handle->isp0_cfg->reg_load_reg = 1;
		handle->isp0_cfg->reg_db_batch_mode = 0;
	}
	return 0;
}

int ISP_TriggerDblBuf(isp_handle_t *handle)
{
	print_kmsg("DBL_BUF_TR");
	handle->isp0_cfg->reg_db_batch_done = 1;
	return 0;
}

int ISP_3DSensorReset(isp_handle_t *handle, int idx, bool reset)
{
	if (idx == 1)
		handle->isp0_cfg->reg_sensor1_rst = reset;
	else
		handle->isp0_cfg->reg_sensor2_rst = reset;
	return 0;
}

int ISP_3DSensorPowerOff(isp_handle_t *handle, int idx, bool powerdn)
{
	if (idx == 1)
		handle->isp0_cfg->reg_sensor1_pwrdn = powerdn;
	else
		handle->isp0_cfg->reg_sensor2_pwrdn = powerdn;
	return 0;
}

int ISP_InputEnable(isp_handle_t *_this, bool en)
{
	isp_ioctl_fifo_mask ctl;

	ctl.enable = ~en;
	ioctl(_this->isp_dev, IOCTL_ISP_FIFO_MASK, &ctl);
	return 0;
}

int ISP_EIS_Enable(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_vdos_en = enable;
	return 0;
}

int ISP_EIS_GetStatus(isp_handle_t *handle, bool *benable)
{
	*benable = handle->isp0_cfg->reg_vdos_en;
	return 0;
}

int ISP_EIS_Config(isp_handle_t *handle, EIS_CFG strCFG)
{
	handle->isp0_cfg->reg_vdos_en = strCFG.eis_en;
	switch (strCFG.eis_data_fmt) {
	case 0:
		handle->isp0_cfg->reg_vdos_yc_en = 0;
		handle->isp0_cfg->reg_vdos_byer_mode = 0;
		break;
	case 1:
		handle->isp0_cfg->reg_vdos_yc_en = 0;
		handle->isp0_cfg->reg_vdos_byer_mode = 1;
		break;
	case 2:
		handle->isp0_cfg->reg_vdos_yc_en = 1;
		break;
	}
	handle->isp0_cfg->reg_vdos_sblock_blk = AT_MOST(strCFG.eis_sblock_blk, 3);
	handle->isp0_cfg->reg_vdos_dummy = AT_MOST(strCFG.eis_dummy, 0xff);
	handle->isp0_cfg->reg_vdos_x_st = AT_MOST(strCFG.eis_x_st, 0x1f9f);
	handle->isp0_cfg->reg_vdos_y_st = AT_MOST(strCFG.eis_y_st, 0xfcf);
	handle->isp0_cfg->reg_vdos_sblock_width = AT_MOST(strCFG.eis_sblock_width, 0xfcf);
	handle->isp0_cfg->reg_vdos_sblock_height = AT_MOST(strCFG.eis_sblock_height, 0xfcf);
	return 0;
}

int ISP_AE_SetIntBlockRowNum(isp_handle_t *handle, volatile u32 u4Num)
{
	handle->stats_alsc_dnr_cfg->reg_ae_int_row_num = AT_MOST(u4Num, 0x7f);
	return 0;
}

int ISP_AE_SetSubWinCfg(isp_handle_t *handle, ISP_AE_SUBWIN_IDX idx, ISP_AE_SUBWIN win)
{
	return 0;
}

int ISP_AE_SetDgain(isp_handle_t *handle, int enable, int dgain)
{
	isp_ioctl_ae_dgian gain;

	if (handle->isp_dev) {
		gain.enable = enable;
		gain.dgain = dgain;
		ioctl(handle->isp_dev, IOCTL_ISP_UPDATE_AE_DGAIN, &gain);
	} else {
		handle->isp1_cfg->reg_isp_ae_en = enable ? 1 : 0;
		handle->isp1_cfg->reg_isp_ae_gain = dgain;
	}
	return 0;
}

int ISP_AEAWB_StatsEnable(isp_handle_t *handle, bool enable)
{
	handle->stats_alsc_dnr_cfg->reg_isp_statis_en = enable;
	handle->isp3_cfg->reg_isp_statis_awb_en = enable;
	handle->isp3_cfg->reg_isp_statis_ae_en = enable;
	return 0;
}

int ISP_AEAWB_StatsMode(isp_handle_t *handle, ISP_AEAWB_STATS_MODE mode)
{
	handle->stats_alsc_dnr_cfg->reg_statis_once_trig = mode;
	return 0;
}

int ISP_AWB_SetWin(isp_handle_t *handle, ISP_CROP_WIN imagesize, ISP_AWB_WIN win)
{
	u32 blksizeX;
	u32 blksizeY;
	u32 blkvalidX;
	u32 blkvalidY;
	u32 pixnumRB;
	u32 pixnumG;
	u32 div_1;
	u32 div_2;
	int imgWidth = imagesize.width + 1;
	int imgHeight = imagesize.height + 1;
	s32 startX;
	s32 startY;

	blksizeX = imgWidth / win.u2BlkNum_x;
	blksizeY = imgHeight / win.u2BlkNum_y;
	startX = (u32)(imgWidth - win.u2BlkNum_x * blksizeX) >> 1;
	startY = (u32)(imgHeight - win.u2BlkNum_y * blksizeY) >> 1;
	blkvalidX = win.u2BlkVaild_x;
	if (blkvalidX < 4)
		blkvalidX = 4;
	else if (blkvalidX > blksizeX)
		blkvalidX = blksizeX;
	blkvalidY = win.u2BlkVaild_y;
	if (blkvalidY < 2)
		blkvalidY = 2;
	else if (blkvalidY > blksizeY)
		blkvalidY = blksizeY;
	blkvalidX &= ~1;
	blkvalidY &= ~1;

	handle->isp3_cfg->reg_awb_blk_h_offset = startX;
	handle->isp3_cfg->reg_awb_blk_v_offset = startY;
	handle->isp3_cfg->reg_awb_blknum_x_m1 = win.u2BlkNum_x - 1;
	handle->isp3_cfg->reg_awb_blknum_y_m1 = win.u2BlkNum_y - 1;
	handle->isp3_cfg->reg_awb_blksize_x_m1 = blksizeX - 1;
	handle->isp3_cfg->reg_awb_blksize_y_m1 = blksizeY - 1;
	pixnumRB = blkvalidX * blkvalidY / 4;
	pixnumG = blkvalidX * blkvalidY / 2;
	div_1 = 65536 / pixnumRB - 1;
	div_2 = 65536 / pixnumG - 1;
	handle->isp3_cfg->reg_awb_div_a_m1 = div_1;
	handle->isp3_cfg->reg_awb_div_b_m1 = div_2;
	handle->isp3_cfg->reg_awb_div_c_m1 = div_1;
	handle->isp3_cfg->reg_awb_div_d_m1 = div_1;
	handle->isp3_cfg->reg_awb_div_e_m1 = div_2;
	handle->isp3_cfg->reg_awb_div_f_m1 = div_1;
	handle->isp3_cfg->reg_awb_blk_valid_x_m1 = blkvalidX - 1;
	handle->isp3_cfg->reg_awb_blk_valid_y_m1 = blkvalidY - 1;
	handle->AwbWin.u2BlkNum_x = win.u2BlkNum_x;
	handle->AwbWin.u2BlkNum_y = win.u2BlkNum_y;
	handle->AwbWin.u2BlkVaild_x = blkvalidX;
	handle->AwbWin.u2BlkVaild_y = blkvalidY;
	return 0;
}

int ISP_AWB_SourceSelection(isp_handle_t *handle, volatile ISP_AWB_SOURCE_SELECTION eSource)
{
	handle->isp3_cfg->reg_isp_ae_in_mode = handle->isp3_cfg->reg_isp_ae_in_mode;
	handle->isp3_cfg->reg_isp_awb_in_mode =
		AT_MOST(eSource, AWB_SOURCE_AFTER_DNR_WITH_LSC_ALSC);
	return 0;
}

int ISP_AE_SetWin(isp_handle_t *handle, ISP_AEAWB_WIN win)
{
	u32 GbR, GbG, GbB, BR, BB, BG;

	GbR = ((win.u2BlkSize_x + 1) / 2) * (win.u2BlkSize_y / 2);
	GbB = (win.u2BlkSize_x / 2) * ((win.u2BlkSize_y + 1) / 2);
	GbG = win.u2BlkSize_x * win.u2BlkSize_y - GbR - GbB;
	BR = (win.u2BlkSize_x / 2) * (win.u2BlkSize_y / 2);
	BB = ((win.u2BlkSize_x + 1) / 2) * ((win.u2BlkSize_y + 1) / 2);
	BG = win.u2BlkSize_x * win.u2BlkSize_y - BR - BB;
	handle->isp3_cfg->reg_ae_div_a_m1 = (65536 * 100 / GbR + 50) / 100 - 1;
	handle->isp3_cfg->reg_ae_div_b_m1 = (65536 * 100 / GbG + 50) / 100 - 1;
	handle->isp3_cfg->reg_ae_div_c_m1 = (65536 * 100 / GbB + 50) / 100 - 1;
	handle->isp3_cfg->reg_ae_div_d_m1 = (65536 * 100 / BR + 50) / 100 - 1;
	handle->isp3_cfg->reg_ae_div_e_m1 = (65536 * 100 / BG + 50) / 100 - 1;
	handle->isp3_cfg->reg_ae_div_f_m1 = (65536 * 100 / BB + 50) / 100 - 1;
	handle->isp3_cfg->reg_ae_blksize_x_m1 = win.u2BlkSize_x - 1;
	handle->isp3_cfg->reg_ae_blksize_y_m1 = win.u2BlkSize_y - 1;
	handle->isp3_cfg->reg_ae_blknum_x_m1 = win.u2BlkNum_x - 1;
	handle->isp3_cfg->reg_ae_blknum_y_m1 = win.u2BlkNum_y - 1;
	handle->isp3_cfg->reg_ae_acc_sft = 0;
	return 0;
}

int ISP_AE_GetWin(isp_handle_t *handle, ISP_AEAWB_WIN *win)
{
	win->u2BlkNum_x = handle->stats_alsc_dnr_cfg->reg_ae_blknum_x_m1 + 1;
	win->u2BlkNum_y = handle->stats_alsc_dnr_cfg->reg_ae_blknum_y_m1 + 1;
	win->u2BlkSize_x = handle->stats_alsc_dnr_cfg->reg_ae_blksize_x_m1 + 1;
	win->u2BlkSize_y = handle->stats_alsc_dnr_cfg->reg_ae_blksize_y_m1 + 1;
	return 0;
}

int ISP_AF_StatsEnable(isp_handle_t *handle, bool enable)
{
	handle->isp5_cfg->reg_high_image_pipe_en = enable;
	handle->isp5_cfg->reg_low_image_pipe_en = enable;
	handle->isp5_cfg->reg_luma_image_pipe_en = enable;
	handle->isp5_cfg->reg_sobelv_en = enable;
	handle->isp5_cfg->reg_sobelh_en = enable;
	handle->isp5_cfg->reg_high_iir_mem_frame_clr = 1;
	handle->isp5_cfg->reg_low_iir_mem_frame_clr = 1;
	if (enable) {
		handle->isp2_cfg->reg_dpc_en = 1;
		handle->isp5_cfg->reg_low_1st_low_clip = 0;
		handle->isp5_cfg->reg_low_1st_high_clip = 0x140;
		handle->isp5_cfg->reg_low_2nd_low_clip = 0;
		handle->isp5_cfg->reg_low_2nd_high_clip = 0x3ff;
		handle->isp5_cfg->reg_high_1st_low_clip = 0;
		handle->isp5_cfg->reg_high_1st_high_clip = 0x140;
		handle->isp5_cfg->reg_high_2nd_low_clip = 0;
		handle->isp5_cfg->reg_high_2nd_high_clip = 0x3ff;
		handle->isp5_cfg->reg_luma_low_clip = 0;
		handle->isp5_cfg->reg_luma_high_clip = 0x3ff;
		handle->isp5_cfg->reg_sobelv_1st_low_clip = 0;
		handle->isp5_cfg->reg_sobelv_1st_high_clip = 0x3ff;
		handle->isp5_cfg->reg_sobelv_2nd_low_clip = 0;
		handle->isp5_cfg->reg_sobelv_2nd_high_clip = 0x3ff;
		handle->isp5_cfg->reg_sobelh_1st_low_clip = 0;
		handle->isp5_cfg->reg_sobelh_1st_high_clip = 0x3ff;
		handle->isp5_cfg->reg_sobelh_2nd_low_clip = 0;
		handle->isp5_cfg->reg_sobelh_2nd_high_clip = 0x3ff;
		handle->isp5_cfg->reg_af_kr_value = 0x4c;
		handle->isp5_cfg->reg_af_kgr_value = 0x4b;
		handle->isp5_cfg->reg_af_kgb_value = 0x4b;
		handle->isp5_cfg->reg_af_kb_value = 0x1d;
		handle->isp5_cfg->reg_low_iir_b0 = 0x3f;
		handle->isp5_cfg->reg_low_iir_b1 = 0x47e;
		handle->isp5_cfg->reg_low_iir_b2 = 0x3f;
		handle->isp5_cfg->reg_low_iir_a1 = 0xed;
		handle->isp5_cfg->reg_low_iir_a2 = 0x30;
		handle->isp5_cfg->reg_high_iir_b0 = 0x3f;
		handle->isp5_cfg->reg_high_iir_b1 = 0x47e;
		handle->isp5_cfg->reg_high_iir_b2 = 0x3f;
		handle->isp5_cfg->reg_high_iir_a1 = 0x41;
		handle->isp5_cfg->reg_high_iir_a2 = 0x37;
	}
	return 0;
}

int ISP_AF_SetStatsMode(isp_handle_t *handle, ISP_AF_STATS_MODE mode)
{
	return 0;
}

int ISP_AF_GetNumWins(isp_handle_t *handle, volatile int *num)
{
	*num = 5;
	return 0;
}

#define AF_WIN(n) \
	case n: \
		handle->isp5_cfg->reg_high_af##n##_h_start = af_x_start; \
		handle->isp5_cfg->reg_high_af##n##_v_start = af_y_start; \
		handle->isp5_cfg->reg_high_af##n##_h_end = af_x_end; \
		handle->isp5_cfg->reg_high_af##n##_v_end = af_y_end; \
		break

int ISP_AF_SetWins(isp_handle_t *handle, ISP_AF_WIN win, int idx)
{
	u32 af_x_start = win.x_start >> 1;
	u32 af_x_end = win.x_end >> 1;
	u32 af_y_start = win.y_start >> 1;
	u32 af_y_end = win.y_end >> 1;

	switch (idx) {
	AF_WIN(0);
	AF_WIN(1);
	AF_WIN(2);
	AF_WIN(3);
	AF_WIN(4);
	AF_WIN(5);
	AF_WIN(6);
	AF_WIN(7);
	AF_WIN(8);
	AF_WIN(9);
	}
	return 0;
}
#undef AF_WIN

#define AF_WIN(n) \
	case n: \
		win->x_start = handle->isp5_cfg->reg_high_af##n##_h_start; \
		win->y_start = handle->isp5_cfg->reg_high_af##n##_v_start; \
		win->x_end = handle->isp5_cfg->reg_high_af##n##_h_end; \
		win->y_end = handle->isp5_cfg->reg_high_af##n##_v_end; \
		break

int ISP_AF_GetWins(isp_handle_t *handle, volatile ISP_AF_WIN *win, int idx)
{
	switch (idx) {
	AF_WIN(0);
	AF_WIN(1);
	AF_WIN(2);
	AF_WIN(3);
	AF_WIN(4);
	AF_WIN(5);
	AF_WIN(6);
	AF_WIN(7);
	AF_WIN(8);
	AF_WIN(9);
	}
	return 0;
}
#undef AF_WIN

int ISP_AF_GetStats(isp_handle_t *handle, volatile ISP_AF_STATS *stats, int idx)
{
	u32 af_stats_dma_addr;

	/* SigmaStar's logical or: the address is 0 or 1. */
	af_stats_dma_addr = handle->isp5_cfg->reg_af_dma_addr || handle->isp5_cfg->reg_af_dma_addr_1;
	memcpy((void *)stats, (void *)af_stats_dma_addr, 240);
	return 0;
}

int ISP_AF_SetFilterAttr(isp_handle_t *handle, volatile ISP_AF_FILTER_ATTR attr)
{
	handle->isp5_cfg->reg_high_iir_b0 = attr.iir1_a0;
	handle->isp5_cfg->reg_high_iir_b1 = attr.iir1_a1;
	handle->isp5_cfg->reg_high_iir_b2 = attr.iir1_a2;
	handle->isp5_cfg->reg_high_iir_a1 = attr.iir1_b1;
	handle->isp5_cfg->reg_high_iir_a2 = attr.iir1_b2;
	handle->isp5_cfg->reg_high_1st_low_clip = attr.iir1_1st_low_clip;
	handle->isp5_cfg->reg_high_1st_high_clip = attr.iir1_1st_high_clip;
	handle->isp5_cfg->reg_high_2nd_low_clip = attr.iir1_2nd_low_clip;
	handle->isp5_cfg->reg_high_2nd_high_clip = attr.iir1_2nd_high_clip;
	handle->isp5_cfg->reg_low_iir_b0 = attr.iir2_a0;
	handle->isp5_cfg->reg_low_iir_b1 = attr.iir2_a1;
	handle->isp5_cfg->reg_low_iir_b2 = attr.iir2_a2;
	handle->isp5_cfg->reg_low_iir_a1 = attr.iir2_b1;
	handle->isp5_cfg->reg_low_iir_a2 = attr.iir2_b2;
	handle->isp5_cfg->reg_low_1st_low_clip = attr.iir2_1st_low_clip;
	handle->isp5_cfg->reg_low_1st_high_clip = attr.iir2_1st_high_clip;
	handle->isp5_cfg->reg_low_2nd_low_clip = attr.iir2_2nd_low_clip;
	handle->isp5_cfg->reg_low_2nd_high_clip = attr.iir2_2nd_high_clip;
	return 0;
}

int ISP_AF_GetFilterAttr(isp_handle_t *handle, volatile ISP_AF_FILTER_ATTR *attr)
{
	attr->iir1_a0 = handle->isp5_cfg->reg_high_iir_b0;
	attr->iir1_a1 = handle->isp5_cfg->reg_high_iir_b1;
	attr->iir1_a2 = handle->isp5_cfg->reg_high_iir_b2;
	attr->iir1_b1 = handle->isp5_cfg->reg_high_iir_a1;
	attr->iir1_b2 = handle->isp5_cfg->reg_high_iir_a2;
	attr->iir1_1st_low_clip = handle->isp5_cfg->reg_high_1st_low_clip;
	attr->iir1_1st_high_clip = handle->isp5_cfg->reg_high_1st_high_clip;
	attr->iir1_2nd_low_clip = handle->isp5_cfg->reg_high_2nd_low_clip;
	attr->iir1_2nd_high_clip = handle->isp5_cfg->reg_high_2nd_high_clip;
	attr->iir2_a0 = handle->isp5_cfg->reg_low_iir_b0;
	attr->iir2_a1 = handle->isp5_cfg->reg_low_iir_b1;
	attr->iir2_a2 = handle->isp5_cfg->reg_low_iir_b2;
	attr->iir2_b1 = handle->isp5_cfg->reg_low_iir_a1;
	attr->iir2_b2 = handle->isp5_cfg->reg_low_iir_a2;
	attr->iir2_1st_low_clip = handle->isp5_cfg->reg_low_1st_low_clip;
	attr->iir2_1st_high_clip = handle->isp5_cfg->reg_low_1st_high_clip;
	attr->iir2_2nd_low_clip = handle->isp5_cfg->reg_low_2nd_low_clip;
	attr->iir2_2nd_high_clip = handle->isp5_cfg->reg_low_2nd_high_clip;
	return 0;
}

int ISP_MOT_StatsEnable(isp_handle_t *handle, bool enable)
{
	handle->isp3_cfg->reg_motion_en = enable;
	if (enable != FALSE)
		handle->isp3_cfg->reg_dnr_en = 1;
	return 0;
}

int ISP_MOT_SetAttr(isp_handle_t *handle, ISP_MOT_ATTR attr)
{
	handle->isp3_cfg->reg_mot_burst_cnt = attr.burst_cnt;
	handle->isp3_cfg->reg_motion_thrd = attr.thrd;
	return 0;
}

int ISP_HISTO_StatsEnable(isp_handle_t *handle, bool enable, int idx)
{
	if (idx == 0)
		handle->isp3_cfg->reg_histo_win0_en = enable;
	else if (idx == 1)
		handle->isp3_cfg->reg_histo_win1_en = enable;
	else
		return -1;
	if (enable) {
		handle->isp3_cfg->reg_dnr_en = 1;
		handle->isp9_cfg->reg_histo_p_en = 1;
	}
	return 0;
}

int ISP_HISTO_SetAttr(isp_handle_t *handle, const ISP_HISTO_ATTR *attr)
{
	u32 temp1;
	u32 temp2;
	u32 temp3;

	handle->isp3_cfg->reg_histo_acc_sft = attr->acc_sft;
	handle->isp3_cfg->reg_histo_blksize_x_m1 = attr->u2BlkSize_x - 1;
	handle->isp3_cfg->reg_histo_blksize_y_m1 = attr->u2BlkSize_y - 1;
	handle->isp3_cfg->reg_histo_blknum_x_m1 = attr->u2BlkNum_x - 1;
	handle->isp3_cfg->reg_histo_blknum_y_m1 = attr->u2BlkNum_y - 1;
	handle->isp3_cfg->reg_histo_blk_h_offset = attr->u2Blk_h_offset;
	handle->isp3_cfg->reg_histo_blk_v_offset = attr->u2Blk_v_offset;

	temp1 = ((attr->u2BlkSize_x + 1) / 2) * (attr->u2BlkSize_y / 2);
	temp3 = (attr->u2BlkSize_x / 2) * ((attr->u2BlkSize_y + 1) / 2);
	temp2 = attr->u2BlkSize_x * attr->u2BlkSize_y - temp1 - temp3;
	handle->isp3_cfg->reg_histo_div_a_m1 = (65536 + temp1 / 2) / temp1 - 1;
	handle->isp3_cfg->reg_histo_div_b_m1 = (65536 + temp2 / 2) / temp2 - 1;
	handle->isp3_cfg->reg_histo_div_c_m1 = (65536 + temp3 / 2) / temp3 - 1;
	temp1 = (attr->u2BlkSize_x / 2) * (attr->u2BlkSize_y / 2);
	temp3 = ((attr->u2BlkSize_x + 1) / 2) * ((attr->u2BlkSize_y + 1) / 2);
	temp2 = attr->u2BlkSize_x * attr->u2BlkSize_y - temp1 - temp3;
	handle->isp3_cfg->reg_histo_div_d_m1 = (65536 + temp1 / 2) / temp1 - 1;
	handle->isp3_cfg->reg_histo_div_e_m1 = (65536 + temp2 / 2) / temp2 - 1;
	handle->isp3_cfg->reg_histo_div_f_m1 = (65536 + temp3 / 2) / temp3 - 1;
	return 0;
}

int ISP_HISTO_SetWins(isp_handle_t *handle, const ISP_HISTO_WIN *win, int idx)
{
	if (idx == 0) {
		handle->isp3_cfg->reg_histo_win0_en = 1;
		handle->isp3_cfg->reg_histo_stawin_x_offset_0 = win->u2Stawin_x_offset;
		handle->isp3_cfg->reg_histo_stawin_x_size_m1_0 = win->u2Stawin_x_size - 1;
		handle->isp3_cfg->reg_histo_stawin_y_offset_0 = win->u2Stawin_y_offset;
		handle->isp3_cfg->reg_histo_stawin_y_size_m1_0 = win->u2Stawin_y_size - 1;
		handle->isp3_cfg->reg_histo_roi_0_mode = 1;
	} else if (idx == 1) {
		handle->isp3_cfg->reg_histo_win1_en = 1;
		handle->isp3_cfg->reg_histo_stawin_x_offset_1 = win->u2Stawin_x_offset;
		handle->isp3_cfg->reg_histo_stawin_x_size_m1_1 = win->u2Stawin_x_size - 1;
		handle->isp3_cfg->reg_histo_stawin_y_offset_1 = win->u2Stawin_y_offset;
		handle->isp3_cfg->reg_histo_stawin_y_size_m1_1 = win->u2Stawin_y_size - 1;
		handle->isp3_cfg->reg_histo_roi_1_mode = 1;
	} else {
		return -1;
	}
	return 0;
}

int ISP_HISTO_GetWins(isp_handle_t *handle, volatile ISP_HISTO_WIN *win, int idx)
{
	if (idx == 0) {
		win->u2Stawin_x_offset = handle->isp3_cfg->reg_histo_stawin_x_offset_0;
		win->u2Stawin_x_size = handle->isp3_cfg->reg_histo_stawin_x_size_m1_0;
		win->u2Stawin_y_offset = handle->isp3_cfg->reg_histo_stawin_y_offset_0;
		win->u2Stawin_y_size = handle->isp3_cfg->reg_histo_stawin_y_size_m1_0;
	} else if (idx == 1) {
		win->u2Stawin_x_offset = handle->isp3_cfg->reg_histo_stawin_x_offset_1;
		win->u2Stawin_x_size = handle->isp3_cfg->reg_histo_stawin_x_size_m1_1;
		win->u2Stawin_y_offset = handle->isp3_cfg->reg_histo_stawin_y_offset_1;
		win->u2Stawin_y_size = handle->isp3_cfg->reg_histo_stawin_y_size_m1_1;
	} else {
		return -1;
	}
	return 0;
}

int ISP_RGBIR_StatsEnable(isp_handle_t *handle, bool enable)
{
	handle->isp2_cfg->reg_dpc_en = enable;
	handle->isp8_cfg->reg_rgbir_en = enable;
	handle->isp8_cfg->reg_hist_ir_en = enable;
	return 0;
}

int ISP_RGBIR_SetAttr(isp_handle_t *handle, ISP_RGBIR_ATTR *attr)
{
	handle->isp8_cfg->reg_mode4x4 = attr->mode4x4;
	handle->isp0_cfg->reg_isp_rgbir_format = attr->rgbir_format;
	handle->isp8_cfg->reg_ir_dir_scaler = attr->dir_scaler;
	handle->isp8_cfg->reg_ir_oft_cmp_ratio = attr->oft_cmp_ratio;
	handle->isp8_cfg->reg_ir_oft_ratio_by_y_shift_0 = attr->oft_ratio_by_y_shift_0;
	handle->isp8_cfg->reg_ir_oft_ratio_by_y_shift_1 = attr->oft_ratio_by_y_shift_1;
	handle->isp8_cfg->reg_ir_oft_ratio_by_y_shift_2 = attr->oft_ratio_by_y_shift_2;
	handle->isp8_cfg->reg_ir_oft_ratio_by_y_shift_3 = attr->oft_ratio_by_y_shift_3;
	handle->isp8_cfg->reg_ir_oft_ratio_by_y_shift_4 = attr->oft_ratio_by_y_shift_4;
	handle->isp8_cfg->reg_ir_oft_r_ratio_by_y_0 = attr->oft_r_ratio_by_y_0;
	handle->isp8_cfg->reg_ir_oft_r_ratio_by_y_1 = attr->oft_r_ratio_by_y_1;
	handle->isp8_cfg->reg_ir_oft_r_ratio_by_y_2 = attr->oft_r_ratio_by_y_2;
	handle->isp8_cfg->reg_ir_oft_r_ratio_by_y_3 = attr->oft_r_ratio_by_y_3;
	handle->isp8_cfg->reg_ir_oft_r_ratio_by_y_4 = attr->oft_r_ratio_by_y_4;
	handle->isp8_cfg->reg_ir_oft_r_ratio_by_y_5 = attr->oft_r_ratio_by_y_5;
	handle->isp8_cfg->reg_ir_oft_g_ratio_by_y_0 = attr->oft_g_ratio_by_y_0;
	handle->isp8_cfg->reg_ir_oft_g_ratio_by_y_1 = attr->oft_g_ratio_by_y_1;
	handle->isp8_cfg->reg_ir_oft_g_ratio_by_y_2 = attr->oft_g_ratio_by_y_2;
	handle->isp8_cfg->reg_ir_oft_g_ratio_by_y_3 = attr->oft_g_ratio_by_y_3;
	handle->isp8_cfg->reg_ir_oft_g_ratio_by_y_4 = attr->oft_g_ratio_by_y_4;
	handle->isp8_cfg->reg_ir_oft_g_ratio_by_y_5 = attr->oft_g_ratio_by_y_5;
	handle->isp8_cfg->reg_ir_oft_b_ratio_by_y_0 = attr->oft_b_ratio_by_y_0;
	handle->isp8_cfg->reg_ir_oft_b_ratio_by_y_1 = attr->oft_b_ratio_by_y_1;
	handle->isp8_cfg->reg_ir_oft_b_ratio_by_y_2 = attr->oft_b_ratio_by_y_2;
	handle->isp8_cfg->reg_ir_oft_b_ratio_by_y_3 = attr->oft_b_ratio_by_y_3;
	handle->isp8_cfg->reg_ir_oft_b_ratio_by_y_4 = attr->oft_b_ratio_by_y_4;
	handle->isp8_cfg->reg_ir_oft_b_ratio_by_y_5 = attr->oft_b_ratio_by_y_5;
	return 0;
}

int ISP_RGBIR_SetWins(isp_handle_t *handle, ISP_RGBIR_WIN *win)
{
	handle->isp8_cfg->reg_hist_offsetx = win->blk_x_offset;
	handle->isp8_cfg->reg_hist_offsety = win->blk_y_offset;
	handle->isp8_cfg->reg_hist_blk_width = win->blk_width;
	handle->isp8_cfg->reg_hist_blk_height = win->blk_height;
	handle->isp8_cfg->reg_roi_offsetx = win->roi_x_offset;
	handle->isp8_cfg->reg_roi_offsety = win->roi_y_offset;
	handle->isp8_cfg->reg_roi_sizex = win->roi_x_size;
	handle->isp8_cfg->reg_roi_sizey = win->roi_y_size;
	handle->isp8_cfg->reg_roi_div = win->roi_div;
	return 0;
}

int ISP_RGBIR_GetWins(isp_handle_t *handle, ISP_RGBIR_WIN *win)
{
	win->blk_x_offset = handle->isp8_cfg->reg_hist_offsetx;
	win->blk_y_offset = handle->isp8_cfg->reg_hist_offsety;
	win->blk_width = handle->isp8_cfg->reg_hist_blk_width;
	win->blk_height = handle->isp8_cfg->reg_hist_blk_height;
	win->roi_x_offset = handle->isp8_cfg->reg_roi_offsetx;
	win->roi_y_offset = handle->isp8_cfg->reg_roi_offsety;
	win->roi_x_size = handle->isp8_cfg->reg_roi_sizex;
	win->roi_y_size = handle->isp8_cfg->reg_roi_sizey;
	win->roi_div = handle->isp8_cfg->reg_roi_div;
	return 0;
}

int ISP_ISPDP_GatedClk(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_dp_gated_clk_en = enable;
	return 0;
}

int ISP_Raw_GatedClk(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_m3isp_rawdn_gated_clk_en = enable;
	return 0;
}

int ISP_Kernel_GatedClk(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_m3isp_kernel_gated_clk_en = enable;
	return 0;
}

int ISP_LatchMode(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_latch_mode = enable;
	return 0;
}

int ISP_DPRstEveryVsync(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_dp_rstz_mode = enable == FALSE;
	return 0;
}

int ISP_DisableRawDNClk(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_m3isp_rawdn_clk_force_dis = enable;
	return 0;
}

int ISP_DisableISPDPClk(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_isp_dp_clk_force_dis = enable;
	return 0;
}

int ISP_EnableRawDNWDMAClk(isp_handle_t *handle, bool enable)
{
	handle->isp0_cfg->reg_dspl2wdma_en = enable;
	return 0;
}

int ISP_SetAWBDSPMode(isp_handle_t *handle, ISP_AWBDSP_Mode mode)
{
	handle->isp0_cfg->reg_dsp_mode = mode;
	return 0;
}

int ISP_SetDebugLevel(isp_handle_t *handle, ISP_DBG_LEVEL eDbg)
{
	handle->eDbgLevel = eDbg;
	return 0;
}

typedef struct {
	int cnt;
	char opt[16][32];
} TESTPIN_t;

int ISP_TESTPIN(isp_handle_t *handle)
{
	static char buffer[512];
	const char delimiters[4] = " ,\t";
	TESTPIN_t strTestParams;
	char *token;
	int opt;

	while (1) {
		memset(buffer, 0, sizeof(buffer));
		memset(&strTestParams, 0, sizeof(strTestParams));
		fgets(buffer, 256, stdin);
		token = strtok(buffer, delimiters);
		opt = strtol(token, NULL, 10);
		if ((u32)opt > 6 || !isdigit((unsigned char)*token))
			break;
		while ((token = strtok(NULL, delimiters)))
			strcpy(strTestParams.opt[strTestParams.cnt++], token);

		switch (opt) {
		default:
			handle->isp0_cfg->reg_en_isp = 1;
			handle->isp0_cfg->reg_en_isp_denoise = 1;
			handle->isp0_cfg->reg_en_sensor = 1;
			handle->isp0_cfg->reg_isp_crop_start_y = 0;
			handle->isp0_cfg->reg_isp_crop_high = 1080;
			handle->isp0_cfg->reg_sw_specify_int_line = handle->isp0_cfg->reg_isp_crop_high - 10;
			ShowRegs((intptr_t)handle->isp0_cfg, 128);
			break;
		case 1:
			handle->isp1_cfg->reg_gm12to10_en = 1;
			handle->isp1_cfg->reg_wbg_dith_en = 1;
			handle->isp1_cfg->reg_isp_wbg_r_gain = 0x1f;
			handle->isp1_cfg->reg_isp_wbg_r_offset = 0x1f;
			handle->isp1_cfg->reg_isp_wbg_gb_gain = 0x2d;
			handle->isp1_cfg->reg_isp_wbg_gb_offset = 0x2d;
			handle->isp1_cfg->reg_isp_geq_enable = 1;
			handle->isp1_cfg->reg_o_isp_geq_max_group = 7;
			handle->isp1_cfg->reg_isp_lsc_glb_gain = 0xee;
			handle->isp1_cfg->reg_isp_lsc_r_gain_table_0 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_r_gain_table_1 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_r_gain_table_30 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_r_gain_table_31 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_g_gain_table_0 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_g_gain_table_1 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_g_gain_table_30 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_g_gain_table_31 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_b_gain_table_0 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_b_gain_table_1 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_b_gain_table_30 = 0xff;
			handle->isp1_cfg->reg_isp_lsc_b_gain_table_31 = 0xff;
			handle->isp1_cfg->reg_snr_en = 1;
			handle->isp1_cfg->reg_snr_std_low_thrd = 15;
			handle->isp1_cfg->reg_d_31_step = 4;
			handle->isp1_cfg->reg_yp_22_step = 3;
			ShowRegs((intptr_t)handle->isp1_cfg, 128);
			break;
		case 2:
			handle->stats_alsc_dnr_cfg->reg_isp_statis_en = 1;
			handle->stats_alsc_dnr_cfg->reg_statis_once_trig = 1;
			handle->stats_alsc_dnr_cfg->reg_en_alsc = 1;
			handle->stats_alsc_dnr_cfg->reg_alsc_dither_en = 1;
			handle->stats_alsc_dnr_cfg->reg_dnr_en = 1;
			handle->stats_alsc_dnr_cfg->reg_dnr_lum_en = 1;
			handle->stats_alsc_dnr_cfg->reg_sticky_solver_en = 1;
			handle->stats_alsc_dnr_cfg->reg_motion_en = 1;
			handle->stats_alsc_dnr_cfg->reg_motion_thrd = 15;
			handle->stats_alsc_dnr_cfg->reg_rot_en = 1;
			handle->stats_alsc_dnr_cfg->reg_rot_rate_cyc = 3;
			ShowRegs((intptr_t)handle->stats_alsc_dnr_cfg, 70);
			break;
		case 3:
			handle->miu->reg_isp_load_sram_id = 15;
			handle->miu->reg_isp_sram_read_id = 15;
			handle->miu->reg_isp_miu2sram_en = 1;
			handle->miu->reg_isp_load_register_w1r = 1;
			handle->miu->reg_isp_load_start_error_clear_w1r = 1;
			ShowRegs((intptr_t)handle->miu, 9);
			break;
		case 4: {
			int img_width;
			int img_height;
			int AE_X = 128;
			int AE_Y = 80;
			ISP_AEAWB_WIN win;
			ISP_AE_SUBWIN win0;
			ISP_AE_SUBWIN win1;
			EIS_CFG eis_cfg;
			IQ_ALSC_CFG alsc_cfg;

			handle->isp0_cfg->reg_isp_crop_width = 1920;
			handle->isp0_cfg->reg_isp_crop_high = 1080;
			img_width = handle->isp0_cfg->reg_isp_crop_width;
			img_height = handle->isp0_cfg->reg_isp_crop_high;
			win.u2BlkSize_x = img_width / AE_X;
			win.u2BlkSize_y = img_height / AE_Y;
			win.u2BlkNum_x = AE_X;
			win.u2BlkNum_y = AE_Y;
			win0.bEnable = FALSE;
			win0.u2Stawin_x_offset = 0;
			win0.u2Stawin_x_size = 128;
			win0.u2Stawin_y_offset = 0;
			win0.u2Stawin_y_size = 80;
			win1.bEnable = 32;
			win1.u2Stawin_x_offset = 20;
			win1.u2Stawin_x_size = 96;
			win1.u2Stawin_y_offset = 60;
			win1.u2Stawin_y_size = 0;
			ISP_AEAWB_StatsEnable(handle, TRUE);
			ISP_AEAWB_StatsMode(handle, 1);
			ISP_AE_SetWin(handle, win);
			ISP_AE_SetSubWinCfg(handle, eSUBWIN_0, win0);
			ISP_AE_SetSubWinCfg(handle, eSUBWIN_1, win1);
			eis_cfg.eis_en = 1;
			eis_cfg.eis_data_fmt = 0;
			eis_cfg.eis_sblock_blk = 0;
			eis_cfg.eis_dummy = 0;
			eis_cfg.eis_x_st = 0;
			eis_cfg.eis_y_st = 0;
			eis_cfg.eis_sblock_width = 640;
			eis_cfg.eis_sblock_height = 360;
			ISP_EIS_Enable(handle, TRUE);
			ISP_EIS_Config(handle, eis_cfg);
			memset(&alsc_cfg, 0, sizeof(alsc_cfg));
			alsc_cfg.data[0] = 1;
			alsc_cfg.data[1] = 1;
			alsc_cfg.data[2] = 1;
			alsc_cfg.data[3] = 15;
			alsc_cfg.data[4] = 15;
			alsc_cfg.data[5] = 60;
			alsc_cfg.data[6] = 67;
			alsc_cfg.data[7] = 5;
			ISP_IQ_ALSC_Cfg(handle, alsc_cfg);
			break;
		}
		case 5: {
			IQ_DENOISE_CFG nr_cfg;

			memset(&nr_cfg, 0, sizeof(nr_cfg));
			nr_cfg.dnr_en = 1;
			nr_cfg.dnr_lum_sh = 1;
			nr_cfg.dnr_filter_mode = 2;
			nr_cfg.dnr_filter_div0 = 1;
			nr_cfg.dnr_lum_table[0] = 4;
			nr_cfg.dnr_lum_table[1] = 4;
			nr_cfg.dnr_lum_table[2] = 4;
			nr_cfg.dnr_lum_table[3] = 4;
			nr_cfg.dnr_lum_table[4] = 4;
			nr_cfg.dnr_lum_table[5] = 4;
			nr_cfg.dnr_lum_table[6] = 4;
			nr_cfg.dnr_lum_table[7] = 4;
			nr_cfg.round_mode = 1;
			nr_cfg.sticky_solver_th = 1;
			nr_cfg.dnr_tabley[0] = 15;
			nr_cfg.dnr_tabley[1] = 13;
			nr_cfg.dnr_tabley[2] = 11;
			nr_cfg.dnr_tabley[3] = 9;
			nr_cfg.dnr_tabley[4] = 7;
			nr_cfg.dnr_tabley[5] = 5;
			nr_cfg.dnr_tabley[6] = 3;
			nr_cfg.dnr_tabley[7] = 1;
			nr_cfg.dnr_ofrm_sel = 10;
			nr_cfg.spike_nr_coef = 1;
			nr_cfg.p_thrd = 8;
			nr_cfg.p_thrd_1 = 8;
			nr_cfg.p_thrd_2 = 10;
			nr_cfg.p_thrd_3 = 32;
			nr_cfg.d_11_21_step = 32;
			nr_cfg.d_31_step = 3;
			nr_cfg.snr_std_low_thrd = 1;
			nr_cfg.snr_alpha_step = 15;
			nr_cfg.snr_table[0] = 4;
			nr_cfg.snr_table[1] = 4;
			nr_cfg.snr_table[2] = 4;
			nr_cfg.snr_table[3] = 4;
			nr_cfg.snr_table[4] = 4;
			nr_cfg.snr_table[5] = 4;
			nr_cfg.snr_table[6] = 2;
			nr_cfg.snr_table[7] = 1;
			nr_cfg.snr_table[8] = 1;
			nr_cfg.snr_table[9] = 1;
			nr_cfg.snr_table[10] = 1;
			nr_cfg.snr_table[11] = 1;
			nr_cfg.snr_table[12] = 1;
			nr_cfg.snr_table[13] = 1;
			nr_cfg.snr_table[14] = 1;
			nr_cfg.snr_table[15] = 1;
			nr_cfg.r_snr_strength_gain = 2;
			nr_cfg.r_snr_alpha_step = 2;
			nr_cfg.r_snr_table[0] = 2;
			ISP_IQ_DN_Spike_Cfg(handle, nr_cfg);
			ISP_IQ_DN_BSNR_Cfg(handle, nr_cfg);
			ISP_IQ_DN_NM_Cfg(handle, nr_cfg);
			ISP_IQ_DN_DNR_Cfg(handle, nr_cfg);
			break;
		}
		case 6:
			handle->isp0_cfg->reg_isp_sensor_rgb_in = 0;
			break;
		}
	}
	return 0;
}

int ISP_GetSenLineCnt(isp_handle_t *handle, int *cnt)
{
	*cnt = handle->isp0_cfg->reg_isp_sensor_line_cnt;
	return 0;
}

int ISP_isISPBusy(isp_handle_t *handle)
{
	return handle->isp0_cfg->reg_isp_busy;
}

int ISP_isFIFOFull(isp_handle_t *handle)
{
	return handle->isp0_cfg->reg_isp_fifo_ful;
}

int ISP_SetIspOutputLineCountInt(isp_handle_t *handle, volatile u32 Line)
{
	handle->isp0_cfg->reg_sw_specify_int_line = AT_MOST(Line, 0xfff);
	return 0;
}

int ISP_SetLineCountInt0(isp_handle_t *handle, u32 Line)
{
	handle->isp1_cfg->reg_isp_obc_line_cnt1 = AT_MOST(Line, 0xfff);
	return 0;
}

int ISP_SetLineCountInt1(isp_handle_t *handle, u32 Line)
{
	handle->isp1_cfg->reg_isp_obc_line_cnt2 = AT_MOST(Line, 0xfff);
	return 0;
}

int ISP_SetLineCountInt2(isp_handle_t *handle, u32 Line)
{
	handle->isp1_cfg->reg_isp_obc_line_cnt3 = AT_MOST(Line, 0xfff);
	return 0;
}

void ISP_SelDbgOut(isp_handle_t *handle, ISP_DBG_SEL mode)
{
	handle->isp0_cfg->reg_isp_debug_sel = mode;
}

u32 ISP_GetDgbOut(isp_handle_t *handle)
{
	return handle->isp0_cfg->reg_isp_debug | handle->isp0_cfg->reg_isp_debug_1 << 16;
}

int ISP_InitReg(isp_handle_t *handle)
{
	handle->isp0_cfg->reg_c_filter = 4;
	handle->isp0_cfg->reg_isp_r2y_cmc_en = 1;
	handle->isp0_cfg->reg_isp_r2y_y_add_16_post_en = 1;
	handle->isp0_cfg->reg_isp_r2y_cb_add_128_post_en = 1;
	handle->isp0_cfg->reg_isp_r2y_cr_add_128_post_en = 1;
	handle->isp0_cfg->reg_isp_r2y_rran = 0;
	handle->isp0_cfg->reg_isp_r2y_rran = 0;
	handle->isp0_cfg->reg_isp_r2y_coeff_11 = 0x1c2;
	handle->isp0_cfg->reg_isp_r2y_coeff_12 = 0x1e87;
	handle->isp0_cfg->reg_isp_r2y_coeff_13 = 0x1fb7;
	handle->isp0_cfg->reg_isp_r2y_coeff_21 = 0x107;
	handle->isp0_cfg->reg_isp_r2y_coeff_22 = 0x204;
	handle->isp0_cfg->reg_isp_r2y_coeff_23 = 100;
	handle->isp0_cfg->reg_isp_r2y_coeff_31 = 0x1f68;
	handle->isp0_cfg->reg_isp_r2y_coeff_32 = 0x1ed6;
	handle->isp0_cfg->reg_isp_r2y_coeff_33 = 0x1c2;
	handle->isp0_cfg->reg_demosaic_dvh_slope = 7;
	handle->isp0_cfg->reg_demosaic_dvh_thrd = 13;
	handle->isp0_cfg->reg_demosaic_cpxwei_slope = 1;
	handle->isp0_cfg->reg_demosaic_cpxwei_thrd = 0x27;
	handle->isp0_cfg->reg_nb_slope_m = 13;
	handle->isp0_cfg->reg_nb_slope_s = 4;
	handle->isp0_cfg->reg_cfai_en = 1;
	handle->isp0_cfg->reg_cfai_bypass = 0;
	handle->isp0_cfg->reg_cfai_dnr_gavg_ref_en = 0;
	handle->isp0_cfg->reg_cfai_dnr_en = 0;
	handle->isp0_cfg->reg_cfai_dnr_rb_ratio = 6;
	handle->isp0_cfg->reg_cfai_dnr_g_ratio = 5;
	handle->isp0_cfg->reg_isp_icp_ack_tie1 = 1;
	handle->isp3_cfg->reg_isp_ae_in_mode = 0;
	handle->isp3_cfg->reg_isp_awb_in_mode = 2;
	return 0;
}

int ISP_Suspend(isp_handle_t *handle)
{
	return 0;
}

int ISP_Resume(isp_handle_t *handle)
{
	return 0;
}

int ISP_MIPI_Initial(isp_handle_t *handle)
{
	return 0;
}

int ISP_InitHandle(isp_handle_t *handle)
{
	handle->AwbWin.u2BlkVaild_x = 4;
	handle->AwbWin.u2BlkVaild_y = 2;
	handle->AwbWin.u2BlkNum_x = 0x80;
	handle->AwbWin.u2BlkNum_y = 0x5a;
	return 0;
}





static int isp_reg_map(isp_handle_t *handle, volatile void *isp_mem)
{
	if (MsIoMapInit() != 0)
		return -1;
	handle->isp0_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_0);
	handle->isp1_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_1);
	handle->isp2_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_2);
	handle->isp3_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_3);
	handle->stats_alsc_dnr_cfg = handle->isp3_cfg;
	handle->isp4_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_4);
	handle->miu = handle->isp4_cfg;
	handle->isp5_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_5);
	handle->isp6_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_6);
	handle->dma_cfg = (volatile isp6_dma_cfg_t *)handle->isp6_cfg;
	handle->isp7_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_7);
	handle->pgen_cfg = (volatile isp7_pgen_cfg_t *)handle->isp7_cfg;
	handle->i2c_cfg = (volatile isp7_i2c_cfg_t *)((volatile u8 *)handle->isp7_cfg + 0x1e0);
	handle->isp8_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_8);
	handle->isp9_cfg = MsIoMapGetRiuBase(RIUBASE_ISP_9);
	return 0;
}

int isp_release(isp_handle_t *handle)
{
	if (handle) {
		if (handle->isp_dev) {
			IspSysClose(handle->isp_dev);
			handle->isp_dev = 0;
		}
		IspSysFree(handle);
	}
	return 0;
}

int isp_probe(void *handle, volatile void *isp_mem)
{
	isp_handle_t *isp_handle;
	int rc = 0;

	isp_handle = IspSysCalloc(1, sizeof(isp_handle_t));
	if (!isp_handle)
		return -1;
	rc = isp_reg_map(isp_handle, isp_mem);
	if (rc) {
		IspSysFree(isp_handle);
		return -1;
	}
	isp_handle->isp_dev = IspSysOpen(ISP_DEV, O_RDWR);
	ISP_InitHandle(isp_handle);
	ISP_InitReg(isp_handle);
	*(isp_handle_t **)handle = isp_handle;
	return rc;
}
