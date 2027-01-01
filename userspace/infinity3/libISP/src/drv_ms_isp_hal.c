#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "camlog.h"
#include "drv_ms_clkpad.h"
#include "drv_ms_isp_hal.h"
#include "drv_ms_rwcfg.h"
#include "isp_ioctl.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "version_info.h"

#define ISP_DEV "/dev/isp"
#define ISP_SYSFS "/sys/devices/soc0/soc/isp0/isp"
#define MEM_DEV "/dev/mem"
#define CMDQ_FIFO "/tmp/isp_cmdq"

#define IOCTL_ISP_GET_MEM_INFO _IO('I', 0x6)
#define ISP_GET_MEM_INFO_BASE 0
#define ISP_GET_MEM_INFO_AE 1
#define ISP_GET_MEM_INFO_AWB 2
#define ISP_GET_MEM_INFO_AF 3
#define ISP_GET_MEM_INFO_MOT 4
#define ISP_GET_MEM_INFO_HISTO 5
#define ISP_GET_MEM_INFO_RGBIR 6

#define ISP_MIU_BASE 0x20000000

#define ISP_INT_VS_SR (1 << 0)
#define ISP_INT_VE_SR (1 << 1)
#define ISP_INT_AE (1 << 2)
#define ISP_INT_AWB (1 << 3)
#define ISP_INT_AF (1 << 4)
#define ISP_INT_WDMA_DONE (1 << 5)
#define ISP_INT_SR_FIFO_FULL (1 << 6)
#define ISP_INT_VE_ISP (1 << 7)
#define ISP_INT_RDMA_DONE (1 << 8)
#define ISP_INT_SCL_VE (1 << 9)

#define ISP_FLAG_ROT 1
#define ISP_FLAG_DNR 2

#define AE_BLK_X 128
#define AE_BLK_Y 90
#define AE_STAT_ROWS 80

ISP_VERSION_INFO

void scl_ve_isr(void *data);

static isp_hal_handle_t *singleton;

static volatile ISP_RGBIR_STATS RGBIR_Stat;
static volatile ISP_AE_HISTX HISTO_Stat[2];
static volatile ISP_MOT_STATS MOT_Stat;
static volatile ISP_AF_STATS AF_Stat;
static ISP_AE_AVGS AE_Stat[AE_BLK_X * AE_BLK_Y];
static volatile ISP_AWB_STATIS AWB_Stat;
static volatile ISP_AWB_STATIS *pAWB_Stat;

u32 ae_done_cnt;

static void CleanupHandler(void *parm)
{
	ISP_LOG("[%s/%s] Thread cleanup handler\n", __FILE__, __FUNCTION__);
	unlink(CMDQ_FIFO);
}

static int pHal_RDMAEnable(isp_hal_handle_t *handle, bool enable)
{
	ISP_RDMAEnable(handle->isp_drv, enable);
	return 0;
}

static int pHal_RDMAAuto(isp_hal_handle_t *handle, bool enable)
{
	ISP_RDMAAuto(handle->isp_drv, enable);
	return 0;
}

static int pHal_RDMACfg(isp_hal_handle_t *handle, DMA_CFG cfg)
{
	if (ISP_RDMAisBusy(handle->isp_drv)) {
		ISP_ERR("RDMA Busy!\n");
		ISP_ERR("!!!!!!!!!!!RDMA Busy!\n");
		return -1;
	}
	ISP_RDMABaseAddr(handle->isp_drv, cfg.addr);
	ISP_RMUXSrc(handle->isp_drv, cfg.mux.rmux);
	ISP_SetISPCrop(handle->isp_drv, cfg.crop_win);
	ISP_RDMASetPitch(handle->isp_drv, cfg.pitch);
	ISP_RDMAAuto(handle->isp_drv, cfg.auto_mode);
	return 0;
}

static int pHal_RDMASwTrig(isp_hal_handle_t *handle, bool wait, u32 ms)
{
	if (ISP_RDMAisBusy(handle->isp_drv)) {
		ISP_ERR("!!!!!!!!!!!!!![%s:%d] RDMA Busy!\n", __FUNCTION__, __LINE__);
		return -1;
	}
	ISP_RDMASwTrig(handle->isp_drv);
	if (wait)
		return handle->pHal_WaitRDMADone(handle, ms);
	return 0;
}

static int pHal_RDMAReset(isp_hal_handle_t *handle)
{
	ISP_RDMAReset(handle->isp_drv);
	return 0;
}

static int pHal_WDMAEnable(isp_hal_handle_t *handle, bool enable)
{
	ISP_WDMAEnable(handle->isp_drv, enable);
	return 0;
}

static int pHal_WDMAAuto(isp_hal_handle_t *handle, bool enable)
{
	ISP_WDMAAuto(handle->isp_drv, enable);
	return 0;
}

static int pHal_WDMACfg(isp_hal_handle_t *handle, DMA_CFG cfg)
{
	if (ISP_WDMAisBusy(handle->isp_drv)) {
		ISP_ERR("[%s:%d] WDMA Busy!\n", __FUNCTION__, __LINE__);
		return -1;
	}
	ISP_WDMABaseAddr(handle->isp_drv, cfg.addr);
	ISP_WMUXSrc(handle->isp_drv, cfg.mux.wmux);
	ISP_SetWDMACrop(handle->isp_drv, cfg.crop_win);
	ISP_WDMASetPitch(handle->isp_drv, cfg.pitch);
	ISP_WDMAAuto(handle->isp_drv, cfg.auto_mode);
	return 0;
}

static int pHal_WDMASwTrig(isp_hal_handle_t *handle, bool wait, u32 ms)
{
	if (ISP_WDMAisBusy(handle->isp_drv)) {
		ISP_ERR("WDMA Busy!\n");
		ISP_ERR("!!!!!!!!!!!!!!!WDMA Busy!\n");
		return -1;
	}
	ISP_WDMASetHighPri(handle->isp_drv, TRUE);
	ISP_WDMAReqThd(handle->isp_drv, 0);
	ISP_WDMAReqHighPriThd(handle->isp_drv, 1);
	ISP_WDMAReqBustNum(handle->isp_drv, 15);
	ISP_VERBOSE("[%s] pISP_WDMASwTrig\n", __FUNCTION__);
	ISP_WDMASwTrig(handle->isp_drv);
	ISP_VERBOSE("[%s] pHal_WaitWDMADone\n", __FUNCTION__);
	if (wait)
		return handle->pHal_WaitWDMADone(handle, ms);
	return 0;
}

static int pHal_WDMAReset(isp_hal_handle_t *handle)
{
	ISP_WDMAReset(handle->isp_drv);
	return 0;
}

static int pHal_MLoadTableSet(isp_hal_handle_t *handle, ISP_MLOAD_ID idx, const u16 *table)
{
	void *address;

	pthread_mutex_lock(&handle->MutexMLoadDone);
	address = (char *)handle->mload_mem_cfg.pVirAddr + handle->mload_mem_cfg.u4Base[handle->mload_mem_cfg.uBufferIdx] +
		  handle->mload_mem_cfg.tblOffset[idx];
	memcpy(address, table, handle->mload_mem_cfg.tblRealSize[idx]);
	handle->mload_mem_cfg.bDirty[idx] = TRUE;
	pthread_mutex_unlock(&handle->MutexMLoadDone);
	return 0;
}

static int pHal_MLoadTableGet(isp_hal_handle_t *handle, ISP_MLOAD_ID idx, u16 *table)
{
	void *address;

	if (!table)
		return -1;
	address = (char *)handle->mload_mem_cfg.pVirAddr + handle->mload_mem_cfg.u4Base[handle->mload_mem_cfg.uBufferIdx] +
		  handle->mload_mem_cfg.tblOffset[idx];
	memcpy(table, address, handle->mload_mem_cfg.tblRealSize[idx]);
	return 0;
}

static int pHal_MLoadApply(isp_hal_handle_t *handle)
{
	volatile infinity3e_reg_isp4 *miu;
	unsigned long tbl_addr;
	int i, k;

	print_kmsg("mload+");
	pthread_mutex_lock(&handle->MutexMLoadDone);
	miu = handle->isp_drv->miu;
	miu->reg_isp_miu2sram_en = 0;
	miu->reg_isp_load_sw_rst = 0;
	miu->reg_isp_load_sw_rst = 1;
	miu->reg_isp_load_wait_hardware_ready_en = 1;
	miu->reg_isp_load_water_level = 0;
	for (i = eMLOAD_ID_NUM - 1; i >= 0; i--) {
		if (!handle->mload_mem_cfg.bDirty[i])
			continue;
		handle->mload_mem_cfg.bDirty[i] = FALSE;
		tbl_addr = handle->mload_mem_cfg.base_dmem.meminfo.phys +
			   handle->mload_mem_cfg.u4Base[handle->mload_mem_cfg.uBufferIdx] +
			   handle->mload_mem_cfg.tblOffset[i] - ISP_MIU_BASE;
		miu->reg_isp_sram_rw = 1;
		miu->reg_isp_load_sram_id = i;
		miu->reg_isp_load_st_addr = tbl_addr >> 4;
		miu->reg_isp_load_st_addr_1 = tbl_addr >> 20;
		miu->reg_isp_load_amount = (handle->mload_mem_cfg.tblRealSize[i] >> 1) - 1;
		miu->reg_isp_sram_st_addr = 0;
		miu->reg_isp_load_register_w1r = 1;
		for (k = 0; k < 32; k++)
			miu->reg_isp_load_register_w1r = 0;
	}
	miu->reg_isp_miu2sram_en = 1;
	miu->reg_isp_load_st_w1r = 1;
	pthread_mutex_unlock(&handle->MutexMLoadDone);
	print_kmsg("mload-");
	return 0;
}

#define MLOAD_TABLE(id, member) do { \
	handle->mload_mem_cfg.tblRealSize[id] = sizeof(((MLoadLayout *)0)->member); \
	handle->mload_mem_cfg.tblOffset[id] = offsetof(MLoadLayout, member); \
} while (0)

static int pHal_MLoadInitBuffer(isp_hal_handle_t *handle)
{
	void *mem = &handle->mload_mem_cfg;

	memset(&handle->mload_mem_cfg, 0, sizeof(handle->mload_mem_cfg));
	MLOAD_TABLE(eMLOAD_ID_ALSC_R_TBL, alsc_r);
	MLOAD_TABLE(eMLOAD_ID_ALSC_G_TBL, alsc_g);
	MLOAD_TABLE(eMLOAD_ID_ALSC_B_TBL, alsc_b);
	MLOAD_TABLE(eMLOAD_ID_LN_GMA12TO10_R, gamma12to10_r);
	MLOAD_TABLE(eMLOAD_ID_LN_GMA12TO10_G, gamma12to10_g);
	MLOAD_TABLE(eMLOAD_ID_LN_GMA12TO10_B, gamma12to10_b);
	MLOAD_TABLE(eMLOAD_ID_DP_TBL, dpc);
	MLOAD_TABLE(eMLOAD_ID_LN_GMA10TO10_R, gamma10to10_r);
	MLOAD_TABLE(eMLOAD_ID_LN_GMA10TO10_G, gamma10to10_g);
	MLOAD_TABLE(eMLOAD_ID_LN_GMA10TO10_B, gamma10to10_b);
	MLOAD_TABLE(eMLOAD_ID_FPN_OFFSET, fpn);

	handle->mload_mem_cfg.base_dmem.meminfo.length = sizeof(MLoadLayout);
	ISP_VERBOSE("[%s] MLoad Total Size = %d\n", __FUNCTION__, sizeof(MLoadLayout));
	strcpy((char *)handle->mload_mem_cfg.base_dmem.meminfo.name, "ISP_MLOAD");
	MsInitPhyVirBuffer(mem);
	handle->mload_mem_cfg.u4Base[0] = 0;
	handle->mload_mem_cfg.u4Base[1] = sizeof(MLoadLayout);
	handle->mload_mem_cfg.pVirAddr = (void *)handle->mload_mem_cfg.base_dmem.pVirAddr;
	memset(handle->mload_mem_cfg.pVirAddr, 0, handle->mload_mem_cfg.base_dmem.meminfo.length);
	return 0;
}

static int pHal_MLoadFreeBuffer(isp_hal_handle_t *handle)
{
	void *mem = &handle->mload_mem_cfg;

	return MsFreePhyVirBuffer(mem);
}

static int pHal_SetCCMCfg(isp_hal_handle_t *handle, ISP_CCM_CFG cfg)
{
	ISP_SetCCMCfg(handle->isp_drv, cfg);
	return 0;
}

static int pHal_GetCCMCfg(isp_hal_handle_t *handle, ISP_CCM_CFG *cfg)
{
	if (!cfg)
		return -1;
	ISP_GetCCMCfg(handle->isp_drv, cfg);
	return 0;
}

static int pHal_EdgeEnable(isp_hal_handle_t *handle, bool enable)
{
	return ISP_EdgeEnable(handle->isp_drv, enable);
}

static int pHal_SetISPCrop(isp_hal_handle_t *handle, ISP_CROP_WIN win)
{
	SENIF_BUS bus;

	handle->pHal_GetSensorBus(handle, &bus);
	win.width--;
	win.height--;
	if (win.x_start < 0)
		win.x_start = 0;
	if (win.y_start < 0)
		win.y_start = 0;
	if (win.width < 0)
		win.width = 0;
	if (win.height < 0)
		win.height = 0;
	return ISP_SetISPCrop(handle->isp_drv, win);
}

static int pHal_GetISPCrop(isp_hal_handle_t *handle, ISP_CROP_WIN *win)
{
	if (!win)
		return -1;
	ISP_GetISPCrop(handle->isp_drv, win);
	win->width++;
	win->height++;
	return 0;
}

static int pHal_SetWDMACrop(isp_hal_handle_t *handle, ISP_CROP_WIN win)
{
	return ISP_SetWDMACrop(handle->isp_drv, win);
}

static int pHal_GetWDMACrop(isp_hal_handle_t *handle, ISP_CROP_WIN *win)
{
	if (!win)
		return -1;
	return ISP_GetWDMACrop(handle->isp_drv, win);
}

static int pHal_ISPMasterEnable(isp_hal_handle_t *handle, bool enable)
{
	return ISP_ISPMasterEnable(handle->isp_drv, enable);
}

static int pHal_SenClkPol(isp_hal_handle_t *handle, CLK_POL pol)
{
	return ISP_SenClkPol(handle->isp_drv, pol);
}

static int pHal_SenPCLKDelay(isp_hal_handle_t *handle, int delay)
{
	return ISP_SenPCLKDelay(handle->isp_drv, delay);
}

static int pHal_SenHsyncPol(isp_hal_handle_t *handle, CLK_POL pol)
{
	return ISP_SenHsyncPol(handle->isp_drv, pol);
}

static int pHal_SenVsyncPol(isp_hal_handle_t *handle, CLK_POL pol)
{
	return ISP_SenVsyncPol(handle->isp_drv, pol);
}

static int pHal_GetSenHsyncPol(isp_hal_handle_t *handle, CLK_POL *pol)
{
	return ISP_GetSenHsyncPol(handle->isp_drv, pol);
}

static int pHal_GetSenVsyncPol(isp_hal_handle_t *handle, CLK_POL *pol)
{
	return ISP_GetSenVsyncPol(handle->isp_drv, pol);
}

static int pHal_SenDataType(isp_hal_handle_t *handle, SEN_DATATYPE type)
{
	return ISP_SenDataType(handle->isp_drv, type);
}

static int pHal_GetSenDataType(isp_hal_handle_t *handle, SEN_DATATYPE *type)
{
	return ISP_GetSenDataType(handle->isp_drv, type);
}

static int pHal_SenDataPrecision(isp_hal_handle_t *handle, ISP_DATAPRECISION fmt)
{
	return ISP_SenDataPrecision(handle->isp_drv, fmt);
}

static int pHal_GetSenDataPrecision(isp_hal_handle_t *handle, ISP_DATAPRECISION *fmt)
{
	return ISP_GetSenDataPrecision(handle->isp_drv, fmt);
}

static int pHal_SenLeftShift(isp_hal_handle_t *handle, SEN_LEFT_SHIFT shift)
{
	return ISP_SenLeftShift(handle->isp_drv, shift);
}

static int pHal_SenFmtConv(isp_hal_handle_t *handle, SEN_FMT_CONV_MODE method)
{
	return ISP_SenFmtConv(handle->isp_drv, method);
}

static int pHal_SenBayerFmt(isp_hal_handle_t *handle, SEN_BAYER bayer)
{
	return ISP_SenBayerFmt(handle->isp_drv, bayer);
}

static int pHal_SenRGBIRFmt(isp_hal_handle_t *handle, SEN_RGBIR RGBIR_ID)
{
	return ISP_SenRGBIRFmt(handle->isp_drv, RGBIR_ID);
}

static int pHal_SenYCOrder(isp_hal_handle_t *handle, SEN_YC_ORDER order)
{
	return ISP_SenYCOrder(handle->isp_drv, order);
}

static int pHal_SenVsyncDly(isp_hal_handle_t *handle, SEN_VSYNC_DLY delay)
{
	return ISP_SenVsyncDly(handle->isp_drv, delay);
}

static int pHal_SenHsyncDly(isp_hal_handle_t *handle, SEN_HSYNC_DLY delay)
{
	return ISP_SenHsyncDly(handle->isp_drv, delay);
}

static int pHal_SensorBus(isp_hal_handle_t *handle, SENIF_BUS type)
{
	return ISP_SensorBus(handle->isp_drv, type);
}

static int pHal_GetSensorBus(isp_hal_handle_t *handle, SENIF_BUS *type)
{
	return ISP_GetSensorBus(handle->isp_drv, (SIF_BUS *)type);
}

static int pHal_HsyncPipeDelayYCmode(isp_hal_handle_t *handle, int value)
{
	return ISP_HsyncPipeDelayYCmode(handle->isp_drv, value);
}

static int pHal_IQ_Init_Cfg(isp_hal_handle_t *handle)
{
	return ISP_IQ_Init_Cfg(handle->isp_drv);
}

static int pHal_IQ_DECOMP_Cfg(isp_hal_handle_t *handle, IQ_DECOMP_CFG cfg)
{
	return ISP_IQ_DECOMP_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_HDR16to12_Cfg(isp_hal_handle_t *handle, IQ_HDR16to12_CFG cfg)
{
	return ISP_IQ_HDR16to12_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_FPN_Cfg(isp_hal_handle_t *handle, IQ_FPN_CFG cfg)
{
	return ISP_IQ_FPN_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_SDC_Cfg(isp_hal_handle_t *handle, IQ_SDC_CFG cfg)
{
	return ISP_IQ_SDC_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_DPC_Cfg(isp_hal_handle_t *handle, IQ_DPC_CFG cfg)
{
	return ISP_IQ_DPC_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_GE_Cfg(isp_hal_handle_t *handle, IQ_GE_CFG cfg)
{
	return ISP_IQ_GE_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_ANTICT_Cfg(isp_hal_handle_t *handle, IQ_ANTICT_CFG cfg)
{
	return ISP_IQ_ANTICT_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_RGBIR_Cfg(isp_hal_handle_t *handle, IQ_RGBIR_CFG cfg)
{
	return ISP_IQ_RGBIR_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_OBC_Cfg(isp_hal_handle_t *handle, IQ_OBC_CFG cfg)
{
	return ISP_IQ_OBC_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_GAMA_C2A_ISP_Cfg(isp_hal_handle_t *handle, IQ_GAMA_C2A_ISP_CFG cfg)
{
	return ISP_IQ_GAMA_C2A_ISP_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_LSC_Cfg(isp_hal_handle_t *handle, IQ_LSC_CFG cfg)
{
	return ISP_IQ_LSC_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_ALSC_Cfg(isp_hal_handle_t *handle, IQ_ALSC_CFG cfg)
{
	return ISP_IQ_ALSC_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_BDNR_Cfg(isp_hal_handle_t *handle, IQ_BDNR_CFG cfg)
{
	return ISP_IQ_BDNR_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_SpikeNR_Cfg(isp_hal_handle_t *handle, IQ_SpikeNR_CFG cfg)
{
	return ISP_IQ_SpikeNR_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_BSNR_Cfg(isp_hal_handle_t *handle, IQ_BSNR_CFG cfg)
{
	return ISP_IQ_BSNR_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_NM_Cfg(isp_hal_handle_t *handle, IQ_NM_CFG cfg)
{
	return ISP_IQ_NM_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_DM_Cfg(isp_hal_handle_t *handle, IQ_DM_CFG cfg)
{
	return ISP_IQ_DM_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_PostDN_Cfg(isp_hal_handle_t *handle, IQ_PostDN_CFG cfg)
{
	return ISP_IQ_PostDN_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_FalseColor_Cfg(isp_hal_handle_t *handle, IQ_FalseColor_CFG cfg)
{
	return ISP_IQ_FalseColor_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_GAMA_A2A_ISP_Cfg(isp_hal_handle_t *handle, IQ_GAMA_A2A_ISP_CFG cfg)
{
	return ISP_IQ_GAMA_A2A_ISP_Cfg(handle->isp_drv, cfg);
}

static int pHal_IQ_WBG_Cfg(isp_hal_handle_t *handle, IQ_WBG_CFG wbg)
{
	return ISP_IQ_WBG_Cfg(handle->isp_drv, wbg);
}

static int pHal_IQ_CsTk_Cfg(isp_hal_handle_t *handle, IQ_CSTK_CFG cstk)
{
	return ISP_IQ_CsTk_Cfg(handle->isp_drv, cstk);
}

static int pHal_IQ_DN_Spike_Cfg(isp_hal_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return ISP_IQ_DN_Spike_Cfg(handle->isp_drv, denoise);
}

static int pHal_IQ_DN_BSNR_Cfg(isp_hal_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return ISP_IQ_DN_BSNR_Cfg(handle->isp_drv, denoise);
}

static int pHal_IQ_DN_NM_Cfg(isp_hal_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	return ISP_IQ_DN_NM_Cfg(handle->isp_drv, denoise);
}

static int pHal_IQ_DN_DNR_Cfg(isp_hal_handle_t *handle, IQ_DENOISE_CFG denoise)
{
	if (handle->isp_flag & ISP_FLAG_DNR)
		return ISP_IQ_DN_DNR_Cfg(handle->isp_drv, denoise);
	ISP_ERR("DNR function not available.\n");
	return -1;
}

static int pHal_IQ_CFAi_Cfg(isp_hal_handle_t *handle, IQ_CFAI_CFG CFAi)
{
	return ISP_IQ_CFAI_Cfg(handle->isp_drv, CFAi);
}

static int pHal_IQ_CFAi_NR_Cfg(isp_hal_handle_t *handle, IQ_CFAI_NR_CFG CFAi_NR)
{
	return ISP_IQ_CFAI_NR_Cfg(handle->isp_drv, CFAi_NR);
}

static int pHal_IQ_Gamma_Cfg(isp_hal_handle_t *handle, ISP_GAMMA_CFG cfg)
{
	return ISP_GammaCfg(handle->isp_drv, cfg);
}

static int pHal_IQEnable(isp_hal_handle_t *handle, ISP_IQ_BLK blk, u8 enable)
{
	return 0;
}

static int pHal_GetIQEnable(isp_hal_handle_t *handle, ISP_IQ_BLK blk)
{
	return ISP_GetIQEnable(handle->isp_drv, blk);
}

static int pHal_ClearAEAWBStats(isp_hal_handle_t *handle)
{
	return ISP_ClearAEAWBStats(handle->isp_drv);
}

static int pHal_EnableISP(isp_hal_handle_t *handle, bool enable)
{
	ISP_DisableISPDPClk(handle->isp_drv, enable == FALSE);
	return ISP_EnableISP(handle->isp_drv, enable);
}

static int pHal_BypassISP(isp_hal_handle_t *handle, bool enable)
{
	return ISP_BypassISP(handle->isp_drv, enable);
}

static int pHal_EnableSensor(isp_hal_handle_t *handle, bool enable)
{
	return ISP_EnableSensor(handle->isp_drv, enable);
}

static int pHal_SWReset(isp_hal_handle_t *handle, bool enable)
{
	return ISP_SWReset(handle->isp_drv, enable);
}

static int pHal_SensorSWReset(isp_hal_handle_t *handle, bool enable)
{
	return ISP_SensorSWReset(handle->isp_drv, enable);
}

static int pHal_SensorPowerDown(isp_hal_handle_t *handle, bool enable)
{
	return ISP_SensorPowerDown(handle->isp_drv, enable);
}

static int pHal_SensorEnableMCLK(isp_hal_handle_t *handle, bool enable)
{
	return ISP_SensorEnableMCLK(handle->isp_drv, enable);
}

static int pHal_3DSensorReset(isp_hal_handle_t *handle, int idx, bool reset)
{
	return ISP_3DSensorReset(handle->isp_drv, idx, reset);
}

static int pHal_3DSensorPowerOff(isp_hal_handle_t *handle, int idx, bool powerdn)
{
	return ISP_3DSensorPowerOff(handle->isp_drv, idx, powerdn);
}

static int pHal_InputEnable(isp_hal_handle_t *_this, bool en)
{
	return ISP_InputEnable(_this->isp_drv, en);
}

static int pHal_CaliOBC_Update(isp_hal_handle_t *handle, IQ_OBC_CFG *obc)
{
	return 0;
}

static int pHal_CaliLSC_Update(isp_hal_handle_t *handle, IQ_LSC_CFG lsc)
{
	return 0;
}

#define ALSC_POINTS 4209
#define ALSC_TBL_SIZE (ALSC_POINTS * sizeof(u16))
#define ALSC_R_TBL(alsc) (&(alsc)->data[22])
#define ALSC_G_TBL(alsc) (ALSC_R_TBL(alsc) + ALSC_TBL_SIZE)
#define ALSC_B_TBL(alsc) (ALSC_G_TBL(alsc) + ALSC_TBL_SIZE)

static int pHal_CaliALSC_Update(isp_hal_handle_t *handle, IQ_ALSC_CFG *alsc, u8 tid)
{
	u16 asyc_tbl[3][ALSC_POINTS];

	ISP_DBG("[%s] Start\n", __FUNCTION__);
	cfg_getcfgbyenum(DBG_IQ_ALSC_R_GAIN_TABLE, asyc_tbl);
	memcpy(asyc_tbl[tid], ALSC_R_TBL(alsc), ALSC_TBL_SIZE);
	cfg_setcfgbyenum(DBG_IQ_ALSC_R_GAIN_TABLE, asyc_tbl);
	cfg_getcfgbyenum(DBG_IQ_ALSC_G_GAIN_TABLE, asyc_tbl);
	memcpy(asyc_tbl[tid], ALSC_G_TBL(alsc), ALSC_TBL_SIZE);
	cfg_setcfgbyenum(DBG_IQ_ALSC_G_GAIN_TABLE, asyc_tbl);
	cfg_getcfgbyenum(DBG_IQ_ALSC_B_GAIN_TABLE, asyc_tbl);
	memcpy(asyc_tbl[tid], ALSC_B_TBL(alsc), ALSC_TBL_SIZE);
	cfg_setcfgbyenum(DBG_IQ_ALSC_B_GAIN_TABLE, asyc_tbl);
	ISP_DBG("[%s] Copy Done\n", __FUNCTION__);

	handle->pHal_MLoadTableSet(handle, eMLOAD_ID_ALSC_R_TBL, (const u16 *)ALSC_R_TBL(alsc));
	handle->pHal_MLoadTableSet(handle, eMLOAD_ID_ALSC_G_TBL, (const u16 *)ALSC_G_TBL(alsc));
	handle->pHal_MLoadTableSet(handle, eMLOAD_ID_ALSC_B_TBL, (const u16 *)ALSC_B_TBL(alsc));
	handle->pHal_MLoadApply(handle);
	handle->pHal_WaitMloadDone(handle, 5000);
	ISP_DBG("[%s] Mload Done\n", __FUNCTION__);
	ISP_DBG("[%s] UpdateCFG Done\n", __FUNCTION__);
	return 0;
}

static int pHal_GetDebugInfoByItem(isp_hal_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	return 0;
}

static int pHal_SetDebugInfoByItem(isp_hal_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	return 0;
}

static int pHal_GetParamFromCfg(isp_hal_handle_t *handle)
{
	return 0;
}

static int pHal_SetParamToCfg(isp_hal_handle_t *handle)
{
	return 0;
}

static int pHal_AE_SetWin(isp_hal_handle_t *handle, ISP_AEAWB_WIN win)
{
	return ISP_AE_SetWin(handle->isp_drv, win);
}

static int pHal_AE_GetWin(isp_hal_handle_t *handle, ISP_AEAWB_WIN *win)
{
	return ISP_AE_GetWin(handle->isp_drv, win);
}

static int pHal_AE_SetIntLine(isp_hal_handle_t *handle, int line)
{
	return ISP_AE_SetIntBlockRowNum(handle->isp_drv, line);
}

static int pHal_AE_SetSubWinCfg(isp_hal_handle_t *handle, ISP_AE_SUBWIN_IDX idx, ISP_AE_SUBWIN win)
{
	ISP_HISTO_ATTR histo_attr;
	ISP_HISTO_WIN histo_w;

	histo_attr.u2BlkNum_x = AE_BLK_X;
	histo_attr.u2BlkNum_y = AE_BLK_Y;
	histo_attr.u2BlkSize_x = handle->isp_drv->ImgRect.width / AE_BLK_X;
	histo_attr.u2BlkSize_y = handle->isp_drv->ImgRect.height / AE_BLK_Y;
	histo_attr.u2Blk_h_offset = (handle->isp_drv->ImgRect.width - histo_attr.u2BlkSize_x * AE_BLK_X + 1) / 2;
	histo_attr.u2Blk_v_offset = (handle->isp_drv->ImgRect.height - histo_attr.u2BlkSize_y * AE_BLK_Y + 1) / 2;
	histo_attr.acc_sft = 0;
	histo_w.u2Stawin_x_offset = win.u2Stawin_x_offset;
	histo_w.u2Stawin_x_size = win.u2Stawin_x_size;
	histo_w.u2Stawin_y_offset = win.u2Stawin_y_offset;
	histo_w.u2Stawin_y_size = win.u2Stawin_y_size;
	ISP_HISTO_StatsEnable(handle->isp_drv, win.bEnable, idx);
	ISP_HISTO_SetAttr(handle->isp_drv, &histo_attr);
	return ISP_HISTO_SetWins(handle->isp_drv, &histo_w, idx);
}

static int pHal_AE_SetRGBIRWin(isp_hal_handle_t *handle, ISP_AE_SUBWIN win)
{
	int width = handle->isp_drv->ImgRect.width;
	int height = handle->isp_drv->ImgRect.height;
	ISP_RGBIR_WIN rgbir_win;

	rgbir_win.blk_width = width / AE_BLK_X - 1 - width / AE_BLK_X % 2;
	rgbir_win.blk_height = height / AE_BLK_Y - 1 - height / AE_BLK_Y % 2;
	rgbir_win.blk_x_offset = (width - (rgbir_win.blk_width + 1) * AE_BLK_X) / 2;
	rgbir_win.blk_y_offset = (height - (rgbir_win.blk_height + 1) * AE_BLK_Y) / 2;
	rgbir_win.roi_x_offset = win.u2Stawin_x_offset;
	rgbir_win.roi_x_size = win.u2Stawin_x_size - 1;
	rgbir_win.roi_y_offset = win.u2Stawin_y_offset;
	rgbir_win.roi_y_size = win.u2Stawin_y_size - 1;
	rgbir_win.roi_div = 65536 / ((rgbir_win.blk_width + 1) * (rgbir_win.blk_height + 1) >> 2);
	ISP_RGBIR_SetWins(handle->isp_drv, &rgbir_win);
	return ISP_RGBIR_StatsEnable(handle->isp_drv, TRUE);
}

static int pHal_AE_GetStatsAddr(isp_hal_handle_t *handle, ISP_AE_AVGS **pAddr)
{
	*pAddr = AE_Stat;
	return 0;
}

static int pHal_AE_GetStatsPtr(isp_hal_handle_t *handle, ISP_AE_AVGS **pAddr, u32 *blk_x, u32 *blk_y)
{
	ISP_AEAWB_WIN win;

	handle->pHal_AE_GetWin(handle, &win);
	if (pAddr)
		*pAddr = AE_Stat;
	if (blk_x)
		*blk_x = win.u2BlkNum_x;
	if (blk_y)
		*blk_y = win.u2BlkNum_y;
	return 0;
}

static int pHal_AE_SetISPDigitalGain(isp_hal_handle_t *handle, u32 u4Gainx1024)
{
	handle->u4ISPDigitalGain = u4Gainx1024 > 0x400 ? u4Gainx1024 : 0x400;
	if (handle->u4ISPDigitalGain > 0x3fff)
		handle->u4ISPDigitalGain = 0x3fff;
	ISP_AE_SetDgain(handle->isp_drv, 1, u4Gainx1024);
	return 0;
}

static int _pHal_AE_BackupStats(isp_hal_handle_t *handle)
{
	pthread_mutex_lock(&handle->MutexAEStatsDone);
	memcpy(AE_Stat, handle->isp_mem_cfg.ae, sizeof(AE_Stat));
	pthread_mutex_unlock(&handle->MutexAEStatsDone);
	return 0;
}

static int pHal_AEAWB_StatsEnable(isp_hal_handle_t *handle, bool enable)
{
	return ISP_AEAWB_StatsEnable(handle->isp_drv, enable);
}

static int pHal_AEAWB_StatsMode(isp_hal_handle_t *handle, ISP_AEAWB_STATS_MODE mode)
{
	return ISP_AEAWB_StatsMode(handle->isp_drv, mode);
}

static int pHal_AWB_SetWin(isp_hal_handle_t *handle, ISP_AWB_WIN win)
{
	return ISP_AWB_SetWin(handle->isp_drv, handle->isp_drv->ImgRect, win);
}

static int pHal_AWB_SourceSelection(isp_hal_handle_t *handle, ISP_AWB_SOURCE_SELECTION eSource)
{
	return ISP_AWB_SourceSelection(handle->isp_drv, eSource);
}

static int pHal_AWB_GetStats(isp_hal_handle_t *handle, ISP_AWB_AVGS *stats, int len)
{
	int i, j, idx;

	if (!pAWB_Stat)
		return -1;
	if (!stats || len < (int)(AE_BLK_X * AE_BLK_Y)) {
		ISP_ERR("[%s] stats:0x%08x , size=%d\n", __FUNCTION__, (u32)stats, len);
		return -1;
	}
	for (i = 0; i < AE_BLK_Y; i++) {
		for (j = 0; j < AE_BLK_X; j++) {
			idx = i * AE_BLK_X + j;
			stats[idx].uAvgR = pAWB_Stat->uRow[i].Avgs[j].uAvgR;
			stats[idx].uAvgG = pAWB_Stat->uRow[i].Avgs[j].uAvgG;
			stats[idx].uAvgB = pAWB_Stat->uRow[i].Avgs[j].uAvgB;
		}
	}
	return 0;
}

static int pHal_AWB_GetStatsPtr(isp_hal_handle_t *handle, ISP_AWB_AVGS **ptr, u32 *blk_x, u32 *blk_y)
{
	*blk_x = AE_BLK_X;
	*blk_y = AE_BLK_Y;
	*ptr = handle->isp_mem_cfg.awb;
	return 0;
}

static int _pHal_AWB_GetStats(isp_hal_handle_t *handle)
{
	pAWB_Stat = handle->isp_mem_cfg.awb;
	return 0;
}

static int pHal_AF_StatsEnable(isp_hal_handle_t *handle, bool enable)
{
	return ISP_AF_StatsEnable(handle->isp_drv, enable);
}

static int pHal_AF_SetStatsMode(isp_hal_handle_t *handle, ISP_AF_STATS_MODE mode)
{
	return ISP_AF_SetStatsMode(handle->isp_drv, mode);
}

static int pHal_AF_GetNumWins(isp_hal_handle_t *handle, volatile int *num)
{
	return ISP_AF_GetNumWins(handle->isp_drv, num);
}

static int pHal_AF_SetWins(isp_hal_handle_t *handle, ISP_AF_WIN win, int idx)
{
	return ISP_AF_SetWins(handle->isp_drv, win, idx);
}

static int pHal_AF_GetWins(isp_hal_handle_t *handle, volatile ISP_AF_WIN *win, int idx)
{
	return ISP_AF_GetWins(handle->isp_drv, win, idx);
}

static int Hal_AF_BackupStats(isp_hal_handle_t *handle)
{
	memcpy((void *)&AF_Stat, handle->isp_mem_cfg.af, sizeof(AF_Stat));
	return 0;
}

static int pHal_AF_GetStats(isp_hal_handle_t *handle, volatile ISP_AF_STATS *stats, int idx)
{
	if (stats)
		memcpy((void *)stats, (void *)&AF_Stat, sizeof(AF_Stat));
	return 0;
}

static int pHal_AF_SetFilterAttr(isp_hal_handle_t *handle, ISP_AF_FILTER_ATTR attr)
{
	return ISP_AF_SetFilterAttr(handle->isp_drv, attr);
}

static int pHal_AF_GetFilterAttr(isp_hal_handle_t *handle, ISP_AF_FILTER_ATTR *attr)
{
	return ISP_AF_GetFilterAttr(handle->isp_drv, attr);
}

static int pHal_MOT_StatsEnable(isp_hal_handle_t *handle, bool enable)
{
	return ISP_MOT_StatsEnable(handle->isp_drv, enable);
}

static int pHal_MOT_BackupStats(isp_hal_handle_t *handle)
{
	memcpy((void *)&MOT_Stat, handle->isp_mem_cfg.mot, sizeof(MOT_Stat));
	return 0;
}

static int pHal_MOT_SetAttr(isp_hal_handle_t *handle, ISP_MOT_ATTR attr)
{
	return ISP_MOT_SetAttr(handle->isp_drv, attr);
}

static int pHal_MOT_GetStats(isp_hal_handle_t *handle, volatile ISP_MOT_STATS *stats, int idx)
{
	if (stats)
		memcpy((void *)stats, (void *)&MOT_Stat, sizeof(MOT_Stat));
	return 0;
}

static int pHal_HISTO_StatsEnable(isp_hal_handle_t *handle, bool enable, int idx)
{
	return ISP_HISTO_StatsEnable(handle->isp_drv, enable, idx);
}

static int pHal_HISTO_BackupStats(isp_hal_handle_t *handle)
{
	memcpy((void *)HISTO_Stat, handle->isp_mem_cfg.histo, sizeof(HISTO_Stat));
	return 0;
}

static int pHal_HISTO_GetStats(isp_hal_handle_t *handle, volatile ISP_AE_HISTX *stats, int idx)
{
	if (stats)
		memcpy((void *)stats, (void *)&HISTO_Stat[idx], sizeof(HISTO_Stat[idx]));
	return 0;
}

static int pHal_HISTO_GetStatsPtr(isp_hal_handle_t *handle, ISP_AE_HISTX **stats, int idx)
{
	if (stats)
		*stats = (ISP_AE_HISTX *)&HISTO_Stat[idx];
	return 0;
}

static int pHal_HISTO_SetWins(isp_hal_handle_t *handle, const ISP_HISTO_WIN *win, int idx)
{
	return ISP_HISTO_SetWins(handle->isp_drv, win, idx);
}

static int pHal_HISTO_GetWins(isp_hal_handle_t *handle, ISP_HISTO_WIN *win, int idx)
{
	return ISP_HISTO_GetWins(handle->isp_drv, win, idx);
}

static int pHal_HISTO_SetAttr(isp_hal_handle_t *handle, const ISP_HISTO_ATTR *attr)
{
	return ISP_HISTO_SetAttr(handle->isp_drv, attr);
}

static int pHal_RGBIR_BackupStats(isp_hal_handle_t *handle)
{
	memcpy((void *)&RGBIR_Stat, handle->isp_mem_cfg.rgbir, sizeof(RGBIR_Stat));
	return 0;
}

static int pHal_RGBIR_StatsEnable(isp_hal_handle_t *handle, bool enable)
{
	return ISP_RGBIR_StatsEnable(handle->isp_drv, enable);
}

static int pHal_RGBIR_GetStats(isp_hal_handle_t *handle, volatile ISP_RGBIR_STATS *stats)
{
	if (stats)
		memcpy((void *)stats, (void *)&RGBIR_Stat, sizeof(RGBIR_Stat));
	return 0;
}

static int pHal_RGBIR_SetWins(isp_hal_handle_t *handle, ISP_RGBIR_WIN *win)
{
	return ISP_RGBIR_SetWins(handle->isp_drv, win);
}

static int pHal_RGBIR_GetWins(isp_hal_handle_t *handle, ISP_RGBIR_WIN *win)
{
	return ISP_RGBIR_GetWins(handle->isp_drv, win);
}

static int pHal_RGBIR_SetAttr(isp_hal_handle_t *handle, ISP_RGBIR_ATTR *attr)
{
	return ISP_RGBIR_SetAttr(handle->isp_drv, attr);
}

static int pHal_EIS_Enable(isp_hal_handle_t *handle, bool enable)
{
	ISP_EIS_Enable(handle->isp_drv, enable);
	return 0;
}

static int pHal_EIS_GetStatus(isp_hal_handle_t *handle, bool *enable)
{
	ISP_EIS_GetStatus(handle->isp_drv, enable);
	return 0;
}

static int pHal_EIS_Config(isp_hal_handle_t *handle, EIS_CFG strCFG)
{
	ISP_EIS_Config(handle->isp_drv, strCFG);
	return 0;
}

static int pHal_InitHw(isp_hal_handle_t *handle)
{
	SENIF_BUS bus;
	ISP_CROP_WIN crop_win;

	ISP_LatchMode(handle->isp_drv, FALSE);
	ISP_Kernel_GatedClk(handle->isp_drv, FALSE);
	ISP_Raw_GatedClk(handle->isp_drv, TRUE);
	ISP_ISPDP_GatedClk(handle->isp_drv, FALSE);
	ISP_EnableSensor(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, FALSE);
	ISP_SensorSWReset(handle->isp_drv, TRUE);
	ISP_SensorSWReset(handle->isp_drv, FALSE);
	ISP_SensorPowerDown(handle->isp_drv, FALSE);
	ISP_EnableDblBuf(handle->isp_drv, FALSE);
	handle->pHal_SenFmtConv(handle, SEN_10TO12_11200);
	ISP_IQEnable(handle->isp_drv, IQ_OBC, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_LSC, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_CROSSTALK, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_DPC, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_SPIKE_NR, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_MEAN_FILTER, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_NOISE_MASKING, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_FALSECOLOR, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_CFAi_NR, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_DNR, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_CCM, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_GAMMA_RAW_LC, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_GAMMA_RGB_LC, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_GAMMA, FALSE);
	ISP_IQEnable(handle->isp_drv, IQ_ALSC, FALSE);
	ISP_SenDataPrecision(handle->isp_drv, ISP_DATAPRECISION_10);
	ISP_SenDataType(handle->isp_drv, SEN_DATATYPE_BAYER);
	ISP_SenHsyncPol(handle->isp_drv, 0);
	ISP_SenVsyncPol(handle->isp_drv, 0);
	handle->pHal_GetSensorBus(handle, &bus);
	crop_win.x_start = 0;
	crop_win.y_start = 0;
	crop_win.width = 1280 - 1;
	crop_win.height = 800 - 1;
	ISP_SetISPCrop(handle->isp_drv, crop_win);
	ISP_RDMAEnable(handle->isp_drv, FALSE);
	ISP_WDMAEnable(handle->isp_drv, FALSE);
	ISP_RMUXSrc(handle->isp_drv, ISP_RMUX_SIF);
	ISP_WMUXSrc(handle->isp_drv, ISP_WMUX_ISP);
	ISP_DisableISPDPClk(handle->isp_drv, FALSE);
	ISP_DisableRawDNClk(handle->isp_drv, FALSE);
	ISP_EnableISP(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, FALSE);
	return 0;
}

static int pHal_PowerOn(isp_hal_handle_t *handle)
{
	pHal_InitHw(handle);
	ISP_SensorEnableMCLK(handle->isp_drv, TRUE);
	ISP_EnableSensor(handle->isp_drv, TRUE);
	ISP_SensorSWReset(handle->isp_drv, TRUE);
	ISP_SensorSWReset(handle->isp_drv, FALSE);
	return 0;
}

static int pHal_PowerOff(isp_hal_handle_t *handle)
{
	ISP_SWReset(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, FALSE);
	ISP_DisableISPDPClk(handle->isp_drv, TRUE);
	ISP_DisableRawDNClk(handle->isp_drv, TRUE);
	ISP_EnableISP(handle->isp_drv, FALSE);
	ISP_SensorEnableMCLK(handle->isp_drv, FALSE);
	ISP_EnableSensor(handle->isp_drv, FALSE);
	return 0;
}

static int pHal_Suspend(isp_hal_handle_t *handle)
{
	ISP_DisableISPDPClk(handle->isp_drv, TRUE);
	ISP_DisableRawDNClk(handle->isp_drv, TRUE);
	ISP_SensorEnableMCLK(handle->isp_drv, FALSE);
	ISP_Suspend(handle->isp_drv);
	return 0;
}

static int pHal_Resume(isp_hal_handle_t *handle)
{
	ISP_Resume(handle->isp_drv);
	ISP_DisableISPDPClk(handle->isp_drv, FALSE);
	ISP_DisableRawDNClk(handle->isp_drv, FALSE);
	ISP_SensorEnableMCLK(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, FALSE);
	handle->pHal_Reset(handle);
	return 0;
}

static int pHal_Reset(isp_hal_handle_t *handle)
{
	return 0;
}

static int pHal_OutputSuspend(isp_hal_handle_t *handle)
{
	ISP_ISPDP_GatedClk(handle->isp_drv, TRUE);
	return 0;
}

static int pHal_OutputResume(isp_hal_handle_t *handle)
{
	ISP_ISPDP_GatedClk(handle->isp_drv, FALSE);
	ISP_SWReset(handle->isp_drv, TRUE);
	ISP_SWReset(handle->isp_drv, FALSE);
	return 0;
}

#define NSEC_PER_SEC 1000000000LL

static inline void hal_deadline(struct timespec *ts, long ms)
{
	long long time;

	clock_gettime(CLOCK_REALTIME, ts);
	time = ts->tv_nsec + (long long)ms * 1000000;
	ts->tv_sec += time / NSEC_PER_SEC;
	ts->tv_nsec = time % NSEC_PER_SEC;
}

static int pHal_WaitVStartSR(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexVSSRDone);
	rc = pthread_cond_timedwait(&handle->CondVSSRDone, &handle->MutexVSSRDone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexVSSRDone);
	return rc;
}

static int pHal_WaitVEndISP(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexVEISPDone);
	rc = pthread_cond_timedwait(&handle->CondVEISPDone, &handle->MutexVEISPDone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexVEISPDone);
	return rc;
}

static int pHal_WaitVEndSR(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexVESRDone);
	rc = pthread_cond_timedwait(&handle->CondVESRDone, &handle->MutexVESRDone, &ts);
	if (rc) {
		if (rc == ETIMEDOUT)
			ISP_ERR("[%s] Timeout!!\n", __FUNCTION__);
		else
			ISP_ERR("[%s]Error %d!!\n", __FUNCTION__, rc);
	}
	pthread_mutex_unlock(&handle->MutexVESRDone);
	return rc;
}

static int pHal_WaitWDMADone(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexWDMADone);
	rc = pthread_cond_timedwait(&handle->CondWDMADone, &handle->MutexWDMADone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexWDMADone);
	return rc;
}

static int pHal_WaitRDMADone(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexRDMADone);
	rc = pthread_cond_timedwait(&handle->CondRDMADone, &handle->MutexRDMADone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexRDMADone);
	return rc;
}

static int pHal_WaitAF(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexAFDone);
	rc = pthread_cond_timedwait(&handle->CondAFDone, &handle->MutexAFDone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexAFDone);
	return rc;
}

static int pHal_WaitAE(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexAEDone);
	rc = pthread_cond_timedwait(&handle->CondAEDone, &handle->MutexAEDone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexAEDone);
	return rc;
}

static int pHal_WaitAWB(isp_hal_handle_t *handle, long ms)
{
	struct timespec ts;
	int rc;

	hal_deadline(&ts, ms);
	pthread_mutex_lock(&handle->MutexAWBDone);
	rc = pthread_cond_timedwait(&handle->CondAWBDone, &handle->MutexAWBDone, &ts);
	if (rc && rc != ETIMEDOUT)
		ISP_ERR("[%s:%d]Error %d!!\n", __FUNCTION__, __LINE__, rc);
	pthread_mutex_unlock(&handle->MutexAWBDone);
	return rc;
}

static int pHal_WaitMloadDone(isp_hal_handle_t *handle, long us_count)
{
	u8 time_out = 1;
	int i;

	for (i = 0; i < us_count; i++) {
		if (ISP_MloadDone(handle->isp_drv)) {
			time_out = 0;
			break;
		}
		usleep(1);
	}
	if (time_out) {
		ISP_ERR("[%s] Wait %d us, TimeOut: %d, Done:%d, Status: %d, full:%d\n", __FUNCTION__,
			(int)us_count, time_out, ISP_MloadDone(handle->isp_drv),
			handle->isp_drv->miu->reg_isp_load_start_error,
			handle->isp_drv->miu->reg_isp_load_register_non_full);
		return -1;
	}
	pthread_mutex_lock(&handle->MutexMLoadDone);
	handle->isp_drv->miu->reg_isp_miu2sram_en = 0;
	pthread_mutex_unlock(&handle->MutexMLoadDone);
	return 0;
}

static int pHal_SetTaskOrder(isp_hal_handle_t *handle, INT_TASK_ORDER taskorder)
{
	ISP_VERBOSE("[%s:%d] Length:%d, order 0/1/2:%d,%d,%d !!\n", __FUNCTION__, __LINE__, taskorder.RunLength,
		    taskorder.Orders[0], taskorder.Orders[1], taskorder.Orders[2]);
	handle->strTaskOrder = taskorder;
	return 0;
}

static int pHal_GetTaskOrder(isp_hal_handle_t *handle, INT_TASK_ORDER *taskorder)
{
	*taskorder = handle->strTaskOrder;
	return 0;
}

static int pHal_ISRVsyncStartSR(isp_hal_handle_t *handle);
static int pHal_ISRVsyncEndSR(isp_hal_handle_t *handle);
static int pHal_ISRAE(isp_hal_handle_t *handle);
static int pHal_ISRAWB(isp_hal_handle_t *handle);
static int pHal_ISRAF(isp_hal_handle_t *handle);
static int pHal_ISRVsyncEndISP(isp_hal_handle_t *handle);
static int pHal_ISRWDMADone(isp_hal_handle_t *handle);
static int pHal_ISRRDMADone(isp_hal_handle_t *handle);
static int pHal_ISRSenFIFOFull(isp_hal_handle_t *handle);
static int pHal_SclVEndISR(isp_hal_handle_t *handle);

#define DISPATCH(bit, isr) do { \
	if (u32IspIntsEvent & (bit)) { \
		handle->ISPIntsState->u32IspInt1 &= ~(bit); \
		thpool_add_job(handle->workQueue, (THREAD_P)isr, handle); \
	} \
} while (0)

static int pHal_POLLEVENT(isp_hal_handle_t *handle)
{
	struct epoll_event event, events[2];
	u32 u32IspIntsEvent;
	int epfd, fd, n, i;

	fd = IspSysOpen(ISP_DEV, O_RDWR | O_SYNC);
	epfd = epoll_create1(0);
	event.data.fd = fd;
	event.events = EPOLLIN | EPOLLPRI;
	epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &event);
	handle->workQueue = thpool_init(1, SCHED_FIFO, 20, "ISP_workqueue");

	do {
		n = epoll_wait(epfd, events, 2, 10);
		for (i = 0; i < n; i++) {
			u32IspIntsEvent = handle->ISPIntsState->u32IspInt1;
			if (events[i].events & EPOLLIN) {
				DISPATCH(ISP_INT_VS_SR, pHal_ISRVsyncStartSR);
				DISPATCH(ISP_INT_VE_SR, pHal_ISRVsyncEndSR);
				DISPATCH(ISP_INT_AE, pHal_ISRAE);
				DISPATCH(ISP_INT_AWB, pHal_ISRAWB);
				DISPATCH(ISP_INT_VE_ISP, pHal_ISRVsyncEndISP);
				DISPATCH(ISP_INT_AF, pHal_ISRAF);
				DISPATCH(ISP_INT_WDMA_DONE, pHal_ISRWDMADone);
				DISPATCH(ISP_INT_SR_FIFO_FULL, pHal_ISRSenFIFOFull);
				DISPATCH(ISP_INT_RDMA_DONE, pHal_ISRRDMADone);
				DISPATCH(ISP_INT_SCL_VE, pHal_SclVEndISR);
			}
			if (events[i].events & EPOLLERR)
				perror("epoll event error\n");
		}
	} while (!handle->exit);

	close(epfd);
	IspSysClose(fd);
	if (handle->workQueue)
		thpool_destroy(handle->workQueue);
	return 0;
}

static int CMDQ_Parser(isp_hal_handle_t *handle, const char *caller, char *cmdqStr)
{
	printf("[%s]Received cmd: %s \n", caller, cmdqStr);
	return 0;
}

static int pHal_CMDQUEUE(isp_hal_handle_t *handle)
{
	char cmdqStr[128];
	int cmdqFd;

	mknod(CMDQ_FIFO, S_IFIFO | 0666, 0);
	pthread_cleanup_push(CleanupHandler, &cmdqFd);
	do {
		cmdqFd = IspSysOpen(CMDQ_FIFO, O_RDONLY | O_SYNC);
		if (read(cmdqFd, cmdqStr, sizeof(cmdqStr)) >= 0)
			;
		CMDQ_Parser(handle, __func__, cmdqStr);
		close(cmdqFd);
	} while (!handle->exit);
	pthread_cleanup_pop(0);
	return 0;
}

static int __CheckCBExist(int *cbpool, int cb, int len, int *freepos)
{
	int i;

	if (freepos)
		*freepos = -1;
	for (i = 0; i < len; i++) {
		if (cbpool[i] == cb)
			return i;
		if (freepos && !cbpool[i])
			*freepos = i;
	}
	return -1;
}

static int pHal_CBProxy(isp_hal_handle_t *handle)
{
	Hal_VsyncStartCB pVsyncStartCB = NULL;
	Hal_VsyncEndCB pVsyncEndCB = NULL;
	ISP_CALLBACK_POINT cb_type = ISP_CB_VS;
	bool *thread_exit = NULL;
	void *cb_data = NULL;
	pthread_t tid = pthread_self();
	int cb_idx = -1;
	int i, rc;

	for (i = 0; i < 8; i++) {
		if (handle->VsyncStartCBThread[i] == tid) {
			cb_idx = i;
			cb_type = ISP_CB_VS;
			pVsyncStartCB = handle->pHal_VsyncStartCB[i];
			cb_data = handle->pHal_VsyncStartCBData[i];
			thread_exit = &handle->VsyncStartCBExit[i];
		}
	}
	if (cb_idx == -1) {
		for (i = 0; i < 4; i++) {
			if (handle->VsyncEndCBThread[i] == tid) {
				cb_idx = i;
				cb_type = ISP_CB_VE;
				pVsyncEndCB = handle->pHal_VsyncEndCB[i];
				cb_data = handle->pHal_VsyncEndCBData[i];
				thread_exit = &handle->VsyncEndCBExit[i];
			}
		}
	}
	if (cb_idx == -1) {
		ISP_ERR("[%s] Error getting callback function tid %d\n", __FUNCTION__, (int)tid);
		return 0;
	}

	while (1) {
		if (cb_type == ISP_CB_VE)
			rc = handle->pHal_WaitVEndSR(handle, 1000);
		else
			rc = handle->pHal_WaitVStartSR(handle, 1000);
		if (rc == 1 || *thread_exit)
			break;
		if (rc == ETIMEDOUT) {
			ISP_ERR("== [%s] Timeout tid %d ==\n", __FUNCTION__, (int)tid);
			continue;
		}
		if (rc == 0) {
			if (cb_type == ISP_CB_VE)
				pVsyncEndCB(cb_data);
			else
				pVsyncStartCB(cb_data);
		}
	}
	return 0;
}

static int pHal_RegCallback(isp_hal_handle_t *handle, ISP_CALLBACK_POINT eCBPoint, ISP_CALLBACK_TYPE eCBType,
			    void *cb, void *data)
{
	char thread_name[32];
	int free, rc;

	if (eCBPoint >= ISP_CB_END || !cb) {
		ISP_ERR("[%s] Not supported CB type or empty CB %x, %x!\n", __FUNCTION__, eCBPoint, (u32)cb);
		return -1;
	}

	switch (eCBPoint) {
	case ISP_CB_AE:
		if (handle->nAlgoAECBNum >= 2)
			goto full;
		if (__CheckCBExist((int *)handle->pAlgoAECB, (int)cb, 2, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_AE is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nAlgoAECBNum++;
		handle->pAlgoAECB[free] = cb;
		handle->pAECBData[free] = data;
		handle->eAlgoAECBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			pthread_create(&handle->ThreadAE[free], NULL, (THREAD_P)cb, data);
			sprintf(thread_name, "ISP_THD_AE%d", free);
			pthread_setname_np(handle->ThreadAE[free], thread_name);
		} else {
			handle->ThreadAE[free] = 0;
		}
		ISP_VERBOSE("[%s] ISP_CB_AE, free:%d, cb:0x%08x, type:%d, ID:%d\n", __FUNCTION__, free, (u32)cb,
			    eCBType, (int)handle->ThreadAE[free]);
		break;
	case ISP_CB_AWB:
		if (handle->nAlgoAWBCBNum >= 2)
			goto full;
		if (__CheckCBExist((int *)handle->pAlgoAWBCB, (int)cb, 2, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_AWB is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nAlgoAWBCBNum++;
		handle->pAlgoAWBCB[free] = cb;
		handle->pAWBCBData[free] = data;
		handle->eAlgoAWBCBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			pthread_create(&handle->ThreadAWB[free], NULL, (THREAD_P)cb, data);
			sprintf(thread_name, "ISP_THD_AWB%d", free);
			pthread_setname_np(handle->ThreadAWB[free], thread_name);
		} else {
			handle->ThreadAWB[free] = 0;
		}
		break;
	case ISP_CB_AF:
		if (handle->nAlgoAFCBNum >= 2)
			goto full;
		if (__CheckCBExist((int *)handle->pAlgoAFCB, (int)cb, 2, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_AF is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nAlgoAFCBNum++;
		handle->pAlgoAFCB[free] = cb;
		handle->pAFCBData[free] = data;
		handle->eAlgoAFCBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			pthread_create(&handle->ThreadAF[free], NULL, (THREAD_P)cb, data);
			sprintf(thread_name, "ISP_THD_AF%d", free);
			pthread_setname_np(handle->ThreadAF[free], thread_name);
		} else {
			handle->ThreadAF[free] = 0;
		}
		break;
	case ISP_CB_VS:
		if (handle->nVsyncStartCBNum >= 8) {
			ISP_ERR("[%s] Full ISP_CB_VS CB!\n", __FUNCTION__);
			return -1;
		}
		if (__CheckCBExist((int *)handle->pHal_VsyncStartCB, (int)cb, 8, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_VS is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nVsyncStartCBNum++;
		handle->pHal_VsyncStartCB[free] = cb;
		handle->pHal_VsyncStartCBData[free] = data;
		handle->eVsyncStartCBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			handle->VsyncStartCBExit[free] = FALSE;
			rc = pthread_create(&handle->VsyncStartCBThread[free], NULL, (THREAD_P)pHal_CBProxy, handle);
			sprintf(thread_name, "ISP_THD_FS%d", free);
			pthread_setname_np(handle->VsyncStartCBThread[free], thread_name);
			if (rc)
				fprintf(stderr, "Create VSyncStartSR thread error %d\n", rc);
		} else {
			handle->VsyncStartCBThread[free] = 0;
		}
		break;
	case ISP_CB_VE:
		if (handle->nVsyncEndCBNum >= 4) {
			ISP_ERR("[%s] Full ISP_CB_VE CB!\n", __FUNCTION__);
			return -1;
		}
		if (__CheckCBExist((int *)handle->pHal_VsyncEndCB, (int)cb, 4, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_VE is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nVsyncEndCBNum++;
		handle->pHal_VsyncEndCB[free] = cb;
		handle->pHal_VsyncEndCBData[free] = data;
		handle->eVsyncEndCBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			handle->VsyncEndCBExit[free] = FALSE;
			rc = pthread_create(&handle->VsyncEndCBThread[free], NULL, (THREAD_P)pHal_CBProxy, handle);
			if (rc)
				fprintf(stderr, "Create VSyncEndSR thread error %d\n", rc);
			sprintf(thread_name, "ISP_THD_FE%d", free);
			pthread_setname_np(handle->VsyncEndCBThread[free], thread_name);
		} else {
			handle->VsyncEndCBThread[free] = 0;
		}
		break;
	case ISP_CB_IDLE:
		if (handle->nVsyncEndISPCBNum >= 4) {
			ISP_ERR("[%s] Full ISP_CB_VE CB!\n", __FUNCTION__);
			return -1;
		}
		if (__CheckCBExist((int *)handle->pHal_VsyncEndISPCB, (int)cb, 4, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_IDLE is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nVsyncEndISPCBNum++;
		handle->pHal_VsyncEndISPCB[free] = cb;
		handle->pHal_VsyncEndISPCBData[free] = data;
		handle->eVsyncEndISPCBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			rc = pthread_create(&handle->VsyncEndCBThread[free], NULL, (THREAD_P)pHal_CBProxy, handle);
			if (rc)
				fprintf(stderr, "Create VSyncEndSR thread error %d\n", rc);
			sprintf(thread_name, "ISP_THD_IDLE%d", free);
			pthread_setname_np(handle->VsyncEndCBThread[free], thread_name);
		} else {
			handle->VsyncEndCBThread[free] = 0;
		}
		break;
	case ISP_CB_SR_FIFOFULL:
		if (handle->pHal_SenFIFOFullCB) {
			ISP_ERR("[%s] ISP_CB_SR_FIFOFULL is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->pHal_SenFIFOFullCB = cb;
		handle->pHal_SenFIFOFullCBData = data;
		break;
	case ISP_CB_WDMAFULL:
		if (handle->pHal_WDMAFIFOFullCB) {
			ISP_ERR("[%s] ISP_CB_WDMAFULL is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->pHal_WDMAFIFOFullCB = cb;
		handle->pHal_WDMAFIFOFullCBData = data;
		break;
	case ISP_CB_VDOS:
		if (handle->nAlgoEISCBNum >= 4) {
			ISP_ERR("[%s] Full ISP_CB_VDOS CB!\n", __FUNCTION__);
			return -1;
		}
		if (__CheckCBExist((int *)handle->pHal_VDOSCB, (int)cb, 4, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_VDOS is not empty!\n", __FUNCTION__);
			return -1;
		}
		handle->nAlgoEISCBNum++;
		handle->pHal_VDOSCB[free] = cb;
		handle->pHal_VDOSCBData[free] = data;
		handle->eVDOSCBType[free] = eCBType;
		if (eCBType == ISP_CB_THREAD) {
			rc = pthread_create(&handle->ThreadVDOS[free], NULL, (THREAD_P)cb, data);
			if (rc)
				fprintf(stderr, "Create ThreadVDOS thread error %d\n", rc);
			sprintf(thread_name, "ISP_THD_VDOS%d", free);
			pthread_setname_np(handle->ThreadVDOS[free], thread_name);
		} else {
			handle->ThreadVDOS[free] = 0;
		}
		break;
	case ISP_CB_AE_ROW:
		if (handle->nAeRowCBNum >= 2)
			goto full;
		if (__CheckCBExist((int *)handle->pAeRowCB, (int)cb, 2, &free) != -1 || free == -1) {
			ISP_ERR("[%s] ISP_CB_AE_ROW exceed max number!\n", __FUNCTION__);
			return -1;
		}
		handle->nAeRowCBNum++;
		handle->pAeRowCB[free] = cb;
		handle->AeRowCBData[free] = data;
		break;
	default:
		break;
	}
	return 0;

full:
	ISP_ERR("[%s] Full CB!\n", __FUNCTION__);
	return -1;
}

static void hal_stop_thread(pthread_t *thread)
{
	pthread_cancel(*thread);
	pthread_join(*thread, NULL);
	*thread = 0;
}

static int pHal_UnRegCallback(isp_hal_handle_t *handle, ISP_CALLBACK_POINT eCBPoint, void *cb)
{
	int cbidx;

	if (eCBPoint >= ISP_CB_END || !cb) {
		ISP_ERR("[%s] Not registered cb %x or wrong cb type %d", __FUNCTION__, (u32)cb, eCBPoint);
		return -1;
	}

	switch (eCBPoint) {
	case ISP_CB_AE:
		if (!handle->nAlgoAECBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pAlgoAECB, (int)cb, 2, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eAlgoAECBType[cbidx] == ISP_CB_THREAD) {
			ISP_VERBOSE("ISP_CB_AE kill idx: %d, thread id: %d\n", cbidx,
				    (int)handle->ThreadAE[cbidx]);
			hal_stop_thread(&handle->ThreadAE[cbidx]);
		}
		handle->nAlgoAECBNum--;
		handle->pAlgoAECB[cbidx] = NULL;
		handle->pAECBData[cbidx] = NULL;
		break;
	case ISP_CB_AWB:
		if (!handle->nAlgoAWBCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pAlgoAWBCB, (int)cb, 2, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eAlgoAWBCBType[cbidx] == ISP_CB_THREAD)
			hal_stop_thread(&handle->ThreadAWB[cbidx]);
		handle->nAlgoAWBCBNum--;
		handle->pAlgoAWBCB[cbidx] = NULL;
		handle->pAWBCBData[cbidx] = NULL;
		break;
	case ISP_CB_AF:
		if (!handle->nAlgoAFCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pAlgoAFCB, (int)cb, 2, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eAlgoAFCBType[cbidx] == ISP_CB_THREAD)
			hal_stop_thread(&handle->ThreadAF[cbidx]);
		handle->nAlgoAFCBNum--;
		handle->pAlgoAFCB[cbidx] = NULL;
		handle->pAFCBData[cbidx] = NULL;
		break;
	case ISP_CB_VS:
		if (!handle->nVsyncStartCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pHal_VsyncStartCB, (int)cb, 8, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eVsyncStartCBType[cbidx] == ISP_CB_THREAD) {
			handle->VsyncStartCBExit[cbidx] = TRUE;
			hal_stop_thread(&handle->VsyncStartCBThread[cbidx]);
		}
		handle->nVsyncStartCBNum--;
		handle->pHal_VsyncStartCB[cbidx] = NULL;
		handle->pHal_VsyncStartCBData[cbidx] = NULL;
		break;
	case ISP_CB_VE:
		if (!handle->nVsyncEndCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pHal_VsyncEndCB, (int)cb, 4, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eVsyncEndCBType[cbidx] == ISP_CB_THREAD) {
			handle->VsyncEndCBExit[cbidx] = TRUE;
			hal_stop_thread(&handle->VsyncEndCBThread[cbidx]);
		}
		handle->nVsyncEndCBNum--;
		handle->pHal_VsyncEndCB[cbidx] = NULL;
		handle->pHal_VsyncEndCBData[cbidx] = NULL;
		break;
	case ISP_CB_IDLE:
		if (!handle->nVsyncEndISPCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pHal_VsyncEndISPCB, (int)cb, 4, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eVsyncEndISPCBType[cbidx] == ISP_CB_THREAD)
			hal_stop_thread(&handle->VsyncEndCBThread[cbidx]);
		handle->nVsyncEndISPCBNum--;
		handle->pHal_VsyncEndISPCB[cbidx] = NULL;
		handle->pHal_VsyncEndISPCBData[cbidx] = NULL;
		break;
	case ISP_CB_SR_FIFOFULL:
		handle->pHal_SenFIFOFullCB = NULL;
		handle->pHal_SenFIFOFullCBData = NULL;
		break;
	case ISP_CB_WDMAFULL:
		handle->pHal_WDMAFIFOFullCB = NULL;
		handle->pHal_WDMAFIFOFullCBData = NULL;
		break;
	case ISP_CB_VDOS:
		if (!handle->nAlgoEISCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pHal_VDOSCB, (int)cb, 4, NULL);
		if (cbidx == -1)
			return -1;
		if (handle->eVDOSCBType[cbidx] == ISP_CB_THREAD)
			hal_stop_thread(&handle->ThreadVDOS[cbidx]);
		handle->nAlgoEISCBNum--;
		handle->pHal_VDOSCB[cbidx] = NULL;
		handle->pHal_VDOSCBData[cbidx] = NULL;
		break;
	case ISP_CB_AE_ROW:
		if (!handle->nAeRowCBNum)
			return 0;
		cbidx = __CheckCBExist((int *)handle->pAeRowCB, (int)cb, 2, NULL);
		if (cbidx == -1)
			return -1;
		handle->nAeRowCBNum--;
		handle->pAeRowCB[cbidx] = NULL;
		handle->AeRowCBData[cbidx] = NULL;
		break;
	default:
		break;
	}
	ISP_VERBOSE("[%s] leaving: %d\n", __FUNCTION__, eCBPoint);
	return 0;
}

static void pHal_UpdateVSyncStartState(isp_hal_handle_t *handle)
{
	if (!handle->strTaskOrder.RunLength) {
		ISP_ERR("[%s] RunLength is %d\n", __FUNCTION__, handle->strTaskOrder.RunLength);
		return;
	}
	handle->strTaskOrder.CurTaskType |=
		handle->strTaskOrder.Orders[handle->FrameState->u4FrameCnt % handle->strTaskOrder.RunLength];
}

static bool pHal_Check3ATrigger(isp_hal_handle_t *handle, INT_TASK_TYPE eTask)
{
	return handle->strTaskOrder.Orders[handle->FrameState->u4FrameCnt % handle->strTaskOrder.RunLength] & eTask;
}

static int pHal_ISRVsyncStartSR(isp_hal_handle_t *handle)
{
	int i;

	update_global_info();
	pHal_UpdateVSyncStartState(handle);
	handle->bInActive = TRUE;
	pthread_mutex_lock(&handle->MutexVSSRDone);
	pthread_cond_broadcast(&handle->CondVSSRDone);
	pthread_mutex_unlock(&handle->MutexVSSRDone);
	for (i = 0; i < 8; i++) {
		if (handle->pHal_VsyncStartCB[i] && handle->eVsyncStartCBType[i] == ISP_CB_FUNC)
			handle->pHal_VsyncStartCB[i](handle->pHal_VsyncStartCBData[i]);
	}
	ISP_TriggerDblBuf(handle->isp_drv);
	return 0;
}

static int pHal_ISRVsyncEndISP(isp_hal_handle_t *handle)
{
	int i;

	pthread_mutex_lock(&handle->MutexVEISPDone);
	pthread_cond_broadcast(&handle->CondVEISPDone);
	pthread_mutex_unlock(&handle->MutexVEISPDone);
	for (i = 0; i < 4; i++) {
		if (handle->pHal_VsyncEndISPCB[i] && handle->eVsyncEndISPCBType[i] == ISP_CB_FUNC)
			handle->pHal_VsyncEndISPCB[i](handle->pHal_VsyncEndISPCBData[i]);
	}
	return 0;
}

static int pHal_ISRVsyncEndSR(isp_hal_handle_t *handle)
{
	int i;

	update_global_info();
	update_global_info();
	handle->bInActive = FALSE;
	handle->pHal_AEAWB_StatsMode(handle, AEAWB_MODE_CONT);
	pthread_mutex_lock(&handle->MutexVESRDone);
	pthread_cond_broadcast(&handle->CondVESRDone);
	pthread_mutex_unlock(&handle->MutexVESRDone);
	for (i = 0; i < 4; i++) {
		if (handle->pHal_VsyncEndCB[i] && handle->eVsyncEndCBType[i] == ISP_CB_FUNC)
			handle->pHal_VsyncEndCB[i](handle->pHal_VsyncEndCBData[i]);
	}
	return 0;
}

static int pHal_ISRWDMADone(isp_hal_handle_t *handle)
{
	pthread_mutex_lock(&handle->MutexWDMADone);
	pthread_cond_broadcast(&handle->CondWDMADone);
	pthread_mutex_unlock(&handle->MutexWDMADone);
	return 0;
}

static int pHal_ISRRDMADone(isp_hal_handle_t *handle)
{
	pthread_mutex_lock(&handle->MutexRDMADone);
	pthread_cond_broadcast(&handle->CondRDMADone);
	pthread_mutex_unlock(&handle->MutexRDMADone);
	return 0;
}

static int pHal_ISRAE(isp_hal_handle_t *handle)
{
	u32 next_cnt = handle->FrameState->u4FrameCnt;
	u32 *row1, *row2;
	int i, x, y;

	if (ae_done_cnt++ > 5 && next_cnt != handle->FrameState->u4FrameCnt) {
		next_cnt = handle->FrameState->u4FrameCnt;
		row1 = handle->isp_mem_cfg.ae;
		for (y = 1; y < AE_STAT_ROWS; y++) {
			row2 = row1 + AE_BLK_X;
			for (x = 0; x < AE_BLK_X; x++) {
				if (row1[x] != row2[x])
					break;
			}
			if (x == AE_BLK_X) {
				ISP_ERR("[ISP]AE statistics data error. %d, y=%d\n", handle->FrameState->u4FrameCnt, y);
				Set_ISP_Clk_Invert();
				return 0;
			}
			row1 = row2;
		}
	}

	_pHal_AE_BackupStats(handle);
	pHal_MOT_BackupStats(handle);
	pHal_HISTO_BackupStats(handle);
	pHal_RGBIR_BackupStats(handle);
	for (i = 0; i < 2; i++) {
		if (handle->pAlgoAECB[i] && handle->eAlgoAECBType[i] == ISP_CB_FUNC)
			handle->pAlgoAECB[i](handle->pAECBData[i]);
	}
	pthread_mutex_lock(&handle->MutexAEDone);
	pthread_cond_broadcast(&handle->CondAEDone);
	pthread_mutex_unlock(&handle->MutexAEDone);
	return 0;
}

static int pHal_ISRAWB(isp_hal_handle_t *handle)
{
	int i;

	if (pHal_Check3ATrigger(handle, INT_TASK_AWB)) {
		_pHal_AWB_GetStats(handle);
		for (i = 0; i < 2; i++) {
			if (handle->pAlgoAWBCB[i] && handle->eAlgoAWBCBType[i] == ISP_CB_FUNC)
				handle->pAlgoAWBCB[i](handle->pAWBCBData[i]);
		}
		pthread_mutex_lock(&handle->MutexAWBDone);
		pthread_cond_broadcast(&handle->CondAWBDone);
		pthread_mutex_unlock(&handle->MutexAWBDone);
	}
	return 0;
}

static int pHal_ISRAF(isp_hal_handle_t *handle)
{
	int i;

	Hal_AF_BackupStats(handle);
	for (i = 0; i < 2; i++) {
		if (handle->pAlgoAFCB[i] && handle->eAlgoAFCBType[i] == ISP_CB_FUNC)
			handle->pAlgoAFCB[i](handle, handle->pAFCBData[i]);
	}
	if (pHal_Check3ATrigger(handle, INT_TASK_AF)) {
		pthread_mutex_lock(&handle->MutexAFDone);
		pthread_cond_broadcast(&handle->CondAFDone);
		pthread_mutex_unlock(&handle->MutexAFDone);
		handle->strTaskOrder.CurTaskType &= ~INT_TASK_AF;
	}
	return 0;
}

static int pHal_ISRSenFIFOFull(isp_hal_handle_t *handle)
{
	if ((handle->pHal_SenFIFOFullCB &&
	     handle->pHal_SenFIFOFullCB(handle, handle->pHal_SenFIFOFullCBData) == 0) ||
	    ISP_WDMAisEnable(handle->isp_drv) || ISP_RDMAisEnable(handle->isp_drv))
		ISP_ERR("Sensor -> ISP FIFO Full -> NOT HANDLED!!\n");
	return 0;
}

static int pHal_CreateThreads(isp_hal_handle_t *handle)
{
	struct sched_param param;
	int rc;

	rc = pthread_create(&handle->ThreadPollEvent, NULL, (THREAD_P)handle->pHal_POLLEVENT, handle);
	if (rc)
		fprintf(stderr, "Create POLLEVENT thread error %d\n", rc);
	param.sched_priority = 98;
	pthread_setschedparam(handle->ThreadPollEvent, SCHED_FIFO, &param);
	pthread_setname_np(handle->ThreadPollEvent, "ISP_POLLEVENT");
	return 0;
}

static int pHal_SclVEndISR(isp_hal_handle_t *handle)
{
	scl_ve_isr(handle);
	return 0;
}

void GeneralISRCleanupHandler(void *param)
{
	isp_hal_handle_t *handle = param;
	char disable;
	int i;

	ISP_VERBOSE("[%s:%d] Clean up handler called!\n", __FUNCTION__, __LINE__);
	for (i = 0; i < 2; i++)
		handle->pHal_UnRegCallback(handle, ISP_CB_AF, &handle->pAlgoAFCB[i]);
	for (i = 0; i < 2; i++)
		handle->pHal_UnRegCallback(handle, ISP_CB_AE, &handle->pAlgoAECB[i]);
	for (i = 0; i < 2; i++)
		handle->pHal_UnRegCallback(handle, ISP_CB_AWB, &handle->pAlgoAWBCB[i]);
	for (i = 0; i < 4; i++)
		handle->pHal_UnRegCallback(handle, ISP_CB_VE, &handle->pHal_VsyncEndCB[i]);
	for (i = 0; i < 4; i++)
		handle->pHal_UnRegCallback(handle, ISP_CB_VDOS, &handle->pHal_VDOSCB[i]);

	if (handle->ThreadPollEvent) {
		/* Not cancelled: the thread closes its descriptors and its work queue at its end. */
		handle->exit = 1;
		ISP_VERBOSE("Join ThreadPollEvent\n");
		pthread_join(handle->ThreadPollEvent, NULL);
	}
	if (handle->isp_fd >= 0) {
		disable = 0;
		if (write(handle->isp_fd, &disable, 1) >= 0)
			;
		IspSysClose(handle->isp_fd);
		handle->isp_fd = -1;
	}

	pthread_mutex_destroy(&handle->MutexAFDone);
	pthread_mutex_destroy(&handle->MutexAEDone);
	pthread_mutex_destroy(&handle->MutexAEStatsDone);
	pthread_mutex_destroy(&handle->MutexAeRowDone);
	pthread_mutex_destroy(&handle->MutexAWBDone);
	pthread_mutex_destroy(&handle->MutexVSSRDone);
	pthread_mutex_destroy(&handle->MutexVEISPDone);
	pthread_mutex_destroy(&handle->MutexVESRDone);
	pthread_mutex_destroy(&handle->MutexRDMADone);
	pthread_mutex_destroy(&handle->MutexWDMADone);
	pthread_mutex_destroy(&handle->MutexStrobeDone);
	pthread_mutex_destroy(&handle->MutexGeneralISR);
	pthread_cond_destroy(&handle->CondAFDone);
	pthread_cond_destroy(&handle->CondAEDone);
	pthread_cond_destroy(&handle->CondAeRowDone);
	pthread_cond_destroy(&handle->CondAWBDone);
	pthread_cond_destroy(&handle->CondVSSRDone);
	pthread_cond_destroy(&handle->CondVEISPDone);
	pthread_cond_destroy(&handle->CondVESRDone);
	pthread_cond_destroy(&handle->CondRDMADone);
	pthread_cond_destroy(&handle->CondWDMADone);
	pthread_cond_destroy(&handle->CondStrobeDone);
	for (i = 0; i < 4; i++)
		pthread_mutex_destroy(&handle->MutexVDOSDone[i]);
	for (i = 0; i < 4; i++)
		pthread_cond_destroy(&handle->CondVDOSDone[i]);
	ISP_VERBOSE("[%s] Cleanup complete!\n", __FUNCTION__);
}

static int pHal_GetSenLineCnt(isp_hal_handle_t *handle, int *cnt)
{
	return ISP_GetSenLineCnt(handle->isp_drv, cnt);
}

static int pHal_isISPBusy(isp_hal_handle_t *handle)
{
	return ISP_isISPBusy(handle->isp_drv);
}

static int pHal_isFIFOFull(isp_hal_handle_t *handle)
{
	return ISP_isFIFOFull(handle->isp_drv);
}

static int pHal_StopPreviewLineMode(isp_hal_handle_t *handle)
{
	ISP_EnableISP(handle->isp_drv, FALSE);
	return 0;
}

#define INOUT_CONFIG(cfg, crop, mux, prec, cs) do { \
	(cfg).crop_range = (crop); \
	(cfg).crop_range.degree = 0; \
	(cfg).crop_range.mirror_flip = 0; \
	(cfg).srcdst = (mux); \
	(cfg).data_precision = (prec); \
	(cfg).colorspace = (cs); \
} while (0)

static int pHal_PreviewLineMode(isp_hal_handle_t *handle, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec,
				ISP_CROP_RANGE in, ISP_CROP_RANGE out)
{
	ISP_INOUT_CONFIG input, output;

	handle->pHal_EnableISP(handle, FALSE);
	INOUT_CONFIG(input, in, ISP_DATA_SRC_SENSOR, in_prec, in_cs);
	INOUT_CONFIG(output, out, ISP_DATA_DST_ICP, in_prec, in_cs);
	handle->pHal_SetDataMux(handle, input, output, 0, 0, FALSE, FALSE, in_prec);
	ISP_SWReset(handle->isp_drv, TRUE);
	ISP_SensorSWReset(handle->isp_drv, TRUE);
	ISP_SensorSWReset(handle->isp_drv, FALSE);
	ISP_SWReset(handle->isp_drv, FALSE);
	return handle->pHal_EnableISP(handle, TRUE);
}

static int pHal_CalOutputDataSize(isp_hal_handle_t *handle, OUTPUT_SIZE type, int width, int height)
{
	unsigned int size = 0;

	switch (type) {
	case OUTPUT_SIZE_YUV:
	case OUTPUT_SIZE_YUV_RAW8:
	case OUTPUT_SIZE_BAYER16:
		size = width * height * 2;
		break;
	case OUTPUT_SIZE_YUV_RAW10:
		size = (width * height * 20 + 4) / 8;
		break;
	case OUTPUT_SIZE_YUV_RAW16:
		size = width * height * 4;
		break;
	case OUTPUT_SIZE_BAYER8:
		size = width * height;
		break;
	case OUTPUT_SIZE_BAYER10:
		size = (width * height * 10 + 4) / 8;
		break;
	}
	return size;
}

static int pHal_RawSavePath(isp_hal_handle_t *handle, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec,
			    ISP_DATAPRECISION out_prec, ISP_CROP_RANGE in, ISP_CROP_RANGE out,
			    unsigned int out_addr, ISP_DATAPRECISION sen_prec)
{
	ISP_INOUT_CONFIG input, output;
	int rc;

	handle->pHal_Reset(handle);
	handle->pHal_WDMAReset(handle);
	handle->pHal_WDMAEnable(handle, FALSE);
	INOUT_CONFIG(input, in, ISP_DATA_SRC_SENSOR, in_prec, in_cs);
	INOUT_CONFIG(output, out, ISP_DATA_DST_WDMA_SIF, out_prec, in_cs);
	rc = handle->pHal_SetDataMux(handle, input, output, out_addr, out_addr, FALSE, FALSE, sen_prec);
	if (rc)
		ISP_ERR("[%s:%d] Set data mux error!!\n", __FUNCTION__, __LINE__);
	else
		rc = handle->pHal_WDMASwTrig(handle, TRUE, 3000);
	handle->pHal_WDMAEnable(handle, FALSE);
	return rc;
}

static int pHal_STSSavePath(isp_hal_handle_t *handle, ISP_COLOR_SPACE in_cs, ISP_DATAPRECISION in_prec,
			    ISP_DATAPRECISION out_prec, ISP_CROP_RANGE in, ISP_CROP_RANGE out,
			    unsigned int out_addr, ISP_DATAPRECISION sen_prec)
{
	ISP_INOUT_CONFIG input, output;
	int rc;

	rc = handle->pHal_WaitVEndSR(handle, 3000);
	if (rc) {
		ISP_ERR("[%s:%d] WaitVEndSR for 3000\n", __FUNCTION__, __LINE__);
	} else {
		handle->pHal_Reset(handle);
		handle->pHal_WDMAReset(handle);
	}
	handle->pHal_WDMAEnable(handle, FALSE);
	INOUT_CONFIG(input, in, ISP_DATA_SRC_SENSOR, in_prec, in_cs);
	INOUT_CONFIG(output, out, ISP_DATA_DST_WDMA_ISPDS, out_prec, in_cs);
	rc = handle->pHal_SetDataMux(handle, input, output, out_addr, out_addr, FALSE, FALSE, sen_prec);
	if (rc)
		ISP_ERR("[%s:%d] Set data mux error!!\n", __FUNCTION__, __LINE__);
	else
		rc = handle->pHal_WDMASwTrig(handle, TRUE, 3000);
	handle->pHal_WDMAEnable(handle, FALSE);
	return rc;
}

static int pHal_RawProcessPath(isp_hal_handle_t *handle, ISP_COLOR_SPACE in_cs, ISP_COLOR_SPACE out_cs,
			       ISP_DATAPRECISION in_prec, ISP_DATAPRECISION out_prec, ISP_CROP_RANGE in,
			       ISP_CROP_RANGE out, unsigned int in_addr, ISP_DATAPRECISION sen_prec)
{
	ISP_INOUT_CONFIG input, output;
	int rc;

	if (handle->pHal_isISPBusy(handle))
		return -1;
	handle->pHal_Reset(handle);
	INOUT_CONFIG(input, in, ISP_DATA_SRC_RDMA, in_prec, in_cs);
	INOUT_CONFIG(output, out, ISP_DATA_DST_ICP, out_prec, in_cs);
	rc = handle->pHal_SetDataMux(handle, input, output, in_addr, 0, FALSE, FALSE, sen_prec);
	if (rc)
		ISP_ERR("[%s:%d] Set data mux error!!\n", __FUNCTION__, __LINE__);
	else
		handle->pHal_RDMASwTrig(handle, TRUE, 3000);
	handle->pHal_RDMAEnable(handle, FALSE);
	ISP_RMUXSrc(handle->isp_drv, ISP_RMUX_SIF);
	ISP_WMUXSrc(handle->isp_drv, ISP_WMUX_SIF);
	return rc;
}

static int pHal_ContRawProcessPath(isp_hal_handle_t *handle, ISP_COLOR_SPACE in_cs, ISP_COLOR_SPACE out_cs,
				   ISP_DATAPRECISION in_prec, ISP_DATAPRECISION out_prec, ISP_CROP_RANGE in,
				   ISP_CROP_RANGE out, ISP_DATA_SRCDST wmux, unsigned int in_addr,
				   unsigned int out_addr, ISP_DATAPRECISION sen_prec)
{
	ISP_INOUT_CONFIG input, output;
	int rc;

	if (handle->pHal_isISPBusy(handle))
		return -1;
	handle->pHal_Reset(handle);
	INOUT_CONFIG(input, in, ISP_DATA_SRC_RDMA, in_prec, in_cs);
	INOUT_CONFIG(output, out, wmux, out_prec, in_cs);
	rc = handle->pHal_SetDataMux(handle, input, output, in_addr, out_addr, FALSE, FALSE, sen_prec);
	handle->pHal_Reset(handle);
	if (rc) {
		ISP_ERR("[%s:%d] Set data mux error!!\n", __FUNCTION__, __LINE__);
	} else {
		handle->pHal_WDMASwTrig(handle, FALSE, 0);
		handle->pHal_RDMASwTrig(handle, FALSE, 0);
		handle->pHal_WaitWDMADone(handle, 3000);
	}
	handle->pHal_RDMAEnable(handle, FALSE);
	handle->pHal_WDMAEnable(handle, FALSE);
	ISP_RMUXSrc(handle->isp_drv, ISP_RMUX_SIF);
	ISP_WMUXSrc(handle->isp_drv, ISP_WMUX_SIF);
	return rc;
}

static DATA_PITCH hal_pitch(ISP_DATAPRECISION precision)
{
	if (precision == ISP_DATAPRECISION_8)
		return PITCH_8BITS;
	if (precision == ISP_DATAPRECISION_10)
		return PITCH_10BITS;
	return PITCH_16BITS;
}

static int pHal_SetupRMux(isp_hal_handle_t *handle, ISP_INOUT_CONFIG input, bool dma_auto, unsigned int in_addr,
			  ISP_DATAPRECISION sen_prec)
{
	ISP_CROP_WIN crop_win;
	DMA_CFG rdma;

	ISP_SenDataType(handle->isp_drv,
			input.colorspace == ISP_COLOR_SPACE_BAYER ? SEN_DATATYPE_BAYER : SEN_DATATYPE_YUV);
	if (input.srcdst == ISP_DATA_SRC_RDMA) {
		rdma.pitch = hal_pitch(input.data_precision);
		ISP_SenDataPrecision(handle->isp_drv, input.data_precision);
		rdma.addr = in_addr;
		rdma.crop_win.x_start = input.crop_range.x;
		rdma.crop_win.y_start = input.crop_range.y;
		rdma.crop_win.width = input.crop_range.width - 1;
		rdma.crop_win.height = input.crop_range.height - 1;
		rdma.auto_mode = 1;
		rdma.mux.rmux = ISP_RMUX_RDMA;
		handle->pHal_RDMACfg(handle, rdma);
		ISP_RDMAEnable(handle->isp_drv, TRUE);
	} else {
		ISP_RDMAEnable(handle->isp_drv, FALSE);
		ISP_RMUXSrc(handle->isp_drv, ISP_RMUX_SIF);
		crop_win.x_start = input.crop_range.x;
		crop_win.y_start = input.crop_range.y;
		crop_win.width = input.crop_range.width - 1;
		crop_win.height = input.crop_range.height - 1;
		ISP_SetISPCrop(handle->isp_drv, crop_win);
		ISP_SenDataPrecision(handle->isp_drv, sen_prec);
	}
	return 0;
}

static int pHal_SetupWMux(isp_hal_handle_t *handle, ISP_INOUT_CONFIG output, bool dma_auto, unsigned int out_addr)
{
	DMA_CFG wdma;

	ISP_SenDataType(handle->isp_drv,
			output.colorspace == ISP_COLOR_SPACE_BAYER ? SEN_DATATYPE_BAYER : SEN_DATATYPE_YUV);
	if (output.srcdst < ISP_DATA_DST_WDMA_SIF || output.srcdst > ISP_DATA_DST_WDMA_ISPSWAPYC) {
		ISP_EnableRawDNWDMAClk(handle->isp_drv, FALSE);
		ISP_WDMAEnable(handle->isp_drv, FALSE);
		return 0;
	}

	ISP_EnableRawDNWDMAClk(handle->isp_drv, output.srcdst == ISP_DATA_DST_WDMA_ISPDS);
	wdma.pitch = hal_pitch(output.data_precision);
	if (output.srcdst == ISP_DATA_DST_WDMA_ISPDS)
		wdma.mux.wmux = ISP_WMUX_ISPDS;
	else if (output.srcdst == ISP_DATA_DST_WDMA_ISPSWAPYC)
		wdma.mux.wmux = ISP_WMUX_ISPSWAPYC;
	else if (output.srcdst == ISP_DATA_DST_WDMA_ISP)
		wdma.mux.wmux = ISP_WMUX_ISP;
	else
		wdma.mux.wmux = ISP_WMUX_SIF;
	if (output.colorspace == ISP_COLOR_SPACE_YUV &&
	    (output.srcdst == ISP_DATA_DST_WDMA_SIF || output.srcdst == ISP_DATA_DST_WDMA_ISPDS))
		output.crop_range.width *= 2;
	if (output.srcdst == ISP_DATA_DST_WDMA_ISP || output.srcdst == ISP_DATA_DST_WDMA_ISPSWAPYC)
		wdma.pitch = PITCH_16BITS;
	wdma.addr = out_addr;
	wdma.crop_win.x_start = output.crop_range.x;
	wdma.crop_win.y_start = output.crop_range.y;
	wdma.crop_win.width = output.crop_range.width - 1;
	wdma.crop_win.height = output.crop_range.height - 1;
	wdma.auto_mode = dma_auto;
	handle->pHal_WDMACfg(handle, wdma);
	ISP_WDMAEnable(handle->isp_drv, TRUE);
	return 0;
}

static int pHal_SetDataMux(isp_hal_handle_t *handle, ISP_INOUT_CONFIG input, ISP_INOUT_CONFIG output,
			   unsigned int in_addr, unsigned int out_addr, bool rdma_auto, bool wdma_auto,
			   ISP_DATAPRECISION sen_prec)
{
	int rc;

	rc = handle->pHal_SetupRMux(handle, input, rdma_auto, in_addr, sen_prec);
	if (rc)
		fprintf(stderr, "Setup RMux error\n");
	rc = handle->pHal_SetupWMux(handle, output, wdma_auto, out_addr);
	if (rc)
		fprintf(stderr, "Setup WMux error\n");
	return rc;
}

static int pHal_SetTranspose(isp_hal_handle_t *handle, bool enable)
{
	if (handle->isp_flag & ISP_FLAG_ROT)
		return ISP_TransposeCfg(handle->isp_drv, enable);
	ISP_ERR("ROT function not available.\n");
	return -1;
}

static int pHal_GetFPS(isp_hal_handle_t *handle, int *fps)
{
	*fps = handle->nSensorFPS;
	return 0;
}

static int pHal_GetFrameCount(isp_hal_handle_t *handle, unsigned int *fcnt)
{
	*fcnt = handle->FrameState->u4FrameCnt;
	return 0;
}

#define MEM_INFO(id, member) do { \
	mem_info.mem_id = (id); \
	mem_info.phy_addr = 0; \
	mem_info.blk_offset = 0; \
	mem_info.blk_size = 0; \
	ioctl(isp_fd, IOCTL_ISP_GET_MEM_INFO, &mem_info); \
	handle->isp_mem_cfg.member = (char *)handle->isp_mem_cfg.base + mem_info.blk_offset; \
} while (0)

static int pHal_InitHandle(isp_hal_handle_t *handle)
{
	INT_TASK_ORDER def_order;
	isp_ioctl_mem_info mem_info;
	unsigned int page_size_mask;
	int i, isp_fd;

	memset(AE_Stat, 0, sizeof(AE_Stat));
	memset((void *)&AF_Stat, 0, sizeof(AF_Stat));
	memset((void *)&AWB_Stat, 0, sizeof(AWB_Stat));

	pthread_mutex_init(&handle->MutexAFDone, NULL);
	pthread_mutex_init(&handle->MutexAEDone, NULL);
	pthread_mutex_init(&handle->MutexAEStatsDone, NULL);
	pthread_mutex_init(&handle->MutexAeRowDone, NULL);
	pthread_mutex_init(&handle->MutexAWBDone, NULL);
	pthread_mutex_init(&handle->MutexVSSRDone, NULL);
	pthread_mutex_init(&handle->MutexVEISPDone, NULL);
	pthread_mutex_init(&handle->MutexVESRDone, NULL);
	pthread_mutex_init(&handle->MutexRDMADone, NULL);
	pthread_mutex_init(&handle->MutexWDMADone, NULL);
	pthread_mutex_init(&handle->MutexStrobeDone, NULL);
	pthread_mutex_init(&handle->MutexGeneralISR, NULL);
	pthread_mutex_init(&handle->MutexMLoadDone, NULL);
	for (i = 0; i < 4; i++)
		pthread_mutex_init(&handle->MutexVDOSDone[i], NULL);
	pthread_cond_init(&handle->CondAFDone, NULL);
	pthread_cond_init(&handle->CondAEDone, NULL);
	pthread_cond_init(&handle->CondAeRowDone, NULL);
	pthread_cond_init(&handle->CondAWBDone, NULL);
	pthread_cond_init(&handle->CondVSSRDone, NULL);
	pthread_cond_init(&handle->CondVEISPDone, NULL);
	pthread_cond_init(&handle->CondVESRDone, NULL);
	pthread_cond_init(&handle->CondRDMADone, NULL);
	pthread_cond_init(&handle->CondWDMADone, NULL);
	pthread_cond_init(&handle->CondStrobeDone, NULL);
	for (i = 0; i < 4; i++)
		pthread_cond_init(&handle->CondVDOSDone[i], NULL);

	handle->nAlgoAFCBNum = 0;
	handle->nAlgoAECBNum = 0;
	handle->nAeRowCBNum = 0;
	handle->nAlgoAWBCBNum = 0;
	handle->nVsyncStartCBNum = 0;
	handle->nVsyncEndCBNum = 0;

	handle->pHal_RegCallback = pHal_RegCallback;
	handle->pHal_UnRegCallback = pHal_UnRegCallback;
	handle->pHal_POLLEVENT = pHal_POLLEVENT;
	handle->pHal_CMDQUEUE = pHal_CMDQUEUE;
	handle->pHal_WaitVStartSR = pHal_WaitVStartSR;
	handle->pHal_WaitVEndISP = pHal_WaitVEndISP;
	handle->pHal_WaitVEndSR = pHal_WaitVEndSR;
	handle->pHal_WaitWDMADone = pHal_WaitWDMADone;
	handle->pHal_WaitRDMADone = pHal_WaitRDMADone;
	handle->pHal_WaitAE = pHal_WaitAE;
	handle->pHal_WaitAF = pHal_WaitAF;
	handle->pHal_WaitAWB = pHal_WaitAWB;
	handle->pHal_WaitMloadDone = pHal_WaitMloadDone;
	handle->pHal_SetTaskOrder = pHal_SetTaskOrder;
	handle->pHal_GetTaskOrder = pHal_GetTaskOrder;
	handle->pHal_PowerOn = pHal_PowerOn;
	handle->pHal_PowerOff = pHal_PowerOff;
	handle->pHal_Suspend = pHal_Suspend;
	handle->pHal_Resume = pHal_Resume;
	handle->pHal_Reset = pHal_Reset;
	handle->pHal_OutputSuspend = pHal_OutputSuspend;
	handle->pHal_OutputResume = pHal_OutputResume;
	handle->pHal_StopPreviewLineMode = pHal_StopPreviewLineMode;
	handle->pHal_PreviewLineMode = pHal_PreviewLineMode;
	handle->pHal_CalOutputDataSize = pHal_CalOutputDataSize;
	handle->pHal_RawSavePath = pHal_RawSavePath;
	handle->pHal_STSSavePath = pHal_STSSavePath;
	handle->pHal_RawProcessPath = pHal_RawProcessPath;
	handle->pHal_ContRawProcessPath = pHal_ContRawProcessPath;
	handle->pHal_SetDataMux = pHal_SetDataMux;
	handle->pHal_SetupRMux = pHal_SetupRMux;
	handle->pHal_SetupWMux = pHal_SetupWMux;
	handle->pHal_GetFPS = pHal_GetFPS;
	handle->pHal_GetFrameCount = pHal_GetFrameCount;
	handle->pHal_Check3ATrigger = pHal_Check3ATrigger;
	handle->pHal_AF_StatsEnable = pHal_AF_StatsEnable;
	handle->pHal_AF_SetStatsMode = pHal_AF_SetStatsMode;
	handle->pHal_AF_GetNumWins = pHal_AF_GetNumWins;
	handle->pHal_AF_SetWins = pHal_AF_SetWins;
	handle->pHal_AF_GetWins = pHal_AF_GetWins;
	handle->pHal_AF_GetStats = pHal_AF_GetStats;
	handle->pHal_AF_SetFilterAttr = pHal_AF_SetFilterAttr;
	handle->pHal_AF_GetFilterAttr = pHal_AF_GetFilterAttr;
	handle->pHal_AE_SetISPDigitalGain = pHal_AE_SetISPDigitalGain;
	handle->pHal_AEAWB_StatsEnable = pHal_AEAWB_StatsEnable;
	handle->pHal_AEAWB_StatsMode = pHal_AEAWB_StatsMode;
	handle->pHal_AWB_GetStats = pHal_AWB_GetStats;
	handle->pHal_AWB_SetWin = pHal_AWB_SetWin;
	handle->pHal_AWB_SourceSelection = pHal_AWB_SourceSelection;
	handle->pHal_AWB_GetStatsPtr = pHal_AWB_GetStatsPtr;
	handle->pHal_AE_SetWin = pHal_AE_SetWin;
	handle->pHal_AE_GetWin = pHal_AE_GetWin;
	handle->pHal_AE_SetIntLine = pHal_AE_SetIntLine;
	handle->pHal_AE_SetSubWinCfg = pHal_AE_SetSubWinCfg;
	handle->pHal_AE_SetRGBIRWin = pHal_AE_SetRGBIRWin;
	handle->pHal_AE_GetStatsAddr = pHal_AE_GetStatsAddr;
	handle->pHal_AE_GetStatsPtr = pHal_AE_GetStatsPtr;
	handle->pHal_MOT_StatsEnable = pHal_MOT_StatsEnable;
	handle->pHal_MOT_BackupStats = pHal_MOT_BackupStats;
	handle->pHal_MOT_GetStats = pHal_MOT_GetStats;
	handle->pHal_MOT_SetAttr = pHal_MOT_SetAttr;
	handle->pHal_HISTO_StatsEnable = pHal_HISTO_StatsEnable;
	handle->pHal_HISTO_BackupStats = pHal_HISTO_BackupStats;
	handle->pHal_HISTO_GetStats = pHal_HISTO_GetStats;
	handle->pHal_HISTO_GetWins = pHal_HISTO_GetWins;
	handle->pHal_HISTO_SetWins = pHal_HISTO_SetWins;
	handle->pHal_HISTO_SetAttr = pHal_HISTO_SetAttr;
	handle->pHal_HISTO_GetStatsPtr = pHal_HISTO_GetStatsPtr;
	handle->pHal_RGBIR_StatsEnable = pHal_RGBIR_StatsEnable;
	handle->pHal_RGBIR_BackupStats = pHal_RGBIR_BackupStats;
	handle->pHal_RGBIR_GetStats = pHal_RGBIR_GetStats;
	handle->pHal_RGBIR_SetAttr = pHal_RGBIR_SetAttr;
	handle->pHal_RGBIR_SetWins = pHal_RGBIR_SetWins;
	handle->pHal_RGBIR_GetWins = pHal_RGBIR_GetWins;
	handle->pHal_EIS_Enable = pHal_EIS_Enable;
	handle->pHal_EIS_GetStatus = pHal_EIS_GetStatus;
	handle->pHal_EIS_Config = pHal_EIS_Config;
	handle->pHal_ClearAEAWBStats = pHal_ClearAEAWBStats;
	handle->pHal_EnableISP = pHal_EnableISP;
	handle->pHal_BypassISP = pHal_BypassISP;
	handle->pHal_EnableSensor = pHal_EnableSensor;
	handle->pHal_SWReset = pHal_SWReset;
	handle->pHal_SensorSWReset = pHal_SensorSWReset;
	handle->pHal_SensorPowerDown = pHal_SensorPowerDown;
	handle->pHal_SensorEnableMCLK = pHal_SensorEnableMCLK;
	handle->pHal_3DSensorReset = pHal_3DSensorReset;
	handle->pHal_3DSensorPowerOff = pHal_3DSensorPowerOff;
	handle->pHal_InputEnable = pHal_InputEnable;
	handle->pHal_CaliOBC_Update = pHal_CaliOBC_Update;
	handle->pHal_CaliLSC_Update = pHal_CaliLSC_Update;
	handle->pHal_CaliALSC_Update = pHal_CaliALSC_Update;
	handle->pHal_GetDebugInfoByItem = pHal_GetDebugInfoByItem;
	handle->pHal_SetDebugInfoByItem = pHal_SetDebugInfoByItem;
	handle->pHal_GetParamFromCfg = pHal_GetParamFromCfg;
	handle->pHal_SetParamToCfg = pHal_SetParamToCfg;
	handle->pHal_IQEnable = pHal_IQEnable;
	handle->pHal_GetIQEnable = pHal_GetIQEnable;
	handle->pHal_IQ_Init_Cfg = pHal_IQ_Init_Cfg;
	handle->pHal_IQ_DECOMP_Cfg = pHal_IQ_DECOMP_Cfg;
	handle->pHal_IQ_HDR16to12_Cfg = pHal_IQ_HDR16to12_Cfg;
	handle->pHal_IQ_FPN_Cfg = pHal_IQ_FPN_Cfg;
	handle->pHal_IQ_SDC_Cfg = pHal_IQ_SDC_Cfg;
	handle->pHal_IQ_DPC_Cfg = pHal_IQ_DPC_Cfg;
	handle->pHal_IQ_GE_Cfg = pHal_IQ_GE_Cfg;
	handle->pHal_IQ_ANTICT_Cfg = pHal_IQ_ANTICT_Cfg;
	handle->pHal_IQ_RGBIR_Cfg = pHal_IQ_RGBIR_Cfg;
	handle->pHal_IQ_OBC_Cfg = pHal_IQ_OBC_Cfg;
	handle->pHal_IQ_GAMA_C2A_ISP_Cfg = pHal_IQ_GAMA_C2A_ISP_Cfg;
	handle->pHal_IQ_LSC_Cfg = pHal_IQ_LSC_Cfg;
	handle->pHal_IQ_ALSC_Cfg = pHal_IQ_ALSC_Cfg;
	handle->pHal_IQ_BDNR_Cfg = pHal_IQ_BDNR_Cfg;
	handle->pHal_IQ_SpikeNR_Cfg = pHal_IQ_SpikeNR_Cfg;
	handle->pHal_IQ_BSNR_Cfg = pHal_IQ_BSNR_Cfg;
	handle->pHal_IQ_NM_Cfg = pHal_IQ_NM_Cfg;
	handle->pHal_IQ_DM_Cfg = pHal_IQ_DM_Cfg;
	handle->pHal_IQ_PostDN_Cfg = pHal_IQ_PostDN_Cfg;
	handle->pHal_IQ_FalseColor_Cfg = pHal_IQ_FalseColor_Cfg;
	handle->pHal_IQ_GAMA_A2A_ISP_Cfg = pHal_IQ_GAMA_A2A_ISP_Cfg;
	handle->pHal_IQ_WBG_Cfg = pHal_IQ_WBG_Cfg;
	handle->pHal_IQ_CsTk_Cfg = pHal_IQ_CsTk_Cfg;
	handle->pHal_IQ_DN_Spike_Cfg = pHal_IQ_DN_Spike_Cfg;
	handle->pHal_IQ_DN_BSNR_Cfg = pHal_IQ_DN_BSNR_Cfg;
	handle->pHal_IQ_DN_NM_Cfg = pHal_IQ_DN_NM_Cfg;
	handle->pHal_IQ_DN_DNR_Cfg = pHal_IQ_DN_DNR_Cfg;
	handle->pHal_IQ_CFAi_Cfg = pHal_IQ_CFAi_Cfg;
	handle->pHal_IQ_CFAi_NR_Cfg = pHal_IQ_CFAi_NR_Cfg;
	handle->pHal_IQ_Gamma_Cfg = pHal_IQ_Gamma_Cfg;
	handle->pHal_ISPMasterEnable = pHal_ISPMasterEnable;
	handle->pHal_SenClkPol = pHal_SenClkPol;
	handle->pHal_SenPCLKDelay = pHal_SenPCLKDelay;
	handle->pHal_SenHsyncPol = pHal_SenHsyncPol;
	handle->pHal_SenVsyncPol = pHal_SenVsyncPol;
	handle->pHal_GetSenHsyncPol = pHal_GetSenHsyncPol;
	handle->pHal_GetSenVsyncPol = pHal_GetSenVsyncPol;
	handle->pHal_SenDataType = pHal_SenDataType;
	handle->pHal_SenDataPrecision = pHal_SenDataPrecision;
	handle->pHal_GetSenDataType = pHal_GetSenDataType;
	handle->pHal_GetSenDataPrecision = pHal_GetSenDataPrecision;
	handle->pHal_SenLeftShift = pHal_SenLeftShift;
	handle->pHal_SenFmtConv = pHal_SenFmtConv;
	handle->pHal_SenBayerFmt = pHal_SenBayerFmt;
	handle->pHal_SenRGBIRFmt = pHal_SenRGBIRFmt;
	handle->pHal_SenYCOrder = pHal_SenYCOrder;
	handle->pHal_SenVsyncDly = pHal_SenVsyncDly;
	handle->pHal_SenHsyncDly = pHal_SenHsyncDly;
	handle->pHal_SensorBus = pHal_SensorBus;
	handle->pHal_GetSensorBus = pHal_GetSensorBus;
	handle->pHal_HsyncPipeDelayYCmode = pHal_HsyncPipeDelayYCmode;
	handle->pHal_SetISPCrop = pHal_SetISPCrop;
	handle->pHal_GetISPCrop = pHal_GetISPCrop;
	handle->pHal_SetWDMACrop = pHal_SetWDMACrop;
	handle->pHal_GetWDMACrop = pHal_GetWDMACrop;
	handle->pHal_GetSenLineCnt = pHal_GetSenLineCnt;
	handle->pHal_isISPBusy = pHal_isISPBusy;
	handle->pHal_isFIFOFull = pHal_isFIFOFull;
	handle->pHal_SetCCMCfg = pHal_SetCCMCfg;
	handle->pHal_GetCCMCfg = pHal_GetCCMCfg;
	handle->pHal_EdgeEnable = pHal_EdgeEnable;
	handle->pHal_RDMAEnable = pHal_RDMAEnable;
	handle->pHal_RDMAAuto = pHal_RDMAAuto;
	handle->pHal_RDMACfg = pHal_RDMACfg;
	handle->pHal_RDMASwTrig = pHal_RDMASwTrig;
	handle->pHal_RDMAReset = pHal_RDMAReset;
	handle->pHal_WDMACfg = pHal_WDMACfg;
	handle->pHal_WDMASwTrig = pHal_WDMASwTrig;
	handle->pHal_WDMAEnable = pHal_WDMAEnable;
	handle->pHal_WDMAAuto = pHal_WDMAAuto;
	handle->pHal_WDMAReset = pHal_WDMAReset;
	handle->pHal_MLoadApply = pHal_MLoadApply;
	handle->pHal_MLoadInitBuffer = pHal_MLoadInitBuffer;
	handle->pHal_MLoadFreeBuffer = pHal_MLoadFreeBuffer;
	handle->pHal_MLoadTableSet = pHal_MLoadTableSet;
	handle->pHal_MLoadTableGet = pHal_MLoadTableGet;
	handle->pHal_SetTranspose = pHal_SetTranspose;

	handle->isp_flag = isp_ioctl_get_isp_flag();

	handle->isp_fd = IspSysOpen(ISP_SYSFS, O_RDWR | O_SYNC);
	if (handle->isp_fd < 0) {
		handle->isp_fd = IspSysOpen(ISP_SYSFS, O_RDWR | O_SYNC);
		if (handle->isp_fd < 0)
			ISP_ERR("[%s] open isp_fd error\n", __FUNCTION__);
	}
	ISP_VERBOSE("[%s] isp_fd: 0x%08x\n", __FUNCTION__, handle->isp_fd);

	handle->isp_mem_fd = IspSysOpen(MEM_DEV, O_RDWR | O_SYNC);
	if (handle->isp_mem_fd < 0)
		ISP_ERR("[%s] open isp_mem_fd error\n", __FUNCTION__);
	handle->isp_mem_cacheable_fd = IspSysOpen(MEM_DEV, O_RDWR);
	if (handle->isp_mem_cacheable_fd < 0)
		ISP_ERR("[%s] open isp_mem_cacheable_fd error\n", __FUNCTION__);

	handle->isp_mem_addr = NULL;
	memset(&handle->isp_mem_cfg, 0, sizeof(handle->isp_mem_cfg));
	isp_fd = IspSysOpen(ISP_DEV, O_RDWR);
	if (handle->isp_mem_fd >= 0) {
		mem_info.mem_id = ISP_GET_MEM_INFO_BASE;
		mem_info.phy_addr = 0;
		mem_info.blk_offset = 0;
		mem_info.blk_size = 0;
		ioctl(isp_fd, IOCTL_ISP_GET_MEM_INFO, &mem_info);
		ISP_VERBOSE("[%s] isp statis membase: 0x%08x , size=%d\n", __FUNCTION__, mem_info.phy_addr,
			    mem_info.blk_size);
		handle->isp_mem_addr = IspSysMmap(NULL, mem_info.blk_size, PROT_READ | PROT_WRITE, MAP_SHARED,
						  handle->isp_mem_fd, mem_info.phy_addr);
		if (handle->isp_mem_addr == MAP_FAILED)
			ISP_VERBOSE("[%s] isp mmap failed!!\n", __FUNCTION__);
		handle->isp_mem_cfg.total_size = mem_info.blk_size;
		handle->isp_mem_cacheable_addr = IspSysMmap(NULL, mem_info.blk_size, PROT_READ | PROT_WRITE,
							    MAP_SHARED, handle->isp_mem_cacheable_fd,
							    mem_info.phy_addr);
		handle->isp_mem_cfg.base = handle->isp_mem_cacheable_addr;
		MEM_INFO(ISP_GET_MEM_INFO_AE, ae);
		MEM_INFO(ISP_GET_MEM_INFO_AWB, awb);
		MEM_INFO(ISP_GET_MEM_INFO_AF, af);
		MEM_INFO(ISP_GET_MEM_INFO_MOT, mot);
		MEM_INFO(ISP_GET_MEM_INFO_HISTO, histo);
		MEM_INFO(ISP_GET_MEM_INFO_RGBIR, rgbir);
	}
	IspSysClose(isp_fd);

	page_size_mask = getpagesize() - 1;
	if (handle->isp_fd >= 0 && handle->isp_mem_fd >= 0) {
		(void)!read(handle->isp_fd, &handle->frameinfo_mem_cfg, sizeof(handle->frameinfo_mem_cfg));
		handle->FrameStateMmapAlignPhysAddr = handle->frameinfo_mem_cfg.u4BaseAddr & ~page_size_mask;
		handle->FrameStateMmapOffset = handle->frameinfo_mem_cfg.u4BaseAddr & page_size_mask;
		ISP_VERBOSE("[%s] FrameState u4BaseAddr:0x%08x, Size:%x, Offset:%x, mmapAddr:%#x\n",
			    __FUNCTION__, (u32)handle->frameinfo_mem_cfg.u4BaseAddr, handle->frameinfo_mem_cfg.u4Size,
			    handle->FrameStateMmapOffset, handle->FrameStateMmapAlignPhysAddr);
		handle->FrameStateMmapBase =
			IspSysMmap(NULL, handle->frameinfo_mem_cfg.u4Size + handle->FrameStateMmapOffset + 1,
				   PROT_READ | PROT_WRITE, MAP_SHARED, handle->isp_mem_cacheable_fd,
				   handle->FrameStateMmapAlignPhysAddr);
		handle->FrameState = (void *)(handle->FrameStateMmapBase + handle->FrameStateMmapOffset);
		handle->ISPIntsState = (void *)(handle->FrameStateMmapBase + handle->FrameStateMmapOffset +
						sizeof(FRAME_STATE));
		if (handle->FrameState == MAP_FAILED) {
			ISP_VERBOSE("[%s] isp mmap FrameState Fail!!\n", __FUNCTION__);
		} else {
			ISP_VERBOSE("[%s] isp mmap FrameState Success @0x%08x!!, base:%p\n", __FUNCTION__,
				    (u32)handle->FrameState, handle->FrameStateMmapBase);
			ISP_VERBOSE("[%s] isp mmap ISPIntsState Success @0x%08x!!, base:%p\n", __FUNCTION__,
				    (u32)handle->ISPIntsState, handle->FrameStateMmapBase);
		}
	}

	handle->bInActive = FALSE;
	handle->nSensorFPS = 0;
	handle->b3DEnable = 0;
	handle->FrameState->u4FrameCnt = 0;

	memset(&def_order, 0, sizeof(def_order));
	def_order.RunLength = 3;
	def_order.Orders[0] = INT_TASK_AE | INT_TASK_AF;
	def_order.Orders[1] = INT_TASK_AWB | INT_TASK_AF;
	def_order.Orders[2] = INT_TASK_AWB | INT_TASK_AF;
	def_order.CurTaskType = INT_TASK_AE | INT_TASK_AF;
	handle->pHal_SetTaskOrder(handle, def_order);
	handle->pHal_PowerOn(handle);
	handle->pHal_MLoadInitBuffer(handle);
	handle->pHal_Reset(handle);
	handle->pHal_InputEnable(handle, FALSE);
	return 0;
}

int isp_hal_release(isp_hal_handle_t *handle)
{
	int ret = -1;

	GeneralISRCleanupHandler(handle);
	handle->pHal_PowerOff(handle);
	if (handle->isp_mem_addr != MAP_FAILED) {
		ret = IspSysMunmap(handle->isp_mem_addr, handle->isp_mem_cfg.total_size);
		handle->isp_mem_addr = NULL;
		handle->isp_mem_cfg.total_size = 0;
	}
	if (handle->FrameStateMmapBase != MAP_FAILED) {
		ret = IspSysMunmap(handle->FrameStateMmapBase,
				   handle->frameinfo_mem_cfg.u4Size + handle->FrameStateMmapOffset + 1);
		handle->FrameStateMmapBase = NULL;
		handle->frameinfo_mem_cfg.u4Size = 0;
	}
	if (handle->isp_mem_fd >= 0) {
		IspSysClose(handle->isp_mem_fd);
		handle->isp_mem_fd = 0;
	}
	if (handle->isp_mem_cacheable_fd >= 0) {
		IspSysClose(handle->isp_mem_cacheable_fd);
		handle->isp_mem_cacheable_fd = 0;
	}
	ISP_VERBOSE("[%s] close isp virtual mem map %d\n", __FUNCTION__, ret);
	pHal_MLoadFreeBuffer(handle);
	isp_release(handle->isp_drv);
	handle->isp_drv = NULL;
	IspSysFree(handle);
	singleton = NULL;
	return 0;
}

int isp_hal_probe(void *handle, void *hw_data)
{
	isp_hal_handle_t *isp_hal_handle;
	char enable;

	/* The vendor's own build stamp; it only appears in the verbose log. */
	ISP_VERBOSE("Build Info:Nov 29 2017|15:58:32|src/drv_ms_isp_hal.c");
	if (!singleton) {
		isp_hal_handle = IspSysCalloc(1, sizeof(*isp_hal_handle));
		if (!isp_hal_handle) {
			*(isp_hal_handle_t **)handle = NULL;
			return -1;
		}
		if (isp_probe(&isp_hal_handle->isp_drv, hw_data)) {
			IspSysFree(isp_hal_handle);
			*(isp_hal_handle_t **)handle = NULL;
			ISP_ERR("[%s:%d]Probe ISP error!\n", __FUNCTION__, __LINE__);
			return -1;
		}
		pHal_InitHandle(isp_hal_handle);
		pHal_CreateThreads(isp_hal_handle);
		if (isp_hal_handle->isp_fd >= 0) {
			enable = 1;
			if (write(isp_hal_handle->isp_fd, &enable, 1) >= 0)
				;
		}
		singleton = isp_hal_handle;
	}
	*(isp_hal_handle_t **)handle = singleton;
	return 0;
}
