/*
 * Local wide dynamic range: a target and a gain for each part of the picture,
 * from the statistics of the exposure control.
 */
#include <stdio.h>
#include <string.h>
#include "camlog.h"
#include "msiomap.h"
#include "algo_mgr.h"
#include "iq_utility.h"
#include "isp_sys_api.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Lens shading: 61 x 69 places, 4 to an entry of 16 bytes. */
#define NLM_SRAM_ENTRY 1104
#define NLM_SRAM_ENTRY_SIZE 16
#define NLM_SRAM_LINE 16
#define NLM_GAIN_MAX 1700

#define WDR_WIN 16
#define WDR_WIN_EXT (WDR_WIN + 2)
#define WDR_TBL_NUM 1024

/* Places in IQ_WDR_LOC_CFG. */
#define WDR_LOC_HIST 52
#define WDR_LOC_CURVE 60
#define WDR_LOC_MAX_GAIN 100
#define WDR_LOC_Y_TBL 182
#define WDR_LOC_TARGET_TBL 1478

/* The green table in IQ_GAMA_C2A_SC_CFG. */
#define GAMMA_G(cfg) ((u16 *)&(cfg)->data[514])

static inline int nlm_level(int gain)
{
	int diff = NLM_GAIN_MAX - gain;

	return (float)ABS(diff) / 676.0f * 16.0f + 0.0f;
}

/* A stronger noise filter where the lens shading correction amplifies more. */
ST_IOCTL_VIP_NLM_SRAM_CONFIG NLM_RegionGain_Autodownload(u16 *u16GainGLut)
{
	static unsigned long long u64MIU_Addr;
	static unsigned long long u64Vir_Addr;
	static bool bCreateNewBuffer = 1;
	ST_IOCTL_VIP_NLM_SRAM_CONFIG config;
	CalibMemIfo table_memory;
	int level[4];
	u8 *entry;
	int i, k, last;

	if (bCreateNewBuffer) {
		memset(&table_memory.meminfo, 0, sizeof(table_memory.meminfo));
		strcpy(table_memory.meminfo.name, "ISP_NLM_MEM");
		table_memory.meminfo.length = NLM_SRAM_ENTRY * NLM_SRAM_ENTRY_SIZE;
		MsInitPhyVirBuffer((DMA_MEM_INFO *)&table_memory);
		u64MIU_Addr = table_memory.pPhyAddr;
		u64Vir_Addr = table_memory.pVirAddr;
		bCreateNewBuffer = 0;
	}

	entry = (u8 *)(unsigned long)u64Vir_Addr;
	for (i = 0; i < NLM_SRAM_ENTRY; i++) {
		/* The last entry of a line has one place only; the rest of it is not cleared. */
		last = i % NLM_SRAM_LINE == NLM_SRAM_LINE - 1;
		for (k = 0; k < 4; k++)
			level[k] = k == 0 || !last ? nlm_level(*u16GainGLut++) : 0;
		entry[0] = (level[3] & 0x1f) + (level[2] << 5);
		entry[1] = (level[0] << 7) + (level[1] << 2) + ((level[2] >> 3) & 3);
		entry[2] = (level[0] >> 1) & 0xf;
		if (!last)
			memset(&entry[3], 0, NLM_SRAM_ENTRY_SIZE - 3);
		entry += NLM_SRAM_ENTRY_SIZE;
	}

	config.bEn = 1;
	config.u32Baseadr = u64MIU_Addr;
	config.u32viradr = u64Vir_Addr;
	return config;
}

/* Divide size in num steps; the remainder goes to every interval-th step. */
static inline void set_steps(u32 *step, u32 num, u32 size)
{
	u32 width = size / num;
	u32 rest = size - width * num;
	u32 interval = 0;
	u32 add = 0;
	u32 i;

	if (rest != 0)
		interval = (float)num / (float)rest + 0.5;
	for (i = 0; i < num; i++) {
		step[i] = i * width + add;
		if (interval != 0 && i % interval == 0)
			add++;
	}
	step[num] = size - 1;
}

void SetNthWin(u32 *u4StepX, u32 *u4StepY, u32 u4NumX, u32 u4NumY, u32 u4ACCSizeX, u32 u4ACCSizeY)
{
	set_steps(u4StepX, u4NumX, MAX((s32)u4ACCSizeX, 0));
	set_steps(u4StepY, u4NumY, MAX((s32)u4ACCSizeY, 0));
}

/* The average luminance after the gamma curve, for u4NumX x u4NumY windows. */
void pAE_CalLumY_AfterGamma(ISP_AE_AVGS *strAE_statis_IN, IQ_GAMA_C2A_SC_CFG *strIQGamma, IQ_DLC_CFG *strIQDLC,
			    u16 *u4LumY_OUT, u16 *u4LumYNoGamma_OUT, u16 u4NumX, u16 u4NumY)
{
	static s32 MAX_WIDTH;
	static s32 MAX_HEIGHT;
	static u32 u4StepX[17];
	static u32 u4StepY[17];
	u32 count[u4NumX * u4NumY];
	ISP_AEAWB_WIN win;
	u32 x, y, i, j, pos;
	u16 lum;

	AlgoMgr_GetAEWin(&win);
	if (win.u2BlkNum_x != MAX_WIDTH || win.u2BlkNum_y != MAX_HEIGHT) {
		MAX_WIDTH = win.u2BlkNum_x;
		MAX_HEIGHT = win.u2BlkNum_y;
		SetNthWin(u4StepX, u4StepY, u4NumX, u4NumY, MAX_WIDTH, MAX_HEIGHT);
	}

	memset(count, 0, sizeof(count));
	for (y = 0; y < u4NumY; y++) {
		for (x = 0; x < u4NumX; x++) {
			pos = y * u4NumX + x;
			for (j = u4StepY[y]; j <= u4StepY[y + 1]; j++) {
				for (i = u4StepX[x]; i <= u4StepX[x + 1]; i++) {
					u4LumY_OUT[pos] += GAMMA_G(strIQGamma)[strAE_statis_IN[j * MAX_WIDTH + i].uAvgY];
					count[pos]++;
				}
			}
		}
	}
	for (y = 0; y < u4NumY; y++) {
		for (x = 0; x < u4NumX; x++) {
			pos = y * u4NumX + x;
			lum = count[pos] ? (u4LumY_OUT[pos] + (count[pos] >> 1)) / count[pos] : 0;
			u4LumY_OUT[pos] = MAX(lum, 2);
		}
	}
}

/* Mean of 3 x 3, more to the neighbours at a higher level. */
void TableSmooth(u16 *u4LumY_In, u8 SmoothLevel, u16 u4NumX, u16 u4NumY)
{
	int center = SmoothLevel ? 1024 / SmoothLevel : 1024;
	int side = (1024 - center) >> 3;
	int i, j, sum;
	u16 x, y, pos;

	for (y = 1; y < u4NumY - 1; y++) {
		for (x = 1; x < u4NumX - 1; x++) {
			pos = y * u4NumX + x;
			sum = (center - side) * u4LumY_In[pos];
			for (j = y - 1; j <= y + 1; j++)
				for (i = x - 1; i <= x + 1; i++)
					sum += side * u4LumY_In[j * u4NumX + i];
			u4LumY_In[pos] = sum >> 10;
		}
	}
}

void pCal_FourBinHist(u16 *u4LumY_In, u16 *Histogram_Out, u16 u4NumX, u16 u4NumY)
{
	u32 x, y;
	u16 lum;

	for (y = 0; y < u4NumY; y++) {
		for (x = 0; x < u4NumX; x++) {
			lum = *u4LumY_In++;
			if (lum < 256)
				Histogram_Out[0]++;
			else if (lum < 512)
				Histogram_Out[1]++;
			else if (lum < 768)
				Histogram_Out[2]++;
			else
				Histogram_Out[3]++;
		}
	}
}

/* The target is the mean of the four curves, weighted by the four parts of the histogram. */
void pCal_shade_target(u16 *u4LumY_In, u16 *Histogram_In, u16 (*Curve)[5], u16 *wdr_shade_tar_Out,
		       u16 *wdr_shade_gain_Out, u16 *tmp_max_wdr_shade_gain_Out, u16 u4NumX, u16 u4NumY)
{
	u32 x, y, k, val, num, gain;
	u32 lum, part;

	*tmp_max_wdr_shade_gain_Out = 0;
	for (y = 0; y < u4NumY; y++) {
		for (x = 0; x < u4NumX; x++) {
			for (k = 0; k < 4; k++) {
				lum = *u4LumY_In;
				part = lum / 256;
				if (part > 3)
					break;
				val = (Curve[k][part] * 256 + (lum - part * 256) * (Curve[k][part + 1] - Curve[k][part])) *
				      Histogram_In[k];
				for (num = u4NumX * u4NumY * 256; num > 255; num >>= 1)
					val >>= 1;
				val = num ? (val + (num >> 1)) / num : 0;
				*wdr_shade_tar_Out += MIN(val, 1023);
			}
			*wdr_shade_tar_Out = MIN(*wdr_shade_tar_Out, 1023);

			if (*u4LumY_In == 0) {
				gain = 1024;
			} else {
				gain = (*wdr_shade_tar_Out << 10) / *u4LumY_In;
				gain = gain < 128 ? 128 : MIN(gain, 12288);
			}
			*wdr_shade_gain_Out = gain;
			if (gain > *tmp_max_wdr_shade_gain_Out)
				*tmp_max_wdr_shade_gain_Out = gain;
			u4LumY_In++;
			wdr_shade_tar_Out++;
			wdr_shade_gain_Out++;
		}
	}
}

/* Copy a square table and repeat the values at its border. */
void ExtendData(u16 *Table_In, u16 *Table_Out, u16 OriNumX, u16 OriNumY)
{
	u32 num = OriNumX + 2;
	u32 i, j;
	int x, y;

	for (j = 0; j < num; j++) {
		y = j == 0 ? 0 : (int)j > OriNumY ? OriNumY - 1 : (int)j - 1;
		for (i = 0; i < num; i++) {
			x = i == 0 ? 0 : (int)i > OriNumX ? OriNumX - 1 : (int)i - 1;
			Table_Out[j * num + i] = Table_In[y * OriNumX + x];
		}
	}
}

void SaveAESatisticToCSV(ISP_AE_AVGS *strAE_statis_IN)
{
	char filename[128] = "/tmp/AE_statistic.csv";
	char line[64];
	FILE *file;
	int x, y, len;

	printf("Save AE Statistics to %s file\n", filename);
	file = IspSysFOpen(filename, "a+t");
	if (!file) {
		printf("Open %s fail\n", filename);
		return;
	}
	strcpy(line, "Rsample,Gsample,Bsample,blk_x,blk_y\r\n");
	fwrite(line, 1, strlen(line), file);
	for (y = 0; y < 90; y++) {
		for (x = 0; x < 128; x++) {
			sprintf(line, "%d,%d,%d,%d,%d\n", strAE_statis_IN[x].uAvgR, strAE_statis_IN[x].uAvgG,
				strAE_statis_IN[x].uAvgB, x, y);
			len = strlen(line);
			line[len - 1] = '\r';
			line[len] = '\n';
			fwrite(line, 1, len + 1, file);
		}
		strAE_statis_IN += 128;
	}
	IspSysFClose(file);
	printf("Save %s success!\n", filename);
}

void GenWDRLocalTargetAndGainTbl(ISP_AE_AVGS *strAE_statis_IN, IQ_GAMA_C2A_SC_CFG *strIQGamma, IQ_DLC_CFG *strIQDLC,
				 IQ_WDR_LOC_CFG *strIQWdrLoc)
{
	u16 *hist = (u16 *)&strIQWdrLoc->data[WDR_LOC_HIST];
	u16 *lum_tbl = (u16 *)&strIQWdrLoc->data[WDR_LOC_Y_TBL];
	u16 u4LumY_Test[WDR_TBL_NUM] = { 0 };
	u16 u4LumYNoGamma_Test[WDR_TBL_NUM] = { 0 };
	u16 u4wdr_shade_tar[WDR_TBL_NUM] = { 0 };
	u16 u4wdr_shade_gain[WDR_TBL_NUM] = { 0 };
	u16 Curve[4][5];
	u8 SmoothLevel;
	int i, j;

	memset(hist, 0, 4 * sizeof(u16));
	memcpy(Curve, &strIQWdrLoc->data[WDR_LOC_CURVE], sizeof(Curve));

	if (property_get_int("iq.debug.LocalWDR_MCurve", 1)) {
		static u16 PreAEHistMaxY = 614;
		int diff = GAMMA_G(strIQGamma)[AlgoMgr_GetAEHistMaxY()] * 9 / 10 - PreAEHistMaxY;

		/* Up in steps of 1/100, down in steps of 1/10. */
		if (diff >= 0)
			PreAEHistMaxY += (diff + 50) / 100;
		else if (diff >= -4)
			PreAEHistMaxY -= 1;
		else
			PreAEHistMaxY += (diff - 5) / 10;

		for (i = 0; i < 4; i++) {
			for (j = 0; j < 4; j++) {
				Curve[i][j] = (u32)Curve[i][j] * PreAEHistMaxY >> 10;
				Curve[i][j] = MAX(Curve[i][j], j * 256);
			}
		}
		memcpy(&strIQWdrLoc->data[WDR_LOC_CURVE], Curve, sizeof(Curve));
	}

	pAE_CalLumY_AfterGamma(strAE_statis_IN, strIQGamma, strIQDLC, u4LumY_Test, u4LumYNoGamma_Test, WDR_WIN, WDR_WIN);
	pCal_FourBinHist(u4LumY_Test, hist, WDR_WIN, WDR_WIN);
	pCal_shade_target(u4LumY_Test, hist, Curve, u4wdr_shade_tar, u4wdr_shade_gain,
			  (u16 *)&strIQWdrLoc->data[WDR_LOC_MAX_GAIN], WDR_WIN, WDR_WIN);
	ExtendData(u4wdr_shade_tar, (u16 *)&strIQWdrLoc->data[WDR_LOC_TARGET_TBL], WDR_WIN, WDR_WIN);
	ExtendData(u4LumY_Test, lum_tbl, WDR_WIN, WDR_WIN);

	SmoothLevel = property_get_int("iq.debug.LocalWDR_TblSmooth", 10);
	if (SmoothLevel)
		TableSmooth(lum_tbl, SmoothLevel, WDR_WIN_EXT, WDR_WIN_EXT);
}

/* The hardware has four memories, for even and odd lines and columns; gains first, then targets. */
void LOC_WDR_CopyGainAndTargetTblToHWFormat(u16 *tbl_WDR, u16 *wdr_shade_tar_In, u16 *wdr_shade_gain_In)
{
	u16 wdr_loc_tbl[8][81];
	int x, y, even, odd, pos;

	even = 0;
	odd = 0;
	for (y = 0; y < WDR_WIN_EXT; y += 2) {
		for (x = 0; x < WDR_WIN_EXT; x++) {
			pos = y * WDR_WIN_EXT + x;
			if (((even + odd) & 1) == 0) {
				wdr_loc_tbl[0][even] = wdr_shade_gain_In[pos];
				wdr_loc_tbl[4][even] = wdr_shade_tar_In[pos];
				even++;
			} else {
				wdr_loc_tbl[1][odd] = wdr_shade_gain_In[pos];
				wdr_loc_tbl[5][odd] = wdr_shade_tar_In[pos];
				odd++;
			}
		}
	}
	even = 0;
	odd = 0;
	for (y = 1; y < WDR_WIN_EXT; y += 2) {
		for (x = 0; x < WDR_WIN_EXT; x++) {
			pos = y * WDR_WIN_EXT + x;
			if (((even + odd) & 1) == 0) {
				wdr_loc_tbl[2][even] = wdr_shade_gain_In[pos];
				wdr_loc_tbl[6][even] = wdr_shade_tar_In[pos];
				even++;
			} else {
				wdr_loc_tbl[3][odd] = wdr_shade_gain_In[pos];
				wdr_loc_tbl[7][odd] = wdr_shade_tar_In[pos];
				odd++;
			}
		}
	}
	memcpy(tbl_WDR, wdr_loc_tbl, sizeof(wdr_loc_tbl));
}
