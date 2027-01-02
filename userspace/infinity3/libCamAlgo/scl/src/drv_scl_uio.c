#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <pthread.h>
#include <cutils/properties.h>
#include "mdrv_msys_io_st.h"
#include "mdrv_msys_io.h"
#include "mdrv_hvsp_io_i3_st.h"
#include "mdrv_hvsp_io_i3.h"
#include "isp_sys_api.h"
#include "isp_cmd_list.h"
#include "isp_log.h"
#include "camlog.h"
#include "drv_ms_rwcfg.h"
#include "dbg_info.h"
#include "iq_reg_map.h"
#include "../../src/iq_offset.h"
#include "iq_utility.h"
#include "drv_scl_typedef.h"
#include "drv_scl_uio.h"

#define IOCTL_VIP_MAGIC			'3'
#define IOCTL_VIP_SET_PEAKING_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x01)
#define IOCTL_VIP_SET_DLC_HIST_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x02)
#define IOCTL_VIP_GET_DLC_HIST_REPORT	_IO(IOCTL_VIP_MAGIC, 0x03)
#define IOCTL_VIP_SET_DLC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x04)
#define IOCTL_VIP_SET_LCE_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x06)
#define IOCTL_VIP_SET_UVC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x07)
#define IOCTL_VIP_SET_IHC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x08)
#define IOCTL_VIP_SET_ICC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x09)
#define IOCTL_VIP_SET_IHCICC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x0a)
#define IOCTL_VIP_SET_IBC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x0b)
#define IOCTL_VIP_SET_FCC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x0c)
#define IOCTL_VIP_SET_LDC_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x0f)
#define IOCTL_VIP_SET_LDC_DMAP_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x11)
#define IOCTL_VIP_SET_LDC_SRAM_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x12)
#define IOCTL_VIP_SET_ACK_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x13)
#define IOCTL_VIP_SET_NLM_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x14)
#define IOCTL_VIP_SET_AIP_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x18)
#define IOCTL_VIP_SET_AIP_SRAM_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x19)
#define IOCTL_VIP_SET_MCNR_CONFIG	_IO(IOCTL_VIP_MAGIC, 0x1a)

/* The kernel checks the version and the size of every structure it gets. */
#define MSYS_VERSION 0x4d530100
#define HVSP_VERSION 0x4d530100
#define VIP_VERSION 0x4d530101
#define FILL_VERCHK(st, ver) \
	do { \
		(st).VerChk_Version = (ver); \
		(st).VerChk_Size = sizeof(st); \
	} while (0)

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define VE_CMD_MAX 128

typedef struct {
	int fd;
	u32 ctl_id;
	void *data;
	const char *msg;
} scl_ioctl;

typedef struct {
	u16 width;
	u16 height;
} res_ioctl;

static scl_handle_t vipsingleton;

/* Puts one parameter into the register image of its block: at its bank and offset, shifted to its mask. */
static void WriteVIPRegs(scl_handle_t *handle, u8 *src, u8 *dst, u32 tag)
{
	iq_cfg_info info;
	int bank, offset, mask;
	int byte, size;
	int i, j;
	u8 src8;
	u16 src16;

	cfg_getcfg_info_byenum(tag, NULL, &info);

	bank = Regmap[tag].bank;
	offset = Regmap[tag].offset;
	mask = Regmap[tag].mask;

	if (info.type == eDBG_ITEM_TYPE_U8 || info.type == eDBG_ITEM_TYPE_U8_ARRAY ||
	    info.type == eDBG_ITEM_TYPE_U8_MATRIX)
		byte = 1;
	else if (info.type == eDBG_ITEM_TYPE_U16 || info.type == eDBG_ITEM_TYPE_S16 ||
		 info.type == eDBG_ITEM_TYPE_U16_ARRAY || info.type == eDBG_ITEM_TYPE_S16_ARRAY ||
		 info.type == eDBG_ITEM_TYPE_U16_MATRIX || info.type == eDBG_ITEM_TYPE_S16_MATRIX)
		byte = 2;
	else
		byte = 0;
	size = info.col;
	dst += offset;

	if (bank != 0xff) {
		for (i = 0, j = 0; i < size;) {
			if (tag >= DBG_IQ_MCNR_DNRLUT_Y && tag <= DBG_IQ_MCNR_LUMALUT_C) {
				src16 = (src[i] << 8) | src[i + 1];
				((u16 *)dst)[j] = src16;
				i += 2;
				j++;
			} else if (tag == DBG_IQ_WDR_LOC_DIFF_Y_LUT) {
				src16 = src[i] | (src[i + 1] << 8);
				((u16 *)dst)[j] = src16;
				i += 2;
				j++;
			} else if (tag == DBG_IQ_WDR_GAIN_CURVE_X || tag == DBG_IQ_WDR_GBL_UVTBL0_X ||
				   tag == DBG_IQ_WDR_GBL_UVTBL1_X || tag == DBG_IQ_WDR_LOC_UVTBL0_X ||
				   tag == DBG_IQ_WDR_LOC_UVTBL1_X || tag == DBG_IQ_WDR_LOC_DIFF_Y_X ||
				   (tag >= DBG_IQ_ADJUV_UV_BY_Y_SFT_X && tag <= DBG_IQ_ADJUV_YUV_UV_SFT_X)) {
				if (tag == DBG_IQ_ADJUV_UV_BY_UV_SHT_X || tag == DBG_IQ_ADJUV_YUV_UV_SFT_X) {
					if (i & 1)
						src8 = src[i];
					else
						src8 = src[i] << 4;
				} else {
					if (i & 1)
						src8 = src[i] << 4;
					else
						src8 = src[i];
				}
				dst[j] = src8;
				i++;
				j++;
			} else if (tag == DBG_IQ_WDR_LOC_HE_GAIN_HI || tag == DBG_IQ_WDR_LOC_HE_GAIN_L) {
				dst[0] = src[0];
				dst[1] = src[1];
				dst[2] = src[2];
				i++;
				j++;
			} else if (byte == 1) {
				int k;

				src8 = src[i];
				for (k = 0; k < 8; k++) {
					if ((mask >> k) & 1)
						break;
					src8 <<= 1;
				}
				dst[j] = src8;
				i++;
				j++;
			} else if (byte == 2) {
				int k;

				src16 = ((u16 *)src)[i];
				for (k = 0; k < 16; k++) {
					if ((mask >> k) & 1)
						break;
					src16 <<= 1;
				}
				((u16 *)dst)[j] = src16;
				i++;
				j++;
			}
		}
	}
}

void _CacheMemoryFlush(int fd_msys)
{
	MSYS_DUMMY_INFO stMsysInfo;

	FILL_VERCHK(stMsysInfo, MSYS_VERSION);
	ioctl(fd_msys, IOCTL_MSYS_FLUSH_CACHE, &stMsysInfo);
}

/* Runs in the thread that empties the command list of the scaler, once per frame. */
int SclCmdReqCB(CmdReqStatus status, void *data)
{
	scl_ioctl *ctl = data;

	if (ctl->msg)
		print_kmsg(ctl->msg);

	if (ioctl(ctl->fd, ctl->ctl_id, ctl->data) < 0) {
		switch (errno) {
		case EIO:
			print_kmsg("ioctl failed");
			return CMD_REQ_RETRY;
		case EFAULT:
			printf("********* ISP ERROR, incorrect data*******\n");
			ISP_ERR("********* ISP ERROR, incorrect data*******\n");
			return CMD_REQ_DATAERR;
		default:
			break;
		}
	}
	return CMD_REQ_DONE;
}

/* The call is made later, from the list: data must stay valid, so all callers use static memory. */
static inline void xioctl(scl_ioctl *s_ioctl, int fd, u32 ctl_id, void *data, const char *msg)
{
	s_ioctl->fd = fd;
	s_ioctl->ctl_id = ctl_id;
	s_ioctl->data = data;
	s_ioctl->msg = msg;

	if (cmd_list_size_safe(GET_SCL_VE_CMD_LIST()) < VE_CMD_MAX)
		cmd_list_put_safe(GET_SCL_VE_CMD_LIST(), get_global_fcount(), SclCmdReqCB, s_ioctl);
}

static inline void ioctlRes(scl_handle_t *handle, res_ioctl *res)
{
	ST_IOCTL_HVSP_SCINFORM_CONFIG stCfg;

	memset(&stCfg, 0, sizeof(stCfg));
	ioctl(handle->g_FD[E_DRV_ID_HVSP1], IOCTL_HVSP_GET_INFORM_CONFIG, &stCfg);
	res->width = stCfg.u16Width;
	res->height = stCfg.u16Height;
}

void scl_ve_isr(void)
{
	cmd_list_proc_safe(GET_SCL_VE_CMD_LIST());
}

int Open_Device(EN_DRV_ID_TYPE enDrvID)
{
	int ret;
	char device_name[E_DRV_ID_NUM][50] = {
		"/dev/mhvsp1",
		"/dev/mhvsp2",
		"/dev/mhvsp3",
		"/dev/mscldma1",
		"/dev/mscldma2",
		"/dev/mscldma3",
		"/dev/mscldma4",
		"/dev/mvip",
		"/dev/mpnl",
		"/dev/msys",
		"/dev/mem",
	};

	printf("ID is %d\n", enDrvID);
	if (enDrvID >= E_DRV_ID_NUM) {
		printf("ID is not correct\n");
		ret = 0;
	} else {
		ret = IspSysOpen(device_name[enDrvID], O_RDWR);
		if (ret == -1)
			printf("open %s fail\n", device_name[enDrvID]);
		else
			printf("[open]open %s  %d sucess\n", device_name[enDrvID], ret);
	}
	return ret;
}

void Close_Device(int dev)
{
	if (dev > 0)
		IspSysClose(dev);
}

int DrvSclVip_Close_Uio(void)
{
	return 0;
}

int DrvSclHvsp1_Close_Uio(void)
{
	return 0;
}

int DrvSclOpen_Uio(u8 SCL0or1)
{
	return SCL0or1;
}

int DrvSclClose_Uio(u8 SCL0or1)
{
	return SCL0or1;
}

void LDC_TblReadFile(void **pBinbuf, long *pFileSize, char *pFileName)
{
	FILE *pFile;
	long lFileSize;

	pFile = IspSysFOpen(pFileName, "rb");
	if (!pFile)
		return;

	fseek(pFile, 0, SEEK_END);
	lFileSize = ftell(pFile);
	rewind(pFile);
	if (*pBinbuf)
		fread(*pBinbuf, 1, lFileSize, pFile);
	IspSysFClose(pFile);
	*pFileSize = lFileSize;
}

/* The file names of the caller are not used, the tables always come from these files. */
static int pVIP_IQ_LDC_Cfg(scl_handle_t *handle, IQVIP_LDC_CFG ldc)
{
	static ST_IOCTL_VIP_LDC_CONFIG stVIPCfg;
	static ST_IOCTL_VIP_LDC_DMAP_CONFIG stVIPDmapCfg;
	static ST_IOCTL_VIP_LDC_SRAM_CONFIG stVIPSramCfg;
	static bool LDC_sucess = FALSE;
	static int LDC_sucessCount;
	static void *u64Vir_data;
	int ret = 0;
	unsigned long long u64Vir_Addr;
	void *u64Vir_datahor = NULL;
	void *u64Vir_dataver = NULL;
	MSYS_ADDR_TRANSLATION_INFO msys_addr_trans_info = {
		.VerChk_Version = MSYS_VERSION,
		.VerChk_Size = sizeof(MSYS_ADDR_TRANSLATION_INFO),
	};
	ST_IOCTL_HVSP_REQ_MEM_CONFIG stHvspReqMemCfg;
	MSYS_DMEM_INFO stMsysMemInfo;
	long lFileSize;
	char dmappath[100] = "/data/cfg/DumpDataLDC_DistMapMIUPack_0000.bin";
	char horpath[100] = "/data/cfg/DumpDataLDC_Coeff_HorMIUPack_0000.bin";
	char verpath[100] = "/data/cfg/DumpDataLDC_Coeff_VerMIUPack_0000.bin";

	if (LDC_sucess == TRUE) {
		if (LDC_sucessCount < 6) {
			LDC_sucessCount++;
			if (LDC_sucessCount == 2) {
				LDC_TblReadFile(&u64Vir_data, &lFileSize, dmappath);
				if (u64Vir_data) {
					IspSysMunmap(u64Vir_data, stMsysMemInfo.length / 2);
					u64Vir_data = NULL;
				}
			}
		}
		return 1;
	}

	stHvspReqMemCfg.u16Pitch = 1920;
	stHvspReqMemCfg.u16Vsize = 1080;
	stHvspReqMemCfg.u32MemSize = 1920 * 1080 * 4;
	FILL_VERCHK(stHvspReqMemCfg, HVSP_VERSION);
	ioctl(handle->g_FD[E_DRV_ID_HVSP1], IOCTL_HVSP_REQ_MEM_CONFIG, &stHvspReqMemCfg);

	stVIPCfg.stEn.bLdc_path_sel = 0x10;
	stVIPCfg.stEn.bEn_ldc = ldc.vip_ldc.stEn.bEn_ldc;
	stVIPCfg.stmd.en422to444 = ldc.vip_ldc.stmd.en422to444;
	stVIPCfg.stmd.en444to422 = ldc.vip_ldc.stmd.en444to422;
	stVIPCfg.stFCfg.bEn = 0;
	stVIPCfg.stFCfg.u8framecnt = 0;

	memset(&stMsysMemInfo, 0, sizeof(stMsysMemInfo));
	strcpy(stMsysMemInfo.name, "FGPALDCDMAP");
	FILL_VERCHK(stMsysMemInfo, MSYS_VERSION);
	ioctl(handle->g_FD[E_DRV_ID_MSYS], IOCTL_MSYS_RELEASE_DMEM, &stMsysMemInfo);

	stMsysMemInfo.length = 0x20000;
	FILL_VERCHK(stMsysMemInfo, MSYS_VERSION);
	ioctl(handle->g_FD[E_DRV_ID_MSYS], IOCTL_MSYS_REQUEST_DMEM, &stMsysMemInfo);

	msys_addr_trans_info.addr = stMsysMemInfo.phys;
	u64Vir_data = IspSysMmap(NULL, stMsysMemInfo.length / 2, PROT_READ | PROT_WRITE, MAP_SHARED,
				 handle->g_FD[E_DRV_ID_MEM], stMsysMemInfo.phys);
	u64Vir_datahor = IspSysMmap(NULL, stMsysMemInfo.length / 4, PROT_READ | PROT_WRITE, MAP_SHARED,
				    handle->g_FD[E_DRV_ID_MEM], stMsysMemInfo.phys + 0x10000);
	u64Vir_dataver = IspSysMmap(NULL, stMsysMemInfo.length / 4, PROT_READ | PROT_WRITE, MAP_SHARED,
				    handle->g_FD[E_DRV_ID_MEM], stMsysMemInfo.phys + 0x18000);
	ioctl(handle->g_FD[E_DRV_ID_MSYS], IOCTL_MSYS_PHYS_TO_MIU, &msys_addr_trans_info);
	u64Vir_Addr = msys_addr_trans_info.addr;

	stVIPDmapCfg.bEnPowerSave = 0;
	stVIPDmapCfg.stFCfg.bEn = 0;
	stVIPDmapCfg.stFCfg.u8framecnt = 0;
	stVIPDmapCfg.u16DMAPWidth = 1920;
	stVIPDmapCfg.u32DMAPaddr = u64Vir_Addr;
	stVIPDmapCfg.u8DMAPoffset = 0;

	stVIPSramCfg.stFCfg.bEn = 0;
	stVIPSramCfg.stFCfg.u8framecnt = 0;
	stVIPSramCfg.u16SRAMhoramount = 263;
	stVIPSramCfg.u16SRAMveramount = 263;
	stVIPSramCfg.u16SRAMhorstr = 0;
	stVIPSramCfg.u16SRAMverstr = 0;
	stVIPSramCfg.u32loadhoraddr = u64Vir_Addr + 0x10000;
	stVIPSramCfg.u32loadveraddr = u64Vir_Addr + 0x18000;

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		ret = -1;
		goto exit;
	}
	FILL_VERCHK(stVIPDmapCfg, VIP_VERSION);
	ioctl(handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_LDC_DMAP_CONFIG, &stVIPDmapCfg);

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPSramCfg, VIP_VERSION);
	ioctl(handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_LDC_SRAM_CONFIG, &stVIPSramCfg);

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		ret = -1;
		goto exit;
	}
	FILL_VERCHK(stVIPCfg, VIP_VERSION);
	if (ioctl(handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_LDC_CONFIG, &stVIPCfg) == 0) {
		LDC_sucess = TRUE;
		LDC_TblReadFile(&u64Vir_datahor, &lFileSize, horpath);
		LDC_TblReadFile(&u64Vir_dataver, &lFileSize, verpath);
	}
	ret = 1;

exit:
	if (u64Vir_data && LDC_sucess == FALSE) {
		IspSysMunmap(u64Vir_data, stMsysMemInfo.length / 2);
		u64Vir_data = NULL;
	}
	if (u64Vir_datahor) {
		IspSysMunmap(u64Vir_datahor, stMsysMemInfo.length / 4);
		u64Vir_datahor = NULL;
	}
	if (u64Vir_dataver) {
		IspSysMunmap(u64Vir_dataver, stMsysMemInfo.length / 4);
		u64Vir_dataver = NULL;
	}
	return ret;
}

static int pVIP_IQ_NLM_Cfg(scl_handle_t *handle, IQVIP_NLM_CFG nlm)
{
	static ST_IOCTL_VIP_NLM_CONFIG stVIPCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;

	property_get("iq.debug.nlm_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPCfg.stFCfg.bEn = nlm.vip_nlm.stFCfg.bEn;
	stVIPCfg.stFCfg.u8framecnt = nlm.vip_nlm.stFCfg.u8framecnt;
	stVIPCfg.stNLM.bNlm_en = nlm.vip_nlm.stNLM.bNlm_en;
	stVIPCfg.stNLM.enAvgmode = nlm.vip_nlm.stNLM.enAvgmode;
	stVIPCfg.stNLM.bnlm_bdry_en = nlm.vip_nlm.stNLM.bnlm_bdry_en;
	stVIPCfg.stNLM.bnlm_post_luma_adap_en = nlm.vip_nlm.stNLM.bnlm_post_luma_adap_en;
	stVIPCfg.stNLM.bnlm_luma_adap_en = nlm.vip_nlm.stNLM.bnlm_luma_adap_en;
	stVIPCfg.stNLM.bnlm_dsw_adap_en = nlm.vip_nlm.stNLM.bnlm_dsw_adap_en;
	stVIPCfg.stNLM.bnlmdsw_lpf_en = nlm.vip_nlm.stNLM.bnlmdsw_lpf_en;
	stVIPCfg.stNLM.bnlm_region_adap_en = nlm.vip_nlm.stNLM.bnlm_region_adap_en;
	stVIPCfg.stNLM.u8nlm_region_adap_size_config = nlm.vip_nlm.stNLM.u8nlm_region_adap_size_config;
	stVIPCfg.stNLM.bnlm_bypass_en = nlm.vip_nlm.stNLM.bnlm_bypass_en;
	stVIPCfg.stNLM.u8nlm_fin_gain = nlm.vip_nlm.stNLM.u8nlm_fin_gain;
	stVIPCfg.stNLM.u8nlm_sad_shift = nlm.vip_nlm.stNLM.u8nlm_sad_shift;
	stVIPCfg.stNLM.u8nlm_sad_gain = nlm.vip_nlm.stNLM.u8nlm_sad_gain;
	stVIPCfg.stNLM.u8nlm_dsw_ratio = nlm.vip_nlm.stNLM.u8nlm_dsw_ratio;
	stVIPCfg.stNLM.u8nlm_dsw_offset = nlm.vip_nlm.stNLM.u8nlm_dsw_offset;
	stVIPCfg.stNLM.u8nlm_dsw_shift = nlm.vip_nlm.stNLM.u8nlm_dsw_shift;
	stVIPCfg.stNLM.bnlm_histIIR_en = nlm.vip_nlm.stNLM.bnlm_histIIR_en;
	stVIPCfg.stNLM.u8nlm_histIIR = nlm.vip_nlm.stNLM.u8nlm_histIIR;
	for (i = 0; i < 32; i++)
		stVIPCfg.stNLM.u8nlm_weight_lut[i] = nlm.vip_nlm.stNLM.u8nlm_weight_lut[i];
	for (i = 0; i < 64; i++)
		stVIPCfg.stNLM.u8nlm_luma_adap_gain_lut[i] = nlm.vip_nlm.stNLM.u8nlm_luma_adap_gain_lut[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stNLM.u8nlm_post_luma_adap_gain_lut[i] = nlm.vip_nlm.stNLM.u8nlm_post_luma_adap_gain_lut[i];
	for (i = 0; i < 9; i++)
		stVIPCfg.stNLM.u8nlm_dist_weight_7x7_lut[i] = nlm.vip_nlm.stNLM.u8nlm_dist_weight_7x7_lut[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stNLM.u8nlm_main_snr_lut[i] = nlm.vip_nlm.stNLM.u8nlm_main_snr_lut[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stNLM.u8nlm_wb_snr_lut[i] = nlm.vip_nlm.stNLM.u8nlm_wb_snr_lut[i];
	stVIPCfg.stSRAM.u32Baseadr = nlm.stSRAM.u32Baseadr;
	stVIPCfg.stSRAM.bEn = nlm.stSRAM.bEn;
	stVIPCfg.stSRAM.u32viradr = nlm.stSRAM.u32viradr;

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_NLM_CONFIG, &stVIPCfg, "CQ_IQ_NLM");
	return 1;
}

static int pVIP_IQ_FCC_Cfg(scl_handle_t *handle, IQVIP_FCC_CFG fcc)
{
	static ST_IOCTL_VIP_FCC_CONFIG stVIPCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;
	int j;

	property_get("iq.debug.fcc_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPCfg.stFCfg.bEn = fcc.vip_fcc.stFCfg.bEn;
	stVIPCfg.stFCfg.u8framecnt = fcc.vip_fcc.stFCfg.u8framecnt;
	stVIPCfg.stfr.bfcc_fr_en = fcc.vip_fcc.stfr.bfcc_fr_en;
	for (i = 0; i < 4; i++) {
		stVIPCfg.stfr.bEn[i] = fcc.vip_fcc.stfr.bEn[i];
		stVIPCfg.stfr.u8YWinNum[i] = fcc.vip_fcc.stfr.u8YWinNum[i];
		for (j = 0; j < 17; j++)
			stVIPCfg.stfr.u8Ywin_LUT[i].u8fcc_adp_Y_LUT[j] =
				fcc.vip_fcc.stfr.u8Ywin_LUT[i].u8fcc_adp_Y_LUT[j];
	}
	for (i = 0; i < 8; i++) {
		stVIPCfg.stT[i].bEn = fcc.vip_fcc.stT[i].bEn;
		stVIPCfg.stT[i].u8Cb = fcc.vip_fcc.stT[i].u8Cb;
		stVIPCfg.stT[i].u8Cr = fcc.vip_fcc.stT[i].u8Cr;
		stVIPCfg.stT[i].u8K = fcc.vip_fcc.stT[i].u8K;
		stVIPCfg.stT[i].u8LSB_Cb = fcc.vip_fcc.stT[i].u8LSB_Cb;
		stVIPCfg.stT[i].u8LSB_Cr = fcc.vip_fcc.stT[i].u8LSB_Cr;
		for (j = 0; j < 4; j++) {
			stVIPCfg.stT[i].u8Range[j] = fcc.vip_fcc.stT[i].u8Range[j];
			stVIPCfg.stT[i].u16FullRange[j] = fcc.vip_fcc.stT[i].u16FullRange[j];
		}
	}
	stVIPCfg.stT9.bEn = fcc.vip_fcc.stT9.bEn;
	stVIPCfg.stT9.u8K = fcc.vip_fcc.stT9.u8K;
	stVIPCfg.stT9.u8Cr = fcc.vip_fcc.stT9.u8Cr;
	stVIPCfg.stT9.u8Cb = fcc.vip_fcc.stT9.u8Cb;
	stVIPCfg.stT9.bfirstEn = fcc.vip_fcc.stT9.bfirstEn;
	stVIPCfg.stT9.u8frCb = fcc.vip_fcc.stT9.u8frCb;
	stVIPCfg.stT9.u8LSB_Cb = fcc.vip_fcc.stT9.u8LSB_Cb;
	stVIPCfg.stT9.u8frCr = fcc.vip_fcc.stT9.u8frCr;
	stVIPCfg.stT9.u8LSB_Cr = fcc.vip_fcc.stT9.u8LSB_Cr;
	for (i = 0; i < 4; i++)
		stVIPCfg.stT9.u16FullRange[i] = fcc.vip_fcc.stT9.u16FullRange[i];

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_FCC_CONFIG, &stVIPCfg, "CQ_IQ_FCC");
	return 1;
}

static int pVIP_IQ_IHC_Cfg(scl_handle_t *handle, IQVIP_IHC_CFG ihc)
{
	static ST_IOCTL_VIP_IHC_CONFIG stVIPIHCCfg;
	static ST_IOCTL_VIP_IHCICC_CONFIG stIHCICC;
	static scl_ioctl s_ioctl;
	static scl_ioctl s_ioctl_ADP;
	char strProp[32];
	int i;

	property_get("iq.debug.ihc_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPIHCCfg.stFCfg.bEn = ihc.vip_ihc.stFCfg.bEn;
	stVIPIHCCfg.stFCfg.u8framecnt = ihc.vip_ihc.stFCfg.u8framecnt;
	stVIPIHCCfg.stOnOff.bIHC_en = ihc.vip_ihc.stOnOff.bIHC_en;
	stVIPIHCCfg.stYmd.bIHC_y_mode_en = ihc.vip_ihc.stYmd.bIHC_y_mode_en;
	stVIPIHCCfg.stYmd.bIHC_y_mode_diff_color_en = ihc.vip_ihc.stYmd.bIHC_y_mode_diff_color_en;
	stVIPIHCCfg.stDither.bIHC_dither_en = ihc.vip_ihc.stDither.bIHC_dither_en;
	for (i = 0; i < 64; i++)
		((u8 *)stVIPIHCCfg.stset.stIHC_color)[i] = ((u8 *)ihc.vip_ihc.stset.stIHC_color)[i];
	for (i = 0; i < 64; i++)
		((u8 *)stIHCICC.stYmdset.stYmode_Yvalue_color)[i] =
			((u8 *)ihc.vip_ihcicc.stYmdset.stYmode_Yvalue_color)[i];
	stIHCICC.stFCfg.bEn = ihc.vip_ihcicc.stFCfg.bEn;
	stIHCICC.stFCfg.u8framecnt = ihc.vip_ihcicc.stFCfg.u8framecnt;
	for (i = 0; i < 4; i++)
		stIHCICC.stYmdall.u8ihc_icc_y[i] = ihc.vip_ihcicc.stYmdall.u8ihc_icc_y[i];

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPIHCCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_IHC_CONFIG, &stVIPIHCCfg, "CQ_IQ_IHC");
	FILL_VERCHK(stIHCICC, VIP_VERSION);
	xioctl(&s_ioctl_ADP, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_IHCICC_CONFIG, &stIHCICC,
	       "CQ_IQ_IHC_ADP");
	return 1;
}

static int pVIP_IQ_ICC_Cfg(scl_handle_t *handle, IQVIP_ICC_CFG icc)
{
	static ST_IOCTL_VIP_ICC_CONFIG stVIPICCCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;

	property_get("iq.debug.icc_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPICCCfg.stFCfg.bEn = icc.vip_icc.stFCfg.bEn;
	stVIPICCCfg.stFCfg.u8framecnt = icc.vip_icc.stFCfg.u8framecnt;
	stVIPICCCfg.stEn.bICC_en = icc.vip_icc.stEn.bICC_en;
	stVIPICCCfg.stEn.bcbcr_to_uv_en = icc.vip_icc.stEn.bcbcr_to_uv_en;
	stVIPICCCfg.stEn.u8common_minus_gain = icc.vip_icc.stEn.u8common_minus_gain;
	stVIPICCCfg.stEn.u8sa_min = icc.vip_icc.stEn.u8sa_min;
	stVIPICCCfg.stEn.u16step_sa_user = icc.vip_icc.stEn.u16step_sa_user;
	stVIPICCCfg.stYmd.icc_y_mode_en = icc.vip_icc.stYmd.icc_y_mode_en;
	stVIPICCCfg.stYmd.icc_y_mode_diff_color_en = icc.vip_icc.stYmd.icc_y_mode_diff_color_en;
	for (i = 0; i < 96; i++)
		((u8 *)stVIPICCCfg.stYmd.stICC_color)[i] = ((u8 *)icc.vip_icc.stYmd.stICC_color)[i];
	for (i = 0; i < 32; i++)
		((u8 *)stVIPICCCfg.stSet.stICC_color)[i] = ((u8 *)icc.vip_icc.stSet.stICC_color)[i];
	stVIPICCCfg.stDither.bICC_dither_en = icc.vip_icc.stDither.bICC_dither_en;

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPICCCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_ICC_CONFIG, &stVIPICCCfg, "CQ_IQ_ICC");
	return 1;
}

static int pVIP_IQ_IBC_Cfg(scl_handle_t *handle, IQVIP_IBC_CFG ibc)
{
	static ST_IOCTL_VIP_IBC_CONFIG stVIPCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;

	property_get("iq.debug.ibc_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPCfg.stFCfg.bEn = ibc.vip_ibc.stFCfg.bEn;
	stVIPCfg.stFCfg.u8framecnt = ibc.vip_ibc.stFCfg.u8framecnt;
	stVIPCfg.stEn.bIBC_en = ibc.vip_ibc.stEn.bIBC_en;
	stVIPCfg.stEn.u8IBC_coring_thrd = ibc.vip_ibc.stEn.u8IBC_coring_thrd;
	stVIPCfg.stEn.bIBC_y_adjust_lpf_en = ibc.vip_ibc.stEn.bIBC_y_adjust_lpf_en;
	stVIPCfg.stDither.bIBC_dither_en = ibc.vip_ibc.stDither.bIBC_dither_en;
	for (i = 0; i < 16; i++)
		stVIPCfg.stSet.u8ycolor_adj[i] = ibc.vip_ibc.stSet.u8ycolor_adj[i];

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_IBC_CONFIG, &stVIPCfg, "CQ_IQ_IBC");
	return 1;
}

static int pVIP_IQ_ACK_Cfg(scl_handle_t *handle, IQVIP_ACK_CFG ack)
{
	static ST_IOCTL_VIP_ACK_CONFIG stVIPCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];

	property_get("iq.debug.ack_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPCfg.stFCfg.bEn = ack.vip_ack.stFCfg.bEn;
	stVIPCfg.stFCfg.u8framecnt = ack.vip_ack.stFCfg.u8framecnt;
	stVIPCfg.stACK.backen = ack.vip_ack.stACK.backen;
	stVIPCfg.stACK.bYswitch_dithen = ack.vip_ack.stACK.bYswitch_dithen;
	stVIPCfg.stACK.bYswitchen = ack.vip_ack.stACK.bYswitchen;
	stVIPCfg.stACK.u8Uswitch = ack.vip_ack.stACK.u8Uswitch;
	stVIPCfg.stACK.u8Vswitch = ack.vip_ack.stACK.u8Vswitch;
	stVIPCfg.stACK.u8Ythrd = ack.vip_ack.stACK.u8Ythrd;
	stVIPCfg.stACK.u8offset = ack.vip_ack.stACK.u8offset;
	stVIPCfg.stACK.u8yslot = ack.vip_ack.stACK.u8yslot;
	stVIPCfg.stACK.u8limit = ack.vip_ack.stACK.u8limit;
	stVIPCfg.stACK.bCcompen = ack.vip_ack.stACK.bCcompen;
	stVIPCfg.stACK.u8Cthrd = ack.vip_ack.stACK.u8Cthrd;
	stVIPCfg.stACK.u8Crange = ack.vip_ack.stACK.u8Crange;
	stVIPCfg.stclip.bclamp_en = ack.vip_ack.stclip.bclamp_en;
	stVIPCfg.stclip.u16y_max_clamp = ack.vip_ack.stclip.u16y_max_clamp;
	stVIPCfg.stclip.u16y_min_clamp = ack.vip_ack.stclip.u16y_min_clamp;
	stVIPCfg.stclip.u16cb_max_clamp = ack.vip_ack.stclip.u16cb_max_clamp;
	stVIPCfg.stclip.u16cb_min_clamp = ack.vip_ack.stclip.u16cb_min_clamp;
	stVIPCfg.stclip.u16cr_max_clamp = ack.vip_ack.stclip.u16cr_max_clamp;
	stVIPCfg.stclip.u16cr_min_clamp = ack.vip_ack.stclip.u16cr_min_clamp;

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_ACK_CONFIG, &stVIPCfg, "CQ_IQ_ACK");
	return 1;
}

static int pVIP_IQ_UVC_Cfg(scl_handle_t *handle, IQVIP_UVC_CFG uvc)
{
	static ST_IOCTL_VIP_UVC_CONFIG stVIPUVCCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];

	property_get("iq.debug.uvc_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPUVCCfg.stFCfg.bEn = uvc.vip_uvc.stFCfg.bEn;
	stVIPUVCCfg.stFCfg.u8framecnt = uvc.vip_uvc.stFCfg.u8framecnt;
	stVIPUVCCfg.stUVC.buvc_en = uvc.vip_uvc.stUVC.buvc_en;
	stVIPUVCCfg.stUVC.u8uvc_locate = uvc.vip_uvc.stUVC.u8uvc_locate;
	stVIPUVCCfg.stUVC.u8uvc_gain_high_limit_lsb = uvc.vip_uvc.stUVC.u8uvc_gain_high_limit_lsb;
	stVIPUVCCfg.stUVC.u8uvc_gain_high_limit_msb = uvc.vip_uvc.stUVC.u8uvc_gain_high_limit_msb;
	stVIPUVCCfg.stUVC.u8uvc_gain_low_limit_lsb = uvc.vip_uvc.stUVC.u8uvc_gain_low_limit_lsb;
	stVIPUVCCfg.stUVC.u8uvc_gain_low_limit_msb = uvc.vip_uvc.stUVC.u8uvc_gain_low_limit_msb;
	stVIPUVCCfg.stUVC.buvc_adaptive_luma_en = uvc.vip_uvc.stUVC.buvc_adaptive_luma_en;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_y_input = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_y_input;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_black_step = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_black_step;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_white_step = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_white_step;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_black_th = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_black_th;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_white_th = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_white_th;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_gain_low = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_gain_low;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_gain_med = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_gain_med;
	stVIPUVCCfg.stUVC.u8uvc_adaptive_luma_gain_high = uvc.vip_uvc.stUVC.u8uvc_adaptive_luma_gain_high;
	stVIPUVCCfg.stUVC.buvc_rgb_en = uvc.vip_uvc.stUVC.buvc_rgb_en;
	stVIPUVCCfg.stUVC.buvc_dlc_fullrange_en = uvc.vip_uvc.stUVC.buvc_dlc_fullrange_en;
	stVIPUVCCfg.stUVC.u8uvc_low_sat_prot_thrd = uvc.vip_uvc.stUVC.u8uvc_low_sat_prot_thrd;
	stVIPUVCCfg.stUVC.u8uvc_low_sat_min_strength = uvc.vip_uvc.stUVC.u8uvc_low_sat_min_strength;
	stVIPUVCCfg.stUVC.buvc_low_y_sat_prot_en = uvc.vip_uvc.stUVC.buvc_low_y_sat_prot_en;
	stVIPUVCCfg.stUVC.buvc_lpf_en = uvc.vip_uvc.stUVC.buvc_lpf_en;
	stVIPUVCCfg.stUVC.buvc_low_sat_prot_en = uvc.vip_uvc.stUVC.buvc_low_sat_prot_en;
	stVIPUVCCfg.stUVC.buvc_low_y_prot_en = uvc.vip_uvc.stUVC.buvc_low_y_prot_en;
	stVIPUVCCfg.stUVC.u8uvc_low_sat_prot_slope = uvc.vip_uvc.stUVC.u8uvc_low_sat_prot_slope;
	stVIPUVCCfg.stUVC.u8uvc_low_y_prot_slope = uvc.vip_uvc.stUVC.u8uvc_low_y_prot_slope;
	stVIPUVCCfg.stUVC.enAdp_Ysel = uvc.vip_uvc.stUVC.enAdp_Ysel;
	stVIPUVCCfg.stUVC.u8uvc_low_y_prot_thrd = uvc.vip_uvc.stUVC.u8uvc_low_y_prot_thrd;
	stVIPUVCCfg.stUVC.u8uvc_low_y_min_strength = uvc.vip_uvc.stUVC.u8uvc_low_y_min_strength;

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPUVCCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_UVC_CONFIG, &stVIPUVCCfg, "CQ_IQ_UVC");
	return 1;
}

static int pVIP_IQ_LCE_Cfg(scl_handle_t *handle, IQVIP_LCE_CFG lce)
{
	static ST_IOCTL_VIP_LCE_CONFIG stVIPLCECfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;

	property_get("iq.debug.lce_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPLCECfg.stFCfg.bEn = lce.vip_lce.stFCfg.bEn;
	stVIPLCECfg.stFCfg.u8framecnt = lce.vip_lce.stFCfg.u8framecnt;
	stVIPLCECfg.stOnOff.bLCE_En = lce.vip_lce.stOnOff.bLCE_En;
	stVIPLCECfg.stOnOff.u8ControlNum = lce.vip_lce.stOnOff.u8ControlNum;
	stVIPLCECfg.stDITHER.bLCE_Dither_En = lce.vip_lce.stDITHER.bLCE_Dither_En;
	stVIPLCECfg.stSet.bLCE_sodc_alpha_en = lce.vip_lce.stSet.bLCE_sodc_alpha_en;
	stVIPLCECfg.stSet.bLce_dering_alpha_en = lce.vip_lce.stSet.bLce_dering_alpha_en;
	stVIPLCECfg.stSet.enLce_y_ave_sel = lce.vip_lce.stSet.enLce_y_ave_sel;
	stVIPLCECfg.stSet.bLce_3curve_en = lce.vip_lce.stSet.bLce_3curve_en;
	stVIPLCECfg.stSet.u8Lce_std_slop1 = lce.vip_lce.stSet.u8Lce_std_slop1;
	stVIPLCECfg.stSet.u8Lce_std_slop2 = lce.vip_lce.stSet.u8Lce_std_slop2;
	stVIPLCECfg.stSet.u8Lce_std_th1 = lce.vip_lce.stSet.u8Lce_std_th1;
	stVIPLCECfg.stSet.u8Lce_std_th2 = lce.vip_lce.stSet.u8Lce_std_th2;
	stVIPLCECfg.stSet.u8Lce_gain_min = lce.vip_lce.stSet.u8Lce_gain_min;
	stVIPLCECfg.stSet.u8Lce_sodc_low_alpha = lce.vip_lce.stSet.u8Lce_sodc_low_alpha;
	stVIPLCECfg.stSet.u8Lce_sodc_low_th = lce.vip_lce.stSet.u8Lce_sodc_low_th;
	stVIPLCECfg.stSet.u8Lce_sodc_slop = lce.vip_lce.stSet.u8Lce_sodc_slop;
	stVIPLCECfg.stSet.u8Lce_diff_gain = lce.vip_lce.stSet.u8Lce_diff_gain;
	stVIPLCECfg.stSet.u8Lce_gain_complex = lce.vip_lce.stSet.u8Lce_gain_complex;
	stVIPLCECfg.stSet.u8Lce_dsw_minsadgain = lce.vip_lce.stSet.u8Lce_dsw_minsadgain;
	stVIPLCECfg.stSet.u8Lce_dsw_gain = lce.vip_lce.stSet.u8Lce_dsw_gain;
	stVIPLCECfg.stSet.u8Lce_gain_max = lce.vip_lce.stSet.u8Lce_gain_max;
	stVIPLCECfg.stSet.u8LCE_dsw_thrd = lce.vip_lce.stSet.u8LCE_dsw_thrd;
	for (i = 0; i < 4; i++)
		stVIPLCECfg.stCurve.u8Curve_Thread[i] = lce.vip_lce.stCurve.u8Curve_Thread[i];
	for (i = 0; i < 16; i++)
		stVIPLCECfg.stCurve.u16Curve1[i] = lce.vip_lce.stCurve.u16Curve1[i];
	for (i = 0; i < 16; i++)
		stVIPLCECfg.stCurve.u16Curve2[i] = lce.vip_lce.stCurve.u16Curve2[i];
	for (i = 0; i < 16; i++)
		stVIPLCECfg.stCurve.u16Curve3[i] = lce.vip_lce.stCurve.u16Curve3[i];

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPLCECfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_LCE_CONFIG, &stVIPLCECfg, "CQ_IQ_LCE");
	return 1;
}

static int pVIP_IQ_HIST_Get(scl_handle_t *handle, ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT *stVIPhistRep)
{
	ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT stVIPhistRep1;

	ioctl(handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_GET_DLC_HIST_REPORT, &stVIPhistRep1);
	*stVIPhistRep = stVIPhistRep1;
	return 0;
}

static int pVIP_IQ_HIST_Cfg(scl_handle_t *handle, IQVIP_DLC_CFG dlc)
{
	ST_IOCTL_VIP_DLC_HISTOGRAM_CONFIG stVIPhistCfg;
	MSYS_ADDR_TRANSLATION_INFO msys_addr_trans_info;
	MSYS_DMEM_INFO stMsysMemInfo;
	int ret;

	FILL_VERCHK(msys_addr_trans_info, MSYS_VERSION);
	FILL_VERCHK(stMsysMemInfo, MSYS_VERSION);
	stVIPhistCfg.stFCfg.bEn = dlc.vip_dlc_cfg.stFCfg.bEn;
	stVIPhistCfg.stFCfg.u8framecnt = dlc.vip_dlc_cfg.stFCfg.u8framecnt;

	strcpy(stMsysMemInfo.name, "DLC_MEM");
	stMsysMemInfo.length = 0x400;
	ret = ioctl(handle->g_FD[E_DRV_ID_MSYS], IOCTL_MSYS_REQUEST_DMEM, &stMsysMemInfo);
	if (!stMsysMemInfo.kvirt || ret < 0) {
		printf("\n\n\nAllocate Mem fail !!!!!\n\n\n");
		return -1;
	}
	msys_addr_trans_info.addr = stMsysMemInfo.phys;
	if (ioctl(handle->g_FD[E_DRV_ID_MSYS], IOCTL_MSYS_PHYS_TO_MIU, &msys_addr_trans_info) < 0) {
		if (g_log_fd) {
			fprintf(g_log_fd, "IOCTL_MSYS_PHYS_TO_MIU failed, %s,%d\n", __FILE__, __LINE__);
			fflush(g_log_fd);
		} else {
			fprintf(stdout, "IOCTL_MSYS_PHYS_TO_MIU failed, %s,%d\n", __FILE__, __LINE__);
		}
	}
	handle->addr = (u32)IspSysMmap(NULL, stMsysMemInfo.length, PROT_READ | PROT_WRITE, MAP_SHARED,
				       handle->g_FD[E_DRV_ID_MEM], stMsysMemInfo.phys);
	handle->length = stMsysMemInfo.length;

	stVIPhistCfg.bVariable_Section = 0;
	stVIPhistCfg.bcurve_fit_en = 0;
	stVIPhistCfg.bcurve_fit_rgb_en = 0;
	stVIPhistCfg.bDLCdither_en = 0;
	stVIPhistCfg.bhis_y_rgb_mode_en = 0;
	stVIPhistCfg.bstatic = 1;
	stVIPhistCfg.bRange = 0;
	stVIPhistCfg.u16Vst = dlc.vip_dlc_cfg.stHistV.u16statistic_v_start;
	stVIPhistCfg.u16Hst = dlc.vip_dlc_cfg.stHistH.u16statistic_h_start;
	stVIPhistCfg.u16Vnd = dlc.vip_dlc_cfg.stHistV.u16statistic_v_end;
	stVIPhistCfg.u16Hnd = dlc.vip_dlc_cfg.stHistH.u16statistic_h_end;
	stVIPhistCfg.bstat_MIU = 1;
	stVIPhistCfg.u8HistSft = 5;
	stVIPhistCfg.u8trig_ref_mode = 1;
	stVIPhistCfg.u32StatBase[0] = msys_addr_trans_info.addr;
	stVIPhistCfg.u32StatBase[1] = msys_addr_trans_info.addr + 0x200;
	FILL_VERCHK(stVIPhistCfg, VIP_VERSION);
	ioctl(handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_DLC_HIST_CONFIG, &stVIPhistCfg);
	return 0;
}

static int pVIP_IQ_DLC_Cfg(scl_handle_t *handle, IQVIP_DLC_CFG dlc)
{
	static ST_IOCTL_VIP_DLC_CONFIG stVIPDLCCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;

	property_get("iq.debug.dlc_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPDLCCfg.stFCfg.bEn = dlc.vip_hist_cfg.stFCfg.bEn;
	stVIPDLCCfg.stFCfg.u8framecnt = dlc.vip_hist_cfg.stFCfg.u8framecnt;
	stVIPDLCCfg.stGainOffset.u16Dlc_in_y_gain = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_in_y_gain;
	stVIPDLCCfg.stGainOffset.u16Dlc_in_y_offset = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_in_y_offset;
	stVIPDLCCfg.stGainOffset.u16Dlc_in_c_gain = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_in_c_gain;
	stVIPDLCCfg.stGainOffset.u16Dlc_in_c_offset = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_in_c_offset;
	stVIPDLCCfg.stGainOffset.u16Dlc_out_y_gain = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_out_y_gain;
	stVIPDLCCfg.stGainOffset.u16Dlc_out_y_offset = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_out_y_offset;
	stVIPDLCCfg.stGainOffset.u16Dlc_out_c_gain = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_out_c_gain;
	stVIPDLCCfg.stGainOffset.u16Dlc_out_c_offset = dlc.vip_dlc_cfg.stGainOffset.u16Dlc_out_c_offset;
	stVIPDLCCfg.stEn.bcurve_fit_en = dlc.vip_dlc_cfg.stEn.bcurve_fit_en;
	stVIPDLCCfg.stEn.bstatistic_en = dlc.vip_dlc_cfg.stEn.bstatistic_en;
	stVIPDLCCfg.stEn.bcurve_fit_var_pw_en = dlc.vip_dlc_cfg.stEn.bcurve_fit_var_pw_en;
	for (i = 0; i < 64; i++) {
		stVIPDLCCfg.stEn.stCurve.u8InLuma[i] = dlc.vip_dlc_cfg.stEn.stCurve.u8InLuma[i];
		stVIPDLCCfg.stEn.stCurve.u8InLumaLSB[i] = dlc.vip_dlc_cfg.stEn.stCurve.u8InLumaLSB[i];
		stVIPDLCCfg.stEn.stCurve.ProgCfg.u8VARCP[i] = dlc.vip_dlc_cfg.stEn.stCurve.ProgCfg.u8VARCP[i];
	}
	stVIPDLCCfg.stEn.stCurve.ProgCfg.u8Tbln0 = dlc.vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0;
	stVIPDLCCfg.stEn.stCurve.ProgCfg.u8Tbln0LSB = dlc.vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0LSB;
	stVIPDLCCfg.stEn.stCurve.ProgCfg.u8Tbln0sign = dlc.vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbln0sign;
	stVIPDLCCfg.stEn.stCurve.ProgCfg.u16Tbl64 = dlc.vip_dlc_cfg.stEn.stCurve.ProgCfg.u16Tbl64;
	stVIPDLCCfg.stEn.stCurve.ProgCfg.u8Tbl64LSB = dlc.vip_dlc_cfg.stEn.stCurve.ProgCfg.u8Tbl64LSB;
	stVIPDLCCfg.stDither.bDLCdither_en = dlc.vip_dlc_cfg.stDither.bDLCdither_en;
	stVIPDLCCfg.sthist.u8brange_en = dlc.vip_dlc_cfg.sthist.u8brange_en;
	stVIPDLCCfg.stHistH.u16statistic_h_start = dlc.vip_dlc_cfg.stHistH.u16statistic_h_start;
	stVIPDLCCfg.stHistH.u16statistic_h_end = dlc.vip_dlc_cfg.stHistH.u16statistic_h_end;
	stVIPDLCCfg.stHistV.u16statistic_v_start = dlc.vip_dlc_cfg.stHistV.u16statistic_v_start;
	stVIPDLCCfg.stHistV.u16statistic_v_end = dlc.vip_dlc_cfg.stHistV.u16statistic_v_end;
	stVIPDLCCfg.stPC.bhis_y_rgb_mode_en = dlc.vip_dlc_cfg.stPC.bhis_y_rgb_mode_en;
	stVIPDLCCfg.stPC.bcurve_fit_rgb_en = dlc.vip_dlc_cfg.stPC.bcurve_fit_rgb_en;

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPDLCCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_DLC_CONFIG, &stVIPDLCCfg, "CQ_IQ_DLC");
	return 1;
}

static int pVIP_IQ_TwoDPK_Cfg(scl_handle_t *handle, IQVIP_TwoDPK_CFG dpk)
{
	static ST_IOCTL_VIP_PEAKING_CONFIG stVIPCfg;
	static scl_ioctl s_ioctl;
	char strProp[32];
	int i;

	property_get("iq.debug.twodpk_enable", strProp, "1");
	if (!atoi(strProp))
		return 0;

	stVIPCfg.stFCfg.bEn = dpk.vip_dpk.stFCfg.bEn;
	stVIPCfg.stFCfg.u8framecnt = dpk.vip_dpk.stFCfg.u8framecnt;
	stVIPCfg.stHLPF.u8main_y_lpf_coef = dpk.vip_dpk.stHLPF.u8main_y_lpf_coef;
	stVIPCfg.stHLPFDith.hlpf_dither_en = dpk.vip_dpk.stHLPFDith.hlpf_dither_en;
	stVIPCfg.stVLPFcoef1.main_v_lpf_coef = dpk.vip_dpk.stVLPFcoef1.main_v_lpf_coef;
	stVIPCfg.stVLPFcoef2.main_v_lpf_coef = dpk.vip_dpk.stVLPFcoef2.main_v_lpf_coef;
	stVIPCfg.stVLPFDith.vlpf_dither_en = dpk.vip_dpk.stVLPFDith.vlpf_dither_en;
	stVIPCfg.stOnOff.bpost_peaking_en = dpk.vip_dpk.stOnOff.bpost_peaking_en;
	stVIPCfg.stOnOff.u8peaking_ac_yee_mode = dpk.vip_dpk.stOnOff.u8peaking_ac_yee_mode;
	stVIPCfg.stOnOff.u8vps_sram_act = dpk.vip_dpk.stOnOff.u8vps_sram_act;
	stVIPCfg.stOnOff.u8band6_dia_filter_sel = dpk.vip_dpk.stOnOff.u8band6_dia_filter_sel;
	for (i = 0; i < 8; i++)
		stVIPCfg.stBand.bBand_En[i] = dpk.vip_dpk.stBand.bBand_En[i];
	for (i = 0; i < 8; i++)
		stVIPCfg.stBand.u8Band_COEF_STEP[i] = dpk.vip_dpk.stBand.u8Band_COEF_STEP[i];
	for (i = 0; i < 8; i++)
		stVIPCfg.stBand.u8Band_COEF[i] = dpk.vip_dpk.stBand.u8Band_COEF[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stBand.u8peaking_term[i] = dpk.vip_dpk.stBand.u8peaking_term[i];
	for (i = 0; i < 8; i++)
		stVIPCfg.stBand.u8Band_Over[i] = dpk.vip_dpk.stBand.u8Band_Over[i];
	for (i = 0; i < 8; i++)
		stVIPCfg.stBand.u8Band_Under[i] = dpk.vip_dpk.stBand.u8Band_Under[i];
	for (i = 0; i < 8; i++)
		stVIPCfg.stBand.u8Band_coring_thrd[i] = dpk.vip_dpk.stBand.u8Band_coring_thrd[i];
	stVIPCfg.stBand.u8alpha_thrd = dpk.vip_dpk.stBand.u8alpha_thrd;
	for (i = 0; i < 8; i++)
		stVIPCfg.stAdp.badaptive_en[i] = dpk.vip_dpk.stAdp.badaptive_en[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stAdp.u8hor_lut[i] = dpk.vip_dpk.stAdp.u8hor_lut[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stAdp.u8ver_lut[i] = dpk.vip_dpk.stAdp.u8ver_lut[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stAdp.u8low_diff_thrd_and_adaptive_gain_step[i] = dpk.vip_dpk.stAdp.u8low_diff_thrd_and_adaptive_gain_step[i];
	for (i = 0; i < 16; i++)
		stVIPCfg.stAdp.u8dia_lut[i] = dpk.vip_dpk.stAdp.u8dia_lut[i];
	stVIPCfg.stPcor.u8coring_thrd_1 = dpk.vip_dpk.stPcor.u8coring_thrd_1;
	stVIPCfg.stPcor.u8coring_thrd_2 = dpk.vip_dpk.stPcor.u8coring_thrd_2;
	stVIPCfg.stPcor.u8coring_thrd_step = dpk.vip_dpk.stPcor.u8coring_thrd_step;
	stVIPCfg.stAdpY.bcoring_adp_y_en = dpk.vip_dpk.stAdpY.bcoring_adp_y_en;
	stVIPCfg.stAdpY.bcoring_adp_y_alpha_lpf_en = dpk.vip_dpk.stAdpY.bcoring_adp_y_alpha_lpf_en;
	stVIPCfg.stAdpY.u8coring_y_low_thrd = dpk.vip_dpk.stAdpY.u8coring_y_low_thrd;
	stVIPCfg.stAdpY.u8coring_adp_y_step = dpk.vip_dpk.stAdpY.u8coring_adp_y_step;
	for (i = 0; i < 8; i++)
		stVIPCfg.stAdpY.u8coring_adp_y_alpha_lut[i] = dpk.vip_dpk.stAdpY.u8coring_adp_y_alpha_lut[i];
	stVIPCfg.stGain.u8osd_sharpness_ctrl = dpk.vip_dpk.stGain.u8osd_sharpness_ctrl;
	stVIPCfg.stGain.bosd_sharpness_sep_hv_en = dpk.vip_dpk.stGain.bosd_sharpness_sep_hv_en;
	stVIPCfg.stGain.u8osd_sharpness_ctrl_h = dpk.vip_dpk.stGain.u8osd_sharpness_ctrl_h;
	stVIPCfg.stGain.u8osd_sharpness_ctrl_v = dpk.vip_dpk.stGain.u8osd_sharpness_ctrl_v;
	stVIPCfg.stGainAdpY.bpk_adp_y_en = dpk.vip_dpk.stGainAdpY.bpk_adp_y_en;
	stVIPCfg.stGainAdpY.bpk_adp_y_alpha_lpf_en = dpk.vip_dpk.stGainAdpY.bpk_adp_y_alpha_lpf_en;
	stVIPCfg.stGainAdpY.u8pk_y_low_thrd = dpk.vip_dpk.stGainAdpY.u8pk_y_low_thrd;
	stVIPCfg.stGainAdpY.u8pk_adp_y_step = dpk.vip_dpk.stGainAdpY.u8pk_adp_y_step;
	for (i = 0; i < 8; i++)
		stVIPCfg.stGainAdpY.u8pk_adp_y_alpha_lut[i] = dpk.vip_dpk.stGainAdpY.u8pk_adp_y_alpha_lut[i];

	if (handle->g_FD[E_DRV_ID_VIP] < 0) {
		printf("%s not opened, fail\n", "/dev/mvip");
		return -1;
	}
	FILL_VERCHK(stVIPCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_PEAKING_CONFIG, &stVIPCfg, "CQ_IQ_2DPK");
	return 1;
}

static int pSYS_IQ_Get_SensorTemp(scl_handle_t *handle, int *temp)
{
	if (handle->g_FD[E_DRV_ID_MSYS] < 0) {
		printf("%s not opened, fail\n", "/dev/msys");
		return -1;
	}
	ioctl(handle->g_FD[E_DRV_ID_MSYS], IOCTL_MSYS_READ_PM_TSENSOR, temp);
	return 1;
}

static int pVIP_IQ_Init_Cfg(scl_handle_t *handle)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static scl_ioctl s_ioctl;
	static u8 u64Vir_data[30];
	u16 *data = (u16 *)u64Vir_data;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	u64Vir_data[0] = 1;
	u64Vir_data[9] = 2;
	u64Vir_data[11] = 8;
	data[6] = 0x059e;
	data[7] = 0x0401;
	data[8] = 0x1fff;
	data[9] = 0x1d24;
	data[10] = 0x0400;
	data[11] = 0x1e9f;
	data[12] = 0x1fff;
	data[13] = 0x0400;
	data[14] = 0x0719;

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_YUVTORGB;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_Init");
	return 0;
}

static int pVIP_IQ_MCNR_Cfg(scl_handle_t *handle, IQ_MCNR_CFG cfg)
{
	static ST_IOCTL_VIP_MCNR_CONFIG stCfg;
	static u8 u64Vir_data[99];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_MCNR_PATH_EN;
	int cnt = DBG_IQ_MCNR_END - DBG_IQ_MCNR_PATH_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.bEnMCNR = 1;
	stCfg.bEnCIIR = 1;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_MCNR_offset[i], u64Vir_data, str + i);

	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_MCNR_CONFIG, &stCfg, "CQ_IQ_MCNR");
	return 0;
}

static int pVIP_IQ_XNR_Cfg(scl_handle_t *handle, IQ_XNR_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[24];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_XNR_EN;
	int cnt = DBG_IQ_XNR_END - DBG_IQ_XNR_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_XNR_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_XNR;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_XNR");
	return 0;
}

static int pVIP_IQ_GAMA_A2C_SC_Cfg(scl_handle_t *handle, IQ_GAMA_A2C_SC_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgR;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgG;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgB;
	static u16 tbl_R[256];
	static u16 tbl_G[256];
	static u16 tbl_B[256];
	static u8 ctl_reg[5];
	static scl_ioctl s_ioctl_r;
	static scl_ioctl s_ioctl_g;
	static scl_ioctl s_ioctl_b;
	static scl_ioctl s_ioctl_ctl;
	int str = DBG_IQ_GAMA_A2C_SC_EN;
	int cnt = DBG_IQ_GAMA_A2C_SC_END - DBG_IQ_GAMA_A2C_SC_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;

	memcpy(tbl_R, &cfg.data[2], sizeof(tbl_R));
	tblCfgR.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GM10to12_R;
	tblCfgR.u32Viraddr = (unsigned long)tbl_R;
	FILL_VERCHK(tblCfgR, VIP_VERSION);
	xioctl(&s_ioctl_r, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgR,
	       "CQ_IQ_GAMA10T012R");

	memcpy(tbl_G, &cfg.data[514], sizeof(tbl_G));
	tblCfgG.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GM10to12_G;
	tblCfgG.u32Viraddr = (unsigned long)tbl_G;
	FILL_VERCHK(tblCfgG, VIP_VERSION);
	xioctl(&s_ioctl_g, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgG,
	       "CQ_IQ_GAMA10T012G");

	memcpy(tbl_B, &cfg.data[1026], sizeof(tbl_B));
	tblCfgB.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GM10to12_B;
	tblCfgB.u32Viraddr = (unsigned long)tbl_B;
	FILL_VERCHK(tblCfgB, VIP_VERSION);
	xioctl(&s_ioctl_b, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgB,
	       "CQ_IQ_GAMA10T012B");

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_GAMA_A2C_SC_offset[i], ctl_reg, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_GM10TO12;
	stCfg.u32Viraddr = (unsigned long)ctl_reg;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl_ctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_GAMA10TO12_CTL");
	return 0;
}

static int pVIP_IQ_CCM_Cfg(scl_handle_t *handle, IQ_CCM_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[33];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_CCM_EN;
	int cnt = DBG_IQ_CCM_END - DBG_IQ_CCM_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_CCM_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_CCM;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_CCM");
	return 0;
}

static int pVIP_IQ_HSV_Cfg(scl_handle_t *handle, IQ_HSV_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[73];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_HSV_EN;
	int cnt = DBG_IQ_HSV_END - DBG_IQ_HSV_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_HSV_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_HSV;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_HSV");
	return 0;
}

static int pVIP_IQ_GAMA_C2A_SC_Cfg(scl_handle_t *handle, IQ_GAMA_C2A_SC_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgR;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgG;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgB;
	static u16 tbl_R[256];
	static u16 tbl_G[256];
	static u16 tbl_B[256];
	static u8 ctl_reg[5];
	static scl_ioctl s_ioctl_r;
	static scl_ioctl s_ioctl_g;
	static scl_ioctl s_ioctl_b;
	static scl_ioctl s_ioctl_ctl;
	int str = DBG_IQ_GAMA_C2A_SC_EN;
	int cnt = DBG_IQ_GAMA_C2A_SC_END - DBG_IQ_GAMA_C2A_SC_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;

	memcpy(tbl_R, &cfg.data[2], sizeof(tbl_R));
	tblCfgR.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GM12to10_R;
	tblCfgR.u32Viraddr = (unsigned long)tbl_R;
	FILL_VERCHK(tblCfgR, VIP_VERSION);
	xioctl(&s_ioctl_r, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgR,
	       "CQ_IQ_GAMA_C2A_SC_TBL_R");

	memcpy(tbl_G, &cfg.data[514], sizeof(tbl_G));
	tblCfgG.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GM12to10_G;
	tblCfgG.u32Viraddr = (unsigned long)tbl_G;
	FILL_VERCHK(tblCfgG, VIP_VERSION);
	xioctl(&s_ioctl_g, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgG,
	       "CQ_IQ_GAMA_C2A_SC_TBL_G");

	memcpy(tbl_B, &cfg.data[1026], sizeof(tbl_B));
	tblCfgB.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GM12to10_B;
	tblCfgB.u32Viraddr = (unsigned long)tbl_B;
	FILL_VERCHK(tblCfgB, VIP_VERSION);
	xioctl(&s_ioctl_b, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgB,
	       "CQ_IQ_GAMA_C2A_SC_TBL_B");

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_GAMA_C2A_SC_offset[i], ctl_reg, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_GM12TO10;
	stCfg.u32Viraddr = (unsigned long)ctl_reg;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl_ctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_GAMA_C2A_SC");
	return 0;
}

static int pVIP_IQ_R2Y_Cfg(scl_handle_t *handle, IQ_R2Y_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[30];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_R2Y_EN;
	int cnt = DBG_IQ_R2Y_END - DBG_IQ_R2Y_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_R2Y_offset[i], u64Vir_data, str + i);
	u64Vir_data[7] = 0x80;
	u64Vir_data[8] = 1;

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_RGBTOYUV;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_R2Y");
	return 0;
}

static int pVIP_IQ_YEE_Cfg(scl_handle_t *handle, IQ_YEE_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[206];
	static scl_ioctl s_ioctl;
	static res_ioctl res;
	u16 *data = (u16 *)u64Vir_data;
	int cenX, cenY, ratioX, ratioY;
	int str = DBG_IQ_YEE_YNR_EE_EN;
	int cnt = DBG_IQ_YEE_END - DBG_IQ_YEE_YNR_EE_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));
	cfg.data[138] = 1;

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_YEE_offset[i], u64Vir_data, str + i);

	data[84] = 0x0400;
	data[85] = 0x1fff;
	data[86] = 0x059b;
	data[87] = 0x0400;
	data[88] = 0x1ea0;
	data[89] = 0x1d25;
	data[90] = 0x0400;
	data[91] = 0x0717;
	data[92] = 0x0001;

	data[93] = 0x0132;
	data[94] = 0x0259;
	data[95] = 0x0075;
	data[96] = 0x1f53;
	data[97] = 0x1ead;
	data[98] = 0x0200;
	data[99] = 0x0200;
	data[100] = 0x1e53;
	data[101] = 0x1fad;
	u64Vir_data[204] = 1;
	u64Vir_data[205] = 2;

	ioctlRes(handle, &res);
	cenX = res.width >> 1;
	cenY = res.height >> 1;
	ratioX = MIN(31 * 1024 / cenX, 31);
	ratioY = MIN(31 * 1024 / cenY, 31);
	u64Vir_data[83] = cenX & 0xff;
	u64Vir_data[84] = (cenX >> 8) & 0x1f;
	u64Vir_data[85] = cenY & 0xff;
	u64Vir_data[86] = (cenY >> 8) & 0x1f;
	u64Vir_data[87] = ratioX;
	u64Vir_data[88] = ratioY;

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_YEE;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_YEE");
	return 0;
}

static int pVIP_IQ_ACLUT_Cfg(scl_handle_t *handle, IQ_ACLUT_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[67];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_ACLUT_SRC_SEL;
	int cnt = DBG_IQ_ACLUT_END - DBG_IQ_ACLUT_SRC_SEL;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_ACLUT_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_YEE_AC_LUT;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_ACLUT");
	return 0;
}

static int pVIP_IQ_WDR_GBL_Cfg(scl_handle_t *handle, IQ_WDR_GBL_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[123];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_WDR_GAIN_EN;
	int cnt = DBG_IQ_WDR_GBL_END - DBG_IQ_WDR_GAIN_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_WDR_GBL_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_WDR_GLOB;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_WDRG");
	return 0;
}

static int pVIP_IQ_WDR_LOC_Cfg(scl_handle_t *handle, IQ_WDR_LOC_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfg;
	static u16 tbl_WDR[1296];
	static u8 ctl_reg[140];
	static scl_ioctl s_ioctl_wdr;
	static scl_ioctl s_ioctl_ctl;
	int str = DBG_IQ_WDR_LOC_DIFF_Y_SEL;
	int cnt = DBG_IQ_WDR_LOC_END - DBG_IQ_WDR_LOC_DIFF_Y_SEL;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;

	LOC_WDR_CopyGainAndTargetTblToHWFormat(tbl_WDR, (u16 *)&cfg.data[1478], (u16 *)&cfg.data[182]);
	tblCfg.enAIPType = EN_VIP_IOCTL_AIP_SRAM_WDR;
	tblCfg.u32Viraddr = (unsigned long)tbl_WDR;
	FILL_VERCHK(tblCfg, VIP_VERSION);
	xioctl(&s_ioctl_wdr, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfg,
	       "CQ_IQ_WDR_TBL");

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_WDR_LOC_offset[i], ctl_reg, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_WDR_LOC;
	stCfg.u32Viraddr = (unsigned long)ctl_reg;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl_ctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_WDRL");
	return 0;
}

static int pVIP_IQ_ADJUV_Cfg(scl_handle_t *handle, IQ_ADJUV_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[68];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_ADJUV_YUV_EN;
	int cnt = DBG_IQ_ADJUV_END - DBG_IQ_ADJUV_YUV_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_ADJUV_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_UVADJ;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_ADJUV");
	return 0;
}

static int pVIP_IQ_MXNR_Cfg(scl_handle_t *handle, IQ_MXNR_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[20];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_MXNR_EN;
	int cnt = DBG_IQ_MXNR_END - DBG_IQ_MXNR_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_MXNR_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_MXNR;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_MXNR");
	return 0;
}

static int pVIP_IQ_YUVGAMA_Cfg(scl_handle_t *handle, IQ_YUVGAMA_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgY;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgU;
	static ST_IOCTL_VIP_AIP_SRAM_CONFIG tblCfgV;
	static u16 tbl_Y[256];
	static u16 tbl_U[128];
	static u16 tbl_V[128];
	static u8 ctl_reg[9];
	static scl_ioctl s_ioctl_y;
	static scl_ioctl s_ioctl_u;
	static scl_ioctl s_ioctl_v;
	static scl_ioctl s_ioctl_ctl;
	int str = DBG_IQ_YUVGAMA_EN;
	int cnt = DBG_IQ_YUVGAMA_END - DBG_IQ_YUVGAMA_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;

	memcpy(tbl_Y, &cfg.data[4], sizeof(tbl_Y));
	tblCfgY.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GAMMA_Y;
	tblCfgY.u32Viraddr = (unsigned long)tbl_Y;
	FILL_VERCHK(tblCfgY, VIP_VERSION);
	xioctl(&s_ioctl_y, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgY,
	       "CQ_IQ_YUV_TBL_Y");

	memcpy(tbl_U, &cfg.data[516], sizeof(tbl_U));
	tblCfgU.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GAMMA_U;
	tblCfgU.u32Viraddr = (unsigned long)tbl_U;
	FILL_VERCHK(tblCfgU, VIP_VERSION);
	xioctl(&s_ioctl_u, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgU,
	       "CQ_IQ_YUV_TBL_U");

	memcpy(tbl_V, &cfg.data[772], sizeof(tbl_V));
	tblCfgV.enAIPType = EN_VIP_IOCTL_AIP_SRAM_GAMMA_V;
	tblCfgV.u32Viraddr = (unsigned long)tbl_V;
	FILL_VERCHK(tblCfgV, VIP_VERSION);
	xioctl(&s_ioctl_v, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_SRAM_CONFIG, &tblCfgV,
	       "CQ_IQ_YUV_TBL_V");

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_YUVGAMA_offset[i], ctl_reg, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_GAMMA;
	stCfg.u32Viraddr = (unsigned long)ctl_reg;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl_ctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_YUV");
	return 0;
}

static int pVIP_IQ_YCUVM10_Cfg(scl_handle_t *handle, IQ_YCUVM10_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[8];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_YC10_BYPASS_EN;
	int cnt = DBG_IQ_YCUVM10_END - DBG_IQ_YC10_BYPASS_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_YCUVM10_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_YCUVM;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_YC10");
	return 0;
}

static int pVIP_IQ_COLORTRANS_Cfg(scl_handle_t *handle, IQ_COLORTRANS_CFG cfg)
{
	static ST_IOCTL_VIP_AIP_CONFIG stCfg;
	static u8 u64Vir_data[28];
	static scl_ioctl s_ioctl;
	int str = DBG_IQ_COLORTRANS_MIX_EN;
	int cnt = DBG_IQ_COLORTRANS_END - DBG_IQ_COLORTRANS_MIX_EN;
	int i;

	stCfg.stFCfg.bEn = 0;
	stCfg.stFCfg.u8framecnt = 0;
	stCfg.u32Viraddr = (unsigned long)u64Vir_data;
	memset(u64Vir_data, 0, sizeof(u64Vir_data));

	for (i = 0; i < cnt; i++)
		WriteVIPRegs(handle, (u8 *)&cfg + iq_COLORTRANS_offset[i], u64Vir_data, str + i);

	stCfg.enAIPType = EN_VIP_IOCTL_AIP_COLORTRAN;
	FILL_VERCHK(stCfg, VIP_VERSION);
	xioctl(&s_ioctl, handle->g_FD[E_DRV_ID_VIP], IOCTL_VIP_SET_AIP_CONFIG, &stCfg, "CQ_IQ_COLORTRANS");
	return 0;
}

static inline void pSCL_VIP_InitFuncPtr(scl_handle_t *handle)
{
	handle->pVIP_IQ_Init_Cfg = pVIP_IQ_Init_Cfg;
	handle->pVIP_IQ_MCNR_Cfg = pVIP_IQ_MCNR_Cfg;
	handle->pVIP_IQ_NLM_Cfg = pVIP_IQ_NLM_Cfg;
	handle->pVIP_IQ_XNR_Cfg = pVIP_IQ_XNR_Cfg;
	handle->pVIP_IQ_LDC_Cfg = pVIP_IQ_LDC_Cfg;
	handle->pVIP_IQ_GAMA_A2C_SC_Cfg = pVIP_IQ_GAMA_A2C_SC_Cfg;
	handle->pVIP_IQ_CCM_Cfg = pVIP_IQ_CCM_Cfg;
	handle->pVIP_IQ_HSV_Cfg = pVIP_IQ_HSV_Cfg;
	handle->pVIP_IQ_GAMA_C2A_SC_Cfg = pVIP_IQ_GAMA_C2A_SC_Cfg;
	handle->pVIP_IQ_R2Y_Cfg = pVIP_IQ_R2Y_Cfg;
	handle->pVIP_IQ_TwoDPK_Cfg = pVIP_IQ_TwoDPK_Cfg;
	handle->pVIP_IQ_LCE_Cfg = pVIP_IQ_LCE_Cfg;
	handle->pVIP_IQ_DLC_Cfg = pVIP_IQ_DLC_Cfg;
	handle->pVIP_IQ_UVC_Cfg = pVIP_IQ_UVC_Cfg;
	handle->pVIP_IQ_IHC_Cfg = pVIP_IQ_IHC_Cfg;
	handle->pVIP_IQ_ICC_Cfg = pVIP_IQ_ICC_Cfg;
	handle->pVIP_IQ_IBC_Cfg = pVIP_IQ_IBC_Cfg;
	handle->pVIP_IQ_FCC_Cfg = pVIP_IQ_FCC_Cfg;
	handle->pVIP_IQ_ACK_Cfg = pVIP_IQ_ACK_Cfg;
	handle->pVIP_IQ_YEE_Cfg = pVIP_IQ_YEE_Cfg;
	handle->pVIP_IQ_ACLUT_Cfg = pVIP_IQ_ACLUT_Cfg;
	handle->pVIP_IQ_WDR_GBL_Cfg = pVIP_IQ_WDR_GBL_Cfg;
	handle->pVIP_IQ_WDR_LOC_Cfg = pVIP_IQ_WDR_LOC_Cfg;
	handle->pVIP_IQ_ADJUV_Cfg = pVIP_IQ_ADJUV_Cfg;
	handle->pVIP_IQ_MXNR_Cfg = pVIP_IQ_MXNR_Cfg;
	handle->pVIP_IQ_YUVGAMA_Cfg = pVIP_IQ_YUVGAMA_Cfg;
	handle->pVIP_IQ_YCUVM10_Cfg = pVIP_IQ_YCUVM10_Cfg;
	handle->pVIP_IQ_COLORTRANS_Cfg = pVIP_IQ_COLORTRANS_Cfg;
	handle->pVIP_IQ_HIST_Cfg = pVIP_IQ_HIST_Cfg;
	handle->pVIP_IQ_HIST_Get = pVIP_IQ_HIST_Get;
	handle->pSYS_IQ_Get_SensorTemp = pSYS_IQ_Get_SensorTemp;
}

u32 scl_vip_handle_init(void *handle, scl_handle_t *scl_vip_hal)
{
	pSCL_VIP_InitFuncPtr(&vipsingleton);

	vipsingleton.g_FD[E_DRV_ID_VIP] = -1;
	vipsingleton.g_FD[E_DRV_ID_VIP] = Open_Device(E_DRV_ID_VIP);
	assert(vipsingleton.g_FD[E_DRV_ID_VIP]>0);

	vipsingleton.g_FD[E_DRV_ID_MSYS] = -1;
	vipsingleton.g_FD[E_DRV_ID_MSYS] = Open_Device(E_DRV_ID_MSYS);
	assert(vipsingleton.g_FD[E_DRV_ID_MSYS]>0);

	vipsingleton.g_FD[E_DRV_ID_MEM] = -1;
	vipsingleton.g_FD[E_DRV_ID_MEM] = Open_Device(E_DRV_ID_MEM);
	assert(vipsingleton.g_FD[E_DRV_ID_MEM]>0);

	vipsingleton.g_FD[E_DRV_ID_HVSP1] = -1;
	vipsingleton.g_FD[E_DRV_ID_HVSP1] = Open_Device(E_DRV_ID_HVSP1);
	assert(vipsingleton.g_FD[E_DRV_ID_HVSP1]>0);

	vipsingleton.length = 0;
	vipsingleton.addr = 0;
	*(scl_handle_t **)handle = &vipsingleton;
	return 0;
}

u32 scl_vip_handle_release(void *phandle)
{
	scl_handle_t *handle = phandle;

	IspSysMunmap((void *)handle->addr, handle->length);
	Close_Device(vipsingleton.g_FD[E_DRV_ID_HVSP1]);
	Close_Device(vipsingleton.g_FD[E_DRV_ID_VIP]);
	Close_Device(vipsingleton.g_FD[E_DRV_ID_MSYS]);
	Close_Device(vipsingleton.g_FD[E_DRV_ID_MEM]);
	return 0;
}

int DrvSclFire_UIO(u8 SCL0or1)
{
	return SCL0or1;
}
