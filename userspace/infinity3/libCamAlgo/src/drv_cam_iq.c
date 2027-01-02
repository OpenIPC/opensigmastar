/*
 * Image quality control: picks the register sets that fit the gain, the
 * colour temperature and the scene, mixes in the settings of the application
 * (IQ API 2.0) and has them written once per frame.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "algo_mgr.h"
#include "camlog.h"
#include "drv_cam_iq.h"
#include "drv_ms_camera_sensor.h"
#include "drv_ms_rwcfg.h"
#include "iq_paraprint.h"
#include "iq_regset.h"
#include "iq_utility.h"
#include "isp_file_mgr.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "libcamera.h"
#include "version_info.h"

ISP_VERSION_INFO

extern u32 g_IspFWVersionInfo[];
extern int g_checkIQParaStatus;

__typeof__(MS_IQ_ERR_CODE) MS_IQ_ERR_CODE;
MSTAR_IQ default_iq;
static iq_handle_t *iq_singleton;
static pthread_mutex_t gOpenCloseBarrier = PTHREAD_MUTEX_INITIALIZER;

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define IQ_NUM 16
#define ALSC_NUM (61 * 69)
#define ALSC_SIZE (ALSC_NUM * sizeof(u16))
#define GAMA_NUM 256
#define GAMA_SIZE (GAMA_NUM * sizeof(u16))
/* Tables in an ALSC and in a gamma register set. */
#define ALSC_R 0x16
#define ALSC_G (ALSC_R + ALSC_SIZE)
#define ALSC_B (ALSC_G + ALSC_SIZE)
#define GAMA_R 2
#define GAMA_G (GAMA_R + GAMA_SIZE)
#define GAMA_B (GAMA_G + GAMA_SIZE)

typedef u16 __attribute__((may_alias)) u16_data;

#define U16_AT(cfg, pos) (*(u16_data *)&(cfg)->data[pos])
#define U16_PTR(cfg, pos) ((u16_data *)&(cfg)->data[pos])

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define ABS(a) ((a) < 0 ? -(a) : (a))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* Rounds to the nearest value, away from zero, while dividing by 2^n. */
long long roundRSl(long long indata, unsigned int n)
{
	long long t = indata < 0 ? -indata : indata;

	t >>= n - 1;
	if (t & 1)
		t++;
	t >>= 1;
	return indata < 0 ? -t : t;
}

int twos_complement_to_inter_1ff(int in)
{
	return in & 0x200 ? (in & 0x1ff) - 0x200 : in;
}

int interto_twos_complement_1ff(int in)
{
	return in < 0 ? (in & 0x1ff) + 0x300 : in;
}

int twos_complement_to_inter_3ff(int in)
{
	return in & 0x400 ? (in & 0x3ff) - 0x400 : in;
}

int interto_twos_complement_3ff(int in)
{
	return in < 0 ? (in & 0x3ff) + 0x400 : in;
}

static void mload_check_table(iq_handle_t *handle, ISP_MLOAD_ID id, const char *name, const void *para, int num)
{
	u16 pTable[ALSC_NUM + 1];
	const u16_data *tbl = para;
	int i;

	ISP_MloadReadTable(handle->isp->isp_drv, id, pTable, handle->isp->mload_mem_cfg.tblRealSize[id] >> 1);
	for (i = 0; i < num; i++)
		if (pTable[i] != tbl[i])
			printf("~~~~~%s[%d] %d %d\n", name, i, pTable[i], tbl[i]);
}

/* Compares the tables the hardware holds with the ones of the IQ file. */
void IQ_MLOAD_CHECK(iq_handle_t *handle)
{
	MSTAR_IQ *iq = &handle->iq;

	printf("[%s]enter\n", __func__);
	mload_check_table(handle, 0, "ALSC-RR", &iq->IQ_ALSC[0].data[ALSC_R], ALSC_NUM);
	mload_check_table(handle, 1, "ALSC-G", &iq->IQ_ALSC[0].data[ALSC_G], ALSC_NUM);
	mload_check_table(handle, 2, "ALSC-B", &iq->IQ_ALSC[0].data[ALSC_B], ALSC_NUM);
	mload_check_table(handle, 3, "12to10-R", &iq->IQ_GAMA_C2A_ISP[0].data[GAMA_R], GAMA_NUM);
	mload_check_table(handle, 4, "12to10-G", &iq->IQ_GAMA_C2A_ISP[0].data[GAMA_G], GAMA_NUM);
	mload_check_table(handle, 5, "12to10-B", &iq->IQ_GAMA_C2A_ISP[0].data[GAMA_B], GAMA_NUM);
	mload_check_table(handle, 10, "10to10-R", &iq->IQ_GAMA_A2A_ISP.data[GAMA_R], GAMA_NUM);
	mload_check_table(handle, 11, "10to10-G", &iq->IQ_GAMA_A2A_ISP.data[GAMA_G], GAMA_NUM);
	mload_check_table(handle, 12, "10to10-B", &iq->IQ_GAMA_A2A_ISP.data[GAMA_B], GAMA_NUM);
	printf("[%s]end\n", __func__);
}

void IQ_Calc_Motion_Detect(iq_handle_t *handle)
{
}

void DLC_GetHistogram(iq_handle_t *handle, stuWDRIF_WDRPara *structLumaHistogram32H)
{
	ST_IOCTL_VIP_DLC_HISTOGRAM_REPORT hist_repo;
	const char *addr;

	memset(structLumaHistogram32H, 0, 0x200);
	handle->scl->pHal_IQ_HIST_Get(handle->scl, &hist_repo);
	addr = (const char *)handle->scl->scl_drv->addr;
	if (hist_repo.u8Baseidx == 1)
		addr += 0x200;
	memcpy(structLumaHistogram32H, addr, 0x200);
	structLumaHistogram32H->in_total_pixel_count_reg = hist_repo.u32PixelCount;
	structLumaHistogram32H->in_total_pixel_weight_reg = hist_repo.u32PixelWeight;
}

/* Sorts the colour temperatures and tells where the first one went. */
int IQ_CCT_Check(u32 *cct, u32 *ind, u32 *newLow)
{
	u32 tmp, sum = 0;
	int i, j, min;

	for (i = 0; i < IQ_NUM - 1; i++) {
		min = i;
		for (j = i + 1; j < IQ_NUM; j++)
			if (cct[j] < cct[min])
				min = j;
		if (min != i) {
			tmp = cct[min];
			cct[min] = cct[i];
			cct[i] = tmp;
			tmp = ind[min];
			ind[min] = ind[i];
			ind[i] = tmp;
		}
	}
	*newLow = 2;
	for (i = 0; i < IQ_NUM; i++)
		if (ind[i] == 0)
			*newLow = i;
	for (i = 0; i < IQ_NUM; i++)
		sum += cct[i];
	return sum ? 0 : -1;
}

/* Moves the colour temperature towards the new one in 32 steps. */
s32 IQ_CCM_smooth(iq_handle_t *handle, u32 cctp, u32 cctn)
{
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	s32 step = (s32)(cctn - cctp) >> 5;
	u32 base, next;
	int i;

	step = MIN(step, 1000);
	step = MAX(step, -1000);
	if (cctp == cctn)
		return cctp;
	base = iq3a->cct_smo;
	next = base + iq3a->cct_smooth[0];
	if (cctp == base) {
		for (i = 0; i < 31; i++)
			iq3a->cct_smooth[i] = step;
	} else {
		memmove(iq3a->cct_smooth, &iq3a->cct_smooth[1], 31 * sizeof(iq3a->cct_smooth[0]));
	}
	if (cctn < cctp ? next < cctn : cctn < next) {
		memset(iq3a->cct_smooth, 0, sizeof(iq3a->cct_smooth));
		return cctn;
	}
	if (cctn < cctp ? next <= cctp : cctp <= next) {
		iq3a->cct_smooth[31] = step;
		return next;
	}
	memset(iq3a->cct_smooth, 0, sizeof(iq3a->cct_smooth));
	return cctp;
}

static void alsc_index_change(iq_handle_t *handle, IQ_AAA_INFO *iq_aaa, u8 *iq_para_code, const char *func, u32 debounce)
{
	if (handle->uIQPPen == 1) {
		ISP_VERBOSE("\n/**** [%s] ****/\n", func);
		ISP_VERBOSE("/** [ALSC CCT INFO](S) **/\n");
		ISP_VERBOSE("//* CCT now (L,M,H): %d (%d, %d, %d)\n", iq_aaa->cct_now, iq_aaa->cct_thr_alsc[0], iq_aaa->cct_thr_alsc[1], iq_aaa->cct_thr_alsc[2]);
		ISP_VERBOSE("//* debounce: %d\n", debounce);
		ISP_VERBOSE("//* ind before debounce (pre,now) : %d, %d\n", iq_aaa->cct_ind_alsc_pre, iq_aaa->cct_ind_alsc_now);
	}
	iq_aaa->cct_ind_alsc_pre = iq_aaa->cct_ind_alsc_now;
	*iq_para_code = IQ_PA_FRML;
	if (handle->uIQPPen == 1)
		ISP_VERBOSE("//* Over debounce (pre,now) : %d, %d\n", iq_aaa->cct_ind_alsc_pre, iq_aaa->cct_ind_alsc_now);
}

/* Picks the lens shading table; it changes after 60 % of the way to the next. */
int IQ_ALSC_Index_Check(iq_handle_t *handle, IQ_AAA_INFO *iq_aaa, MSTAR_IQ *iq, u8 *iq_para_code)
{
	u32 diff[3], debounce, pre;
	int i;

	for (i = 0; i < 3; i++) {
		iq_aaa->cct_thr_alsc[i] = U16_AT(&iq->IQ_ALSC[i], 0x14);
		diff[i] = ABS((int)(iq_aaa->cct_now - iq_aaa->cct_thr_alsc[i]));
	}
	if (diff[0] < diff[1])
		iq_aaa->cct_ind_alsc_now = 0;
	else
		iq_aaa->cct_ind_alsc_now = diff[2] < diff[1] ? 2 : 1;

	pre = iq_aaa->cct_ind_alsc_pre;
	if (pre < iq_aaa->cct_ind_alsc_now) {
		debounce = ABS((int)(iq_aaa->cct_thr_alsc[pre + 1] - iq_aaa->cct_thr_alsc[pre])) * 60 / 100;
		if (iq_aaa->cct_now - iq_aaa->cct_thr_alsc[pre] > debounce)
			alsc_index_change(handle, iq_aaa, iq_para_code, __func__, debounce);
		else
			iq_aaa->cct_ind_alsc_now = pre;
	}
	pre = iq_aaa->cct_ind_alsc_pre;
	if (pre > iq_aaa->cct_ind_alsc_now) {
		debounce = ABS((int)(iq_aaa->cct_thr_alsc[pre] - iq_aaa->cct_thr_alsc[pre - 1])) * 60 / 100;
		if (iq_aaa->cct_thr_alsc[pre] - iq_aaa->cct_now > debounce)
			alsc_index_change(handle, iq_aaa, iq_para_code, __func__, debounce);
		else
			iq_aaa->cct_ind_alsc_now = pre;
	}
	return 0;
}

/*
 * Works out which entries of the tables belong to the gain, the infrared share
 * and the colour temperature. Returns an IQ_PARA_CODE: what has to be updated.
 */
static int pIQ_ISOIndexGet(iq_handle_t *handle)
{
	static bool doCheck = TRUE;
	static bool CheckDn = FALSE;
	IQ_AAA_INFO *iq3a = &handle->iq_info3a;
	MSTAR_IQ *iq = &handle->iq;
	u8 iq_para_code = IQ_PA_KEEP;
	u32 u4TargetGain;
	bool bBoundary;
	u32 gain2[3] = {0, 0, 0};
	u32 gain, shift;
	u8 indshow = property_get_int("iq.debug.indshow", 0);
	int i;

	if (handle->IQAPI20.CCM2.APIen == TRUE || handle->IQAPI20.CCM.APIen == TRUE) {
		for (i = 0; i < IQ_NUM; i++)
			iq3a->cct_thr[i] = handle->IQAPI20.CCM2.APIen == TRUE ?
				handle->IQAPI20.CCM2.paraAPI_A.paraAPI[i].u16CCTthr :
				handle->IQAPI20.CCM.paraAPI_A.paraAPI[i].u16CCTthr;
		iq3a->cct_newLow = 0;
		doCheck = FALSE;
		CheckDn = TRUE;
	} else if (doCheck == TRUE && CheckDn == FALSE) {
		for (i = 0; i < IQ_NUM; i++)
			iq3a->cct_thr[i] = U16_PTR(&iq->IQ_CCM[0], 0x16)[i];
		doCheck = FALSE;
		CheckDn = TRUE;
	}

	AlgoMgr_GetWBGains(&gain2[0], &gain2[1], &gain2[2]);
	iq3a->cct_gainR = gain2[0];
	iq3a->cct_gainB = gain2[2];

	u4TargetGain = 0;
	bBoundary = FALSE;
	gain = AlgoMgr_GetGain(&u4TargetGain, &bBoundary);
	if (iq->Use_extend_iso_ind)
		gain = u4TargetGain;
	iq3a->AEGain_now = gain;
	iq3a->AEGain_past2 = iq3a->AEGain_past1;
	iq3a->IRRef = AlgoMgr_GetIRReference();
	iq3a->iq_ind_past3 = iq3a->iq_ind_past2;
	iq3a->iq_ind_past2 = iq3a->iq_ind_past1;
	iq3a->iq_ind_past1 = iq3a->iq_ind_now;

	if (iq3a->IQ_ParaMode == IQ_PMOD_NIG) {
		memcpy(iq3a->GainTbl, iq->GainTbl1, sizeof(iq3a->GainTbl));
		memcpy(iq3a->BlockTbl, iq->BlockTbl1, sizeof(iq3a->BlockTbl));
	} else {
		memcpy(iq3a->GainTbl, iq->GainTbl0, sizeof(iq3a->GainTbl));
		memcpy(iq3a->BlockTbl, iq->BlockTbl0, sizeof(iq3a->BlockTbl));
	}
	memcpy(iq3a->IRISOTbl, iq->IRISOTbl, sizeof(iq3a->IRISOTbl));
	if (iq3a->GainTbl[9] <= iq3a->GainTbl[0]) {
		ISP_VERBOSE("[%s] CFG IQ Parsing Error, please check CFG\n", __func__);
		return IQ_PA_MISS;
	}

	if (iq3a->ForceISO == 1) {
		iq3a->iso_ind_now = iq3a->ForceISOind;
	} else {
		for (i = 0; i < IQ_NUM; i++)
			if (gain <= iq3a->GainTbl[i])
				break;
		iq3a->iso_ind_now = i;
	}
	iq3a->iq_step_now = gain;
	if (iq3a->iso_ind_now == IQ_NUM)
		iq3a->iso_ind_now = IQ_NUM - 1;

	for (i = 0; i < IQ_NUM; i++)
		if (iq3a->IRRef <= handle->u2IRindexThrd[i] || handle->u2IRindexThrd[i] == 0)
			break;
	iq3a->ir_ind_now = i;
	/* One row past the table for a value above all steps. */
	iq3a->iriso_ind_now = ((const u8 *)iq3a->IRISOTbl)[iq3a->ir_ind_now * IQ_NUM + iq3a->iso_ind_now];

	if (iq->IQ_RGBIR[0].data[0] == 1 && iq3a->IQ_ParaMode != IQ_PMOD_NIG) {
		u8 diff = iq3a->iriso_ind_now - iq3a->iso_ind_now;

		iq3a->iq_ind_now = iq3a->iriso_ind_now;
		iq3a->iq_step_now = (u32)(gain * MAX(pow(2, diff), 1.0));
		if (indshow >> 1 == 1 && (indshow & 1) == 0) {
			ISP_VERBOSE("\r\n[%s]RGBIR_Isoindex(Ori): %d / iq_ind: %d\n", __func__, iq3a->AEGain_now, iq3a->iso_ind_now);
			ISP_VERBOSE("[%s]RGBIR_IRindex: %d/ ir_ind: %d\n", __func__, iq3a->IRRef, iq3a->ir_ind_now);
			ISP_VERBOSE("[%s]RGBIR_IRISOindex: %d\n", __func__, iq3a->iriso_ind_now);
		}
	} else {
		iq3a->iq_ind_now = iq3a->iso_ind_now;
		iq3a->iriso_ind_now = 0;
	}

	if (handle->iq_interp.inter3a == 0) {
		if (iq3a->iq_ind_past1 != iq3a->iq_ind_now) {
			iq_para_code = IQ_PA_ISO;
			iq3a->iq_do_noise = 1;
			if (indshow >> 1 == 1 && (indshow & 1) == 1) {
				ISP_VERBOSE("[%s]CCT_Get(inside): %d (%d, %d)(%d, %d, %d), LV_Get: %d\n", __func__, iq3a->cct_now, 0, 0, gain2[0], gain2[1], gain2[2], 0);
				ISP_VERBOSE("[%s]GetGainNoise(inside1): %d(%d) / iq_ind: %d\n", __func__, iq3a->AEGain_now, gain, iq3a->iq_ind_now);
			}
		}
	} else {
		double step = log2((double)iq3a->AEGain_now / (double)iq3a->AEGain_past1) * 1024;

		if (ABS(step) > (double)handle->iq_interp.inter3a_step) {
			iq_para_code = IQ_PA_ISO;
			iq3a->iq_do_noise = 1;
			iq3a->AEGain_past1 = iq3a->AEGain_now;
			if (indshow >> 1 == 1 && (indshow & 1) == 1) {
				ISP_VERBOSE("[%s]CCT_Get(inside): %d (%d, %d)(%d, %d, %d), LV_Get: %d\n", __func__, iq3a->cct_now, 0, 0, gain2[0], gain2[1], gain2[2], 0);
				ISP_VERBOSE("[%s]GetGainNoise(inside2): %d / iq_ind: %d\n", __func__, iq3a->AEGain_now, iq3a->iq_ind_now);
			}
		}
	}
	iq->present_ind = iq3a->iq_ind_now;
	if (indshow >> 1 == 1 && (indshow & 1) == 0) {
		ISP_VERBOSE("[%s]GetGain_AEGain_now(outside): %d / iq_ind: %d\n", __func__, iq3a->AEGain_now, iq3a->iq_ind_now);
		ISP_VERBOSE("[%s]GetGain_step_now(outside): %d / iq_ind: %d\n", __func__, iq3a->iq_step_now, iq3a->iq_ind_now);
		ISP_VERBOSE("[%s]CCT_Get(outside): %d (%d, %d)(%d, %d, %d), LV_Get: %d\n", __func__, iq3a->cct_now, 0, 0, gain2[0], gain2[1], gain2[2], 0);
	}

	/* Coarser steps of the colour temperature when it is dark. */
	shift = CLAMP(iq3a->iq_ind_now, 7, 8);
	iq3a->cct_now_WB = AlgoMgr_GetColorTemp();
	iq3a->cct_now = iq3a->cct_now_WB >> shift << shift;
	if (CheckDn == TRUE) {
		for (i = IQ_NUM - 1; i > 0; i--)
			if (iq3a->cct_thr[i - 1] < iq3a->cct_smo && iq3a->cct_thr[i - 1] < iq3a->cct_thr[i])
				break;
		iq3a->cct_ind_now = i;
		doCheck = TRUE;
		CheckDn = FALSE;
	} else {
		iq3a->cct_ind_now = 2;
	}
	iq3a->cct_smo = IQ_CCM_smooth(handle, iq3a->cct_pre, iq3a->cct_now);
	if (iq_para_code == IQ_PA_KEEP) {
		if (iq3a->cct_smo == iq3a->cct_now)
			iq3a->cct_pre = iq3a->cct_smo;
		else
			iq_para_code = IQ_PA_CCT;
		iq3a->cct_ind_pre = iq3a->cct_ind_now;
	}
	IQ_ALSC_Index_Check(handle, iq3a, iq, &iq_para_code);
	return iq_para_code;
}

static int pIQ_GetAPIVersion(iq_handle_t *handle, u16 *Major, u16 *Minor)
{
	*Major = g_IspFWVersionInfo[2];
	*Minor = g_IspFWVersionInfo[3];
	return 0;
}

static int pIQ_SetIQParaInitStatus(iq_handle_t *handle, u8 Flag)
{
	handle->bCheckISPInit = Flag;
	printf("[%s] - Show IQPara Init. Status = %s\n", __func__, Flag == TRUE ? "Done" : "On-Going");
	return 0;
}

static int pIQ_GetIQParaInitStatus(iq_handle_t *handle, u8 *Flag)
{
	*Flag = handle->bCheckISPInit;
	return 0;
}

static int pIQ_SetIQParaInter(iq_handle_t *handle, u8 *sel)
{
	handle->uinter_api = MIN(*sel, 2);
	printf("[%s] - IQParaInter Status = %d(%d)\n", __func__, *sel, handle->uinter_api);
	return 0;
}

static int pIQ_GetIQParaInter(iq_handle_t *handle, u8 *sel)
{
	*sel = handle->uinter_api;
	printf("[%s] - IQParaInter Status2 = %d(%d)\n", __func__, *sel, handle->uinter_api);
	return 0;
}

static int pIQ_GetYUVHisto(iq_handle_t *handle, u16 *pBuf)
{
	handle->isp->pHal_WaitVEndSR(handle->isp, 1000);
	handle->isp->pHal_WaitVEndSR(handle->isp, 1000);
	DLC_GetHistogram(handle, &handle->wdr_para);
	memcpy(pBuf, &handle->wdr_para, 0x200);
	return 0;
}

static int pIQ_ALSC_MirrorFlipTbl(iq_handle_t *handle, char MirrorFlip)
{
	static const u16 pos[3] = {ALSC_R, ALSC_G, ALSC_B};
	u16 para_u16Arr_dst[ALSC_NUM];
	u16 para_u16Arr_src[ALSC_NUM];
	CUS_CAMSENSOR_ORIT orit;
	u8 *tbl;
	int i, j;

	handle->orit_cur = MirrorFlip;
	orit = handle->orit_cur ^ handle->orit_pre;
	if (orit == 0)
		return 0;
	memset(para_u16Arr_dst, 0, sizeof(para_u16Arr_dst));
	for (i = 0; i < 3; i++) {
		for (j = 0; j < 3; j++) {
			tbl = &handle->iq.IQ_ALSC[i].data[pos[j]];
			memcpy(para_u16Arr_src, tbl, ALSC_SIZE);
			getMirrorFlipTable(para_u16Arr_src, para_u16Arr_dst, orit);
			memcpy(tbl, para_u16Arr_dst, ALSC_SIZE);
		}
	}
	handle->orit_pre = handle->orit_cur;
	return 0;
}

/* Gains of the hues that belong to a colour style. */
static int LutGen_HueLut(u32 *hue_lut, u32 huesel, u32 gain)
{
	static const u16 hues[] = {
		[CSA_MOD_BLUE] = 1 << 3 | 1 << 4 | 1 << 9,
		[CSA_MOD_GREEN] = 1 << 2 | 1 << 6 | 1 << 8,
		[CSA_MOD_BG] = 1 << 2 | 1 << 3 | 1 << 4 | 1 << 6 | 1 << 8 | 1 << 9,
		[CSA_MOD_SKIN] = 1 << 1 | 7 << 5 | 63 << 10,
		[CSA_MOD_VIVID] = 0xffff,
	};
	int i;

	if (huesel <= CSA_MOD_VIVID)
		for (i = 0; i < IQ_NUM; i++)
			if (hues[huesel] >> i & 1)
				hue_lut[i] = gain;
	return 0;
}

/*
 * IQ API 2.0: every IQ_API20_SET_* function turns the settings of an
 * application into 16 register sets, one for each gain step. A switch in
 * BypassCHK turns the block off instead.
 */
#define API20_SHOW(handle, blk) ((handle)->uIQPPen == 1 && (handle)->uIQPPdo_BlkId == (blk))
#define API20_PARA_SHOW(handle) ((handle)->uIQPPShowAPI == 1 && (handle)->iq_info3a.IQ_ApiMode == IQ_API_20)
#define API20_BYPASS(handle, api) ((handle)->IQAPI20.BYPASS.BypassCHK[api])
/* Settings for a gain step. */
#define API20_PARA(api, i) ((api)->APImode == M_AUTO ? &(api)->paraAPI_A.paraAPI[i] : &(api)->paraAPI_M.paraAPI)

static void api20_mode_msg(const char *func)
{
	ISP_VERBOSE("[%s] API 2.0 not support!!!! PLS switch API mode to API2.0\n", func);
}

static void api20_mode_msg2(void)
{
	ISP_VERBOSE("API 2.0 not support!!!! PLS switch API mode to API2.0\n");
}

static void api20_print(iq_handle_t *handle, u8 api, u8 tblscl)
{
	IQ_Para_Print_API20(&handle->IQAPI20, api, tblscl, handle->iq_info3a.iq_ind_now);
}

static u8 hue_to_reg(int hue)
{
	hue = CLAMP(hue, -0x40, 0x40);
	return hue < 0 ? -hue | 0x80 : hue;
}

/* Saturation curve that keeps str below the threshold and then rises to 128. */
static void sat_kill_curve(u8 *lut, u8 str, u8 thr)
{
	int i, val;

	for (i = 0; i < 6; i++) {
		if (i == 0)
			val = str;
		else
			val = i < thr ? str + (128 - str) / thr * i : 128;
		lut[i] = lut[12 + i] = val;
	}
}

static int IQ_API20_SET_ADJUV(iq_handle_t *handle)
{
	IQAPI20_SAT *sat = &handle->IQAPI20.SAT;
	IQAPI20_FCOLOR2 *fcolor = &handle->IQAPI20.FCOLOR2;
	IQ_ADJUV_CFG *cfg = handle->iq_api20.ADJUV;
	SAT_PARA *p;
	u8 str;
	int i, k;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_SAT) == 1)
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[2] = cfg[i].data[0] = 0;
	if (API20_BYPASS(handle, API20_FCOLOR2) == 1)
		for (i = 0; i < IQ_NUM; i++)
			memset(&cfg[i].data[0x7c], 0, 6);
	if (API20_BYPASS(handle, API20_SAT) == 1 || API20_BYPASS(handle, API20_FCOLOR2) == 1)
		return 0;

	cfg[0].data[2] = 1;
	cfg[0].data[4] = 1;
	cfg[0].data[0] = 0;
	if (sat->APIen == TRUE) {
		if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
			api20_mode_msg2();
			return -1;
		}
		handle->iq_info3a.doAPI[API20_SAT] = 1;
		for (i = 0; i < IQ_NUM; i++) {
			p = API20_PARA(sat, i);
			if (sat->Advance == TRUE) {
				for (k = 0; k < 5; k++) {
					cfg[i].data[0xc + k] = p->u8SatByY_SFT_Adv[k];
					cfg[i].data[0x16 + k] = p->u8SatByS_SFT_Adv[k];
				}
				for (k = 0; k < 6; k++) {
					cfg[i].data[0x34 + k] = cfg[i].data[0x40 + k] = p->u8SatByY_LUT_Adv[k];
					cfg[i].data[0x4c + k] = cfg[i].data[0x58 + k] = p->u8SatByS_LUT_Adv[k];
				}
			} else {
				sat_kill_curve(&cfg[i].data[0x34], p->u8SatKillByYstr, p->u8SatByYthr);
				sat_kill_curve(&cfg[i].data[0x4c], p->u8SatKillBySstr, p->u8SatBySthr);
			}
			cfg[i].data[2] = 1;
		}
	}
	if (fcolor->APIen == TRUE) {
		if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
			api20_mode_msg2();
			return -1;
		}
		handle->iq_info3a.doAPI[API20_FCOLOR2] = 1;
	}
	for (i = 0; i < IQ_NUM; i++) {
		str = fcolor->APIen == TRUE ? API20_PARA(fcolor, i)->u8STR : 0;
		memset(&cfg[i].data[0x7c], str, 6);
	}
	if (API20_SHOW(handle, ENU_ADJUV)) {
		ISP_VERBOSE("[%s] doAPI2.0(I3): FCOLOR2_ADJUV(mod: %d)!!\n", __func__, handle->IQAPI20.FCOLOR.APImode);
		ISP_VERBOSE("[%s] doAPI2.0(I3): SAT_ADJUV(en: %d, mod: %d)!!\n", __func__, sat->APIen, sat->APImode);
	}
	if (API20_PARA_SHOW(handle)) {
		api20_print(handle, API20_FCOLOR2, 0);
		api20_print(handle, API20_SAT, 0);
	}
	return 0;
}

/*
 * A line from (0, y0) to (15, y1): y0 up to motion_th, y1 from still_th on and
 * other_wei as the middle of the slope between them.
 */
static void mcnr_ramp(u16 *lut, u8 motion_th, u8 still_th, u16 motion_wei, u16 other_wei, u16 still_wei)
{
	s16 y0 = motion_wei, y1 = other_wei;
	int i;

	if (motion_th >= still_th)
		still_th = motion_th > 14 ? 15 : motion_th + 1;
	for (i = 0; i < IQ_NUM; i++) {
		if (i <= motion_th)
			lut[i] = motion_wei;
		else if (i >= still_th)
			lut[i] = still_wei;
		else
			lut[i] = motion_wei + (y1 - y0) * (i - motion_th) / (still_th - motion_th - 1);
	}
}

/* Strength of the temporal filter for 16 steps of motion. */
static u8 mcnr_tf_lut(u8 *lut, u8 str)
{
	static const int step[8][4] = {
		{0, 31, 200, 90}, {32, 63, 128, 70}, {64, 95, 84, 60}, {96, 127, 80, 40},
		{128, 159, 44, 24}, {160, 191, 32, 16}, {192, 223, 18, 12}, {224, 255, 12, 1},
	};
	static const u8 tf_lut[8][16] = {
		{50, 35, 20, 10, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
		{61, 57, 50, 35, 20, 10, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0},
		{61, 57, 50, 40, 28, 18, 10, 6, 4, 2, 2, 1, 1, 1, 1, 1},
		{61, 61, 56, 48, 42, 36, 28, 16, 8, 4, 4, 4, 4, 4, 4, 4},
		{61, 61, 58, 55, 52, 48, 42, 30, 18, 12, 9, 8, 8, 8, 8, 8},
		{61, 61, 61, 61, 59, 59, 56, 48, 36, 18, 14, 12, 12, 12, 8, 8},
		{61, 61, 61, 61, 60, 60, 56, 48, 36, 28, 24, 18, 16, 12, 8, 8},
		{61, 61, 61, 61, 61, 60, 60, 56, 48, 36, 28, 20, 16, 14, 12, 12},
	};
	int i = str / 32;

	memcpy(lut, tf_lut[i], 16);
	return step[i][2] - (str - step[i][0]) * (step[i][2] - step[i][3]) / (step[i][1] - step[i][0]);
}

/* Lowers the last steps and draws a line to them. */
static void mcnr_tf_smooth(u8 *lut, u8 smooth)
{
	u8 step;

	lut[13] = MAX(lut[13] - smooth, 0);
	lut[14] = MAX(lut[14] - smooth, 0);
	lut[15] = MAX(lut[15] - smooth, 0);
	step = (lut[13] - lut[10]) / 3;
	lut[11] = lut[10] + step;
	lut[12] = lut[11] + step;
}

/* Strengths for the three darkest steps. */
static const u8 mcnr_by_ly[16][3] = {
	{16, 16, 16}, {18, 16, 16}, {20, 16, 16}, {20, 18, 16}, {22, 18, 16}, {24, 18, 16}, {24, 20, 16}, {26, 20, 16},
	{26, 22, 16}, {26, 22, 18}, {28, 22, 18}, {28, 24, 18}, {28, 24, 20}, {30, 24, 20}, {30, 26, 20}, {30, 26, 22},
};

static int IQ_API20_SET_MCNR(iq_handle_t *handle)
{
	IQAPI20_NR_3D *api = &handle->IQAPI20.NR3D;
	IQ_MCNR_CFG *cfg = handle->iq_api20.MCNR;
	IQ_NLM_CFG *nlm = handle->iq_api20.NLM;
	IQ_XNR_CFG *xnr = handle->iq_api20.XNR;
	IQ_ACLUT_CFG *aclut = handle->iq_api20.ACLUT;
	u16 blend[16], pk[16];
	NR_3D_PARA *p;
	int i, k;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_NR_3D) == 1) {
		for (i = 0; i < IQ_NUM; i++) {
			memset(&cfg[i].data[0x58], 0, 16);
			memset(&cfg[i].data[0x78], 0, 16);
		}
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_NR_3D] = 1;

	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		if (api->Advance == TRUE) {
			cfg[i].data[0x4a] = ~p->u8Y_TF_STR_Adv;
			cfg[i].data[0x4c] = ~p->u8C_TF_STR_Adv;
			memcpy(&cfg[i].data[0x98], p->u8Y_TF_STR_BY_LY_Adv, 8);
			memcpy(&cfg[i].data[0xa8], p->u8C_TF_STR_BY_LY_Adv, 8);
			memcpy(&cfg[i].data[0x58], p->u8Y_TF_LUT_Adv, 16);
			memcpy(&cfg[i].data[0x78], p->u8C_TF_LUT_Adv, 16);
			memcpy(&nlm[i].data[0x134], p->u8Y_BLEND_LUT_Adv, 16);
			memcpy(&nlm[i].data[0x154], p->u8Y_BLEND_LUT_Adv, 16);
			memcpy(&aclut[i].data[2], p->u16Y_PK_LUT_Adv, 32);
			memcpy(&aclut[i].data[0x24], p->u16Y_PK_LUT_Adv, 32);
		} else {
			cfg[i].data[0x4a] = mcnr_tf_lut(&cfg[i].data[0x58], p->u8Y_TF_STR);
			cfg[i].data[0x4c] = mcnr_tf_lut(&cfg[i].data[0x78], p->u8C_TF_STR);
			mcnr_tf_smooth(&cfg[i].data[0x58], p->u8Y_TF_STR_SMOOTH);
			mcnr_tf_smooth(&cfg[i].data[0x78], p->u8C_TF_STR_SMOOTH);
			memcpy(&cfg[i].data[0x98], mcnr_by_ly[MIN(p->u8Y_TF_STR_BY_LY, 15)], 3);
			memset(&cfg[i].data[0x9b], 16, 5);
			memcpy(&cfg[i].data[0xa8], mcnr_by_ly[MIN(p->u8C_TF_STR_BY_LY, 15)], 3);
			memset(&cfg[i].data[0xab], 16, 5);
			mcnr_ramp(blend, p->u8Y_BLEND_MOTION_TH, p->u8Y_BLEND_STILL_TH,
				  p->u8Y_BLEND_MOTION_WEI, p->u8Y_BLEND_OTHER_WEI, p->u8Y_BLEND_STILL_WEI);
			mcnr_ramp(pk, p->u8Y_PK_MOTION_TH, p->u8Y_PK_STILL_TH,
				  MIN(p->u8Y_PK_MOTION_WEI * 2, 511), MIN(p->u8Y_PK_OTHER_WEI * 2, 511), MIN(p->u8Y_PK_STILL_WEI * 2, 511));
			for (k = 0; k < 16; k++) {
				nlm[i].data[0x134 + k] = nlm[i].data[0x154 + k] = blend[k];
				U16_PTR(&aclut[i], 2)[k] = U16_PTR(&aclut[i], 0x24)[k] = pk[k];
			}
		}
		xnr[i].data[8] = xnr[i].data[0xa] = p->u8C_SF_STR;
		xnr[i].data[0xc] = xnr[i].data[0xe] = MIN(p->u8C_SF_STR * 2, 255);
		nlm[i].data[4] = p->u8Y_SF_ADAP_STR >> 2;
		nlm[i].data[0x9a] = p->u8Y_SF_STR / 29;
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[2] = 1;
	if (API20_SHOW(handle, ENU_MCNR))
		ISP_VERBOSE("[%s] doAPI2.0(I3): MCNR(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_NR_3D, 0);
	return 0;
}

/* Contrast curves of the gamma table: linear, more and less contrast. */
static const u16 u16GamaLinI3[GAMA_NUM] = {
	0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60,
	64, 68, 72, 76, 80, 84, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124,
	128, 132, 136, 140, 144, 148, 152, 156, 160, 164, 168, 173, 177, 181, 185, 189,
	193, 197, 201, 205, 209, 213, 217, 221, 225, 229, 233, 237, 241, 245, 249, 253,
	257, 261, 265, 269, 273, 277, 281, 285, 289, 293, 297, 301, 305, 309, 313, 317,
	321, 325, 329, 333, 337, 341, 345, 349, 353, 357, 361, 365, 369, 373, 377, 381,
	385, 389, 393, 397, 401, 405, 409, 413, 417, 421, 425, 429, 433, 437, 441, 445,
	449, 453, 457, 461, 465, 469, 473, 477, 481, 485, 489, 493, 497, 501, 505, 509,
	514, 518, 522, 526, 530, 534, 538, 542, 546, 550, 554, 558, 562, 566, 570, 574,
	578, 582, 586, 590, 594, 598, 602, 606, 610, 614, 618, 622, 626, 630, 634, 638,
	642, 646, 650, 654, 658, 662, 666, 670, 674, 678, 682, 686, 690, 694, 698, 702,
	706, 710, 714, 718, 722, 726, 730, 734, 738, 742, 746, 750, 754, 758, 762, 766,
	770, 774, 778, 782, 786, 790, 794, 798, 802, 806, 810, 814, 818, 822, 826, 830,
	834, 838, 842, 846, 850, 855, 859, 863, 867, 871, 875, 879, 883, 887, 891, 895,
	899, 903, 907, 911, 915, 919, 923, 927, 931, 935, 939, 943, 947, 951, 955, 959,
	963, 967, 971, 975, 979, 983, 987, 991, 995, 999, 1003, 1007, 1011, 1015, 1019, 1023,
};
static const u16 CstMAXI3[GAMA_NUM] = {
	0, 0, 0, 0, 4, 4, 4, 8, 8, 8, 12, 12, 16, 16, 20, 20,
	24, 24, 28, 28, 32, 36, 36, 40, 40, 44, 48, 48, 52, 56, 60, 60,
	64, 68, 72, 72, 76, 80, 84, 88, 88, 92, 96, 100, 104, 108, 112, 112,
	116, 120, 124, 128, 132, 136, 140, 144, 148, 152, 156, 160, 164, 168, 172, 176,
	180, 184, 188, 192, 200, 204, 208, 212, 216, 220, 224, 228, 236, 240, 244, 248,
	252, 256, 264, 268, 272, 276, 280, 288, 292, 296, 300, 308, 312, 316, 324, 328,
	332, 336, 344, 348, 352, 360, 364, 368, 376, 380, 384, 392, 396, 404, 408, 412,
	420, 424, 432, 436, 440, 448, 452, 460, 464, 472, 476, 484, 488, 496, 500, 508,
	512, 516, 524, 528, 536, 540, 548, 552, 560, 564, 572, 576, 580, 588, 592, 600,
	604, 608, 616, 620, 628, 632, 636, 644, 648, 652, 660, 664, 668, 676, 680, 683,
	687, 695, 699, 703, 711, 715, 719, 723, 731, 735, 739, 743, 747, 755, 759, 763,
	767, 771, 779, 783, 787, 791, 795, 799, 803, 807, 815, 819, 823, 827, 831, 835,
	839, 843, 847, 851, 855, 859, 863, 867, 871, 875, 879, 883, 887, 891, 895, 899,
	903, 907, 907, 911, 915, 919, 923, 927, 931, 931, 935, 939, 943, 947, 947, 951,
	955, 959, 959, 963, 967, 967, 971, 975, 975, 979, 983, 983, 987, 987, 991, 991,
	995, 995, 999, 999, 1003, 1003, 1007, 1007, 1007, 1011, 1011, 1011, 1015, 1015, 1015, 1023,
};
static const u16 CstMINI3[GAMA_NUM] = {
	0, 16, 28, 36, 44, 52, 60, 68, 72, 80, 84, 92, 96, 104, 108, 116,
	120, 124, 128, 136, 140, 144, 148, 152, 160, 164, 168, 172, 176, 180, 184, 188,
	196, 200, 204, 208, 212, 216, 220, 224, 228, 232, 236, 240, 244, 248, 252, 252,
	256, 260, 264, 268, 272, 276, 280, 284, 288, 292, 296, 296, 300, 304, 308, 312,
	316, 320, 324, 324, 328, 332, 336, 340, 344, 344, 348, 352, 356, 360, 360, 364,
	368, 372, 376, 380, 380, 384, 388, 392, 392, 396, 400, 404, 408, 408, 412, 416,
	420, 420, 424, 428, 432, 432, 436, 440, 444, 444, 448, 452, 456, 456, 460, 464,
	468, 468, 472, 476, 476, 480, 484, 488, 488, 492, 496, 496, 500, 504, 508, 508,
	512, 516, 516, 520, 524, 524, 528, 532, 536, 536, 540, 544, 544, 548, 552, 556,
	556, 560, 564, 568, 568, 572, 576, 576, 580, 584, 588, 588, 592, 596, 600, 600,
	604, 608, 612, 612, 616, 620, 624, 628, 628, 632, 636, 640, 640, 644, 648, 652,
	656, 656, 660, 664, 668, 672, 672, 676, 680, 683, 687, 691, 691, 695, 699, 703,
	707, 711, 715, 715, 719, 723, 727, 731, 735, 739, 743, 747, 747, 751, 755, 759,
	763, 767, 771, 775, 779, 783, 787, 791, 795, 799, 803, 807, 811, 815, 819, 823,
	827, 831, 835, 839, 843, 847, 855, 859, 863, 867, 871, 875, 883, 887, 891, 895,
	903, 907, 911, 919, 923, 931, 935, 943, 947, 955, 963, 971, 979, 987, 999, 1023,
};

/* Levels of one setting for the 16 gain steps; 50 is neutral. */
static int gama_level(iq_handle_t *handle, u32 id, bool en, API_MODE mode, const LEV_PARA *para_a, const LEV_PARA *para_m, u32 *lev)
{
	int i;

	if (en == TRUE) {
		if (handle->iq_info3a.IQ_ApiMode == IQ_API_10)
			return -1;
		handle->iq_info3a.doAPI[id] = 1;
	}
	for (i = 0; i < IQ_NUM; i++)
		lev[i] = en != TRUE ? 50 : mode == M_AUTO ? para_a[i].u32level : para_m->u32level;
	return 0;
}

/* Brightness, lightness and contrast on top of the gamma curve. */
static int IQ_API20_SET_GAMA_C2A_SC(iq_handle_t *handle)
{
	IQAPI20_t *api = &handle->IQAPI20;
	API20_IQ_CFG *cfg20 = &handle->iq_api20;
	IQ_GAMA_C2A_SC_CFG *cfg = cfg20->GAMA_C2A_SC;
	u32 lev_bri = 50, lev_lig = 50, lev_cst = 50;
	u16 lut_cst[GAMA_NUM], lut_lev[GAMA_NUM], testG[GAMA_NUM], out[GAMA_NUM];
	GMA_PARA *gma;
	double bri, lig, val;
	int i, j, use = 0;
	u32 c, b, l;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_GMA) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			for (j = 0; j < GAMA_NUM; j++)
				U16_PTR(&cfg[i], GAMA_R)[j] = U16_PTR(&cfg[i], GAMA_G)[j] =
					U16_PTR(&cfg[i], GAMA_B)[j] = MIN(4 * j, 1023);
		return 0;
	}
	if (api->BRI.APIen != FALSE || api->LIG.APIen != FALSE || api->CST.APIen != FALSE) {
		use = 1;
		if (gama_level(handle, API20_BRI, api->BRI.APIen, api->BRI.APImode, api->BRI.paraAPI_A.paraAPI, &api->BRI.paraAPI_M.paraAPI, cfg20->LEV_BRI) ||
		    gama_level(handle, API20_LIG, api->LIG.APIen, api->LIG.APImode, api->LIG.paraAPI_A.paraAPI, &api->LIG.paraAPI_M.paraAPI, cfg20->LEV_LIG)) {
			api20_mode_msg(__func__);
			return -1;
		}
		if (gama_level(handle, API20_CST, api->CST.APIen, api->CST.APImode, api->CST.paraAPI_A.paraAPI, &api->CST.paraAPI_M.paraAPI, cfg20->LEV_CST)) {
			api20_mode_msg2();
			return -1;
		}
	}
	if (api->GMA.APIen == TRUE) {
		use = 1;
		for (i = 0; i < IQ_NUM; i++) {
			gma = API20_PARA(&api->GMA, i);
			memcpy(&cfg[i].data[GAMA_R], gma->u16LUTR, GAMA_SIZE);
			memcpy(&cfg[i].data[GAMA_G], gma->u16LUTG, GAMA_SIZE);
			memcpy(&cfg[i].data[GAMA_B], gma->u16LUTB, GAMA_SIZE);
		}
	} else {
		for (i = 0; i < IQ_NUM; i++)
			for (j = 0; j < 3; j++)
				memcpy(&cfg[i].data[GAMA_R + j * GAMA_SIZE], &handle->iq.IQ_GAMA_C2A_SC[i].data[GAMA_R], GAMA_SIZE);
	}
	handle->iq_info3a.doAPI[API20_GMA] = use;
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = use;
	if (API20_SHOW(handle, ENU_GAMA_C2A_SC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): GAMA_C2A_SC(mod: %d/%d/%d/%d)!!\n", __func__,
			    api->BRI.APImode, api->LIG.APImode, api->CST.APImode, api->GMA.APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_GMA, CLAMP(handle->uTblScale, 1, 16));

	for (i = 0; i < IQ_NUM; i++) {
		memcpy(testG, &cfg[i].data[GAMA_G], GAMA_SIZE);
		if (api->BRI.APIen == TRUE && API20_BYPASS(handle, API20_BRI) == 0)
			lev_bri = cfg20->LEV_BRI[i];
		if (api->LIG.APIen == TRUE && API20_BYPASS(handle, API20_LIG) == 0)
			lev_lig = cfg20->LEV_LIG[i];
		if (api->CST.APIen == TRUE && API20_BYPASS(handle, API20_CST) == 0)
			lev_cst = cfg20->LEV_CST[i];
		c = CLAMP(lev_cst + 14, 14, 114);
		b = CLAMP(lev_bri + 14, 14, 114);
		l = CLAMP(lev_lig + 14, 14, 114);
		bri = (64.0 - b) / 64;
		lig = (64.0 - l) / 64 * -400;

		for (j = 0; j < GAMA_NUM; j++) {
			if (lev_cst < 50) {
				lut_cst[j] = (u16GamaLinI3[j] * c + (64 - c) * CstMINI3[j]) / 64;
				if (j && lut_cst[j] <= lut_cst[j - 1])
					lut_cst[j] = MIN(lut_cst[j - 1] + 1, 1023);
			} else {
				lut_cst[j] = ((128 - c) * u16GamaLinI3[j] + (c - 64) * CstMAXI3[j]) / 64;
				if (j && lut_cst[j] == lut_cst[j - 1])
					lut_cst[j] = MIN(lut_cst[j - 1] + 1, 1023);
			}
		}
		bri *= b <= 64 ? 4 : 8;
		for (j = 0; j < GAMA_NUM; j++) {
			val = lut_cst[j] + ((1.0 - bri) - 1.0) * j + lig;
			lut_lev[j] = val < 0 ? 0 : val > 1023 ? 1023 : (u16)(val + 0.5);
		}
		for (j = 0; j < GAMA_NUM; j++) {
			out[j] = MIN(testG[(u16)(lut_lev[j] * 255.0 / 1023.0 + 0.5)], 1023);
			if (j && out[j] <= out[j - 1])
				out[j] = MIN(out[j - 1] + 1, 1023);
		}
		memcpy(&cfg[i].data[GAMA_R], out, GAMA_SIZE);
		memcpy(&cfg[i].data[GAMA_G], out, GAMA_SIZE);
		memcpy(&cfg[i].data[GAMA_B], out, GAMA_SIZE);
	}
	return 0;
}

static int IQ_API20_SET_YUVGAMA(iq_handle_t *handle)
{
	IQAPI20_YUVGMA *api = &handle->IQAPI20.YUVGMA;
	IQ_YUVGAMA_CFG *cfg = handle->iq_api20.YUVGAMA;
	YUVGMA_PARA *p;
	int i, j;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_YUVGMA) == 1) {
		for (i = 0; i < IQ_NUM; i++) {
			for (j = 0; j < 256; j++)
				U16_PTR(&cfg[i], 4)[j] = MIN(4 * j, 1023);
			for (j = 0; j < 128; j++)
				U16_PTR(&cfg[i], 0x204)[j] = U16_PTR(&cfg[i], 0x304)[j] = MIN(4 * j, 511);
		}
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_YUVGMA] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		memcpy(&cfg[i].data[4], p->u16LUTY, sizeof(p->u16LUTY));
		memcpy(&cfg[i].data[0x204], p->u16LUTU, sizeof(p->u16LUTU));
		memcpy(&cfg[i].data[0x304], p->u16LUTV, sizeof(p->u16LUTV));
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = 1;
	if (API20_SHOW(handle, ENU_YUVGAMA))
		ISP_VERBOSE("[%s] doAPI2.0(I3): YUVGAMA(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_YUVGMA, CLAMP(handle->uTblScale, 1, 16));
	return 0;
}

static int IQ_API20_SET_NLM(iq_handle_t *handle)
{
	/* Weights of the filter by distance for the filter levels. */
	static const u8 Filter[6][9] = {
		{0, 0, 27, 30, 31, 31, 31, 31, 31},
		{0, 0, 20, 22, 28, 30, 31, 31, 31},
		{0, 0, 16, 18, 23, 24, 25, 29, 31},
		{0, 0, 13, 15, 19, 20, 21, 24, 28},
		{0, 0, 11, 13, 16, 17, 18, 21, 24},
		{0, 0, 10, 11, 14, 15, 17, 18, 21},
	};
	IQAPI20_NR_NLM *api = &handle->IQAPI20.NRNlm;
	IQ_NLM_CFG *cfg = handle->iq_api20.NLM;
	NR_NLM_PARA *p;
	NR_NLM_PARA2 *p2;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_NR_NLM) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_NR_NLM] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		p2 = api->APImode == M_AUTO ? &api->paraAPI_A2.paraAPI[i] : &api->paraAPI_M2.paraAPI;
		cfg[i].data[0x130] = p->u8STR;
		cfg[i].data[0x12] = p->bLUMA_EN;
		cfg[i].data[0x94] = p->bLSCREF_EN;
		memcpy(&cfg[i].data[0x9c], Filter[p2->u8FilterLevel > 5 ? 0 : p2->u8FilterLevel], 9);
		memcpy(&cfg[i].data[0xf0], p2->u8StrengthByY, 16);
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = cfg[i].data[0xee] = 1;
	if (API20_SHOW(handle, ENU_NLM))
		ISP_VERBOSE("[%s] doAPI2.0(I3): NLM(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_NR_NLM, 0);
	return 0;
}

static u16 scale_8_to_12(u16 val)
{
	u32 scaled = (int)(val * 0x100effU) >> 16;

	return MIN(scaled, 0xfff);
}

static int IQ_API20_SET_DPC(iq_handle_t *handle)
{
	IQAPI20_DPC *api = &handle->IQAPI20.DPC;
	IQ_DPC_CFG *cfg = handle->iq_api20.DPC;
	DPC_PARA *p;
	u16 th;
	int i, k;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_DPC) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[8] = cfg[i].data[0xa] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_DPC] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		th = scale_8_to_12(p->u16DPCTH);
		for (k = 0; k < 4; k++)
			U16_PTR(&cfg[i], 0xc)[k] = th;
		for (k = 0; k < 5; k++) {
			U16_PTR(&cfg[i], 0x50)[k] = scale_8_to_12(p->u16HotPixCompSlpoe);
			U16_PTR(&cfg[i], 0x5a)[k] = scale_8_to_12(p->u16DakrPixCompSlpoe);
		}
		cfg[i].data[0x2a] = cfg[i].data[0x2c] = th != 0;
		cfg[i].data[8] = p->u8HotPixEn;
		cfg[i].data[0xa] = p->u8DarkPixEn;
		cfg[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_DPC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): DPC(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_DPC, 0);
	return 0;
}

static int IQ_API20_SET_HSV(iq_handle_t *handle)
{
	IQAPI20_HSV *api = &handle->IQAPI20.HSV;
	IQAPI20_CCM *ccm = &handle->IQAPI20.CCM;
	IQAPI20_SAT *sat = &handle->IQAPI20.SAT;
	IQ_HSV_CFG *cfg = handle->iq_api20.HSV;
	HSV_PARA *p;
	int i, j, hue, val, str, use_ccm;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_HSV) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (handle->IQAPI20.CCM2.APIen == TRUE || handle->IQAPI20.HSV2.APIen == TRUE) {
		ISP_VERBOSE("[%s] CCM2 On!! Disable CCM & HSV!!\n", __func__);
		ccm->APIen = FALSE;
		api->APIen = FALSE;
		return -1;
	}
	api->APIen = ccm->APIen == TRUE || sat->APIen == TRUE;
	if (api->APIen == FALSE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_HSV] = 1;

	use_ccm = API20_BYPASS(handle, API20_CCM) == 0 && ccm->APIen == TRUE;
	str = sat->APImode == M_AUTO ? sat->paraAPI_A.paraAPI[handle->iq_info3a.iq_ind_now].u8SatAllStr :
		sat->paraAPI_M.paraAPI.u8SatAllStr;
	if (API20_BYPASS(handle, API20_SAT) != 0 || sat->APIen != TRUE || str > 32)
		str = 32;
	/* Without the colour matrix the manual settings have no effect. */
	for (i = 0; i < IQ_NUM && (api->APImode == M_AUTO || use_ccm); i++) {
		p = API20_PARA(api, i);
		for (j = 0; j < 24; j++) {
			hue = p->Hue[j];
			val = p->Sat[j];
			if (use_ccm) {
				hue += ccm->APImode == M_AUTO ? ccm->paraAPI_A.paraAPI[i].s16HsvHue[j] : ccm->paraAPI_M.s16HsvHue[j];
				val *= ccm->APImode == M_AUTO ? ccm->paraAPI_A.paraAPI[i].u16HsvSat[j] : ccm->paraAPI_M.u16HsvSat[j];
				val = val >= 0x4000 ? 255 : val >> 6;
			} else {
				val = MIN(val, 255);
			}
			cfg[i].data[2 + j] = hue_to_reg(hue);
			cfg[i].data[0x32 + j] = val * str >> 5;
		}
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = 1;
	if (API20_SHOW(handle, ENU_HSV))
		ISP_VERBOSE("[%s] doAPI2.0(I3): HSV(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_HSV, 0);
	return 0;
}

/* A level of 128 leaves the base value; the steps are for 128 levels. */
static int wdr_level(int level, int base, int up, int down)
{
	return level > 128 ? base + ((level - 128) * up >> 7) : base - (128 - level) * down / 128;
}

static int IQ_API20_SET_WDR_LOC(iq_handle_t *handle)
{
	IQAPI20_WDR *api = &handle->IQAPI20.WDR_LOC;
	IQ_WDR_LOC_CFG *cfg = handle->iq_api20.WDR_LOC;
	WDR_PARA *p;
	u16_data *curve;
	int i, k, d, g, b, lo, mid, hi;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_WDR_LOC) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0x2a] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_WDR_LOC] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		U16_AT(&cfg[i], 0x6e) = p->u16Strength;
		d = p->u8DarkGainLmtY;
		g = p->u8GlobalGainLmtY;
		b = p->u8BrightGainLmtY;
		if (property_get_int("iq.debug.LocalWDR_MCurve", 1))
			b = b * 200 / 255;

		curve = U16_PTR(&cfg[i], 0x3c);
		lo = wdr_level(d, 0x166, 0x80, 0xb3);
		mid = wdr_level(g, 0x266, 0xcc, 0x80);
		hi = wdr_level(b, 0x3ff, 0, 0xcc);
		curve[0] = lo;
		curve[1] = lo + ((mid - lo) * 0xcd >> 8);
		curve[2] = mid;
		curve[3] = mid + (hi - mid) * 0xcd / 409;
		curve[4] = hi;

		curve = U16_PTR(&cfg[i], 0x46);
		lo = wdr_level(d, 0x66, 0x100, 0x33);
		mid = wdr_level(g, 0x266, 0xc0, 0x100);
		hi = wdr_level(b, 0x3e6, 0xc, 0xc0);
		curve[0] = lo;
		curve[1] = lo + ((mid - lo) * 0x19a >> 9);
		curve[2] = mid;
		curve[3] = mid + (hi - mid) * 0xcd / 384;
		curve[4] = hi;

		curve = U16_PTR(&cfg[i], 0x50);
		lo = wdr_level(d, 0xcc, 0xcd, 0x66);
		mid = wdr_level(g, 0x266, 0xb3, 0xcd);
		hi = wdr_level(b, 0x3cc, 0x19, 0xb3);
		curve[0] = lo;
		curve[1] = lo + (mid - lo) * 0x134 / 410;
		curve[2] = mid;
		curve[3] = mid + (hi - mid) * 0x99 / 358;
		curve[4] = hi;

		curve = U16_PTR(&cfg[i], 0x5a);
		lo = wdr_level(d, 0x133, 0x99, 0x99);
		mid = wdr_level(g, 0x266, 0x99, 0x99);
		hi = wdr_level(b, 0x399, 0x33, 0x99);
		curve[0] = lo;
		curve[1] = lo + (mid - lo) * 0xcd / 307;
		curve[2] = mid;
		curve[3] = mid + (hi - mid) * 0x99 / 307;
		curve[4] = hi;

		for (k = 0; k < 9; k++) {
			U16_PTR(&cfg[i], 0x80)[k] = (p->u8DarkGainLmtC * (8 - k) * 8 + k * 0x400) * k >> 6;
			U16_PTR(&cfg[i], 0xa2)[k] = 0x400 + p->u8BrightGainLmtC * 32 * k;
		}
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0x2a] = 1;
	if (API20_SHOW(handle, ENU_WDR_LOC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): WDR_LOC!!\n", __func__);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_WDR_LOC, 0);
	return 0;
}

static int IQ_API20_SET_FPN(iq_handle_t *handle)
{
	IQAPI20_FPN *api = &handle->IQAPI20.FPN;
	IQ_FPN_CFG *cfg = handle->iq_api20.FPN;
	FPN_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_FPN) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_FPN] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		U16_AT(&cfg[i], 2) = p->u16Start_X;
		U16_AT(&cfg[i], 4) = p->u16Start_Y;
		U16_AT(&cfg[i], 6) = p->u16Width;
		cfg[i].data[8] = p->u8Height;
		U16_AT(&cfg[i], 0xa) = p->u16Pre_Offset;
		cfg[i].data[0xc] = p->u8Pre_Offset_Sign;
		U16_AT(&cfg[i], 0xe) = p->u16Diff_TH;
		U16_AT(&cfg[i], 0x10) = p->u16Cmp_Ratio;
		cfg[i].data[0x12] = p->u8Frame_Num;
		U16_AT(&cfg[i], 0x1616) = p->u16SW_Cmp_Ratio;
		cfg[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_BSNR))
		ISP_VERBOSE("[%s] doAPI2.0(I3): FPN(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_FPN, 0);
	return 0;
}

static int IQ_API20_SET_BSNR(iq_handle_t *handle)
{
	IQAPI20_NR_BAYER *api = &handle->IQAPI20.NRBayer;
	IQ_BSNR_CFG *cfg = handle->iq_api20.BSNR;
	NR_BAYER_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_NR_BAYER) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_NR_BAYER] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		cfg[i].data[8] = p->u16THRR;
		cfg[i].data[0xa] = p->u16THRG;
		cfg[i].data[0xc] = p->u16THRB;
		cfg[i].data[0xe] = p->u8STRR;
		cfg[i].data[0x10] = p->u8STRG;
		cfg[i].data[0x12] = p->u8STRB;
		cfg[i].data[2] = p->u8STEPR;
		cfg[i].data[4] = p->u8STEPG;
		cfg[i].data[6] = p->u8STEPB;
		cfg[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_BSNR))
		ISP_VERBOSE("[%s] doAPI2.0(I3): BSNR(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_NR_BAYER, 0);
	return 0;
}

/* No colour correction at night. */
static void ccm_night(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
	int i, k;

	if (handle->iq_info3a.IQ_ParaMode != IQ_PMOD_NIG) {
		ISP_VERBOSE("Please Change ParaMode into Night Mode first!!!!!");
		return;
	}
	for (i = 0; i < IQ_NUM; i++)
		for (k = 0; k < 9; k++)
			U16_PTR(&cfg[i], 2)[k] = k % 4 ? 0 : 0x400;
}

static int IQ_API20_SET_CCM(iq_handle_t *handle)
{
	IQAPI20_CCM *api = &handle->IQAPI20.CCM;
	IQ_CCM_CFG *cfg = handle->iq_api20.CCM;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_CCM) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (handle->IQAPI20.CCM2.APIen == TRUE || handle->IQAPI20.HSV2.APIen == TRUE) {
		ISP_VERBOSE("[%s] CCM2 On!! Disable CCM & HSV!!\n", __func__);
		api->APIen = FALSE;
		handle->IQAPI20.HSV.APIen = FALSE;
		return -1;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_CCM] = 1;
	if (api->APImode == M_AUTO) {
		for (i = 0; i < IQ_NUM; i++) {
			memcpy(&cfg[i].data[2], api->paraAPI_A.paraAPI[i].u16Coef, 18);
			U16_PTR(&cfg[i], 0x16)[i] = api->paraAPI_A.paraAPI[i].u16CCTthr;
		}
		if (api->paraAPI_A.ISO_BPen == TRUE)
			ccm_night(handle, cfg);
	} else {
		for (i = 0; i < IQ_NUM; i++)
			memcpy(&cfg[i].data[2], api->paraAPI_M.u16Coef, 18);
	}
	for (i = 0; i < IQ_NUM; i++) {
		cfg[i].data[0] = 1;
		U16_AT(&cfg[i], 0x14) = 0x100;
	}
	if (API20_SHOW(handle, ENU_CCM))
		ISP_VERBOSE("[%s] doAPI2.0(I3): CCM(mod: %d)!!\n", __func__, api->APImode);
	return 0;
}

static int IQ_API20_SET_CCM2(iq_handle_t *handle)
{
	IQAPI20_CCM2 *api = &handle->IQAPI20.CCM2;
	IQ_CCM_CFG *cfg = handle->iq_api20.CCM2;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	API20_BYPASS(handle, API20_CCM2) = API20_BYPASS(handle, API20_CCM);
	if (API20_BYPASS(handle, API20_CCM2) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	ISP_VERBOSE("[%s] CCM2 On!! Disable CCM & HSV!!\n", __func__);
	handle->IQAPI20.CCM.APIen = FALSE;
	handle->IQAPI20.HSV.APIen = FALSE;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_CCM2] = 1;
	if (api->APImode == M_AUTO) {
		for (i = 0; i < IQ_NUM; i++) {
			memcpy(&cfg[i].data[2], api->paraAPI_A.paraAPI[i].u16Coef, 18);
			U16_PTR(&cfg[i], 0x16)[i] = api->paraAPI_A.paraAPI[i].u16CCTthr;
			handle->iq_api20.CCM2_CCMSat[i] = api->paraAPI_A.paraAPI[i].u8CCMSat;
		}
		if (api->paraAPI_A.ISO_BPen == TRUE)
			ccm_night(handle, cfg);
	} else {
		for (i = 0; i < IQ_NUM; i++) {
			memcpy(&cfg[i].data[2], api->paraAPI_M.u16Coef, 18);
			handle->iq_api20.CCM2_CCMSat[i] = api->paraAPI_M.u8CCMSat;
		}
	}
	for (i = 0; i < IQ_NUM; i++) {
		cfg[i].data[0] = 1;
		U16_AT(&cfg[i], 0x14) = 0x100;
	}
	if (API20_SHOW(handle, ENU_CCM))
		ISP_VERBOSE("[%s] doAPI2.0(I3): CCM2(mod: %d)!!\n", __func__, api->APImode);
	return 0;
}

static u8 hsv2_sat(u32 sat)
{
	return sat < 0x4000 ? sat >> 6 : 255;
}

static int IQ_API20_SET_HSV2(iq_handle_t *handle)
{
	IQAPI20_HSV2 *api = &handle->IQAPI20.HSV2;
	API20_IQ_CFG *cfg = &handle->iq_api20;
	HSV2_PARA *p;
	HSV2_UnitCCM *ccm;
	u32 sat;
	int i, j;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	API20_BYPASS(handle, API20_HSV2) = API20_BYPASS(handle, API20_HSV);
	if (API20_BYPASS(handle, API20_HSV2) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg->HSV2[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	ISP_VERBOSE("[%s] HSV2 On!! Disable CCM & HSV!!\n", __func__);
	handle->IQAPI20.CCM.APIen = FALSE;
	handle->IQAPI20.HSV.APIen = FALSE;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_HSV2] = 1;
	sat = API20_PARA(api, handle->iq_info3a.iq_ind_now)->GlobalSat;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		ccm = api->APImode == M_AUTO ? &api->A_UnitCCM[i] : &api->M_UnitCCM;
		for (j = 0; j < 24; j++) {
			cfg->HSV2[i].data[2 + j] = hue_to_reg(p->Hue[j]);
			cfg->HSV2[i].data[0x32 + j] = hsv2_sat(p->Sat[j] * sat);
			cfg->HSV2_byISO[i].data[2 + j] = hue_to_reg(p->Hue_byISO[j]);
			cfg->HSV2_byISO[i].data[0x32 + j] = hsv2_sat(p->Sat_byISO[j] * sat);
			cfg->HSV2_UnitCCM[i].data[2 + j] = hue_to_reg(ccm->Hue[j]);
			cfg->HSV2_UnitCCM[i].data[0x32 + j] = hsv2_sat(ccm->Sat[j] * sat);
		}
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg->HSV2[i].data[0] = 1;
	if (API20_SHOW(handle, ENU_HSV))
		ISP_VERBOSE("[%s] doAPI2.0(I3): HSV(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_HSV2, 0);
	return 0;
}

static int IQ_API20_SET_YCUVM10(iq_handle_t *handle)
{
	IQAPI20_SAT *api = &handle->IQAPI20.SAT;
	IQ_YCUVM10_CFG *cfg = handle->iq_api20.YCUVM10;
	u8 str;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_SAT) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 1;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_SAT] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		str = API20_PARA(api, i)->u8SatAllStr;
		/* The HSV table lowers the saturation below 32. */
		if (handle->IQAPI20.HSV.APIen == TRUE && API20_BYPASS(handle, API20_HSV) == 0)
			str = MAX(str, 32);
		cfg[i].data[8] = cfg[i].data[0xb] = str;
		cfg[i].data[9] = cfg[i].data[0xa] = 0;
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = 0;
	if (API20_SHOW(handle, ENU_YCUVM10))
		ISP_VERBOSE("[%s] doAPI2.0(I3): SAT_YCUVM10(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_SAT, 0);
	return 0;
}

/* Gain that brings the highest value back to the full range; 0 when there is nothing left. */
static u16 obc_gain(u16 val)
{
	int rest = 0xfff - val;

	return rest ? (0xfff * 0x400 + rest - 1) / rest : 0;
}

static int IQ_API20_SET_OBC(iq_handle_t *handle)
{
	IQAPI20_OBC *api = &handle->IQAPI20.OBC;
	IQ_OBC_CFG *cfg = handle->iq_api20.OBC;
	OBC_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_OBC) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_OBC] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		cfg[i].data[2] = p->u16ValR;
		cfg[i].data[4] = p->u16ValGr;
		cfg[i].data[6] = p->u16ValGb;
		cfg[i].data[8] = p->u16ValB;
		U16_AT(&cfg[i], 0xa) = obc_gain(p->u16ValR);
		U16_AT(&cfg[i], 0xc) = obc_gain(p->u16ValGr);
		U16_AT(&cfg[i], 0xe) = obc_gain(p->u16ValGr);
		U16_AT(&cfg[i], 0x10) = obc_gain(p->u16ValB);
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = 1;
	if (API20_SHOW(handle, ENU_OBC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): OBC(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_OBC, 0);
	return 0;
}

static int IQ_API20_SET_FCOLOR(iq_handle_t *handle)
{
	IQAPI20_FCOLOR *api = &handle->IQAPI20.FCOLOR;
	IQ_FalseColor_CFG *cfg = handle->iq_api20.FCOLOR_0;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_FCOLOR) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_FCOLOR] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		cfg[i].data[6] = 7 - API20_PARA(api, i)->u8STR;
		cfg[i].data[0] = 1;
		cfg[i].data[2] = cfg[i].data[4] = 7;
	}
	if (API20_SHOW(handle, ENU_FalseColor))
		ISP_VERBOSE("[%s] doAPI2.0(I3): FCOLOR(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_FCOLOR, 0);
	return 0;
}

static int IQ_API20_SET_GE(iq_handle_t *handle)
{
	IQAPI20_CR *api = &handle->IQAPI20.CR;
	IQ_GE_CFG *cfg = handle->iq_api20.GE_0;
	IQ_ANTICT_CFG *cfg1 = handle->iq_api20.GE_1;
	CR_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_CR) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = cfg1[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_CR] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		cfg[i].data[2] = p->u8STR_L;
		U16_AT(&cfg[i], 4) = p->u16THR_L << 2;
		cfg[i].data[6] = p->u8STR_H;
		U16_AT(&cfg[i], 8) = p->u16THR_H << 2;
		cfg1[i].data[4] = 31 - p->u8STR_V2;
		cfg1[i].data[2] = p->u16THR_V2;
	}
	for (i = 0; i < IQ_NUM; i++) {
		cfg1[i].data[0] = api->V2En == TRUE;
		cfg[i].data[0] = api->V2En != TRUE;
		if (api->V2En != TRUE)
			U16_AT(&cfg[i], 0xa) = 0x3ff;
	}
	if (API20_SHOW(handle, ENU_GE))
		ISP_VERBOSE("[%s] doAPI2.0(I3): CR(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_CR, 0);
	return 0;
}

static int IQ_API20_SET_SpikeNR(iq_handle_t *handle)
{
	IQAPI20_NR_DeSpike *api = &handle->IQAPI20.NRDeSpike;
	IQ_SpikeNR_CFG *cfg = handle->iq_api20.SpikeNR;
	NR_DeSpike_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_NR_DeSpike) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_NR_DeSpike] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		cfg[i].data[2] = p->u8BlendRatio;
		cfg[i].data[4] = p->u8MEAN_STR;
		cfg[i].data[6] = p->u8NBR_STR;
		cfg[i].data[8] = p->u8CENCOR_STR;
		U16_AT(&cfg[i], 0xa) = p->u16CENCOR_THR;
		cfg[i].data[0xc] = p->u8MEAN_GAIN;
		cfg[i].data[0xe] = cfg[i].data[0x10] = p->u16NBR_THR;
		cfg[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_SpikeNR))
		ISP_VERBOSE("[%s] doAPI2.0(I3): SpikeNR(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_NR_DeSpike, 0);
	return 0;
}

/* No sharpening from YEE. */
static void yee_off(IQ_YEE_CFG *cfg)
{
	U16_AT(cfg, 0x14) = 0;
	U16_AT(cfg, 0x16) = 0;
	U16_AT(cfg, 0x10c) = 0;
	memset(&cfg->data[0x72], 0, 6);
	memset(&cfg->data[0x7e], 0, 6);
}

static int IQ_API20_SET_TwoDPK(iq_handle_t *handle)
{
	/* Filters used for edges and for textures. */
	static const u8 edge[12] = {1, 0, 0, 0, 1, 1};
	static const u8 texture[12] = {0, 1, 0, 0, 0, 0, 0, 1};
	IQAPI20_SHP *api = &handle->IQAPI20.SHP;
	IQ_TwoDPK_CFG *cfg = handle->iq_api20.TwoDPK;
	SHP_LOCAL_PARA *lp;
	SHP_PARA *p;
	u8 w;
	int i, k;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_SHP) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			U16_AT(&cfg[i], 0xa) = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_SHP] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		for (k = 0; k < 12; k++) {
			lp = k == 1 || k == 7 ? &p->TEXTURE : &p->EDGE;
			w = k == 1 || k == 7 ? texture[k] : edge[k];
			if (api->APImode == M_AUTO)
				cfg[i].data[0xba + k] = edge[k] + texture[k];
			U16_PTR(&cfg[i], 0x8a)[k] = w * (lp->u16GAIN + 8);
			cfg[i].data[0x5a + k] = w * lp->u8STR;
			cfg[i].data[0x72 + k] = w * lp->u8NOISE_THR;
			if (k < 8) {
				cfg[i].data[0x3a + k] = w * lp->u16OVER;
				cfg[i].data[0x4a + k] = w * lp->u16UNDER;
			}
		}
		U16_AT(&cfg[i], 0xa) = p->u16GAIN;
		cfg[i].data[0x16a] = p->u8NOISE_STR;
		cfg[i].data[0x168] = p->u8NOISE_THR;
		cfg[i].data[0x166] = MIN(p->u8NOISE_THR + 5, 15);
		memcpy(&cfg[i].data[0x142], p->u8GAIN_LUT, 16);
		memcpy(&cfg[i].data[0x102], p->u8GAIN_LUT, 16);
		memcpy(&cfg[i].data[0x122], p->u8GAIN_LUT, 16);
		if (api->APImode == M_AUTO) {
			cfg[i].data[0x184] = p->bLUMA_EN;
			U16_AT(&cfg[i], 0x188) = p->u16LUMA_BYPASS_THR;
			cfg[i].data[0x18a] = p->u8Luma_LUT_STR;
			memcpy(&cfg[i].data[0x18c], p->u8LUMA_LUT, 8);
		}
	}
	for (i = 0; i < IQ_NUM; i++) {
		cfg[i].data[0] = 1;
		if (handle->IQAPI20.SHP2.APIen != TRUE)
			yee_off(&handle->iq_api20.YEE[i]);
	}
	if (API20_SHOW(handle, ENU_TwoDPK))
		ISP_VERBOSE("[%s] doAPI2.0(I3): TwoDPK(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_SHP, 0);
	return 0;
}

/* The top bit is the sign of the gain. */
static u16 yee_gain(u8 gain)
{
	return gain & 0x80 ? (gain - 0x80) * 511 / 127 + 512 : gain * 511 / 127;
}

/* A table that the registers hold twice, 12 bytes apart. */
static void yee_lut(u8 *data, const u8 *lut)
{
	memcpy(data, lut, 6);
	memcpy(data + 12, lut, 6);
}

/* Bilinear weight between the centre (32) and the corner of the picture. */
static u8 yee_corner(int a, int b, int corner)
{
	int val = (a * a * 32 + 2 * a * b * 32 + b * b * corner) / 256 / 256;

	return CLAMP(val, 0, 32);
}

static int IQ_API20_SET_YEE(iq_handle_t *handle)
{
	IQAPI20_SHP2 *api = &handle->IQAPI20.SHP2;
	IQ_YEE_CFG *cfg = handle->iq_api20.YEE;
	SHP2_PARA *p;
	u8 corner, *data;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_SHP2) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			yee_off(&cfg[i]);
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_SHP2] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		data = cfg[i].data;
		U16_AT(&cfg[i], 0x14) = yee_gain(p->nTextureCtrl.u8OverShootGain);
		U16_AT(&cfg[i], 0x16) = yee_gain(p->nTextureCtrl.u8UnderShootGain);
		yee_lut(&data[0x2e], p->nTextureCtrl.u8CorLUT);
		yee_lut(&data[0x50], p->nTextureCtrl.u8SclLUT);
		yee_lut(&data[0x72], p->u8EdgeKillLUT);
		corner = MIN(p->u8CornerReduce, 32);
		data[0x96] = data[0x97] = 32;
		data[0x98] = yee_corner(214, 42, corner);
		data[0x99] = yee_corner(171, 85, corner);
		data[0x9a] = yee_corner(128, 128, corner);
		data[0x9b] = corner;
		data[8] = p->bDirEn == TRUE ? 3 : 15;
		data[6] = 0xff;
		U16_AT(&cfg[i], 0x18) = p->u16SharpnessUD;
		U16_AT(&cfg[i], 0x1a) = p->u16SharpnessD;
		data[0x10c] = p->nEdgeCtrl.u8OverShootGain;
		data[0x10e] = p->nEdgeCtrl.u8UnderShootGain;
		yee_lut(&data[0xd2], p->nEdgeCtrl.u8CorLUT);
		yee_lut(&data[0xf4], p->nEdgeCtrl.u8SclLUT);
		data[0] = data[2] = 1;
		if (handle->IQAPI20.SHP.APIen != TRUE)
			U16_AT(&handle->iq_api20.TwoDPK[i], 0xa) = 0;
	}
	if (API20_SHOW(handle, ENU_YEE))
		ISP_VERBOSE("[%s] doAPI2.0(I3): YEE(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_SHP2, 0);
	return 0;
}

static int IQ_API20_SET_ACK(iq_handle_t *handle)
{
	IQAPI20_CTG *api = &handle->IQAPI20.CTG;
	IQ_ACK_CFG *cfg = handle->iq_api20.ACK;
	int i, k, en;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_CTG) == 1) {
		for (i = 0; i < IQ_NUM; i++) {
			cfg[i].data[0] = 0;
			U16_AT(&cfg[i], 0x16) = 0;
		}
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_CTG] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		en = API20_PARA(api, i)->bEn == TRUE;
		cfg[i].data[0] = en;
		U16_AT(&cfg[i], 0x16) = en;
		if (en) {
			for (k = 0; k < 4; k++)
				U16_PTR(&cfg[i], 0x18)[k] = 0x200;
			U16_AT(&cfg[i], 0x20) = 0x3ff;
			U16_AT(&cfg[i], 0x22) = 0;
		}
	}
	if (API20_SHOW(handle, ENU_ACK))
		ISP_VERBOSE("[%s] doAPI2.0(I3): ACK(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_CTG, 0);
	return 0;
}

static int IQ_API20_SET_IHCICCIBC(iq_handle_t *handle)
{
	IQAPI20_CSA *api = &handle->IQAPI20.CSA;
	API20_IQ_CFG *cfg = &handle->iq_api20;
	u32 HueLut[IQ_NUM], SatLut[IQ_NUM], LumaLut[IQ_NUM];
	CSA_PARA *p;
	u16 sign;
	int i, k;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_CSA) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg->IHC[i].data[0] = cfg->ICC[i].data[0] = cfg->IBC[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg(__func__);
		return -1;
	}
	handle->iq_info3a.doAPI[API20_CSA] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		for (k = 0; k < IQ_NUM; k++) {
			HueLut[k] = 0x40;
			SatLut[k] = 0x10;
			LumaLut[k] = 0x20;
		}
		if (p->CSAmode == CSA_MOD_MANUAL) {
			memcpy(HueLut, p->u32HueLut, sizeof(HueLut));
			memcpy(SatLut, p->u32SatLut, sizeof(SatLut));
			memcpy(LumaLut, p->u32LumaLut, sizeof(LumaLut));
		} else {
			LutGen_HueLut(HueLut, p->CSAmode, p->u32GainHue);
			LutGen_HueLut(SatLut, p->CSAmode, p->u32GainSat);
			LutGen_HueLut(LumaLut, p->CSAmode, p->u32GainLuma);
		}
		sign = 0;
		for (k = 0; k < IQ_NUM; k++) {
			U16_PTR(&cfg->IHC[i], 4)[k] = HueLut[k] < 0x40 ? 0x3f - HueLut[k] : HueLut[k];
			if (SatLut[k] < 0x10) {
				sign |= 1 << k;
				cfg->ICC[i].data[0xc + k] = 0xf - SatLut[k];
			} else {
				cfg->ICC[i].data[0xc + k] = SatLut[k] - 0x10;
			}
			cfg->IBC[i].data[6 + k] = LumaLut[k];
		}
		U16_AT(&cfg->ICC[i], 6) = sign;
	}
	for (i = 0; i < IQ_NUM; i++) {
		cfg->IHC[i].data[0] = 1;
		cfg->IHC[i].data[0x24] = 0;
		cfg->ICC[i].data[0] = 1;
		cfg->ICC[i].data[2] = 0;
		U16_AT(&cfg->ICC[i], 0x92) = 0;
		cfg->ICC[i].data[0xa] = 0x1f;
		cfg->IBC[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_IHC) || API20_SHOW(handle, ENU_ICC) || API20_SHOW(handle, ENU_IBC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): IHC/ICC/IBC(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_CSA, 0);
	return 0;
}

static int IQ_API20_SET_RGBIR(iq_handle_t *handle)
{
	IQAPI20_RGBIR *api = &handle->IQAPI20.RGBIR;
	IQ_RGBIR_CFG *cfg = handle->iq_api20.RGBIR;
	RGBIR_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_RGBIR) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_RGBIR] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		cfg[i].data[2] = p->u8IrPosType;
		cfg[i].data[6] = p->bRemovelEn;
		memcpy(&cfg[i].data[0x16], p->Ratio_R, 12);
		memcpy(&cfg[i].data[0x22], p->Ratio_G, 12);
		memcpy(&cfg[i].data[0x2e], p->Ratio_B, 12);
	}
	for (i = 0; i < IQ_NUM; i++)
		cfg[i].data[0] = 1;
	if (API20_SHOW(handle, ENU_RGBIR))
		ISP_VERBOSE("[%s] doAPI2.0(I3): RGBIR!!\n", __func__);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_RGBIR, 0);
	return 0;
}

static int IQ_API20_SET_BDNR(iq_handle_t *handle)
{
	IQAPI20_BDNR *api = &handle->IQAPI20.BDNR;
	IQ_BDNR_CFG *cfg = handle->iq_api20.BDNR;
	BDNR_PARA *p;
	int i;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_BDNR) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_BDNR] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		cfg[i].data[0xa] = p->u8DNR_Gain & 3;
		cfg[i].data[8] = (p->u8DNR_Gain >> 2) + 1;
		memcpy(&cfg[i].data[0xe], p->u8DNR_TBL_Y, 16);
		memcpy(&cfg[i].data[0x4e], p->u8DNR_TBL_Luma, 8);
		cfg[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_DPC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): BDNR(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_BDNR, 0);
	return 0;
}

static int IQ_API20_SET_HDR16to12(iq_handle_t *handle)
{
	/* Gains for the strengths 0, 25, 50, 75 and 100. */
	static const u16 tbl[5][21] = {
		{4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 3584, 1911, 988, 502, 337, 255},
		{4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 3781, 3352, 1866, 988, 502, 337, 255},
		{4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 3734, 3150, 1801, 963, 502, 337, 255},
		{4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 3657, 2905, 1726, 934, 497, 337, 255},
		{4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 3657, 2625, 1614, 893, 485, 333, 255},
	};
	IQAPI20_HDR16to12 *api = &handle->IQAPI20.HDR16to12;
	IQ_HDR16to12_CFG *cfg = handle->iq_api20.HDR16to12;
	HDR16to12_PARA *p;
	int i, k, a, b, rem;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_HDR16to12) == 1) {
		for (i = 0; i < IQ_NUM; i++)
			cfg[i].data[0] = 0;
		return 0;
	}
	if (api->APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_HDR16to12] = 1;
	for (i = 0; i < IQ_NUM; i++) {
		p = API20_PARA(api, i);
		U16_AT(&cfg[i], 0xa) = p->u16R_OFST;
		U16_AT(&cfg[i], 0xc) = p->u16G_OFST;
		U16_AT(&cfg[i], 0xe) = p->u16B_OFST;
		a = MIN(p->u16STR / 26, 4);
		b = MIN(a + 1, 4);
		rem = p->u16STR - 25 * a;
		for (k = 0; k < 21; k++)
			U16_PTR(&cfg[i], 0x10)[k] = tbl[a][k] + rem * (tbl[b][k] - tbl[a][k]) / 25;
		cfg[i].data[0] = 1;
	}
	if (API20_SHOW(handle, ENU_DPC))
		ISP_VERBOSE("[%s] doAPI2.0(I3): HDR16to12(mod: %d)!!\n", __func__, api->APImode);
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_HDR16to12, 0);
	return 0;
}

/* Colour matrix of the application, given for YUV, as an RGB to YUV matrix. */
static int IQ_API20_SET_COLORTRANS(iq_handle_t *handle)
{
	static const int Y2R[3][3] = {{256, 0, 359}, {256, -88, -183}, {256, 453, 0}};
	COLORTRANS_PARA *p = &handle->IQAPI20.COLORTRANS.paraAPI_M.paraAPI;
	IQ_COLORTRANS_CFG *cfg = &handle->iq_api20.COLORTRANS;
	int R2Y[3][3], sum;
	int i, j, k;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	if (API20_BYPASS(handle, API20_COLORTRANS) == 1) {
		cfg->data[0] = cfg->data[2] = 0;
		return 0;
	}
	if (handle->IQAPI20.COLORTRANS.APIen != TRUE)
		return 0;
	if (handle->iq_info3a.IQ_ApiMode == IQ_API_10) {
		api20_mode_msg2();
		return -1;
	}
	handle->iq_info3a.doAPI[API20_COLORTRANS] = 1;
	for (i = 0; i < 9; i++)
		R2Y[i / 3][i % 3] = twos_complement_to_inter_1ff(p->u16Matrix[i]);
	U16_AT(cfg, 0x16) = p->u16Y_OFST;
	U16_AT(cfg, 0x18) = p->u16U_OFST;
	U16_AT(cfg, 0x1a) = p->u16V_OFST;
	for (i = 0; i < 3; i++) {
		for (j = 0; j < 3; j++) {
			sum = 0;
			for (k = 0; k < 3; k++)
				sum += (int)roundRSl(Y2R[k][j] * R2Y[i][k], 8);
			U16_PTR(cfg, 4)[i * 3 + j] = interto_twos_complement(sum);
		}
	}
	cfg->data[0] = cfg->data[2] = 1;
	if (API20_PARA_SHOW(handle))
		api20_print(handle, API20_COLORTRANS, 0);
	return 0;
}

/* Settings of the first interface that this chip does not have. */
#define NOT_SUPPORTED(name, ...) \
static int name(iq_handle_t *handle, __VA_ARGS__) \
{ \
	return -1; \
}

static int iq_app_get_obc_calib(iq_handle_t *handle, u16 *obc)
{
	OBC_PARA *p = &handle->IQAPI20.OBC.paraAPI_M.paraAPI;

	obc[0] = p->u16ValR;
	obc[1] = p->u16ValGr;
	obc[2] = p->u16ValGb;
	obc[3] = p->u16ValB;
	return 0;
}

NOT_SUPPORTED(iq_app_get_Linearity_lut, u16 *lutR, u16 *lutG, u16 *lutB)
NOT_SUPPORTED(iq_app_set_UVmatrix, u32 *uvcm, u32 *uvofs)
NOT_SUPPORTED(iq_app_get_UVmatrix, u32 *uvcm, u32 *uvofs)
NOT_SUPPORTED(iq_app_set_UVeffect, u16 val_u, u16 val_v)
NOT_SUPPORTED(iq_app_get_UVeffect, u16 *val_u, u16 *val_v)
NOT_SUPPORTED(iq_app_set_obc, int user_level)
NOT_SUPPORTED(iq_app_get_obc, int *user_level)
NOT_SUPPORTED(iq_app_set_dynamicDP, int user_level)
NOT_SUPPORTED(iq_app_get_dynamicDP, int *user_level)
NOT_SUPPORTED(iq_app_set_crosstalk, int user_level)
NOT_SUPPORTED(iq_app_get_crosstalk, int *user_level)
NOT_SUPPORTED(iq_app_set_falsecolor, int user_level)
NOT_SUPPORTED(iq_app_get_falsecolor, int *user_level)
NOT_SUPPORTED(iq_app_set_nr3d, int user_level)
NOT_SUPPORTED(iq_app_get_nr3d, int *user_level)
NOT_SUPPORTED(iq_app_set_RGBmatrix, u16 *ccm)
NOT_SUPPORTED(iq_app_get_RGBmatrix, u16 *ccm)
NOT_SUPPORTED(iq_app_set_saturation, int user_level)
NOT_SUPPORTED(iq_app_get_saturation, int *user_level)
NOT_SUPPORTED(iq_app_set_ColorTone, int *user_level)
NOT_SUPPORTED(iq_app_get_ColorTone, int *user_level)
NOT_SUPPORTED(iq_app_set_sharpness, int *user_level)
NOT_SUPPORTED(iq_app_get_sharpness, int *user_level)
NOT_SUPPORTED(iq_app_set_nr2d, u16 *user_level)
NOT_SUPPORTED(iq_app_get_nr2d, u16 *nr_lev)
NOT_SUPPORTED(iq_app_set_csa, u32 *user_huesel, u16 *user_level)
NOT_SUPPORTED(iq_app_get_csa, u32 *csa_huesel, u16 *csa_lev)
NOT_SUPPORTED(iq_app_set_brightness, int user_level)
NOT_SUPPORTED(iq_app_get_brightness, int *user_level)
NOT_SUPPORTED(iq_app_set_gamma, int user_level)
NOT_SUPPORTED(iq_app_get_gamma, int *user_level)
NOT_SUPPORTED(iq_app_set_gamma_lut, u16 *lutR, u16 *lutG, u16 *lutB)
NOT_SUPPORTED(iq_app_get_gamma_lut, u16 *lutR, u16 *lutG, u16 *lutB)
NOT_SUPPORTED(iq_app_set_lightness, int user_level)
NOT_SUPPORTED(iq_app_get_lightness, int *user_level)
NOT_SUPPORTED(iq_app_set_contrast, int user_level)
NOT_SUPPORTED(iq_app_get_contrast, int *user_level)

static int iq_app_set_denoise(iq_handle_t *handle, int user_level)
{
	return 0;
}

static int iq_app_set_defog(iq_handle_t *handle, u8 enable, u32 mode, u16 manual_level, u16 auto_level)
{
	stuWDRIF_DefogAPI *api = &handle->user_iq.defog_api;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	api->enable = enable;
	api->mode = mode;
	api->auto_level = auto_level;
	api->manual_level = manual_level;
	handle->feature_iq.wdr.if_defog_setapi(&handle->feature_iq, *api);
	return 0;
}

static int iq_app_get_defog(iq_handle_t *handle, u8 *enable, u32 *mode, u16 *manual_level, u16 *auto_level)
{
	stuWDRIF_DefogAPI *api = &handle->user_iq.defog_api;

	handle->feature_iq.wdr.if_defog_getapi(&handle->feature_iq, api);
	*enable = api->enable;
	*mode = api->mode;
	*auto_level = api->auto_level;
	*manual_level = api->manual_level;
	return 0;
}

static int iq_app_set_drc(iq_handle_t *handle, MS_U8 enable, MS_U32 white_level, MS_U32 black_level, MS_U32 asym,
			  MS_U32 bright_enhance, MS_U32 mode, MS_U32 manual_level, MS_U32 auto_level)
{
	stuWDRIF_DrcAPI *api = &handle->user_iq.drc_api;

	if (handle->iq_op == IQ_OP_STOP)
		return -1;
	api->bEnable = enable;
	api->u32WhiteLevel = white_level;
	api->u32BlackLevel = black_level;
	api->u32Asymmetry = asym;
	api->u32BrigntEnhance = bright_enhance;
	api->eMode = mode;
	api->u32AutoLevel = auto_level;
	api->u32ManualLevel = manual_level;
	handle->feature_iq.wdr.if_drc_setapi(&handle->feature_iq, *api);
	return 0;
}

static int iq_app_get_drc(iq_handle_t *handle, MS_U8 *enable, MS_U32 *white_level, MS_U32 *black_level, MS_U32 *asym,
			  MS_U32 *bright_enhance, MS_U32 *mode, MS_U32 *manual_level, MS_U32 *auto_level)
{
	stuWDRIF_DrcAPI *api = &handle->user_iq.drc_api;

	handle->feature_iq.wdr.if_drc_getapi(&handle->feature_iq, api);
	*enable = api->bEnable;
	*white_level = api->u32WhiteLevel;
	*black_level = api->u32BlackLevel;
	*asym = api->u32Asymmetry;
	*bright_enhance = api->u32BrigntEnhance;
	*mode = api->eMode;
	*manual_level = api->u32ManualLevel;
	*auto_level = api->u32AutoLevel;
	return 0;
}

static int iq_app_set_alsc(iq_handle_t *handle, MS_U8 enable, MS_U16 *tbl_r, MS_U16 *tbl_g, MS_U16 *tbl_b)
{
	IQ_ALSC_CFG *cfg = handle->iq.IQ_ALSC;
	int i;

	for (i = 0; i < 3; i++) {
		U16_AT(&cfg[i], 0) = enable;
		memcpy(&cfg[i].data[ALSC_R], tbl_r, ALSC_SIZE);
		memcpy(&cfg[i].data[ALSC_G], tbl_g, ALSC_SIZE);
		memcpy(&cfg[i].data[ALSC_B], tbl_b, ALSC_SIZE);
	}
	handle->iq_info3a.iq_api_forceML = 1;
	return 0;
}

static int iq_app_get_alsc(iq_handle_t *handle, MS_U8 *enable, MS_U16 *tbl_r, MS_U16 *tbl_g, MS_U16 *tbl_b)
{
	IQ_ALSC_CFG *cfg = handle->iq.IQ_ALSC;

	*enable = U16_AT(cfg, 0);
	memcpy(tbl_r, &cfg->data[ALSC_R], ALSC_SIZE);
	memcpy(tbl_g, &cfg->data[ALSC_G], ALSC_SIZE);
	memcpy(tbl_b, &cfg->data[ALSC_B], ALSC_SIZE);
	return 0;
}

static int iq_app_set_paramode(iq_handle_t *handle, IQ_PARA_MODE paraMod)
{
	if (handle->iq_op == IQ_OP_STOP || handle->sensor->isp_type != CAMSENSOR_ISP_EXT)
		return -1;
	if (handle->uIQPPShowAPI == 1)
		ISP_VERBOSE("[%s] iq_app_set_paramode(%d)!!\n", __func__, paraMod);
	handle->pIQ_SetParaMode(handle, paraMod);
	return 0;
}

static int iq_app_get_paramode(iq_handle_t *handle, u32 *paraMod)
{
	*paraMod = handle->iq_info3a.IQ_ParaMode;
	return 0;
}

/* An API that is switched on, by itself or by the settings it depends on. */
static u8 api20_enabled(iq_handle_t *handle, u32 api)
{
	IQAPI20_t *iq20 = &handle->IQAPI20;

	switch (api) {
	case API20_FPN: return iq20->FPN.APIen;
	case API20_NR_BAYER: return iq20->NRBayer.APIen;
	case API20_CCM: return iq20->CCM.APIen;
	case API20_SAT: return iq20->SAT.APIen;
	case API20_OBC: return iq20->OBC.APIen;
	case API20_FCOLOR: return iq20->FCOLOR.APIen;
	case API20_FCOLOR2: return iq20->FCOLOR2.APIen;
	case API20_CR: return iq20->CR.APIen;
	case API20_NR_DeSpike: return iq20->NRDeSpike.APIen;
	case API20_SHP: return iq20->SHP.APIen;
	case API20_SHP2: return iq20->SHP2.APIen;
	case API20_NR_3D: return iq20->NR3D.APIen;
	case API20_BRI: return iq20->BRI.APIen;
	case API20_LIG: return iq20->LIG.APIen;
	case API20_CST: return iq20->CST.APIen;
	case API20_GMA:
		if (iq20->BRI.APIen != FALSE || iq20->LIG.APIen != FALSE || iq20->CST.APIen != FALSE)
			return TRUE;
		return iq20->GMA.APIen;
	case API20_CTG: return iq20->CTG.APIen;
	case API20_CSA: return iq20->CSA.APIen;
	case API20_NR_NLM: return iq20->NRNlm.APIen;
	case API20_DPC: return iq20->DPC.APIen;
	case API20_HSV:
		return iq20->CCM.APIen != FALSE || iq20->SAT.APIen != FALSE;
	case API20_WDR_LOC: return iq20->WDR_LOC.APIen;
	case API20_RGBIR: return iq20->RGBIR.APIen;
	case API20_YUVGMA: return iq20->YUVGMA.APIen;
	case API20_BDNR: return iq20->BDNR.APIen;
	case API20_HDR16to12: return iq20->HDR16to12.APIen;
	case API20_COLORTRANS: return iq20->COLORTRANS.APIen;
	case API20_CCM2: return iq20->CCM2.APIen;
	case API20_HSV2: return iq20->HSV2.APIen;
	}
	return FALSE;
}

/* APIs that write the registers of a block; 0xff ends the list. */
static const u8 blk_api[ENU_ITP][4] = {
	[0 ... ENU_ITP - 1] = {0xff, 0xff, 0xff, 0xff},
	[ENU_FPN] = {API20_FPN, 0xff, 0xff, 0xff},
	[ENU_DPC] = {API20_DPC, 0xff, 0xff, 0xff},
	[ENU_GE] = {API20_CR, 0xff, 0xff, 0xff},
	[ENU_ANTICT] = {API20_CR, 0xff, 0xff, 0xff},
	[ENU_RGBIR] = {API20_RGBIR, 0xff, 0xff, 0xff},
	[ENU_OBC] = {API20_OBC, 0xff, 0xff, 0xff},
	[ENU_BDNR] = {API20_BDNR, 0xff, 0xff, 0xff},
	[ENU_SpikeNR] = {API20_NR_DeSpike, 0xff, 0xff, 0xff},
	[ENU_BSNR] = {API20_NR_BAYER, 0xff, 0xff, 0xff},
	[ENU_FalseColor] = {API20_FCOLOR, 0xff, 0xff, 0xff},
	[ENU_MCNR] = {API20_NR_3D, 0xff, 0xff, 0xff},
	[ENU_NLM] = {API20_NR_NLM, 0xff, 0xff, 0xff},
	[ENU_CCM] = {API20_CCM, API20_CCM2, 0xff, 0xff},
	[ENU_HSV] = {API20_HSV, API20_HSV2, 0xff, 0xff},
	[ENU_GAMA_C2A_SC] = {API20_GMA, API20_BRI, API20_LIG, API20_CST},
	[ENU_R2Y] = {API20_SAT, 0xff, 0xff, 0xff},
	[ENU_TwoDPK] = {API20_SHP, 0xff, 0xff, 0xff},
	[ENU_IHC] = {API20_CSA, 0xff, 0xff, 0xff},
	[ENU_ICC] = {API20_CSA, 0xff, 0xff, 0xff},
	[ENU_IBC] = {API20_CSA, 0xff, 0xff, 0xff},
	[ENU_ACK] = {API20_CTG, 0xff, 0xff, 0xff},
	[ENU_YEE] = {API20_SHP2, 0xff, 0xff, 0xff},
	[ENU_ACLUT] = {API20_SHP2, API20_SHP, API20_NR_3D, 0xff},
	[ENU_WDR_LOC] = {API20_WDR_LOC, 0xff, 0xff, 0xff},
	[ENU_ADJUV] = {API20_FCOLOR2, API20_SAT, 0xff, 0xff},
	[ENU_YUVGAMA] = {API20_YUVGMA, 0xff, 0xff, 0xff},
	[ENU_YCUVM10] = {API20_SAT, 0xff, 0xff, 0xff},
	[ENU_COLORTRANS] = {API20_COLORTRANS, 0xff, 0xff, 0xff},
	[ENU_HDR16to12] = {API20_HDR16to12, 0xff, 0xff, 0xff},
};

/* Lets the API write a register block; 0 when none of its APIs is on. */
static int pIQ_doAPI20_CHK(iq_handle_t *handle, u32 blk_ind)
{
	u8 blk = blk_ind;
	int i, ret = 0, any = 0;
	u32 api, en;

	for (i = 0; i < 4; i++) {
		api = blk < ENU_ITP ? blk_api[blk][i] : 0xff;
		if (api == 0xff)
			continue;
		en = api20_enabled(handle, api);
		if (api == handle->uIQapi_reset || handle->uIQapi_reset == 32)
			en = FALSE;
		handle->iq_info3a.doAPI[api] = en;
		ret = 0;
		if (en == TRUE || API20_BYPASS(handle, api) == 1) {
			handle->pIQ_OMXParaSetSwitch(handle, 7, api, FALSE);
			ret = 1;
		}
		if ((api >= API20_BRI && api <= API20_GMA) || api == API20_SAT || api == API20_FCOLOR2 ||
		    (api >= API20_SHP && api <= API20_NR_3D) || api == API20_CCM || api == API20_CCM2 ||
		    api == API20_HSV || api == API20_HSV2)
			any |= ret;
		/* The four gamma settings are written together. */
		if (blk_ind == ENU_GAMA_C2A_SC)
			break;
	}
	return any ? 1 : ret;
}

static int iq_app_set_scene_mode(iq_handle_t *handle, u8 mode)
{
	if (handle->iq_op == IQ_OP_TUN || handle->iq_op == IQ_OP_STOP || mode >= 6)
		return -1;
	handle->user_iq.scene_mode = mode;
	return 0;
}

static void iq_app_switch_setting(iq_handle_t *handle, MSTAR_IQ *iq)
{
	if (handle->iq_op != IQ_OP_STOP)
		memcpy(&handle->iq, iq, sizeof(handle->iq));
}

static void iq_set_lsc(iq_handle_t *handle, u8 mode)
{
}

static int iq_app_set_image_effect(iq_handle_t *handle, u32 effect, u8 camera_state, u16 centx, u16 centy, u16 win_size)
{
	return 0;
}

int iq_set_mode(iq_handle_t *handle, int en)
{
	handle->iq_op = en == 1 ? IQ_OP_RUN : IQ_OP_STOP;
	return 0;
}

static void day_night_set_RGBIR(iq_handle_t *handle, u8 ind, u8 blk)
{
	if (handle->IQAPI20.RGBIR.APIen == TRUE)
		IQ_Set_RGBIR_CFG(handle, handle->iq_api20.RGBIR[0], ind, blk, 3);
	else
		IQ_Set_RGBIR_CFG(handle, handle->iq_sub.IQ_RGBIR, ind, blk, 0);
}

static void day_night_set_OBC(iq_handle_t *handle, u8 ind, u8 blk)
{
	if (handle->IQAPI20.OBC.APIen == TRUE)
		IQ_Set_OBC_CFG(handle, handle->iq_api20.OBC[0], ind, blk, 3);
	else
		IQ_Set_OBC_CFG(handle, handle->iq_sub.IQ_OBC, ind, blk, 0);
}

static void day_night_set_gray(iq_handle_t *handle, bool en)
{
	handle->iq_info3a.doAPI[API20_CTG] = 1;
	handle->IQAPI20.CTG.APIen = en;
	handle->IQAPI20.CTG.APImode = M_MANUAL;
	handle->IQAPI20.CTG.paraAPI_M.paraAPI.bEn = en;
	handle->IQAPI20.APITrigger.APICHK[API20_CTG] = 1;
}

/* Colour picture by day, grey picture with infrared light by night. */
static void iq_AutoDayNightSwitch(iq_handle_t *handle)
{
	static int DelayCountD2N, DelayCountN2D, DelayCountAWB;
	static bool bCompleteN2D, bCompleteD2N, bCurrentStatus;
	u32 ind = handle->iq_info3a.iq_ind_now;
	u8 blk_obc = handle->iq_info3a.BlockTbl[ind].OBC;
	u8 blk_rgbir = handle->iq_info3a.BlockTbl[ind].RGBIR;
	int idx = AlgoMgr_GetDayNightSwitchIndex();
	int bv = AlgoMgr_GetBV();
	int show = property_get_int("iq.debug.AutoDayNight_Info", 0);

	if (show)
		ISP_VERBOSE("AutoDayNightSwitchIdx = %d, CurBV = %d, BV Stable = %d\n", idx, bv,
			    handle->u2AutoDayNightSwitch_BV_Stable);

	if ((idx <= handle->i4AutoDayNightSwitch_AWB_ref_Thrd &&
	     bv > handle->i4AutoDayNightSwitch_BV_Thrd + handle->u2AutoDayNightSwitch_BV_Stable) || bCompleteN2D) {
		DelayCountD2N = 0;
		if (bCurrentStatus == FALSE)
			return;
		DelayCountN2D++;
		if (DelayCountN2D > handle->u2AutoDayNightSwitch_Count_Stable || bCompleteN2D) {
			bCompleteN2D = TRUE;
			DelayCountN2D = 0;
			DelayCountAWB++;
			handle->pIQ_SetParaMode(handle, IQ_PMOD_NOR);
			day_night_set_RGBIR(handle, ind, blk_rgbir);
			day_night_set_OBC(handle, ind, blk_obc);
			AlgoMgr_SetAEScene(1);
			AlgoMgr_SetAWBApiMode(0);
			if (show)
				ISP_VERBOSE("Switch AWB to Auto \n");
			if (DelayCountAWB > 3) {
				day_night_set_gray(handle, FALSE);
				if (show)
					ISP_VERBOSE("Switch Gray to Color \n");
				bCompleteN2D = FALSE;
				bCurrentStatus = FALSE;
				DelayCountAWB = 0;
			}
		}
	}

	if (bv <= handle->i4AutoDayNightSwitch_BV_Thrd || bCompleteD2N) {
		DelayCountN2D = 0;
		if (bCurrentStatus == TRUE)
			return;
		DelayCountD2N++;
		if (DelayCountD2N > handle->u2AutoDayNightSwitch_Count_Stable || bCompleteD2N) {
			day_night_set_gray(handle, TRUE);
			bCompleteD2N = TRUE;
			DelayCountD2N = 0;
			DelayCountAWB++;
			if (show)
				ISP_VERBOSE("Switch Color to Gray \n");
			if (DelayCountAWB > 3) {
				handle->pIQ_SetParaMode(handle, IQ_PMOD_NIG);
				day_night_set_OBC(handle, ind, blk_obc);
				day_night_set_RGBIR(handle, ind, blk_rgbir);
				AlgoMgr_SetAEScene(7);
				AlgoMgr_SetAWBApiMode(1);
				if (show)
					ISP_VERBOSE("Switch AWB to Manual \n");
				bCurrentStatus = TRUE;
				bCompleteD2N = FALSE;
				DelayCountAWB = 0;
			}
		}
	}
}

/* Work of each frame before the registers are written. */
static void iq_auto_do_calc(iq_handle_t *handle)
{
	static int do_calc_frame;
	FEATURE_IQ *feature = &handle->feature_iq;
	u32 ind = handle->iq_info3a.iq_ind_now;

	do_calc_frame++;
	if (do_calc_frame % 90 == 0) {
		DLC_GetHistogram(handle, &handle->wdr_para);
		feature->wdr.if_curve_gen(feature, &handle->wdr_para);
	}
	if (do_calc_frame % 3 == 0)
		feature->wdr.if_curve_smooth(feature, &handle->wdr_para);
	if (handle->IQAPI20.WDR_LOC.APIen == TRUE)
		IQ_Set_WDR_LOC_CFG(handle, handle->iq_api20.WDR_LOC[0], ind, handle->iq_info3a.BlockTbl[ind].WDR_LOC, 3);
	else if (handle->iq_sub.IQ_WDR_LOC.data[0x2a])
		IQ_Set_WDR_LOC_CFG(handle, handle->iq_sub.IQ_WDR_LOC, ind, handle->iq_info3a.BlockTbl[ind].WDR_LOC, 0);
	if (do_calc_frame % 5 == 0 && handle->bAutoDayNightSwitch != FALSE)
		iq_AutoDayNightSwitch(handle);
}

static void iq_setprop_FixISO(iq_handle_t *handle)
{
	u8 fix = property_get_int("iq.debug.isofix", 0);
	u8 isoind = property_get_int("iq.debug.isoind", 16);
	u8 old;

	if (fix == 1) {
		if (handle->iq_info3a.ForceISO == 0) {
			old = AlgoMgr_GetIQIsoInd();
			if (isoind > 15)
				isoind = handle->iq_info3a.iq_ind_now;
			AlgoMgr_SetIQIsoInd(isoind);
			ISP_VERBOSE("[%s] set ind %d-->%d\n", __func__, old, isoind);
		}
	} else if (fix == 0 && handle->iq_info3a.ForceISO == 1) {
		AlgoMgr_SetIQIsoInd(11);
	}
}

static u8 iq_setprop_TriggerIQ(iq_handle_t *handle)
{
	static int triggered;
	u8 trigger = property_get_int("iq.debug.iq_trigger", 0);
	ALGOIQ IQSET1 = {0, 0};

	if (trigger == 1) {
		if (triggered)
			return 0;
		ISP_VERBOSE("[%s] IQTrigger(%d,%d)!! (mod: %d, ip: %d)\n", __func__, trigger, handle->iq_info3a.ForceTrig, IQSET1.mod, IQSET1.ip_ind);
		IQSET1.mod = property_get_int("iq.debug.iq_trigmod", 0);
		IQSET1.ip_ind = handle->uIQPPdo_BlkId;
		AlgoMgr_PQTOOL_IQTrigger(IQSET1);
		triggered = 1;
		return 1;
	}
	if (trigger == 0 && triggered == 1) {
		ISP_VERBOSE("[%s] IQTriggerOFF(%d,%d)!! (mod: %d, ip: %d)\n", __func__, trigger, handle->iq_info3a.ForceTrig, IQSET1.mod, IQSET1.ip_ind);
		IQSET1.ip_ind = ENU_BLKMAX;
		IQSET1.mod = IQ_PA_MAX;
		AlgoMgr_PQTOOL_IQTrigger(IQSET1);
		triggered = 0;
	}
	return 0;
}

static void iq_setprop_ApiReset(void)
{
	u8 reset = property_get_int("iq.debug.apireset", 0);

	if (reset < 32) {
		AlgoMgr_IQApiReset(reset);
		ISP_VERBOSE("[%s] set API Reset: %d\n", __func__, reset);
	} else {
		AlgoMgr_IQApiReset(0);
	}
}

/* Has the prepared registers written at the next frame. */
static void IQ_MenuLoadApply(iq_handle_t *handle)
{
	if (property_get_int("iq.debug.skipml", 0) == 1)
		return;
	handle->isp->pHal_MLoadApply(handle->isp);
	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s] IQ_MenuLoadApply!!!!\n", __func__);
}

/* Mode of a forced trigger counts, except for a single block. */
static u32 iq_op_mode(iq_handle_t *handle)
{
	IQ_AAA_INFO *info = &handle->iq_info3a;

	if (info->ForceTrig == 0 || (info->ForceTrig == 1 && info->ForceTrigMod == 2))
		return info->IQ_OpMode;
	return 1;
}

static void iq_check_temperature(iq_handle_t *handle, u8 *iq_doEffect)
{
	IQ_AAA_INFO *info = &handle->iq_info3a;
	u32 diff;
	int i;

	handle->scl->pHal_IQ_Get_SensorTemp(handle->scl, (int *)&info->temp_now);
	for (i = 0; i < 9; i++)
		if (info->temp_now <= handle->iq.IQ2_TEMPTURE[i].u8Tempture)
			break;
	info->temp_ind_now = i;
	diff = info->temp_now > info->temp_pre ? info->temp_now - info->temp_pre : info->temp_pre - info->temp_now;
	if (diff > 5) {
		handle->pIQ_ParamSetSwitch(handle, 5, 0, iq_doEffect, FALSE);
		info->temp_ind_pre = info->temp_ind_now;
		info->temp_pre = info->temp_now;
	}
}

static void iq_print_motion(iq_handle_t *handle)
{
	AlgoMV pVector[25];
	u32 i, j;

	ISP_DBG("cur idx = %d\n", handle->iq.present_ind);
	AlgoMgr_GetMV(pVector);
	ISP_DBG("XVect, XConf = \n");
	for (i = 0; i < handle->motion_grid_num; i++) {
		for (j = 0; j < handle->motion_grid_num; j++)
			ISP_DBG("%04d, ", (int)pVector[i * handle->motion_grid_num + j].i4XVector);
		ISP_DBG("|| ");
		for (j = 0; j < handle->motion_grid_num; j++)
			ISP_DBG("%04d, ", (int)pVector[i * handle->motion_grid_num + j].u4XConf);
		ISP_DBG("\n");
	}
	ISP_DBG("YVect, YConf = \n");
	for (i = 0; i < handle->motion_grid_num; i++) {
		for (j = 0; j < handle->motion_grid_num; j++)
			ISP_DBG("%04d, ", (int)pVector[i * handle->motion_grid_num + j].i4YVector);
		ISP_DBG("|| ");
		for (j = 0; j < handle->motion_grid_num; j++)
			ISP_DBG("%04d, ", (int)pVector[i * handle->motion_grid_num + j].u4YConf);
		ISP_DBG("\n");
	}
	ISP_DBG("\n\n");
}

static int pIQ_Trigger_APIIQ(iq_handle_t *handle);

/* Writes, once per frame, the registers that have to change. */
static void iq_auto_sync(iq_handle_t *handle)
{
	static int iq_skip_frame, iq_debug_frame, iq_auto_frame;
	IQ_AAA_INFO *info = &handle->iq_info3a;
	u8 iq_doEffect[ENU_BLKMAX] = {0};
	u8 setprop, trigger;
	u32 i, mod;
	int ret, temp;

	if (handle->iq_op == IQ_OP_STOP || handle->iq_op == IQ_OP_TUN)
		return;

	handle->uIQPPen_PROP = handle->uIQDbgLev == 1;
	handle->uIQPPdo_BlkId_PROP = property_get_int("iq.debug.blkid", ENU_BLKMAX);
	handle->uIQPPara_lev_PROP = property_get_int("iq.debug.paralev", 0);
	handle->uIQPPen = handle->uIQPPen_PROP == 1 || handle->uIQPPen_CFG == 1;
	handle->uIQPPdo_BlkId = handle->uIQPPdo_BlkId_PROP;
	handle->uIQPPara_lev = handle->uIQPPara_lev_PROP;
	handle->uIQPPShowAPI = property_get_int("iq.debug.apishow", 0);
	handle->uIQapi_reset = property_get_int("iq.debug.apireset", 0);
	handle->uAutoIQ = property_get_int("iq.debug.autoiq", 1);
	handle->uTblScale = property_get_int("iq.debug.tblscal", 16);
	handle->uinter = CLAMP(property_get_int("iq.debug.inter", 1), 0, 6);
	if (handle->uinter_api != 1)
		handle->uinter = handle->uinter_api;
	if (property_get_int("iq.debug.iq_enable", 1) == 0)
		return;

	setprop = property_get_int("iq.debug.setpropen", 0);
	if (setprop == 1) {
		iq_setprop_FixISO(handle);
		trigger = iq_setprop_TriggerIQ(handle);
	} else {
		trigger = info->ForceTrig;
	}

	if (handle->iq.IQ2_TEMPTURE[0].bEnable == TRUE)
		iq_check_temperature(handle, iq_doEffect);

	for (i = 0; i < 32; i++) {
		if (handle->IQAPI20.APITrigger.APICHK[i] != 1)
			continue;
		info->doAPI[i] = api20_enabled(handle, i);
		if (i == handle->uIQapi_reset || handle->uIQapi_reset == 32)
			info->doAPI[i] = FALSE;
		info->APITrigger = 1;
	}

	mod = handle->feature_iq.wdr.WDR_stable == 0 || handle->motion_state != handle->motion_state_pre ? 4 : 0;
	if (info->iq_api_forceML == 1) {
		mod = 6;
	} else if (trigger == 1) {
		mod = info->ForceTrigMod;
		if (mod == 9)
			printf("[%s] CFG IQ Parsing Error, please check CFG\n", __func__);
	} else {
		ret = handle->pIQ_ISOIndexGet(handle);
		if (info->APITrigger == 1) {
			mod = 8;
		} else if (ret) {
			mod = (u8)ret;
			if (mod == 9)
				printf("[%s] CFG IQ Parsing Error, please check CFG\n", __func__);
		}
	}

	if (g_checkIQParaStatus) {
		if (g_checkIQParaStatus == 1)
			printf("[%s][IQ_PARA_VER_ERROR] IQ file version not match!\n", __func__);
		else if (g_checkIQParaStatus == 2)
			printf("[%s][IQ_PARA_CFG_MISS ] CFG IQ Parsing Error, please check CFG!\n", __func__);
		return;
	}
	cfg_setcfgbyenum(0x109, &handle->iq.present_ind);
	info->IQ_OpMode = iq_op_mode(handle);

	if (info->ForceTrig == 1 && mod == 1) {
		handle->pIQ_ParamSetSwitch(handle, 1, 0, iq_doEffect, FALSE);
	} else if (info->ForceTrig == 1 && mod == 7) {
		handle->pIQ_ParamSetSwitch(handle, 7, info->ForceTrigId, iq_doEffect, FALSE);
	} else {
		if (mod == 2 || mod == 3 || mod == 4 || mod == 6) {
			if (setprop == 1)
				iq_setprop_ApiReset();
			if (handle->pIQ_ParamSetSwitch(handle, mod, 0, iq_doEffect, FALSE) == 1)
				IQ_MenuLoadApply(handle);
			iq_skip_frame++;
			if (info->iq_api_forceML == 1 && mod == 6)
				info->iq_api_forceML = 0;
		} else if (mod == 8) {
			if (pIQ_Trigger_APIIQ(handle) == 1)
				IQ_MenuLoadApply(handle);
			info->APITrigger = 0;
		} else if (handle->uAutoIQ == 1) {
			if ((u8)(iq_auto_frame % 120) == 2) {
				if (handle->uIQPPen == 1)
					ISP_VERBOSE("[%s]AutoIQ_code(%d/%d)!!\n", __func__, iq_auto_frame, iq_auto_frame % 120);
				if (setprop == 1)
					iq_setprop_ApiReset();
				iq_doEffect[ENU_GAMA_C2A_ISP] = 2;
				iq_doEffect[ENU_GAMA_A2A_ISP] = 2;
				iq_doEffect[ENU_GAMA_A2C_SC] = 2;
				iq_doEffect[ENU_GAMA_C2A_SC] = 2;
				iq_doEffect[ENU_YUVGAMA] = 2;
				if (handle->pIQ_ParamSetSwitch(handle, 2, 0, iq_doEffect, FALSE) == 1)
					IQ_MenuLoadApply(handle);
			}
			iq_auto_frame++;
		}
		if (info->ForceTrig == 1 && mod == 2) {
			info->ForceTrig = 0;
			info->ForceTrigMod = 0;
		}
	}

	handle->pIQ_IQTrigger(handle, 10, ENU_BLKMAX);
	if (iq_debug_frame++ % 30 == 0) {
		handle->uIQDbgLev = property_get_int("iq.debug.level", 0);
		handle->scl->pHal_IQ_Get_SensorTemp(handle->scl, &temp);
		if (handle->uIQDbgLev == 8)
			iq_print_motion(handle);
	}
}

/* Returns 9 when a colour block works on YUV and ICC has to be set for it. */
static u8 iq_VIP_DoChromaCheck(iq_handle_t *handle)
{
	int ihc, ibc, ack, show, old = handle->doChromaTrans;

	show = handle->uIQPPen == 1 && (handle->uIQPPdo_BlkId == ENU_IHC || handle->uIQPPdo_BlkId == ENU_ICC ||
					handle->uIQPPdo_BlkId == ENU_IBC || handle->uIQPPdo_BlkId == ENU_ACK);
	if (show)
		ISP_VERBOSE("[%s] IQ_OP_NORMAL_CTRL!!!\n", __func__);
	ihc = handle->iq_sub.IQ_IHC.data[0] == 1;
	ibc = handle->iq_sub.IQ_IBC.data[0] == 1;
	ack = handle->iq_sub.IQ_ACK.data[0] == 1;
	if (show)
		ISP_VERBOSE("[%s] doChromaTrans(1) = %d (%d/%d/%d/%d)\n", __func__, old, old >> 3 & 1, old >> 2 & 1, old >> 1 & 1, old & 1);
	handle->doChromaTrans = ihc * 8 + ibc * 2 + ack;
	if (show)
		ISP_VERBOSE("[%s] doChromaTrans(2) = %d (%d/%d/%d/%d)\n", __func__, handle->doChromaTrans, ihc, 0, ibc, ack);
	return handle->doChromaTrans && handle->iq_sub.IQ_ICC.data[0] == 0 ? 9 : 0;
}

/* Applies the settings of one API and writes the registers of its blocks. */
static int IQ_Set_LookUp_OMX(iq_handle_t *handle, u8 omx_ind, u32 mod)
{
	IQ_AAA_INFO *info = &handle->iq_info3a;
	API20_IQ_CFG *cfg = &handle->iq_api20;
	u8 ind = info->iq_ind_now, cct = info->cct_ind_now;
	int ret, ret2;

	info->doMLoad = IQ_ML_BP;
	info->doUVCheck = IQ_OFF;
	info->OMXmod = ENU_ML_NORMAL;

	switch (omx_ind) {
	case API20_FPN:
		IQ_API20_SET_FPN(handle);
		IQ_Set_FPN_CFG(handle, cfg->FPN[0], ind, ind, mod);
		break;
	case API20_NR_BAYER:
		IQ_API20_SET_BSNR(handle);
		IQ_Set_BSNR_CFG(handle, cfg->BSNR[0], ind, ind, mod);
		break;
	case API20_CCM:
		ret = IQ_API20_SET_CCM(handle);
		ret2 = IQ_API20_SET_HSV(handle);
		if (ret != -1 && ret2 != -1) {
			IQ_Set_CCM_CFG(handle, cfg->CCM[0], ind, ind, cct, mod);
			IQ_Set_HSV_CFG(handle, cfg->HSV[0], ind, ind, cct, mod);
		}
		break;
	case API20_SAT:
		IQ_API20_SET_YCUVM10(handle);
		IQ_API20_SET_ADJUV(handle);
		ret = IQ_API20_SET_HSV(handle);
		IQ_Set_YCUVM10_CFG(handle, cfg->YCUVM10[0], ind, ind, mod);
		IQ_Set_ADJUV_CFG(handle, cfg->ADJUV[0], ind, ind, mod);
		if (ret != -1)
			IQ_Set_HSV_CFG(handle, cfg->HSV[0], ind, ind, cct, mod);
		break;
	case API20_OBC:
		IQ_API20_SET_OBC(handle);
		return IQ_Set_OBC_CFG(handle, cfg->OBC[0], ind, ind, mod);
	case API20_FCOLOR:
		IQ_API20_SET_FCOLOR(handle);
		return IQ_Set_FalseColor_CFG(handle, cfg->FCOLOR_0[0], ind, ind, mod);
	case API20_FCOLOR2:
		IQ_API20_SET_ADJUV(handle);
		return IQ_Set_ADJUV_CFG(handle, cfg->ADJUV[0], ind, ind, mod);
	case API20_CR:
		IQ_API20_SET_GE(handle);
		IQ_Set_GE_CFG(handle, cfg->GE_0[0], ind, ind, mod);
		return IQ_Set_ANTICT_CFG(handle, cfg->GE_1[0], ind, ind, mod);
	case API20_NR_DeSpike:
		IQ_API20_SET_SpikeNR(handle);
		IQ_Set_SpikeNR_CFG(handle, cfg->SpikeNR[0], ind, ind, mod);
		break;
	case API20_SHP:
		IQ_API20_SET_MCNR(handle);
		ret = IQ_API20_SET_TwoDPK(handle);
		IQ_Set_TwoDPK_CFG(handle, cfg->TwoDPK[0], ind, ind, mod);
		if (ret != -1 && API20_BYPASS(handle, API20_SHP) != 1 && handle->IQAPI20.SHP.APIen == TRUE && handle->IQAPI20.SHP2.APIen == FALSE) {
			IQ_Set_YEE_CFG(handle, cfg->YEE[0], ind, ind, mod);
			IQ_Set_ACLUT_CFG(handle, cfg->ACLUT[0], ind, ind, mod);
		}
		break;
	case API20_SHP2:
		IQ_API20_SET_MCNR(handle);
		ret = IQ_API20_SET_YEE(handle);
		IQ_Set_YEE_CFG(handle, cfg->YEE[0], ind, ind, mod);
		if (ret != -1 && API20_BYPASS(handle, API20_SHP2) != 1 && handle->IQAPI20.SHP.APIen == FALSE && handle->IQAPI20.SHP2.APIen == TRUE) {
			IQ_Set_TwoDPK_CFG(handle, cfg->TwoDPK[0], ind, ind, mod);
			IQ_Set_ACLUT_CFG(handle, cfg->ACLUT[0], ind, ind, mod);
		}
		break;
	case API20_NR_3D:
		IQ_API20_SET_MCNR(handle);
		IQ_Set_NLM_CFG(handle, cfg->NLM[0], ind, ind, mod);
		IQ_Set_XNR_CFG(handle, cfg->XNR[0], ind, ind, mod);
		IQ_Set_ACLUT_CFG(handle, cfg->ACLUT[0], ind, ind, mod);
		IQ_Set_MCNR_CFG(handle, cfg->MCNR[0], ind, ind, mod);
		break;
	case API20_BRI:
	case API20_LIG:
	case API20_CST:
	case API20_GMA:
		info->doMLoad = IQ_ML_DO;
		info->OMXmod = ENU_ML_OMX_GMALUT;
		IQ_API20_SET_GAMA_C2A_SC(handle);
		return IQ_Set_GAMA_C2A_SC_CFG(handle, cfg->GAMA_C2A_SC[0], ind, ind, mod);
	case API20_CTG:
		IQ_API20_SET_ACK(handle);
		return IQ_Set_ACK_CFG(handle, cfg->ACK[0], ind, ind, mod);
	case API20_CSA:
		info->doUVCheck = IQ_ON;
		IQ_API20_SET_IHCICCIBC(handle);
		IQ_Set_IHC_CFG(handle, cfg->IHC[0], cfg->IHCICC[0], ind, ind, mod);
		IQ_Set_ICC_CFG(handle, cfg->ICC[0], ind, ind, mod, 0);
		IQ_Set_IBC_CFG(handle, cfg->IBC[0], ind, ind, mod);
		break;
	case API20_NR_NLM:
		IQ_API20_SET_NLM(handle);
		IQ_Set_NLM_CFG(handle, cfg->NLM[0], ind, ind, mod);
		break;
	case API20_DPC:
		IQ_API20_SET_DPC(handle);
		IQ_Set_DPC_CFG(handle, cfg->DPC[0], ind, ind, mod);
		break;
	case API20_HSV:
		if (IQ_API20_SET_HSV(handle) == -1)
			return -1;
		IQ_Set_HSV_CFG(handle, cfg->HSV[0], ind, ind, cct, mod);
		break;
	case API20_WDR_LOC:
		IQ_API20_SET_WDR_LOC(handle);
		IQ_Set_WDR_LOC_CFG(handle, cfg->WDR_LOC[0], ind, ind, mod);
		break;
	case API20_RGBIR:
		IQ_API20_SET_RGBIR(handle);
		IQ_Set_RGBIR_CFG(handle, cfg->RGBIR[0], ind, ind, mod);
		break;
	case API20_YUVGMA:
		info->doMLoad = IQ_ML_DO;
		info->OMXmod = ENU_ML_OMX_GMALUT_YUV;
		IQ_API20_SET_YUVGAMA(handle);
		return IQ_Set_YUVGAMA_CFG(handle, cfg->YUVGAMA[0], ind, ind, mod);
	case API20_BDNR:
		IQ_API20_SET_BDNR(handle);
		IQ_Set_BDNR_CFG(handle, cfg->BDNR[0], ind, ind, mod);
		break;
	case API20_HDR16to12:
		IQ_API20_SET_HDR16to12(handle);
		IQ_Set_HDR16to12_CFG(handle, cfg->HDR16to12[0], ind, ind, mod);
		break;
	case API20_COLORTRANS:
		IQ_API20_SET_COLORTRANS(handle);
		IQ_Set_COLORTRANS_CFG(handle, cfg->COLORTRANS, ind, ind, mod);
		break;
	case API20_CCM2:
		IQ_API20_SET_CCM2(handle);
		IQ_Set_CCM2_CFG(handle, cfg->CCM2[0], ind, ind, cct, mod);
		break;
	case API20_HSV2:
		IQ_API20_SET_HSV2(handle);
		IQ_Set_HSV2_CFG(handle, cfg->HSV2[0], ind, ind, cct, mod);
		break;
	}
	return 0;
}

/* Register sets of a block: one per gain step, or a single one. */
#define SET_BLK(name) \
	case ENU_##name: \
		IQ_Set_##name##_CFG(handle, handle->iq.IQ_##name[BlockTbl.name], isoind, BlockTbl.name, mode); \
		break;
#define SET_BLK_CCT(name) \
	case ENU_##name: \
		IQ_Set_##name##_CFG(handle, handle->iq.IQ_##name[BlockTbl.name], isoind, BlockTbl.name, cct, mode); \
		break;
#define SET_BLK_ONE(name) \
	case ENU_##name: \
		IQ_Set_##name##_CFG(handle, handle->iq.IQ_##name, isoind, BlockTbl.name, mode); \
		break;

/* Writes the registers of one block, from the API or from the IQ file. */
static int IQ_Set_LookUp(iq_handle_t *handle, u32 blk, u8 isoind, IQ2_BLK_List BlockTbl, u32 cct)
{
	char *IPname = "", *IPen = "";
	u8 mode;

	IQ_Print_IPInfo(handle, BlockTbl, &IPname, &IPen, blk);
	if ((u8)handle->pIQ_doAPI20_CHK(handle, blk) == 1) {
		if (handle->uIQPPen == 1)
			ISP_VERBOSE("[%s]case%2d: [%s] %s(X, API2.0)\n", __func__, blk, IPen, IPname);
		return 0;
	}
	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case%2d: [%s] %s\n", __func__, blk, IPen, IPname);
	mode = iq_op_mode(handle);
	if (blk <= ENU_ITP ? blk != ENU_IHCICC : blk == ENU_TEMPTURE) {
		handle->iq_info3a.doMLoad = blk == ENU_ALSC ? IQ_ML_DO : IQ_ML_BP;
		handle->iq_info3a.doUVCheck = blk == ENU_IHC || blk == ENU_IBC || blk == ENU_ACK ? IQ_ON : IQ_OFF;
	}

	switch (blk) {
	SET_BLK(FPN)
	SET_BLK(SDC)
	SET_BLK(DPC)
	SET_BLK(GE)
	SET_BLK(ANTICT)
	SET_BLK(RGBIR)
	SET_BLK(OBC)
	SET_BLK(GAMA_C2A_ISP)
	SET_BLK_CCT(LSC)
	case ENU_ALSC:
		IQ_Set_ALSC_CFG(handle, handle->iq.IQ_ALSC[BlockTbl.ALSC], isoind, BlockTbl.ALSC, handle->iq_info3a.cct_ind_alsc_now, mode);
		break;
	SET_BLK(BDNR)
	SET_BLK(SpikeNR)
	SET_BLK(BSNR)
	SET_BLK(NM)
	SET_BLK(DM)
	SET_BLK(PostDN)
	SET_BLK(FalseColor)
	SET_BLK_ONE(GAMA_A2A_ISP)
	SET_BLK(MCNR)
	SET_BLK(NLM)
	SET_BLK(XNR)
	SET_BLK_ONE(LDC)
	SET_BLK_ONE(GAMA_A2C_SC)
	SET_BLK_CCT(CCM)
	SET_BLK_CCT(HSV)
	SET_BLK(GAMA_C2A_SC)
	SET_BLK_ONE(R2Y)
	SET_BLK(TwoDPK)
	SET_BLK_ONE(LCE)
	SET_BLK_ONE(DLC)
	SET_BLK(UVC)
	case ENU_IHC:
		IQ_Set_IHC_CFG(handle, handle->iq.IQ_IHC[BlockTbl.IHC], handle->iq.IQ_IHCICC[BlockTbl.IHC], isoind, BlockTbl.IHC, mode);
		break;
	case ENU_ICC:
		IQ_Set_ICC_CFG(handle, handle->iq.IQ_ICC[BlockTbl.ICC], isoind, BlockTbl.ICC, mode, 0);
		break;
	SET_BLK(IBC)
	SET_BLK(FCC)
	SET_BLK(ACK)
	SET_BLK(YEE)
	SET_BLK(ACLUT)
	SET_BLK_ONE(WDR_GBL)
	SET_BLK_ONE(WDR_LOC)
	SET_BLK(ADJUV)
	SET_BLK(MXNR)
	SET_BLK(YUVGAMA)
	SET_BLK(YCUVM10)
	SET_BLK_ONE(COLORTRANS)
	SET_BLK_ONE(DECOMP)
	SET_BLK(HDR16to12)
	case ENU_ITP:
		IQ_Set_InterpSet_CFG(handle, handle->iq_interp, mode);
		break;
	case ENU_TEMPTURE:
		IQ_Set_TempCtrl_CFG(handle, handle->iq.IQ2_TEMPTURE[isoind], isoind, mode);
		break;
	}
	return 0;
}

/* Writes a list of blocks; do_effect tells which ones the application has taken over. */
static void iq_trigger(iq_handle_t *handle, const u8 *doIP, const u8 *do_effect, u32 isoind)
{
	int i;

	for (i = 0; i < ENU_BLKMAX; i++) {
		if (doIP[i] != 1)
			continue;
		if (do_effect[i] == 0)
			IQ_Set_LookUp(handle, i, isoind, handle->iq_info3a.BlockTbl[isoind], handle->iq_info3a.cct_ind_now);
		else if (do_effect[i] == 1)
			ISP_VERBOSE("[IQ_Set_LookUp]case: (%d)(X, API)\n", i);
	}
}

static int pIQ_Trigger_ALL(iq_handle_t *handle, u8 *do_effect, bool bAlgoProfiling, u32 mod)
{
	u32 isoind = handle->iq_info3a.iq_ind_now;
	u32 cct = handle->iq_info3a.cct_ind_now;
	IQ2_BLK_List *blk = &handle->iq_info3a.BlockTbl[isoind];
	u8 mode = iq_op_mode(handle);
	int i;

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: ALL IPs!!\n", __func__);
	for (i = 0; i < ENU_BLKMAX; i++)
		IQ_Set_LookUp(handle, i, isoind, *blk, cct);
	IQ_Set_HIST_CFG(handle, handle->iq.IQ_DLC, isoind, blk->DLC, mode);
	if (iq_VIP_DoChromaCheck(handle) == 9)
		IQ_Set_LookUp(handle, ENU_ICC, isoind, *blk, cct);
	handle->isp->isp_drv->sensor_bit = handle->sensor->cus_sensor_handle->data_prec;
	handle->isp->pHal_IQ_Init_Cfg(handle->isp);
	handle->scl->pHal_IQ_Scl_Init_Cfg(handle->scl);
	return 1;
}

static int pIQ_Trigger_ISO_ALL(iq_handle_t *handle, u8 *do_effect, bool bAlgoProfiling, u32 mod)
{
	static const u8 doIP_ISO_ALL[ENU_BLKMAX] = {[ENU_FPN ... ENU_HDR16to12] = 1};

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: ISO_ALL!!\n", __func__);
	iq_trigger(handle, doIP_ISO_ALL, do_effect, handle->iq_info3a.iq_ind_now);
	return 1;
}

static int pIQ_Trigger_FORCE_ML(iq_handle_t *handle, u8 *do_effect, bool bAlgoProfiling, u32 mod)
{
	static const u8 doIP_FR_ML[ENU_BLKMAX] = {[ENU_GAMA_C2A_ISP] = 1, [ENU_ALSC] = 1, [ENU_GAMA_A2A_ISP] = 1};

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: FORCE_ML!!\n", __func__);
	iq_trigger(handle, doIP_FR_ML, do_effect, handle->iq_info3a.iq_ind_now);
	return 1;
}

static int pIQ_Trigger_CCT(iq_handle_t *handle, u8 *do_effect, bool bAlgoProfiling, u32 mod)
{
	static const u8 doIP_CCT[ENU_BLKMAX] = {[ENU_CCM] = 1};

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: CCT!!\n", __func__);
	iq_trigger(handle, doIP_CCT, do_effect, handle->iq_info3a.iq_ind_now);
	return 0;
}

static int pIQ_Trigger_MOT(iq_handle_t *handle, u8 *do_effect, bool bAlgoProfiling, u32 mod)
{
	static const u8 doIP_MOT[ENU_BLKMAX] = {[ENU_DLC] = 1};

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: Motion!!\n", __func__);
	iq_trigger(handle, doIP_MOT, do_effect, handle->iq_info3a.iq_ind_now);
	return 0;
}

static int pIQ_Trigger_TEMP(iq_handle_t *handle, u8 *do_effect, bool bAlgoProfiling, u32 mod)
{
	static const u8 doIP_TEMP[ENU_BLKMAX] = {[ENU_TEMPTURE] = 1};

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: Tempture!!\n", __func__);
	iq_trigger(handle, doIP_TEMP, do_effect, handle->iq_info3a.temp_ind_now);
	return 0;
}

/* Handles the APIs that were set since the last frame. */
static int pIQ_Trigger_APIIQ(iq_handle_t *handle)
{
	/* Blocks to load again from the IQ file when an API is switched off. */
	static const u8 api_blk[32][4] = {
		[0 ... 31] = {0xff, 0xff, 0xff, 0xff},
		[API20_FPN] = {ENU_FPN, 0xff, 0xff, 0xff},
		[API20_NR_BAYER] = {ENU_BSNR, 0xff, 0xff, 0xff},
		[API20_CCM] = {ENU_CCM, 0xff, 0xff, 0xff},
		[API20_SAT] = {ENU_YCUVM10, ENU_ADJUV, ENU_R2Y, 0xff},
		[API20_OBC] = {ENU_OBC, 0xff, 0xff, 0xff},
		[API20_FCOLOR] = {ENU_FalseColor, 0xff, 0xff, 0xff},
		[API20_FCOLOR2] = {ENU_ADJUV, 0xff, 0xff, 0xff},
		[API20_CR] = {ENU_GE, ENU_ANTICT, 0xff, 0xff},
		[API20_NR_DeSpike] = {ENU_SpikeNR, 0xff, 0xff, 0xff},
		[API20_SHP] = {ENU_TwoDPK, ENU_YEE, ENU_ACLUT, 0xff},
		[API20_SHP2] = {ENU_YEE, ENU_TwoDPK, ENU_ACLUT, 0xff},
		[API20_NR_3D] = {ENU_MCNR, ENU_ACLUT, 0xff, 0xff},
		[API20_BRI] = {ENU_GAMA_C2A_SC, 0xff, 0xff, 0xff},
		[API20_LIG] = {ENU_GAMA_C2A_SC, 0xff, 0xff, 0xff},
		[API20_CST] = {ENU_GAMA_C2A_SC, 0xff, 0xff, 0xff},
		[API20_GMA] = {ENU_GAMA_C2A_SC, 0xff, 0xff, 0xff},
		[API20_CTG] = {ENU_ACK, 0xff, 0xff, 0xff},
		[API20_CSA] = {ENU_ICC, ENU_IBC, ENU_IHC, 0xff},
		[API20_NR_NLM] = {ENU_NLM, 0xff, 0xff, 0xff},
		[API20_DPC] = {ENU_DPC, 0xff, 0xff, 0xff},
		[API20_HSV] = {ENU_HSV, 0xff, 0xff, 0xff},
		[API20_WDR_LOC] = {ENU_WDR_LOC, 0xff, 0xff, 0xff},
		[API20_RGBIR] = {ENU_RGBIR, 0xff, 0xff, 0xff},
		[API20_YUVGMA] = {ENU_YUVGAMA, 0xff, 0xff, 0xff},
		[API20_BDNR] = {ENU_BDNR, 0xff, 0xff, 0xff},
		[API20_HDR16to12] = {ENU_HDR16to12, 0xff, 0xff, 0xff},
		[API20_COLORTRANS] = {ENU_COLORTRANS, 0xff, 0xff, 0xff},
		[API20_CCM2] = {ENU_CCM, 0xff, 0xff, 0xff},
		[API20_HSV2] = {ENU_HSV, 0xff, 0xff, 0xff},
	};
	IQ_AAA_INFO *info = &handle->iq_info3a;
	u32 isoind = info->iq_ind_now;
	int i, j, ret;

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: APIIQ!!\n", __func__);
	for (i = 0; i < 32; i++) {
		if (info->doAPI[i] == 1 || API20_BYPASS(handle, i) == 1) {
			IQ_Set_LookUp_OMX(handle, i, 3);
		} else if (info->doAPI[i] == 0 && handle->IQAPI20.APITrigger.APICHK[i] == 1) {
			for (j = 0; j < 4; j++)
				if (api_blk[i][j] != 0xff)
					IQ_Set_LookUp(handle, api_blk[i][j], isoind, info->BlockTbl[isoind], info->cct_ind_now);
		}
		handle->IQAPI20.APITrigger.APICHK[i] = 0;
	}
	ret = info->doAPI[API20_BRI] == 1 || info->doAPI[API20_LIG] == 1 || info->doAPI[API20_CST] == 1 ||
	      info->doAPI[API20_GMA] == 1 || info->doAPI[API20_YUVGMA] == 1;
	iq_VIP_DoChromaCheck(handle);
	memset(info->doAPI, 0, sizeof(info->doAPI));
	return ret;
}

static int pIQ_ParamSetSwitch(iq_handle_t *handle, u8 CHG_MOD, u8 ip_ind, u8 *do_effect, bool ForceML)
{
	bool bAlgoProfiling = handle->uIQDbgLev == 3;
	u32 isoind = handle->iq_info3a.iq_ind_now;
	u32 cct = handle->iq_info3a.cct_ind_now;
	u32 mod;
	int ret = 0;

	if (handle->uIQPPen == 1) {
		ISP_VERBOSE("\n[%s] PPen: %d (%d,%d) / BlkId: %d (%d,%d)-->", __func__, handle->uIQPPen, handle->uIQPPen_PROP, handle->uIQPPen_CFG,
			    handle->uIQPPdo_BlkId, handle->uIQPPdo_BlkId_PROP, handle->uIQPPdo_BlkId_CFG);
		if (handle->uIQPPdo_BlkId >= ENU_LCE)
			ISP_VERBOSE("(InfoShow)");
		else if (do_effect[handle->uIQPPdo_BlkId] == 0)
			ISP_VERBOSE("(Normal_Ctrl)");
		else
			ISP_VERBOSE("(OMX_Ctrl, stop normal IQ!)");
		ISP_VERBOSE("TriMode:%d\n", CHG_MOD);
		switch (handle->uIQPPdo_BlkId) {
		case ENU_IQINFO:
		case ENU_SHOWLUT:
		case ENU_INDTBL:
		case ENU_PARAINTER:
			IQ_Para_Print_ALL(handle, handle->uIQPPdo_BlkId, isoind, handle->uIQPPara_lev);
			break;
		case ENU_TEMPTURE:
			if (handle->uIQPPShowAPI == 1)
				IQ_Print_APILEV_ALL(handle, handle->iq_info3a.iq_ind_now);
			break;
		}
	}

	mod = iq_op_mode(handle);
	switch (CHG_MOD) {
	case 1:
		ret = handle->pIQ_Trigger_ALL(handle, do_effect, bAlgoProfiling, mod);
		break;
	case 2:
		ret = handle->pIQ_Trigger_ISO_ALL(handle, do_effect, bAlgoProfiling, mod);
		break;
	case 3:
		ret = handle->pIQ_Trigger_CCT(handle, do_effect, bAlgoProfiling, mod);
		break;
	case 4:
		ret = handle->pIQ_Trigger_MOT(handle, do_effect, bAlgoProfiling, mod);
		break;
	case 5:
		ret = handle->pIQ_Trigger_TEMP(handle, do_effect, bAlgoProfiling, mod);
		break;
	case 6:
		ret = handle->pIQ_Trigger_FORCE_ML(handle, do_effect, bAlgoProfiling, mod);
		break;
	case 7:
		IQ_Set_LookUp(handle, ip_ind, isoind, handle->iq_info3a.BlockTbl[isoind], cct);
		if (iq_VIP_DoChromaCheck(handle) == 9)
			IQ_Set_LookUp(handle, ENU_ICC, isoind, handle->iq_info3a.BlockTbl[isoind], cct);
		break;
	}
	if (ForceML == TRUE)
		IQ_MenuLoadApply(handle);
	return ret;
}

#define GET_BLK(name) \
	case ENU_##name: \
		IQ_Get_##name##_CFG(handle, &handle->iq.IQ_##name[blk->name], blk->name, mode); \
		break;
#define GET_BLK_ONE(name) \
	case ENU_##name: \
		IQ_Get_##name##_CFG(handle, &handle->iq.IQ_##name, blk->name, mode); \
		break;

/* Reads the registers of one block back into the IQ parameters. */
static void IQ_Get_LookUp(iq_handle_t *handle, u32 ip_ind)
{
	IQ_AAA_INFO *info = &handle->iq_info3a;
	IQ2_BLK_List *blk = &info->BlockTbl[info->iq_ind_now];
	u8 mode;

	if (handle->uIQPPen == 1)
		ISP_VERBOSE("[%s]case: (%d)\n", __func__, ip_ind);
	mode = iq_op_mode(handle);
	switch (ip_ind) {
	GET_BLK(FPN)
	GET_BLK(DPC)
	GET_BLK(GE)
	GET_BLK(ANTICT)
	GET_BLK(OBC)
	GET_BLK(GAMA_C2A_ISP)
	case ENU_LSC:
		IQ_Get_LSC_CFG(handle, &handle->iq.IQ_LSC[blk->LSC], blk->LSC, info->cct_ind_now, mode);
		break;
	case ENU_ALSC:
		IQ_Get_ALSC_CFG(handle, &handle->iq.IQ_ALSC[info->BlockTbl[info->cct_ind_alsc_now].ALSC], blk->ALSC, info->cct_ind_alsc_now, mode);
		break;
	GET_BLK(BDNR)
	GET_BLK(SpikeNR)
	GET_BLK(BSNR)
	GET_BLK(NM)
	GET_BLK(DM)
	GET_BLK(PostDN)
	GET_BLK(FalseColor)
	GET_BLK_ONE(GAMA_A2A_ISP)
	GET_BLK(MCNR)
	GET_BLK(NLM)
	GET_BLK_ONE(GAMA_A2C_SC)
	GET_BLK(CCM)
	GET_BLK(GAMA_C2A_SC)
	GET_BLK_ONE(R2Y)
	GET_BLK(TwoDPK)
	GET_BLK_ONE(LCE)
	GET_BLK_ONE(DLC)
	GET_BLK(UVC)
	case ENU_IHC:
		IQ_Get_IHC_CFG(handle, &handle->iq.IQ_IHC[blk->IHC], &handle->iq.IQ_IHCICC[blk->IHC], blk->IHC, mode);
		break;
	GET_BLK(ICC)
	GET_BLK(IBC)
	GET_BLK(FCC)
	GET_BLK(ACK)
	GET_BLK(YEE)
	GET_BLK(ACLUT)
	GET_BLK_ONE(DECOMP)
	GET_BLK(HDR16to12)
	}
}

static int pIQ_ParamGetSwitch(iq_handle_t *handle, u8 CHG_MOD, u8 ip_ind)
{
	int i;

	if (CHG_MOD == 1) {
		for (i = 0; i < ENU_BLKMAX; i++)
			IQ_Get_LookUp(handle, i);
	} else if (CHG_MOD == 7) {
		IQ_Get_LookUp(handle, ip_ind);
	}
	return 0;
}

static int pIQ_OMXParaSetSwitch(iq_handle_t *handle, u8 CHG_MOD, u8 omx_ind, bool ForceML)
{
	if (CHG_MOD != 7)
		return 0;
	IQ_Set_LookUp_OMX(handle, omx_ind, 3);
	return handle->iq_info3a.doMLoad;
}

static int pIQ_GetDebugInfo(iq_handle_t *handle, void *pDbgBuf)
{
	return 0;
}

static int pIQ_GetDebugInfoByItem(iq_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	ISP_VERBOSE("[%s] not support!!\n", __func__);
	return 0;
}

static int pIQ_SetDebugInfoByItem(iq_handle_t *handle, void *pDbgBuf, u32 u4Item)
{
	ISP_VERBOSE("[%s] start\n", __func__);
	if (u4Item == 0x109)
		cfg_setcfgbyenum(0x109, &handle->iq.present_ind);
	return 0;
}

#define CFG_BLKS 49

/* Takes all IQ parameters from the configuration and writes them to the registers. */
static int pIQ_GetParamFromCfg(iq_handle_t *handle)
{
	u8 blkind_tmp0[CFG_BLKS][IQ_NUM], blkind_tmp1[CFG_BLKS][IQ_NUM];
	u8 do_effect[ENU_BLKMAX];
	u32 i, j, pos, ind;

	memset(blkind_tmp0, 0, sizeof(blkind_tmp0));
	memset(blkind_tmp1, 0, sizeof(blkind_tmp1));
	memset(do_effect, 0, sizeof(do_effect));
	pthread_mutex_lock(&handle->CmdMutex);
	cfg_getcfgbyenum(0x102, &handle->iq);
	cfg_getcfgbyenum(0x104, handle->iq.GainTbl0);
	cfg_getcfgbyenum(0x106, handle->iq.GainTbl1);
	cfg_getcfgbyenum(0x105, blkind_tmp0);
	cfg_getcfgbyenum(0x107, blkind_tmp1);
	cfg_getcfgbyenum(0x108, &handle->iq.Use_extend_iso_ind);
	cfg_getcfgbyenum(0x109, &handle->iq.present_ind);
	cfg_getcfgbyenum(0x103, handle->iq.IRISOTbl);
	for (i = 0; i < IQ_NUM; i++) {
		for (j = 0; j < sizeof(IQ2_BLK_List) - 1; j++) {
			/* MXNR is not in the file. */
			pos = j < offsetof(IQ2_BLK_List, MXNR) ? j : j + 1;
			((u8 *)&handle->iq.BlockTbl0[i])[pos] = blkind_tmp0[j][i];
			((u8 *)&handle->iq.BlockTbl1[i])[pos] = blkind_tmp1[j][i];
		}
	}
	handle->pIQ_ISOIndexGet(handle);
	ind = handle->iq_info3a.iq_ind_now;
	handle->iq_sub.GainTbl = handle->iq_info3a.GainTbl[ind];
	handle->iq_sub.BlockTbl = handle->iq_info3a.BlockTbl[ind];
	handle->iq_sub.iqSwitch = handle->iq.iqSwitch[ind];
	handle->iq_info3a.IQ_OpMode = 1;
	handle->pIQ_ParamSetSwitch(handle, 1, 0, do_effect, TRUE);
	handle->iq_info3a.IQ_OpMode = 0;
	handle->iq_info3a.IQ_OpMode = iq_op_mode(handle);
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

/* Tables for the day or for the night. */
static void iq_select_tables(iq_handle_t *handle)
{
	IQ_AAA_INFO *info = &handle->iq_info3a;

	if (info->IQ_ParaMode == IQ_PMOD_NIG) {
		memcpy(info->GainTbl, handle->iq.GainTbl1, sizeof(info->GainTbl));
		memcpy(info->BlockTbl, handle->iq.BlockTbl1, sizeof(info->BlockTbl));
	} else {
		memcpy(info->GainTbl, handle->iq.GainTbl0, sizeof(info->GainTbl));
		memcpy(info->BlockTbl, handle->iq.BlockTbl0, sizeof(info->BlockTbl));
	}
	memcpy(info->IRISOTbl, handle->iq.IRISOTbl, sizeof(info->IRISOTbl));
}

/* Reads the registers back and puts all IQ parameters into the configuration. */
static int pIQ_SetParamToCfg(iq_handle_t *handle)
{
	/* Blocks in the order of the file. */
	static const u8 pos[] = {
		ENU_FPN, ENU_SDC, ENU_DPC, ENU_GE, ENU_ANTICT, ENU_OBC, ENU_GAMA_C2A_ISP, ENU_LSC, ENU_ALSC, ENU_BDNR,
		ENU_SpikeNR, ENU_BSNR, ENU_NM, ENU_DM, ENU_PostDN, ENU_FalseColor, ENU_GAMA_A2A_ISP, ENU_NLM, ENU_XNR,
		ENU_LDC, ENU_GAMA_A2C_SC, ENU_CCM, ENU_HSV, ENU_GAMA_C2A_SC, ENU_R2Y, ENU_TwoDPK, ENU_LCE, ENU_DLC,
		ENU_UVC, ENU_IHC, ENU_ICC, ENU_IBC, ENU_IHCICC, ENU_FCC, ENU_ACK, ENU_YEE, ENU_ACLUT, ENU_WDR_GBL,
		ENU_WDR_LOC, ENU_ADJUV, ENU_MXNR, ENU_YUVGAMA, ENU_YCUVM10, ENU_COLORTRANS, ENU_HDR16to12, ENU_DECOMP,
	};
	u8 blkind_tmp0[CFG_BLKS][IQ_NUM], blkind_tmp1[CFG_BLKS][IQ_NUM];
	u32 i, j, ind;

	memset(blkind_tmp0, 0, sizeof(blkind_tmp0));
	memset(blkind_tmp1, 0, sizeof(blkind_tmp1));
	handle->pIQ_ISOIndexGet(handle);
	ind = handle->iq_info3a.iq_ind_now;
	iq_select_tables(handle);
	handle->iq_sub.GainTbl = handle->iq_info3a.GainTbl[ind];
	handle->iq_sub.iqSwitch = handle->iq.iqSwitch[ind];
	pthread_mutex_lock(&handle->CmdMutex);
	cfg_setcfgbyenum(0x102, &handle->iq);
	cfg_setcfgbyenum(0x104, handle->iq.GainTbl0);
	cfg_setcfgbyenum(0x106, handle->iq.GainTbl1);
	cfg_setcfgbyenum(0x108, &handle->iq.Use_extend_iso_ind);
	cfg_setcfgbyenum(0x109, &handle->iq.present_ind);
	for (i = 0; i < IQ_NUM; i++) {
		for (j = 0; j < sizeof(pos); j++) {
			blkind_tmp0[j][i] = ((u8 *)&handle->iq.BlockTbl0[i])[pos[j]];
			blkind_tmp1[j][i] = ((u8 *)&handle->iq.BlockTbl1[i])[pos[j]];
		}
	}
	cfg_setcfgbyenum(0x105, blkind_tmp0);
	cfg_setcfgbyenum(0x107, blkind_tmp1);
	handle->iq_info3a.IQ_OpMode = 1;
	handle->pIQ_ParamGetSwitch(handle, 1, 0);
	handle->iq_info3a.IQ_OpMode = 0;
	handle->iq_info3a.IQ_OpMode = iq_op_mode(handle);
	pthread_mutex_unlock(&handle->CmdMutex);
	return 0;
}

static int pIQ_GetIsoInd(iq_handle_t *handle, u8 *isoind)
{
	*isoind = handle->iq_info3a.iq_ind_now;
	return 0;
}

static int pIQ_SetIsoInd(iq_handle_t *handle, u8 isoind)
{
	if (isoind < IQ_NUM) {
		handle->iq_info3a.ForceISO = 1;
		handle->iq_info3a.ForceISOind = isoind;
		ISP_VERBOSE("[%s] ForceISO enable!! (%d)\n", __func__, isoind);
	} else {
		handle->iq_info3a.ForceISO = 0;
		ISP_VERBOSE("[%s] ForceISO disabled!! (%d)\n", __func__, isoind);
	}
	return 0;
}

static int pIQ_GetParaMode(iq_handle_t *handle, u32 *ParaModInd)
{
	*ParaModInd = handle->iq_info3a.IQ_ParaMode;
	return 0;
}

static int pIQ_SetParaMode(iq_handle_t *handle, IQ_PARA_MODE ParaModInd)
{
	if (ParaModInd <= IQ_PMOD_NIG) {
		handle->iq_info3a.IQ_ParaMode = ParaModInd;
		ISP_VERBOSE("[%s] SetParaMode enable!! (%d)\n", __func__, ParaModInd);
	} else {
		handle->iq_info3a.IQ_ParaMode = IQ_PMOD_NOR;
		ISP_VERBOSE("[%s] SetParaMode disabled!! (%d)\n", __func__, handle->iq_info3a.IQ_ParaMode);
	}
	return 0;
}

static int pIQ_GetApiMode(iq_handle_t *handle, u32 *ParaApiInd)
{
	*ParaApiInd = handle->iq_info3a.IQ_ApiMode;
	return 0;
}

static int pIQ_SetApiMode(iq_handle_t *handle, IQ_API_MODE ParaApiInd)
{
	if (ParaApiInd <= IQ_API_20) {
		handle->iq_info3a.IQ_ApiMode = ParaApiInd;
		ISP_VERBOSE("[%s] SetApiMode: %d!! (%d)\n", __func__, ParaApiInd, ParaApiInd);
	} else {
		handle->iq_info3a.IQ_ApiMode = IQ_API_10;
		ISP_VERBOSE("[%s] SetApiMode: API 1.0!! (%d)\n", __func__, handle->iq_info3a.IQ_ApiMode);
	}
	return 0;
}

static int pIQ_IQTrigger(iq_handle_t *handle, u8 mod, u8 ip_ind)
{
	if (mod < 10) {
		handle->iq_info3a.ForceTrig = 1;
		handle->iq_info3a.ForceTrigMod = mod;
		handle->iq_info3a.ForceTrigId = ip_ind;
		ISP_VERBOSE("[%s] ForceTrig !! (%d, %d)\n", __func__, mod, ip_ind);
	} else {
		handle->iq_info3a.ForceTrig = 0;
		handle->iq_info3a.ForceTrigMod = 0;
		handle->iq_info3a.ForceTrigId = ENU_BLKMAX;
	}
	return 0;
}

static int pIQ_ApiReset(iq_handle_t *handle, u8 ip_ind)
{
	static const char *const names[32] = {
		[API20_NR_BAYER] = "[API20] NR_BAYER",
		[API20_CCM] = "[API20] CCM",
		[API20_SAT] = "[API20] SATURATION",
		[API20_OBC] = "[API20] OBC",
		[API20_FCOLOR] = "[API20] FALSECOLOR",
		[API20_FCOLOR2] = "[API20] FALSECOLOR2",
		[API20_CR] = "[API20] CROSSTALK",
		[API20_NR_DeSpike] = "[API20] NR_DeSpike",
		[API20_SHP] = "[API20] SHARPNESS(TwoDPK)",
		[API20_SHP2] = "[API20] SHARPNESS(YEE)",
		[API20_NR_3D] = "[API20] NR3D",
		[API20_BRI] = "[API20] BRIGHTNESS",
		[API20_LIG] = "[API20] LIGHTNESS",
		[API20_CST] = "[API20] CONTRAST",
		[API20_GMA] = "[API20] GAMMA_LUT",
		[API20_CTG] = "[API20] ColorToGray",
		[API20_CSA] = "[API20] CSA",
		[API20_NR_NLM] = "[API20] NR_NLM",
		[API20_DEFOG] = "[API20] DEFOG, not support",
		[API20_DRC] = "[API20] DRC, not support",
		[API20_DPC] = "[API20] DPC",
		[API20_HSV] = "[API20] HSV",
		[API20_WDR_LOC] = "[API20] WDR",
		[API20_RGBIR] = "[API20] RGBIR",
		[API20_YUVGMA] = "[API20] YUVGAMMA_LUT",
		[API20_BDNR] = "[API20] BDNR",
	};

	if (ip_ind >= 32) {
		handle->uIQapi_reset = 0;
		ISP_VERBOSE("[%s] ApiReset disabled!! (%d)\n", __func__, ip_ind);
		return 0;
	}
	handle->uIQapi_reset = ip_ind;
	ISP_VERBOSE("[%s] ApiReset !! (%d:", __func__, ip_ind);
	ISP_VERBOSE("%s", names[ip_ind] ? names[ip_ind] : "bypass(AUTO)!!");
	ISP_VERBOSE(")\n");
	return 0;
}

#define LOG_BLK(name, blk) {offsetof(MSTAR_IQ, IQ_##name), sizeof(((MSTAR_IQ *)0)->IQ_##name), blk}

/* Prints the blocks that have changed since the last call. */
static void pIQ_LogOutParamInIQHandle(iq_handle_t *handle)
{
	/* In the order of printing; three blocks are compared only. */
	static const struct {
		u32 offset, size;
		u8 blk;
	} blks[] = {
		LOG_BLK(OBC, ENU_OBC),
		LOG_BLK(SpikeNR, ENU_SpikeNR),
		LOG_BLK(GAMA_C2A_SC, ENU_GAMA_C2A_SC),
		LOG_BLK(GE, ENU_GE),
		LOG_BLK(BSNR, ENU_BSNR),
		LOG_BLK(NM, ENU_NM),
		LOG_BLK(PostDN, ENU_PostDN),
		LOG_BLK(FalseColor, ENU_FalseColor),
		LOG_BLK(CCM, ENU_CCM),
		LOG_BLK(MCNR, ENU_MCNR),
		LOG_BLK(NLM, ENU_NLM),
		LOG_BLK(FCC, ENU_FCC),
		LOG_BLK(IHC, ENU_IHC),
		LOG_BLK(ICC, ENU_ICC),
		LOG_BLK(IBC, ENU_IBC),
		LOG_BLK(ACK, ENU_ACK),
		LOG_BLK(UVC, ENU_UVC),
		LOG_BLK(LCE, ENU_LCE),
		LOG_BLK(DLC, ENU_DLC),
		LOG_BLK(TwoDPK, ENU_TwoDPK),
		LOG_BLK(DPC, ENU_BLKMAX),
		LOG_BLK(BDNR, ENU_BLKMAX),
		LOG_BLK(DM, ENU_BLKMAX),
	};
	static MSTAR_IQ previous_IQ;
	static bool b_print[ARRAY_SIZE(blks)];
	int diff[ARRAY_SIZE(blks)];
	u32 i, isoind = handle->iq_info3a.iq_ind_now;
	int sum = 0;

	if (previous_IQ.chip_version == 0) {
		memset(b_print, 0, sizeof(b_print));
	} else {
		for (i = 0; i < ARRAY_SIZE(blks); i++) {
			diff[i] = memcmp((u8 *)&previous_IQ + blks[i].offset, (u8 *)&handle->iq + blks[i].offset, blks[i].size);
			sum += diff[i];
		}
		for (i = 0; i < ARRAY_SIZE(blks) && sum; i++)
			b_print[i] = diff[i] != 0;
	}
	memcpy(&previous_IQ, &handle->iq, sizeof(previous_IQ));
	iq_select_tables(handle);
	for (i = 0; i < ARRAY_SIZE(blks); i++)
		if (b_print[i] && blks[i].blk != ENU_BLKMAX)
			IQ_Para_Print_ALL(handle, blks[i].blk, isoind, 2);
}

void pIQ_Show_Reg(iq_handle_t *handle)
{
}

static void pIQ_TESTPIN(iq_handle_t *handle)
{
}

/* Next power of two below or equal, from 1 to 16. */
static u8 fpn_size(u8 val)
{
	return val >= 16 ? 16 : val >= 8 ? 8 : val >= 4 ? 4 : val >= 2 ? 2 : 1;
}

static void init_FPN(FPN_PARA *p, const IQ_FPN_CFG *cfg)
{
	p->u16Start_X = U16_AT(cfg, 2);
	p->u16Start_Y = U16_AT(cfg, 4);
	p->u16Width = U16_AT(cfg, 6);
	p->u8Height = fpn_size(cfg->data[8]);
	p->u16Pre_Offset = U16_AT(cfg, 0xa);
	p->u8Pre_Offset_Sign = cfg->data[0xc];
	p->u16Diff_TH = U16_AT(cfg, 0xe);
	p->u16Cmp_Ratio = U16_AT(cfg, 0x10);
	p->u8Frame_Num = fpn_size(cfg->data[0x12]);
	p->u8SW_Offset_En = cfg->data[0x14];
	p->u16SW_Cmp_Ratio = U16_AT(cfg, 0x1616);
}

static void init_BSNR(NR_BAYER_PARA *p, const IQ_BSNR_CFG *cfg)
{
	p->u16THRR = cfg->data[8];
	p->u16THRG = cfg->data[0xa];
	p->u16THRB = cfg->data[0xc];
	p->u8STRR = cfg->data[0xe];
	p->u8STRG = cfg->data[0x10];
	p->u8STRB = cfg->data[0x12];
	p->u8STEPR = cfg->data[2];
	p->u8STEPG = cfg->data[4];
	p->u8STEPB = cfg->data[6];
}

static void init_YUVGAMA(YUVGMA_PARA *p, const IQ_YUVGAMA_CFG *cfg)
{
	memcpy(p->u16LUTY, &cfg->data[4], sizeof(p->u16LUTY));
	memcpy(p->u16LUTU, &cfg->data[0x204], sizeof(p->u16LUTU));
	memcpy(p->u16LUTV, &cfg->data[0x304], sizeof(p->u16LUTV));
}

static void init_SpikeNR(NR_DeSpike_PARA *p, const IQ_SpikeNR_CFG *cfg)
{
	p->u8BlendRatio = cfg->data[2];
	p->u8MEAN_STR = cfg->data[4];
	p->u8NBR_STR = cfg->data[6];
	p->u8CENCOR_STR = cfg->data[8];
	p->u16CENCOR_THR = U16_AT(cfg, 0xa);
	p->u8MEAN_GAIN = cfg->data[0xc];
	p->u16NBR_THR = cfg->data[0xe];
}

static void init_NR3D(NR_3D_PARA *p, const IQ_MCNR_CFG *mcnr, const IQ_NLM_CFG *nlm, const IQ_XNR_CFG *xnr, const IQ_ACLUT_CFG *aclut)
{
	p->u8C_SF_STR = xnr->data[8];
	p->u8Y_SF_STR = MIN(nlm->data[0x9a] * 29, 255);
	p->u8Y_SF_ADAP_STR = 0;
	memcpy(p->u8Y_TF_STR_BY_LY_Adv, &mcnr->data[0x98], 8);
	memcpy(p->u8C_TF_STR_BY_LY_Adv, &mcnr->data[0xa8], 8);
	memcpy(p->u8Y_TF_LUT_Adv, &mcnr->data[0x58], 16);
	memcpy(p->u8C_TF_LUT_Adv, &mcnr->data[0x78], 16);
	memcpy(p->u8Y_BLEND_LUT_Adv, &nlm->data[0x134], 16);
	memcpy(p->u16Y_PK_LUT_Adv, &aclut->data[2], 32);
}

/* Finds the strength that gives the table in the registers. */
static void init_tf_str(const u8 *lut, u8 reg, int *lev, u8 *str, u8 *smooth)
{
	/* First and last strength, register values for them. */
	static const u8 step[8][4] = {
		{0, 31, 200, 90}, {32, 63, 128, 70}, {64, 95, 84, 60}, {96, 127, 80, 40},
		{128, 159, 44, 24}, {160, 191, 32, 16}, {192, 223, 16, 10}, {224, 255, 16, 10},
	};
	/* Entries 4 and 15 of the tables. */
	static const u8 mid[8] = {3, 20, 28, 42, 44, 59, 60, 61};
	static const u8 last[8] = {0, 0, 1, 4, 8, 8, 8, 12};
	int i, val;

	for (i = 0; i < 8; i++) {
		if (lut[4] == mid[i]) {
			*lev = i;
			break;
		}
	}
	i = *lev;
	val = (step[i][1] - step[i][0]) * (step[i][2] - reg) / (step[i][2] - step[i][3]) + step[i][0];
	*str = CLAMP(val, step[i][0], step[i][1]);
	val = last[i] - lut[15];
	*smooth = CLAMP(val, 0, 15);
}

static u8 init_by_ly(const u8 *lut)
{
	int i;

	for (i = 0; i < 16; i++)
		if (memcmp(lut, mcnr_by_ly[i], 3) == 0)
			return i;
	return 0;
}

/* Splits a weight table into its motion, other and still parts. */
static void init_ramp(const u16 *lut, u8 *motion_wei, u8 *other_wei, u8 *still_wei, u8 *motion_th, u8 *still_th)
{
	int i, motion = 0, still = 0;

	*motion_wei = lut[0];
	*still_wei = lut[15];
	for (i = 0; i < 16; i++) {
		if (lut[i] == lut[0])
			motion++;
		else if (lut[i] == lut[15])
			still++;
		else
			*other_wei = lut[i];
	}
	*motion_th = motion - 1;
	*still_th = MIN(16 - still, 15);
}

static void init_CCM(u16 *coef, const IQ_CCM_CFG *cfg)
{
	memcpy(coef, &cfg->data[2], 18);
}

static void init_CCM_hsv(s16 *hue, u16 *sat)
{
	int i;

	for (i = 0; i < 24; i++) {
		hue[i] = 0;
		sat[i] = 0x40;
	}
}

static void init_SAT(SAT_PARA *p, const IQ_YCUVM10_CFG *ycuvm, const IQ_ADJUV_CFG *adjuv)
{
	p->u8SatAllStr = ycuvm->data[8];
	p->u8SatKillBySstr = adjuv->data[0x4c];
	p->u8SatKillByYstr = adjuv->data[0x34];
	memcpy(p->u8SatByY_SFT_Adv, &adjuv->data[0xc], 5);
	memcpy(p->u8SatByY_LUT_Adv, &adjuv->data[0x34], 6);
	memcpy(p->u8SatByS_SFT_Adv, &adjuv->data[0x16], 5);
	memcpy(p->u8SatByS_LUT_Adv, &adjuv->data[0x4c], 6);
}

/* First of six entries without attenuation. */
static void init_sat_thr(u8 *thr, const u8 *lut)
{
	int i;

	for (i = 0; i < 6; i++) {
		if (lut[i] == 0x80) {
			*thr = i;
			break;
		}
	}
}

static void init_OBC(OBC_PARA *p, const IQ_OBC_CFG *cfg)
{
	p->u16ValR = cfg->data[2];
	p->u16ValGr = cfg->data[4];
	p->u16ValGb = cfg->data[6];
	p->u16ValB = cfg->data[8];
}

static void init_CR(CR_PARA *p, const IQ_GE_CFG *ge, const IQ_ANTICT_CFG *antict)
{
	p->u8STR_L = ge->data[2];
	p->u16THR_L = U16_AT(ge, 4);
	p->u8STR_H = ge->data[6];
	p->u16THR_H = U16_AT(ge, 8);
	p->u8STR_V2 = 31 - antict->data[4];
	p->u16THR_V2 = antict->data[2];
}

static void init_SHP_local(SHP_LOCAL_PARA *p, const IQ_TwoDPK_CFG *cfg, int i)
{
	p->u16GAIN = U16_PTR(cfg, 0x8a)[i] - 8;
	p->u8STR = cfg->data[0x5a + i];
	p->u8NOISE_THR = cfg->data[0x72 + i];
	p->u16OVER = U16_PTR(cfg, 0x3a)[i];
	p->u16UNDER = U16_PTR(cfg, 0x4a)[i];
}

static void init_SHP(SHP_PARA *p, const IQ_TwoDPK_CFG *cfg)
{
	init_SHP_local(&p->EDGE, cfg, 0);
	init_SHP_local(&p->TEXTURE, cfg, 1);
	p->u16GAIN = U16_AT(cfg, 0xa);
	p->u8NOISE_STR = cfg->data[0x16a];
	p->u8NOISE_THR = cfg->data[0x168];
	memcpy(p->u8GAIN_LUT, &cfg->data[0x142], 16);
	p->bLUMA_EN = cfg->data[0x184];
	p->u16LUMA_BYPASS_THR = U16_AT(cfg, 0x188);
	p->u8Luma_LUT_STR = cfg->data[0x18a];
	memcpy(p->u8LUMA_LUT, &cfg->data[0x18c], 8);
}

static u8 init_yee_gain(u16 reg)
{
	return reg < 512 ? reg * 127 / 511 : (reg - 512) * 127 / 511 + 0x80;
}

static void init_SHP2(SHP2_PARA *p, const IQ_YEE_CFG *cfg)
{
	p->nEdgeCtrl.u8OverShootGain = cfg->data[0x10c];
	p->nEdgeCtrl.u8UnderShootGain = cfg->data[0x10e];
	p->nTextureCtrl.u8OverShootGain = init_yee_gain(U16_AT(cfg, 0x14));
	p->nTextureCtrl.u8UnderShootGain = init_yee_gain(U16_AT(cfg, 0x16));
	memcpy(p->nEdgeCtrl.u8CorLUT, &cfg->data[0xd2], 6);
	memcpy(p->nEdgeCtrl.u8SclLUT, &cfg->data[0xf4], 6);
	memcpy(p->nTextureCtrl.u8CorLUT, &cfg->data[0x2e], 6);
	memcpy(p->nTextureCtrl.u8SclLUT, &cfg->data[0x50], 6);
	memcpy(p->u8EdgeKillLUT, &cfg->data[0x72], 6);
	p->u8CornerReduce = cfg->data[0x9b];
	p->bDirEn = TRUE;
	p->u16SharpnessD = U16_AT(cfg, 0x1a);
	p->u16SharpnessUD = U16_AT(cfg, 0x18);
}

static void init_GMA(GMA_PARA *p, const IQ_GAMA_C2A_SC_CFG *cfg)
{
	memcpy(p->u16LUTR, &cfg->data[GAMA_R], GAMA_SIZE);
	memcpy(p->u16LUTG, &cfg->data[GAMA_G], GAMA_SIZE);
	memcpy(p->u16LUTB, &cfg->data[GAMA_B], GAMA_SIZE);
}

static void init_CSA(CSA_PARA *p, const IQ_IHC_CFG *ihc, const IQ_ICC_CFG *icc, const IQ_IBC_CFG *ibc)
{
	int i;

	p->CSAmode = CSA_MOD_MANUAL;
	p->u32GainHue = U16_AT(ihc, 4);
	p->u32GainSat = icc->data[6] & 1;
	p->u32GainLuma = ibc->data[6];
	for (i = 0; i < 16; i++) {
		p->u32HueLut[i] = 0x40;
		p->u32SatLut[i] = 0x10;
		p->u32LumaLut[i] = 0x20;
	}
}

static void init_NLM(NR_NLM_PARA *p, NR_NLM_PARA2 *p2, const IQ_NLM_CFG *cfg)
{
	p->u8STR = cfg->data[0x130];
	p->bLUMA_EN = cfg->data[0xee];
	p->bLSCREF_EN = cfg->data[0x94];
	p2->u8FilterLevel = 0;
	memset(p2->u8StrengthByY, 16, 16);
}

/* Hue as 7 bits and a sign, saturation with 6 bits after the point. */
static void init_HSV(s16 *hue, u16 *sat, const IQ_HSV_CFG *cfg)
{
	int i;

	for (i = 0; i < 24; i++) {
		hue[i] = cfg->data[2 + i] > 0x80 ? 0x80 - cfg->data[2 + i] : cfg->data[2 + i];
		sat[i] = cfg->data[0x32 + i];
	}
}

static void init_HSV2(HSV2_PARA *p, HSV2_UnitCCM *ccm, const IQ_HSV_CFG *cfg)
{
	init_HSV(p->Hue, p->Sat, cfg);
	init_CCM_hsv(p->Hue_byISO, p->Sat_byISO);
	p->GlobalSat = 0x40;
	init_CCM_hsv(ccm->Hue, ccm->Sat);
}

static void init_DPC(DPC_PARA *p, const IQ_DPC_CFG *cfg)
{
	p->u8HotPixEn = cfg->data[8];
	p->u8DarkPixEn = cfg->data[0xa];
	/* 12 to 8 bits */
	p->u16HotPixCompSlpoe = U16_AT(cfg, 0x50) * 255 >> 12;
	p->u16DakrPixCompSlpoe = U16_AT(cfg, 0x5a) * 255 >> 12;
	p->u16DPCTH = U16_AT(cfg, 0xc) * 255 >> 12;
}

static void init_RGBIR(RGBIR_PARA *p, const IQ_RGBIR_CFG *cfg)
{
	p->u8IrPosType = cfg->data[2];
	p->bRemovelEn = cfg->data[6];
	memcpy(p->Ratio_R, &cfg->data[0x16], 12);
	memcpy(p->Ratio_G, &cfg->data[0x22], 12);
	memcpy(p->Ratio_B, &cfg->data[0x2e], 12);
}

static void init_WDR_LOC(WDR_PARA *p)
{
	p->u8DarkGainLmtY = 0x80;
	p->u8DarkGainLmtC = 0x80;
	p->u8BrightGainLmtY = 0x80;
	p->u8BrightGainLmtC = 0x80;
	p->u8GlobalGainLmtY = 0x80;
	p->u16Strength = 1;
}

static void init_BDNR(BDNR_PARA *p, const IQ_BDNR_CFG *cfg)
{
	int gain = cfg->data[8] == 0 ? 3 : cfg->data[8] < 7 ? cfg->data[8] * 4 - 1 : 23;

	if (cfg->data[0xa] < 4)
		gain += cfg->data[0xa] - 3;
	p->u8DNR_Gain = MIN(gain, 23);
	memcpy(p->u8DNR_TBL_Y, &cfg->data[0xe], 16);
	memcpy(p->u8DNR_TBL_Luma, &cfg->data[0x4e], 8);
}

static void init_HDR16to12(HDR16to12_PARA *p, const IQ_HDR16to12_CFG *cfg)
{
	p->u16R_OFST = U16_AT(cfg, 0xa);
	p->u16G_OFST = U16_AT(cfg, 0xc);
	p->u16B_OFST = U16_AT(cfg, 0xe);
	p->u16STR = 100;
}

#define API20_INIT(api) \
	do { \
		(api).APIen = FALSE; \
		(api).APImode = M_AUTO; \
	} while (0)

/* Fills the settings of the API with what the IQ file has. */
static int pIQ_IQParaInit_API20(iq_handle_t *handle1, IQAPI20_t *handle2)
{
	static const u16 matrix[9] = {0x4d, 0x96, 0x1d, 0x3d5, 0x3ab, 0x80, 0x80, 0x395, 0x3eb};
	API20_IQ_CFG *cfg = &handle1->iq_api20;
	MSTAR_IQ_SUB *sub = &handle1->iq_sub;
	MSTAR_IQ *iq = &handle1->iq;
	NR_3D_PARA *nr;
	u16 blend[16], pk[16];
	int i, k, lev = 0;

	memcpy(cfg->FPN, iq->IQ_FPN, sizeof(cfg->FPN));
	memcpy(cfg->BSNR, iq->IQ_BSNR, sizeof(cfg->BSNR));
	memcpy(cfg->MCNR, iq->IQ_MCNR, sizeof(cfg->MCNR));
	memcpy(cfg->CCM, iq->IQ_CCM, sizeof(cfg->CCM));
	memcpy(cfg->CCM2, iq->IQ_CCM, sizeof(cfg->CCM2));
	memcpy(cfg->YCUVM10, iq->IQ_YCUVM10, sizeof(cfg->YCUVM10));
	memcpy(cfg->ADJUV, iq->IQ_ADJUV, sizeof(cfg->ADJUV));
	memcpy(cfg->OBC, iq->IQ_OBC, sizeof(cfg->OBC));
	memcpy(cfg->FCOLOR_0, iq->IQ_FalseColor, sizeof(cfg->FCOLOR_0));
	memcpy(cfg->GE_0, iq->IQ_GE, sizeof(cfg->GE_0));
	memcpy(cfg->GE_1, iq->IQ_ANTICT, sizeof(cfg->GE_1));
	memcpy(cfg->SpikeNR, iq->IQ_SpikeNR, sizeof(cfg->SpikeNR));
	memcpy(cfg->TwoDPK, iq->IQ_TwoDPK, sizeof(cfg->TwoDPK));
	memcpy(cfg->YEE, iq->IQ_YEE, sizeof(cfg->YEE));
	memcpy(cfg->ACLUT, iq->IQ_ACLUT, sizeof(cfg->ACLUT));
	memcpy(cfg->GAMA_C2A_SC, iq->IQ_GAMA_C2A_SC, sizeof(cfg->GAMA_C2A_SC));
	memcpy(cfg->YUVGAMA, iq->IQ_YUVGAMA, sizeof(cfg->YUVGAMA));
	memcpy(cfg->ACK, iq->IQ_ACK, sizeof(cfg->ACK));
	memcpy(cfg->IHC, iq->IQ_IHC, sizeof(cfg->IHC));
	memcpy(cfg->IHCICC, iq->IQ_IHCICC, sizeof(cfg->IHCICC));
	memcpy(cfg->ICC, iq->IQ_ICC, sizeof(cfg->ICC));
	memcpy(cfg->IBC, iq->IQ_IBC, sizeof(cfg->IBC));
	memcpy(cfg->NLM, iq->IQ_NLM, sizeof(cfg->NLM));
	memcpy(cfg->DPC, iq->IQ_DPC, sizeof(cfg->DPC));
	memcpy(cfg->HSV, iq->IQ_HSV, sizeof(cfg->HSV));
	memcpy(cfg->HSV2, iq->IQ_HSV, sizeof(cfg->HSV2));
	memcpy(cfg->RGBIR, iq->IQ_RGBIR, sizeof(cfg->RGBIR));
	memcpy(cfg->XNR, iq->IQ_XNR, sizeof(cfg->XNR));
	memcpy(cfg->BDNR, iq->IQ_BDNR, sizeof(cfg->BDNR));
	memcpy(cfg->HDR16to12, iq->IQ_HDR16to12, sizeof(cfg->HDR16to12));
	memcpy(&cfg->COLORTRANS, &iq->IQ_COLORTRANS, sizeof(cfg->COLORTRANS));
	for (i = 0; i < IQ_NUM; i++) {
		memcpy(&cfg->WDR_LOC[i], &iq->IQ_WDR_LOC, sizeof(cfg->WDR_LOC[i]));
		memset(&cfg->HSV2_byISO[i].data[2], 0, 24);
		memset(&cfg->HSV2_byISO[i].data[0x32], 0x40, 24);
		memset(&cfg->HSV2_UnitCCM[i].data[2], 0, 24);
		memset(&cfg->HSV2_UnitCCM[i].data[0x32], 0x40, 24);
	}
	memset(&handle2->BYPASS, 0, sizeof(handle2->BYPASS));

	API20_INIT(handle2->FPN);
	init_FPN(&handle2->FPN.paraAPI_M.paraAPI, &sub->IQ_FPN);
	API20_INIT(handle2->NRBayer);
	init_BSNR(&handle2->NRBayer.paraAPI_M.paraAPI, &sub->IQ_BSNR);
	API20_INIT(handle2->YUVGMA);
	init_YUVGAMA(&handle2->YUVGMA.paraAPI_M.paraAPI, &sub->IQ_YUVGAMA);
	API20_INIT(handle2->NRDeSpike);
	init_SpikeNR(&handle2->NRDeSpike.paraAPI_M.paraAPI, &sub->IQ_SpikeNR);

	API20_INIT(handle2->NR3D);
	handle2->NR3D.Advance = FALSE;
	nr = &handle2->NR3D.paraAPI_M.paraAPI;
	init_NR3D(nr, &sub->IQ_MCNR, &sub->IQ_NLM, &sub->IQ_XNR, &sub->IQ_ACLUT);
	nr->u8C_TF_STR = 0;
	nr->u8C_TF_STR_BY_LY = 0;
	nr->u8C_TF_STR_SMOOTH = 0;
	nr->u8Y_TF_STR = 0;
	nr->u8Y_TF_STR_BY_LY = 0;
	nr->u8Y_TF_STR_SMOOTH = 0;
	nr->u8Y_TF_STR_Adv = 0;
	nr->u8C_TF_STR_Adv = 0;
	nr->u8Y_BLEND_MOTION_TH = 3;
	nr->u8Y_BLEND_STILL_TH = 10;
	nr->u8Y_BLEND_MOTION_WEI = 16;
	nr->u8Y_BLEND_OTHER_WEI = 16;
	nr->u8Y_BLEND_STILL_WEI = 16;
	nr->u8Y_PK_MOTION_TH = 3;
	nr->u8Y_PK_STILL_TH = 10;
	nr->u8Y_PK_MOTION_WEI = 128;
	nr->u8Y_PK_OTHER_WEI = 128;
	nr->u8Y_PK_STILL_WEI = 128;

	API20_INIT(handle2->CCM);
	handle2->CCM.paraAPI_A.ISO_BPen = FALSE;
	init_CCM(handle2->CCM.paraAPI_M.u16Coef, &sub->IQ_CCM);
	init_CCM_hsv(handle2->CCM.paraAPI_M.s16HsvHue, handle2->CCM.paraAPI_M.u16HsvSat);
	API20_INIT(handle2->CCM2);
	handle2->CCM2.paraAPI_A.ISO_BPen = FALSE;
	init_CCM(handle2->CCM2.paraAPI_M.u16Coef, &sub->IQ_CCM);
	handle2->CCM2.paraAPI_M.u8CCMSat = 100;
	API20_INIT(handle2->SAT);
	handle2->SAT.Advance = FALSE;
	init_SAT(&handle2->SAT.paraAPI_M.paraAPI, &sub->IQ_YCUVM10, &sub->IQ_ADJUV);
	handle2->SAT.paraAPI_M.paraAPI.u8SatByYthr = 0;
	handle2->SAT.paraAPI_M.paraAPI.u8SatBySthr = 0;
	API20_INIT(handle2->OBC);
	init_OBC(&handle2->OBC.paraAPI_M.paraAPI, &sub->IQ_OBC);
	API20_INIT(handle2->FCOLOR);
	handle2->FCOLOR.paraAPI_M.paraAPI.u8STR = sub->IQ_FalseColor.data[6];
	API20_INIT(handle2->CR);
	init_CR(&handle2->CR.paraAPI_M.paraAPI, &sub->IQ_GE, &sub->IQ_ANTICT);
	API20_INIT(handle2->SHP);
	init_SHP(&handle2->SHP.paraAPI_M.paraAPI, &sub->IQ_TwoDPK);
	API20_INIT(handle2->BRI);
	handle2->BRI.paraAPI_M.paraAPI.u32level = 50;
	API20_INIT(handle2->LIG);
	handle2->LIG.paraAPI_M.paraAPI.u32level = 50;
	API20_INIT(handle2->CST);
	handle2->CST.paraAPI_M.paraAPI.u32level = 50;
	API20_INIT(handle2->GMA);
	init_GMA(&handle2->GMA.paraAPI_M.paraAPI, &sub->IQ_GAMA_C2A_SC);
	API20_INIT(handle2->CTG);
	handle2->CTG.paraAPI_M.paraAPI.bEn = FALSE;
	API20_INIT(handle2->CSA);
	init_CSA(&handle2->CSA.paraAPI_M.paraAPI, &sub->IQ_IHC, &sub->IQ_ICC, &sub->IQ_IBC);
	API20_INIT(handle2->NRNlm);
	init_NLM(&handle2->NRNlm.paraAPI_M.paraAPI, &handle2->NRNlm.paraAPI_M2.paraAPI, &sub->IQ_NLM);
	API20_INIT(handle2->HSV);
	init_HSV(handle2->HSV.paraAPI_M.paraAPI.Hue, handle2->HSV.paraAPI_M.paraAPI.Sat, &sub->IQ_HSV);
	API20_INIT(handle2->HSV2);
	init_HSV2(&handle2->HSV2.paraAPI_M.paraAPI, &handle2->HSV2.M_UnitCCM, &sub->IQ_HSV);
	API20_INIT(handle2->SHP2);
	init_SHP2(&handle2->SHP2.paraAPI_M.paraAPI, &sub->IQ_YEE);
	API20_INIT(handle2->DPC);
	init_DPC(&handle2->DPC.paraAPI_M.paraAPI, &sub->IQ_DPC);
	API20_INIT(handle2->RGBIR);
	init_RGBIR(&handle2->RGBIR.paraAPI_M.paraAPI, &sub->IQ_RGBIR);
	API20_INIT(handle2->WDR_LOC);
	init_WDR_LOC(&handle2->WDR_LOC.paraAPI_M.paraAPI);
	API20_INIT(handle2->BDNR);
	memset(&handle2->BDNR.paraAPI_M.paraAPI, 0, sizeof(BDNR_PARA));
	API20_INIT(handle2->HDR16to12);
	init_HDR16to12(&handle2->HDR16to12.paraAPI_M.paraAPI, &sub->IQ_HDR16to12);

	for (i = 0; i < IQ_NUM; i++) {
		init_FPN(&handle2->FPN.paraAPI_A.paraAPI[i], &iq->IQ_FPN[i]);
		init_BSNR(&handle2->NRBayer.paraAPI_A.paraAPI[i], &iq->IQ_BSNR[i]);
		init_YUVGAMA(&handle2->YUVGMA.paraAPI_A.paraAPI[i], &iq->IQ_YUVGAMA[i]);
		init_SpikeNR(&handle2->NRDeSpike.paraAPI_A.paraAPI[i], &iq->IQ_SpikeNR[i]);

		nr = &handle2->NR3D.paraAPI_A.paraAPI[i];
		init_NR3D(nr, &iq->IQ_MCNR[i], &iq->IQ_NLM[i], &iq->IQ_XNR[i], &iq->IQ_ACLUT[i]);
		init_tf_str(&iq->IQ_MCNR[i].data[0x58], iq->IQ_MCNR[i].data[0x4a], &lev, &nr->u8Y_TF_STR, &nr->u8Y_TF_STR_SMOOTH);
		init_tf_str(&iq->IQ_MCNR[i].data[0x78], iq->IQ_MCNR[i].data[0x4c], &lev, &nr->u8C_TF_STR, &nr->u8C_TF_STR_SMOOTH);
		nr->u8Y_TF_STR_Adv = nr->u8Y_TF_STR;
		nr->u8C_TF_STR_Adv = nr->u8C_TF_STR;
		nr->u8Y_TF_STR_BY_LY = init_by_ly(&iq->IQ_MCNR[i].data[0x98]);
		nr->u8C_TF_STR_BY_LY = init_by_ly(&iq->IQ_MCNR[i].data[0xa8]);
		for (k = 0; k < 16; k++) {
			blend[k] = iq->IQ_NLM[i].data[0x134 + k];
			pk[k] = U16_PTR(&iq->IQ_ACLUT[i], 0x24)[k] >> 1;
		}
		init_ramp(blend, &nr->u8Y_BLEND_MOTION_WEI, &nr->u8Y_BLEND_OTHER_WEI, &nr->u8Y_BLEND_STILL_WEI,
			  &nr->u8Y_BLEND_MOTION_TH, &nr->u8Y_BLEND_STILL_TH);
		init_ramp(pk, &nr->u8Y_PK_MOTION_WEI, &nr->u8Y_PK_OTHER_WEI, &nr->u8Y_PK_STILL_WEI,
			  &nr->u8Y_PK_MOTION_TH, &nr->u8Y_PK_STILL_TH);

		/* The first set holds the thresholds of all. */
		handle2->CCM.paraAPI_A.paraAPI[i].u16CCTthr = U16_PTR(&iq->IQ_CCM[0], 0x16)[i];
		init_CCM(handle2->CCM.paraAPI_A.paraAPI[i].u16Coef, &iq->IQ_CCM[i]);
		init_CCM_hsv(handle2->CCM.paraAPI_A.paraAPI[i].s16HsvHue, handle2->CCM.paraAPI_A.paraAPI[i].u16HsvSat);
		handle2->CCM2.paraAPI_A.paraAPI[i].u16CCTthr = U16_PTR(&iq->IQ_CCM[0], 0x16)[i];
		init_CCM(handle2->CCM2.paraAPI_A.paraAPI[i].u16Coef, &iq->IQ_CCM[i]);
		handle2->CCM2.paraAPI_A.paraAPI[i].u8CCMSat = 100;

		init_SAT(&handle2->SAT.paraAPI_A.paraAPI[i], &iq->IQ_YCUVM10[i], &iq->IQ_ADJUV[i]);
		init_sat_thr(&handle2->SAT.paraAPI_A.paraAPI[i].u8SatBySthr, &iq->IQ_ADJUV[i].data[0x4c]);
		init_sat_thr(&handle2->SAT.paraAPI_A.paraAPI[i].u8SatByYthr, &iq->IQ_ADJUV[i].data[0x34]);
		init_OBC(&handle2->OBC.paraAPI_A.paraAPI[i], &iq->IQ_OBC[i]);
		handle2->FCOLOR.paraAPI_A.paraAPI[i].u8STR = iq->IQ_FalseColor[i].data[6];
		init_CR(&handle2->CR.paraAPI_A.paraAPI[i], &iq->IQ_GE[i], &iq->IQ_ANTICT[i]);
		init_SHP(&handle2->SHP.paraAPI_A.paraAPI[i], &iq->IQ_TwoDPK[i]);
		handle2->BRI.paraAPI_A.paraAPI[i].u32level = 50;
		handle2->LIG.paraAPI_A.paraAPI[i].u32level = 50;
		handle2->CST.paraAPI_A.paraAPI[i].u32level = 50;
		init_GMA(&handle2->GMA.paraAPI_A.paraAPI[i], &iq->IQ_GAMA_C2A_SC[i]);
		handle2->CTG.paraAPI_A.paraAPI[i].bEn = FALSE;
		init_CSA(&handle2->CSA.paraAPI_A.paraAPI[i], &iq->IQ_IHC[i], &iq->IQ_ICC[i], &iq->IQ_IBC[i]);
		init_NLM(&handle2->NRNlm.paraAPI_A.paraAPI[i], &handle2->NRNlm.paraAPI_A2.paraAPI[i], &iq->IQ_NLM[i]);
		init_HSV(handle2->HSV.paraAPI_A.paraAPI[i].Hue, handle2->HSV.paraAPI_A.paraAPI[i].Sat, &iq->IQ_HSV[i]);
		init_HSV2(&handle2->HSV2.paraAPI_A.paraAPI[i], &handle2->HSV2.A_UnitCCM[i], &iq->IQ_HSV[i]);
		init_SHP2(&handle2->SHP2.paraAPI_A.paraAPI[i], &iq->IQ_YEE[i]);
		init_DPC(&handle2->DPC.paraAPI_A.paraAPI[i], &iq->IQ_DPC[i]);
		init_RGBIR(&handle2->RGBIR.paraAPI_A.paraAPI[i], &iq->IQ_RGBIR[i]);
		init_WDR_LOC(&handle2->WDR_LOC.paraAPI_A.paraAPI[i]);
		init_BDNR(&handle2->BDNR.paraAPI_A.paraAPI[i], &iq->IQ_BDNR[i]);
		init_HDR16to12(&handle2->HDR16to12.paraAPI_A.paraAPI[i], &iq->IQ_HDR16to12[i]);
	}

	handle2->COLORTRANS.APIen = FALSE;
	handle2->COLORTRANS.paraAPI_M.paraAPI.u16Y_OFST = 0;
	handle2->COLORTRANS.paraAPI_M.paraAPI.u16U_OFST = 0;
	handle2->COLORTRANS.paraAPI_M.paraAPI.u16V_OFST = 0;
	memcpy(handle2->COLORTRANS.paraAPI_M.paraAPI.u16Matrix, matrix, sizeof(matrix));
	return 0;
}

static void pIQ_IQParaInit(iq_handle_t *handle)
{
	IQ_AAA_INFO *info = &handle->iq_info3a;
	FEATURE_IQ_WDR *wdr = &handle->feature_iq.wdr;
	u32 i, ind;

	info->iso = 0;
	info->lv = 0;
	info->iq_ind_now = 0;
	info->iq_ind_past1 = 0;
	info->iq_ind_past2 = 0;
	info->iq_ind_past3 = 0;
	info->ir_ind_now = 0;
	info->iso_ind_now = 0;
	info->iriso_ind_now = 0;
	info->iq_do_noise = 0;
	info->iq_do_color = 0;
	info->iq_do_lutload = 0;
	info->iq_api_forceML = 0;
	info->temp_pre = 0;
	info->temp_now = 0;
	info->temp_ind_pre = 0;
	info->temp_ind_now = 0;
	info->cct_gainR = 1024;
	info->cct_gainB = 1024;
	info->cct_ind_pre = 1;
	info->cct_ind_now = 1;
	info->cct_ind_alsc_pre = 1;
	info->cct_ind_alsc_now = 1;
	info->cct_pre = 5000;
	info->cct_smo = 5000;
	info->cct_now = 5000;
	info->cct_now_WB = 5000;
	memset(info->cct_thr, 0, sizeof(info->cct_thr));
	info->cct_thr[0] = 2500;
	info->cct_thr[1] = 3500;
	info->cct_thr[2] = 6000;
	for (i = 0; i < 16; i++)
		info->cct_indm[i] = i;
	info->cct_newLow = 0;
	memset(info->cct_smooth, 0, sizeof(info->cct_smooth));
	info->Gain_previous = 0;
	info->Gain_present = 0;
	info->AEGain_past1 = 0;
	info->AEGain_past2 = 0;
	info->AEGain_now = 0;
	info->IQ_OpMode = 0;
	info->ForceISO = 0;
	info->ForceISOind = 0;
	info->ForceTrig = 0;
	info->ForceTrigMod = 0;
	info->ForceTrigId = 0;
	info->doMLoad = IQ_ML_BP;
	info->doUVCheck = IQ_OFF;
	info->OMXmod = ENU_ML_NORMAL;
	info->IQ_ParaMode = IQ_PMOD_NOR;
	info->IQ_ApiMode = IQ_API_20;
	info->APITrigger = 0;
	memset(info->doAPI, 0, sizeof(info->doAPI));
	handle->doChromaTrans = 15;

	IQAPI20_iq_buf_init(&handle->IQAPI20);
	handle->pIQ_GetParamFromCfg(handle);
	ind = info->iq_ind_now;
	handle->iq_sub.GainTbl = handle->iq.GainTbl0[ind];
	handle->iq_sub.iqSwitch = handle->iq.iqSwitch[ind];

	wdr->WDR_enable = 0;
	wdr->WDR_enable_pre_state = 0;
	wdr->WDR_level = 0;
	wdr->WDR_stable = 1;
	cfg_getcfgbyenum(0x2e5, &wdr->bLevelCtrlByAE);
	cfg_getcfgbyenum(0x2e6, wdr->uLevelMinMax);
	memcpy(handle->wdr_para.WDR_Para, &handle->iq_sub.IQ_DLC.data[0x8a], sizeof(handle->wdr_para.WDR_Para));
	memcpy(handle->wdr_para.WDR_calc, &handle->iq_sub.IQ_DLC.data[0x8a], sizeof(handle->wdr_para.WDR_calc));
	memcpy(wdr->para.WDR_Para, &handle->iq_sub.IQ_DLC.data[0x8a], sizeof(wdr->para.WDR_Para));
	memcpy(wdr->para.WDR_calc, &handle->iq_sub.IQ_DLC.data[0x8a], sizeof(wdr->para.WDR_calc));
	handle->uMVDbgLev = 0;
	feature_iq_init(&handle->feature_iq);
	IQAPI20_iq_init(&handle->IQAPI20);
	pIQ_IQParaInit_API20(handle, &handle->IQAPI20);

	handle->uIQDbgLev = 0;
	handle->uIQPPShowAPI = 0;
	handle->uIQPPen = 0;
	handle->uIQPPen_CFG = 0;
	handle->uIQPPen_PROP = 0;
	handle->uIQPPdo_BlkId = ENU_BLKMAX;
	handle->uIQPPdo_BlkId_PROP = ENU_BLKMAX;
	handle->uIQPPdo_BlkId_CFG = ENU_BLKMAX;
	handle->uIQPPara_lev = 0;
	handle->uIQPPara_lev_PROP = 0;
	handle->uIQPPara_lev_CFG = 0;
	handle->uIQPPdo_API = 0;
	handle->uIQapi_reset = 0;
	handle->uAutoIQ = 1;
	handle->uTblScale = 16;
	handle->uinter = 1;
	handle->uinter_api = 1;
	memset(handle->u2IRindexThrd, 0, sizeof(handle->u2IRindexThrd));
	handle->u2IRindexThrd[0] = 45;
	handle->u2IRindexThrd[1] = 63;
	handle->u2IRindexThrd[2] = 71;
	handle->u2IRindexThrd[3] = 150;
	handle->u2IRindexThrd[4] = 200;
	handle->bAutoDayNightSwitch = FALSE;
	handle->i4AutoDayNightSwitch_BV_Thrd = -1;
	handle->i4AutoDayNightSwitch_AWB_ref_Thrd = -1;
	handle->u2AutoDayNightSwitch_BV_Stable = 15000;
	handle->u2AutoDayNightSwitch_Count_Stable = 10;
	IQ_Set_InterpSet_CFG(handle, handle->iq_interp, 1);
	ISP_VERBOSE("[%s] ENU_PARAINTER-->IQ_NORMAL_CTRL!!!!", __func__);
}

void pIQ_InitHandle(iq_handle_t *handle)
{
	handle->pIQ_Callback = iq_auto_sync;
	handle->pIQ_GetOBCCALIB = iq_app_get_obc_calib;
	handle->pIQ_GetLINEARLUT = iq_app_get_Linearity_lut;
	handle->pIQ_SetOBC = iq_app_set_obc;
	handle->pIQ_GetOBC = iq_app_get_obc;
	handle->pIQ_SetDynamicDP = iq_app_set_dynamicDP;
	handle->pIQ_GetDynamicDP = iq_app_get_dynamicDP;
	handle->pIQ_SetCrossTalk = iq_app_set_crosstalk;
	handle->pIQ_GetCrossTalk = iq_app_get_crosstalk;
	handle->pIQ_SetFalseColor = iq_app_set_falsecolor;
	handle->pIQ_GetFalseColor = iq_app_get_falsecolor;
	handle->pIQ_GetNR3D = iq_app_get_nr3d;
	handle->pIQ_SetNR3D = iq_app_set_nr3d;
	handle->pIQ_SetNR2D = iq_app_set_nr2d;
	handle->pIQ_GetNR2D = iq_app_get_nr2d;
	handle->pIQ_SetRGBmatrix = iq_app_set_RGBmatrix;
	handle->pIQ_GetRGBmatrix = iq_app_get_RGBmatrix;
	handle->pIQ_SetUVmatrix = iq_app_set_UVmatrix;
	handle->pIQ_GetUVmatrix = iq_app_get_UVmatrix;
	handle->pIQ_SetUVeffect = iq_app_set_UVeffect;
	handle->pIQ_GetUVeffect = iq_app_get_UVeffect;
	handle->pIQ_SetColorTone = iq_app_set_ColorTone;
	handle->pIQ_GetColorTone = iq_app_get_ColorTone;
	handle->pIQ_SetSaturation = iq_app_set_saturation;
	handle->pIQ_SetBrightness = iq_app_set_brightness;
	handle->pIQ_GetSaturation = iq_app_get_saturation;
	handle->pIQ_GetBrightness = iq_app_get_brightness;
	handle->pIQ_SetGamma = iq_app_set_gamma;
	handle->pIQ_GetGamma = iq_app_get_gamma;
	handle->pIQ_SetGammaLUT = iq_app_set_gamma_lut;
	handle->pIQ_GetGammaLUT = iq_app_get_gamma_lut;
	handle->pIQ_SetLightness = iq_app_set_lightness;
	handle->pIQ_GetLightness = iq_app_get_lightness;
	handle->pIQ_SetContrast = iq_app_set_contrast;
	handle->pIQ_GetContrast = iq_app_get_contrast;
	handle->pIQ_SetSharpness = iq_app_set_sharpness;
	handle->pIQ_GetSharpness = iq_app_get_sharpness;
	handle->pIQ_GetDefog = iq_app_get_defog;
	handle->pIQ_SetDefog = iq_app_set_defog;
	handle->pIQ_SetALSC = iq_app_set_alsc;
	handle->pIQ_GetALSC = iq_app_get_alsc;
	handle->pIQ_SetDRC = iq_app_set_drc;
	handle->pIQ_GetDRC = iq_app_get_drc;
	handle->pIQ_SetIQMode = iq_app_set_paramode;
	handle->pIQ_GetIQMode = iq_app_get_paramode;
	handle->pIQ_SetCSA = iq_app_set_csa;
	handle->pIQ_GetCSA = iq_app_get_csa;
	handle->pIQ_SetSmooth = iq_app_set_denoise;
	handle->pIQ_SetImageEffect = iq_app_set_image_effect;
	handle->pIQ_SetSceneMode = iq_app_set_scene_mode;
	handle->pIQ_doAPI20_CHK = pIQ_doAPI20_CHK;
	handle->pIQ_SetMode = iq_set_mode;
	handle->pIQ_ChangeIQTable = iq_app_switch_setting;
	handle->pIQ_ApplyLSC = iq_set_lsc;
	handle->pIQ_ISOIndexGet = pIQ_ISOIndexGet;
	handle->pIQ_GetAPIVersion = pIQ_GetAPIVersion;
	handle->pIQ_ALSC_MirrorFlipTbl = pIQ_ALSC_MirrorFlipTbl;
	handle->pIQ_SetIQParaInitStatus = pIQ_SetIQParaInitStatus;
	handle->pIQ_GetIQParaInitStatus = pIQ_GetIQParaInitStatus;
	handle->pIQ_SetIQParaInter = pIQ_SetIQParaInter;
	handle->pIQ_GetIQParaInter = pIQ_GetIQParaInter;
	handle->pIQ_GetYUVHisto = pIQ_GetYUVHisto;
	handle->pIQ_GetDebugInfo = pIQ_GetDebugInfo;
	handle->pIQ_SetDebugInfoByItem = pIQ_SetDebugInfoByItem;
	handle->pIQ_GetDebugInfoByItem = pIQ_GetDebugInfoByItem;
	handle->pIQ_GetParamFromCfg = pIQ_GetParamFromCfg;
	handle->pIQ_SetParamToCfg = pIQ_SetParamToCfg;
	handle->pIQ_GetIsoInd = pIQ_GetIsoInd;
	handle->pIQ_SetIsoInd = pIQ_SetIsoInd;
	handle->pIQ_GetParaMode = pIQ_GetParaMode;
	handle->pIQ_SetParaMode = pIQ_SetParaMode;
	handle->pIQ_GetApiMode = pIQ_GetApiMode;
	handle->pIQ_SetApiMode = pIQ_SetApiMode;
	handle->pIQ_ApiReset = pIQ_ApiReset;
	handle->pIQ_LogOutParamInIQHandle = pIQ_LogOutParamInIQHandle;
	handle->pIQ_ParamSetSwitch = pIQ_ParamSetSwitch;
	handle->pIQ_ParamGetSwitch = pIQ_ParamGetSwitch;
	handle->pIQ_OMXParaSetSwitch = pIQ_OMXParaSetSwitch;
	handle->pIQ_IQTrigger = pIQ_IQTrigger;
	handle->pIQ_Trigger_ALL = pIQ_Trigger_ALL;
	handle->pIQ_Trigger_ISO_ALL = pIQ_Trigger_ISO_ALL;
	handle->pIQ_Trigger_FORCE_ML = pIQ_Trigger_FORCE_ML;
	handle->pIQ_Trigger_CCT = pIQ_Trigger_CCT;
	handle->pIQ_Trigger_MOT = pIQ_Trigger_MOT;
	handle->pIQ_Trigger_TEMP = pIQ_Trigger_TEMP;
	handle->pIQ_Trigger_APIIQ = pIQ_Trigger_APIIQ;
	handle->pIQ_ParamInit = pIQ_IQParaInit;
	handle->pIQ_TESTPIN = pIQ_TESTPIN;
}

static void iq_handle_setup(iq_handle_t *handle, isp_hal_handle_t *isp, camsensor_handle_t *sensor)
{
	user_iq_adjust_t *user = &handle->user_iq;

	pIQ_SetIQParaInitStatus(handle, FALSE);
	handle->isp = isp;
	handle->sensor = sensor;
	handle->syst_iq.prv_gain = 0;
	handle->syst_iq.curr_gain_level = 0;
	user->scene_mode = 0;
	user->defog_api.enable = 0;
	user->defog_api.mode = 1;
	user->defog_api.auto_level = 255;
	user->defog_api.manual_level = 255;
	user->drc_api.bEnable = 0;
	user->drc_api.u32WhiteLevel = 1023;
	user->drc_api.u32BlackLevel = 0;
	user->drc_api.u32Asymmetry = 20;
	user->drc_api.u32BrigntEnhance = 160;
	user->drc_api.eMode = 1;
	user->drc_api.u32ManualLevel = 255;
	user->drc_api.u32AutoLevel = 255;
	memset(user->Do_Effect, 0, sizeof(user->Do_Effect));
	pIQ_InitHandle(handle);
	pIQ_IQParaInit(handle);
	pIQ_SetIQParaInitStatus(handle, TRUE);
}

/* Creates the handle, or sets the existing one up for another sensor. */
int iq_handle_init(iq_handle_t **handle, isp_hal_handle_t *isp, camsensor_handle_t *sensor)
{
	scl_hal_handle_t *scl_handle = NULL;
	iq_handle_t *iq;
	int rc = 0, ret = 0;

	pthread_mutex_lock(&gOpenCloseBarrier);
	if (iq_singleton == NULL) {
		iq_singleton = IspSysCalloc(1, sizeof(iq_handle_t));
		if (iq_singleton == NULL) {
			*handle = NULL;
			pthread_mutex_unlock(&gOpenCloseBarrier);
			return 1;
		}
		iq = iq_singleton;
		scl_handle_init(&scl_handle, NULL);
		iq->scl = scl_handle;
		iq_handle_setup(iq, isp, sensor);
		if (sensor->isp_type == CAMSENSOR_ISP_EXT) {
			if (filemgr_get_file_path_name(&g_file_mgr, 1, iq->IQ_filename) < 0) {
				ret = 4;
				memcpy(&iq->iq, &default_iq, sizeof(iq->iq));
			}
			rc = isp->pHal_RegCallback(isp, ISP_CB_VS, ISP_CB_FUNC, iq_auto_do_calc, iq);
			if (rc)
				goto err_vs;
			rc = isp->pHal_RegCallback(isp, ISP_CB_VS, ISP_CB_FUNC, iq_auto_sync, iq);
			if (rc)
				goto err_sync;
		}
	} else {
		iq = iq_singleton;
		*handle = iq;
		isp->pHal_UnRegCallback(isp, ISP_CB_VE, iq->pIQ_Callback);
		iq_handle_setup(iq, isp, sensor);
		iq->sensor->sen_ctl.sen_GetOrien(iq->sensor, &iq->orit_cur);
		iq->sensor->sen_ctl.sen_GetOrien(iq->sensor, &iq->orit_pre);
		rc = isp->pHal_RegCallback(isp, ISP_CB_VE, ISP_CB_FUNC, iq->pIQ_Callback, iq);
		if (rc)
			goto err_sync;
		rc = isp->pHal_RegCallback(isp, ISP_CB_VS, ISP_CB_FUNC, iq_auto_do_calc, iq);
		if (rc)
			goto err_vs;
	}

	cfg_getcfgbyenum(0x100, &rc);
	printf("\nIQ file name = %s, Parameter Version = %d\n\n", iq->IQ_filename, rc);
	*handle = iq;
	iq->iq_op = IQ_OP_RUN;
	if (iq->sensor && iq->sensor->sen_ctl.sen_RegIQHandle)
		iq->sensor->sen_ctl.sen_RegIQHandle(iq->sensor, iq);
	else
		ISP_ERR("[%s] sen_RegIQHandle is NULL, cannot register iq handle!", __func__);
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return ret;

err_sync:
	ISP_ERR("[%s] Cannot register IQ to ISP_CB_VS\n", __func__);
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return -1;
err_vs:
	ISP_ERR("\n\n\n[%s] Cannot register IQ to ISP_CS_VS\n\n\n\n", __func__);
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return -1;
}

int iq_handle_release(iq_handle_t *handle)
{
	pthread_mutex_lock(&gOpenCloseBarrier);
	if (handle->sensor->isp_type == CAMSENSOR_ISP_EXT) {
		handle->isp->pHal_UnRegCallback(handle->isp, ISP_CB_VS, handle->pIQ_Callback);
		handle->isp->pHal_UnRegCallback(handle->isp, ISP_CB_VS, iq_auto_do_calc);
	}
	scl_handle_release(iq_singleton->scl);
	iq_singleton = NULL;
	IspSysFree(handle);
	pthread_mutex_unlock(&gOpenCloseBarrier);
	return 0;
}
